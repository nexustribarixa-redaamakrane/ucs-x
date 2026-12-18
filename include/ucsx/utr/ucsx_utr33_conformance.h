#ifndef UCSX_UTR33_CONFORMANCE_H
#define UCSX_UTR33_CONFORMANCE_H

/**
 * @file ucsx_utr33_conformance.h
 * @brief UTR #33 Conformance Model for UCS-X.
 *
 * A UCS-X process declares its character space or maxNUD, the forms it
 * supports, and its invalid-input behaviour (specification section 12).
 * This module validates such declarations and checks streams against them.
 */

#include "ucsx/ucsx_codec.h"

#ifdef __cplusplus
extern "C" {
#endif

/** Bit mask of supported encoding forms. */
#define UCSX_CONFORM_8BIT  (1u << 0)
#define UCSX_CONFORM_16BIT (1u << 1)
#define UCSX_CONFORM_32BIT (1u << 2)

/** A process's UCS-X conformance declaration. */
typedef struct ucsx_conformance_declaration {
    ucsx_space_t space;
    size_t max_nud;      /**< 0 or a standard maxNUD value */
    unsigned forms_mask; /**< UCSX_CONFORM_* bits */
    bool ucsx_compatible;/**< The process explicitly claims UCS-X support */
} ucsx_conformance_declaration_t;

/** Levels mirroring UTR #33's vocabulary. */
typedef enum ucsx_conformance_level {
    UCSX_CONFORMANCE_UNSPECIFIED = 0,
    UCSX_CONFORMANCE_WELL_FORMED = 1,
    UCSX_CONFORMANCE_VALID = 2,
    UCSX_CONFORMANCE_STABLE = 3
} ucsx_conformance_level_t;

/** Human-readable level name (delegates to the SDK). */
const char* ucsx_utr33_level_name(int level);

/** True for 6, 8, 16 or a power of two >= 32 (and false for 0). */
bool ucsx_utr33_max_nud_is_standard(size_t max_nud);

/**
 * @brief Build and validate a declaration.
 *
 * @return UCSX_ERR_INVALID_ARGUMENT for an inconsistent space/maxNUD pair,
 *         an empty form mask, or a non-standard maxNUD.
 */
ucsx_status_t ucsx_utr33_declare(
    ucsx_space_t space,
    size_t max_nud,
    unsigned forms_mask,
    ucsx_conformance_declaration_t* out
);

/** Validate an existing declaration. */
ucsx_status_t ucsx_utr33_validate_declaration(const ucsx_conformance_declaration_t* decl);

/**
 * @brief Check a complete stream against a declaration.
 *
 * Verifies that the form is declared and that the stream is well-formed
 * within the declared space/maxNUD.
 *
 * @param out_invalid_offset Receives the offending unit offset.
 */
ucsx_status_t ucsx_utr33_check_stream(
    const ucsx_conformance_declaration_t* decl,
    ucsx_form_t form,
    const void* in,
    size_t in_units,
    size_t* out_invalid_offset
);

#ifdef __cplusplus
}
#endif

#endif /* UCSX_UTR33_CONFORMANCE_H */
