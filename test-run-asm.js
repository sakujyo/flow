'use strict';

const assert = require('node:assert/strict');
const { spawnSync } = require('node:child_process');
const fs = require('node:fs');
const os = require('node:os');
const path = require('node:path');

function run(args) {
  return spawnSync(process.execPath, [path.join(__dirname, 'run-asm.js'), ...args], {
    cwd: __dirname,
    encoding: 'utf8',
  });
}

function main() {
  const wasmPath = process.argv[2] || 'my64.wasm';
  const examplePath = path.join(__dirname, 'examples', 'add.asm');
  const success = run([wasmPath, examplePath, '--result', 'r3']);

  assert.equal(success.status, 0, success.stderr);
  assert.match(success.stdout, /Execution: HALTED/);
  assert.match(success.stdout, /r3: 12 \(0x000000000000000c\)/);

  const tempDir = fs.mkdtempSync(path.join(os.tmpdir(), 'my64-run-'));
  try {
    const badProgram = path.join(tempDir, 'division-by-zero.asm');
    fs.writeFileSync(badProgram, [
      'LDI r1, 9',
      'LDI r2, 0',
      'DIVU r3, r1, r2',
      'HALT',
      '',
    ].join('\n'));

    const failure = run([wasmPath, badProgram, '--result', 'r3']);
    assert.notEqual(failure.status, 0);
    assert.match(failure.stderr, /MY64 execution failed/);
  }
  finally {
    fs.rmSync(tempDir, { recursive: true, force: true });
  }

  console.log('Assembly file runner tests: PASS');
}

try {
  main();
}
catch (error) {
  console.error(error);
  process.exitCode = 1;
}
