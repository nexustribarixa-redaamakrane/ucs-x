#include "ucsx_test_util.h"

/* Valid UTF-16 family codes from the original proposal's examples. */
static const char* const VALID[] = {
    "0041",
    "D7FF",
    "E000",
    "FFFF",
    "D800 DC00",
    "DBFF DFFF",
    "DC04 DE80 DE00",
    "DCFF DFFF DFFF",
    "DD00 DF00 DE00 DE00",
    "DD0F DFFF DFFF DFFF",
    "DD10 DE00 DE00 DE00",
    "DD7F DFFF DFFF DFFF",
    "DDC9 DE34 DEAC DFE2 DED5 DFCD",
    "DDF0 DFFF DFFF DFFF DFFF DFFF DFFF DFFF",
    "DDF1 DE00 DE00 DE00 DE00 DE00 DE00 DE00",
    "DDFF DE09 DE91 DF45 DECF DE26 DF5E DEDE DFE0 DE48 DFA2 DF67 DF13 DEAF DE6F DEF0",
};

static void test_valid_roundtrip(void) {
    for (size_t i = 0; i < sizeof VALID / sizeof VALID[0]; ++i) {
        uint16_t units[64];
        size_t n = test_parse_units(VALID[i], units, 64, 2);
        CHECK(n != SIZE_MAX && n > 0);
        if (n == SIZE_MAX || n == 0) continue;

        ucsx_codec_options_t opts = ucsx_codec_options_make(UCSX_SPACE_INFINITY, UCSX_FORM_16);
        ucsx_uint value;
        ucsx_uint_init(&value);
        size_t read = 0;
        CHECK_STATUS(ucsx_decode(&opts, units, n, &value, &read), UCSX_OK);
        CHECK_EQ_SIZE(read, n);

        uint16_t back[64];
        size_t written = 0;
        CHECK_STATUS(ucsx_encode(&opts, &value, back, 64, &written), UCSX_OK);
        CHECK_EQ_SIZE(written, n);
        CHECK(memcmp(back, units, n * sizeof(uint16_t)) == 0);

        if (n > 1) {
            ucsx_uint scratch;
            ucsx_uint_init(&scratch);
            size_t r = 0;
            ucsx_status_t tst = ucsx_decode(&opts, units, n - 1, &scratch, &r);
            if (units[0] == 0xDDFF) {
                /* A truncated length-storage code is indistinguishable from a bad NMT. */
                CHECK(tst == UCSX_ERR_INCOMPLETE_SEQUENCE || tst == UCSX_ERR_INVALID_SEQUENCE);
            } else {
                CHECK_STATUS(tst, UCSX_ERR_INCOMPLETE_SEQUENCE);
            }
            CHECK_EQ_SIZE(r, 0);
            ucsx_uint_free(&scratch);
        }
        if (n > 1) {
            uint16_t broken[64];
            memcpy(broken, units, n * sizeof(uint16_t));
            broken[n - 1] = 0x0041;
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
    test_expect_decode(UCSX_SPACE_M, UCSX_FORM_16, 0, "DBFF DFFF", UCSX_OK, "10FFFF");
    test_expect_decode(UCSX_SPACE_G, UCSX_FORM_16, 0, "DC04 DE80 DE00", UCSX_OK, "110000");
    test_expect_decode(UCSX_SPACE_G, UCSX_FORM_16, 0, "DD0F DFFF DFFF DFFF", UCSX_OK, "7FFFFFFF");
    test_expect_decode(UCSX_SPACE_E, UCSX_FORM_16, 0, "DD10 DE00 DE00 DE00", UCSX_OK, "80000000");
    test_expect_decode(UCSX_SPACE_E, UCSX_FORM_16, 0,
                       "DDF0 DFFF DFFF DFFF DFFF DFFF DFFF DFFF", UCSX_OK,
                       "7FFFFFFFFFFFFFFF");
}

static void test_space_limits(void) {
    test_expect_encode(UCSX_SPACE_G, UCSX_FORM_16, 0, "7FFFFFFF", UCSX_OK,
                       "DD0F DFFF DFFF DFFF");
    test_expect_encode(UCSX_SPACE_G, UCSX_FORM_16, 0, "80000000",
                       UCSX_ERR_OUT_OF_RANGE, NULL);
    test_expect_encode(UCSX_SPACE_E, UCSX_FORM_16, 0, "7FFFFFFFFFFFFFFF", UCSX_OK,
                       "DDF0 DFFF DFFF DFFF DFFF DFFF DFFF DFFF");
    test_expect_encode(UCSX_SPACE_E, UCSX_FORM_16, 0, "8000000000000000",
                       UCSX_ERR_OUT_OF_RANGE, NULL);
    test_expect_decode(UCSX_SPACE_G, UCSX_FORM_16, 0, "DD10 DE00 DE00 DE00",
                       UCSX_ERR_OUT_OF_RANGE, NULL);
    test_expect_decode(UCSX_SPACE_E, UCSX_FORM_16, 0, "DDF1 DE00 DE00 DE00 DE00 DE00 DE00 DE00",
                       UCSX_ERR_OUT_OF_RANGE, NULL);
    test_expect_encode(UCSX_SPACE_INFINITY, UCSX_FORM_16, 0, "D800",
                       UCSX_ERR_SURROGATE, NULL);
    test_expect_encode(UCSX_SPACE_INFINITY, UCSX_FORM_16, 0, "DFFF",
                       UCSX_ERR_SURROGATE, NULL);
}

static void test_invalid(void) {
    test_expect_decode(UCSX_SPACE_INFINITY, UCSX_FORM_16, 0, "D800",
                       UCSX_ERR_INCOMPLETE_SEQUENCE, NULL);
    test_expect_decode(UCSX_SPACE_INFINITY, UCSX_FORM_16, 0, "D800 0041",
                       UCSX_ERR_INVALID_SEQUENCE, NULL);
    test_expect_decode(UCSX_SPACE_INFINITY, UCSX_FORM_16, 0, "DC00 DE00 DE00",
                       UCSX_ERR_INVALID_SEQUENCE, NULL);
    test_expect_decode(UCSX_SPACE_INFINITY, UCSX_FORM_16, 0, "DC03 DFFF DFFF",
                       UCSX_ERR_INVALID_SEQUENCE, NULL);
    test_expect_decode(UCSX_SPACE_INFINITY, UCSX_FORM_16, 0, "DC04 DE80",
                       UCSX_ERR_INCOMPLETE_SEQUENCE, NULL);
    test_expect_decode(UCSX_SPACE_INFINITY, UCSX_FORM_16, 0, "DC04 DE80 DC00",
                       UCSX_ERR_INVALID_SEQUENCE, NULL);
    test_expect_decode(UCSX_SPACE_INFINITY, UCSX_FORM_16, 0, "DE00",
                       UCSX_ERR_INVALID_SEQUENCE, NULL);
    test_expect_decode(UCSX_SPACE_INFINITY, UCSX_FORM_16, 0, "DFFF",
                       UCSX_ERR_INVALID_SEQUENCE, NULL);
    /* DDFF needs length-storage units. */
    test_expect_decode(UCSX_SPACE_INFINITY, UCSX_FORM_16, 0, "DDFF",
                       UCSX_ERR_INCOMPLETE_SEQUENCE, NULL);
    test_expect_decode(UCSX_SPACE_INFINITY, UCSX_FORM_16, 0, "DDFF DFFF DE00",
                       UCSX_ERR_INVALID_SEQUENCE, NULL);
    /* Non-minimal length storage: DFB4 then a zero length byte. */
    test_expect_decode(UCSX_SPACE_INFINITY, UCSX_FORM_16, 0,
                       "DDFF DFB4 DE00 DE00",
                       UCSX_ERR_INVALID_SEQUENCE, NULL);
    /* Declared NUD larger than the available units can hold. */
    test_expect_decode(UCSX_SPACE_INFINITY, UCSX_FORM_16, 0,
                       "DDFF DE01 DE00 DE00 DE00 DE00 DE00 DE00 DE00 DE00 DE00 DE00 DE00",
                       UCSX_ERR_INVALID_SEQUENCE, NULL);
    test_expect_decode(UCSX_SPACE_E, UCSX_FORM_16, 0,
                       "DDFF DE00 DE00 DE00 DE00 DE00 DE00 DE00 DE00 DE00 DE00 DE00 DE00",
                       UCSX_ERR_OUT_OF_RANGE, NULL);
}

static void test_validate_offsets(void) {
    const uint16_t text[] = { 0x0041, 0xDE00, 0x0042 };
    ucsx_codec_options_t opts = ucsx_codec_options_make(UCSX_SPACE_INFINITY, UCSX_FORM_16);
    size_t invalid = 999;
    CHECK_STATUS(ucsx_validate(&opts, text, 3, &invalid), UCSX_ERR_INVALID_SEQUENCE);
    CHECK_EQ_SIZE(invalid, 1);
    size_t count = 0;
    CHECK_STATUS(ucsx_char_count(&opts, text, 3, &count), UCSX_ERR_INVALID_SEQUENCE);
}

int main(void) {
    test_valid_roundtrip();
    test_examples();
    test_space_limits();
    test_invalid();
    test_validate_offsets();
    return ucsx_test_summary("utf16");
}
