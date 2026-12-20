#include "ucsx_test.h"

#include "ucsx/ucsx.h"
#include "ucsx/ucsx_font.h"

static void test_profile(void) {
    ucsx_font_profile_t profile;
    profile.space = UCSX_SPACE_G;
    profile.max_nud = 8;
    profile.flags = UCSX_FONT_FLAG_CMAP12 | UCSX_FONT_FLAG_SIDECAR;
    profile.mapping_count = 3;

    uint8_t blob[UCSX_FONT_UCXS_SIZE];
    CHECK_STATUS(ucsx_font_profile_encode(&profile, blob), UCSX_OK);

    ucsx_font_profile_t back;
    CHECK_STATUS(ucsx_font_profile_decode(blob, &back), UCSX_OK);
    CHECK(back.space == UCSX_SPACE_G);
    CHECK_EQ_SIZE(back.max_nud, 8);
    CHECK_EQ_U64(back.flags, UCSX_FONT_FLAG_CMAP12 | UCSX_FONT_FLAG_SIDECAR);
    CHECK_EQ_U64(back.mapping_count, 3);

    blob[0] = 0;
    CHECK_STATUS(ucsx_font_profile_decode(blob, &back), UCSX_ERR_INVALID_SEQUENCE);

    profile.space = (ucsx_space_t)9;
    CHECK_STATUS(ucsx_font_profile_encode(&profile, blob), UCSX_ERR_INVALID_ARGUMENT);
    profile.space = UCSX_SPACE_M;
    profile.flags = 0x8000;
    CHECK_STATUS(ucsx_font_profile_encode(&profile, blob), UCSX_ERR_INVALID_ARGUMENT);
}

static void test_mappings(void) {
    ucsx_font_mapping_t mappings[3] = {
        { 0x0041, 1 }, { 0x110000, 2 }, { 0x110001, 3 }
    };
    CHECK_STATUS(ucsx_font_mappings_validate(mappings, 3), UCSX_OK);
    CHECK(!ucsx_font_mapping_is_extended(&mappings[0]));
    CHECK(ucsx_font_mapping_is_extended(&mappings[1]));

    ucsx_font_mapping_t bad[2] = { { 0x110000, 1 }, { 0x110000, 2 } };
    CHECK_STATUS(ucsx_font_mappings_validate(bad, 2), UCSX_ERR_INVALID_ARGUMENT);
    bad[1].code_point = 0x110002;
    bad[0].glyph_id = 0x10000;
    CHECK_STATUS(ucsx_font_mappings_validate(bad, 2), UCSX_ERR_OUT_OF_RANGE);
    bad[0].glyph_id = 1;
    bad[0].code_point = 0xD800;
    CHECK_STATUS(ucsx_font_mappings_validate(bad, 2), UCSX_ERR_SURROGATE);
}

static void test_cmap12(void) {
    ucsx_font_mapping_t mappings[] = {
        { 0x0041, 10 }, { 0x0042, 11 }, { 0x0043, 12 }, /* one group */
        { 0x110000, 20 }, { 0x110002, 22 },             /* two groups, gap */
    };
    size_t required = 0;
    CHECK_STATUS(ucsx_font_cmap12_size(mappings, 5, &required), UCSX_OK);
    CHECK_EQ_SIZE(required, 16 + 3 * 12);

    uint8_t table[64];
    size_t written = 0;
    CHECK_STATUS(ucsx_font_cmap12_encode(mappings, 5, table, sizeof table, &written),
                 UCSX_OK);
    CHECK_EQ_SIZE(written, required);

    ucsx_font_cmap_group_t groups[8];
    size_t total = 0;
    CHECK_STATUS(ucsx_font_cmap12_groups(table, written, groups, 8, &total), UCSX_OK);
    CHECK_EQ_SIZE(total, 3);
    CHECK_EQ_U64(groups[0].start, 0x41);
    CHECK_EQ_U64(groups[0].end, 0x43);
    CHECK_EQ_U64(groups[0].glyph, 10);
    CHECK_EQ_U64(groups[1].start, 0x110000);
    CHECK_EQ_U64(groups[1].end, 0x110000);
    CHECK_EQ_U64(groups[2].start, 0x110002);

    /* Count-only query with a NULL destination. */
    CHECK_STATUS(ucsx_font_cmap12_groups(table, written, NULL, 0, &total), UCSX_OK);
    CHECK_EQ_SIZE(total, 3);

    /* Small buffer reports the requirement. */
    written = 0;
    CHECK_STATUS(ucsx_font_cmap12_encode(mappings, 5, table, 16, &written),
                 UCSX_ERR_BUFFER_TOO_SMALL);
    CHECK_EQ_SIZE(written, required);

    /* Corrupt header. */
    table[1] = 0;
    CHECK_STATUS(ucsx_font_cmap12_groups(table, required, groups, 8, &total),
                 UCSX_ERR_INVALID_SEQUENCE);
}

static void test_cmap13(void) {
    ucsx_font_cmap_group_t groups[2] = {
        { 0x110000, 0x11FFFF, 42 }, { 0xE00000, 0xE000FF, 43 }
    };
    CHECK_EQ_SIZE(ucsx_font_cmap13_size(2), 16 + 2 * 12);
    uint8_t table[64];
    size_t written = 0;
    CHECK_STATUS(ucsx_font_cmap13_encode(groups, 2, table, sizeof table, &written),
                 UCSX_OK);
    CHECK_EQ_SIZE(written, 16 + 2 * 12);

    ucsx_font_cmap_group_t back[4];
    size_t total = 0;
    CHECK_STATUS(ucsx_font_cmap13_groups(table, written, back, 4, &total), UCSX_OK);
    CHECK_EQ_SIZE(total, 2);
    CHECK_EQ_U64(back[0].start, 0x110000);
    CHECK_EQ_U64(back[0].end, 0x11FFFF);
    CHECK_EQ_U64(back[0].glyph, 42);
    CHECK_EQ_U64(back[1].start, 0xE00000);

    /* Overlapping groups are rejected. */
    groups[1].start = 0x110010;
    CHECK_STATUS(ucsx_font_cmap13_encode(groups, 2, table, sizeof table, &written),
                 UCSX_ERR_INVALID_ARGUMENT);
    groups[1].start = 0xE00000;
    groups[0].glyph = 0x10000;
    CHECK_STATUS(ucsx_font_cmap13_encode(groups, 2, table, sizeof table, &written),
                 UCSX_ERR_OUT_OF_RANGE);
}

static uint8_t g_font[80];

static void build_fake_sfnt(void) {
    memset(g_font, 0, sizeof g_font);
    g_font[0] = 0x00; g_font[1] = 0x01; g_font[2] = 0x00; g_font[3] = 0x00;
    g_font[4] = 0x00; g_font[5] = 0x02; /* two tables */
    /* UCXS at offset 44, length 16 */
    memcpy(g_font + 12, "UCXS", 4);
    g_font[12 + 11] = 44; g_font[12 + 10] = 44; /* offset big-endian: fix below */
    g_font[12 + 8] = 0; g_font[12 + 9] = 0; g_font[12 + 10] = 0; g_font[12 + 11] = 44;
    g_font[12 + 12] = 0; g_font[12 + 13] = 0; g_font[12 + 14] = 0; g_font[12 + 15] = 16;
    /* cmap at offset 60, length 4 */
    memcpy(g_font + 28, "cmap", 4);
    g_font[28 + 8] = 0; g_font[28 + 9] = 0; g_font[28 + 10] = 0; g_font[28 + 11] = 60;
    g_font[28 + 12] = 0; g_font[28 + 13] = 0; g_font[28 + 14] = 0; g_font[28 + 15] = 4;
}

static void test_sfnt(void) {
    build_fake_sfnt();
    CHECK_EQ_SIZE(ucsx_font_sfnt_table_count(g_font, sizeof g_font), 2);
    uint32_t offset = 0;
    uint32_t length = 0;
    CHECK(ucsx_font_sfnt_find_table(g_font, sizeof g_font, "UCXS", &offset, &length));
    CHECK_EQ_U64(offset, 44);
    CHECK_EQ_U64(length, 16);
    CHECK(ucsx_font_sfnt_find_table(g_font, sizeof g_font, "cmap", &offset, &length));
    CHECK_EQ_U64(offset, 60);
    CHECK(!ucsx_font_sfnt_find_table(g_font, sizeof g_font, "name", &offset, &length));
    /* Truncated directory. */
    CHECK_EQ_SIZE(ucsx_font_sfnt_table_count(g_font, 20), 0);
    /* Table outside the file. */
    g_font[28 + 11] = 100;
    CHECK(!ucsx_font_sfnt_find_table(g_font, sizeof g_font, "cmap", &offset, &length));
    build_fake_sfnt();
}

static void test_extended(void) {
    const char* big_hex =
        "123456789ABCDEF0123456789ABCDEF0123456789ABCDEF0123456789ABCDEF"
        "0123456789ABCDEF0123456789ABCDEF01234567";

    ucsx_font_extended_mapping_t mappings[3];
    for (int i = 0; i < 3; ++i) ucsx_font_extended_mapping_init(&mappings[i]);
    CHECK_STATUS(ucsx_uint_set_u64(&mappings[0].code_point, 0x41), UCSX_OK);
    mappings[0].glyph_id = 1;
    CHECK_STATUS(ucsx_uint_set_hex(&mappings[1].code_point, "110000"), UCSX_OK);
    mappings[1].glyph_id = 2;
    CHECK_STATUS(ucsx_uint_set_hex(&mappings[2].code_point, big_hex), UCSX_OK);
    mappings[2].glyph_id = 3;

    CHECK(!ucsx_font_extended_mapping_is_extended(&mappings[0]));
    CHECK(ucsx_font_extended_mapping_is_extended(&mappings[1]));
    CHECK(ucsx_font_extended_mapping_is_extended(&mappings[2]));
    CHECK_STATUS(ucsx_font_extended_mappings_validate(mappings, 3), UCSX_OK);

    /* Unsorted mappings are rejected. */
    {
        ucsx_font_extended_mapping_t bad[2];
        ucsx_font_extended_mapping_init(&bad[0]);
        ucsx_font_extended_mapping_init(&bad[1]);
        CHECK_STATUS(ucsx_uint_set_u64(&bad[0].code_point, 0x200000), UCSX_OK);
        CHECK_STATUS(ucsx_uint_set_u64(&bad[1].code_point, 0x110000), UCSX_OK);
        CHECK_STATUS(ucsx_font_extended_mappings_validate(bad, 2),
                     UCSX_ERR_INVALID_ARGUMENT);
        ucsx_font_extended_mappings_free(bad, 2);
    }

    /* Binary extended mapping table. */
    size_t required = 0;
    CHECK_STATUS(ucsx_font_extended_table_size(mappings, 3, &required), UCSX_OK);
    CHECK(required > 12);
    uint8_t blob[512];
    size_t written = 0;
    CHECK_STATUS(ucsx_font_extended_table_encode(mappings, 3, blob, sizeof blob,
                                                 &written), UCSX_OK);
    CHECK_EQ_SIZE(written, required);

    ucsx_font_extended_mapping_t back[4];
    for (int i = 0; i < 4; ++i) ucsx_font_extended_mapping_init(&back[i]);
    size_t count = 0;
    CHECK_STATUS(ucsx_font_extended_table_decode(blob, written, back, 4, &count),
                 UCSX_OK);
    CHECK_EQ_SIZE(count, 3);
    CHECK(ucsx_uint_cmp(&back[2].code_point, &mappings[2].code_point) == 0);
    CHECK_EQ_U64(back[2].glyph_id, 3);

    /* Small destination reports the requirement. */
    CHECK_STATUS(ucsx_font_extended_table_decode(blob, written, back, 1, &count),
                 UCSX_ERR_BUFFER_TOO_SMALL);
    CHECK_EQ_SIZE(count, 3);
    ucsx_font_extended_mappings_free(back, 4);

    /* Sidecar mapping: the UCS-X-native cmap for arbitrary precision. */
    ucsx_font_profile_t profile;
    profile.space = UCSX_SPACE_INFINITY;
    profile.max_nud = 128;
    profile.flags = UCSX_FONT_FLAG_SIDECAR;
    profile.mapping_count = 0;

    char text[512];
    CHECK_STATUS(ucsx_font_sidecar_write(&profile, mappings, 3, text, sizeof text,
                                         &written), UCSX_OK);
    CHECK(strstr(text, "UCXS-SIDECAR 1") != NULL);

    ucsx_font_profile_t back_profile;
    ucsx_font_extended_mapping_t read_back[4];
    for (int i = 0; i < 4; ++i) ucsx_font_extended_mapping_init(&read_back[i]);
    CHECK_STATUS(ucsx_font_sidecar_read(text, written, &back_profile, read_back, 4,
                                        &count), UCSX_OK);
    CHECK_EQ_SIZE(count, 3);
    CHECK(back_profile.space == UCSX_SPACE_INFINITY);
    CHECK_EQ_SIZE(back_profile.max_nud, 128);
    CHECK(ucsx_uint_cmp(&read_back[2].code_point, &mappings[2].code_point) == 0);
    CHECK_EQ_U64(read_back[2].glyph_id, 3);
    ucsx_font_extended_mappings_free(read_back, 4);

    /* Query mode and too-small destination. */
    CHECK_STATUS(ucsx_font_sidecar_read(text, written, &back_profile, NULL, 0, &count),
                 UCSX_OK);
    CHECK_EQ_SIZE(count, 3);

    /* Bad header, declared count mismatch. */
    CHECK_STATUS(ucsx_font_sidecar_read("SPACE 1\n", 8, &back_profile, NULL, 0, &count),
                 UCSX_ERR_INVALID_SEQUENCE);
    const char bad_count[] = "UCXS-SIDECAR 1\nCOUNT 5\n41 1\n";
    CHECK_STATUS(ucsx_font_sidecar_read(bad_count, sizeof bad_count - 1,
                                        &back_profile, NULL, 0, &count),
                 UCSX_ERR_INVALID_SEQUENCE);

    /* Copy the 32-bit cmap subset into extended mappings. */
    ucsx_font_mapping_t cmap_maps[2] = { { 0x41, 1 }, { 0x110000, 2 } };
    ucsx_font_extended_mapping_t converted[2];
    for (int i = 0; i < 2; ++i) ucsx_font_extended_mapping_init(&converted[i]);
    size_t converted_count = 0;
    CHECK_STATUS(ucsx_font_extended_from_cmap(cmap_maps, 2, converted, 2,
                                              &converted_count), UCSX_OK);
    CHECK_EQ_SIZE(converted_count, 2);
    CHECK(ucsx_uint_equals_u64(&converted[1].code_point, 0x110000));
    ucsx_font_extended_mappings_free(converted, 2);

    ucsx_font_extended_mappings_free(mappings, 3);
}

int main(void) {
    test_profile();
    test_mappings();
    test_cmap12();
    test_cmap13();
    test_sfnt();
    test_extended();
    return ucsx_test_summary("font");
}
