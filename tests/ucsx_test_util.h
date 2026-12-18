#ifndef UCSX_TEST_UTIL_H
#define UCSX_TEST_UTIL_H

/* Helpers for form-level encode/decode cases shared by the test executables. */

#include "ucsx_test.h"

#include "ucsx/ucsx.h"

#if defined(__GNUC__) || defined(__clang__)
#define UCSX_TEST_MAYBE_UNUSED __attribute__((unused))
#else
#define UCSX_TEST_MAYBE_UNUSED
#endif

static unsigned test_hex_value(char c) {
    if (c >= '0' && c <= '9') return (unsigned)(c - '0');
    if (c >= 'a' && c <= 'f') return (unsigned)(c - 'a' + 10);
    if (c >= 'A' && c <= 'F') return (unsigned)(c - 'A' + 10);
    return 16u;
}

/* Parse space-separated hex units into out.  Returns unit count or SIZE_MAX. */
static size_t test_parse_units(
    const char* text,
    void* out,
    size_t cap_units,
    unsigned unit_bytes
) {
    size_t count = 0;
    const char* p = text;
    while (*p) {
        while (*p == ' ') ++p;
        if (!*p) break;
        if (count >= cap_units) return SIZE_MAX;
        uint32_t value = 0;
        size_t digits = 0;
        while (*p && *p != ' ') {
            unsigned d = test_hex_value(*p);
            if (d > 15) return SIZE_MAX;
            value = (value << 4) | d;
            ++digits;
            ++p;
        }
        if (digits == 0 || digits > unit_bytes * 2) return SIZE_MAX;
        if (unit_bytes == 1) {
            ((uint8_t*)out)[count] = (uint8_t)value;
        } else if (unit_bytes == 2) {
            ((uint16_t*)out)[count] = (uint16_t)value;
        } else {
            ((uint32_t*)out)[count] = value;
        }
        ++count;
    }
    return count;
}

/* Encode a value and compare the units with the expected string. */
UCSX_TEST_MAYBE_UNUSED static void test_expect_encode(
    ucsx_space_t space,
    ucsx_form_t form,
    size_t max_nud,
    const char* value_hex,
    ucsx_status_t expected_status,
    const char* expected_units
) {
    ucsx_codec_options_t opts = ucsx_codec_options_make(space, form);
    opts.max_nud = max_nud;
    ucsx_uint value;
    ucsx_uint_init(&value);
    CHECK_STATUS(ucsx_uint_set_hex(&value, value_hex), UCSX_OK);

    uint32_t buffer[64];
    size_t written = 0;
    ucsx_status_t st = ucsx_encode(&opts, &value, buffer, 64, &written);
    CHECK_STATUS(st, expected_status);
    if (expected_status == UCSX_OK && expected_units) {
        uint32_t expected[64];
        size_t width = ucsx_unit_width(form);
        size_t n = test_parse_units(expected_units, expected, 64, (unsigned)width);
        CHECK(n != SIZE_MAX);
        CHECK_EQ_SIZE(written, n);
        CHECK(memcmp(buffer, expected, n * width) == 0);
    }
    ucsx_uint_free(&value);
}

/* Decode units and compare the value with the expected hex string. */
UCSX_TEST_MAYBE_UNUSED static void test_expect_decode(
    ucsx_space_t space,
    ucsx_form_t form,
    size_t max_nud,
    const char* units_text,
    ucsx_status_t expected_status,
    const char* expected_value_hex
) {
    ucsx_codec_options_t opts = ucsx_codec_options_make(space, form);
    opts.max_nud = max_nud;

    uint32_t units[64];
    size_t width = ucsx_unit_width(form);
    size_t n = test_parse_units(units_text, units, 64, (unsigned)width);
    CHECK(n != SIZE_MAX && n > 0);

    ucsx_uint value;
    ucsx_uint_init(&value);
    size_t read = 123;
    ucsx_status_t st = ucsx_decode(&opts, units, n, &value, &read);
    CHECK_STATUS(st, expected_status);
    if (expected_status == UCSX_OK && expected_value_hex) {
        char hex[512];
        size_t hex_len = 0;
        CHECK_STATUS(ucsx_uint_to_hex(&value, hex, sizeof hex, &hex_len), UCSX_OK);
        const char* expected = expected_value_hex;
        while (expected[0] == '0' && expected[1] != '\0') ++expected;
        CHECK(strcmp(hex, expected) == 0);
        CHECK_EQ_SIZE(read, n);
    } else {
        CHECK_EQ_SIZE(read, 0);
    }
    ucsx_uint_free(&value);
}

#endif /* UCSX_TEST_UTIL_H */
