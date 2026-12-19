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
   The new UTF-∞-8/16/32 conversion code in this file and in
   ConvertUTFInf.c was made by Nexus Tribarixa in 2026, as part of the
   UCS-X revival.  It completes the C reference implementation that the
   original UCS-X proposal listed as future work.  "Inf" is the ASCII
   spelling of ∞ in file and identifier names.

   The original UTF-G code it is derived from remains Copyright
   2001-2004 Unicode, Inc. and Copyright 2007 Wenlin Institute, Inc. SPC.
   --------------------------------------------------------------------- */

/* ---------------------------------------------------------------------

    Conversions between UTF-∞-32, UTF-∞-16, and UTF-∞-8.  Header file.

    UTF-∞ is the unbounded UCS-X character space: every nonnegative
    integer except the surrogate range is a scalar value.  Values are
    therefore represented by UTFX, an arbitrary-precision hexadecimal
    digit string (capacity UTFX_MAX_DIGITS), not by a machine integer.

    The conversion API follows ConvertUTFG.h: source and target cursors,
    end pointers, ConversionFlags, and the ConversionResult codes.

    UTF-∞-8:  1-6 byte classic forms, 7-byte FE, 13-byte FF, then the
              length-storage form (FF B4* A(digits)+ USV-storage bytes).
    UTF-∞-16: 1-2 units for UCS-M, 3-11 units with a DC04..DDFE leader,
              then DDFF length-storage codes.
    UTF-∞-32: 1-3 units, then FFA/FFB leading units with length storage.

    Made by Nexus Tribarixa, 2026.
------------------------------------------------------------------------ */

#ifndef SUPERUNICODE_CONVERTUTFINF_H
#define SUPERUNICODE_CONVERTUTFINF_H

#ifdef __cplusplus
extern "C" {
#endif

typedef unsigned short UTF16;  /* at least 16 bits */
typedef unsigned char  UTF8;   /* typically 8 bits */
typedef unsigned char  Boolean;/* 0 or 1 */

/* Maximum number of hexadecimal digits held by UTFX (128 digits = 512
   bits).  This is an implementation capacity, not a limit of UTF-∞. */
#define UTFX_MAX_DIGITS 128

/* Arbitrary-precision UCS-X code point: hexadecimal digits, most
   significant first.  length == 0 is the value zero. */
typedef struct {
    unsigned short length;
    UTF8 digit[UTFX_MAX_DIGITS];
} UTFX;

#define UNI_REPLACEMENT_CHAR (unsigned long long)0x0000FFFD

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

/* ---- UTFX helpers ---------------------------------------------------- */

/* Set to zero. */
void UTFXSetZero(UTFX* value);
/* Set from a 64-bit integer. */
void UTFXSetU64(UTFX* value, unsigned long long v);
/* Convert to 64 bits; returns false when the value does not fit. */
Boolean UTFXToU64(const UTFX* value, unsigned long long* out);
/* Number of significant hexadecimal digits (0 for zero). */
int UTFXDigitCount(const UTFX* value);
/* Number of significant bits (0 for zero). */
int UTFXBitLength(const UTFX* value);
/* Most significant hexadecimal digit (0 for zero). */
unsigned UTFXTopDigit(const UTFX* value);
/* Extract up to 16 bits starting at bit pos (0 = least significant). */
unsigned UTFXGetBits(const UTFX* value, int pos, int count);
/* value = (value << shift) | bits, shift 0..16. */
void UTFXShiftOr(UTFX* value, int shift, unsigned bits);
/* Three-way comparison. */
int UTFXCompare(const UTFX* a, const UTFX* b);
/* Parse uppercase/lowercase hex digits (no prefix).  Returns false on error. */
Boolean UTFXFromHex(UTFX* value, const char* hex);
/* Write the minimal uppercase hex form (NUL-terminated).  Returns the
   required length excluding the NUL, or 0 on a too-small buffer. */
int UTFXToHex(const UTFX* value, char* out, int cap);

/* ---- Conversion API -------------------------------------------------- */

ConversionResult ConvertUTFInf8toUTFInf16 (
		const UTF8** sourceStart, const UTF8* sourceEnd,
		UTF16** targetStart, UTF16* targetEnd, ConversionFlags flags);

ConversionResult ConvertUTFInf16toUTFInf8 (
		const UTF16** sourceStart, const UTF16* sourceEnd,
		UTF8** targetStart, UTF8* targetEnd, ConversionFlags flags);

ConversionResult ConvertUTFInf8toUTFInf32 (
		const UTF8** sourceStart, const UTF8* sourceEnd,
		UTFX** targetStart, UTFX* targetEnd, ConversionFlags flags);

ConversionResult ConvertUTFInf32toUTFInf8 (
		const UTFX** sourceStart, const UTFX* sourceEnd,
		UTF8** targetStart, UTF8* targetEnd, ConversionFlags flags);

ConversionResult ConvertUTFInf16toUTFInf32 (
		const UTF16** sourceStart, const UTF16* sourceEnd,
		UTFX** targetStart, UTFX* targetEnd, ConversionFlags flags);

ConversionResult ConvertUTFInf32toUTFInf16 (
		const UTFX** sourceStart, const UTFX* sourceEnd,
		UTF16** targetStart, UTF16* targetEnd, ConversionFlags flags);

Boolean isLegalUTFInf8Sequence(const UTF8 *source, const UTF8 *sourceEnd);

Boolean isLeadingUTFX16Unit(const UTF16 *buf, int i);

/* UTF-∞-32 unit codec (a code is 1 or more units). */
int ConvertCodePointToUTFInf32(const UTFX* ch, UTFX* units, int cap);
ConversionResult ConvertUTFInf32UnitsToCodePoint(
		const UTFX* source, const UTFX* sourceEnd,
		UTFX* out, int* consumed);

#ifdef __cplusplus
}
#endif

#endif /* SUPERUNICODE_CONVERTUTFINF_H */

/* --------------------------------------------------------------------- */
