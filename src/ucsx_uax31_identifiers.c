#include "ucsx/ucsx_alloc.h"
#include "ucsx/uax/ucsx_uax31_identifiers.h"

#include "ucsx_internal.h"

#include "unicodoid/uax/uax31_identifiers.h"


static bool ucsx_base_query(const ucsx_uint* value, bool (*query)(uint32_t)) {
    uint32_t cp = 0;
    if (!ucsx_internal_is_ucsm(value, &cp)) return false;
    return query(cp);
}

bool ucsx_uax31_is_xid_start(const ucsx_uint* value) {
    return ucsx_base_query(value, unicodoid_uax31_is_xid_start);
}

bool ucsx_uax31_is_xid_continue(const ucsx_uint* value) {
    return ucsx_base_query(value, unicodoid_uax31_is_xid_continue);
}

bool ucsx_uax31_is_id_start(const ucsx_uint* value) {
    return ucsx_base_query(value, unicodoid_uax31_is_id_start);
}

bool ucsx_uax31_is_id_continue(const ucsx_uint* value) {
    return ucsx_base_query(value, unicodoid_uax31_is_id_continue);
}

bool ucsx_uax31_is_valid(const ucsx_uint* values, size_t length) {
    if (!values || length == 0) return false;
    for (size_t i = 0; i < length; ++i) {
        if (i == 0) {
            if (!ucsx_uax31_is_xid_start(&values[i])) return false;
        } else if (!ucsx_uax31_is_xid_continue(&values[i]) &&
                   !ucsx_uint_equals_u64(&values[i], 0x200C) &&
                   !ucsx_uint_equals_u64(&values[i], 0x200D)) {
            return false;
        }
    }
    return true;
}

bool ucsx_uax31_is_nfkc_stable(const ucsx_uint* values, size_t length) {
    if (!values && length > 0) return false;
    if (length == 0) return true;
    uint32_t* scalars = NULL;
    if (ucsx_internal_to_scalars(values, length, &scalars) != UCSX_OK) return false;
    bool stable = unicodoid_uax31_is_nfkc_stable(scalars, length);
    ucsx_free(scalars);
    return stable;
}
