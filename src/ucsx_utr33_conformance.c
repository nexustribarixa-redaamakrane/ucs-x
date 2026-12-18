#include "ucsx/utr/ucsx_utr33_conformance.h"

#include "ucsx/ucsx_space.h"

#include "unicodoid/utr/utr33_conformance.h"

const char* ucsx_utr33_level_name(int level) {
    return unicodoid_utr33_level_name(level);
}

bool ucsx_utr33_max_nud_is_standard(size_t max_nud) {
    if (max_nud == 6 || max_nud == 8 || max_nud == 16) return true;
    return max_nud >= 32 && (max_nud & (max_nud - 1)) == 0;
}

static ucsx_status_t ucsx_utr33_check_fields(ucsx_space_t space, size_t max_nud) {
    if ((int)space < 0 || space > UCSX_SPACE_INFINITY) return UCSX_ERR_INVALID_ARGUMENT;
    if (max_nud != 0 && !ucsx_utr33_max_nud_is_standard(max_nud)) {
        return UCSX_ERR_INVALID_ARGUMENT;
    }
    if (space == UCSX_SPACE_INFINITY) {
        if (max_nud != 0 && max_nud < 32) return UCSX_ERR_INVALID_ARGUMENT;
    } else if (max_nud != 0) {
        if (max_nud != ucsx_space_max_nud(space)) return UCSX_ERR_INVALID_ARGUMENT;
    }
    return UCSX_OK;
}

ucsx_status_t ucsx_utr33_declare(
    ucsx_space_t space,
    size_t max_nud,
    unsigned forms_mask,
    ucsx_conformance_declaration_t* out
) {
    if (!out) return UCSX_ERR_INVALID_ARGUMENT;
    if (forms_mask == 0 || (forms_mask & ~(UCSX_CONFORM_8BIT | UCSX_CONFORM_16BIT | UCSX_CONFORM_32BIT)) != 0) {
        return UCSX_ERR_INVALID_ARGUMENT;
    }
    ucsx_status_t st = ucsx_utr33_check_fields(space, max_nud);
    if (st != UCSX_OK) return st;
    out->space = space;
    out->max_nud = max_nud;
    out->forms_mask = forms_mask;
    out->ucsx_compatible = true;
    return UCSX_OK;
}

ucsx_status_t ucsx_utr33_validate_declaration(const ucsx_conformance_declaration_t* decl) {
    if (!decl) return UCSX_ERR_INVALID_ARGUMENT;
    if (!decl->ucsx_compatible) return UCSX_ERR_INVALID_ARGUMENT;
    if (decl->forms_mask == 0 ||
        (decl->forms_mask & ~(UCSX_CONFORM_8BIT | UCSX_CONFORM_16BIT | UCSX_CONFORM_32BIT)) != 0) {
        return UCSX_ERR_INVALID_ARGUMENT;
    }
    return ucsx_utr33_check_fields(decl->space, decl->max_nud);
}

ucsx_status_t ucsx_utr33_check_stream(
    const ucsx_conformance_declaration_t* decl,
    ucsx_form_t form,
    const void* in,
    size_t in_units,
    size_t* out_invalid_offset
) {
    ucsx_status_t st = ucsx_utr33_validate_declaration(decl);
    if (st != UCSX_OK) return st;
    unsigned bit = (form == UCSX_FORM_8) ? UCSX_CONFORM_8BIT
                 : (form == UCSX_FORM_16) ? UCSX_CONFORM_16BIT
                 : (form == UCSX_FORM_32) ? UCSX_CONFORM_32BIT : 0;
    if (bit == 0 || (decl->forms_mask & bit) == 0) return UCSX_ERR_INVALID_ARGUMENT;

    ucsx_codec_options_t opts = ucsx_codec_options_make(decl->space, form);
    opts.max_nud = decl->max_nud;
    return ucsx_validate(&opts, in, in_units, out_invalid_offset);
}
