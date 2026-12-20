#include "ucsx/ucsx_alloc.h"
#include "ucsx/utr/ucsx_utr59_east_asian_spacing.h"

#include "ucsx_internal.h"
#include "ucsx/uax/ucsx_uax29_segmentation.h"

#include "unicodoid/utr/utr59_east_asian_spacing.h"


uint8_t ucsx_utr59_east_asian_spacing(const ucsx_uint* value) {
    uint32_t cp = 0;
    if (value && ucsx_internal_is_ucsm(value, &cp)) {
        return unicodoid_utr59_east_asian_spacing(cp);
    }
    return (uint8_t)UNICODOID_EAS_O;
}

uint8_t ucsx_utr59_cluster_value(
    const ucsx_uint* values,
    size_t length,
    bool chinese,
    bool vertical
) {
    if (!values || length == 0) return (uint8_t)UNICODOID_EAS_O;

    /* Extended code points are starters: within a cluster they can only be
       the first code point, and they resolve to O. */
    for (size_t i = 0; i < length; ++i) {
        uint32_t cp = 0;
        if (!ucsx_internal_is_ucsm(&values[i], &cp)) {
            return (uint8_t)UNICODOID_EAS_O;
        }
    }

    if (length > SIZE_MAX / sizeof(uint32_t)) return (uint8_t)UNICODOID_EAS_O;
    uint32_t* scalars = (uint32_t*)ucsx_malloc(length * sizeof(uint32_t));
    if (!scalars) return (uint8_t)UNICODOID_EAS_O;
    for (size_t i = 0; i < length; ++i) {
        (void)ucsx_internal_is_ucsm(&values[i], &scalars[i]);
    }
    uint8_t result = unicodoid_utr59_cluster_value(scalars, length, chinese, vertical);
    ucsx_free(scalars);
    return result;
}

size_t ucsx_utr59_spacing_offsets(
    const ucsx_uint* values,
    size_t length,
    bool chinese,
    bool vertical,
    size_t* out,
    size_t cap
) {
    if (!values && length > 0) return 0;
    size_t total = 0;
    size_t start = 0;
    bool have_prev = false;
    uint8_t prev = 0;
    while (start < length) {
        size_t next = ucsx_uax29_next_grapheme(values, length, start);
        if (next <= start) next = start + 1;
        uint8_t current = ucsx_utr59_cluster_value(values + start, next - start,
                                                   chinese, vertical);
        if (have_prev &&
            ((prev == (uint8_t)UNICODOID_EAS_W && current == (uint8_t)UNICODOID_EAS_N) ||
             (prev == (uint8_t)UNICODOID_EAS_N && current == (uint8_t)UNICODOID_EAS_W))) {
            if (out && total < cap) out[total] = start;
            ++total;
        }
        prev = current;
        have_prev = true;
        start = next;
    }
    return total;
}
