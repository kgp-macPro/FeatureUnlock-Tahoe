# Screen T2 Implementation Comparison

| Release | Matcher | Compatibility model | Public role |
|---|---|---|---|
| 1.1.99 | one exact 25F84 context | fixed UUID/page/context | historical proof |
| 1.2.0 | three exact contexts | activates only on 25F71, 25F84, and 25G72 | conservative exact reference |
| 1.3.0 | first generic preflight | layout-tolerant design with defective split-cache invariant | obsolete; correctly failed closed |
| 1.3.1 | corrected generic preflight | Darwin-25 family design; three builds runtime validated | recommended |
| 2.2.0 | byte-identical 1.3.1 Screen plus isolated exact Sidecar research | Screen module generic; combined package and Sidecar path tested only on 25F84/MacPro7,1 | experts-only pre-release |

## Exact reference: FeatureUnlock 1.2.0

FeatureUnlock 1.2.0 contains exactly three immutable Screen contexts. It
independently counts original and replacement contexts for each applicable
descriptor. The same-UUID 25F71 and 25F84 records are disambiguated by exact
bytes, not by UUID, page, or offset. Every unlisted or ambiguous build fails
closed.

This implementation is deliberately not generic across macOS 26 builds.

## Generic recommendation: FeatureUnlock 1.3.1

FeatureUnlock 1.3.1 contains no build-specific Screen runtime context table.
It resolves the exact AirPlaySender image from validated dyld-cache metadata,
scans only that image, validates producer and consumer semantics and both
constructor targets, then authorizes one exact page mutation.

Its contract is Darwin 25 x86_64, not a fixed three-build list. It tolerates
layout-only movement only while the complete recognized semantics and cache
format remain unchanged. Runtime validation covers 25F71, 25F84, and 25G72;
future macOS 26.x builds are not automatically guaranteed.

## Why FeatureUnlock 1.3.0 is absent

The first generic implementation incorrectly required each split-cache
subheader `sharedRegionStart` to equal the main header start. Darwin 25 uses:

```text
subcacheStart = mainStart + cacheVMOffset
```

FeatureUnlock 1.3.1 performs the overflow-checked calculation and independently
requires both the subheader start and first mapping address to equal the
expected start. The defective intermediate version correctly failed closed
and is intentionally absent from the clean public history.

## Combined research: FeatureUnlock 2.2.0

The complete Screen preflight source is byte-identical to FeatureUnlock 1.3.1
and retains Screen diagnostic version 1.3.1. Overall bundle version 2.2.0
adds only the independently gated exact 25F84 Sidecar policy module.

The combined package was runtime tested only on macOS 26.5.2 / 25F84 with
MacPro7,1 identity on the documented X299 system. Screen Mirroring succeeded
before and after the Sidecar attempt. The Sidecar path reached local H.264
sender operation but the iPad remained black. This does not broaden the
combined-package claim to 25F71, 25G72, another identity, or working Sidecar.

The modules address separate histories and separate runtime boundaries.
Screen Mirroring had worked before its later regression and was restored by
the AirPlaySender selector correction. Sidecar had no working visible
baseline on this Hackintosh and remained black after its distinct
VideoProcessing policy mutation. Their combination was an independence and
cross-interference experiment, not evidence of a shared cause.

## Selection boundary

These implementations are not general replacements for ordinary upstream
FeatureUnlock. Systems that do not reproduce the documented outgoing
Apple-receiver Screen Mirroring black-screen failure should not download,
install, load, or use FeatureUnlock 1.3.1 or 1.2.0. FeatureUnlock 1.2.0 is
only the exact-build alternative for that same failure. FeatureUnlock 2.2.0
is a separate experts-only exception solely for the exact documented Sidecar
research scope; its independently gated components do not establish a
standalone `-cdfxsidecar`-only runtime result.
