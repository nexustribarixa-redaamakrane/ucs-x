#ifndef UCSX_UTS39_SECURITY_H
#define UCSX_UTS39_SECURITY_H

/**
 * @file ucsx_uts39_security.h
 * @brief UTS #39 Unicode Security Mechanisms for UCS-X.
 *
 * UCS-M values use the SDK's confusables data.  Extended code points have no
 * confusable mappings, are never default-ignorable, and are treated as
 * restricted (private-use/unassigned) for identifier security.
 */

#include "ucsx/ucsx_uint.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief True when the value is restricted by the UTS #39 identifier profile.
 *
 * UCS-X approximation: extended values and default-ignorables are
 * restricted; UCS-M values are allowed when XID_Start or XID_Continue.
 */
bool ucsx_uts39_is_restricted(const ucsx_uint* value);

/**
 * @brief Confusable mapping of one value.
 *
 * Returns the number of mapped values (the value itself when it has no
 * mapping).  Writes up to @p cap values into @p out.
 */
size_t ucsx_uts39_confusable(const ucsx_uint* value, ucsx_uint* out, size_t cap);

/**
 * @brief Skeleton of a value sequence.
 *
 * Extended values map to themselves; UCS-M runs use the SDK skeleton.
 * On UCSX_ERR_BUFFER_TOO_SMALL, @p out_written receives the requirement.
 */
ucsx_status_t ucsx_uts39_skeleton(
    const ucsx_uint* values,
    size_t length,
    ucsx_uint* out,
    size_t cap,
    size_t* out_written
);

/** True when two sequences have equal skeletons. */
bool ucsx_uts39_are_confusable(
    const ucsx_uint* a,
    size_t a_len,
    const ucsx_uint* b,
    size_t b_len
);

#ifdef __cplusplus
}
#endif

#endif /* UCSX_UTS39_SECURITY_H */
