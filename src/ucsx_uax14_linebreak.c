#include "ucsx/ucsx_alloc.h"
#include "ucsx/uax/ucsx_uax14_linebreak.h"

#include "ucsx_internal.h"

#include "unicodoid/uax/uax14_linebreak.h"
#include "unicodoid/unicodoid_ucd.h"


uint8_t ucsx_uax14_line_break(const ucsx_uint* value) {
    uint32_t cp = 0;
    if (value && ucsx_internal_is_ucsm(value, &cp)) {
        return unicodoid_uax14_line_break(cp);
    }
    return (uint8_t)UNICODOID_LB_XX;
}

size_t ucsx_uax14_next_break(const ucsx_uint* values, size_t length, size_t start) {
    if (!values || start >= length) return length;
    uint32_t* scalars = NULL;
    if (ucsx_internal_to_scalars(values, length, &scalars) != UCSX_OK) {
        return start + 1;
    }
    size_t next = unicodoid_uax14_next_break(scalars, length, start);
    ucsx_free(scalars);
    if (next <= start) next = start + 1;
    return next;
}

bool ucsx_uax14_is_break(const ucsx_uint* values, size_t length, size_t index) {
    if (index == 0 || index >= length) return true;
    if (!values) return true;
    uint32_t* scalars = NULL;
    if (ucsx_internal_to_scalars(values, length, &scalars) != UCSX_OK) return true;
    bool is_break = unicodoid_uax14_is_break(scalars, length, index);
    ucsx_free(scalars);
    return is_break;
}
