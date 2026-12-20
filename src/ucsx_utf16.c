#include "ucsx/ucsx_alloc.h"
/**
 * UTF-16 family: UTF-G-16, UTF-E-16 and UTF-∞-16.
 *
 * Units are 16-bit values in the encoding form (byte order belongs to the
 * encoding scheme).  One grammar serves all three spaces.
 */

#include "ucsx_internal.h"

#include <string.h>

#define UCSX_UTF16_IS_TRAIL(u) ((u) >= 0xDE00u && (u) <= 0xDFFFu)
#define UCSX_UTF16_IS_PAIR_LEAD(u) ((u) >= 0xD800u && (u) <= 0xDBFFu)
#define UCSX_UTF16_IS_PAIR_TRAIL(u) ((u) >= 0xDC00u && (u) <= 0xDFFFu)

size_t ucsx_utf16_unit_count(const ucsx_uint* v) {
    if (!v) return 0;
    size_t nud = ucsx_uint_hex_digit_count(v);
    size_t bits = ucsx_uint_bit_length(v);
    if (nud <= 4) return 1;
    if (nud < 6) return 2;
    if (nud == 6) {
        uint64_t small = 0;
        if (ucsx_uint_to_u64(v, &small) == UCSX_OK && small <= UCSX_UNICODE_MAX_CODE_POINT) {
            return 2;
        }
    }
    if (bits <= 90) {
        return 3 + (bits - 19) / 8; /* 3..11 */
    }
    size_t nmt = nud - 23;
    size_t len_units = 1;
    for (size_t t = nmt; t > 0xFF; t >>= 8) {
        ++len_units;
    }
    size_t usv_units = (bits + 8) / 9;
    return 1 + (len_units - 1) + len_units + usv_units;
}

ucsx_status_t ucsx_utf16_encode(
    const ucsx_uint* v,
    uint16_t* out,
    size_t cap,
    size_t* written
) {
    if (!v || !written) return UCSX_ERR_INVALID_ARGUMENT;
    size_t need = ucsx_utf16_unit_count(v);
    *written = need;
    if (!out || cap < need) return UCSX_ERR_BUFFER_TOO_SMALL;

    size_t nud = ucsx_uint_hex_digit_count(v);
    size_t bits = ucsx_uint_bit_length(v);

    if (nud <= 4) {
        uint64_t small = 0;
        ucsx_status_t st = ucsx_uint_to_u64(v, &small);
        if (st != UCSX_OK) return st;
        out[0] = (uint16_t)small;
        return UCSX_OK;
    }

    /* Two-unit surrogate pair for U+10000..U+10FFFF. */
    {
        uint64_t small = 0;
        if (ucsx_uint_to_u64(v, &small) == UCSX_OK && small <= UCSX_UNICODE_MAX_CODE_POINT) {
            if (small <= 0xFFFF) {
                out[0] = (uint16_t)small;
            } else {
                uint64_t n = small - 0x10000;
                out[0] = (uint16_t)(0xD800u | (n >> 10));
                out[1] = (uint16_t)(0xDC00u | (n & 0x3FFu));
            }
            return UCSX_OK;
        }
    }

    if (bits <= 90) {
        size_t n = 3 + (bits - 19) / 8;
        unsigned m = (unsigned)(n - 3);
        unsigned ybits = 8 - m;
        uint32_t prefix = (((uint32_t)1u << (m + 1)) - 2u) << ybits;
        uint32_t y = 0;
        if (bits > 9 * (n - 1)) {
            size_t avail = bits - 9 * (n - 1);
            y = ucsx_uint_get_bits(v, bits - avail, (unsigned)avail);
        }
        out[0] = (uint16_t)(0xDC00u | prefix | y);
        for (size_t i = 1; i < n; ++i) {
            out[i] = (uint16_t)(0xDE00u | ucsx_uint_get_bits(v, 9 * (n - 1 - i), 9));
        }
        return UCSX_OK;
    }

    /* DDFF length-storage form. */
    size_t nmt = nud - 23;
    size_t len_units = 1;
    for (size_t t = nmt; t > 0xFF; t >>= 8) {
        ++len_units;
    }
    size_t usv_units = (bits + 8) / 9;
    size_t o = 0;
    out[o++] = 0xDDFF;
    for (size_t k = 0; k + 1 < len_units; ++k) {
        out[o++] = 0xDFB4;
    }
    for (size_t k = len_units; k-- > 0;) {
        out[o++] = (uint16_t)(0xDE00u | ((nmt >> (8 * k)) & 0xFFu));
    }
    for (size_t i = 0; i < usv_units; ++i) {
        out[o++] = (uint16_t)(0xDE00u | ucsx_uint_get_bits(v, 9 * (usv_units - 1 - i), 9));
    }
    return UCSX_OK;
}

static ucsx_status_t ucsx_utf16_check_canonical(
    const uint16_t* in,
    size_t len,
    const ucsx_uint* v
) {
    if (ucsx_utf16_unit_count(v) != len) return UCSX_ERR_INVALID_SEQUENCE;
    uint16_t stack[16];
    uint16_t* buf = stack;
    if (len > sizeof stack / sizeof stack[0]) {
        buf = (uint16_t*)ucsx_malloc(len * sizeof(uint16_t));
        if (!buf) return UCSX_ERR_ALLOCATION_FAILED;
    }
    size_t written = 0;
    ucsx_status_t st = ucsx_utf16_encode(v, buf, len, &written);
    if (st == UCSX_OK && (written != len || memcmp(buf, in, len * sizeof(uint16_t)) != 0)) {
        st = UCSX_ERR_INVALID_SEQUENCE;
    }
    if (buf != stack) ucsx_free(buf);
    return st;
}

static ucsx_status_t ucsx_utf16_decode_length_form(
    const uint16_t* in,
    size_t len,
    size_t max_nud,
    ucsx_uint* value,
    size_t* consumed
) {
    size_t i = 1;
    size_t before = 0;
    while (i < len && in[i] == 0xDFB4) {
        ++before;
        ++i;
    }
    if (i >= len) return UCSX_ERR_INCOMPLETE_SEQUENCE;
    size_t len_units = before + 1;
    if (len - i < len_units) return UCSX_ERR_INCOMPLETE_SEQUENCE;

    size_t nmt = 0;
    for (size_t k = 0; k < len_units; ++k) {
        uint16_t u = in[i++];
        if (u < 0xDE00u || u > 0xDEFFu) return UCSX_ERR_INVALID_SEQUENCE;
        if (k == 0 && before > 0 && (u & 0xFFu) == 0) return UCSX_ERR_INVALID_SEQUENCE;
        if (nmt > (SIZE_MAX >> 8)) return UCSX_ERR_OVERFLOW;
        nmt = (nmt << 8) | (u & 0xFFu);
    }
    if (nmt > SIZE_MAX - 23) return UCSX_ERR_OVERFLOW;
    size_t nud = nmt + 23;
    if (max_nud > 0 && nud > max_nud) return UCSX_ERR_LIMIT_EXCEEDED;

    size_t k = len - i;
    if (k > SIZE_MAX / 9) return UCSX_ERR_OVERFLOW;
    if (nud > (9 * k + 3) / 4) return UCSX_ERR_INVALID_SEQUENCE;
    for (size_t j = 0; j < k; ++j) {
        if (!UCSX_UTF16_IS_TRAIL(in[i + j])) return UCSX_ERR_INVALID_SEQUENCE;
    }

    ucsx_status_t st = ucsx_uint_set_u64(value, 0);
    for (size_t j = 0; j < k && st == UCSX_OK; ++j) {
        st = ucsx_uint_shift_or(value, 9, in[i + j] & 0x1FFu);
    }
    if (st != UCSX_OK) return st;
    if (ucsx_uint_hex_digit_count(value) != nud) return UCSX_ERR_INVALID_SEQUENCE;
    *consumed = i + k;
    return UCSX_OK;
}

ucsx_status_t ucsx_utf16_decode(
    const uint16_t* in,
    size_t len,
    size_t max_nud,
    ucsx_uint* out,
    size_t* read
) {
    if (!in || !out || !read) return UCSX_ERR_INVALID_ARGUMENT;
    *read = 0;
    if (len == 0) return UCSX_ERR_INCOMPLETE_SEQUENCE;

    ucsx_uint value;
    ucsx_uint_init(&value);
    ucsx_status_t st = UCSX_OK;
    size_t consumed = 0;
    uint16_t u0 = in[0];

    if (u0 < 0xD800u || (u0 >= 0xE000u)) {
        st = ucsx_uint_set_u64(&value, u0);
        consumed = 1;
    } else if (UCSX_UTF16_IS_PAIR_LEAD(u0)) {
        if (len < 2) {
            st = UCSX_ERR_INCOMPLETE_SEQUENCE;
        } else if (!UCSX_UTF16_IS_PAIR_TRAIL(in[1])) {
            st = UCSX_ERR_INVALID_SEQUENCE;
        } else {
            uint32_t n = 0x10000u + (((uint32_t)u0 - 0xD800u) << 10) +
                         ((uint32_t)in[1] - 0xDC00u);
            st = ucsx_uint_set_u64(&value, n);
            consumed = 2;
        }
    } else if (u0 == 0xDDFFu) {
        st = ucsx_utf16_decode_length_form(in, len, max_nud, &value, &consumed);
    } else if (u0 <= 0xDDFEu) {
        /* Leading unit of a 3..11 unit code. */
        uint32_t field = (uint32_t)u0 - 0xDC00u; /* 9 bits */
        unsigned m = 0;
        while (m < 9 && ((field >> (8 - m)) & 1u)) {
            ++m;
        }
        size_t n = 3 + m;
        unsigned ybits = 8 - m;
        if (len < n) {
            st = UCSX_ERR_INCOMPLETE_SEQUENCE;
        } else {
            for (size_t i = 1; i < n; ++i) {
                if (!UCSX_UTF16_IS_TRAIL(in[i])) {
                    st = UCSX_ERR_INVALID_SEQUENCE;
                    break;
                }
            }
            if (st == UCSX_OK) {
                st = ucsx_uint_set_u64(&value, field & (((uint32_t)1u << ybits) - 1u));
                for (size_t i = 1; i < n && st == UCSX_OK; ++i) {
                    st = ucsx_uint_shift_or(&value, 9, in[i] & 0x1FFu);
                }
                consumed = n;
            }
        }
    } else {
        /* DE00..DFFF cannot start a code. */
        st = UCSX_ERR_INVALID_SEQUENCE;
    }

    if (st == UCSX_OK) {
        st = ucsx_utf16_check_canonical(in, consumed, &value);
    }
    if (st == UCSX_OK) {
        ucsx_uint_move(out, &value);
        *read = consumed;
    }
    ucsx_uint_free(&value);
    return st;
}
