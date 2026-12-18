#ifndef UCSX_UTS35_CLDR_H
#define UCSX_UTS35_CLDR_H

/**
 * @file ucsx_uts35_cldr.h
 * @brief UTS #35 CLDR for UCS-X.
 *
 * CLDR is locale data for Unicode characters.  UCS-X adds the repertoire
 * question: extended code points (beyond U+10FFFF) have no CLDR data, so
 * locale-sensitive operations treat them as unassigned/private-use.  All
 * other CLDR functionality is locale data that is independent of the
 * character space and is used through the Unicodoid SDK.
 */

#include "ucsx/ucsx_uint.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief True when the value belongs to the CLDR repertoire.
 *
 * UCS-M scalar values: true.  Extended values: false (no locale data exists).
 * Surrogate code points are never in the repertoire.
 */
bool ucsx_uts35_is_repertoire(const ucsx_uint* value);

#ifdef __cplusplus
}
#endif

#endif /* UCSX_UTS35_CLDR_H */
