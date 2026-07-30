This is an independent FeatureUnlock-derived release and is not an official
Acidanthera release.

FeatureUnlock 1.2.0 is the conservative exact-context Screen reference and an
alternative to the recommended generic FeatureUnlock 1.3.1 implementation.
It corrects the later outgoing Screen Mirroring regression described by this
project. The historically separate Sidecar black-screen condition is not
corrected, and Sidecar research is absent.

It is restricted to exactly:

- macOS 26.5 / 25F71;
- macOS 26.5.2 / 25F84;
- macOS 26.6 / 25G72.

It contains three exact AirPlaySender contexts and fails closed on every
unlisted build. It is not designed for arbitrary or future Darwin-25 layouts.

This release is only for an affected system reproducing the same documented
failure on exactly 25F71, 25F84, or 25G72. Unaffected systems should not
download, install, load, or use this exact-context reference.

Use `-cdfxscreen` only when this build-exact conservative implementation is
specifically preferred. FeatureUnlock 1.3.1 remains the recommended normal
release. Sidecar research is absent.

## Download

**[Download FeatureUnlock 1.2.0 — Exact Multi-Context Screen T2](https://github.com/kgp-macPro/FeatureUnlock-Tahoe/releases/download/screen-t2-exact-1.2.0/FeatureUnlock-1.2.0-Exact-Multi-Context.zip)**

Download the explicitly named prepared ZIP asset:

```text
FeatureUnlock-1.2.0-Exact-Multi-Context.zip
```

GitHub's automatically generated **Source code (zip)** and **Source code
(tar.gz)** archives are source snapshots, not the prepared
`FeatureUnlock.kext` package.

Final ZIP SHA-256:

```text
FINAL_ZIP_SHA256_TO_BE_INSERTED_AFTER_PUBLICATION_FINALIZATION
```

## Exact compatibility

FeatureUnlock 1.2.0 activates only when one of its three exact known
AirPlaySender contexts matches:

| macOS | Build | Result |
|---|---|---|
| macOS 26.5 | 25F71 | exact supported context |
| macOS 26.5.2 | 25F84 | exact supported context |
| macOS 26.6 | 25G72 | exact supported context |

Every other build, missing context, ambiguous match, duplicate, mixed
original/replacement state, identity mismatch, page mismatch, or failed
verification remains no-write and fail-closed.

## Required boot argument

```text
-cdfxscreen
```

Sidecar research and `-cdfxsidecar` are absent.

## Installation

1. Download the prepared ZIP asset named above.
2. Verify its SHA-256 and inspect `README-FIRST.txt`.
3. Confirm that the running macOS build is exactly 25F71, 25F84, or 25G72.
4. Install the unsigned `FeatureUnlock.kext` together with a compatible
   `Lilu.kext` using the normal OpenCore or equivalent kext-loading workflow.
5. Add `-cdfxscreen`.
6. Reboot and verify the documented diagnostics before testing outgoing
   Screen Mirroring.

A compatible Lilu is required. CryptexFixup 1.0.6 was present in the
validated environment, but it is not a mandatory FeatureUnlock-Tahoe
dependency. The kext is unsigned.

## Validation

The three exact contexts are statically and synthetically validated.
Visible functional Screen Mirroring was human-observed with FeatureUnlock
1.2.0 on 25F71, 25F84, and 25G72. Equivalent complete machine-readable 1.2.0
archives are not claimed for all three runs.

The authoritative platform used ASUS WS X299 Sage/10G, Intel Core
i9-7980XE, Radeon VII 16 GB, MacPro7,1 identity, OpenCore 1.0.7,
BCM943602CDP, Lilu 1.7.2, CryptexFixup 1.0.6 as environment context, and
separate macOS system disks.

The persistent black-screen result was also reproduced with both the
established OCLP amfipassbeta configuration and OCLP-Mod 3.1.9 where tested.
This is a bounded exclusion control, not a finding that either configuration
caused or corrected the later regression; see the tag-stable Incident History
in the corresponding source state.

## Exact versus generic implementation

FeatureUnlock 1.2.0 locates the selector through three complete known
contexts. It cannot authorize a new or moved layout until another exact
record is reviewed and added.

FeatureUnlock 1.3.1 instead performs bounded dyld-cache metadata resolution,
finds the exact AirPlaySender image, validates producer and consumer
semantics and both constructor routes, then publishes one immutable dynamic
authorization. That generic implementation is recommended for normal
affected-system use.

Both editions apply only:

```text
0F 95 C0 -> B0 00 90
```

The captured failing route was:

```text
APEndpointStreamScreenUDPCreate
  -> AVConference / Viceroy
  -> VideoProcessing usage 42
  -> request_hw = 1
  -> payload 100
  -> codec type 102
  -> HEVC
  -> remote bridgeOS/T2 encoder route
  -> VCPCompressionSessionCreate -18
  -> black receiver output
```

Those values describe the captured UDP architecture and are not claimed as
individually proved causes.

The restored route is:

```text
APEndpointStreamScreenCreate
  -> Apple's existing classic Screen architecture
  -> FigVirtualDisplayProcessor
  -> local H.264 / avc1 in the retained working proof
  -> VideoToolbox / AppleGVA / AMD encoder
  -> unbuffered TCP Screen-media transport
  -> receiver decoding and presentation
  -> visible functional output
```

FeatureUnlock-Tahoe changes only the final AirPlaySender selector. Apple
continues to provide the complete Screen Mirroring implementation.

## Verification

Calculate the downloaded ZIP hash:

```sh
shasum -a 256 FeatureUnlock-1.2.0-Exact-Multi-Context.zip
```

Compare the downloaded ZIP hash with the final SHA-256 published above. After
extracting the archive, use the included `SHA256SUMS.txt` to verify the
individual package files. Inspect `README-FIRST.txt`, confirm version 1.2.0,
and verify that the running build is one of the three exact supported builds
before installation.

After boot, verify the selected exact context, original/replacement counts,
page and selector placement, applied state, successful post-write
verification, and absence of a fail-closed reason.

## Documentation

- [Project README](https://github.com/kgp-macPro/FeatureUnlock-Tahoe/blob/screen-t2-exact-1.2.0/README.md)
- [Implementation comparison](https://github.com/kgp-macPro/FeatureUnlock-Tahoe/blob/screen-t2-exact-1.2.0/Documentation/Screen-Mirroring/IMPLEMENTATION-COMPARISON.md)
- [Screen test matrix](https://github.com/kgp-macPro/FeatureUnlock-Tahoe/blob/screen-t2-exact-1.2.0/Documentation/Screen-Mirroring/TEST-MATRIX.md)
- [Final technical report](https://github.com/kgp-macPro/FeatureUnlock-Tahoe/blob/screen-t2-exact-1.2.0/Documentation/Screen-Mirroring/FINAL-TECHNICAL-REPORT.md)
- [Building](https://github.com/kgp-macPro/FeatureUnlock-Tahoe/blob/screen-t2-exact-1.2.0/Documentation/BUILDING.md)

This project preserves upstream FeatureUnlock attribution and license. It is
maintained independently and is not endorsed by Acidanthera, OpenAI, Apple,
OCLP, or OpenIntelWireless.

## Recommended alternative

[FeatureUnlock 1.3.1 — Generic Screen T2 release page](https://github.com/kgp-macPro/FeatureUnlock-Tahoe/releases/tag/screen-t2-generic-1.3.1)

FeatureUnlock 1.2.0 is retained as a conservative exact-context reference.
FeatureUnlock 1.3.1 is recommended for normal affected-system use.
