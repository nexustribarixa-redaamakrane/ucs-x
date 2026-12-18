#ifndef UCSX_UTS35_CLDR_GENERAL_H
#define UCSX_UTS35_CLDR_GENERAL_H

/**
 * @file cldr_general.h
 * @brief UTS #35 CLDR general locale data for UCS-X.
 *
 * Locale display data covers Unicode characters.  Extended code points are
 * outside the repertoire: they are accepted as text (they are scalar values)
 * but never match a locale name.
 */

#include "ucsx/ucsx_uint.h"

#ifdef __cplusplus
extern "C" {
#endif

/** True when the value can appear in general CLDR text (false for extended). */
bool ucsx_uts35_cldr_general_is_text_value(const ucsx_uint* value);

/** Number of months for a locale (delegates to the SDK). */
size_t ucsx_uts35_cldr_general_month_count(const char* locale);

/** Number of days in a month (delegates to the SDK). */
size_t ucsx_uts35_cldr_general_day_count(const char* locale, int month, bool leap);

/**
 * @brief Match UCS-X text against a locale's weekday names.
 *
 * Extended code points never match a locale name.
 */
bool ucsx_uts35_cldr_general_is_weekday(
    const char* locale,
    const ucsx_uint* values,
    size_t length
);

#ifdef __cplusplus
}
#endif

#endif /* UCSX_UTS35_CLDR_GENERAL_H */
