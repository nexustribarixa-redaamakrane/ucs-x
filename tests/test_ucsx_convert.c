#include "ucsx_test_util.h"

static void test_u_strings(void) {
    ucsx_uint v;
    ucsx_uint_init(&v);
    char text[128];
    size_t len = 0;

    CHECK_STATUS(ucsx_uint_to_u_string(&v, text, sizeof text, &len), UCSX_OK);
    CHECK(strcmp(text, "U+0000") == 0);
    CHECK_EQ_SIZE(len, 6);

    CHECK_STATUS(ucsx_uint_set_u64(&v, 0x41), UCSX_OK);
    CHECK_STATUS(ucsx_uint_to_u_string(&v, text, sizeof text, &len), UCSX_OK);
    CHECK(strcmp(text, "U+0041") == 0);

    CHECK_STATUS(ucsx_uint_set_u64(&v, 0x10FFFF), UCSX_OK);
    CHECK_STATUS(ucsx_uint_to_u_string(&v, text, sizeof text, &len), UCSX_OK);
    CHECK(strcmp(text, "U+10FFFF") == 0);

    CHECK_STATUS(ucsx_uint_set_u64(&v, 0x110000), UCSX_OK);
    CHECK_STATUS(ucsx_uint_to_u_string(&v, text, sizeof text, &len), UCSX_OK);
    CHECK(strcmp(text, "U+110000") == 0);

    CHECK_STATUS(ucsx_uint_set_hex(&v,
        "123456789ABCDEF0123456789ABCDEF0123456789ABCDEF0"), UCSX_OK);
    CHECK_STATUS(ucsx_uint_to_u_string(&v, text, sizeof text, &len), UCSX_OK);
    CHECK(strcmp(text, "U+123456789ABCDEF0123456789ABCDEF0123456789ABCDEF0") == 0);

    CHECK_STATUS(ucsx_uint_to_u_string(&v, text, 8, &len), UCSX_ERR_BUFFER_TOO_SMALL);
    ucsx_uint_free(&v);

    /* Parsing. */
    ucsx_uint parsed;
    ucsx_uint_init(&parsed);
    CHECK_STATUS(ucsx_uint_from_u_string("U+0041", &parsed), UCSX_OK);
    CHECK(ucsx_uint_equals_u64(&parsed, 0x41));
    CHECK_STATUS(ucsx_uint_from_u_string("10FFFF", &parsed), UCSX_OK);
    CHECK(ucsx_uint_equals_u64(&parsed, 0x10FFFF));
    CHECK_STATUS(ucsx_uint_from_u_string("u+41", &parsed), UCSX_ERR_INVALID_ARGUMENT);
    CHECK_STATUS(ucsx_uint_from_u_string("U+", &parsed), UCSX_ERR_INVALID_ARGUMENT);
    CHECK_STATUS(ucsx_uint_from_u_string("", &parsed), UCSX_ERR_INVALID_ARGUMENT);
    CHECK_STATUS(ucsx_uint_from_u_string("U+GG", &parsed), UCSX_ERR_INVALID_ARGUMENT);
    CHECK_STATUS(ucsx_uint_from_u_string("U+_41", &parsed), UCSX_ERR_INVALID_ARGUMENT);
    CHECK_STATUS(ucsx_uint_from_u_string("U+41_", &parsed), UCSX_ERR_INVALID_ARGUMENT);
    CHECK_STATUS(ucsx_uint_from_u_string("U+4__1", &parsed), UCSX_ERR_INVALID_ARGUMENT);
    CHECK_STATUS(ucsx_uint_from_u_string("U+FFF_FFFF", &parsed), UCSX_OK);
    CHECK(ucsx_uint_equals_u64(&parsed, 0xFFFFFFF));
    ucsx_uint_free(&parsed);
}

static void test_convert_one(void) {
    const uint8_t src[] = { 0xF4, 0x90, 0x80, 0x80 }; /* U+110000 in UTF-G-8 */
    uint16_t dst[8];
    size_t in_read = 0;
    size_t out_written = 0;
    CHECK_STATUS(ucsx_convert_one(
        &(ucsx_codec_options_t) { UCSX_SPACE_G, UCSX_FORM_8, 0 },
        src, sizeof src, &in_read,
        &(ucsx_codec_options_t) { UCSX_SPACE_E, UCSX_FORM_16, 0 },
        dst, 8, &out_written), UCSX_OK);
    CHECK_EQ_SIZE(in_read, 4);
    CHECK_EQ_SIZE(out_written, 3);
    CHECK(dst[0] == 0xDC04 && dst[1] == 0xDE80 && dst[2] == 0xDE00);

    /* Destination space too small. */
    size_t r = 0, w = 0;
    CHECK_STATUS(ucsx_convert_one(
        &(ucsx_codec_options_t) { UCSX_SPACE_INFINITY, UCSX_FORM_8, 0 },
        src, sizeof src, &r,
        &(ucsx_codec_options_t) { UCSX_SPACE_M, UCSX_FORM_8, 0 },
        dst, 8, &w), UCSX_ERR_OUT_OF_RANGE);
    CHECK_EQ_SIZE(r, 0);
}

static void test_convert_all(void) {
    const uint64_t values[] = { 0x41, 0x7FF, 0x10FFFF, 0x110000, 0x7FFFFFFF,
                                0x80000000ull, 0x123456789ull };
    const size_t count = sizeof values / sizeof values[0];

    ucsx_codec_options_t utf8 = ucsx_codec_options_make(UCSX_SPACE_INFINITY, UCSX_FORM_8);
    ucsx_codec_options_t utf16 = ucsx_codec_options_make(UCSX_SPACE_INFINITY, UCSX_FORM_16);
    ucsx_codec_options_t utf32 = ucsx_codec_options_make(UCSX_SPACE_INFINITY, UCSX_FORM_32);

    uint8_t source[128];
    size_t source_units = 0;
    for (size_t i = 0; i < count; ++i) {
        size_t w = 0;
        CHECK_STATUS(ucsx_encode_u64(&utf8, values[i], source + source_units,
                                     sizeof source - source_units, &w), UCSX_OK);
        source_units += w;
    }

    uint16_t middle[128];
    size_t middle_units = 0;
    CHECK_STATUS(ucsx_convert_all(&utf8, source, source_units, &utf16,
                                  middle, 128, &middle_units), UCSX_OK);
    CHECK(middle_units > 0);

    uint32_t wide[128];
    size_t wide_units = 0;
    CHECK_STATUS(ucsx_convert_all(&utf16, middle, middle_units, &utf32,
                                  wide, 128, &wide_units), UCSX_OK);
    CHECK_EQ_SIZE(wide_units, 8); /* 0x123456789 needs two UTF-32 units */

    uint8_t back[128];
    size_t back_units = 0;
    CHECK_STATUS(ucsx_convert_all(&utf32, wide, wide_units, &utf8,
                                  back, 128, &back_units), UCSX_OK);
    CHECK_EQ_SIZE(back_units, source_units);
    CHECK(memcmp(back, source, source_units) == 0);

    /* Size probe. */
    size_t probe = 0;
    CHECK_STATUS(ucsx_convert_all(&utf8, source, source_units, &utf16,
                                  NULL, 0, &probe), UCSX_OK);
    CHECK_EQ_SIZE(probe, middle_units);

    /* Too-small destination reports the requirement. */
    size_t partial = 0;
    CHECK_STATUS(ucsx_convert_all(&utf8, source, source_units, &utf16,
                                  middle, middle_units - 1, &partial),
                 UCSX_ERR_BUFFER_TOO_SMALL);
    CHECK(partial >= middle_units);
}

static void test_byte_order(void) {
    const uint16_t u16[] = { 0x0041, 0xDC04, 0xDE80, 0xDE00 };
    uint8_t bytes[16];
    size_t n = ucsx_units_to_bytes(u16, 4, UCSX_FORM_16, UCSX_ENDIAN_BIG, bytes, sizeof bytes);
    CHECK_EQ_SIZE(n, 8);
    CHECK(bytes[0] == 0x00 && bytes[1] == 0x41);
    CHECK(bytes[2] == 0xDC && bytes[3] == 0x04);
    uint16_t back[8];
    CHECK_EQ_SIZE(ucsx_units_from_bytes(bytes, n, UCSX_FORM_16, UCSX_ENDIAN_BIG, back, 8), 4);
    CHECK(memcmp(back, u16, sizeof u16) == 0);

    n = ucsx_units_to_bytes(u16, 4, UCSX_FORM_16, UCSX_ENDIAN_LITTLE, bytes, sizeof bytes);
    CHECK(bytes[0] == 0x41 && bytes[1] == 0x00);
    CHECK(bytes[2] == 0x04 && bytes[3] == 0xDC);
    CHECK_EQ_SIZE(ucsx_units_from_bytes(bytes, n, UCSX_FORM_16, UCSX_ENDIAN_LITTLE, back, 8), 4);
    CHECK(memcmp(back, u16, sizeof u16) == 0);

    const uint32_t u32[] = { 0x12345678, 0xFFAC1234 };
    n = ucsx_units_to_bytes(u32, 2, UCSX_FORM_32, UCSX_ENDIAN_BIG, bytes, sizeof bytes);
    CHECK_EQ_SIZE(n, 8);
    CHECK(bytes[0] == 0x12 && bytes[3] == 0x78);
    uint32_t back32[4];
    CHECK_EQ_SIZE(ucsx_units_from_bytes(bytes, n, UCSX_FORM_32, UCSX_ENDIAN_BIG, back32, 4), 2);
    CHECK(back32[0] == 0x12345678 && back32[1] == 0xFFAC1234);

    /* Insufficient capacity. */
    CHECK_EQ_SIZE(ucsx_units_to_bytes(u32, 2, UCSX_FORM_32, UCSX_ENDIAN_BIG, bytes, 7), 0);
    /* A trailing partial unit is ignored. */
    CHECK_EQ_SIZE(ucsx_units_from_bytes(bytes, 6, UCSX_FORM_32, UCSX_ENDIAN_BIG, back32, 4), 1);
}

int main(void) {
    test_u_strings();
    test_convert_one();
    test_convert_all();
    test_byte_order();
    return ucsx_test_summary("convert");
}
