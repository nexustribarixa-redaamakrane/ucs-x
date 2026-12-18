#ifndef UCSX_UTS35_CLDR_COLLATION_H
#define UCSX_UTS35_CLDR_COLLATION_H

/**
 * @file ucsx_uts35_cldr_collation.h
 * @brief UTS #35 CLDR collation for UCS-X.
 *
 * Locale collation settings come from the SDK.  Ordering UCS-X text uses the
 * UCS-X collation (UTS #10 mirror): extended code points receive implicit
 * weights after all base characters.
 */

#include "ucsx/ucsx_uint.h"

#ifdef __cplusplus
extern "C" {
#endif

/** True when a locale's collation needs the shifted option (SDK). */
bool ucsx_uts35_cldr_collation_needs_shifted(const char* locale);

/** True when the value can be collated (any UCS-M scalar; false extended). */
bool ucsx_uts35_cldr_collation_is_text_value(const ucsx_uint* value);

/**
 * @brief Compare two UCS-X sequences with UCS-X collation.
 *
 * @param out_cmp Receives <0, 0 or >0.
 */
ucsx_status_t ucsx_uts35_cldr_collation_compare(
    const ucsx_uint* a,
    size_t a_len,
    const ucsx_uint* b,
    size_t b_len,
    int* out_cmp
);

#ifdef __cplusplus
}
#endif

#endif /* UCSX_UTS35_CLDR_COLLATION_H */
