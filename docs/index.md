# UCS-X Documentation

UCS-X is Extended Unicode, implemented on the Unicodoid SDK.

| Document | Contents |
| --- | --- |
| [SPECIFICATION.md](SPECIFICATION.md) | Modernized UCS-X specification: spaces, nine forms, conformance, security, architecture (Unicode 18.0.0 aligned) |
| [STABILITY-POLICY.md](STABILITY-POLICY.md) | UCS-X Stability Policy (UCXS-SP): the UCS-X analog of Unicode's stability policy |
| [FONT-INTEROPERABILITY.md](FONT-INTEROPERABILITY.md) | Font interoperability profile: UCXS table, extended cmap 12/13, sidecar mapping, comparison with SUF |
| [PORTABILITY.md](PORTABILITY.md) | Kernel/OS independence: dependencies, pluggable allocator, freestanding recipe |
| [ASSESSMENT.md](ASSESSMENT.md) | Technical assessment of the original 2007-2012 proposal: strengths, defects, outdated assumptions |
| [INTEGRATION.md](INTEGRATION.md) | Unicodoid integration architecture: layering, fifteen systems, profiles, transcoding |
| [UNICODE-MIRROR.md](UNICODE-MIRROR.md) | Disposition of every Unicode technical report covered by the SDK, mirrored in UCS-X |
| [DIFFERENCES.md](DIFFERENCES.md) | Original proposal vs. modernized revival, item by item with reasons |
| [TESTING.md](TESTING.md) | Test methodology, suites, oracle generation, sanitizer and differential results |

The public C headers are under `include/ucsx/`:

- `ucsx_types.h` - status codes and fundamental constants
- `ucsx_alloc.h` - pluggable allocator for kernel/freestanding builds
- `ucsx_uint.h` - arbitrary-precision values for UCS-∞
- `ucsx_space.h` - UCS-M / UCS-G / UCS-E / UCS-∞ models
- `ucsx_stability.h` - the UCS-X Stability Policy (UCXS-SP)
- `ucsx_codec.h` - encode/decode/validate across the nine forms
- `ucsx_convert.h` - U+ notation, form conversion, byte-order helpers
- `ucsx_font.h` - font interoperability profile (UCXS table, cmap, sidecar)
- `ucsx_reports.h` - UCS-X views of the repertoire-bound Unicode reports
- `ucsx_icux.h` - ICU-X: XUIC services bound to the UCS-X systems
- `ucsx_systems.h` - the fifteen Unicodoid encoding systems
- `ucsx.h` - umbrella header
