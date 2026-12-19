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
 *
 * ---------------------------------------------------------------------
 *
 * Conversions between UTF-E-32, UTF-E-16, and UTF-E-8. Source code file.
 *
 * The UTF-E extensions were made by Nexus Tribarixa in 2026 as part of
 * the UCS-X revival.  They complete the C reference implementation that
 * the original UCS-X proposal (https://ucsx.org/e) listed as future work.
 * The surrounding structure is derived from ConvertUTFG.c by Thomas Bishop
 * (Wenlin), itself derived from the original ConvertUTF code by Mark E.
 * Davis and Rick McGowan.
 *
 * Differences from ConvertUTFG.c:
 *   - UTF32E is 64-bit (UCS-E maximum is U+7FFFFFFFFFFFFFFF).
 *   - UTF-8 uses the seven-byte (FE) and thirteen-byte (FF) forms; the
 *     thirteen-byte form reserves nine high bits, which must be zero.
 *   - UTF-16 uses up to eight units; the leading unit is DC04..DDF0.
 *   - UTF-32 uses up to three units.
 *   - Strict conversion rejects values above the UCS-E maximum; lenient
 *     conversion replaces illegal surrogates and out-of-range values with
 *     U+FFFD.
 *
 * See ConvertUTFE.h for the API documentation.
 * ---------------------------------------------------------------------
 */

#include "ConvertUTFE.h"

#include <stddef.h>

#ifdef CVTUTF_DEBUG
#include <stdio.h>
#endif

#define false 0
#define true  1

#define UNI_SUR_HIGH_START (UTF32E)0xD800
#define UNI_SUR_HIGH_END   (UTF32E)0xDBFF
#define UNI_SUR_LOW_START  (UTF32E)0xDC00
#define UNI_SUR_LOW_END    (UTF32E)0xDFFF

static const UTF32E halfBase = 0x0010000ULL;
static const int    halfShift = 10;
static const UTF32E halfMask = 0x3FFULL;

static int bitLength64(UTF32E v) {
    int n = 0;
    while (v) { ++n; v >>= 1; }
    return n;
}

/* ---------------------------------------------------------------------
   UTF-8
   --------------------------------------------------------------------- */

/* Number of trailing bytes for a leading byte; -1 for a trailing byte. */
static int trailingBytesForUTFE8(UTF8 b) {
    if (b < 0x80) return 0;
    if (b < 0xC0) return -1;
    if (b < 0xE0) return 1;
    if (b < 0xF0) return 2;
    if (b < 0xF8) return 3;
    if (b < 0xFC) return 4;
    if (b < 0xFE) return 5;
    if (b == 0xFE) return 6;
    return 12;
}

/* Length is already known from the first byte. */
static Boolean isLegalUTFE8(const UTF8 *source, int length) {
    int i;
    if (length < 1 || length > 13) return false;
    if (length == 1) return source[0] < 0x80;
    for (i = 1; i < length; ++i) {
        if (source[i] < 0x80 || source[i] > 0xBF) return false;
    }
    switch (length) {
    case 2:
        return source[0] >= 0xC2 && source[0] <= 0xDF;
    case 3:
        if (source[0] < 0xE0 || source[0] > 0xEF) return false;
        if (source[0] == 0xE0 && source[1] < 0xA0) return false; /* overlong */
        if (source[0] == 0xED && source[1] > 0x9F) return false;  /* surrogate */
        return true;
    case 4:
        if (source[0] < 0xF0 || source[0] > 0xF7) return false;
        if (source[0] == 0xF0 && source[1] < 0x90) return false; /* overlong */
        return true;
    case 5:
        if (source[0] < 0xF8 || source[0] > 0xFB) return false;
        if (source[0] == 0xF8 && source[1] < 0x88) return false; /* overlong */
        return true;
    case 6:
        if (source[0] < 0xFC || source[0] > 0xFD) return false;
        if (source[0] == 0xFC && source[1] < 0x84) return false; /* overlong */
        return true;
    case 7:
        if (source[0] != 0xFE) return false;
        return source[1] >= 0x82; /* shortest: value >= 0x80000000 */
    case 13:
        if (source[0] != 0xFF) return false;
        if (source[1] != 0x80) return false;   /* reserved bits 66..70 */
        if (source[2] > 0x87) return false;    /* reserved bits 63..65 */
        /* shortest: value >= 0x1000000000 */
        if (source[2] == 0x80 && source[3] == 0x80 && source[4] == 0x80 &&
            source[5] == 0x80 && source[6] == 0x80) return false;
        return true;
    default:
        return false;
    }
}

Boolean isLegalUTFE8Sequence(const UTF8 *source, const UTF8 *sourceEnd) {
    int trailing;
    if (source >= sourceEnd) return false;
    trailing = trailingBytesForUTFE8(*source);
    if (trailing < 0) return false;
    if ((size_t)(sourceEnd - source) < (size_t)trailing + 1) return false;
    return isLegalUTFE8(source, trailing + 1);
}

/* Decode one UTF-E-8 code.  Does not advance on failure. */
static ConversionResult decodeUTFE8(
    const UTF8* source, const UTF8* sourceEnd, UTF32E* out, int* consumed
) {
    int trailing = trailingBytesForUTFE8(source[0]);
    UTF32E ch = 0;
    int i;
    if (trailing < 0) return sourceIllegal;
    if ((size_t)(sourceEnd - source) < (size_t)trailing + 1) return sourceExhausted;
    if (!isLegalUTFE8(source, trailing + 1)) return sourceIllegal;

    if (trailing <= 5) {
        /* Assemble payload bits directly (the original used an offset table
           that relied on 32-bit wraparound, which UTF32E does not have). */
        int n = trailing + 1;
        unsigned firstBits = (n == 1) ? 7u : (7u - (unsigned)n);
        ch = source[0] & (((UTF32E)1 << firstBits) - 1);
        for (i = 1; i < n; ++i) {
            ch = (ch << 6) | (source[i] & 0x3F);
        }
    } else if (trailing == 6) {
        for (i = 1; i <= 6; ++i) ch = (ch << 6) | (source[i] & 0x3F);
    } else {
        /* Reserved top bits are already known to be zero. */
        for (i = 2; i <= 12; ++i) ch = (ch << 6) | (source[i] & 0x3F);
    }
    *out = ch;
    *consumed = trailing + 1;
    return conversionOK;
}

static int encodeUTFE8Length(UTF32E ch) {
    if (ch < 0x80ULL) return 1;
    if (ch < 0x800ULL) return 2;
    if (ch < 0x10000ULL) return 3;
    if (ch < 0x200000ULL) return 4;
    if (ch < 0x4000000ULL) return 5;
    if (ch < 0x80000000ULL) return 6;
    if (ch < 0x1000000000ULL) return 7;
    return 13;
}

static void encodeUTFE8(UTF32E ch, UTF8* target, int length) {
    static const UTF8 firstByteMark[7] = { 0x00, 0x00, 0xC0, 0xE0, 0xF0, 0xF8, 0xFC };
    int i;
    if (length <= 6) {
        UTF8* end = target + length;
        switch (length) { /* note: everything falls through */
        case 6: *--end = (UTF8)((ch | 0x80) & 0xBF); ch >>= 6; /* fall through */
        case 5: *--end = (UTF8)((ch | 0x80) & 0xBF); ch >>= 6; /* fall through */
        case 4: *--end = (UTF8)((ch | 0x80) & 0xBF); ch >>= 6; /* fall through */
        case 3: *--end = (UTF8)((ch | 0x80) & 0xBF); ch >>= 6; /* fall through */
        case 2: *--end = (UTF8)((ch | 0x80) & 0xBF); ch >>= 6; /* fall through */
        case 1: *--end = (UTF8)(ch | firstByteMark[length]);
        }
    } else if (length == 7) {
        target[0] = 0xFE;
        for (i = 6; i >= 1; --i) {
            target[i] = (UTF8)(0x80 | (ch & 0x3F));
            ch >>= 6;
        }
    } else {
        target[0] = 0xFF;
        target[1] = 0x80; /* reserved bits */
        for (i = 12; i >= 2; --i) {
            target[i] = (UTF8)(0x80 | (ch & 0x3F));
            ch >>= 6;
        }
    }
}

/* ---------------------------------------------------------------------
   UTF-16
   --------------------------------------------------------------------- */

/* Number of units for an extended code point (3..8 in UCS-E). */
static int utf16ExtendedUnits(UTF32E ch) {
    int bits = bitLength64(ch);
    if (bits <= 26) return 3;
    return 3 + (bits - 19) / 8;
}

/* Minimum value representable with n units (n >= 3). */
static UTF32E utf16MinimumForUnits(int n) {
    return (n == 3) ? 0x110000ULL : ((UTF32E)1 << (8 * (n - 1) + 2));
}

static void packUTF16Extended(UTF32E ch, int n, UTF16* target) {
    int ybits = 11 - n;
    int bits = bitLength64(ch);
    UTF32E prefix = (((UTF32E)1 << (n - 2)) - 2) << ybits;
    UTF32E y = 0;
    int i;
    if (bits > 9 * (n - 1)) {
        y = (ch >> (9 * (n - 1))) & (((UTF32E)1 << ybits) - 1);
    }
    target[0] = (UTF16)(0xDC00 | prefix | y);
    for (i = 1; i < n; ++i) {
        target[i] = (UTF16)(0xDE00 | ((ch >> (9 * (n - 1 - i))) & 0x1FF));
    }
}

static ConversionResult decodeUTF16Extended(
    const UTF16* source, const UTF16* sourceEnd, UTF32E* out, int* consumed
) {
    UTF16 lead = source[0];
    int field = lead & 0x1FF;
    int m = 0;
    int n, ybits, i;
    UTF32E value = 0;

    while (m < 9 && ((field >> (8 - m)) & 1)) ++m;
    n = 3 + m;
    if (n > 8) return sourceIllegal; /* beyond the UCS-E maximum */
    ybits = 8 - m;
    if ((size_t)(sourceEnd - source) < (size_t)n) return sourceExhausted;
    for (i = 1; i < n; ++i) {
        if (source[i] < 0xDE00 || source[i] > 0xDFFF) return sourceIllegal;
    }
    value = (UTF32E)(field & ((1 << ybits) - 1));
    for (i = 1; i < n; ++i) value = (value << 9) | (source[i] & 0x1FF);
    if (value < utf16MinimumForUnits(n)) return sourceIllegal;
    *out = value;
    *consumed = n;
    return conversionOK;
}

/* ---------------------------------------------------------------------
   UTF-32 units

   Unlike Unicode's UTF-32, a UTF-E-32 code is 1, 2 or 3 units.  The
   32-bit conversion functions therefore consume and produce UTF-E-32
   code units, and parse them into code points here.
   --------------------------------------------------------------------- */

ConversionResult ConvertUTFE32UnitsToCodePoint(
    const UTF32E* source, const UTF32E* sourceEnd, UTF32E* out, int* consumed
) {
    UTF32E u0 = source[0];
    if (u0 <= 0xDFFFFFFFULL) {
        *out = u0;
        *consumed = 1;
        return conversionOK;
    }
    if (u0 >= 0xE0000000ULL && u0 <= 0xEFFFFFFFULL) {
        return sourceIllegal; /* trailing unit without a leader */
    }
    if (u0 <= 0xFDFFFFFFULL) {
        UTF32E value;
        if ((size_t)(sourceEnd - source) < 2) return sourceExhausted;
        if (source[1] < 0xE0000000ULL || source[1] > 0xEFFFFFFFULL) return sourceIllegal;
        value = ((u0 & 0x0FFFFFFFULL) << 28) | (source[1] & 0x0FFFFFFFULL);
        if (value < 0xE0000000ULL) return sourceIllegal; /* overlong */
        *out = value;
        *consumed = 2;
        return conversionOK;
    }
    if (u0 <= 0xFF00007FULL) {
        UTF32E value;
        if ((size_t)(sourceEnd - source) < 3) return sourceExhausted;
        if (source[1] < 0xE0000000ULL || source[1] > 0xEFFFFFFFULL ||
            source[2] < 0xE0000000ULL || source[2] > 0xEFFFFFFFULL) {
            return sourceIllegal;
        }
        value = ((u0 & 0x000FFFFFULL) << 56) |
                ((source[1] & 0x0FFFFFFFULL) << 28) |
                (source[2] & 0x0FFFFFFFULL);
        if (value <= 0xDFFFFFFFFFFFFFULL) return sourceIllegal; /* overlong */
        *out = value;
        *consumed = 3;
        return conversionOK;
    }
    return sourceIllegal;
}

int ConvertCodePointToUTFE32(UTF32E ch, UTF32E* target, int cap) {
    if (!target || cap < 1) return 0;
    if (ch <= 0xDFFFFFFFULL) {
        target[0] = ch;
        return 1;
    }
    if (cap < 2) return 0;
    if (ch <= 0xDFFFFFFFFFFFFFULL) {
        target[0] = 0xF0000000ULL | (ch >> 28);
        target[1] = 0xE0000000ULL | (ch & 0x0FFFFFFFULL);
        return 2;
    }
    if (cap < 3) return 0;
    target[0] = 0xFF000000ULL | (ch >> 56);
    target[1] = 0xE0000000ULL | ((ch >> 28) & 0x0FFFFFFFULL);
    target[2] = 0xE0000000ULL | (ch & 0x0FFFFFFFULL);
    return 3;
}

/* ---------------------------------------------------------------------
   Conversions
   --------------------------------------------------------------------- */

ConversionResult ConvertUTFE32toUTFE16 (
        const UTF32E** sourceStart, const UTF32E* sourceEnd,
        UTF16** targetStart, UTF16* targetEnd, ConversionFlags flags) {
    ConversionResult result = conversionOK;
    const UTF32E* source = *sourceStart;
    UTF16* target = *targetStart;
    while (source < sourceEnd) {
        UTF32E ch = *source;
        if (ch > UNI_MAX_UTF32E) {
            if (flags == strictConversion) { result = sourceIllegal; break; }
            ch = UNI_REPLACEMENT_CHAR;
        }
        if (ch >= UNI_SUR_HIGH_START && ch <= UNI_SUR_LOW_END) {
            if (flags == strictConversion) { result = sourceIllegal; break; }
            ch = UNI_REPLACEMENT_CHAR;
        }
        if (ch <= UNI_MAX_BMP) {
            if (target >= targetEnd) { result = targetExhausted; break; }
            *target++ = (UTF16)ch;
        } else if (ch <= UNI_MAX_UTF16) {
            if ((size_t)(targetEnd - target) < 2) { result = targetExhausted; break; }
            ch -= halfBase;
            *target++ = (UTF16)((ch >> halfShift) + UNI_SUR_HIGH_START);
            *target++ = (UTF16)((ch & halfMask) + UNI_SUR_LOW_START);
        } else {
            int n = utf16ExtendedUnits(ch);
            if ((size_t)(targetEnd - target) < (size_t)n) { result = targetExhausted; break; }
            packUTF16Extended(ch, n, target);
            target += n;
        }
        ++source;
    }
    *sourceStart = source;
    *targetStart = target;
    return result;
}

ConversionResult ConvertUTFE16toUTFE32 (
        const UTF16** sourceStart, const UTF16* sourceEnd,
        UTF32E** targetStart, UTF32E* targetEnd, ConversionFlags flags) {
    ConversionResult result = conversionOK;
    const UTF16* source = *sourceStart;
    UTF32E* target = *targetStart;
    while (source < sourceEnd) {
        UTF32E ch = 0;
        int consumed = 0;
        ConversionResult r;
        if (*source >= 0xD800 && *source <= 0xDBFF) {
            if (source + 1 >= sourceEnd) { result = sourceExhausted; break; }
            if (source[1] >= 0xDC00 && source[1] <= 0xDFFF) {
                ch = 0x10000 + (((UTF32E)source[0] - 0xD800) << 10) +
                     ((UTF32E)source[1] - 0xDC00);
                consumed = 2;
                r = conversionOK;
            } else if (flags == strictConversion) {
                result = sourceIllegal;
                break;
            } else {
                ch = UNI_REPLACEMENT_CHAR;
                consumed = 1;
                r = conversionOK;
            }
        } else if (*source >= 0xDC00 && *source <= 0xDDFF) {
            r = decodeUTF16Extended(source, sourceEnd, &ch, &consumed);
            if (r == sourceIllegal && flags == lenientConversion) {
                ch = UNI_REPLACEMENT_CHAR; consumed = 1; r = conversionOK;
            }
        } else if (*source >= 0xDE00 && *source <= 0xDFFF) {
            if (flags == strictConversion) { result = sourceIllegal; break; }
            ch = UNI_REPLACEMENT_CHAR; consumed = 1; r = conversionOK;
        } else {
            ch = *source; consumed = 1; r = conversionOK;
        }
        if (r != conversionOK) { result = r; break; }
        if (target >= targetEnd) { result = targetExhausted; break; }
        *target++ = ch;
        source += consumed;
    }
    *sourceStart = source;
    *targetStart = target;
    return result;
}

ConversionResult ConvertUTFE16toUTFE8 (
        const UTF16** sourceStart, const UTF16* sourceEnd,
        UTF8** targetStart, UTF8* targetEnd, ConversionFlags flags) {
    ConversionResult result = conversionOK;
    const UTF16* source = *sourceStart;
    UTF8* target = *targetStart;
    while (source < sourceEnd) {
        UTF32E ch = 0;
        int consumed = 0;
        ConversionResult r;
        int length;
        if (*source >= 0xD800 && *source <= 0xDBFF) {
            if (source + 1 >= sourceEnd) { result = sourceExhausted; break; }
            if (source[1] >= 0xDC00 && source[1] <= 0xDFFF) {
                ch = 0x10000 + (((UTF32E)source[0] - 0xD800) << 10) +
                     ((UTF32E)source[1] - 0xDC00);
                consumed = 2;
                r = conversionOK;
            } else if (flags == strictConversion) {
                result = sourceIllegal; break;
            } else {
                ch = UNI_REPLACEMENT_CHAR; consumed = 1; r = conversionOK;
            }
        } else if (*source >= 0xDC00 && *source <= 0xDDFF) {
            r = decodeUTF16Extended(source, sourceEnd, &ch, &consumed);
            if (r == sourceIllegal && flags == lenientConversion) {
                ch = UNI_REPLACEMENT_CHAR; consumed = 1; r = conversionOK;
            }
        } else if (*source >= 0xDE00 && *source <= 0xDFFF) {
            if (flags == strictConversion) { result = sourceIllegal; break; }
            ch = UNI_REPLACEMENT_CHAR; consumed = 1; r = conversionOK;
        } else {
            ch = *source; consumed = 1; r = conversionOK;
        }
        if (r != conversionOK) { result = r; break; }

        length = encodeUTFE8Length(ch);
        if ((size_t)(targetEnd - target) < (size_t)length) { result = targetExhausted; break; }
        encodeUTFE8(ch, target, length);
        target += length;
        source += consumed;
    }
    *sourceStart = source;
    *targetStart = target;
    return result;
}

ConversionResult ConvertUTFE8toUTFE16 (
        const UTF8** sourceStart, const UTF8* sourceEnd,
        UTF16** targetStart, UTF16* targetEnd, ConversionFlags flags) {
    ConversionResult result = conversionOK;
    const UTF8* source = *sourceStart;
    UTF16* target = *targetStart;
    while (source < sourceEnd) {
        UTF32E ch = 0;
        int consumed = 0;
        ConversionResult r = decodeUTFE8(source, sourceEnd, &ch, &consumed);
        if (r != conversionOK) { result = r; break; }
        if (ch >= UNI_SUR_HIGH_START && ch <= UNI_SUR_LOW_END) {
            if (flags == strictConversion) { result = sourceIllegal; break; }
            ch = UNI_REPLACEMENT_CHAR;
        }
        if (ch <= UNI_MAX_BMP) {
            if (target >= targetEnd) { result = targetExhausted; break; }
            *target++ = (UTF16)ch;
        } else if (ch <= UNI_MAX_UTF16) {
            if ((size_t)(targetEnd - target) < 2) { result = targetExhausted; break; }
            ch -= halfBase;
            *target++ = (UTF16)((ch >> halfShift) + UNI_SUR_HIGH_START);
            *target++ = (UTF16)((ch & halfMask) + UNI_SUR_LOW_START);
        } else {
            int n = utf16ExtendedUnits(ch);
            if ((size_t)(targetEnd - target) < (size_t)n) { result = targetExhausted; break; }
            packUTF16Extended(ch, n, target);
            target += n;
        }
        source += consumed;
    }
    *sourceStart = source;
    *targetStart = target;
    return result;
}

ConversionResult ConvertUTFE8toUTFE32 (
        const UTF8** sourceStart, const UTF8* sourceEnd,
        UTF32E** targetStart, UTF32E* targetEnd, ConversionFlags flags) {
    ConversionResult result = conversionOK;
    const UTF8* source = *sourceStart;
    UTF32E* target = *targetStart;
    while (source < sourceEnd) {
        UTF32E ch = 0;
        int consumed = 0;
        ConversionResult r = decodeUTFE8(source, sourceEnd, &ch, &consumed);
        if (r != conversionOK) { result = r; break; }
        if (ch >= UNI_SUR_HIGH_START && ch <= UNI_SUR_LOW_END) {
            if (flags == strictConversion) { result = sourceIllegal; break; }
            ch = UNI_REPLACEMENT_CHAR;
        }
        if (target >= targetEnd) { result = targetExhausted; break; }
        *target++ = ch;
        source += consumed;
    }
    *sourceStart = source;
    *targetStart = target;
    return result;
}

ConversionResult ConvertUTFE32toUTFE8 (
        const UTF32E** sourceStart, const UTF32E* sourceEnd,
        UTF8** targetStart, UTF8* targetEnd, ConversionFlags flags) {
    ConversionResult result = conversionOK;
    const UTF32E* source = *sourceStart;
    UTF8* target = *targetStart;
    while (source < sourceEnd) {
        UTF32E ch = *source;
        int length;
        if (ch > UNI_MAX_UTF32E) {
            if (flags == strictConversion) { result = sourceIllegal; break; }
            ch = UNI_REPLACEMENT_CHAR;
        }
        if (ch >= UNI_SUR_HIGH_START && ch <= UNI_SUR_LOW_END) {
            if (flags == strictConversion) { result = sourceIllegal; break; }
            ch = UNI_REPLACEMENT_CHAR;
        }
        length = encodeUTFE8Length(ch);
        if ((size_t)(targetEnd - target) < (size_t)length) { result = targetExhausted; break; }
        encodeUTFE8(ch, target, length);
        target += length;
        ++source;
    }
    *sourceStart = source;
    *targetStart = target;
    return result;
}

Boolean isLeadingUTFX16Unit(const UTF16 *buf, int i) {
    /* Same rule for UTF-G-16, UTF-E-16 and UTF-∞-16. */
    if ((buf[i] | 0x03FF) != 0xDFFF) return true;
    if (buf[i] > 0xDDFF) return false;
    return i ? ((buf[i-1] | 0x03FF) != 0xDBFF)
             : ((buf[1] | 0x1FF) == 0xDFFF);
}
