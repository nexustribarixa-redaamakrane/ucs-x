#ifndef UCSX_UTS35_CLDR_KEYBOARDS_H
#define UCSX_UTS35_CLDR_KEYBOARDS_H

/**
 * @file cldr_keyboards.h
 * @brief UTS #35 CLDR keyboards for UCS-X.
 *
 * Keyboard identifiers are ASCII.  UCS-X validates and builds them from
 * UCS-X values; extended code points are never part of a key identifier.
 */

#include "ucsx/ucsx_uint.h"

#ifdef __cplusplus
extern "C" {
#endif

/** True when the value is valid keyboard-identifier text (ASCII only). */
bool ucsx_uts35_cldr_keyboards_is_key_value(const ucsx_uint* value);

/** True when @p id is a valid keyboard identifier (delegates to the SDK). */
bool ucsx_uts35_cldr_keyboards_is_valid_id(const char* id);

/**
 * @brief Build a keyboard identifier from UCS-X values.
 *
 * @return UCSX_OK, UCSX_ERR_OUT_OF_RANGE for non-ASCII/extended values,
 *         UCSX_ERR_NOT_FOUND for an invalid identifier, or
 *         UCSX_ERR_BUFFER_TOO_SMALL.
 */
ucsx_status_t ucsx_uts35_cldr_keyboards_key_id(
    const ucsx_uint* values,
    size_t length,
    char* out,
    size_t cap
);

#ifdef __cplusplus
}
#endif

#endif /* UCSX_UTS35_CLDR_KEYBOARDS_H */
