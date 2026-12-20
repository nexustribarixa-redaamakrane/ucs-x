# UCS-X: Extended Unicode

A modern revival and implementation of **UCS-X (Extended Unicode)** built on
the **Unicodoid SDK**.

> **Unicodoid is the SDK. UCS-X is the implementation. Unicode is the
> foundation. Extended Unicode is the objective.**

UCS-X extends the Universal Character Set beyond Unicode's U+10FFFF maximum
while remaining byte-for-byte compatible with Unicode inside its range.

| Model | Space | Maximum |
| --- | --- | --- |
| UCS-M | Base Unicode | U+10FFFF |
| UCS-G | Giga-scale | U+7FFFFFFF |
| UCS-E | Exa-scale | U+7FFFFFFFFFFFFFFF |
| UCS-∞ | Unbounded | none (arbitrary precision) |

Nine transformation formats are implemented: `UTF-G/E/∞-8`, `UTF-G/E/∞-16`,
`UTF-G/E/∞-32`, plus the UCS-M base forms served by the SDK.

## Status

- C11 library, CLI, and automated test suite (13 suites, 9,553 checks).
- All nine formats implemented with strict canonicality (shortest form,
  reserved-bit, length-storage and surrogate validation).
- 15 extended encoding systems registered with Unicodoid.
- UCS-X mirrors of the SDK's Unicode report modules (bidi, normalization,
  segmentation, identifiers, properties, collation, regex, security, set
  notation, source code, encoding/conformance models); see
  `docs/UNICODE-MIRROR.md`.
- Independent verification against the original authors' Perl converter.

## Layout

```
include/ucsx/       public headers (types, uint, space, codec, convert, systems)
src/                C implementation
tests/              automated suites + generated oracle vectors
tools/              ucsxconv CLI, vector generator, original Perl oracle
docs/               specification, assessment, integration, differences, testing
sdk/unicodoid/      the Unicodoid SDK (unmodified)
```

## Build and test

Requires CMake ≥ 3.20 and a C11 compiler. Clone the Unicodoid SDK into
`sdk/unicodoid` first:

```
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j4
ctest --test-dir build --output-on-failure
```

Any CMake generator works (Ninja, Make, MinGW Makefiles, Visual Studio). On
Windows with MinGW, add `-G "MinGW Makefiles"`.

## Quick start (UCS-X API)

```c
#include "ucsx/ucsx.h"

ucsx_codec_options_t opts = ucsx_codec_options_make(UCSX_SPACE_G, UCSX_FORM_8);
uint8_t buffer[16];
size_t written = 0;

/* U+110000: the first code point beyond conventional Unicode. */
ucsx_encode_u64(&opts, 0x110000, buffer, sizeof buffer, &written);
/* buffer = F4 90 80 80, written = 4 */

uint64_t value = 0;
size_t read = 0;
ucsx_decode_u64(&opts, buffer, written, &value, &read); /* value = U+110000 */
```

## Quick start (Unicodoid SDK)

```c
#include "ucsx/ucsx.h"

ucsx_systems_register();
const unicodoid_system_t* sys =
    ucsx_system_get(UCSX_SPACE_E, UCSX_FORM_16, UCSX_ENDIAN_LITTLE);

unicodoid_codec_t codec;
unicodoid_codec_init(&codec, sys);

uint8_t buffer[16];
size_t written = 0;
unicodoid_codec_encode_char(&codec, 0x123456789ull, buffer, sizeof buffer, &written);

unicodoid_char64_t ch = 0;
size_t read = 0;
unicodoid_codec_decode_char(&codec, buffer, written, &ch, &read);
unicodoid_codec_free(&codec);
```

## Command-line converter

```
ucsxconv -g U+110000
ucsxconv -e U+123456789
ucsxconv -i -8 FF A0 A0 80 80 80 80 80 80 80 80 80 80 80   # decode UTF-∞-8
```

## Documentation

- [docs/SPECIFICATION.md](docs/SPECIFICATION.md) - modernized normative
  specification (Unicode 18.0.0 aligned).
- [docs/STABILITY-POLICY.md](docs/STABILITY-POLICY.md) - the UCS-X Stability
  Policy (the UCS-X analog of Unicode's stability policy).
- [docs/FONT-INTEROPERABILITY.md](docs/FONT-INTEROPERABILITY.md) - the font
  interoperability profile (UCXS table, extended cmap, sidecar mapping).
- [docs/PORTABILITY.md](docs/PORTABILITY.md) - kernel/OS independence, the
  pluggable allocator, and the freestanding recipe.
- [docs/ASSESSMENT.md](docs/ASSESSMENT.md) - technical assessment of the
  original proposal.
- [docs/INTEGRATION.md](docs/INTEGRATION.md) - Unicodoid integration
  architecture.
- [docs/DIFFERENCES.md](docs/DIFFERENCES.md) - original vs. revival.
- [docs/TESTING.md](docs/TESTING.md) - test methodology and coverage.

## Relationship to Unicode and Unicodoid

UCS-X is an **extension of Unicode**, not a replacement and not an unrelated
encoding system. Existing Unicode characters keep their identities; UCS-M
content encodes identically to UTF-8/16/32. UCS-X is a draft revival, not an
official Unicode or ISO 10646 specification, and would require the appropriate
standards processes for any formal standardization.

The Unicodoid SDK is the foundation for the character-processing
infrastructure (systems, codecs, strings, registry, Unicode 18.0.0
algorithms). It is not vendored in this repository: clone
https://github.com/nexustribarixa-redaamakrane/unicodoid into
`sdk/unicodoid` before configuring the build. The SDK is MIT-licensed
(see its own `LICENSE`).
