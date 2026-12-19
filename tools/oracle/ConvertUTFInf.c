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
 *
 * Conversions between UTF-∞-32, UTF-∞-16 and UTF-∞-8.
 *
 * Made by Nexus Tribarixa, 2026, as part of the UCS-X revival.  Derived
 * in structure from ConvertUTFG.c by Thomas Bishop (Wenlin) and the
 * original ConvertUTF code by Mark E. Davis and Rick McGowan.
 *
 * UTFX is a hexadecimal digit string, most significant digit first, so
 * any UCS-X scalar value up to UTFX_MAX_DIGITS digits is handled (an
 * implementation capacity, not a limit of UTF-∞).
 *
 * See ConvertUTFInf.h for the API.
 * ---------------------------------------------------------------------
 */

#include "ConvertUTFInf.h"

#include <limits.h>
#include <stddef.h>

#define false 0
#define true  1

#define UNI_SUR_HIGH_START 0xD800u
#define UNI_SUR_HIGH_END   0xDBFFu
#define UNI_SUR_LOW_START  0xDC00u
#define UNI_SUR_LOW_END    0xDFFFu

/* ---- UTFX helpers ------------------------------------------------------ */

void UTFXSetZero(UTFX* value) { value->length = 0; }

void UTFXSetU64(UTFX* value, unsigned long long v) {
    UTF8 tmp[16];
    unsigned short len = 0;
    while (v) { tmp[len++] = (UTF8)(v & 0xF); v >>= 4; }
    value->length = len;
    for (unsigned short i = 0; i < len; ++i) value->digit[i] = tmp[len - 1 - i];
}

Boolean UTFXToU64(const UTFX* value, unsigned long long* out) {
    unsigned long long x = 0;
    if (value->length > 16) return false;
    for (unsigned short i = 0; i < value->length; ++i) {
        if (x > (ULLONG_MAX >> 4)) return false;
        x = (x << 4) | value->digit[i];
    }
    *out = x;
    return true;
}

int UTFXDigitCount(const UTFX* value) { return value->length; }

int UTFXBitLength(const UTFX* value) {
    unsigned top;
    int bits = 0;
    if (value->length == 0) return 0;
    top = value->digit[0];
    while (top) { ++bits; top >>= 1; }
    return (value->length - 1) * 4 + bits;
}

unsigned UTFXTopDigit(const UTFX* value) {
    return value->length ? value->digit[0] : 0;
}

unsigned UTFXGetBits(const UTFX* value, int pos, int count) {
    unsigned result = 0;
    for (int k = 0; k < count; ++k) {
        int bit = pos + k;
        int from_lsb = bit / 4;
        unsigned d = 0;
        if (from_lsb < (int)value->length) d = value->digit[value->length - 1 - from_lsb];
        result |= ((d >> (bit % 4)) & 1u) << k;
    }
    return result;
}

static void UTFXEnsure(UTFX* value, int digits) {
    while ((int)value->length < digits) {
        for (int i = value->length; i > 0; --i) value->digit[i] = value->digit[i - 1];
        value->digit[0] = 0;
        ++value->length;
    }
}

static void UTFXShiftLeftOne(UTFX* value) {
    unsigned carry = 0;
    for (int i = (int)value->length - 1; i >= 0; --i) {
        unsigned d = value->digit[i];
        value->digit[i] = (UTF8)(((d << 1) | carry) & 0xF);
        carry = (d >> 3) & 1u;
    }
    if (carry && value->length < UTFX_MAX_DIGITS) {
        UTFXEnsure(value, value->length + 1);
        value->digit[0] = 1;
    }
}

void UTFXShiftOr(UTFX* value, int shift, unsigned bits) {
    for (int s = 0; s < shift; ++s) UTFXShiftLeftOne(value);
    for (int k = 0; k < shift; ++k) {
        if ((bits >> k) & 1u) {
            UTFXEnsure(value, k / 4 + 1);
            value->digit[value->length - 1 - k / 4] |= (UTF8)(1u << (k % 4));
        }
    }
}

int UTFXCompare(const UTFX* a, const UTFX* b) {
    if (a->length != b->length) return a->length < b->length ? -1 : 1;
    for (unsigned short i = 0; i < a->length; ++i) {
        if (a->digit[i] != b->digit[i]) return a->digit[i] < b->digit[i] ? -1 : 1;
    }
    return 0;
}

static int hexValue(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

Boolean UTFXFromHex(UTFX* value, const char* hex) {
    unsigned short len = 0;
    if (!hex) return false;
    while (*hex == '0') ++hex;
    while (*hex) {
        int d = hexValue(*hex);
        if (d < 0 || len >= UTFX_MAX_DIGITS) return false;
        value->digit[len++] = (UTF8)d;
        ++hex;
    }
    value->length = len;
    return true;
}

int UTFXToHex(const UTFX* value, char* out, int cap) {
    static const char kHex[] = "0123456789ABCDEF";
    if (value->length == 0) {
        if (cap < 2) return 0;
        out[0] = '0';
        out[1] = '\0';
        return 1;
    }
    if (cap < (int)value->length + 1) return 0;
    for (unsigned short i = 0; i < value->length; ++i) out[i] = kHex[value->digit[i]];
    out[value->length] = '\0';
    return value->length;
}

static Boolean isSurrogateU64(unsigned long long v) {
    return v >= UNI_SUR_HIGH_START && v <= UNI_SUR_LOW_END;
}

/* ---- UTF-8 ------------------------------------------------------------- */

static int trailingBytes8(UTF8 b) {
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

static Boolean legal8(const UTF8* s, int n) {
    int i;
    if (n < 1 || n > 13) return false;
    if (n == 1) return s[0] < 0x80;
    for (i = 1; i < n; ++i) if (s[i] < 0x80 || s[i] > 0xBF) return false;
    switch (n) {
    case 2: return s[0] >= 0xC2 && s[0] <= 0xDF;
    case 3:
        if (s[0] < 0xE0 || s[0] > 0xEF) return false;
        if (s[0] == 0xE0 && s[1] < 0xA0) return false;
        if (s[0] == 0xED && s[1] > 0x9F) return false;
        return true;
    case 4:
        if (s[0] < 0xF0 || s[0] > 0xF7) return false;
        return !(s[0] == 0xF0 && s[1] < 0x90);
    case 5:
        if (s[0] < 0xF8 || s[0] > 0xFB) return false;
        return !(s[0] == 0xF8 && s[1] < 0x88);
    case 6:
        if (s[0] < 0xFC || s[0] > 0xFD) return false;
        return !(s[0] == 0xFC && s[1] < 0x84);
    case 7:
        return s[0] == 0xFE && s[1] >= 0x82;
    case 13:
        if (s[0] != 0xFF) return false;
        return !(s[2] == 0x80 && s[3] == 0x80 && s[4] == 0x80 &&
                 s[5] == 0x80 && s[6] == 0x80);
    default:
        return false;
    }
}

Boolean isLegalUTFInf8Sequence(const UTF8 *source, const UTF8 *sourceEnd) {
    int trailing;
    if (source >= sourceEnd) return false;
    trailing = trailingBytes8(*source);
    if (trailing < 0) return false;
    if ((size_t)(sourceEnd - source) < (size_t)trailing + 1) return false;
    return legal8(source, trailing + 1);
}

static int dec8(const UTF8* s, const UTF8* e, UTFX* out, ConversionResult* result) {
    int trailing, i;
    *result = conversionOK;
    UTFXSetZero(out);
    if (s >= e) { *result = sourceExhausted; return 0; }
    trailing = trailingBytes8(s[0]);
    if (trailing < 0) { *result = sourceIllegal; return 0; }
    if ((size_t)(e - s) < (size_t)trailing + 1) { *result = sourceExhausted; return 0; }
    if (!legal8(s, trailing + 1)) { *result = sourceIllegal; return 0; }
    if (trailing <= 5) {
        int n = trailing + 1;
        int firstBits = (n == 1) ? 7 : 7 - n;
        UTFXShiftOr(out, firstBits, s[0] & ((1u << firstBits) - 1));
        for (i = 1; i < n; ++i) UTFXShiftOr(out, 6, s[i] & 0x3F);
    } else if (trailing == 6) {
        for (i = 1; i <= 6; ++i) UTFXShiftOr(out, 6, s[i] & 0x3F);
    } else if (s[1] <= 0x9F) {
        UTFXShiftOr(out, 5, s[1] & 0x1F);
        for (i = 2; i <= 12; ++i) UTFXShiftOr(out, 6, s[i] & 0x3F);
    } else {
        /* Length-storage form. */
        size_t idx = 1;
        size_t avail = (size_t)(e - s);
        int before = 0;
        int nme = 0;
        int ax, usv_bytes;
        while (idx < avail && s[idx] == 0xB4) { ++before; ++idx; }
        if (idx >= avail) { *result = sourceExhausted; return 0; }
        for (int k = 0; k <= before; ++k) {
            UTF8 b;
            if (idx >= avail) { *result = sourceExhausted; return 0; }
            b = s[idx++];
            if ((b & 0xF0) != 0xA0) { *result = sourceIllegal; return 0; }
            if (k == 0 && before > 0 && (b & 0x0F) == 0) { *result = sourceIllegal; return 0; }
            nme = (nme << 4) | (b & 0x0F);
        }
        ax = nme + 18;
        usv_bytes = ((ax + 2) / 3) * 2;
        if (avail - idx < (size_t)usv_bytes) { *result = sourceExhausted; return 0; }
        for (int k = 0; k < usv_bytes; k += 2) {
            unsigned g = ((unsigned)(s[idx + k] & 0x3F) << 6) |
                         (unsigned)(s[idx + k + 1] & 0x3F);
            UTFXShiftOr(out, 12, g);
        }
        idx += (size_t)usv_bytes;
        return (int)idx;
    }
    return trailing + 1;
}

static int length8(const UTFX* v) {
    int nud = UTFXDigitCount(v);
    int bits = UTFXBitLength(v);
    if (nud < 8 || (nud == 8 && UTFXTopDigit(v) <= 7)) {
        if (bits <= 7) return 1;
        if (bits <= 11) return 2;
        if (bits <= 16) return 3;
        if (bits <= 21) return 4;
        if (bits <= 26) return 5;
        return 6;
    }
    if (bits <= 71) return (bits <= 36) ? 7 : 13;
    return -1;
}

static int enc8(const UTFX* v, UTF8* t, int cap) {
    static const UTF8 mark[7] = { 0, 0, 0xC0, 0xE0, 0xF0, 0xF8, 0xFC };
    int nud = UTFXDigitCount(v);
    int n = length8(v);
    if (n < 0) {
        int nme = nud - 18;
        int digits = 1;
        int usv = ((nud + 2) / 3) * 2;
        int total, o = 0, groups;
        for (int x = nme; x >= 16; x /= 16) ++digits;
        total = 1 + digits + (digits - 1) + usv;
        if (total > cap) return -1;
        t[o++] = 0xFF;
        for (int k = 0; k + 1 < digits; ++k) t[o++] = 0xB4;
        for (int k = digits - 1; k >= 0; --k) t[o++] = (UTF8)(0xA0 | ((nme >> (4 * k)) & 0xF));
        groups = (nud + 2) / 3;
        for (int k = 0; k < groups; ++k) {
            unsigned g = UTFXGetBits(v, 12 * (groups - 1 - k), 12);
            t[o++] = (UTF8)(0x80 | (g >> 6));
            t[o++] = (UTF8)(0x80 | (g & 0x3F));
        }
        return o;
    }
    if (n > cap) return -1;
    if (n <= 6) {
        int bitpos = 0;
        int firstBits = (n == 1) ? 7 : 7 - n;
        for (int i = n - 1; i >= 1; --i) {
            t[i] = (UTF8)(0x80 | UTFXGetBits(v, bitpos, 6));
            bitpos += 6;
        }
        t[0] = (UTF8)(mark[n] | UTFXGetBits(v, bitpos, firstBits));
    } else if (n == 7) {
        int bitpos = 0;
        t[0] = 0xFE;
        for (int i = 6; i >= 1; --i) {
            t[i] = (UTF8)(0x80 | UTFXGetBits(v, bitpos, 6));
            bitpos += 6;
        }
    } else {
        int bitpos = 0;
        t[0] = 0xFF;
        for (int i = 12; i >= 2; --i) {
            t[i] = (UTF8)(0x80 | UTFXGetBits(v, bitpos, 6));
            bitpos += 6;
        }
        t[1] = (UTF8)(0x80 | UTFXGetBits(v, bitpos, 5));
    }
    return n;
}

static Boolean canonical8(const UTFX* v, const UTF8* in, int len) {
    UTF8 buf[256];
    int n = enc8(v, buf, (int)sizeof buf);
    if (n != len) return false;
    for (int i = 0; i < len; ++i) if (buf[i] != in[i]) return false;
    return true;
}

/* ---- UTF-16 ------------------------------------------------------------ */

static int extendedUnits16(const UTFX* v) {
    int bits = UTFXBitLength(v);
    if (bits <= 26) return 3;
    return 3 + (bits - 19) / 8;
}

static void minimum16(int n, UTFX* out) {
    UTFXSetZero(out);
    if (n == 3) {
        UTFXSetU64(out, 0x110000);
        return;
    }
    out->length = (unsigned short)(2 * (n - 1) + 1);
    for (unsigned short i = 0; i < out->length; ++i) out->digit[i] = 0;
    out->digit[0] = 4;
}

static int enc16(const UTFX* v, UTF16* t, int cap, ConversionFlags flags) {
    unsigned long long x = 0;
    Boolean fits = UTFXToU64(v, &x);
    if (fits && x <= 0xFFFF) {
        if (isSurrogateU64(x)) {
            if (flags == strictConversion) return 0;
            x = UNI_REPLACEMENT_CHAR;
        }
        if (cap < 1) return -1;
        t[0] = (UTF16)x;
        return 1;
    }
    if (fits && x <= 0x10FFFF) {
        if (cap < 2) return -1;
        x -= 0x10000;
        t[0] = (UTF16)(0xD800 | (x >> 10));
        t[1] = (UTF16)(0xDC00 | (x & 0x3FF));
        return 2;
    }
    {
        int bits = UTFXBitLength(v);
        if (bits <= 90) {
            int n = extendedUnits16(v);
            int ybits = 11 - n;
            unsigned long long prefix = (((unsigned long long)1 << (n - 2)) - 2) << ybits;
            unsigned long long y = 0;
            if (bits > 9 * (n - 1)) {
                y = UTFXGetBits(v, 9 * (n - 1), ybits) & ((1u << ybits) - 1u);
            }
            if (cap < n) return -1;
            t[0] = (UTF16)(0xDC00 | prefix | y);
            for (int i = 1; i < n; ++i) {
                t[i] = (UTF16)(0xDE00 | UTFXGetBits(v, 9 * (n - 1 - i), 9));
            }
            return n;
        }
        {
            int nud = UTFXDigitCount(v);
            int nmt = nud - 23;
            int lenUnits = 1;
            int usvUnits = (bits + 8) / 9;
            int total, o = 0;
            for (int x2 = nmt; x2 > 0xFF; x2 >>= 8) ++lenUnits;
            total = 1 + (lenUnits - 1) + lenUnits + usvUnits;
            if (cap < total) return -1;
            t[o++] = 0xDDFF;
            for (int k = 0; k + 1 < lenUnits; ++k) t[o++] = 0xDFB4;
            for (int k = lenUnits - 1; k >= 0; --k) {
                t[o++] = (UTF16)(0xDE00 | ((nmt >> (8 * k)) & 0xFF));
            }
            for (int i = 0; i < usvUnits; ++i) {
                t[o++] = (UTF16)(0xDE00 | UTFXGetBits(v, 9 * (usvUnits - 1 - i), 9));
            }
            return o;
        }
    }
}

static int dec16(const UTF16* s, const UTF16* e, UTFX* ch,
                 ConversionResult* result, ConversionFlags flags) {
    UTF16 u0;
    *result = conversionOK;
    UTFXSetZero(ch);
    if (s >= e) { *result = sourceExhausted; return 0; }
    u0 = s[0];
    if (u0 < 0xD800 || u0 >= 0xE000) { UTFXSetU64(ch, u0); return 1; }
    if (u0 <= 0xDBFF) {
        if ((size_t)(e - s) < 2) { *result = sourceExhausted; return 0; }
        if (s[1] >= 0xDC00 && s[1] <= 0xDFFF) {
            UTFXSetU64(ch, 0x10000ull + (((unsigned long long)u0 - 0xD800) << 10) +
                            ((unsigned long long)s[1] - 0xDC00));
            return 2;
        }
        if (flags == strictConversion) { *result = sourceIllegal; return 0; }
        UTFXSetU64(ch, UNI_REPLACEMENT_CHAR);
        return 1;
    }
    if (u0 == 0xDDFF) {
        int i = 1;
        int before = 0;
        int nmt = 0;
        int lenUnits;
        while (s + i < e && s[i] == 0xDFB4) { ++before; ++i; }
        lenUnits = before + 1;
        if ((size_t)(e - s) < (size_t)(i + lenUnits)) { *result = sourceExhausted; return 0; }
        for (int k = 0; k < lenUnits; ++k) {
            UTF16 u = s[i++];
            if (u < 0xDE00 || u > 0xDEFF) { *result = sourceIllegal; return 0; }
            if (k == 0 && before > 0 && (u & 0xFF) == 0) { *result = sourceIllegal; return 0; }
            nmt = (nmt << 8) | (u & 0xFF);
        }
        {
            int usv = (int)(e - (s + i));
            for (int k = 0; k < usv; ++k) {
                if (s[i + k] < 0xDE00 || s[i + k] > 0xDFFF) { *result = sourceIllegal; return 0; }
                UTFXShiftOr(ch, 9, s[i + k] & 0x1FF);
            }
            if (UTFXDigitCount(ch) != nmt + 23) { *result = sourceIllegal; return 0; }
            return i + usv;
        }
    }
    if (u0 <= 0xDDFE) {
        int field = u0 & 0x1FF;
        int m = 0;
        int n, ybits;
        while (m < 9 && ((field >> (8 - m)) & 1)) ++m;
        n = 3 + m;
        ybits = 8 - m;
        if ((size_t)(e - s) < (size_t)n) { *result = sourceExhausted; return 0; }
        for (int k = 1; k < n; ++k) {
            if (s[k] < 0xDE00 || s[k] > 0xDFFF) { *result = sourceIllegal; return 0; }
        }
        UTFXShiftOr(ch, ybits, field & ((1u << ybits) - 1u));
        for (int k = 1; k < n; ++k) UTFXShiftOr(ch, 9, s[k] & 0x1FF);
        {
            UTFX mn;
            minimum16(n, &mn);
            if (UTFXCompare(ch, &mn) < 0) { *result = sourceIllegal; return 0; }
        }
        return n;
    }
    if (flags == strictConversion) { *result = sourceIllegal; return 0; }
    UTFXSetU64(ch, UNI_REPLACEMENT_CHAR);
    return 1;
}

static Boolean canonical16(const UTFX* v, const UTF16* in, int len) {
    UTF16 buf[128];
    int n = enc16(v, buf, 128, strictConversion);
    if (n != len) return false;
    for (int i = 0; i < len; ++i) if (buf[i] != in[i]) return false;
    return true;
}

/* ---- UTF-32 units ------------------------------------------------------ */

static void setNybble(UTFX* units, int g, unsigned d) {
    if (g < 6) units[0].digit[2 + g] = (UTF8)d;
    else units[1 + (g - 6) / 7].digit[1 + (g - 6) % 7] = (UTF8)d;
}

static unsigned getNybble(const UTFX* units, size_t count, int g) {
    if (g < 6) return (count > 0) ? units[0].digit[2 + g] : 0;
    {
        size_t u = 1 + (size_t)(g - 6) / 7;
        if (u >= count) return 0;
        return units[u].digit[1 + (g - 6) % 7];
    }
}

int ConvertCodePointToUTFInf32(const UTFX* ch, UTFX* units, int cap) {
    int nud = UTFXDigitCount(ch);
    if (!units || cap < 1) return 0;
    if (nud < 8 || (nud == 8 && UTFXTopDigit(ch) != 0xE && UTFXTopDigit(ch) != 0xF)) {
        *units = *ch;
        return 1;
    }
    if (nud < 14 || (nud == 14 && UTFXTopDigit(ch) != 0xE && UTFXTopDigit(ch) != 0xF)) {
        if (cap < 2) return 0;
        for (int u = 0; u < 2; ++u) {
            UTFXSetZero(&units[u]);
            units[u].length = 8;
            for (int i = 0; i < 8; ++i) units[u].digit[i] = 0;
        }
        units[0].digit[0] = 0xF;
        units[1].digit[0] = 0xE;
        for (int k = 0; k < 7; ++k) {
            units[0].digit[1 + k] = (UTF8)UTFXGetBits(ch, 4 * (13 - k), 4);
            units[1].digit[1 + k] = (UTF8)UTFXGetBits(ch, 4 * (6 - k), 4);
        }
        return 2;
    }
    if (nud < 20) {
        if (cap < 3) return 0;
        for (int u = 0; u < 3; ++u) {
            UTFXSetZero(&units[u]);
            units[u].length = 8;
            for (int i = 0; i < 8; ++i) units[u].digit[i] = 0;
        }
        units[0].digit[0] = 0xF;
        units[0].digit[1] = 0xF;
        units[1].digit[0] = 0xE;
        units[2].digit[0] = 0xE;
        for (int k = 0; k < 5; ++k) units[0].digit[3 + k] = (UTF8)UTFXGetBits(ch, 4 * (18 - k), 4);
        for (int k = 0; k < 7; ++k) {
            units[1].digit[1 + k] = (UTF8)UTFXGetBits(ch, 4 * (13 - k), 4);
            units[2].digit[1 + k] = (UTF8)UTFXGetBits(ch, 4 * (6 - k), 4);
        }
        return 3;
    }
    {
        int nm = nud - 20;
        int d = 1;
        int units_n, total, pad, start;
        for (int x = nm; x >= 16; x /= 16) ++d;
        units_n = (2 * d + nud + 7) / 7;
        if (cap < units_n) return 0;
        total = 7 * units_n - 1;
        pad = total - (2 * d + nud);
        for (int u = 0; u < units_n; ++u) {
            UTFXSetZero(&units[u]);
            units[u].length = 8;
            for (int i = 0; i < 8; ++i) units[u].digit[i] = 0;
            units[u].digit[0] = (u == 0) ? 0xF : 0xE;
            if (u == 0) units[u].digit[1] = 0xF;
        }
        for (int k = 0; k < nud; ++k) {
            setNybble(units, total - 1 - k, (unsigned)UTFXGetBits(ch, 4 * k, 4));
        }
        start = total - nud - pad - 2 * d;
        for (int k = 0; k < d; ++k) {
            setNybble(units, start + d + k, (unsigned)((nm >> (4 * (d - 1 - k))) & 0xF));
        }
        setNybble(units, start + d - 1, 0xA);
        for (int k = 0; k + 1 < d; ++k) setNybble(units, start + k, 0xB);
        return units_n;
    }
}

ConversionResult ConvertUTFInf32UnitsToCodePoint(
        const UTFX* source, const UTFX* sourceEnd,
        UTFX* out, int* consumed) {
    size_t count;
    unsigned long long x = 0;
    if (source >= sourceEnd) return sourceExhausted;
    count = (size_t)(sourceEnd - source);
    if (UTFXToU64(source, &x) && x <= 0xDFFFFFFFull) {
        *out = *source;
        *consumed = 1;
        return conversionOK;
    }
    if (UTFXToU64(source, &x) && x >= 0xE0000000ull && x <= 0xEFFFFFFFull) {
        return sourceIllegal;
    }
    if (UTFXToU64(source, &x) && x >= 0xF0000000ull && x <= 0xFDFFFFFFull) {
        unsigned long long u1 = 0;
        if (count < 2) return sourceExhausted;
        if (!UTFXToU64(source + 1, &u1) || u1 < 0xE0000000ull || u1 > 0xEFFFFFFFull) {
            return sourceIllegal;
        }
        UTFXSetU64(out, ((x & 0x0FFFFFFFull) << 28) | (u1 & 0x0FFFFFFFull));
        if (UTFXToU64(out, &x) && x < 0xE0000000ull) return sourceIllegal;
        *consumed = 2;
        return conversionOK;
    }
    if (UTFXToU64(source, &x) && x >= 0xFF000000ull && x <= 0xFF0FFFFFull) {
        unsigned long long u1 = 0, u2 = 0;
        if (count < 3) return sourceExhausted;
        if (!UTFXToU64(source + 1, &u1) || !UTFXToU64(source + 2, &u2) ||
            u1 < 0xE0000000ull || u1 > 0xEFFFFFFFull ||
            u2 < 0xE0000000ull || u2 > 0xEFFFFFFFull) {
            return sourceIllegal;
        }
        UTFXSetZero(out);
        for (int k = 0; k < 5; ++k) {
            UTFXShiftOr(out, 4, (unsigned)((x >> (4 * (4 - k))) & 0xF));
        }
        for (int k = 0; k < 7; ++k) {
            UTFXShiftOr(out, 4, (unsigned)((u1 >> (4 * (6 - k))) & 0xF));
        }
        for (int k = 0; k < 7; ++k) {
            UTFXShiftOr(out, 4, (unsigned)((u2 >> (4 * (6 - k))) & 0xF));
        }
        {
            UTFX mn;
            UTFXFromHex(&mn, "E0000000000000");
            if (UTFXCompare(out, &mn) < 0) return sourceIllegal;
        }
        *consumed = 3;
        return conversionOK;
    }
    if (source[0].length == 8 && source[0].digit[0] == 0xF && source[0].digit[1] == 0xF) {
        int g = 0;
        int before = 0;
        int d, nm = 0, nud, units_n, total;
        while (1) {
            size_t u = (g < 6) ? 0 : (size_t)(1 + (g - 6) / 7);
            if (u >= count) return sourceExhausted;
            if (getNybble(source, count, g) != 0xB) break;
            ++before;
            ++g;
        }
        if (getNybble(source, count, g) != 0xA) return sourceIllegal;
        ++g;
        d = before + 1;
        for (int k = 0; k < d; ++k) {
            size_t u = (g < 6) ? 0 : (size_t)(1 + (g - 6) / 7);
            unsigned digit;
            if (u >= count) return sourceExhausted;
            digit = getNybble(source, count, g);
            if (k == 0 && before > 0 && digit == 0) return sourceIllegal;
            nm = (nm << 4) | (int)digit;
            if (nm > (int)count * 8) return sourceIllegal;
            ++g;
        }
        nud = nm + 20;
        units_n = (2 * d + nud + 7) / 7;
        if ((size_t)units_n > count) return sourceExhausted;
        total = 7 * units_n - 1;
        UTFXSetZero(out);
        for (int k = g; k < total; ++k) UTFXShiftOr(out, 4, getNybble(source, count, k));
        if (UTFXDigitCount(out) != nud) return sourceIllegal;
        *consumed = units_n;
        return conversionOK;
    }
    return sourceIllegal;
}

/* ---- Conversions ------------------------------------------------------- */

ConversionResult ConvertUTFInf8toUTFInf32 (
        const UTF8** sourceStart, const UTF8* sourceEnd,
        UTFX** targetStart, UTFX* targetEnd, ConversionFlags flags) {
    ConversionResult result = conversionOK;
    const UTF8* source = *sourceStart;
    UTFX* target = *targetStart;
    while (source < sourceEnd) {
        UTFX ch;
        ConversionResult r;
        unsigned long long small = 0;
        int consumed = dec8(source, sourceEnd, &ch, &r);
        if (consumed == 0) { result = r; break; }
        if (!canonical8(&ch, source, consumed)) { result = sourceIllegal; break; }
        if (UTFXToU64(&ch, &small) && isSurrogateU64(small)) {
            if (flags == strictConversion) { result = sourceIllegal; break; }
            UTFXSetU64(&ch, UNI_REPLACEMENT_CHAR);
        }
        if (target >= targetEnd) { result = targetExhausted; break; }
        *target++ = ch;
        source += consumed;
    }
    *sourceStart = source;
    *targetStart = target;
    return result;
}

ConversionResult ConvertUTFInf32toUTFInf8 (
        const UTFX** sourceStart, const UTFX* sourceEnd,
        UTF8** targetStart, UTF8* targetEnd, ConversionFlags flags) {
    ConversionResult result = conversionOK;
    const UTFX* source = *sourceStart;
    UTF8* target = *targetStart;
    while (source < sourceEnd) {
        UTFX ch = *source;
        unsigned long long small = 0;
        int n;
        if (UTFXToU64(&ch, &small) && isSurrogateU64(small)) {
            if (flags == strictConversion) { result = sourceIllegal; break; }
            UTFXSetU64(&ch, UNI_REPLACEMENT_CHAR);
        }
        n = enc8(&ch, target, (int)(targetEnd - target));
        if (n < 0) { result = targetExhausted; break; }
        target += n;
        ++source;
    }
    *sourceStart = source;
    *targetStart = target;
    return result;
}

ConversionResult ConvertUTFInf16toUTFInf8 (
        const UTF16** sourceStart, const UTF16* sourceEnd,
        UTF8** targetStart, UTF8* targetEnd, ConversionFlags flags) {
    ConversionResult result = conversionOK;
    const UTF16* source = *sourceStart;
    UTF8* target = *targetStart;
    while (source < sourceEnd) {
        UTFX ch;
        ConversionResult r;
        int consumed = dec16(source, sourceEnd, &ch, &r, flags);
        int n;
        if (consumed == 0) { result = r; break; }
        if (!canonical16(&ch, source, consumed)) { result = sourceIllegal; break; }
        n = enc8(&ch, target, (int)(targetEnd - target));
        if (n < 0) { result = targetExhausted; break; }
        target += n;
        source += consumed;
    }
    *sourceStart = source;
    *targetStart = target;
    return result;
}

ConversionResult ConvertUTFInf8toUTFInf16 (
        const UTF8** sourceStart, const UTF8* sourceEnd,
        UTF16** targetStart, UTF16* targetEnd, ConversionFlags flags) {
    ConversionResult result = conversionOK;
    const UTF8* source = *sourceStart;
    UTF16* target = *targetStart;
    while (source < sourceEnd) {
        UTFX ch;
        ConversionResult r;
        int consumed = dec8(source, sourceEnd, &ch, &r);
        int n;
        if (consumed == 0) { result = r; break; }
        if (!canonical8(&ch, source, consumed)) { result = sourceIllegal; break; }
        n = enc16(&ch, target, (int)(targetEnd - target), flags);
        if (n == 0) { result = sourceIllegal; break; }
        if (n < 0) { result = targetExhausted; break; }
        target += n;
        source += consumed;
    }
    *sourceStart = source;
    *targetStart = target;
    return result;
}

ConversionResult ConvertUTFInf32toUTFInf16 (
        const UTFX** sourceStart, const UTFX* sourceEnd,
        UTF16** targetStart, UTF16* targetEnd, ConversionFlags flags) {
    ConversionResult result = conversionOK;
    const UTFX* source = *sourceStart;
    UTF16* target = *targetStart;
    while (source < sourceEnd) {
        int n = enc16(source, target, (int)(targetEnd - target), flags);
        if (n == 0) { result = sourceIllegal; break; }
        if (n < 0) { result = targetExhausted; break; }
        target += n;
        ++source;
    }
    *sourceStart = source;
    *targetStart = target;
    return result;
}

ConversionResult ConvertUTFInf16toUTFInf32 (
        const UTF16** sourceStart, const UTF16* sourceEnd,
        UTFX** targetStart, UTFX* targetEnd, ConversionFlags flags) {
    ConversionResult result = conversionOK;
    const UTF16* source = *sourceStart;
    UTFX* target = *targetStart;
    while (source < sourceEnd) {
        UTFX ch;
        ConversionResult r;
        int consumed = dec16(source, sourceEnd, &ch, &r, flags);
        if (consumed == 0) { result = r; break; }
        if (!canonical16(&ch, source, consumed)) { result = sourceIllegal; break; }
        if (target >= targetEnd) { result = targetExhausted; break; }
        *target++ = ch;
        source += consumed;
    }
    *sourceStart = source;
    *targetStart = target;
    return result;
}

Boolean isLeadingUTFX16Unit(const UTF16 *buf, int i) {
    if ((buf[i] | 0x03FF) != 0xDFFF) return true;
    if (buf[i] > 0xDDFF) return false;
    return i ? ((buf[i - 1] | 0x03FF) != 0xDBFF)
             : ((buf[1] | 0x1FF) == 0xDFFF);
}
