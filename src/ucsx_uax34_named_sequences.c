#include "ucsx/ucsx_alloc.h"
#include "ucsx/uax/ucsx_uax34_named_sequences.h"

#include "ucsx_internal.h"

#include "unicodoid/uax/uax34_named_sequences.h"

#include <string.h>

#define UCSX_UAX34_MAX_SEQUENCE 64

size_t ucsx_uax34_count(void) {
    return unicodoid_uax34_count();
}

const char* ucsx_uax34_name_at(size_t index) {
    return unicodoid_uax34_name(index);
}

/* Build a uint32_t array; false when any value is extended or allocation fails. */
static bool ucsx_uax34_scalars(const ucsx_uint* values, size_t length, uint32_t** out) {
    *out = NULL;
    if (!values && length > 0) return false;
    if (length > SIZE_MAX / sizeof(uint32_t)) return false;
    uint32_t* arr = (uint32_t*)ucsx_malloc((length ? length : 1) * sizeof(uint32_t));
    if (!arr) return false;
    for (size_t i = 0; i < length; ++i) {
        if (!ucsx_internal_is_ucsm(&values[i], &arr[i])) {
            ucsx_free(arr);
            return false;
        }
    }
    *out = arr;
    return true;
}

ucsx_status_t ucsx_uax34_sequence_for_name(
    const char* name,
    ucsx_uint* out,
    size_t cap,
    size_t* out_length
) {
    if (!name || !out_length) return UCSX_ERR_INVALID_ARGUMENT;
    *out_length = 0;

    uint32_t seq[UCSX_UAX34_MAX_SEQUENCE];
    size_t length = 0;
    if (!unicodoid_uax34_find(name, seq, UCSX_UAX34_MAX_SEQUENCE, &length)) {
        return UCSX_ERR_NOT_FOUND;
    }
    *out_length = length;
    if (!out || cap < length) return UCSX_ERR_BUFFER_TOO_SMALL;
    for (size_t i = 0; i < length; ++i) {
        ucsx_status_t st = ucsx_uint_set_u64(&out[i], seq[i]);
        if (st != UCSX_OK) return st;
    }
    return UCSX_OK;
}

ucsx_status_t ucsx_uax34_name_for_sequence(
    const ucsx_uint* values,
    size_t length,
    const char** out_name
) {
    if ((!values && length > 0) || !out_name) return UCSX_ERR_INVALID_ARGUMENT;
    *out_name = NULL;
    if (!ucsx_uax34_is_registered(values, length)) return UCSX_ERR_NOT_FOUND;

    uint32_t seq[UCSX_UAX34_MAX_SEQUENCE];
    size_t count = unicodoid_uax34_count();
    for (size_t i = 0; i < count; ++i) {
        const char* name = unicodoid_uax34_name(i);
        if (!name) continue;
        size_t len = unicodoid_uax34_sequence(i, seq, UCSX_UAX34_MAX_SEQUENCE);
        if (len != length) continue;
        bool equal = true;
        for (size_t j = 0; j < len; ++j) {
            if (!ucsx_uint_equals_u64(&values[j], seq[j])) {
                equal = false;
                break;
            }
        }
        if (equal) {
            *out_name = name;
            return UCSX_OK;
        }
    }
    return UCSX_ERR_NOT_FOUND;
}

bool ucsx_uax34_is_registered(const ucsx_uint* values, size_t length) {
    uint32_t* scalars = NULL;
    if (!ucsx_uax34_scalars(values, length, &scalars)) return false;
    bool registered = unicodoid_uax34_is_registered(scalars, length);
    ucsx_free(scalars);
    return registered;
}
