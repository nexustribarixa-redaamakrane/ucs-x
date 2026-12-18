#ifndef UCSX_CONVERT_H
#define UCSX_CONVERT_H

/**
 * @file ucsx_convert.h
 * @brief Conversion utilities: U+ notation, form conversion, serialization.
 */

#include "ucsx_codec.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Format a value in conventional U+ notation.
 *
 * At least four hexadecimal digits, uppercase, no superfluous leading zeros:
 * "U+0000", "U+10FFFF", "U+123456789".  The output is NUL-terminated when
 * @p cap > 0.
 */
ucsx_status_t ucsx_uint_to_u_string(
    const ucsx_uint* value,
    char* out,
    size_t cap,
    size_t* out_len
);

/**
 * @brief Parse U+ notation.
 *
 * Accepts an optional "U+" prefix, upper- or lowercase digits, and optional
 * underscores between digits ("U+FFF_FFFFFFFF_FFFFFFFF").
 */
ucsx_status_t ucsx_uint_from_u_string(const char* text, ucsx_uint* out);

/**
 * @brief Convert one code from one form/space to another.
 *
 * @param in_read  Receives the source units consumed (0 on error).
 */
ucsx_status_t ucsx_convert_one(
    const ucsx_codec_options_t* src,
    const void* in,
    size_t in_units,
    size_t* in_read,
    const ucsx_codec_options_t* dst,
    void* out,
    size_t out_units,
    size_t* out_written
);

/**
 * @brief Convert a complete source sequence.
 *
 * When @p out is NULL or @p out_units is 0, only the required destination
 * size is computed and returned in @p out_written.
 */
ucsx_status_t ucsx_convert_all(
    const ucsx_codec_options_t* src,
    const void* in,
    size_t in_units,
    const ucsx_codec_options_t* dst,
    void* out,
    size_t out_units,
    size_t* out_written
);

/**
 * @brief Serialize 16-/32-bit code units into bytes.
 *
 * @return Number of bytes written, or 0 when the capacity is insufficient.
 */
size_t ucsx_units_to_bytes(
    const void* units,
    size_t unit_count,
    ucsx_form_t form,
    ucsx_endianness_t endianness,
    uint8_t* out,
    size_t out_cap
);

/**
 * @brief Deserialize bytes into 16-/32-bit code units.
 *
 * @return Number of complete units read, or 0 on invalid parameters.  A
 *         trailing partial unit is ignored.
 */
size_t ucsx_units_from_bytes(
    const uint8_t* bytes,
    size_t byte_count,
    ucsx_form_t form,
    ucsx_endianness_t endianness,
    void* out,
    size_t out_cap_units
);

#ifdef __cplusplus
}
#endif

#endif /* UCSX_CONVERT_H */
