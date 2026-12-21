#include "ucsx/ucsx_icux.h"

#include "ucsx/ucsx_systems.h"
#include "ucsx/ucsx_uint.h"
#include "ucsx/uax/ucsx_uax44_ucd.h"

const unicodoid_system_t* ucsx_icux_system(
    ucsx_space_t space,
    ucsx_form_t form,
    ucsx_endianness_t endianness
) {
    return ucsx_system_get(space, form, endianness);
}

xuic_unorm2_t* ucsx_icux_normalizer_open(
    ucsx_space_t space,
    ucsx_form_t form,
    ucsx_endianness_t endianness,
    unicodoid_norm_form_t norm_form,
    xuic_status_t* status
) {
    const unicodoid_system_t* system = ucsx_icux_system(space, form, endianness);
    if (!system) {
        if (status) *status = XUIC_ERR_INVALID_ARG;
        return NULL;
    }
    return xuic_unorm2_open(system, norm_form, status);
}

ucsx_status_t ucsx_icux_category(
    ucsx_space_t space,
    ucsx_form_t form,
    ucsx_endianness_t endianness,
    const ucsx_uint* value,
    int32_t* out_category
) {
    const unicodoid_system_t* system = ucsx_icux_system(space, form, endianness);
    uint64_t small = 0;
    xuic_status_t xstatus = XUIC_OK;
    int32_t category = 0;
    if (!system || !value || !out_category) return UCSX_ERR_INVALID_ARGUMENT;

    if (ucsx_uint_to_u64(value, &small) != UCSX_OK) {
        /* Beyond the SDK's 64-bit adapter: use the UCS-X defaults. */
        ucsx_character_info_t info;
        ucsx_status_t st = ucsx_uax44_character_info(value, &info);
        if (st != UCSX_OK) return st;
        *out_category = (int32_t)info.general_category;
        return UCSX_OK;
    }

    category = xuic_uchar_general_category(system, small, &xstatus);
    if (xstatus == XUIC_ERR_NOT_FOUND) {
        /* Extended code point: XUIC has no Unicode property, ICU-X does. */
        ucsx_character_info_t info;
        ucsx_status_t st = ucsx_uax44_character_info(value, &info);
        if (st != UCSX_OK) return st;
        *out_category = (int32_t)info.general_category;
        return UCSX_OK;
    }
    if (xstatus != XUIC_OK) return UCSX_ERR_INTERNAL;
    *out_category = category;
    return UCSX_OK;
}

/* UCS-X assigns no characters beyond Unicode, so extended values are Co or
 * Cn; the category-derived alphabetic default is therefore false, but the
 * check keeps the default correct if that ever changes. */
static bool category_is_alphabetic(unicodoid_category_t category) {
    switch (category) {
        case UNICODOID_CAT_UPPERCASE_LETTER:
        case UNICODOID_CAT_LOWERCASE_LETTER:
        case UNICODOID_CAT_TITLECASE_LETTER:
        case UNICODOID_CAT_MODIFIER_LETTER:
        case UNICODOID_CAT_OTHER_LETTER:
        case UNICODOID_CAT_LETTER_NUMBER:
            return true;
        default:
            return false;
    }
}

ucsx_status_t ucsx_icux_is_alphabetic(
    ucsx_space_t space,
    ucsx_form_t form,
    ucsx_endianness_t endianness,
    const ucsx_uint* value,
    bool* out_alphabetic
) {
    const unicodoid_system_t* system = ucsx_icux_system(space, form, endianness);
    uint64_t small = 0;
    xuic_status_t xstatus = XUIC_OK;
    if (!system || !value || !out_alphabetic) return UCSX_ERR_INVALID_ARGUMENT;

    if (ucsx_uint_to_u64(value, &small) == UCSX_OK) {
        bool alphabetic = xuic_uchar_is_alphabetic(system, small, &xstatus);
        if (xstatus == XUIC_OK) {
            *out_alphabetic = alphabetic;
            return UCSX_OK;
        }
        if (xstatus != XUIC_ERR_NOT_FOUND) return UCSX_ERR_INTERNAL;
    }

    ucsx_character_info_t info;
    ucsx_status_t st = ucsx_uax44_character_info(value, &info);
    if (st != UCSX_OK) return st;
    *out_alphabetic = category_is_alphabetic(info.general_category);
    return UCSX_OK;
}

ucsx_status_t ucsx_icux_is_whitespace(
    ucsx_space_t space,
    ucsx_form_t form,
    ucsx_endianness_t endianness,
    const ucsx_uint* value,
    bool* out_whitespace
) {
    const unicodoid_system_t* system = ucsx_icux_system(space, form, endianness);
    uint64_t small = 0;
    xuic_status_t xstatus = XUIC_OK;
    if (!system || !value || !out_whitespace) return UCSX_ERR_INVALID_ARGUMENT;

    if (ucsx_uint_to_u64(value, &small) == UCSX_OK) {
        bool whitespace = xuic_uchar_is_whitespace(system, small, &xstatus);
        if (xstatus == XUIC_OK) {
            *out_whitespace = whitespace;
            return UCSX_OK;
        }
        if (xstatus != XUIC_ERR_NOT_FOUND) return UCSX_ERR_INTERNAL;
    }

    /* UCS-X defines no White_Space characters beyond Unicode. */
    *out_whitespace = false;
    return UCSX_OK;
}

static ucsx_status_t case_map(
    ucsx_space_t space,
    ucsx_form_t form,
    ucsx_endianness_t endianness,
    const ucsx_uint* value,
    ucsx_uint* out,
    bool upper
) {
    const unicodoid_system_t* system = ucsx_icux_system(space, form, endianness);
    uint64_t small = 0;
    xuic_status_t xstatus = XUIC_OK;
    if (!system || !value || !out) return UCSX_ERR_INVALID_ARGUMENT;

    if (ucsx_uint_to_u64(value, &small) == UCSX_OK) {
        unicodoid_char64_t mapped = upper
            ? xuic_uchar_toupper(system, small, &xstatus)
            : xuic_uchar_tolower(system, small, &xstatus);
        if (xstatus == XUIC_OK) return ucsx_uint_set_u64(out, (uint64_t)mapped);
        if (xstatus != XUIC_ERR_NOT_FOUND) return UCSX_ERR_INTERNAL;
    }

    /* Extended values have no case mapping: identity. */
    if (out == value) return UCSX_OK;
    return ucsx_uint_copy(out, value);
}

ucsx_status_t ucsx_icux_to_uppercase(
    ucsx_space_t space,
    ucsx_form_t form,
    ucsx_endianness_t endianness,
    const ucsx_uint* value,
    ucsx_uint* out
) {
    return case_map(space, form, endianness, value, out, true);
}

ucsx_status_t ucsx_icux_to_lowercase(
    ucsx_space_t space,
    ucsx_form_t form,
    ucsx_endianness_t endianness,
    const ucsx_uint* value,
    ucsx_uint* out
) {
    return case_map(space, form, endianness, value, out, false);
}

ucsx_status_t ucsx_icux_combining_class(
    ucsx_space_t space,
    ucsx_form_t form,
    ucsx_endianness_t endianness,
    const ucsx_uint* value,
    uint8_t* out_combining_class
) {
    const unicodoid_system_t* system = ucsx_icux_system(space, form, endianness);
    uint64_t small = 0;
    xuic_status_t xstatus = XUIC_OK;
    if (!system || !value || !out_combining_class) return UCSX_ERR_INVALID_ARGUMENT;

    if (ucsx_uint_to_u64(value, &small) == UCSX_OK) {
        int32_t combining = xuic_uchar_combining_class(system, small, &xstatus);
        if (xstatus == XUIC_OK) {
            *out_combining_class = (uint8_t)combining;
            return UCSX_OK;
        }
        if (xstatus != XUIC_ERR_NOT_FOUND) return UCSX_ERR_INTERNAL;
    }

    ucsx_character_info_t info;
    ucsx_status_t st = ucsx_uax44_character_info(value, &info);
    if (st != UCSX_OK) return st;
    *out_combining_class = info.combining_class;
    return UCSX_OK;
}

xuic_ucnv_t* ucsx_icux_converter_open(
    ucsx_space_t from_space,
    ucsx_form_t from_form,
    ucsx_endianness_t from_endianness,
    ucsx_space_t to_space,
    ucsx_form_t to_form,
    ucsx_endianness_t to_endianness,
    const xuic_ucnv_options_t* options,
    xuic_status_t* status
) {
    const unicodoid_system_t* from =
        ucsx_icux_system(from_space, from_form, from_endianness);
    const unicodoid_system_t* to = ucsx_icux_system(to_space, to_form, to_endianness);
    if (!from || !to) {
        if (status) *status = XUIC_ERR_INVALID_ARG;
        return NULL;
    }
    return xuic_ucnv_open(from, to, options, status);
}
