'use strict';

const assert = require('node:assert/strict');
const { assemble } = require('./assembler');

function words(bytes) {
  const view = new DataView(bytes.buffer, bytes.byteOffset, bytes.byteLength);
  const result = [];
  for (let i = 0; i < bytes.length; i += 8) result.push(view.getBigUint64(i, true));
  return result;
}

// Basic encoding, zero-extension bit pattern, and LDI64's second word.
{
  const bytes = assemble('LDI r1, 7\nLDI64 r2, 0x123456789abcdef0\nADD r3, r1, r2\nHALT');
  assert.equal(bytes.length, 40);
  const w = words(bytes);
  assert.equal(w[0], 0x0000000700000102n);
  assert.equal(w[1], 0x00000000000002c0n);
  assert.equal(w[2], 0x123456789abcdef0n);
  assert.equal(w[3], 0x0000000002010320n);
  assert.equal(w[4], 0x0000000000000071n);
}

// Branch displacement is relative to the address after the whole instruction.
{
  const bytes = assemble('BEQ r1, r2, done\nLDI64 r3, 1\ndone:\nHALT');
  const w = words(bytes);
  assert.equal(Number((w[0] >> 32n) & 0xffffffffn), 2);
}

// Nonzero origin does not alter returned buffer offsets, but does affect labels equally.
{
  const bytes = assemble('JMP end\nNOP\nend: HALT', { origin: 0x100 });
  assert.equal(Number((words(bytes)[0] >> 32n) & 0xffffffffn), 1);
}

assert.throws(() => assemble('LDI r32, 1'), /register out of range/);
assert.throws(() => assemble('BOGUS'), /unknown instruction/);
assert.throws(() => assemble('JMP missing'), /unknown label/);
assert.throws(() => assemble('LDI r1, 0x100000000'), /does not fit in 32 bits/);

console.log('Assembler tests: PASS');
