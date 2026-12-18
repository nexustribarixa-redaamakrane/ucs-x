#ifndef UCSX_UTS55_SOURCE_CODE_H
#define UCSX_UTS55_SOURCE_CODE_H

/**
 * @file ucsx_uts55_source_code.h
 * @brief UTS #55 Unicode Source Code Handling for UCS-X.
 *
 * UCS-M values use the SDK's checks.  Extended code points are never bidi
 * controls or joiners, so they add no flags; they are still ordinary values
 * in the stream.
 */

#include "ucsx/ucsx_uint.h"

#ifdef __cplusplus
extern "C" {
#endif

/** True when the value is a Bidi control (false for extended values). */
bool ucsx_uts55_is_bidi_control(const ucsx_uint* value);

/** True when the value is ZWJ or ZWNJ (false for extended values). */
bool ucsx_uts55_is_joiner(const ucsx_uint* value);

/** Number of UTS #55 flagged characters in a sequence. */
size_t ucsx_uts55_flag_count(const ucsx_uint* values, size_t length);

#ifdef __cplusplus
}
#endif

#endif /* UCSX_UTS55_SOURCE_CODE_H */
