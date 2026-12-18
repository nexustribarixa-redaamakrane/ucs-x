# Technical Assessment of the Original UCS-X Proposal

Phase 2 deliverable. This document evaluates the original UCS-X draft
(ucsx.org, Tom Bishop and Richard Cook, 2007-2012) against the Unicode 18.0.0
baseline and the Unicodoid SDK, and records what the revival must fix, keep, or
finish.

## 1. Sources studied

| Source | What was taken from it |
| --- | --- |
| https://ucsx.org/ (UCS-X main draft, UCS-G, UCS-E, UCS-∞, UTF-G/E/∞-8/16/32 pages, rationale) | The complete original design, examples, conformance sketch, security notes |
| Original Perl converter (`convert-script`) | Reference conversion algorithm; used as an independent test oracle |
| Original C `ConvertUTFG.c/.h`, `utfg_harness.c` | UCS-G C reference; UTF-16 leading/trailing-unit analysis |
| https://github.com/nexustribarixa-redaamakrane/unicodoid | SDK architecture, 64-bit character model, system operation table, registry, tests, build |
| https://www.unicode.org/versions/Unicode18.0.0/ | Modern terminology, conformance, UCD, security, UTF definitions |

## 2. What the original proposal got right (preserved)

1. **Compatibility-by-construction.** For every code point up to U+10FFFF,
   UTF-X-8/16/32 are byte-for-byte identical to UTF-8/16/32. This is the same
   relationship UTF-8 has with ASCII, and it is the property that makes
   incremental adoption possible.
2. **Leading/trailing unit distinction.** Self-synchronizing codes prevent
   false matches when searching, in all nine forms.
3. **Sort-order preservation** in the 8-bit and 32-bit forms (raw code-unit
   comparison equals code-point order).
4. **Nested character spaces.** UCS-M ⊂ UCS-G ⊂ UCS-E ⊂ UCS-∞, each with a
   single, coherent family of forms. A process can state one limit and one
   protocol.
5. **Surrogate exclusion.** D800..DFFF are excluded from the value space in
   every space, matching the modern Unicode scalar-value definition.
6. **Three-step pragmatism.** G is implementable now, E is the 64-bit middle
   ground, ∞ proves the design has no ceiling. This staged design is still the
   right answer to the "how much do you want to pay for" question.
7. **The core insight** that the character *set* and the *transformation
   formats* must be specified separately (UTF-16 is the reason UTF-8 was
   amputated to U+10FFFF).

## 3. Weaknesses, gaps and ambiguities found

### 3.1 Specification defects

| # | Issue | Where it matters |
| --- | --- | --- |
| A1 | Prose ranges and the reference code disagree at the 13-byte UTF-∞-8 boundary. Section 3.4 says the fixed 13-byte code covers up to 17 F's; the Perl encoder uses it up to 71 bits (18 digits starting 1..7). | Decoder acceptance and canonical form |
| A2 | "Leading zero bits are omitted if this omission results in a shorter code" is the only shortest-form rule; no decoder validation algorithm is given. | Every form; overlong attacks |
| A3 | UTF-∞-16 length indication is described in prose; the exact NMT/NUD arithmetic and the minimum-length rules are not fully specified. | UTF-∞-16 decoder |
| A4 | UTF-E-8 reserved bits ("always zero") are stated but not made a conformance requirement. | Decoder must reject non-zero reserved bits |
| A5 | maxNUD is defined but the semantics at exactly NUD = maxNUD (top digit must be 1..7) are only implied by the U+7FFF... maximum. | UCS-∞ conformance |
| A6 | BOM question left explicitly undecided ("this detail still needs to be decided"). | UTF-X-16/32 schemes |
| A7 | Byte-order is defined only by analogy to the Unicode schemes. | Implementation scope |
| A8 | Error consumption is unspecified: how many units does a decoder consume on failure? | Streaming safety |
| A9 | Conformance section is a sketch: no exact definitions of "well-formed", no invalid-sequence taxonomy. | Testability |
| A10 | No algorithm is given for arbitrary-precision values; the Perl script is the only definition of the ∞ forms. | UCS-∞ implementation |

### 3.2 Implementation gaps (as of the original drafts)

- C implementation exists only for UTF-G-8/16/32 (`ConvertUTFG.c`).
- UTF-E and UTF-∞ exist only in the Perl script.
- No tests beyond the harness and the interactive converter.
- No filtering utility, no integration with ICU/PCRE (listed as future work).
- The C reference has known rough edges (it predates modern surrogate handling
  and mixes UTF-16 pair logic with extended-unit logic).

### 3.3 Historical assumptions now outdated

1. **UTF-8 was not yet frozen.** The drafts treat 1-6-byte UTF-8 as "the
   original UTF-8". Since RFC 3629 the 5- and 6-byte forms are invalid in
   standard UTF-8, and 4-byte forms are limited to U+10FFFF. The revival keeps
   the old encodings under the distinct UTF-G/E/∞ names and keeps UCS-M UTF-8
   strictly modern.
2. **Surrogates were not yet uniformly treated as non-scalars.** Unicode 18
   defines Unicode scalar values as all code points except D800..DFFF
   (Section 3.9 of the core specification). UCS-X must do the same in all
   spaces.
3. **Security guidance matured.** UTR #36 and its successors (UTS #39,
   Section 3.9 of the core spec) now specify best practices for illegal
   sequences. The draft mentions UTR #36 but has no concrete rules.
4. **The Unicode encoding model is now formal.** UTR #17 distinguishes
   character repertoire, coded character set, encoding form, and encoding
   scheme. The drafts mix these (e.g., "UTF-X-8" as both form and scheme).
5. **Normalization, segmentation, properties.** The draft does not address how
   the opt-in Unicode algorithms behave on code points outside UCS-M. The
   revival defines this: extended code points are private-use/reserved and have
   no normalization data.
6. **64-bit machines are now ordinary.** The draft's "will become more
   practical" caveat for UCS-E is obsolete.

## 4. Relationship to Unicode 18.0.0

- UCS-M is exactly the Unicode 18.0.0 code space (U+0000..U+10FFFF, with
  surrogates excluded from scalar values). Nothing in UCS-X changes any
  Unicode character identity.
- UCS-X is **not** part of Unicode 18.0.0 and is not ISO 10646. It is a
  compatible extension, self-identified and not claimed as standard.
- The revival uses Unicode 18 terminology: code point, code unit, scalar
  value, encoding form, encoding scheme, well-formed byte sequence.
- The U+10FFFF limit exists mainly for UTF-16 interoperability. UCS-X keeps
  UCS-M byte-identical and adds spaces beyond it without changing UCS-M.

## 5. Relationship to the Unicodoid SDK

Unicodoid is the SDK, and UCS-X is an implementation built with it:

- `unicodoid_system_t` (metadata + `encode_char`, `decode_char`, `validate`,
  `char_count`, `byte_count`) is the extension point.
- The SDK character value is `uint64_t`. This covers UCS-M, UCS-G and UCS-E
  exactly (max U+7FFFFFFFFFFFFFFF < 2^63), and covers UCS-∞ up to 64-bit values.
  UCS-∞ beyond 64 bits needs an arbitrary-precision value type in the UCS-X
  layer; the SDK interface cannot carry it.
- The SDK registry holds static system descriptors; UCS-X systems register
  there and can be used with codecs, strings and transcoding unchanged.
- The SDK's Unicode profile mechanism expresses the UCS-M subset mapping
  (partial profile for extended systems).
- The SDK's UTF-8/16/32 systems remain the UCS-M implementation; UCS-X does
  not duplicate them. Extended systems delegate their UCS-M encoding path to
  them.

## 6. Decisions taken by the revival

1. Keep all four spaces and all nine forms; no new encoding families.
2. Resolve A1 in favour of the reference algorithm: fixed 13-byte UTF-∞-8 for
   values below 2^71; length-storage form from 2^71.
3. Make shortest-form canonicality a normative requirement in every decoder,
   enforced by re-encoding.
4. Reject surrogates, out-of-space values, non-zero reserved bits, and
   non-minimal length-storage encodings everywhere.
5. Define exact maxNUD semantics for UCS-∞, including the top-digit rule.
6. Decoders consume zero units on error; `validate` reports the code start.
7. Forms are endianness-neutral; schemes LE/BE are provided for 16/32.
   BOM is not used to signal UCS-X; U+FEFF keeps its Unicode meaning.
8. Extended code points carry no Unicode properties; they are
   Extended_Private_Use (top digit 1, E, F) or reserved, per the original
   assignment rules.
9. UCS-∞ is arbitrary precision in the UCS-X API; the Unicodoid adapter
   declares a 64-bit implementation capacity explicitly, not a theoretical
   limit.
10. All nine forms are implemented in portable C11 with automated tests, and
    all fifteen extended systems are registered with Unicodoid.
