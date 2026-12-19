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
 * The UTF-X generic converter was made by Nexus Tribarixa in 2026 as
 * part of the UCS-X revival.
 *
 * ConvertUTFX.c - generic converter over the four UCS-X spaces.
 *
 * Built on ConvertUTFInf.c (link both, or include both from a harness).
 * The UTF-∞ forms encode every value of UCS-G and UCS-E identically
 * inside those spaces, so one engine plus space validation implements
 * all four.  The UTF-32 side is one code point per element, as in
 * ConvertUTF.
 */

#include "ConvertUTFX.h"

const char* UTFXSpaceName(UTFXSpace space) {
    switch (space) {
    case UTFXSpaceM: return "UCS-M";
    case UTFXSpaceG: return "UCS-G";
    case UTFXSpaceE: return "UCS-E";
    case UTFXSpaceInf: return "UCS-Infinity";
    default: return "UCS-?";
    }
}

int UTFXSpaceDigitLimit(UTFXSpace space) {
    switch (space) {
    case UTFXSpaceM: return 6;
    case UTFXSpaceG: return 8;
    case UTFXSpaceE: return 16;
    case UTFXSpaceInf: return 0; /* unbounded */
    default: return 0;
    }
}

int UTFXSpaceContains(const UTFX* cp, UTFXSpace space) {
    UTFX max;
    if (!cp) return 0;
    switch (space) {
    case UTFXSpaceM: UTFXSetU64(&max, 0x10FFFFull); break;
    case UTFXSpaceG: UTFXSetU64(&max, 0x7FFFFFFFull); break;
    case UTFXSpaceE: UTFXFromHex(&max, "7FFFFFFFFFFFFFFF"); break;
    case UTFXSpaceInf: return 1;
    default: return 0;
    }
    return UTFXCompare(cp, &max) <= 0;
}

int UTFXSpaceIsScalar(const UTFX* cp, UTFXSpace space) {
    unsigned long long small = 0;
    if (!cp) return 0;
    if (UTFXToU64(cp, &small) && small >= 0xD800ull && small <= 0xDFFFull) return 0;
    return UTFXSpaceContains(cp, space);
}

/* Validate a code point against the space, applying the strict/lenient
   policy.  May replace ch with U+FFFD in lenient mode. */
static ConversionResult validateSpace(UTFX* ch, UTFXSpace space, ConversionFlags flags) {
    unsigned long long small = 0;
    if (UTFXToU64(ch, &small) && small >= 0xD800ull && small <= 0xDFFFull) {
        if (flags == strictConversion) return sourceIllegal;
        UTFXSetU64(ch, UNI_REPLACEMENT_CHAR);
        return conversionOK;
    }
    if (!UTFXSpaceContains(ch, space)) {
        if (flags == strictConversion) return sourceIllegal;
        UTFXSetU64(ch, UNI_REPLACEMENT_CHAR);
    }
    return conversionOK;
}

/* Decode one code from UTF-8 into a code point.  Does not advance on error. */
static ConversionResult decode8One(
    const UTF8* source, const UTF8* sourceEnd, UTFX* ch,
    size_t* consumed, ConversionFlags flags
) {
    const UTF8* s = source;
    UTFX* t = ch;
    ConversionResult r = ConvertUTFInf8toUTFInf32(&s, sourceEnd, &t, ch + 1, flags);
    *consumed = (r == conversionOK) ? (size_t)(s - source) : 0;
    return r;
}

/* Decode one code from UTF-16 into a code point.  Does not advance on error. */
static ConversionResult decode16One(
    const UTF16* source, const UTF16* sourceEnd, UTFX* ch,
    size_t* consumed, ConversionFlags flags
) {
    const UTF16* s = source;
    UTFX* t = ch;
    ConversionResult r = ConvertUTFInf16toUTFInf32(&s, sourceEnd, &t, ch + 1, flags);
    *consumed = (r == conversionOK) ? (size_t)(s - source) : 0;
    return r;
}

static ConversionResult encode8One(const UTFX* ch, UTF8** target, UTF8* targetEnd) {
    const UTFX* cp = ch;
    return ConvertUTFInf32toUTFInf8(&cp, ch + 1, target, targetEnd, strictConversion);
}

static ConversionResult encode16One(const UTFX* ch, UTF16** target, UTF16* targetEnd) {
    const UTFX* cp = ch;
    return ConvertUTFInf32toUTFInf16(&cp, ch + 1, target, targetEnd, strictConversion);
}

ConversionResult ConvertUTFX8toUTFX16(
        const UTF8** sourceStart, const UTF8* sourceEnd,
        UTF16** targetStart, UTF16* targetEnd, ConversionFlags flags,
        UTFXSpace space) {
    ConversionResult result = conversionOK;
    const UTF8* source = *sourceStart;
    UTF16* target = *targetStart;
    while (source < sourceEnd) {
        UTFX ch;
        size_t consumed = 0;
        ConversionResult r = decode8One(source, sourceEnd, &ch, &consumed, flags);
        if (r != conversionOK) { result = r; break; }
        r = validateSpace(&ch, space, flags);
        if (r != conversionOK) { result = r; break; }
        r = encode16One(&ch, &target, targetEnd);
        if (r != conversionOK) { result = r; break; }
        source += consumed;
    }
    *sourceStart = source;
    *targetStart = target;
    return result;
}

ConversionResult ConvertUTFX16toUTFX8(
        const UTF16** sourceStart, const UTF16* sourceEnd,
        UTF8** targetStart, UTF8* targetEnd, ConversionFlags flags,
        UTFXSpace space) {
    ConversionResult result = conversionOK;
    const UTF16* source = *sourceStart;
    UTF8* target = *targetStart;
    while (source < sourceEnd) {
        UTFX ch;
        size_t consumed = 0;
        ConversionResult r = decode16One(source, sourceEnd, &ch, &consumed, flags);
        if (r != conversionOK) { result = r; break; }
        r = validateSpace(&ch, space, flags);
        if (r != conversionOK) { result = r; break; }
        r = encode8One(&ch, &target, targetEnd);
        if (r != conversionOK) { result = r; break; }
        source += consumed;
    }
    *sourceStart = source;
    *targetStart = target;
    return result;
}

ConversionResult ConvertUTFX8toUTFX32(
        const UTF8** sourceStart, const UTF8* sourceEnd,
        UTFX** targetStart, UTFX* targetEnd, ConversionFlags flags,
        UTFXSpace space) {
    ConversionResult result = conversionOK;
    const UTF8* source = *sourceStart;
    UTFX* target = *targetStart;
    while (source < sourceEnd) {
        UTFX ch;
        size_t consumed = 0;
        ConversionResult r = decode8One(source, sourceEnd, &ch, &consumed, flags);
        if (r != conversionOK) { result = r; break; }
        r = validateSpace(&ch, space, flags);
        if (r != conversionOK) { result = r; break; }
        if (target >= targetEnd) { result = targetExhausted; break; }
        *target++ = ch;
        source += consumed;
    }
    *sourceStart = source;
    *targetStart = target;
    return result;
}

ConversionResult ConvertUTFX32toUTFX8(
        const UTFX** sourceStart, const UTFX* sourceEnd,
        UTF8** targetStart, UTF8* targetEnd, ConversionFlags flags,
        UTFXSpace space) {
    ConversionResult result = conversionOK;
    const UTFX* source = *sourceStart;
    UTF8* target = *targetStart;
    while (source < sourceEnd) {
        UTFX ch = *source;
        ConversionResult r = validateSpace(&ch, space, flags);
        if (r != conversionOK) { result = r; break; }
        r = encode8One(&ch, &target, targetEnd);
        if (r != conversionOK) { result = r; break; }
        ++source;
    }
    *sourceStart = source;
    *targetStart = target;
    return result;
}

ConversionResult ConvertUTFX16toUTFX32(
        const UTF16** sourceStart, const UTF16* sourceEnd,
        UTFX** targetStart, UTFX* targetEnd, ConversionFlags flags,
        UTFXSpace space) {
    ConversionResult result = conversionOK;
    const UTF16* source = *sourceStart;
    UTFX* target = *targetStart;
    while (source < sourceEnd) {
        UTFX ch;
        size_t consumed = 0;
        ConversionResult r = decode16One(source, sourceEnd, &ch, &consumed, flags);
        if (r != conversionOK) { result = r; break; }
        r = validateSpace(&ch, space, flags);
        if (r != conversionOK) { result = r; break; }
        if (target >= targetEnd) { result = targetExhausted; break; }
        *target++ = ch;
        source += consumed;
    }
    *sourceStart = source;
    *targetStart = target;
    return result;
}

ConversionResult ConvertUTFX32toUTFX16(
        const UTFX** sourceStart, const UTFX* sourceEnd,
        UTF16** targetStart, UTF16* targetEnd, ConversionFlags flags,
        UTFXSpace space) {
    ConversionResult result = conversionOK;
    const UTFX* source = *sourceStart;
    UTF16* target = *targetStart;
    while (source < sourceEnd) {
        UTFX ch = *source;
        ConversionResult r = validateSpace(&ch, space, flags);
        if (r != conversionOK) { result = r; break; }
        r = encode16One(&ch, &target, targetEnd);
        if (r != conversionOK) { result = r; break; }
        ++source;
    }
    *sourceStart = source;
    *targetStart = target;
    return result;
}
