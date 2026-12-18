#ifndef UCSX_UAX29_SEGMENTATION_H
#define UCSX_UAX29_SEGMENTATION_H

/**
 * @file ucsx_uax29_segmentation.h
 * @brief UAX #29 extended grapheme clusters for UCS-X.
 *
 * UCS-M values use the SDK's Unicode 18.0.0 grapheme cluster rules.  Extended
 * code points have Grapheme_Cluster_Break=Other and are not
 * Extended_Pictographic, so they behave exactly like a plain starter: the SDK
 * runs on a scalar array where each extended value is substituted by U+0041.
 */

#include "ucsx/ucsx_uint.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief End of the extended grapheme cluster starting at @p start.
 *
 * Returns @p length when @p start is at or beyond the end.  On allocation
 * failure, returns @p start + 1 (guaranteeing progress).
 */
size_t ucsx_uax29_next_grapheme(
    const ucsx_uint* values,
    size_t length,
    size_t start
);

/**
 * @brief True when a grapheme boundary occurs immediately before @p index.
 *
 * Index 0 and index @p length are always boundaries.
 */
bool ucsx_uax29_is_grapheme_boundary(
    const ucsx_uint* values,
    size_t length,
    size_t index
);

#ifdef __cplusplus
}
#endif

#endif /* UCSX_UAX29_SEGMENTATION_H */
