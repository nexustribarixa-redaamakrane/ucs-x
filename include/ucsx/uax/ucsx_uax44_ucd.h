#ifndef UCSX_UAX44_UCD_H
#define UCSX_UAX44_UCD_H

/**
 * @file ucsx_uax44_ucd.h
 * @brief UAX #44 Unicode Character Database view for UCS-X.
 *
 * For code points in UCS-M, every property comes from the Unicodoid SDK's
 * generated Unicode 18.0.0 tables.  For extended code points (beyond
 * U+10FFFF) UCS-X defines default values:
 *
 *   General_Category  Co for Extended_Private_Use, Cn for Reserved
 *   Script            Unknown (Zzzz)
 *   Bidi_Class        L
 *   East_Asian_Width  N (Neutral)
 *   ccc               0
 *   XID/ID_Start      false
 *   Default_Ignorable false
 *   Block             none
 *
 * Extended code points carry no Unicode properties.  These are UCS-X
 * defaults, not assignments by the Unicode Consortium.
 */

#include "ucsx/ucsx_types.h"
#include "ucsx/ucsx_space.h"
#include "ucsx/ucsx_uint.h"

#include "unicodoid/unicodoid.h"

#ifdef __cplusplus
extern "C" {
#endif

/** Property snapshot of one UCS-X scalar value. */
typedef struct ucsx_character_info {
    bool is_scalar;              /**< False only for UCS-M surrogates */
    bool in_ucs_m;               /**< Value is within the Unicode code space */
    bool is_assigned;            /**< Unicode-assigned, or UCS-X private use */
    bool is_private_use;         /**< UCS-M Private_Use (General_Category Co) */
    bool is_extended_private_use; /**< UCS-X Extended_Private_Use class */
    bool is_reserved;            /**< UCS-X Reserved class */
    bool is_noncharacter;        /**< Unicode noncharacter (never extended) */
    bool xid_start;
    bool xid_continue;
    bool id_start;
    bool id_continue;
    bool default_ignorable;
    unicodoid_category_t general_category;
    unicodoid_ea_width_t ea_width;
    uint16_t script;             /**< UAX #24 script index (0 = Unknown) */
    uint8_t bidi_class;          /**< unicodoid_bidi_class_t value */
    uint8_t combining_class;
    const char* block_name;      /**< NULL when no block applies */
} ucsx_character_info_t;

/**
 * @brief Compute the property snapshot of a value.
 *
 * Never fails for a valid pointer; extended values get the UCS-X defaults.
 */
ucsx_status_t ucsx_uax44_character_info(const ucsx_uint* value, ucsx_character_info_t* out);

/** Version of the Unicode baseline used for the UCS-M range ("18.0.0"). */
const char* ucsx_uax44_unicode_version(void);

/** General category of a value (UCS-X default for extended values). */
unicodoid_category_t ucsx_uax44_general_category(const ucsx_uint* value);

/** True when the value is a Unicode noncharacter (only possible in UCS-M). */
bool ucsx_uax44_is_noncharacter(const ucsx_uint* value);

/** Block name, or NULL for extended values / unblocked code points. */
const char* ucsx_uax44_block_name(const ucsx_uint* value);

#ifdef __cplusplus
}
#endif

#endif /* UCSX_UAX44_UCD_H */
