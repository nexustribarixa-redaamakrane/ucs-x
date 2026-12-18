#ifndef UCSX_UAX14_LINEBREAK_H
#define UCSX_UAX14_LINEBREAK_H

/**
 * @file ucsx_uax14_linebreak.h
 * @brief UAX #14 Unicode Line Breaking Algorithm for UCS-X.
 *
 * UCS-M values use the SDK's Unicode 18.0.0 line-breaking data and rules.
 * Extended code points have Line_Break=XX (unknown) and are resolved to AL
 * by LB1, i.e. they behave like an ordinary alphabetic character.  The SDK
 * runs on a scalar array where each extended value is substituted by U+0041.
 */

#include "ucsx/ucsx_uint.h"

#ifdef __cplusplus
extern "C" {
#endif

/** Line_Break property of a value (unicodoid_lb_t); XX for extended values. */
uint8_t ucsx_uax14_line_break(const ucsx_uint* value);

/** End of the line segment starting at @p start. */
size_t ucsx_uax14_next_break(const ucsx_uint* values, size_t length, size_t start);

/** True when a line break opportunity occurs immediately before @p index. */
bool ucsx_uax14_is_break(const ucsx_uint* values, size_t length, size_t index);

#ifdef __cplusplus
}
#endif

#endif /* UCSX_UAX14_LINEBREAK_H */
