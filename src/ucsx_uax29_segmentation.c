#include "ucsx/ucsx_alloc.h"
#include "ucsx/uax/ucsx_uax29_segmentation.h"

#include "ucsx_internal.h"

#include "unicodoid/uax/uax29_segmentation.h"


size_t ucsx_uax29_next_grapheme(
    const ucsx_uint* values,
    size_t length,
    size_t start
) {
    if (!values || start >= length) return length;
    uint32_t* scalars = NULL;
    if (ucsx_internal_to_scalars(values, length, &scalars) != UCSX_OK) {
        return start + 1; /* progress without lying about a huge cluster */
    }
    size_t next = unicodoid_uax29_next_grapheme(scalars, length, start);
    ucsx_free(scalars);
    if (next <= start) next = start + 1;
    return next;
}

bool ucsx_uax29_is_grapheme_boundary(
    const ucsx_uint* values,
    size_t length,
    size_t index
) {
    if (index == 0 || index >= length) return true;
    if (!values) return true;
    uint32_t* scalars = NULL;
    if (ucsx_internal_to_scalars(values, length, &scalars) != UCSX_OK) {
        return true;
    }
    bool boundary = unicodoid_uax29_is_grapheme_boundary(scalars, length, index);
    ucsx_free(scalars);
    return boundary;
}
