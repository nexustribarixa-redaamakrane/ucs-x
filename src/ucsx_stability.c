#include "ucsx/ucsx_alloc.h"
#include "ucsx/ucsx_stability.h"

#include <string.h>

const char* ucsx_stability_class_name(ucsx_stability_class_t cls) {
    switch (cls) {
        case UCSX_STABILITY_UNICODE: return "Unicode";
        case UCSX_STABILITY_EXTENDED_PRIVATE_USE: return "Extended_Private_Use";
        case UCSX_STABILITY_EXTENDED_ASSIGNED: return "Extended_Assigned";
        case UCSX_STABILITY_RESERVED: return "Reserved";
        case UCSX_STABILITY_SURROGATE: return "Surrogate";
        default: return "Unknown";
    }
}

const char* ucsx_stability_level_name(ucsx_stability_level_t level) {
    switch (level) {
        case UCSX_STABILITY_IMMUTABLE: return "Immutable";
        case UCSX_STABILITY_STABLE: return "Stable";
        case UCSX_STABILITY_PROVISIONAL: return "Provisional";
        case UCSX_STABILITY_UNSTABLE: return "Unstable";
        case UCSX_STABILITY_NOT_APPLICABLE: return "Not_Applicable";
        default: return "Unknown";
    }
}

ucsx_stability_class_t ucsx_stability_class_of(const ucsx_uint* value) {
    if (!value) return UCSX_STABILITY_RESERVED;
    uint64_t small = 0;
    if (ucsx_uint_to_u64(value, &small) == UCSX_OK) {
        if (ucsx_is_surrogate_u64(small)) return UCSX_STABILITY_SURROGATE;
        if (small <= UCSX_UNICODE_MAX_CODE_POINT) return UCSX_STABILITY_UNICODE;
    }
    switch (ucsx_assignment_of(value)) {
        case UCSX_ASSIGNMENT_EXTENDED_PRIVATE_USE:
            return UCSX_STABILITY_EXTENDED_PRIVATE_USE;
        case UCSX_ASSIGNMENT_RESERVED:
            return UCSX_STABILITY_RESERVED;
        default:
            return UCSX_STABILITY_UNICODE;
    }
}

bool ucsx_stability_is_permanent(const ucsx_uint* value) {
    return ucsx_stability_class_of(value) != UCSX_STABILITY_RESERVED;
}

ucsx_stability_level_t ucsx_stability_level_of(ucsx_property_id_t property) {
    switch (property) {
        case UCSX_PROP_GENERAL_CATEGORY: return UCSX_STABILITY_IMMUTABLE;
        case UCSX_PROP_SCRIPT: return UCSX_STABILITY_STABLE;
        case UCSX_PROP_BIDI_CLASS: return UCSX_STABILITY_STABLE;
        case UCSX_PROP_EAST_ASIAN_WIDTH: return UCSX_STABILITY_STABLE;
        case UCSX_PROP_COMBINING_CLASS: return UCSX_STABILITY_IMMUTABLE;
        case UCSX_PROP_XID_START:
        case UCSX_PROP_XID_CONTINUE:
        case UCSX_PROP_ID_START:
        case UCSX_PROP_ID_CONTINUE: return UCSX_STABILITY_STABLE;
        case UCSX_PROP_DEFAULT_IGNORABLE: return UCSX_STABILITY_STABLE;
        case UCSX_PROP_EXTENDED_PRIVATE_USE: return UCSX_STABILITY_IMMUTABLE;
        case UCSX_PROP_RESERVED: return UCSX_STABILITY_PROVISIONAL;
        case UCSX_PROP_NONCHARACTER: return UCSX_STABILITY_IMMUTABLE;
        case UCSX_PROP_ASSIGNED: return UCSX_STABILITY_IMMUTABLE;
        default: return UCSX_STABILITY_NOT_APPLICABLE;
    }
}

bool ucsx_stability_transition_allowed(
    ucsx_stability_class_t from,
    ucsx_stability_class_t to
) {
    if (from == to) return true;
    switch (from) {
        case UCSX_STABILITY_RESERVED:
            return to == UCSX_STABILITY_EXTENDED_PRIVATE_USE ||
                   to == UCSX_STABILITY_EXTENDED_ASSIGNED;
        case UCSX_STABILITY_UNICODE:
        case UCSX_STABILITY_EXTENDED_PRIVATE_USE:
        case UCSX_STABILITY_EXTENDED_ASSIGNED:
        case UCSX_STABILITY_SURROGATE:
        default:
            return false;
    }
}

bool ucsx_stability_max_nud_allows(size_t old_limit, size_t new_limit) {
    if (new_limit == 0) return true;   /* dropping the declaration never shrinks */
    if (old_limit == 0) return false;  /* unbounded -> bounded is a reduction */
    return new_limit >= old_limit;
}

/* ---- Assignment registry ----------------------------------------------- */

ucsx_status_t ucsx_stability_registry_init(ucsx_stability_registry_t* registry) {
    if (!registry) return UCSX_ERR_INVALID_ARGUMENT;
    registry->entries = NULL;
    registry->count = 0;
    registry->capacity = 0;
    return UCSX_OK;
}

void ucsx_stability_registry_free(ucsx_stability_registry_t* registry) {
    if (!registry) return;
    for (size_t i = 0; i < registry->count; ++i) {
        ucsx_uint_free(&registry->entries[i].value);
    }
    ucsx_free(registry->entries);
    registry->entries = NULL;
    registry->count = 0;
    registry->capacity = 0;
}

static ucsx_stability_entry_t* ucsx_stability_find(
    ucsx_stability_registry_t* registry,
    const ucsx_uint* value
) {
    for (size_t i = 0; i < registry->count; ++i) {
        if (ucsx_uint_cmp(&registry->entries[i].value, value) == 0) {
            return &registry->entries[i];
        }
    }
    return NULL;
}

static ucsx_status_t ucsx_stability_reserve(ucsx_stability_registry_t* registry, size_t needed) {
    if (needed <= registry->capacity) return UCSX_OK;
    size_t capacity = registry->capacity ? registry->capacity : 8;
    while (capacity < needed) {
        if (capacity > SIZE_MAX / 2) { capacity = needed; break; }
        capacity *= 2;
    }
    if (capacity > SIZE_MAX / sizeof(ucsx_stability_entry_t)) return UCSX_ERR_OVERFLOW;
    ucsx_stability_entry_t* grown = (ucsx_stability_entry_t*)ucsx_realloc(
        registry->entries, capacity * sizeof(ucsx_stability_entry_t));
    if (!grown) return UCSX_ERR_ALLOCATION_FAILED;
    registry->entries = grown;
    registry->capacity = capacity;
    return UCSX_OK;
}

bool ucsx_stability_registry_lookup(
    const ucsx_stability_registry_t* registry,
    const ucsx_uint* value,
    ucsx_stability_class_t* out_class
) {
    if (!registry || !value) return false;
    for (size_t i = 0; i < registry->count; ++i) {
        if (ucsx_uint_cmp(&registry->entries[i].value, value) == 0) {
            if (out_class) *out_class = registry->entries[i].assigned;
            return true;
        }
    }
    return false;
}

ucsx_status_t ucsx_stability_registry_assign(
    ucsx_stability_registry_t* registry,
    const ucsx_uint* value,
    ucsx_stability_class_t new_class
) {
    if (!registry || !value) return UCSX_ERR_INVALID_ARGUMENT;
    if ((int)new_class < 0 || new_class > UCSX_STABILITY_SURROGATE) {
        return UCSX_ERR_INVALID_ARGUMENT;
    }

    ucsx_stability_class_t baseline = ucsx_stability_class_of(value);
    /* UCS-M and surrogates are outside UCS-X's assignment authority. */
    if (baseline == UCSX_STABILITY_UNICODE || baseline == UCSX_STABILITY_SURROGATE) {
        return UCSX_ERR_POLICY_VIOLATION;
    }

    ucsx_stability_entry_t* entry = ucsx_stability_find(registry, value);
    ucsx_stability_class_t current = entry ? entry->assigned : baseline;
    if (entry && current == new_class) return UCSX_OK;
    if (!ucsx_stability_transition_allowed(current, new_class)) {
        return UCSX_ERR_POLICY_VIOLATION;
    }
    if (entry) {
        entry->assigned = new_class;
        return UCSX_OK;
    }

    ucsx_status_t st = ucsx_stability_reserve(registry, registry->count + 1);
    if (st != UCSX_OK) return st;
    ucsx_stability_entry_t* slot = &registry->entries[registry->count];
    ucsx_uint_init(&slot->value);
    st = ucsx_uint_copy(&slot->value, value);
    if (st != UCSX_OK) {
        ucsx_uint_free(&slot->value);
        return st;
    }
    slot->assigned = new_class;
    ++registry->count;
    return UCSX_OK;
}
