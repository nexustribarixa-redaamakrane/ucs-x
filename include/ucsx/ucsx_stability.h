#ifndef UCSX_STABILITY_H
#define UCSX_STABILITY_H

/**
 * @file ucsx_stability.h
 * @brief The UCS-X Stability Policy (UCXS-SP).
 *
 * The UCS-X analog of Unicode's Character Encoding Stability Policies,
 * adapted to the four-space architecture of UCS-X:
 *
 *   P1  Numeric permanence: a code point is never renumbered.
 *   P2  UCS-M identity: Unicode characters are never reassigned by UCS-X.
 *   P3  Assigned code points are never reassigned or removed.
 *   P4  Extended_Private_Use is permanent; standards never assign there.
 *   P5  Reserved code points may be assigned once, never unassigned.
 *   P6  No noncharacters are added beyond U+10FFFF.
 *   P7  Encoding forms are stable: existing well-formed codes stay valid.
 *   P8  Space maxima and declared maxNUD never shrink.
 *   P9  Surrogate code points are never scalar values.
 *   P10 Previously ill-formed codes are never reinterpreted.
 *   P11 Implementation capacity is not character-space stability.
 *
 * This module makes the policy executable: it classifies values, maps
 * properties to stability levels, checks assignment transitions, and keeps an
 * assignment registry that refuses policy-violating changes.
 */

#include "ucsx/ucsx_space.h"
#include "ucsx/utr/ucsx_utr23_property_model.h"

#ifdef __cplusplus
extern "C" {
#endif

/** Assignment class of a code point under the policy. */
typedef enum ucsx_stability_class {
    UCSX_STABILITY_UNICODE              = 0, /**< Assigned by Unicode (≤ U+10FFFF) */
    UCSX_STABILITY_EXTENDED_PRIVATE_USE  = 1, /**< UCS-X extended private use */
    UCSX_STABILITY_EXTENDED_ASSIGNED     = 2, /**< Assigned by a standards body beyond UCS-M */
    UCSX_STABILITY_RESERVED             = 3, /**< Reserved, may be assigned later */
    UCSX_STABILITY_SURROGATE            = 4  /**< Never a scalar value */
} ucsx_stability_class_t;

/** Per-property stability levels, following Unicode's vocabulary. */
typedef enum ucsx_stability_level {
    UCSX_STABILITY_IMMUTABLE      = 0, /**< Can never change */
    UCSX_STABILITY_STABLE         = 1, /**< Changes only by a versioned data revision */
    UCSX_STABILITY_PROVISIONAL    = 2, /**< May be assigned or refined */
    UCSX_STABILITY_UNSTABLE       = 3, /**< May change between versions */
    UCSX_STABILITY_NOT_APPLICABLE = 4  /**< No stability guarantee is meaningful */
} ucsx_stability_level_t;

/** Human-readable class name. */
const char* ucsx_stability_class_name(ucsx_stability_class_t cls);

/** Human-readable level name. */
const char* ucsx_stability_level_name(ucsx_stability_level_t level);

/**
 * @brief Assignment class of a value.
 *
 * Surrogates are UCSX_STABILITY_SURROGATE in every space; conventional
 * characters are UCSX_STABILITY_UNICODE; extended values are private use or
 * reserved by the assignment rule.
 */
ucsx_stability_class_t ucsx_stability_class_of(const ucsx_uint* value);

/**
 * @brief True when the value's class can never change.
 *
 * Unicode assignments, extended private use and surrogates are permanent.
 * Reserved code points are permanent *positions* but may be assigned later.
 */
bool ucsx_stability_is_permanent(const ucsx_uint* value);

/** Stability level of a UCS-X property. */
ucsx_stability_level_t ucsx_stability_level_of(ucsx_property_id_t property);

/** True when a class transition is permitted by the policy. */
bool ucsx_stability_transition_allowed(
    ucsx_stability_class_t from,
    ucsx_stability_class_t to
);

/**
 * @brief True when a process may change its declared maxNUD.
 *
 * Limits may be dropped (0 = undedclared) or raised, never lowered:
 * a 32-digit limit may become 64 or 0, but 64 may not become 32.
 */
bool ucsx_stability_max_nud_allows(size_t old_limit, size_t new_limit);

/* ---- Assignment registry ----------------------------------------------- */

/** One recorded assignment. */
typedef struct ucsx_stability_entry {
    ucsx_uint value;
    ucsx_stability_class_t assigned;
} ucsx_stability_entry_t;

/** Registry of assignments, enforcing P3/P5. */
typedef struct ucsx_stability_registry {
    ucsx_stability_entry_t* entries;
    size_t count;
    size_t capacity;
} ucsx_stability_registry_t;

/** Initialize an empty registry. */
ucsx_status_t ucsx_stability_registry_init(ucsx_stability_registry_t* registry);

/** Release the registry and every stored value. */
void ucsx_stability_registry_free(ucsx_stability_registry_t* registry);

/**
 * @brief Look up a recorded assignment.
 *
 * @return true when the value is recorded (and *out_class is set).
 */
bool ucsx_stability_registry_lookup(
    const ucsx_stability_registry_t* registry,
    const ucsx_uint* value,
    ucsx_stability_class_t* out_class
);

/**
 * @brief Record an assignment, enforcing the policy.
 *
 * UCS-M and surrogate values are outside UCS-X's assignment authority and
 * yield UCSX_ERR_POLICY_VIOLATION.  A reserved position may be assigned
 * (private use or standards assignment) once; an assigned position can never
 * change class.  Repeating the same assignment is a no-op.
 */
ucsx_status_t ucsx_stability_registry_assign(
    ucsx_stability_registry_t* registry,
    const ucsx_uint* value,
    ucsx_stability_class_t new_class
);

#ifdef __cplusplus
}
#endif

#endif /* UCSX_STABILITY_H */
