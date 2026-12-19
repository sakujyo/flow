#include "test_asm.h"
#include <stddef.h>
uint64_t test_encode(
    uint8_t opcode,
    uint8_t rd,
    uint8_t ra,
    uint8_t rb,
    uint32_t immediate
)
{
    return
        (uint64_t)opcode |
        ((uint64_t)rd << 8) |
        ((uint64_t)ra << 16) |
        ((uint64_t)rb << 24) |
        ((uint64_t)immediate << 32);
}
int test_emit64(
    MY64_CPU *cpu,
    uint64_t address,
    uint64_t value
)
{
    unsigned int i;
    if (cpu == NULL ||
        address > (uint64_t)MY64_MEMORY_SIZE ||
        (uint64_t)MY64_MEMORY_SIZE - address < MY64_INSN_SIZE) {
        return 0;
    }
    for (i = 0; i < MY64_INSN_SIZE; i++) {
        cpu->memory[address + i] =
            (uint8_t)(value >> (i * 8));
    }
    return 1;
}
int test_emit128(
    MY64_CPU *cpu,
    uint64_t address,
    uint64_t value0,
    uint64_t value1
)
{
    if (cpu == NULL ||
        address > (uint64_t)MY64_MEMORY_SIZE ||
        (uint64_t)MY64_MEMORY_SIZE - address < MY64_EXT_INSN_SIZE) {
        return 0;
    }
    /* The complete 16-byte range is validated before either write. */
    if (!test_emit64(cpu, address, value0))
        return 0;
    return test_emit64(cpu, address + MY64_INSN_SIZE, value1);
}
int test_emit_ldi64(
    MY64_CPU *cpu,
    uint64_t address,
    uint8_t rd,
    uint64_t value
)
{
    return test_emit128(
        cpu,
        address,
        test_encode(MY64_OP_LDI64, rd, 0, 0, 0),
        value
    );
}
