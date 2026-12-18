# UCS-X CLDR layer changelog

## 1.0.0 - UCS-X revival (Unicode 18.0.0 baseline)

- Split the UTS #35 mirror into the nine CLDR parts used by the Unicodoid
  SDK: core, numbers, dates, collation, general, keyboards, message format,
  person names, supplemental.
- Each part is UCS-X-native: it operates on `ucsx_uint` character values,
  defines the behaviour of extended code points (beyond U+10FFFF), and
  delegates only the Unicode locale data itself to the SDK.
- Core adds the repertoire boundary with explicit reject / replace / drop
  policies and a UTF-8 / ASCII conversion layer.
- Numbers parses ASCII number syntax from UCS-X values and treats every other
  value (including extended code points) as text, not a number.
- Dates counts pattern fields over UCS-X values and rejects non-ASCII values
  in patterns.
- Collation orders UCS-X text with the UCS-X UTS #10 mirror, so extended code
  points receive implicit weights after all base characters.
- Keyboards and supplemental build ASCII identifiers from UCS-X values.
- Message format scans brace structure and classifies extended values as
  literal text outside placeholders and as an error inside one.
- No CLDR data is copied into this repository; the SDK supplies locale data.
