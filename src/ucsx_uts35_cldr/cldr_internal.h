#ifndef UCSX_CLDR_INTERNAL_H
#define UCSX_CLDR_INTERNAL_H

/* Helpers shared by the UCS-X CLDR parts. */

#include "ucsx/ucsx_types.h"
#include "ucsx/ucsx_uint.h"

/* Convert UCS-X text to a NUL-terminated UTF-8 string for SDK locale-data
   calls.  Extended values are rejected.  On success *out is malloc'd. */
ucsx_status_t ucsx_uts35_cldr_to_utf8_alloc(
    const ucsx_uint* values,
    size_t length,
    char** out
);

#endif /* UCSX_CLDR_INTERNAL_H */
