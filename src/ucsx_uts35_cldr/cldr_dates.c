#include "ucsx/uts/ucsx_uts35_cldr/cldr_dates.h"

#include <string.h>

#include "unicodoid/uts/uts35_cldr/cldr_dates.h"

int ucsx_uts35_cldr_dates_first_weekday(const char* locale) {
    if (!locale) return 0;
    return unicodoid_cldr_first_weekday(locale);
}

bool ucsx_uts35_cldr_dates_is_pattern_value(const ucsx_uint* value) {
    uint64_t v = 0;
    if (!value || ucsx_uint_to_u64(value, &v) != UCSX_OK) return false;
    if (v > 0x7Fu) return false;
    char c = (char)v;
    return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == '\'';
}

static void ucsx_date_field(ucsx_uts35_date_fields_t* fields, char c) {
    switch (c) {
        case 'G': fields->era++; break;
        case 'y': case 'Y': case 'u': case 'U': case 'r': fields->year++; break;
        case 'Q': case 'q': fields->quarter++; break;
        case 'M': case 'L': fields->month++; break;
        case 'w': case 'W': fields->week++; break;
        case 'd': case 'F': fields->day++; break;
        case 'D': case 'g': fields->day_of_year++; break;
        case 'E': case 'e': case 'c': fields->weekday++; break;
        case 'H': case 'k': fields->hour24++; break;
        case 'h': case 'K': fields->hour12++; break;
        case 'm': fields->minute++; break;
        case 's': case 'S': case 'A': fields->second++; break;
        case 'f': fields->fraction++; break;
        case 'a': case 'b': case 'B': fields->ampm++; break;
        case 'z': case 'Z': case 'O': case 'v': case 'V': case 'X': case 'x':
            fields->timezone++; break;
        default: fields->other++; break;
    }
}

ucsx_status_t ucsx_uts35_cldr_dates_count_fields(
    const ucsx_uint* pattern,
    size_t length,
    ucsx_uts35_date_fields_t* out
) {
    if ((!pattern && length > 0) || !out) return UCSX_ERR_INVALID_ARGUMENT;
    memset(out, 0, sizeof *out);

    bool in_quote = false;
    size_t i = 0;
    while (i < length) {
        uint64_t v = 0;
        if (ucsx_uint_to_u64(&pattern[i], &v) != UCSX_OK || v > 0x7Fu) {
            return UCSX_ERR_OUT_OF_RANGE;
        }
        char c = (char)v;
        if (c == '\'') {
            if (i + 1 < length) {
                uint64_t next = 0;
                if (ucsx_uint_to_u64(&pattern[i + 1], &next) == UCSX_OK && next == '\'') {
                    i += 2; /* literal quote, mode unchanged */
                    continue;
                }
            }
            in_quote = !in_quote;
            ++i;
            continue;
        }
        if (in_quote) {
            ++i;
            continue;
        }
        if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z')) {
            size_t j = i + 1;
            while (j < length) {
                uint64_t next = 0;
                if (ucsx_uint_to_u64(&pattern[j], &next) != UCSX_OK || next != v) break;
                ++j;
            }
            ucsx_date_field(out, c);
            i = j;
        } else {
            ++i;
        }
    }
    return UCSX_OK;
}
