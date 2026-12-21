#ifndef UCSX_ICUX_H
#define UCSX_ICUX_H

/**
 * @file ucsx_icux.h
 * @brief ICU-X: XUIC services bound to the UCS-X encoding systems.
 *
 * ICU-X is the ICU counterpart for UCS-X.  It opens XUIC services over the
 * Unicodoid systems registered by ucsx_systems, and where XUIC reports a
 * value outside a system's Unicode profile (an extended code point), ICU-X
 * supplies the UCS-X defaults defined by ucsx_uax44_character_info.
 */

#include "ucsx/ucsx_codec.h"

#include "xuic/xuic_core.h"
#include "xuic/xuic_unorm2.h"
#include "xuic/xuic_uchar.h"
#include "xuic/xuic_ucnv.h"

#ifdef __cplusplus
extern "C" {
#endif

/** Unicodoid system for a UCS-X space/form/scheme (NULL when invalid). */
const unicodoid_system_t* ucsx_icux_system(
    ucsx_space_t space,
    ucsx_form_t form,
    ucsx_endianness_t endianness);

/** Open an XUIC normalizer bound to a UCS-X system. */
xuic_unorm2_t* ucsx_icux_normalizer_open(
    ucsx_space_t space,
    ucsx_form_t form,
    ucsx_endianness_t endianness,
    unicodoid_norm_form_t norm_form,
    xuic_status_t* status);

/**
 * @brief General category of a UCS-X value.
 *
 * UCS-M values come from XUIC/the SDK; extended values return the UCS-X
 * default (Co or Cn) instead of XUIC_ERR_NOT_FOUND.
 */
ucsx_status_t ucsx_icux_category(
    ucsx_space_t space,
    ucsx_form_t form,
    ucsx_endianness_t endianness,
    const ucsx_uint* value,
    int32_t* out_category);

/**
 * @brief Alphabetic property of a UCS-X value.
 *
 * Extended values fall back to the UCS-X default derived from their general
 * category (UCS-X assigns no characters beyond Unicode, so this is false for
 * the Co/Cn defaults).
 */
ucsx_status_t ucsx_icux_is_alphabetic(
    ucsx_space_t space,
    ucsx_form_t form,
    ucsx_endianness_t endianness,
    const ucsx_uint* value,
    bool* out_alphabetic);

/** Whitespace property; extended values default to false. */
ucsx_status_t ucsx_icux_is_whitespace(
    ucsx_space_t space,
    ucsx_form_t form,
    ucsx_endianness_t endianness,
    const ucsx_uint* value,
    bool* out_whitespace);

/**
 * @brief Uppercase mapping of a UCS-X value.
 *
 * Extended values have no case mapping and are copied unchanged.
 */
ucsx_status_t ucsx_icux_to_uppercase(
    ucsx_space_t space,
    ucsx_form_t form,
    ucsx_endianness_t endianness,
    const ucsx_uint* value,
    ucsx_uint* out);

/** Lowercase mapping; extended values are copied unchanged. */
ucsx_status_t ucsx_icux_to_lowercase(
    ucsx_space_t space,
    ucsx_form_t form,
    ucsx_endianness_t endianness,
    const ucsx_uint* value,
    ucsx_uint* out);

/** Canonical combining class; extended values default to 0. */
ucsx_status_t ucsx_icux_combining_class(
    ucsx_space_t space,
    ucsx_form_t form,
    ucsx_endianness_t endianness,
    const ucsx_uint* value,
    uint8_t* out_combining_class);

/** Open an XUIC converter between two UCS-X systems. */
xuic_ucnv_t* ucsx_icux_converter_open(
    ucsx_space_t from_space,
    ucsx_form_t from_form,
    ucsx_endianness_t from_endianness,
    ucsx_space_t to_space,
    ucsx_form_t to_form,
    ucsx_endianness_t to_endianness,
    const xuic_ucnv_options_t* options,
    xuic_status_t* status);

#ifdef __cplusplus
}
#endif

#endif /* UCSX_ICUX_H */
