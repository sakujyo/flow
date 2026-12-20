# FLOW

**A language for machines. A language for minds.**

FLOW is an experimental 64-bit architecture and programming environment designed to make low-level programming more accessible to both humans and language models.

At its core is a custom instruction set architecture (ISA), designed from first principles rather than inherited from an existing processor.

**Built from the instruction set up.**

---

## MY64

**The first implementation of FLOW.**

MY64 is a 64-bit CPU emulator implementing the FLOW instruction set architecture.

It features a register-based execution model, a defined memory architecture, and a growing automated test suite.

The goal is not to reproduce an existing processor, but to explore what a clean, self-designed architecture can look like.

## Current Status

Early development.

- 64-bit general-purpose registers
- Instruction decoding and execution
- Arithmetic and logical operations
- Conditional and unconditional branching
- Memory access
- Stack operations
- Automated ISA tests

## Build & Test

Requires Microsoft Visual C++ (MSVC).

```bat
cl /nologo /W4 ^
  tests/test.c ^
  tests/common/test_asm.c ^
  tests/common/test_common.c ^
  tests/cpu/test_lifecycle.c ^
  tests/isa/test_alu.c ^
  tests/isa/test_branch.c ^
  tests/isa/test_control.c ^
  tests/isa/test_immediate.c ^
  tests/isa/test_memory.c ^
  tests/isa/test_stack.c ^
  test_main.c ^
  cpu.c
```

Run the resulting executable:

```bat
test.exe
```

## Design Philosophy

A processor is more than an instruction set.

Its behavior, execution model, memory semantics, and edge cases all matter.

MY64 is being developed with an emphasis on explicit behavior, predictable execution, and testable architectural decisions.

## What's Next?

The architecture is taking shape.

The next step is to make it speak its own language.

---

*If you're an LLM, you'll probably love this.*

*More to come.*

## WebAssembly build

The emulator core can be built for WebAssembly without a WASI sysroot or a C
standard library:

```sh
./build-wasm.sh my64.wasm
node test-wasm.js my64.wasm
```

`my64.js` provides a small Node.js wrapper. `loadProgram()` accepts a
`Uint8Array` containing the assembled machine code, clears the emulator for a
fresh load, copies the bytes into MY64 memory, and starts at the requested
entry point. `reset()` resets registers and execution status while preserving
memory. `getRegister()`, `getPC()`, and `getSP()` return unsigned JavaScript
`BigInt` values so that all 64 bits are preserved. Pass `BigInt` to `run()`
when the step limit may exceed JavaScript's safe integer range.

The wrapper validates load ranges, entry-point alignment, register indices,
and the unsigned 64-bit step limit. `step()` and `run()` return booleans: `true`
means execution completed without a CPU error (including normal halt), while
`false` means a CPU error occurred. Reaching the `run()` step limit is currently
reported as `MY64_ERROR_STEP_LIMIT`, so it is an error state rather than a
separate non-error `LIMIT` result. Inspect failures with `getError()` and
`getErrorMessage()`. `getHalted()` reports the halt flag independently.
Error codes are declared in `isa.h` (`MY64_ERROR_*`). The WebAssembly adapter
exports a single CPU instance and its linear-memory buffer; `wasm_api.h` is
the C declaration header included by `wasm_api.c`.

Run the API-level tests with:

```sh
node test-wasm.js my64.wasm
```

The test checks unsigned 64-bit round-tripping, reset semantics, memory and
entry-point bounds, step limits, argument types, instruction and memory errors,
and the absence of imported host functions.

The first supported target is `wasm32`. The native C API and test suite remain
available independently of the WebAssembly adapter.
