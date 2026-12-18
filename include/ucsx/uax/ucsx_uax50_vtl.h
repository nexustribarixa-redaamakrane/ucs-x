#ifndef UCSX_UAX50_VTL_H
#define UCSX_UAX50_VTL_H

/**
 * @file ucsx_uax50_vtl.h
 * @brief UAX #50 Vertical Text Layout for UCS-X.
 *
 * UCS-M values use the SDK's Vertical_Orientation data and resolution.
 * Extended code points are unassigned/private-use and take Unicode's default
 * Vertical_Orientation R (rotated).
 */

#include "ucsx/ucsx_uint.h"

#ifdef __cplusplus
extern "C" {
#endif

/** Raw Vertical_Orientation (unicodoid_vo_t value); R for extended values. */
uint8_t ucsx_uax50_vertical_orientation(const ucsx_uint* value);

/** Resolved orientation (unicodoid_vtl_orientation_t); ROTATED for extended. */
uint8_t ucsx_uax50_resolved_orientation(const ucsx_uint* value);

/** True when the value is displayed upright (false for extended values). */
bool ucsx_uax50_is_upright(const ucsx_uint* value);

#ifdef __cplusplus
}
#endif

#endif /* UCSX_UAX50_VTL_H */
