#include "ucsx_test.h"

#include "ucsx/ucsx.h"
#include "ucsx/uax/ucsx_uax24_script.h"
#include "ucsx/uax/ucsx_uax44_ucd.h"
#include "ucsx/utr/ucsx_utr23_property_model.h"

#include "unicodoid/unicodoid_ucd.h"

static ucsx_character_info_t info_of(uint64_t value) {
    ucsx_uint v;
    ucsx_uint_init(&v);
    CHECK_STATUS(ucsx_uint_set_u64(&v, value), UCSX_OK);
    ucsx_character_info_t info;
    CHECK_STATUS(ucsx_uax44_character_info(&v, &info), UCSX_OK);
    ucsx_uint_free(&v);
    return info;
}

static void test_ucsm_properties(void) {
    ucsx_character_info_t info = info_of(0x41);
    CHECK(info.in_ucs_m);
    CHECK(info.is_scalar);
    CHECK(info.is_assigned);
    CHECK(info.general_category == UNICODOID_CAT_UPPERCASE_LETTER);
    CHECK(info.ea_width == UNICODOID_EA_NARROW);
    CHECK(info.bidi_class == UNICODOID_BIDI_L);
    CHECK(info.xid_start);
    CHECK(info.xid_continue);
    CHECK(info.id_start);
    CHECK(info.block_name != NULL);
    CHECK(strcmp(info.block_name, "Basic Latin") == 0);

    info = info_of(0xD800);
    CHECK(info.in_ucs_m);
    CHECK(!info.is_scalar);
    CHECK(!info.is_assigned);
    CHECK(info.general_category == UNICODOID_CAT_SURROGATE);

    info = info_of(0xE000);
    CHECK(info.is_private_use);
    CHECK(info.general_category == UNICODOID_CAT_PRIVATE_USE);
    CHECK(info.is_assigned);

    info = info_of(0xFDD0);
    CHECK(info.is_noncharacter);
    CHECK(!info.is_assigned);

    info = info_of(0x10FFFF);
    CHECK(info.in_ucs_m);
    CHECK(info.is_noncharacter); /* ends in FFFF */
    CHECK(ucsx_uax44_is_noncharacter(NULL) == false);
}

static void test_extended_properties(void) {
    struct {
        uint64_t value;
        bool private_use;
    } cases[] = {
        { 0x110000, true },
        { 0x1FFFFF, true },
        { 0x200000, false },
        { 0xDFFFFF, false },
        { 0xE00000, true },
        { 0xFFFFFFFF, true },
    };
    for (size_t i = 0; i < sizeof cases / sizeof cases[0]; ++i) {
        ucsx_character_info_t info = info_of(cases[i].value);
        CHECK(!info.in_ucs_m);
        CHECK(info.is_scalar);
        CHECK(info.is_extended_private_use == cases[i].private_use);
        CHECK(info.is_reserved == !cases[i].private_use);
        CHECK(info.is_assigned == cases[i].private_use);
        CHECK(info.general_category == (cases[i].private_use ? UNICODOID_CAT_PRIVATE_USE
                                                             : UNICODOID_CAT_UNASSIGNED));
        CHECK(info.script == 0);
        CHECK(info.bidi_class == UNICODOID_BIDI_L);
        CHECK(info.ea_width == UNICODOID_EA_NEUTRAL);
        CHECK(info.combining_class == 0);
        CHECK(!info.xid_start && !info.xid_continue);
        CHECK(!info.default_ignorable);
        CHECK(info.block_name == NULL);
        CHECK(!info.is_noncharacter);
    }

    ucsx_uint v;
    ucsx_uint_init(&v);
    CHECK_STATUS(ucsx_uint_set_hex(&v, "123456789ABCDEF0123456789ABCDEF0123"), UCSX_OK);
    ucsx_character_info_t info;
    CHECK_STATUS(ucsx_uax44_character_info(&v, &info), UCSX_OK);
    CHECK(info.is_extended_private_use);
    CHECK(info.general_category == UNICODOID_CAT_PRIVATE_USE);
    ucsx_uint_free(&v);
}

static void test_script(void) {
    ucsx_uint v;
    ucsx_uint_init(&v);
    CHECK_STATUS(ucsx_uint_set_u64(&v, 0x41), UCSX_OK);
    uint16_t latin = ucsx_uax24_script(&v);
    CHECK(latin != 0);
    CHECK(strcmp(ucsx_uax24_script_name(&v), "Latin") == 0);
    CHECK(ucsx_uax24_is_script(&v, latin));

    CHECK_STATUS(ucsx_uint_set_u64(&v, 0x110000), UCSX_OK);
    CHECK_EQ_U64(ucsx_uax24_script(&v), 0);
    CHECK(strcmp(ucsx_uax24_script_name(&v), "Zzzz") == 0);
    ucsx_uint_free(&v);
}

static void test_property_model(void) {
    for (int i = 0; i < UCSX_PROP_COUNT; ++i) {
        CHECK(ucsx_property_name((ucsx_property_id_t)i) != NULL);
        CHECK(ucsx_property_short_name((ucsx_property_id_t)i) != NULL);
    }
    CHECK(ucsx_property_name(UCSX_PROP_COUNT) == NULL);
    CHECK(ucsx_property_kind(UCSX_PROP_GENERAL_CATEGORY) == UCSX_PROP_KIND_ENUMERATED);
    CHECK(ucsx_property_kind(UCSX_PROP_COMBINING_CLASS) == UCSX_PROP_KIND_NUMERIC);
    CHECK(ucsx_property_kind(UCSX_PROP_XID_START) == UCSX_PROP_KIND_BINARY);
    CHECK(ucsx_property_is_ucsx(UCSX_PROP_EXTENDED_PRIVATE_USE));
    CHECK(ucsx_property_is_ucsx(UCSX_PROP_RESERVED));
    CHECK(!ucsx_property_is_ucsx(UCSX_PROP_GENERAL_CATEGORY));

    ucsx_uint v;
    ucsx_uint_init(&v);
    uint64_t out = 0;
    CHECK_STATUS(ucsx_uint_set_u64(&v, 0x110000), UCSX_OK);
    CHECK_STATUS(ucsx_property_get(UCSX_PROP_EXTENDED_PRIVATE_USE, &v, &out), UCSX_OK);
    CHECK_EQ_U64(out, 1);
    CHECK_STATUS(ucsx_property_get(UCSX_PROP_RESERVED, &v, &out), UCSX_OK);
    CHECK_EQ_U64(out, 0);
    CHECK_STATUS(ucsx_property_get(UCSX_PROP_GENERAL_CATEGORY, &v, &out), UCSX_OK);
    CHECK_EQ_U64(out, UNICODOID_CAT_PRIVATE_USE);
    CHECK_STATUS(ucsx_property_get(UCSX_PROP_SCRIPT, &v, &out), UCSX_OK);
    CHECK_EQ_U64(out, 0);
    CHECK_STATUS(ucsx_property_get(UCSX_PROP_ASSIGNED, &v, &out), UCSX_OK);
    CHECK_EQ_U64(out, 1);

    CHECK_STATUS(ucsx_uint_set_u64(&v, 0x200000), UCSX_OK);
    CHECK_STATUS(ucsx_property_get(UCSX_PROP_RESERVED, &v, &out), UCSX_OK);
    CHECK_EQ_U64(out, 1);
    CHECK_STATUS(ucsx_property_get(UCSX_PROP_ASSIGNED, &v, &out), UCSX_OK);
    CHECK_EQ_U64(out, 0);

    CHECK(strcmp(ucsx_property_value_name(UCSX_PROP_SCRIPT, 0), "Zzzz") == 0);
    CHECK(strcmp(ucsx_property_value_name(UCSX_PROP_GENERAL_CATEGORY,
                                         UNICODOID_CAT_PRIVATE_USE), "Private_Use") == 0);
    CHECK(strcmp(ucsx_property_value_name(UCSX_PROP_BIDI_CLASS, UNICODOID_BIDI_L), "L") == 0);
    CHECK(strcmp(ucsx_property_value_name(UCSX_PROP_XID_START, 1), "Yes") == 0);
    CHECK(ucsx_property_value_name(UCSX_PROP_COMBINING_CLASS, 0) == NULL);
    ucsx_uint_free(&v);
}

int main(void) {
    test_ucsm_properties();
    test_extended_properties();
    test_script();
    test_property_model();
    return ucsx_test_summary("properties");
}
