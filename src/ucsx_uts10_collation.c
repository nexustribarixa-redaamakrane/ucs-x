#include "ucsx/ucsx_alloc.h"
#include "ucsx/uts/ucsx_uts10_collation.h"

#include "ucsx_internal.h"

#include "unicodoid/systems/unicodoid_utf32.h"

#include <string.h>

/* Single-character SDK sort key.  The caller frees *out. */
static ucsx_status_t ucsx_base_key(
    uint32_t cp,
    const unicodoid_collation_options_t* opts,
    uint8_t** out,
    size_t* out_len
) {
    *out = NULL;
    *out_len = 0;
    const unicodoid_system_t* sys = unicodoid_system_get_utf32le();
    unicodoid_string_t str;
    unicodoid_status_t st = unicodoid_string_init(&str, sys, 4);
    if (st != UNICODOID_OK) return UCSX_ERR_ALLOCATION_FAILED;
    st = unicodoid_string_append_char(&str, cp);
    if (st != UNICODOID_OK) {
        unicodoid_string_free(&str);
        return UCSX_ERR_INVALID_ARGUMENT;
    }
    size_t need = 0;
    st = unicodoid_collation_sort_key(&str, opts, NULL, 0, &need);
    if (st != UNICODOID_ERR_BUFFER_TOO_SMALL && st != UNICODOID_OK) {
        unicodoid_string_free(&str);
        return UCSX_ERR_INTERNAL;
    }
    uint8_t* key = (uint8_t*)ucsx_malloc(need ? need : 1);
    if (!key) {
        unicodoid_string_free(&str);
        return UCSX_ERR_ALLOCATION_FAILED;
    }
    size_t written = 0;
    st = unicodoid_collation_sort_key(&str, opts, key, need, &written);
    unicodoid_string_free(&str);
    if (st != UNICODOID_OK) {
        ucsx_free(key);
        return UCSX_ERR_INTERNAL;
    }
    *out = key;
    *out_len = written;
    return UCSX_OK;
}

static ucsx_status_t ucsx_compare_element(
    const ucsx_uint* a,
    const ucsx_uint* b,
    const unicodoid_collation_options_t* opts,
    int* out_cmp
) {
    uint32_t ca = 0;
    uint32_t cb = 0;
    bool ba = ucsx_internal_is_ucsm(a, &ca);
    bool bb = ucsx_internal_is_ucsm(b, &cb);
    if (!ba && !bb) {
        *out_cmp = ucsx_uint_cmp(a, b);
        return UCSX_OK;
    }
    if (ba != bb) {
        *out_cmp = ba ? -1 : 1; /* implicit weights sort after assigned chars */
        return UCSX_OK;
    }
    uint8_t* ka = NULL;
    uint8_t* kb = NULL;
    size_t la = 0;
    size_t lb = 0;
    ucsx_status_t st = ucsx_base_key(ca, opts, &ka, &la);
    if (st == UCSX_OK) st = ucsx_base_key(cb, opts, &kb, &lb);
    if (st == UCSX_OK) {
        size_t n = la < lb ? la : lb;
        int cmp = n ? memcmp(ka, kb, n) : 0;
        if (cmp == 0) cmp = (la < lb) ? -1 : (la > lb) ? 1 : 0;
        *out_cmp = cmp;
    }
    ucsx_free(ka);
    ucsx_free(kb);
    return st;
}

ucsx_status_t ucsx_uts10_compare(
    const ucsx_uint* a,
    size_t a_len,
    const ucsx_uint* b,
    size_t b_len,
    const unicodoid_collation_options_t* opts,
    int* out_cmp
) {
    if ((!a && a_len > 0) || (!b && b_len > 0) || !out_cmp) return UCSX_ERR_INVALID_ARGUMENT;
    size_t n = a_len < b_len ? a_len : b_len;
    for (size_t i = 0; i < n; ++i) {
        int cmp = 0;
        ucsx_status_t st = ucsx_compare_element(&a[i], &b[i], opts, &cmp);
        if (st != UCSX_OK) return st;
        if (cmp != 0) {
            *out_cmp = cmp;
            return UCSX_OK;
        }
    }
    *out_cmp = (a_len < b_len) ? -1 : (a_len > b_len) ? 1 : 0;
    return UCSX_OK;
}

/* Append one element's escaped key bytes; returns the number of bytes. */
static ucsx_status_t ucsx_emit_element(
    const ucsx_uint* value,
    const unicodoid_collation_options_t* opts,
    uint8_t* out,
    size_t cap,
    size_t* out_len
) {
    uint32_t cp = 0;
    if (ucsx_internal_is_ucsm(value, &cp)) {
        uint8_t* key = NULL;
        size_t key_len = 0;
        ucsx_status_t st = ucsx_base_key(cp, opts, &key, &key_len);
        if (st != UCSX_OK) return st;
        /* tag 00, key bytes with 00 escaped as 00 01, terminator 00 00 */
        size_t total = 1 + key_len + 2;
        if (out && cap >= total) {
            size_t o = 0;
            out[o++] = 0x00;
            for (size_t i = 0; i < key_len; ++i) {
                out[o++] = key[i];
                if (key[i] == 0x00) out[o++] = 0x01;
            }
            out[o++] = 0x00;
            out[o++] = 0x00;
        }
        ucsx_free(key);
        *out_len = total;
        return (out && cap < total) ? UCSX_ERR_BUFFER_TOO_SMALL : UCSX_OK;
    }
    size_t digits = ucsx_uint_hex_digit_count(value);
    if (digits == 0) digits = 1;
    size_t total = 1 + digits + 1;
    if (out && cap >= total) {
        size_t o = 0;
        out[o++] = 0x02;
        static const char kHex[] = "0123456789ABCDEF";
        for (size_t i = digits; i-- > 0;) {
            out[o++] = (uint8_t)kHex[ucsx_uint_get_bits(value, 4 * i, 4)];
        }
        out[o++] = 0x00;
    }
    *out_len = total;
    return (out && cap < total) ? UCSX_ERR_BUFFER_TOO_SMALL : UCSX_OK;
}

ucsx_status_t ucsx_uts10_sort_key(
    const ucsx_uint* values,
    size_t length,
    const unicodoid_collation_options_t* opts,
    uint8_t* out,
    size_t cap,
    size_t* out_written
) {
    if ((!values && length > 0) || !out_written) return UCSX_ERR_INVALID_ARGUMENT;
    size_t total = 0;
    for (size_t i = 0; i < length; ++i) {
        size_t emitted = 0;
        ucsx_status_t st = ucsx_emit_element(&values[i], opts,
                                            out ? out + total : NULL,
                                            out ? (cap > total ? cap - total : 0) : 0,
                                            &emitted);
        if (st == UCSX_ERR_BUFFER_TOO_SMALL) {
            *out_written = total + emitted;
            return st;
        }
        if (st != UCSX_OK) return st;
        if (emitted > SIZE_MAX - total) return UCSX_ERR_OVERFLOW;
        total += emitted;
    }
    *out_written = total;
    return UCSX_OK;
}
