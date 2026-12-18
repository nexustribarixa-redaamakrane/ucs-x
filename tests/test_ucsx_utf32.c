#include "ucsx_test_util.h"

/* Valid UTF-32 family codes from the original proposal's examples. */
static const char* const VALID[] = {
    "00000041",
    "0010FFFF",
    "7FFFFFFF",
    "80000000",
    "DFFFFFFF",
    "F000000E E0000000",
    "F0123456 E789ABCD",
    "FDFFFFFF EFFFFFFF",
    "FF000000 EE000000 E0000000",
    "FF00007F EFFFFFFF EFFFFFFF",
    "FF000080 E0000000 E0000000",
    "FFAC1234 E56789AB ECDEF012 E3456789 EABCDEF0",
};

static void test_valid_roundtrip(void) {
    for (size_t i = 0; i < sizeof VALID / sizeof VALID[0]; ++i) {
        uint32_t units[64];
        size_t n = test_parse_units(VALID[i], units, 64, 4);
        CHECK(n != SIZE_MAX && n > 0);
        if (n == SIZE_MAX || n == 0) continue;

        ucsx_codec_options_t opts = ucsx_codec_options_make(UCSX_SPACE_INFINITY, UCSX_FORM_32);
        ucsx_uint value;
        ucsx_uint_init(&value);
        size_t read = 0;
        CHECK_STATUS(ucsx_decode(&opts, units, n, &value, &read), UCSX_OK);
        CHECK_EQ_SIZE(read, n);

        uint32_t back[64];
        size_t written = 0;
        CHECK_STATUS(ucsx_encode(&opts, &value, back, 64, &written), UCSX_OK);
        CHECK_EQ_SIZE(written, n);
        CHECK(memcmp(back, units, n * sizeof(uint32_t)) == 0);

        if (n > 1) {
            ucsx_uint scratch;
            ucsx_uint_init(&scratch);
            size_t r = 0;
            ucsx_status_t tst = ucsx_decode(&opts, units, n - 1, &scratch, &r);
            if (units[0] >= 0xFFA00000u) {
                /* A truncated length-storage code is indistinguishable from a bad NMT. */
                CHECK(tst == UCSX_ERR_INCOMPLETE_SEQUENCE || tst == UCSX_ERR_INVALID_SEQUENCE);
            } else {
                CHECK_STATUS(tst, UCSX_ERR_INCOMPLETE_SEQUENCE);
            }
            CHECK_EQ_SIZE(r, 0);
            ucsx_uint_free(&scratch);
        }
        if (n > 1) {
            uint32_t broken[64];
            memcpy(broken, units, n * sizeof(uint32_t));
            broken[n - 1] = 0x00000041;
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

static void test_examples(void) {
    test_expect_decode(UCSX_SPACE_M, UCSX_FORM_32, 0, "0010FFFF", UCSX_OK, "10FFFF");
    test_expect_decode(UCSX_SPACE_G, UCSX_FORM_32, 0, "7FFFFFFF", UCSX_OK, "7FFFFFFF");
    test_expect_decode(UCSX_SPACE_E, UCSX_FORM_32, 0, "F000000E E0000000", UCSX_OK, "E0000000");
    test_expect_decode(UCSX_SPACE_E, UCSX_FORM_32, 0, "FF00007F EFFFFFFF EFFFFFFF",
                       UCSX_OK, "7FFFFFFFFFFFFFFF");
    test_expect_decode(UCSX_SPACE_INFINITY, UCSX_FORM_32, 0,
                       "FFAC1234 E56789AB ECDEF012 E3456789 EABCDEF0", UCSX_OK,
                       "123456789ABCDEF0123456789ABCDEF0");
}

static void test_space_limits(void) {
    test_expect_encode(UCSX_SPACE_M, UCSX_FORM_32, 0, "110000",
                       UCSX_ERR_OUT_OF_RANGE, NULL);
    test_expect_encode(UCSX_SPACE_G, UCSX_FORM_32, 0, "80000000",
                       UCSX_ERR_OUT_OF_RANGE, NULL);
    test_expect_encode(UCSX_SPACE_E, UCSX_FORM_32, 0, "7FFFFFFFFFFFFFFF", UCSX_OK,
                       "FF00007F EFFFFFFF EFFFFFFF");
    test_expect_encode(UCSX_SPACE_E, UCSX_FORM_32, 0, "8000000000000000",
                       UCSX_ERR_OUT_OF_RANGE, NULL);
    test_expect_encode(UCSX_SPACE_INFINITY, UCSX_FORM_32, 0, "8000000000000000", UCSX_OK,
                       "FF000080 E0000000 E0000000");
    test_expect_encode(UCSX_SPACE_INFINITY, UCSX_FORM_32, 0, "D800",
                       UCSX_ERR_SURROGATE, NULL);
    test_expect_encode(UCSX_SPACE_INFINITY, UCSX_FORM_32, 0, "DFFF",
                       UCSX_ERR_SURROGATE, NULL);
}

static void test_invalid(void) {
    test_expect_decode(UCSX_SPACE_INFINITY, UCSX_FORM_32, 0, "E0000000",
                       UCSX_ERR_INVALID_SEQUENCE, NULL);
    test_expect_decode(UCSX_SPACE_INFINITY, UCSX_FORM_32, 0, "F0000000 E0000000",
                       UCSX_ERR_INVALID_SEQUENCE, NULL);
    test_expect_decode(UCSX_SPACE_INFINITY, UCSX_FORM_32, 0, "F000000D E0000000",
                       UCSX_ERR_INVALID_SEQUENCE, NULL);
    test_expect_decode(UCSX_SPACE_INFINITY, UCSX_FORM_32, 0, "F000000E 00000000",
                       UCSX_ERR_INVALID_SEQUENCE, NULL);
    test_expect_decode(UCSX_SPACE_INFINITY, UCSX_FORM_32, 0, "F000000E",
                       UCSX_ERR_INCOMPLETE_SEQUENCE, NULL);
    test_expect_decode(UCSX_SPACE_INFINITY, UCSX_FORM_32, 0, "FF000000 E0000000",
                       UCSX_ERR_INCOMPLETE_SEQUENCE, NULL);
    test_expect_decode(UCSX_SPACE_INFINITY, UCSX_FORM_32, 0,
                       "FF000000 E0000000 E0000000", UCSX_ERR_INVALID_SEQUENCE, NULL);
    test_expect_decode(UCSX_SPACE_INFINITY, UCSX_FORM_32, 0, "FFA00000",
                       UCSX_ERR_INVALID_SEQUENCE, NULL);
    test_expect_decode(UCSX_SPACE_INFINITY, UCSX_FORM_32, 0,
                       "FFA00000 E0000000 E0000000 E0000000",
                       UCSX_ERR_INVALID_SEQUENCE, NULL);
    /* Non-minimal NMT: one B, then digits 0 and 1. */
    test_expect_decode(UCSX_SPACE_INFINITY, UCSX_FORM_32, 0,
                       "FFBA0100 E0000000 E0000000",
                       UCSX_ERR_INVALID_SEQUENCE, NULL);
    test_expect_decode(UCSX_SPACE_E, UCSX_FORM_32, 0,
                       "FF000080 E0000000 E0000000",
                       UCSX_ERR_OUT_OF_RANGE, NULL);
}

static void test_validate_offsets(void) {
    const uint32_t text[] = { 0x00000041, 0xE0000000, 0x00000042 };
    ucsx_codec_options_t opts = ucsx_codec_options_make(UCSX_SPACE_INFINITY, UCSX_FORM_32);
    size_t invalid = 999;
    CHECK_STATUS(ucsx_validate(&opts, text, 3, &invalid), UCSX_ERR_INVALID_SEQUENCE);
    CHECK_EQ_SIZE(invalid, 1);
}

int main(void) {
    test_valid_roundtrip();
    test_examples();
    test_space_limits();
    test_invalid();
    test_validate_offsets();
    return ucsx_test_summary("utf32");
}
