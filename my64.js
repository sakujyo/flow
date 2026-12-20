'use strict';

const fs = require('node:fs');

async function createMy64(wasmPath) {
  const bytes = fs.readFileSync(wasmPath);
  const { instance } = await WebAssembly.instantiate(bytes);
  const e = instance.exports;
  e.my64_init();

  function loadProgram(program, loadAddress = 0, entryPoint = loadAddress) {
    if (!(program instanceof Uint8Array))
      throw new TypeError('program must be a Uint8Array');
    if (!Number.isInteger(loadAddress) || loadAddress < 0 ||
        loadAddress > 65536 || program.byteLength > 65536 - loadAddress)
      throw new RangeError('program does not fit in MY64 memory');
    if (!Number.isInteger(entryPoint) || entryPoint < 0 ||
        entryPoint > 65536 || (entryPoint % 8) !== 0)
      throw new RangeError('entry point must be 8-byte aligned and in range');

    /* A new load starts from clean memory; reset() alone preserves memory. */
    e.my64_init();
    const memory = new Uint8Array(e.memory.buffer);
    const address = e.my64_memory_ptr() + loadAddress;
    memory.set(program, address);
    if (!e.my64_start(entryPoint))
      throw new RangeError('invalid MY64 entry point');
  }

  function errorMessage() {
    const memory = new Uint8Array(e.memory.buffer);
    const start = e.my64_error_message_ptr();
    let end = start;
    while (end < memory.length && memory[end] !== 0) end++;
    return new TextDecoder().decode(memory.subarray(start, end));
  }

  function checkedStepCount(maxSteps) {
    if (typeof maxSteps !== 'number' && typeof maxSteps !== 'bigint')
      throw new TypeError('maxSteps must be a Number or BigInt');
    if (typeof maxSteps === 'number' && !Number.isSafeInteger(maxSteps))
      throw new TypeError('maxSteps as a Number must be a safe integer; use BigInt for large values');
    const value = BigInt(maxSteps);
    if (value < 0n || value > 0xFFFFFFFFFFFFFFFFn)
      throw new RangeError('maxSteps must fit in uint64_t');
    return value;
  }

  function checkedRegisterIndex(index) {
    if (!Number.isInteger(index) || index < 0 || index >= 32)
      throw new RangeError('register index must be an integer from 0 to 31');
    return index;
  }

  return {
    loadProgram,
    reset: () => e.my64_reset(),
    step: () => e.my64_step() !== 0,
    run: (maxSteps) => e.my64_run(checkedStepCount(maxSteps)) !== 0,
    getRegister: (index) => BigInt.asUintN(64, e.my64_get_register(checkedRegisterIndex(index))),
    getPC: () => BigInt.asUintN(64, e.my64_get_pc()),
    getSP: () => BigInt.asUintN(64, e.my64_get_sp()),
    getHalted: () => e.my64_get_halted() !== 0,
    getError: () => e.my64_get_error(),
    getErrorMessage: errorMessage,
  };
}

module.exports = { createMy64 };
