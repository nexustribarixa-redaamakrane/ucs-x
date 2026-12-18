#include "ucsx/uts/ucsx_uts35_cldr/cldr_supplemental.h"

#include "ucsx/uts/ucsx_uts35_cldr/cldr_core.h"

#include "unicodoid/uts/uts35_cldr/cldr_supplemental.h"

#include <string.h>

bool ucsx_uts35_cldr_supplemental_is_text_value(const ucsx_uint* value) {
    return ucsx_uts35_cldr_is_repertoire(value);
}

const char* ucsx_uts35_cldr_supplemental_day_period(int hour) {
    return unicodoid_cldr_day_period(hour);
}

size_t ucsx_uts35_cldr_supplemental_day_period_count(void) {
    return unicodoid_cldr_day_period_count();
}

bool ucsx_uts35_cldr_supplemental_is_zone_id(const char* zone) {
    return zone != NULL && unicodoid_cldr_is_zone_id(zone);
}

ucsx_status_t ucsx_uts35_cldr_supplemental_zone_id(
    const ucsx_uint* values,
    size_t length,
    char* out,
    size_t cap
) {
    char text[128];
    size_t len = 0;
    ucsx_status_t st = ucsx_uts35_cldr_to_ascii(values, length, text, sizeof text, &len);
    if (st == UCSX_ERR_BUFFER_TOO_SMALL) return UCSX_ERR_OVERFLOW;
    if (st != UCSX_OK) return st;
    if (!unicodoid_cldr_is_zone_id(text)) return UCSX_ERR_NOT_FOUND;
    if (!out) return UCSX_ERR_INVALID_ARGUMENT;
    if (cap < len) return UCSX_ERR_BUFFER_TOO_SMALL;
    memcpy(out, text, len);
    return UCSX_OK;
}
