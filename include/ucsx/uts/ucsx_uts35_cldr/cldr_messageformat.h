#ifndef UCSX_UTS35_CLDR_MESSAGEFORMAT_H
#define UCSX_UTS35_CLDR_MESSAGEFORMAT_H

/**
 * @file cldr_messageformat.h
 * @brief UTS #35 CLDR message format for UCS-X.
 *
 * Message patterns are brace-delimited ASCII syntax with literal text.
 * UCS-X text may contain extended code points as literal text, but never
 * inside a placeholder argument, and extended values cannot be plural
 * operands (they are not digits).
 */

#include "ucsx/ucsx_uint.h"

#ifdef __cplusplus
extern "C" {
#endif

/** Counters produced by scanning a UCS-X message pattern. */
typedef struct ucsx_uts35_message_stats {
    size_t placeholders;    /**< Number of '{' argument openers */
    size_t literal_values;  /**< UCS-M values outside placeholders */
    size_t extended_values; /**< Extended values outside placeholders */
} ucsx_uts35_message_stats_t;

/** True when the value is valid in a message pattern (extended is literal). */
bool ucsx_uts35_cldr_messageformat_is_pattern_value(const ucsx_uint* value);

/** Plural category for a locale and integer operand (delegates to the SDK). */
int ucsx_uts35_cldr_messageformat_plural(const char* locale, uint64_t n);

/** True when @p pattern is a valid CLDR message pattern (SDK). */
bool ucsx_uts35_cldr_messageformat_is_valid_pattern(const char* pattern);

/**
 * @brief Scan a UCS-X message pattern for structure and repertoire.
 *
 * Braces must balance.  Extended code points are allowed as literal text
 * and counted; inside a placeholder they yield
 * UCSX_ERR_INVALID_SEQUENCE.
 */
ucsx_status_t ucsx_uts35_cldr_messageformat_scan(
    const ucsx_uint* values,
    size_t length,
    ucsx_uts35_message_stats_t* out
);

#ifdef __cplusplus
}
#endif

#endif /* UCSX_UTS35_CLDR_MESSAGEFORMAT_H */
