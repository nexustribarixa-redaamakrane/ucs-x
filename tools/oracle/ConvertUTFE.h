/*
 * Copyright 2001-2004 Unicode, Inc.; modifications Copyright 2007 Wenlin Institute, Inc. SPC
 *
 * Disclaimer
 *
 * This source code is provided as is by Unicode, Inc. No claims are
 * made as to fitness for any particular purpose. No warranties of any
 * kind are expressed or implied. The recipient agrees to determine
 * applicability of information provided. If this file has been
 * purchased on magnetic or optical media from Unicode, Inc., the
 * sole remedy for any claim will be exchange of defective media
 * within 90 days of receipt.
 *
 * Limitations on Rights to Redistribute This Code
 *
 * Unicode, Inc. hereby grants the right to freely use the information
 * supplied in this file in the creation of products supporting the
 * Unicode Standard, and to make copies of this file in any form
 * for internal or external distribution as long as this notice
 * remains attached.
 *
 * (Wenlin Institute, Inc., likewise for the modifications.)
 */

/* ---------------------------------------------------------------------
   Notice for the UCS-X additions
   ---------------------------------------------------------------------
   The new UTF-E-8/16/32 conversion code in this file and in ConvertUTFE.c
   was made by Nexus Tribarixa in 2026, as part of the UCS-X revival.  It
   completes the C reference implementation that the original UCS-X
   proposal listed as future work.  The UTF-∞ code in ConvertUTFInf.h/.c
   is from the same work.

   The original UTF-G code it is derived from remains Copyright
   2001-2004 Unicode, Inc. and Copyright 2007 Wenlin Institute, Inc. SPC.
   --------------------------------------------------------------------- */

/* ---------------------------------------------------------------------

    Conversions between UTF-E-32, UTF-E-16, and UTF-E-8.  Header file.

    This is the UCS-E companion to ConvertUTFG.h: the same conversion
    API, extended to the UCS-E character space (maximum code point
    U+7FFFFFFFFFFFFFFF, fifteen F's).  UTF32E is at least 64 bits.

    UCS-E extends UCS-G.  For every code point up to U+7FFFFFFF the
    UTF-E forms are identical to the UTF-G forms; beyond that they use
    the seven-byte and thirteen-byte UTF-E-8 codes, the 5-to-8 unit
    UTF-E-16 codes, and the three-unit UTF-E-32 codes defined by the
    UCS-X specification (https://ucsx.org/e).

    The conversion functions have the same signatures and conventions
    as ConvertUTFG.h.  See that header for the complete documentation of
    the source/target cursor protocol.

    Original ConvertUTF Author: Mark E. Davis, 1994.
    Rev History: Rick McGowan, fixes & updates May 2001.
                 Fixes & updates, Sept 2001.
                 Thomas Bishop, extended for UTF-G, July 2007.
                 UCS-X revival: extended for UTF-E, 2026.
------------------------------------------------------------------------ */

/* ---------------------------------------------------------------------
    The following 4 definitions are compiler-specific.
    The C standard does not guarantee that wchar_t has at least
    16 bits, so wchar_t is no less portable than unsigned short!
    All should be unsigned values to avoid sign extension during
    bit mask & shift operations.
------------------------------------------------------------------------ */

typedef unsigned long long UTF32E; /* at least 64 bits */
typedef unsigned short     UTF16;  /* at least 16 bits */
typedef unsigned char      UTF8;   /* typically 8 bits */
typedef unsigned char      Boolean;/* 0 or 1 */

/* Some fundamental constants */
#define UNI_REPLACEMENT_CHAR (UTF32E)0x0000FFFD
#define UNI_MAX_BMP         (UTF32E)0x0000FFFF
#define UNI_MAX_UTF16       (UTF32E)0x0010FFFF
#define UNI_MAX_UTF32E      (UTF32E)0x7FFFFFFFFFFFFFFFULL
#define UNI_MAX_LEGAL_UTF32E (UTF32E)0x0010FFFF

typedef enum {
	conversionOK, 		/* conversion successful */
	sourceExhausted,	/* partial character in source, but hit end */
	targetExhausted,	/* insuff. room in target for conversion */
	sourceIllegal		/* source sequence is illegal/malformed */
} ConversionResult;

typedef enum {
	strictConversion = 0,
	lenientConversion
} ConversionFlags;

/* This is for C++ and does no harm in C */
#ifdef __cplusplus
extern "C" {
#endif

ConversionResult ConvertUTFE8toUTFE16 (
		const UTF8** sourceStart, const UTF8* sourceEnd,
		UTF16** targetStart, UTF16* targetEnd, ConversionFlags flags);

ConversionResult ConvertUTFE16toUTFE8 (
		const UTF16** sourceStart, const UTF16* sourceEnd,
		UTF8** targetStart, UTF8* targetEnd, ConversionFlags flags);

ConversionResult ConvertUTFE8toUTFE32 (
		const UTF8** sourceStart, const UTF8* sourceEnd,
		UTF32E** targetStart, UTF32E* targetEnd, ConversionFlags flags);

ConversionResult ConvertUTFE32toUTFE8 (
		const UTF32E** sourceStart, const UTF32E* sourceEnd,
		UTF8** targetStart, UTF8* targetEnd, ConversionFlags flags);

ConversionResult ConvertUTFE16toUTFE32 (
		const UTF16** sourceStart, const UTF16* sourceEnd,
		UTF32E** targetStart, UTF32E* targetEnd, ConversionFlags flags);

ConversionResult ConvertUTFE32toUTFE16 (
		const UTF32E** sourceStart, const UTF32E* sourceEnd,
		UTF16** targetStart, UTF16* targetEnd, ConversionFlags flags);

Boolean isLegalUTFE8Sequence(const UTF8 *source, const UTF8 *sourceEnd);

Boolean isLeadingUTFX16Unit(const UTF16 *buf, int i);

/*
 * UTF-E-32 is a variable-length encoding form: a code is 1, 2 or 3 units.
 * The six conversion functions above treat UTF32E as ONE CODE POINT, as the
 * original ConvertUTF API does for UTF-32.  These two helpers convert
 * between a code point and its UTF-E-32 code-unit serialization.
 */

/* Serialize ch into units (capacity cap).  Returns 1..3, or 0 when the
   target is too small or invalid. */
int ConvertCodePointToUTFE32(UTF32E ch, UTF32E* units, int cap);

/* Parse one code from source.  Does not advance on failure. */
ConversionResult ConvertUTFE32UnitsToCodePoint(
        const UTF32E* source, const UTF32E* sourceEnd,
        UTF32E* out, int* consumed);

#ifdef __cplusplus
}
#endif

/* --------------------------------------------------------------------- */
