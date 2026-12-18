#ifndef UCSX_CODEC_H
#define UCSX_CODEC_H

/**
 * @file ucsx_codec.h
 * @brief Encoding and decoding across the nine UCS-X transformation formats.
 *
 * A codec is described by three parameters: the character space, the
 * encoding form, and (for UCS-∞) an optional maxNUD conformance limit.
 *
 * For the 16- and 32-bit forms, buffers are arrays of uint16_t / uint32_t code
 * units; byte order belongs to the encoding scheme and is handled by the
 * Unicodoid adapter (ucsx_systems.h).  For the 8-bit forms, buffers are bytes.
 */

#include "ucsx_types.h"
#include "ucsx_space.h"
#include "ucsx_uint.h"

#ifdef __cplusplus
extern "C" {
#endif

/** Encoding forms: 8-, 16- and 32-bit code units. */
typedef enum ucsx_form {
    UCSX_FORM_8  = 0,
    UCSX_FORM_16 = 1,
    UCSX_FORM_32 = 2
} ucsx_form_t;

/** Byte order of the 16-/32-bit encoding schemes. */
typedef enum ucsx_endianness {
    UCSX_ENDIAN_NONE   = 0, /**< 8-bit forms, or scheme default (big-endian) */
    UCSX_ENDIAN_BIG    = 1,
    UCSX_ENDIAN_LITTLE = 2
} ucsx_endianness_t;

/** Complete codec configuration. */
typedef struct ucsx_codec_options {
    ucsx_space_t space;   /**< Character space */
    ucsx_form_t  form;    /**< Encoding form */
    size_t       max_nud; /**< UCS-∞ conformance limit; 0 = unbounded */
} ucsx_codec_options_t;

/** Default options: UCS-M, 8-bit form. */
ucsx_codec_options_t ucsx_codec_options_default(void);

/** Options for @p space and @p form with no maxNUD limit. */
ucsx_codec_options_t ucsx_codec_options_make(ucsx_space_t space, ucsx_form_t form);

/** Validate the option fields. */
ucsx_status_t ucsx_codec_options_validate(const ucsx_codec_options_t* opts);

/** Unit width in bytes: 1, 2 or 4. */
size_t ucsx_unit_width(ucsx_form_t form);

/** Form name: "8-bit", "16-bit", "32-bit". */
const char* ucsx_form_name(ucsx_form_t form);

/**
 * @brief Encoding-form name ("UTF-8", "UTF-G-8", "UTF-E-16", "UTF-∞-32", ...).
 *
 * The infinity sign is spelled as UTF-8 in the returned string.
 */
const char* ucsx_encoding_name(ucsx_space_t space, ucsx_form_t form);

/**
 * @brief Encoding-scheme name, adding LE/BE for 16/32-bit forms.
 *
 * UCSX_ENDIAN_NONE yields the form name (the scheme default is big-endian).
 */
const char* ucsx_scheme_name(
    ucsx_space_t space,
    ucsx_form_t form,
    ucsx_endianness_t endianness
);

/** Exact number of code units for @p usv in @p opts. */
ucsx_status_t ucsx_encode_size(
    const ucsx_codec_options_t* opts,
    const ucsx_uint* usv,
    size_t* out_units
);

/**
 * @brief Encode one scalar value.
 *
 * On UCSX_ERR_BUFFER_TOO_SMALL, @p out_written receives the required unit
 * count.  On any other error, nothing is written.
 */
ucsx_status_t ucsx_encode(
    const ucsx_codec_options_t* opts,
    const ucsx_uint* usv,
    void* out,
    size_t out_units,
    size_t* out_written
);

/** Encode one 64-bit scalar value. */
ucsx_status_t ucsx_encode_u64(
    const ucsx_codec_options_t* opts,
    uint64_t usv,
    void* out,
    size_t out_units,
    size_t* out_written
);

/**
 * @brief Decode one code.
 *
 * Consumes zero units on error.  Values that are well-formed but outside the
 * character space report UCSX_ERR_OUT_OF_RANGE, above the maxNUD limit
 * UCSX_ERR_LIMIT_EXCEEDED, and surrogates UCSX_ERR_SURROGATE.
 */
ucsx_status_t ucsx_decode(
    const ucsx_codec_options_t* opts,
    const void* in,
    size_t in_units,
    ucsx_uint* out_usv,
    size_t* out_read
);

/** Decode one code whose value must fit in 64 bits. */
ucsx_status_t ucsx_decode_u64(
    const ucsx_codec_options_t* opts,
    const void* in,
    size_t in_units,
    uint64_t* out_usv,
    size_t* out_read
);

/**
 * @brief Validate a complete unit sequence.
 *
 * @param out_invalid_offset Receives the unit offset of the first bad code.
 */
ucsx_status_t ucsx_validate(
    const ucsx_codec_options_t* opts,
    const void* in,
    size_t in_units,
    size_t* out_invalid_offset
);

/** Count the codes in a complete unit sequence. */
ucsx_status_t ucsx_char_count(
    const ucsx_codec_options_t* opts,
    const void* in,
    size_t in_units,
    size_t* out_count
);

#ifdef __cplusplus
}
#endif

#endif /* UCSX_CODEC_H */
