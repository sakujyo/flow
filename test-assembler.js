'use strict';

const assert = require('node:assert/strict');
const { assemble } = require('./assembler');

function words(bytes) {
  const view = new DataView(bytes.buffer, bytes.byteOffset, bytes.byteLength);
  const result = [];
  for (let i = 0; i < bytes.length; i += 8) result.push(view.getBigUint64(i, true));
  return result;
}

// Basic encoding, zero-extension bit pattern, and LDI64's second word.
{
  const bytes = assemble('LDI r1, 7\nLDI64 r2, 0x123456789abcdef0\nADD r3, r1, r2\nHALT');
  assert.equal(bytes.length, 40);
  const w = words(bytes);
  assert.equal(w[0], 0x0000000700000102n);
  assert.equal(w[1], 0x00000000000002c0n);
  assert.equal(w[2], 0x123456789abcdef0n);
  assert.equal(w[3], 0x0000000002010320n);
  assert.equal(w[4], 0x0000000000000071n);
}

// Branch displacement is relative to the address after the whole instruction.
{
  const bytes = assemble('BEQ r1, r2, done\nLDI64 r3, 1\ndone:\nHALT');
  const w = words(bytes);
  assert.equal(Number((w[0] >> 32n) & 0xffffffffn), 2);
}

// Nonzero origin does not alter returned buffer offsets, but does affect labels equally.
{
  const bytes = assemble('JMP end\nNOP\nend: HALT', { origin: 0x100 });
  assert.equal(Number((words(bytes)[0] >> 32n) & 0xffffffffn), 1);
}

assert.throws(() => assemble('LDI r32, 1'), /register out of range/);
assert.throws(() => assemble('BOGUS'), /unknown instruction/);
assert.throws(() => assemble('JMP missing'), /unknown label/);
assert.throws(() => assemble('LDI r1, 0x100000000'), /does not fit in 32 bits/);


// Operand layouts for the remaining instruction formats.
{
  const w = words(assemble(`
    MOV r1, r2
    NOT r3, r4
    LOAD r5, r6, -16
    STORE r7, r8, 32
    PUSH r9
    POP r10
    ADJSP -8
    JMP target
    NOP
  target:
    CALL done
  done:
    RET
  `));
  assert.equal(w[0], 0x0000000000020101n);
  assert.equal(w[1], 0x0000000000040343n);
  assert.equal(w[2], 0xfffffff000060503n);
  assert.equal(w[3], 0x0000002000080707n);
  assert.equal(w[4], 0x0000000000000908n);
  assert.equal(w[5], 0x0000000000000a09n);
  assert.equal(w[6], 0xfffffff80000000an);
  assert.equal(w[7], 0x0000000100000070n);
  assert.equal(w[8], 0x0000000000000000n);
  assert.equal(w[9], 0x0000000000000072n);
  assert.equal(w[10], 0x0000000000000073n);
}

// Branches can target backwards; displacement is measured from next_pc.
{
  const w = words(assemble('start: NOP\nBNE r1, r2, start'));
  assert.equal(w[1], 0xfffffffe02010061n);
}

// LDI accepts signed 32-bit values and unsigned 32-bit bit patterns,
// while the CPU zero-extends the encoded 32-bit immediate.
{
  const w = words(assemble('LDI r1, -1\nLDI r2, -2147483648\nLDI r3, 4294967295'));
  assert.equal(w[0], 0xffffffff00000102n);
  assert.equal(w[1], 0x8000000000000202n);
  assert.equal(w[2], 0xffffffff00000302n);
}

// LDI64 accepts the full signed/unsigned 64-bit bit-pattern range.
{
  const w = words(assemble('LDI64 r1, -9223372036854775808\nLDI64 r2, 18446744073709551615'));
  assert.equal(w[1], 0x8000000000000000n);
  assert.equal(w[3], 0xffffffffffffffffn);
}

// Operand counts and signed-width boundaries are validated.
for (const source of [
  'NOP r1', 'PUSH', 'MOV r1', 'ADD r1, r2',
  'LOAD r1, r2', 'BEQ r1, r2', 'JMP', 'ADJSP',
]) assert.throws(() => assemble(source), /expects/);
assert.throws(() => assemble('ADJSP 2147483648'), /signed 32 bits/);
assert.throws(() => assemble('LOAD r1, r2, -2147483649'), /signed 32 bits/);
assert.throws(() => assemble('LDI r1, -2147483649'), /32 bits/);
assert.throws(() => assemble('LDI64 r1, 18446744073709551616'), /64 bits/);
console.log('Assembler tests: PASS');
