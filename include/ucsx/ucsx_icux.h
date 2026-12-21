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

#ifdef __cplusplus
}
#endif

#endif /* UCSX_ICUX_H */
