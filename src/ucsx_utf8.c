#include "ucsx/ucsx_alloc.h"
/**
 * UTF-8 family: UTF-G-8, UTF-E-8 and UTF-∞-8.
 *
 * One grammar serves all three spaces; the character-space limit is applied
 * by the caller.  The grammar is the original 1-6 byte UTF-8 (RFC 2279)
 * followed by the UCS-X 7-byte, 13-byte and length-storage forms.
 */

#include "ucsx_internal.h"

#include <string.h>

#define UCSX_UTF8_IS_TRAIL(b) ((b) >= 0x80u && (b) <= 0xBFu)

size_t ucsx_utf8_unit_count(const ucsx_uint* v) {
    if (!v) return 0;
    size_t nud = ucsx_uint_hex_digit_count(v);
    unsigned top = ucsx_uint_top_hex_digit(v);
    size_t bits = ucsx_uint_bit_length(v);

    if (nud < 8 || (nud == 8 && top <= 7)) {
        if (bits <= 7) return 1;
        if (bits <= 11) return 2;
        if (bits <= 16) return 3;
        if (bits <= 21) return 4;
        if (bits <= 26) return 5;
        return 6;
    }
    if (bits <= 71) {
        return (bits <= 36) ? 7 : 13;
    }
    /* Length-storage form: NUD >= 18 always. */
    size_t nme = nud - 18;
    size_t digits = 1;
    for (size_t t = nme; t >= 16; t /= 16) {
        ++digits;
    }
    size_t length_bytes = digits + (digits - 1); /* Ax*digits + B4*(digits-1) */
    size_t usv_bytes = ((nud + 2) / 3) * 2;
    return 1 + length_bytes + usv_bytes;
}

ucsx_status_t ucsx_utf8_encode(const ucsx_uint* v, uint8_t* out, size_t cap, size_t* written) {
    if (!v || !written) return UCSX_ERR_INVALID_ARGUMENT;
    size_t need = ucsx_utf8_unit_count(v);
    *written = need;
    if (!out || cap < need) return UCSX_ERR_BUFFER_TOO_SMALL;

    size_t nud = ucsx_uint_hex_digit_count(v);
    unsigned top = ucsx_uint_top_hex_digit(v);
    size_t bits = ucsx_uint_bit_length(v);

    if (nud < 8 || (nud == 8 && top <= 7)) {
        if (bits <= 7) {
            out[0] = (uint8_t)ucsx_uint_get_bits(v, 0, 7);
            return UCSX_OK;
        }
        unsigned n = (bits <= 11) ? 2 : (bits <= 16) ? 3 : (bits <= 21) ? 4
                     : (bits <= 26) ? 5 : 6;
        unsigned first_bits = 7 - n;
        out[0] = (uint8_t)((((0xFFu << (8 - n)) & 0xFFu)) |
                          ucsx_uint_get_bits(v, 6 * (n - 1), first_bits));
        for (unsigned i = 1; i < n; ++i) {
            out[i] = (uint8_t)(0x80u | ucsx_uint_get_bits(v, 6 * (n - 1 - i), 6));
        }
        return UCSX_OK;
    }

    if (bits <= 71) {
        if (bits <= 36) {
            out[0] = 0xFE;
            for (unsigned i = 1; i <= 6; ++i) {
                out[i] = (uint8_t)(0x80u | ucsx_uint_get_bits(v, 6 * (6 - i), 6));
            }
        } else {
            out[0] = 0xFF;
            out[1] = (uint8_t)(0x80u | ucsx_uint_get_bits(v, 66, 5));
            for (unsigned j = 2; j <= 12; ++j) {
                out[j] = (uint8_t)(0x80u | ucsx_uint_get_bits(v, 6 * (12 - j), 6));
            }
        }
        return UCSX_OK;
    }

    /* Length-storage form. */
    size_t nme = nud - 18;
    char digits[32];
    int nd = 0;
    {
        char reversed[24];
        int n = 0;
        size_t t = nme;
        if (t == 0) reversed[n++] = '0';
        while (t) {
            unsigned d = (unsigned)(t & 0xFu);
            reversed[n++] = (char)(d < 10 ? '0' + d : 'A' + d - 10);
            t >>= 4;
        }
        while (n > 0) digits[nd++] = reversed[--n];
        digits[nd] = '\0';
    }
    size_t o = 0;
    out[o++] = 0xFF;
    for (int k = 0; k + 1 < nd; ++k) {
        out[o++] = 0xB4;
    }
    for (int k = 0; k < nd; ++k) {
        unsigned d = (unsigned)((digits[k] <= '9') ? digits[k] - '0' : digits[k] - 'A' + 10);
        out[o++] = (uint8_t)(0xA0u | d);
    }
    size_t groups = (nud + 2) / 3;
    for (size_t k = 0; k < groups; ++k) {
        uint32_t g = ucsx_uint_get_bits(v, 12 * (groups - 1 - k), 12);
        out[o++] = (uint8_t)(0x80u | (g >> 6));
        out[o++] = (uint8_t)(0x80u | (g & 0x3Fu));
    }
    return UCSX_OK;
}

static ucsx_status_t ucsx_utf8_check_canonical(
    const uint8_t* in,
    size_t len,
    const ucsx_uint* v
) {
    if (ucsx_utf8_unit_count(v) != len) return UCSX_ERR_INVALID_SEQUENCE;
    uint8_t stack[32];
    uint8_t* buf = stack;
    if (len > sizeof stack) {
        buf = (uint8_t*)ucsx_malloc(len);
        if (!buf) return UCSX_ERR_ALLOCATION_FAILED;
    }
    size_t written = 0;
    ucsx_status_t st = ucsx_utf8_encode(v, buf, len, &written);
    if (st == UCSX_OK && (written != len || memcmp(buf, in, len) != 0)) {
        st = UCSX_ERR_INVALID_SEQUENCE;
    }
    if (buf != stack) ucsx_free(buf);
    return st;
}

static ucsx_status_t ucsx_utf8_decode_fixed(
    const uint8_t* in,
    size_t len,
    uint8_t b0,
    size_t n,
    ucsx_uint* value,
    size_t* consumed
) {
    if (len < n) return UCSX_ERR_INCOMPLETE_SEQUENCE;
    for (size_t i = 1; i < n; ++i) {
        if (!UCSX_UTF8_IS_TRAIL(in[i])) return UCSX_ERR_INVALID_SEQUENCE;
    }

    ucsx_status_t st = UCSX_OK;
    if (n == 1) {
        st = ucsx_uint_set_u64(value, b0);
    } else {
        st = ucsx_uint_set_u64(value, 0);
        if (b0 == 0xFE) {
            for (size_t i = 1; i < 7 && st == UCSX_OK; ++i) {
                st = ucsx_uint_shift_or(value, 6, in[i] & 0x3Fu);
            }
        } else if (b0 == 0xFF) {
            st = ucsx_uint_shift_or(value, 5, in[1] & 0x1Fu);
            for (size_t i = 2; i < 13 && st == UCSX_OK; ++i) {
                st = ucsx_uint_shift_or(value, 6, in[i] & 0x3Fu);
            }
        } else {
            unsigned first_bits = 7 - (unsigned)n;
            uint32_t payload = b0 & (((uint32_t)1u << first_bits) - 1u);
            st = ucsx_uint_set_u64(value, payload);
            for (size_t i = 1; i < n && st == UCSX_OK; ++i) {
                st = ucsx_uint_shift_or(value, 6, in[i] & 0x3Fu);
            }
        }
    }
    if (st == UCSX_OK) *consumed = n;
    return st;
}

static ucsx_status_t ucsx_utf8_decode_length_form(
    const uint8_t* in,
    size_t len,
    size_t max_nud,
    ucsx_uint* value,
    size_t* consumed
) {
    size_t i = 1;
    size_t before = 0;
    while (i < len && in[i] == 0xB4) {
        ++before;
        ++i;
    }
    if (i >= len) return UCSX_ERR_INCOMPLETE_SEQUENCE;

    size_t ax_count = before + 1;
    if (len - i < ax_count) return UCSX_ERR_INCOMPLETE_SEQUENCE;

    size_t nme = 0;
    for (size_t k = 0; k < ax_count; ++k) {
        uint8_t b = in[i++];
        if ((b & 0xF0u) != 0xA0u) return UCSX_ERR_INVALID_SEQUENCE;
        unsigned d = b & 0x0Fu;
        if (k == 0 && before > 0 && d == 0) return UCSX_ERR_INVALID_SEQUENCE;
        if (nme > (SIZE_MAX >> 4)) return UCSX_ERR_OVERFLOW;
        nme = (nme << 4) | d;
    }
    if (nme > SIZE_MAX - 18) return UCSX_ERR_OVERFLOW;
    size_t nud = nme + 18;
    if (max_nud > 0 && nud > max_nud) return UCSX_ERR_LIMIT_EXCEEDED;

    size_t remaining = len - i;
    if (remaining > SIZE_MAX / 3) return UCSX_ERR_OVERFLOW;
    if (nud > 3 * remaining + 2) return UCSX_ERR_INCOMPLETE_SEQUENCE;
    size_t usv_bytes = ((nud + 2) / 3) * 2;
    if (usv_bytes > remaining) return UCSX_ERR_INCOMPLETE_SEQUENCE;
    for (size_t j = 0; j < usv_bytes; ++j) {
        if (!UCSX_UTF8_IS_TRAIL(in[i + j])) return UCSX_ERR_INVALID_SEQUENCE;
    }

    ucsx_status_t st = ucsx_uint_set_u64(value, 0);
    for (size_t j = 0; j + 1 < usv_bytes && st == UCSX_OK; j += 2) {
        uint32_t g = ((uint32_t)(in[i + j] & 0x3Fu) << 6) |
                     (uint32_t)(in[i + j + 1] & 0x3Fu);
        st = ucsx_uint_shift_or(value, 12, g);
    }
    if (st != UCSX_OK) return st;
    if (ucsx_uint_hex_digit_count(value) != nud) return UCSX_ERR_INVALID_SEQUENCE;
    *consumed = i + usv_bytes;
    return UCSX_OK;
}

ucsx_status_t ucsx_utf8_decode(
    const uint8_t* in,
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
    uint8_t b0 = in[0];

    if (b0 <= 0x7Fu) {
        st = ucsx_uint_set_u64(&value, b0);
        consumed = 1;
    } else if (b0 < 0xC2u) {
        st = UCSX_ERR_INVALID_SEQUENCE;
    } else {
        size_t n = 0;
        bool length_form = false;
        if (b0 < 0xE0u) n = 2;
        else if (b0 < 0xF0u) n = 3;
        else if (b0 < 0xF8u) n = 4;
        else if (b0 < 0xFCu) n = 5;
        else if (b0 < 0xFEu) n = 6;
        else if (b0 == 0xFEu) n = 7;
        else {
            if (len < 2) {
                st = UCSX_ERR_INCOMPLETE_SEQUENCE;
            } else {
                uint8_t b1 = in[1];
                if (b1 < 0x80u) {
                    st = UCSX_ERR_INVALID_SEQUENCE;
                } else if (b1 <= 0x9Fu) {
                    n = 13;
                } else if (b1 == 0xB4u || (b1 >= 0xA0u && b1 <= 0xAFu)) {
                    length_form = true;
                } else {
                    st = UCSX_ERR_INVALID_SEQUENCE;
                }
            }
        }
        if (st == UCSX_OK) {
            st = length_form
                     ? ucsx_utf8_decode_length_form(in, len, max_nud, &value, &consumed)
                     : ucsx_utf8_decode_fixed(in, len, b0, n, &value, &consumed);
        }
    }

    if (st == UCSX_OK) {
        st = ucsx_utf8_check_canonical(in, consumed, &value);
    }
    if (st == UCSX_OK) {
        ucsx_uint_move(out, &value);
        *read = consumed;
    }
    ucsx_uint_free(&value);
    return st;
}
