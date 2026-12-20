'use strict';

const assert = require('node:assert/strict');
const { compile, FlowError } = require('./flow-compiler');

function check(source, expected) {
  const result = compile(source);
  assert.ok(result.assembly.includes(expected), 'missing assembly: ' + expected);
  assert.ok(result.binary instanceof Uint8Array);
}

check('fn main() -> u64 { let a: u64 = 7; let b: u64 = 5; let c: u64 = a + b; return c; }', 'ADD r');
check('fn main() -> u64 { let i: u64 = 0; let s: u64 = 0; while i < 5 { s = s + i; i = i + 1; } return s; }', 'BLTU');
check('fn main() -> u64 { let x: u64 = 4; if x == 4 { return 1; } else { return 0; } }', 'BEQ');
check('fn main() -> i64 { let x: i64 = 9; return -x; }', 'SUB r');

assert.throws(() => compile('fn main() -> u64 { let x: u64 = true; return x; }'), FlowError);
assert.throws(() => compile('fn main() -> u64 { let x: u64 = 1; x = false; return x; }'), FlowError);
assert.throws(() => compile('fn main() -> u64 { return missing; }'), FlowError);
assert.throws(() => compile('fn main() -> u64 { let x: u64 = 1; let x: u64 = 2; return x; }'), FlowError);
console.log('flow compiler tests: PASS');
