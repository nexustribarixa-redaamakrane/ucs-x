# Original UCS-X Proposal vs. Modernized Revival

Every significant departure from the original drafts (ucsx.org, 2007-2012) is
recorded here with its reason. Items marked *clarification* resolve an
ambiguity without changing the accepted language; items marked *change*
modify behaviour.

## 1. The 13-byte UTF-∞-8 boundary

- **Original**: §3.4 says thirteen-byte codes cover up to U+7FFFFFFFFFFFFFFFFF
  (17 F's), while §3.5 begins the length-storage form above that. The Perl
  reference encoder instead uses the fixed thirteen-byte form for every value
  below 2^71 (18 digits starting 1..7).
- **Revival**: *change (resolved in favour of the reference implementation)*.
  Fixed 13-byte form for 2^36 ≤ v < 2^71; length-storage form for v ≥ 2^71.
- **Why**: the 71-bit payload can represent 18-digit values up to
  0x7FFF...; excluding them would be an artificial gap, and the authors'
  executable reference is the more precise statement. The prose range is
  corrected in the revived specification.

## 2. Shortest-form canonicality

- **Original**: a rule ("only the unique shortest well-formed code") but no
  decoder algorithm. Early UTF-8 implementations accepted overlong forms.
- **Revival**: *clarification + enforcement*. Every decoder re-encodes the
  decoded value and requires the result to equal the input code exactly.
- **Why**: overlong forms are a classic filter-bypass vulnerability
  (UTS #39, UTR #36). A single mechanical rule covers all nine formats.

## 3. Reserved bits in UTF-E-8

- **Original**: "the leftmost nine bits are always zero for UTF-E-8, and are
  reserved for future extension".
- **Revival**: *clarification*. Non-zero reserved bits are ill-formed and
  rejected.
- **Why**: accepting them would create alternate encodings of the same value.

## 4. Length-storage minimality

- **Original**: describes how NME/NMT are stored; does not state that
  non-minimal digit strings are illegal.
- **Revival**: *clarification*. Leading zero digits and unnecessary `B4`/`B`
  prefixes are rejected.
- **Why**: uniqueness of representation.

## 5. maxNUD semantics

- **Original**: §6.3 lists allowable values and the U+7FFF... maximum; the
  decoder's top-digit rule is only implicit.
- **Revival**: *clarification*. A value is supported iff NUD < maxNUD or
  NUD = maxNUD with top digit 1..7. The rule is implemented and tested for
  maxNUD 32, 64 and 128.
- **Why**: an exact, testable conformance predicate.

## 6. Forms versus schemes; byte order and BOM

- **Original**: specifies "forms", notes byte order by analogy, and leaves the
  BOM question explicitly undecided.
- **Revival**: *clarification*. Forms are endianness-neutral; UTF-X-16/32
  LE/BE schemes are provided; the default is big-endian; U+FEFF is not a
  UCS-X encoding signature.
- **Why**: UTR #17's architecture and the Unicode convention. Undecided BOM
  behavior is a deployment hazard.

## 7. Error consumption

- **Original**: unspecified.
- **Revival**: *clarification*. Decoders consume zero units on error; the
  `validate` operation reports the unit offset of the offending code's start.
- **Why**: predictable streaming and maximal-subpart safety (UTR #36).

## 8. Surrogates

- **Original**: excludes U+D800..DFFF from USV in every space.
- **Revival**: *clarification*. Consistently enforced in all nine forms and
  all four spaces; the surrogate range is never a character value. UTF-16
  surrogate pairs remain an internal mechanism of the 16-bit form.
- **Why**: matches Unicode 18.0.0's scalar-value definition exactly.

## 9. Code-point assignment class names

- **Original**: "assigned for extended private use (or user-defined)" and
  "reserved for future assignment"; suggests a possible
  `Extended_Private_Use` property.
- **Revival**: *clarification*. The classes are named
  `Extended_Private_Use` (top digit 1/E/F) and `Reserved` (all others); no new
  noncharacters are defined; the existing Unicode noncharacters are
  unchanged.
- **Why**: implementable terminology without claiming Unicode properties.

## 10. Extended code points in Unicode algorithms

- **Original**: not addressed.
- **Revival**: *change*. Extended code points are normalization-inert,
  property-less, treated as `Other` for segmentation, L for bidi, with no case
  mappings. UCS-M content keeps full Unicode 18 behaviour via the SDK.
- **Why**: they are unassigned/private-use values; inventing properties would
  be unsound.

## 11. Arbitrary-precision implementation

- **Original**: only a Perl script for the ∞ forms; C exists only for UCS-G.
- **Revival**: *change*. A C11 arbitrary-precision type (`ucsx_uint`) and
  all nine formats in C, tested against the Perl oracle.
- **Why**: the deliverable requires a real implementation; Perl is a
  specification aid, not an SDK.

## 12. UCS-∞ capacity

- **Original**: infinite space; practical implementations may impose maxima.
- **Revival**: *clarification*. The UCS-X API is arbitrary precision. The
  Unicodoid adapter is limited to 64-bit values and says so in its metadata;
  this is never described as a UCS-∞ maximum.
- **Why**: the SDK's value type is 64 bits.

## 13. UCS-M UTF-8 remains modern

- **Original**: UTF-G-8 is called "the original UTF-8", including 5- and 6-byte
  forms. UTF-8 was later frozen at U+10FFFF (RFC 3629).
- **Revival**: *clarification*. UCS-M UTF-8 is exactly Unicode 18 UTF-8 (the
  SDK's). The 5/6-byte forms exist only under the UTF-G/E/∞ names, and every
  stream containing code points > U+10FFFF must not be labelled UTF-8.
- **Why**: UCS-M is the Unicode compatibility surface.

## 14. Leading/trailing unit rules

- **Original**: UTF-G-16 §3.4 gives two equivalent rules for ambiguous
  DC00..DDFF units.
- **Revival**: *clarification*. Sequential decoding uses "D800..DBFF starts a
  pair; a non-pair DC00..DDFF is a leading unit; DE00..DFFF is always
  trailing", which is equivalent for well-formed text and unambiguous for
  streams.

## 15. Resource limits on decoding

- **Original**: none.
- **Revival**: *change (implementation)*. Decoders bound declared lengths
  against the remaining input and an optional maxNUD before assembling values.
- **Why**: prevents memory/CPU amplification from hostile length-storage
  sequences. It does not change the accepted language.

## 16. Naming and registration

- **Original**: "UTF-G-8" etc.; no registry identities.
- **Revival**: *clarification*. Reverse-DNS IDs under `org.ucsx` are
  registered with the Unicodoid registry; display names keep the original
  names, with the infinity sign spelled out in ASCII contexts.

## 17. Conformance declarations

- **Original**: a process must state maxNUD (§6.3, §6.6).
- **Revival**: *clarification*. The revived specification requires declaring
  the space or maxNUD, the supported forms/schemes, and the invalid-input
  behaviour, and provides APIs/`ucsxconv` that make these explicit.
