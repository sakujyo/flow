'use strict';

const assert = require('node:assert/strict');
const { createMy64 } = require('./my64.js');

function emit64(bytes, offset, value) {
  const view = new DataView(bytes.buffer, bytes.byteOffset, bytes.byteLength);
  view.setBigUint64(offset, BigInt.asUintN(64, value), true);
}

function encode(opcode, rd = 0, ra = 0, rb = 0, immediate = 0) {
  return (BigInt(opcode) |
    (BigInt(rd) << 8n) |
    (BigInt(ra) << 16n) |
    (BigInt(rb) << 24n) |
    (BigInt.asUintN(32, BigInt(immediate)) << 32n));
}

async function main() {
  const wasmPath = process.argv[2] || 'my64.wasm';
  const module = await WebAssembly.compile(require('node:fs').readFileSync(wasmPath));
  assert.equal(WebAssembly.Module.imports(module).length, 0);
  const cpu = await createMy64(wasmPath);

  // Basic HALT and PC advancement.
  const halt = new Uint8Array(8);
  emit64(halt, 0, encode(0x71));
  cpu.loadProgram(halt);
  assert.equal(cpu.run(10), true);
  assert.equal(cpu.getHalted(), true);
  assert.equal(cpu.getPC(), 8n);
  assert.equal(cpu.getError(), 0);

  // A 64-bit immediate must survive the C/WASM/JS boundary exactly.
  const wide = new Uint8Array(24);
  emit64(wide, 0, encode(0xC0, 5)); // LDI64 r5, imm64
  emit64(wide, 8, 0xFEDCBA9876543210n);
  emit64(wide, 16, encode(0x71));
  cpu.loadProgram(wide);
  assert.equal(cpu.run(10n), true);
  assert.equal(cpu.getRegister(5), 0xFEDCBA9876543210n);
  assert.equal(cpu.getPC(), 24n);

  // Reset clears execution state but preserves loaded program bytes.
  cpu.reset();
  assert.equal(cpu.getHalted(), false);
  assert.equal(cpu.getPC(), 0n);
  assert.equal(cpu.getSP(), 65536n);
  assert.equal(cpu.getRegister(5), 0n);
  assert.equal(cpu.step(), true);
  assert.equal(cpu.getRegister(5), 0xFEDCBA9876543210n);
  assert.equal(cpu.getPC(), 16n);
  assert.equal(cpu.step(), true);
  assert.equal(cpu.getHalted(), true);

  // Loading rejects out-of-range memory and invalid entry points.
  assert.throws(() => cpu.loadProgram(Uint8Array.of(1), 65536), RangeError);
  assert.throws(() => cpu.loadProgram(Uint8Array.of(1), 0, 1), RangeError);
  assert.throws(() => cpu.loadProgram(new Uint8Array(65537)), RangeError);
  assert.throws(() => cpu.loadProgram([1, 2, 3]), TypeError);
  assert.throws(() => cpu.getRegister(32), RangeError);

  // The one-past-end PC remains a valid normal termination position.
  cpu.loadProgram(new Uint8Array(0), 65536, 65536);
  assert.equal(cpu.getHalted(), true);
  assert.equal(cpu.getPC(), 65536n);

  // A self-loop consumes exactly the requested step budget, then errors.
  const loop = new Uint8Array(8);
  emit64(loop, 0, encode(0x70, 0, 0, 0, -1)); // JMP back to address 0
  cpu.loadProgram(loop);
  assert.equal(cpu.run(3n), false);
  assert.equal(cpu.getPC(), 0n);
  assert.equal(cpu.getError(), 8); // MY64_ERROR_STEP_LIMIT
  assert.equal(cpu.getErrorMessage(), 'Maximum step count exceeded');

  // Unknown instruction length is reported through the JS wrapper.
  const bad = new Uint8Array(8);
  emit64(bad, 0, encode(0xC1));
  cpu.loadProgram(bad);
  assert.equal(cpu.step(), false);
  assert.equal(cpu.getError(), 9); // MY64_ERROR_UNKNOWN_INSN_LENGTH
  assert.equal(cpu.getErrorMessage(), 'Unknown instruction length');
  assert.equal(cpu.run(1n), false); // sticky error state

  // Memory faults also cross the C/WASM/JS boundary with their message.
  const badMemory = new Uint8Array(8);
  emit64(badMemory, 0, encode(0x03, 1, 0, 0, -8)); // LOAD r1, [r0 - 8]
  cpu.loadProgram(badMemory);
  assert.equal(cpu.step(), false);
  assert.equal(cpu.getError(), 3); // MY64_ERROR_MEMORY
  assert.equal(cpu.getErrorMessage(), 'Address calculation underflow');

  // maxSteps must fit the uint64_t ABI.
  assert.throws(() => cpu.run(-1n), RangeError);
  assert.throws(() => cpu.run(0x10000000000000000n), RangeError);
  assert.throws(() => cpu.run(1.5), TypeError);
  assert.throws(() => cpu.run('10'), TypeError);
  assert.throws(() => cpu.run(true), TypeError);
  assert.throws(() => cpu.run(Number.MAX_SAFE_INTEGER + 1), TypeError);

  console.log('WASM API tests: PASS');
}

main().catch((error) => {
  console.error(error);
  process.exitCode = 1;
});
