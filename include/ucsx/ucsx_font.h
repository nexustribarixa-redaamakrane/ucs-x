#ifndef UCSX_FONT_H
#define UCSX_FONT_H

/**
 * @file ucsx_font.h
 * @brief UCS-X font interoperability profile.
 *
 * UCS-X does not define a new font container.  Instead it defines a profile
 * over OpenType/TrueType:
 *
 *   - an optional custom `UCXS` sfnt table carrying UCS-X metadata;
 *   - extended `cmap` format 12 (segmented) and format 13 (many-to-one)
 *     mappings for code points above U+10FFFF;
 *   - a textual sidecar mapping for engines that clamp at U+10FFFF.
 *
 * The 32-bit `cmap` fields limit font mappings to code points up to
 * U+FFFFFFFF; larger UCS-∞ values are outside any font mapping.  Glyph IDs
 * are 16-bit, so one font holds at most 65,535 glyphs.
 */

#include "ucsx/ucsx_space.h"
#include "ucsx/ucsx_uint.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ---- UCXS metadata table ----------------------------------------------- */

/** Magic of the UCXS table ('UCXS'). */
#define UCSX_FONT_UCXS_MAGIC 0x55435853u
/** Current UCXS table version. */
#define UCSX_FONT_UCXS_VERSION 1u
/** Encoded size of the UCXS table in bytes. */
#define UCSX_FONT_UCXS_SIZE 16u

/** The font carries an extended cmap format 12. */
#define UCSX_FONT_FLAG_CMAP12 0x0001u
/** The font carries an extended cmap format 13. */
#define UCSX_FONT_FLAG_CMAP13 0x0002u
/** A sidecar mapping accompanies the font. */
#define UCSX_FONT_FLAG_SIDECAR 0x0004u

/** Metadata carried by the UCXS table. */
typedef struct ucsx_font_profile {
    ucsx_space_t space;      /**< Declared character space */
    size_t max_nud;          /**< Declared maxNUD, 0 = unbounded */
    uint16_t flags;          /**< UCSX_FONT_FLAG_* bits */
    uint32_t mapping_count;  /**< Extended mappings declared */
} ucsx_font_profile_t;

/** Encode the profile as a 16-byte big-endian UCXS table. */
ucsx_status_t ucsx_font_profile_encode(
    const ucsx_font_profile_t* profile,
    uint8_t out[UCSX_FONT_UCXS_SIZE]
);

/** Decode a UCXS table. */
ucsx_status_t ucsx_font_profile_decode(
    const uint8_t in[UCSX_FONT_UCXS_SIZE],
    ucsx_font_profile_t* out
);

/* ---- Character-to-glyph mappings --------------------------------------- */

/** One character-to-glyph mapping. */
typedef struct ucsx_font_mapping {
    uint32_t code_point; /**< 0..0xFFFFFFFF (font cmap capacity) */
    uint32_t glyph_id;   /**< 0..0xFFFF */
} ucsx_font_mapping_t;

/** One cmap group.  Format 12: glyph = glyph + (cp - start); 13: constant. */
typedef struct ucsx_font_cmap_group {
    uint32_t start;
    uint32_t end;
    uint32_t glyph;
} ucsx_font_cmap_group_t;

/**
 * @brief Validate a mapping array.
 *
 * Requires: non-NULL when count > 0; strictly increasing code points; no
 * surrogates; code points <= 0xFFFFFFFF; glyph IDs <= 0xFFFF.
 */
ucsx_status_t ucsx_font_mappings_validate(
    const ucsx_font_mapping_t* mappings,
    size_t count
);

/** True when the mapping's code point is above U+10FFFF. */
bool ucsx_font_mapping_is_extended(const ucsx_font_mapping_t* mapping);

/* ---- cmap format 12 (segmented coverage) -------------------------------- */

/** Exact encoded size of a format 12 subtable for the mappings. */
ucsx_status_t ucsx_font_cmap12_size(
    const ucsx_font_mapping_t* mappings,
    size_t count,
    size_t* out_size
);

/**
 * @brief Encode mappings as a cmap format 12 subtable.
 *
 * On UCSX_ERR_BUFFER_TOO_SMALL, @p out_written receives the requirement.
 */
ucsx_status_t ucsx_font_cmap12_encode(
    const ucsx_font_mapping_t* mappings,
    size_t count,
    uint8_t* out,
    size_t cap,
    size_t* out_written
);

/**
 * @brief Read the groups of a cmap format 12 subtable.
 *
 * @param out Groups to write, or NULL to count only.
 * @param total_groups Receives the group count.
 */
ucsx_status_t ucsx_font_cmap12_groups(
    const uint8_t* table,
    size_t length,
    ucsx_font_cmap_group_t* out,
    size_t cap,
    size_t* total_groups
);

/* ---- cmap format 13 (many-to-one range) --------------------------------- */

/** Exact encoded size of a format 13 subtable for @p count groups. */
size_t ucsx_font_cmap13_size(size_t count);

/** Encode groups as a cmap format 13 subtable. */
ucsx_status_t ucsx_font_cmap13_encode(
    const ucsx_font_cmap_group_t* groups,
    size_t count,
    uint8_t* out,
    size_t cap,
    size_t* out_written
);

/** Read the groups of a cmap format 13 subtable. */
ucsx_status_t ucsx_font_cmap13_groups(
    const uint8_t* table,
    size_t length,
    ucsx_font_cmap_group_t* out,
    size_t cap,
    size_t* total_groups
);

/* ---- sfnt table directory ----------------------------------------------- */

/** Number of tables in an sfnt/OpenType font, or 0 when unreadable. */
size_t ucsx_font_sfnt_table_count(const uint8_t* font, size_t length);

/**
 * @brief Find a table by four-byte tag.
 *
 * @return true when found, with its offset and length (big-endian values).
 */
bool ucsx_font_sfnt_find_table(
    const uint8_t* font,
    size_t length,
    const char tag[4],
    uint32_t* out_offset,
    uint32_t* out_length
);

/* ---- Sidecar mapping ---------------------------------------------------- */

/* ---- UCS-X extended mappings (arbitrary precision) --------------------- */

/**
 * @brief A UCS-X-native character-to-glyph mapping.
 *
 * Unlike ucsx_font_mapping_t (whose code point is limited to 32 bits by the
 * OpenType cmap format), the code point here is an arbitrary-precision UCS-X
 * value, so it covers UCS-G, UCS-E and UCS-∞.  Each code_point must be
 * initialized (ucsx_font_extended_mapping_init) and released
 * (ucsx_font_extended_mapping_free).
 */
typedef struct ucsx_font_extended_mapping {
    ucsx_uint code_point;
    uint32_t glyph_id;
} ucsx_font_extended_mapping_t;

/** Initialize an extended mapping. */
void ucsx_font_extended_mapping_init(ucsx_font_extended_mapping_t* mapping);

/** Release an extended mapping. */
void ucsx_font_extended_mapping_free(ucsx_font_extended_mapping_t* mapping);

/** Release an array of extended mappings. */
void ucsx_font_extended_mappings_free(
    ucsx_font_extended_mapping_t* mappings,
    size_t count
);

/**
 * @brief Validate extended mappings.
 *
 * Requires strictly increasing scalar code points of any magnitude and
 * 16-bit glyph IDs.
 */
ucsx_status_t ucsx_font_extended_mappings_validate(
    const ucsx_font_extended_mapping_t* mappings,
    size_t count
);

/** True when the mapping's code point is above U+10FFFF. */
bool ucsx_font_extended_mapping_is_extended(
    const ucsx_font_extended_mapping_t* mapping
);

/**
 * @brief Copy the 32-bit cmap mappings into extended mappings.
 *
 * Entries of @p out must be initialized.  On UCSX_ERR_BUFFER_TOO_SMALL,
 * @p out_count receives the requirement.
 */
ucsx_status_t ucsx_font_extended_from_cmap(
    const ucsx_font_mapping_t* in,
    size_t count,
    ucsx_font_extended_mapping_t* out,
    size_t cap,
    size_t* out_count
);

/** Exact encoded size of the binary extended mapping table. */
ucsx_status_t ucsx_font_extended_table_size(
    const ucsx_font_extended_mapping_t* mappings,
    size_t count,
    size_t* out_size
);

/**
 * @brief Encode the binary extended mapping table ('UXM1').
 *
 * Layout: magic 'UXM1', version, count, then per mapping a 16-bit digit
 * count, a 16-bit glyph id and the hexadecimal digits (one byte each,
 * most significant first).
 */
ucsx_status_t ucsx_font_extended_table_encode(
    const ucsx_font_extended_mapping_t* mappings,
    size_t count,
    uint8_t* out,
    size_t cap,
    size_t* out_written
);

/** Decode the binary extended mapping table.  Entries of @p out must be initialized. */
ucsx_status_t ucsx_font_extended_table_decode(
    const uint8_t* in,
    size_t length,
    ucsx_font_extended_mapping_t* out,
    size_t cap,
    size_t* out_count
);

/**
 * @brief Write the textual sidecar mapping.
 *
 * Format: a `UCXS-SIDECAR 1` line, SPACE/MAXNUD/FLAGS/COUNT lines, then one
 * `HEXCP GLYPH` line per mapping (uppercase hex, arbitrary precision).
 */
ucsx_status_t ucsx_font_sidecar_write(
    const ucsx_font_profile_t* profile,
    const ucsx_font_extended_mapping_t* mappings,
    size_t count,
    char* out,
    size_t cap,
    size_t* out_written
);

/**
 * @brief Parse a textual sidecar mapping.
 *
 * Entries of @p mappings must be initialized.  @p mappings may be NULL to
 * query; @p count receives the total number of mappings.
 */
ucsx_status_t ucsx_font_sidecar_read(
    const char* text,
    size_t length,
    ucsx_font_profile_t* out_profile,
    ucsx_font_extended_mapping_t* mappings,
    size_t cap,
    size_t* count
);

#ifdef __cplusplus
}
#endif

#endif /* UCSX_FONT_H */
