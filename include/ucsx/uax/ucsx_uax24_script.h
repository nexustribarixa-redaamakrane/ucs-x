#ifndef UCSX_UAX24_SCRIPT_H
#define UCSX_UAX24_SCRIPT_H

/**
 * @file ucsx_uax24_script.h
 * @brief UAX #24 Script property for UCS-X.
 *
 * UCS-M values use the SDK's generated Script data.  Extended values have no
 * script assignment and report Unknown (value 0, "Zzzz").
 */

#include "ucsx/ucsx_uint.h"

#ifdef __cplusplus
extern "C" {
#endif

/** Script index of a value (0 = Unknown). */
uint16_t ucsx_uax24_script(const ucsx_uint* value);

/** Four-letter Script name ("Zzzz" for extended values). */
const char* ucsx_uax24_script_name(const ucsx_uint* value);

/** True when the value belongs to Script @p script. */
bool ucsx_uax24_is_script(const ucsx_uint* value, uint16_t script);

#ifdef __cplusplus
}
#endif

#endif /* UCSX_UAX24_SCRIPT_H */
