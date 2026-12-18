# Unicodoid Integration Architecture

Phase 4 deliverable. How UCS-X is built on the Unicodoid SDK without
modifying it.

## 1. The SDK as inspected

The authoritative source is
https://github.com/nexustribarixa-redaamakrane/unicodoid (cloned into
`sdk/unicodoid`). The relevant C surface:

```
clike/include/unicodoid/
  unicodoid_types.h      status codes, 64-bit character values, models
  unicodoid_system.h     unicodoid_system_t: meta + ops + state + profile
  unicodoid_codec.h      stateful stream facade
  unicodoid_string.h     length-bounded strings with persistent codec state
  unicodoid_transcode.h  explicit transcoding between systems
  unicodoid_registry.h   process-wide system registry
  unicodoid_unicode.h    optional Unicode profile (UAX/UTS/UTR declaration)
  systems/unicodoid_utf8.h, utf16.h, utf32.h, ascii.h, ...
```

Key facts that shaped the design:

1. **Character values are 64-bit** (`unicodoid_char64_t`). The SDK makes no
   assumption that a character is a Unicode scalar.
2. **An encoding system is an operation table** (`encode_char`, `decode_char`,
   `validate`, `char_count`, `byte_count`) over a state buffer. Stateless
   systems set `state_size = 0`.
3. **The registry stores borrowed pointers** to static descriptors.
4. **Unicode support is a profile**, not a precondition. A system may declare
   `COMPAT_NONE`, `PARTIAL`, `FULL` or `PROFILE`.
5. **Transcoding prefers Unicode profiles** when both systems have one; a
   bridge callback is consulted only otherwise. This is an SDK design
   decision, and it matters for extended values (section 6 below).

## 2. Layering

```
 UCS-X applications, ucsxconv CLI
            |
            v
 ucsx library (this project)
   ucsx_uint        arbitrary-precision values (UCS-∞)
   ucsx_space       UCS-M/G/E/∞ models, assignment classes
   ucsx_utf8/16/32  the nine encoding-form grammars
   ucsx_codec       space validation, maxNUD, u64 facade
   ucsx_convert     U+ notation, form conversion, serialization
   ucsx_systems     Unicodoid system adapters (15 systems)
            |
            v  unicodoid_system_t / codec / string / registry / profile
 Unicodoid SDK (sdk/unicodoid)
   UCS-M UTF-8/16/32, ConvertUTF, Unicode 18.0.0 algorithms and data
            |
            v
 Unicode 18.0.0
```

UCS-X never redefines UCS-M. The SDK owns the base layer; UCS-X extends it.

## 3. Why the split is where it is

- **Big integers cannot cross the SDK boundary.** `unicodoid_char64_t` is 64
  bits. UCS-G (max U+7FFFFFFF) and UCS-E (max U+7FFFFFFFFFFFFFFF) fit exactly;
  UCS-∞ does not. The arbitrary-precision type therefore lives in UCS-X, and
  the SDK adapter exposes UCS-∞ for values ≤ UINT64_MAX (documented
  implementation capacity, not a character-space limit).
- **All nine forms are one grammar each.** UTF-G/E/∞-8 share the UTF-8
  grammar; the space only restricts the result. The form codecs are therefore
  implemented once in UCS-X, not nine times.
- **The SDK owns the UCS-M path.** Extended system encoders delegate values
  ≤ U+10FFFF to the SDK's UTF-8/16/32 systems. UCS-M compatibility is
  guaranteed by code reuse rather than by copied tables.

## 4. The fifteen extended systems

Registered identifiers (all under `org.ucsx`):

| Space | 8-bit | 16-bit BE | 16-bit LE | 32-bit BE | 32-bit LE |
| --- | --- | --- | --- | --- | --- |
| UCS-G | `org.ucsx.utfg8` | `org.ucsx.utfg16be` | `org.ucsx.utfg16le` | `org.ucsx.utfg32be` | `org.ucsx.utfg32le` |
| UCS-E | `org.ucsx.utfe8` | `org.ucsx.utfe16be` | `org.ucsx.utfe16le` | `org.ucsx.utfe32be` | `org.ucsx.utfe32le` |
| UCS-∞ | `org.ucsx.utfinf8` | `org.ucsx.utfinf16be` | `org.ucsx.utfinf16le` | `org.ucsx.utfinf32be` | `org.ucsx.utfinf32le` |

Display names are `UTF-G-8`, `UTF-G-16LE`, ..., `UTF-∞-32BE` (the infinity sign
is UTF-8 `E2 88 9E`). UCS-M is not re-registered: use the SDK systems
`org.unicode.utf8`, `org.unicode.utf16le/be`, `org.unicode.utf32le/be`.

Metadata:

- `model`: variable width.
- `compat_level`: `PARTIAL` (extended values have no Unicode mapping).
- `max_char_val`: the space maximum; UINT64_MAX for the UCS-∞ adapter.
- `replacement_char`: U+FFFD.
- `max_bytes_per_char` for 64-bit values: G 6/8/4, E 13/16/12, ∞ 13/16/12
  (8-/16-/32-bit forms).

## 5. Unicode profile

Every extended system declares the same partial profile:

- `to_unicode`: identity for 0..10FFFF scalar values; `UNMAPPABLE_CHAR`
  otherwise.
- `from_unicode`: identity for valid Unicode scalars.

Consequences:

- SDK algorithms that require a Unicode profile work on UCS-M content inside
  UCS-X strings and reject extended values explicitly.
- `unicodoid_transcode` between a UCS-X system and UTF-8/16/32 works for the
  shared range.
- The profile is metadata for the 18.0.0 baseline; it does not claim UCS-X is
  part of Unicode.

## 6. Transcoding extended values

The SDK's `unicodoid_transcode_char` routes through Unicode profiles whenever
both systems declare one, so an extended value is reported as
`UNMAPPABLE_CHAR` even if a bridge is configured. For values beyond U+10FFFF:

- use `ucsx_convert_one` / `ucsx_convert_all` (form-level, arbitrary
  precision), or
- transcode to a system without a Unicode profile using a bridge, or
- handle the value in the UCS-X layer and use the SDK only for UCS-M text.

This is documented as an SDK interaction limit, not a UCS-X limit.

## 7. Character values and the SDK sentinel

`UNICODOID_INVALID_CHAR` is `UINT64_MAX`. The UCS-∞ adapter declares
UINT64_MAX as its implementation capacity, so that value is both a legal
character and the SDK's "no value" sentinel. Callers must use the status code
to distinguish them (`UNICODOID_OK` versus an error), as the SDK already
requires. No ambiguity exists inside UCS-X, where values are carried by
`ucsx_uint`.

## 8. Build integration

`CMakeLists.txt` adds the SDK as a subdirectory with tests and C++ disabled:

```cmake
set(UNICODOID_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(UNICODOID_BUILD_CPP OFF CACHE BOOL "" FORCE)
add_subdirectory(sdk/unicodoid/clike unicodoid)
```

The `ucsx` static library links `unicodoid` publicly; tests and `ucsxconv`
link `ucsx`. The SDK is unmodified: integration uses only public headers and
the documented operation table/registry/profile mechanisms.

## 9. What UCS-X adds to the SDK

- 15 encoding systems covering three character spaces and five schemes.
- Arbitrary-precision character values for UCS-∞.
- The nine extended transformation formats with strict canonicality.
- Space/assignment metadata (Extended_Private_Use, Reserved).
- An independent oracle-driven test suite and a converter CLI.

## 10. What UCS-X does not do

- It does not modify the SDK, its Unicode data, or its UCS-M systems.
- It does not add Unicode properties to code points above U+10FFFF.
- It does not implement the SDK in other languages (C only; the SDK's Rust,
  C++ and C# ports remain untouched).
- It does not claim standardization by Unicode or ISO.
