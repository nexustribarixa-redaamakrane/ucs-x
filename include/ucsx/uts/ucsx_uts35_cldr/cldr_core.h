#ifndef UCSX_UTS35_CLDR_CORE_H
#define UCSX_UTS35_CLDR_CORE_H

/**
 * @file ucsx_uts35_cldr_core.h
 * @brief UTS #35 CLDR core: the UCS-X repertoire boundary.
 *
 * CLDR is locale data for Unicode characters.  UCS-X text may contain code
 * points beyond U+10FFFF, which have no CLDR data.  This part owns the
 * boundary between UCS-X text and the CLDR repertoire: classification and
 * explicit conversion policies.
 */

#include "ucsx/ucsx_uint.h"

#ifdef __cplusplus
extern "C" {
#endif

/** Policy for extended code points when crossing into the CLDR repertoire. */
typedef enum ucsx_uts35_policy {
    UCSX_UTS35_REJECT  = 0, /**< Extended values are an error. */
    UCSX_UTS35_REPLACE = 1, /**< Extended values become U+FFFD. */
    UCSX_UTS35_DROP    = 2  /**< Extended values are removed. */
} ucsx_uts35_policy_t;

/** CLDR version string of the SDK's locale data. */
const char* ucsx_uts35_cldr_version(void);

/** True when @p tag is a valid CLDR locale identifier. */
bool ucsx_uts35_cldr_is_valid_locale(const char* tag);

/**
 * @brief True when the value belongs to the CLDR repertoire.
 *
 * UCS-M scalar values: true.  Extended values: false.  Surrogates: false.
 */
bool ucsx_uts35_cldr_is_repertoire(const ucsx_uint* value);

/**
 * @brief Convert UCS-X text to UTF-8 for CLDR processing.
 *
 * UCS-M values are encoded as UTF-8.  Extended values follow @p policy.
 * On UCSX_ERR_BUFFER_TOO_SMALL, @p out_written receives the requirement.
 */
ucsx_status_t ucsx_uts35_cldr_to_utf8(
    const ucsx_uint* values,
    size_t length,
    ucsx_uts35_policy_t policy,
    uint8_t* out,
    size_t cap,
    size_t* out_written
);

/**
 * @brief Convert UCS-X text that must be ASCII (locale tags, key ids, ...).
 *
 * Any value above U+007F (including every extended value) yields
 * UCSX_ERR_OUT_OF_RANGE.  The result is NUL-terminated.
 */
ucsx_status_t ucsx_uts35_cldr_to_ascii(
    const ucsx_uint* values,
    size_t length,
    char* out,
    size_t cap,
    size_t* out_written
);

/**
 * @brief Convert UCS-X text to a NUL-terminated UTF-8 string.
 *
 * Extended values are rejected.  @p out_len receives the byte length without
 * the terminator.
 */
ucsx_status_t ucsx_uts35_cldr_to_utf8_z(
    const ucsx_uint* values,
    size_t length,
    char* out,
    size_t cap,
    size_t* out_len
);

#ifdef __cplusplus
}
#endif

#endif /* UCSX_UTS35_CLDR_CORE_H */
