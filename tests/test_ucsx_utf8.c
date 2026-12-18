#include "ucsx_test_util.h"

/* Valid UTF-8 family codes from the original proposal's examples plus the
   boundaries of each code length. */
static const char* const VALID[] = {
    "41",
    "7F",
    "C2 80",
    "DF BF",
    "E0 A0 80",
    "EF BF BF",
    "F0 90 80 80",
    "F4 8F BF BF",
    "F4 90 80 80",
    "F7 BF BF BF",
    "F8 88 80 80 80",
    "FB BF BF BF BF",
    "FC 84 80 80 80 80",
    "FD BF BF BF BF BF",
    "FE 82 80 80 80 80 80",
    "FE BF BF BF BF BF BF",
    "FF 80 80 80 80 80 81 80 80 80 80 80 80",
    "FF 80 87 BF BF BF BF BF BF BF BF BF BF",
    "FF 80 88 80 80 80 80 80 80 80 80 80 80",
    "FF 9F BF BF BF BF BF BF BF BF BF BF BF",
    "FF A0 A0 80 80 80 80 80 80 80 80 80 80 80",
    "FF A1 80 81 80 80 80 80 80 80 80 80 80 80 80 80",
};

static void test_valid_roundtrip(void) {
    for (size_t i = 0; i < sizeof VALID / sizeof VALID[0]; ++i) {
        uint8_t units[64];
        size_t n = test_parse_units(VALID[i], units, 64, 1);
        CHECK(n != SIZE_MAX && n > 0);
        if (n == SIZE_MAX || n == 0) continue;

        /* Every space that can hold the value must accept it; UCS-∞ always. */
        ucsx_codec_options_t opts = ucsx_codec_options_make(UCSX_SPACE_INFINITY, UCSX_FORM_8);
        ucsx_uint value;
        ucsx_uint_init(&value);
        size_t read = 0;
        CHECK_STATUS(ucsx_decode(&opts, units, n, &value, &read), UCSX_OK);
        CHECK_EQ_SIZE(read, n);

        uint8_t back[64];
        size_t written = 0;
        CHECK_STATUS(ucsx_encode(&opts, &value, back, 64, &written), UCSX_OK);
        CHECK_EQ_SIZE(written, n);
        CHECK(memcmp(back, units, n) == 0);

        /* Truncating the last byte is always incomplete. */
        if (n > 1) {
            ucsx_uint scratch;
            ucsx_uint_init(&scratch);
            size_t r = 0;
            CHECK_STATUS(ucsx_decode(&opts, units, n - 1, &scratch, &r),
                         UCSX_ERR_INCOMPLETE_SEQUENCE);
            CHECK_EQ_SIZE(r, 0);
            ucsx_uint_free(&scratch);
        }

        /* A non-trailing last byte is always invalid. */
        if (n > 1) {
            uint8_t broken[64];
            memcpy(broken, units, n);
            broken[n - 1] = 0x40;
            ucsx_uint scratch;
            ucsx_uint_init(&scratch);
            size_t r = 0;
            CHECK_STATUS(ucsx_decode(&opts, broken, n, &scratch, &r),
                         UCSX_ERR_INVALID_SEQUENCE);
            CHECK_EQ_SIZE(r, 0);
            ucsx_uint_free(&scratch);
        }
        ucsx_uint_free(&value);
    }
}

static void test_space_limits(void) {
    /* U+10FFFF is the last UCS-M value; U+110000 is the first beyond. */
    test_expect_encode(UCSX_SPACE_M, UCSX_FORM_8, 0, "10FFFF", UCSX_OK, "F4 8F BF BF");
    test_expect_encode(UCSX_SPACE_M, UCSX_FORM_8, 0, "110000", UCSX_ERR_OUT_OF_RANGE, NULL);
    test_expect_encode(UCSX_SPACE_G, UCSX_FORM_8, 0, "110000", UCSX_OK, "F4 90 80 80");
    test_expect_encode(UCSX_SPACE_G, UCSX_FORM_8, 0, "7FFFFFFF", UCSX_OK, "FD BF BF BF BF BF");
    test_expect_encode(UCSX_SPACE_G, UCSX_FORM_8, 0, "80000000", UCSX_ERR_OUT_OF_RANGE, NULL);
    test_expect_encode(UCSX_SPACE_E, UCSX_FORM_8, 0, "80000000", UCSX_OK,
                       "FE 82 80 80 80 80 80");
    test_expect_encode(UCSX_SPACE_E, UCSX_FORM_8, 0, "7FFFFFFFFFFFFFFF", UCSX_OK,
                       "FF 80 87 BF BF BF BF BF BF BF BF BF BF");
    test_expect_encode(UCSX_SPACE_E, UCSX_FORM_8, 0, "8000000000000000",
                       UCSX_ERR_OUT_OF_RANGE, NULL);

    /* maxNUD applies to UCS-∞ only. */
    test_expect_encode(UCSX_SPACE_INFINITY, UCSX_FORM_8, 8, "7FFFFFFF", UCSX_OK,
                       "FD BF BF BF BF BF");
    test_expect_encode(UCSX_SPACE_INFINITY, UCSX_FORM_8, 8, "80000000",
                       UCSX_ERR_LIMIT_EXCEEDED, NULL);
    test_expect_encode(UCSX_SPACE_INFINITY, UCSX_FORM_8, 18, "7FFFFFFFFFFFFFFFFF",
                       UCSX_OK, "FF 9F BF BF BF BF BF BF BF BF BF BF BF");
    test_expect_encode(UCSX_SPACE_INFINITY, UCSX_FORM_8, 18,
                       "800000000000000000", UCSX_ERR_LIMIT_EXCEEDED, NULL);

    /* Surrogates are never scalar values. */
    test_expect_encode(UCSX_SPACE_INFINITY, UCSX_FORM_8, 0, "D800", UCSX_ERR_SURROGATE, NULL);
    test_expect_encode(UCSX_SPACE_INFINITY, UCSX_FORM_8, 0, "DFFF", UCSX_ERR_SURROGATE, NULL);
}

static void test_invalid(void) {
    /* Empty and lone trailing bytes. */
    test_expect_decode(UCSX_SPACE_INFINITY, UCSX_FORM_8, 0, "80", UCSX_ERR_INVALID_SEQUENCE, NULL);
    test_expect_decode(UCSX_SPACE_INFINITY, UCSX_FORM_8, 0, "BF", UCSX_ERR_INVALID_SEQUENCE, NULL);
    /* C0/C1 are always overlong. */
    test_expect_decode(UCSX_SPACE_INFINITY, UCSX_FORM_8, 0, "C0 80", UCSX_ERR_INVALID_SEQUENCE, NULL);
    test_expect_decode(UCSX_SPACE_INFINITY, UCSX_FORM_8, 0, "C1 BF", UCSX_ERR_INVALID_SEQUENCE, NULL);
    /* Overlong 3-, 4-, 5-, 6-, 7- and 13-byte forms. */
    test_expect_decode(UCSX_SPACE_INFINITY, UCSX_FORM_8, 0, "E0 80 80", UCSX_ERR_INVALID_SEQUENCE, NULL);
    test_expect_decode(UCSX_SPACE_INFINITY, UCSX_FORM_8, 0, "E0 9F BF", UCSX_ERR_INVALID_SEQUENCE, NULL);
    test_expect_decode(UCSX_SPACE_INFINITY, UCSX_FORM_8, 0, "F0 80 80 80", UCSX_ERR_INVALID_SEQUENCE, NULL);
    test_expect_decode(UCSX_SPACE_INFINITY, UCSX_FORM_8, 0, "F0 8F BF BF", UCSX_ERR_INVALID_SEQUENCE, NULL);
    test_expect_decode(UCSX_SPACE_INFINITY, UCSX_FORM_8, 0, "F8 80 80 80 80", UCSX_ERR_INVALID_SEQUENCE, NULL);
    test_expect_decode(UCSX_SPACE_INFINITY, UCSX_FORM_8, 0, "FC 80 80 80 80 80", UCSX_ERR_INVALID_SEQUENCE, NULL);
    test_expect_decode(UCSX_SPACE_INFINITY, UCSX_FORM_8, 0, "FE 80 80 80 80 80 80",
                       UCSX_ERR_INVALID_SEQUENCE, NULL);
    test_expect_decode(UCSX_SPACE_INFINITY, UCSX_FORM_8, 0,
                       "FF 80 80 80 80 80 80 80 80 80 80 80 80", UCSX_ERR_INVALID_SEQUENCE, NULL);
    /* Surrogates. */
    test_expect_decode(UCSX_SPACE_INFINITY, UCSX_FORM_8, 0, "ED A0 80", UCSX_ERR_SURROGATE, NULL);
    test_expect_decode(UCSX_SPACE_INFINITY, UCSX_FORM_8, 0, "ED BF BF", UCSX_ERR_SURROGATE, NULL);
    /* Bad trailing byte. */
    test_expect_decode(UCSX_SPACE_INFINITY, UCSX_FORM_8, 0, "E2 28 A1", UCSX_ERR_INVALID_SEQUENCE, NULL);
    /* Truncations. */
    test_expect_decode(UCSX_SPACE_INFINITY, UCSX_FORM_8, 0, "C2", UCSX_ERR_INCOMPLETE_SEQUENCE, NULL);
    test_expect_decode(UCSX_SPACE_INFINITY, UCSX_FORM_8, 0, "E2 82", UCSX_ERR_INCOMPLETE_SEQUENCE, NULL);
    test_expect_decode(UCSX_SPACE_INFINITY, UCSX_FORM_8, 0, "FE", UCSX_ERR_INCOMPLETE_SEQUENCE, NULL);
    test_expect_decode(UCSX_SPACE_INFINITY, UCSX_FORM_8, 0,
                       "FF 80 80 80 80 80 80 80 80 80 80 80", UCSX_ERR_INCOMPLETE_SEQUENCE, NULL);
    /* Non-minimal length storage: B4 followed by an A0 digit. */
    test_expect_decode(UCSX_SPACE_INFINITY, UCSX_FORM_8, 0,
                       "FF B4 A0 A0 80 80 80 80 80 80 80 80 80 80 80",
                       UCSX_ERR_INVALID_SEQUENCE, NULL);
    /* Declared NUD does not match the stored digits (all-zero payload). */
    test_expect_decode(UCSX_SPACE_INFINITY, UCSX_FORM_8, 0,
                       "FF A0 80 80 80 80 80 80 80 80 80 80 80 80",
                       UCSX_ERR_INVALID_SEQUENCE, NULL);
    /* Space rejections. */
    test_expect_decode(UCSX_SPACE_M, UCSX_FORM_8, 0, "F4 90 80 80", UCSX_ERR_OUT_OF_RANGE, NULL);
    test_expect_decode(UCSX_SPACE_G, UCSX_FORM_8, 0, "FE 82 80 80 80 80 80",
                       UCSX_ERR_OUT_OF_RANGE, NULL);
    test_expect_decode(UCSX_SPACE_E, UCSX_FORM_8, 0,
                       "FF A0 A0 80 80 80 80 80 80 80 80 80 80 80",
                       UCSX_ERR_OUT_OF_RANGE, NULL);
    /* maxNUD rejection. */
    test_expect_decode(UCSX_SPACE_INFINITY, UCSX_FORM_8, 8, "FE 82 80 80 80 80 80",
                       UCSX_ERR_LIMIT_EXCEEDED, NULL);
}

static void test_consume_prefix(void) {
    /* Decoding consumes exactly one code, leaving the next untouched. */
    const uint8_t text[] = { 0x41, 0xF4, 0x90, 0x80, 0x80, 0x42 };
    ucsx_codec_options_t opts = ucsx_codec_options_make(UCSX_SPACE_G, UCSX_FORM_8);
    ucsx_uint value;
    ucsx_uint_init(&value);
    size_t read = 0;
    CHECK_STATUS(ucsx_decode(&opts, text, sizeof text, &value, &read), UCSX_OK);
    CHECK_EQ_SIZE(read, 1);
    CHECK(ucsx_uint_equals_u64(&value, 0x41));
    CHECK_STATUS(ucsx_decode(&opts, text + read, sizeof text - read, &value, &read), UCSX_OK);
    CHECK_EQ_SIZE(read, 4);
    CHECK(ucsx_uint_equals_u64(&value, 0x110000));
    ucsx_uint_free(&value);
}

int main(void) {
    test_valid_roundtrip();
    test_space_limits();
    test_invalid();
    test_consume_prefix();
    return ucsx_test_summary("utf8");
}
