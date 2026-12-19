# UCS-X Stability Policy (UCXS-SP)

Status: normative policy of the UCS-X revival, version 1.0.0.
Reference baseline: Unicode 18.0.0. Not an official Unicode or ISO document.

This is the UCS-X analog of Unicode's Character Encoding Stability Policies,
adapted to UCS-X's four-space architecture. It is implemented executably by
`include/ucsx/ucsx_stability.h` and `src/ucsx_stability.c`.

UCS-X is an extension of Unicode, so its stability policy must be compatible
with Unicode's inside UCS-M, while making its own commitments about the
extended spaces, the nine transformation formats and the maxNUD conformance
limit.

## 1. Principles

### P1 - Numeric permanence

A code point's numeric value is its identity. Positions are never renumbered,
reordered, compressed or reused. UCS-X spaces are defined by numeric maxima,
so a position is meaningful forever.

### P2 - UCS-M identity

For every code point ≤ U+10FFFF, the character identity is Unicode's. UCS-X
never reassigns, renames, removes or shadows a UCS-M character. This is the
core compatibility objective of the whole project: extended Unicode must
contain Unicode unchanged.

### P3 - Assigned code points are permanent

Any code point assigned by Unicode or by UCS-X keeps its assignment forever.
A character is never moved, renamed, merged, deleted, or reused for a
different character. This is deliberately stricter than the SuperUnicode
`SUVMP` policy of the sibling project, which permits versioned mutations:
UCS-X chooses the Unicode-style stability model.

### P4 - Extended private use is permanent

The Extended_Private_Use class (most significant hexadecimal digit 1, E or F,
above U+10FFFF) is reserved for private use forever. No standards body may
assign a character inside it. Users and vendors may use those code points,
and their private meanings are not governed by UCS-X.

### P5 - Reserved code points may be assigned once

The Reserved class (every other digit above U+10FFFF) is a holding area for
future standards assignment. A reserved position may later be assigned (to
private use or by a standards organization), but an assigned position never
returns to reserved.

### P6 - No new noncharacters

No noncharacters are added beyond U+10FFFF. The 66 Unicode noncharacters keep
their Unicode status; an extended code point ending FFFE or FFFF is an
ordinary scalar value. (This preserves the original proposal's position.)

### P7 - Encoding forms are stable

A code that is well-formed for a value in a form stays well-formed, with the
same units. Existing leading/trailing unit structure is permanent. New forms
may be added only if they do not invalidate existing codes, and the nine
defined forms are never removed. The unique shortest form remains mandatory.

### P8 - Space maxima and maxNUD never shrink

U+10FFFF, U+7FFFFFFF, U+7FFFFFFFFFFFFFFF and the unboundedness of UCS-∞ are
fixed. A process's declared maxNUD may be dropped (0 = undeclared) or raised,
never lowered: 32 → 64 is allowed, 64 → 32 is not.

### P9 - Surrogates are forever excluded

U+D800..U+DFFF are never scalar values in any space or form.

### P10 - Ill-formed stays ill-formed

A code that was ill-formed is never reinterpreted as a different character.
Fixing a decoder bug may make a previously rejected code accepted, but no
previously valid code changes meaning.

### P11 - Implementation capacity is not space stability

No promise is made about how many digits a particular implementation can
process. The Unicodoid adapter's 64-bit value range, `size_t` buffer limits
and memory are implementation capacity. They may change without affecting the
character spaces.

## 2. Assignment classes

| Class | Meaning | Permanent |
| --- | --- | --- |
| `Unicode` | Assigned by Unicode, ≤ U+10FFFF | Yes |
| `Extended_Private_Use` | UCS-X private use | Yes |
| `Extended_Assigned` | Assigned by a standards body beyond UCS-M | Yes |
| `Reserved` | May be assigned later | Position only |
| `Surrogate` | Never a scalar value | Yes |

Permitted transitions:

```
Reserved            -> Reserved, Extended_Private_Use, Extended_Assigned
Extended_Private_Use-> Extended_Private_Use
Extended_Assigned   -> Extended_Assigned
Unicode             -> Unicode
Surrogate           -> Surrogate
```

Every other transition is a policy violation. `ucsx_stability_registry_assign`
records assignments in a registry and refuses violations with
`UCSX_ERR_POLICY_VIOLATION`.

## 3. Property stability levels

Following Unicode's vocabulary (Immutable, Stable, Provisional, Unstable,
Not Applicable):

| Property | Level |
| --- | --- |
| General_Category | Immutable |
| Canonical_Combining_Class | Immutable |
| Extended_Private_Use | Immutable |
| Noncharacter_Code_Point | Immutable |
| Assigned | Immutable |
| Script | Stable |
| Bidi_Class | Stable |
| East_Asian_Width | Stable |
| XID_Start / XID_Continue / ID_Start / ID_Continue | Stable |
| Default_Ignorable_Code_Point | Stable |
| Reserved | Provisional |

"Immutable" properties can never change. "Stable" properties change only by a
versioned data revision (a new Unicode release or a UCS-X errata), never by a
silent edit. "Provisional" values may be replaced by an assignment.

## 4. What is not promised

- That every Reserved code point will ever be assigned.
- Any particular future assignment of Reserved code points.
- Any particular implementation capacity, speed or memory use.
- That UCS-X will be adopted by Unicode or ISO. The policy is designed so
  that adoption would be compatible, not that it will happen.
- Private meanings of Extended_Private_Use code points; those belong to their
  users.

## 5. Relationship to Unicode's policy

Inside UCS-M, Unicode's policy governs, and UCS-X defers to it (P2). Beyond
U+10FFFF, Unicode's policy does not apply, and this UCS-X policy takes over
with its own space maxima, assignment classes and maxNUD rules. The two are
compatible by construction: UCS-X never overrides a Unicode decision in the
Unicode range.

## 6. Implementation

- `ucsx_stability_class_of` - assignment class of a value.
- `ucsx_stability_is_permanent` - permanence of that class.
- `ucsx_stability_level_of` - property stability level.
- `ucsx_stability_transition_allowed` - assignment transition rules.
- `ucsx_stability_max_nud_allows` - conformance-limit changes.
- `ucsx_stability_registry_*` - an assignment registry that enforces the
  policy.

Tests: `tests/test_ucsx_stability.c`.

## References

- The Unicode Consortium, *Unicode Character Encoding Stability Policies*,
  https://www.unicode.org/policies/stability_policy.html
- UCS-X specification, `docs/SPECIFICATION.md`
- Unicodoid SDK, https://github.com/nexustribarixa-redaamakrane/unicodoid
