#include "ucsx/uts/ucsx_uts35_cldr.h"

#include "ucsx_internal.h"

bool ucsx_uts35_is_repertoire(const ucsx_uint* value) {
    if (!value) return false;
    uint32_t cp = 0;
    if (!ucsx_internal_is_ucsm(value, &cp)) return false;
    return !ucsx_is_surrogate_u64(cp);
}
