#ifndef UCSX_TYPES_H
#define UCSX_TYPES_H

/**
 * @file ucsx_types.h
 * @brief Fundamental types and status codes of the UCS-X implementation.
 *
 * UCS-X (Extended Unicode) is an extension of the Universal Character Set
 * implemented on top of the Unicodoid SDK.  This header is independent of the
 * SDK so that the UCS-X core can be used without the codec layer.
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** Status codes returned by the UCS-X library. */
typedef enum ucsx_status {
    UCSX_OK                        = 0,
    UCSX_ERR_INVALID_ARGUMENT      = -1,
    UCSX_ERR_BUFFER_TOO_SMALL      = -2,
    UCSX_ERR_INVALID_SEQUENCE      = -3,
    UCSX_ERR_INCOMPLETE_SEQUENCE   = -4,
    UCSX_ERR_OUT_OF_RANGE          = -5,
    UCSX_ERR_SURROGATE             = -6,
    UCSX_ERR_LIMIT_EXCEEDED        = -7,
    UCSX_ERR_OVERFLOW              = -8,
    UCSX_ERR_ALLOCATION_FAILED     = -9,
    UCSX_ERR_INTERNAL              = -10,
    UCSX_ERR_UNSUPPORTED           = -11,
    UCSX_ERR_NOT_FOUND             = -12,
    UCSX_ERR_POLICY_VIOLATION      = -13
} ucsx_status_t;

/** Stable human-readable name for a status code. */
const char* ucsx_status_string(ucsx_status_t status);

/** UCS-M (conventional Unicode) limits, from Unicode 18.0.0. */
#define UCSX_UNICODE_MAX_CODE_POINT  ((uint32_t)0x0010FFFFu)
#define UCSX_UNICODE_REPLACEMENT    ((uint32_t)0x0000FFFDu)

/** Surrogate code points: never scalar values. */
#define UCSX_SURROGATE_FIRST        ((uint32_t)0x0000D800u)
#define UCSX_SURROGATE_LAST         ((uint32_t)0x0000DFFFu)

/** Maximum code points of the finite UCS-X spaces. */
#define UCSX_UCS_G_MAX             ((uint64_t)0x7FFFFFFFull)
#define UCSX_UCS_E_MAX             ((uint64_t)0x7FFFFFFFFFFFFFFFull)

/** True when @p cp is a surrogate code point. */
static inline bool ucsx_is_surrogate_u64(uint64_t cp) {
    return cp >= UCSX_SURROGATE_FIRST && cp <= UCSX_SURROGATE_LAST;
}

/** True when @p cp is a scalar value of an unbounded space (not a surrogate). */
static inline bool ucsx_is_scalar_u64(uint64_t cp) {
    return !ucsx_is_surrogate_u64(cp);
}

#ifdef __cplusplus
}
#endif

#endif /* UCSX_TYPES_H */
