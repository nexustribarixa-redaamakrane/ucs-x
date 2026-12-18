/**
 * Independent test vectors.
 *
 * tests/generated/ucsx_vectors.inc is produced by tools/gen_vectors.py from
 * the original UCS-X Perl converter (https://ucsx.org/convert-script), which
 * is entirely independent of this C implementation.
 *
 * Each vector is checked for:
 *  - exact encoding in all three forms;
 *  - decoding back to the same value;
 *  - 64-bit API agreement for values that fit;
 *  - size-probe agreement;
 *  - space rejection for values outside the vector's space.
 */

#include "ucsx_test.h"

#include "ucsx/ucsx_codec.h"

typedef struct ucsx_vector {
    ucsx_space_t space;
    size_t max_nud;
    const char* hex;
    const char* u_string;
    uint8_t utf8[384];
    size_t utf8_len;
    uint16_t utf16[128];
    size_t utf16_len;
    uint32_t utf32[64];
    size_t utf32_len;
} ucsx_vector;

static const ucsx_vector UCSX_VECTORS[] = {
#include "generated/ucsx_vectors.inc"
};

static size_t ucsx_vector_count(void) {
    return sizeof(UCSX_VECTORS) / sizeof(UCSX_VECTORS[0]);
}

static void check_form(
    const ucsx_vector* vec,
    ucsx_form_t form,
    const void* expected,
    size_t expected_units
) {
    ucsx_codec_options_t opts = ucsx_codec_options_make(vec->space, form);
    opts.max_nud = vec->max_nud;

    ucsx_uint value;
    ucsx_uint_init(&value);
    CHECK_STATUS(ucsx_uint_set_hex(&value, vec->hex), UCSX_OK);

    size_t size = 0;
    CHECK_STATUS(ucsx_encode_size(&opts, &value, &size), UCSX_OK);
    CHECK_EQ_SIZE(size, expected_units);

    uint32_t buffer[128];
    memset(buffer, 0xAA, sizeof buffer);
    size_t written = 0;
    CHECK_STATUS(ucsx_encode(&opts, &value, buffer, expected_units, &written), UCSX_OK);
    CHECK_EQ_SIZE(written, expected_units);
    if (form == UCSX_FORM_8) {
        CHECK(memcmp(buffer, expected, expected_units) == 0);
    } else if (form == UCSX_FORM_16) {
        CHECK(memcmp(buffer, expected, expected_units * sizeof(uint16_t)) == 0);
    } else {
        CHECK(memcmp(buffer, expected, expected_units * sizeof(uint32_t)) == 0);
    }

    /* One unit less must fail and report the requirement. */
    if (expected_units > 0) {
        size_t short_written = 0;
        CHECK_STATUS(ucsx_encode(&opts, &value, buffer, expected_units - 1, &short_written),
                     UCSX_ERR_BUFFER_TOO_SMALL);
        CHECK_EQ_SIZE(short_written, expected_units);
    }

    ucsx_uint decoded;
    ucsx_uint_init(&decoded);
    size_t read = 0;
    CHECK_STATUS(ucsx_decode(&opts, expected, expected_units, &decoded, &read), UCSX_OK);
    CHECK_EQ_SIZE(read, expected_units);
    CHECK(ucsx_uint_cmp(&decoded, &value) == 0);

    size_t invalid = 123;
    CHECK_STATUS(ucsx_validate(&opts, expected, expected_units, &invalid), UCSX_OK);
    size_t count = 0;
    CHECK_STATUS(ucsx_char_count(&opts, expected, expected_units, &count), UCSX_OK);
    CHECK_EQ_SIZE(count, 1);

    uint64_t small = 0;
    if (ucsx_uint_to_u64(&value, &small) == UCSX_OK) {
        size_t u64_written = 0;
        CHECK_STATUS(ucsx_encode_u64(&opts, small, buffer, expected_units, &u64_written), UCSX_OK);
        CHECK_EQ_SIZE(u64_written, expected_units);
        uint64_t u64_value = 0;
        size_t u64_read = 0;
        CHECK_STATUS(ucsx_decode_u64(&opts, expected, expected_units, &u64_value, &u64_read), UCSX_OK);
        CHECK_EQ_U64(u64_value, small);
        CHECK_EQ_SIZE(u64_read, expected_units);
    } else {
        uint64_t overflow = 0;
        size_t u64_read = 0;
        CHECK_STATUS(ucsx_decode_u64(&opts, expected, expected_units, &overflow, &u64_read),
                     UCSX_ERR_OVERFLOW);
    }

    ucsx_uint_free(&decoded);
    ucsx_uint_free(&value);
}

static void test_vectors(void) {
    for (size_t i = 0; i < ucsx_vector_count(); ++i) {
        const ucsx_vector* vec = &UCSX_VECTORS[i];
        check_form(vec, UCSX_FORM_8, vec->utf8, vec->utf8_len);
        check_form(vec, UCSX_FORM_16, vec->utf16, vec->utf16_len);
        check_form(vec, UCSX_FORM_32, vec->utf32, vec->utf32_len);

        /* A value of a smaller space is also a value of every larger space. */
        for (int s = (int)vec->space + 1; s <= (int)UCSX_SPACE_INFINITY; ++s) {
            ucsx_codec_options_t opts = ucsx_codec_options_make((ucsx_space_t)s, UCSX_FORM_8);
            ucsx_uint value;
            ucsx_uint_init(&value);
            CHECK_STATUS(ucsx_uint_set_hex(&value, vec->hex), UCSX_OK);
            uint8_t buffer[384];
            size_t written = 0;
            CHECK_STATUS(ucsx_encode(&opts, &value, buffer, sizeof buffer, &written), UCSX_OK);
            CHECK_EQ_SIZE(written, vec->utf8_len);
            CHECK(memcmp(buffer, vec->utf8, vec->utf8_len) == 0);
            ucsx_uint_free(&value);
        }

        /* A smaller space accepts the value only if it fits there. */
        for (int s = 0; s < (int)vec->space; ++s) {
            ucsx_codec_options_t opts = ucsx_codec_options_make((ucsx_space_t)s, UCSX_FORM_8);
            ucsx_uint value;
            ucsx_uint_init(&value);
            CHECK_STATUS(ucsx_uint_set_hex(&value, vec->hex), UCSX_OK);
            uint8_t buffer[384];
            size_t written = 0;
            if (ucsx_space_validate((ucsx_space_t)s, &value) == UCSX_OK) {
                CHECK_STATUS(ucsx_encode(&opts, &value, buffer, sizeof buffer, &written), UCSX_OK);
                CHECK_EQ_SIZE(written, vec->utf8_len);
                CHECK(memcmp(buffer, vec->utf8, vec->utf8_len) == 0);
            } else {
                CHECK_STATUS(ucsx_encode(&opts, &value, buffer, sizeof buffer, &written),
                             UCSX_ERR_OUT_OF_RANGE);
            }
            ucsx_uint_free(&value);
        }
    }
}

int main(void) {
    test_vectors();
    return ucsx_test_summary("vectors");
}
