#include "ucsx/uax/ucsx_uax50_vtl.h"

#include "ucsx_internal.h"

#include "unicodoid/uax/uax50_vtl.h"
#include "unicodoid/unicodoid_ucd.h"

uint8_t ucsx_uax50_vertical_orientation(const ucsx_uint* value) {
    uint32_t cp = 0;
    if (value && ucsx_internal_is_ucsm(value, &cp)) {
        return unicodoid_uax50_vertical_orientation(cp);
    }
    return (uint8_t)UNICODOID_VO_R;
}

uint8_t ucsx_uax50_resolved_orientation(const ucsx_uint* value) {
    uint32_t cp = 0;
    if (value && ucsx_internal_is_ucsm(value, &cp)) {
        return unicodoid_uax50_resolved_orientation(cp);
    }
    return (uint8_t)UNICODOID_VTL_ROTATED;
}

bool ucsx_uax50_is_upright(const ucsx_uint* value) {
    uint32_t cp = 0;
    if (value && ucsx_internal_is_ucsm(value, &cp)) {
        return unicodoid_uax50_is_upright(cp);
    }
    return false;
}
