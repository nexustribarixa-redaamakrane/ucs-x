#ifndef UCSX_SPACE_H
#define UCSX_SPACE_H

/**
 * @file ucsx_space.h
 * @brief The four UCS-X character-space models.
 *
 * UCS-M is conventional Unicode.  UCS-G, UCS-E and UCS-∞ are the nested
 * extensions.  All four exclude the surrogate code points from their scalar
 * values.
 */

#include "ucsx_types.h"
#include "ucsx_uint.h"

#ifdef __cplusplus
extern "C" {
#endif

/** Character-space models, from smallest to largest. */
typedef enum ucsx_space {
    UCSX_SPACE_M        = 0, /**< UCS-M:  U+0000..U+10FFFF (Unicode) */
    UCSX_SPACE_G        = 1, /**< UCS-G:  U+0000..U+7FFFFFFF */
    UCSX_SPACE_E        = 2, /**< UCS-E:  U+0000..U+7FFFFFFFFFFFFFFF */
    UCSX_SPACE_INFINITY = 3  /**< UCS-∞:  all nonnegative integers */
} ucsx_space_t;

/** Display name ("UCS-M", "UCS-G", "UCS-E", "UCS-∞"). */
const char* ucsx_space_name(ucsx_space_t space);

/** True for UCS-M, UCS-G and UCS-E. */
bool ucsx_space_is_finite(ucsx_space_t space);

/**
 * @brief Maximum code point of a finite space.
 *
 * @return false for UCS-∞ (no maximum exists).
 */
bool ucsx_space_max_u64(ucsx_space_t space, uint64_t* out_max);

/** Conventional maxNUD of a space: 6, 8, 16, or 0 for UCS-∞. */
size_t ucsx_space_max_nud(ucsx_space_t space);

/**
 * @brief True when @p cp is within the space's numeric range.
 *
 * This does not exclude surrogates; use ucsx_space_validate_u64() for that.
 */
bool ucsx_space_contains_u64(ucsx_space_t space, uint64_t cp);

/**
 * @brief Validate a code point as a scalar value of @p space.
 *
 * @return UCSX_OK, UCSX_ERR_SURROGATE, or UCSX_ERR_OUT_OF_RANGE.
 */
ucsx_status_t ucsx_space_validate_u64(ucsx_space_t space, uint64_t cp);

/** Validate an arbitrary-precision value as a scalar value of @p space. */
ucsx_status_t ucsx_space_validate(ucsx_space_t space, const ucsx_uint* value);

/**
 * @brief Apply a UCS-∞ maxNUD limit (declared conformance limit).
 *
 * A value is allowed when its NUD is below @p max_nud, or equal to it with a
 * most-significant hexadecimal digit of 1..7.  @p max_nud == 0 means no limit.
 * The limit applies only to UCS-∞; finite spaces use their own maximum.
 */
ucsx_status_t ucsx_nud_limit_check(const ucsx_uint* value, size_t max_nud);

/** Validate a space/maxNUD combination and a value together. */
ucsx_status_t ucsx_space_validate_limited(
    ucsx_space_t space,
    const ucsx_uint* value,
    size_t max_nud
);

/** Code-point assignment class of section 4 of the specification. */
typedef enum ucsx_assignment {
    UCSX_ASSIGNMENT_UNICODE             = 0, /**< ≤ U+10FFFF */
    UCSX_ASSIGNMENT_EXTENDED_PRIVATE_USE = 1, /**< > U+10FFFF, top digit 1/E/F */
    UCSX_ASSIGNMENT_RESERVED            = 2  /**< > U+10FFFF, other top digit */
} ucsx_assignment_t;

/** Assignment class of a value. */
ucsx_assignment_t ucsx_assignment_of(const ucsx_uint* value);

/** True for code points that end FFFE/FFFF or are FDD0..FDEF (≤ U+10FFFF). */
bool ucsx_is_noncharacter(const ucsx_uint* value);

#ifdef __cplusplus
}
#endif

#endif /* UCSX_SPACE_H */
