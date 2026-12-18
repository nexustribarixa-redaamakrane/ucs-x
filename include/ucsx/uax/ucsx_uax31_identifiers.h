#ifndef UCSX_UAX31_IDENTIFIERS_H
#define UCSX_UAX31_IDENTIFIERS_H

/**
 * @file ucsx_uax31_identifiers.h
 * @brief UAX #31 Unicode Identifiers and Syntax for UCS-X.
 *
 * UCS-M values use the SDK's XID/ID tables.  Extended code points are
 * private-use or reserved and are not identifier characters (no XID_Start,
 * XID_Continue, ID_Start or ID_Continue).
 */

#include "ucsx/ucsx_uint.h"

#ifdef __cplusplus
extern "C" {
#endif

bool ucsx_uax31_is_xid_start(const ucsx_uint* value);
bool ucsx_uax31_is_xid_continue(const ucsx_uint* value);
bool ucsx_uax31_is_id_start(const ucsx_uint* value);
bool ucsx_uax31_is_id_continue(const ucsx_uint* value);

/**
 * @brief Validate an identifier.
 *
 * Non-empty, starts with XID_Start, continues with XID_Continue, U+200C or
 * U+200D.  Any extended code point makes the identifier invalid.
 */
bool ucsx_uax31_is_valid(const ucsx_uint* values, size_t length);

/** True when the sequence is NFKC-stable (extended values are inert starters). */
bool ucsx_uax31_is_nfkc_stable(const ucsx_uint* values, size_t length);

#ifdef __cplusplus
}
#endif

#endif /* UCSX_UAX31_IDENTIFIERS_H */
