#include "ucsx/uax/ucsx_uax15_normalization.h"

#include "ucsx_internal.h"

#include "unicodoid/unicodoid_codec.h"

#include <string.h>

static ucsx_status_t ucsx_norm_from_sdk(unicodoid_status_t st) {
    switch (st) {
        case UNICODOID_OK: return UCSX_OK;
        case UNICODOID_ERR_INVALID_PARAM: return UCSX_ERR_INVALID_ARGUMENT;
        case UNICODOID_ERR_BUFFER_TOO_SMALL: return UCSX_ERR_BUFFER_TOO_SMALL;
        case UNICODOID_ERR_INVALID_CODE_UNIT: return UCSX_ERR_INVALID_SEQUENCE;
        case UNICODOID_ERR_INCOMPLETE_SEQUENCE: return UCSX_ERR_INCOMPLETE_SEQUENCE;
        case UNICODOID_ERR_UNSUPPORTED: return UCSX_ERR_UNSUPPORTED;
        case UNICODOID_ERR_ALLOCATION_FAILED: return UCSX_ERR_ALLOCATION_FAILED;
        case UNICODOID_ERR_OVERFLOW: return UCSX_ERR_OVERFLOW;
        default: return UCSX_ERR_INTERNAL;
    }
}

static ucsx_status_t ucsx_flush_run(
    const unicodoid_system_t* sys,
    const uint8_t* data,
    size_t len,
    unicodoid_norm_form_t form,
    void* out,
    size_t out_cap,
    size_t* out_offset,
    size_t* out_written
) {
    if (len == 0) return UCSX_OK;
    size_t written = 0;
    unicodoid_status_t st = unicodoid_normalize(
        sys, data, len, form,
        out ? (uint8_t*)out + *out_offset : NULL,
        out ? out_cap - *out_offset : 0,
        &written
    );
    if (st == UNICODOID_ERR_BUFFER_TOO_SMALL) {
        if (!out) { /* size probe */
            *out_offset += written;
            return UCSX_OK;
        }
        *out_written = *out_offset + written;
        return UCSX_ERR_BUFFER_TOO_SMALL;
    }
    if (st != UNICODOID_OK) return ucsx_norm_from_sdk(st);
    *out_offset += written;
    return UCSX_OK;
}

/* One pass over the input.  With out == NULL only the required size is
   computed (out_total).  With out != NULL the caller guarantees capacity. */
static ucsx_status_t ucsx_normalize_walk(
    const unicodoid_system_t* sys,
    const void* in,
    size_t in_len,
    unicodoid_norm_form_t form,
    void* out,
    size_t out_cap,
    size_t* out_total
) {
    unicodoid_codec_t codec;
    unicodoid_status_t cst = unicodoid_codec_init(&codec, sys);
    if (cst != UNICODOID_OK) return ucsx_norm_from_sdk(cst);

    const uint8_t* bytes = (const uint8_t*)in;
    size_t offset = 0;
    size_t run_start = 0;
    size_t out_offset = 0;
    ucsx_status_t result = UCSX_OK;

    while (offset < in_len) {
        unicodoid_char64_t ch = 0;
        size_t read = 0;
        cst = unicodoid_codec_decode_char(&codec, bytes + offset, in_len - offset, &ch, &read);
        if (cst != UNICODOID_OK) {
            result = ucsx_norm_from_sdk(cst);
            break;
        }
        if (ch > UCSX_UNICODE_MAX_CODE_POINT) {
            result = ucsx_flush_run(sys, bytes + run_start, offset - run_start, form,
                                    out, out_cap, &out_offset, out_total);
            if (result != UCSX_OK) break;
            if (out) {
                if (out_cap - out_offset < read) {
                    *out_total = out_offset + read;
                    result = UCSX_ERR_BUFFER_TOO_SMALL;
                    break;
                }
                memcpy((uint8_t*)out + out_offset, bytes + offset, read);
            }
            out_offset += read;
            run_start = offset + read;
        }
        offset += read;
    }

    if (result == UCSX_OK) {
        result = ucsx_flush_run(sys, bytes + run_start, in_len - run_start, form,
                                out, out_cap, &out_offset, out_total);
    }
    if (result == UCSX_OK) {
        *out_total = out_offset;
    }
    unicodoid_codec_free(&codec);
    return result;
}

ucsx_status_t ucsx_uax15_normalize(
    const unicodoid_system_t* sys,
    const void* in,
    size_t in_len,
    unicodoid_norm_form_t form,
    void* out,
    size_t out_cap,
    size_t* out_written
) {
    if (!sys || !out_written) return UCSX_ERR_INVALID_ARGUMENT;
    if (!in && in_len > 0) return UCSX_ERR_INVALID_ARGUMENT;
    if (form == UNICODOID_NORM_CUSTOM) return UCSX_ERR_UNSUPPORTED;
    *out_written = 0;
    if (in_len == 0) return UCSX_OK;

    size_t required = 0;
    ucsx_status_t st = ucsx_normalize_walk(sys, in, in_len, form, NULL, 0, &required);
    if (st != UCSX_OK) return st;
    if (!out) {
        *out_written = required;
        return UCSX_OK;
    }
    if (out_cap < required) {
        *out_written = required;
        return UCSX_ERR_BUFFER_TOO_SMALL;
    }
    size_t total = 0;
    st = ucsx_normalize_walk(sys, in, in_len, form, out, out_cap, &total);
    if (st == UCSX_OK) *out_written = total;
    return st;
}

bool ucsx_uax15_is_normalized(
    const unicodoid_system_t* sys,
    const void* in,
    size_t in_len,
    unicodoid_norm_form_t form
) {
    if (!sys || (!in && in_len > 0) || form == UNICODOID_NORM_CUSTOM) return false;
    if (in_len == 0) return true;

    unicodoid_codec_t codec;
    if (unicodoid_codec_init(&codec, sys) != UNICODOID_OK) return false;

    const uint8_t* bytes = (const uint8_t*)in;
    size_t offset = 0;
    size_t run_start = 0;
    bool normalized = true;

    while (offset < in_len) {
        unicodoid_char64_t ch = 0;
        size_t read = 0;
        if (unicodoid_codec_decode_char(&codec, bytes + offset, in_len - offset, &ch, &read)
                != UNICODOID_OK) {
            normalized = false;
            break;
        }
        if (ch > UCSX_UNICODE_MAX_CODE_POINT) {
            if (offset > run_start &&
                !unicodoid_is_normalized(sys, bytes + run_start, offset - run_start, form)) {
                normalized = false;
                break;
            }
            run_start = offset + read;
        }
        offset += read;
    }
    if (normalized && in_len > run_start) {
        normalized = unicodoid_is_normalized(sys, bytes + run_start, in_len - run_start, form);
    }
    unicodoid_codec_free(&codec);
    return normalized;
}
