#include "ucsx/ucsx_alloc.h"
#include "ucsx/uts/ucsx_uts35_cldr/cldr_core.h"

#include "cldr_internal.h"
#include "ucsx_internal.h"
#include "ucsx/ucsx_codec.h"

#include "unicodoid/uts/uts35_cldr/cldr_core.h"

#include <string.h>

const char* ucsx_uts35_cldr_version(void) {
    return unicodoid_cldr_version();
}

bool ucsx_uts35_cldr_is_valid_locale(const char* tag) {
    return tag != NULL && unicodoid_cldr_is_valid_locale(tag);
}

bool ucsx_uts35_cldr_is_repertoire(const ucsx_uint* value) {
    if (!value) return false;
    uint32_t cp = 0;
    if (!ucsx_internal_is_ucsm(value, &cp)) return false;
    return !ucsx_is_surrogate_u64(cp);
}

ucsx_status_t ucsx_uts35_cldr_to_utf8(
    const ucsx_uint* values,
    size_t length,
    ucsx_uts35_policy_t policy,
    uint8_t* out,
    size_t cap,
    size_t* out_written
) {
    if ((!values && length > 0) || !out_written) return UCSX_ERR_INVALID_ARGUMENT;
    if (policy != UCSX_UTS35_REJECT && policy != UCSX_UTS35_REPLACE &&
        policy != UCSX_UTS35_DROP) {
        return UCSX_ERR_INVALID_ARGUMENT;
    }
    *out_written = 0;

    ucsx_codec_options_t opts = ucsx_codec_options_make(UCSX_SPACE_M, UCSX_FORM_8);
    static const uint8_t replacement[3] = { 0xEF, 0xBF, 0xBD }; /* U+FFFD */
    size_t total = 0;

    for (size_t i = 0; i < length; ++i) {
        uint32_t cp = 0;
        if (ucsx_internal_is_ucsm(&values[i], &cp)) {
            if (ucsx_is_surrogate_u64(cp)) return UCSX_ERR_SURROGATE;
            uint8_t tmp[4];
            size_t written = 0;
            ucsx_status_t st = ucsx_encode_u64(&opts, cp, tmp, sizeof tmp, &written);
            if (st != UCSX_OK) return st;
            if (out) {
                if (cap - total < written) {
                    *out_written = total + written;
                    return UCSX_ERR_BUFFER_TOO_SMALL;
                }
                memcpy(out + total, tmp, written);
            }
            total += written;
            continue;
        }
        switch (policy) {
            case UCSX_UTS35_REJECT:
                return UCSX_ERR_OUT_OF_RANGE;
            case UCSX_UTS35_REPLACE:
                if (out) {
                    if (cap - total < sizeof replacement) {
                        *out_written = total + sizeof replacement;
                        return UCSX_ERR_BUFFER_TOO_SMALL;
                    }
                    memcpy(out + total, replacement, sizeof replacement);
                }
                total += sizeof replacement;
                break;
            case UCSX_UTS35_DROP:
                break;
            default:
                return UCSX_ERR_INVALID_ARGUMENT;
        }
    }
    *out_written = total;
    return UCSX_OK;
}

ucsx_status_t ucsx_uts35_cldr_to_ascii(
    const ucsx_uint* values,
    size_t length,
    char* out,
    size_t cap,
    size_t* out_written
) {
    if ((!values && length > 0) || !out_written) return UCSX_ERR_INVALID_ARGUMENT;
    if (length == SIZE_MAX) return UCSX_ERR_OVERFLOW;
    size_t required = length + 1; /* including NUL */
    *out_written = required;

    for (size_t i = 0; i < length; ++i) {
        uint64_t v = 0;
        if (ucsx_uint_to_u64(&values[i], &v) != UCSX_OK || v > 0x7Fu) {
            return UCSX_ERR_OUT_OF_RANGE;
        }
    }
    if (!out) return UCSX_OK;
    if (cap < required) return UCSX_ERR_BUFFER_TOO_SMALL;
    for (size_t i = 0; i < length; ++i) {
        uint64_t v = 0;
        (void)ucsx_uint_to_u64(&values[i], &v);
        out[i] = (char)v;
    }
    out[length] = '\0';
    return UCSX_OK;
}

ucsx_status_t ucsx_uts35_cldr_to_utf8_z(
    const ucsx_uint* values,
    size_t length,
    char* out,
    size_t cap,
    size_t* out_len
) {
    if (!out || cap == 0 || !out_len) return UCSX_ERR_INVALID_ARGUMENT;
    size_t required = 0;
    ucsx_status_t st = ucsx_uts35_cldr_to_utf8(values, length, UCSX_UTS35_REJECT,
                                               NULL, 0, &required);
    if (st != UCSX_OK) return st;
    if (required + 1 > cap) return UCSX_ERR_BUFFER_TOO_SMALL;
    st = ucsx_uts35_cldr_to_utf8(values, length, UCSX_UTS35_REJECT,
                                 (uint8_t*)out, cap - 1, &required);
    if (st != UCSX_OK) return st;
    out[required] = '\0';
    *out_len = required;
    return UCSX_OK;
}

ucsx_status_t ucsx_uts35_cldr_to_utf8_alloc(
    const ucsx_uint* values,
    size_t length,
    char** out
) {
    if (!out) return UCSX_ERR_INVALID_ARGUMENT;
    *out = NULL;
    size_t required = 0;
    ucsx_status_t st = ucsx_uts35_cldr_to_utf8(values, length, UCSX_UTS35_REJECT,
                                               NULL, 0, &required);
    if (st != UCSX_OK) return st;
    char* buf = (char*)ucsx_malloc(required + 1);
    if (!buf) return UCSX_ERR_ALLOCATION_FAILED;
    size_t written = 0;
    st = ucsx_uts35_cldr_to_utf8(values, length, UCSX_UTS35_REJECT,
                                 (uint8_t*)buf, required, &written);
    if (st != UCSX_OK) {
        ucsx_free(buf);
        return st;
    }
    buf[written] = '\0';
    *out = buf;
    return UCSX_OK;
}
