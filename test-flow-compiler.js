'use strict';

const assert = require('node:assert/strict');
const { compile, FlowError } = require('./flow-compiler');

const source = body => 'fn main() -> u64 { ' + body + ' }';
const i64 = body => 'fn main() -> i64 { ' + body + ' }';

function compiles(text) {
  const result = compile(text);
  assert.ok(result.assembly.endsWith('\n'));
  assert.ok(result.binary instanceof Uint8Array);
  assert.equal(result.binary.byteLength % 8, 0);
  return result;
}

function rejects(text, pattern) {
  assert.throws(() => compile(text), error => {
    assert.ok(error instanceof FlowError || error instanceof SyntaxError, error);
    if (pattern) assert.match(error.message, pattern);
    return true;
  });
}

compiles('/* block\ncomment */ fn main() -> u64 { // line comment\n let x: u64 = 0x10 + 0b10_01 * 2; return x; }');
assert.match(compiles(source('return 2 + 3 * 4;')).assembly, /MUL[\s\S]*ADD/);
assert.doesNotMatch(compiles(source('return 7;')).assembly, /LDI r0, 0/);
assert.match(compiles(source('return -1;')).assembly, /SUB/);
assert.match(compiles(i64('return -1;')).assembly, /SUB/);
compiles(source('if true { return 1; } else { return 2; }'));
compiles(source('if true { return 1; } else { if false { return 2; } else { return 3; } }'));
rejects(source('let x: u64 = 1;'), /reach its end without returning/);
rejects('fn main() -> u64 { let x: u64 = 1 return x; }', /expected ';'/);
rejects('fn main() -> u64 { let x: u64 = 1; x = 2 return x; }', /expected ';'/);
rejects('fn main() -> u64 { return 1 }', /expected ';'/);
rejects(source('if true { return 1; }'), /reach its end without returning/);
rejects(source('while true { return 1; }'), /reach its end without returning/);
rejects(source('return 1; return 2;'), /unreachable statement/);
rejects(source('if true { return 1; } else { return 2; } return 3;'), /unreachable statement/);
rejects(source('if true { return 1; } else { return 2; } let x: u64 = 3;'), /unreachable statement/);
rejects(source('while false { return 1; return 2; } return 3;'), /unreachable statement/);
compiles(source('while true { return 1; } return 2;'));
assert.match(compiles(source('return 20 - 6 - 2;')).assembly, /SUB/);
assert.match(compiles(source('let b: bool = !false; if b == true { return 1; } return 0;')).assembly, /XOR/);
compiles(i64('let a: i64 = 1; let b: i64 = 2; let c: bool = (a < b) == true; if c { return 1; } return 0;'));

assert.match(compiles(source('let a: u64 = 1; let b: u64 = 2; if a < b { return 1; } return 0;')).assembly, /BLTU/);
assert.match(compiles(i64('let a: i64 = 1; let b: i64 = 2; if a < b { return 1; } return 0;')).assembly, /BLT /);
assert.match(compiles(i64('let a: i64 = 9; let b: i64 = 2; return a / b;')).assembly, /DIVS/);
assert.match(compiles(source('let a: u64 = 9; let b: u64 = 2; return a / b;')).assembly, /DIVU/);
assert.match(compiles(source('let i: u64 = 0; while i < 4 { i = i + 1; } return i;')).assembly, /JMP while_start/);
assert.match(compiles(source('if true { return 1; } else { return 2; }')).assembly, /if_no/);

compiles(source('return 18446744073709551615;'));
rejects(source('return 18446744073709551616;'), /outside u64/);
compiles(i64('return 9223372036854775807;'));
rejects(i64('return 9223372036854775808;'), /outside i64/);
compiles(i64('return -9223372036854775808;'));
rejects(i64('return -9223372036854775809;'), /outside i64/);

compiles(source('let x: u64 = 1; if true { let x: u64 = 2; } return x;'));
const fifteen = Array.from({length: 15}, (_, i) => 'let v' + i + ': u64 = ' + i + ';').join(' ');
compiles(source(fifteen + ' return v14;'));
const sixteen = Array.from({length: 16}, (_, i) => 'let v' + i + ': u64 = ' + i + ';').join(' ');
rejects(source(sixteen + ' return v15;'), /maximum 15/);

const deep = '1 + ('.repeat(17) + '1' + ')'.repeat(17);
rejects(source('let x: u64 = ' + deep + '; return x;'), /temporary registers/);

rejects('fn main(u64 x) -> u64 { return 0; }');
rejects('fn other() -> u64 { return 0; }', /requires 'fn main'/);
rejects('fn main() -> u128 { return 0; }', /unknown type/);
rejects('fn main() -> u64 { return 1; } trailing');
rejects('fn main() -> u64 { let x: u64 = 1;');
rejects('fn main() -> u64 { /* never closed');
rejects('fn main() -> u64 { @ return 0; }');
rejects(source('let x: u64 = true; return x;'));
rejects(source('let x: u64 = 1; x = false; return x;'));
rejects(source('let x: u64 = 1; let y: i64 = x; return 0;'));
rejects(source('let x: u64 = 1; return x + true;'));
rejects(source('let x: bool = true; return x + x;'));
rejects(source('let x: u64 = 1; if x { return 1; } return 0;'));
rejects(source('return missing;'));
rejects(source('let x: u64 = 1; let x: u64 = 2; return x;'));
rejects(source('let true: u64 = 1; return 0;'), /reserved word/);
rejects(source('let if: u64 = 1; return 0;'), /reserved word/);

console.log('flow compiler tests: PASS');
