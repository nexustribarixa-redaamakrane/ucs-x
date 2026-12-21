# Testing Methodology

## 1. Principles

1. **Independent oracle.** Expected encodings are never produced by the C
   implementation under test. `tools/gen_vectors.py` drives the original
   authors' Perl converter (`tools/oracle/convert.pl`, captured from
   https://ucsx.org/convert-script) and emits `tests/generated/ucsx_vectors.inc`.
2. **Boundaries first.** Every transition of every form is a vector: length
   changes at 7/11/16/21/26/31/36/71 bits (8-bit), 16-bit unit boundaries and
   90/91-bit (16-bit), and the 1-/2-/3-/4-unit transitions (32-bit).
3. **Every space.** Each vector is checked in its own space and in every
   larger space; smaller spaces must accept it only when it fits.
4. **Invalid input is a first-class case.** Overlong forms, truncations, bad
   trailing units, surrogates, out-of-space values, non-zero reserved bits,
   non-minimal length storage and NUD mismatches are all tested.
5. **Round-trips everywhere.** encode → decode → compare for every form and
   space, including values beyond 64 bits.
6. **The SDK is the compatibility oracle.** For every UCS-M value sampled,
   the extended systems' output is compared byte-for-byte with the SDK's
   UTF-8/16/32 systems.
7. **Errors consume nothing.** Every failure is checked for zero units read.

## 2. Suites

| CTest name | Source | Checks | Focus |
| --- | --- | --- | --- |
| `test_ucsx_uint` | tests/test_ucsx_uint.c | 159 | 64-bit boundaries, 1000-digit values, bit extraction, shifts, compare, overflow, allocator hook |
| `test_ucsx_space` | tests/test_ucsx_space.c | 101 | space maxima, surrogate rejection, big values, maxNUD, assignment classes, noncharacters |
| `test_ucsx_stability` | tests/test_ucsx_stability.c | 260 | UCS-X Stability Policy: classes, property levels, transitions, maxNUD, assignment registry |
| `test_ucsx_utf8` | tests/test_ucsx_utf8.c | 342 | UTF-8 family: proposal examples, 13-byte and length forms, overlongs, truncations, reserved cases |
| `test_ucsx_utf16` | tests/test_ucsx_utf16.c | 235 | UTF-16 family: pairs, 3-11 unit codes, DDFF length storage, invalid leads/trailers |
| `test_ucsx_utf32` | tests/test_ucsx_utf32.c | 180 | UTF-32 family: 1-3 unit codes, length storage, padding, invalid prefixes |
| `test_ucsx_codec` | tests/test_ucsx_codec.c | 239 | options, size probes, buffer edges, u64 overflow, streams, validate offsets |
| `test_ucsx_vectors` | tests/test_ucsx_vectors.c | 4779 | 73 oracle vectors × 3 forms × space nesting + u64 API |
| `test_ucsx_convert` | tests/test_ucsx_convert.c | 68 | U+ notation, form/space conversion, size probes, LE/BE serialization |
| `test_ucsx_font` | tests/test_ucsx_font.c | 87 | UCXS metadata table, cmap 12/13, sfnt lookup, arbitrary-precision extended mapping and sidecar |
| `test_ucsx_properties` | tests/test_ucsx_properties.c | 196 | UAX #44/#24 property view, UCS-X defaults, UTR #23 property model |
| `test_ucsx_algorithms` | tests/test_ucsx_algorithms.c | 401 | UTR #17/#25/#33/#59, UAX #9/#14/#15/#29/#31/#34/#42/#50, UTS #10/#18/#35/#39/#55/#58/#61 |
| `test_ucsx_sdk` | tests/test_ucsx_sdk.c | 2584 | registry, codec/string APIs, profiles, transcoding, UCS-M byte identity, ICU-X binding |

Total: **9,631 checks across 13 suites**.

## 3. Vector coverage

- **UCS-M**: 0, 41, 7F, 80, 7FF, 800, D7FF, E000, FFFF, 10000, 10FFFF.
- **UCS-G adds**: 110000, 1FFFFF, 200000, 3FFFFFF, 4000000, 7FFFFFFF.
- **UCS-E adds**: 80000000, FFFFFFFF, 100000000, FFFFFFFFF, 1000000000,
  123456789, 7FFFFFFFFFFFFFFF.
- **UCS-∞ adds**: 8000000000000000, 7FFFFFFFFFFFFFFFFF, 800000000000000000,
  32-digit and 64-digit values, a 128-digit maximum for maxNUD 128, and
  128-bit-boundary neighbours.

Surrogates are never vectors (they are not USVs); they are tested as invalid
inputs in all spaces.

## 4. Independent generation and differential checking

```
python tools/gen_vectors.py          # requires perl; rewrites tests/generated/ucsx_vectors.inc
python tools/differential_check.py  # requires perl + build/main/ucsxconv.exe
```

The generated file is checked in, so the test suite itself has no Perl
dependency.  The differential checker draws random values in every space
(including 128-digit UCS-∞ values), encodes them with the C implementation and
with the Perl oracle, and compares all three forms.  Two recorded runs:

- 480 codes (40 values per space, seed 20261217): all matched.
- 720 codes (60 values per space, seed 777): all matched.

## 5. Memory and undefined-behaviour checking

All nine suites were also built with Clang `-fsanitize=address,undefined`
(`-fno-sanitize-recover=all`) on Windows and passed with no reports. This is a
verification run, not part of the default build (ASan availability depends on
the toolchain).

## 6. Required test categories (specification §12) and where they live

| Requirement | Suites |
| --- | --- |
| Every code-space boundary | vectors, utf8, utf16, utf32 |
| UCS-M compatibility | sdk (byte identity), vectors |
| UCS-G / UCS-E maxima | vectors, utf8, utf16, utf32, codec |
| Arbitrary-precision UCS-∞ values | uint, vectors, codec |
| Valid transformation sequences | vectors, utf8, utf16, utf32 |
| Invalid transformation sequences | utf8, utf16, utf32, codec |
| Overlong sequences | utf8, utf16, utf32, codec |
| Integer overflow | uint, codec (u64 overflow), adapters |
| Round-trip encode/decode | every suite |
| Base Unicode compatibility | sdk |
| Extended interoperability | codec, convert, sdk |
| Memory allocation edge cases | uint (buffer too small), codec (size probes) |
| Error handling | all suites; zero-consumption checks |

## 7. Running

```
cmake -S . -B build/main -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release
cmake --build build/main -j4
ctest --test-dir build/main --output-on-failure
```

Each test is a standalone executable that exits non-zero on failure.

## 8. Known limits of the suite

- Sanitizer runs are verification steps, not part of the default build.
- The SDK's own UCD-dependent suites are not built here because the Unicode
  data files are not checked into the SDK clone; UCS-X tests need no external
  data.
- The oracle covers values up to maxNUD 128; larger values are covered by
  round-trip and structural tests rather than by an independent vector.
