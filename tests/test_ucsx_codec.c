#include "ucsx_test_util.h"

static void test_options(void) {
    ucsx_codec_options_t def = ucsx_codec_options_default();
    CHECK(def.space == UCSX_SPACE_M);
    CHECK(def.form == UCSX_FORM_8);
    CHECK_EQ_SIZE(def.max_nud, 0);
    CHECK_STATUS(ucsx_codec_options_validate(&def), UCSX_OK);

    ucsx_codec_options_t bad = def;
    bad.form = (ucsx_form_t)7;
    CHECK_STATUS(ucsx_codec_options_validate(&bad), UCSX_ERR_INVALID_ARGUMENT);
    bad = def;
    bad.space = (ucsx_space_t)9;
    CHECK_STATUS(ucsx_codec_options_validate(&bad), UCSX_ERR_INVALID_ARGUMENT);
    bad = def;
    bad.max_nud = 3;
    CHECK_STATUS(ucsx_codec_options_validate(&bad), UCSX_ERR_INVALID_ARGUMENT);
    CHECK_STATUS(ucsx_codec_options_validate(NULL), UCSX_ERR_INVALID_ARGUMENT);

    CHECK_EQ_SIZE(ucsx_unit_width(UCSX_FORM_8), 1);
    CHECK_EQ_SIZE(ucsx_unit_width(UCSX_FORM_16), 2);
    CHECK_EQ_SIZE(ucsx_unit_width(UCSX_FORM_32), 4);
    CHECK(strcmp(ucsx_form_name(UCSX_FORM_16), "16-bit") == 0);

    CHECK(strcmp(ucsx_encoding_name(UCSX_SPACE_M, UCSX_FORM_8), "UTF-8") == 0);
    CHECK(strcmp(ucsx_encoding_name(UCSX_SPACE_M, UCSX_FORM_16), "UTF-16") == 0);
    CHECK(strcmp(ucsx_encoding_name(UCSX_SPACE_M, UCSX_FORM_32), "UTF-32") == 0);
    CHECK(strcmp(ucsx_encoding_name(UCSX_SPACE_G, UCSX_FORM_8), "UTF-G-8") == 0);
    CHECK(strcmp(ucsx_encoding_name(UCSX_SPACE_E, UCSX_FORM_16), "UTF-E-16") == 0);
    CHECK(strncmp(ucsx_encoding_name(UCSX_SPACE_INFINITY, UCSX_FORM_32), "UTF-", 4) == 0);
    CHECK(strcmp(ucsx_scheme_name(UCSX_SPACE_E, UCSX_FORM_16, UCSX_ENDIAN_LITTLE),
                 "UTF-E-16LE") == 0);
    CHECK(strcmp(ucsx_scheme_name(UCSX_SPACE_G, UCSX_FORM_32, UCSX_ENDIAN_BIG),
                 "UTF-G-32BE") == 0);
    CHECK(strcmp(ucsx_scheme_name(UCSX_SPACE_M, UCSX_FORM_8, UCSX_ENDIAN_LITTLE),
                 "UTF-8") == 0);
}

static void test_sizes_and_buffers(void) {
    for (int s = 0; s <= 3; ++s) {
        for (int f = 0; f <= 2; ++f) {
            ucsx_codec_options_t opts = ucsx_codec_options_make((ucsx_space_t)s, (ucsx_form_t)f);
            ucsx_uint value;
            ucsx_uint_init(&value);
            CHECK_STATUS(ucsx_uint_set_u64(&value, 0x1F600), UCSX_OK);
            size_t need = 0;
            CHECK_STATUS(ucsx_encode_size(&opts, &value, &need), UCSX_OK);
            CHECK(need > 0);

            uint32_t buffer[8];
            size_t written = 0;
            CHECK_STATUS(ucsx_encode(&opts, &value, buffer, need, &written), UCSX_OK);
            CHECK_EQ_SIZE(written, need);

            written = 0;
            CHECK_STATUS(ucsx_encode(&opts, &value, NULL, 0, &written),
                         UCSX_ERR_BUFFER_TOO_SMALL);
            CHECK_EQ_SIZE(written, need);

            written = 0;
            CHECK_STATUS(ucsx_encode(&opts, &value, buffer, need - 1, &written),
                         UCSX_ERR_BUFFER_TOO_SMALL);
            CHECK_EQ_SIZE(written, need);
            ucsx_uint_free(&value);
        }
    }
}

static void test_u64_wrappers(void) {
    ucsx_codec_options_t opts = ucsx_codec_options_make(UCSX_SPACE_INFINITY, UCSX_FORM_8);
    uint8_t buffer[16];
    size_t written = 0;
    CHECK_STATUS(ucsx_encode_u64(&opts, 0x7FFFFFFF, buffer, sizeof buffer, &written), UCSX_OK);
    uint64_t value = 0;
    size_t read = 0;
    CHECK_STATUS(ucsx_decode_u64(&opts, buffer, written, &value, &read), UCSX_OK);
    CHECK_EQ_U64(value, 0x7FFFFFFF);

    /* A value beyond 64 bits cannot be represented by the u64 API. */
    ucsx_uint big;
    ucsx_uint_init(&big);
    CHECK_STATUS(ucsx_uint_set_hex(&big,
        "123456789ABCDEF0123456789ABCDEF0123456789ABCDEF0123456789ABCDEF0"), UCSX_OK);
    size_t big_units = 0;
    CHECK_STATUS(ucsx_encode_size(&opts, &big, &big_units), UCSX_OK);
    uint8_t big_buffer[128];
    CHECK_STATUS(ucsx_encode(&opts, &big, big_buffer, sizeof big_buffer, &big_units), UCSX_OK);
    CHECK_STATUS(ucsx_decode_u64(&opts, big_buffer, big_units, &value, &read),
                 UCSX_ERR_OVERFLOW);
    ucsx_uint_free(&big);
}

static void test_streams(void) {
    const uint64_t values[] = { 0x41, 0x10FFFF, 0x110000, 0x7FFFFFFF, 0x80000000,
                                0x123456789ull, 0x7FFFFFFFFFFFFFFFull,
                                0x8000000000000000ull, 0xFFFFFFFFFFFFFFFFull };
    const size_t value_count = sizeof values / sizeof values[0];
    for (int f = 0; f <= 2; ++f) {
        ucsx_form_t form = (ucsx_form_t)f;
        size_t width = ucsx_unit_width(form);
        ucsx_codec_options_t opts = ucsx_codec_options_make(UCSX_SPACE_INFINITY, form);
        uint32_t buffer[256];
        size_t unit_cap = sizeof buffer / width;
        size_t unit_offset = 0;
        for (size_t i = 0; i < value_count; ++i) {
            size_t w = 0;
            CHECK_STATUS(ucsx_encode_u64(&opts, values[i],
                                         (uint8_t*)buffer + unit_offset * width,
                                         unit_cap - unit_offset, &w), UCSX_OK);
            unit_offset += w;
        }
        size_t count = 0;
        CHECK_STATUS(ucsx_char_count(&opts, buffer, unit_offset, &count), UCSX_OK);
        CHECK_EQ_SIZE(count, value_count);
        size_t invalid = 999;
        CHECK_STATUS(ucsx_validate(&opts, buffer, unit_offset, &invalid), UCSX_OK);

        /* Decode the stream one code at a time. */
        size_t offset = 0;
        for (size_t i = 0; i < value_count; ++i) {
            uint64_t value = 0;
            size_t read = 0;
            CHECK_STATUS(ucsx_decode_u64(&opts, (uint8_t*)buffer + offset * width,
                                         unit_offset - offset, &value, &read), UCSX_OK);
            CHECK_EQ_U64(value, values[i]);
            offset += read;
        }
        CHECK_EQ_SIZE(offset, unit_offset);
    }
}

static void test_validate_offset(void) {
    const uint8_t text[] = { 0x41, 0xC2, 0x80, 0xFF, 0x40, 0x42 };
    ucsx_codec_options_t opts = ucsx_codec_options_make(UCSX_SPACE_INFINITY, UCSX_FORM_8);
    size_t invalid = 999;
    CHECK_STATUS(ucsx_validate(&opts, text, sizeof text, &invalid),
                 UCSX_ERR_INVALID_SEQUENCE);
    CHECK_EQ_SIZE(invalid, 3);
    size_t count = 0;
    CHECK_STATUS(ucsx_char_count(&opts, text, sizeof text, &count),
                 UCSX_ERR_INVALID_SEQUENCE);
    invalid = 999;
    CHECK_STATUS(ucsx_validate(&opts, text, 3, &invalid), UCSX_OK);
}

static void test_consume_prefix(void) {
    const uint8_t code[] = { 0xFE, 0x82, 0x80, 0x80, 0x80, 0x80, 0x80, 0x41 };
    ucsx_codec_options_t opts = ucsx_codec_options_make(UCSX_SPACE_E, UCSX_FORM_8);
    ucsx_uint value;
    ucsx_uint_init(&value);
    size_t read = 0;
    CHECK_STATUS(ucsx_decode(&opts, code, sizeof code, &value, &read), UCSX_OK);
    CHECK_EQ_SIZE(read, 7);
    CHECK(ucsx_uint_equals_u64(&value, 0x80000000));
    CHECK_STATUS(ucsx_decode(&opts, code + read, sizeof code - read, &value, &read), UCSX_OK);
    CHECK_EQ_SIZE(read, 1);
    CHECK(ucsx_uint_equals_u64(&value, 0x41));
    ucsx_uint_free(&value);
}

int main(void) {
    test_options();
    test_sizes_and_buffers();
    test_u64_wrappers();
    test_streams();
    test_validate_offset();
    test_consume_prefix();
    return ucsx_test_summary("codec");
}
