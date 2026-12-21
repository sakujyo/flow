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
    ['u64 subtraction wraparound', 'fn main() -> u64 { return 0 - 1; }', 0xffffffffffffffffn],
    ['u64 unary negation wraps', 'fn main() -> u64 { return -1; }', 0xffffffffffffffffn],
    ['i64 addition wraparound', 'fn main() -> i64 { return 9223372036854775807 + 1; }', 0x8000000000000000n],
    ['i64 subtraction wraparound', 'fn main() -> i64 { return -9223372036854775808 - 1; }', 0x7fffffffffffffffn],
    ['i64 multiplication wraparound', 'fn main() -> i64 { let a: i64 = 4611686018427387904; return a * 4; }', 0n],
    ['i64 unary negation', 'fn main() -> i64 { return -1; }', 0xffffffffffffffffn],
    ['i64 minimum', 'fn main() -> i64 { return -9223372036854775808; }', 0x8000000000000000n],
    ['negated i64 minimum wraps', 'fn main() -> i64 { return -(-9223372036854775808); }', 0x8000000000000000n],
    ['signed division truncates toward zero', 'fn main() -> i64 { let a: i64 = -21; let b: i64 = 4; return a / b; }', 0xfffffffffffffffbn],
    ['signed comparison', 'fn main() -> u64 { let a: i64 = -2; let b: i64 = -1; if a < b { return 1; } else { return 0; } }', 1n],
    ['comparison literal inherits i64', 'fn main() -> u64 { let x: i64 = -2; if x < -1 { return 1; } else { return 0; } }', 1n],
    ['unconstrained negative literal comparison defaults to u64', 'fn main() -> u64 { if -1 > 0 { return 1; } else { return 0; } }', 1n],
    ['boolean not', 'fn main() -> u64 { let b: bool = !false; if b { return 7; } return 0; }', 7n],
    ['nested control flow', 'fn main() -> u64 { let i: u64 = 0; let s: u64 = 0; while i < 6 { if i < 4 { s = s + i; } i = i + 1; } return s; }', 6n],
    ['comparison expression', 'fn main() -> u64 { let a: u64 = 3; let b: bool = a == 3; if b { return 9; } return 0; }', 9n],
    ['nested comparison expression', 'fn main() -> u64 { let a: i64 = 1; let b: i64 = 2; let c: bool = (a < b) == true; if c { return 11; } return 0; }', 11n],
    ['scope shadowing', 'fn main() -> u64 { let x: u64 = 3; if true { let x: u64 = 8; } return x; }', 3n],
    ['shadow initializer reads outer variable',
      'fn main() -> u64 { let x: u64 = 3; if true { let x: u64 = x + 5; return x; } else { return 0; } }',
      8n],
    ['loop sum', 'fn main() -> u64 { let i: u64 = 0; let s: u64 = 0; while i < 11 { s = s + i; i = i + 1; } return s; }', 55n],
  ];

  for (const [name, source, expected] of cases) {
    const program = compile(source).binary;
    cpu.loadProgram(program);
    assert.equal(cpu.run(100000), true, name + ': execution failed: ' + cpu.getErrorMessage());
    assert.equal(cpu.getHalted(), true, name + ': CPU did not halt');
    assert.equal(cpu.getRegister(0), expected, name + ': wrong result');
  }

  const runtimeErrors = [
    ['signed division by zero',
      'fn main() -> i64 { let a: i64 = 1; let b: i64 = 0; return a / b; }',
      4, /Division by zero/],
    ['unsigned division by zero',
      'fn main() -> u64 { let a: u64 = 1; let b: u64 = 0; return a / b; }',
      4, /Division by zero/],
    ['signed division overflow',
      'fn main() -> i64 { let a: i64 = -9223372036854775808; let b: i64 = -1; return a / b; }',
      5, /Signed division overflow/],
  ];

  for (const [name, source, errorCode, message] of runtimeErrors) {
    cpu.loadProgram(compile(source).binary);
    assert.equal(cpu.run(100000), false, name + ': execution should fail');
    assert.equal(cpu.getError(), errorCode, name + ': wrong MY64 error code');
    assert.match(cpu.getErrorMessage(), message, name + ': wrong error message');
  }

  console.log('flow WASM execution tests: PASS (' + cases.length +
    ' success cases, ' + runtimeErrors.length + ' runtime-error cases)');
}

main().catch(error => {
  console.error(error);
  process.exitCode = 1;
});
