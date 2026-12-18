#ifndef UCSX_UAX34_NAMED_SEQUENCES_H
#define UCSX_UAX34_NAMED_SEQUENCES_H

/**
 * @file ucsx_uax34_named_sequences.h
 * @brief UAX #34 Unicode Named Character Sequences for UCS-X.
 *
 * Named sequences exist only for UCS-M characters: a name is a Unicode name,
 * and extended code points have none.  Any sequence containing an extended
 * value is therefore never a named sequence.
 */

#include "ucsx/ucsx_uint.h"

#ifdef __cplusplus
extern "C" {
#endif

/** Number of registered named sequences (delegates to the SDK). */
size_t ucsx_uax34_count(void);

/** Name of the named sequence at @p index, or NULL when out of range. */
const char* ucsx_uax34_name_at(size_t index);

/**
 * @brief Look up a sequence by exact name.
 *
 * @param out         Destination array, or NULL to query.
 * @param out_length  Receives the sequence length.
 *
 * @return UCSX_OK, UCSX_ERR_NOT_FOUND, UCSX_ERR_BUFFER_TOO_SMALL,
 *         UCSX_ERR_ALLOCATION_FAILED or UCSX_ERR_INVALID_ARGUMENT.
 */
ucsx_status_t ucsx_uax34_sequence_for_name(
    const char* name,
    ucsx_uint* out,
    size_t cap,
    size_t* out_length
);

/**
 * @brief Name of a registered sequence.
 *
 * The returned pointer is owned by the SDK and valid for the process
 * lifetime.  Returns UCSX_ERR_NOT_FOUND when no name exists (including any
 * sequence with an extended value).
 */
ucsx_status_t ucsx_uax34_name_for_sequence(
    const ucsx_uint* values,
    size_t length,
    const char** out_name
);

/** True when the value sequence is exactly one registered named sequence. */
bool ucsx_uax34_is_registered(const ucsx_uint* values, size_t length);

#ifdef __cplusplus
}
#endif

#endif /* UCSX_UAX34_NAMED_SEQUENCES_H */
