#include "../../isa.h"
#include "../common/test_asm.h"
#include "../common/test_common.h"
#include <stdint.h>
#include <stdio.h>
static int emit_adjsp(
    MY64_CPU *cpu,
    uint64_t address,
    uint32_t offset)
{
    return test_emit64(cpu, address,
        test_encode(MY64_OP_ADJSP, 0, 0, 0, offset));
}
static int run_error_test_at_sp(
    const char *name,
    MY64_CPU *cpu,
    uint64_t max_steps,
    int expected_error,
    uint64_t expected_sp)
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

    if (cpu->sp != expected_sp) {
        printf("[FAIL] %s: SP was modified\n", name);
        return 0;
    }

    printf("[PASS] %s\n", name);
    return 1;
}
static int test_initial_sp(void)
{
    MY64_CPU cpu;
    my64_cpu_init(&cpu);
    if (cpu.sp != MY64_MEMORY_SIZE) {
        printf("[FAIL] Initial SP\n");
        return 0;
    }
    printf("[PASS] Initial SP\n");
    return 1;
}
static int test_call_ret(void)
{
    MY64_CPU cpu;
    my64_cpu_init(&cpu);
    /*
       0x00: CALL SUB (+2)
       0x08: LDI R2, 99
       0x10: HALT
       0x18: LDI R1, 42
       0x20: RET
    */
    TEST_EMIT64(&cpu, 0,
        test_encode(MY64_OP_CALL, 0, 0, 0, 2));
    TEST_EMIT64(&cpu, 8,
        test_encode(MY64_OP_LDI, 2, 0, 0, 99));
    TEST_EMIT64(&cpu, 16,
        test_encode(MY64_OP_HALT, 0, 0, 0, 0));
    TEST_EMIT64(&cpu, 24,
        test_encode(MY64_OP_LDI, 1, 0, 0, 42));
    TEST_EMIT64(&cpu, 32,
        test_encode(MY64_OP_RET, 0, 0, 0, 0));
    if (!my64_cpu_run(&cpu, 100)) {
        printf("[FAIL] CALL/RET: %s\n",
            cpu.error_message);
        return 0;
    }
    if (cpu.r[1] != 42 ||
        cpu.r[2] != 99 ||
        cpu.sp != MY64_MEMORY_SIZE) {
        printf("[FAIL] CALL/RET: incorrect result\n");
        return 0;
    }
    printf("[PASS] CALL/RET basic\n");
    return 1;
}
static int test_call_ret_nested(void)
{
    MY64_CPU cpu;
    my64_cpu_init(&cpu);
    /*
       0x00: CALL SUB1
       0x08: HALT
       0x18: CALL SUB2
       0x20: LDI R1, 42
       0x28: RET
       0x30: LDI R1, 7
       0x38: RET
    */
    TEST_EMIT64(&cpu, 0,
        test_encode(MY64_OP_CALL, 0, 0, 0, 2));
    TEST_EMIT64(&cpu, 8,
        test_encode(MY64_OP_HALT, 0, 0, 0, 0));
    TEST_EMIT64(&cpu, 24,
        test_encode(MY64_OP_CALL, 0, 0, 0, 2));
    TEST_EMIT64(&cpu, 32,
        test_encode(MY64_OP_LDI, 1, 0, 0, 42));
    TEST_EMIT64(&cpu, 40,
        test_encode(MY64_OP_RET, 0, 0, 0, 0));
    TEST_EMIT64(&cpu, 48,
        test_encode(MY64_OP_LDI, 1, 0, 0, 7));
    TEST_EMIT64(&cpu, 56,
        test_encode(MY64_OP_RET, 0, 0, 0, 0));
    if (!my64_cpu_run(&cpu, 100)) {
        printf("[FAIL] Nested CALL/RET: %s\n",
            cpu.error_message);
        return 0;
    }
    if (cpu.r[1] != 42 ||
        cpu.sp != MY64_MEMORY_SIZE) {
        printf("[FAIL] Nested CALL/RET: incorrect result\n");
        return 0;
    }
    printf("[PASS] Nested CALL/RET\n");
    return 1;
}
static int test_ret_stack_underflow(void)
{
    MY64_CPU cpu;
    my64_cpu_init(&cpu);
    TEST_EMIT64(&cpu, 0,
        test_encode(MY64_OP_RET, 0, 0, 0, 0));
    return run_error_test(
        "RET stack underflow",
        &cpu, 100, MY64_ERROR_MEMORY);
}
static int test_call_stack_overflow(void)
{
    MY64_CPU cpu;
    my64_cpu_init(&cpu);
    cpu.sp = 0;
    TEST_EMIT64(&cpu, 0,
        test_encode(MY64_OP_CALL, 0, 0, 0, 1));
    return run_error_test(
        "CALL stack overflow",
        &cpu, 100, MY64_ERROR_MEMORY);
}
static int test_call_stack_alignment(void)
{
    MY64_CPU cpu;
    my64_cpu_init(&cpu);
    cpu.sp = MY64_MEMORY_SIZE - 4;
    TEST_EMIT64(&cpu, 0,
        test_encode(MY64_OP_CALL, 0, 0, 0, 1));
    return run_error_test(
        "CALL stack alignment",
        &cpu, 100, MY64_ERROR_ALIGNMENT);
}
static int test_ret_stack_alignment(void)
{
    MY64_CPU cpu;
    my64_cpu_init(&cpu);
    cpu.sp = MY64_MEMORY_SIZE - 4;
    TEST_EMIT64(&cpu, 0,
        test_encode(MY64_OP_RET, 0, 0, 0, 0));
    return run_error_test(
        "RET stack alignment",
        &cpu, 100, MY64_ERROR_ALIGNMENT);
}
static int test_push_pop_basic(void)
{
    MY64_CPU cpu;
    my64_cpu_init(&cpu);
    /*
       0x00: PUSH R1
       0x08: LDI R1, 999
       0x10: POP R2
       0x18: HALT
    */
    cpu.r[1] = 42;
    TEST_EMIT64(&cpu, 0,
        test_encode(MY64_OP_PUSH, 1, 0, 0, 0));
    TEST_EMIT64(&cpu, 8,
        test_encode(MY64_OP_LDI, 1, 0, 0, 999));
    TEST_EMIT64(&cpu, 16,
        test_encode(MY64_OP_POP, 2, 0, 0, 0));
    TEST_EMIT64(&cpu, 24,
        test_encode(MY64_OP_HALT, 0, 0, 0, 0));
    if (!my64_cpu_run(&cpu, 100)) {
        printf("[FAIL] PUSH/POP basic: %s\n",
            cpu.error_message);
        return 0;
    }
    if (cpu.r[2] != 42 ||
        cpu.r[1] != 999 ||
        cpu.sp != MY64_MEMORY_SIZE) {
        printf("[FAIL] PUSH/POP basic: incorrect result\n");
        return 0;
    }
    printf("[PASS] PUSH/POP basic\n");
    return 1;
}
static int test_push_pop_lifo(void)
{
    MY64_CPU cpu;
    my64_cpu_init(&cpu);
    /*
       PUSH R1
       PUSH R2
       POP  R3
       POP  R4
       HALT
    */
    cpu.r[1] = 111;
    cpu.r[2] = 222;
    TEST_EMIT64(&cpu, 0,
        test_encode(MY64_OP_PUSH, 1, 0, 0, 0));
    TEST_EMIT64(&cpu, 8,
        test_encode(MY64_OP_PUSH, 2, 0, 0, 0));
    TEST_EMIT64(&cpu, 16,
        test_encode(MY64_OP_POP, 3, 0, 0, 0));
    TEST_EMIT64(&cpu, 24,
        test_encode(MY64_OP_POP, 4, 0, 0, 0));
    TEST_EMIT64(&cpu, 32,
        test_encode(MY64_OP_HALT, 0, 0, 0, 0));
    if (!my64_cpu_run(&cpu, 100)) {
        printf("[FAIL] PUSH/POP LIFO: %s\n",
            cpu.error_message);
        return 0;
    }
    if (cpu.r[3] != 222 ||
        cpu.r[4] != 111 ||
        cpu.sp != MY64_MEMORY_SIZE) {
        printf("[FAIL] PUSH/POP LIFO: incorrect result\n");
        return 0;
    }
    printf("[PASS] PUSH/POP LIFO\n");
    return 1;
}
static int test_push_stack_overflow(void)
{
    MY64_CPU cpu;
    my64_cpu_init(&cpu);
    cpu.sp = 0;
    TEST_EMIT64(&cpu, 0,
        test_encode(MY64_OP_PUSH, 1, 0, 0, 0));
    return run_error_test(
        "PUSH stack overflow",
        &cpu, 100, MY64_ERROR_MEMORY);
}
static int test_pop_stack_underflow(void)
{
    MY64_CPU cpu;
    my64_cpu_init(&cpu);
    TEST_EMIT64(&cpu, 0,
        test_encode(MY64_OP_POP, 1, 0, 0, 0));
    return run_error_test(
        "POP stack underflow",
        &cpu, 100, MY64_ERROR_MEMORY);
}
static int test_push_pop_sp_restore(void)
{
    MY64_CPU cpu;
    my64_cpu_init(&cpu);
    uint64_t initial_sp = cpu.sp;
    cpu.r[1] = 12345;
    TEST_EMIT64(&cpu, 0,
        test_encode(MY64_OP_PUSH, 1, 0, 0, 0));
    TEST_EMIT64(&cpu, 8,
        test_encode(MY64_OP_POP, 2, 0, 0, 0));
    TEST_EMIT64(&cpu, 16,
        test_encode(MY64_OP_HALT, 0, 0, 0, 0));
    if (!my64_cpu_run(&cpu, 100)) {
        printf("[FAIL] PUSH/POP SP restore: %s\n",
            cpu.error_message);
        return 0;
    }
    if (cpu.sp != initial_sp ||
        cpu.r[2] != 12345) {
        printf("[FAIL] PUSH/POP SP restore\n");
        return 0;
    }
    printf("[PASS] PUSH/POP SP restore\n");
    return 1;
}
static int test_adjsp_basic(void)
{
    MY64_CPU cpu;
    my64_cpu_init(&cpu);
    uint64_t initial_sp = cpu.sp;
    if (!emit_adjsp(&cpu, 0, (uint32_t)-32)) return 0;
    if (!emit_adjsp(&cpu, 8, 32)) return 0;
    TEST_EMIT64(&cpu, 16,
        test_encode(MY64_OP_HALT, 0, 0, 0, 0));
    if (!my64_cpu_run(&cpu, 100)) {
        printf("[FAIL] ADJSP basic: %s\n",
            cpu.error_message);
        return 0;
    }
    if (cpu.sp != initial_sp) {
        printf("[FAIL] ADJSP basic: SP not restored\n");
        return 0;
    }
    printf("[PASS] ADJSP basic\n");
    return 1;
}
static int test_adjsp_allocate(void)
{
    MY64_CPU cpu;
    my64_cpu_init(&cpu);
    if (!emit_adjsp(&cpu, 0, (uint32_t)-32)) return 0;
    TEST_EMIT64(&cpu, 8,
        test_encode(MY64_OP_HALT, 0, 0, 0, 0));
    if (!my64_cpu_run(&cpu, 100)) {
        printf("[FAIL] ADJSP allocate: %s\n",
            cpu.error_message);
        return 0;
    }
    if (cpu.sp != MY64_MEMORY_SIZE - 32) {
        printf("[FAIL] ADJSP allocate\n");
        return 0;
    }
    printf("[PASS] ADJSP allocate\n");
    return 1;
}
static int test_adjsp_release(void)
{
    MY64_CPU cpu;
    my64_cpu_init(&cpu);
    cpu.sp = MY64_MEMORY_SIZE - 32;
    if (!emit_adjsp(&cpu, 0, 32)) return 0;
    TEST_EMIT64(&cpu, 8,
        test_encode(MY64_OP_HALT, 0, 0, 0, 0));
    if (!my64_cpu_run(&cpu, 100)) {
        printf("[FAIL] ADJSP release: %s\n",
            cpu.error_message);
        return 0;
    }
    if (cpu.sp != MY64_MEMORY_SIZE) {
        printf("[FAIL] ADJSP release\n");
        return 0;
    }
    printf("[PASS] ADJSP release\n");
    return 1;
}
static int test_adjsp_overflow(void)
{
    MY64_CPU cpu;
    my64_cpu_init(&cpu);
    if (!emit_adjsp(&cpu, 0, 8)) return 0;
    return run_error_test(
        "ADJSP stack overflow",
        &cpu,
        100,
        MY64_ERROR_MEMORY
    );
}
static int test_adjsp_underflow(void)
{
    MY64_CPU cpu;
    my64_cpu_init(&cpu);
    /* Move SP to the bottom of memory */
    cpu.sp = 0;
    if (!emit_adjsp(&cpu, 0, (uint32_t)-8)) return 0;
    return run_error_test(
        "ADJSP stack underflow",
        &cpu,
        100,
        MY64_ERROR_MEMORY
    );
}
static int test_adjsp_unaligned(void)
{
    MY64_CPU cpu;
    my64_cpu_init(&cpu);
    if (!emit_adjsp(&cpu, 0, 4)) return 0;
    return run_error_test(
        "ADJSP unaligned",
        &cpu,
        100,
        MY64_ERROR_ALIGNMENT
    );
}
static int test_adjsp_unaligned_negative(void)
{
    MY64_CPU cpu;
    my64_cpu_init(&cpu);
    if (!emit_adjsp(&cpu, 0, (uint32_t)-4)) return 0;
    return run_error_test(
        "ADJSP negative unaligned",
        &cpu,
        100,
        MY64_ERROR_ALIGNMENT
    );
}
static int test_adjsp_zero(void)
{
    MY64_CPU cpu;
    my64_cpu_init(&cpu);
    uint64_t initial_sp = cpu.sp;
    if (!emit_adjsp(&cpu, 0, 0)) return 0;
    TEST_EMIT64(&cpu, 8,
        test_encode(MY64_OP_HALT, 0, 0, 0, 0));
    if (!my64_cpu_run(&cpu, 100)) {
        printf("[FAIL] ADJSP zero: %s\n",
            cpu.error_message);
        return 0;
    }
    if (cpu.sp != initial_sp) {
        printf("[FAIL] ADJSP zero: SP changed\n");
        return 0;
    }
    printf("[PASS] ADJSP zero\n");
    return 1;
}
static int test_adjsp_full_allocation(void)
{
    MY64_CPU cpu;
    my64_cpu_init(&cpu);
    if (!emit_adjsp(&cpu, 0, (uint32_t)-MY64_MEMORY_SIZE)) return 0;
    TEST_EMIT64(&cpu, 8,
        test_encode(MY64_OP_HALT, 0, 0, 0, 0));
    if (!my64_cpu_run(&cpu, 100)) {
        printf("[FAIL] ADJSP full allocation: %s\n",
            cpu.error_message);
        return 0;
    }
    if (cpu.sp != 0) {
        printf("[FAIL] ADJSP full allocation: SP != 0\n");
        return 0;
    }
    printf("[PASS] ADJSP full allocation\n");
    return 1;
}
static int test_adjsp_full_release(void)
{
    MY64_CPU cpu;
    my64_cpu_init(&cpu);
    cpu.sp = 0;
    if (!emit_adjsp(&cpu, 0, MY64_MEMORY_SIZE)) return 0;
    TEST_EMIT64(&cpu, 8,
        test_encode(MY64_OP_HALT, 0, 0, 0, 0));
    if (!my64_cpu_run(&cpu, 100)) {
        printf("[FAIL] ADJSP full release: %s\n",
            cpu.error_message);
        return 0;
    }
    if (cpu.sp != MY64_MEMORY_SIZE) {
        printf("[FAIL] ADJSP full release: SP != memory size\n");
        return 0;
    }
    printf("[PASS] ADJSP full release\n");
    return 1;
}
static int test_adjsp_invalid_sp_range(void)
{
    MY64_CPU cpu;
    my64_cpu_init(&cpu);
    cpu.sp = MY64_MEMORY_SIZE + 8;
    if (!emit_adjsp(&cpu, 0, 0)) return 0;
    return run_error_test(
        "ADJSP invalid SP range",
        &cpu,
        100,
        MY64_ERROR_MEMORY
    );
}
static int test_adjsp_invalid_sp_alignment(void)
{
    MY64_CPU cpu;
    my64_cpu_init(&cpu);
    cpu.sp = MY64_MEMORY_SIZE - 4;
    if (!emit_adjsp(&cpu, 0, 0)) return 0;
    return run_error_test(
        "ADJSP invalid SP alignment",
        &cpu,
        100,
        MY64_ERROR_ALIGNMENT
    );
}
static int test_adjsp_allocation_rollback(void)
{
    MY64_CPU cpu;
    my64_cpu_init(&cpu);
    cpu.sp = 0;

    if (!emit_adjsp(&cpu, 0, (uint32_t)-8)) return 0;

    const uint64_t initial_sp = cpu.sp;

    return run_error_test_at_sp(
        "ADJSP allocation rollback",
        &cpu,
        100,
        MY64_ERROR_MEMORY,
        initial_sp);
}

static int test_adjsp_release_rollback(void)
{
    MY64_CPU cpu;
    my64_cpu_init(&cpu);

    if (!emit_adjsp(&cpu, 0, 8)) return 0;

    const uint64_t initial_sp = cpu.sp;

    return run_error_test_at_sp(
        "ADJSP release rollback",
        &cpu,
        100,
        MY64_ERROR_MEMORY,
        initial_sp);
}
static int test_call_from_last_instruction_returns_to_end(void)
{
    MY64_CPU cpu;
    my64_cpu_init(&cpu);
    /* CALL at the last slot returns to MEMORY_SIZE after RET. */
    TEST_EMIT64(&cpu, MY64_MEMORY_SIZE - MY64_INSN_SIZE,
        test_encode(MY64_OP_CALL, 0, 255, 254, (uint32_t)-8190));
    TEST_EMIT64(&cpu, 16,
        test_encode(MY64_OP_RET, 255, 254, 253, UINT32_MAX));
    cpu.pc = MY64_MEMORY_SIZE - MY64_INSN_SIZE;
    if (!my64_cpu_run(&cpu, 10)) {
        printf("[FAIL] CALL at last instruction: %s\n",
            cpu.error_message);
        return 0;
    }
    if (!cpu.halted || cpu.pc != MY64_MEMORY_SIZE ||
        cpu.sp != MY64_MEMORY_SIZE) {
        printf("[FAIL] CALL at last instruction: incorrect final state\n");
        return 0;
    }
    printf("[PASS] CALL at last instruction returns to program end\n");
    return 1;
}
static int test_adjsp_ignores_unused_fields(void)
{
    MY64_CPU cpu;
    my64_cpu_init(&cpu);
    TEST_EMIT64(&cpu, 0,
        test_encode(MY64_OP_ADJSP, 255, 254, 253, (uint32_t)-8));
    TEST_EMIT64(&cpu, 8,
        test_encode(MY64_OP_ADJSP, 252, 251, 250, 8));
    TEST_EMIT64(&cpu, 16,
        test_encode(MY64_OP_HALT, 0, 0, 0, 0));
    if (!my64_cpu_run(&cpu, 10) || cpu.sp != MY64_MEMORY_SIZE) {
        printf("[FAIL] ADJSP ignores unused fields\n");
        return 0;
    }
    printf("[PASS] ADJSP ignores unused fields\n");
    return 1;
}
static int test_adjsp_repeated(void)
{
    MY64_CPU cpu;
    my64_cpu_init(&cpu);
    uint64_t initial_sp = cpu.sp;
    if (!emit_adjsp(&cpu, 0, (uint32_t)-16)) return 0;
    if (!emit_adjsp(&cpu, 8, (uint32_t)-32)) return 0;
    if (!emit_adjsp(&cpu, 16, 32)) return 0;
    if (!emit_adjsp(&cpu, 24, 16)) return 0;
    TEST_EMIT64(&cpu, 32,
        test_encode(MY64_OP_HALT, 0, 0, 0, 0));
    if (!my64_cpu_run(&cpu, 100)) {
        printf("[FAIL] ADJSP repeated: %s\n",
            cpu.error_message);
        return 0;
    }
    if (cpu.sp != initial_sp) {
        printf("[FAIL] ADJSP repeated: SP not restored\n");
        return 0;
    }
    printf("[PASS] ADJSP repeated\n");
    return 1;
}
static int test_stack_call_frame_integration(void)
{
    MY64_CPU cpu;
    my64_cpu_init(&cpu);
    const uint64_t initial_sp = cpu.sp;
    const uint64_t initial_r1 = 0x123456789ABCDEF0ULL;
    cpu.r[1] = initial_r1;
    /*
     * 0:  CALL function (target = 24)
     * 8:  HALT
     * 16: NOP
     *
     * 24: ADJSP -16
     * 32: PUSH R1
     * 40: LDI R1, 99
     * 48: POP R1
     * 56: ADJSP +16
     * 64: RET
     */
    TEST_EMIT64(&cpu, 0,
        test_encode(MY64_OP_CALL, 0, 0, 0, 2));
    TEST_EMIT64(&cpu, 8,
        test_encode(MY64_OP_HALT, 0, 0, 0, 0));
    TEST_EMIT64(&cpu, 16,
        test_encode(MY64_OP_NOP, 0, 0, 0, 0));
    if (!emit_adjsp(&cpu, 24, (uint32_t)-16)) return 0;
    TEST_EMIT64(&cpu, 32,
        test_encode(MY64_OP_PUSH, 1, 0, 0, 0));
    TEST_EMIT64(&cpu, 40,
        test_encode(MY64_OP_LDI, 1, 0, 0, 99));
    TEST_EMIT64(&cpu, 48,
        test_encode(MY64_OP_POP, 1, 0, 0, 0));
    if (!emit_adjsp(&cpu, 56, 16)) return 0;
    TEST_EMIT64(&cpu, 64,
        test_encode(MY64_OP_RET, 0, 0, 0, 0));
    if (!my64_cpu_run(&cpu, 100)) {
        printf("[FAIL] Stack CALL integration: %s\n",
            cpu.error_message);
        return 0;
    }
    if (cpu.sp != initial_sp) {
        printf("[FAIL] Stack CALL integration: SP not restored\n");
        return 0;
    }
    if (cpu.r[1] != initial_r1) {
        printf("[FAIL] Stack CALL integration: R1 not restored\n");
        return 0;
    }
    if (cpu.pc != 16) {
        printf("[FAIL] Stack CALL integration: invalid return PC\n");
        return 0;
    }
    printf("[PASS] Stack CALL integration\n");
    return 1;
}
static int test_stack_nested_call(void)
{
    MY64_CPU cpu;
    my64_cpu_init(&cpu);
    const uint64_t initial_sp = cpu.sp;
    /*
     * 0:  CALL outer (target = 24)
     * 8:  HALT
     * 16: NOP
     *
     * 24: ADJSP -16
     * 32: PUSH R1
     * 40: CALL inner (target = 72)
     * 48: POP R1
     * 56: ADJSP +16
     * 64: RET
     *
     * 72: ADJSP -8
     * 80: ADJSP +8
     * 88: RET
     */
    TEST_EMIT64(&cpu, 0,
        test_encode(MY64_OP_CALL, 0, 0, 0, 2));
    TEST_EMIT64(&cpu, 8,
        test_encode(MY64_OP_HALT, 0, 0, 0, 0));
    TEST_EMIT64(&cpu, 16,
        test_encode(MY64_OP_NOP, 0, 0, 0, 0));
    if (!emit_adjsp(&cpu, 24, (uint32_t)-16)) return 0;
    TEST_EMIT64(&cpu, 32,
        test_encode(MY64_OP_PUSH, 1, 0, 0, 0));
    TEST_EMIT64(&cpu, 40,
        test_encode(MY64_OP_CALL, 0, 0, 0, 3));
    TEST_EMIT64(&cpu, 48,
        test_encode(MY64_OP_POP, 1, 0, 0, 0));
    if (!emit_adjsp(&cpu, 56, 16)) return 0;
    TEST_EMIT64(&cpu, 64,
        test_encode(MY64_OP_RET, 0, 0, 0, 0));
    if (!emit_adjsp(&cpu, 72, (uint32_t)-8)) return 0;
    if (!emit_adjsp(&cpu, 80, 8)) return 0;
    TEST_EMIT64(&cpu, 88,
        test_encode(MY64_OP_RET, 0, 0, 0, 0));
    if (!my64_cpu_run(&cpu, 100)) {
        printf("[FAIL] Nested CALL: %s\n",
            cpu.error_message);
        return 0;
    }
    if (cpu.sp != initial_sp) {
        printf("[FAIL] Nested CALL: SP not restored\n");
        return 0;
    }
    if (cpu.pc != 16) {
        printf("[FAIL] Nested CALL: invalid return PC\n");
        return 0;
    }
    printf("[PASS] Nested CALL\n");
    return 1;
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
static int test_push_error_preserves_sp_and_memory(void)
{
    MY64_CPU cpu;
    const uint64_t expected = UINT64_C(0x123456789ABCDEF0);
    my64_cpu_init(&cpu);
    cpu.sp = 17; /* SP - 8 is unaligned. */
    cpu.r[1] = UINT64_C(0xFFEEDDCCBBAA0099);
    TEST_EMIT64(&cpu, 0,
        test_encode(MY64_OP_PUSH, 1, 0, 0, 0));
    TEST_EMIT64(&cpu, 8, expected);
    if (my64_cpu_run(&cpu, 100) || cpu.error != MY64_ERROR_ALIGNMENT) {
        printf("[FAIL] PUSH error preserves SP and memory: expected error MY64_ERROR_ALIGNMENT, got %d (%s)\n",
            cpu.error, cpu.error_message);
        return 0;
    }
    if (cpu.sp != 17 || !memory64_matches(&cpu, 8, expected)) {
        printf("[FAIL] PUSH error state was modified\n");
        return 0;
    }
    printf("[PASS] PUSH error preserves SP and memory\n");
    return 1;
}
static int test_pop_error_preserves_sp_and_destination(void)
{
    MY64_CPU cpu;
    const uint64_t expected = UINT64_C(0xAABBCCDDEEFF0011);
    my64_cpu_init(&cpu);
    cpu.sp = 9;
    cpu.r[1] = expected;
    TEST_EMIT64(&cpu, 0,
        test_encode(MY64_OP_POP, 1, 0, 0, 0));
    if (my64_cpu_run(&cpu, 100) || cpu.error != MY64_ERROR_ALIGNMENT) {
        printf("[FAIL] POP error preserves SP and destination: expected error MY64_ERROR_ALIGNMENT, got %d (%s)\n",
            cpu.error, cpu.error_message);
        return 0;
    }
    if (cpu.sp != 9 || cpu.r[1] != expected || cpu.pc != 8) {
        printf("[FAIL] POP error state was modified\n");
        return 0;
    }
    printf("[PASS] POP error preserves SP and destination\n");
    return 1;
}
static int test_call_error_preserves_sp_and_stack(void)
{
    MY64_CPU cpu;
    const uint64_t expected = UINT64_C(0x1020304050607080);
    const uint64_t stack_address = (uint64_t)MY64_MEMORY_SIZE - 8;
    my64_cpu_init(&cpu);
    TEST_EMIT64(&cpu, 0,
        test_encode(MY64_OP_CALL, 0, 0, 0, UINT32_C(0x7FFFFFFF)));
    TEST_EMIT64(&cpu, stack_address, expected);
    if (my64_cpu_run(&cpu, 100) || cpu.error != MY64_ERROR_PC_RANGE) {
        printf("[FAIL] CALL error preserves SP and stack: expected error MY64_ERROR_PC_RANGE, got %d (%s)\n",
            cpu.error, cpu.error_message);
        return 0;
    }
    if (cpu.sp != MY64_MEMORY_SIZE || !memory64_matches(&cpu, stack_address, expected)) {
        printf("[FAIL] CALL error state was modified\n");
        return 0;
    }
    printf("[PASS] CALL error preserves SP and stack\n");
    return 1;
}
static int test_ret_error_preserves_sp(void)
{
    MY64_CPU cpu;
    const uint64_t stack_address = (uint64_t)MY64_MEMORY_SIZE - 8;
    my64_cpu_init(&cpu);
    cpu.sp = stack_address;
    TEST_EMIT64(&cpu, 0,
        test_encode(MY64_OP_RET, 0, 0, 0, 0));
    TEST_EMIT64(&cpu, stack_address, 3); /* Invalid return address. */
    if (my64_cpu_run(&cpu, 100) || cpu.error != MY64_ERROR_PC_RANGE) {
        printf("[FAIL] RET error preserves SP: expected error MY64_ERROR_PC_RANGE, got %d (%s)\n",
            cpu.error, cpu.error_message);
        return 0;
    }
    if (cpu.sp != stack_address || cpu.pc != 8) {
        printf("[FAIL] RET error state was modified\n");
        return 0;
    }
    printf("[PASS] RET error preserves SP\n");
    return 1;
}

static const test_case stack_tests[] = {
    TEST_CASE(test_initial_sp), 
    TEST_CASE(test_call_ret), 
    TEST_CASE(test_call_ret_nested), 
    TEST_CASE(test_ret_stack_underflow), 
    TEST_CASE(test_call_stack_overflow), 
    TEST_CASE(test_call_stack_alignment), 
    TEST_CASE(test_ret_stack_alignment), 
    TEST_CASE(test_push_pop_basic), 
    TEST_CASE(test_push_pop_lifo), 
    TEST_CASE(test_push_stack_overflow), 
    TEST_CASE(test_pop_stack_underflow), 
    TEST_CASE(test_push_pop_sp_restore), 
    TEST_CASE(test_adjsp_basic), 
    TEST_CASE(test_adjsp_allocate), 
    TEST_CASE(test_adjsp_release), 
    TEST_CASE(test_adjsp_overflow), 
    TEST_CASE(test_adjsp_underflow), 
    TEST_CASE(test_adjsp_unaligned), 
    TEST_CASE(test_adjsp_unaligned_negative), 
    TEST_CASE(test_adjsp_zero), 
    TEST_CASE(test_adjsp_full_allocation), 
    TEST_CASE(test_adjsp_full_release), 
    TEST_CASE(test_adjsp_invalid_sp_range), 
    TEST_CASE(test_adjsp_invalid_sp_alignment), 
    TEST_CASE(test_adjsp_allocation_rollback), 
    TEST_CASE(test_adjsp_release_rollback), 
    TEST_CASE(test_adjsp_ignores_unused_fields), 
    TEST_CASE(test_call_from_last_instruction_returns_to_end), 
    TEST_CASE(test_adjsp_repeated), 
    TEST_CASE(test_stack_call_frame_integration), 
    TEST_CASE(test_stack_nested_call),
    TEST_CASE(test_push_error_preserves_sp_and_memory),
    TEST_CASE(test_pop_error_preserves_sp_and_destination),
    TEST_CASE(test_call_error_preserves_sp_and_stack),
    TEST_CASE(test_ret_error_preserves_sp),
};
test_group_result test_stack_group(void)
{
    return test_run_group("STACK", stack_tests, TEST_COUNT(stack_tests));
}
