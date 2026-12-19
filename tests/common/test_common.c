#include "test_common.h"
#include <stdio.h>
#include <stddef.h>
int run_test(
    const char *name,
    MY64_CPU *cpu,
    uint64_t max_steps,
    uint8_t reg,
    uint64_t expected
)
{
    const char *validated_name = name ? name : "(unnamed test)";
    if (cpu == NULL || reg >= MY64_REGISTER_COUNT) {
        printf("[FAIL] %s: invalid CPU or register argument\n",
            validated_name);
        return 0;
    }
    if (!my64_cpu_run(cpu, max_steps)) {
        printf("[FAIL] %s: CPU error: %s\n",
                validated_name,
                cpu->error_message);
        return 0;
    }
    if (cpu->r[reg] != expected) {
        printf(
            "[FAIL] %s: R%u expected 0x%016llX, got 0x%016llX\n",
            validated_name,
            (unsigned int)reg,
            (unsigned long long)expected,
            (unsigned long long)cpu->r[reg]
        );
        return 0;
    }
    printf("[PASS] %s\n", validated_name);
    return 1;
}
int run_error_test(
    const char *name,
    MY64_CPU *cpu,
    uint64_t max_steps,
    int expected_error
)
{
    const char *validated_name = name ? name : "(unnamed test)";
    if (cpu == NULL) {
        printf("[FAIL] %s: CPU is NULL\n",
            validated_name);
        return 0;
    }

    if (my64_cpu_run(cpu, max_steps)) {
        printf("[FAIL] %s: expected error %d, but execution succeeded\n",
            validated_name,
            expected_error);
        return 0;
    }

    if (cpu->error != expected_error) {
        printf(
            "[FAIL] %s: expected error %d, got %d (%s)\n",
            validated_name,
            expected_error,
            cpu->error,
            cpu->error_message
        );
        return 0;
    }

    printf("[PASS] %s\n", validated_name);
    return 1;
}
int check_memory64(
    const char *name,
    MY64_CPU *cpu,
    uint64_t address,
    uint64_t expected
)
{
    unsigned int i;
    uint64_t actual = 0;
    const char *validated_name = name ? name : "(unnamed test)";
    if (cpu == NULL) {
        printf("[FAIL] %s: CPU is NULL\n",
            validated_name);
        return 0;
    }
    if (address > (uint64_t)MY64_MEMORY_SIZE ||
        (uint64_t)MY64_MEMORY_SIZE - address < sizeof(uint64_t)) {
        printf(
            "[FAIL] %s: memory address 0x%016llX is out of range\n",
            validated_name,
            (unsigned long long)address
        );
        return 0;
    }
    for (i = 0; i < 8; i++) {
        actual |=
            ((uint64_t)cpu->memory[address + i])
            << (i * 8);
    }
    if (actual != expected) {
        printf(
            "[FAIL] %s: expected 0x%016llX, got 0x%016llX\n",
            validated_name,
            (unsigned long long)expected,
            (unsigned long long)actual
        );
        return 0;
    }
    printf("[PASS] %s\n", validated_name);
    return 1;
}
test_group_result test_run_group(
    const char *group, const test_case *tests, size_t count)
{
    test_group_result result = { 0, 0 };
    size_t i;
    printf("[%s]\n", group);
    for (i = 0; i < count; ++i) {
        ++result.total;
        if (!tests[i].fn())
            ++result.failed;
    }
    printf("[%s] %u tests, %u failures.\n\n",
        group, result.total, result.failed);
    return result;
}
