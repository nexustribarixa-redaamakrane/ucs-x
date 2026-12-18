#ifndef UCSX_SYSTEMS_H
#define UCSX_SYSTEMS_H

/**
 * @file ucsx_systems.h
 * @brief Unicodoid encoding systems for the UCS-X character spaces.
 *
 * UCS-M is served by the SDK's own UTF-8/16/32 systems.  This module adds
 * fifteen extended systems: UCS-G, UCS-E and UCS-∞ in 8-bit, 16-bit LE/BE and
 * 32-bit LE/BE forms.  They implement the public unicodoid_system_t operation
 * table, so SDK codecs, strings, transcoding and the registry work unchanged.
 *
 * Character values are code points.  The SDK carries 64-bit values, which
 * covers UCS-G and UCS-E exactly and UCS-∞ up to UINT64_MAX; the full
 * arbitrary-precision UCS-∞ API is ucsx_codec.h.
 */

#include "ucsx_codec.h"

#include "unicodoid/unicodoid.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Registry identifiers of the extended systems. */
#define UCSX_SYSTEM_ID_UTFG8    "org.ucsx.utfg8"
#define UCSX_SYSTEM_ID_UTFG16LE "org.ucsx.utfg16le"
#define UCSX_SYSTEM_ID_UTFG16BE "org.ucsx.utfg16be"
#define UCSX_SYSTEM_ID_UTFG32LE "org.ucsx.utfg32le"
#define UCSX_SYSTEM_ID_UTFG32BE "org.ucsx.utfg32be"
#define UCSX_SYSTEM_ID_UTFE8    "org.ucsx.utfe8"
#define UCSX_SYSTEM_ID_UTFE16LE "org.ucsx.utfe16le"
#define UCSX_SYSTEM_ID_UTFE16BE "org.ucsx.utfe16be"
#define UCSX_SYSTEM_ID_UTFE32LE "org.ucsx.utfe32le"
#define UCSX_SYSTEM_ID_UTFE32BE "org.ucsx.utfe32be"
#define UCSX_SYSTEM_ID_UTFINF8    "org.ucsx.utfinf8"
#define UCSX_SYSTEM_ID_UTFINF16LE "org.ucsx.utfinf16le"
#define UCSX_SYSTEM_ID_UTFINF16BE "org.ucsx.utfinf16be"
#define UCSX_SYSTEM_ID_UTFINF32LE "org.ucsx.utfinf32le"
#define UCSX_SYSTEM_ID_UTFINF32BE "org.ucsx.utfinf32be"

/** SDK system implementing UCS-M in the requested form (UTF-8/16/32). */
const unicodoid_system_t* ucsx_base_system_get(
    ucsx_form_t form,
    ucsx_endianness_t endianness
);

/**
 * @brief Extended system for a space/form/scheme.
 *
 * UCS-M returns the SDK's own system.  8-bit forms ignore endianness.  For
 * 16-/32-bit forms UCSX_ENDIAN_NONE selects the big-endian default.  Returns
 * NULL for an invalid combination.
 */
const unicodoid_system_t* ucsx_system_get(
    ucsx_space_t space,
    ucsx_form_t form,
    ucsx_endianness_t endianness
);

/**
 * @brief Register all fifteen extended systems with the Unicodoid registry.
 *
 * Initializes the registry if needed.  Re-registration is not an error.
 */
ucsx_status_t ucsx_systems_register(void);

/** Number of extended systems (15). */
size_t ucsx_systems_count(void);

/** Extended system by index, or NULL. */
const unicodoid_system_t* ucsx_system_at(size_t index);

#ifdef __cplusplus
}
#endif

#endif /* UCSX_SYSTEMS_H */
