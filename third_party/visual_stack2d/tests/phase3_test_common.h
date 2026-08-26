#ifndef PHASE3_TEST_COMMON_H
#define PHASE3_TEST_COMMON_H

#include <stdio.h>

#ifndef PHASE3_TEST_UNUSED
#  if defined(__GNUC__) || defined(__clang__)
#    define PHASE3_TEST_UNUSED __attribute__((unused))
#  else
#    define PHASE3_TEST_UNUSED
#  endif
#endif

#define TEST_ASSERT(cond) \
    do { \
        if (!(cond)) { \
            printf("FAIL:%s:%d: %s\n", __FILE__, __LINE__, #cond); \
            return 1; \
        } \
    } while (0)

#define TEST_ASSERT_EQ_INT(expected, actual) \
    do { \
        int test_expected__ = (expected); \
        int test_actual__ = (actual); \
        if (test_expected__ != test_actual__) { \
            printf("FAIL:%s:%d: expected %d got %d\n", __FILE__, __LINE__, test_expected__, test_actual__); \
            return 1; \
        } \
    } while (0)

#define TEST_ASSERT_EQ_ULONG(expected, actual) \
    do { \
        unsigned long test_expected__ = (expected); \
        unsigned long test_actual__ = (actual); \
        if (test_expected__ != test_actual__) { \
            printf("FAIL:%s:%d: expected %lu got %lu\n", __FILE__, __LINE__, test_expected__, test_actual__); \
            return 1; \
        } \
    } while (0)

#define TEST_ASSERT_EQ_PTR(expected, actual) \
    do { \
        const void *test_expected__ = (const void*)(expected); \
        const void *test_actual__ = (const void*)(actual); \
        if (test_expected__ != test_actual__) { \
            printf("FAIL:%s:%d: expected %p got %p\n", __FILE__, __LINE__, test_expected__, test_actual__); \
            return 1; \
        } \
    } while (0)

static PHASE3_TEST_UNUSED void phase3_test_pass(const char *name)
{
    printf("PASS: %s\n", name);
}

#endif
