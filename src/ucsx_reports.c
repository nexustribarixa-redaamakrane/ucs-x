#include "ucsx/ucsx_reports.h"

#include "ucsx_internal.h"

#include "unicodoid/uax/uax38_unihan.h"
#include "unicodoid/uax/uax45_usource_ideographs.h"
#include "unicodoid/uax/uax53_arabic_mark_rendering.h"
#include "unicodoid/uax/uax57_unikemet.h"
#include "unicodoid/uax/uax60_ea_script_data.h"
#include "unicodoid/uts/uts37_ivd.h"
#include "unicodoid/uts/uts46_idna_compat.h"
#include "unicodoid/utr/utr54_mongolian.h"
#include "unicodoid/utr/utr56_cuneiform_signlists.h"

/* Delegate a boolean scalar query for UCS-M; false otherwise. */
static bool base_query(const ucsx_uint* value, bool (*query)(uint32_t)) {
    uint32_t cp = 0;
    if (!ucsx_internal_is_ucsm(value, &cp)) return false;
    return query(cp);
}

bool ucsx_uax38_is_unified_ideograph(const ucsx_uint* value) {
    return base_query(value, unicodoid_uax38_is_unified_ideograph);
}

bool ucsx_uax38_is_cjk_block(const ucsx_uint* value) {
    return base_query(value, unicodoid_uax38_is_cjk_block);
}

bool ucsx_uax45_is_usource(const ucsx_uint* value) {
    return base_query(value, unicodoid_uax45_is_usource);
}

uint8_t ucsx_uax53_joining_type(const ucsx_uint* value) {
    uint32_t cp = 0;
    if (!ucsx_internal_is_ucsm(value, &cp)) return (uint8_t)UNICODOID_JT_U;
    return unicodoid_uax53_joining_type(cp);
}

bool ucsx_uax53_is_joining_transparent(const ucsx_uint* value) {
    return base_query(value, unicodoid_uax53_is_joining_transparent);
}

bool ucsx_uax57_is_hieroglyph(const ucsx_uint* value) {
    return base_query(value, unicodoid_uax57_is_hieroglyph);
}

bool ucsx_uax60_is_ea_script(const ucsx_uint* value) {
    return base_query(value, unicodoid_uax60_is_ea_script);
}

bool ucsx_uts37_is_variation_selector(const ucsx_uint* value) {
    return base_query(value, unicodoid_uts37_is_variation_selector);
}

int ucsx_uts46_disposition(const ucsx_uint* value) {
    uint32_t cp = 0;
    if (!ucsx_internal_is_ucsm(value, &cp)) {
        return (int)UNICODOID_UTS46_DISALLOWED;
    }
    return unicodoid_uts46_disposition(cp);
}

bool ucsx_uts51_is_emoji(const ucsx_uint* value) {
    uint32_t cp = 0;
    if (!ucsx_internal_is_ucsm(value, &cp)) return false;
    return unicodoid_ucd_has_binary_property(cp, UNICODOID_BP_EMOJI);
}

bool ucsx_utr54_is_mongolian(const ucsx_uint* value) {
    return base_query(value, unicodoid_utr54_is_mongolian);
}

bool ucsx_utr56_is_cuneiform(const ucsx_uint* value) {
    return base_query(value, unicodoid_utr56_is_cuneiform);
}
