# UCS-X Specification (Modernized Revival, Revision 1.0)

## Extended Unicode: the UCS-G, UCS-E and UCS-∞ character spaces and their
## UTF-G, UTF-E and UTF-∞ transformation formats

Status: **revival draft**, aligned with Unicode 18.0.0 as reference baseline.
Not an official Unicode or ISO 10646 specification. Built on the Unicodoid SDK.

The key words MUST, MUST NOT, REQUIRED, SHOULD, SHOULD NOT, MAY and OPTIONAL
are used as in RFC 2119.

---

## 1. Scope

This specification defines:

- four character-space models: **UCS-M** (conventional Unicode), **UCS-G**,
  **UCS-E**, and **UCS-∞**;
- nine encoding forms: **UTF-G-8/16/32**, **UTF-E-8/16/32**,
  **UTF-∞-8/16/32**, plus their UCS-M base forms UTF-8/16/32;
- the byte-order encoding schemes for the 16- and 32-bit forms;
- code-point assignment for extended spaces;
- conformance, error-handling, security and interoperability requirements;
- the implementation architecture on the Unicodoid SDK.

It does not redefine Unicode. Every character of UCS-M keeps its Unicode
identity. UCS-X adds representable code points beyond U+10FFFF; it does not
change the meaning of anything below.

## 2. Terms and conventions

- **Code point**: a nonnegative integer used in a character code space.
- **UCS-M**: the Unicode code space, U+0000..U+10FFFF.
- **UCS-G / UCS-E / UCS-∞**: the extended spaces of section 3.
- **Surrogate code point**: U+D800..U+DFFF.
- **USV (UCS scalar value)**: a code point of the active space that is not a
  surrogate code point.
- **Code unit**: the unit of an encoding form: 8, 16 or 32 bits.
- **Code**: the sequence of one or more code units that represents one USV.
- **Leading unit**: the first unit of a code.
- **Trailing unit**: a non-initial unit of a code.
- **NUD**: number of hexadecimal digits of the USV, not counting leading
  zeros; NUD = 0 for U+0000. Example: U+0050 has NUD = 2,
  U+123456789 has NUD = 9.
- **maxNUD**: the maximum NUD a process supports. Standard values are 6
  (UCS-M), 8 (UCS-G), 16 (UCS-E) and powers of two ≥ 32 for UCS-∞.
- **Well-formed**: a code that satisfies the grammar of its encoding form and
  is the unique shortest code for a USV.
- **U+ notation**: `U+` followed by at least four hexadecimal digits, uppercase
  by convention, no leading zeros beyond the four-digit minimum.

Hexadecimal notation is used throughout unless marked binary or decimal.

## 3. Character-space models

| Model | Name | Code points | Maximum | Size |
| --- | --- | --- | --- | --- |
| UCS-M | Base Unicode | U+0000..U+10FFFF | U+10FFFF | 1,114,112 |
| UCS-G | Giga-scale extension | U+0000..U+7FFFFFFF | U+7FFFFFFF | 2^31 |
| UCS-E | Exa-scale extension | U+0000..U+7FFFFFFFFFFFFFFF | U+7FFFFFFFFFFFFFFF | 2^63 |
| UCS-∞ | Unbounded extension | all nonnegative integers | none | countably infinite |

The spaces are nested: UCS-M ⊂ UCS-G ⊂ UCS-E ⊂ UCS-∞.

3.1 Every space excludes the 2,048 surrogate code points from its set of
**scalar values**:

- UCS-M has 1,112,064 USVs;
- UCS-G has 2^31 − 2^11 = 2,147,481,600 USVs;
- UCS-E has 2^63 − 2^11 = 9,223,372,036,854,773,760 USVs;
- UCS-∞ has countably infinitely many USVs.

3.2 A finite space's maximum is always of the form `7` followed by an odd
number of F digits (7, 15, 31, 63, ...). This is deliberate: it leaves the top
bit free for extension, so a smaller space's codes can always be extended
without collision.

3.3 UCS-∞ has no maximum. Implementation capacity (memory, `size_t` buffer
limits, the 64-bit Unicodoid adapter) is not a property of the character space
and MUST be reported as an implementation limit, never as a UCS-∞ maximum.

## 4. Code-point assignment

4.1 Code points ≤ U+10FFFF keep their Unicode 18.0.0 assignments.

4.2 For code points > U+10FFFF, the assignment classes are:

- **Extended_Private_Use**: most significant hexadecimal digit `1`, `E` or
  `F`.
- **Reserved**: most significant hexadecimal digit `2`..`D`, `A`, `B`, `C`
  (i.e. any other digit).

4.3 No noncharacters are added beyond U+10FFFF. U+123FFFE and U+FFFFFFFF are
legal scalar values. The existing Unicode noncharacters (U+FDD0..U+FDEF and
every code point ending FFFE or FFFF, within UCS-M) keep their Unicode status.

4.4 Extended_Private_Use is a UCS-X assignment class, not a Unicode property.
It is the analogue of Unicode General_Category=Co. Reserved code points are
the analogue of General_Category=Cn. A UCS-X implementation MUST NOT claim
that these classes are assigned Unicode properties.

4.5 Rationale: an unbounded space cannot be administered one code point at a
time. Private use gives the space to users and vendors now; reserved ranges
leave room for future standards assignment.

## 5. Encoding architecture

Following UTR #17, keep three layers distinct:

1. **Coded character set**: the space and its code-point assignments
   (sections 3-4).
2. **Encoding form**: the mapping from USVs to sequences of code units, with
   no byte order (sections 6-8).
3. **Encoding scheme**: the serialization of code units into bytes, with byte
   order (section 9).

The character-space limit belongs to layer 1. A given encoding form can carry
any space up to its structural capacity; the space decides which values are
legal.

## 6. Common principles of the nine forms

6.1 **Compatibility.** For every USV ≤ U+10FFFF, the code in every UTF-X form
is identical to the corresponding UTF-8/16/32 code.

6.2 **Unique shortest form.** Only the unique shortest well-formed code for a
USV is legal. Overlong encodings are ill-formed and MUST be rejected. Each
decoder enforces this by re-encoding the decoded value and requiring the
result to equal the input code exactly.

6.3 **Scalar values only.** Surrogates are never encodable or decodable as
character values. A UTF-16 surrogate *pair* encodes one scalar value; its
individual units are not values.

6.4 **Self-synchronization.** Trailing units are always distinguishable from
leading units:

| Form | Leading unit | Trailing unit |
| --- | --- | --- |
| 8-bit | `C2..FD`, `FE`, `FF` (not `80..BF`) | `80..BF` (`10xxxxxx`) |
| 16-bit | not `DE00..DFFF` (with the ambiguity rule of section 7.3) | `DE00..DFFF` (`1101111xxxxxxxxx`) for extended codes; `DC00..DFFF` for surrogate pairs |
| 32-bit | not `E0000000..EFFFFFFF` | `E0000000..EFFFFFFF` (`Exxxxxxx`) for multi-unit codes |

6.5 **Space validation.** After a code is decoded, the value MUST be in the
active space and MUST NOT be a surrogate. A process MUST specify its space (or
its maxNUD for UCS-∞).

6.6 **maxNUD.** A UCS-∞ process may declare a limit. A USV is supported if:

- NUD < maxNUD, or
- NUD = maxNUD and the most significant hexadecimal digit is `1`..`7`.

Equivalently: value ≤ `7` followed by (maxNUD − 1) F digits. maxNUD = 0 means
no declared limit. For the finite spaces maxNUD is implied: 6, 8, 16.

6.7 **Unit counts.** A code is at most `max_bytes_per_char / unit_width`
units for a bounded adapter; the forms themselves have no fixed maximum in
UCS-∞.

## 7. UTF-8 family: UTF-G-8, UTF-E-8, UTF-∞-8

### 7.1 Code structure

| Leading byte | Trailing units | Payload bits | Range |
| --- | --- | --- | --- |
| `00..7F` | 0 | 7 | U+0000..U+007F |
| `C2..DF` | 1 | 5+6 | U+0080..U+07FF |
| `E0..EF` | 2 | 4+12 | U+0800..U+FFFF |
| `F0..F7` | 3 | 3+18 | U+10000..U+1FFFFF |
| `F8..FB` | 4 | 2+24 | U+200000..U+3FFFFFF |
| `FC..FD` | 5 | 1+30 | U+4000000..U+7FFFFFFF |
| `FE` | 6 | 36 | U+80000000..U+FFFFFFFFF |
| `FF` | 12 | 71 | U+1000000000..U+7FFFFFFFFFFFFFFFFF |

All trailing bytes are `80..BF`. `C0` and `C1` never appear. The table is
exactly the original 1-6 byte UTF-8 (RFC 2279) followed by the UCS-X
extensions.

### 7.2 Thirteen-byte form (`FF` + 12 trailing bytes)

The second byte carries 5 payload bits (`80..9F`), the remaining eleven carry
6 bits each. The form is used for values from 2^36 through 2^71 − 1. For
UCS-E, values are additionally limited to 2^63 − 1 by the space, so the second
byte is `80` and the third is `80..87`; the reserved high bits MUST be zero.

### 7.3 Length-storage form (UCS-∞ only, value ≥ 2^71)

After `FF`:

1. Zero or more `B4` bytes ("before").
2. One or more `Ax` bytes (`A0..AF`), exactly one more than the number of `B4`
   bytes.
3. USV-storage bytes `80..BF`.

The `Ax` bytes, read most significant first, are the hexadecimal digits of
`NME = NUD − 18`. `NUD` MUST be ≥ 18 and MUST equal the actual NUD of the
decoded value. The number of USV-storage bytes is `((NUD + 2) / 3) * 2`; each
pair of bytes stores three hexadecimal digits: for bytes `u`, `v`,
`d1 = u >> 2`, `d2 = ((u & 3) << 2) | (v >> 4)`, `d3 = v & 0xF` over the low
six bits of each. The digits are left-padded with zeros to a multiple of
three. The length-storage representation MUST be minimal: no leading zero
digit of NME, and no `B4` when `NME < 16`.

### 7.4 Encoding algorithm

Given USV `v`, let `h` be its minimal uppercase hex digits, `NUD = |h|`
(NUD(0) = 0).

```
if NUD < 8 or (NUD == 8 and h[0] in 1..7):   classic 1-6 byte form
elif v < 2^71:                               7-byte FE if v < 2^36, else 13-byte FF
else:                                        FF + length storage + USV storage
```

### 7.5 Decoding

The decoder MUST:

1. reject a leading byte in `80..C1`;
2. reject any trailing byte outside `80..BF`;
3. report an incomplete sequence when the buffer ends inside a code;
4. reject `FE`/`FF` codes that do not match the canonical structure;
5. reject non-zero reserved bits in the 13-byte form;
6. reject non-minimal `B4`/`Ax` length storage;
7. reject a USV-storage length that disagrees with NUD;
8. reject values that are out of space or surrogates;
9. reject any code that is not the unique shortest code (section 6.2).

### 7.6 Examples

```
U+0041               = 41
U+10FFFF             = F4 8F BF BF
U+110000             = F4 90 80 80
U+7FFFFFFF           = FD BF BF BF BF BF
U+80000000           = FE 82 80 80 80 80 80
U+FFFFFFFFF          = FE BF BF BF BF BF BF
U+1000000000         = FF 80 80 80 80 80 81 80 80 80 80 80 80
U+7FFFFFFFFFFFFFFFFF = FF 9F BF BF BF BF BF BF BF BF BF BF BF
U+800000000000000000 = FF A0 A0 80 80 80 80 80 80 80 80 80 80 80
```

## 8. UTF-16 family: UTF-G-16, UTF-E-16, UTF-∞-16

### 8.1 One and two units

- U+0000..U+FFFF (non-surrogate): one unit, the value itself.
- U+10000..U+10FFFF: surrogate pair `D800..DBFF`, `DC00..DFFF`, exactly
  UTF-16.

### 8.2 Three to eleven units

Leading unit `DC04..DDFE`, bit pattern `1101110xxxxxxxxx`. The nine low bits
after the prefix encode the length:

| Low bits | Units | Value bits available |
| --- | --- | --- |
| `0yyyyyyyy` | 3 | 8 + 9·2 |
| `10yyyyyyy` | 4 | 7 + 9·3 |
| `110yyyyyy` | 5 | 6 + 9·4 |
| `1110yyyyy` | 6 | 5 + 9·5 |
| `11110yyyy` | 7 | 4 + 9·6 |
| `111110yyy` | 8 | 3 + 9·7 |
| `1111110yy` | 9 | 2 + 9·8 |
| `11111110y` | 10 | 1 + 9·9 |
| `111111110` | 11 | 0 + 9·10 |

Trailing units are `DE00..DFFF`; their low nine bits are payload. The USV is
stored left-padded with zero bits to fill all available payload bits. The
minimum value for each length is the previous length's maximum plus one;
consequently the smallest 3-unit leading unit is `DC04` (values U+110000 and
above), and `DC00..DC03` are ill-formed.

### 8.3 Thirteen or more units (UCS-∞ only)

Leading unit `DDFF`, then:

1. Zero or more `DFB4` bytes.
2. One or more `DExx` length units, exactly one more than the number of
   `DFB4` units.
3. USV-storage units `DE00..DFFF`.

The `DExx` units, most significant first, are the 8-bit groups of
`NMT = NUD − 23`. `NUD` MUST be ≥ 23 and equal the actual NUD. The length
storage MUST be minimal (no leading zero byte, no `DFB4` when
`NMT ≤ 0xFF`). USV-storage units hold nine bits each; the value is
left-padded to a whole number of units.

No 12-unit code exists: length 11 (`DDFE`) is followed by `DDFF` codes.

### 8.4 Leading/trailing disambiguation

A unit `DC00..DDFF` is trailing if and only if immediately preceded by
`D800..DBFF`; it is leading if and only if immediately followed by
`DE00..DFFF`. For decoding from the start of a code, `D800..DBFF` always
starts a 2-unit pair, and `DC00..DDFF` (not part of such a pair) is always a
leading unit. `DE00..DFFF` are always trailing.

### 8.5 Space limits

- UTF-G-16 uses 1-4 units; leading `DD10..DDFF` is out of space.
- UTF-E-16 uses 1-8 units; leading `DDF1..DDFF` is out of space.
- UTF-∞-16 has no fixed maximum.

### 8.6 Examples

```
U+0041               = 0041
U+10FFFF             = DBFF DFFF
U+110000             = DC04 DE80 DE00
U+3FFFFFF            = DCFF DFFF DFFF
U+4000000            = DD00 DF00 DE00 DE00
U+7FFFFFFF           = DD0F DFFF DFFF DFFF
U+80000000           = DD10 DE00 DE00 DE00
U+7FFFFFFFFFFFFFFF   = DDF0 DFFF DFFF DFFF DFFF DFFF DFFF DFFF
U+123456789ABCDEF0123456789ABCDEF0
                     = DDFF DE09 DE91 DF45 DECF DE26 DF5E DEDE
                       DFE0 DE48 DFA2 DF67 DF13 DEAF DE6F DEF0
```

## 9. UTF-32 family: UTF-G-32, UTF-E-32, UTF-∞-32

### 9.1 One unit

`00000000..DFFFFFFF` is the USV itself. Surrogates are excluded.

### 9.2 Two units

Leading `F000000E..FDFFFFFF` stores seven hexadecimal digits after the `F`;
trailing `E0000000..EFFFFFFF` stores seven digits after the `E`. The value is
the concatenation, 14 digits. The form is used for U+E0000000 and above (the
first two-unit code is `F000000E E0000000` for U+E0000000).

### 9.3 Three units

Leading `FF000000..FF0FFFFF`: after `FF`, six digits of which the first is
zero and five are value digits. Two trailing `E......` units hold seven digits
each. The value is 14..19 hexadecimal digits (left-padded to 20).

### 9.4 Four or more units (UCS-∞ beyond 19 digits)

After `FF`, the next digits are a length-storage sequence:

1. zero or more `B` nybbles;
2. one `A` nybble;
3. one more hexadecimal digit than the number of `B` nybbles, most
   significant first, giving `NMT = NUD − 20`.

The remaining nybbles (in the leading unit after the length storage, and in
all trailing units) are USV-storage digits. Trailing units are
`E0000000..EFFFFFFF`. `NUD` MUST be ≥ 20 and equal the actual NUD. The length
storage MUST be minimal and the value left-padded to fill the code.

### 9.5 Space limits

- UTF-G-32 is one unit, maximum U+7FFFFFFF.
- UTF-E-32 is one to three units, maximum U+7FFFFFFFFFFFFFFF.
- UTF-∞-32 is unbounded.

### 9.6 Examples

```
U+0041               = 00000041
U+10FFFF             = 0010FFFF
U+7FFFFFFF           = 7FFFFFFF
U+DFFFFFFF           = DFFFFFFF
U+E0000000           = F000000E E0000000
U+123456789ABCD      = F0123456 E789ABCD
U+7FFFFFFFFFFFFFFF   = FF00007F EFFFFFFF EFFFFFFF
U+8000000000000000   = FF000080 E0000000 E0000000
U+123456789ABCDEF0123456789ABCDEF0
                     = FFAC1234 E56789AB ECDEF012 E3456789 EABCDEF0
```

## 10. Byte-order encoding schemes

10.1 The 8-bit forms are byte sequences: no byte order applies.

10.2 The 16- and 32-bit forms are sequences of code units. The schemes
UTF-G-16LE/BE, UTF-E-16LE/BE, UTF-∞-16LE/BE and the corresponding 32-bit
schemes serialize each unit in little/big endian. They follow the Unicode
conventions exactly.

10.3 In the absence of a BOM or higher-level protocol, the default byte order
for 16- and 32-bit schemes is big-endian, as for UTF-16/32.

10.4 A BOM (U+FEFF) is not an encoding signature for UCS-X. Text containing
code points beyond U+10FFFF SHOULD NOT rely on a BOM; use an external protocol
or an explicit identifier. U+FEFF keeps its Unicode meaning (ZERO WIDTH NO-BREAK
SPACE / BOM) inside the text.

10.5 Text in UTF-X-16/32 that contains only UCS-M characters is byte-identical
to the corresponding UTF-16/32 scheme, BOM conventions included.

## 11. UCS-M compatibility and interoperability

11.1 Compatibility requirements:

- Existing UCS-M content retains its character identities.
- UCS-X content restricted to UCS-M is valid conventional Unicode and SHOULD
  be emitted as plain UTF-8/16/32 when the receiver is not known to be
  UCS-X-aware.
- Extended code points never collide with UCS-M code points: the mapping is
  one-to-one and order-preserving over the whole space.
- Encoders and decoders MUST distinguish extended codes (sections 7-9).
- Invalid input MUST be handled predictably (section 14).

11.2 Full Unicode compatibility is NOT claimed merely because the UCS-M
range is preserved. UCS-X is a superset: a UCS-X string may contain values
that Unicode processes must reject. A process MUST NOT label a stream
containing code points > U+10FFFF as "UTF-8", "UTF-16", "UTF-32" or "Unicode".

11.3 The surrogate range is excluded everywhere. UTF-16's use of surrogate
code units is an internal mechanism of the form, not an extension of the
value space.

11.4 XML and other protocols: use an explicit encoding name (`X-UTF-E-8`
style) until/unless UCS-X names are registered. The original proposal's
advice is retained.

## 12. Conformance

12.1 A UCS-X process MUST conform to Unicode 18.0.0 for all UCS-M content,
with the exception that code points beyond U+10FFFF within its declared space
are legal.

12.2 A UCS-X process MUST declare:
- its character space or maxNUD;
- which encoding forms/schemes it supports;
- its behaviour on invalid input (section 14).

12.3 In the absence of such a declaration, no process may be assumed
UCS-X-compatible or assumed to support code points above U+10FFFF.

12.4 A process MUST NOT emit a code outside the receiver's declared space.
If the receiver's space is unknown, the sender SHOULD restrict output to
UCS-M.

12.5 Every well-formed code MUST be accepted; every ill-formed code MUST be
rejected. The decoders defined here satisfy section 7.5/8/9 validation.

12.6 A process MAY impose a maxNUD for UCS-∞. Values above the limit MUST be
rejected, never silently truncated.

12.7 Conformance of an encoder requires that it emit the unique shortest
code. Conformance of a decoder requires that it accept exactly those codes.

## 13. Error handling

13.1 Statuses (UCS-X API):

| Status | Meaning |
| --- | --- |
| `UCSX_OK` | Success |
| `UCSX_ERR_INVALID_ARGUMENT` | Null pointer or bad parameter |
| `UCSX_ERR_BUFFER_TOO_SMALL` | Destination capacity insufficient; required size reported where documented |
| `UCSX_ERR_INVALID_SEQUENCE` | Ill-formed code (bad structure, non-shortest, bad length storage, bad reserved bits) |
| `UCSX_ERR_INCOMPLETE_SEQUENCE` | Buffer ends inside a code |
| `UCSX_ERR_OUT_OF_RANGE` | Well-formed code outside the active space or above maxNUD |
| `UCSX_ERR_SURROGATE` | Value is a surrogate code point |
| `UCSX_ERR_OVERFLOW` | Value or size does not fit the target representation |
| `UCSX_ERR_ALLOCATION_FAILED` | Memory allocation failure |
| `UCSX_ERR_INTERNAL` | Unexpected internal/SDK failure |
| `UCSX_ERR_UNSUPPORTED` | Required SDK facility or normalization form is unavailable |
| `UCSX_ERR_NOT_FOUND` | No registered data (e.g. a named character sequence) for the query |
| `UCSX_ERR_POLICY_VIOLATION` | The operation would violate the UCS-X Stability Policy |

13.2 Decoders consume **zero** units on error and leave the output value
unchanged. `validate` reports the unit offset of the start of the offending
code.

13.3 A decoder MUST NOT consume a partial code on error, and MUST NOT continue
in the middle of a code. This mirrors Unicode's recommended practice for
maximal subpart handling and is required for safe streaming.

13.4 Replacement behaviour (U+FFFD) is a policy of the caller, not of the
codec. The Unicodoid adapter exposes `UNICODOID_POLICY_REPLACE` through the SDK
transcoding layer.

13.5 On a buffer that is too small, the encoder writes nothing and (where
documented) reports the required unit count.

## 14. Security considerations

14.1 Overlong encodings are a classic source of filter bypass. All decoders
reject them (section 6.2). Tests MUST include overlong forms for every form.

14.2 Reserved bits and non-minimal length storage are rejected, preventing
alternate encodings of the same value.

14.3 Ill-formed-code handling follows UTR #36's principle: an illegal
sequence must not include units that encode valid characters or are leading
units of valid characters. Section 13.2's zero-consumption rule and
validate-offset reporting satisfy this.

14.4 A UCS-X process SHOULD apply the same "stop / replace / replace-maximal-
subpart" strategies to extended values as to Unicode ones.

14.5 Extended code points have no case, script, normalization or confusable
data. Security algorithms (UTS #39) cannot classify them. Implementations
SHOULD treat them like private-use characters: display only after explicit
agreement, never assume they render, escape them when embedding in protocols.

14.6 Processes MUST NOT silently down-convert extended values to U+FFFD
without reporting the loss in contexts where data integrity matters.

14.7 Experimental status: UCS-X is not standardized. Do not deploy it where
unpredictability is hazardous without independent review.

## 15. Normalization and text processing

15.1 UCS-M content keeps full Unicode 18.0.0 normalization, segmentation and
property behaviour through the Unicodoid SDK.

15.2 Extended code points (> U+10FFFF) have no decomposition, combining
class, case mapping or script data. They are normalization-inert:
NFC/NFD/NFKC/NFKD leave them unchanged and they never interact with adjacent
characters for normalization.

15.3 Grapheme/word/line/sentence segmentation treats extended code points as
`Other` (like unassigned/private-use). This is a conservative default, not a
Unicode-conformant assignment claim.

15.4 Collation: extended code points sort after all assigned Unicode
characters, by code point, within the same class. Implementations SHOULD use
implicit weights analogous to UTS #10's unassigned/private-use handling.
UCS-X does not define a tailored collation.

15.5 Bidi: extended code points default to L (left-to-right), as do unassigned
code points without a Bidi property assignment. A full bidi specification for
UCS-X is future work.

15.6 Case: no case mapping is defined beyond UCS-M. Case-ignorable processing
MUST NOT invent mappings.

## 16. Implementation architecture on Unicodoid

16.1 Unicodoid is the SDK; UCS-X is an implementation built on it.

16.2 Layers:

```
UCS-X applications / CLI
        |
ucsx  (this project)          bigint, spaces, nine forms, conversion
        |  unicodoid_system_t interface
unicodoid (SDK)               system ops, codec, string, registry, transcode,
        |                     UCS-M UTF-8/16/32, Unicode 18 algorithms
Unicode 18.0.0 data and algorithms
```

16.3 `ucsx_uint`: arbitrary-precision nonnegative integer (32-bit limbs,
little-endian). Required for UCS-∞. Values ≤ 2^64 fit the SDK adapter.

16.4 Unicodoid systems: fifteen extended systems (G/E/∞ × 8-bit, 16LE, 16BE,
32LE, 32BE) implement `unicodoid_system_t`. UCS-M uses the SDK's own UTF
systems. The extended systems delegate their UCS-M encoding path to the SDK
systems so that base compatibility is guaranteed by code reuse, not by
copying.

16.5 Unicode profile: extended systems declare a partial profile mapping
0..10FFFF scalar values identically; extended values are unmappable. This
lets the SDK's Unicode algorithms process UCS-M content inside UCS-X strings
and makes transcoding to UTF-8/16/32 work for the compatible subset.

16.6 SDK adapter capacity: `unicodoid_char64_t` is 64 bits. UCS-G and UCS-E
fit exactly. UCS-∞ is exposed through the adapter for values ≤ 2^64 − 1;
larger values use the UCS-X API directly. This is an implementation limit,
not a UCS-∞ limit.

16.7 Endianness: the SDK system descriptors are per-scheme (LE/BE). Forms are
endianness-neutral and are implemented on arrays of 16/32-bit units.

16.8 The UCS-X library MUST NOT modify Unicodoid internals. It integrates
through public headers, the system operation table, the registry and the
Unicode profile mechanism.

## 17. Testing methodology

17.1 Boundary values: 0, 7F, 80, 7FF, 800, D7FF, D800 (invalid), DFFF
(invalid), E000, FFFF, 10000, 10FFFF, 110000, and every transition of every
form: 1FFFFF, 200000, 3FFFFFF, 4000000, 7FFFFFFF, 80000000, FFFFFFFF,
100000000, FFFFFFFFF, 1000000000, 7FFFFFFFFFFFFFFF, 8000000000000000,
7FFFFFFFFFFFFFFFFF, 800000000000000000, FFFFFFFFFFFFFFFFFF, plus
arbitrary-precision values.

17.2 Every example in the original proposal is an independent vector.

17.3 The original Perl converter is used as an independent oracle to generate
vectors (valid and invalid) that are checked into the test data. The C
implementation is never used to generate its own expected values.

17.4 Invalid vectors: truncations, bad trailing units, overlong forms,
surrogate codes, non-zero reserved bits, non-minimal length storage, values
beyond each space, values beyond maxNUD, and buffer edge cases.

17.5 Round-trip: encode → decode → compare for all forms and spaces, including
randomized values across every range.

17.6 UCS-M compatibility: for all sampled values ≤ U+10FFFF, the UTF-X code
equals the SDK UTF-8/16/32 code byte for byte.

17.7 SDK integration: registry lookup, codec API, string API, validate,
char_count, byte_count, and Unicode-profile transcoding.

17.8 Memory: every allocation failure path is checked; tests run under
sanitizers where available (ASan/UBSan with GCC/Clang).

## 18. Differences from the original UCS-X proposal

See `docs/DIFFERENCES.md` for the full list. Normative highlights:

1. The 13-byte UTF-∞-8 boundary is fixed at 2^71, matching the reference
   implementation; the original prose's "17 F's" limit is corrected.
2. Shortest-form canonicality is normative for every form, with a defined
   decoder check.
3. Reserved bits (UTF-E-8) and minimal length storage are normative.
4. UCS-∞ maxNUD semantics are exact, including the top-digit rule.
5. Forms and schemes are separated; LE/BE schemes are specified; BOM is not
   a UCS-X signature.
6. Decoder error consumption is defined (zero units).
7. Extended code points are declared normalization-inert and property-less.
8. Surrogates are excluded from every space as non-scalars, consistently with
   Unicode 18.
9. The assignment classes are named Extended_Private_Use and Reserved.
10. Arbitrary-precision conversion is implemented (the original had only
    Perl).

## 19. References

- Tom Bishop, Richard Cook. *The UCS-X Family of UCS Extensions (Draft
  Proposal)*. https://ucsx.org/ (main draft, UCS-G/E/∞, UTF-G/E/∞-8/16/32,
  rationale, Perl converter).
- The Unicode Consortium. *The Unicode Standard, Version 18.0.0*.
  https://www.unicode.org/versions/Unicode18.0.0/
- UAX #44, Unicode Character Database.
- UTR #17, Unicode Character Encoding Model.
- UTR #36 / UTS #39, Unicode Security Considerations / Mechanisms.
- UAX #15, Unicode Normalization Forms.
- UAX #29, Unicode Text Segmentation.
- RFC 2279 (original UTF-8), RFC 3629 (UTF-8).
- ISO/IEC 10646.
- Unicodoid SDK: https://github.com/nexustribarixa-redaamakrane/unicodoid
