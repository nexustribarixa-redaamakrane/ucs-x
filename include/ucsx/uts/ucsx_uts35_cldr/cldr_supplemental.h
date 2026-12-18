#ifndef UCSX_UTS35_CLDR_SUPPLEMENTAL_H
#define UCSX_UTS35_CLDR_SUPPLEMENTAL_H

/**
 * @file cldr_supplemental.h
 * @brief UTS #35 CLDR supplemental data for UCS-X.
 *
 * Time-zone identifiers are ASCII; day-period names are Unicode text.
 * Extended code points are outside both: they are rejected in identifiers
 * and never match a day-period name.
 */

#include "ucsx/ucsx_uint.h"

#ifdef __cplusplus
extern "C" {
#endif

/** True when the value can appear in supplemental text (false for extended). */
bool ucsx_uts35_cldr_supplemental_is_text_value(const ucsx_uint* value);

/** Day-period name for an hour (delegates to the SDK). */
const char* ucsx_uts35_cldr_supplemental_day_period(int hour);

/** Number of day periods (delegates to the SDK). */
size_t ucsx_uts35_cldr_supplemental_day_period_count(void);

/** True when @p zone is a valid time-zone identifier (delegates to the SDK). */
bool ucsx_uts35_cldr_supplemental_is_zone_id(const char* zone);

/**
 * @brief Build a time-zone identifier from UCS-X values.
 *
 * @return UCSX_OK, UCSX_ERR_OUT_OF_RANGE for non-ASCII/extended values,
 *         UCSX_ERR_NOT_FOUND for an invalid identifier, or
 *         UCSX_ERR_BUFFER_TOO_SMALL.
 */
ucsx_status_t ucsx_uts35_cldr_supplemental_zone_id(
    const ucsx_uint* values,
    size_t length,
    char* out,
    size_t cap
);

#ifdef __cplusplus
}
#endif

#endif /* UCSX_UTS35_CLDR_SUPPLEMENTAL_H */
