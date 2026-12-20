# UCS-X Font Interoperability

Status: informational profile, version 1.0.0.
Implementation: `include/ucsx/ucsx_font.h`, `src/ucsx_font.c`.

UCS-X does not define a font container. Font formats describe how glyphs are
stored and laid out; UCS-X describes which code points exist and how they
encode. This document defines how extended code points can be carried by
existing font technology.

## 1. Why not a new font format

- OpenType/TrueType already have 32-bit character fields in `cmap` formats 12
  and 13, and sfnt table directories are extensible by design.
- A font is a rendering artifact. Most code points above U+10FFFF are
  private-use or reserved, with no assigned characters to render.
- A single font is limited to 65,535 glyphs and to 32-bit `cmap` values, so a
  font can never cover UCS-∞ anyway.
- UCS-X's objective is compatibility with Unicode software, which is the
  opposite of introducing a competing rendering stack.

## 2. The `UCXS` table

An optional sfnt table with the tag `UCXS`, 16 bytes, big-endian:

| Offset | Size | Field |
| --- | --- | --- |
| 0 | 4 | Magic `UCXS` (`0x55435853`) |
| 4 | 2 | Version (1) |
| 6 | 2 | Flags |
| 8 | 1 | Character space (`0` M, `1` G, `2` E, `3` ∞) |
| 9 | 1 | Reserved (0) |
| 10 | 2 | maxNUD (0 = unbounded) |
| 12 | 4 | Extended mapping count |

Flags: bit 0 = extended `cmap` format 12 present, bit 1 = format 13 present,
bit 2 = sidecar mapping present.

Consumers that do not know the table MUST ignore it, as sfnt requires.

## 3. Extended `cmap`

- Format 12 (segmented coverage) maps ranges to contiguous glyph IDs.
- Format 13 (many-to-one) maps ranges to one glyph.
- Entries above U+10FFFF are ordinary entries of those formats; no header
  change is needed.
- Groups MUST be sorted, non-overlapping, non-surrogate, and the last glyph of
  a format-12 group MUST stay within 16-bit glyph IDs.
- A font MAY mix ordinary Unicode groups and extended groups. The `UCXS`
  table declares the UCS-X profile; without it the font is an ordinary
  Unicode font.

## 4. Extended mapping (arbitrary precision)

The OpenType `cmap` is 32-bit by format, but the UCS-X mapping layer is not.
Two UCS-X-native carriers hold arbitrary-precision code points:

### 4.1 Binary extended mapping table (`UXM1`)

| Offset | Size | Field |
| --- | --- | --- |
| 0 | 4 | Magic `UXM1` (`0x55584D31`) |
| 4 | 2 | Version (1) |
| 6 | 2 | Reserved (0) |
| 8 | 4 | Entry count |
| 12 | ... | Entries |

Each entry is a 16-bit hexadecimal digit count, a 16-bit glyph ID, then that
many bytes holding the digits (values 0..15, most significant first). Zero is
stored with a digit count of 0. The table has no upper magnitude limit beyond
implementation capacity.

### 4.2 Sidecar mapping

For engines that clamp at U+10FFFF, or for mapping spaces larger than a font,
a text sidecar carries the same information:

```
UCXS-SIDECAR 1
SPACE 3
MAXNUD 128
FLAGS 4
COUNT 2
110000 42
123456789ABCDEF0123456789ABCDEF0 43
```

`SPACE`, `MAXNUD`, `FLAGS` and `COUNT` are decimal; code points and glyph IDs
are uppercase hexadecimal of any length. The file is UTF-8/ASCII, one record
per line, `#` comments allowed. Only glyph IDs remain 16-bit, as fonts require.

## 5. Engine notes

- HarfBuzz takes 32-bit `hb_codepoint_t` values and allows custom Unicode
  functions, so an engine can be taught to ask for an extended glyph. The
  default Unicode functions do not know UCS-X.
- FreeType's charmap API takes `FT_ULong` and parses format 12 with 32-bit
  values, but many higher-level consumers clamp to U+10FFFF.
- fontTools can build such `cmap` tables today.
- No mainstream shaping stack assigns script or line-break properties to
  extended code points; UCS-X defaults (Unknown script, L bidi class, XX line
  break resolved to AL) apply.

## 6. Limits

- **OpenType `cmap` is 32-bit.** Standard `cmap` entries cannot exceed
  U+FFFFFFFF. The UCS-X extended mapping table and sidecar are arbitrary
  precision, so UCS-∞ values of any size can still be mapped by UCS-X-aware
  consumers. This is implementation capacity, not a UCS-∞ limit.
- **65,535 glyphs.** A single font cannot hold more.
- **No assignment.** UCS-X does not assign characters above U+10FFFF;
  extended mappings are private agreements between a font and its user.
- **No stability promise for private meanings.** Extended_Private_Use
  semantics belong to their users.

## 7. Relationship to SUF

SuperUnicode, a separate project, defines its own font container, **SUF**
(`suf/` in that repository): a 128-byte-header binary format with 64-bit
ExtSUCS `cmap`, boot bitmaps and vector outlines, variable axes, BANcode
diagnostic glyphs and a TTF/OTF/WOFF/EOT/PFB/PS/SFD/UFO conversion toolchain.

UCS-X borrows the ideas that matter for interoperability (64-bit-capable
character mapping, an explicit table directory, checksummed metadata,
separate bitmap and vector data) without adopting the container:

- SUF is the font format of an independent character system that owns its
  whole OS stack. UCS-X is an extension of Unicode and must stay inside the
  Unicode/OpenType ecosystem.
- SUF serves a space with native allocations. Extended UCS-X code points are
  private use or reserved.
- A UCS-X font profile can be embedded in ordinary OTF/TTF files, which SUF
  cannot, and can be shipped to existing renderers.

If a native UCS-X glyph database format is ever needed (for a font server or
a character-image database), SUF is a useful design reference, not a
dependency.

## 8. Conformance

A font claims UCS-X font profile 1.0 when:

1. its `cmap` is well-formed OpenType and its extended groups satisfy §3;
2. if present, the `UCXS` table is well-formed and its flags match the actual
   `cmap`/sidecar content;
3. it makes no claim that extended code points have Unicode properties;
4. it documents the private mapping agreements it encodes.

Tests: `tests/test_ucsx_font.c`.
