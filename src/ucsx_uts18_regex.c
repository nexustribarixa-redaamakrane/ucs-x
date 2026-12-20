#include "ucsx/uts/ucsx_uts18_regex.h"

#include "ucsx_internal.h"
#include "ucsx/uax/ucsx_uax44_ucd.h"

#include <string.h>

size_t ucsx_uts18_property_escape_length(const char* pattern) {
    return unicodoid_uts18_property_escape_length(pattern);
}

bool ucsx_uts18_is_valid_escape(const char* pattern) {
    return unicodoid_uts18_is_valid_escape(pattern);
}

/* Evaluate a (non-negated) property name for an extended code point. */
static int ucsx_match_extended(const char* name, const ucsx_character_info_t* info) {
    /* UCS-X-defined properties first: the SDK does not know them. */
    if (strcmp(name, "Extended_Private_Use") == 0 || strcmp(name, "ExtPUA") == 0) {
        return info->is_extended_private_use ? UNICODOID_UTS18_BINARY : UNICODOID_UTS18_NONE;
    }
    if (strcmp(name, "Reserved") == 0) {
        return info->is_reserved ? UNICODOID_UTS18_BINARY : UNICODOID_UTS18_NONE;
    }
    if (strcmp(name, "Assigned") == 0) {
        return info->is_assigned ? UNICODOID_UTS18_BINARY : UNICODOID_UTS18_NONE;
    }
    if (strcmp(name, "Any") == 0) return UNICODOID_UTS18_BINARY;
    if (strcmp(name, "ASCII") == 0) return UNICODOID_UTS18_NONE;

    /* General_Category of an extended value: Co (private) or Cn (reserved). */
    if (info->is_extended_private_use) {
        if (strcmp(name, "Co") == 0 || strcmp(name, "Private_Use") == 0) {
            return UNICODOID_UTS18_GENERAL_CATEGORY;
        }
        if (strcmp(name, "Cn") == 0 || strcmp(name, "Unassigned") == 0) {
            return UNICODOID_UTS18_NONE;
        }
    } else {
        if (strcmp(name, "Cn") == 0 || strcmp(name, "Unassigned") == 0) {
            return UNICODOID_UTS18_GENERAL_CATEGORY;
        }
        if (strcmp(name, "Co") == 0 || strcmp(name, "Private_Use") == 0) {
            return UNICODOID_UTS18_NONE;
        }
    }

    if (strcmp(name, "Unknown") == 0 || strcmp(name, "Zzzz") == 0) {
        return UNICODOID_UTS18_SCRIPT;
    }
    if (strcmp(name, "N") == 0 || strcmp(name, "Neutral") == 0) {
        return UNICODOID_UTS18_EAW;
    }

    /* Is the name known to the SDK at all?  Evaluate it against a base scalar. */
    char probe[80];
    size_t name_len = strlen(name);
    if (name_len + 5 >= sizeof probe) return UNICODOID_UTS18_INVALID;
    probe[0] = '\\';
    probe[1] = 'p';
    probe[2] = '{';
    memcpy(probe + 3, name, name_len);
    probe[3 + name_len] = '}';
    probe[4 + name_len] = '\0';
    int base = unicodoid_uts18_property_match(probe, 0x41);
    if (base == UNICODOID_UTS18_INVALID) return UNICODOID_UTS18_INVALID;

    /* Every other property has its Unicode default on an extended value. */
    return UNICODOID_UTS18_NONE;
}

ucsx_status_t ucsx_uts18_property_match(
    const char* pattern,
    const ucsx_uint* value,
    ucsx_property_escape_result_t* out
) {
    if (!pattern || !value || !out) return UCSX_ERR_INVALID_ARGUMENT;
    out->kind = UNICODOID_UTS18_NONE;
    out->matched = false;

    if (!unicodoid_uts18_is_valid_escape(pattern)) {
        out->kind = UNICODOID_UTS18_INVALID;
        return UCSX_OK;
    }

    uint32_t cp = 0;
    if (ucsx_internal_is_ucsm(value, &cp)) {
        int kind = unicodoid_uts18_property_match(pattern, cp);
        out->kind = kind;
        out->matched = kind != UNICODOID_UTS18_NONE && kind != UNICODOID_UTS18_INVALID;
        return UCSX_OK;
    }

    bool negated = pattern[1] == 'P';
    const char* start = pattern + 3;
    const char* close = strchr(start, '}');
    if (!close || close == start) {
        out->kind = UNICODOID_UTS18_INVALID;
        return UCSX_OK;
    }
    char name[64];
    size_t n = (size_t)(close - start);
    if (n >= sizeof name) {
        out->kind = UNICODOID_UTS18_INVALID;
        return UCSX_OK;
    }
    memcpy(name, start, n);
    name[n] = '\0';

    ucsx_character_info_t info;
    ucsx_status_t st = ucsx_uax44_character_info(value, &info);
    if (st != UCSX_OK) return st;

    int kind = ucsx_match_extended(name, &info);
    if (kind == UNICODOID_UTS18_INVALID) {
        out->kind = UNICODOID_UTS18_INVALID;
        return UCSX_OK;
    }
    bool member = kind != UNICODOID_UTS18_NONE;
    if (negated) {
        /* Same convention as the SDK: a negated escape reports BINARY. */
        out->matched = !member;
        out->kind = out->matched ? UNICODOID_UTS18_BINARY : UNICODOID_UTS18_NONE;
    } else {
        out->matched = member;
        out->kind = kind;
    }
    return UCSX_OK;
}
