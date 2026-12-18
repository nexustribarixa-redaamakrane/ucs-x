#ifndef UCSX_UTS35_CLDR_DATES_H
#define UCSX_UTS35_CLDR_DATES_H

/**
 * @file ucsx_uts35_cldr_dates.h
 * @brief UTS #35 CLDR dates for UCS-X.
 *
 * Date pattern syntax is ASCII.  The UCS-X analyzer counts pattern fields over
 * UCS-X values: extended code points are not pattern characters and make the
 * pattern invalid.
 */

#include "ucsx/ucsx_uint.h"

#ifdef __cplusplus
extern "C" {
#endif

/** Field counters for a CLDR date pattern. */
typedef struct ucsx_uts35_date_fields {
    size_t era;
    size_t year;
    size_t quarter;
    size_t month;
    size_t week;
    size_t day;
    size_t weekday;
    size_t day_of_year;
    size_t hour12;
    size_t hour24;
    size_t minute;
    size_t second;
    size_t fraction;
    size_t ampm;
    size_t timezone;
    size_t other;
} ucsx_uts35_date_fields_t;

/** First day of the week for a locale (delegates to the SDK). */
int ucsx_uts35_cldr_dates_first_weekday(const char* locale);

/** True when the value is date-pattern syntax (ASCII letter or quote). */
bool ucsx_uts35_cldr_dates_is_pattern_value(const ucsx_uint* value);

/**
 * @brief Count fields in a UCS-X date pattern.
 *
 * Each maximal run of one pattern letter counts once.  Text in single quotes
 * is literal.  Non-ASCII values (including extended ones) yield
 * UCSX_ERR_OUT_OF_RANGE.
 */
ucsx_status_t ucsx_uts35_cldr_dates_count_fields(
    const ucsx_uint* pattern,
    size_t length,
    ucsx_uts35_date_fields_t* out
);

#ifdef __cplusplus
}
#endif

#endif /* UCSX_UTS35_CLDR_DATES_H */
