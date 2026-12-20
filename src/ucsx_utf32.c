#include "ucsx/ucsx_alloc.h"
/**
 * UTF-32 family: UTF-G-32, UTF-E-32 and UTF-∞-32.
 *
 * Multi-unit codes use an F-prefixed leading unit and E-prefixed trailing
 * units.  Values are packed as hexadecimal nybbles.
 */

#include "ucsx_internal.h"

#include <string.h>

#define UCSX_UTF32_IS_TRAIL(u) (((u) & 0xF0000000u) == 0xE0000000u)

size_t ucsx_utf32_unit_count(const ucsx_uint* v) {
    if (!v) return 0;
    size_t nud = ucsx_uint_hex_digit_count(v);
    unsigned top = ucsx_uint_top_hex_digit(v);
    if (nud < 8 || (nud == 8 && top != 0xE && top != 0xF)) return 1;
    if (nud < 14 || (nud == 14 && top != 0xE && top != 0xF)) return 2;
    if (nud < 20) return 3;
    size_t nm = nud - 20;
    size_t d = 1;
    for (size_t t = nm; t >= 16; t /= 16) {
        ++d;
    }
    return (2 * d + nud + 7) / 7;
}

static void ucsx_utf32_set_nybble(uint32_t* out, size_t j, unsigned val) {
    if (j < 6) {
        out[0] |= (uint32_t)val << (4 * (5 - j));
    } else {
        size_t t = 1 + (j - 6) / 7;
        size_t k = (j - 6) % 7;
        out[t] |= (uint32_t)val << (4 * (6 - k));
    }
}

ucsx_status_t ucsx_utf32_encode(
    const ucsx_uint* v,
    uint32_t* out,
    size_t cap,
    size_t* written
) {
    if (!v || !written) return UCSX_ERR_INVALID_ARGUMENT;
    size_t need = ucsx_utf32_unit_count(v);
    *written = need;
    if (!out || cap < need) return UCSX_ERR_BUFFER_TOO_SMALL;

    size_t nud = ucsx_uint_hex_digit_count(v);

    if (need == 1) {
        out[0] = ucsx_uint_get_bits(v, 0, 32);
        return UCSX_OK;
    }
    if (need == 2) {
        out[0] = 0xF0000000u | ucsx_uint_get_bits(v, 28, 28);
        out[1] = 0xE0000000u | ucsx_uint_get_bits(v, 0, 28);
        return UCSX_OK;
    }
    if (nud < 20) {
        out[0] = 0xFF000000u | ucsx_uint_get_bits(v, 56, 20);
        out[1] = 0xE0000000u | ucsx_uint_get_bits(v, 28, 28);
        out[2] = 0xE0000000u | ucsx_uint_get_bits(v, 0, 28);
        return UCSX_OK;
    }

    /* Length-storage form. */
    size_t nm = nud - 20;
    size_t d = 1;
    for (size_t t = nm; t >= 16; t /= 16) {
        ++d;
    }
    size_t capacity = 7 * need - 1;
    size_t content = 2 * d + nud;
    size_t pad = capacity - content;

    out[0] = 0xFF000000u;
    for (size_t i = 1; i < need; ++i) out[i] = 0xE0000000u;

    for (size_t k = 0; k < nud; ++k) {
        ucsx_utf32_set_nybble(out, capacity - 1 - k,
                              (unsigned)ucsx_uint_get_bits(v, 4 * k, 4));
    }
    (void)pad; /* positions capacity-nud-pad .. capacity-nud-1 stay zero */

    size_t start = capacity - nud - pad - 2 * d; /* = 0 */
    for (size_t k = 0; k < d; ++k) {
        unsigned shift = (unsigned)(4 * (d - 1 - k));
        unsigned digit = (unsigned)((nm >> shift) & 0xFu);
        ucsx_utf32_set_nybble(out, start + d + k, digit); /* after A */
    }
    ucsx_utf32_set_nybble(out, start + d - 1, 0xAu);
    for (size_t k = 0; k + 1 < d; ++k) {
        ucsx_utf32_set_nybble(out, start + k, 0xBu);
    }
    return UCSX_OK;
}

static ucsx_status_t ucsx_utf32_check_canonical(
    const uint32_t* in,
    size_t len,
    const ucsx_uint* v
) {
    if (ucsx_utf32_unit_count(v) != len) return UCSX_ERR_INVALID_SEQUENCE;
    uint32_t stack[8];
    uint32_t* buf = stack;
    if (len > sizeof stack / sizeof stack[0]) {
        buf = (uint32_t*)ucsx_malloc(len * sizeof(uint32_t));
        if (!buf) return UCSX_ERR_ALLOCATION_FAILED;
    }
    size_t written = 0;
    ucsx_status_t st = ucsx_utf32_encode(v, buf, len, &written);
    if (st == UCSX_OK && (written != len || memcmp(buf, in, len * sizeof(uint32_t)) != 0)) {
        st = UCSX_ERR_INVALID_SEQUENCE;
    }
    if (buf != stack) ucsx_free(buf);
    return st;
}

/* Nybble at index j of a decoded multi-unit code (0 = highest). */
static unsigned ucsx_utf32_nybble(const uint32_t* in, size_t units, size_t j) {
    if (j < 6) {
        return (unsigned)((in[0] >> (4 * (5 - j))) & 0xFu);
    }
    size_t t = 1 + (j - 6) / 7;
    size_t k = (j - 6) % 7;
    if (t >= units) return 0;
    return (unsigned)((in[t] >> (4 * (6 - k))) & 0xFu);
}

static ucsx_status_t ucsx_utf32_decode_length_form(
    const uint32_t* in,
    size_t len,
    size_t max_nud,
    ucsx_uint* value,
    size_t* consumed
) {
    if (len - 1 > (SIZE_MAX - 6) / 7) return UCSX_ERR_OVERFLOW;
    size_t capacity = 6 + 7 * (len - 1);
    size_t j = 0;    size_t before = 0;
    while (j < capacity && ucsx_utf32_nybble(in, len, j) == 0xBu) {
        ++before;
        ++j;
    }
    if (j >= capacity) return UCSX_ERR_INVALID_SEQUENCE;
    if (ucsx_utf32_nybble(in, len, j) != 0xAu) return UCSX_ERR_INVALID_SEQUENCE;
    ++j;

    size_t d = before + 1;
    if (capacity - j < d) return UCSX_ERR_INCOMPLETE_SEQUENCE;
    size_t nm = 0;
    for (size_t k = 0; k < d; ++k) {
        unsigned digit = ucsx_utf32_nybble(in, len, j++);
        if (k == 0 && before > 0 && digit == 0) return UCSX_ERR_INVALID_SEQUENCE;
        if (nm > (SIZE_MAX >> 4)) return UCSX_ERR_OVERFLOW;
        nm = (nm << 4) | digit;
    }
    if (nm > SIZE_MAX - 20) return UCSX_ERR_OVERFLOW;
    size_t nud = nm + 20;
    if (max_nud > 0 && nud > max_nud) return UCSX_ERR_LIMIT_EXCEEDED;

    size_t available = capacity - j;
    if (nud > available) return UCSX_ERR_INVALID_SEQUENCE;

    ucsx_status_t st = ucsx_uint_set_u64(value, 0);
    bool seen_nonzero = false;
    for (size_t k = j; k < capacity && st == UCSX_OK; ++k) {
        unsigned digit = ucsx_utf32_nybble(in, len, k);
        if (!seen_nonzero && digit == 0) continue;
        seen_nonzero = true;
        st = ucsx_uint_shift_or(value, 4, digit);
    }
    if (st != UCSX_OK) return st;
    if (ucsx_uint_hex_digit_count(value) != nud) return UCSX_ERR_INVALID_SEQUENCE;
    *consumed = len;
    return UCSX_OK;
}

ucsx_status_t ucsx_utf32_decode(
    const uint32_t* in,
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
    uint32_t u0 = in[0];

    if (u0 <= 0xDFFFFFFFu) {
        st = ucsx_uint_set_u64(&value, u0);
        consumed = 1;
    } else if (UCSX_UTF32_IS_TRAIL(u0)) {
        st = UCSX_ERR_INVALID_SEQUENCE;
    } else if (u0 <= 0xFDFFFFFFu) {
        if (len < 2) {
            st = UCSX_ERR_INCOMPLETE_SEQUENCE;
        } else if (!UCSX_UTF32_IS_TRAIL(in[1])) {
            st = UCSX_ERR_INVALID_SEQUENCE;
        } else {
            st = ucsx_uint_set_u64(&value,
                                   ((uint64_t)(u0 & 0x0FFFFFFFu) << 28) |
                                   (uint64_t)(in[1] & 0x0FFFFFFFu));
            consumed = 2;
        }
    } else if (u0 <= 0xFF0FFFFFu) {
        if (len < 3) {
            st = UCSX_ERR_INCOMPLETE_SEQUENCE;
        } else if (!UCSX_UTF32_IS_TRAIL(in[1]) || !UCSX_UTF32_IS_TRAIL(in[2])) {
            st = UCSX_ERR_INVALID_SEQUENCE;
        } else {
            ucsx_status_t a = ucsx_uint_set_u64(&value, u0 & 0x000FFFFFu);
            if (a == UCSX_OK) a = ucsx_uint_shift_or(&value, 28, in[1] & 0x0FFFFFFFu);
            if (a == UCSX_OK) a = ucsx_uint_shift_or(&value, 28, in[2] & 0x0FFFFFFFu);
            st = a;
            consumed = 3;
        }
    } else if (u0 >= 0xFFA00000u && u0 <= 0xFFBBBBBBu) {
        st = ucsx_utf32_decode_length_form(in, len, max_nud, &value, &consumed);
    } else {
        st = UCSX_ERR_INVALID_SEQUENCE;
    }

    if (st == UCSX_OK) {
        st = ucsx_utf32_check_canonical(in, consumed, &value);
    }
    if (st == UCSX_OK) {
        ucsx_uint_move(out, &value);
        *read = consumed;
    }
    ucsx_uint_free(&value);
    return st;
}
