'use strict';

const assert = require('node:assert/strict');
const { compile } = require('./flow-compiler');
const { createMy64 } = require('./my64');

async function main() {
  const wasmPath = process.argv[2] || 'my64.wasm';
  const cpu = await createMy64(wasmPath);
  const cases = [
    ['precedence', 'fn main() -> u64 { return 2 + 3 * 4; }', 14n],
    ['u64 wraparound', 'fn main() -> u64 { return 18446744073709551615 + 1; }', 0n],
    ['i64 minimum', 'fn main() -> i64 { return -9223372036854775808; }', 0x8000000000000000n],
    ['signed division', 'fn main() -> i64 { let a: i64 = -21; let b: i64 = 4; return a / b; }', 0xfffffffffffffffbn],
    ['signed comparison', 'fn main() -> u64 { let a: i64 = -2; let b: i64 = -1; if a < b { return 1; } else { return 0; } }', 1n],
    ['boolean not', 'fn main() -> u64 { let b: bool = !false; if b { return 7; } return 0; }', 7n],
    ['nested control flow', 'fn main() -> u64 { let i: u64 = 0; let s: u64 = 0; while i < 6 { if i < 4 { s = s + i; } i = i + 1; } return s; }', 6n],
    ['comparison expression', 'fn main() -> u64 { let a: u64 = 3; let b: bool = a == 3; if b { return 9; } return 0; }', 9n],
    ['nested comparison expression', 'fn main() -> u64 { let a: i64 = 1; let b: i64 = 2; let c: bool = (a < b) == true; if c { return 11; } return 0; }', 11n],
    ['scope shadowing', 'fn main() -> u64 { let x: u64 = 3; if true { let x: u64 = 8; } return x; }', 3n],
    ['loop sum', 'fn main() -> u64 { let i: u64 = 0; let s: u64 = 0; while i < 11 { s = s + i; i = i + 1; } return s; }', 55n],
  ];

  for (const [name, source, expected] of cases) {
    const program = compile(source).binary;
    cpu.loadProgram(program);
    assert.equal(cpu.run(100000), true, name + ': execution failed: ' + cpu.getErrorMessage());
    assert.equal(cpu.getHalted(), true, name + ': CPU did not halt');
    assert.equal(cpu.getRegister(0), expected, name + ': wrong result');
  }

  console.log('flow WASM execution tests: PASS (' + cases.length + ' cases)');
}

main().catch(error => {
  console.error(error);
  process.exitCode = 1;
});
