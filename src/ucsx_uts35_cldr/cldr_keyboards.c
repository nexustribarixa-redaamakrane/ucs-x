#include "ucsx/uts/ucsx_uts35_cldr/cldr_keyboards.h"

#include "ucsx/uts/ucsx_uts35_cldr/cldr_core.h"

#include "unicodoid/uts/uts35_cldr/cldr_keyboards.h"

#include <string.h>

bool ucsx_uts35_cldr_keyboards_is_key_value(const ucsx_uint* value) {
    uint64_t v = 0;
    return value && ucsx_uint_to_u64(value, &v) == UCSX_OK && v <= 0x7Fu;
}

bool ucsx_uts35_cldr_keyboards_is_valid_id(const char* id) {
    return id != NULL && unicodoid_cldr_is_keyboard_id(id);
}

ucsx_status_t ucsx_uts35_cldr_keyboards_key_id(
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
    if (!unicodoid_cldr_is_keyboard_id(text)) return UCSX_ERR_NOT_FOUND;
    if (!out) return UCSX_ERR_INVALID_ARGUMENT;
    if (cap < len) return UCSX_ERR_BUFFER_TOO_SMALL;
    memcpy(out, text, len);
    return UCSX_OK;
}
