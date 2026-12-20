'use strict';

const OPCODE = Object.freeze({
  NOP: 0x00, MOV: 0x01, LDI: 0x02, LOAD: 0x03,
  STORE: 0x07, PUSH: 0x08, POP: 0x09, ADJSP: 0x0A,
  ADD: 0x20, SUB: 0x21, MUL: 0x22, DIVU: 0x23, DIVS: 0x24,
  AND: 0x40, OR: 0x41, XOR: 0x42, NOT: 0x43,
  SHL: 0x50, SHR: 0x51, SAR: 0x52,
  BEQ: 0x60, BNE: 0x61, BLT: 0x62, BGT: 0x63,
  BLE: 0x64, BGE: 0x65, BLTU: 0x66, BGTU: 0x67,
  BLEU: 0x68, BGEU: 0x69,
  JMP: 0x70, HALT: 0x71, CALL: 0x72, RET: 0x73,
  LDI64: 0xC0,
});

const REG3 = new Set([
  'ADD', 'SUB', 'MUL', 'DIVU', 'DIVS', 'AND', 'OR', 'XOR',
  'SHL', 'SHR', 'SAR',
]);
const BRANCH2 = new Set([
  'BEQ', 'BNE', 'BLT', 'BGT', 'BLE', 'BGE',
  'BLTU', 'BGTU', 'BLEU', 'BGEU',
]);
const NO_OPERANDS = new Set(['NOP', 'HALT', 'RET']);
const ONE_REG = new Set(['PUSH', 'POP']);
const ONE_IMM = new Set(['ADJSP']);
const ONE_TARGET = new Set(['JMP', 'CALL']);
const TWO_REG = new Set(['MOV', 'NOT']);
const REG_IMM = new Set(['LDI', 'LDI64']);
const MEM = new Set(['LOAD', 'STORE']);

function fail(line, message) {
  throw new SyntaxError(`line ${line}: ${message}`);
}

function parseInteger(token, line) {
  if (!/^[+-]?(?:0[xX][0-9a-fA-F](?:_?[0-9a-fA-F])*|0[bB][01](?:_?[01])*|\d(?:_?\d)*)$/.test(token))
    fail(line, `invalid integer: ${token}`);
  const clean = token.replaceAll('_', '');
  const negative = clean.startsWith('-');
  const unsigned = clean.replace(/^[+-]/, '');
  try {
    const value = BigInt(unsigned);
    return negative ? -value : value;
  }
  catch { fail(line, `invalid integer: ${token}`); }
}

function signedOrUnsignedBits(value, bits, line, what) {
  const min = -(1n << BigInt(bits - 1));
  const max = (1n << BigInt(bits)) - 1n;
  if (value < min || value > max) fail(line, `${what} does not fit in ${bits} bits`);
  return BigInt.asUintN(bits, value);
}

function signedBits(value, bits, line, what) {
  const min = -(1n << BigInt(bits - 1));
  const max = (1n << BigInt(bits - 1)) - 1n;
  if (value < min || value > max) fail(line, `${what} does not fit in signed ${bits} bits`);
  return BigInt.asUintN(bits, value);
}

function parseRegister(token, line) {
  const match = /^r(\d+)$/i.exec(token);
  if (!match) fail(line, `expected register r0-r31, got: ${token}`);
  const index = Number(match[1]);
  if (!Number.isInteger(index) || index < 0 || index >= 32)
    fail(line, `register out of range: ${token}`);
  return index;
}

function splitOperands(text, line) {
  if (!text.trim()) return [];
  return text.split(',').map(s => s.trim());
}

function parseSource(source) {
  if (typeof source !== 'string') throw new TypeError('source must be a string');
  const statements = [];
  const labels = new Map();
  let address = 0n;

  const lines = source.split(/\r?\n/);
  for (let i = 0; i < lines.length; i++) {
    let text = lines[i].replace(/;.*/, '').replace(/\/\/.*$/, '').trim();
    if (!text) continue;
    const line = i + 1;
    const labelMatch = /^([A-Za-z_.$][\w.$]*):/.exec(text);
    if (labelMatch) {
      const name = labelMatch[1];
      if (labels.has(name)) fail(line, `duplicate label: ${name}`);
      labels.set(name, address);
      text = text.slice(labelMatch[0].length).trim();
      if (!text) continue;
    }
    const match = /^([A-Za-z][A-Za-z0-9]*)(?:\s+(.*))?$/.exec(text);
    if (!match) fail(line, 'invalid instruction syntax');
    const mnemonic = match[1].toUpperCase();
    if (!(mnemonic in OPCODE)) fail(line, `unknown instruction: ${mnemonic}`);
    const operands = splitOperands(match[2] || '', line);
    const size = mnemonic === 'LDI64' ? 16n : 8n;
    statements.push({ line, mnemonic, operands, address, size });
    address += size;
  }
  return { statements, labels, byteLength: address };
}

function encodeWord(opcode, rd = 0, ra = 0, rb = 0, immediate = 0n) {
  return BigInt(opcode) | (BigInt(rd) << 8n) | (BigInt(ra) << 16n) |
    (BigInt(rb) << 24n) | (BigInt.asUintN(32, immediate) << 32n);
}

function writeU64LE(view, offset, value) {
  view.setBigUint64(offset, BigInt.asUintN(64, value), true);
}

function assemble(source, options = {}) {
  const origin = options.origin === undefined ? 0n : BigInt(options.origin);
  if (origin < 0n || origin > 65536n || (origin & 7n) !== 0n)
    throw new RangeError('origin must be 8-byte aligned and within MY64 memory');

  const parsed = parseSource(source);
  if (origin + parsed.byteLength > 65536n)
    throw new RangeError('assembled program does not fit in MY64 memory');

  const output = new Uint8Array(Number(parsed.byteLength));
  const view = new DataView(output.buffer);

  for (const stmt of parsed.statements) {
    const { line, mnemonic: op, operands: a, address, size } = stmt;
    const pc = origin + address;
    let word;
    let rd = 0, ra = 0, rb = 0, imm = 0n;
    const count = n => { if (a.length !== n) fail(line, `${op} expects ${n} operand(s), got ${a.length}`); };
    const reg = n => parseRegister(a[n], line);
    const integer = n => parseInteger(a[n], line);
    const target = n => {
      if (!parsed.labels.has(a[n])) fail(line, `unknown label: ${a[n]}`);
      const targetAddress = origin + parsed.labels.get(a[n]);
      if ((targetAddress & 7n) !== 0n) fail(line, `unaligned target: ${a[n]}`);
      const delta = targetAddress - (pc + size);
      if ((delta % 8n) !== 0n) fail(line, `target is not instruction-aligned: ${a[n]}`);
      return signedBits(delta / 8n, 32, line, 'branch displacement');
    };

    if (NO_OPERANDS.has(op)) count(0);
    else if (ONE_REG.has(op)) { count(1); rd = reg(0); }
    else if (ONE_IMM.has(op)) { count(1); imm = signedBits(integer(0), 32, line, 'immediate'); }
    else if (ONE_TARGET.has(op)) { count(1); imm = target(0); }
    else if (TWO_REG.has(op)) { count(2); rd = reg(0); ra = reg(1); }
    else if (REG_IMM.has(op)) {
      count(2); rd = reg(0);
      const value = integer(1);
      if (op === 'LDI') imm = signedOrUnsignedBits(value, 32, line, 'immediate');
      else {
        const min = -(1n << 63n), max = (1n << 64n) - 1n;
        if (value < min || value > max) fail(line, 'immediate does not fit in 64 bits');
        word = encodeWord(OPCODE[op], rd);
        writeU64LE(view, Number(address + 8n), BigInt.asUintN(64, value));
      }
    }
    else if (MEM.has(op)) {
      count(3); rd = reg(0); ra = reg(1);
      imm = signedBits(integer(2), 32, line, 'memory offset');
    }
    else if (REG3.has(op)) { count(3); rd = reg(0); ra = reg(1); rb = reg(2); }
    else if (BRANCH2.has(op)) { count(3); ra = reg(0); rb = reg(1); imm = target(2); }
    else fail(line, `assembler does not support instruction: ${op}`);

    if (word === undefined) word = encodeWord(OPCODE[op], rd, ra, rb, imm);
    writeU64LE(view, Number(address), word);
  }
  return output;
}

module.exports = { assemble };
