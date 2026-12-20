#include "test.h"
#include <stdio.h>
typedef test_group_result (*test_group_fn)(void);
int my64_run_tests(void)
{
    static const test_group_fn groups[] = {
        test_cpu_lifecycle_group,
        test_branch_group,
        test_alu_group,
        test_memory_group,
        test_immediate_group,
        test_control_group,
        test_stack_group
    };
    unsigned int total = 0;
    unsigned int failed = 0;
    unsigned int i;
    printf("my64 emulator tests\n\n");
    for (i = 0; i < TEST_COUNT(groups); ++i) {
        test_group_result result = groups[i]();
        total += result.total;
        failed += result.failed;
    }
    printf("\n%u tests, %u failures.\n", total, failed);
    return failed ? 1 : 0;
}
