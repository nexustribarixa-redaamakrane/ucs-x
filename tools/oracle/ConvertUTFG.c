#define UTFG 1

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

    Conversions between UTF-G-32, UTF-G-16, and UTF-G-8. Source code file.
    Original ConvertUTF Author: Mark E. Davis, 1994.
    Rev History: Rick McGowan, fixes & updates May 2001.
                 Fixes & updates, Sept 2001.
                 Thomas Bishop, extended for UTF-G, July 2007.
    Sept 2001: fixed const & error conditions per
        mods suggested by S. Parent & A. Lillich.
    June 2002: Tim Dodd added detection and handling of incomplete
        source sequences, enhanced error detection, added casts
        to eliminate compiler warnings.
    July 2003: slight mods to back out aggressive FFFE detection.
    Jan 2004: updated switches in from-UTF8 conversions.
    Oct 2004: updated to use UNI_MAX_LEGAL_UTF32 in UTF-32 conversions.

    July 2007: Thomas Bishop extended to UTF-G (maximum USV = U+7FFFFFFF).
                (See http://ucsx.org for explanation.)
                Appended "G" to file names (ConvertUTFG.c, ConvertUTFG.h),
                and changed "UTF" to "UTFG" in function names.
                One new function, isLeadingUTFX16Unit().

    See the header file "ConvertUTFG.h" for complete documentation.

------------------------------------------------------------------------ */


#include "ConvertUTFG.h"
#ifdef CVTUTF_DEBUG
#include <stdio.h>
#endif

static const int halfShift  = 10; /* used for shifting by 10 bits */

static const UTF32 halfBase = 0x0010000UL;
static const UTF32 halfMask = 0x3FFUL;

#define UNI_SUR_HIGH_START  (UTF32)0xD800
#define UNI_SUR_HIGH_END    (UTF32)0xDBFF
#define UNI_SUR_LOW_START   (UTF32)0xDC00
#define UNI_SUR_LOW_END     (UTF32)0xDFFF
#define false           0
#define true            1

/* --------------------------------------------------------------------- */

ConversionResult ConvertUTFG32toUTFG16 (
        const UTF32** sourceStart, const UTF32* sourceEnd, 
        UTF16** targetStart, UTF16* targetEnd, ConversionFlags flags) {
    ConversionResult result = conversionOK;
    const UTF32* source = *sourceStart;
    UTF16* target = *targetStart;
    while (source < sourceEnd) {
        UTF32 ch;
        if (target >= targetEnd) {
            result = targetExhausted; break;
        }
        ch = *source++;
        if (ch <= UNI_MAX_BMP) { /* Target is a character <= 0xFFFF */
            /* UTF-16 surrogate values are illegal in UTF-32; 0xffff or 0xfffe are both reserved values */
            if (ch >= UNI_SUR_HIGH_START && ch <= UNI_SUR_LOW_END) {
                if (flags == strictConversion) {
                    --source; /* return to the illegal value itself */
                    result = sourceIllegal;
                    break;
                } else {
                    *target++ = UNI_REPLACEMENT_CHAR;
                }
            } else {
                *target++ = (UTF16)ch; /* normal case */
            }
#if UTFG
        } else if (ch > UNI_MAX_UTF16 && ch < 0x80000000) {
            int shift, nTrailing = (ch < 0x4000000) ? 2 : 3;
            if (target + nTrailing >= targetEnd) {
                --source; /* Back up source pointer! */
                result = targetExhausted; break;
            }
            shift = 9 * nTrailing;
            *target++ = ((nTrailing == 3) ? 0xDD00 : 0xDC00) | (ch >> shift);
            do {
                shift -= 9;
                *target++ = 0xDE00 | ((ch >> shift) & 0x3FF);
            } while (shift != 0);
#endif
        } else if (ch > UNI_MAX_LEGAL_UTF32) {
            if (flags == strictConversion) {
                --source; /* return to the illegal value itself */
                result = sourceIllegal;
                break;
            } else {
                *target++ = UNI_REPLACEMENT_CHAR;
            }
        } else {
            /* target is a character in range 0xFFFF - 0x10FFFF. */
            if (target + 1 >= targetEnd) {
                --source; /* Back up source pointer! */
                result = targetExhausted; break;
            }
            ch -= halfBase;
            *target++ = (UTF16)((ch >> halfShift) + UNI_SUR_HIGH_START);
            *target++ = (UTF16)((ch & halfMask) + UNI_SUR_LOW_START);
        }
    }
    *sourceStart = source;
    *targetStart = target;
    return result;
}

/* --------------------------------------------------------------------- */

ConversionResult ConvertUTFG16toUTFG32 (
        const UTF16** sourceStart, const UTF16* sourceEnd, 
        UTF32** targetStart, UTF32* targetEnd, ConversionFlags flags) {
    ConversionResult result = conversionOK;
    const UTF16* source = *sourceStart;
    UTF32* target = *targetStart;
    UTF32 ch, ch2;
    while (source < sourceEnd) {
        const UTF16* oldSource = source; /*  In case we have to back up because of target overflow. */
        ch = *source++;
        /* If we have a surrogate pair, convert to UTF32 first. */
        if (ch >= UNI_SUR_HIGH_START && ch <= UNI_SUR_HIGH_END) {
            /* If the 16 bits following the high surrogate are in the source buffer... */
            if (source < sourceEnd) {
                ch2 = *source;
                /* If it's a low surrogate, convert to UTF32. */
                if (ch2 >= UNI_SUR_LOW_START && ch2 <= UNI_SUR_LOW_END) {
                    ch = ((ch - UNI_SUR_HIGH_START) << halfShift)
                        + (ch2 - UNI_SUR_LOW_START) + halfBase;
                    ++source;
                } else if (flags == strictConversion) { /* it's an unpaired high surrogate */
                    --source; /* return to the illegal value itself */
                    result = sourceIllegal;
                    break;
                }
            } else { /* We don't have the 16 bits following the high surrogate. */
                --source; /* return to the high surrogate */
                result = sourceExhausted;
                break;
            }
#if UTFG
        } else if (ch >= 0xDC04 && ch <= 0xDD0F) {
            int nTrailing = (ch < 0xDD00) ? 2 : 3;
            /* If the trailing units are in the source buffer... */
            if (source + nTrailing <= sourceEnd) {
                int i;
                ch2 = ch & 0xff;
                for (i = 0; i < nTrailing; i++) {
                    if (source[i] < 0xDE00 || source[i] > 0xDFFF) {
                        ch2 = 0; /* not well-formed */
                        break;
                    }
                    ch2 = (ch2 << 9) | (source[i] & 0x1FF);
                }
                if (ch2 != 0 && ((nTrailing == 2 && ch2 > 0x10FFFF)
                              || (nTrailing == 3 && ch2 > 0x3FFFFFF))) {
                    ch = ch2;
                    source += nTrailing;
                } else if (flags == strictConversion) { /* not well-formed */
                    --source; /* return to the illegal value itself */
                    result = sourceIllegal;
                    break;
                }
            } else { /* We don't have the trailing units following the leading unit. */
                --source; /* return to the leading unit */
                result = sourceExhausted;
                break;
            }
#endif
        } else if (flags == strictConversion) {
            /* UTF-16 surrogate values are illegal in UTF-32 */
            if (ch >= UNI_SUR_LOW_START && ch <= UNI_SUR_LOW_END) {
                --source; /* return to the illegal value itself */
                result = sourceIllegal;
                break;
            }
        }
        if (target >= targetEnd) {
            source = oldSource; /* Back up source pointer! */
            result = targetExhausted; break;
        }
        *target++ = ch;
    }
    *sourceStart = source;
    *targetStart = target;
#ifdef CVTUTF_DEBUG
if (result == sourceIllegal) {
    fprintf(stderr, "ConvertUTF16toUTF32 illegal seq 0x%04x,%04x\n", ch, ch2);
    fflush(stderr);
}
#endif
    return result;
}

/* --------------------------------------------------------------------- */

/*
 * Index into the table below with the first byte of a UTF-8 sequence to
 * get the number of trailing bytes that are supposed to follow it.
 * Note that *legal* UTF-G-8 values can have up to 5 trailing bytes.
 */
static const char trailingBytesForUTF8[256] = {
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1, 1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,
    2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2, 3,3,3,3,3,3,3,3,4,4,4,4,5,5,5,5
};

/*
 * Magic values subtracted from a buffer value during UTF8 conversion.
 * This table contains as many values as there might be trailing bytes
 * in a UTF-8 sequence.
 */
static const UTF32 offsetsFromUTF8[6] = { 0x00000000UL, 0x00003080UL, 0x000E2080UL, 
                     0x03C82080UL, 0xFA082080UL, 0x82082080UL };

/*
 * Once the bits are split out into bytes of UTF-8, this is a mask OR-ed
 * into the first byte, depending on how many bytes follow.  There are
 * as many entries in this table as there are UTF-8 sequence types.
 * (I.e., one byte sequence, two byte... etc.). Remember that sequences
 * for *legal* UTF-G-8 will be 6 or fewer bytes total.
 */
static const UTF8 firstByteMark[7] = { 0x00, 0x00, 0xC0, 0xE0, 0xF0, 0xF8, 0xFC };

/* --------------------------------------------------------------------- */

/* The interface converts a whole buffer to avoid function-call overhead.
 * Constants have been gathered. Loops & conditionals have been removed as
 * much as possible for efficiency, in favor of drop-through switches.
 * (See "Note A" at the bottom of the file for equivalent code.)
 * If your compiler supports it, the "isLegalUTF8" call can be turned
 * into an inline function.
 */

/* --------------------------------------------------------------------- */

ConversionResult ConvertUTFG16toUTFG8 (
        const UTF16** sourceStart, const UTF16* sourceEnd, 
        UTF8** targetStart, UTF8* targetEnd, ConversionFlags flags) {
    ConversionResult result = conversionOK;
    const UTF16* source = *sourceStart;
    UTF8* target = *targetStart;
    while (source < sourceEnd) {
        UTF32 ch;
        unsigned short bytesToWrite = 0;
        const UTF32 byteMask = 0xBF;
        const UTF32 byteMark = 0x80; 
        const UTF16* oldSource = source; /* In case we have to back up because of target overflow. */
        ch = *source++;
        /* If we have a surrogate pair, convert to UTF32 first. */
        if (ch >= UNI_SUR_HIGH_START && ch <= UNI_SUR_HIGH_END) {
            /* If the 16 bits following the high surrogate are in the source buffer... */
            if (source < sourceEnd) {
                UTF32 ch2 = *source;
                /* If it's a low surrogate, convert to UTF32. */
                if (ch2 >= UNI_SUR_LOW_START && ch2 <= UNI_SUR_LOW_END) {
                    ch = ((ch - UNI_SUR_HIGH_START) << halfShift)
                        + (ch2 - UNI_SUR_LOW_START) + halfBase;
                    ++source;
                } else if (flags == strictConversion) { /* it's an unpaired high surrogate */
                    --source; /* return to the illegal value itself */
                    result = sourceIllegal;
                    break;
                }
            } else { /* We don't have the 16 bits following the high surrogate. */
                --source; /* return to the high surrogate */
                result = sourceExhausted;
                break;
            }
#if UTFG
        } else if (ch >= 0xDC04 && ch <= 0xDD0F) {
            int nTrailing = (ch < 0xDD00) ? 2 : 3;
            /* If the trailing units are in the source buffer... */
            if (source + nTrailing <= sourceEnd) {
                int i;
                UTF32 ch2 = ch & 0xff;
                for (i = 0; i < nTrailing; i++) {
                    if (source[i] < 0xDE00 || source[i] > 0xDFFF) {
                        ch2 = 0; /* not well-formed */
                        break;
                    }
                    ch2 = (ch2 << 9) | (source[i] & 0x1FF);
                }
                if (ch2 != 0 && ((nTrailing == 2 && ch2 > 0x10FFFF)
                              || (nTrailing == 3 && ch2 > 0x3FFFFFF))) {
                    ch = ch2;
                    source += nTrailing;
                } else if (flags == strictConversion) { /* not well-formed */
                    --source; /* return to the illegal value itself */
                    result = sourceIllegal;
                    break;
                }
            } else { /* We don't have the trailing units following the leading unit. */
                --source; /* return to the leading unit */
                result = sourceExhausted;
                break;
            }
#endif
        } else if (flags == strictConversion) {
            /* UTF-16 surrogate values are illegal in UTF-32 */
            if (ch >= UNI_SUR_LOW_START && ch <= UNI_SUR_LOW_END) {
                --source; /* return to the illegal value itself */
                result = sourceIllegal;
                break;
            }
        }
        /* Figure out how many bytes the result will require */
        if (ch < (UTF32)0x80) {             bytesToWrite = 1;
        } else if (ch < (UTF32)0x800) {     bytesToWrite = 2;
        } else if (ch < (UTF32)0x10000) {   bytesToWrite = 3;
#if UTFG
        } else if (ch < (UTF32)0x200000) {   bytesToWrite = 4;
        } else if (ch < (UTF32)0x4000000) {  bytesToWrite = 5;
        } else if (ch < (UTF32)0x80000000) { bytesToWrite = 6;
#else
        } else if (ch < (UTF32)0x110000) {  bytesToWrite = 4;        
#endif
        } else {                            bytesToWrite = 3;
                                            ch = UNI_REPLACEMENT_CHAR;
        }

        target += bytesToWrite;
        if (target > targetEnd) {
            source = oldSource; /* Back up source pointer! */
            target -= bytesToWrite; result = targetExhausted; break;
        }
        switch (bytesToWrite) { /* note: everything falls through. */
#if UTFG
            case 6: *--target = (UTF8)((ch | byteMark) & byteMask); ch >>= 6;
            case 5: *--target = (UTF8)((ch | byteMark) & byteMask); ch >>= 6;
#endif
            case 4: *--target = (UTF8)((ch | byteMark) & byteMask); ch >>= 6;
            case 3: *--target = (UTF8)((ch | byteMark) & byteMask); ch >>= 6;
            case 2: *--target = (UTF8)((ch | byteMark) & byteMask); ch >>= 6;
            case 1: *--target =  (UTF8)(ch | firstByteMark[bytesToWrite]);
        }
        target += bytesToWrite;
    }
    *sourceStart = source;
    *targetStart = target;
    return result;
}

/* --------------------------------------------------------------------- */

/*
 * Utility routine to tell whether a sequence of bytes is legal UTF-G-8.
 * This must be called with the length pre-determined by the first byte.
 * If not calling this from ConvertUTFG8to*, then the length can be set by:
 *  length = trailingBytesForUTF8[*source]+1;
 * and the sequence is illegal right away if there aren't that many bytes
 * available.
 * If presented with a length > 6, this returns false.  The UTF-G
 * definition of UTF-G-8 goes up to 6-byte sequences.
 */

static Boolean isLegalUTFG8(const UTF8 *source, int length) {
    UTF8 a;
    const UTF8 *srcptr = source+length;
    switch (length) {
    default: return false;
        /* Everything else falls through when "true"... */
#if UTFG
    case 6: if ((a = (*--srcptr)) < 0x80 || a > 0xBF) return false;
    case 5: if ((a = (*--srcptr)) < 0x80 || a > 0xBF) return false;
#endif
    case 4: if ((a = (*--srcptr)) < 0x80 || a > 0xBF) return false;
    case 3: if ((a = (*--srcptr)) < 0x80 || a > 0xBF) return false;
    case 2: if ((a = (*--srcptr)) > 0xBF) return false;

        switch (*source) {
            /* no fall-through in this inner switch */
            case 0xE0: if (a < 0xA0) return false; break;
            case 0xED: if (a > 0x9F) return false; break;
            case 0xF0: if (a < 0x90) return false; break;
#if UTFG
            /* U+1FFFFF = F7 BF BF BF; U+200000 = F8 88 80 80 80 = 1st valid 5-byte */
            case 0xF8: if (a < 0x88) return false; break;
            /* U+3FFFFFF = FB BF BF BF BF; U+4000000 = FC 84 80 80 80 80 = 1st valid 6-byte */
            case 0xFC: if (a < 0x84) return false; break;
#else
            case 0xF4: if (a > 0x8F) return false; break;
#endif
            default:   if (a < 0x80) return false;
        }

    case 1: if (*source >= 0x80 && *source < 0xC2) return false;
    }
#if UTFG
    if (*source > 0xFD) return false; /* U+7FFFFFFF = FD BF BF BF BF BF */
#else
    if (*source > 0xF4) return false;
#endif
    return true;
}

/* --------------------------------------------------------------------- */

/*
 * Exported function to return whether a UTF-G-8 sequence is legal or not.
 * This is not used here; it's just exported.
 */
Boolean isLegalUTFG8Sequence(const UTF8 *source, const UTF8 *sourceEnd) {
    int length = trailingBytesForUTF8[*source]+1;
    if (source+length > sourceEnd) {
        return false;
    }
    return isLegalUTFG8(source, length);
}

/* --------------------------------------------------------------------- */

ConversionResult ConvertUTFG8toUTFG16 (
        const UTF8** sourceStart, const UTF8* sourceEnd, 
        UTF16** targetStart, UTF16* targetEnd, ConversionFlags flags) {
    ConversionResult result = conversionOK;
    const UTF8* source = *sourceStart;
    UTF16* target = *targetStart;
    while (source < sourceEnd) {
        UTF32 ch = 0;
        unsigned short extraBytesToRead = trailingBytesForUTF8[*source];
        if (source + extraBytesToRead >= sourceEnd) {
            result = sourceExhausted; break;
        }
        /* Do this check whether lenient or strict */
        if (! isLegalUTFG8(source, extraBytesToRead+1)) {
            result = sourceIllegal;
            break;
        }
        /*
         * The cases all fall through. See "Note A" below.
         */
        switch (extraBytesToRead) {
            case 5: ch += *source++; ch <<= 6; /* legal UTF-G-8 */
            case 4: ch += *source++; ch <<= 6; /* legal UTF-G-8 */
            case 3: ch += *source++; ch <<= 6;
            case 2: ch += *source++; ch <<= 6;
            case 1: ch += *source++; ch <<= 6;
            case 0: ch += *source++;
        }
        ch -= offsetsFromUTF8[extraBytesToRead];

        if (target >= targetEnd) {
            source -= (extraBytesToRead+1); /* Back up source pointer! */
            result = targetExhausted; break;
        }
        if (ch <= UNI_MAX_BMP) { /* Target is a character <= 0xFFFF */
            /* UTF-16 surrogate values are illegal in UTF-32 */
            if (ch >= UNI_SUR_HIGH_START && ch <= UNI_SUR_LOW_END) {
                if (flags == strictConversion) {
                    source -= (extraBytesToRead+1); /* return to the illegal value itself */
                    result = sourceIllegal;
                    break;
                } else {
                    *target++ = UNI_REPLACEMENT_CHAR;
                }
            } else {
                *target++ = (UTF16)ch; /* normal case */
            }
#if UTFG
        } else if (ch > UNI_MAX_UTF16 && ch < 0x80000000) {
            int shift, nTrailing = (ch < 0x4000000) ? 2 : 3;
            if (target + nTrailing >= targetEnd) {
                --source; /* Back up source pointer! */
                result = targetExhausted; break;
            }
            shift = 9 * nTrailing;
            *target++ = ((nTrailing == 3) ? 0xDD00 : 0xDC00) | (ch >> shift);
            do {
                shift -= 9;
                *target++ = 0xDE00 | ((ch >> shift) & 0x3FF);
            } while (shift != 0);
#endif
        } else if (ch > UNI_MAX_UTF16) {
            if (flags == strictConversion) {
                result = sourceIllegal;
                source -= (extraBytesToRead+1); /* return to the start */
                break; /* Bail out; shouldn't continue */
            } else {
                *target++ = UNI_REPLACEMENT_CHAR;
            }
        } else {
            /* target is a character in range 0xFFFF - 0x10FFFF. */
            if (target + 1 >= targetEnd) {
                source -= (extraBytesToRead+1); /* Back up source pointer! */
                result = targetExhausted; break;
            }
            ch -= halfBase;
            *target++ = (UTF16)((ch >> halfShift) + UNI_SUR_HIGH_START);
            *target++ = (UTF16)((ch & halfMask) + UNI_SUR_LOW_START);
        }
    }
    *sourceStart = source;
    *targetStart = target;
    return result;
}

/* --------------------------------------------------------------------- */

ConversionResult ConvertUTFG32toUTFG8 (
        const UTF32** sourceStart, const UTF32* sourceEnd, 
        UTF8** targetStart, UTF8* targetEnd, ConversionFlags flags) {
    ConversionResult result = conversionOK;
    const UTF32* source = *sourceStart;
    UTF8* target = *targetStart;
    while (source < sourceEnd) {
        UTF32 ch;
        unsigned short bytesToWrite = 0;
        const UTF32 byteMask = 0xBF;
        const UTF32 byteMark = 0x80; 
        ch = *source++;
        if (flags == strictConversion ) {
            /* UTF-16 surrogate values are illegal in UTF-32 */
            if (ch >= UNI_SUR_HIGH_START && ch <= UNI_SUR_LOW_END) {
                --source; /* return to the illegal value itself */
                result = sourceIllegal;
                break;
            }
        }
        /*
         * Figure out how many bytes the result will require. Turn any
         * illegally large UTF32 things into replacement chars.
         */
        if (ch < (UTF32)0x80) {             bytesToWrite = 1;
        } else if (ch < (UTF32)0x800) {     bytesToWrite = 2;
        } else if (ch < (UTF32)0x10000) {   bytesToWrite = 3;
#if UTFG
        } else if (ch < (UTF32)0x200000) {   bytesToWrite = 4;
        } else if (ch < (UTF32)0x4000000) {  bytesToWrite = 5;
        } else if (ch < (UTF32)0x80000000) { bytesToWrite = 6;
#else
        } else if (ch <= UNI_MAX_LEGAL_UTF32) {  bytesToWrite = 4;
#endif
        } else {
            if (flags == strictConversion) {
                --source; /* return to the illegal value itself */
                result = sourceIllegal;
                break;
            }
            bytesToWrite = 3;
            ch = UNI_REPLACEMENT_CHAR;
        }
        
        target += bytesToWrite;
        if (target > targetEnd) {
            --source; /* Back up source pointer! */
            target -= bytesToWrite; result = targetExhausted; break;
        }
        switch (bytesToWrite) { /* note: everything falls through. */
#if UTFG
            case 6: *--target = (UTF8)((ch | byteMark) & byteMask); ch >>= 6;
            case 5: *--target = (UTF8)((ch | byteMark) & byteMask); ch >>= 6;
#endif
            case 4: *--target = (UTF8)((ch | byteMark) & byteMask); ch >>= 6;
            case 3: *--target = (UTF8)((ch | byteMark) & byteMask); ch >>= 6;
            case 2: *--target = (UTF8)((ch | byteMark) & byteMask); ch >>= 6;
            case 1: *--target = (UTF8) (ch | firstByteMark[bytesToWrite]);
        }
        target += bytesToWrite;
    }
    *sourceStart = source;
    *targetStart = target;
    return result;
}

/* --------------------------------------------------------------------- */

ConversionResult ConvertUTFG8toUTFG32 (
        const UTF8** sourceStart, const UTF8* sourceEnd, 
        UTF32** targetStart, UTF32* targetEnd, ConversionFlags flags) {
    ConversionResult result = conversionOK;
    const UTF8* source = *sourceStart;
    UTF32* target = *targetStart;
    while (source < sourceEnd) {
        UTF32 ch = 0;
        unsigned short extraBytesToRead = trailingBytesForUTF8[*source];
        if (source + extraBytesToRead >= sourceEnd) {
            result = sourceExhausted; break;
        }
        /* Do this check whether lenient or strict */
        if (! isLegalUTFG8(source, extraBytesToRead+1)) {
            result = sourceIllegal;
            break;
        }
        /*
         * The cases all fall through. See "Note A" below.
         */
        switch (extraBytesToRead) {
            case 5: ch += *source++; ch <<= 6;
            case 4: ch += *source++; ch <<= 6;
            case 3: ch += *source++; ch <<= 6;
            case 2: ch += *source++; ch <<= 6;
            case 1: ch += *source++; ch <<= 6;
            case 0: ch += *source++;
        }
        ch -= offsetsFromUTF8[extraBytesToRead];

        if (target >= targetEnd) {
            source -= (extraBytesToRead+1); /* Back up the source pointer! */
            result = targetExhausted; break;
        }
#if UTFG
        if (ch <= 0x7FFFFFFF) {
#else
        if (ch <= UNI_MAX_LEGAL_UTF32) {
#endif
            /*
             * UTF-16 surrogate values are illegal in UTF-32, and anything
             * over 0x7FFFFFFF is illegal.
             */
            if (ch >= UNI_SUR_HIGH_START && ch <= UNI_SUR_LOW_END) {
                if (flags == strictConversion) {
                    source -= (extraBytesToRead+1); /* return to the illegal value itself */
                    result = sourceIllegal;
                    break;
                } else {
                    *target++ = UNI_REPLACEMENT_CHAR;
                }
            } else {
                *target++ = ch;
            }
        } else { /* i.e., ch > 0x7FFFFFFF */
            if (flags == strictConversion) {
                source -= (extraBytesToRead+1); /* return to the start */
                result = sourceIllegal;
                break;
            }
            *target++ = UNI_REPLACEMENT_CHAR;
        }
    }
    *sourceStart = source;
    *targetStart = target;
    return result;
}

/* ---------------------------------------------------------------------

    Note A.
    The fall-through switches in UTF-8 reading code save a
    temp variable, some decrements & conditionals.  The switches
    are equivalent to the following loop:
        {
            int tmpBytesToRead = extraBytesToRead+1;
            do {
                ch += *source++;
                --tmpBytesToRead;
                if (tmpBytesToRead) ch <<= 6;
            } while (tmpBytesToRead > 0);
        }
    In UTF-8 writing code, the switches on "bytesToWrite" are
    similarly unrolled loops.

   --------------------------------------------------------------------- */

#if UTFG
/* Note: This function works for UTF-G-16 and the other UTF-X-16 encoding forms.
    It can be called by either of the names (with "G" or "X"), given this line in the
    header file ConvertUTFG.h: #define isLeadingUTFG16Unit isLeadingUTFX16Unit */
Boolean isLeadingUTFX16Unit(const UTF16 *buf, int i)
/* Return true if buf[i] is a leading UTF-G-16 (or UTF-X-16) unit (or a non-surrogate, 1-unit code).
   Return false if buf[i] is a trailing unit.
     If i != 0, then buf[i-1] is assumed to be accessible.
     If i == 0, then buf[1] is assumed to be accessible. If buf[0] is the only unit in the
   buffer (the last unit in the string), then the caller should set buf[1] = 0 (or any
   nonsurrogate value) before calling this function. */
{
    if ((buf[i] | 0x03FF) != 0xDFFF) return true; /* DC00..DFFF = 110111xxxxxxxxxx binary */
    if (buf[i] > 0xDDFF) return false;
    return i ? ((buf[i-1] | 0x03FF) != 0xDBFF) /* D800..DBFF = 110110xxxxxxxxxx binary */
             : ((buf[1] | 0x1FF) == 0xDFFF);   /* DE00..DFFF = 1101111xxxxxxxxx binary */
}
#endif

#if 0
        /* Note: the following is a verbose and unoptimized version of isLeadingUTFX16Unit(). */
        if (buf[i] < 0xDC00 || buf[i] > 0xDFFF) {
                return true; /* Not DC00..DFFF. Must be leading. */
        }
        /* buf[i] is a surrogate DC00..DFFF. */
        if (buf[i] > 0xDDFF) {
                return false; /* DE00..DFFF, always trailing. */
        }
        /* buf[i] is a surrogate DC00..DDFF (only DC04..DD0F are valid
                for UTF-G, but apply the rule that also works for UTF-E and beyond). */
        if (i != 0) { /* Rule: A unit DC00..DDFF is trailing if (and only if)
                         it is immediately preceded by a unit D800..DBFF. */
                return (buf[i-1] >= 0xD800 && buf[i-1] <= 0xDBFF) ? false : true;
        }
        /* Rule: A unit DC00..DDFF is leading if (and only if)
                 it is immediately followed by a unit DE00..DFFF. */
        return (buf[1] >= 0xDE00 && buf[1] <= 0xDFFF) ? true : false;
#endif
