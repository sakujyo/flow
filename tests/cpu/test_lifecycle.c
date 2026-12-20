#include "../../isa.h"
#include "../common/test_common.h"
#include <stdio.h>

static int test_init_clears_all_state(void)
{
    MY64_CPU cpu;
    size_t i;

    for (i = 0; i < sizeof(cpu); i++)
        ((uint8_t *)&cpu)[i] = 0xA5;

    my64_cpu_init(&cpu);

    if (cpu.pc != 0 || cpu.sp != MY64_MEMORY_SIZE ||
        cpu.halted != 0 || cpu.error != MY64_ERROR_NONE ||
        cpu.error_message[0] != '\0') {
        printf("[FAIL] init state fields\n");
        return 0;
    }
    for (i = 0; i < MY64_REGISTER_COUNT; i++) {
        if (cpu.r[i] != 0) {
            printf("[FAIL] init register %u\n", (unsigned int)i);
            return 0;
        }
    }
    for (i = 0; i < MY64_MEMORY_SIZE; i++) {
        if (cpu.memory[i] != 0) {
            printf("[FAIL] init memory byte %u\n", (unsigned int)i);
            return 0;
        }
    }
    printf("[PASS] init clears all state\n");
    return 1;
}

static int test_reset_preserves_memory_and_clears_execution_state(void)
{
    MY64_CPU cpu;
    unsigned int i;

    my64_cpu_init(&cpu);
    for (i = 0; i < MY64_MEMORY_SIZE; i++)
        cpu.memory[i] = (uint8_t)(i * 37u + 11u);
    for (i = 0; i < MY64_REGISTER_COUNT; i++)
        cpu.r[i] = (uint64_t)i + 1;
    cpu.pc = 24;
    cpu.sp = 128;
    cpu.halted = 1;
    cpu.error = MY64_ERROR_MEMORY;
    cpu.error_message[0] = 'x';
    cpu.error_message[1] = '\0';

    my64_cpu_reset(&cpu);

    if (cpu.pc != 0 || cpu.sp != MY64_MEMORY_SIZE ||
        cpu.halted != 0 || cpu.error != MY64_ERROR_NONE ||
        cpu.error_message[0] != '\0') {
        printf("[FAIL] reset state fields\n");
        return 0;
    }
    for (i = 0; i < MY64_REGISTER_COUNT; i++) {
        if (cpu.r[i] != 0) {
            printf("[FAIL] reset register %u\n", i);
            return 0;
        }
    }
    for (i = 0; i < MY64_MEMORY_SIZE; i++) {
        if (cpu.memory[i] != (uint8_t)(i * 37u + 11u)) {
            printf("[FAIL] reset changed memory byte %u\n", i);
            return 0;
        }
    }
    printf("[PASS] reset preserves memory and clears execution state\n");
    return 1;
}

test_group_result test_cpu_lifecycle_group(void)
{
    static const test_case tests[] = {
        TEST_CASE(test_init_clears_all_state),
        TEST_CASE(test_reset_preserves_memory_and_clears_execution_state)
    };
    return test_run_group("CPU LIFECYCLE", tests, TEST_COUNT(tests));
}
