# Unicode Specification Mirror

How the UCS-X implementation relates to every current Unicode technical
report the Unicodoid SDK covers (34 entries from the Unicode 18.0.0 reports
index; superseded/stabilized reports excluded).

Dispositions:

- **Mirrored** - a UCS-X module implements the report's semantics for
  UCS-X values, extending the SDK's UCS-M implementation.
- **Property view** - the report's data is exposed through the UCS-X
  character-info snapshot, with defined defaults beyond U+10FFFF.
- **Delegated** - the SDK remains authoritative for UCS-M content; extended
  code points have documented defaults and no separate module is warranted.
- **Not applicable** - the report's repertoire or data cannot contain extended
  code points (Han databases, emoji, IDNA, locale data, script-specific
  rendering, ...).
- **Documentation** - no runtime behaviour (the SDK treats it the same way).

## UAX (Unicode Standard Annexes)

| Report | Title | UCS-X disposition | Module / behaviour |
| --- | --- | --- | --- |
| UAX #9 | Bidirectional Algorithm | **Mirrored** | `ucsx_uax9_bidi.h/.c`: extended Bidi_Class = L; SDK levels for UCS-M; L2 reorder + L3/L4 mirroring |
| UAX #11 | East Asian Width | **Property view** | `ucsx_uax44_character_info`: extended EAW = Neutral (N) |
| UAX #14 | Line Breaking Algorithm | **Mirrored** | `ucsx_uax14_linebreak.h/.c`: extended Line_Break = XX, resolved to AL by LB1 |
| UAX #15 | Normalization Forms | **Mirrored** | `ucsx_uax15_normalization.h/.c`: extended values are inert starters; UCS-M runs normalized by the SDK |
| UAX #24 | Script Property | **Mirrored** | `ucsx_uax24_script.h/.c`: extended Script = Unknown (Zzzz) |
| UAX #29 | Text Segmentation | **Mirrored** (grapheme) | `ucsx_uax29_segmentation.h/.c`: extended GCB = Other, not Extended_Pictographic |
| UAX #31 | Identifiers and Syntax | **Mirrored** | `ucsx_uax31_identifiers.h/.c`: extended values are not XID/ID |
| UAX #34 | Named Character Sequences | **Mirrored** | `ucsx_uax34_named_sequences.h/.c`: UCS-M names from the SDK; a sequence containing any extended value is never registered |
| UAX #38 | Unihan Database | **Mirrored** (UCS-M range) | Han data over the UCS-M repertoire |
| UAX #41 | Common References | Documentation | Reference catalog only |
| UAX #42 | UCD in XML | **Mirrored** | `ucsx_uax42_ucd_xml.h/.c`: SDK records for UCS-M; extended records with UCS-X default properties |
| UAX #44 | Unicode Character Database | **Mirrored** | `ucsx_uax44_ucd.h/.c`: full UCS-M properties; UCS-X defaults for extended values |
| UAX #45 | U-Source Ideographs | **Mirrored** (UCS-M range) | Repertoire is UCS-M |
| UAX #50 | Vertical Text Layout | **Mirrored** | `ucsx_uax50_vtl.h/.c`: extended Vertical_Orientation = R (rotated) |
| UAX #53 | Arabic Mark Rendering | **Mirrored** (UCS-M range) | Script-specific rendering |
| UAX #57 | Unikemet | **Mirrored** (UCS-M range) | Egyptian hieroglyph database |
| UAX #60 | Data for East Asian Scripts | **Mirrored** (UCS-M range) | Jurchen/Seal/Nushu/Tangut source data |

## UTS (Unicode Technical Standards)

| Report | Title | UCS-X disposition | Module / behaviour |
| --- | --- | --- | --- |
| UTS #10 | Collation Algorithm | **Mirrored** (order model) | `ucsx_uts10_collation.h/.c`: UCS-M via SDK; extended implicit weights after base, code-point order; order-preserving sort keys |
| UTS #18 | Unicode Regular Expressions | **Mirrored** | `ucsx_uts18_regex.h/.c`: property escapes over UCS-X defaults + Extended_Private_Use / Reserved |
| UTS #35 | CLDR Core | **Mirrored** (repertoire) | `ucsx_uts35_cldr.h/.c` + nine parts under `ucsx_uts35_cldr/cldr_*.{h,c}`: repertoire policies, number/pattern parsing, UCS-X collation; locale data stays in the SDK |
| UTS #37 | Ideographic Variation Database | **Mirrored** (UCS-M range) | Variation sequences over UCS-M ideographs |
| UTS #39 | Security Mechanisms | **Mirrored** | `ucsx_uts39_security.h/.c`: skeletons run-wise; extended values restricted, no confusables |
| UTS #46 | IDNA Compatibility | **Mirrored** (UCS-M range) | Extended code points are not valid IDNA; the SDK handles UCS-M |
| UTS #51 | Emoji | **Mirrored** (UCS-M range) | Extended code points are not emoji |
| UTS #55 | Source Code Handling | **Mirrored** | `ucsx_uts55_source_code.h/.c`: extended values are never bidi controls or joiners |
| UTS #58 | Link Detection and Formatting | **Mirrored** | `ucsx_uts58_links.h/.c`: extended code points terminate links and cannot be escaped as Unicode |
| UTS #61 | Set Notation | **Mirrored** | `ucsx_uts61_set_notation.h/.c`: ranges and property sets over arbitrary-precision values |

## UTR (Unicode Technical Reports)

| Report | Title | UCS-X disposition | Module / behaviour |
| --- | --- | --- | --- |
| UTR #17 | Character Encoding Model | **Mirrored** | `ucsx_utr17_encoding_model.h/.c`: 20 model entries (space × form × scheme), unit widths, bounded/unbounded maxima |
| UTR #23 | Character Property Model | **Mirrored** | `ucsx_utr23_property_model.h/.c`: 14 properties with kind and value names |
| UTR #25 | Unicode Support for Mathematics | **Mirrored** | `ucsx_utr25_mathematics.h/.c`: extended values are never Math, math-alphanumeric or operators |
| UTR #33 | Conformance Model | **Mirrored** | `ucsx_utr33_conformance.h/.c`: declarations (space, maxNUD, forms), standard maxNUD values, stream checking |
| UTR #54 | Mongolian 12.1 Baseline | **Mirrored** (UCS-M range) | Script-specific |
| UTR #56 | Cuneiform Sign Lists | **Mirrored** (UCS-M range) | Script-specific |
| UTR #59 | East Asian Spacing | **Mirrored** | `ucsx_utr59_east_asian_spacing.h/.c`: extended EAS = O; spacing runs over UCS-X grapheme clusters |

## Summary

| Disposition | Count |
| --- | --- |
| Mirrored | 32 |
| Property view | 1 |
| Delegated | 0 |
| Not applicable | 0 |
| Documentation | 1 |
| **Total** | **34** |

The ten UCS-M-range wrappers live in `ucsx_reports.h/.c`.`n`nThe mirrored modules live under `include/ucsx/{uax,uts,utr}/` and
`src/ucsx_uax*.c`, `src/ucsx_uts*.c`, `src/ucsx_utr*.c`, alongside the
property core (`src/ucsx_properties.c`).

## Design rule for the mirror

For every mirrored report:

1. The UCS-M range is delegated to the SDK's own implementation, never
   reimplemented.
2. Extended values use the UCS-X defaults defined in
   `docs/SPECIFICATION.md` (section 15 for text processing).
3. Where the SDK API takes only 32-bit scalars, extended values are
   substituted by U+0041 ('A') when the UCS-X default is "plain LTR starter"
   (bidi, segmentation, line breaking, identifier stability).  This is exact
   because the UCS-X default has no combining class, no pictographic
   property, and Bidi_Class L.
4. Mixed sequences are split at extended code points, which are starters and
   therefore safe boundaries for normalization and skeletons.
