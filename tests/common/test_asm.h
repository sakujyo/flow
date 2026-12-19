#ifndef TEST_ASM_H
#define TEST_ASM_H
#include "../../isa.h"
#include <stdint.h>
uint64_t test_encode(
    uint8_t opcode,
    uint8_t rd,
    uint8_t ra,
    uint8_t rb,
    uint32_t immediate
);
int test_emit64(
    MY64_CPU *cpu,
    uint64_t address,
    uint64_t value
);
int test_emit128(
    MY64_CPU *cpu,
    uint64_t address,
    uint64_t value0,
    uint64_t value1
);
int test_emit_ldi64(
    MY64_CPU *cpu,
    uint64_t address,
    uint8_t rd,
    uint64_t value
);
/* These macros are for int-returning test functions. */
#define TEST_EMIT64(cpu_, address_, value_) \
    do { \
        if (!test_emit64((cpu_), (address_), (value_))) \
            return 0; \
    } while (0)
#define TEST_EMIT128(cpu_, address_, value0_, value1_) \
    do { \
        if (!test_emit128((cpu_), (address_), (value0_), (value1_))) \
            return 0; \
    } while (0)
#define TEST_EMIT_LDI64(cpu_, address_, rd_, value_) \
    do { \
        if (!test_emit_ldi64((cpu_), (address_), (rd_), (value_))) \
            return 0; \
    } while (0)
#endif
