#include "ucsx/uax/ucsx_uax44_ucd.h"
#include "ucsx/uax/ucsx_uax24_script.h"
#include "ucsx/utr/ucsx_utr23_property_model.h"

#include "ucsx_internal.h"

#include "unicodoid/uax/uax9_bidi.h"
#include "unicodoid/uax/uax24_script_property.h"
#include "unicodoid/uax/uax31_identifiers.h"
#include "unicodoid/uax/uax44_ucd.h"
#include "unicodoid/unicodoid_properties.h"
#include "unicodoid/unicodoid_ucd.h"
#include "unicodoid/uts/uts39_security.h"

#include <string.h>

/* True when the value lies inside UCS-M (so it fits a Unicode scalar API). */
static bool ucsx_ucsm_value(const ucsx_uint* value, uint32_t* out_cp) {
    return ucsx_internal_is_ucsm(value, out_cp);
}

const char* ucsx_uax44_unicode_version(void) {
    return unicodoid_uax44_version();
}

ucsx_status_t ucsx_uax44_character_info(const ucsx_uint* value, ucsx_character_info_t* out) {
    if (!value || !out) return UCSX_ERR_INVALID_ARGUMENT;
    memset(out, 0, sizeof *out);

    uint32_t cp = 0;
    if (ucsx_ucsm_value(value, &cp)) {
        out->in_ucs_m = true;
        out->is_scalar = !ucsx_is_surrogate_u64(cp);
        out->general_category = unicodoid_unicode_general_category(cp);
        out->script = unicodoid_uax24_script(cp);
        out->bidi_class = unicodoid_uax9_bidi_class(cp);
        out->ea_width = unicodoid_unicode_ea_width(cp);
        out->combining_class = (uint8_t)unicodoid_unicode_combining_class(cp);
        out->xid_start = unicodoid_uax31_is_xid_start(cp);
        out->xid_continue = unicodoid_uax31_is_xid_continue(cp);
        out->id_start = unicodoid_uax31_is_id_start(cp);
        out->id_continue = unicodoid_uax31_is_id_continue(cp);
        out->default_ignorable = unicodoid_uts39_is_default_ignorable(cp);
        out->block_name = unicodoid_uax44_block_name(cp);
        out->is_private_use = out->general_category == UNICODOID_CAT_PRIVATE_USE;
        out->is_noncharacter = ucsx_is_noncharacter(value);
        out->is_assigned = out->is_scalar &&
                           out->general_category != UNICODOID_CAT_UNASSIGNED;
        return UCSX_OK;
    }

    /* Extended code point: UCS-X defaults (see the header). */
    ucsx_assignment_t assignment = ucsx_assignment_of(value);
    out->in_ucs_m = false;
    out->is_scalar = true;
    out->is_extended_private_use = assignment == UCSX_ASSIGNMENT_EXTENDED_PRIVATE_USE;
    out->is_reserved = assignment == UCSX_ASSIGNMENT_RESERVED;
    out->is_assigned = out->is_extended_private_use;
    out->general_category = out->is_extended_private_use ? UNICODOID_CAT_PRIVATE_USE
                                                        : UNICODOID_CAT_UNASSIGNED;
    out->script = 0; /* Unknown */
    out->bidi_class = (uint8_t)UNICODOID_BIDI_L;
    out->ea_width = UNICODOID_EA_NEUTRAL;
    out->combining_class = 0;
    out->block_name = NULL;
    return UCSX_OK;
}

unicodoid_category_t ucsx_uax44_general_category(const ucsx_uint* value) {
    ucsx_character_info_t info;
    if (ucsx_uax44_character_info(value, &info) != UCSX_OK) return UNICODOID_CAT_UNASSIGNED;
    return info.general_category;
}

bool ucsx_uax44_is_noncharacter(const ucsx_uint* value) {
    return value != NULL && ucsx_is_noncharacter(value);
}

const char* ucsx_uax44_block_name(const ucsx_uint* value) {
    ucsx_character_info_t info;
    if (ucsx_uax44_character_info(value, &info) != UCSX_OK) return NULL;
    return info.block_name;
}

uint16_t ucsx_uax24_script(const ucsx_uint* value) {
    if (!value) return 0;
    uint32_t cp = 0;
    if (ucsx_ucsm_value(value, &cp)) return unicodoid_uax24_script(cp);
    return 0; /* Unknown for extended values */
}

const char* ucsx_uax24_script_name(const ucsx_uint* value) {
    uint16_t script = ucsx_uax24_script(value);
    if (script == 0) return "Zzzz";
    const char* name = unicodoid_uax24_script_name(script);
    return name ? name : "Zzzz";
}

bool ucsx_uax24_is_script(const ucsx_uint* value, uint16_t script) {
    return ucsx_uax24_script(value) == script;
}

/* ---- UTR #23 property model -------------------------------------------- */

typedef struct ucsx_property_meta {
    const char* name;
    const char* short_name;
    ucsx_property_value_kind_t kind;
    bool ucsx_defined;
} ucsx_property_meta_t;

static const ucsx_property_meta_t s_properties[UCSX_PROP_COUNT] = {
    [UCSX_PROP_GENERAL_CATEGORY]   = { "General_Category", "gc", UCSX_PROP_KIND_ENUMERATED, false },
    [UCSX_PROP_SCRIPT]             = { "Script", "sc", UCSX_PROP_KIND_ENUMERATED, false },
    [UCSX_PROP_BIDI_CLASS]         = { "Bidi_Class", "bc", UCSX_PROP_KIND_ENUMERATED, false },
    [UCSX_PROP_EAST_ASIAN_WIDTH]   = { "East_Asian_Width", "ea", UCSX_PROP_KIND_ENUMERATED, false },
    [UCSX_PROP_COMBINING_CLASS]    = { "Canonical_Combining_Class", "ccc", UCSX_PROP_KIND_NUMERIC, false },
    [UCSX_PROP_XID_START]          = { "XID_Start", "XIDS", UCSX_PROP_KIND_BINARY, false },
    [UCSX_PROP_XID_CONTINUE]       = { "XID_Continue", "XIDC", UCSX_PROP_KIND_BINARY, false },
    [UCSX_PROP_ID_START]           = { "ID_Start", "IDS", UCSX_PROP_KIND_BINARY, false },
    [UCSX_PROP_ID_CONTINUE]        = { "ID_Continue", "IDC", UCSX_PROP_KIND_BINARY, false },
    [UCSX_PROP_DEFAULT_IGNORABLE]  = { "Default_Ignorable_Code_Point", "DI", UCSX_PROP_KIND_BINARY, false },
    [UCSX_PROP_EXTENDED_PRIVATE_USE] = { "Extended_Private_Use", "ExtPUA", UCSX_PROP_KIND_BINARY, true },
    [UCSX_PROP_RESERVED]           = { "Reserved", "Reserved", UCSX_PROP_KIND_BINARY, true },
    [UCSX_PROP_NONCHARACTER]       = { "Noncharacter_Code_Point", "NChar", UCSX_PROP_KIND_BINARY, false },
    [UCSX_PROP_ASSIGNED]           = { "Assigned", "Assigned", UCSX_PROP_KIND_BINARY, false },
};

const char* ucsx_property_name(ucsx_property_id_t id) {
    if ((int)id < 0 || id >= UCSX_PROP_COUNT) return NULL;
    return s_properties[id].name;
}

const char* ucsx_property_short_name(ucsx_property_id_t id) {
    if ((int)id < 0 || id >= UCSX_PROP_COUNT) return NULL;
    return s_properties[id].short_name;
}

ucsx_property_value_kind_t ucsx_property_kind(ucsx_property_id_t id) {
    if ((int)id < 0 || id >= UCSX_PROP_COUNT) return UCSX_PROP_KIND_BINARY;
    return s_properties[id].kind;
}

bool ucsx_property_is_ucsx(ucsx_property_id_t id) {
    if ((int)id < 0 || id >= UCSX_PROP_COUNT) return false;
    return s_properties[id].ucsx_defined;
}

ucsx_status_t ucsx_property_get(
    ucsx_property_id_t id,
    const ucsx_uint* value,
    uint64_t* out_value
) {
    if ((int)id < 0 || id >= UCSX_PROP_COUNT || !value || !out_value) {
        return UCSX_ERR_INVALID_ARGUMENT;
    }
    ucsx_character_info_t info;
    ucsx_status_t st = ucsx_uax44_character_info(value, &info);
    if (st != UCSX_OK) return st;
    switch (id) {
        case UCSX_PROP_GENERAL_CATEGORY: *out_value = (uint64_t)info.general_category; break;
        case UCSX_PROP_SCRIPT: *out_value = info.script; break;
        case UCSX_PROP_BIDI_CLASS: *out_value = info.bidi_class; break;
        case UCSX_PROP_EAST_ASIAN_WIDTH: *out_value = (uint64_t)info.ea_width; break;
        case UCSX_PROP_COMBINING_CLASS: *out_value = info.combining_class; break;
        case UCSX_PROP_XID_START: *out_value = info.xid_start ? 1 : 0; break;
        case UCSX_PROP_XID_CONTINUE: *out_value = info.xid_continue ? 1 : 0; break;
        case UCSX_PROP_ID_START: *out_value = info.id_start ? 1 : 0; break;
        case UCSX_PROP_ID_CONTINUE: *out_value = info.id_continue ? 1 : 0; break;
        case UCSX_PROP_DEFAULT_IGNORABLE: *out_value = info.default_ignorable ? 1 : 0; break;
        case UCSX_PROP_EXTENDED_PRIVATE_USE: *out_value = info.is_extended_private_use ? 1 : 0; break;
        case UCSX_PROP_RESERVED: *out_value = info.is_reserved ? 1 : 0; break;
        case UCSX_PROP_NONCHARACTER: *out_value = info.is_noncharacter ? 1 : 0; break;
        case UCSX_PROP_ASSIGNED: *out_value = info.is_assigned ? 1 : 0; break;
        default: return UCSX_ERR_INVALID_ARGUMENT;
    }
    return UCSX_OK;
}

static const char* const s_general_category_names[] = {
    "Other", "Uppercase_Letter", "Lowercase_Letter", "Titlecase_Letter",
    "Modifier_Letter", "Other_Letter", "Decimal_Number", "Letter_Number",
    "Other_Number", "Space_Separator", "Line_Separator", "Paragraph_Separator",
    "Control", "Format", "Surrogate", "Private_Use", "Unassigned",
    "Punctuation", "Symbol", "Mark"
};

static const char* const s_bidi_names[] = {
    "L", "R", "EN", "ES", "ET", "AN", "CS", "B", "S", "WS", "ON", "LRE",
    "LRO", "AL", "RLE", "RLO", "PDF", "NSM", "BN", "FSI", "LRI", "RLI", "PDI"
};

static const char* const s_eaw_names[] = { "N", "A", "H", "F", "Na", "W" };

const char* ucsx_property_value_name(ucsx_property_id_t id, uint64_t value) {
    switch (id) {
        case UCSX_PROP_GENERAL_CATEGORY:
            return value < sizeof s_general_category_names / sizeof s_general_category_names[0]
                       ? s_general_category_names[value] : NULL;
        case UCSX_PROP_SCRIPT:
            if (value == 0) return "Zzzz";
            return unicodoid_uax24_script_name((uint16_t)value);
        case UCSX_PROP_BIDI_CLASS:
            return value < sizeof s_bidi_names / sizeof s_bidi_names[0]
                       ? s_bidi_names[value] : NULL;
        case UCSX_PROP_EAST_ASIAN_WIDTH:
            return value < sizeof s_eaw_names / sizeof s_eaw_names[0]
                       ? s_eaw_names[value] : NULL;
        case UCSX_PROP_COMBINING_CLASS:
            return NULL;
        default:
            return value ? "Yes" : "No";
    }
}
