#ifndef UCSX_REPORTS_H
#define UCSX_REPORTS_H

/**
 * @file ucsx_reports.h
 * @brief UCS-X views of the repertoire-bound Unicode reports.
 *
 * These reports are defined over assigned Unicode characters or specific
 * scripts.  UCS-X still exposes them: every function delegates the UCS-M
 * range (0..10FFFF) to the Unicodoid SDK and returns the documented UCS-X
 * default for extended code points (above U+10FFFF), which are private-use
 * or reserved and have none of these properties.
 *
 * Covered reports: UAX #38, #45, #53, #57, #60; UTS #37, #46, #51;
 * UTR #54, #56.
 */

#include "ucsx/ucsx_uint.h"

#include "unicodoid/unicodoid_ucd.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ---- UAX #38: Unicode Han Database (Unihan) ---------------------------- */

/** True for a unified CJK ideograph (false for extended values). */
bool ucsx_uax38_is_unified_ideograph(const ucsx_uint* value);

/** True inside a CJK block (false for extended values). */
bool ucsx_uax38_is_cjk_block(const ucsx_uint* value);

/* ---- UAX #45: U-Source Ideographs -------------------------------------- */

/** True for a U-source ideograph (false for extended values). */
bool ucsx_uax45_is_usource(const ucsx_uint* value);

/* ---- UAX #53: Arabic Mark Rendering ------------------------------------ */

/** Joining type (unicodoid_jt_t); U for extended values. */
uint8_t ucsx_uax53_joining_type(const ucsx_uint* value);

/** True for a joining-transparent mark (false for extended values). */
bool ucsx_uax53_is_joining_transparent(const ucsx_uint* value);

/* ---- UAX #57: Unikemet ------------------------------------------------- */

/** True for an Egyptian hieroglyph (false for extended values). */
bool ucsx_uax57_is_hieroglyph(const ucsx_uint* value);

/* ---- UAX #60: East Asian Script Data ----------------------------------- */

/** True for a character of an East Asian script (false for extended values). */
bool ucsx_uax60_is_ea_script(const ucsx_uint* value);

/* ---- UTS #37: Ideographic Variation Database --------------------------- */

/** True for a variation selector (false for extended values). */
bool ucsx_uts37_is_variation_selector(const ucsx_uint* value);

/* ---- UTS #46: IDNA Compatibility Processing ---------------------------- */

/**
 * IDNA disposition (unicodoid_uts46_disposition_t).
 * Extended values are UNICODOID_UTS46_DISALLOWED.
 */
int ucsx_uts46_disposition(const ucsx_uint* value);

/* ---- UTS #51: Unicode Emoji -------------------------------------------- */

/** True for an Emoji character (false for extended values). */
bool ucsx_uts51_is_emoji(const ucsx_uint* value);

/* ---- UTR #54: Mongolian 12.1 Baseline ---------------------------------- */

/** True for a Mongolian character (false for extended values). */
bool ucsx_utr54_is_mongolian(const ucsx_uint* value);

/* ---- UTR #56: Cuneiform Sign Lists ------------------------------------- */

/** True for a Cuneiform character (false for extended values). */
bool ucsx_utr56_is_cuneiform(const ucsx_uint* value);

#ifdef __cplusplus
}
#endif

#endif /* UCSX_REPORTS_H */
