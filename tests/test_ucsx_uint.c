#include "ucsx_test.h"

#include "ucsx/ucsx_alloc.h"
#include "ucsx/ucsx_uint.h"

#include <stdlib.h>

static void test_basic(void) {
    ucsx_uint v;
    ucsx_uint_init(&v);
    CHECK(ucsx_uint_is_zero(&v));
    CHECK_EQ_SIZE(ucsx_uint_bit_length(&v), 0);
    CHECK_EQ_SIZE(ucsx_uint_hex_digit_count(&v), 0);
    CHECK_EQ_U64(ucsx_uint_top_hex_digit(&v), 0);

    CHECK_STATUS(ucsx_uint_set_u64(&v, 0x1F600), UCSX_OK);
    CHECK(!ucsx_uint_is_zero(&v));
    CHECK(ucsx_uint_equals_u64(&v, 0x1F600));
    CHECK_EQ_SIZE(ucsx_uint_bit_length(&v), 17);
    CHECK_EQ_SIZE(ucsx_uint_hex_digit_count(&v), 5);
    CHECK_EQ_U64(ucsx_uint_top_hex_digit(&v), 1);

    char text[32];
    size_t len = 0;
    CHECK_STATUS(ucsx_uint_to_hex(&v, text, sizeof text, &len), UCSX_OK);
    CHECK(strcmp(text, "1F600") == 0);
    CHECK_EQ_SIZE(len, 5);

    ucsx_uint_free(&v);
}

static void test_u64_boundaries(void) {
    const uint64_t values[] = {
        0, 1, 0x7F, 0x80, 0xFF, 0xFFFF, 0x10000, 0xFFFFFFFFull,
        0x100000000ull, 0x123456789ABCDEFull, 0x7FFFFFFFFFFFFFFFull,
        0x8000000000000000ull, 0xFFFFFFFFFFFFFFFFull
    };
    for (size_t i = 0; i < sizeof values / sizeof values[0]; ++i) {
        ucsx_uint v;
        ucsx_uint_init(&v);
        CHECK_STATUS(ucsx_uint_set_u64(&v, values[i]), UCSX_OK);
        uint64_t back = 0;
        CHECK_STATUS(ucsx_uint_to_u64(&v, &back), UCSX_OK);
        CHECK_EQ_U64(back, values[i]);
        CHECK(ucsx_uint_equals_u64(&v, values[i]));
        char hex[32];
        size_t len = 0;
        CHECK_STATUS(ucsx_uint_to_hex(&v, hex, sizeof hex, &len), UCSX_OK);
        ucsx_uint parsed;
        ucsx_uint_init(&parsed);
        CHECK_STATUS(ucsx_uint_set_hex(&parsed, hex), UCSX_OK);
        CHECK(ucsx_uint_cmp(&parsed, &v) == 0);
        ucsx_uint_free(&parsed);
        ucsx_uint_free(&v);
    }
}

static void test_hex_and_big(void) {
    ucsx_uint v;
    ucsx_uint_init(&v);
    CHECK_STATUS(ucsx_uint_set_hex(&v,
        "123456789ABCDEF0123456789ABCDEF0123456789ABCDEF0123456789ABCDEF0"), UCSX_OK);
    CHECK(!ucsx_uint_is_zero(&v));

    char text[256];
    size_t len = 0;
    CHECK_STATUS(ucsx_uint_to_hex(&v, text, sizeof text, &len), UCSX_OK);
    CHECK(strcmp(text,
        "123456789ABCDEF0123456789ABCDEF0123456789ABCDEF0123456789ABCDEF0") == 0);
    CHECK_EQ_SIZE(len, 64);
    CHECK_EQ_SIZE(ucsx_uint_hex_digit_count(&v), 64);
    CHECK_EQ_SIZE(ucsx_uint_bit_length(&v), 253);
    CHECK_EQ_U64(ucsx_uint_top_hex_digit(&v), 1);

    uint64_t small = 0;
    CHECK_STATUS(ucsx_uint_to_u64(&v, &small), UCSX_ERR_OVERFLOW);

    /* Leading zeros and U+ prefix are accepted. */
    ucsx_uint w;
    ucsx_uint_init(&w);
    CHECK_STATUS(ucsx_uint_set_hex(&w, "U+00abc"), UCSX_OK);
    CHECK(ucsx_uint_equals_u64(&w, 0xABC));
    ucsx_uint_free(&w);

    /* An invalid string leaves the value untouched. */
    CHECK_STATUS(ucsx_uint_set_hex(&v, "12XZ"), UCSX_ERR_INVALID_ARGUMENT);
    CHECK_STATUS(ucsx_uint_to_hex(&v, text, sizeof text, &len), UCSX_OK);
    CHECK(strcmp(text,
        "123456789ABCDEF0123456789ABCDEF0123456789ABCDEF0123456789ABCDEF0") == 0);

    /* Buffer too small. */
    CHECK_STATUS(ucsx_uint_to_hex(&v, text, 8, &len), UCSX_ERR_BUFFER_TOO_SMALL);

    ucsx_uint_free(&v);
}

static void test_bits_and_shift(void) {
    ucsx_uint v;
    ucsx_uint_init(&v);
    CHECK_STATUS(ucsx_uint_set_hex(&v, "F0F0F0F0E1E2E3E4"), UCSX_OK);

    CHECK_EQ_U64(ucsx_uint_get_bits(&v, 0, 8), 0xE4);
    CHECK_EQ_U64(ucsx_uint_get_bits(&v, 0, 32), 0xE1E2E3E4);
    CHECK_EQ_U64(ucsx_uint_get_bits(&v, 28, 8), 0x0E);
    CHECK_EQ_U64(ucsx_uint_get_bits(&v, 32, 32), 0xF0F0F0F0);
    CHECK_EQ_U64(ucsx_uint_get_bits(&v, 60, 8), 0x0F); /* bits 60..67 */
    CHECK_EQ_U64(ucsx_uint_get_bits(&v, 64, 8), 0); /* beyond the value */

    /* shift_or builds the same value digit by digit. */
    ucsx_uint w;
    ucsx_uint_init(&w);
    const char* hex = "F0F0F0F0E1E2E3E4";
    for (const char* p = hex; *p; ++p) {
        unsigned d = (unsigned)(*p <= '9' ? *p - '0' : *p - 'A' + 10);
        CHECK_STATUS(ucsx_uint_shift_or(&w, 4, d), UCSX_OK);
    }
    CHECK(ucsx_uint_cmp(&w, &v) == 0);
    ucsx_uint_free(&w);
    ucsx_uint_free(&v);
}

static void test_compare_copy(void) {
    ucsx_uint a, b;
    ucsx_uint_init(&a);
    ucsx_uint_init(&b);
    CHECK(ucsx_uint_cmp(&a, &b) == 0);
    CHECK_STATUS(ucsx_uint_set_u64(&a, 5), UCSX_OK);
    CHECK(ucsx_uint_cmp(&a, &b) > 0);
    CHECK(ucsx_uint_cmp(&b, &a) < 0);
    CHECK_STATUS(ucsx_uint_copy(&b, &a), UCSX_OK);
    CHECK(ucsx_uint_cmp(&a, &b) == 0);
    CHECK_STATUS(ucsx_uint_copy(&a, &a), UCSX_OK); /* self copy */
    CHECK(ucsx_uint_equals_u64(&a, 5));
    CHECK_STATUS(ucsx_uint_set_u64(&a, 0x100000000ull), UCSX_OK);
    CHECK(ucsx_uint_cmp(&a, &b) > 0);
    ucsx_uint_free(&a);
    ucsx_uint_free(&b);
}

static size_t g_alloc_count = 0;
static size_t g_free_count = 0;

static void* counting_alloc(void* user, size_t size) {
    (void)user;
    ++g_alloc_count;
    return malloc(size);
}

static void* counting_realloc(void* user, void* pointer, size_t size) {
    (void)user;
    if (!pointer) ++g_alloc_count;
    return realloc(pointer, size);
}

static void counting_free(void* user, void* pointer) {
    (void)user;
    if (pointer) ++g_free_count;
    free(pointer);
}

static void test_allocator(void) {
    ucsx_allocator_t hooks = { counting_alloc, counting_realloc, counting_free, NULL };
    CHECK(ucsx_get_allocator() != &hooks);
    ucsx_set_allocator(&hooks);
    CHECK(ucsx_get_allocator() == &hooks);

    ucsx_uint v;
    ucsx_uint_init(&v);
    CHECK_STATUS(ucsx_uint_set_hex(&v, "123456789ABCDEF0123456789ABCDEF0123456789"), UCSX_OK);
    ucsx_uint_free(&v);

    ucsx_set_allocator(NULL);
    CHECK(ucsx_get_allocator() != &hooks);
    CHECK(g_alloc_count > 0);
    CHECK(g_free_count > 0);
}

int main(void) {
    test_basic();
    test_u64_boundaries();
    test_hex_and_big();
    test_bits_and_shift();
    test_compare_copy();
    test_allocator();
    return ucsx_test_summary("uint");
}
