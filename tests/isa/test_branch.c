#include "../../isa.h"
#include "../common/test_asm.h"
#include "../common/test_common.h"
#include <stdint.h>
#include <stdio.h>
typedef enum {
    BRANCH_CASE_CONDITION,
    BRANCH_CASE_JMP_FORWARD,
    BRANCH_CASE_JMP_BACKWARD,
    BRANCH_CASE_BEQ_TAKEN,
    BRANCH_CASE_BEQ_NOT_TAKEN
} branch_case_kind;
typedef struct {
    const char *name;
    branch_case_kind kind;
    uint8_t opcode;
    uint64_t a;
    uint64_t b;
    int taken;
} branch_case;
static int test_branch_condition(
    const char *name,
    uint8_t opcode,
    uint64_t a,
    uint64_t b,
    int taken)
{
    MY64_CPU cpu;
    my64_cpu_init(&cpu);

    /* Preserve test register values */
    cpu.r[1] = a;
    cpu.r[2] = b;

    /* Branch instruction */
    TEST_EMIT64(&cpu, 0,
        test_encode(opcode, 0, 1, 2, 2));

    /* Not-taken path */
    TEST_EMIT64(&cpu, 8,
        test_encode(MY64_OP_LDI, 3, 0, 0, 99));
    TEST_EMIT64(&cpu, 16,
        test_encode(MY64_OP_HALT, 0, 0, 0, 0));

    /* Taken path */
    TEST_EMIT64(&cpu, 24,
        test_encode(MY64_OP_LDI, 3, 0, 0, 42));
    TEST_EMIT64(&cpu, 32,
        test_encode(MY64_OP_HALT, 0, 0, 0, 0));

    return run_test(name, &cpu, 100, 3, taken ? 42 : 99);
}
static int test_jmp_forward(const char *name)
{
    MY64_CPU cpu;
    my64_cpu_init(&cpu);
    TEST_EMIT64(&cpu, 0,
        test_encode(MY64_OP_JMP, 0, 0, 0, 1));
    TEST_EMIT64(&cpu, 8,
        test_encode(MY64_OP_LDI, 1, 0, 0, 99));
    TEST_EMIT64(&cpu, 16,
        test_encode(MY64_OP_LDI, 1, 0, 0, 42));
    TEST_EMIT64(&cpu, 24,
        test_encode(MY64_OP_HALT, 0, 0, 0, 0));
    return run_test(name, &cpu, 100, 1, 42);
}
static int test_jmp_backward(const char *name)
{
    MY64_CPU cpu;
    my64_cpu_init(&cpu);
    TEST_EMIT64(&cpu, 0,
        test_encode(MY64_OP_LDI, 1, 0, 0, 0));
    TEST_EMIT64(&cpu, 8,
        test_encode(MY64_OP_LDI, 2, 0, 0, 3));
    TEST_EMIT64(&cpu, 16,
        test_encode(MY64_OP_LDI, 3, 0, 0, 1));
    /* BEQ R1, R2, EXIT (+2) */
    TEST_EMIT64(&cpu, 24,
        test_encode(MY64_OP_BEQ, 0, 1, 2, 2));
    /* R1 = R1 + R3 */
    TEST_EMIT64(&cpu, 32,
        test_encode(MY64_OP_ADD, 1, 1, 3, 0));
    /* JMP LOOP (-3) */
    TEST_EMIT64(&cpu, 40,
        test_encode(MY64_OP_JMP, 0, 0, 0, (uint32_t)-3));
    TEST_EMIT64(&cpu, 48,
        test_encode(MY64_OP_HALT, 0, 0, 0, 0));
    return run_test(name, &cpu, 100, 1, 3);
}
static int test_beq_taken(const char *name)
{
    MY64_CPU cpu;
    my64_cpu_init(&cpu);
    TEST_EMIT64(&cpu, 0,
        test_encode(MY64_OP_LDI, 1, 0, 0, 7));
    TEST_EMIT64(&cpu, 8,
        test_encode(MY64_OP_LDI, 2, 0, 0, 7));
    /* Target = PC_next + 8 */
    TEST_EMIT64(&cpu, 16,
        test_encode(MY64_OP_BEQ, 0, 1, 2, 1));
    /* Skipped */
    TEST_EMIT64(&cpu, 24,
        test_encode(MY64_OP_LDI, 3, 0, 0, 99));
    /* Target */
    TEST_EMIT64(&cpu, 32,
        test_encode(MY64_OP_LDI, 3, 0, 0, 42));
    TEST_EMIT64(&cpu, 40,
        test_encode(MY64_OP_HALT, 0, 0, 0, 0));
    return run_test(name, &cpu, 100, 3, 42);
}
static int test_beq_not_taken(const char *name)
{
    MY64_CPU cpu;
    my64_cpu_init(&cpu);
    TEST_EMIT64(&cpu, 0,
        test_encode(MY64_OP_LDI, 1, 0, 0, 7));
    TEST_EMIT64(&cpu, 8,
        test_encode(MY64_OP_LDI, 2, 0, 0, 8));
    TEST_EMIT64(&cpu, 16,
        test_encode(MY64_OP_BEQ, 0, 1, 2, 1));
    /* Must execute */
    TEST_EMIT64(&cpu, 24,
        test_encode(MY64_OP_LDI, 3, 0, 0, 99));
    TEST_EMIT64(&cpu, 32,
        test_encode(MY64_OP_HALT, 0, 0, 0, 0));
    return run_test(name, &cpu, 100, 3, 99);
}
static int run_branch_case(const branch_case *test)
{
    switch (test->kind) {
    case BRANCH_CASE_CONDITION:
        return test_branch_condition(test->name, test->opcode,
            test->a, test->b, test->taken);
    case BRANCH_CASE_JMP_FORWARD:
        return test_jmp_forward(test->name);
    case BRANCH_CASE_JMP_BACKWARD:
        return test_jmp_backward(test->name);
    case BRANCH_CASE_BEQ_TAKEN:
        return test_beq_taken(test->name);
    case BRANCH_CASE_BEQ_NOT_TAKEN:
        return test_beq_not_taken(test->name);
    default:
        return 0;
    }
}
/* The sole source of branch test names, inputs, and test kinds. */
static const branch_case branch_cases[] = {
    { "JMP forward", BRANCH_CASE_JMP_FORWARD, 0, 0, 0, 0 },
    { "JMP backward", BRANCH_CASE_JMP_BACKWARD, 0, 0, 0, 0 },
    { "BEQ taken", BRANCH_CASE_BEQ_TAKEN, 0, 0, 0, 0 },
    { "BEQ not taken", BRANCH_CASE_BEQ_NOT_TAKEN, 0, 0, 0, 0 },
    { "BNE taken", BRANCH_CASE_CONDITION, MY64_OP_BNE, 7, 8, 1 },
    { "BNE not taken", BRANCH_CASE_CONDITION, MY64_OP_BNE, 7, 7, 0 },
    { "BLT taken", BRANCH_CASE_CONDITION, MY64_OP_BLT, (uint64_t)-5, 3, 1 },
    { "BLT not taken", BRANCH_CASE_CONDITION, MY64_OP_BLT, 3, (uint64_t)-5, 0 },
    { "BGT taken", BRANCH_CASE_CONDITION, MY64_OP_BGT, 3, (uint64_t)-5, 1 },
    { "BGT not taken", BRANCH_CASE_CONDITION, MY64_OP_BGT, (uint64_t)-5, 3, 0 },
    { "BLE taken", BRANCH_CASE_CONDITION, MY64_OP_BLE, (uint64_t)-5, 3, 1 },
    { "BLE not taken", BRANCH_CASE_CONDITION, MY64_OP_BLE, 5, 3, 0 },
    { "BGE taken", BRANCH_CASE_CONDITION, MY64_OP_BGE, 3, (uint64_t)-5, 1 },
    { "BGE not taken", BRANCH_CASE_CONDITION, MY64_OP_BGE, (uint64_t)-5, 3, 0 },
    { "BLTU UINT64_MAX boundary", BRANCH_CASE_CONDITION, MY64_OP_BLTU,
      UINT64_C(0x7FFFFFFFFFFFFFFF), UINT64_C(0x8000000000000000), 1 },
    { "BLTU UINT64_MAX > 1", BRANCH_CASE_CONDITION, MY64_OP_BLTU, UINT64_MAX, 1, 0 },
    { "BGTU UINT64_MAX > 1", BRANCH_CASE_CONDITION, MY64_OP_BGTU, UINT64_MAX, 1, 1 },
    { "BGTU 1 < UINT64_MAX", BRANCH_CASE_CONDITION, MY64_OP_BGTU, 1, UINT64_MAX, 0 },
    { "BLEU 1 <= UINT64_MAX", BRANCH_CASE_CONDITION, MY64_OP_BLEU, 1, UINT64_MAX, 1 },
    { "BLEU UINT64_MAX <= 1", BRANCH_CASE_CONDITION, MY64_OP_BLEU, UINT64_MAX, 1, 0 },
    { "BGEU UINT64_MAX >= 1", BRANCH_CASE_CONDITION, MY64_OP_BGEU, UINT64_MAX, 1, 1 },
    { "BGEU 1 >= UINT64_MAX", BRANCH_CASE_CONDITION, MY64_OP_BGEU, 1, UINT64_MAX, 0 },
    { "BLT equal values", BRANCH_CASE_CONDITION, MY64_OP_BLT, 5, 5, 0 },
    { "BGT equal values", BRANCH_CASE_CONDITION, MY64_OP_BGT, 5, 5, 0 },
    { "BLE equal values", BRANCH_CASE_CONDITION, MY64_OP_BLE, 5, 5, 1 },
    { "BGE equal values", BRANCH_CASE_CONDITION, MY64_OP_BGE, 5, 5, 1 },
    { "BLTU equal values", BRANCH_CASE_CONDITION, MY64_OP_BLTU, UINT64_MAX, UINT64_MAX, 0 },
    { "BGTU equal values", BRANCH_CASE_CONDITION, MY64_OP_BGTU, UINT64_MAX, UINT64_MAX, 0 },
    { "BLEU equal values", BRANCH_CASE_CONDITION, MY64_OP_BLEU, UINT64_MAX, UINT64_MAX, 1 },
    { "BGEU equal values", BRANCH_CASE_CONDITION, MY64_OP_BGEU, UINT64_MAX, UINT64_MAX, 1 },
};
test_group_result test_branch_group(void)
{
    test_group_result result = { 0, 0 };
    size_t i;
    printf("[BRANCH]\n");
    for (i = 0; i < TEST_COUNT(branch_cases); ++i) {
        ++result.total;
        if (!run_branch_case(&branch_cases[i]))
            ++result.failed;
    }
    printf("[BRANCH] %u tests, %u failures.\n\n",
        result.total, result.failed);
    return result;
}
