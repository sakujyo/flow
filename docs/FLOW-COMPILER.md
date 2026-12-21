# flow compiler implementation

This document describes the current compiler implementation. It is
informational and does not define source-language semantics; those belong in
[FLOW-LANGUAGE.md](FLOW-LANGUAGE.md).

## Compilation pipeline

```
flow source
  -> lexer
  -> recursive-descent statement parser
       + Pratt expression parser
  -> structural control-flow analysis
  -> type checking and register-based code generation
  -> MY64 assembly
  -> JavaScript assembler
  -> machine-code bytes
```

The parser is hand-written and has no parser-generator or runtime dependency.
Statement parsing uses recursive descent. Expression parsing uses a Pratt
parser with a compact precedence table.

## Current implementation limits

- Exactly one parameterless `main` function is accepted.
- Supported source types are `u64`, `i64`, and `bool`.
- Locals are assigned to MY64 registers r1-r15.
- Expression temporaries use r16-r31.
- There is no register spilling. A program that exceeds the available local
  or temporary registers is rejected.
- Function calls, parameters, arrays, pointers, and source-level memory access
  are not implemented.
- There is no function-call ABI yet. An ABI must be designed before adding
  calls; it will need argument/return locations, register preservation,
  stack discipline, and alignment rules.

These register assignments and limits are compiler implementation details,
not guarantees that FLOW source programs can rely on.

## Current lowering behavior

The compiler emits MY64 assembly and passes it to the existing JavaScript
assembler. It does not execute the program.

- Integer arithmetic lowers to MY64 arithmetic instructions.
- Signed and unsigned division lower to `DIVS` and `DIVU`, respectively.
- Signed and unsigned ordering comparisons select the corresponding MY64
  branch instructions.
- A source `return` moves its value to r0 and emits `HALT` for this
  single-function executable model.
- The compiler does not append an implicit return sequence.
- A structural analysis pass runs before code generation. It tracks whether
  each statement can fall through; it is intentionally conservative and does
  not perform constant-condition analysis or construct a full control-flow
  graph.

The lowering choices above describe the current backend. They must not be
used as substitutes for language-level definitions.

## Error boundaries

`FlowError` represents compile-time failures such as lexical, syntax, name,
type, and structural control-flow errors.

Execution failures are reported by the MY64 runtime. The compiler only emits
instructions; it does not convert runtime traps into `FlowError`. The current
WASM execution tests cover successful programs and representative runtime
division errors.

## Tests

Run the compiler unit tests:

```sh
node test-flow-compiler.js
```

Run compiled programs through the WebAssembly emulator:

```sh
node test-flow-wasm.js my64.wasm
node flowc.js examples/sum.flow examples/sum.asm
node run-asm.js my64.wasm examples/sum.asm --result r0
```

The last command should halt normally and report `r0: 55` for the example.
