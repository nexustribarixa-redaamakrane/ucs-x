/*
 * utfinf_harness.c
 *
 * Test harness for ConvertUTFInf.c (UTF-∞-8/16/32).
 * Compile and run without arguments:
 *
 *     gcc -std=c99 -Wall -Wextra utfinf_harness.c -o utfinf_harness
 *     ./utfinf_harness
 *
 * Made by Nexus Tribarixa, 2026, as part of the UCS-X revival.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ConvertUTFInf.c"

static int g_checks = 0;
static int g_failures = 0;

#define CHECK(cond)                                                          \
    do {                                                                     \
        ++g_checks;                                                          \
        if (!(cond)) {                                                       \
            ++g_failures;                                                    \
            printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);            \
        }                                                                    \
    } while (0)

static int parse_bytes(const char* text, UTF8* out, int cap) {
    int n = 0;
    const char* p = text;
    while (*p && n < cap) {
        unsigned long v;
        char* end = NULL;
        while (*p == ' ') ++p;
        if (!*p) break;
        v = strtoul(p, &end, 16);
        if (end == p || v > 0xFF) return -1;
        out[n++] = (UTF8)v;
        p = end;
    }
    return n;
}

static int parse_u16(const char* text, UTF16* out, int cap) {
    int n = 0;
    const char* p = text;
    while (*p && n < cap) {
        unsigned long v;
        char* end = NULL;
        while (*p == ' ') ++p;
        if (!*p) break;
        v = strtoul(p, &end, 16);
        if (end == p || v > 0xFFFF) return -1;
        out[n++] = (UTF16)v;
        p = end;
    }
    return n;
}

static int parse_u32_units(const char* text, UTFX* out, int cap) {
    int n = 0;
    const char* p = text;
    while (*p && n < cap) {
        char token[64];
        size_t len = 0;
        while (*p == ' ') ++p;
        if (!*p) break;
        while (*p && *p != ' ' && len + 1 < sizeof token) token[len++] = *p++;
        token[len] = '\0';
        if (!UTFXFromHex(&out[n], token)) return -1;
        ++n;
    }
    return n;
}

static int encode8(const UTFX* value, UTF8* out, int cap) {
    const UTFX* source = value;
    UTF8* target = out;
    ConversionResult r = ConvertUTFInf32toUTFInf8(&source, value + 1, &target, out + cap,
                                                 strictConversion);
    CHECK(r == conversionOK);
    return (int)(target - out);
}

static int encode16(const UTFX* value, UTF16* out, int cap) {
    const UTFX* source = value;
    UTF16* target = out;
    ConversionResult r = ConvertUTFInf32toUTFInf16(&source, value + 1, &target, out + cap,
                                                   strictConversion);
    CHECK(r == conversionOK);
    return (int)(target - out);
}

static int encode32(const UTFX* value, UTFX* out, int cap) {
    return ConvertCodePointToUTFInf32(value, out, cap);
}

static int decode8(const UTF8* in, int len, UTFX* out) {
    const UTF8* source = in;
    UTFX* target = out;
    ConversionResult r = ConvertUTFInf8toUTFInf32(&source, in + len, &target, out + 1,
                                                  strictConversion);
    return (r == conversionOK) ? (int)(source - in) : -1;
}

static int decode16(const UTF16* in, int len, UTFX* out) {
    const UTF16* source = in;
    UTFX* target = out;
    ConversionResult r = ConvertUTFInf16toUTFInf32(&source, in + len, &target, out + 1,
                                                   strictConversion);
    return (r == conversionOK) ? (int)(source - in) : -1;
}

static int decode32(const UTFX* in, int len, UTFX* out) {
    int consumed = 0;
    ConversionResult r = ConvertUTFInf32UnitsToCodePoint(in, in + len, out, &consumed);
    return (r == conversionOK) ? consumed : -1;
}

static void check_vector(const char* value_hex, const char* u8, const char* u16,
                         const char* u32) {
    UTFX value;
    UTF8 expect8[256];
    UTF16 expect16[128];
    UTFX expect32[64];
    UTF8 got8[256];
    UTF16 got16[128];
    UTFX got32[64];
    int n8, n16, n32, n8e, n16e, n32e;
    UTFX back;

    CHECK(UTFXFromHex(&value, value_hex));
    n8e = parse_bytes(u8, expect8, 256);
    n16e = parse_u16(u16, expect16, 128);
    n32e = parse_u32_units(u32, expect32, 64);
    CHECK(n8e >= 0 && n16e >= 0 && n32e >= 0);

    n8 = encode8(&value, got8, 256);
    n16 = encode16(&value, got16, 128);
    n32 = encode32(&value, got32, 64);
    CHECK(n8 == n8e);
    CHECK(n16 == n16e);
    CHECK(n32 == n32e);
    if (n8 == n8e) CHECK(memcmp(got8, expect8, (size_t)n8) == 0);
    if (n16 == n16e) CHECK(memcmp(got16, expect16, (size_t)n16 * sizeof(UTF16)) == 0);
    if (n32 == n32e) {
        for (int i = 0; i < n32; ++i) CHECK(UTFXCompare(&got32[i], &expect32[i]) == 0);
    }

    CHECK(decode8(expect8, n8e, &back) == n8e);
    CHECK(UTFXCompare(&back, &value) == 0);
    CHECK(decode16(expect16, n16e, &back) == n16e);
    CHECK(UTFXCompare(&back, &value) == 0);
    CHECK(decode32(expect32, n32e, &back) == n32e);
    CHECK(UTFXCompare(&back, &value) == 0);

    /* Cross-form conversions. */
    {
        const UTF8* s8 = expect8;
        UTF16 cross16[128];
        UTF16* t16 = cross16;
        CHECK(ConvertUTFInf8toUTFInf16(&s8, expect8 + n8e, &t16, cross16 + 128,
                                       strictConversion) == conversionOK);
        CHECK((t16 - cross16) == n16e);
        CHECK(memcmp(cross16, expect16, (size_t)n16e * sizeof(UTF16)) == 0);

        const UTF16* s16 = expect16;
        UTF8 cross8[256];
        UTF8* t8 = cross8;
        CHECK(ConvertUTFInf16toUTFInf8(&s16, expect16 + n16e, &t8, cross8 + 256,
                                       strictConversion) == conversionOK);
        CHECK((t8 - cross8) == n8e);
        CHECK(memcmp(cross8, expect8, (size_t)n8e) == 0);
    }
}

static void test_examples(void) {
    check_vector("41", "41", "0041", "00000041");
    check_vector("10FFFF", "F4 8F BF BF", "DBFF DFFF", "0010FFFF");
    check_vector("110000", "F4 90 80 80", "DC04 DE80 DE00", "00110000");
    check_vector("7FFFFFFF", "FD BF BF BF BF BF", "DD0F DFFF DFFF DFFF", "7FFFFFFF");
    check_vector("80000000", "FE 82 80 80 80 80 80", "DD10 DE00 DE00 DE00", "80000000");
    check_vector("123456789", "FE 84 A3 91 96 9E 89", "DD24 DED1 DEB3 DF89",
                 "F0000012 E3456789");
    check_vector("8000000000000000",
                 "FF 80 88 80 80 80 80 80 80 80 80 80 80",
                 "DDF1 DE00 DE00 DE00 DE00 DE00 DE00 DE00",
                 "FF000080 E0000000 E0000000");
    check_vector("123456789ABCDEF0123456789ABCDEF0",
                 "FF AE 80 92 8D 85 99 B8 A6 AB B3 9E BC 81 88 B4 95 A7 A2 9A AF 8D BB B0",
                 "DDFF DE09 DE91 DF45 DECF DE26 DF5E DEDE DFE0 DE48 DFA2 DF67 DF13 DEAF DE6F DEF0",
                 "FFAC1234 E56789AB ECDEF012 E3456789 EABCDEF0");
}

static void test_roundtrips(void) {
    static const char* const values[] = {
        "0", "7F", "80", "7FF", "800", "D7FF", "E000", "FFFF", "10000",
        "10FFFF", "110000", "1FFFFF", "200000", "3FFFFFF", "4000000",
        "7FFFFFFF", "80000000", "FFFFFFFF", "100000000", "FFFFFFFFF",
        "1000000000", "123456789ABCDEF", "7FFFFFFFFFFFFFFF",
        "8000000000000000", "7FFFFFFFFFFFFFFFFF", "800000000000000000",
        "FFFFFFFFFFFFFFFFFF", "123456789ABCDEF0123456789ABCDEF0",
        "FFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFF",
        "1000000000000000000000000000000000000000000000000000000000000000",
        "7FFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFF",
        "8000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000"
    };
    for (size_t i = 0; i < sizeof values / sizeof values[0]; ++i) {
        UTFX value;
        UTF8 u8[256];
        UTF16 u16[128];
        UTFX u32[64];
        int n8, n16, n32;
        UTFX back;
        CHECK(UTFXFromHex(&value, values[i]));
        n8 = encode8(&value, u8, 256);
        n16 = encode16(&value, u16, 128);
        n32 = encode32(&value, u32, 64);
        CHECK(n8 > 0 && n16 > 0 && n32 > 0);
        CHECK(decode8(u8, n8, &back) == n8);
        CHECK(UTFXCompare(&back, &value) == 0);
        CHECK(decode16(u16, n16, &back) == n16);
        CHECK(UTFXCompare(&back, &value) == 0);
        CHECK(decode32(u32, n32, &back) == n32);
        CHECK(UTFXCompare(&back, &value) == 0);
    }
}

static void test_errors(void) {
    UTFX value;
    UTF8 out8[64];
    UTFX out32[16];
    int consumed = 0;

    /* Overlong UTF-8. */
    {
        const UTF8 overlong[] = { 0xC0, 0x80 };
        CHECK(!isLegalUTFInf8Sequence(overlong, overlong + 2));
        CHECK(decode8(overlong, 2, &value) < 0);
        const UTF8 overlong2[] = { 0xE0, 0x80, 0x80 };
        CHECK(decode8(overlong2, 3, &value) < 0);
    }

    /* Truncated and malformed. */
    {
        const UTF8 truncated[] = { 0xE2, 0x82 };
        CHECK(decode8(truncated, 2, &value) < 0);
        const UTF8 badTrail[] = { 0xE2, 0x82, 0x41 };
        CHECK(decode8(badTrail, 3, &value) < 0);
        const UTF8 loneTrail[] = { 0x80 };
        CHECK(decode8(loneTrail, 1, &value) < 0);
    }

    /* Surrogates are not scalar values. */
    {
        const UTF8 surrogate[] = { 0xED, 0xA0, 0x80 };
        const UTFX* source;
        const UTF8* s8;
        UTFX* t32;
        UTF8* target = out8;
        CHECK(UTFXFromHex(&value, "D800"));
        source = &value;
        CHECK(ConvertUTFInf32toUTFInf8(&source, &value + 1, &target, out8 + 64,
                                       strictConversion) == sourceIllegal);
        s8 = surrogate;
        t32 = out32;
        CHECK(ConvertUTFInf8toUTFInf32(&s8, surrogate + 3, &t32, out32 + 16,
                                       strictConversion) == sourceIllegal);
        /* Lenient replaces. */
        target = out8;
        source = &value;
        CHECK(ConvertUTFInf32toUTFInf8(&source, &value + 1, &target, out8 + 64,
                                       lenientConversion) == conversionOK);
        CHECK((target - out8) == 3);
    }

    /* Non-minimal length storage: B4 followed by a zero digit. */
    {
        const UTF8 nonMinimal[] = { 0xFF, 0xB4, 0xA0, 0xA0, 0x80, 0x80, 0x80,
                                    0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80 };
        CHECK(decode8(nonMinimal, sizeof nonMinimal, &value) < 0);
    }

    /* Declared NUD does not match the stored digits. */
    {
        const UTF8 mismatch[] = { 0xFF, 0xA0, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80,
                                  0x80, 0x80, 0x80, 0x80, 0x80, 0x80 };
        CHECK(decode8(mismatch, sizeof mismatch, &value) < 0);
    }

    /* UTF-16: lone surrogate, truncated code, stray trailing unit. */
    {
        const UTF16 lone[] = { 0xD800, 0x0041 };
        const UTF16 truncated[] = { 0xDC04, 0xDE80 };
        const UTF16 stray[] = { 0xDE00 };
        const UTF16* s16 = lone;
        UTFX* t32 = out32;
        CHECK(ConvertUTFInf16toUTFInf32(&s16, lone + 2, &t32, out32 + 16,
                                        strictConversion) == sourceIllegal);
        s16 = truncated;
        t32 = out32;
        CHECK(ConvertUTFInf16toUTFInf32(&s16, truncated + 2, &t32, out32 + 16,
                                        strictConversion) == sourceExhausted);
        s16 = stray;
        t32 = out32;
        CHECK(ConvertUTFInf16toUTFInf32(&s16, stray + 1, &t32, out32 + 16,
                                        strictConversion) == sourceIllegal);
    }

    /* UTF-32 unit codec: trailing unit without leader. */
    {
        UTFX units[2];
        CHECK(UTFXFromHex(&units[0], "E0000000"));
        CHECK(ConvertUTFInf32UnitsToCodePoint(units, units + 1, &value, &consumed)
              == sourceIllegal);
        CHECK(UTFXFromHex(&units[0], "F0000000"));
        CHECK(UTFXFromHex(&units[1], "E0000000"));
        CHECK(ConvertUTFInf32UnitsToCodePoint(units, units + 2, &value, &consumed)
              == sourceIllegal);
    }

    /* Target exhausted: no advance for the unconverted code. */
    {
        static const UTF8 seven[] = { 0xFE, 0x82, 0x80, 0x80, 0x80, 0x80, 0x80 };
        const UTF8* s8 = seven;
        UTF16 small[1];
        UTF16* t16 = small;
        CHECK(ConvertUTFInf8toUTFInf16(&s8, seven + 7, &t16, small + 1,
                                       strictConversion) == targetExhausted);
        CHECK(s8 == seven);
    }
}

int main(void) {
    test_examples();
    test_roundtrips();
    test_errors();
    if (g_failures == 0) {
        printf("utfinf_harness: %d checks passed\n", g_checks);
        return 0;
    }
    printf("utfinf_harness: %d of %d checks FAILED\n", g_failures, g_checks);
    return 1;
}
