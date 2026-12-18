#ifndef UCSX_UTS18_REGEX_H
#define UCSX_UTS18_REGEX_H

/**
 * @file ucsx_uts18_regex.h
 * @brief UTS #18 Unicode Regular Expressions for UCS-X.
 *
 * Property escapes (\p{...}, \P{...}) are evaluated against UCS-X values.
 * UCS-M values use the SDK's UCD-backed evaluator.  Extended values evaluate
 * the UCS-X defaults: General_Category Co/Cn, Script Unknown, Bidi_Class L,
 * East_Asian_Width N, plus the UCS-X properties Extended_Private_Use,
 * Reserved and Assigned.
 */

#include "ucsx/ucsx_uint.h"

#include "unicodoid/uts/uts18_regex.h"

#ifdef __cplusplus
extern "C" {
#endif

/** Result of evaluating one property escape against one value. */
typedef struct ucsx_property_escape_result {
    int kind;      /**< unicodoid_uts18_match_t value */
    bool matched;  /**< True when the value is a member of the set */
} ucsx_property_escape_result_t;

/** Length in bytes of the escape at @p pattern, or 0. */
size_t ucsx_uts18_property_escape_length(const char* pattern);

/** True when @p pattern is a syntactically valid property escape. */
bool ucsx_uts18_is_valid_escape(const char* pattern);

/**
 * @brief Evaluate a property escape against a UCS-X value.
 *
 * @return UCSX_OK on evaluation (including non-membership), or
 *         UCSX_ERR_INVALID_ARGUMENT for a malformed/non-escape pattern.
 *         Unknown property names yield kind = UNICODOID_UTS18_INVALID.
 */
ucsx_status_t ucsx_uts18_property_match(
    const char* pattern,
    const ucsx_uint* value,
    ucsx_property_escape_result_t* out
);

#ifdef __cplusplus
}
#endif

#endif /* UCSX_UTS18_REGEX_H */
