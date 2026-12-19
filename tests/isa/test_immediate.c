#include "../../isa.h"
#include "../common/test_asm.h"
#include "../common/test_common.h"
#include <stdint.h>
#include <stdio.h>
typedef struct {
    const char *name;
    uint64_t value;
    int is_64bit;
} immediate_case;
static int test_ldi_value(const char *name, uint32_t immediate)
{
    MY64_CPU cpu;
    my64_cpu_init(&cpu);
    TEST_EMIT64(&cpu, 0,
        test_encode(MY64_OP_LDI, 1, 0, 0, immediate));
    TEST_EMIT64(&cpu, 8,
        test_encode(MY64_OP_HALT, 0, 0, 0, 0));
    return run_test(name, &cpu, 100, 1, (uint64_t)immediate);
}
static int test_ldi64_value(const char *name, uint64_t value)
{
    MY64_CPU cpu;
    my64_cpu_init(&cpu);
    TEST_EMIT128(&cpu, 0,
        test_encode(MY64_OP_LDI64, 1, 0, 0, 0),
        value);
    TEST_EMIT64(&cpu, 16,
        test_encode(MY64_OP_HALT, 0, 0, 0, 0));
    return run_test(name, &cpu, 100, 1, value);
}
static int run_immediate_case(const immediate_case *test)
{
    return test->is_64bit
        ? test_ldi64_value(test->name, test->value)
        : test_ldi_value(test->name, (uint32_t)test->value);
}
/* The sole source of immediate test names, values, and widths. */
static const immediate_case immediate_cases[] = {
    { "LDI 0x00000000", UINT32_C(0x00000000), 0 },
    { "LDI 0x00000001", UINT32_C(0x00000001), 0 },
    { "LDI 0x7FFFFFFF", UINT32_C(0x7FFFFFFF), 0 },
    { "LDI zero extends 0x80000000", UINT32_C(0x80000000), 0 },
    { "LDI zero extends 0xFFFFFFFF", UINT32_MAX, 0 },
    { "LDI64 0x0000000000000000", UINT64_C(0), 1 },
    { "LDI64 0x0000000000000001", UINT64_C(1), 1 },
    { "LDI64 0xFFFFFFFFFFFFFFFF", UINT64_MAX, 1 },
    { "LDI64 0x8000000000000000", UINT64_C(0x8000000000000000), 1 },
    { "LDI64 0x7FFFFFFFFFFFFFFF", UINT64_C(0x7FFFFFFFFFFFFFFF), 1 },
};
test_group_result test_immediate_group(void)
{
    test_group_result result = { 0, 0 };
    size_t i;
    printf("[IMMEDIATE]\n");
    for (i = 0; i < TEST_COUNT(immediate_cases); ++i) {
        ++result.total;
        if (!run_immediate_case(&immediate_cases[i]))
            ++result.failed;
    }
    printf("[IMMEDIATE] %u tests, %u failures.\n\n",
        result.total, result.failed);
    return result;
}
