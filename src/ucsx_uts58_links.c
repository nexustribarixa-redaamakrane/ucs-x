#include "ucsx/ucsx_alloc.h"
#include "ucsx/uts/ucsx_uts58_links.h"

#include "ucsx_internal.h"


/* Convert with extended values replaced by SPACE (not a link character). */
static uint32_t* ucsx_uts58_scalars(const ucsx_uint* values, size_t length) {
    if (!values && length > 0) return NULL;
    if (length > SIZE_MAX / sizeof(uint32_t)) return NULL;
    uint32_t* arr = (uint32_t*)ucsx_malloc((length ? length : 1) * sizeof(uint32_t));
    if (!arr) return NULL;
    for (size_t i = 0; i < length; ++i) {
        uint32_t cp = 0;
        arr[i] = ucsx_internal_is_ucsm(&values[i], &cp) ? cp : 0x20u;
    }
    return arr;
}

size_t ucsx_uts58_link_detection_end(
    const ucsx_uint* values,
    size_t length,
    size_t start
) {
    if (!values || start > length) return start;
    uint32_t* scalars = ucsx_uts58_scalars(values, length);
    if (!scalars) return start;
    size_t end = unicodoid_uts58_link_detection_end(scalars, length, start);
    ucsx_free(scalars);
    return end;
}

size_t ucsx_uts58_email_local_part_start(const ucsx_uint* values, size_t at_index) {
    if (!values) return SIZE_MAX;
    uint32_t* scalars = ucsx_uts58_scalars(values, at_index + 1);
    if (!scalars) return SIZE_MAX;
    size_t start = unicodoid_uts58_email_local_part_start(scalars, at_index);
    ucsx_free(scalars);
    return start;
}

size_t ucsx_uts58_minimal_escape_part(
    unicodoid_url_part_t part,
    const ucsx_uint* values,
    size_t length,
    bool is_last,
    uint8_t* out,
    size_t cap
) {
    if ((!values && length > 0) || length > SIZE_MAX / sizeof(uint32_t)) return SIZE_MAX;
    uint32_t* arr = (uint32_t*)ucsx_malloc((length ? length : 1) * sizeof(uint32_t));
    if (!arr) return SIZE_MAX;
    for (size_t i = 0; i < length; ++i) {
        if (!ucsx_internal_is_ucsm(&values[i], &arr[i])) {
            ucsx_free(arr);
            return SIZE_MAX;
        }
    }
    size_t result = unicodoid_uts58_minimal_escape_part(part, arr, length, is_last, out, cap);
    ucsx_free(arr);
    return result;
}
