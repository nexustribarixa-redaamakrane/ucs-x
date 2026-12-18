#ifndef UCSX_UTR59_EAST_ASIAN_SPACING_H
#define UCSX_UTR59_EAST_ASIAN_SPACING_H

/**
 * @file ucsx_utr59_east_asian_spacing.h
 * @brief UTR #59 East Asian Spacing for UCS-X.
 *
 * UCS-M values use the SDK's East_Asian_Spacing data and spacing algorithm.
 * Extended code points have no property assignment: they take the value O
 * (Other), which never triggers auto-spacing.
 */

#include "ucsx/ucsx_uint.h"

#ifdef __cplusplus
extern "C" {
#endif

/** Raw East_Asian_Spacing value (unicodoid_eas_value_t); O for extended. */
uint8_t ucsx_utr59_east_asian_spacing(const ucsx_uint* value);

/**
 * @brief Resolved value of one extended grapheme cluster.
 *
 * A cluster whose first code point is extended resolves to O.  Otherwise the
 * UCS-M cluster is delegated to the SDK.
 */
uint8_t ucsx_utr59_cluster_value(
    const ucsx_uint* values,
    size_t length,
    bool chinese,
    bool vertical
);

/**
 * @brief Offsets where auto-spacing is inserted between W and N clusters.
 *
 * @param out Destination offsets, or NULL to count only.
 * @return Total number of insertion points.
 */
size_t ucsx_utr59_spacing_offsets(
    const ucsx_uint* values,
    size_t length,
    bool chinese,
    bool vertical,
    size_t* out,
    size_t cap
);

#ifdef __cplusplus
}
#endif

#endif /* UCSX_UTR59_EAST_ASIAN_SPACING_H */
