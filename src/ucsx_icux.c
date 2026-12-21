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
