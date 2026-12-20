#include "ucsx/ucsx_alloc.h"
#include "ucsx/ucsx_uint.h"

#include <string.h>

#define UCSX_LIMB_BITS 32u

static void ucsx_uint_normalize(ucsx_uint* v) {
    while (v->len > 0 && v->limbs[v->len - 1] == 0) {
        --v->len;
    }
}

static ucsx_status_t ucsx_uint_reserve(ucsx_uint* v, size_t needed) {
    if (needed <= v->cap) {
        return UCSX_OK;
    }
    size_t new_cap = (v->cap == 0) ? 4 : v->cap;
    while (new_cap < needed) {
        if (new_cap > SIZE_MAX / 2) {
            new_cap = needed;
            break;
        }
        new_cap *= 2;
    }
    if (new_cap > SIZE_MAX / sizeof(uint32_t)) {
        return UCSX_ERR_OVERFLOW;
    }
    uint32_t* grown = (uint32_t*)ucsx_realloc(v->limbs, new_cap * sizeof(uint32_t));
    if (!grown) {
        return UCSX_ERR_ALLOCATION_FAILED;
    }
    v->limbs = grown;
    v->cap = new_cap;
    return UCSX_OK;
}

void ucsx_uint_init(ucsx_uint* v) {
    if (!v) return;
    v->limbs = NULL;
    v->len = 0;
    v->cap = 0;
}

void ucsx_uint_free(ucsx_uint* v) {
    if (!v) return;
    ucsx_free(v->limbs);
    v->limbs = NULL;
    v->len = 0;
    v->cap = 0;
}

bool ucsx_uint_is_zero(const ucsx_uint* v) {
    return v == NULL || v->len == 0;
}

void ucsx_uint_set_zero(ucsx_uint* v) {
    if (v) v->len = 0;
}

ucsx_status_t ucsx_uint_set_u64(ucsx_uint* v, uint64_t value) {
    if (!v) return UCSX_ERR_INVALID_ARGUMENT;
    uint32_t lo = (uint32_t)(value & 0xFFFFFFFFu);
    uint32_t hi = (uint32_t)(value >> 32);
    if (hi == 0 && lo == 0) {
        v->len = 0;
        return UCSX_OK;
    }
    ucsx_status_t st = ucsx_uint_reserve(v, hi ? 2 : 1);
    if (st != UCSX_OK) return st;
    v->limbs[0] = lo;
    if (hi) {
        v->limbs[1] = hi;
        v->len = 2;
    } else {
        v->len = 1;
    }
    return UCSX_OK;
}

ucsx_status_t ucsx_uint_copy(ucsx_uint* dst, const ucsx_uint* src) {    if (!dst || !src) return UCSX_ERR_INVALID_ARGUMENT;
    if (dst == src) return UCSX_OK;
    if (src->len == 0) {
        dst->len = 0;
        return UCSX_OK;
    }
    ucsx_status_t st = ucsx_uint_reserve(dst, src->len);
    if (st != UCSX_OK) return st;
    memcpy(dst->limbs, src->limbs, src->len * sizeof(uint32_t));
    dst->len = src->len;
    return UCSX_OK;
}

static int ucsx_hex_value(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

ucsx_status_t ucsx_uint_set_hex(ucsx_uint* v, const char* hex) {
    if (!v || !hex) return UCSX_ERR_INVALID_ARGUMENT;
    const char* p = hex;
    if (p[0] == 'U' && p[1] == '+') {
        p += 2;
    }
    if (*p == '\0') return UCSX_ERR_INVALID_ARGUMENT;

    /* Validate first so a malformed string never leaves a partial value. */
    for (const char* q = p; *q; ++q) {
        if (ucsx_hex_value(*q) < 0) return UCSX_ERR_INVALID_ARGUMENT;
    }

    v->len = 0;
    for (; *p; ++p) {
        ucsx_status_t st = ucsx_uint_shift_or(v, 4, (uint32_t)ucsx_hex_value(*p));
        if (st != UCSX_OK) return st;
    }
    return UCSX_OK;
}

size_t ucsx_uint_bit_length(const ucsx_uint* v) {
    if (!v || v->len == 0) return 0;
    uint32_t top = v->limbs[v->len - 1];
    unsigned bits = 0;
    while (top) {
        ++bits;
        top >>= 1;
    }
    return (v->len - 1) * UCSX_LIMB_BITS + bits;
}

size_t ucsx_uint_hex_digit_count(const ucsx_uint* v) {
    size_t bits = ucsx_uint_bit_length(v);
    return bits ? (bits + 3) / 4 : 0;
}

unsigned ucsx_uint_top_hex_digit(const ucsx_uint* v) {
    size_t bits = ucsx_uint_bit_length(v);
    if (bits == 0) return 0;
    /* Index of the most significant hexadecimal digit, counted from 0. */
    size_t digit_index = (bits - 1) / 4;
    return (unsigned)ucsx_uint_get_bits(v, digit_index * 4, 4);
}

uint32_t ucsx_uint_get_bits(const ucsx_uint* v, size_t pos, unsigned count) {
    if (!v || count == 0) return 0;
    if (count > 32) count = 32;
    uint32_t result = 0;
    unsigned done = 0;
    while (done < count) {
        size_t bit = pos + done;
        size_t limb = bit / UCSX_LIMB_BITS;
        unsigned off = (unsigned)(bit % UCSX_LIMB_BITS);
        unsigned take = UCSX_LIMB_BITS - off;
        if (take > count - done) take = count - done;
        uint32_t piece = (limb < v->len) ? (v->limbs[limb] >> off) : 0u;
        if (off + take > UCSX_LIMB_BITS && limb + 1 < v->len) {
            piece |= v->limbs[limb + 1] << (UCSX_LIMB_BITS - off);
        }
        if (take < 32) {
            piece &= ((uint32_t)1u << take) - 1u;
        }
        result |= piece << done;
        done += take;
    }
    return result;
}

ucsx_status_t ucsx_uint_shift_or(ucsx_uint* v, unsigned shift, uint32_t bits) {
    if (!v) return UCSX_ERR_INVALID_ARGUMENT;
    if (shift > 31) return UCSX_ERR_INVALID_ARGUMENT;
    if (shift == 0) {
        if (bits == 0) return UCSX_OK;
        if (v->len == 0) {
            return ucsx_uint_set_u64(v, bits);
        }
        v->limbs[0] |= bits;
        return UCSX_OK;
    }
    bits &= ((uint32_t)1u << shift) - 1u;
    if (v->len == 0 && bits == 0) {
        return UCSX_OK;
    }
    size_t needed = v->len + 1;
    ucsx_status_t st = ucsx_uint_reserve(v, needed);
    if (st != UCSX_OK) return st;
    if (v->len < needed) {
        v->limbs[v->len] = 0;
    }
    uint32_t carry = bits;
    for (size_t i = 0; i < v->len; ++i) {
        uint64_t cur = ((uint64_t)v->limbs[i] << shift) | carry;
        v->limbs[i] = (uint32_t)cur;
        carry = (uint32_t)(cur >> 32);
    }
    if (carry) {
        v->limbs[v->len] = carry;
        ++v->len;
    }
    ucsx_uint_normalize(v);
    return UCSX_OK;
}

int ucsx_uint_cmp(const ucsx_uint* a, const ucsx_uint* b) {
    if (!a || !b) {
        return (a == b) ? 0 : (a ? 1 : -1);
    }
    if (a->len != b->len) {
        return a->len < b->len ? -1 : 1;
    }
    for (size_t i = a->len; i-- > 0;) {
        if (a->limbs[i] != b->limbs[i]) {
            return a->limbs[i] < b->limbs[i] ? -1 : 1;
        }
    }
    return 0;
}

bool ucsx_uint_equals_u64(const ucsx_uint* v, uint64_t x) {
    if (!v) return false;
    uint32_t lo = (uint32_t)(x & 0xFFFFFFFFu);
    uint32_t hi = (uint32_t)(x >> 32);
    size_t expected = hi ? 2 : (lo ? 1 : 0);
    if (v->len != expected) return false;
    if (expected >= 1 && v->limbs[0] != lo) return false;
    if (expected >= 2 && v->limbs[1] != hi) return false;
    return true;
}

ucsx_status_t ucsx_uint_to_u64(const ucsx_uint* v, uint64_t* out) {
    if (!v || !out) return UCSX_ERR_INVALID_ARGUMENT;
    if (v->len > 2) return UCSX_ERR_OVERFLOW;
    uint64_t value = 0;
    if (v->len >= 1) value |= (uint64_t)v->limbs[0];
    if (v->len >= 2) value |= (uint64_t)v->limbs[1] << 32;
    *out = value;
    return UCSX_OK;
}

ucsx_status_t ucsx_uint_to_hex(
    const ucsx_uint* v,
    char* out,
    size_t cap,
    size_t* out_len
) {
    if (!v || (!out && cap > 0)) return UCSX_ERR_INVALID_ARGUMENT;
    static const char kDigits[] = "0123456789ABCDEF";
    if (v->len == 0) {
        if (cap < 2) return UCSX_ERR_BUFFER_TOO_SMALL;
        out[0] = '0';
        out[1] = '\0';
        if (out_len) *out_len = 1;
        return UCSX_OK;
    }
    size_t digits = ucsx_uint_hex_digit_count(v);
    if (cap < digits + 1) return UCSX_ERR_BUFFER_TOO_SMALL;
    size_t written = 0;
    bool started = false;
    for (size_t i = v->len; i-- > 0;) {
        uint32_t limb = v->limbs[i];
        for (int nib = 7; nib >= 0; --nib) {
            unsigned d = (limb >> (unsigned)(nib * 4)) & 0xFu;
            if (!started && d == 0) continue;
            started = true;
            out[written++] = kDigits[d];
        }
    }
    out[written] = '\0';
    if (out_len) *out_len = written;
    return UCSX_OK;
}

/* Internal helper used by decoders: transfer ownership without allocating. */
void ucsx_uint_move(ucsx_uint* out, ucsx_uint* value) {
    if (!out || !value || out == value) return;
    ucsx_free(out->limbs);
    *out = *value;
    ucsx_uint_init(value);
}
