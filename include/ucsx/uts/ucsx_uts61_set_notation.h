#ifndef UCSX_UTS61_SET_NOTATION_H
#define UCSX_UTS61_SET_NOTATION_H

/**
 * @file ucsx_uts61_set_notation.h
 * @brief UTS #61 Unicode Set Notation for UCS-X.
 *
 * Supports the draft core forms over arbitrary-precision values:
 *
 *   - property sets:  \p{...} and \P{...}
 *   - range spans:    "U+1000..U+1FFF" (any U+ notation, any size)
 *
 * UCS-M values additionally use the SDK's set parser.  Extended values are
 * evaluated with the UCS-X property model.
 */

#include "ucsx/ucsx_uint.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Membership of @p value in the set expression @p set.
 *
 * @return 1 when in the set, 0 when not, -1 on a parse error or an
 *         expression that cannot be evaluated for the value.
 */
int ucsx_uts61_set_membership(const char* set, const ucsx_uint* value);

/** Parse "X..Y" (each any U+ notation). Returns 1 on success, 0 otherwise. */
int ucsx_uts61_parse_range(const char* text, ucsx_uint* lo, ucsx_uint* hi);

/** True when lo <= value <= hi. */
bool ucsx_uts61_in_range(
    const ucsx_uint* value,
    const ucsx_uint* lo,
    const ucsx_uint* hi
);

#ifdef __cplusplus
}
#endif

#endif /* UCSX_UTS61_SET_NOTATION_H */
