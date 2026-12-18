#ifndef UCSX_UTS10_COLLATION_H
#define UCSX_UTS10_COLLATION_H

/**
 * @file ucsx_uts10_collation.h
 * @brief UTS #10-inspired collation for UCS-X.
 *
 * UCS-M characters are compared with the Unicodoid SDK's collation.  Extended
 * code points are unassigned/private-use characters and therefore receive
 * implicit weights ordering after every base character at the same position,
 * in code-point order (the UTS #10 implicit-weight principle).  This is a
 * deterministic UCS-X total order, not a conformant UCA implementation.
 *
 * The sort key is a byte serialization whose byte order equals the order
 * defined by ucsx_uts10_compare().
 */

#include "ucsx/ucsx_uint.h"

#include "unicodoid/unicodoid_collation.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Compare two UCS-X value sequences.
 *
 * @param out_cmp Receives <0, 0 or >0.
 */
ucsx_status_t ucsx_uts10_compare(
    const ucsx_uint* a,
    size_t a_len,
    const ucsx_uint* b,
    size_t b_len,
    const unicodoid_collation_options_t* opts,
    int* out_cmp
);

/**
 * @brief Generate a binary sort key.
 *
 * With @p out == NULL (or @p length == 0) this is a size probe: it returns
 * UCSX_OK and stores the required size in @p out_written.  With a non-NULL
 * destination that is too small it returns UCSX_ERR_BUFFER_TOO_SMALL and also
 * stores the required size.
 */
ucsx_status_t ucsx_uts10_sort_key(
    const ucsx_uint* values,
    size_t length,
    const unicodoid_collation_options_t* opts,
    uint8_t* out,
    size_t cap,
    size_t* out_written
);

#ifdef __cplusplus
}
#endif

#endif /* UCSX_UTS10_COLLATION_H */
