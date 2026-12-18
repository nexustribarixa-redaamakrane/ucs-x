#ifndef UCSX_H
#define UCSX_H

/**
 * @file ucsx.h
 * @brief Umbrella header for the UCS-X: Extended Unicode implementation.
 *
 * UCS-X extends the Universal Character Set through the Unicodoid SDK.
 * Character spaces: UCS-M, UCS-G, UCS-E, UCS-∞.
 * Encoding forms: UTF-8/16/32 and UTF-G/E/∞-8/16/32.
 */

#include "ucsx_types.h"
#include "ucsx_uint.h"
#include "ucsx_space.h"
#include "ucsx_codec.h"
#include "ucsx_convert.h"
#include "ucsx_systems.h"

#define UCSX_VERSION_MAJOR 1
#define UCSX_VERSION_MINOR 0
#define UCSX_VERSION_PATCH 0
#define UCSX_VERSION_STRING "1.0.0"

#endif /* UCSX_H */
