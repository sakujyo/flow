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
