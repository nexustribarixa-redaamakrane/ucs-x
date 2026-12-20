#include "ucsx/ucsx_alloc.h"
#include "ucsx/uax/ucsx_uax42_ucd_xml.h"

#include "ucsx_internal.h"
#include "ucsx/uax/ucsx_uax44_ucd.h"

#include "unicodoid/uax/uax42_ucd_xml.h"


const char* ucsx_uax42_format(void) {
    return unicodoid_uax42_format();
}

int ucsx_uax42_is_representable(const ucsx_uint* value) {
    if (!value) return 0;
    uint32_t cp = 0;
    if (ucsx_internal_is_ucsm(value, &cp)) {
        return unicodoid_uax42_is_representable(cp);
    }
    return 1; /* every extended code point is a scalar value */
}

size_t ucsx_uax42_char_record(const ucsx_uint* value, char* out, size_t cap) {
    if (!value) return 0;
    uint32_t cp = 0;
    if (ucsx_internal_is_ucsm(value, &cp)) {
        return unicodoid_uax42_char_record(cp, out, cap);
    }

    size_t digits = ucsx_uint_hex_digit_count(value);
    if (digits == 0) digits = 1;
    char* hex = (char*)ucsx_malloc(digits + 1);
    if (!hex) return 0;
    size_t hex_len = 0;
    ucsx_status_t st = ucsx_uint_to_hex(value, hex, digits + 1, &hex_len);
    if (st != UCSX_OK) {
        ucsx_free(hex);
        return 0;
    }
    ucsx_character_info_t info;
    if (ucsx_uax44_character_info(value, &info) != UCSX_OK) {
        ucsx_free(hex);
        return 0;
    }
    const char* gc = (info.general_category == UNICODOID_CAT_PRIVATE_USE) ? "Co" : "Cn";

    /* Build without printf so the library has no printf-CRT dependency. */
    size_t pos = 0;
    const char* parts[] = { "<char cp=\"", hex, "\" GC=\"", gc,
                            "\" Bidi_C=\"L\" EA=\"N\" LB=\"XX\" sc=\"Zzzz\" ccc=\"0\"/>" };
    for (size_t i = 0; i < sizeof parts / sizeof parts[0]; ++i) {
        const char* s = parts[i];
        while (*s) {
            if (out && pos < cap) out[pos] = *s;
            ++pos;
            ++s;
        }
    }
    if (out && pos < cap) out[pos] = '\0';
    ucsx_free(hex);
    return pos;
}
