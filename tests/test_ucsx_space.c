#include "ucsx_test.h"

#include "ucsx/ucsx_space.h"

static void test_names_and_maxima(void) {
    CHECK(strcmp(ucsx_space_name(UCSX_SPACE_M), "UCS-M") == 0);
    CHECK(strcmp(ucsx_space_name(UCSX_SPACE_G), "UCS-G") == 0);
    CHECK(strcmp(ucsx_space_name(UCSX_SPACE_E), "UCS-E") == 0);
    CHECK(strstr(ucsx_space_name(UCSX_SPACE_INFINITY), "UCS-") != NULL);

    CHECK(ucsx_space_is_finite(UCSX_SPACE_M));
    CHECK(ucsx_space_is_finite(UCSX_SPACE_G));
    CHECK(ucsx_space_is_finite(UCSX_SPACE_E));
    CHECK(!ucsx_space_is_finite(UCSX_SPACE_INFINITY));

    uint64_t max = 0;
    CHECK(ucsx_space_max_u64(UCSX_SPACE_M, &max) && max == 0x10FFFF);
    CHECK(ucsx_space_max_u64(UCSX_SPACE_G, &max) && max == 0x7FFFFFFF);
    CHECK(ucsx_space_max_u64(UCSX_SPACE_E, &max) && max == 0x7FFFFFFFFFFFFFFFull);
    CHECK(!ucsx_space_max_u64(UCSX_SPACE_INFINITY, &max));

    CHECK_EQ_SIZE(ucsx_space_max_nud(UCSX_SPACE_M), 6);
    CHECK_EQ_SIZE(ucsx_space_max_nud(UCSX_SPACE_G), 8);
    CHECK_EQ_SIZE(ucsx_space_max_nud(UCSX_SPACE_E), 16);
    CHECK_EQ_SIZE(ucsx_space_max_nud(UCSX_SPACE_INFINITY), 0);
}

static void test_contains_and_validate(void) {
    CHECK(ucsx_space_contains_u64(UCSX_SPACE_M, 0));
    CHECK(ucsx_space_contains_u64(UCSX_SPACE_M, 0x10FFFF));
    CHECK(!ucsx_space_contains_u64(UCSX_SPACE_M, 0x110000));
    CHECK(ucsx_space_contains_u64(UCSX_SPACE_G, 0x110000));
    CHECK(ucsx_space_contains_u64(UCSX_SPACE_G, 0x7FFFFFFF));
    CHECK(!ucsx_space_contains_u64(UCSX_SPACE_G, 0x80000000));
    CHECK(ucsx_space_contains_u64(UCSX_SPACE_E, 0x80000000));
    CHECK(ucsx_space_contains_u64(UCSX_SPACE_E, 0x7FFFFFFFFFFFFFFFull));
    CHECK(!ucsx_space_contains_u64(UCSX_SPACE_E, 0x8000000000000000ull));
    CHECK(ucsx_space_contains_u64(UCSX_SPACE_INFINITY, 0xFFFFFFFFFFFFFFFFull));

    CHECK(!ucsx_is_scalar_u64(0xD800));
    CHECK(!ucsx_is_scalar_u64(0xDFFF));
    CHECK(ucsx_is_scalar_u64(0xD7FF));
    CHECK(ucsx_is_scalar_u64(0xE000));

    for (int s = 0; s <= 3; ++s) {
        ucsx_space_t space = (ucsx_space_t)s;
        CHECK_STATUS(ucsx_space_validate_u64(space, 0xD800), UCSX_ERR_SURROGATE);
        CHECK_STATUS(ucsx_space_validate_u64(space, 0xDFFF), UCSX_ERR_SURROGATE);
        CHECK_STATUS(ucsx_space_validate_u64(space, 0xE000), UCSX_OK);
    }
    CHECK_STATUS(ucsx_space_validate_u64(UCSX_SPACE_M, 0x110000), UCSX_ERR_OUT_OF_RANGE);
    CHECK_STATUS(ucsx_space_validate_u64(UCSX_SPACE_G, 0x80000000), UCSX_ERR_OUT_OF_RANGE);
    CHECK_STATUS(ucsx_space_validate_u64(UCSX_SPACE_E, 0x8000000000000000ull), UCSX_ERR_OUT_OF_RANGE);
    CHECK_STATUS(ucsx_space_validate_u64(UCSX_SPACE_INFINITY, 0xFFFFFFFFFFFFFFFFull), UCSX_OK);
}

static void test_bigint_validation(void) {
    ucsx_uint v;
    ucsx_uint_init(&v);

    /* 100-digit value: beyond every finite space, inside UCS-∞. */
    CHECK_STATUS(ucsx_uint_set_hex(&v,
        "123456789ABCDEF0123456789ABCDEF0123456789ABCDEF0123456789ABCDEF0123456789ABCDEF0123456789ABCDEF01234567"),
        UCSX_OK);
    CHECK_STATUS(ucsx_space_validate(UCSX_SPACE_M, &v), UCSX_ERR_OUT_OF_RANGE);
    CHECK_STATUS(ucsx_space_validate(UCSX_SPACE_G, &v), UCSX_ERR_OUT_OF_RANGE);
    CHECK_STATUS(ucsx_space_validate(UCSX_SPACE_E, &v), UCSX_ERR_OUT_OF_RANGE);
    CHECK_STATUS(ucsx_space_validate(UCSX_SPACE_INFINITY, &v), UCSX_OK);

    /* A big surrogate look-alike is impossible: surrogates are < 2^16. */
    CHECK_STATUS(ucsx_uint_set_u64(&v, 0xD800), UCSX_OK);
    CHECK_STATUS(ucsx_space_validate(UCSX_SPACE_INFINITY, &v), UCSX_ERR_SURROGATE);

    ucsx_uint_free(&v);
}

static void test_nud_limits(void) {
    ucsx_uint v;
    ucsx_uint_init(&v);

    /* NUD 8, top digit 7: allowed at maxNUD 8. */
    CHECK_STATUS(ucsx_uint_set_hex(&v, "7FFFFFFF"), UCSX_OK);
    CHECK_STATUS(ucsx_nud_limit_check(&v, 8), UCSX_OK);
    CHECK_STATUS(ucsx_nud_limit_check(&v, 9), UCSX_OK);
    CHECK_STATUS(ucsx_nud_limit_check(&v, 7), UCSX_ERR_LIMIT_EXCEEDED);

    /* NUD 8, top digit 8: rejected at maxNUD 8, accepted at 9. */
    CHECK_STATUS(ucsx_uint_set_hex(&v, "80000000"), UCSX_OK);
    CHECK_STATUS(ucsx_nud_limit_check(&v, 8), UCSX_ERR_LIMIT_EXCEEDED);
    CHECK_STATUS(ucsx_nud_limit_check(&v, 9), UCSX_OK);
    CHECK_STATUS(ucsx_nud_limit_check(&v, 0), UCSX_OK);

    /* A 32-digit maximum for maxNUD 32. */
    CHECK_STATUS(ucsx_uint_set_hex(&v, "7FFFFFFFFFFFFFFFFFFFFFFFFFFFFFFF"), UCSX_OK);
    CHECK_STATUS(ucsx_nud_limit_check(&v, 32), UCSX_OK);
    CHECK_STATUS(ucsx_uint_set_hex(&v, "80000000000000000000000000000000"), UCSX_OK);
    CHECK_STATUS(ucsx_nud_limit_check(&v, 32), UCSX_ERR_LIMIT_EXCEEDED);
    CHECK_STATUS(ucsx_nud_limit_check(&v, 33), UCSX_OK);

    ucsx_uint_free(&v);
}

static void test_assignment(void) {
    ucsx_uint v;
    ucsx_uint_init(&v);
    CHECK(ucsx_assignment_of(&v) == UCSX_ASSIGNMENT_UNICODE);
    CHECK_STATUS(ucsx_uint_set_u64(&v, 0x10FFFF), UCSX_OK);
    CHECK(ucsx_assignment_of(&v) == UCSX_ASSIGNMENT_UNICODE);
    CHECK_STATUS(ucsx_uint_set_u64(&v, 0x110000), UCSX_OK);
    CHECK(ucsx_assignment_of(&v) == UCSX_ASSIGNMENT_EXTENDED_PRIVATE_USE);
    CHECK_STATUS(ucsx_uint_set_u64(&v, 0x1FFFFF), UCSX_OK);
    CHECK(ucsx_assignment_of(&v) == UCSX_ASSIGNMENT_EXTENDED_PRIVATE_USE);
    CHECK_STATUS(ucsx_uint_set_u64(&v, 0x200000), UCSX_OK);
    CHECK(ucsx_assignment_of(&v) == UCSX_ASSIGNMENT_RESERVED);
    CHECK_STATUS(ucsx_uint_set_u64(&v, 0xDFFFFF), UCSX_OK);
    CHECK(ucsx_assignment_of(&v) == UCSX_ASSIGNMENT_RESERVED);
    CHECK_STATUS(ucsx_uint_set_u64(&v, 0xE00000), UCSX_OK);
    CHECK(ucsx_assignment_of(&v) == UCSX_ASSIGNMENT_EXTENDED_PRIVATE_USE);
    CHECK_STATUS(ucsx_uint_set_u64(&v, 0xFFFFFFFF), UCSX_OK);
    CHECK(ucsx_assignment_of(&v) == UCSX_ASSIGNMENT_EXTENDED_PRIVATE_USE);

    /* Beyond 64 bits, class is decided by the top digit. */
    CHECK_STATUS(ucsx_uint_set_hex(&v, "100000000000000000000000000000000"), UCSX_OK);
    CHECK(ucsx_assignment_of(&v) == UCSX_ASSIGNMENT_EXTENDED_PRIVATE_USE);
    CHECK_STATUS(ucsx_uint_set_hex(&v, "200000000000000000000000000000000"), UCSX_OK);
    CHECK(ucsx_assignment_of(&v) == UCSX_ASSIGNMENT_RESERVED);
    CHECK_STATUS(ucsx_uint_set_hex(&v, "F00000000000000000000000000000000"), UCSX_OK);
    CHECK(ucsx_assignment_of(&v) == UCSX_ASSIGNMENT_EXTENDED_PRIVATE_USE);
    ucsx_uint_free(&v);
}

static void test_noncharacters(void) {
    ucsx_uint v;
    ucsx_uint_init(&v);
    CHECK_STATUS(ucsx_uint_set_u64(&v, 0xFDD0), UCSX_OK);
    CHECK(ucsx_is_noncharacter(&v));
    CHECK_STATUS(ucsx_uint_set_u64(&v, 0xFDEF), UCSX_OK);
    CHECK(ucsx_is_noncharacter(&v));
    CHECK_STATUS(ucsx_uint_set_u64(&v, 0xFFFE), UCSX_OK);
    CHECK(ucsx_is_noncharacter(&v));
    CHECK_STATUS(ucsx_uint_set_u64(&v, 0x10FFFF), UCSX_OK);
    CHECK(ucsx_is_noncharacter(&v));
    CHECK_STATUS(ucsx_uint_set_u64(&v, 0x10FFFE), UCSX_OK);
    CHECK(ucsx_is_noncharacter(&v));
    CHECK_STATUS(ucsx_uint_set_u64(&v, 0x110000), UCSX_OK);
    CHECK(!ucsx_is_noncharacter(&v));
    CHECK_STATUS(ucsx_uint_set_u64(&v, 0x41), UCSX_OK);
    CHECK(!ucsx_is_noncharacter(&v));
    ucsx_uint_free(&v);
}

int main(void) {
    test_names_and_maxima();
    test_contains_and_validate();
    test_bigint_validation();
    test_nud_limits();
    test_assignment();
    test_noncharacters();
    return ucsx_test_summary("space");
}
