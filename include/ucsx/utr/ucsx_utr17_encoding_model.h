#ifndef UCSX_UTR17_ENCODING_MODEL_H
#define UCSX_UTR17_ENCODING_MODEL_H

/**
 * @file ucsx_utr17_encoding_model.h
 * @brief UTR #17 Unicode Character Encoding Model for UCS-X.
 *
 * UCS-X formalizes the model's four layers for its own spaces:
 *
 *   character repertoire -> code points -> code units -> encoding forms
 *   -> encoding schemes.
 *
 * The table enumerates every combination of character space, encoding form
 * and byte-order scheme, with its unit width and its maximum code length for
 * a bounded space (0 units = unbounded).
 */

#include "ucsx/ucsx_codec.h"

#ifdef __cplusplus
extern "C" {
#endif

/** One row of the UCS-X encoding model. */
typedef struct ucsx_encoding_model_entry {
    ucsx_space_t space;
    ucsx_form_t form;
    ucsx_endianness_t scheme;
    size_t code_unit_bits;  /**< 8, 16 or 32 */
    size_t max_code_units;  /**< 0 when the space is unbounded */
    const char* form_name;  /**< e.g. "UTF-E-16" */
    const char* scheme_name;/**< e.g. "UTF-E-16LE" */
} ucsx_encoding_model_entry_t;

/** Number of model entries (4 spaces x 5 schemes for 8/16/32). */
size_t ucsx_utr17_entry_count(void);

/** Entry at @p index, or false when out of range. */
bool ucsx_utr17_entry_at(size_t index, ucsx_encoding_model_entry_t* out);

/** Entry for an exact space/form/scheme combination. */
bool ucsx_utr17_find(
    ucsx_space_t space,
    ucsx_form_t form,
    ucsx_endianness_t scheme,
    ucsx_encoding_model_entry_t* out
);

/**
 * @brief Maximum code point of a space.
 * @return false for UCS-∞ (unbounded).
 */
bool ucsx_utr17_max_code_point(ucsx_space_t space, uint64_t* out_max);

/** True when the value is a scalar value of the space. */
bool ucsx_utr17_is_valid_scalar(ucsx_space_t space, const ucsx_uint* value);

#ifdef __cplusplus
}
#endif

#endif /* UCSX_UTR17_ENCODING_MODEL_H */
