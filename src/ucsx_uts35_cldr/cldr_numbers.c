#include "ucsx/uts/ucsx_uts35_cldr/cldr_numbers.h"

#include "ucsx/uax/ucsx_uax44_ucd.h"

#include "unicodoid/uts/uts35_cldr/cldr_numbers.h"

bool ucsx_uts35_cldr_numbers_is_digit(const ucsx_uint* value) {
    ucsx_character_info_t info;
    if (ucsx_uax44_character_info(value, &info) != UCSX_OK) return false;
    return info.general_category == UNICODOID_CAT_DECIMAL_NUMBER;
}

bool ucsx_uts35_cldr_numbers_is_decimal_text(const char* text) {
    return text != NULL && unicodoid_cldr_is_decimal(text);
}

ucsx_status_t ucsx_uts35_cldr_numbers_parse(
    const ucsx_uint* values,
    size_t length,
    uint64_t* out_value
) {
    if ((!values && length > 0) || !out_value) return UCSX_ERR_INVALID_ARGUMENT;
    if (length == 0) return UCSX_ERR_OUT_OF_RANGE;

    uint64_t acc = 0;
    for (size_t i = 0; i < length; ++i) {
        uint64_t v = 0;
        if (ucsx_uint_to_u64(&values[i], &v) != UCSX_OK || v < 0x30u || v > 0x39u) {
            return UCSX_ERR_OUT_OF_RANGE;
        }
        uint64_t digit = v - 0x30u;
        if (acc > (UINT64_MAX - digit) / 10u) return UCSX_ERR_OVERFLOW;
        acc = acc * 10u + digit;
    }
    *out_value = acc;
    return UCSX_OK;
}
