#include "ucsx/ucsx_codec.h"

#include "ucsx_internal.h"

#include <string.h>

#define UCSX_INFINITY_SIGN "\xE2\x88\x9E"

ucsx_codec_options_t ucsx_codec_options_default(void) {
    ucsx_codec_options_t opts;
    opts.space = UCSX_SPACE_M;
    opts.form = UCSX_FORM_8;
    opts.max_nud = 0;
    return opts;
}

ucsx_codec_options_t ucsx_codec_options_make(ucsx_space_t space, ucsx_form_t form) {
    ucsx_codec_options_t opts;
    opts.space = space;
    opts.form = form;
    opts.max_nud = 0;
    return opts;
}

ucsx_status_t ucsx_codec_options_validate(const ucsx_codec_options_t* opts) {
    if (!opts) return UCSX_ERR_INVALID_ARGUMENT;
    if ((int)opts->space < 0 || (int)opts->space > (int)UCSX_SPACE_INFINITY) {
        return UCSX_ERR_INVALID_ARGUMENT;
    }
    if ((int)opts->form < 0 || (int)opts->form > (int)UCSX_FORM_32) {
        return UCSX_ERR_INVALID_ARGUMENT;
    }
    if (opts->max_nud > 0 && opts->max_nud < 6) {
        return UCSX_ERR_INVALID_ARGUMENT;
    }
    return UCSX_OK;
}

size_t ucsx_unit_width(ucsx_form_t form) {
    switch (form) {
        case UCSX_FORM_8: return 1;
        case UCSX_FORM_16: return 2;
        case UCSX_FORM_32: return 4;
        default: return 0;
    }
}

const char* ucsx_form_name(ucsx_form_t form) {
    switch (form) {
        case UCSX_FORM_8: return "8-bit";
        case UCSX_FORM_16: return "16-bit";
        case UCSX_FORM_32: return "32-bit";
        default: return "?";
    }
}

const char* ucsx_encoding_name(ucsx_space_t space, ucsx_form_t form) {
    switch (space) {
        case UCSX_SPACE_M:
            switch (form) {
                case UCSX_FORM_8: return "UTF-8";
                case UCSX_FORM_16: return "UTF-16";
                case UCSX_FORM_32: return "UTF-32";
            }
            break;
        case UCSX_SPACE_G:
            switch (form) {
                case UCSX_FORM_8: return "UTF-G-8";
                case UCSX_FORM_16: return "UTF-G-16";
                case UCSX_FORM_32: return "UTF-G-32";
            }
            break;
        case UCSX_SPACE_E:
            switch (form) {
                case UCSX_FORM_8: return "UTF-E-8";
                case UCSX_FORM_16: return "UTF-E-16";
                case UCSX_FORM_32: return "UTF-E-32";
            }
            break;
        case UCSX_SPACE_INFINITY:
            switch (form) {
                case UCSX_FORM_8: return "UTF-" UCSX_INFINITY_SIGN "-8";
                case UCSX_FORM_16: return "UTF-" UCSX_INFINITY_SIGN "-16";
                case UCSX_FORM_32: return "UTF-" UCSX_INFINITY_SIGN "-32";
            }
            break;
        default:
            break;
    }
    return "?";
}

const char* ucsx_scheme_name(
    ucsx_space_t space,
    ucsx_form_t form,
    ucsx_endianness_t endianness
) {
    const char* name = ucsx_encoding_name(space, form);
    if (form == UCSX_FORM_8) return name;
    switch (endianness) {
        case UCSX_ENDIAN_LITTLE:
            switch (space) {
                case UCSX_SPACE_M:
                    return form == UCSX_FORM_16 ? "UTF-16LE" : "UTF-32LE";
                case UCSX_SPACE_G:
                    return form == UCSX_FORM_16 ? "UTF-G-16LE" : "UTF-G-32LE";
                case UCSX_SPACE_E:
                    return form == UCSX_FORM_16 ? "UTF-E-16LE" : "UTF-E-32LE";
                case UCSX_SPACE_INFINITY:
                    return form == UCSX_FORM_16
                               ? "UTF-" UCSX_INFINITY_SIGN "-16LE"
                               : "UTF-" UCSX_INFINITY_SIGN "-32LE";
            }
            break;
        case UCSX_ENDIAN_BIG:
            switch (space) {
                case UCSX_SPACE_M:
                    return form == UCSX_FORM_16 ? "UTF-16BE" : "UTF-32BE";
                case UCSX_SPACE_G:
                    return form == UCSX_FORM_16 ? "UTF-G-16BE" : "UTF-G-32BE";
                case UCSX_SPACE_E:
                    return form == UCSX_FORM_16 ? "UTF-E-16BE" : "UTF-E-32BE";
                case UCSX_SPACE_INFINITY:
                    return form == UCSX_FORM_16
                               ? "UTF-" UCSX_INFINITY_SIGN "-16BE"
                               : "UTF-" UCSX_INFINITY_SIGN "-32BE";
            }
            break;
        default:
            break;
    }
    return name;
}

static ucsx_status_t ucsx_validate_value(
    const ucsx_codec_options_t* opts,
    const ucsx_uint* usv
) {
    ucsx_status_t st = ucsx_space_validate(opts->space, usv);
    if (st != UCSX_OK) return st;
    if (opts->space == UCSX_SPACE_INFINITY) {
        st = ucsx_nud_limit_check(usv, opts->max_nud);
    }
    return st;
}

/* Early bound for decoders: the space's own NUD maximum, or the declared
   UCS-X maxNUD for the unbounded space.  This never changes the accepted
   language; it only rejects impossible lengths before assembling a value. */
static size_t ucsx_decode_nud_guard(const ucsx_codec_options_t* opts) {
    if (opts->space == UCSX_SPACE_INFINITY) return opts->max_nud;
    return ucsx_space_max_nud(opts->space);
}

/* The early NUD guard reports a limit error; for a finite space the same
   condition is simply a value outside the space. */
static ucsx_status_t ucsx_map_decode_status(const ucsx_codec_options_t* opts, ucsx_status_t st) {
    if (st == UCSX_ERR_LIMIT_EXCEEDED && opts->space != UCSX_SPACE_INFINITY) {
        return UCSX_ERR_OUT_OF_RANGE;
    }
    return st;
}ucsx_status_t ucsx_encode_size(
    const ucsx_codec_options_t* opts,
    const ucsx_uint* usv,
    size_t* out_units
) {
    ucsx_status_t st = ucsx_codec_options_validate(opts);
    if (st != UCSX_OK) return st;
    if (!usv || !out_units) return UCSX_ERR_INVALID_ARGUMENT;
    st = ucsx_validate_value(opts, usv);
    if (st != UCSX_OK) return st;
    switch (opts->form) {
        case UCSX_FORM_8: *out_units = ucsx_utf8_unit_count(usv); break;
        case UCSX_FORM_16: *out_units = ucsx_utf16_unit_count(usv); break;
        case UCSX_FORM_32: *out_units = ucsx_utf32_unit_count(usv); break;
        default: return UCSX_ERR_INVALID_ARGUMENT;
    }
    return UCSX_OK;
}

ucsx_status_t ucsx_encode(
    const ucsx_codec_options_t* opts,
    const ucsx_uint* usv,
    void* out,
    size_t out_units,
    size_t* out_written
) {
    ucsx_status_t st = ucsx_codec_options_validate(opts);
    if (st != UCSX_OK) return st;
    if (!usv || !out_written) return UCSX_ERR_INVALID_ARGUMENT;
    st = ucsx_validate_value(opts, usv);
    if (st != UCSX_OK) return st;
    switch (opts->form) {
        case UCSX_FORM_8:
            return ucsx_utf8_encode(usv, (uint8_t*)out, out_units, out_written);
        case UCSX_FORM_16:
            return ucsx_utf16_encode(usv, (uint16_t*)out, out_units, out_written);
        case UCSX_FORM_32:
            return ucsx_utf32_encode(usv, (uint32_t*)out, out_units, out_written);
        default:
            return UCSX_ERR_INVALID_ARGUMENT;
    }
}

ucsx_status_t ucsx_encode_u64(
    const ucsx_codec_options_t* opts,
    uint64_t usv,
    void* out,
    size_t out_units,
    size_t* out_written
) {
    ucsx_uint value;
    ucsx_uint_init(&value);
    ucsx_status_t st = ucsx_uint_set_u64(&value, usv);
    if (st == UCSX_OK) {
        st = ucsx_encode(opts, &value, out, out_units, out_written);
    }
    ucsx_uint_free(&value);
    return st;
}

ucsx_status_t ucsx_decode(
    const ucsx_codec_options_t* opts,
    const void* in,
    size_t in_units,
    ucsx_uint* out_usv,
    size_t* out_read
) {
    ucsx_status_t st = ucsx_codec_options_validate(opts);
    if (st != UCSX_OK) return st;
    size_t guard = ucsx_decode_nud_guard(opts);
    if (!in || !out_usv || !out_read) return UCSX_ERR_INVALID_ARGUMENT;
    *out_read = 0;

    ucsx_uint value;
    ucsx_uint_init(&value);
    size_t read = 0;
    switch (opts->form) {
        case UCSX_FORM_8:
            st = ucsx_utf8_decode((const uint8_t*)in, in_units, guard, &value, &read);
            break;
        case UCSX_FORM_16:
            st = ucsx_utf16_decode((const uint16_t*)in, in_units, guard, &value, &read);
            break;
        case UCSX_FORM_32:
            st = ucsx_utf32_decode((const uint32_t*)in, in_units, guard, &value, &read);
            break;
        default:
            st = UCSX_ERR_INVALID_ARGUMENT;
            break;
    }
    st = ucsx_map_decode_status(opts, st);
    if (st != UCSX_OK) {
        ucsx_uint_free(&value);
        return st;
    }
    st = ucsx_validate_value(opts, &value);
    if (st != UCSX_OK) {
        ucsx_uint_free(&value);
        return st;
    }
    ucsx_uint_move(out_usv, &value);
    *out_read = read;
    return UCSX_OK;
}

ucsx_status_t ucsx_decode_u64(
    const ucsx_codec_options_t* opts,
    const void* in,
    size_t in_units,
    uint64_t* out_usv,
    size_t* out_read
) {
    if (!out_usv) return UCSX_ERR_INVALID_ARGUMENT;
    ucsx_uint value;
    ucsx_uint_init(&value);
    ucsx_status_t st = ucsx_decode(opts, in, in_units, &value, out_read);
    if (st == UCSX_OK) {
        st = ucsx_uint_to_u64(&value, out_usv);
    }
    ucsx_uint_free(&value);
    return st;
}

ucsx_status_t ucsx_validate(
    const ucsx_codec_options_t* opts,
    const void* in,
    size_t in_units,
    size_t* out_invalid_offset
) {
    ucsx_status_t st = ucsx_codec_options_validate(opts);
    if (st != UCSX_OK) return st;
    size_t guard = ucsx_decode_nud_guard(opts);
    if (!in && in_units > 0) return UCSX_ERR_INVALID_ARGUMENT;
    if (out_invalid_offset) *out_invalid_offset = 0;

    size_t offset = 0;
    while (offset < in_units) {
        ucsx_uint value;
        ucsx_uint_init(&value);
        size_t read = 0;
        size_t remaining = in_units - offset;
        const void* cursor;
        switch (opts->form) {
            case UCSX_FORM_8:
                cursor = (const uint8_t*)in + offset;
                st = ucsx_utf8_decode((const uint8_t*)cursor, remaining, guard, &value, &read);
                break;
            case UCSX_FORM_16:
                cursor = (const uint16_t*)in + offset;
                st = ucsx_utf16_decode((const uint16_t*)cursor, remaining, guard, &value, &read);
                break;
            case UCSX_FORM_32:
                cursor = (const uint32_t*)in + offset;
                st = ucsx_utf32_decode((const uint32_t*)cursor, remaining, guard, &value, &read);
                break;
            default:
                st = UCSX_ERR_INVALID_ARGUMENT;
                break;
        }
        if (st == UCSX_OK) {
            st = ucsx_validate_value(opts, &value);
        }
        st = ucsx_map_decode_status(opts, st);
        ucsx_uint_free(&value);
        if (st != UCSX_OK) {
            if (out_invalid_offset) *out_invalid_offset = offset;
            return st;
        }
        if (read == 0) return UCSX_ERR_INVALID_SEQUENCE; /* defensive */
        offset += read;
    }
    return UCSX_OK;
}

ucsx_status_t ucsx_char_count(
    const ucsx_codec_options_t* opts,
    const void* in,
    size_t in_units,
    size_t* out_count
) {
    if (!out_count) return UCSX_ERR_INVALID_ARGUMENT;
    *out_count = 0;
    ucsx_status_t st = ucsx_codec_options_validate(opts);
    if (st != UCSX_OK) return st;
    size_t guard = ucsx_decode_nud_guard(opts);
    if (!in && in_units > 0) return UCSX_ERR_INVALID_ARGUMENT;

    size_t offset = 0;
    size_t count = 0;
    while (offset < in_units) {
        ucsx_uint value;
        ucsx_uint_init(&value);
        size_t read = 0;
        size_t remaining = in_units - offset;
        switch (opts->form) {
            case UCSX_FORM_8:
                st = ucsx_utf8_decode((const uint8_t*)in + offset, remaining, guard, &value, &read);
                break;
            case UCSX_FORM_16:
                st = ucsx_utf16_decode((const uint16_t*)in + offset, remaining, guard, &value, &read);
                break;
            case UCSX_FORM_32:
                st = ucsx_utf32_decode((const uint32_t*)in + offset, remaining, guard, &value, &read);
                break;
            default:
                st = UCSX_ERR_INVALID_ARGUMENT;
                break;
        }
        if (st == UCSX_OK) {
            st = ucsx_validate_value(opts, &value);
        }
        st = ucsx_map_decode_status(opts, st);
        ucsx_uint_free(&value);
        if (st != UCSX_OK) return st;
        if (read == 0) return UCSX_ERR_INVALID_SEQUENCE; /* defensive */
        offset += read;
        ++count;
    }
    *out_count = count;
    return UCSX_OK;
}
