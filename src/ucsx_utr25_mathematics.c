#include "ucsx/utr/ucsx_utr25_mathematics.h"

#include "ucsx_internal.h"

#include "unicodoid/utr/utr25_mathematics.h"

bool ucsx_utr25_is_math(const ucsx_uint* value) {
    uint32_t cp = 0;
    return value && ucsx_internal_is_ucsm(value, &cp) && unicodoid_utr25_is_math(cp);
}

bool ucsx_utr25_is_math_alphanumeric(const ucsx_uint* value) {
    uint32_t cp = 0;
    return value && ucsx_internal_is_ucsm(value, &cp) &&
           unicodoid_utr25_is_math_alphanumeric(cp);
}

bool ucsx_utr25_is_operator(const ucsx_uint* value) {
    uint32_t cp = 0;
    return value && ucsx_internal_is_ucsm(value, &cp) && unicodoid_utr25_is_operator(cp);
}
