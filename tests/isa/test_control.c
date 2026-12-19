#include "../../isa.h"
#include "../common/test_asm.h"
#include "../common/test_common.h"
#include <stdint.h>
#include <stdio.h>

static int run_error_test_at_pc(
    const char *name,
    MY64_CPU *cpu,
    uint64_t max_steps,
    int expected_error,
    uint64_t expected_pc)
{
    if (my64_cpu_run(cpu, max_steps)) {
        printf("[FAIL] %s: expected error\n", name);
        return 0;
    }

    if (cpu->error != expected_error) {
        printf("[FAIL] %s: unexpected error: %s\n",
            name, cpu->error_message);
        return 0;
    }

    if (cpu->pc != expected_pc) {
        printf("[FAIL] %s: unexpected PC\n", name);
        return 0;
    }

    printf("[PASS] %s\n", name);
    return 1;
}

static int test_invalid_opcode(void)
{
    MY64_CPU cpu;
    my64_cpu_init(&cpu);
    TEST_EMIT64(&cpu, 0,
        test_encode(0x06, 0, 0, 0, 0));

    return run_error_test_at_pc(
        "Invalid opcode",
        &cpu, 100,
        MY64_ERROR_BAD_OPCODE,
        MY64_INSN_SIZE);
}

static int test_invalid_register_ldi(void)
{
    MY64_CPU cpu;
    my64_cpu_init(&cpu);
    TEST_EMIT64(&cpu, 0,
        test_encode(MY64_OP_LDI, 32, 0, 0, 0));
    return run_error_test(
        "LDI invalid destination R32",
        &cpu, 100, MY64_ERROR_BAD_REGISTER);
}

static int test_invalid_register_ldi64(void)
{
    MY64_CPU cpu;
    my64_cpu_init(&cpu);
    TEST_EMIT128(&cpu, 0,
        test_encode(MY64_OP_LDI64, 32, 0, 0, 0),
        UINT64_C(123));
    return run_error_test(
        "LDI64 invalid destination R32",
        &cpu, 100, MY64_ERROR_BAD_REGISTER);
}

static int test_invalid_register_add(void)
{
    MY64_CPU cpu;
    my64_cpu_init(&cpu);
    TEST_EMIT64(&cpu, 0,
        test_encode(MY64_OP_ADD, 1, 32, 2, 0));
    return run_error_test(
        "ADD invalid source R32",
        &cpu, 100, MY64_ERROR_BAD_REGISTER);
}

static int test_invalid_register_load(void)
{
    MY64_CPU cpu;
    my64_cpu_init(&cpu);
    TEST_EMIT64(&cpu, 0,
        test_encode(MY64_OP_LOAD, 32, 1, 0, 0));
    return run_error_test(
        "LOAD invalid destination R32",
        &cpu, 100, MY64_ERROR_BAD_REGISTER);
}

static int test_pc_out_of_range(void)
{
    MY64_CPU cpu;
    my64_cpu_init(&cpu);
    cpu.pc = MY64_MEMORY_SIZE + MY64_INSN_SIZE;
    return run_error_test(
        "PC out of range",
        &cpu, 100, MY64_ERROR_PC_RANGE);
}

static int test_pc_at_memory_end(void)
{
    MY64_CPU cpu;
    my64_cpu_init(&cpu);
    cpu.pc = MY64_MEMORY_SIZE;
    if (!my64_cpu_run(&cpu, 1)) {
        printf("[FAIL] PC at memory end: %s\n",
            cpu.error_message);
        return 0;
    }
    if (!cpu.halted || cpu.pc != MY64_MEMORY_SIZE) {
        printf("[FAIL] PC at memory end: not halted normally\n");
        return 0;
    }
    printf("[PASS] PC at memory end halts normally\n");
    return 1;
}

static int test_step_limit_error(void)
{
    MY64_CPU cpu;
    my64_cpu_init(&cpu);
    TEST_EMIT64(&cpu, 0,
        test_encode(MY64_OP_NOP, 0, 0, 0, 0));
    return run_error_test(
        "Step limit has distinct error",
        &cpu, 1, MY64_ERROR_STEP_LIMIT);
}

static int test_extended_instruction_at_end(void)
{
    MY64_CPU cpu;
    my64_cpu_init(&cpu);
    cpu.pc = MY64_MEMORY_SIZE - 8;
    TEST_EMIT64(&cpu, cpu.pc,
        test_encode(MY64_OP_LDI64, 1, 0, 0, 0));

    return run_error_test_at_pc(
        "LDI64 second word out of range",
        &cpu, 100,
        MY64_ERROR_PC_RANGE,
        MY64_MEMORY_SIZE);
}

static int test_unknown_instruction_length(void)
{
    MY64_CPU cpu;
    my64_cpu_init(&cpu);
    cpu.pc = MY64_MEMORY_SIZE - MY64_INSN_SIZE;
    TEST_EMIT64(&cpu, cpu.pc,
        test_encode(0xC1, 0, 0, 0, 0));

    return run_error_test_at_pc(
        "Unknown instruction length",
        &cpu, 100,
        MY64_ERROR_UNKNOWN_INSN_LENGTH,
        MY64_MEMORY_SIZE);
}

static int test_unused_fields_are_ignored(void)
{
    MY64_CPU cpu;
    my64_cpu_init(&cpu);

    /* Unused fields are ignored by these instruction formats. */
    TEST_EMIT64(&cpu, 0,
        test_encode(MY64_OP_NOP, 255, 255, 255, UINT32_MAX));
    TEST_EMIT64(&cpu, 8,
        test_encode(MY64_OP_LDI64, 1, 254, 253, UINT32_MAX));
    TEST_EMIT64(&cpu, 16, UINT64_C(0x123456789ABCDEF0));
    TEST_EMIT64(&cpu, 24,
        test_encode(MY64_OP_PUSH, 1, 255, 254, UINT32_MAX));
    TEST_EMIT64(&cpu, 32,
        test_encode(MY64_OP_LDI, 1, 0, 0, 0));
    TEST_EMIT64(&cpu, 40,
        test_encode(MY64_OP_POP, 2, 255, 254, UINT32_MAX));
    TEST_EMIT64(&cpu, 48,
        test_encode(MY64_OP_ADJSP, 253, 252, 251, 0));
    TEST_EMIT64(&cpu, 56,
        test_encode(MY64_OP_HALT, 255, 255, 255, UINT32_MAX));

    if (!my64_cpu_run(&cpu, 100)) {
        printf("[FAIL] Unused fields are ignored: %s\n",
            cpu.error_message);
        return 0;
    }
    if (cpu.r[2] != UINT64_C(0x123456789ABCDEF0) ||
        cpu.sp != MY64_MEMORY_SIZE) {
        printf("[FAIL] Unused fields are ignored: incorrect state\n");
        return 0;
    }
    printf("[PASS] Unused fields are ignored\n");
    return 1;
}

static int test_jmp_to_memory_end(void)
{
    MY64_CPU cpu;
    my64_cpu_init(&cpu);
    TEST_EMIT64(&cpu, 0,
        test_encode(MY64_OP_JMP, 0, 255, 254, 8191));

    if (!my64_cpu_run(&cpu, 2)) {
        printf("[FAIL] JMP to memory end: %s\n",
            cpu.error_message);
        return 0;
    }
    if (!cpu.halted || cpu.pc != MY64_MEMORY_SIZE) {
        printf("[FAIL] JMP to memory end: incorrect final state\n");
        return 0;
    }
    printf("[PASS] JMP to memory end halts normally\n");
    return 1;
}

static int test_jmp_out_of_range(void)
{
    MY64_CPU cpu;
    my64_cpu_init(&cpu);
    TEST_EMIT64(&cpu, 0,
        test_encode(MY64_OP_JMP, 0, 0, 0, 100000));

    return run_error_test_at_pc(
        "JMP target out of range",
        &cpu, 100,
        MY64_ERROR_PC_RANGE,
        MY64_INSN_SIZE);
}

static const test_case control_tests[] = {
    TEST_CASE(test_invalid_opcode),
    TEST_CASE(test_invalid_register_ldi),
    TEST_CASE(test_invalid_register_ldi64),
    TEST_CASE(test_invalid_register_add),
    TEST_CASE(test_invalid_register_load),
    TEST_CASE(test_pc_out_of_range),
    TEST_CASE(test_pc_at_memory_end),
    TEST_CASE(test_step_limit_error),
    TEST_CASE(test_extended_instruction_at_end),
    TEST_CASE(test_unknown_instruction_length),
    TEST_CASE(test_unused_fields_are_ignored),
    TEST_CASE(test_jmp_out_of_range),
    TEST_CASE(test_jmp_to_memory_end),
};

test_group_result test_control_group(void)
{
    return test_run_group("CONTROL", control_tests, TEST_COUNT(control_tests));
}
