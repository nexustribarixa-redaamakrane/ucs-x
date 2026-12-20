#include "ucsx/ucsx_alloc.h"
#include "ucsx/uts/ucsx_uts55_source_code.h"

#include "ucsx_internal.h"

#include "unicodoid/uts/uts55_source_code.h"


bool ucsx_uts55_is_bidi_control(const ucsx_uint* value) {
    uint32_t cp = 0;
    if (!value || !ucsx_internal_is_ucsm(value, &cp)) return false;
    return unicodoid_uts55_is_bidi_control(cp);
}

bool ucsx_uts55_is_joiner(const ucsx_uint* value) {
    uint32_t cp = 0;
    if (!value || !ucsx_internal_is_ucsm(value, &cp)) return false;
    return unicodoid_uts55_is_joiner(cp);
}

size_t ucsx_uts55_flag_count(const ucsx_uint* values, size_t length) {
    if (!values && length > 0) return 0;
    uint32_t* scalars = NULL;
    if (ucsx_internal_to_scalars(values, length, &scalars) != UCSX_OK) return 0;
    size_t count = unicodoid_uts55_flag_count(scalars, length);
    ucsx_free(scalars);
    return count;
}
