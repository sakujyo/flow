#include "../../isa.h"
#include "../common/test_asm.h"
#include "../common/test_common.h"
#include <stdint.h>
#include <stdio.h>
typedef enum {
    MEMORY_CASE_LOAD,
    MEMORY_CASE_STORE,
    MEMORY_CASE_LOAD_ERROR,
    MEMORY_CASE_STORE_ERROR,
    MEMORY_CASE_ROUNDTRIP
} memory_case_kind;
typedef struct {
    const char *name;
    memory_case_kind kind;
    uint64_t base;
    uint32_t offset;
    uint64_t value;
    uint64_t memory_address;
    int expected_error;
} memory_case;
static int run_memory_case(const memory_case *test)
{
    MY64_CPU cpu;
    my64_cpu_init(&cpu);
    switch (test->kind) {
    case MEMORY_CASE_LOAD:
        TEST_EMIT64(&cpu, test->memory_address, test->value);
        TEST_EMIT_LDI64(&cpu, 0, 1, test->base);
        TEST_EMIT64(&cpu, 16,
            test_encode(MY64_OP_LOAD, 2, 1, 0, test->offset));
        TEST_EMIT64(&cpu, 24,
            test_encode(MY64_OP_HALT, 0, 0, 0, 0));
        return run_test(test->name, &cpu, 100, 2, test->value);
    case MEMORY_CASE_STORE:
        TEST_EMIT_LDI64(&cpu, 0, 1, test->value);
        TEST_EMIT_LDI64(&cpu, 16, 2, test->base);
        TEST_EMIT64(&cpu, 32,
            test_encode(MY64_OP_STORE, 1, 2, 0, test->offset));
        TEST_EMIT64(&cpu, 40,
            test_encode(MY64_OP_HALT, 0, 0, 0, 0));
        if (!my64_cpu_run(&cpu, 100)) {
            printf("[FAIL] %s: %s\n", test->name, cpu.error_message);
            return 0;
        }
        return check_memory64(
            test->name, &cpu, test->memory_address, test->value);
    case MEMORY_CASE_LOAD_ERROR:
        TEST_EMIT_LDI64(&cpu, 0, 1, test->base);
        TEST_EMIT64(&cpu, 16,
            test_encode(MY64_OP_LOAD, 2, 1, 0, test->offset));
        TEST_EMIT64(&cpu, 24,
            test_encode(MY64_OP_HALT, 0, 0, 0, 0));
        return run_error_test(
            test->name, &cpu, 100, test->expected_error);
    case MEMORY_CASE_STORE_ERROR:
        TEST_EMIT_LDI64(&cpu, 0, 1, test->value);
        TEST_EMIT_LDI64(&cpu, 16, 2, test->base);
        TEST_EMIT64(&cpu, 32,
            test_encode(MY64_OP_STORE, 1, 2, 0, test->offset));
        TEST_EMIT64(&cpu, 40,
            test_encode(MY64_OP_HALT, 0, 0, 0, 0));
        return run_error_test(
            test->name, &cpu, 100, test->expected_error);
    case MEMORY_CASE_ROUNDTRIP:
        TEST_EMIT_LDI64(&cpu, 0, 1, test->value);
        TEST_EMIT_LDI64(&cpu, 16, 2, test->base);
        TEST_EMIT64(&cpu, 32,
            test_encode(MY64_OP_STORE, 1, 2, 0, 0));
        TEST_EMIT64(&cpu, 40,
            test_encode(MY64_OP_LOAD, 3, 2, 0, 0));
        TEST_EMIT64(&cpu, 48,
            test_encode(MY64_OP_HALT, 0, 0, 0, 0));
        return run_test(test->name, &cpu, 100, 3, test->value);
    default:
        printf("[FAIL] %s: unknown memory test kind\n", test->name);
        return 0;
    }
}

static int memory64_matches(
    const MY64_CPU *cpu,
    uint64_t address,
    uint64_t expected)
{
    unsigned int i;
    uint64_t actual = 0;
    for (i = 0; i < 8; ++i)
        actual |= (uint64_t)cpu->memory[address + i] << (i * 8);
    return actual == expected;
}
static int test_load_error_preserves_destination(void)
{
    MY64_CPU cpu;
    const uint64_t expected = UINT64_C(0xA1A2A3A4A5A6A7A8);
    my64_cpu_init(&cpu);
    cpu.r[1] = UINT64_C(0x1001);
    cpu.r[2] = expected;
    TEST_EMIT64(&cpu, 0,
        test_encode(MY64_OP_LOAD, 2, 1, 0, 0));
    if (my64_cpu_run(&cpu, 100) || cpu.error != MY64_ERROR_ALIGNMENT) {
        printf("[FAIL] LOAD error preserves destination: expected error MY64_ERROR_ALIGNMENT, got %d (%s)\n",
            cpu.error, cpu.error_message);
        return 0;
    }
    if (cpu.r[2] != expected || cpu.pc != 8) {
        printf("[FAIL] LOAD error state was modified\n");
        return 0;
    }
    printf("[PASS] LOAD error preserves destination\n");
    return 1;
}
static int test_store_error_preserves_memory(void)
{
    MY64_CPU cpu;
    const uint64_t expected = UINT64_C(0x1122334455667788);
    my64_cpu_init(&cpu);
    cpu.r[1] = UINT64_C(0x1001);
    cpu.r[2] = UINT64_C(0xFFEEDDCCBBAA0099);
    TEST_EMIT64(&cpu, 0,
        test_encode(MY64_OP_STORE, 2, 1, 0, 0));
    TEST_EMIT64(&cpu, UINT64_C(0x1000), expected);
    if (my64_cpu_run(&cpu, 100) || cpu.error != MY64_ERROR_ALIGNMENT) {
        printf("[FAIL] STORE error preserves memory: expected error MY64_ERROR_ALIGNMENT, got %d (%s)\n",
            cpu.error, cpu.error_message);
        return 0;
    }
    if (cpu.pc != 8 || !memory64_matches(
            &cpu, UINT64_C(0x1000), expected)) {
        printf("[FAIL] STORE error state was modified\n");
        return 0;
    }
    printf("[PASS] STORE error preserves memory\n");
    return 1;
}

/* The sole source of memory test names, inputs, and expected results. */
static const memory_case memory_cases[] = {
    { "LOAD64 normal", MEMORY_CASE_LOAD,
      UINT64_C(0x1000), 0, UINT64_C(0x123456789ABCDEF0),
      UINT64_C(0x1000), MY64_ERROR_NONE },
    { "STORE memory address 0", MEMORY_CASE_STORE,
      0, 0, UINT64_C(0x123456789ABCDEF0), 0, MY64_ERROR_NONE },
    { "LOAD64 last aligned address", MEMORY_CASE_LOAD,
      (uint64_t)MY64_MEMORY_SIZE - 8, 0,
      UINT64_C(0xFEDCBA9876543210),
      (uint64_t)MY64_MEMORY_SIZE - 8, MY64_ERROR_NONE },
    { "STORE64 last aligned address", MEMORY_CASE_STORE,
      (uint64_t)MY64_MEMORY_SIZE - 8, 0,
      UINT64_C(0xFEDCBA9876543210),
      (uint64_t)MY64_MEMORY_SIZE - 8, MY64_ERROR_NONE },
    { "LOAD64 out of range", MEMORY_CASE_LOAD_ERROR,
      ((uint64_t)MY64_MEMORY_SIZE + 7) & ~UINT64_C(7),
      0, 0, 0, MY64_ERROR_MEMORY },
    { "STORE64 out of range", MEMORY_CASE_STORE_ERROR,
      ((uint64_t)MY64_MEMORY_SIZE + 7) & ~UINT64_C(7),
      0, UINT64_C(0x123456789ABCDEF0), 0, MY64_ERROR_MEMORY },
    { "LOAD64 unaligned", MEMORY_CASE_LOAD_ERROR,
      1, 0, 0, 0, MY64_ERROR_ALIGNMENT },
    { "STORE64 unaligned", MEMORY_CASE_STORE_ERROR,
      1, 0, UINT64_C(0x123456789ABCDEF0), 0,
      MY64_ERROR_ALIGNMENT },
    { "STORE -> LOAD roundtrip", MEMORY_CASE_ROUNDTRIP,
      UINT64_C(0x1000), 0, UINT64_C(0xDEADBEEF12345678),
      0, MY64_ERROR_NONE },
    { "LOAD64 negative offset", MEMORY_CASE_LOAD,
      UINT64_C(0x1008), UINT32_C(0xFFFFFFF8),
      UINT64_C(0x123456789ABCDEF0), UINT64_C(0x1000),
      MY64_ERROR_NONE },
    { "STORE64 negative offset", MEMORY_CASE_STORE,
      UINT64_C(0x1008), UINT32_C(0xFFFFFFF8),
      UINT64_C(0xFEDCBA9876543210), UINT64_C(0x1000),
      MY64_ERROR_NONE },
    { "LOAD64 address overflow", MEMORY_CASE_LOAD_ERROR,
      UINT64_MAX, 1, 0, 0, MY64_ERROR_MEMORY },
    { "LOAD64 address underflow", MEMORY_CASE_LOAD_ERROR,
      0, UINT32_C(0xFFFFFFF8), 0, 0, MY64_ERROR_MEMORY },
    { "STORE64 address overflow", MEMORY_CASE_STORE_ERROR,
      UINT64_MAX, 1, UINT64_C(0x12345678), 0, MY64_ERROR_MEMORY },
    { "STORE64 address underflow", MEMORY_CASE_STORE_ERROR,
        0, UINT32_C(0xFFFFFFF8),
        UINT64_C(0x12345678), 0, MY64_ERROR_MEMORY },
};
test_group_result test_memory_group(void)
{
    test_group_result result = { 0, 0 };
    size_t i;
    printf("[MEMORY]\n");
    for (i = 0; i < TEST_COUNT(memory_cases); ++i) {
        ++result.total;
        if (!run_memory_case(&memory_cases[i]))
            ++result.failed;
    }
    ++result.total;
    if (!test_load_error_preserves_destination())
        ++result.failed;
    ++result.total;
    if (!test_store_error_preserves_memory())
        ++result.failed;
    printf("[MEMORY] %u tests, %u failures.\n\n",
        result.total, result.failed);
    return result;
}
