#include "ucsx/ucsx_font.h"

#include <stdlib.h>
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

ucsx_status_t ucsx_font_sidecar_write(
    const ucsx_font_profile_t* profile,
    const ucsx_font_mapping_t* mappings,
    size_t count,
    char* out,
    size_t cap,
    size_t* out_written
) {
    if (!profile || !out_written) return UCSX_ERR_INVALID_ARGUMENT;
    ucsx_status_t st = ucsx_font_mappings_validate(mappings, count);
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
        pos = append_hex(out, cap, pos, mappings[i].code_point);
        pos = append_text(out, cap, pos, " ");
        pos = append_hex(out, cap, pos, mappings[i].glyph_id);
        pos = append_text(out, cap, pos, "\n");
    }
    if (pos > cap) {
        *out_written = pos;
        return UCSX_ERR_BUFFER_TOO_SMALL;
    }
    *out_written = pos;
    if (out && pos < cap) out[pos] = '\0';
    return UCSX_OK;
}

ucsx_status_t ucsx_font_sidecar_read(
    const char* text,
    size_t length,
    ucsx_font_profile_t* out_profile,
    ucsx_font_mapping_t* mappings,
    size_t cap,
    size_t* count
) {
    if ((!text && length > 0) || !out_profile || !count) return UCSX_ERR_INVALID_ARGUMENT;
    *count = 0;
    memset(out_profile, 0, sizeof *out_profile);

    bool header = false;
    size_t stored = 0;
    size_t total = 0;
    size_t declared_count = 0;
    bool have_count = false;
    const char* p = text;
    const char* end = text + length;

    while (p < end) {
        const char* eol = (const char*)memchr(p, '\n', (size_t)(end - p));
        if (!eol) eol = end;
        size_t line_len = (size_t)(eol - p);
        char line[160];
        if (line_len < sizeof line) {
            memcpy(line, p, line_len);
            line[line_len] = '\0';
            char* q = line;
            while (*q == ' ' || *q == '\t' || *q == '\r') ++q;
            if (*q == '#' || *q == '\0') {
                /* comment or blank */
            } else if (strncmp(q, "UCXS-SIDECAR", 12) == 0) {
                unsigned long version = strtoul(q + 12, NULL, 10);
                if (version != 1) return UCSX_ERR_INVALID_SEQUENCE;
                header = true;
            } else if (strncmp(q, "SPACE", 5) == 0) {
                unsigned long v = strtoul(q + 5, NULL, 10);
                if (v > (unsigned long)UCSX_SPACE_INFINITY) return UCSX_ERR_INVALID_SEQUENCE;
                out_profile->space = (ucsx_space_t)v;
            } else if (strncmp(q, "MAXNUD", 6) == 0) {
                out_profile->max_nud = (size_t)strtoul(q + 6, NULL, 10);
            } else if (strncmp(q, "FLAGS", 5) == 0) {
                out_profile->flags = (uint16_t)strtoul(q + 5, NULL, 10);
            } else if (strncmp(q, "COUNT", 5) == 0) {
                declared_count = (size_t)strtoul(q + 5, NULL, 10);
                have_count = true;
            } else {
                char* next = NULL;
                unsigned long cp = strtoul(q, &next, 16);
                if (next == q) return UCSX_ERR_INVALID_SEQUENCE;
                unsigned long glyph = strtoul(next, &next, 16);
                while (*next == ' ' || *next == '\t' || *next == '\r') ++next;
                if (*next != '\0') return UCSX_ERR_INVALID_SEQUENCE;
                if (cp > 0xFFFFFFFFul || glyph > 0xFFFFul) return UCSX_ERR_OUT_OF_RANGE;
                if (mappings && stored < cap) {
                    mappings[stored].code_point = (uint32_t)cp;
                    mappings[stored].glyph_id = (uint32_t)glyph;
                    ++stored;
                }
                ++total;
            }
        }
        p = (eol < end) ? eol + 1 : end;
    }
    if (!header) return UCSX_ERR_INVALID_SEQUENCE;
    if (have_count && declared_count != total) return UCSX_ERR_INVALID_SEQUENCE;
    if (mappings) {
        ucsx_status_t st = ucsx_font_mappings_validate(mappings, stored);
        if (st != UCSX_OK) return st;
    }
    out_profile->mapping_count = (uint32_t)total;
    *count = total;
    if (!mappings) return UCSX_OK;
    return (total > cap) ? UCSX_ERR_BUFFER_TOO_SMALL : UCSX_OK;
}
