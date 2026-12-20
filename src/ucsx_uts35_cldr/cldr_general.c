#include "ucsx/ucsx_alloc.h"
#include "ucsx/uts/ucsx_uts35_cldr/cldr_general.h"

#include "cldr_internal.h"
#include "ucsx/uts/ucsx_uts35_cldr/cldr_core.h"

#include "unicodoid/uts/uts35_cldr/cldr_general.h"


bool ucsx_uts35_cldr_general_is_text_value(const ucsx_uint* value) {
    return ucsx_uts35_cldr_is_repertoire(value);
}

size_t ucsx_uts35_cldr_general_month_count(const char* locale) {
    return locale ? unicodoid_cldr_month_count(locale) : 0;
}

size_t ucsx_uts35_cldr_general_day_count(const char* locale, int month, bool leap) {
    return locale ? unicodoid_cldr_day_count(locale, month, leap) : 0;
}

bool ucsx_uts35_cldr_general_is_weekday(
    const char* locale,
    const ucsx_uint* values,
    size_t length
) {
    if (!locale) return false;
    char* text = NULL;
    if (ucsx_uts35_cldr_to_utf8_alloc(values, length, &text) != UCSX_OK) return false;
    bool match = unicodoid_cldr_is_weekday(locale, text);
    ucsx_free(text);
    return match;
}
