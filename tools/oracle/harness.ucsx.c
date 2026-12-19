/*
 * harness.ucsx.c
 *
 * Test harness for ConvertUTFX.h/.c, the generic converter over the four
 * UCS-X character spaces (UCS-M, UCS-G, UCS-E, UCS-∞).
 *
 *     gcc -std=c99 -Wall -Wextra harness.ucsx.c -o harness.ucsx
 *     ./harness.ucsx
 *
 * The harness #includes both ConvertUTFInf.c (the unbounded engine) and
 * ConvertUTFX.c (the space-validating generic layer).
 *
 * Made by Nexus Tribarixa, 2026, as part of the UCS-X revival.
 */

#include <stdio.h>
#include <string.h>

#include "ConvertUTFInf.c"
#include "ConvertUTFX.c"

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

static void check_scalar(UTFXSpace space, const char* hex, int expected) {
    UTFX v;
    CHECK(UTFXFromHex(&v, hex));
    CHECK(UTFXSpaceIsScalar(&v, space) == expected);
}

static void check_roundtrip(UTFXSpace space, const char* hex) {
    UTFX v;
    CHECK(UTFXFromHex(&v, hex));
    CHECK(UTFXSpaceIsScalar(&v, space));

    UTF8 u8[256];
    UTF16 u16[128];
    UTFX back;

    const UTFX* s32 = &v;
    UTF8* t8 = u8;
    CHECK(ConvertUTFX32toUTFX8(&s32, &v + 1, &t8, u8 + 256, strictConversion,
                               space) == conversionOK);
    size_t n8 = (size_t)(t8 - u8);

    const UTF8* p8 = u8;
    UTFX* b32 = &back;
    CHECK(ConvertUTFX8toUTFX32(&p8, u8 + n8, &b32, &back + 1, strictConversion,
                               space) == conversionOK);
    CHECK(UTFXCompare(&back, &v) == 0);
    CHECK(p8 == u8 + n8);

    s32 = &v;
    UTF16* t16 = u16;
    CHECK(ConvertUTFX32toUTFX16(&s32, &v + 1, &t16, u16 + 128, strictConversion,
                                space) == conversionOK);
    size_t n16 = (size_t)(t16 - u16);

    const UTF16* p16 = u16;
    b32 = &back;
    CHECK(ConvertUTFX16toUTFX32(&p16, u16 + n16, &b32, &back + 1, strictConversion,
                                space) == conversionOK);
    CHECK(UTFXCompare(&back, &v) == 0);

    /* 8 -> 16 agrees with the 16-bit encoding. */
    const UTF8* q8 = u8;
    UTF16 cross[128];
    UTF16* tc = cross;
    CHECK(ConvertUTFX8toUTFX16(&q8, u8 + n8, &tc, cross + 128, strictConversion,
                               space) == conversionOK);
    CHECK((size_t)(tc - cross) == n16);
    CHECK(memcmp(cross, u16, n16 * sizeof(UTF16)) == 0);

    /* 16 -> 8 agrees with the 8-bit encoding. */
    const UTF16* q16 = u16;
    UTF8 cross8[256];
    UTF8* t8b = cross8;
    CHECK(ConvertUTFX16toUTFX8(&q16, u16 + n16, &t8b, cross8 + 256, strictConversion,
                               space) == conversionOK);
    CHECK((size_t)(t8b - cross8) == n8);
    CHECK(memcmp(cross8, u8, n8) == 0);
}

static void test_spaces(void) {
    CHECK(strcmp(UTFXSpaceName(UTFXSpaceM), "UCS-M") == 0);
    CHECK(strcmp(UTFXSpaceName(UTFXSpaceG), "UCS-G") == 0);
    CHECK(strcmp(UTFXSpaceName(UTFXSpaceE), "UCS-E") == 0);
    CHECK(strcmp(UTFXSpaceName(UTFXSpaceInf), "UCS-Infinity") == 0);
    CHECK(UTFXSpaceDigitLimit(UTFXSpaceM) == 6);
    CHECK(UTFXSpaceDigitLimit(UTFXSpaceG) == 8);
    CHECK(UTFXSpaceDigitLimit(UTFXSpaceE) == 16);
    CHECK(UTFXSpaceDigitLimit(UTFXSpaceInf) == 0);

    check_scalar(UTFXSpaceM, "10FFFF", 1);
    check_scalar(UTFXSpaceM, "110000", 0);
    check_scalar(UTFXSpaceG, "7FFFFFFF", 1);
    check_scalar(UTFXSpaceG, "80000000", 0);
    check_scalar(UTFXSpaceE, "7FFFFFFFFFFFFFFF", 1);
    check_scalar(UTFXSpaceE, "8000000000000000", 0);
    check_scalar(UTFXSpaceInf, "8000000000000000", 1);
    check_scalar(UTFXSpaceInf,
                 "123456789ABCDEF0123456789ABCDEF0123456789ABCDEF0123456789ABCDEF0", 1);

    /* Surrogates are never scalar values, in any space. */
    for (int s = 0; s <= 3; ++s) {
        check_scalar((UTFXSpace)s, "D800", 0);
        check_scalar((UTFXSpace)s, "DFFF", 0);
        check_scalar((UTFXSpace)s, "E000", 1);
        check_scalar((UTFXSpace)s, "D7FF", 1);
    }

    /* Numeric containment ignores surrogates. */
    UTFX v;
    UTFXFromHex(&v, "D800");
    CHECK(UTFXSpaceContains(&v, UTFXSpaceM) == 1);
    CHECK(UTFXSpaceIsScalar(&v, UTFXSpaceM) == 0);
}

static void test_roundtrips(void) {
    check_roundtrip(UTFXSpaceM, "0");
    check_roundtrip(UTFXSpaceM, "41");
    check_roundtrip(UTFXSpaceM, "7FF");
    check_roundtrip(UTFXSpaceM, "800");
    check_roundtrip(UTFXSpaceM, "FFFF");
    check_roundtrip(UTFXSpaceM, "10000");
    check_roundtrip(UTFXSpaceM, "10FFFF");

    check_roundtrip(UTFXSpaceG, "110000");
    check_roundtrip(UTFXSpaceG, "3FFFFFF");
    check_roundtrip(UTFXSpaceG, "4000000");
    check_roundtrip(UTFXSpaceG, "7FFFFFFF");

    check_roundtrip(UTFXSpaceE, "80000000");
    check_roundtrip(UTFXSpaceE, "FFFFFFFFF");
    check_roundtrip(UTFXSpaceE, "1000000000");
    check_roundtrip(UTFXSpaceE, "7FFFFFFFFFFFFFFF");

    check_roundtrip(UTFXSpaceInf, "8000000000000000");
    check_roundtrip(UTFXSpaceInf, "123456789ABCDEF0123456789ABCDEF0");
    check_roundtrip(UTFXSpaceInf,
        "7FFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFF");
}

static void test_space_enforcement(void) {
    UTFX v;
    UTF8 u8[16];
    UTF16 u16[8];

    /* Encoding a UCS-G value into the UCS-M space fails, cursor unchanged. */
    CHECK(UTFXFromHex(&v, "110000"));
    const UTFX* s = &v;
    UTF8* t = u8;
    CHECK(ConvertUTFX32toUTFX8(&s, &v + 1, &t, u8 + 16, strictConversion,
                               UTFXSpaceM) == sourceIllegal);
    CHECK(s == &v);
    CHECK(t == u8);

    /* Lenient conversion replaces it with U+FFFD. */
    s = &v;
    t = u8;
    CHECK(ConvertUTFX32toUTFX8(&s, &v + 1, &t, u8 + 16, lenientConversion,
                               UTFXSpaceM) == conversionOK);
    CHECK((t - u8) == 3);
    CHECK(u8[0] == 0xEF && u8[1] == 0xBF && u8[2] == 0xBD);

    /* The same value is fine in UCS-G. */
    s = &v;
    t = u8;
    CHECK(ConvertUTFX32toUTFX8(&s, &v + 1, &t, u8 + 16, strictConversion,
                               UTFXSpaceG) == conversionOK);
    CHECK((t - u8) == 4);

    /* Decoding: F4 90 80 80 is illegal in UCS-M, U+110000 in UCS-G. */
    const UTF8 code[] = { 0xF4, 0x90, 0x80, 0x80 };
    UTFX out;
    const UTF8* p = code;
    UTFX* o = &out;
    CHECK(ConvertUTFX8toUTFX32(&p, code + 4, &o, &out + 1, strictConversion,
                               UTFXSpaceM) == sourceIllegal);
    CHECK(p == code);
    p = code;
    o = &out;
    CHECK(ConvertUTFX8toUTFX32(&p, code + 4, &o, &out + 1, strictConversion,
                               UTFXSpaceG) == conversionOK);
    CHECK(UTFXCompare(&out, &v) == 0);

    /* 16-bit space enforcement: DD10 (5 units) is beyond UCS-G. */
    CHECK(UTFXFromHex(&v, "80000000"));
    const UTF16 wide[] = { 0xDD10, 0xDE00, 0xDE00, 0xDE00 };
    const UTF16* p16 = wide;
    UTFX out16;
    UTFX* o16 = &out16;
    CHECK(ConvertUTFX16toUTFX32(&p16, wide + 4, &o16, &out16 + 1, strictConversion,
                                UTFXSpaceG) == sourceIllegal);
    CHECK(p16 == wide);
    p16 = wide;
    o16 = &out16;
    CHECK(ConvertUTFX16toUTFX32(&p16, wide + 4, &o16, &out16 + 1, strictConversion,
                                UTFXSpaceE) == conversionOK);
    CHECK(UTFXCompare(&out16, &v) == 0);

    /* 32 -> 16 also enforces the space. */
    const UTFX* s32 = &v;
    UTF16* t16 = u16;
    CHECK(ConvertUTFX32toUTFX16(&s32, &v + 1, &t16, u16 + 8, strictConversion,
                                UTFXSpaceG) == sourceIllegal);
    CHECK(s32 == &v);

    /* Target exhaustion leaves the source at the unconverted code. */
    UTFX small;
    UTFXFromHex(&small, "10FFFF");
    s32 = &small;
    t16 = u16;
    CHECK(ConvertUTFX32toUTFX16(&s32, &small + 1, &t16, u16 + 1, strictConversion,
                                UTFXSpaceM) == targetExhausted);
    CHECK(s32 == &small);
}

int main(void) {
    test_spaces();
    test_roundtrips();
    test_space_enforcement();
    if (g_failures == 0) {
        printf("harness.ucsx: %d checks passed\n", g_checks);
        return 0;
    }
    printf("harness.ucsx: %d of %d checks FAILED\n", g_failures, g_checks);
    return 1;
}
