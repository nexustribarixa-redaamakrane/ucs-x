#include "ucsx_test.h"

#include "ucsx/ucsx.h"

static const uint64_t SAMPLE_VALUES[] = {
    0x00000041ull, 0x000007FFull, 0x0000D7FFull, 0x0000E000ull,
    0x0000FFFFull, 0x00010000ull, 0x0010FFFFull, 0x00110000ull,
    0x001FFFFFull, 0x00200000ull, 0x03FFFFFFull, 0x04000000ull,
    0x7FFFFFFFull, 0x80000000ull, 0xFFFFFFFFull, 0x100000000ull,
    0x123456789ull, 0x7FFFFFFFFFFFFFFFull, 0x8000000000000000ull,
    0xFFFFFFFFFFFFFFFFull
};

static bool value_fits_space(ucsx_space_t space, uint64_t value) {
    ucsx_uint v;
    ucsx_uint_init(&v);
    bool fits = ucsx_uint_set_u64(&v, value) == UCSX_OK &&
                ucsx_space_validate(space, &v) == UCSX_OK;
    ucsx_uint_free(&v);
    return fits;
}

static void test_registry(void) {
    CHECK_STATUS(ucsx_systems_register(), UCSX_OK);
    CHECK_STATUS(ucsx_systems_register(), UCSX_OK); /* idempotent */
    CHECK_EQ_SIZE(ucsx_systems_count(), 15);
    CHECK(ucsx_system_at(15) == NULL);

    CHECK(unicodoid_registry_find_by_id(UCSX_SYSTEM_ID_UTFG8) ==
          ucsx_system_get(UCSX_SPACE_G, UCSX_FORM_8, UCSX_ENDIAN_NONE));
    CHECK(unicodoid_registry_find_by_id(UCSX_SYSTEM_ID_UTFE32LE) ==
          ucsx_system_get(UCSX_SPACE_E, UCSX_FORM_32, UCSX_ENDIAN_LITTLE));
    CHECK(unicodoid_registry_find_by_id(UCSX_SYSTEM_ID_UTFINF16BE) ==
          ucsx_system_get(UCSX_SPACE_INFINITY, UCSX_FORM_16, UCSX_ENDIAN_BIG));

    /* UCS-M is served by the SDK's own systems. */
    CHECK(ucsx_system_get(UCSX_SPACE_M, UCSX_FORM_8, UCSX_ENDIAN_NONE) ==
          unicodoid_system_get_utf8());
    CHECK(ucsx_system_get(UCSX_SPACE_M, UCSX_FORM_16, UCSX_ENDIAN_LITTLE) ==
          unicodoid_system_get_utf16le());
    CHECK(ucsx_system_get(UCSX_SPACE_M, UCSX_FORM_32, UCSX_ENDIAN_BIG) ==
          unicodoid_system_get_utf32be());
    CHECK(ucsx_system_get(UCSX_SPACE_M, UCSX_FORM_16, UCSX_ENDIAN_NONE) ==
          unicodoid_system_get_utf16be()); /* scheme default */

    CHECK(ucsx_system_get((ucsx_space_t)9, UCSX_FORM_8, UCSX_ENDIAN_NONE) == NULL);
    CHECK(ucsx_system_get(UCSX_SPACE_G, (ucsx_form_t)9, UCSX_ENDIAN_NONE) == NULL);
}

static void test_system_roundtrip(void) {
    for (int s = 1; s <= 3; ++s) {
        for (int f = 0; f <= 2; ++f) {
            int endian_count = (f == 0) ? 1 : 2;
            for (int e = 0; e < endian_count; ++e) {
                ucsx_endianness_t endian = (f == 0) ? UCSX_ENDIAN_NONE
                    : (e == 0 ? UCSX_ENDIAN_BIG : UCSX_ENDIAN_LITTLE);
                const unicodoid_system_t* sys =
                    ucsx_system_get((ucsx_space_t)s, (ucsx_form_t)f, endian);
                CHECK(sys != NULL);
                if (!sys) continue;

                unicodoid_codec_t codec;
                CHECK_STATUS(unicodoid_codec_init(&codec, sys), UNICODOID_OK);
                for (size_t i = 0; i < sizeof SAMPLE_VALUES / sizeof SAMPLE_VALUES[0]; ++i) {
                    uint64_t value = SAMPLE_VALUES[i];
                    if (!value_fits_space((ucsx_space_t)s, value)) continue;
                    uint8_t buffer[32];
                    size_t written = 0;
                    unicodoid_status_t st = unicodoid_codec_encode_char(
                        &codec, value, buffer, sizeof buffer, &written);
                    CHECK(st == UNICODOID_OK);
                    if (st != UNICODOID_OK) continue;
                    CHECK(written > 0);

                    unicodoid_char64_t decoded = 0;
                    size_t read = 0;
                    st = unicodoid_codec_decode_char(&codec, buffer, written, &decoded, &read);
                    CHECK(st == UNICODOID_OK);
                    CHECK_EQ_U64(decoded, value);
                    CHECK_EQ_SIZE(read, written);

                    size_t invalid = 999;
                    CHECK_STATUS(unicodoid_codec_validate(&codec, buffer, written, &invalid),
                                 UNICODOID_OK);
                    size_t chars = 0;
                    CHECK_STATUS(unicodoid_codec_char_count(&codec, buffer, written, &chars),
                                 UNICODOID_OK);
                    CHECK_EQ_SIZE(chars, 1);
                }

                /* byte_count agrees with encode_char */
                const unicodoid_char64_t chars[] = { 0x41, 0x110000, 0x7FFFFFFF };
                size_t total = 0;
                CHECK_STATUS(sys->ops.byte_count(sys, chars, 3, &total), UNICODOID_OK);
                size_t manual = 0;
                for (size_t i = 0; i < 3; ++i) {
                    if (!value_fits_space((ucsx_space_t)s, chars[i])) continue;
                    uint8_t buffer[32];
                    size_t w = 0;
                    CHECK_STATUS(unicodoid_codec_encode_char(&codec, chars[i], buffer,
                                                             sizeof buffer, &w), UNICODOID_OK);
                    manual += w;
                }
                CHECK_EQ_SIZE(total, manual);
                unicodoid_codec_free(&codec);
            }
        }
    }
}

static void test_ucsm_compatibility(void) {
    for (int f = 0; f <= 2; ++f) {
        for (int e = 0; e <= 1; ++e) {
            ucsx_endianness_t endian = (e == 0) ? UCSX_ENDIAN_BIG : UCSX_ENDIAN_LITTLE;
            const unicodoid_system_t* base = ucsx_base_system_get((ucsx_form_t)f, endian);
            const unicodoid_system_t* extended =
                ucsx_system_get(UCSX_SPACE_INFINITY, (ucsx_form_t)f, endian);
            CHECK(base != NULL && extended != NULL);
            if (!base || !extended) continue;
            for (size_t i = 0; i < sizeof SAMPLE_VALUES / sizeof SAMPLE_VALUES[0]; ++i) {
                uint64_t value = SAMPLE_VALUES[i];
                if (value > 0x10FFFF || !ucsx_is_scalar_u64(value)) continue;
                uint8_t a[32], b[32];
                size_t wa = 0, wb = 0;
                CHECK_STATUS(base->ops.encode_char(base, NULL, value, a, sizeof a, &wa),
                             UNICODOID_OK);
                CHECK_STATUS(extended->ops.encode_char(extended, NULL, value, b, sizeof b, &wb),
                             UNICODOID_OK);
                CHECK_EQ_SIZE(wb, wa);
                CHECK(memcmp(a, b, wa) == 0);

                unicodoid_char64_t da = 0, db = 0;
                size_t ra = 0, rb = 0;
                CHECK_STATUS(base->ops.decode_char(base, NULL, a, wa, &da, &ra), UNICODOID_OK);
                CHECK_STATUS(extended->ops.decode_char(extended, NULL, a, wa, &db, &rb),
                             UNICODOID_OK);
                CHECK_EQ_U64(db, da);
                CHECK_EQ_SIZE(rb, ra);
            }
        }
    }
}

static void test_unicode_profile(void) {
    const unicodoid_system_t* sys =
        ucsx_system_get(UCSX_SPACE_E, UCSX_FORM_16, UCSX_ENDIAN_BIG);
    CHECK(unicodoid_system_has_unicode_profile(sys));
    CHECK(sys->meta.compat_level == UNICODOID_COMPAT_PARTIAL);
    CHECK(sys->unicode_profile->unicode_major == 18);

    uint32_t u = 0;
    CHECK_STATUS(sys->unicode_profile->to_unicode(sys->unicode_profile, 0x1F600, &u),
                 UNICODOID_OK);
    CHECK_EQ_U64(u, 0x1F600);
    CHECK_STATUS(sys->unicode_profile->to_unicode(sys->unicode_profile, 0x110000, &u),
                 UNICODOID_ERR_UNMAPPABLE_CHAR);
    CHECK_STATUS(sys->unicode_profile->to_unicode(sys->unicode_profile, 0xD800, &u),
                 UNICODOID_ERR_UNMAPPABLE_CHAR);

    unicodoid_char64_t native = 0;
    CHECK_STATUS(sys->unicode_profile->from_unicode(sys->unicode_profile, 0x1F600, &native),
                 UNICODOID_OK);
    CHECK_EQ_U64(native, 0x1F600);
    CHECK_STATUS(sys->unicode_profile->from_unicode(sys->unicode_profile, 0x110000, &native),
                 UNICODOID_ERR_INVALID_PARAM);
}

static void test_string_api(void) {
    const unicodoid_system_t* sys =
        ucsx_system_get(UCSX_SPACE_G, UCSX_FORM_8, UCSX_ENDIAN_NONE);
    unicodoid_string_t str;
    CHECK_STATUS(unicodoid_string_init(&str, sys, 16), UNICODOID_OK);
    CHECK_STATUS(unicodoid_string_append_char(&str, 0x41), UNICODOID_OK);
    CHECK_STATUS(unicodoid_string_append_char(&str, 0x110000), UNICODOID_OK);
    CHECK_STATUS(unicodoid_string_append_char(&str, 0x7FFFFFFF), UNICODOID_OK);

    size_t chars = 0;
    CHECK_STATUS(unicodoid_string_char_length(&str, &chars), UNICODOID_OK);
    CHECK_EQ_SIZE(chars, 3);
    unicodoid_char64_t ch = 0;
    CHECK_STATUS(unicodoid_string_get_char_at(&str, 1, &ch), UNICODOID_OK);
    CHECK_EQ_U64(ch, 0x110000);

    unicodoid_string_t clone;
    CHECK_STATUS(unicodoid_string_clone(&str, &clone), UNICODOID_OK);
    CHECK(unicodoid_string_equals(&str, &clone));
    unicodoid_string_free(&clone);
    unicodoid_string_free(&str);
}

static unicodoid_status_t identity_bridge(
    void* user_data,
    const unicodoid_system_t* src_sys,
    unicodoid_char64_t src_ch,
    const unicodoid_system_t* dst_sys,
    unicodoid_char64_t* out_dst_ch
) {
    (void)user_data; (void)src_sys; (void)dst_sys;
    if (!out_dst_ch) return UNICODOID_ERR_INVALID_PARAM;
    *out_dst_ch = src_ch;
    return UNICODOID_OK;
}

static void test_transcoding(void) {
    const unicodoid_system_t* g8 =
        ucsx_system_get(UCSX_SPACE_G, UCSX_FORM_8, UCSX_ENDIAN_NONE);
    const unicodoid_system_t* utf8 = unicodoid_system_get_utf8();
    unicodoid_transcode_config_t cfg = unicodoid_transcode_config_default();

    const uint8_t compatible[] = { 0x41, 0xE5, 0xAD, 0x97, 0xF4, 0x8F, 0xBF, 0xBF };
    uint8_t out[32];
    size_t written = 0;
    CHECK_STATUS(unicodoid_transcode(g8, compatible, sizeof compatible, utf8,
                                     out, sizeof out, &written, &cfg), UNICODOID_OK);
    CHECK_EQ_SIZE(written, sizeof compatible);
    CHECK(memcmp(out, compatible, sizeof compatible) == 0);

    /* Extended values have no Unicode mapping: strict transcoding fails. */
    const uint8_t extended[] = { 0xF4, 0x90, 0x80, 0x80 }; /* U+110000 */
    written = 0;
    CHECK_STATUS(unicodoid_transcode(g8, extended, sizeof extended, utf8,
                                     out, sizeof out, &written, &cfg),
                 UNICODOID_ERR_UNMAPPABLE_CHAR);

    /* The SDK prefers Unicode profiles over a bridge when both systems have
       one, so extended values are rejected by unicodoid_transcode_char even
       with a bridge configured.  Extended conversion goes through the UCS-X
       form layer (or a bridge to a system without a profile). */
    cfg.bridge = identity_bridge;
    const unicodoid_system_t* e16 =
        ucsx_system_get(UCSX_SPACE_E, UCSX_FORM_16, UCSX_ENDIAN_BIG);
    unicodoid_char64_t bridged = 0;
    CHECK_STATUS(unicodoid_transcode_char(g8, 0x110000, e16, &bridged, &cfg),
                 UNICODOID_ERR_UNMAPPABLE_CHAR);

    uint16_t e16out[8];
    size_t in_read = 0;
    size_t out_written = 0;
    CHECK_STATUS(ucsx_convert_one(
        &(ucsx_codec_options_t) { UCSX_SPACE_G, UCSX_FORM_8, 0 },
        extended, sizeof extended, &in_read,
        &(ucsx_codec_options_t) { UCSX_SPACE_E, UCSX_FORM_16, 0 },
        e16out, 8, &out_written), UCSX_OK);
    CHECK_EQ_SIZE(in_read, 4);
    CHECK_EQ_SIZE(out_written, 3);
    CHECK(e16out[0] == 0xDC04 && e16out[1] == 0xDE80 && e16out[2] == 0xDE00);
}

static void test_validate_offsets(void) {
    const unicodoid_system_t* sys =
        ucsx_system_get(UCSX_SPACE_G, UCSX_FORM_8, UCSX_ENDIAN_NONE);
    unicodoid_codec_t codec;
    CHECK_STATUS(unicodoid_codec_init(&codec, sys), UNICODOID_OK);
    const uint8_t text[] = { 0x41, 0x80, 0x42 };
    size_t invalid = 999;
    CHECK_STATUS(unicodoid_codec_validate(&codec, text, sizeof text, &invalid),
                 UNICODOID_ERR_INVALID_CODE_UNIT);
    CHECK_EQ_SIZE(invalid, 1);
    const uint8_t truncated[] = { 0x41, 0xF4, 0x90 };
    CHECK_STATUS(unicodoid_codec_validate(&codec, truncated, sizeof truncated, &invalid),
                 UNICODOID_ERR_INCOMPLETE_SEQUENCE);
    CHECK_EQ_SIZE(invalid, 1);
    unicodoid_codec_free(&codec);
}

static void test_icux(void) {
    CHECK(ucsx_icux_system(UCSX_SPACE_G, UCSX_FORM_8, UCSX_ENDIAN_NONE) ==
          ucsx_system_get(UCSX_SPACE_G, UCSX_FORM_8, UCSX_ENDIAN_NONE));
    CHECK(ucsx_icux_system((ucsx_space_t)9, UCSX_FORM_8, UCSX_ENDIAN_NONE) == NULL);

    xuic_status_t xs = XUIC_OK;
    xuic_unorm2_t* normalizer = ucsx_icux_normalizer_open(
        UCSX_SPACE_G, UCSX_FORM_8, UCSX_ENDIAN_NONE, UNICODOID_NORM_NFC, &xs);
    CHECK(normalizer != NULL && xs == XUIC_OK);
    if (normalizer) xuic_unorm2_close(normalizer);

    ucsx_uint v;
    ucsx_uint_init(&v);
    int32_t category = 0;
    CHECK_STATUS(ucsx_uint_set_u64(&v, 0x41), UCSX_OK);
    CHECK_STATUS(ucsx_icux_category(UCSX_SPACE_G, UCSX_FORM_8, UCSX_ENDIAN_NONE,
                                    &v, &category), UCSX_OK);
    CHECK(category == UNICODOID_CAT_UPPERCASE_LETTER);

    /* Extended values fall back to the UCS-X defaults, not an error. */
    CHECK_STATUS(ucsx_uint_set_u64(&v, 0x110000), UCSX_OK);
    CHECK_STATUS(ucsx_icux_category(UCSX_SPACE_G, UCSX_FORM_8, UCSX_ENDIAN_NONE,
                                    &v, &category), UCSX_OK);
    CHECK(category == UNICODOID_CAT_PRIVATE_USE);
    CHECK_STATUS(ucsx_uint_set_u64(&v, 0x200000), UCSX_OK);
    CHECK_STATUS(ucsx_icux_category(UCSX_SPACE_G, UCSX_FORM_8, UCSX_ENDIAN_NONE,
                                    &v, &category), UCSX_OK);
    CHECK(category == UNICODOID_CAT_UNASSIGNED);

    /* Beyond 64 bits: still a defined UCS-X default. */
    CHECK_STATUS(ucsx_uint_set_hex(&v, "123456789ABCDEF0123456789ABCDEF0123"), UCSX_OK);
    CHECK_STATUS(ucsx_icux_category(UCSX_SPACE_INFINITY, UCSX_FORM_8, UCSX_ENDIAN_NONE,
                                    &v, &category), UCSX_OK);
    CHECK(category == UNICODOID_CAT_PRIVATE_USE);

    /* Extended defaults across the rest of the property surface. */
    bool flag = false;
    CHECK_STATUS(ucsx_uint_set_u64(&v, 'A'), UCSX_OK);
    CHECK_STATUS(ucsx_icux_is_alphabetic(UCSX_SPACE_G, UCSX_FORM_8, UCSX_ENDIAN_NONE,
                                         &v, &flag), UCSX_OK);
    CHECK(flag);
    CHECK_STATUS(ucsx_uint_set_u64(&v, ' '), UCSX_OK);
    CHECK_STATUS(ucsx_icux_is_whitespace(UCSX_SPACE_G, UCSX_FORM_8, UCSX_ENDIAN_NONE,
                                         &v, &flag), UCSX_OK);
    CHECK(flag);
    CHECK_STATUS(ucsx_uint_set_u64(&v, 0x110000), UCSX_OK);
    CHECK_STATUS(ucsx_icux_is_alphabetic(UCSX_SPACE_G, UCSX_FORM_8, UCSX_ENDIAN_NONE,
                                         &v, &flag), UCSX_OK);
    CHECK(!flag);
    CHECK_STATUS(ucsx_icux_is_whitespace(UCSX_SPACE_G, UCSX_FORM_8, UCSX_ENDIAN_NONE,
                                         &v, &flag), UCSX_OK);
    CHECK(!flag);

    ucsx_uint mapped;
    ucsx_uint_init(&mapped);
    CHECK_STATUS(ucsx_uint_set_u64(&v, 'a'), UCSX_OK);
    CHECK_STATUS(ucsx_icux_to_uppercase(UCSX_SPACE_G, UCSX_FORM_8, UCSX_ENDIAN_NONE,
                                        &v, &mapped), UCSX_OK);
    CHECK(ucsx_uint_equals_u64(&mapped, 'A'));
    CHECK_STATUS(ucsx_uint_set_u64(&v, 'A'), UCSX_OK);
    CHECK_STATUS(ucsx_icux_to_lowercase(UCSX_SPACE_G, UCSX_FORM_8, UCSX_ENDIAN_NONE,
                                        &v, &mapped), UCSX_OK);
    CHECK(ucsx_uint_equals_u64(&mapped, 'a'));

    /* Extended values have no case mapping: identity. */
    CHECK_STATUS(ucsx_uint_set_hex(&v, "123456789ABCDEF0123456789ABCDEF0123"), UCSX_OK);
    CHECK_STATUS(ucsx_icux_to_uppercase(UCSX_SPACE_INFINITY, UCSX_FORM_8, UCSX_ENDIAN_NONE,
                                        &v, &mapped), UCSX_OK);
    CHECK(ucsx_uint_cmp(&mapped, &v) == 0);
    CHECK_STATUS(ucsx_icux_to_lowercase(UCSX_SPACE_INFINITY, UCSX_FORM_8, UCSX_ENDIAN_NONE,
                                        &v, &mapped), UCSX_OK);
    CHECK(ucsx_uint_cmp(&mapped, &v) == 0);

    uint8_t combining = 0xFF;
    CHECK_STATUS(ucsx_uint_set_u64(&v, 0x0301), UCSX_OK);
    CHECK_STATUS(ucsx_icux_combining_class(UCSX_SPACE_G, UCSX_FORM_8, UCSX_ENDIAN_NONE,
                                           &v, &combining), UCSX_OK);
    CHECK(combining == 230);
    CHECK_STATUS(ucsx_uint_set_u64(&v, 0x110000), UCSX_OK);
    CHECK_STATUS(ucsx_icux_combining_class(UCSX_SPACE_G, UCSX_FORM_8, UCSX_ENDIAN_NONE,
                                           &v, &combining), UCSX_OK);
    CHECK(combining == 0);
    ucsx_uint_free(&mapped);

    /* Converter between two UCS-X systems. */
    xuic_ucnv_t* converter = ucsx_icux_converter_open(
        UCSX_SPACE_M, UCSX_FORM_8, UCSX_ENDIAN_NONE,
        UCSX_SPACE_G, UCSX_FORM_8, UCSX_ENDIAN_NONE, NULL, &xs);
    CHECK(converter != NULL && xs == XUIC_OK);
    if (converter) {
        const uint8_t text[] = { 0x41, 0xE5, 0xAD, 0x97 };
        uint8_t buffer[16];
        size_t written = 0;
        CHECK(xuic_ucnv_convert(converter, text, sizeof text, buffer, sizeof buffer,
                                &written) == XUIC_OK);
        CHECK(written == sizeof text);
        CHECK(memcmp(buffer, text, sizeof text) == 0);
        xuic_ucnv_close(converter);
    }
    CHECK(ucsx_icux_converter_open(
              (ucsx_space_t)9, UCSX_FORM_8, UCSX_ENDIAN_NONE,
              UCSX_SPACE_M, UCSX_FORM_8, UCSX_ENDIAN_NONE, NULL, &xs) == NULL);
    CHECK(xs == XUIC_ERR_INVALID_ARG);
    ucsx_uint_free(&v);
}

int main(void) {
    CHECK_STATUS(unicodoid_init(), UNICODOID_OK);
    test_registry();
    test_system_roundtrip();
    test_ucsm_compatibility();
    test_unicode_profile();
    test_string_api();
    test_transcoding();
    test_validate_offsets();
    test_icux();
    unicodoid_shutdown();
    return ucsx_test_summary("sdk");
}
