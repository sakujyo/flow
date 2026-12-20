'use strict';

const fs = require('node:fs');
const { createMy64 } = require('./my64');
const { assemble } = require('./assembler');

const DEFAULT_MAX_STEPS = 1000000n;
const UINT64_MAX = 0xFFFFFFFFFFFFFFFFn;

function usage() {
  return [
    'Usage: node run-asm.js <my64.wasm> <program.asm> --result rN [--max-steps N]',
    '',
    '  --result rN       Register whose unsigned value is printed after HALT.',
    '  --max-steps N     Maximum instruction count (default: 1000000).',
  ].join('\n');
}

function parseRegister(value) {
  const match = /^r(\d+)$/i.exec(value || '');
  if (!match || Number(match[1]) >= 32)
    throw new Error('--result must be a register from r0 to r31');
  return Number(match[1]);
}

function parseMaxSteps(value) {
  if (!/^(?:0[xX][0-9a-fA-F]+|\d+)$/.test(value || ''))
    throw new Error('--max-steps must be a non-negative integer');
  const result = BigInt(value);
  if (result > UINT64_MAX)
    throw new Error('--max-steps must fit in uint64');
  return result;
}

function parseArgs(args) {
  if (args.length < 2) throw new Error(usage());
  const wasmPath = args[0];
  const sourcePath = args[1];
  let resultRegister;
  let maxSteps = DEFAULT_MAX_STEPS;

  for (let i = 2; i < args.length; i++) {
    if (args[i] === '--result' && i + 1 < args.length) {
      resultRegister = parseRegister(args[++i]);
    }
    else if (args[i] === '--max-steps' && i + 1 < args.length) {
      maxSteps = parseMaxSteps(args[++i]);
    }
    else {
      throw new Error(usage());
    }
  }

  if (resultRegister === undefined)
    throw new Error('--result is required\n' + usage());

  return { wasmPath, sourcePath, resultRegister, maxSteps };
}

async function main() {
  const options = parseArgs(process.argv.slice(2));
  const source = fs.readFileSync(options.sourcePath, 'utf8');
  const program = assemble(source);
  const cpu = await createMy64(options.wasmPath);

  cpu.loadProgram(program);
  if (!cpu.run(options.maxSteps)) {
    const code = cpu.getError();
    const message = cpu.getErrorMessage();
    throw new Error('MY64 execution failed (error ' + code + '): ' + message);
  }
  if (!cpu.getHalted())
    throw new Error('MY64 execution stopped without HALT');

  const value = cpu.getRegister(options.resultRegister);
  console.log('Execution: HALTED');
  console.log('PC: ' + cpu.getPC());
  console.log('r' + options.resultRegister + ': ' + value +
    ' (0x' + value.toString(16).padStart(16, '0') + ')');
}

main().catch(error => {
  console.error(error.message);
  process.exitCode = 1;
});
