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

  console.log('Assembler + WASM integration: PASS');
}

main().catch(error => {
  console.error(error);
  process.exitCode = 1;
});
