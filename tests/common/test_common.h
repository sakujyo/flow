#ifndef TEST_COMMON_H
#define TEST_COMMON_H
#include "../../isa.h"
#include <stdint.h>
#include <stddef.h>
typedef int (*test_fn)(void);
typedef struct {
    test_fn fn;
} test_case;
typedef struct {
    unsigned int total;
    unsigned int failed;
} test_group_result;
#define TEST_CASE(fn_) { fn_ }
#define TEST_COUNT(array_) (sizeof(array_) / sizeof((array_)[0]))
test_group_result test_run_group(
    const char *group, const test_case *tests, size_t count);
int run_test(
    const char *name,
    MY64_CPU *cpu,
    uint64_t max_steps,
    uint8_t reg,
    uint64_t expected
);
int run_error_test(
    const char *name,
    MY64_CPU *cpu,
    uint64_t max_steps,
    int expected_error
);
int check_memory64(
    const char *name,
    MY64_CPU *cpu,
    uint64_t address,
    uint64_t expected
);
#endif
