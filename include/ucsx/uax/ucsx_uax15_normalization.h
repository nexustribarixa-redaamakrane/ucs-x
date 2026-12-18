#ifndef UCSX_UAX15_NORMALIZATION_H
#define UCSX_UAX15_NORMALIZATION_H

/**
 * @file ucsx_uax15_normalization.h
 * @brief UAX #15 Normalization Forms for UCS-X.
 *
 * Extended code points have no decomposition and combining class 0, so they
 * are normalization-inert starters.  A UCS-X string is therefore normalized
 * by normalizing its maximal UCS-M runs with the Unicodoid SDK and copying
 * extended codes unchanged.  UCS-M content keeps full Unicode 18.0.0
 * behaviour.
 */

#include "ucsx/ucsx_codec.h"

#include "unicodoid/unicodoid_normalization.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Normalize a UCS-X byte buffer.
 *
 * @param sys      UCS-X (or UCS-M) encoding system.
 * @param out      Destination buffer, or NULL to query the required size.
 * @param out_written On UCSX_ERR_BUFFER_TOO_SMALL, receives the requirement.
 */
ucsx_status_t ucsx_uax15_normalize(
    const unicodoid_system_t* sys,
    const void* in,
    size_t in_len,
    unicodoid_norm_form_t form,
    void* out,
    size_t out_cap,
    size_t* out_written
);

/** Check whether a buffer is already in the requested normalization form. */
bool ucsx_uax15_is_normalized(
    const unicodoid_system_t* sys,
    const void* in,
    size_t in_len,
    unicodoid_norm_form_t form
);

#ifdef __cplusplus
}
#endif

#endif /* UCSX_UAX15_NORMALIZATION_H */
