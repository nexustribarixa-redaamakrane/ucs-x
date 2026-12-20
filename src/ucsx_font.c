#include "ucsx/ucsx_alloc.h"
#include "ucsx/ucsx_font.h"

#include <limits.h>
#include <string.h>

#define UCSX_CMAP12_FORMAT 12u
#define UCSX_CMAP13_FORMAT 13u
#define UCSX_CMAP_HEADER_SIZE 16u
#define UCSX_CMAP_GROUP_SIZE 12u

static void put_be16(uint8_t* p, uint16_t v) {
    p[0] = (uint8_t)(v >> 8);
    p[1] = (uint8_t)v;
}

static void put_be32(uint8_t* p, uint32_t v) {
    p[0] = (uint8_t)(v >> 24);
    p[1] = (uint8_t)(v >> 16);
    p[2] = (uint8_t)(v >> 8);
    p[3] = (uint8_t)v;
}

static uint16_t get_be16(const uint8_t* p) {
    return (uint16_t)(((uint16_t)p[0] << 8) | p[1]);
}

static uint32_t get_be32(const uint8_t* p) {
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) |
           ((uint32_t)p[2] << 8) | (uint32_t)p[3];
}

/* ---- UCXS metadata table ----------------------------------------------- */

ucsx_status_t ucsx_font_profile_encode(
    const ucsx_font_profile_t* profile,
    uint8_t out[UCSX_FONT_UCXS_SIZE]
) {
    if (!profile || !out) return UCSX_ERR_INVALID_ARGUMENT;
    if ((int)profile->space < 0 || profile->space > UCSX_SPACE_INFINITY) {
        return UCSX_ERR_INVALID_ARGUMENT;
    }
    if (profile->max_nud > 0xFFFF) return UCSX_ERR_OVERFLOW;
    if ((profile->flags & (uint16_t)~0x0007u) != 0) return UCSX_ERR_INVALID_ARGUMENT;
    put_be32(out + 0, UCSX_FONT_UCXS_MAGIC);
    put_be16(out + 4, (uint16_t)UCSX_FONT_UCXS_VERSION);
    put_be16(out + 6, profile->flags);
    out[8] = (uint8_t)profile->space;
    out[9] = 0;
    put_be16(out + 10, (uint16_t)profile->max_nud);
    put_be32(out + 12, profile->mapping_count);
    return UCSX_OK;
}

ucsx_status_t ucsx_font_profile_decode(
    const uint8_t in[UCSX_FONT_UCXS_SIZE],
    ucsx_font_profile_t* out
) {
    if (!in || !out) return UCSX_ERR_INVALID_ARGUMENT;
    if (get_be32(in) != UCSX_FONT_UCXS_MAGIC) return UCSX_ERR_INVALID_SEQUENCE;
    if (get_be16(in + 4) != UCSX_FONT_UCXS_VERSION) return UCSX_ERR_INVALID_SEQUENCE;
    uint16_t flags = get_be16(in + 6);
    if ((flags & (uint16_t)~0x0007u) != 0) return UCSX_ERR_INVALID_SEQUENCE;
    uint8_t space = in[8];
    if (space > (uint8_t)UCSX_SPACE_INFINITY) return UCSX_ERR_INVALID_SEQUENCE;
    out->flags = flags;
    out->space = (ucsx_space_t)space;
    out->max_nud = get_be16(in + 10);
    out->mapping_count = get_be32(in + 12);
    return UCSX_OK;
}

/* ---- Mappings ---------------------------------------------------------- */

ucsx_status_t ucsx_font_mappings_validate(
    const ucsx_font_mapping_t* mappings,
    size_t count
) {
    if (!mappings && count > 0) return UCSX_ERR_INVALID_ARGUMENT;
    for (size_t i = 0; i < count; ++i) {
        if (mappings[i].glyph_id > 0xFFFF) return UCSX_ERR_OUT_OF_RANGE;
        if (ucsx_is_surrogate_u64(mappings[i].code_point)) return UCSX_ERR_SURROGATE;
        if (i > 0 && mappings[i].code_point <= mappings[i - 1].code_point) {
            return UCSX_ERR_INVALID_ARGUMENT;
        }
    }
    return UCSX_OK;
}

bool ucsx_font_mapping_is_extended(const ucsx_font_mapping_t* mapping) {
    return mapping && mapping->code_point > UCSX_UNICODE_MAX_CODE_POINT;
}

/* ---- UCS-X extended mappings (arbitrary precision) --------------------- */

void ucsx_font_extended_mapping_init(ucsx_font_extended_mapping_t* mapping) {
    if (!mapping) return;
    ucsx_uint_init(&mapping->code_point);
    mapping->glyph_id = 0;
}

void ucsx_font_extended_mapping_free(ucsx_font_extended_mapping_t* mapping) {
    if (!mapping) return;
    ucsx_uint_free(&mapping->code_point);
    mapping->glyph_id = 0;
}

void ucsx_font_extended_mappings_free(
    ucsx_font_extended_mapping_t* mappings,
    size_t count
) {
    if (!mappings) return;
    for (size_t i = 0; i < count; ++i) ucsx_font_extended_mapping_free(&mappings[i]);
}

ucsx_status_t ucsx_font_extended_mappings_validate(
    const ucsx_font_extended_mapping_t* mappings,
    size_t count
) {
    if (!mappings && count > 0) return UCSX_ERR_INVALID_ARGUMENT;
    for (size_t i = 0; i < count; ++i) {
        if (mappings[i].glyph_id > 0xFFFF) return UCSX_ERR_OUT_OF_RANGE;
        uint64_t small = 0;
        if (ucsx_uint_to_u64(&mappings[i].code_point, &small) == UCSX_OK &&
            ucsx_is_surrogate_u64(small)) {
            return UCSX_ERR_SURROGATE;
        }
        if (i > 0 && ucsx_uint_cmp(&mappings[i].code_point,
                                  &mappings[i - 1].code_point) <= 0) {
            return UCSX_ERR_INVALID_ARGUMENT;
        }
    }
    return UCSX_OK;
}

bool ucsx_font_extended_mapping_is_extended(
    const ucsx_font_extended_mapping_t* mapping
) {
    if (!mapping) return false;
    uint64_t small = 0;
    if (ucsx_uint_to_u64(&mapping->code_point, &small) == UCSX_OK) {
        return small > UCSX_UNICODE_MAX_CODE_POINT;
    }
    return true; /* beyond 64 bits is certainly beyond U+10FFFF */
}

ucsx_status_t ucsx_font_extended_from_cmap(
    const ucsx_font_mapping_t* in,
    size_t count,
    ucsx_font_extended_mapping_t* out,
    size_t cap,
    size_t* out_count
) {
    if (!out_count) return UCSX_ERR_INVALID_ARGUMENT;
    *out_count = count;
    if (!out || cap < count) return UCSX_ERR_BUFFER_TOO_SMALL;
    if (!in && count > 0) return UCSX_ERR_INVALID_ARGUMENT;
    for (size_t i = 0; i < count; ++i) {
        ucsx_status_t st = ucsx_uint_set_u64(&out[i].code_point, in[i].code_point);
        if (st != UCSX_OK) return st;
        out[i].glyph_id = in[i].glyph_id;
    }
    return UCSX_OK;
}

#define UCSX_UXM_MAGIC 0x55584D31u /* 'UXM1' */
#define UCSX_UXM_VERSION 1u
#define UCSX_UXM_HEADER_SIZE 12u
#define UCSX_UXM_ENTRY_HEADER 4u

ucsx_status_t ucsx_font_extended_table_size(
    const ucsx_font_extended_mapping_t* mappings,
    size_t count,
    size_t* out_size
) {
    if (!out_size) return UCSX_ERR_INVALID_ARGUMENT;
    ucsx_status_t st = ucsx_font_extended_mappings_validate(mappings, count);
    if (st != UCSX_OK) return st;
    size_t total = UCSX_UXM_HEADER_SIZE;
    for (size_t i = 0; i < count; ++i) {
        size_t digits = ucsx_uint_hex_digit_count(&mappings[i].code_point);
        if (total > SIZE_MAX - (UCSX_UXM_ENTRY_HEADER + digits)) return UCSX_ERR_OVERFLOW;
        total += UCSX_UXM_ENTRY_HEADER + digits;
    }
    *out_size = total;
    return UCSX_OK;
}

ucsx_status_t ucsx_font_extended_table_encode(
    const ucsx_font_extended_mapping_t* mappings,
    size_t count,
    uint8_t* out,
    size_t cap,
    size_t* out_written
) {
    size_t required = 0;
    ucsx_status_t st = ucsx_font_extended_table_size(mappings, count, &required);
    if (st != UCSX_OK) return st;
    if (out_written) *out_written = required;
    if (!out || cap < required) return UCSX_ERR_BUFFER_TOO_SMALL;
    if (count > 0xFFFFFFFFu) return UCSX_ERR_OVERFLOW;

    put_be32(out + 0, UCSX_UXM_MAGIC);
    put_be16(out + 4, (uint16_t)UCSX_UXM_VERSION);
    put_be16(out + 6, 0);
    put_be32(out + 8, (uint32_t)count);
    size_t o = UCSX_UXM_HEADER_SIZE;
    for (size_t i = 0; i < count; ++i) {
        size_t digits = ucsx_uint_hex_digit_count(&mappings[i].code_point);
        if (digits > 0xFFFF) return UCSX_ERR_OVERFLOW;
        put_be16(out + o, (uint16_t)digits);
        put_be16(out + o + 2, (uint16_t)mappings[i].glyph_id);
        o += UCSX_UXM_ENTRY_HEADER;
        for (size_t k = digits; k-- > 0;) {
            out[o++] = (uint8_t)ucsx_uint_get_bits(&mappings[i].code_point, (size_t)(4 * k), 4);
        }
    }
    return UCSX_OK;
}

ucsx_status_t ucsx_font_extended_table_decode(
    const uint8_t* in,
    size_t length,
    ucsx_font_extended_mapping_t* out,
    size_t cap,
    size_t* out_count
) {
    if (!in || !out_count) return UCSX_ERR_INVALID_ARGUMENT;
    if (length < UCSX_UXM_HEADER_SIZE) return UCSX_ERR_INCOMPLETE_SEQUENCE;
    if (get_be32(in) != UCSX_UXM_MAGIC) return UCSX_ERR_INVALID_SEQUENCE;
    if (get_be16(in + 4) != UCSX_UXM_VERSION) return UCSX_ERR_INVALID_SEQUENCE;
    uint32_t count = get_be32(in + 8);
    size_t o = UCSX_UXM_HEADER_SIZE;
    uint32_t previous = 0;
    bool have_previous = false;
    for (uint32_t i = 0; i < count; ++i) {
        if (length - o < UCSX_UXM_ENTRY_HEADER) return UCSX_ERR_INCOMPLETE_SEQUENCE;
        uint16_t digits = get_be16(in + o);
        uint16_t glyph = get_be16(in + o + 2);
        o += UCSX_UXM_ENTRY_HEADER;
        if (length - o < digits) return UCSX_ERR_INCOMPLETE_SEQUENCE;
        if (out && i < cap) {
            ucsx_uint_set_u64(&out[i].code_point, 0);
            for (uint16_t k = 0; k < digits; ++k) {
                if (in[o + k] > 0xF) return UCSX_ERR_INVALID_SEQUENCE;
                ucsx_status_t st = ucsx_uint_shift_or(&out[i].code_point, 4, in[o + k]);
                if (st != UCSX_OK) return st;
            }
            out[i].glyph_id = glyph;
        }
        o += digits;
        (void)previous;
        (void)have_previous;
    }
    if (o != length) return UCSX_ERR_INVALID_SEQUENCE;
    *out_count = count;
    if (out) {
        ucsx_status_t st = ucsx_font_extended_mappings_validate(out,
                                                                cap < count ? cap : count);
        if (st != UCSX_OK) return st;
    }
    return (out && cap < count) ? UCSX_ERR_BUFFER_TOO_SMALL : UCSX_OK;
}

/* ---- cmap format 12 ---------------------------------------------------- */

static size_t cmap12_group_count(const ucsx_font_mapping_t* mappings, size_t count) {
    size_t groups = 0;
    for (size_t i = 0; i < count; ++i) {
        if (i == 0 ||
            mappings[i].code_point != mappings[i - 1].code_point + 1 ||
            mappings[i].glyph_id != mappings[i - 1].glyph_id + 1) {
            ++groups;
        }
    }
    return groups;
}

ucsx_status_t ucsx_font_cmap12_size(
    const ucsx_font_mapping_t* mappings,
    size_t count,
    size_t* out_size
) {
    if (!out_size) return UCSX_ERR_INVALID_ARGUMENT;
    ucsx_status_t st = ucsx_font_mappings_validate(mappings, count);
    if (st != UCSX_OK) return st;
    size_t groups = cmap12_group_count(mappings, count);
    if (groups > (SIZE_MAX - UCSX_CMAP_HEADER_SIZE) / UCSX_CMAP_GROUP_SIZE) {
        return UCSX_ERR_OVERFLOW;
    }
    *out_size = UCSX_CMAP_HEADER_SIZE + groups * UCSX_CMAP_GROUP_SIZE;
    return UCSX_OK;
}

ucsx_status_t ucsx_font_cmap12_encode(
    const ucsx_font_mapping_t* mappings,
    size_t count,
    uint8_t* out,
    size_t cap,
    size_t* out_written
) {
    size_t required = 0;
    ucsx_status_t st = ucsx_font_cmap12_size(mappings, count, &required);
    if (st != UCSX_OK) return st;
    if (out_written) *out_written = required;
    if (!out || cap < required) return UCSX_ERR_BUFFER_TOO_SMALL;

    size_t groups = cmap12_group_count(mappings, count);
    put_be16(out + 0, (uint16_t)UCSX_CMAP12_FORMAT);
    put_be16(out + 2, 0);
    put_be32(out + 4, (uint32_t)required);
    put_be32(out + 8, 0);
    put_be32(out + 12, (uint32_t)groups);

    size_t o = UCSX_CMAP_HEADER_SIZE;
    size_t i = 0;
    while (i < count) {
        uint32_t start = mappings[i].code_point;
        uint32_t glyph = mappings[i].glyph_id;
        size_t j = i + 1;
        while (j < count &&
               mappings[j].code_point == mappings[j - 1].code_point + 1 &&
               mappings[j].glyph_id == mappings[j - 1].glyph_id + 1) {
            ++j;
        }
        uint32_t end = mappings[j - 1].code_point;
        if (glyph + (end - start) > 0xFFFF) return UCSX_ERR_OUT_OF_RANGE;
        put_be32(out + o, start);
        put_be32(out + o + 4, end);
        put_be32(out + o + 8, glyph);
        o += UCSX_CMAP_GROUP_SIZE;
        i = j;
    }
    return UCSX_OK;
}

ucsx_status_t ucsx_font_cmap12_groups(
    const uint8_t* table,
    size_t length,
    ucsx_font_cmap_group_t* out,
    size_t cap,
    size_t* total_groups
) {
    if (!table || !total_groups) return UCSX_ERR_INVALID_ARGUMENT;
    if (length < UCSX_CMAP_HEADER_SIZE) return UCSX_ERR_INCOMPLETE_SEQUENCE;
    if (get_be16(table) != UCSX_CMAP12_FORMAT) return UCSX_ERR_INVALID_SEQUENCE;
    uint32_t sub_length = get_be32(table + 4);
    uint32_t groups = get_be32(table + 12);
    if (sub_length < UCSX_CMAP_HEADER_SIZE || sub_length > length) {
        return UCSX_ERR_INVALID_SEQUENCE;
    }
    if (groups > (sub_length - UCSX_CMAP_HEADER_SIZE) / UCSX_CMAP_GROUP_SIZE) {
        return UCSX_ERR_INVALID_SEQUENCE;
    }
    uint32_t previous_end = 0;
    for (uint32_t i = 0; i < groups; ++i) {
        const uint8_t* g = table + UCSX_CMAP_HEADER_SIZE + i * UCSX_CMAP_GROUP_SIZE;
        uint32_t start = get_be32(g);
        uint32_t end = get_be32(g + 4);
        uint32_t glyph = get_be32(g + 8);
        if (start > end) return UCSX_ERR_INVALID_SEQUENCE;
        if (i > 0 && start <= previous_end) return UCSX_ERR_INVALID_SEQUENCE;
        if (glyph + (end - start) > 0xFFFF) return UCSX_ERR_OUT_OF_RANGE;
        if (ucsx_is_surrogate_u64(start) || ucsx_is_surrogate_u64(end)) {
            /* A group may span the surrogate range only if it is not mapped;
               simplest policy: reject groups that start or end inside it. */
            return UCSX_ERR_SURROGATE;
        }
        if (out && i < cap) {
            out[i].start = start;
            out[i].end = end;
            out[i].glyph = glyph;
        }
        previous_end = end;
    }
    *total_groups = groups;
    return UCSX_OK;
}

/* ---- cmap format 13 ---------------------------------------------------- */

size_t ucsx_font_cmap13_size(size_t count) {
    if (count > (SIZE_MAX - UCSX_CMAP_HEADER_SIZE) / UCSX_CMAP_GROUP_SIZE) return 0;
    return UCSX_CMAP_HEADER_SIZE + count * UCSX_CMAP_GROUP_SIZE;
}

static ucsx_status_t cmap13_validate_groups(
    const ucsx_font_cmap_group_t* groups,
    size_t count
) {
    if (!groups && count > 0) return UCSX_ERR_INVALID_ARGUMENT;
    for (size_t i = 0; i < count; ++i) {
        if (groups[i].start > groups[i].end) return UCSX_ERR_INVALID_ARGUMENT;
        if (groups[i].glyph > 0xFFFF) return UCSX_ERR_OUT_OF_RANGE;
        if (i > 0 && groups[i].start <= groups[i - 1].end) {
            return UCSX_ERR_INVALID_ARGUMENT;
        }
    }
    return UCSX_OK;
}

ucsx_status_t ucsx_font_cmap13_encode(
    const ucsx_font_cmap_group_t* groups,
    size_t count,
    uint8_t* out,
    size_t cap,
    size_t* out_written
) {
    ucsx_status_t st = cmap13_validate_groups(groups, count);
    if (st != UCSX_OK) return st;
    size_t required = ucsx_font_cmap13_size(count);
    if (required == 0) return UCSX_ERR_OVERFLOW;
    if (out_written) *out_written = required;
    if (!out || cap < required) return UCSX_ERR_BUFFER_TOO_SMALL;

    put_be16(out + 0, (uint16_t)UCSX_CMAP13_FORMAT);
    put_be16(out + 2, 0);
    put_be32(out + 4, (uint32_t)required);
    put_be32(out + 8, 0);
    put_be32(out + 12, (uint32_t)count);
    for (size_t i = 0; i < count; ++i) {
        uint8_t* g = out + UCSX_CMAP_HEADER_SIZE + i * UCSX_CMAP_GROUP_SIZE;
        put_be32(g, groups[i].start);
        put_be32(g + 4, groups[i].end);
        put_be32(g + 8, groups[i].glyph);
    }
    return UCSX_OK;
}

ucsx_status_t ucsx_font_cmap13_groups(
    const uint8_t* table,
    size_t length,
    ucsx_font_cmap_group_t* out,
    size_t cap,
    size_t* total_groups
) {
    if (!table || !total_groups) return UCSX_ERR_INVALID_ARGUMENT;
    if (length < UCSX_CMAP_HEADER_SIZE) return UCSX_ERR_INCOMPLETE_SEQUENCE;
    if (get_be16(table) != UCSX_CMAP13_FORMAT) return UCSX_ERR_INVALID_SEQUENCE;
    uint32_t sub_length = get_be32(table + 4);
    uint32_t groups = get_be32(table + 12);
    if (sub_length < UCSX_CMAP_HEADER_SIZE || sub_length > length) {
        return UCSX_ERR_INVALID_SEQUENCE;
    }
    if (groups > (sub_length - UCSX_CMAP_HEADER_SIZE) / UCSX_CMAP_GROUP_SIZE) {
        return UCSX_ERR_INVALID_SEQUENCE;
    }
    uint32_t previous_end = 0;
    for (uint32_t i = 0; i < groups; ++i) {
        const uint8_t* g = table + UCSX_CMAP_HEADER_SIZE + i * UCSX_CMAP_GROUP_SIZE;
        uint32_t start = get_be32(g);
        uint32_t end = get_be32(g + 4);
        uint32_t glyph = get_be32(g + 8);
        if (start > end) return UCSX_ERR_INVALID_SEQUENCE;
        if (i > 0 && start <= previous_end) return UCSX_ERR_INVALID_SEQUENCE;
        if (glyph > 0xFFFF) return UCSX_ERR_OUT_OF_RANGE;
        if (out && i < cap) {
            out[i].start = start;
            out[i].end = end;
            out[i].glyph = glyph;
        }
        previous_end = end;
    }
    *total_groups = groups;
    return UCSX_OK;
}

/* ---- sfnt table directory ----------------------------------------------- */

static bool sfnt_readable(const uint8_t* font, size_t length, uint16_t* out_count) {
    if (!font || length < 12) return false;
    uint32_t version = get_be32(font);
    if (version != 0x00010000u && version != 0x4F54544Fu /*OTTO*/ &&
        version != 0x74727565u /*true*/) {
        return false;
    }
    uint16_t count = get_be16(font + 4);
    if ((size_t)count > (length - 12) / 16) return false;
    *out_count = count;
    return true;
}

size_t ucsx_font_sfnt_table_count(const uint8_t* font, size_t length) {
    uint16_t count = 0;
    if (!sfnt_readable(font, length, &count)) return 0;
    return count;
}

bool ucsx_font_sfnt_find_table(
    const uint8_t* font,
    size_t length,
    const char tag[4],
    uint32_t* out_offset,
    uint32_t* out_length
) {
    uint16_t count = 0;
    if (!tag || !sfnt_readable(font, length, &count)) return false;
    for (uint16_t i = 0; i < count; ++i) {
        const uint8_t* record = font + 12 + (size_t)i * 16;
        if (memcmp(record, tag, 4) != 0) continue;
        uint32_t offset = get_be32(record + 8);
        uint32_t table_length = get_be32(record + 12);
        if ((uint64_t)offset + (uint64_t)table_length > (uint64_t)length) return false;
        if (out_offset) *out_offset = offset;
        if (out_length) *out_length = table_length;
        return true;
    }
    return false;
}

/* ---- Sidecar mapping ---------------------------------------------------- */

static size_t append_text(char* out, size_t cap, size_t pos, const char* text) {
    while (*text) {
        if (out && pos < cap) out[pos] = *text;
        ++pos;
        ++text;
    }
    return pos;
}

static size_t append_hex(char* out, size_t cap, size_t pos, uint32_t value) {
    char digits[8];
    int n = 0;
    if (value == 0) digits[n++] = '0';
    while (value) {
        unsigned d = value & 0xFu;
        digits[n++] = (char)(d < 10 ? '0' + d : 'A' + d - 10);
        value >>= 4;
    }
    while (n > 0) {
        if (out && pos < cap) out[pos] = digits[--n];
        else --n;
        ++pos;
    }
    return pos;
}

static size_t append_dec(char* out, size_t cap, size_t pos, size_t value) {
    char digits[24];
    int n = 0;
    if (value == 0) digits[n++] = '0';
    while (value) {
        digits[n++] = (char)('0' + (value % 10));
        value /= 10;
    }
    while (n > 0) {
        if (out && pos < cap) out[pos] = digits[--n];
        else --n;
        ++pos;
    }
    return pos;
}

/* Append a UTFX value as uppercase hexadecimal digits. */
static size_t append_uint_hex(char* out, size_t cap, size_t pos, const ucsx_uint* value) {
    size_t digits = ucsx_uint_hex_digit_count(value);
    if (digits == 0) {
        if (out && pos < cap) out[pos] = '0';
        return pos + 1;
    }
    for (size_t k = digits; k-- > 0;) {
        unsigned d = ucsx_uint_get_bits(value, 4 * k, 4);
        char c = (char)(d < 10 ? '0' + d : 'A' + d - 10);
        if (out && pos < cap) out[pos] = c;
        ++pos;
    }
    return pos;
}

ucsx_status_t ucsx_font_sidecar_write(
    const ucsx_font_profile_t* profile,
    const ucsx_font_extended_mapping_t* mappings,
    size_t count,
    char* out,
    size_t cap,
    size_t* out_written
) {
    if (!profile || !out_written) return UCSX_ERR_INVALID_ARGUMENT;
    ucsx_status_t st = ucsx_font_extended_mappings_validate(mappings, count);
    if (st != UCSX_OK) return st;

    size_t pos = 0;
    pos = append_text(out, cap, pos, "UCXS-SIDECAR 1\n");
    pos = append_text(out, cap, pos, "SPACE ");
    pos = append_dec(out, cap, pos, (size_t)profile->space);
    pos = append_text(out, cap, pos, "\nMAXNUD ");
    pos = append_dec(out, cap, pos, profile->max_nud);
    pos = append_text(out, cap, pos, "\nFLAGS ");
    pos = append_dec(out, cap, pos, profile->flags);
    pos = append_text(out, cap, pos, "\nCOUNT ");
    pos = append_dec(out, cap, pos, count);
    pos = append_text(out, cap, pos, "\n");
    for (size_t i = 0; i < count; ++i) {
        pos = append_uint_hex(out, cap, pos, &mappings[i].code_point);
        pos = append_text(out, cap, pos, " ");
        pos = append_hex(out, cap, pos, mappings[i].glyph_id);
        pos = append_text(out, cap, pos, "\n");
    }
    *out_written = pos;
    if (pos > cap) return UCSX_ERR_BUFFER_TOO_SMALL;
    if (out && pos < cap) out[pos] = '\0';
    return UCSX_OK;
}

static bool line_prefix(const char* line, const char* stop, const char* keyword) {
    size_t n = strlen(keyword);
    return (size_t)(stop - line) >= n && memcmp(line, keyword, n) == 0;
}

static bool parse_decimal_field(
    const char* line,
    const char* stop,
    size_t skip,
    unsigned long* out_value
) {
    const char* p = line + skip;
    unsigned long value = 0;
    bool any = false;
    while (p < stop && (*p == ' ' || *p == '\t')) ++p;
    while (p < stop && *p >= '0' && *p <= '9') {
        unsigned d = (unsigned)(*p - '0');
        if (value > (ULONG_MAX - d) / 10u) return false;
        value = value * 10u + d;
        any = true;
        ++p;
    }
    if (!any) return false;
    while (p < stop && (*p == ' ' || *p == '\t' || *p == '\r')) ++p;
    if (p != stop) return false;
    *out_value = value;
    return true;
}

static bool parse_hex_token(const char* token, size_t length, unsigned long* out_value) {
    unsigned long value = 0;
    if (length == 0) return false;
    for (size_t i = 0; i < length; ++i) {
        unsigned d;
        char c = token[i];
        if (c >= '0' && c <= '9') d = (unsigned)(c - '0');
        else if (c >= 'A' && c <= 'F') d = (unsigned)(c - 'A' + 10);
        else if (c >= 'a' && c <= 'f') d = (unsigned)(c - 'a' + 10);
        else return false;
        if (value > (ULONG_MAX - d) / 16u) return false;
        value = value * 16u + d;
    }
    *out_value = value;
    return true;
}

ucsx_status_t ucsx_font_sidecar_read(
    const char* text,
    size_t length,
    ucsx_font_profile_t* out_profile,
    ucsx_font_extended_mapping_t* mappings,
    size_t cap,
    size_t* count
) {
    if ((!text && length > 0) || !out_profile || !count) {
        return UCSX_ERR_INVALID_ARGUMENT;
    }
    *count = 0;
    memset(out_profile, 0, sizeof *out_profile);

    bool header = false;
    bool have_count = false;
    size_t declared = 0;
    size_t total = 0;
    size_t stored = 0;
    const char* p = text;
    const char* end = text + length;

    while (p < end) {
        const char* eol = (const char*)memchr(p, '\n', (size_t)(end - p));
        if (!eol) eol = end;
        const char* q = p;
        const char* stop = eol;
        while (q < stop && (*q == ' ' || *q == '\t' || *q == '\r')) ++q;
        if (q >= stop || *q == '#') {
            p = (eol < end) ? eol + 1 : end;
            continue;
        }
        unsigned long number = 0;
        if (line_prefix(q, stop, "UCXS-SIDECAR")) {
            if (!parse_decimal_field(q, stop, 12, &number) || number != 1) {
                return UCSX_ERR_INVALID_SEQUENCE;
            }
            header = true;
        } else if (line_prefix(q, stop, "SPACE")) {
            if (!parse_decimal_field(q, stop, 5, &number) ||
                number > (unsigned long)UCSX_SPACE_INFINITY) {
                return UCSX_ERR_INVALID_SEQUENCE;
            }
            out_profile->space = (ucsx_space_t)number;
        } else if (line_prefix(q, stop, "MAXNUD")) {
            if (!parse_decimal_field(q, stop, 6, &number)) return UCSX_ERR_INVALID_SEQUENCE;
            out_profile->max_nud = (size_t)number;
        } else if (line_prefix(q, stop, "FLAGS")) {
            if (!parse_decimal_field(q, stop, 5, &number) || number > 0xFFFFul) {
                return UCSX_ERR_INVALID_SEQUENCE;
            }
            out_profile->flags = (uint16_t)number;
        } else if (line_prefix(q, stop, "COUNT")) {
            if (!parse_decimal_field(q, stop, 5, &number)) return UCSX_ERR_INVALID_SEQUENCE;
            declared = (size_t)number;
            have_count = true;
        } else {
            /* HEXCP GLYPH */
            const char* cp_start = q;
            while (q < stop && *q != ' ' && *q != '\t') ++q;
            size_t cp_len = (size_t)(q - cp_start);
            if (cp_len == 0) return UCSX_ERR_INVALID_SEQUENCE;
            while (q < stop && (*q == ' ' || *q == '\t')) ++q;
            const char* g_start = q;
            while (q < stop && *q != ' ' && *q != '\t' && *q != '\r') ++q;
            size_t g_len = (size_t)(q - g_start);
            while (q < stop) {
                if (*q != ' ' && *q != '\t' && *q != '\r') return UCSX_ERR_INVALID_SEQUENCE;
                ++q;
            }
            if (g_len == 0) return UCSX_ERR_INVALID_SEQUENCE;

            char gbuf[16];
            if (g_len >= sizeof gbuf) return UCSX_ERR_INVALID_SEQUENCE;
            unsigned long glyph = 0;
            if (!parse_hex_token(g_start, g_len, &glyph)) {
                return UCSX_ERR_INVALID_SEQUENCE;
            }
            if (glyph > 0xFFFFul) return UCSX_ERR_OUT_OF_RANGE;

            char stack[128];
            char* cp_buf = stack;
            char* heap = NULL;
            if (cp_len + 1 > sizeof stack) {
                heap = (char*)ucsx_malloc(cp_len + 1);
                if (!heap) return UCSX_ERR_ALLOCATION_FAILED;
                cp_buf = heap;
            }
            memcpy(cp_buf, cp_start, cp_len);
            cp_buf[cp_len] = '\0';
            ucsx_uint parsed;
            ucsx_uint_init(&parsed);
            ucsx_status_t st = ucsx_uint_set_hex(&parsed, cp_buf);
            ucsx_free(heap);
            if (st != UCSX_OK) {
                ucsx_uint_free(&parsed);
                return UCSX_ERR_INVALID_SEQUENCE;
            }
            if (mappings && stored < cap) {
                st = ucsx_uint_copy(&mappings[stored].code_point, &parsed);
                if (st == UCSX_OK) {
                    mappings[stored].glyph_id = (uint32_t)glyph;
                    ++stored;
                }
            }
            ucsx_uint_free(&parsed);
            if (st != UCSX_OK) return st;
            ++total;
        }
        p = (eol < end) ? eol + 1 : end;
    }

    if (!header) return UCSX_ERR_INVALID_SEQUENCE;
    if (have_count && declared != total) return UCSX_ERR_INVALID_SEQUENCE;
    out_profile->mapping_count = (uint32_t)total;
    *count = total;
    if (!mappings) return UCSX_OK;
    if (total > cap) return UCSX_ERR_BUFFER_TOO_SMALL;
    return ucsx_font_extended_mappings_validate(mappings, stored);
}
