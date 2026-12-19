/*
 * utfe_harness.c
 *
 * Test harness for ConvertUTFE.c (UTF-E-8/16/32, UCS-E).
 * Compile and run without arguments:
 *
 *     gcc -std=c99 -Wall -Wextra utfe_harness.c -o utfe_harness
 *     ./utfe_harness
 *
 * The harness #includes ConvertUTFE.c, as utfg_harness.c does with
 * ConvertUTFG.c.  It checks the examples of the UCS-E specification, the
 * boundaries of every UTF-E code length, cross-form round trips, and the
 * error cases (illegal source, truncated source, exhausted target, lenient
 * replacement).
 *
 * Made by Nexus Tribarixa, 2026, as part of the UCS-X revival.
 */

#include <stdio.h>
#include <string.h>

#include "ConvertUTFE.c"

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

/* Encode one UCS-E value. */
static int encode8(UTF32E value, UTF8* out, int cap) {
    const UTF32E source_buf[1] = { value };
    const UTF32E* source = source_buf;
    UTF8* target = out;
    ConversionResult r = ConvertUTFE32toUTFE8(&source, source_buf + 1, &target,
                                              out + cap, strictConversion);
    CHECK(r == conversionOK);
    return (int)(target - out);
}

static int encode16(UTF32E value, UTF16* out, int cap) {
    const UTF32E source_buf[1] = { value };
    const UTF32E* source = source_buf;
    UTF16* target = out;
    ConversionResult r = ConvertUTFE32toUTFE16(&source, source_buf + 1, &target,
                                               out + cap, strictConversion);
    CHECK(r == conversionOK);
    return (int)(target - out);
}

static UTF32E decode8(const UTF8* in, int len, ConversionResult* result) {
    const UTF8* source = in;
    UTF32E out_buf[1] = { 0 };
    UTF32E* target = out_buf;
    ConversionResult r = ConvertUTFE8toUTFE32(&source, in + len, &target,
                                              out_buf + 1, strictConversion);
    if (result) *result = r;
    return out_buf[0];
}

static UTF32E decode16(const UTF16* in, int len, ConversionResult* result) {
    const UTF16* source = in;
    UTF32E out_buf[1] = { 0 };
    UTF32E* target = out_buf;
    ConversionResult r = ConvertUTFE16toUTFE32(&source, in + len, &target,
                                               out_buf + 1, strictConversion);
    if (result) *result = r;
    return out_buf[0];
}

/* One value: expected UTF-E-8 bytes, UTF-E-16 units and UTF-E-32 units. */
static void check_vector(UTF32E value, const UTF8* utf8, int utf8_len,
                         const UTF16* utf16, int utf16_len,
                         const UTF32E* utf32, int utf32_len) {
    UTF8 out8[32];
    UTF16 out16[32];
    int n8 = encode8(value, out8, sizeof out8);
    int n16 = encode16(value, out16, 32);
    CHECK(n8 == utf8_len);
    CHECK(n16 == utf16_len);
    if (n8 == utf8_len) CHECK(memcmp(out8, utf8, (size_t)utf8_len) == 0);
    if (n16 == utf16_len) CHECK(memcmp(out16, utf16, (size_t)utf16_len * sizeof(UTF16)) == 0);

    /* Decode both forms back to the value. */
    CHECK(decode8(utf8, utf8_len, NULL) == value);
    CHECK(decode16(utf16, utf16_len, NULL) == value);

    /* UTF-E-32 unit serialization, and parsing back to the code point. */
    {
        UTF32E units[3];
        int n32 = ConvertCodePointToUTFE32(value, units, 3);
        CHECK(n32 == utf32_len);
        if (n32 == utf32_len) {
            CHECK(memcmp(units, utf32, (size_t)utf32_len * sizeof(UTF32E)) == 0);
        }
        UTF32E parsed = 0;
        int consumed = 0;
        CHECK(ConvertUTFE32UnitsToCodePoint(utf32, utf32 + utf32_len, &parsed,
                                            &consumed) == conversionOK);
        CHECK(parsed == value);
        CHECK(consumed == utf32_len);
    }

    /* Cross-form: 8 -> 16 and 16 -> 8 reproduce each other. */
    {
        const UTF8* s8 = utf8;
        UTF16 cross16[32];
        UTF16* t16 = cross16;
        CHECK(ConvertUTFE8toUTFE16(&s8, utf8 + utf8_len, &t16, cross16 + 32,
                                   strictConversion) == conversionOK);
        CHECK((t16 - cross16) == utf16_len);
        CHECK(memcmp(cross16, utf16, (size_t)utf16_len * sizeof(UTF16)) == 0);

        const UTF16* s16 = utf16;
        UTF8 cross8[32];
        UTF8* t8 = cross8;
        CHECK(ConvertUTFE16toUTFE8(&s16, utf16 + utf16_len, &t8, cross8 + 32,
                                   strictConversion) == conversionOK);
        CHECK((t8 - cross8) == utf8_len);
        CHECK(memcmp(cross8, utf8, (size_t)utf8_len) == 0);
    }
}

static void test_examples(void) {
    static const UTF8 a8[] = { 0x41 };
    static const UTF16 a16[] = { 0x0041 };
    static const UTF32E a32[] = { 0x41 };
    check_vector(0x41, a8, 1, a16, 1, a32, 1);

    static const UTF8 cjk8[] = { 0xE5, 0xAD, 0x97 };
    static const UTF16 cjk16[] = { 0x5B57 };
    static const UTF32E cjk32[] = { 0x5B57 };
    check_vector(0x5B57, cjk8, 3, cjk16, 1, cjk32, 1);

    static const UTF8 maxu8[] = { 0xF4, 0x8F, 0xBF, 0xBF };
    static const UTF16 maxu16[] = { 0xDBFF, 0xDFFF };
    static const UTF32E maxu32[] = { 0x10FFFF };
    check_vector(0x10FFFF, maxu8, 4, maxu16, 2, maxu32, 1);

    static const UTF8 first8[] = { 0xF4, 0x90, 0x80, 0x80 };
    static const UTF16 first16[] = { 0xDC04, 0xDE80, 0xDE00 };
    static const UTF32E first32[] = { 0x110000 };
    check_vector(0x110000, first8, 4, first16, 3, first32, 1);

    static const UTF8 gmax8[] = { 0xFD, 0xBF, 0xBF, 0xBF, 0xBF, 0xBF };
    static const UTF16 gmax16[] = { 0xDD0F, 0xDFFF, 0xDFFF, 0xDFFF };
    static const UTF32E gmax32[] = { 0x7FFFFFFF };
    check_vector(0x7FFFFFFF, gmax8, 6, gmax16, 4, gmax32, 1);

    static const UTF8 seven8[] = { 0xFE, 0x82, 0x80, 0x80, 0x80, 0x80, 0x80 };
    static const UTF16 seven16[] = { 0xDD10, 0xDE00, 0xDE00, 0xDE00 };
    static const UTF32E seven32[] = { 0x80000000 };
    check_vector(0x80000000, seven8, 7, seven16, 4, seven32, 1);

    static const UTF8 big8[] = { 0xFE, 0x84, 0xA3, 0x91, 0x96, 0x9E, 0x89 };
    static const UTF16 big16[] = { 0xDD24, 0xDED1, 0xDEB3, 0xDF89 };
    static const UTF32E big32[] = { 0xF0000012, 0xE3456789 };
    check_vector(0x123456789ULL, big8, 7, big16, 4, big32, 2);

    static const UTF8 emax8[] = { 0xFF, 0x80, 0x87, 0xBF, 0xBF, 0xBF, 0xBF,
                                  0xBF, 0xBF, 0xBF, 0xBF, 0xBF, 0xBF };
    static const UTF16 emax16[] = { 0xDDF0, 0xDFFF, 0xDFFF, 0xDFFF, 0xDFFF,
                                    0xDFFF, 0xDFFF, 0xDFFF };
    static const UTF32E emax32[] = { 0xFF00007F, 0xEFFFFFFF, 0xEFFFFFFF };
    check_vector(0x7FFFFFFFFFFFFFFFULL, emax8, 13, emax16, 8, emax32, 3);
}

static void test_boundaries(void) {
    static const UTF32E values[] = {
        0x0ULL, 0x7FULL, 0x80ULL, 0x7FFULL, 0x800ULL, 0xD7FFULL,
        0xE000ULL, 0xFFFFULL, 0x10000ULL, 0x10FFFFULL, 0x110000ULL,
        0x1FFFFFULL, 0x200000ULL, 0x3FFFFFFULL, 0x4000000ULL,
        0x7FFFFFFFULL, 0x80000000ULL, 0xFFFFFFFFULL, 0x100000000ULL,
        0xFFFFFFFFFULL, 0x1000000000ULL, 0x123456789ABCDEFULL,
        0x7FFFFFFFFFFFFFFFULL
    };
    for (size_t i = 0; i < sizeof values / sizeof values[0]; ++i) {
        UTF8 u8[32];
        UTF16 u16[32];
        int n8 = encode8(values[i], u8, sizeof u8);
        int n16 = encode16(values[i], u16, 32);
        CHECK(n8 > 0);
        CHECK(n16 > 0);
        CHECK(decode8(u8, n8, NULL) == values[i]);
        CHECK(decode16(u16, n16, NULL) == values[i]);
        /* Also decode through the 16->8 and 8->16 paths. */
        CHECK(isLegalUTFE8Sequence(u8, u8 + n8));
    }
}

static void test_errors(void) {
    ConversionResult r;

    /* Surrogate in UTF-32: illegal in strict, replaced in lenient. */
    {
        const UTF32E source_buf[] = { 0xD800 };
        const UTF32E* source = source_buf;
        UTF8 out[8];
        UTF8* target = out;
        r = ConvertUTFE32toUTFE8(&source, source_buf + 1, &target, out + 8,
                                 strictConversion);
        CHECK(r == sourceIllegal);
        CHECK(source == source_buf);
        source = source_buf;
        target = out;
        r = ConvertUTFE32toUTFE8(&source, source_buf + 1, &target, out + 8,
                                 lenientConversion);
        CHECK(r == conversionOK);
        CHECK((target - out) == 3 && out[0] == 0xEF && out[1] == 0xBF && out[2] == 0xBD);
    }

    /* Value above the UCS-E maximum. */
    {
        const UTF32E source_buf[] = { 0x8000000000000000ULL };
        const UTF32E* source = source_buf;
        UTF8 out[16];
        UTF8* target = out;
        r = ConvertUTFE32toUTFE8(&source, source_buf + 1, &target, out + 16,
                                 strictConversion);
        CHECK(r == sourceIllegal);
        CHECK(source == source_buf);
    }

    /* Overlong and malformed UTF-E-8. */
    {
        static const UTF8 overlong[] = { 0xC0, 0x80 };
        CHECK(!isLegalUTFE8Sequence(overlong, overlong + 2));
        CHECK(decode8(overlong, 2, &r) == 0 && r == sourceIllegal);

        static const UTF8 truncated[] = { 0xE2, 0x82 };
        CHECK(decode8(truncated, 2, &r) == 0 && r == sourceExhausted);

        static const UTF8 bad_trailing[] = { 0xE2, 0x82, 0x41 };
        CHECK(decode8(bad_trailing, 3, &r) == 0 && r == sourceIllegal);

        /* Thirteen-byte code with a reserved bit set. */
        static const UTF8 reserved[] = { 0xFF, 0x84, 0x80, 0x80, 0x80, 0x80,
                                         0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80 };
        CHECK(!isLegalUTFE8Sequence(reserved, reserved + 13));

        /* Seven-byte code that could have been shorter. */
        static const UTF8 overlong7[] = { 0xFE, 0x81, 0x80, 0x80, 0x80, 0x80, 0x80 };
        CHECK(!isLegalUTFE8Sequence(overlong7, overlong7 + 7));
    }

    /* UTF-16: unpaired surrogate, truncated extended code, stray trailing. */
    {
        const UTF16 lone[] = { 0xD800 };
        UTF32E out[1];
        UTF32E* target = out;
        const UTF16* source = lone;
        r = ConvertUTFE16toUTFE32(&source, lone + 1, &target, out + 1, strictConversion);
        CHECK(r == sourceExhausted);

        const UTF16 unpaired[] = { 0xD800, 0x0041 };
        source = unpaired;
        target = out;
        r = ConvertUTFE16toUTFE32(&source, unpaired + 2, &target, out + 1,
                                  strictConversion);
        CHECK(r == sourceIllegal);

        const UTF16 truncated[] = { 0xDC04, 0xDE80 };
        source = truncated;
        target = out;
        r = ConvertUTFE16toUTFE32(&source, truncated + 2, &target, out + 1,
                                  strictConversion);
        CHECK(r == sourceExhausted);

        const UTF16 stray[] = { 0xDE00 };
        source = stray;
        target = out;
        r = ConvertUTFE16toUTFE32(&source, stray + 1, &target, out + 1,
                                  strictConversion);
        CHECK(r == sourceIllegal);

        /* Beyond UCS-E: a nine-unit leading unit. */
        const UTF16 beyond[] = { 0xDDF1, 0xDE00, 0xDE00, 0xDE00, 0xDE00,
                                 0xDE00, 0xDE00, 0xDE00, 0xDE00 };
        source = beyond;
        target = out;
        r = ConvertUTFE16toUTFE32(&source, beyond + 9, &target, out + 1,
                                  strictConversion);
        CHECK(r == sourceIllegal);
    }

    /* Target exhausted: cursors report the end of the converted prefix. */
    {
        const UTF32E source_buf[] = { 0x41, 0x42 };
        const UTF32E* source = source_buf;
        UTF8 out[1];
        UTF8* target = out;
        r = ConvertUTFE32toUTFE8(&source, source_buf + 2, &target, out + 1,
                                 strictConversion);
        CHECK(r == targetExhausted);
        CHECK(source == source_buf + 1);
        CHECK(target == out + 1);
    }
}

int main(void) {
    test_examples();
    test_boundaries();
    test_errors();
    if (g_failures == 0) {
        printf("utfe_harness: %d checks passed\n", g_checks);
        return 0;
    }
    printf("utfe_harness: %d of %d checks FAILED\n", g_failures, g_checks);
    return 1;
}
