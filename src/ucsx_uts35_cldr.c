#include "ucsx/uts/ucsx_uts35_cldr.h"

#include <string.h>

ucsx_status_t ucsx_uts35_cldr_profile(
    const ucsx_uint* value,
    ucsx_uts35_cldr_profile_t* out
) {
    if (!value || !out) return UCSX_ERR_INVALID_ARGUMENT;
    memset(out, 0, sizeof *out);
    out->repertoire = ucsx_uts35_cldr_is_repertoire(value);
    out->number = ucsx_uts35_cldr_numbers_is_digit(value);
    out->date_pattern = ucsx_uts35_cldr_dates_is_pattern_value(value);
    out->collatable = ucsx_uts35_cldr_collation_is_text_value(value);
    out->general_text = ucsx_uts35_cldr_general_is_text_value(value);
    out->keyboard_text = ucsx_uts35_cldr_keyboards_is_key_value(value);
    out->message_pattern = ucsx_uts35_cldr_messageformat_is_pattern_value(value);
    out->person_name_text = ucsx_uts35_cldr_person_names_is_name_value(value);
    out->supplemental_text = ucsx_uts35_cldr_supplemental_is_text_value(value);
    return UCSX_OK;
}
