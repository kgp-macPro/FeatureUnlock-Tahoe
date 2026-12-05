# FeatureUnlock-Tahoe

Screen Mirroring correction for affected **macOS Tahoe and Golden Gate** x86_64 systems. The established repository name and URL remain unchanged.

**Use the Screen route correction only if outgoing Screen Mirroring from the Hackintosh to an Apple device connects but the Apple receiver stays black.** Systems whose outgoing Screen Mirroring already displays an image do not need this correction or its `-cdfxscreen` boot argument.

[![CI](https://github.com/kgp-macPro/FeatureUnlock-Tahoe/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/kgp-macPro/FeatureUnlock-Tahoe/actions/workflows/ci.yml)

> This is an independent FeatureUnlock-derived project and is not an official
> Acidanthera release.

## Golden Gate breakthrough — 5 December 2026

The new [FeatureUnlock 2.3.1 Golden Gate Screen release](RELEASE_NOTES/FeatureUnlock-2.3.1-GOLDEN-GATE-SCREEN.md)
restores visible outgoing Screen Mirroring from our [HAO-X299 macOS 27 Golden
Gate project](https://github.com/kgp-macPro/HAO-X299) to a MacBook Pro M1.
On the physical X299, the feature was confirmed on build **26B131**: the
`-cdfxscreen` path was applied and verified after boot, and the MacBook Pro
displayed the Hackintosh desktop. We also tested the reverse direction, from
the MacBook Pro to the X299. The reverse test demonstrates that the X299 can
receive a visible image; it is not evidence that the sender-side patch is
needed in that direction.

<a href="Documentation/Images/FeatureUnlock-Golden-Gate-Hack-to-MacBook-Pro.jpg"><img src="Documentation/Images/FeatureUnlock-Golden-Gate-Hack-to-MacBook-Pro.jpg" width="720" alt="Golden Gate X299 desktop visibly mirrored to the MacBook Pro M1; About This Hack open"></a>

*Golden Gate X299 → MacBook Pro M1: the previously black receiver now shows the desktop.*

<a href="Documentation/Images/FeatureUnlock-Golden-Gate-MacBook-Pro-to-Hack.jpg"><img src="Documentation/Images/FeatureUnlock-Golden-Gate-MacBook-Pro-to-Hack.jpg" width="720" alt="MacBook Pro desktop visibly mirrored to the X299 display; About This Hack open"></a>

*MacBook Pro M1 → X299: the reverse direction also displays an image.*

The released kext contains the **same 2.3.1 binary** used in the
successful physical test. It adds a separate, opt-in Darwin 27 x86_64 Screen
route preflight. It changes only the validated selector bytes after checking
the live AirPlaySender producer, consumer, constructor, cache page and exact
target. A mismatch fails closed. It has no exact Golden Gate build allowlist;
future builds still need their own runtime validation. On Golden Gate, the
legacy feature patches and Sidecar research path stay inactive.

The existing Darwin 25 Tahoe Screen and optional Sidecar research paths remain
in the kext. This new combined binary has not yet been regression tested on
Tahoe. An intermittent Tahoe connection with a black receiver remains under
investigation; this release does not claim to resolve it. The recommended
Tahoe Screen-only release remains **1.3.1**.

**Download:** [FeatureUnlock 2.3.1 — Golden Gate Screen Mirroring](https://github.com/kgp-macPro/FeatureUnlock-Tahoe/releases/tag/golden-gate-screen-2.3.1)
— latest release for affected x86_64 systems, with `-cdfxscreen`. The project
retains [FeatureUnlock 1.3.1](https://github.com/kgp-macPro/FeatureUnlock-Tahoe/releases/tag/screen-t2-generic-1.3.1)
as the recommended Tahoe Screen-only release.

## Tahoe background and existing releases

![Earlier Tahoe Screen Mirroring result from the X299 Hackintosh to a MacBook Pro M1 receiver](Documentation/Images/FeatureUnlock-Tahoe-Screen-Mirroring-X299-to-MacBook-Pro-M1.jpg)

FeatureUnlock-Tahoe is an opt-in Darwin 25 x86_64 remedy for affected
Hackintosh systems where outgoing Screen Mirroring to Apple receivers selects
Apple's UDP/T2-dependent Screen route and produces black receiver output.
For normal Screen Mirroring use, systems that do not reproduce the documented
outgoing Apple-receiver black-screen failure should not download, install,
load, or use FeatureUnlock 1.3.1 or 1.2.0. The earlier 2.2.0 and 2.3.1
Sidecar research releases are separate experts-only exceptions intended solely
for their documented Tahoe research scopes.

## Why this project exists

Outgoing Screen Mirroring had previously worked on the same test system. The
black-screen failure appeared unexpectedly during a later
AX210/AirportItlwm/AWDL and OCLP investigation, then persisted after returning
to the established Broadcom/OCLP configuration and across multiple independent
Tahoe installations. No causal claim is made against those components. The
original trigger remains unknown.

The same black-screen result was reproduced with both the established OCLP
amfipassbeta configuration and OCLP-Mod 3.1.9, so the persistent failure was
not confined to one OCLP-derived patcher or AMFI-handling variant. This
exclusion does not identify the original trigger or prove that OCLP was
unrelated to the earlier transition.

The investigation ultimately isolated a reproducible AirPlaySender
route-selection boundary and restored Apple's existing native classic Screen
path. FeatureUnlock-Tahoe does not replace Apple's Screen Mirroring stack.
Systems without the documented Screen failure should not install or load
FeatureUnlock 1.3.1 or 1.2.0 and should not add `-cdfxscreen`. FeatureUnlock
2.2.0 and the earlier 2.3.1 Sidecar release are separate experts-only research
exceptions for their documented Tahoe scopes, not general upstream
replacements or Sidecar fixes.

The full chronology and control matrix are in
[Incident History and Exclusions](Documentation/Screen-Mirroring/INCIDENT-HISTORY-AND-EXCLUSIONS.md).

## Upstream attribution

This repository retains the official
[FeatureUnlock](https://github.com/acidanthera/FeatureUnlock) history, license,
and ordinary plugin behavior. The Tahoe work is maintained independently and
is not endorsed by Acidanthera.

See [Upstream and License](Documentation/UPSTREAM-AND-LICENSE.md).

## Release status

**How the versions relate:** 1.3.1 contains the Tahoe Screen fix. The 2.2.0
and original 2.3.1 research releases retain that Screen fix and add optional
Tahoe Sidecar experiments; neither produces visible Sidecar video. The latest
**2.3.1 Golden Gate Screen release** starts from the 2.3.1 research source
and adds the Golden Gate Screen correction. The Tahoe Sidecar research path
remains in the kext as an experimental basis for interested developers. It
has not produced visible video under Tahoe and is **not enabled or supported
under Golden Gate**. The two 2.3.1 downloads have distinct release tags and
archive names; the latest kext retains its embedded version `2.3.1` because
its binary is exactly the one tested on the physical X299.

| Release | Status | Implementation | Compatibility model | Boot arguments |
|---|---|---|---|---|
| **FeatureUnlock 1.3.1** | **Recommended Tahoe Screen-only** | Generic Darwin-25 Screen T2 route restoration | Designed for Darwin 25 as a family; runtime validated on macOS 26.5 / 25F71, macOS 26.5.2 / 25F84, and macOS 26.6 / 25G72 | `-cdfxscreen` |
| **FeatureUnlock 1.2.0** | **Conservative exact reference** | Three exact Screen T2 contexts | Activates only on 25F71, 25F84, and 25G72 | `-cdfxscreen` |
| **FeatureUnlock 2.2.0** | **Pre-release / experts only** | Generic 1.3.1 Screen T2 plus optional exact Sidecar research | Combined package tested only under 25F84 with MacPro7,1 identity; Sidecar output remains black | `-cdfxscreen` and optionally `-cdfxsidecar` |
| **FeatureUnlock 2.3.1 Sidecar Research** | **Earlier research release / developers only** | Tahoe Screen fix plus generic fail-closed Darwin-25 Sidecar research preflight | Runtime validated on 25F71, 25F84, and 25G72; stable Sidecar connection with black video; not a Sidecar fix | `-cdfxscreen` and optionally `-cdfxsidecar` |
| **FeatureUnlock 2.3.1 — Golden Gate Screen** | **Latest / physical X299 test** | Tahoe Screen and experimental Sidecar research retained; Darwin-27 Screen fix added | Visible X299 → MacBook Pro Screen Mirroring on 26B131; reverse direction also observed; other Golden Gate builds and Tahoe use of this binary unverified | On Golden Gate, use only `-cdfxscreen` for this correction; do not enable `-cdfxsidecar` |

## Downloads

| Release | Intended use | Direct download |
|---|---|---|
| **FeatureUnlock 1.3.1** | Recommended generic Screen Mirroring remedy for affected Darwin-25 x86_64 systems | **[Download FeatureUnlock 1.3.1](https://github.com/kgp-macPro/FeatureUnlock-Tahoe/releases/download/screen-t2-generic-1.3.1/FeatureUnlock-1.3.1-Generic-Screen-T2.zip)** |
| **FeatureUnlock 1.2.0** | Conservative exact-build reference for 25F71, 25F84, and 25G72 | [Download FeatureUnlock 1.2.0](https://github.com/kgp-macPro/FeatureUnlock-Tahoe/releases/download/screen-t2-exact-1.2.0/FeatureUnlock-1.2.0-Exact-Multi-Context.zip) |
| **FeatureUnlock 2.2.0** | Experts-only 25F84/MacPro7,1 Sidecar research pre-release | [Download FeatureUnlock 2.2.0 Research](https://github.com/kgp-macPro/FeatureUnlock-Tahoe/releases/download/sidecar-research-2.2.0-25F84/FeatureUnlock-2.2.0-Sidecar-Research-25F84-EXPERTS-ONLY.zip) |
| **FeatureUnlock 2.3.1 Sidecar Research** | Earlier experts-only generic Darwin-25 Sidecar research release; stable connection with black video; not a Sidecar fix | [Download FeatureUnlock 2.3.1 Research](https://github.com/kgp-macPro/FeatureUnlock-Tahoe/releases/download/sidecar-research-2.3.1-darwin25/FeatureUnlock-2.3.1-Generic-Sidecar-Research-Darwin25-EXPERTS-ONLY.zip) |
| **FeatureUnlock 2.3.1 — Golden Gate Screen** | Physical Golden Gate Screen Mirroring result on X299; Tahoe Sidecar research path retained but inactive on Golden Gate; other systems require validation | **[Download Golden Gate Screen release](https://github.com/kgp-macPro/FeatureUnlock-Tahoe/releases/download/golden-gate-screen-2.3.1/FeatureUnlock-2.3.1-GoldenGate-Screen.zip)** |

If the documented outgoing Screen Mirroring failure is not present, do not
download a Screen correction. The earlier 2.2.0 and 2.3.1 Sidecar research
releases should be considered only by experienced developers matching their
respective documented Tahoe research scopes.

- FeatureUnlock 1.3.1 is recommended only for an affected Darwin-25 x86_64
  system that reproduces the documented outgoing Apple-receiver black-screen
  failure.
- FeatureUnlock 1.2.0 is an optional conservative exact-build reference for
  the same documented failure.
- FeatureUnlock 2.2.0 is an unresolved research preview and is not a Sidecar
  fix.
- The earlier 2.3.1 Sidecar research release is an unresolved developers-only
  experiment and is not a Sidecar fix. The latest 2.3.1 release adds a tested
  Golden Gate Screen correction; it does not add Golden Gate Sidecar support.
- Each link downloads the prepared `FeatureUnlock.kext` release package
  directly.
- No branch or tag selection is required.
- GitHub's automatically generated **Source code** ZIP and tar.gz archives
  are not the prepared `FeatureUnlock.kext` packages.
- Download the explicitly named FeatureUnlock ZIP asset for the intended
  release.

### Which release should I use?

- Use FeatureUnlock 1.3.1 for the normal affected-system Screen Mirroring
  remedy only when the documented outgoing Apple-receiver black-screen
  failure is present. It is the recommended implementation and dynamically
  resolves the validated AirPlaySender structures within the Darwin-25
  family.
- Use FeatureUnlock 1.2.0 only when the conservative build-exact
  implementation is specifically preferred for that same documented failure.
  It supports only 25F71, 25F84, and 25G72; unknown builds fail closed.
- Use FeatureUnlock 2.2.0 only for expert investigation of the unresolved
  25F84 MacPro7,1 Sidecar sender path. Its Screen component corresponds to
  1.3.1, but the combined package was tested only in the documented 25F84
  environment and its optional Sidecar component is not a functional fix.
- FeatureUnlock 2.2.0 is the historical exact-build research exception to the
  Screen-failure requirement. Its two components are independently gated, but
  the retained combined runtime evidence used both `-cdfxscreen` and
  `-cdfxsidecar`; it does not establish a standalone `-cdfxsidecar`-only
  runtime validation.
- The earlier FeatureUnlock 2.3.1 Sidecar research release is the developer
  research option for the generic Darwin-25 Sidecar preflight. It is not a
  Sidecar fix and must remain within its documented expert scope.
- Use the latest FeatureUnlock 2.3.1 Golden Gate Screen release with
  `-cdfxscreen` only if the affected Hackintosh connects to an Apple receiver
  that remains black. On Golden Gate, do not add `-cdfxsidecar` or treat the
  retained Tahoe experiment as a supported feature.
- If neither the documented Screen failure nor a documented Sidecar research
  scope applies, download none of these packages.

## Supported contract

FeatureUnlock 1.3.1 is gated to Darwin 25 x86_64 and requires
`-cdfxscreen`. It can tolerate layout-only movement, including image UUID,
subcache, function, page, offset, rel32, and RIP-relative displacement
changes, only while the complete validated producer, consumer, constructor,
route, page-geometry, and cache-format contract remains unchanged.

It is runtime validated on 25F71, 25F84, and 25G72. This is not a guarantee
for every future macOS 26.x build. Semantic changes, ambiguous matches,
unsupported cache formats, unsafe page geometry, short reads, arithmetic
errors, or target arrival before authorization fail closed.

FeatureUnlock 1.2.0 has a narrower contract: it contains exactly three
build-specific Screen contexts and activates only on 25F71, 25F84, or 25G72.

The Screen module contained in FeatureUnlock 2.2.0 is byte-identical in source
to the generic 1.3.1 Screen implementation. The optional Sidecar component
and the validated combined-package scope are exact to 25F84 and the documented
MacPro7,1-identity test system. No combined-package claim is made for 25F71,
25G72, or another SMBIOS identity.

The earlier 2.3.1 Sidecar research release retains the generic Screen 1.3.1
component and uses the generic fail-closed Darwin-25 Sidecar semantic
preflight. Runtime validation
covered 25F71, 25F84, and 25G72, but future Darwin-25 builds remain
independent fail-closed compatibility tests; the stable Sidecar connections
did not produce visible video.

The historical 1.3.1, 2.2.0 and 2.3.1 Screen and Sidecar releases have a
support contract only on Darwin 25 x86_64. The new Golden Gate release adds a
separate Darwin 27 x86_64 Screen path, physically validated on 26B131. This
project does not extend or redefine the compatibility claims of ordinary
upstream FeatureUnlock behavior on other Darwin families.

## Validation environment

The authoritative validation platform was:

- ASUS WS X299 Sage/10G motherboard;
- Intel Core i9-7980XE;
- AMD Radeon VII 16 GB;
- 128 GB DDR4;
- MacPro7,1 SMBIOS identity;
- OpenCore 1.0.7;
- Broadcom BCM943602CDP Wi-Fi/Bluetooth;
- Lilu 1.7.2;
- CryptexFixup 1.0.6;
- Apple TV 4K A2843 and MacBook Pro M1 Screen Mirroring receivers;
- iPad Pro M4 Sidecar research receiver;
- separate macOS system disks for the tested installations;
- final Screen validation on macOS 26.5 / 25F71, macOS 26.5.2 / 25F84, and
  macOS 26.6 / 25G72.

OCLP root patches appropriate to the test environment were present where
required. CryptexFixup 1.0.6 was part of the validated system configuration
and is documented for reproducibility; it is not declared as a required
FeatureUnlock-Tahoe dependency and is not part of the Screen route-selector
implementation.

## Boot arguments

- `-cdfxscreen` requests the Screen route-selector correction.
- In the Golden Gate release, the same `-cdfxscreen` argument selects the
  separate Darwin 27 Screen route preflight; without it, the Golden Gate path
  remains inert.
- On Golden Gate, `-cdfxscreen` is the only FeatureUnlock-specific boot
  argument validated for this release. Do not enable `-cdfxsidecar` there.
- `-cdfxsidecar` exists only in the FeatureUnlock 2.2.0 and 2.3.1 research
  tracks. It requests the exact 25F84 policy in 2.2.0 and the generic
  fail-closed Darwin-25 semantic preflight in 2.3.1.

The arguments and diagnostic state are independent. Do not use
`-cdfxsidecar` with FeatureUnlock 1.3.1. Never enable the Sidecar research
policy on a genuine Apple MacPro7,1. FeatureUnlock 2.2.0 uses the exact
documented 25F84 Sidecar research contract; FeatureUnlock 2.3.1 uses the
generic fail-closed Darwin-25 Sidecar research contract runtime-validated on
25F71, 25F84, and 25G72. Both implementations retain independent component
gating. The retained Screen A -> Sidecar -> Screen B runtime evidence used
both `-cdfxscreen` and `-cdfxsidecar`; standalone `-cdfxsidecar`-only runtime
validation is not claimed.

## Installation summary

For normal Screen Mirroring use, do not install FeatureUnlock 1.3.1 or 1.2.0
unless the documented outgoing Apple-receiver failure is present.
The earlier FeatureUnlock 2.2.0 and 2.3.1 Sidecar releases are separate
experts-only exceptions solely for their documented Tahoe research scopes.

1. Use the `FeatureUnlock.kext` from the release matching the intended
   implementation and install it together with a compatible `Lilu.kext`.
2. Add the kext to the bootloader configuration using the normal OpenCore or
   equivalent kext-loading workflow.
3. Add `-cdfxscreen` on an affected x86_64 system covered by the chosen
   release: Darwin 25 for the Tahoe releases, or the Golden Gate release for
   the tested Darwin 27 Screen path.
4. Reboot and verify the documented FeatureUnlock diagnostic state before
   testing outgoing Screen Mirroring.

Do not use `-cdfxsidecar` with the recommended 1.3.1 release. The argument is
available only in the 2.2.0 and 2.3.1 research tracks. Never enable the
Sidecar research policy on a genuine Apple MacPro7,1.

## What the Screen patch does

The recovered AirPlaySender producer ends the decisive path with:

```text
test rax, rax
setne al
```

Its Boolean is stored at endpoint offset `+0x111`. The consumer interprets
the field as:

```text
nonzero -> APEndpointStreamScreenUDPCreate
zero    -> APEndpointStreamScreenCreate
```

The sole mutation is:

```text
0F 95 C0        setne al
    ->
B0 00 90        mov al, 0
                nop
```

It preserves instruction length and Apple's common control flow while forcing
the final selector to zero. FeatureUnlock-Tahoe intervenes before the failed
UDP/AVConference/bridgeOS encoder architecture is entered.

## Failing and restored runtime paths

The captured failing Apple-receiver Screen architecture was:

```text
AirPlaySender
  -> APEndpointStreamScreenUDPCreate
  -> AVConference / Viceroy
  -> VideoProcessing
  -> usage 42
  -> request_hw = 1
  -> payload 100
  -> codec type 102
  -> HEVC
  -> remote bridgeOS/T2 encoder path
  -> no usable expected bridgeOS/type-3 device
  -> VCPCompressionSessionCreate returns -18
  -> no usable encoded video pipeline
  -> receiver connection may exist, but visible output remains black
```

Usage 42, `request_hw = 1`, payload 100, codec type 102, HEVC, and remote
bridgeOS/T2 selection are characteristics of that captured architecture. The
evidence does not prove that any one value in isolation caused the failure.
Payload type and codec type are distinct fields. FeatureUnlock-Tahoe does not
patch or force any of them.

The restored route was:

```text
AirPlaySender
  -> APEndpointStreamScreenCreate
  -> Apple's existing classic Screen architecture
  -> FigVirtualDisplayProcessor
  -> native codec-capability evaluation
  -> local H.264 / avc1 encoding in the retained working proof
  -> VideoToolbox / AppleGVA / AMD encoder
  -> unbuffered TCP Screen media transport
  -> receiver decoding and presentation
  -> visible functional Screen Mirroring
```

FeatureUnlock-Tahoe does not implement or replace Screen Capture,
AirPlaySender, FigVirtualDisplayProcessor, VideoToolbox, AppleGVA, the AMD
encoder, codec negotiation, packetization, TCP transport, receiver
negotiation, receiver decoding, frame composition, or display presentation.
Apple supplies the complete Screen Mirroring implementation; this project
restores access to Apple's existing classic Screen route.

## Fail-closed safety

FeatureUnlock 1.3.1 performs bounded, read-only cache preflight before
publishing one immutable exact vnode/page/offset authorization. It requires:

- one exact AirPlaySender image;
- one original producer and zero replacements;
- one consumer with the endpoint `+0x111` witness;
- exact UDP and classic constructor targets and route meaning;
- safe page-contained geometry;
- an exact observed native window at the authorized page.

Apple's original page validator runs first. The callback performs no file
access, cache parsing, allocation, logging, lock, wait, or unbounded search.
It writes only `B0 00 90`, verifies the complete expected replacement window,
and restores the original selector on verification failure. Ambiguous,
unsupported, late, or malformed states do not authorize a write.

FeatureUnlock 1.2.0 applies equivalent mutation and verification rules only to
its three exact known contexts.

## Sidecar research warning

**RESEARCH PREVIEW FOR EXPERIENCED DEVELOPERS ONLY. THIS IS NOT A SIDECAR
FIX.**

The Sidecar black-screen condition did not arise with the later Screen
Mirroring incident. Sidecar had no previously working visible baseline on
this Hackintosh and had remained black from the beginning of Sidecar testing.
The two investigations are historically separate. They are discussed
together only because they expose related Apple display-transmission,
bridgeOS/T2-routing, encoder-policy, and receiver-feedback boundaries.

### Where the Sidecar research patch intervenes

The Sidecar research mutation does not patch `SidecarDisplayAgent`, RTP
transport, codec negotiation, or the iPad receiver. It operates earlier in a
shared platform-policy helper inside Apple's `VideoProcessing` framework,
used by both:

- `_VCPCodecCopyProperties`
- `_VCPCompressionSessionCreate`

For the MacPro7,1 identity, Apple's native helper takes an immediate-true
branch and returns the remote / T2-dependent `BridgeEncode` policy as enabled:

```text
MacPro7,1 identity match
  -> immediate-true branch
  -> remote / T2-dependent BridgeEncode policy enabled
  -> callers enter the expected bridge-co-processor path
```

FeatureUnlock 2.2.0 and 2.3.1 neutralize only that immediate-true branch:

```text
74 37
  ->
90 90
```

Execution then falls through to Apple's existing native policy logic:

```text
MacPro7,1 identity match
  -> immediate-true branch neutralized
  -> com.apple.VideoProcessing / BridgeEncode preference check
  -> Apple's native type-3 remote-device probe
  -> no usable bridge co-processor
  -> native local / false policy result
```

The mutation does not force H.264, payload type, codec type, usage,
`request_hw`, encoder backend, or media format.

FeatureUnlock 2.2.0 locates this policy branch only in the exact documented
25F84 layout. FeatureUnlock 2.3.1 locates and authorizes the same two-byte
mutation through a generic, semantic, fail-closed Darwin-25 preflight.

FeatureUnlock 2.2.0 adds an optional exact 25F84 VideoProcessing policy
experiment for a MacPro7,1-identity Hackintosh without the expected
T2/bridgeOS device. The mutation affects a shared VideoProcessing policy
helper and is not intrinsically Sidecar-only. Do not enable it on a genuine
Apple MacPro7,1.

In the retained 25F84 single-boot test, with both `-cdfxscreen` and
`-cdfxsidecar` active:

1. the exact Sidecar policy mutation applied and was post-write verified;
2. Screen Mirroring A produced visible functional output;
3. Sidecar reached payload 123, codec type 100, H.264, local
   `VTEncoderXPCService`, RTP setup, limited FIR feedback, then RTCP timeout,
   error `-401`, and black iPad output;
4. Screen Mirroring B again produced visible functional output.

No Screen/Sidecar cross-interference was observed in that captured sequence.
The claim is limited to one 25F84 boot on the documented system. The Sidecar
sender path advanced beyond the earlier remote bridgeOS/VCP `-18` boundary,
but functional Sidecar output was not achieved and the receiver/RTCP/
presentation boundary remains unresolved.

### Earlier FeatureUnlock 2.3.1 Tahoe Sidecar research release

The earlier 2.3.1 research release combines the existing generic Screen T2
1.3.1 implementation with a generic, fail-closed Darwin 25 Sidecar research
preflight. Its parser, semantic locator, authorization, mutation, and
post-write verification were runtime-validated on macOS 26.5 / 25F71,
macOS 26.5.2 / 25F84, and macOS 26.6 / 25G72.

On all three tested builds, Screen Mirroring remained functional before and
after the Sidecar session. Sidecar established a stable connection to the
tested iPad, but visible Sidecar video remained black. This research release is
therefore not a Sidecar fix; it is intended only for developers and
controlled research.

Users who require only the documented Screen Mirroring correction should
continue to use FeatureUnlock 1.3.1. FeatureUnlock 2.2.0 remains available as
the historical exact-25F84 Sidecar research implementation and runtime
reference, while the earlier 2.3.1 Sidecar release provides the generic
experimental basis for interested developers.

Future Darwin 25 builds remain independent fail-closed compatibility tests.
The Sidecar research path must not be used on genuine Apple MacPro7,1
hardware. See the [2.3.1 implementation report](Documentation/Sidecar/FEATUREUNLOCK_2.3.1_GENERIC_DARWIN25_SIDECAR_RESEARCH_IMPLEMENTATION_AND_BUILD_REPORT.md)
and [three-build runtime conclusion](Documentation/Sidecar/FEATUREUNLOCK_2.3.1_25F71_25F84_25G72_THREE_BUILD_RUNTIME_VALIDATION_AND_CONCLUSION.md).

Read [Sidecar Research Status](Documentation/Sidecar/RESEARCH-STATUS.md) and
[Expert Warning](Documentation/Sidecar/EXPERT-WARNING.md) before considering
that experts-only research release or branch.

## Working Sidecar reference logs requested

The unresolved Sidecar research would benefit from a functioning reference
capture from a genuine Intel Mac without an Apple T2 Security Chip. The
highest-value comparison is a working local H.264 / payload-123 path on
macOS 26.5.2 / 25F84; other exactly identified macOS 26 builds remain useful.
FeatureUnlock-Tahoe and `-cdfxsidecar` must not be loaded, and the reference
must produce actual visible Sidecar output.

The purpose is to compare a healthy sender/receiver-feedback sequence with the
earlier 2.3.1 generic research state, which validates the production parser,
semantic locator, authorization, mutation, and post-write verification on
25F71, 25F84, and 25G72 but still produces black Sidecar video. Historical
2.2.0 evidence separately reached the local H.264 / payload-123 / codec-100 /
`VTEncoderXPCService` / RTP / FIR / RTCP-timeout / `-401` boundary. A
reference may narrow the sender-format, encoder-backend, or RTCP boundary; it
does not guarantee a fix and Mac-side logs may not expose exact SPS/PPS,
decoder creation, or final presentation state.

**Privacy warning:** do not publicly upload a complete sysdiagnose, a complete
unfiltered log archive, an unreviewed collector output directory, serial
numbers, Apple ID or account identifiers, hardware UUIDs, personal device
names, SSIDs, IP or MAC addresses, other network identifiers, or other private
data.

See
[Working Non-T2 Sidecar Reference Log Request](Documentation/Sidecar/WORKING-NON-T2-REFERENCE-LOG-REQUEST.md)
for eligibility, a one-session protocol, safe collector use, and submission
requirements.

## Test matrix

| Release | 25F71 | 25F84 | 25G72 |
|---|---|---|---|
| 1.3.1 Generic Screen | Runtime validated | Runtime validated | Runtime validated |
| 1.2.0 Exact Screen | Human-observed runtime validation | Human-observed runtime validation | Human-observed runtime validation |
| 2.2.0 Generic Screen | Not tested as the combined 2.2.0 package | Visible Screen Mirroring succeeded before and after the Sidecar attempt in the same 25F84 boot | Not tested as the combined 2.2.0 package |
| 2.2.0 Sidecar research | Unsupported | Exact mutation applied and post-write verified; local H.264/payload-123 sender path reached; iPad remained black | Unsupported |
| FeatureUnlock 2.3.1 Generic Screen | Visible Screen Mirroring confirmed before and after the Sidecar attempt | Visible Screen Mirroring confirmed before and after the Sidecar attempt | Visible Screen Mirroring confirmed before and after the Sidecar attempt |
| FeatureUnlock 2.3.1 Sidecar research | Generic parser and semantic mutation applied and post-write verified; final Sidecar connection stable; iPad video remained black | Generic parser and semantic mutation applied and post-write verified; final Sidecar connection stable; iPad video remained black | Generic parser and semantic mutation applied and post-write verified; final Sidecar connection stable; iPad video remained black |

See the full [Screen Mirroring Test Matrix](Documentation/Screen-Mirroring/TEST-MATRIX.md).

## Continuous integration

GitHub Actions runs the public self-contained tests, documentation and
contributor-safety checks, and a source buildability probe when compatible
dependencies can be prepared. **Validation and Tests** is the blocking job.
The initial unsigned x86_64 build probe is explicitly non-blocking because
dependency provisioning on GitHub runners may differ from the retained local
build environment.

CI does not replace physical Hackintosh runtime validation. A green badge
does not prove Screen Mirroring or Sidecar functionality on arbitrary
hardware. Official downloads are the prepared GitHub Release ZIP assets
listed above, not temporary unsigned Actions artifacts.

See [Continuous Integration](Documentation/CONTINUOUS-INTEGRATION.md) for the
edition mapping, public test counts, build-probe boundary, and workflow safety
contract.

## Detailed documentation

- [Incident History and Exclusions](Documentation/Screen-Mirroring/INCIDENT-HISTORY-AND-EXCLUSIONS.md)
- [Final Technical Report](Documentation/Screen-Mirroring/FINAL-TECHNICAL-REPORT.md)
- [Screen Mirroring Test Matrix](Documentation/Screen-Mirroring/TEST-MATRIX.md)
- [Implementation Comparison](Documentation/Screen-Mirroring/IMPLEMENTATION-COMPARISON.md)
- [Sidecar Research Status](Documentation/Sidecar/RESEARCH-STATUS.md)
- [Sidecar Receiver Boundary](Documentation/Sidecar/RECEIVER-BOUNDARY.md)
- [Sidecar Expert Warning](Documentation/Sidecar/EXPERT-WARNING.md)
- [Working Non-T2 Sidecar Reference Log Request](Documentation/Sidecar/WORKING-NON-T2-REFERENCE-LOG-REQUEST.md)
- [FeatureUnlock 2.3.1 Generic Darwin 25 Sidecar Research Implementation and Build Report](Documentation/Sidecar/FEATUREUNLOCK_2.3.1_GENERIC_DARWIN25_SIDECAR_RESEARCH_IMPLEMENTATION_AND_BUILD_REPORT.md)
- [FeatureUnlock 2.3.1 Three-Build Runtime Validation and Conclusion](Documentation/Sidecar/FEATUREUNLOCK_2.3.1_25F71_25F84_25G72_THREE_BUILD_RUNTIME_VALIDATION_AND_CONCLUSION.md)
- [Evidence Index](Documentation/EVIDENCE-INDEX.md)
- [Continuous Integration](Documentation/CONTINUOUS-INTEGRATION.md)
- [Building](Documentation/BUILDING.md)
- [GitHub Publication Checklist](Documentation/GITHUB-PUBLICATION-CHECKLIST.md)
- [FeatureUnlock 1.3.1 Release Notes](RELEASE_NOTES/FeatureUnlock-1.3.1.md)
- [FeatureUnlock 1.2.0 Release Notes](RELEASE_NOTES/FeatureUnlock-1.2.0.md)
- [FeatureUnlock 2.2.0 Research Release Notes](RELEASE_NOTES/FeatureUnlock-2.2.0-RESEARCH.md)
- [FeatureUnlock 2.3.1 Research Release Notes](RELEASE_NOTES/FeatureUnlock-2.3.1-RESEARCH.md)

## Building

Prepare the compatible Lilu and MacKernelSDK dependencies required by the
upstream FeatureUnlock build layout, then build the unsigned Release x86_64
target with Xcode. Exact commands and the dependency boundary are documented
in
[Building](Documentation/BUILDING.md).

## License

This project is distributed under BSD-3-Clause. The upstream `LICENSE.txt` is
preserved unchanged. See
[Upstream and License](Documentation/UPSTREAM-AND-LICENSE.md).

## Credits

- **[KGP / kgp-macPro](https://github.com/kgp-macPro)** — Project lead; original problem identification;
  experimental design; hardware, operating-system, and multi-build runtime
  validation; evidence collection; technical review; and publication.
- **ChatGPT by OpenAI** — Technical research and reasoning partner for
  evidence analysis, hypothesis refinement, experiment planning,
  runtime-result interpretation, safety boundaries, and documentation
  development.
- **OpenAI Codex CLI** — Repository and source analysis, implementation,
  static validation, automated testing, build verification, release
  packaging, Git-history construction, and publication auditing.
- **[Khronokernel](https://github.com/khronokernel) and the [Acidanthera FeatureUnlock contributors](https://github.com/acidanthera/FeatureUnlock/graphs/contributors)** — Original
  FeatureUnlock architecture, source base, upstream history, and continuing
  development.
- **[vit9696](https://github.com/vit9696) and [Lilu contributors](https://github.com/acidanthera/Lilu/graphs/contributors)** — Lilu and its plugin architecture.
- **[OpenCore Legacy Patcher](https://github.com/dortania/OpenCore-Legacy-Patcher), [OpenIntelWireless](https://github.com/OpenIntelWireless), and the wider Hackintosh
  development communities** — Foundational research, tooling, and community
  knowledge that informed the investigation.
- **Apple** — macOS and the native AirPlay and Screen Mirroring
  implementations used by this project.

ChatGPT and Codex assisted under continuous human direction, testing, review,
and final editorial control. Their inclusion does not imply endorsement of
this independent project by OpenAI.

