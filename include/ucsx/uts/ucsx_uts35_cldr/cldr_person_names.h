#ifndef UCSX_UTS35_CLDR_PERSON_NAMES_H
#define UCSX_UTS35_CLDR_PERSON_NAMES_H

/**
 * @file cldr_person_names.h
 * @brief UTS #35 CLDR person names for UCS-X.
 *
 * Person-name data is locale data over the Unicode repertoire.  Extended code
 * points are text but never match a locale-provided name.
 */

#include "ucsx/ucsx_uint.h"

#ifdef __cplusplus
extern "C" {
#endif

/** True when the value can appear in a person name (false for extended). */
bool ucsx_uts35_cldr_person_names_is_name_value(const ucsx_uint* value);

/** Name-field order for a locale (delegates to the SDK). */
int ucsx_uts35_cldr_person_names_name_order(const char* locale);

/** True when the UCS-X text is a person name for the locale (SDK match). */
bool ucsx_uts35_cldr_person_names_is_name(
    const char* locale,
    const ucsx_uint* values,
    size_t length
);

#ifdef __cplusplus
}
#endif

#endif /* UCSX_UTS35_CLDR_PERSON_NAMES_H */
