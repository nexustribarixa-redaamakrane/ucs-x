#include "ucsx/ucsx_systems.h"

#include "ucsx/ucsx_convert.h"

#include <string.h>

#define UCSX_INF_SIGN "\xE2\x88\x9E"

/* Maximum code units needed for any 64-bit value in the SDK adapter. */
#define UCSX_ADAPTER_MAX_UNITS_16 16u
#define UCSX_ADAPTER_MAX_UNITS_32 8u

/* Probe limits: any 64-bit value has a code no longer than these. */
#define UCSX_ADAPTER_PROBE_BYTES_8  64u
#define UCSX_ADAPTER_PROBE_UNITS_16 UCSX_ADAPTER_MAX_UNITS_16
#define UCSX_ADAPTER_PROBE_UNITS_32 UCSX_ADAPTER_MAX_UNITS_32

typedef struct ucsx_system_ctx {
    ucsx_codec_options_t codec;
    ucsx_endianness_t endianness;
} ucsx_system_ctx_t;

static unicodoid_status_t ucsx_profile_to_unicode(
    const unicodoid_unicode_profile_t* profile,
    unicodoid_char64_t native_val,
    uint32_t* out_unicode
) {
    (void)profile;
    if (!out_unicode) return UNICODOID_ERR_INVALID_PARAM;
    if (native_val > UCSX_UNICODE_MAX_CODE_POINT) return UNICODOID_ERR_UNMAPPABLE_CHAR;
    if (!unicodoid_is_valid_unicode_scalar((uint32_t)native_val)) {
        return UNICODOID_ERR_UNMAPPABLE_CHAR;
    }
    *out_unicode = (uint32_t)native_val;
    return UNICODOID_OK;
}

static unicodoid_status_t ucsx_profile_from_unicode(
    const unicodoid_unicode_profile_t* profile,
    uint32_t unicode_val,
    unicodoid_char64_t* out_native
) {
    (void)profile;
    if (!out_native) return UNICODOID_ERR_INVALID_PARAM;
    if (!unicodoid_is_valid_unicode_scalar(unicode_val)) return UNICODOID_ERR_INVALID_PARAM;
    *out_native = (unicodoid_char64_t)unicode_val;
    return UNICODOID_OK;
}

static const unicodoid_unicode_profile_t s_ucsx_unicode_profile = {
    .unicode_major = 18,
    .unicode_minor = 0,
    .unicode_patch = 0,
    .supported_uax = UNICODOID_UAX_9_BIDI | UNICODOID_UAX_11_EAST_ASIAN_W |
                     UNICODOID_UAX_14_LINEBREAK | UNICODOID_UAX_15_NORMALIZATION |
                     UNICODOID_UAX_24_SCRIPT_PROP | UNICODOID_UAX_29_TEXT_SEGMENT |
                     UNICODOID_UAX_31_ID_SYNTAX | UNICODOID_UAX_44_UCD,
    .supported_uts = UNICODOID_UTS_10_UCA | UNICODOID_UTS_18_REGEX |
                     UNICODOID_UTS_35_LDML | UNICODOID_UTS_39_SECURITY |
                     UNICODOID_UTS_46_IDNA | UNICODOID_UTS_51_EMOJI,
    .supported_utr = UNICODOID_UTR_17_ENCODING_MODEL | UNICODOID_UTR_23_PROP_MODEL |
                     UNICODOID_UTR_25_MATH | UNICODOID_UTR_33_CONFORMANCE,
    .context = NULL,
    .to_unicode = ucsx_profile_to_unicode,
    .from_unicode = ucsx_profile_from_unicode
};

static unicodoid_status_t ucsx_map_status(ucsx_status_t st, bool encoding) {
    switch (st) {
        case UCSX_OK: return UNICODOID_OK;
        case UCSX_ERR_INVALID_ARGUMENT: return UNICODOID_ERR_INVALID_PARAM;
        case UCSX_ERR_BUFFER_TOO_SMALL: return UNICODOID_ERR_BUFFER_TOO_SMALL;
        case UCSX_ERR_INVALID_SEQUENCE: return UNICODOID_ERR_INVALID_CODE_UNIT;
        case UCSX_ERR_INCOMPLETE_SEQUENCE: return UNICODOID_ERR_INCOMPLETE_SEQUENCE;
        case UCSX_ERR_OUT_OF_RANGE:
        case UCSX_ERR_SURROGATE:
        case UCSX_ERR_LIMIT_EXCEEDED:
            return encoding ? UNICODOID_ERR_UNMAPPABLE_CHAR
                            : UNICODOID_ERR_INVALID_CODE_UNIT;
        case UCSX_ERR_OVERFLOW: return UNICODOID_ERR_OVERFLOW;
        case UCSX_ERR_ALLOCATION_FAILED: return UNICODOID_ERR_ALLOCATION_FAILED;
        case UCSX_ERR_INTERNAL: return UNICODOID_ERR_INTERNAL;
        default: return UNICODOID_ERR_INTERNAL;
    }
}

const unicodoid_system_t* ucsx_base_system_get(
    ucsx_form_t form,
    ucsx_endianness_t endianness
) {
    bool little = endianness == UCSX_ENDIAN_LITTLE;
    switch (form) {
        case UCSX_FORM_8:
            return unicodoid_system_get_utf8();
        case UCSX_FORM_16:
            return little ? unicodoid_system_get_utf16le() : unicodoid_system_get_utf16be();
        case UCSX_FORM_32:
            return little ? unicodoid_system_get_utf32le() : unicodoid_system_get_utf32be();
        default:
            return NULL;
    }
}

static unicodoid_status_t ucsx_sys_encode_char(
    const unicodoid_system_t* sys,
    void* state,
    unicodoid_char64_t ch,
    void* out,
    size_t cap,
    size_t* written
) {
    (void)state;
    const ucsx_system_ctx_t* ctx = (const ucsx_system_ctx_t*)sys->user_data;
    if (!ctx || !out || !written) return UNICODOID_ERR_INVALID_PARAM;
    *written = 0;

    /* Reuse the SDK's own UCS-M implementation for the compatible range. */
    if (ch <= UCSX_UNICODE_MAX_CODE_POINT) {
        const unicodoid_system_t* base = ucsx_base_system_get(ctx->codec.form, ctx->endianness);
        if (!base || !base->ops.encode_char) return UNICODOID_ERR_INTERNAL;
        return base->ops.encode_char(base, NULL, ch, out, cap, written);
    }

    uint8_t  u8[16];
    uint16_t u16[UCSX_ADAPTER_MAX_UNITS_16];
    uint32_t u32[UCSX_ADAPTER_MAX_UNITS_32];
    void* units = u8;
    size_t units_cap = sizeof u8;
    switch (ctx->codec.form) {
        case UCSX_FORM_8: units = u8; units_cap = sizeof u8; break;
        case UCSX_FORM_16: units = u16; units_cap = UCSX_ADAPTER_MAX_UNITS_16; break;
        case UCSX_FORM_32: units = u32; units_cap = UCSX_ADAPTER_MAX_UNITS_32; break;
        default: return UNICODOID_ERR_INTERNAL;
    }

    size_t unit_count = 0;
    ucsx_status_t st = ucsx_encode_u64(&ctx->codec, ch, units, units_cap, &unit_count);
    if (st != UCSX_OK) return ucsx_map_status(st, true);

    if (ctx->codec.form == UCSX_FORM_8) {
        if (cap < unit_count) return UNICODOID_ERR_BUFFER_TOO_SMALL;
        memcpy(out, u8, unit_count);
        *written = unit_count;
        return UNICODOID_OK;
    }
    size_t width = ucsx_unit_width(ctx->codec.form);
    size_t bytes = unit_count * width;
    if (cap < bytes) return UNICODOID_ERR_BUFFER_TOO_SMALL;
    size_t w = ucsx_units_to_bytes(units, unit_count, ctx->codec.form, ctx->endianness,
                                   (uint8_t*)out, cap);
    if (w != bytes) return UNICODOID_ERR_INTERNAL;
    *written = w;
    return UNICODOID_OK;
}

static unicodoid_status_t ucsx_sys_decode_char(
    const unicodoid_system_t* sys,
    void* state,
    const void* in,
    size_t len,
    unicodoid_char64_t* ch,
    size_t* read
) {
    (void)state;
    const ucsx_system_ctx_t* ctx = (const ucsx_system_ctx_t*)sys->user_data;
    if (!ctx || !in || !ch || !read) return UNICODOID_ERR_INVALID_PARAM;
    *read = 0;

    /* UCS-M first: the SDK decoder is authoritative inside its range. */
    const unicodoid_system_t* base = ucsx_base_system_get(ctx->codec.form, ctx->endianness);
    if (!base || !base->ops.decode_char) return UNICODOID_ERR_INTERNAL;
    unicodoid_status_t bst = base->ops.decode_char(base, NULL, in, len, ch, read);
    if (bst == UNICODOID_OK || bst == UNICODOID_ERR_INCOMPLETE_SEQUENCE) {
        return bst;
    }

    /* Fall back to the extended grammar. */
    uint64_t value = 0;
    size_t units_read = 0;
    ucsx_status_t st;
    if (ctx->codec.form == UCSX_FORM_8) {
        size_t probe = len < UCSX_ADAPTER_PROBE_BYTES_8 ? len : UCSX_ADAPTER_PROBE_BYTES_8;
        st = ucsx_decode_u64(&ctx->codec, in, probe, &value, &units_read);
        if (st == UCSX_ERR_INCOMPLETE_SEQUENCE && len > probe) {
            return UNICODOID_ERR_OVERFLOW;
        }
    } else if (ctx->codec.form == UCSX_FORM_16) {
        size_t available = len / 2;
        if (available == 0) return UNICODOID_ERR_INCOMPLETE_SEQUENCE;
        size_t probe = available < UCSX_ADAPTER_PROBE_UNITS_16
                           ? available : UCSX_ADAPTER_PROBE_UNITS_16;
        uint16_t units[UCSX_ADAPTER_MAX_UNITS_16];
        size_t got = ucsx_units_from_bytes((const uint8_t*)in, probe * 2, UCSX_FORM_16,
                                          ctx->endianness, units, probe);
        st = ucsx_decode_u64(&ctx->codec, units, got, &value, &units_read);
        if (st == UCSX_ERR_INCOMPLETE_SEQUENCE && available > probe) {
            return UNICODOID_ERR_OVERFLOW;
        }
        units_read *= 2;
    } else if (ctx->codec.form == UCSX_FORM_32) {
        size_t available = len / 4;
        if (available == 0) return UNICODOID_ERR_INCOMPLETE_SEQUENCE;
        size_t probe = available < UCSX_ADAPTER_PROBE_UNITS_32
                           ? available : UCSX_ADAPTER_PROBE_UNITS_32;
        uint32_t units[UCSX_ADAPTER_MAX_UNITS_32];
        size_t got = ucsx_units_from_bytes((const uint8_t*)in, probe * 4, UCSX_FORM_32,
                                          ctx->endianness, units, probe);
        st = ucsx_decode_u64(&ctx->codec, units, got, &value, &units_read);
        if (st == UCSX_ERR_INCOMPLETE_SEQUENCE && available > probe) {
            return UNICODOID_ERR_OVERFLOW;
        }
        units_read *= 4;
    } else {
        return UNICODOID_ERR_INTERNAL;
    }

    if (st == UCSX_OK) {
        *ch = value;
        *read = units_read;
        return UNICODOID_OK;
    }
    return ucsx_map_status(st, false);
}

static unicodoid_status_t ucsx_sys_validate(
    const unicodoid_system_t* sys,
    void* state,
    const void* in,
    size_t len,
    size_t* invalid
) {
    if (len > 0 && !in) return UNICODOID_ERR_INVALID_PARAM;
    if (invalid) *invalid = 0;
    size_t off = 0;
    while (off < len) {
        unicodoid_char64_t ch = 0;
        size_t read = 0;
        unicodoid_status_t st = ucsx_sys_decode_char(
            sys, state, (const uint8_t*)in + off, len - off, &ch, &read
        );
        if (st != UNICODOID_OK) {
            if (invalid) *invalid = off;
            return st;
        }
        if (read == 0) {
            if (invalid) *invalid = off;
            return UNICODOID_ERR_INTERNAL;
        }
        off += read;
    }
    return UNICODOID_OK;
}

static unicodoid_status_t ucsx_sys_char_count(
    const unicodoid_system_t* sys,
    void* state,
    const void* in,
    size_t len,
    size_t* out_count
) {
    if (!out_count) return UNICODOID_ERR_INVALID_PARAM;
    *out_count = 0;
    if (len > 0 && !in) return UNICODOID_ERR_INVALID_PARAM;
    size_t off = 0;
    size_t count = 0;
    while (off < len) {
        unicodoid_char64_t ch = 0;
        size_t read = 0;
        unicodoid_status_t st = ucsx_sys_decode_char(
            sys, state, (const uint8_t*)in + off, len - off, &ch, &read
        );
        if (st != UNICODOID_OK) return st;
        if (read == 0) return UNICODOID_ERR_INTERNAL;
        off += read;
        ++count;
    }
    *out_count = count;
    return UNICODOID_OK;
}

static unicodoid_status_t ucsx_sys_byte_count(
    const unicodoid_system_t* sys,
    const unicodoid_char64_t* chars,
    size_t num_chars,
    size_t* out_bytes
) {
    if (!out_bytes) return UNICODOID_ERR_INVALID_PARAM;
    if (!chars && num_chars > 0) return UNICODOID_ERR_INVALID_PARAM;
    size_t total = 0;
    for (size_t i = 0; i < num_chars; ++i) {
        uint8_t scratch[16];
        size_t written = 0;
        unicodoid_status_t st = ucsx_sys_encode_char(sys, NULL, chars[i], scratch,
                                                     sizeof scratch, &written);
        if (st != UNICODOID_OK) return st;
        if (written > SIZE_MAX - total) return UNICODOID_ERR_OVERFLOW;
        total += written;
    }
    *out_bytes = total;
    return UNICODOID_OK;
}

#define UCSX_SYSTEM_DEFINE(                                                     \
    sys_var, ctx_var, id_value, name_value, space_value, form_value,            \
    endian_value, unit_bits_value, min_bytes_value, max_bytes_value, max_value) \
    static const ucsx_system_ctx_t ctx_var = {                                   \
        { space_value, form_value, 0 }, endian_value                             \
    };                                                                          \
    static const unicodoid_system_t sys_var = {                                 \
        .meta = {                                                               \
            .id = id_value,                                                     \
            .name = name_value,                                                 \
            .version = "1.0.0",                                                 \
            .author = "UCS-X revival project",                                   \
            .description = "UCS-X extended Unicode transformation format",      \
            .code_unit_bits = unit_bits_value,                                   \
            .min_bytes_per_char = min_bytes_value,                               \
            .max_bytes_per_char = max_bytes_value,                               \
            .model = UNICODOID_MODEL_VARIABLE_WIDTH,                             \
            .endianness = (unit_bits_value) == 8                                 \
                ? UNICODOID_ENDIAN_NONE                                         \
                : ((endian_value) == UCSX_ENDIAN_LITTLE                         \
                       ? UNICODOID_ENDIAN_LITTLE : UNICODOID_ENDIAN_BIG),        \
            .compat_level = UNICODOID_COMPAT_PARTIAL,                            \
            .max_char_val = (unicodoid_char64_t)(max_value),                     \
            .replacement_char = UNICODOID_UNICODE_REPLACEMENT                   \
        },                                                                      \
        .ops = {                                                                \
            .encode_char = ucsx_sys_encode_char,                                 \
            .decode_char = ucsx_sys_decode_char,                                 \
            .validate = ucsx_sys_validate,                                       \
            .char_count = ucsx_sys_char_count,                                   \
            .byte_count = ucsx_sys_byte_count                                    \
        },                                                                      \
        .state_size = 0,                                                        \
        .state_init = NULL,                                                     \
        .state_reset = NULL,                                                    \
        .unicode_profile = &s_ucsx_unicode_profile,                             \
        .user_data = (void*)&ctx_var                                             \
    };

/* UCS-G: 1..6 bytes UTF-8, 1..4 units UTF-16, one unit UTF-32. */
UCSX_SYSTEM_DEFINE(s_utfg8, s_ctx_utfg8, UCSX_SYSTEM_ID_UTFG8, "UTF-G-8",
                   UCSX_SPACE_G, UCSX_FORM_8, UCSX_ENDIAN_NONE, 8, 1, 6,
                   UCSX_UCS_G_MAX)
UCSX_SYSTEM_DEFINE(s_utfg16be, s_ctx_utfg16be, UCSX_SYSTEM_ID_UTFG16BE, "UTF-G-16BE",
                   UCSX_SPACE_G, UCSX_FORM_16, UCSX_ENDIAN_BIG, 16, 2, 8,
                   UCSX_UCS_G_MAX)
UCSX_SYSTEM_DEFINE(s_utfg16le, s_ctx_utfg16le, UCSX_SYSTEM_ID_UTFG16LE, "UTF-G-16LE",
                   UCSX_SPACE_G, UCSX_FORM_16, UCSX_ENDIAN_LITTLE, 16, 2, 8,
                   UCSX_UCS_G_MAX)
UCSX_SYSTEM_DEFINE(s_utfg32be, s_ctx_utfg32be, UCSX_SYSTEM_ID_UTFG32BE, "UTF-G-32BE",
                   UCSX_SPACE_G, UCSX_FORM_32, UCSX_ENDIAN_BIG, 32, 4, 4,
                   UCSX_UCS_G_MAX)
UCSX_SYSTEM_DEFINE(s_utfg32le, s_ctx_utfg32le, UCSX_SYSTEM_ID_UTFG32LE, "UTF-G-32LE",
                   UCSX_SPACE_G, UCSX_FORM_32, UCSX_ENDIAN_LITTLE, 32, 4, 4,
                   UCSX_UCS_G_MAX)

/* UCS-E: up to 13 bytes UTF-8, 8 units UTF-16, 3 units UTF-32. */
UCSX_SYSTEM_DEFINE(s_utfe8, s_ctx_utfe8, UCSX_SYSTEM_ID_UTFE8, "UTF-E-8",
                   UCSX_SPACE_E, UCSX_FORM_8, UCSX_ENDIAN_NONE, 8, 1, 13,
                   UCSX_UCS_E_MAX)
UCSX_SYSTEM_DEFINE(s_utfe16be, s_ctx_utfe16be, UCSX_SYSTEM_ID_UTFE16BE, "UTF-E-16BE",
                   UCSX_SPACE_E, UCSX_FORM_16, UCSX_ENDIAN_BIG, 16, 2, 16,
                   UCSX_UCS_E_MAX)
UCSX_SYSTEM_DEFINE(s_utfe16le, s_ctx_utfe16le, UCSX_SYSTEM_ID_UTFE16LE, "UTF-E-16LE",
                   UCSX_SPACE_E, UCSX_FORM_16, UCSX_ENDIAN_LITTLE, 16, 2, 16,
                   UCSX_UCS_E_MAX)
UCSX_SYSTEM_DEFINE(s_utfe32be, s_ctx_utfe32be, UCSX_SYSTEM_ID_UTFE32BE, "UTF-E-32BE",
                   UCSX_SPACE_E, UCSX_FORM_32, UCSX_ENDIAN_BIG, 32, 4, 12,
                   UCSX_UCS_E_MAX)
UCSX_SYSTEM_DEFINE(s_utfe32le, s_ctx_utfe32le, UCSX_SYSTEM_ID_UTFE32LE, "UTF-E-32LE",
                   UCSX_SPACE_E, UCSX_FORM_32, UCSX_ENDIAN_LITTLE, 32, 4, 12,
                   UCSX_UCS_E_MAX)

/* UCS-∞ adapter: 64-bit implementation capacity (not a character-space max). */
UCSX_SYSTEM_DEFINE(s_utfinf8, s_ctx_utfinf8, UCSX_SYSTEM_ID_UTFINF8,
                   "UTF-" UCSX_INF_SIGN "-8", UCSX_SPACE_INFINITY, UCSX_FORM_8,
                   UCSX_ENDIAN_NONE, 8, 1, 13, UINT64_MAX)
UCSX_SYSTEM_DEFINE(s_utfinf16be, s_ctx_utfinf16be, UCSX_SYSTEM_ID_UTFINF16BE,
                   "UTF-" UCSX_INF_SIGN "-16BE", UCSX_SPACE_INFINITY, UCSX_FORM_16,
                   UCSX_ENDIAN_BIG, 16, 2, 16, UINT64_MAX)
UCSX_SYSTEM_DEFINE(s_utfinf16le, s_ctx_utfinf16le, UCSX_SYSTEM_ID_UTFINF16LE,
                   "UTF-" UCSX_INF_SIGN "-16LE", UCSX_SPACE_INFINITY, UCSX_FORM_16,
                   UCSX_ENDIAN_LITTLE, 16, 2, 16, UINT64_MAX)
UCSX_SYSTEM_DEFINE(s_utfinf32be, s_ctx_utfinf32be, UCSX_SYSTEM_ID_UTFINF32BE,
                   "UTF-" UCSX_INF_SIGN "-32BE", UCSX_SPACE_INFINITY, UCSX_FORM_32,
                   UCSX_ENDIAN_BIG, 32, 4, 12, UINT64_MAX)
UCSX_SYSTEM_DEFINE(s_utfinf32le, s_ctx_utfinf32le, UCSX_SYSTEM_ID_UTFINF32LE,
                   "UTF-" UCSX_INF_SIGN "-32LE", UCSX_SPACE_INFINITY, UCSX_FORM_32,
                   UCSX_ENDIAN_LITTLE, 32, 4, 12, UINT64_MAX)

static const unicodoid_system_t* const s_ucsx_systems[] = {
    &s_utfg8, &s_utfg16be, &s_utfg16le, &s_utfg32be, &s_utfg32le,
    &s_utfe8, &s_utfe16be, &s_utfe16le, &s_utfe32be, &s_utfe32le,
    &s_utfinf8, &s_utfinf16be, &s_utfinf16le, &s_utfinf32be, &s_utfinf32le
};

size_t ucsx_systems_count(void) {
    return sizeof(s_ucsx_systems) / sizeof(s_ucsx_systems[0]);
}

const unicodoid_system_t* ucsx_system_at(size_t index) {
    if (index >= ucsx_systems_count()) return NULL;
    return s_ucsx_systems[index];
}

const unicodoid_system_t* ucsx_system_get(
    ucsx_space_t space,
    ucsx_form_t form,
    ucsx_endianness_t endianness
) {
    if (space == UCSX_SPACE_M) {
        return ucsx_base_system_get(form, endianness);
    }
    bool little = endianness == UCSX_ENDIAN_LITTLE;
    switch (space) {
        case UCSX_SPACE_G:
            if (form == UCSX_FORM_8) return &s_utfg8;
            if (form == UCSX_FORM_16) return little ? &s_utfg16le : &s_utfg16be;
            if (form == UCSX_FORM_32) return little ? &s_utfg32le : &s_utfg32be;
            return NULL;
        case UCSX_SPACE_E:
            if (form == UCSX_FORM_8) return &s_utfe8;
            if (form == UCSX_FORM_16) return little ? &s_utfe16le : &s_utfe16be;
            if (form == UCSX_FORM_32) return little ? &s_utfe32le : &s_utfe32be;
            return NULL;
        case UCSX_SPACE_INFINITY:
            if (form == UCSX_FORM_8) return &s_utfinf8;
            if (form == UCSX_FORM_16) return little ? &s_utfinf16le : &s_utfinf16be;
            if (form == UCSX_FORM_32) return little ? &s_utfinf32le : &s_utfinf32be;
            return NULL;
        default:
            return NULL;
    }
}

ucsx_status_t ucsx_systems_register(void) {
    unicodoid_status_t st = unicodoid_registry_init();
    if (st != UNICODOID_OK) return UCSX_ERR_INTERNAL;
    for (size_t i = 0; i < ucsx_systems_count(); ++i) {
        st = unicodoid_registry_register(s_ucsx_systems[i]);
        if (st != UNICODOID_OK && st != UNICODOID_ERR_ALREADY_EXISTS) {
            return UCSX_ERR_INTERNAL;
        }
    }
    return UCSX_OK;
}
