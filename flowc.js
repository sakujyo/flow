'use strict';

const fs = require('node:fs');
const { compile } = require('./flow-compiler');

function main(args) {
  if (args.length < 1 || args.length > 2) {
    process.stderr.write('Usage: node flowc.js input.flow [output.asm]\n');
    return 2;
  }
  try {
    const source = fs.readFileSync(args[0], 'utf8');
    const result = compile(source);
    if (args[1]) fs.writeFileSync(args[1], result.assembly);
    else process.stdout.write(result.assembly);
    return 0;
  } catch (error) {
    process.stderr.write(error.message + '\n');
    return 1;
  }
}

process.exitCode = main(process.argv.slice(2));
