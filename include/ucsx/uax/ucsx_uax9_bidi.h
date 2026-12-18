#ifndef UCSX_UAX9_BIDI_H
#define UCSX_UAX9_BIDI_H

/**
 * @file ucsx_uax9_bidi.h
 * @brief UAX #9 Unicode Bidirectional Algorithm for UCS-X.
 *
 * UCS-M values use the SDK's full UBA implementation (levels, brackets,
 * mirroring).  Extended code points have Bidi_Class L (left-to-right), so
 * they behave as neutral-to-RTL plain starters: the SDK runs on a scalar
 * array in which each extended value is substituted by U+0041, and levels are
 * mapped back position by position.
 */

#include "ucsx/ucsx_uint.h"

#ifdef __cplusplus
extern "C" {
#endif

/** Bidi_Class of a value (unicodoid_bidi_class_t); L for extended values. */
uint8_t ucsx_uax9_bidi_class(const ucsx_uint* value);

/** Paragraph embedding level (0 LTR, 1 RTL) per P2/P3. */
uint8_t ucsx_uax9_paragraph_level(const ucsx_uint* values, size_t length, int base_dir);

/**
 * @brief Resolve embedding levels for one paragraph.
 *
 * @param out Level per position, or NULL to query only.
 * @return Number of positions (== length).
 */
size_t ucsx_uax9_resolve_levels(
    const ucsx_uint* values,
    size_t length,
    int base_dir,
    uint8_t* out,
    size_t cap
);

/**
 * @brief Reorder to visual order (L2) with mirroring (L3/L4).
 *
 * Mirroring applies only to UCS-M characters; extended values have no
 * mirrored glyph.
 */
ucsx_status_t ucsx_uax9_visual_order(
    const ucsx_uint* values,
    size_t length,
    int base_dir,
    ucsx_uint* out,
    size_t cap,
    size_t* out_written
);

/** True when the value has a mirrored counterpart (false for extended). */
bool ucsx_uax9_is_mirrored(const ucsx_uint* value);

/** Mirrored glyph of a value, or the value itself when none applies. */
ucsx_status_t ucsx_uax9_mirrored_glyph(const ucsx_uint* value, ucsx_uint* out);

#ifdef __cplusplus
}
#endif

#endif /* UCSX_UAX9_BIDI_H */
