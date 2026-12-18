#include "ucsx/utr/ucsx_utr17_encoding_model.h"

#include "ucsx/ucsx_space.h"

typedef struct ucsx_model_row {
    ucsx_space_t space;
    ucsx_form_t form;
    ucsx_endianness_t scheme;
    size_t max_units;
} ucsx_model_row_t;

static const ucsx_model_row_t s_rows[] = {
    { UCSX_SPACE_M, UCSX_FORM_8,  UCSX_ENDIAN_NONE,   4 },
    { UCSX_SPACE_M, UCSX_FORM_16, UCSX_ENDIAN_BIG,    2 },
    { UCSX_SPACE_M, UCSX_FORM_16, UCSX_ENDIAN_LITTLE, 2 },
    { UCSX_SPACE_M, UCSX_FORM_32, UCSX_ENDIAN_BIG,    1 },
    { UCSX_SPACE_M, UCSX_FORM_32, UCSX_ENDIAN_LITTLE, 1 },
    { UCSX_SPACE_G, UCSX_FORM_8,  UCSX_ENDIAN_NONE,   6 },
    { UCSX_SPACE_G, UCSX_FORM_16, UCSX_ENDIAN_BIG,    4 },
    { UCSX_SPACE_G, UCSX_FORM_16, UCSX_ENDIAN_LITTLE, 4 },
    { UCSX_SPACE_G, UCSX_FORM_32, UCSX_ENDIAN_BIG,    1 },
    { UCSX_SPACE_G, UCSX_FORM_32, UCSX_ENDIAN_LITTLE, 1 },
    { UCSX_SPACE_E, UCSX_FORM_8,  UCSX_ENDIAN_NONE,   13 },
    { UCSX_SPACE_E, UCSX_FORM_16, UCSX_ENDIAN_BIG,    8 },
    { UCSX_SPACE_E, UCSX_FORM_16, UCSX_ENDIAN_LITTLE, 8 },
    { UCSX_SPACE_E, UCSX_FORM_32, UCSX_ENDIAN_BIG,    3 },
    { UCSX_SPACE_E, UCSX_FORM_32, UCSX_ENDIAN_LITTLE, 3 },
    { UCSX_SPACE_INFINITY, UCSX_FORM_8,  UCSX_ENDIAN_NONE,   0 },
    { UCSX_SPACE_INFINITY, UCSX_FORM_16, UCSX_ENDIAN_BIG,    0 },
    { UCSX_SPACE_INFINITY, UCSX_FORM_16, UCSX_ENDIAN_LITTLE, 0 },
    { UCSX_SPACE_INFINITY, UCSX_FORM_32, UCSX_ENDIAN_BIG,    0 },
    { UCSX_SPACE_INFINITY, UCSX_FORM_32, UCSX_ENDIAN_LITTLE, 0 },
};

static void ucsx_fill_entry(const ucsx_model_row_t* row, ucsx_encoding_model_entry_t* out) {
    out->space = row->space;
    out->form = row->form;
    out->scheme = row->scheme;
    out->code_unit_bits = ucsx_unit_width(row->form) * 8;
    out->max_code_units = row->max_units;
    out->form_name = ucsx_encoding_name(row->space, row->form);
    out->scheme_name = ucsx_scheme_name(row->space, row->form, row->scheme);
}

size_t ucsx_utr17_entry_count(void) {
    return sizeof s_rows / sizeof s_rows[0];
}

bool ucsx_utr17_entry_at(size_t index, ucsx_encoding_model_entry_t* out) {
    if (index >= ucsx_utr17_entry_count() || !out) return false;
    ucsx_fill_entry(&s_rows[index], out);
    return true;
}

bool ucsx_utr17_find(
    ucsx_space_t space,
    ucsx_form_t form,
    ucsx_endianness_t scheme,
    ucsx_encoding_model_entry_t* out
) {
    if (form == UCSX_FORM_8) scheme = UCSX_ENDIAN_NONE;
    if (form != UCSX_FORM_8 && scheme == UCSX_ENDIAN_NONE) scheme = UCSX_ENDIAN_BIG;
    for (size_t i = 0; i < ucsx_utr17_entry_count(); ++i) {
        if (s_rows[i].space == space && s_rows[i].form == form && s_rows[i].scheme == scheme) {
            if (out) ucsx_fill_entry(&s_rows[i], out);
            return true;
        }
    }
    return false;
}

bool ucsx_utr17_max_code_point(ucsx_space_t space, uint64_t* out_max) {
    return ucsx_space_max_u64(space, out_max);
}

bool ucsx_utr17_is_valid_scalar(ucsx_space_t space, const ucsx_uint* value) {
    return ucsx_space_validate(space, value) == UCSX_OK;
}
