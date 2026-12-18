#ifndef UCSX_UAX42_UCD_XML_H
#define UCSX_UAX42_UCD_XML_H

/**
 * @file ucsx_uax42_ucd_xml.h
 * @brief UAX #42 UCD XML for UCS-X.
 *
 * UCS-M values use the SDK's UCD XML record writer.  Extended values are
 * emitted with their UCS-X default properties (Co/Cn, L, N, XX, Zzzz, ccc 0).
 * This is the UCS-X UCD view, not an official Unicode UCD XML file.
 */

#include "ucsx/ucsx_uint.h"

#ifdef __cplusplus
extern "C" {
#endif

/** Format identifier (delegates to the SDK). */
const char* ucsx_uax42_format(void);

/**
 * @brief Emit a <char> record for one value.
 *
 * @return Required length excluding the NUL; writes when @p cap is large
 *         enough.  Returns 0 for arguments that are not scalar values.
 */
size_t ucsx_uax42_char_record(const ucsx_uint* value, char* out, size_t cap);

/** 1 when the value is representable (a scalar value), else 0. */
int ucsx_uax42_is_representable(const ucsx_uint* value);

#ifdef __cplusplus
}
#endif

#endif /* UCSX_UAX42_UCD_XML_H */
