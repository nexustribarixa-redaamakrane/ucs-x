#ifndef UCSX_UTS35_CLDR_NUMBERS_H
#define UCSX_UTS35_CLDR_NUMBERS_H

/**
 * @file ucsx_uts35_cldr_numbers.h
 * @brief UTS #35 CLDR numbers for UCS-X.
 *
 * Number syntax is ASCII.  UCS-X adds value-level digit classification and
 * parsing: non-ASCII characters (and every extended code point) are text, not
 * number syntax, and are rejected rather than silently dropped.
 */

#include "ucsx/ucsx_uint.h"

#ifdef __cplusplus
extern "C" {
#endif

/** True for a decimal digit of any script (General_Category Nd); false for extended. */
bool ucsx_uts35_cldr_numbers_is_digit(const ucsx_uint* value);

/** True when @p text is an ASCII decimal number (delegates to the SDK). */
bool ucsx_uts35_cldr_numbers_is_decimal_text(const char* text);

/**
 * @brief Parse a UCS-X value sequence as an ASCII decimal integer.
 *
 * Accepts one or more values U+0030..U+0039.  Returns UCSX_ERR_OUT_OF_RANGE
 * for any other value (including extended code points) and
 * UCSX_ERR_OVERFLOW when the result exceeds 64 bits.
 */
ucsx_status_t ucsx_uts35_cldr_numbers_parse(
    const ucsx_uint* values,
    size_t length,
    uint64_t* out_value
);

#ifdef __cplusplus
}
#endif

#endif /* UCSX_UTS35_CLDR_NUMBERS_H */
