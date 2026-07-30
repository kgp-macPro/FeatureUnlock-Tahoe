This is an independent FeatureUnlock-derived release and is not an official
Acidanthera release.

FeatureUnlock 1.3.1 is the recommended FeatureUnlock-Tahoe release. It is an
opt-in outgoing Screen Mirroring remedy intended only for affected Darwin-25
x86_64 Hackintosh systems. It corrects the later outgoing Screen Mirroring
regression described by this project. The historically separate Sidecar
black-screen condition is not corrected, and Sidecar research is absent.

It is designed for Darwin 25 / macOS 26 as a family rather than a fixed build
list and is runtime validated on:

- macOS 26.5 / 25F71;
- macOS 26.5.2 / 25F84;
- macOS 26.6 / 25G72.

Layout-only movement can remain compatible when the complete validated cache,
producer, consumer, constructor, route, and page-geometry contract is
unchanged. Compatibility is not guaranteed on every future macOS 26.x build.
Ambiguous targets, semantic changes, unsupported cache formats, unsafe page
geometry, or any other failed validation condition fail closed.

Systems that do not reproduce the documented outgoing Apple-receiver
black-screen failure should not download, install, load, or use this kext and
should not add `-cdfxscreen`.

Sidecar research is not included.

## Download

**[Download FeatureUnlock 1.3.1 — Generic Screen T2](https://github.com/kgp-macPro/FeatureUnlock-Tahoe/releases/download/screen-t2-generic-1.3.1/FeatureUnlock-1.3.1-Generic-Screen-T2.zip)**

Download the explicitly named prepared ZIP asset:

```text
FeatureUnlock-1.3.1-Generic-Screen-T2.zip
```

GitHub's automatically generated **Source code (zip)** and **Source code
(tar.gz)** archives are source snapshots, not the prepared
`FeatureUnlock.kext` package.

Final ZIP SHA-256:

```text
FINAL_ZIP_SHA256_TO_BE_INSERTED_AFTER_PUBLICATION_FINALIZATION
```

## Compatibility

- Darwin 25 / macOS 26, x86_64 only.
- Runtime validated on 25F71, 25F84, and 25G72.
- Intended only for affected Hackintosh systems exhibiting the documented
  outgoing Apple-receiver black-screen route.
- Not guaranteed on an untested future macOS 26.x build.
- The added Screen T2 extension has a support contract only on Darwin 25
  x86_64; it does not redefine preserved upstream FeatureUnlock behavior on
  other Darwin families.
- Sidecar research is absent.

## Required boot argument

```text
-cdfxscreen
```

Do not add `-cdfxsidecar`; that opt-in exists only in the separate 2.2.0
research pre-release.

## Installation

1. Download the prepared ZIP asset named above.
2. Verify its SHA-256 and inspect `README-FIRST.txt`.
3. Confirm that the package is FeatureUnlock 1.3.1, not another edition.
4. Install the unsigned `FeatureUnlock.kext` together with a compatible
   `Lilu.kext` using the normal OpenCore or equivalent kext-loading workflow.
5. Add `-cdfxscreen` only on an affected Darwin-25 x86_64 system.
6. Reboot and verify the documented FeatureUnlock diagnostic state before
   testing outgoing Screen Mirroring.

The kext is unsigned. A compatible Lilu is required. CryptexFixup 1.0.6 was
present in the validated test configuration for reproducibility, but it is
not a required FeatureUnlock-Tahoe dependency and is not part of the
AirPlaySender selector implementation.

## Validation environment

The retained validation platform used:

- ASUS WS X299 Sage/10G;
- Intel Core i9-7980XE;
- AMD Radeon VII 16 GB;
- 128 GB DDR4;
- MacPro7,1 SMBIOS identity;
- OpenCore 1.0.7;
- Broadcom BCM943602CDP;
- Lilu 1.7.2;
- CryptexFixup 1.0.6 as environment context;
- Apple TV 4K A2843 and MacBook Pro M1 Screen receivers;
- separate macOS system disks for 25F71, 25F84, and 25G72.

OCLP root patches appropriate to the test environment were present where
required.

The persistent black-screen result was also reproduced with both the
established OCLP amfipassbeta configuration and OCLP-Mod 3.1.9 where tested.
This is a bounded exclusion control, not a finding that either configuration
caused or corrected the later regression; see the tag-stable Incident History
linked below.

## Technical summary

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

Usage 42, `request_hw = 1`, payload 100, codec type 102, HEVC, and remote
bridgeOS selection are captured characteristics of the failed UDP
architecture. None is claimed as an individually proved root cause, and
FeatureUnlock-Tahoe does not patch or force those fields.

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

FeatureUnlock-Tahoe changes only the final AirPlaySender route selector:

```text
0F 95 C0 -> B0 00 90
```

It restores access to Apple's existing classic Screen route. It does not
replace Apple's Screen Mirroring implementation, capture, codec negotiation,
encoding, transport, receiver decoding, or presentation.

## Verification

Calculate the downloaded ZIP hash:

```sh
shasum -a 256 FeatureUnlock-1.3.1-Generic-Screen-T2.zip
```

Compare the downloaded ZIP hash with the final SHA-256 published above. After
extracting the archive, use the included `SHA256SUMS.txt` to verify the
individual package files. Inspect `README-FIRST.txt` before installation and
confirm that the selected package, version, tag, and intended use all match.

After boot, verify the documented Screen diagnostics show a validated cache
family, one original producer, zero replacements, one consumer, published
authorization, exact original-page match, applied mutation, successful
post-write verification, and no fail-closed reason.

## Documentation

- [Project README](https://github.com/kgp-macPro/FeatureUnlock-Tahoe/blob/screen-t2-generic-1.3.1/README.md)
- [Final technical report](https://github.com/kgp-macPro/FeatureUnlock-Tahoe/blob/screen-t2-generic-1.3.1/Documentation/Screen-Mirroring/FINAL-TECHNICAL-REPORT.md)
- [Screen test matrix](https://github.com/kgp-macPro/FeatureUnlock-Tahoe/blob/screen-t2-generic-1.3.1/Documentation/Screen-Mirroring/TEST-MATRIX.md)
- [Incident history and exclusions](https://github.com/kgp-macPro/FeatureUnlock-Tahoe/blob/screen-t2-generic-1.3.1/Documentation/Screen-Mirroring/INCIDENT-HISTORY-AND-EXCLUSIONS.md)
- [Building](https://github.com/kgp-macPro/FeatureUnlock-Tahoe/blob/screen-t2-generic-1.3.1/Documentation/BUILDING.md)

This project preserves upstream FeatureUnlock attribution and license. It is
maintained independently and is not endorsed by Acidanthera, OpenAI, Apple,
OCLP, or OpenIntelWireless.

## Other available editions

- [FeatureUnlock 1.2.0 — conservative exact reference](https://github.com/kgp-macPro/FeatureUnlock-Tahoe/releases/tag/screen-t2-exact-1.2.0)
- [FeatureUnlock 2.2.0 — experts-only unresolved Sidecar research pre-release](https://github.com/kgp-macPro/FeatureUnlock-Tahoe/releases/tag/sidecar-research-2.2.0-25F84)

FeatureUnlock 1.3.1 is the release recommended for normal use on affected
Darwin-25 x86_64 Hackintosh systems.
