/**
 * Tests for the UCS-X mirrors of the Unicode specification modules:
 * UTR #17, UTR #33, UAX #31, UAX #9, UAX #29, UTS #18, UAX #15, UTS #10,
 * UTS #39.
 */

#include "ucsx_test.h"

#include "ucsx/ucsx.h"

#include "unicodoid/uax/uax50_vtl.h"
#include "unicodoid/unicodoid_ucd.h"
#include "unicodoid/utr/utr59_east_asian_spacing.h"
#include "unicodoid/uts/uts46_idna_compat.h"

static void make_value(ucsx_uint* v, uint64_t value) {
    ucsx_uint_init(v);
    CHECK_STATUS(ucsx_uint_set_u64(v, value), UCSX_OK);
}

static void free_values(ucsx_uint* values, size_t count) {
    for (size_t i = 0; i < count; ++i) ucsx_uint_free(&values[i]);
}

static void init_values(ucsx_uint* values, size_t count) {
    for (size_t i = 0; i < count; ++i) ucsx_uint_init(&values[i]);
}

/* ---- UTR #17 encoding model -------------------------------------------- */

static void test_utr17(void) {
    CHECK_EQ_SIZE(ucsx_utr17_entry_count(), 20);
    ucsx_encoding_model_entry_t entry;
    CHECK(ucsx_utr17_find(UCSX_SPACE_M, UCSX_FORM_8, UCSX_ENDIAN_NONE, &entry));
    CHECK_EQ_SIZE(entry.code_unit_bits, 8);
    CHECK_EQ_SIZE(entry.max_code_units, 4);
    CHECK(strcmp(entry.form_name, "UTF-8") == 0);

    CHECK(ucsx_utr17_find(UCSX_SPACE_E, UCSX_FORM_16, UCSX_ENDIAN_LITTLE, &entry));
    CHECK_EQ_SIZE(entry.max_code_units, 8);
    CHECK(strcmp(entry.scheme_name, "UTF-E-16LE") == 0);

    CHECK(ucsx_utr17_find(UCSX_SPACE_INFINITY, UCSX_FORM_32, UCSX_ENDIAN_BIG, &entry));
    CHECK_EQ_SIZE(entry.max_code_units, 0);
    CHECK(ucsx_utr17_find(UCSX_SPACE_G, UCSX_FORM_8, UCSX_ENDIAN_LITTLE, &entry));
    CHECK(entry.scheme == UCSX_ENDIAN_NONE);
    CHECK(!ucsx_utr17_entry_at(20, &entry));

    uint64_t max = 0;
    CHECK(ucsx_utr17_max_code_point(UCSX_SPACE_G, &max));
    CHECK_EQ_U64(max, UCSX_UCS_G_MAX);
    CHECK(!ucsx_utr17_max_code_point(UCSX_SPACE_INFINITY, &max));

    ucsx_uint v;
    make_value(&v, 0x10FFFF);
    CHECK(ucsx_utr17_is_valid_scalar(UCSX_SPACE_M, &v));
    CHECK(ucsx_uint_set_u64(&v, 0x110000) == UCSX_OK);
    CHECK(!ucsx_utr17_is_valid_scalar(UCSX_SPACE_M, &v));
    CHECK(ucsx_utr17_is_valid_scalar(UCSX_SPACE_G, &v));
    ucsx_uint_free(&v);
}

/* ---- UTR #33 conformance ------------------------------------------------ */

static void test_utr33(void) {
    CHECK(ucsx_utr33_max_nud_is_standard(6));
    CHECK(ucsx_utr33_max_nud_is_standard(8));
    CHECK(ucsx_utr33_max_nud_is_standard(16));
    CHECK(ucsx_utr33_max_nud_is_standard(32));
    CHECK(ucsx_utr33_max_nud_is_standard(64));
    CHECK(ucsx_utr33_max_nud_is_standard(128));
    CHECK(!ucsx_utr33_max_nud_is_standard(0));
    CHECK(!ucsx_utr33_max_nud_is_standard(7));
    CHECK(!ucsx_utr33_max_nud_is_standard(31));
    CHECK(!ucsx_utr33_max_nud_is_standard(33));

    ucsx_conformance_declaration_t decl;
    CHECK_STATUS(ucsx_utr33_declare(UCSX_SPACE_G, 8, UCSX_CONFORM_8BIT | UCSX_CONFORM_16BIT,
                                    &decl), UCSX_OK);
    CHECK_STATUS(ucsx_utr33_validate_declaration(&decl), UCSX_OK);
    CHECK_STATUS(ucsx_utr33_declare(UCSX_SPACE_G, 16, UCSX_CONFORM_8BIT, &decl),
                 UCSX_ERR_INVALID_ARGUMENT);
    CHECK_STATUS(ucsx_utr33_declare(UCSX_SPACE_INFINITY, 16, UCSX_CONFORM_8BIT, &decl),
                 UCSX_ERR_INVALID_ARGUMENT);
    CHECK_STATUS(ucsx_utr33_declare(UCSX_SPACE_INFINITY, 32, UCSX_CONFORM_8BIT, &decl),
                 UCSX_OK);
    CHECK_STATUS(ucsx_utr33_declare(UCSX_SPACE_M, 0, 0, &decl), UCSX_ERR_INVALID_ARGUMENT);

    CHECK_STATUS(ucsx_utr33_declare(UCSX_SPACE_G, 8, UCSX_CONFORM_8BIT, &decl), UCSX_OK);
    ucsx_codec_options_t opts = ucsx_codec_options_make(UCSX_SPACE_G, UCSX_FORM_8);
    uint8_t code[8];
    size_t written = 0;
    CHECK_STATUS(ucsx_encode_u64(&opts, 0x110000, code, sizeof code, &written), UCSX_OK);
    size_t invalid = 999;
    CHECK_STATUS(ucsx_utr33_check_stream(&decl, UCSX_FORM_8, code, written, &invalid), UCSX_OK);
    CHECK_STATUS(ucsx_utr33_check_stream(&decl, UCSX_FORM_16, code, 2, &invalid),
                 UCSX_ERR_INVALID_ARGUMENT);

    const uint8_t bad[] = { 0x41, 0x80 };
    CHECK_STATUS(ucsx_utr33_check_stream(&decl, UCSX_FORM_8, bad, sizeof bad, &invalid),
                 UCSX_ERR_INVALID_SEQUENCE);
    CHECK_EQ_SIZE(invalid, 1);
}

/* ---- UAX #31 identifiers ------------------------------------------------ */

static void test_uax31(void) {
    ucsx_uint v;
    make_value(&v, 0x41);
    CHECK(ucsx_uax31_is_xid_start(&v));
    CHECK(ucsx_uax31_is_id_start(&v));
    CHECK(ucsx_uax31_is_xid_continue(&v));

    CHECK_STATUS(ucsx_uint_set_u64(&v, 0x31), UCSX_OK);
    CHECK(!ucsx_uax31_is_xid_start(&v));
    CHECK(ucsx_uax31_is_xid_continue(&v));

    CHECK_STATUS(ucsx_uint_set_u64(&v, 0x110000), UCSX_OK);
    CHECK(!ucsx_uax31_is_xid_start(&v));
    CHECK(!ucsx_uax31_is_xid_continue(&v));
    CHECK(!ucsx_uax31_is_id_start(&v));
    CHECK(!ucsx_uax31_is_id_continue(&v));
    ucsx_uint_free(&v);

    ucsx_uint seq[3];
    init_values(seq, 3);
    CHECK_STATUS(ucsx_uint_set_u64(&seq[0], 0x41), UCSX_OK);
    CHECK_STATUS(ucsx_uint_set_u64(&seq[1], 0x31), UCSX_OK);
    CHECK_STATUS(ucsx_uint_set_u64(&seq[2], 0x110000), UCSX_OK);
    CHECK(ucsx_uax31_is_valid(seq, 2));
    CHECK(!ucsx_uax31_is_valid(seq, 3));
    CHECK(ucsx_uax31_is_nfkc_stable(seq, 2));
    free_values(seq, 3);
}

/* ---- UAX #9 bidi -------------------------------------------------------- */

static void test_uax9(void) {
    ucsx_uint v;
    make_value(&v, 0x41);
    CHECK_EQ_U64(ucsx_uax9_bidi_class(&v), UNICODOID_BIDI_L);
    CHECK_STATUS(ucsx_uint_set_u64(&v, 0x05D0), UCSX_OK);
    CHECK_EQ_U64(ucsx_uax9_bidi_class(&v), UNICODOID_BIDI_R);
    CHECK_STATUS(ucsx_uint_set_u64(&v, 0x110000), UCSX_OK);
    CHECK_EQ_U64(ucsx_uax9_bidi_class(&v), UNICODOID_BIDI_L);

    CHECK_STATUS(ucsx_uint_set_u64(&v, '('), UCSX_OK);
    ucsx_uint mirrored;
    ucsx_uint_init(&mirrored);
    CHECK(ucsx_uax9_is_mirrored(&v));
    CHECK_STATUS(ucsx_uax9_mirrored_glyph(&v, &mirrored), UCSX_OK);
    CHECK(ucsx_uint_equals_u64(&mirrored, ')'));
    CHECK_STATUS(ucsx_uint_set_u64(&v, 0x110000), UCSX_OK);
    CHECK(!ucsx_uax9_is_mirrored(&v));
    CHECK_STATUS(ucsx_uax9_mirrored_glyph(&v, &mirrored), UCSX_OK);
    CHECK(ucsx_uint_equals_u64(&mirrored, 0x110000));
    ucsx_uint_free(&mirrored);
    ucsx_uint_free(&v);

    /* Extended values behave as L: they split RTL runs. */
    ucsx_uint vals[3];
    init_values(vals, 3);
    CHECK_STATUS(ucsx_uint_set_u64(&vals[0], 0x05D0), UCSX_OK);
    CHECK_STATUS(ucsx_uint_set_u64(&vals[1], 0x110000), UCSX_OK);
    CHECK_STATUS(ucsx_uint_set_u64(&vals[2], 0x05D1), UCSX_OK);
    uint8_t levels[3] = { 0, 0, 0 };
    CHECK_EQ_SIZE(ucsx_uax9_resolve_levels(vals, 3, 0, levels, 3), 3);
    CHECK_EQ_U64(levels[0], 1);
    CHECK_EQ_U64(levels[1], 0);
    CHECK_EQ_U64(levels[2], 1);

    /* Base direction AUTO follows the first strong character. */
    CHECK_EQ_U64(ucsx_uax9_paragraph_level(vals, 3, -1), 1);

    /* Two RTL characters reverse in visual order. */
    CHECK_STATUS(ucsx_uint_set_u64(&vals[1], 0x05D1), UCSX_OK);
    ucsx_uint out[3];
    init_values(out, 3);
    size_t written = 0;
    CHECK_STATUS(ucsx_uax9_visual_order(vals, 2, 0, out, 3, &written), UCSX_OK);
    CHECK_EQ_SIZE(written, 2);
    CHECK(ucsx_uint_equals_u64(&out[0], 0x05D1));
    CHECK(ucsx_uint_equals_u64(&out[1], 0x05D0));
    free_values(out, 3);
    free_values(vals, 3);
}

/* ---- UAX #29 grapheme clusters ----------------------------------------- */

static void test_uax29(void) {
    ucsx_uint seq[3];
    init_values(seq, 3);
    CHECK_STATUS(ucsx_uint_set_u64(&seq[0], 0x41), UCSX_OK);
    CHECK_STATUS(ucsx_uint_set_u64(&seq[1], 0x301), UCSX_OK);
    CHECK_STATUS(ucsx_uint_set_u64(&seq[2], 0x42), UCSX_OK);
    CHECK_EQ_SIZE(ucsx_uax29_next_grapheme(seq, 3, 0), 2);
    CHECK(!ucsx_uax29_is_grapheme_boundary(seq, 3, 1));
    CHECK(ucsx_uax29_is_grapheme_boundary(seq, 3, 2));
    CHECK(ucsx_uax29_is_grapheme_boundary(seq, 3, 0));
    CHECK(ucsx_uax29_is_grapheme_boundary(seq, 3, 3));

    /* An extended code point is a plain starter: a mark joins it. */
    CHECK_STATUS(ucsx_uint_set_u64(&seq[0], 0x110000), UCSX_OK);
    CHECK_EQ_SIZE(ucsx_uax29_next_grapheme(seq, 3, 0), 2);

    /* Two extended code points are separate clusters. */
    CHECK_STATUS(ucsx_uint_set_u64(&seq[1], 0x110001), UCSX_OK);
    CHECK_EQ_SIZE(ucsx_uax29_next_grapheme(seq, 3, 0), 1);
    CHECK(ucsx_uax29_is_grapheme_boundary(seq, 3, 1));
    free_values(seq, 3);
}

/* ---- UTS #18 property escapes ------------------------------------------ */

static void test_uts18(void) {
    CHECK_EQ_SIZE(ucsx_uts18_property_escape_length("\\p{L}"), 5);
    CHECK(ucsx_uts18_is_valid_escape("\\p{L}"));
    CHECK(!ucsx_uts18_is_valid_escape("L"));

    ucsx_uint v;
    make_value(&v, 0x41);
    ucsx_property_escape_result_t res;
    CHECK_STATUS(ucsx_uts18_property_match("\\p{Lu}", &v, &res), UCSX_OK);
    CHECK(res.matched);
    CHECK_EQ_U64(res.kind, UNICODOID_UTS18_GENERAL_CATEGORY);
    CHECK_STATUS(ucsx_uts18_property_match("\\p{Ll}", &v, &res), UCSX_OK);
    CHECK(!res.matched);
    CHECK_STATUS(ucsx_uts18_property_match("\\P{Lu}", &v, &res), UCSX_OK);
    CHECK(!res.matched);

    CHECK_STATUS(ucsx_uint_set_u64(&v, 0x110000), UCSX_OK);
    CHECK_STATUS(ucsx_uts18_property_match("\\p{Co}", &v, &res), UCSX_OK);
    CHECK(res.matched);
    CHECK_STATUS(ucsx_uts18_property_match("\\p{Cn}", &v, &res), UCSX_OK);
    CHECK(!res.matched);
    CHECK_STATUS(ucsx_uts18_property_match("\\p{Extended_Private_Use}", &v, &res), UCSX_OK);
    CHECK(res.matched);
    CHECK_STATUS(ucsx_uts18_property_match("\\p{Reserved}", &v, &res), UCSX_OK);
    CHECK(!res.matched);
    CHECK_STATUS(ucsx_uts18_property_match("\\p{Any}", &v, &res), UCSX_OK);
    CHECK(res.matched);
    CHECK_STATUS(ucsx_uts18_property_match("\\p{ASCII}", &v, &res), UCSX_OK);
    CHECK(!res.matched);
    CHECK_STATUS(ucsx_uts18_property_match("\\p{Zzzz}", &v, &res), UCSX_OK);
    CHECK(res.matched);
    CHECK_STATUS(ucsx_uts18_property_match("\\p{N}", &v, &res), UCSX_OK);
    CHECK(res.matched);
    CHECK_STATUS(ucsx_uts18_property_match("\\p{Lu}", &v, &res), UCSX_OK);
    CHECK(!res.matched);
    CHECK_STATUS(ucsx_uts18_property_match("\\p{Bogus_Property}", &v, &res), UCSX_OK);
    CHECK_EQ_U64(res.kind, UNICODOID_UTS18_INVALID);

    CHECK_STATUS(ucsx_uint_set_u64(&v, 0x200000), UCSX_OK);
    CHECK_STATUS(ucsx_uts18_property_match("\\p{Cn}", &v, &res), UCSX_OK);
    CHECK(res.matched);
    CHECK_STATUS(ucsx_uts18_property_match("\\p{Co}", &v, &res), UCSX_OK);
    CHECK(!res.matched);
    ucsx_uint_free(&v);
}

/* ---- UAX #15 normalization ---------------------------------------------- */

static void test_uax15(void) {
    const unicodoid_system_t* g8 = ucsx_system_get(UCSX_SPACE_G, UCSX_FORM_8,
                                                   UCSX_ENDIAN_NONE);
    CHECK(g8 != NULL);

    /* "A" + combining acute, extended char, "A" + combining acute. */
    const uint8_t in[] = { 0x41, 0xCC, 0x81, 0xF4, 0x90, 0x80, 0x80, 0x41, 0xCC, 0x81 };
    uint8_t out[64];
    size_t written = 0;
    CHECK_STATUS(ucsx_uax15_normalize(g8, in, sizeof in, UNICODOID_NORM_NFC,
                                      out, sizeof out, &written), UCSX_OK);
    const uint8_t expected_nfc[] = { 0xC3, 0x81, 0xF4, 0x90, 0x80, 0x80, 0xC3, 0x81 };
    CHECK_EQ_SIZE(written, sizeof expected_nfc);
    CHECK(memcmp(out, expected_nfc, sizeof expected_nfc) == 0);
    CHECK(ucsx_uax15_is_normalized(g8, out, written, UNICODOID_NORM_NFC));
    CHECK(!ucsx_uax15_is_normalized(g8, in, sizeof in, UNICODOID_NORM_NFC));

    CHECK_STATUS(ucsx_uax15_normalize(g8, in, sizeof in, UNICODOID_NORM_NFD,
                                      out, sizeof out, &written), UCSX_OK);
    CHECK_EQ_SIZE(written, sizeof in);
    CHECK(memcmp(out, in, sizeof in) == 0);

    /* Size probe and too-small buffer. */
    CHECK_STATUS(ucsx_uax15_normalize(g8, in, sizeof in, UNICODOID_NORM_NFC,
                                      NULL, 0, &written), UCSX_OK);
    CHECK_EQ_SIZE(written, sizeof expected_nfc);
    CHECK_STATUS(ucsx_uax15_normalize(g8, in, sizeof in, UNICODOID_NORM_NFC,
                                      out, 4, &written), UCSX_ERR_BUFFER_TOO_SMALL);
    CHECK_EQ_SIZE(written, sizeof expected_nfc);

    /* Extended-only content is unchanged. */
    const uint8_t ext_only[] = { 0xF4, 0x90, 0x80, 0x80 };
    CHECK_STATUS(ucsx_uax15_normalize(g8, ext_only, sizeof ext_only, UNICODOID_NORM_NFC,
                                      out, sizeof out, &written), UCSX_OK);
    CHECK_EQ_SIZE(written, sizeof ext_only);
    CHECK(memcmp(out, ext_only, sizeof ext_only) == 0);

    /* Invalid input is reported, not silently normalized. */
    const uint8_t bad[] = { 0x41, 0x80 };
    CHECK_STATUS(ucsx_uax15_normalize(g8, bad, sizeof bad, UNICODOID_NORM_NFC,
                                      out, sizeof out, &written), UCSX_ERR_INVALID_SEQUENCE);
    CHECK(!ucsx_uax15_is_normalized(g8, bad, sizeof bad, UNICODOID_NORM_NFC));
}

/* ---- UTS #10 collation -------------------------------------------------- */

static void test_uts10(void) {
    unicodoid_collation_options_t opts = unicodoid_collation_options_default();
    ucsx_uint a[2];
    ucsx_uint b[2];
    init_values(a, 2);
    init_values(b, 2);
    int cmp = 0;

    CHECK_STATUS(ucsx_uint_set_u64(&a[0], 0x41), UCSX_OK);
    CHECK_STATUS(ucsx_uint_set_u64(&b[0], 0x42), UCSX_OK);
    CHECK_STATUS(ucsx_uts10_compare(a, 1, b, 1, &opts, &cmp), UCSX_OK);
    CHECK(cmp < 0);

    /* Extended code points sort after base characters. */
    CHECK_STATUS(ucsx_uint_set_u64(&b[0], 0x110000), UCSX_OK);
    CHECK_STATUS(ucsx_uts10_compare(a, 1, b, 1, &opts, &cmp), UCSX_OK);
    CHECK(cmp < 0);

    /* Extended values order by code point. */
    CHECK_STATUS(ucsx_uint_set_u64(&a[0], 0x110000), UCSX_OK);
    CHECK_STATUS(ucsx_uint_set_u64(&b[0], 0x200000), UCSX_OK);
    CHECK_STATUS(ucsx_uts10_compare(a, 1, b, 1, &opts, &cmp), UCSX_OK);
    CHECK(cmp < 0);

    /* Equality and prefix ordering. */
    CHECK_STATUS(ucsx_uts10_compare(a, 1, a, 1, &opts, &cmp), UCSX_OK);
    CHECK_EQ_U64(cmp, 0);
    CHECK_STATUS(ucsx_uint_set_u64(&b[0], 0x41), UCSX_OK);
    CHECK_STATUS(ucsx_uint_set_u64(&b[1], 0x42), UCSX_OK);
    CHECK_STATUS(ucsx_uts10_compare(b, 2, b, 1, &opts, &cmp), UCSX_OK);
    CHECK(cmp > 0);

    /* Sort-key byte order agrees with compare for a pair of sequences. */
    uint8_t ka[64];
    uint8_t kb[64];
    size_t la = 0;
    size_t lb = 0;
    CHECK_STATUS(ucsx_uts10_sort_key(a, 1, &opts, ka, sizeof ka, &la), UCSX_OK);
    CHECK_STATUS(ucsx_uts10_sort_key(b, 2, &opts, kb, sizeof kb, &lb), UCSX_OK);
    CHECK_STATUS(ucsx_uts10_compare(a, 1, b, 2, &opts, &cmp), UCSX_OK);
    size_t n = la < lb ? la : lb;
    int key_cmp = memcmp(ka, kb, n);
    if (key_cmp == 0) key_cmp = (la < lb) ? -1 : (la > lb) ? 1 : 0;
    CHECK((key_cmp < 0) == (cmp < 0));
    CHECK((key_cmp == 0) == (cmp == 0));

    /* A NULL destination is a size probe and succeeds. */
    size_t need = 0;
    CHECK_STATUS(ucsx_uts10_sort_key(a, 1, &opts, NULL, 0, &need), UCSX_OK);
    CHECK_EQ_SIZE(need, la);
    free_values(a, 2);
    free_values(b, 2);
}

/* ---- UTS #39 security --------------------------------------------------- */

static void test_uts39(void) {
    ucsx_uint v;
    make_value(&v, 0x41);
    CHECK(!ucsx_uts39_is_restricted(&v));
    CHECK_STATUS(ucsx_uint_set_u64(&v, 0x110000), UCSX_OK);
    CHECK(ucsx_uts39_is_restricted(&v));
    CHECK_STATUS(ucsx_uint_set_u64(&v, 0x00AD), UCSX_OK); /* soft hyphen */
    CHECK(ucsx_uts39_is_restricted(&v));

    ucsx_uint mapped[4];
    init_values(mapped, 4);
    CHECK_STATUS(ucsx_uint_set_u64(&v, 0x110000), UCSX_OK);
    CHECK_EQ_SIZE(ucsx_uts39_confusable(&v, mapped, 4), 1);
    CHECK(ucsx_uint_equals_u64(&mapped[0], 0x110000));
    free_values(mapped, 4);
    ucsx_uint_free(&v);

    ucsx_uint seq[3];
    init_values(seq, 3);
    CHECK_STATUS(ucsx_uint_set_u64(&seq[0], 0x41), UCSX_OK);
    CHECK_STATUS(ucsx_uint_set_u64(&seq[1], 0x110000), UCSX_OK);
    CHECK_STATUS(ucsx_uint_set_u64(&seq[2], 0x42), UCSX_OK);
    size_t need = 0;
    CHECK_STATUS(ucsx_uts39_skeleton(seq, 3, NULL, 0, &need), UCSX_ERR_BUFFER_TOO_SMALL);
    CHECK(need >= 3);
    ucsx_uint out[8];
    init_values(out, 8);
    CHECK_STATUS(ucsx_uts39_skeleton(seq, 3, out, 8, &need), UCSX_OK);
    CHECK(need >= 3);
    bool saw_extended = false;
    for (size_t i = 0; i < need; ++i) {
        if (ucsx_uint_equals_u64(&out[i], 0x110000)) saw_extended = true;
    }
    CHECK(saw_extended);
    CHECK(ucsx_uts39_are_confusable(seq, 3, seq, 3));
    ucsx_uint other[3];
    init_values(other, 3);
    CHECK_STATUS(ucsx_uint_set_u64(&other[0], 0x41), UCSX_OK);
    CHECK_STATUS(ucsx_uint_set_u64(&other[1], 0x110001), UCSX_OK);
    CHECK_STATUS(ucsx_uint_set_u64(&other[2], 0x42), UCSX_OK);
    CHECK(!ucsx_uts39_are_confusable(seq, 3, other, 3));
    free_values(other, 3);
    free_values(out, 8);
    free_values(seq, 3);
}

/* ---- UAX #14 line breaking ---------------------------------------------- */

static void test_uax14(void) {
    ucsx_uint seq[3];
    init_values(seq, 3);
    CHECK_STATUS(ucsx_uint_set_u64(&seq[0], 0x41), UCSX_OK);
    CHECK_STATUS(ucsx_uint_set_u64(&seq[1], 0x20), UCSX_OK);
    CHECK_STATUS(ucsx_uint_set_u64(&seq[2], 0x42), UCSX_OK);
    CHECK(!ucsx_uax14_is_break(seq, 3, 1));
    CHECK(ucsx_uax14_is_break(seq, 3, 2));
    CHECK_EQ_SIZE(ucsx_uax14_next_break(seq, 3, 0), 2);

    CHECK_STATUS(ucsx_uint_set_u64(&seq[0], 0x110000), UCSX_OK);
    CHECK_EQ_U64(ucsx_uax14_line_break(&seq[0]), UNICODOID_LB_XX);
    CHECK(ucsx_uax14_is_break(seq, 3, 2));
    free_values(seq, 3);
}

/* ---- UTS #61 set notation ----------------------------------------------- */

static void test_uts61(void) {
    ucsx_uint v;
    make_value(&v, 0x110000);
    CHECK_EQ_U64(ucsx_uts61_set_membership("U+10000..U+1FFFFF", &v), 1);
    CHECK_EQ_U64(ucsx_uts61_set_membership("U+200000..U+2FFFFF", &v), 0);
    CHECK_EQ_U64(ucsx_uts61_set_membership("\\p{Co}", &v), 1);
    CHECK_EQ_U64(ucsx_uts61_set_membership("\\p{Cn}", &v), 0);
    CHECK_EQ_U64(ucsx_uts61_set_membership("[U+10000..U+1FFFFF]", &v), 1);
    CHECK_EQ_U64(ucsx_uts61_set_membership("garbage", &v), -1);

    /* Arbitrary-precision range endpoints. */
    ucsx_uint lo, hi;
    ucsx_uint_init(&lo);
    ucsx_uint_init(&hi);
    CHECK_EQ_U64(ucsx_uts61_parse_range(
        "U+100000000000000000000000000000000..U+200000000000000000000000000000000",
        &lo, &hi), 1);
    CHECK(!ucsx_uts61_in_range(&v, &lo, &hi));
    ucsx_uint big;
    ucsx_uint_init(&big);
    CHECK_STATUS(ucsx_uint_set_hex(&big, "180000000000000000000000000000000"), UCSX_OK);
    CHECK(ucsx_uts61_in_range(&big, &lo, &hi));
    CHECK_EQ_U64(ucsx_uts61_parse_range("nonsense", &lo, &hi), 0);
    ucsx_uint_free(&big);
    ucsx_uint_free(&lo);
    ucsx_uint_free(&hi);
    ucsx_uint_free(&v);

    /* UCS-M delegation. */
    make_value(&v, 0x41);
    CHECK_EQ_U64(ucsx_uts61_set_membership("\\p{Lu}", &v), 1);
    CHECK_EQ_U64(ucsx_uts61_set_membership("\\p{Ll}", &v), 0);
    CHECK_EQ_U64(ucsx_uts61_set_membership("U+0041..U+005A", &v), 1);
    ucsx_uint_free(&v);
}

/* ---- UTS #55 source code ------------------------------------------------ */

static void test_uts55(void) {
    ucsx_uint v;
    make_value(&v, 0x202E); /* RIGHT-TO-LEFT OVERRIDE */
    CHECK(ucsx_uts55_is_bidi_control(&v));
    CHECK_STATUS(ucsx_uint_set_u64(&v, 0x200D), UCSX_OK); /* ZWJ */
    CHECK(ucsx_uts55_is_joiner(&v));
    CHECK_STATUS(ucsx_uint_set_u64(&v, 0x110000), UCSX_OK);
    CHECK(!ucsx_uts55_is_bidi_control(&v));
    CHECK(!ucsx_uts55_is_joiner(&v));
    ucsx_uint_free(&v);

    ucsx_uint seq[3];
    init_values(seq, 3);
    CHECK_STATUS(ucsx_uint_set_u64(&seq[0], 0x202E), UCSX_OK);
    CHECK_STATUS(ucsx_uint_set_u64(&seq[1], 0x110000), UCSX_OK);
    CHECK_STATUS(ucsx_uint_set_u64(&seq[2], 0x41), UCSX_OK);
    CHECK_EQ_SIZE(ucsx_uts55_flag_count(seq, 3), 1);
    free_values(seq, 3);
}

/* ---- UAX #34 named sequences -------------------------------------------- */

static void test_uax34(void) {
    CHECK(ucsx_uax34_count() > 0);
    const char* name = ucsx_uax34_name_at(0);
    CHECK(name != NULL);
    if (!name) return;

    ucsx_uint seq[64];
    init_values(seq, 64);
    size_t length = 0;
    CHECK_STATUS(ucsx_uax34_sequence_for_name(name, seq, 64, &length), UCSX_OK);
    CHECK(length >= 2);
    const char* found = NULL;
    CHECK_STATUS(ucsx_uax34_name_for_sequence(seq, length, &found), UCSX_OK);
    CHECK(found != NULL && strcmp(found, name) == 0);
    CHECK(ucsx_uax34_is_registered(seq, length));
    CHECK(ucsx_uax34_name_at(ucsx_uax34_count()) == NULL);
    free_values(seq, 64);

    ucsx_uint mixed[3];
    init_values(mixed, 3);
    CHECK_STATUS(ucsx_uint_set_u64(&mixed[0], 0x41), UCSX_OK);
    CHECK_STATUS(ucsx_uint_set_u64(&mixed[1], 0x110000), UCSX_OK);
    CHECK_STATUS(ucsx_uint_set_u64(&mixed[2], 0x42), UCSX_OK);
    CHECK(!ucsx_uax34_is_registered(mixed, 3));
    CHECK_STATUS(ucsx_uax34_name_for_sequence(mixed, 3, &found), UCSX_ERR_NOT_FOUND);
    free_values(mixed, 3);

    CHECK_STATUS(ucsx_uax34_sequence_for_name("definitely not a name", seq, 64, &length),
                 UCSX_ERR_NOT_FOUND);
}

/* ---- UAX #42 UCD XML ----------------------------------------------------- */

static void test_uax42(void) {
    CHECK(ucsx_uax42_format() != NULL);
    ucsx_uint v;
    make_value(&v, 0x41);
    char buf[256];
    size_t n = ucsx_uax42_char_record(&v, buf, sizeof buf);
    CHECK(n > 0);
    CHECK(strstr(buf, "cp=\"0041\"") != NULL);
    CHECK(ucsx_uax42_is_representable(&v) == 1);

    CHECK_STATUS(ucsx_uint_set_u64(&v, 0x110000), UCSX_OK);
    n = ucsx_uax42_char_record(&v, buf, sizeof buf);
    CHECK(n > 0);
    CHECK(strstr(buf, "cp=\"110000\"") != NULL);
    CHECK(strstr(buf, "GC=\"Co\"") != NULL);
    CHECK(strstr(buf, "sc=\"Zzzz\"") != NULL);
    CHECK(strstr(buf, "ccc=\"0\"") != NULL);
    CHECK(ucsx_uax42_is_representable(&v) == 1);
    CHECK_EQ_SIZE(ucsx_uax42_char_record(&v, buf, 3), n); /* required size reported */

    CHECK_STATUS(ucsx_uint_set_u64(&v, 0x200000), UCSX_OK);
    n = ucsx_uax42_char_record(&v, buf, sizeof buf);
    CHECK(n > 0 && strstr(buf, "GC=\"Cn\"") != NULL);

    CHECK_STATUS(ucsx_uint_set_u64(&v, 0xD800), UCSX_OK);
    CHECK(ucsx_uax42_is_representable(&v) == 0);
    ucsx_uint_free(&v);
}

/* ---- UAX #50 vertical text layout --------------------------------------- */

static void test_uax50(void) {
    ucsx_uint v;
    make_value(&v, 0x110000);
    CHECK_EQ_U64(ucsx_uax50_vertical_orientation(&v), UNICODOID_VO_R);
    CHECK_EQ_U64(ucsx_uax50_resolved_orientation(&v), UNICODOID_VTL_ROTATED);
    CHECK(!ucsx_uax50_is_upright(&v));
    ucsx_uint_free(&v);
}

/* ---- UTR #25 mathematics ------------------------------------------------ */

static void test_utr25(void) {
    ucsx_uint v;
    make_value(&v, 0x1D400); /* MATHEMATICAL BOLD CAPITAL A */
    CHECK(ucsx_utr25_is_math(&v));
    CHECK(ucsx_utr25_is_math_alphanumeric(&v));
    CHECK_STATUS(ucsx_uint_set_u64(&v, 0x110000), UCSX_OK);
    CHECK(!ucsx_utr25_is_math(&v));
    CHECK(!ucsx_utr25_is_math_alphanumeric(&v));
    CHECK(!ucsx_utr25_is_operator(&v));
    ucsx_uint_free(&v);
}

/* ---- UTS #35 CLDR repertoire -------------------------------------------- */

static void test_uts35(void) {
    ucsx_uint v;
    make_value(&v, 0x41);
    CHECK(ucsx_uts35_cldr_is_repertoire(&v));
    CHECK(ucsx_uts35_cldr_version() != NULL);
    CHECK(ucsx_uts35_cldr_is_valid_locale("en-US"));

    ucsx_uts35_cldr_profile_t profile;
    CHECK_STATUS(ucsx_uts35_cldr_profile(&v, &profile), UCSX_OK);
    CHECK(profile.repertoire);
    CHECK(!profile.number);
    CHECK(profile.date_pattern);
    CHECK(profile.collatable);
    CHECK(profile.general_text);
    CHECK(profile.keyboard_text);
    CHECK(profile.message_pattern);
    CHECK(profile.person_name_text);
    CHECK(profile.supplemental_text);

    /* Repertoire boundary: extended values are outside CLDR data, but are
       legal literal text in a message pattern. */
    CHECK_STATUS(ucsx_uint_set_u64(&v, 0x110000), UCSX_OK);
    CHECK(!ucsx_uts35_cldr_is_repertoire(&v));
    CHECK_STATUS(ucsx_uts35_cldr_profile(&v, &profile), UCSX_OK);
    CHECK(!profile.repertoire);
    CHECK(!profile.number);
    CHECK(!profile.date_pattern);
    CHECK(!profile.collatable);
    CHECK(!profile.general_text);
    CHECK(!profile.keyboard_text);
    CHECK(profile.message_pattern);
    CHECK(!profile.person_name_text);
    CHECK(!profile.supplemental_text);

    CHECK_STATUS(ucsx_uint_set_u64(&v, 0xD800), UCSX_OK);
    CHECK(!ucsx_uts35_cldr_is_repertoire(&v));
    CHECK(!ucsx_uts35_cldr_general_is_text_value(&v));
    ucsx_uint_free(&v);

    /* Numbers: ASCII number syntax only. */
    ucsx_uint digits[3];
    init_values(digits, 3);
    CHECK_STATUS(ucsx_uint_set_u64(&digits[0], '1'), UCSX_OK);
    CHECK_STATUS(ucsx_uint_set_u64(&digits[1], '2'), UCSX_OK);
    CHECK_STATUS(ucsx_uint_set_u64(&digits[2], '3'), UCSX_OK);
    uint64_t parsed = 0;
    CHECK_STATUS(ucsx_uts35_cldr_numbers_parse(digits, 3, &parsed), UCSX_OK);
    CHECK_EQ_U64(parsed, 123);
    CHECK(ucsx_uts35_cldr_numbers_is_digit(&digits[0]));
    free_values(digits, 3);

    ucsx_uint mixed[2];
    init_values(mixed, 2);
    CHECK_STATUS(ucsx_uint_set_u64(&mixed[0], '9'), UCSX_OK);
    CHECK_STATUS(ucsx_uint_set_u64(&mixed[1], 0x110000), UCSX_OK);
    CHECK_STATUS(ucsx_uts35_cldr_numbers_parse(mixed, 2, &parsed), UCSX_ERR_OUT_OF_RANGE);
    CHECK(!ucsx_uts35_cldr_numbers_is_digit(&mixed[1]));
    free_values(mixed, 2);

    /* Dates: pattern fields over UCS-X values. */
    ucsx_uint pattern[5];
    init_values(pattern, 5);
    CHECK_STATUS(ucsx_uint_set_u64(&pattern[0], 'y'), UCSX_OK);
    CHECK_STATUS(ucsx_uint_set_u64(&pattern[1], 'y'), UCSX_OK);
    CHECK_STATUS(ucsx_uint_set_u64(&pattern[2], 'M'), UCSX_OK);
    CHECK_STATUS(ucsx_uint_set_u64(&pattern[3], 'd'), UCSX_OK);
    CHECK_STATUS(ucsx_uint_set_u64(&pattern[4], 0x110000), UCSX_OK);
    ucsx_uts35_date_fields_t fields;
    CHECK_STATUS(ucsx_uts35_cldr_dates_count_fields(pattern, 5, &fields),
                 UCSX_ERR_OUT_OF_RANGE);
    CHECK_STATUS(ucsx_uts35_cldr_dates_count_fields(pattern, 4, &fields), UCSX_OK);
    CHECK_EQ_SIZE(fields.year, 1);
    CHECK_EQ_SIZE(fields.month, 1);
    CHECK_EQ_SIZE(fields.day, 1);
    free_values(pattern, 5);

    /* Collation: extended values sort after base text. */
    ucsx_uint ca[1];
    ucsx_uint cb[1];
    init_values(ca, 1);
    init_values(cb, 1);
    CHECK_STATUS(ucsx_uint_set_u64(&ca[0], 'A'), UCSX_OK);
    CHECK_STATUS(ucsx_uint_set_u64(&cb[0], 0x110000), UCSX_OK);
    int cmp = 0;
    CHECK_STATUS(ucsx_uts35_cldr_collation_compare(ca, 1, cb, 1, &cmp), UCSX_OK);
    CHECK(cmp < 0);
    free_values(ca, 1);
    free_values(cb, 1);

    /* ASCII identifiers: extended code points are rejected. */
    ucsx_uint zone[2];
    init_values(zone, 2);
    CHECK_STATUS(ucsx_uint_set_u64(&zone[0], 'U'), UCSX_OK);
    CHECK_STATUS(ucsx_uint_set_u64(&zone[1], 0x110000), UCSX_OK);
    char zone_text[64];
    CHECK_STATUS(ucsx_uts35_cldr_supplemental_zone_id(zone, 2, zone_text, sizeof zone_text),
                 UCSX_ERR_OUT_OF_RANGE);
    CHECK(ucsx_uts35_cldr_supplemental_day_period(12) != NULL);
    CHECK(ucsx_uts35_cldr_supplemental_day_period_count() > 0);
    free_values(zone, 2);

    /* Message patterns: brace structure, extended literal text. */
    ucsx_uint message[5];
    init_values(message, 5);
    CHECK_STATUS(ucsx_uint_set_u64(&message[0], 'x'), UCSX_OK);
    CHECK_STATUS(ucsx_uint_set_u64(&message[1], '{'), UCSX_OK);
    CHECK_STATUS(ucsx_uint_set_u64(&message[2], '0'), UCSX_OK);
    CHECK_STATUS(ucsx_uint_set_u64(&message[3], '}'), UCSX_OK);
    CHECK_STATUS(ucsx_uint_set_u64(&message[4], 0x110000), UCSX_OK);
    ucsx_uts35_message_stats_t stats;
    CHECK_STATUS(ucsx_uts35_cldr_messageformat_scan(message, 5, &stats), UCSX_OK);
    CHECK_EQ_SIZE(stats.placeholders, 1);
    CHECK_EQ_SIZE(stats.literal_values, 1);
    CHECK_EQ_SIZE(stats.extended_values, 1);

    /* Extended value inside a placeholder is invalid. */
    CHECK_STATUS(ucsx_uint_set_u64(&message[2], 0x110000), UCSX_OK);
    CHECK_STATUS(ucsx_uts35_cldr_messageformat_scan(message, 5, &stats),
                 UCSX_ERR_INVALID_SEQUENCE);
    /* Unbalanced brace is invalid. */
    CHECK_STATUS(ucsx_uint_set_u64(&message[2], '0'), UCSX_OK);
    CHECK_STATUS(ucsx_uts35_cldr_messageformat_scan(message, 3, &stats),
                 UCSX_ERR_INVALID_SEQUENCE);
    free_values(message, 5);

    /* Person names and weekdays: extended text never matches locale data. */
    ucsx_uint name[1];
    init_values(name, 1);
    CHECK_STATUS(ucsx_uint_set_u64(&name[0], 0x110000), UCSX_OK);
    CHECK(!ucsx_uts35_cldr_person_names_is_name("en", name, 1));
    CHECK(!ucsx_uts35_cldr_general_is_weekday("en", name, 1));
    free_values(name, 1);
}

/* ---- UTS #58 links ------------------------------------------------------ */

static void test_uts58(void) {
    ucsx_uint vals[4];
    init_values(vals, 4);
    CHECK_STATUS(ucsx_uint_set_u64(&vals[0], '/'), UCSX_OK);
    CHECK_STATUS(ucsx_uint_set_u64(&vals[1], 'a'), UCSX_OK);
    CHECK_STATUS(ucsx_uint_set_u64(&vals[2], 0x110000), UCSX_OK);
    CHECK_STATUS(ucsx_uint_set_u64(&vals[3], 'b'), UCSX_OK);
    CHECK_EQ_SIZE(ucsx_uts58_link_detection_end(vals, 4, 0), 2);

    CHECK_STATUS(ucsx_uint_set_u64(&vals[0], 'a'), UCSX_OK);
    CHECK_STATUS(ucsx_uint_set_u64(&vals[1], 'b'), UCSX_OK);
    CHECK_STATUS(ucsx_uint_set_u64(&vals[2], '@'), UCSX_OK);
    CHECK_EQ_SIZE(ucsx_uts58_email_local_part_start(vals, 2), 0);
    CHECK_STATUS(ucsx_uint_set_u64(&vals[0], 0x110000), UCSX_OK);
    CHECK_EQ_SIZE(ucsx_uts58_email_local_part_start(vals, 2), 1);

    CHECK_EQ_SIZE(ucsx_uts58_minimal_escape_part(UNICODOID_URL_PART_PATH, vals, 3,
                                                 true, NULL, 0), SIZE_MAX);
    free_values(vals, 4);
}

/* ---- UTR #59 East Asian spacing ----------------------------------------- */

static void test_utr59(void) {
    ucsx_uint v;
    make_value(&v, 0x110000);
    CHECK_EQ_U64(ucsx_utr59_east_asian_spacing(&v), UNICODOID_EAS_O);
    CHECK_EQ_U64(ucsx_utr59_cluster_value(&v, 1, false, false), UNICODOID_EAS_O);
    ucsx_uint seq[2];
    init_values(seq, 2);
    CHECK_STATUS(ucsx_uint_set_u64(&seq[0], 0x110000), UCSX_OK);
    CHECK_STATUS(ucsx_uint_set_u64(&seq[1], 0x110001), UCSX_OK);
    CHECK_EQ_SIZE(ucsx_utr59_spacing_offsets(seq, 2, false, false, NULL, 0), 0);
    free_values(seq, 2);
    ucsx_uint_free(&v);
}

/* ---- Repertoire-bound reports (UAX #38/#45/#53/#57/#60, UTS #37/#46/#51,
       UTR #54/#56) -------------------------------------------------------- */

static void test_repertoire_reports(void) {
    ucsx_uint v;
    make_value(&v, 0x4E00); /* CJK ideograph */
    CHECK(ucsx_uax38_is_unified_ideograph(&v));
    CHECK(ucsx_uax38_is_cjk_block(&v));

    CHECK_STATUS(ucsx_uint_set_u64(&v, 0x1F600), UCSX_OK); /* emoji */
    CHECK(ucsx_uts51_is_emoji(&v));
    CHECK_STATUS(ucsx_uint_set_u64(&v, 0xE0100), UCSX_OK); /* IVD variation selector */
    CHECK(ucsx_uts37_is_variation_selector(&v));
    CHECK_STATUS(ucsx_uint_set_u64(&v, 0x1800), UCSX_OK); /* Mongolian */
    CHECK(ucsx_utr54_is_mongolian(&v));
    CHECK_STATUS(ucsx_uint_set_u64(&v, 0x12000), UCSX_OK); /* Cuneiform */
    CHECK(ucsx_utr56_is_cuneiform(&v));
    CHECK_STATUS(ucsx_uint_set_u64(&v, 0x13000), UCSX_OK); /* Egyptian hieroglyph */
    CHECK(ucsx_uax57_is_hieroglyph(&v));

    CHECK_STATUS(ucsx_uint_set_u64(&v, 0x41), UCSX_OK);
    CHECK_EQ_U64(ucsx_uts46_disposition(&v), UNICODOID_UTS46_MAPPED); /* A -> a */
    CHECK(!ucsx_uts51_is_emoji(&v));

    /* Extended values are private-use/reserved: none of these properties. */
    CHECK_STATUS(ucsx_uint_set_u64(&v, 0x110000), UCSX_OK);
    CHECK(!ucsx_uax38_is_unified_ideograph(&v));
    CHECK(!ucsx_uax38_is_cjk_block(&v));
    CHECK(!ucsx_uax45_is_usource(&v));
    CHECK_EQ_U64(ucsx_uax53_joining_type(&v), UNICODOID_JT_U);
    CHECK(!ucsx_uax53_is_joining_transparent(&v));
    CHECK(!ucsx_uax57_is_hieroglyph(&v));
    CHECK(!ucsx_uax60_is_ea_script(&v));
    CHECK(!ucsx_uts37_is_variation_selector(&v));
    CHECK_EQ_U64(ucsx_uts46_disposition(&v), UNICODOID_UTS46_DISALLOWED);
    CHECK(!ucsx_uts51_is_emoji(&v));
    CHECK(!ucsx_utr54_is_mongolian(&v));
    CHECK(!ucsx_utr56_is_cuneiform(&v));
    ucsx_uint_free(&v);
}

int main(void) {
    test_utr17();
    test_utr33();
    test_uax31();
    test_uax9();
    test_uax29();
    test_uts18();
    test_uax15();
    test_uts10();
    test_uts39();
    test_uax14();
    test_uts61();
    test_uts55();
    test_uax34();
    test_uax42();
    test_uax50();
    test_utr25();
    test_uts35();
    test_uts58();
    test_utr59();
    test_repertoire_reports();
    return ucsx_test_summary("algorithms");
}
