# MY64 ISA Quick Reference

> Compact, implementation-aligned reference for LLM-assisted MY64 programming.
> This document describes the current implementation, not a promise of future compatibility.

## 1. Machine model

- Word size: 64 bits.
- General-purpose registers: `r0`–`r31` (32 registers, all writable).
- Registers, PC, and SP are unsigned 64-bit values.
- There are no condition-code flags and no implicit zero register.
- PC is a byte address.
- Memory: 65,536 bytes, byte-addressed, little-endian.
- 64-bit memory accesses require 8-byte alignment.
- Stack grows downward; initial SP is 65,536.
- Memory is shared by code, data, and stack. There is no hardware-enforced stack/data separation.

All 64-bit arithmetic results wrap modulo \(2^{64}\), except operations that explicitly report an error.

## 2. Instruction encoding

Instructions are stored little-endian.

A standard instruction is 8 bytes (one 64-bit word):

| Bits | Field |
|---|---|
| 0–7 | opcode |
| 8–15 | rd |
| 16–23 | ra |
| 24–31 | rb |
| 32–63 | immediate (32 bits) |

The fields are interpreted according to the opcode. Unused fields are ignored; they do not need to be zero.

### Instruction length

- Opcodes `0x00`–`0xBF`: 8-byte instruction length.
- `LDI64` (`0xC0`): 16-byte instruction; the second 8-byte word contains the full immediate.
- `0xC1`–`0xFF`: unknown instruction length; execution reports `UNKNOWN_INSN_LENGTH`.
- An unassigned opcode in `0x00`–`0xBF` has a known 8-byte length but is an invalid opcode; execution reports `BAD_OPCODE`.

For `LDI64 rd, imm64`, `rd` is in the first word and the immediate is the following 64-bit little-endian word.

## 3. Operand and value conventions

- Register values are 64-bit bit patterns.
- Unsigned operations interpret them as values in \([0, 2^{64}-1]\).
- Signed operations interpret the same bits as two's-complement signed 64-bit integers.
- A 32-bit signed immediate is sign-extended when used as a signed offset or displacement.
- `LDI rd, imm32` **zero-extends** the 32-bit immediate to 64 bits. It does not sign-extend negative literals.
- `LDI64 rd, imm64` loads all 64 immediate bits unchanged.

## 4. Instruction set

Notation: `rd`, `ra`, and `rb` are registers. `simm32` is a signed 32-bit immediate. `label` is an assembler label.

### Data movement and memory

| Opcode | Assembly form | Effect |
|---|---|---|
| `00` | `NOP` | No operation. |
| `01` | `MOV rd, ra` | `rd = ra`. |
| `02` | `LDI rd, imm32` | `rd = zero_extend_64(imm32_bits)`. |
| `C0` | `LDI64 rd, imm64` | `rd = following_64_bit_word`. |
| `03` | `LOAD rd, ra, simm32` | Load 64 bits from address `ra + sign_extend(simm32)` into `rd`. |
| `07` | `STORE rd, ra, simm32` | Store the 64-bit value in `rd` at address `ra + sign_extend(simm32)`. |

LOAD/STORE use byte offsets. Effective addresses must be 8-byte aligned, and the entire 8-byte access must be inside memory.

### Stack

| Opcode | Assembly form | Effect |
|---|---|---|
| `08` | `PUSH rd` | `SP -= 8`; store `rd` at `[SP]`. |
| `09` | `POP rd` | Load `[SP]` into `rd`; `SP += 8`. |
| `0A` | `ADJSP simm32` | Adjust SP by signed byte count. |

For ADJSP, a negative value allocates stack space (decreases SP); a positive value releases it (increases SP). The adjustment must be a multiple of 8. SP must remain within `0..65536` and 8-byte aligned.

### Integer arithmetic

All results are 64-bit bit patterns.

| Opcode | Assembly form | Effect |
|---|---|---|
| `20` | `ADD rd, ra, rb` | `rd = ra + rb` (modulo \(2^{64}\)). |
| `21` | `SUB rd, ra, rb` | `rd = ra - rb` (modulo \(2^{64}\)). |
| `22` | `MUL rd, ra, rb` | `rd = ra * rb` (low 64 bits). |
| `23` | `DIVU rd, ra, rb` | Unsigned integer division. |
| `24` | `DIVS rd, ra, rb` | Signed two's-complement division, truncating toward zero. |

Division by zero reports `DIV_ZERO`. Signed division of INT64_MIN by -1 reports `DIV_OVERFLOW`.

### Bitwise operations

| Opcode | Assembly form | Effect |
|---|---|---|
| `40` | `AND rd, ra, rb` | Bitwise AND. |
| `41` | `OR rd, ra, rb` | Bitwise OR. |
| `42` | `XOR rd, ra, rb` | Bitwise XOR. |
| `43` | `NOT rd, ra` | Bitwise complement. |

### Shifts

| Opcode | Assembly form | Effect |
|---|---|---|
| `50` | `SHL rd, ra, rb` | Logical left shift. |
| `51` | `SHR rd, ra, rb` | Logical right shift (zero-fill). |
| `52` | `SAR rd, ra, rb` | Arithmetic right shift (sign-fill). |

The shift amount is `rb & 63`; only the low 6 bits are used.

### Conditional branches

Form: `MNEMONIC ra, rb, label`.

The comparison is between `ra` and `rb`. Signed comparisons use two's-complement interpretation; unsigned comparisons use the full unsigned values.

| Opcode | Mnemonic | Condition |
|---|---|---|
| `60` | `BEQ` | `ra == rb` |
| `61` | `BNE` | `ra != rb` |
| `62` | `BLT` | signed `ra < rb` |
| `63` | `BGT` | signed `ra > rb` |
| `64` | `BLE` | signed `ra <= rb` |
| `65` | `BGE` | signed `ra >= rb` |
| `66` | `BLTU` | unsigned `ra < rb` |
| `67` | `BGTU` | unsigned `ra > rb` |
| `68` | `BLEU` | unsigned `ra <= rb` |
| `69` | `BGEU` | unsigned `ra >= rb` |

### Control flow

| Opcode | Assembly form | Effect |
|---|---|---|
| `70` | `JMP label` | Unconditional PC-relative jump. |
| `71` | `HALT` | Halt execution. |
| `72` | `CALL label` | Push return address, then jump. |
| `73` | `RET` | Pop and jump to return address. |

### Branch and call displacement

For JMP, CALL, and conditional branches:

```text
target = next_pc + sign_extend(simm32) * 8
```

- `next_pc` is the byte address immediately after the branch/call instruction.
- Displacement is measured in 8-byte instruction units, not bytes.
- A taken target must be 8-byte aligned and in `0..65536`.
- A conditional branch with a false condition does not validate or use its target.
- CALL pushes `next_pc` as a 64-bit return address at `SP - 8`, then updates SP and PC.
- RET reads the return address at `[SP]`, validates it, then increments SP by 8 and sets PC.

## 5. PC, termination, and execution

- Instructions are fetched from the current PC; PC advances by the instruction length before execution.
- `HALT` sets the halted state.
- Reaching PC = 65,536 is also normal termination (one-past-end of memory).
- The valid one-past-end PC is exactly 65,536; it is not a valid instruction fetch address.
- `my64_cpu_run(max_steps)` stops on HALT, normal end-of-memory, CPU error, or step limit.
- Exceeding the step limit reports `STEP_LIMIT` (an error state).

## 6. Error codes

| Code | Name | Meaning |
|---:|---|---|
| 0 | `NONE` | No error. |
| 1 | `BAD_OPCODE` | Unassigned opcode with known 8-byte length. |
| 2 | `BAD_REGISTER` | A register field used by the instruction is outside `r0..r31`. |
| 3 | `MEMORY` | Invalid memory/stack access or address calculation overflow/underflow. |
| 4 | `DIV_ZERO` | Division by zero. |
| 5 | `DIV_OVERFLOW` | Signed division overflow (INT64_MIN / -1). |
| 6 | `ALIGNMENT` | Misaligned PC, memory access, SP, or ADJSP amount. |
| 7 | `PC_RANGE` | Invalid instruction PC, branch target, extended instruction range, or return address. |
| 8 | `STEP_LIMIT` | Maximum instruction count exceeded. |
| 9 | `UNKNOWN_INSN_LENGTH` | Opcode is in `0xC1..0xFF`; instruction length cannot be decoded. |

## 7. Assembler syntax

The current JavaScript assembler accepts:

- One instruction per line; labels may be alone or before an instruction.
- Register names `r0` through `r31` (case-insensitive).
- Comma-separated operands.
- Decimal, hexadecimal (`0x`), binary (`0b`), and underscore-separated integer literals.
- `;` and `//` line comments.
- Labels beginning with a letter, underscore, dot, or dollar sign.
- Branch labels are resolved by the assembler using the displacement rule above.
- `LDI64` occupies 16 bytes; all other currently supported instructions occupy 8 bytes.

Examples:

```asm
; r3 = 12
LDI r1, 7
LDI r2, 5
ADD r3, r1, r2
HALT
```

```asm
; Sum 1..5 into r3
LDI r1, 1
LDI r2, 6
LDI r3, 0
loop:
ADD r3, r3, r1
LDI r4, 1
ADD r1, r1, r4
BLT r1, r2, loop
HALT
```

## 8. Important non-features / avoid assumptions

- No flags, interrupts, I/O devices, privilege levels, or system-call instruction are currently defined.
- No implicit register is constant zero.
- No byte/halfword load or store instructions are currently defined; LOAD/STORE access 64 bits.
- Do not assume x86, ARM, RISC-V, or another ISA's operand order, immediate extension, flags, calling convention, or instruction semantics.
- The instruction set and assembler are still evolving; check the implementation when behavior is not specified here.
