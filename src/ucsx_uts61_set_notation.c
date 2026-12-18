#include "ucsx/uts/ucsx_uts61_set_notation.h"

#include "ucsx_internal.h"
#include "ucsx/ucsx_convert.h"
#include "ucsx/uts/ucsx_uts18_regex.h"

#include "unicodoid/uts/uts61_set_notation.h"

#include <string.h>

int ucsx_uts61_parse_range(const char* text, ucsx_uint* lo, ucsx_uint* hi) {
    if (!text || !lo || !hi) return 0;
    const char* sep = strstr(text, "..");
    if (!sep) return 0;
    size_t lo_len = (size_t)(sep - text);
    if (lo_len == 0 || lo_len >= 256) return 0;
    char lo_text[256];
    memcpy(lo_text, text, lo_len);
    lo_text[lo_len] = '\0';
    if (ucsx_uint_from_u_string(lo_text, lo) != UCSX_OK) return 0;
    if (ucsx_uint_from_u_string(sep + 2, hi) != UCSX_OK) return 0;
    return 1;
}

bool ucsx_uts61_in_range(
    const ucsx_uint* value,
    const ucsx_uint* lo,
    const ucsx_uint* hi
) {
    if (!value || !lo || !hi) return false;
    return ucsx_uint_cmp(value, lo) >= 0 && ucsx_uint_cmp(value, hi) <= 0;
}

int ucsx_uts61_set_membership(const char* set, const ucsx_uint* value) {
    if (!set || !value) return -1;

    /* Bracketed set: retry with the inner expression. */
    size_t set_len = strlen(set);
    if (set_len >= 2 && set[0] == '[' && set[set_len - 1] == ']') {
        if (set_len == 2) return 0;
        char inner[256];
        if (set_len - 2 >= sizeof inner) return -1;
        memcpy(inner, set + 1, set_len - 2);
        inner[set_len - 2] = '\0';
        return ucsx_uts61_set_membership(inner, value);
    }

    /* Ranges work for any size and any space. */
    if (strstr(set, "..") != NULL) {
        ucsx_uint lo;
        ucsx_uint hi;
        ucsx_uint_init(&lo);
        ucsx_uint_init(&hi);
        int ok = ucsx_uts61_parse_range(set, &lo, &hi);
        int result = ok ? (ucsx_uts61_in_range(value, &lo, &hi) ? 1 : 0) : -1;
        ucsx_uint_free(&lo);
        ucsx_uint_free(&hi);
        return result;
    }

    /* Property sets: delegate to the UCS-X UTS #18 evaluator. */
    if (set[0] == '\\' && (set[1] == 'p' || set[1] == 'P')) {
        ucsx_property_escape_result_t res;
        if (ucsx_uts18_property_match(set, value, &res) != UCSX_OK) return -1;
        if (res.kind == UNICODOID_UTS18_INVALID) return -1;
        return res.matched ? 1 : 0;
    }

    /* Otherwise the SDK parser is authoritative, for UCS-M values only. */
    uint32_t cp = 0;
    if (ucsx_internal_is_ucsm(value, &cp)) {
        return unicodoid_uts61_set_membership(set, cp);
    }
    return -1;
}
