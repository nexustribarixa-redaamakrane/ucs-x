#ifndef UCSX_UTR25_MATHEMATICS_H
#define UCSX_UTR25_MATHEMATICS_H

/**
 * @file ucsx_utr25_mathematics.h
 * @brief UTR #25 Unicode Support for Mathematics for UCS-X.
 *
 * UCS-M values use the SDK's Math property.  Extended code points have no
 * Unicode properties and therefore Math=No, are not mathematical
 * alphanumeric symbols, and are not operators.
 */

#include "ucsx/ucsx_uint.h"

#ifdef __cplusplus
extern "C" {
#endif

/** True when the value has Math=Yes (false for extended values). */
bool ucsx_utr25_is_math(const ucsx_uint* value);

/** True for Mathematical Alphanumeric Symbols (false for extended values). */
bool ucsx_utr25_is_math_alphanumeric(const ucsx_uint* value);

/** True for a mathematical operator (false for extended values). */
bool ucsx_utr25_is_operator(const ucsx_uint* value);

#ifdef __cplusplus
}
#endif

#endif /* UCSX_UTR25_MATHEMATICS_H */
