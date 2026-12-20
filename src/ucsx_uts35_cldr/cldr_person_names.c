#include "ucsx/ucsx_alloc.h"
#include "ucsx/uts/ucsx_uts35_cldr/cldr_person_names.h"

#include "cldr_internal.h"
#include "ucsx/uts/ucsx_uts35_cldr/cldr_core.h"

#include "unicodoid/uts/uts35_cldr/cldr_person_names.h"


bool ucsx_uts35_cldr_person_names_is_name_value(const ucsx_uint* value) {
    return ucsx_uts35_cldr_is_repertoire(value);
}

int ucsx_uts35_cldr_person_names_name_order(const char* locale) {
    return locale ? unicodoid_cldr_name_order(locale) : 0;
}

bool ucsx_uts35_cldr_person_names_is_name(
    const char* locale,
    const ucsx_uint* values,
    size_t length
) {
    if (!locale) return false;
    char* text = NULL;
    if (ucsx_uts35_cldr_to_utf8_alloc(values, length, &text) != UCSX_OK) return false;
    bool match = unicodoid_cldr_is_person_name(locale, text);
    ucsx_free(text);
    return match;
}
