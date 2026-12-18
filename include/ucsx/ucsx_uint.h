#ifndef UCSX_UINT_H
#define UCSX_UINT_H

/**
 * @file ucsx_uint.h
 * @brief Arbitrary-precision nonnegative integers for UCS-∞.
 *
 * UCS-∞ has no maximum code point, so character values cannot be limited to
 * a machine integer.  ucsx_uint is a little-endian base 2^32 natural number.
 *
 * Every object must be initialized with ucsx_uint_init() and released with
 * ucsx_uint_free().  Objects own heap storage and must never be copied with a
 * plain struct assignment; use ucsx_uint_copy().
 */

#include "ucsx_types.h"

#ifdef __cplusplus
extern "C" {
#endif

/** An arbitrary-precision nonnegative integer. */
typedef struct ucsx_uint {
    uint32_t* limbs; /**< Little-endian base 2^32 limbs, or NULL */
    size_t    len;   /**< Significant limbs; 0 represents the value zero */
    size_t    cap;   /**< Allocated limb capacity */
} ucsx_uint;

/** Initialize to zero. */
void ucsx_uint_init(ucsx_uint* v);

/** Release storage and reset to zero. */
void ucsx_uint_free(ucsx_uint* v);

/** True when @p v is zero. */
bool ucsx_uint_is_zero(const ucsx_uint* v);

/** Replace @p v with a 64-bit value. */
ucsx_status_t ucsx_uint_set_u64(ucsx_uint* v, uint64_t value);

/** Replace @p v with the value zero. */
void ucsx_uint_set_zero(ucsx_uint* v);

/** Deep-copy @p src into @p dst (both initialized; self-copy allowed). */
ucsx_status_t ucsx_uint_copy(ucsx_uint* dst, const ucsx_uint* src);

/**
 * @brief Replace @p v with the value of a hexadecimal string.
 *
 * Accepts an optional "U+" prefix, upper- or lowercase digits.  Leading
 * zeros are allowed.  Returns UCSX_ERR_INVALID_ARGUMENT for an empty or
 * malformed string.
 */
ucsx_status_t ucsx_uint_set_hex(ucsx_uint* v, const char* hex);

/**
 * @brief Write the minimal uppercase hexadecimal representation of @p v.
 *
 * Zero is written as "0".  The output is NUL-terminated when @p cap > 0.
 * @p out_len receives the number of digits (excluding the terminator).
 */
ucsx_status_t ucsx_uint_to_hex(
    const ucsx_uint* v,
    char* out,
    size_t cap,
    size_t* out_len
);

/** Number of hexadecimal digits, not counting leading zeros; 0 for zero. */
size_t ucsx_uint_hex_digit_count(const ucsx_uint* v);

/** Number of significant bits; 0 for zero. */
size_t ucsx_uint_bit_length(const ucsx_uint* v);

/** Most significant hexadecimal digit; 0 for zero. */
unsigned ucsx_uint_top_hex_digit(const ucsx_uint* v);

/**
 * @brief Extract up to 32 bits starting at bit @p pos (0 = least significant).
 *
 * Bits beyond the value's length read as zero.
 */
uint32_t ucsx_uint_get_bits(const ucsx_uint* v, size_t pos, unsigned count);

/**
 * @brief Compute v = (v << shift) | bits.
 *
 * @p shift must be 0..31.  When shift < 32, @p bits must fit in @p shift bits
 * (the caller's contract); when shift is 0, @p bits replaces the low 32 bits
 * by OR.
 */
ucsx_status_t ucsx_uint_shift_or(ucsx_uint* v, unsigned shift, uint32_t bits);

/** Three-way comparison: <0, 0, >0. */
int ucsx_uint_cmp(const ucsx_uint* a, const ucsx_uint* b);

/** True when @p v equals the 64-bit value @p x. */
bool ucsx_uint_equals_u64(const ucsx_uint* v, uint64_t x);

/** Convert to 64 bits; returns UCSX_ERR_OVERFLOW when it does not fit. */
ucsx_status_t ucsx_uint_to_u64(const ucsx_uint* v, uint64_t* out);

#ifdef __cplusplus
}
#endif

#endif /* UCSX_UINT_H */
