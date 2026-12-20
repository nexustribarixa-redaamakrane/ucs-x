#include "ucsx/ucsx_alloc.h"
#include "ucsx/uts/ucsx_uts39_security.h"

#include "ucsx_internal.h"

#include "unicodoid/uax/uax31_identifiers.h"
#include "unicodoid/uts/uts39_security.h"


bool ucsx_uts39_is_restricted(const ucsx_uint* value) {
    if (!value) return true;
    uint32_t cp = 0;
    if (!ucsx_internal_is_ucsm(value, &cp)) return true;
    if (unicodoid_uts39_is_default_ignorable(cp)) return true;
    if (unicodoid_uax31_is_xid_start(cp) || unicodoid_uax31_is_xid_continue(cp)) return false;
    return true;
}

size_t ucsx_uts39_confusable(const ucsx_uint* value, ucsx_uint* out, size_t cap) {
    if (!value) return 0;
    uint32_t cp = 0;
    if (!ucsx_internal_is_ucsm(value, &cp)) {
        if (out && cap >= 1) (void)ucsx_uint_copy(&out[0], value);
        return 1;
    }
    uint32_t mapped[16];
    size_t need = unicodoid_uts39_confusable(cp, mapped, 16);
    if (need == 0) {
        mapped[0] = cp;
        need = 1;
    }
    if (out && cap >= need) {
        for (size_t i = 0; i < need && i < 16; ++i) {
            (void)ucsx_uint_set_u64(&out[i], mapped[i]);
        }
    }
    return need;
}

/* Count or write the skeleton.  When write is true, out must have capacity. */
static ucsx_status_t ucsx_skeleton_pass(
    const ucsx_uint* values,
    size_t length,
    ucsx_uint* out,
    size_t cap,
    size_t* out_total,
    bool write
) {
    size_t total = 0;
    size_t i = 0;
    while (i < length) {
        uint32_t cp = 0;
        if (!ucsx_internal_is_ucsm(&values[i], &cp)) {
            if (write) {
                if (total >= cap) return UCSX_ERR_BUFFER_TOO_SMALL;
                ucsx_status_t st = ucsx_uint_copy(&out[total], &values[i]);
                if (st != UCSX_OK) return st;
            }
            ++total;
            ++i;
            continue;
        }
        size_t run_start = i;
        while (i < length && ucsx_internal_is_ucsm(&values[i], NULL)) ++i;
        size_t run_len = i - run_start;
        if (run_len > SIZE_MAX / sizeof(uint32_t)) return UCSX_ERR_OVERFLOW;
        uint32_t* run = (uint32_t*)ucsx_malloc(run_len * sizeof(uint32_t));
        if (!run) return UCSX_ERR_ALLOCATION_FAILED;
        for (size_t j = 0; j < run_len; ++j) {
            (void)ucsx_internal_is_ucsm(&values[run_start + j], &run[j]);
        }
        size_t need = unicodoid_uts39_skeleton(run, run_len, NULL, 0);
        if (need == 0) {
            ucsx_free(run);
            continue;
        }
        if (write) {
            uint32_t* mapped = (uint32_t*)ucsx_malloc(need * sizeof(uint32_t));
            if (!mapped) {
                ucsx_free(run);
                return UCSX_ERR_ALLOCATION_FAILED;
            }
            size_t got = unicodoid_uts39_skeleton(run, run_len, mapped, need);
            if (got > need) got = need;
            for (size_t j = 0; j < got; ++j) {
                if (total >= cap) {
                    ucsx_free(mapped);
                    ucsx_free(run);
                    return UCSX_ERR_BUFFER_TOO_SMALL;
                }
                ucsx_status_t st = ucsx_uint_set_u64(&out[total], mapped[j]);
                if (st != UCSX_OK) {
                    ucsx_free(mapped);
                    ucsx_free(run);
                    return st;
                }
                ++total;
            }
            ucsx_free(mapped);
        } else {
            total += need;
        }
        ucsx_free(run);
    }
    *out_total = total;
    return UCSX_OK;
}

ucsx_status_t ucsx_uts39_skeleton(
    const ucsx_uint* values,
    size_t length,
    ucsx_uint* out,
    size_t cap,
    size_t* out_written
) {
    if ((!values && length > 0) || !out_written) return UCSX_ERR_INVALID_ARGUMENT;
    *out_written = 0;
    size_t required = 0;
    ucsx_status_t st = ucsx_skeleton_pass(values, length, NULL, 0, &required, false);
    if (st != UCSX_OK) return st;
    if (!out || cap < required) {
        *out_written = required;
        return UCSX_ERR_BUFFER_TOO_SMALL;
    }
    size_t written = 0;
    st = ucsx_skeleton_pass(values, length, out, cap, &written, true);
    if (st == UCSX_OK) *out_written = written;
    return st;
}

bool ucsx_uts39_are_confusable(
    const ucsx_uint* a,
    size_t a_len,
    const ucsx_uint* b,
    size_t b_len
) {
    size_t na = 0;
    size_t nb = 0;
    if (ucsx_uts39_skeleton(a, a_len, NULL, 0, &na) != UCSX_ERR_BUFFER_TOO_SMALL) return false;
    if (ucsx_uts39_skeleton(b, b_len, NULL, 0, &nb) != UCSX_ERR_BUFFER_TOO_SMALL) return false;

    ucsx_uint* sa = (ucsx_uint*)ucsx_malloc((na ? na : 1) * sizeof(ucsx_uint));
    ucsx_uint* sb = (ucsx_uint*)ucsx_malloc((nb ? nb : 1) * sizeof(ucsx_uint));
    if (!sa || !sb) {
        ucsx_free(sa);
        ucsx_free(sb);
        return false;
    }
    for (size_t i = 0; i < na; ++i) ucsx_uint_init(&sa[i]);
    for (size_t i = 0; i < nb; ++i) ucsx_uint_init(&sb[i]);

    bool equal = false;
    size_t wa = 0;
    size_t wb = 0;
    if (ucsx_uts39_skeleton(a, a_len, sa, na, &wa) == UCSX_OK &&
        ucsx_uts39_skeleton(b, b_len, sb, nb, &wb) == UCSX_OK &&
        wa == wb) {
        equal = true;
        for (size_t i = 0; i < wa; ++i) {
            if (ucsx_uint_cmp(&sa[i], &sb[i]) != 0) {
                equal = false;
                break;
            }
        }
    }
    for (size_t i = 0; i < na; ++i) ucsx_uint_free(&sa[i]);
    for (size_t i = 0; i < nb; ++i) ucsx_uint_free(&sb[i]);
    ucsx_free(sa);
    ucsx_free(sb);
    return equal;
}
