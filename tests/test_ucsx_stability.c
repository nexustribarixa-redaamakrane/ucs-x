#include "ucsx_test.h"

#include "ucsx/ucsx.h"
#include "ucsx/ucsx_stability.h"

static void make_value(ucsx_uint* v, uint64_t value) {
    ucsx_uint_init(v);
    CHECK_STATUS(ucsx_uint_set_u64(v, value), UCSX_OK);
}

static void test_classes(void) {
    ucsx_uint v;
    make_value(&v, 0x41);
    CHECK(ucsx_stability_class_of(&v) == UCSX_STABILITY_UNICODE);
    CHECK(ucsx_stability_is_permanent(&v));

    CHECK_STATUS(ucsx_uint_set_u64(&v, 0xD800), UCSX_OK);
    CHECK(ucsx_stability_class_of(&v) == UCSX_STABILITY_SURROGATE);
    CHECK(ucsx_stability_is_permanent(&v));

    CHECK_STATUS(ucsx_uint_set_u64(&v, 0x110000), UCSX_OK);
    CHECK(ucsx_stability_class_of(&v) == UCSX_STABILITY_EXTENDED_PRIVATE_USE);
    CHECK(ucsx_stability_is_permanent(&v));

    CHECK_STATUS(ucsx_uint_set_u64(&v, 0x200000), UCSX_OK);
    CHECK(ucsx_stability_class_of(&v) == UCSX_STABILITY_RESERVED);
    CHECK(!ucsx_stability_is_permanent(&v));

    CHECK_STATUS(ucsx_uint_set_u64(&v, 0xE00000), UCSX_OK);
    CHECK(ucsx_stability_class_of(&v) == UCSX_STABILITY_EXTENDED_PRIVATE_USE);

    /* Beyond 64 bits the assignment rule still decides. */
    CHECK_STATUS(ucsx_uint_set_hex(&v, "123456789ABCDEF0123456789ABCDEF0123"), UCSX_OK);
    CHECK(ucsx_stability_class_of(&v) == UCSX_STABILITY_EXTENDED_PRIVATE_USE);
    CHECK_STATUS(ucsx_uint_set_hex(&v, "23456789ABCDEF0123456789ABCDEF01234"), UCSX_OK);
    CHECK(ucsx_stability_class_of(&v) == UCSX_STABILITY_RESERVED);
    ucsx_uint_free(&v);
}

static void test_levels(void) {
    CHECK(ucsx_stability_level_of(UCSX_PROP_GENERAL_CATEGORY) == UCSX_STABILITY_IMMUTABLE);
    CHECK(ucsx_stability_level_of(UCSX_PROP_SCRIPT) == UCSX_STABILITY_STABLE);
    CHECK(ucsx_stability_level_of(UCSX_PROP_COMBINING_CLASS) == UCSX_STABILITY_IMMUTABLE);
    CHECK(ucsx_stability_level_of(UCSX_PROP_RESERVED) == UCSX_STABILITY_PROVISIONAL);
    CHECK(ucsx_stability_level_of(UCSX_PROP_EXTENDED_PRIVATE_USE) == UCSX_STABILITY_IMMUTABLE);
    CHECK(ucsx_stability_level_of(UCSX_PROP_ASSIGNED) == UCSX_STABILITY_IMMUTABLE);

    CHECK(strcmp(ucsx_stability_level_name(UCSX_STABILITY_STABLE), "Stable") == 0);
    CHECK(strcmp(ucsx_stability_class_name(UCSX_STABILITY_RESERVED), "Reserved") == 0);
    CHECK(strcmp(ucsx_stability_class_name(UCSX_STABILITY_EXTENDED_PRIVATE_USE),
                 "Extended_Private_Use") == 0);
}

static void test_transitions(void) {
    CHECK(ucsx_stability_transition_allowed(UCSX_STABILITY_RESERVED,
                                            UCSX_STABILITY_EXTENDED_PRIVATE_USE));
    CHECK(ucsx_stability_transition_allowed(UCSX_STABILITY_RESERVED,
                                            UCSX_STABILITY_EXTENDED_ASSIGNED));
    CHECK(ucsx_stability_transition_allowed(UCSX_STABILITY_RESERVED,
                                            UCSX_STABILITY_RESERVED));
    CHECK(!ucsx_stability_transition_allowed(UCSX_STABILITY_EXTENDED_PRIVATE_USE,
                                             UCSX_STABILITY_RESERVED));
    CHECK(!ucsx_stability_transition_allowed(UCSX_STABILITY_EXTENDED_ASSIGNED,
                                             UCSX_STABILITY_EXTENDED_PRIVATE_USE));
    CHECK(!ucsx_stability_transition_allowed(UCSX_STABILITY_UNICODE,
                                             UCSX_STABILITY_EXTENDED_PRIVATE_USE));
    CHECK(!ucsx_stability_transition_allowed(UCSX_STABILITY_SURROGATE,
                                             UCSX_STABILITY_RESERVED));
}

static void test_max_nud(void) {
    CHECK(ucsx_stability_max_nud_allows(32, 64));
    CHECK(ucsx_stability_max_nud_allows(32, 32));
    CHECK(ucsx_stability_max_nud_allows(32, 0));
    CHECK(ucsx_stability_max_nud_allows(0, 0));
    CHECK(!ucsx_stability_max_nud_allows(64, 32));
    CHECK(!ucsx_stability_max_nud_allows(0, 32));
}

static void test_registry(void) {
    ucsx_stability_registry_t reg;
    CHECK_STATUS(ucsx_stability_registry_init(&reg), UCSX_OK);

    ucsx_uint v;
    make_value(&v, 0x110000);
    ucsx_stability_class_t cls = UCSX_STABILITY_RESERVED;
    CHECK(!ucsx_stability_registry_lookup(&reg, &v, &cls));

    CHECK_STATUS(ucsx_stability_registry_assign(&reg, &v,
                                                UCSX_STABILITY_EXTENDED_PRIVATE_USE),
                 UCSX_OK);
    CHECK(ucsx_stability_registry_lookup(&reg, &v, &cls));
    CHECK(cls == UCSX_STABILITY_EXTENDED_PRIVATE_USE);
    /* Idempotent, but never reversible. */
    CHECK_STATUS(ucsx_stability_registry_assign(&reg, &v,
                                                UCSX_STABILITY_EXTENDED_PRIVATE_USE),
                 UCSX_OK);
    CHECK_STATUS(ucsx_stability_registry_assign(&reg, &v, UCSX_STABILITY_RESERVED),
                 UCSX_ERR_POLICY_VIOLATION);

    /* A reserved position may be assigned once, and never reassigned. */
    CHECK_STATUS(ucsx_uint_set_u64(&v, 0x200000), UCSX_OK);
    CHECK_STATUS(ucsx_stability_registry_assign(&reg, &v, UCSX_STABILITY_RESERVED),
                 UCSX_OK);
    CHECK_STATUS(ucsx_stability_registry_assign(&reg, &v,
                                                UCSX_STABILITY_EXTENDED_ASSIGNED),
                 UCSX_OK);
    CHECK(ucsx_stability_registry_lookup(&reg, &v, &cls));
    CHECK(cls == UCSX_STABILITY_EXTENDED_ASSIGNED);
    CHECK_STATUS(ucsx_stability_registry_assign(&reg, &v,
                                                UCSX_STABILITY_EXTENDED_PRIVATE_USE),
                 UCSX_ERR_POLICY_VIOLATION);

    /* UCS-M and surrogates are outside UCS-X's assignment authority. */
    CHECK_STATUS(ucsx_uint_set_u64(&v, 0x41), UCSX_OK);
    CHECK_STATUS(ucsx_stability_registry_assign(&reg, &v, UCSX_STABILITY_UNICODE),
                 UCSX_ERR_POLICY_VIOLATION);
    CHECK_STATUS(ucsx_uint_set_u64(&v, 0xD800), UCSX_OK);
    CHECK_STATUS(ucsx_stability_registry_assign(&reg, &v, UCSX_STABILITY_SURROGATE),
                 UCSX_ERR_POLICY_VIOLATION);

    /* Growth over many entries. */
    for (uint64_t i = 0; i < 100; ++i) {
        CHECK_STATUS(ucsx_uint_set_u64(&v, 0x120000 + i), UCSX_OK);
        CHECK_STATUS(ucsx_stability_registry_assign(&reg, &v,
                                                    UCSX_STABILITY_EXTENDED_PRIVATE_USE),
                     UCSX_OK);
    }
    CHECK_EQ_SIZE(reg.count, 102);
    ucsx_uint_free(&v);
    ucsx_stability_registry_free(&reg);
    CHECK(reg.count == 0 && reg.entries == NULL);
}

int main(void) {
    test_classes();
    test_levels();
    test_transitions();
    test_max_nud();
    test_registry();
    return ucsx_test_summary("stability");
}
