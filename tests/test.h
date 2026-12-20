#ifndef MY64_TEST_H
#define MY64_TEST_H
#include "common/test_common.h"
int my64_run_tests(void);
test_group_result test_cpu_lifecycle_group(void);
test_group_result test_branch_group(void);
test_group_result test_alu_group(void);
test_group_result test_memory_group(void);
test_group_result test_immediate_group(void);
test_group_result test_control_group(void);
test_group_result test_stack_group(void);
#endif
