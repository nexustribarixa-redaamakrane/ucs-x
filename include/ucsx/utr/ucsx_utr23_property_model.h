#ifndef UCSX_UTR23_PROPERTY_MODEL_H
#define UCSX_UTR23_PROPERTY_MODEL_H

/**
 * @file ucsx_utr23_property_model.h
 * @brief UTR #23 Character Property Model for UCS-X.
 *
 * Describes the properties UCS-X exposes on top of the Unicode property set:
 * kind (binary, enumerated, numeric, string), whether the property is a
 * Unicode property or defined by UCS-X, and value names.
 */

#include "ucsx/ucsx_uint.h"

#ifdef __cplusplus
extern "C" {
#endif

/** Property identifier used by the UCS-X property model. */
typedef enum ucsx_property_id {
    UCSX_PROP_GENERAL_CATEGORY = 0,
    UCSX_PROP_SCRIPT,
    UCSX_PROP_BIDI_CLASS,
    UCSX_PROP_EAST_ASIAN_WIDTH,
    UCSX_PROP_COMBINING_CLASS,
    UCSX_PROP_XID_START,
    UCSX_PROP_XID_CONTINUE,
    UCSX_PROP_ID_START,
    UCSX_PROP_ID_CONTINUE,
    UCSX_PROP_DEFAULT_IGNORABLE,
    UCSX_PROP_EXTENDED_PRIVATE_USE,
    UCSX_PROP_RESERVED,
    UCSX_PROP_NONCHARACTER,
    UCSX_PROP_ASSIGNED,
    UCSX_PROP_COUNT
} ucsx_property_id_t;

/** UTR #23 property value kind. */
typedef enum ucsx_property_value_kind {
    UCSX_PROP_KIND_BINARY = 0,
    UCSX_PROP_KIND_ENUMERATED = 1,
    UCSX_PROP_KIND_NUMERIC = 2,
    UCSX_PROP_KIND_STRING = 3
} ucsx_property_value_kind_t;

/** Long property name, or NULL for an out-of-range id. */
const char* ucsx_property_name(ucsx_property_id_t id);

/** Short alias (UCD style), or NULL. */
const char* ucsx_property_short_name(ucsx_property_id_t id);

/** Value kind of a property. */
ucsx_property_value_kind_t ucsx_property_kind(ucsx_property_id_t id);

/**
 * @brief True when the property is defined by UCS-X rather than the UCD.
 *
 * Extended_Private_Use, Reserved and Assigned are UCS-X notions (Assigned
 * also has a Unicode interpretation for the base range).
 */
bool ucsx_property_is_ucsx(ucsx_property_id_t id);

/**
 * @brief Get a property value.
 *
 * Binary properties yield 0 or 1; enumerated properties yield their numeric
 * value (category, script index, bidi class, EAW, ccc).
 */
ucsx_status_t ucsx_property_get(
    ucsx_property_id_t id,
    const ucsx_uint* value,
    uint64_t* out_value
);

/** Human-readable value name, or NULL when unknown. */
const char* ucsx_property_value_name(ucsx_property_id_t id, uint64_t value);

#ifdef __cplusplus
}
#endif

#endif /* UCSX_UTR23_PROPERTY_MODEL_H */
