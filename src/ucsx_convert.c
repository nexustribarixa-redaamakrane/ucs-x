#include "ucsx/ucsx_convert.h"

#include "ucsx_internal.h"

#include <string.h>

ucsx_status_t ucsx_uint_to_u_string(
    const ucsx_uint* value,
    char* out,
    size_t cap,
    size_t* out_len
) {
    if (!value || !out || cap == 0) return UCSX_ERR_INVALID_ARGUMENT;
    size_t hex_len = ucsx_uint_hex_digit_count(value);
    if (hex_len == 0) hex_len = 1; /* zero is written as "0" */
    size_t digits = hex_len < 4 ? 4 : hex_len;
    if (cap < 2 + digits + 1) return UCSX_ERR_BUFFER_TOO_SMALL;

    out[0] = 'U';
    out[1] = '+';
    size_t pad = digits - hex_len;
    memset(out + 2, '0', pad);
    size_t written = 0;
    ucsx_status_t st = ucsx_uint_to_hex(value, out + 2 + pad, cap - 2 - pad, &written);
    if (st != UCSX_OK) return st;
    if (out_len) *out_len = 2 + pad + written;
    return UCSX_OK;
}

static bool ucsx_is_hex_digit(char c) {
    return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F');
}

static unsigned ucsx_hex_digit_value(char c) {
    if (c <= '9') return (unsigned)(c - '0');
    if (c >= 'a') return (unsigned)(c - 'a' + 10);
    return (unsigned)(c - 'A' + 10);
}

ucsx_status_t ucsx_uint_from_u_string(const char* text, ucsx_uint* out) {
    if (!text || !out) return UCSX_ERR_INVALID_ARGUMENT;
    const char* p = text;
    if (p[0] == 'U' && p[1] == '+') {
        p += 2;
    }
    if (*p == '\0') return UCSX_ERR_INVALID_ARGUMENT;

    /* Validate first: an invalid string must not change the output. */
    bool saw_digit = false;
    for (const char* q = p; *q; ++q) {
        if (*q == '_') {
            if (!saw_digit || !ucsx_is_hex_digit(q[1])) return UCSX_ERR_INVALID_ARGUMENT;
            continue;
        }
        if (!ucsx_is_hex_digit(*q)) return UCSX_ERR_INVALID_ARGUMENT;
        saw_digit = true;
    }

    ucsx_uint value;
    ucsx_uint_init(&value);
    for (; *p; ++p) {
        if (*p == '_') continue;
        ucsx_status_t st = ucsx_uint_shift_or(&value, 4, ucsx_hex_digit_value(*p));
        if (st != UCSX_OK) {
            ucsx_uint_free(&value);
            return st;
        }
    }
    ucsx_uint_move(out, &value);
    return UCSX_OK;
}

ucsx_status_t ucsx_convert_one(
    const ucsx_codec_options_t* src,
    const void* in,
    size_t in_units,
    size_t* in_read,
    const ucsx_codec_options_t* dst,
    void* out,
    size_t out_units,
    size_t* out_written
) {
    if (!src || !dst || !in || !in_read || !out_written) return UCSX_ERR_INVALID_ARGUMENT;
    *in_read = 0;
    ucsx_uint value;
    ucsx_uint_init(&value);
    size_t read = 0;
    ucsx_status_t st = ucsx_decode(src, in, in_units, &value, &read);
    if (st == UCSX_OK) {
        st = ucsx_encode(dst, &value, out, out_units, out_written);
    }
    if (st == UCSX_OK) {
        *in_read = read;
    }
    ucsx_uint_free(&value);
    return st;
}

ucsx_status_t ucsx_convert_all(
    const ucsx_codec_options_t* src,
    const void* in,
    size_t in_units,
    const ucsx_codec_options_t* dst,
    void* out,
    size_t out_units,
    size_t* out_written
) {
    if (!src || !dst || !out_written) return UCSX_ERR_INVALID_ARGUMENT;
    if (!in && in_units > 0) return UCSX_ERR_INVALID_ARGUMENT;
    *out_written = 0;

    size_t src_width = ucsx_unit_width(src->form);
    size_t dst_width = ucsx_unit_width(dst->form);
    size_t in_offset = 0;
    size_t out_offset = 0;

    while (in_offset < in_units) {
        ucsx_uint value;
        ucsx_uint_init(&value);
        size_t read = 0;
        const uint8_t* cursor = (const uint8_t*)in + in_offset * src_width;
        ucsx_status_t st = ucsx_decode(src, cursor, in_units - in_offset, &value, &read);
        if (st == UCSX_OK) {
            size_t need = 0;
            st = ucsx_encode_size(dst, &value, &need);
            if (st == UCSX_OK) {
                if (out) {
                    if (need > out_units - out_offset) {
                        *out_written = out_offset + need;
                        ucsx_uint_free(&value);
                        return UCSX_ERR_BUFFER_TOO_SMALL;
                    }
                    size_t written = 0;
                    st = ucsx_encode(dst, &value,
                                     (uint8_t*)out + out_offset * dst_width,
                                     out_units - out_offset, &written);
                    out_offset += written;
                } else {
                    out_offset += need;
                }
            }
        }
        ucsx_uint_free(&value);
        if (st != UCSX_OK) return st;
        in_offset += read;
    }
    *out_written = out_offset;
    return UCSX_OK;
}

size_t ucsx_units_to_bytes(
    const void* units,
    size_t unit_count,
    ucsx_form_t form,
    ucsx_endianness_t endianness,
    uint8_t* out,
    size_t out_cap
) {
    if (!units || !out) return 0;
    size_t width = ucsx_unit_width(form);
    if (width == 0) return 0;
    if (unit_count > SIZE_MAX / width) return 0;
    size_t total = unit_count * width;
    if (total > out_cap) return 0;
    if (width == 1) {
        memcpy(out, units, unit_count);
        return total;
    }
    bool little = endianness == UCSX_ENDIAN_LITTLE;
    for (size_t i = 0; i < unit_count; ++i) {
        uint32_t u = (width == 2) ? ((const uint16_t*)units)[i]
                                 : ((const uint32_t*)units)[i];
        for (size_t b = 0; b < width; ++b) {
            size_t shift = little ? b : (width - 1 - b);
            out[i * width + b] = (uint8_t)((u >> (8 * shift)) & 0xFFu);
        }
    }
    return total;
}

size_t ucsx_units_from_bytes(
    const uint8_t* bytes,
    size_t byte_count,
    ucsx_form_t form,
    ucsx_endianness_t endianness,
    void* out,
    size_t out_cap_units
) {
    if (!bytes || !out) return 0;
    size_t width = ucsx_unit_width(form);
    if (width == 0) return 0;
    size_t units = byte_count / width;
    if (units > out_cap_units) units = out_cap_units;
    if (width == 1) {
        memcpy(out, bytes, units);
        return units;
    }
    bool little = endianness == UCSX_ENDIAN_LITTLE;
    for (size_t i = 0; i < units; ++i) {
        uint32_t u = 0;
        for (size_t b = 0; b < width; ++b) {
            size_t shift = little ? b : (width - 1 - b);
            u |= (uint32_t)bytes[i * width + b] << (8 * shift);
        }
        if (width == 2) {
            ((uint16_t*)out)[i] = (uint16_t)u;
        } else {
            ((uint32_t*)out)[i] = u;
        }
    }
    return units;
}
