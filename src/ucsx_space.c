#include "ucsx/ucsx_alloc.h"
#include "ucsx/ucsx_space.h"

#include "ucsx_internal.h"


bool ucsx_internal_is_ucsm(const ucsx_uint* value, uint32_t* out_cp) {
    if (!value) return false;
    uint64_t small = 0;
    if (ucsx_uint_to_u64(value, &small) != UCSX_OK) return false;
    if (small > UCSX_UNICODE_MAX_CODE_POINT) return false;
    if (out_cp) *out_cp = (uint32_t)small;
    return true;
}

ucsx_status_t ucsx_internal_to_scalars(
    const ucsx_uint* values,
    size_t length,
    uint32_t** out
) {
    if ((!values && length > 0) || !out) return UCSX_ERR_INVALID_ARGUMENT;
    *out = NULL;
    if (length == 0) return UCSX_OK;
    if (length > SIZE_MAX / sizeof(uint32_t)) return UCSX_ERR_OVERFLOW;
    uint32_t* arr = (uint32_t*)ucsx_malloc(length * sizeof(uint32_t));
    if (!arr) return UCSX_ERR_ALLOCATION_FAILED;
    for (size_t i = 0; i < length; ++i) {
        uint32_t cp = 0;
        arr[i] = ucsx_internal_is_ucsm(&values[i], &cp) ? cp : 0x0041u;
    }
    *out = arr;
    return UCSX_OK;
}

const char* ucsx_status_string(ucsx_status_t status) {
    switch (status) {
        case UCSX_OK:                      return "ok";
        case UCSX_ERR_INVALID_ARGUMENT:     return "invalid argument";
        case UCSX_ERR_BUFFER_TOO_SMALL:     return "buffer too small";
        case UCSX_ERR_INVALID_SEQUENCE:     return "invalid code sequence";
        case UCSX_ERR_INCOMPLETE_SEQUENCE:  return "incomplete code sequence";
        case UCSX_ERR_OUT_OF_RANGE:         return "value out of range for character space";
        case UCSX_ERR_SURROGATE:            return "surrogate code point is not a scalar value";
        case UCSX_ERR_LIMIT_EXCEEDED:       return "value exceeds the declared maxNUD limit";
        case UCSX_ERR_OVERFLOW:             return "numeric overflow";
        case UCSX_ERR_ALLOCATION_FAILED:    return "memory allocation failed";
        case UCSX_ERR_INTERNAL:            return "internal error";
        case UCSX_ERR_UNSUPPORTED:         return "unsupported operation";
        case UCSX_ERR_NOT_FOUND:          return "not found";
        case UCSX_ERR_POLICY_VIOLATION:   return "operation violates the UCS-X Stability Policy";
        default:                           return "unknown status";
    }
}

const char* ucsx_space_name(ucsx_space_t space) {
    switch (space) {
        case UCSX_SPACE_M:        return "UCS-M";
        case UCSX_SPACE_G:        return "UCS-G";
        case UCSX_SPACE_E:        return "UCS-E";
        case UCSX_SPACE_INFINITY: return "UCS-\xE2\x88\x9E";
        default:                  return "UCS-?";
    }
}

bool ucsx_space_is_finite(ucsx_space_t space) {
    return space != UCSX_SPACE_INFINITY;
}

bool ucsx_space_max_u64(ucsx_space_t space, uint64_t* out_max) {
    uint64_t max = 0;
    bool finite = true;
    switch (space) {
        case UCSX_SPACE_M: max = UCSX_UNICODE_MAX_CODE_POINT; break;
        case UCSX_SPACE_G: max = UCSX_UCS_G_MAX; break;
        case UCSX_SPACE_E: max = UCSX_UCS_E_MAX; break;
        case UCSX_SPACE_INFINITY: finite = false; break;
        default: finite = false; break;
    }
    if (finite && out_max) {
        *out_max = max;
    }
    return finite;
}

size_t ucsx_space_max_nud(ucsx_space_t space) {
    switch (space) {
        case UCSX_SPACE_M: return 6;
        case UCSX_SPACE_G: return 8;
        case UCSX_SPACE_E: return 16;
        case UCSX_SPACE_INFINITY: return 0;
        default: return 0;
    }
}

bool ucsx_space_contains_u64(ucsx_space_t space, uint64_t cp) {
    uint64_t max = 0;
    if (!ucsx_space_max_u64(space, &max)) {
        return true; /* UCS-∞ */
    }
    return cp <= max;
}

ucsx_status_t ucsx_space_validate_u64(ucsx_space_t space, uint64_t cp) {
    if (ucsx_is_surrogate_u64(cp)) {
        return UCSX_ERR_SURROGATE;
    }
    if (!ucsx_space_contains_u64(space, cp)) {
        return UCSX_ERR_OUT_OF_RANGE;
    }
    return UCSX_OK;
}

ucsx_status_t ucsx_space_validate(ucsx_space_t space, const ucsx_uint* value) {
    if (!value) return UCSX_ERR_INVALID_ARGUMENT;
    uint64_t small = 0;
    ucsx_status_t st = ucsx_uint_to_u64(value, &small);
    if (st == UCSX_OK) {
        return ucsx_space_validate_u64(space, small);
    }
    if (st != UCSX_ERR_OVERFLOW) {
        return st;
    }
    /* Does not fit 64 bits, so it is beyond U+D800..DFFF and beyond every
       finite maximum. */
    if (space != UCSX_SPACE_INFINITY) {
        return UCSX_ERR_OUT_OF_RANGE;
    }
    return UCSX_OK;
}

ucsx_status_t ucsx_nud_limit_check(const ucsx_uint* value, size_t max_nud) {
    if (!value) return UCSX_ERR_INVALID_ARGUMENT;
    if (max_nud == 0) return UCSX_OK;
    size_t nud = ucsx_uint_hex_digit_count(value);
    if (nud < max_nud) return UCSX_OK;
    if (nud > max_nud) return UCSX_ERR_LIMIT_EXCEEDED;
    return (ucsx_uint_top_hex_digit(value) <= 7) ? UCSX_OK : UCSX_ERR_LIMIT_EXCEEDED;
}

ucsx_status_t ucsx_space_validate_limited(
    ucsx_space_t space,
    const ucsx_uint* value,
    size_t max_nud
) {
    ucsx_status_t st = ucsx_space_validate(space, value);
    if (st != UCSX_OK) return st;
    if (space == UCSX_SPACE_INFINITY) {
        return ucsx_nud_limit_check(value, max_nud);
    }
    return UCSX_OK;
}

ucsx_assignment_t ucsx_assignment_of(const ucsx_uint* value) {
    if (!value) return UCSX_ASSIGNMENT_RESERVED;
    uint64_t small = 0;
    if (ucsx_uint_to_u64(value, &small) == UCSX_OK &&
        small <= UCSX_UNICODE_MAX_CODE_POINT) {
        return UCSX_ASSIGNMENT_UNICODE;
    }
    unsigned top = ucsx_uint_top_hex_digit(value);
    return (top == 1 || top == 0xE || top == 0xF)
               ? UCSX_ASSIGNMENT_EXTENDED_PRIVATE_USE
               : UCSX_ASSIGNMENT_RESERVED;
}

bool ucsx_is_noncharacter(const ucsx_uint* value) {
    if (!value) return false;
    uint64_t small = 0;
    if (ucsx_uint_to_u64(value, &small) != UCSX_OK) {
        return false; /* No noncharacters are defined beyond U+10FFFF. */
    }
    if (small > UCSX_UNICODE_MAX_CODE_POINT) {
        return false;
    }
    if (small >= 0xFDD0 && small <= 0xFDEF) {
        return true;
    }
    return (small & 0xFFFFu) == 0xFFFEu || (small & 0xFFFFu) == 0xFFFFu;
}
