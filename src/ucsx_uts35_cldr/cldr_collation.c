#include "ucsx/uts/ucsx_uts35_cldr/cldr_collation.h"

#include "ucsx/uts/ucsx_uts10_collation.h"

#include "unicodoid/uts/uts35_cldr/cldr_collation.h"

bool ucsx_uts35_cldr_collation_needs_shifted(const char* locale) {
    return locale != NULL && unicodoid_cldr_needs_shifted(locale);
}

bool ucsx_uts35_cldr_collation_is_text_value(const ucsx_uint* value) {
    uint64_t v = 0;
    if (!value || ucsx_uint_to_u64(value, &v) != UCSX_OK) return false;
    return v <= UCSX_UNICODE_MAX_CODE_POINT && !ucsx_is_surrogate_u64(v);
}

ucsx_status_t ucsx_uts35_cldr_collation_compare(
    const ucsx_uint* a,
    size_t a_len,
    const ucsx_uint* b,
    size_t b_len,
    int* out_cmp
) {
    if (!out_cmp) return UCSX_ERR_INVALID_ARGUMENT;
    unicodoid_collation_options_t opts = unicodoid_collation_options_default();
    return ucsx_uts10_compare(a, a_len, b, b_len, &opts, out_cmp);
}
