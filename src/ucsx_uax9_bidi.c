#include "ucsx/ucsx_alloc.h"
#include "ucsx/uax/ucsx_uax9_bidi.h"

#include "ucsx_internal.h"

#include "unicodoid/uax/uax9_bidi.h"
#include "unicodoid/unicodoid_ucd.h"


uint8_t ucsx_uax9_bidi_class(const ucsx_uint* value) {
    uint32_t cp = 0;
    if (value && ucsx_internal_is_ucsm(value, &cp)) {
        return unicodoid_uax9_bidi_class(cp);
    }
    return (uint8_t)UNICODOID_BIDI_L;
}

uint8_t ucsx_uax9_paragraph_level(const ucsx_uint* values, size_t length, int base_dir) {
    if (!values && length > 0) return 0;
    uint32_t* scalars = NULL;
    if (ucsx_internal_to_scalars(values, length, &scalars) != UCSX_OK) return 0;
    uint8_t level = unicodoid_uax9_paragraph_level(scalars, length, base_dir);
    ucsx_free(scalars);
    return level;
}

size_t ucsx_uax9_resolve_levels(
    const ucsx_uint* values,
    size_t length,
    int base_dir,
    uint8_t* out,
    size_t cap
) {
    if (!values && length > 0) return 0;
    uint32_t* scalars = NULL;
    if (ucsx_internal_to_scalars(values, length, &scalars) != UCSX_OK) return 0;
    size_t result = unicodoid_uax9_resolve_levels(scalars, length, base_dir, out, cap);
    ucsx_free(scalars);
    return result;
}

bool ucsx_uax9_is_mirrored(const ucsx_uint* value) {
    uint32_t cp = 0;
    if (value && ucsx_internal_is_ucsm(value, &cp)) {
        return unicodoid_uax9_is_mirrored(cp);
    }
    return false;
}

ucsx_status_t ucsx_uax9_mirrored_glyph(const ucsx_uint* value, ucsx_uint* out) {
    if (!value || !out) return UCSX_ERR_INVALID_ARGUMENT;
    uint32_t cp = 0;
    if (ucsx_internal_is_ucsm(value, &cp)) {
        return ucsx_uint_set_u64(out, unicodoid_uax9_mirrored_glyph(cp));
    }
    return ucsx_uint_copy(out, value);
}

ucsx_status_t ucsx_uax9_visual_order(
    const ucsx_uint* values,
    size_t length,
    int base_dir,
    ucsx_uint* out,
    size_t cap,
    size_t* out_written
) {
    if (!values && length > 0) return UCSX_ERR_INVALID_ARGUMENT;
    if (!out_written) return UCSX_ERR_INVALID_ARGUMENT;
    *out_written = 0;
    if (length == 0) return UCSX_OK;
    if (!out || cap < length) {
        *out_written = length;
        return UCSX_ERR_BUFFER_TOO_SMALL;
    }
    if (length > SIZE_MAX / sizeof(size_t)) return UCSX_ERR_OVERFLOW;

    uint8_t* levels = (uint8_t*)ucsx_malloc(length);
    size_t* order = (size_t*)ucsx_malloc(length * sizeof(size_t));
    if (!levels || !order) {
        ucsx_free(levels);
        ucsx_free(order);
        return UCSX_ERR_ALLOCATION_FAILED;
    }

    size_t resolved = ucsx_uax9_resolve_levels(values, length, base_dir, levels, length);
    if (resolved != length) {
        ucsx_free(levels);
        ucsx_free(order);
        return UCSX_ERR_INVALID_ARGUMENT;
    }

    for (size_t i = 0; i < length; ++i) order[i] = i;

    /* L2: from the highest level down to the lowest odd level, reverse every
       contiguous run whose level is at least the current level. */
    uint8_t max_level = 0;
    int min_odd = 126;
    for (size_t i = 0; i < length; ++i) {
        if (levels[i] > max_level) max_level = levels[i];
        if ((levels[i] & 1u) && levels[i] < min_odd) min_odd = levels[i];
    }
    for (int level = (int)max_level; level >= min_odd; --level) {
        size_t i = 0;
        while (i < length) {
            if (levels[order[i]] >= (uint8_t)level) {
                size_t start = i;
                while (i < length && levels[order[i]] >= (uint8_t)level) ++i;
                for (size_t a = start, b = i - 1; a < b; ++a, --b) {
                    size_t tmp = order[a];
                    order[a] = order[b];
                    order[b] = tmp;
                }
            } else {
                ++i;
            }
        }
    }

    /* L3/L4: mirror characters at odd levels. */
    for (size_t k = 0; k < length; ++k) {
        size_t idx = order[k];
        ucsx_status_t st;
        if (levels[idx] & 1u) {
            st = ucsx_uax9_mirrored_glyph(&values[idx], &out[k]);
        } else {
            st = ucsx_uint_copy(&out[k], &values[idx]);
        }
        if (st != UCSX_OK) {
            ucsx_free(levels);
            ucsx_free(order);
            return st;
        }
    }
    *out_written = length;
    ucsx_free(levels);
    ucsx_free(order);
    return UCSX_OK;
}
