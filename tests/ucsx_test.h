#ifndef UCSX_TEST_H
#define UCSX_TEST_H

/* Minimal assertion framework shared by the UCS-X test executables. */

#include <stdio.h>
#include <string.h>

static int g_checks = 0;
static int g_failures = 0;

#define CHECK(cond)                                                              \
    do {                                                                         \
        ++g_checks;                                                              \
        if (!(cond)) {                                                           \
            fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);       \
            ++g_failures;                                                        \
        }                                                                        \
    } while (0)

#define CHECK_STATUS(expr, expected)                                             \
    do {                                                                         \
        int status_ = (int)(expr);                                                \
        ++g_checks;                                                              \
        if (status_ != (int)(expected)) {                                         \
            fprintf(stderr, "FAIL %s:%d: %s returned %d, expected %d\n",         \
                    __FILE__, __LINE__, #expr, status_, (int)(expected));         \
            ++g_failures;                                                        \
        }                                                                        \
    } while (0)

#define CHECK_EQ_SIZE(actual, expected)                                          \
    do {                                                                         \
        size_t a_ = (size_t)(actual);                                             \
        size_t e_ = (size_t)(expected);                                           \
        ++g_checks;                                                              \
        if (a_ != e_) {                                                          \
            fprintf(stderr, "FAIL %s:%d: %s == %zu, expected %zu\n",             \
                    __FILE__, __LINE__, #actual, a_, e_);                         \
            ++g_failures;                                                        \
        }                                                                        \
    } while (0)

#define CHECK_EQ_U64(actual, expected)                                           \
    do {                                                                         \
        unsigned long long a_ = (unsigned long long)(actual);                    \
        unsigned long long e_ = (unsigned long long)(expected);                  \
        ++g_checks;                                                              \
        if (a_ != e_) {                                                          \
            fprintf(stderr, "FAIL %s:%d: %s == %llX, expected %llX\n",           \
                    __FILE__, __LINE__, #actual, a_, e_);                         \
            ++g_failures;                                                        \
        }                                                                        \
    } while (0)

static int ucsx_test_summary(const char* suite) {
    if (g_failures == 0) {
        printf("%s: %d checks passed\n", suite, g_checks);
        return 0;
    }
    fprintf(stderr, "%s: %d of %d checks FAILED\n", suite, g_failures, g_checks);
    return 1;
}

#endif /* UCSX_TEST_H */
