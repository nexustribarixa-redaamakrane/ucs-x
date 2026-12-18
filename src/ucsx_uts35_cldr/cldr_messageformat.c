#include "ucsx/uts/ucsx_uts35_cldr/cldr_messageformat.h"

#include "ucsx/uts/ucsx_uts35_cldr/cldr_core.h"

#include "unicodoid/uts/uts35_cldr/cldr_messageformat.h"

bool ucsx_uts35_cldr_messageformat_is_pattern_value(const ucsx_uint* value) {
    if (!value) return false;
    uint64_t v = 0;
    if (ucsx_uint_to_u64(value, &v) == UCSX_OK) {
        return !ucsx_is_surrogate_u64(v);
    }
    return true; /* extended scalar: allowed as literal text */
}

int ucsx_uts35_cldr_messageformat_plural(const char* locale, uint64_t n) {
    if (!locale) return 0;
    return unicodoid_cldr_plural(locale, (double)n);
}

bool ucsx_uts35_cldr_messageformat_is_valid_pattern(const char* pattern) {
    return pattern != NULL && unicodoid_cldr_is_message_pattern_valid(pattern);
}

ucsx_status_t ucsx_uts35_cldr_messageformat_scan(
    const ucsx_uint* values,
    size_t length,
    ucsx_uts35_message_stats_t* out
) {
    if ((!values && length > 0) || !out) return UCSX_ERR_INVALID_ARGUMENT;
    out->placeholders = 0;
    out->literal_values = 0;
    out->extended_values = 0;

    int depth = 0;
    for (size_t i = 0; i < length; ++i) {
        uint64_t v = 0;
        bool ascii = ucsx_uint_to_u64(&values[i], &v) == UCSX_OK && v <= 0x7Fu;
        if (ascii && v == '{') {
            ++depth;
            if (depth == 1) ++out->placeholders;
        } else if (ascii && v == '}') {
            if (depth == 0) return UCSX_ERR_INVALID_SEQUENCE;
            --depth;
        } else if (depth > 0) {
            /* Argument syntax.  Extended code points cannot appear here. */
            if (ucsx_uts35_cldr_is_repertoire(&values[i]) == false) {
                return UCSX_ERR_INVALID_SEQUENCE;
            }
        } else if (ucsx_uts35_cldr_is_repertoire(&values[i])) {
            ++out->literal_values;
        } else {
            ++out->extended_values;
        }
    }
    return depth == 0 ? UCSX_OK : UCSX_ERR_INVALID_SEQUENCE;
}
