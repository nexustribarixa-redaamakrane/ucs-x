#ifndef UCSX_INTERNAL_H
#define UCSX_INTERNAL_H

/**
 * Internal unit-level codecs.  These implement the encoding-form grammar and
 * canonicality only; character-space, surrogate and maxNUD validation happen
 * in the public codec layer (ucsx_codec.c).
 *
 * All decoders promise zero unit consumption on error and leave the output
 * value untouched.
 */

#include "ucsx/ucsx_types.h"
#include "ucsx/ucsx_uint.h"

/* Exact code length in code units. */
size_t ucsx_utf8_unit_count(const ucsx_uint* v);
size_t ucsx_utf16_unit_count(const ucsx_uint* v);
size_t ucsx_utf32_unit_count(const ucsx_uint* v);

/* Encoders: on UCSX_ERR_BUFFER_TOO_SMALL, *written receives the requirement. */
ucsx_status_t ucsx_utf8_encode(const ucsx_uint* v, uint8_t* out, size_t cap, size_t* written);
ucsx_status_t ucsx_utf16_encode(const ucsx_uint* v, uint16_t* out, size_t cap, size_t* written);
ucsx_status_t ucsx_utf32_encode(const ucsx_uint* v, uint32_t* out, size_t cap, size_t* written);

/* Decoders: *read receives the number of units consumed.  max_nud > 0 is an
   early conformance bound for values whose length is declared in the code
   (UCS-∞ length-storage forms); 0 means unbounded. */
ucsx_status_t ucsx_utf8_decode(const uint8_t* in, size_t len, size_t max_nud, ucsx_uint* out, size_t* read);
ucsx_status_t ucsx_utf16_decode(const uint16_t* in, size_t len, size_t max_nud, ucsx_uint* out, size_t* read);
ucsx_status_t ucsx_utf32_decode(const uint32_t* in, size_t len, size_t max_nud, ucsx_uint* out, size_t* read);

/** Replace @p out with @p value (transferring ownership); @p value becomes 0. */
void ucsx_uint_move(ucsx_uint* out, ucsx_uint* value);

/**
 * True when @p value lies inside UCS-M (U+0000..U+10FFFF), so it can be
 * handed to the SDK's 32-bit Unicode scalar APIs.  Optionally returns the
 * value as a uint32_t.
 */
bool ucsx_internal_is_ucsm(const ucsx_uint* value, uint32_t* out_cp);

/**
 * Convert an array of UCS-X values to 32-bit scalars for the SDK's scalar
 * algorithms.  Extended values are substituted with U+0041 ('A'), a plain
 * left-to-right, non-pictographic starter with no combining class, which is
 * exactly how UCS-X defines them for bidi, segmentation and identifier
 * stability.  On success @p out receives a malloc'd array (free it).
 */
ucsx_status_t ucsx_internal_to_scalars(
    const ucsx_uint* values,
    size_t length,
    uint32_t** out
);

#endif /* UCSX_INTERNAL_H */
