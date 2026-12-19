/*
 * Copyright 2001-2004 Unicode, Inc.; modifications Copyright 2007 Wenlin Institute, Inc. SPC
 *
 * Disclaimer: this source code is provided as is by Unicode, Inc. No
 * warranties of any kind are expressed or implied.  Unicode, Inc. grants
 * the right to freely use the information supplied in this file in the
 * creation of products supporting the Unicode Standard, and to make
 * copies of this file in any form for internal or external distribution
 * as long as this notice remains attached.  (Wenlin Institute, Inc.,
 * likewise for the modifications.)
 *
 * ---------------------------------------------------------------------
 * Notice for the UCS-X additions
 * ---------------------------------------------------------------------
 * The UTF-X generic converter in this file and in ConvertUTFX.c was made
 * by Nexus Tribarixa in 2026, as part of the UCS-X revival.  It is the
 * unified entry point over the UTF-G, UTF-E and UTF-∞ reference
 * converters.
 * ---------------------------------------------------------------------
 *
 * ConvertUTFX.h - generic converter for the whole UCS-X family.
 *
 * UTF-X-n means UTF-M-n (Unicode), UTF-G-n, UTF-E-n or UTF-∞-n,
 * selected by a UTFXSpace argument.  The code-point type is UTFX
 * (arbitrary precision), so all four spaces are handled by one API.
 *
 * ConvertUTFX.c is implemented on top of ConvertUTFInf.c: the UTF-∞ forms
 * are exact supersets of the UTF-G and UTF-E forms inside their spaces
 * (the encodings below each space's maximum are identical).  The generic
 * layer adds character-space validation.  Link both files, or include
 * both from a harness as harness.ucsx.c does.
 */

#ifndef CONVERT_UTFX_H
#define CONVERT_UTFX_H

#include "ConvertUTFInf.h"

#ifdef __cplusplus
extern "C" {
#endif

/* The four UCS-X character spaces. */
typedef enum {
    UTFXSpaceM = 0,   /* UCS-M: U+0000..U+10FFFF (Unicode)  */
    UTFXSpaceG = 1,   /* UCS-G: U+0000..U+7FFFFFFF           */
    UTFXSpaceE = 2,   /* UCS-E: U+0000..U+7FFFFFFFFFFFFFFF   */
    UTFXSpaceInf = 3  /* UCS-∞: unbounded                    */
} UTFXSpace;

/* "UCS-M", "UCS-G", "UCS-E", "UCS-Infinity". */
const char* UTFXSpaceName(UTFXSpace space);

/* Conventional maxNUD: 6, 8, 16, or 0 for the unbounded space. */
int UTFXSpaceDigitLimit(UTFXSpace space);

/* True when cp is inside the space's numeric range (surrogates included). */
int UTFXSpaceContains(const UTFX* cp, UTFXSpace space);

/* True when cp is a scalar value of the space (surrogates excluded). */
int UTFXSpaceIsScalar(const UTFX* cp, UTFXSpace space);

/*
 * Generic conversions.  The UTF-32 side is one code point per element,
 * as in ConvertUTF.  Extended values beyond a space are sourceIllegal in
 * strict mode and U+FFFD in lenient mode; on sourceIllegal the source
 * cursor points at the offending code.
 */

ConversionResult ConvertUTFX8toUTFX16(
        const UTF8** sourceStart, const UTF8* sourceEnd,
        UTF16** targetStart, UTF16* targetEnd, ConversionFlags flags,
        UTFXSpace space);

ConversionResult ConvertUTFX16toUTFX8(
        const UTF16** sourceStart, const UTF16* sourceEnd,
        UTF8** targetStart, UTF8* targetEnd, ConversionFlags flags,
        UTFXSpace space);

ConversionResult ConvertUTFX8toUTFX32(
        const UTF8** sourceStart, const UTF8* sourceEnd,
        UTFX** targetStart, UTFX* targetEnd, ConversionFlags flags,
        UTFXSpace space);

ConversionResult ConvertUTFX32toUTFX8(
        const UTFX** sourceStart, const UTFX* sourceEnd,
        UTF8** targetStart, UTF8* targetEnd, ConversionFlags flags,
        UTFXSpace space);

ConversionResult ConvertUTFX16toUTFX32(
        const UTF16** sourceStart, const UTF16* sourceEnd,
        UTFX** targetStart, UTFX* targetEnd, ConversionFlags flags,
        UTFXSpace space);

ConversionResult ConvertUTFX32toUTFX16(
        const UTFX** sourceStart, const UTFX* sourceEnd,
        UTF16** targetStart, UTF16* targetEnd, ConversionFlags flags,
        UTFXSpace space);

#ifdef __cplusplus
}
#endif

#endif /* CONVERT_UTFX_H */
