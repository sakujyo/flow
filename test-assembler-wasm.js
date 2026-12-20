'use strict';

const assert = require('node:assert/strict');
const { createMy64 } = require('./my64');
const { assemble } = require('./assembler');

async function main() {
  const wasmPath = process.argv[2] || 'my64.wasm';
  const cpu = await createMy64(wasmPath);

  const program = assemble(`
    LDI r1, 7
    LDI r2, 5
    ADD r3, r1, r2
    LDI r0, 12
    BNE r3, r0, failure
    LDI r4, 1
    HALT
  failure:
    LDI r4, 0
    HALT
  `);
  cpu.loadProgram(program);
  assert.equal(cpu.run(20), true);
  assert.equal(cpu.getRegister(3), 12n);
  assert.equal(cpu.getRegister(4), 1n);
  assert.equal(cpu.getHalted(), true);

  const unequal = assemble(`
    LDI r1, 7
    LDI r2, 6
    ADD r3, r1, r2
    LDI r0, 12
    BNE r3, r0, failure
    LDI r4, 1
    HALT
  failure:
    LDI r4, 0
    HALT
  `);
  cpu.loadProgram(unequal);
  assert.equal(cpu.run(20), true);
  assert.equal(cpu.getRegister(3), 13n);
  assert.equal(cpu.getRegister(4), 0n);
  assert.equal(cpu.getHalted(), true);


  // CALL stores the address after the CALL instruction; RET restores it.
  const callProgram = assemble(`
    LDI r1, 41
    CALL subroutine
    HALT
  subroutine:
    LDI r1, 42
    RET
  `);
  cpu.loadProgram(callProgram);
  assert.equal(cpu.run(20), true);
  assert.equal(cpu.getRegister(1), 42n);
  assert.equal(cpu.getSP(), 65536n);
  assert.equal(cpu.getPC(), 24n);
  assert.equal(cpu.getHalted(), true);

  // LOAD/STORE use rd as data and ra as the base register.
  const memoryProgram = assemble(`
    LDI r1, 128
    LDI64 r2, 0x123456789abcdef0
    STORE r2, r1, 8
    LOAD r3, r1, 8
    HALT
  `);
  cpu.loadProgram(memoryProgram);
  assert.equal(cpu.run(20), true);
  assert.equal(cpu.getRegister(3), 0x123456789abcdef0n);

  // PUSH/POP preserve the value and restore SP.
  const stackProgram = assemble(`
    LDI r1, 0x1234
    PUSH r1
    LDI r1, 0
    POP r2
    HALT
  `);
  cpu.loadProgram(stackProgram);
  assert.equal(cpu.run(20), true);
  assert.equal(cpu.getRegister(2), 0x1234n);
  assert.equal(cpu.getSP(), 65536n);

  console.log('Assembler + WASM integration: PASS');
}

main().catch(error => {
  console.error(error);
  process.exitCode = 1;
});
