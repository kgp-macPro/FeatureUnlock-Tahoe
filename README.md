# FeatureUnlock-Tahoe

![Visible outgoing Screen Mirroring from the X299 Hackintosh to a MacBook Pro M1 receiver](Documentation/Images/FeatureUnlock-Tahoe-Screen-Mirroring-X299-to-MacBook-Pro-M1.jpg)

[![CI](https://github.com/kgp-macPro/FeatureUnlock-Tahoe/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/kgp-macPro/FeatureUnlock-Tahoe/actions/workflows/ci.yml)

> This is an independent FeatureUnlock-derived project and is not an official
> Acidanthera release.

FeatureUnlock-Tahoe is an opt-in Darwin 25 x86_64 remedy for affected
Hackintosh systems where outgoing Screen Mirroring to Apple receivers selects
Apple's UDP/T2-dependent Screen route and produces black receiver output.
For normal Screen Mirroring use, systems that do not reproduce the documented
outgoing Apple-receiver black-screen failure should not download, install,
load, or use FeatureUnlock 1.3.1 or 1.2.0. FeatureUnlock 2.2.0 is a separate
experts-only exception intended solely for its exact documented Sidecar
research scope.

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
2.2.0 is a separate experts-only research exception, not a general upstream
replacement or a Sidecar fix.

The full chronology and control matrix are in
[Incident History and Exclusions](Documentation/Screen-Mirroring/INCIDENT-HISTORY-AND-EXCLUSIONS.md).

## Upstream attribution

This repository retains the official
[FeatureUnlock](https://github.com/acidanthera/FeatureUnlock) history, license,
and ordinary plugin behavior. The Tahoe work is maintained independently and
is not endorsed by Acidanthera.

See [Upstream and License](Documentation/UPSTREAM-AND-LICENSE.md).

## Release status

| Release | Status | Implementation | Compatibility model | Boot arguments |
|---|---|---|---|---|
| **FeatureUnlock 1.3.1** | **Recommended / Latest** | Generic Darwin-25 Screen T2 route restoration | Designed for Darwin 25 as a family; runtime validated on macOS 26.5 / 25F71, macOS 26.5.2 / 25F84, and macOS 26.6 / 25G72 | `-cdfxscreen` |
| **FeatureUnlock 1.2.0** | **Conservative exact reference** | Three exact Screen T2 contexts | Activates only on 25F71, 25F84, and 25G72 | `-cdfxscreen` |
| **FeatureUnlock 2.2.0** | **Pre-release / experts only** | Generic 1.3.1 Screen T2 plus optional exact Sidecar research | Combined package tested only under 25F84 with MacPro7,1 identity; Sidecar output remains black | `-cdfxscreen` and optionally `-cdfxsidecar` |

## Downloads

| Release | Intended use | Direct download |
|---|---|---|
| **FeatureUnlock 1.3.1** | Recommended generic Screen Mirroring remedy for affected Darwin-25 x86_64 systems | **[Download FeatureUnlock 1.3.1](https://github.com/kgp-macPro/FeatureUnlock-Tahoe/releases/download/screen-t2-generic-1.3.1/FeatureUnlock-1.3.1-Generic-Screen-T2.zip)** |
| **FeatureUnlock 1.2.0** | Conservative exact-build reference for 25F71, 25F84, and 25G72 | [Download FeatureUnlock 1.2.0](https://github.com/kgp-macPro/FeatureUnlock-Tahoe/releases/download/screen-t2-exact-1.2.0/FeatureUnlock-1.2.0-Exact-Multi-Context.zip) |
| **FeatureUnlock 2.2.0** | Experts-only 25F84/MacPro7,1 Sidecar research pre-release | [Download FeatureUnlock 2.2.0 Research](https://github.com/kgp-macPro/FeatureUnlock-Tahoe/releases/download/sidecar-research-2.2.0-25F84/FeatureUnlock-2.2.0-Sidecar-Research-25F84-EXPERTS-ONLY.zip) |

If the documented outgoing Screen Mirroring failure is not present, do not
download FeatureUnlock 1.3.1 or 1.2.0. FeatureUnlock 2.2.0 should be
considered only by experienced developers matching its exact 25F84,
MacPro7,1 Sidecar research scope.

- FeatureUnlock 1.3.1 is recommended only for an affected Darwin-25 x86_64
  system that reproduces the documented outgoing Apple-receiver black-screen
  failure.
- FeatureUnlock 1.2.0 is an optional conservative exact-build reference for
  the same documented failure.
- FeatureUnlock 2.2.0 is an unresolved research preview and is not a Sidecar
  fix.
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
- FeatureUnlock 2.2.0 is the only independent research exception to the
  Screen-failure requirement. Its two components are independently gated, but
  the retained combined runtime evidence used both `-cdfxscreen` and
  `-cdfxsidecar`; it does not establish a standalone `-cdfxsidecar`-only
  runtime validation.
- If neither the documented Screen failure nor the exact 2.2.0 research scope
  applies, download none of these packages.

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

The added Screen T2 and Sidecar extensions have a support contract only on
Darwin 25 x86_64. This project does not extend or redefine the compatibility
claims of ordinary upstream FeatureUnlock behavior on other Darwin families.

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
- `-cdfxsidecar` exists only in FeatureUnlock 2.2.0 and requests the exact
  25F84 Sidecar research policy.

The arguments and diagnostic state are independent. Do not use
`-cdfxsidecar` with FeatureUnlock 1.3.1. Never enable the Sidecar research
policy on a genuine Apple MacPro7,1. Within the exact documented 25F84
MacPro7,1-identity Hackintosh research scope, an expert may select only
`-cdfxsidecar` when Screen correction is not intended. That independent
implementation gate is not a claim of standalone `-cdfxsidecar`-only runtime
validation: the retained Screen A -> Sidecar -> Screen B evidence used both
arguments active.

## Installation summary

For normal Screen Mirroring use, do not install FeatureUnlock 1.3.1 or 1.2.0
unless the documented outgoing Apple-receiver failure is present. The 2.2.0
package is a separate experts-only exception solely for its exact documented
Sidecar research scope.

1. Use the `FeatureUnlock.kext` from the release matching the intended
   implementation and install it together with a compatible `Lilu.kext`.
2. Add the kext to the bootloader configuration using the normal OpenCore or
   equivalent kext-loading workflow.
3. Add `-cdfxscreen` only on an affected Darwin-25 x86_64 system.
4. Reboot and verify the documented FeatureUnlock diagnostic state before
   testing outgoing Screen Mirroring.

Do not use `-cdfxsidecar` with the recommended 1.3.1 release. The argument is
available only in the 2.2.0 research release. Never enable the Sidecar
research policy on a genuine Apple MacPro7,1.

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
current 2.2.0 state, which reaches local H.264 encoding and media transport
but does not produce visible iPad output. A reference may narrow the
sender-format, encoder-backend, or RTCP boundary; it does not guarantee a fix
and Mac-side logs may not expose exact SPS/PPS, decoder creation, or final
presentation state.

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
- [Evidence Index](Documentation/EVIDENCE-INDEX.md)
- [Continuous Integration](Documentation/CONTINUOUS-INTEGRATION.md)
- [Building](Documentation/BUILDING.md)
- [GitHub Publication Checklist](Documentation/GITHUB-PUBLICATION-CHECKLIST.md)
- [FeatureUnlock 1.3.1 Release Notes](RELEASE_NOTES/FeatureUnlock-1.3.1.md)
- [FeatureUnlock 1.2.0 Release Notes](RELEASE_NOTES/FeatureUnlock-1.2.0.md)
- [FeatureUnlock 2.2.0 Research Release Notes](RELEASE_NOTES/FeatureUnlock-2.2.0-RESEARCH.md)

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

- **KGP / kgp-macPro** — Project lead; original problem identification;
  experimental design; hardware, operating-system, and multi-build runtime
  validation; evidence collection; technical review; and publication.
- **ChatGPT by OpenAI** — Technical research and reasoning partner for
  evidence analysis, hypothesis refinement, experiment planning,
  runtime-result interpretation, safety boundaries, and documentation
  development.
- **OpenAI Codex CLI** — Repository and source analysis, implementation,
  static validation, automated testing, build verification, release
  packaging, Git-history construction, and publication auditing.
- **Acidanthera and the original FeatureUnlock contributors** — Original
  FeatureUnlock architecture, source base, upstream history, and continuing
  development.
- **vit9696 and contributors** — Lilu and its plugin architecture.
- **The OpenCore Legacy Patcher, OpenIntelWireless, and wider Hackintosh
  development communities** — Foundational research, tooling, and community
  knowledge that informed the investigation.
- **Apple** — macOS and the native AirPlay and Screen Mirroring
  implementations used by this project.

ChatGPT and Codex assisted under continuous human direction, testing, review,
and final editorial control. Their inclusion does not imply endorsement of
this independent project by OpenAI.
