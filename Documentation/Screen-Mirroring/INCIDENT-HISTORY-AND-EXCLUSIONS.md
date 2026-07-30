# Incident History and Exclusions

## Purpose of this record

This document separates three questions that must not be conflated:

1. **Historical trigger:** what caused a previously working system to enter
   the persistent black-screen state?
2. **Captured technical failure:** which outgoing Apple-receiver Screen route
   and encoder architecture failed?
3. **Proven correction:** which minimal selector change repeatedly restored
   visible output?

The historical trigger remains unknown. The failing route and the effect of
the route-selector correction are proved.

## Previously working baseline

Outgoing Screen Mirroring had previously produced visible output on the same
ASUS X299 Hackintosh with MacPro7,1 identity and Radeon VII graphics. This
baseline matters because FeatureUnlock-Tahoe addresses an observed transition
on an affected system. Systems that do not reproduce the documented outgoing
Apple-receiver black-screen failure should not download, install, load, or
use the 1.3.1 or 1.2.0 Screen remedy. FeatureUnlock 2.2.0 is a separate
experts-only exception solely for its exact Sidecar research scope, not a
general upstream replacement.

Ordinary media AirPlay, outgoing Screen Mirroring, inbound AirPlay Receiver,
local Screen Capture, and classic/non-Apple display mirroring are distinct
functional paths. A working result in one path does not prove the others.

## First observed failure period

The outgoing black-screen failure was first observed under macOS 26.5.2
(25F84). It was subsequently confirmed on a separate macOS 26.5 (25F71)
installation and on separate installations running macOS 26.6 beta builds.
The affected operating systems were maintained on separate system disks.

The final generic correction was later runtime validated on macOS 26.5 /
25F71, macOS 26.5.2 / 25F84, and the final macOS 26.6 build 25G72. The
25G72 run was a later final-release validation and was not one of the
original macOS 26.6 beta incident systems.

This chronology establishes that the failure was not confined to one macOS
installation, one system volume, one EFI, or one specific macOS 26.6 beta
build. It does not identify the original trigger.

## AX210, AirportItlwm, AWDL, and OCLP context

The failure appeared unexpectedly during a later investigation involving an
Intel AX210, AirportItlwm/AWDL behavior, OCLP work, and Sidecar experiments.
Those facts date the period in which the problem was noticed. They do not
establish causation.

No claim is made that AX210, AirportItlwm, AWDL, OCLP, Sidecar, Broadcom,
BIOS, or any single test caused the transition. The retained evidence does
not identify the event that changed the formerly working state.

Outgoing Screen Mirroring remained black with both the established OCLP
amfipassbeta configuration and OCLP-Mod 3.1.9. Neither tested OCLP-derived
configuration restored visible outgoing Screen Mirroring where tested, so
the persistent result survived that configuration change and was not confined
to one OCLP-derived patcher or AMFI-handling variant.

This is an exclusion control, not a causal finding. It weakens an explanation
limited to one tested OCLP-derived configuration, but does not prove that OCLP
was unrelated to the earlier transition, identify the original trigger, or
establish that the configurations were tested identically on every disk,
build, EFI, or test combination. Neither configuration is claimed to have
caused or corrected the problem. OCLP-Mod 3.1.9 is identified as a tested
OCLP-derived configuration; no claim is made here that it is an official OCLP
release. This bounded comparison is not criticism of official OCLP, the
established amfipassbeta configuration, or OCLP-Mod 3.1.9.

## Separate Sidecar history

The Sidecar black-screen condition predated the later outgoing Screen
Mirroring regression. Sidecar produced black iPad output from the beginning
of testing on this Hackintosh; no previously working visible Sidecar baseline
exists for this system. Sidecar therefore was not part of the later sudden
change from working to broken Screen Mirroring.

Sidecar experiments identify part of the wider period in which the Screen
regression was investigated, but they are not a proved trigger. There is no
evidence that the pre-existing Sidecar failure caused the Screen regression,
or that the Screen regression created the Sidecar failure. The Screen
incident chronology must not be used as a Sidecar chronology.

The investigations became technically related only because they exposed
neighboring Apple display-transmission, AVConference, VideoProcessing,
bridgeOS/T2-routing, encoder-policy, media-transport, and receiver-feedback
boundaries. That architectural and diagnostic overlap is not evidence of a
shared historical cause, identical runtime path, or common mutation.

Their observed progressions remain distinct:

```text
Screen:
working baseline -> later regression -> proved AirPlaySender route correction
-> visible output restored

Sidecar:
no working baseline -> remote bridgeOS/VCP failure
-> local H.264 sender path reached by separate research mutation
-> receiver/RTCP/presentation boundary unresolved -> black iPad
```

## Persistence after returning to BCM943602CDP

The system was returned from the AX210 configuration to the established
Broadcom BCM943602CDP and Broadcom/OCLP setup. The black-screen result
persisted.

The Intel and Broadcom configurations used separate EFIs. The established
Broadcom EFI had not intentionally been changed. This ruled out continued use
of the experimental Intel EFI as a sufficient explanation for the persistent
failure. It did not prove or disprove an earlier interaction and did not
identify what had caused the persistent change.

## Validation platform

The authoritative investigation and validation platform was:

| Component | Validated environment |
|---|---|
| Motherboard | ASUS WS X299 Sage/10G |
| CPU | Intel Core i9-7980XE |
| GPU | AMD Radeon VII 16 GB |
| Memory | 128 GB DDR4 |
| SMBIOS identity | MacPro7,1 |
| Bootloader | OpenCore 1.0.7 |
| Wi-Fi/Bluetooth | Broadcom BCM943602CDP |
| Lilu | 1.7.2 |
| CryptexFixup | 1.0.6 |
| Screen receiver | Apple TV 4K A2843 |
| Screen receiver | MacBook Pro M1 |
| Sidecar research receiver | iPad Pro M4 |
| Final Screen builds | 25F71, 25F84, 25G72 |
| Installation layout | separate macOS system disks |

OCLP root patches appropriate to the test environment were present where
required. CryptexFixup 1.0.6 was part of the validated configuration and is
recorded for reproducibility. It is not a required FeatureUnlock-Tahoe
dependency, is not installed or configured by FeatureUnlock-Tahoe, and is not
part of the AirPlaySender route-selector implementation.

The Screen result was finally validated on all three listed builds. The
combined FeatureUnlock 2.2.0 Screen/Sidecar integration sequence was tested
only on macOS 26.5.2 / 25F84 with MacPro7,1 identity on this X299 system.

## Control and exclusion matrix

The investigation included the following controls where documented. The
table does not imply that every control was repeated on every disk, build, or
possible combination.

| Control or observation | Bounded conclusion |
|---|---|
| Outgoing Screen Mirroring had previously worked on the same hardware | Establishes a formerly working baseline |
| Separate Intel and Broadcom EFI configurations | Failure was not confined to the experimental Intel EFI |
| Return from AX210 to BCM943602CDP | Failure persisted on the established Broadcom path |
| Established Broadcom EFI not intentionally changed | No intentional EFI change explained the persistence |
| NVRAM reset | Did not restore the former visible result where tested |
| Newly created macOS test user | Did not reduce the issue to one user profile |
| Multiple separate macOS system disks | Failure was not confined to one system installation |
| macOS 26.5 / 25F71 | Failure confirmed on a separate installation |
| macOS 26.5.2 / 25F84 | First observed and primary captured failure |
| macOS 26.6 beta installations | Failure confirmed across the beta period; not limited to one beta |
| OCLP root-patch reversion and reapplication | Did not provide a proved trigger or correction where documented |
| Established OCLP amfipassbeta configuration and OCLP-Mod 3.1.9 | Outgoing Screen Mirroring remained black with both where tested; the persistent failure was not confined to one OCLP-derived patcher or AMFI-handling variant |
| WhateverGreen enabled and disabled | Did not restore the Apple-receiver route where tested |
| Ethernet disabled | Did not isolate Ethernet as the trigger where tested |
| MTU restored to 1500 | Did not restore visible receiver output where tested |
| Wi-Fi disabled | Did not identify Wi-Fi as the sole cause where tested |
| BIOS 4701 and BIOS 4801 | Failure was not confined to one tested BIOS version |
| Thunderbolt disabled | Did not restore the affected route where tested |
| MacPro7,1 identity unchanged | The controlled identity remained stable |
| Local Screen Capture functional | Capture capability itself remained available |
| Classic/non-Apple display mirroring functional where documented | Local display-mirroring controls remained separate |
| Apple TV 4K outgoing Screen Mirroring black | Failure reproduced on an Apple TV receiver |
| MacBook Pro outgoing Screen Mirroring black | Failure reproduced on a Mac receiver |
| Reverse Apple-device-to-Hackintosh receiver operation functional | Inbound receiver direction remained a separate working path |
| Ordinary media AirPlay functional | Media AirPlay remained separate from outgoing Screen Mirroring |

These controls narrowed the incident. They did not prove the original
transition event.

## Captured failing Apple-receiver Screen path

The failing state was more specific than “black screen.” The retained 25F84
runtime evidence established this sender architecture:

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
  -> receiver connection can exist, but visible output remains black
```

Payload 100 and codec type 102 are different fields. Usage 42,
`request_hw = 1`, payload 100, codec type 102, HEVC, and remote bridgeOS/T2
selection are documented characteristics of the captured UDP architecture.
The evidence does not prove that any one of them, considered alone, caused
the failure. FeatureUnlock-Tahoe does not patch or force those settings.

## Restored functional Screen path

The final correction changes only the last AirPlaySender Boolean selector:

```text
0F 95 C0        setne al
    ->
B0 00 90        mov al, 0
                nop
```

The restored route is:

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

The intervention occurs before the failed UDP/AVConference/bridgeOS encoder
architecture is entered. It does not implement or replace Screen Capture,
AirPlaySender, FigVirtualDisplayProcessor, VideoToolbox, AppleGVA, the AMD
encoder, codec negotiation, packetization, TCP transport, receiver
negotiation, receiver decoding, composition, or display presentation. Apple
continues to provide the full Screen Mirroring implementation.

## Why the route result is causal

The producer ended with:

```text
test rax, rax
setne al
```

The Boolean was stored at endpoint offset `+0x111`. The consumer used that
field as:

```text
nonzero -> APEndpointStreamScreenUDPCreate
zero    -> APEndpointStreamScreenCreate
```

Only the final three-byte normalization changed. Its replacement preserves
instruction length, flags, surrounding stack/register state, the native
branches, and Apple's common store. Neither constructor nor any codec setting
is patched.

The corrected route repeatedly restored visible output. FeatureUnlock 1.3.1
dynamically recovered and verified the corresponding native producer,
consumer, constructors, page geometry, and exact target on 25F71, 25F84, and
25G72, including the moved 25G72 AirPlaySender layout.

Therefore the route selector is causal for the restored output. That result
does not retroactively identify the historical event that made the formerly
working system select the failing route.

## FeatureUnlock 2.2.0 integration control

The combined package did not treat the two histories as one incident.
FeatureUnlock 2.2.0 placed the proved generic Screen correction and the
separate exact Sidecar research module in one candidate solely to validate
independent gating and observe possible cross-interference.

The combined integration test occurred entirely under macOS 26.5.2 / 25F84,
MacPro7,1 identity, and the documented X299 environment, with both
`-cdfxscreen` and `-cdfxsidecar` active. In one boot:

1. the exact Sidecar VideoProcessing policy mutation applied;
2. the Sidecar mutation was post-write verified;
3. Screen Mirroring A produced visible functional output;
4. the Sidecar session reached payload 123, codec type 100, H.264, local
   `VTEncoderXPCService`, local sender/encoder operation, RTP setup, limited
   FIR feedback, then RTCP timeout, error `-401`, and black iPad output;
5. Screen Mirroring B, after the Sidecar attempt, again produced visible
   functional output.

No Screen/Sidecar cross-interference was observed in this captured sequence.
The Sidecar sender path advanced beyond the earlier remote bridgeOS/VCP `-18`
boundary, but functional Sidecar was not achieved. Receiver feedback did not
remain sustained, the iPad remained black, and the receiver/RTCP/presentation
boundary remains unresolved.

This one-boot result is not a combined-package validation on 25F71 or 25G72
and is not a universal interaction claim.

## Remaining historical unknowns

The retained evidence does not establish:

- why a formerly working system entered the persistent route-selection state;
- whether one test component, an interaction among components, or an Apple
  policy/environment transition triggered it;
- why returning to the prior Broadcom/OCLP configuration did not restore the
  former behavior;
- whether the same historical transition mechanism can occur on another
  Hackintosh.

Accordingly:

- historical trigger: **not proved**;
- captured UDP/T2-dependent failing route: **proved**;
- final selector and consumer meaning: **proved**;
- three-byte route correction and visible result: **runtime validated**;
- FeatureUnlock-Tahoe role: a targeted opt-in remedy for affected Darwin 25
  x86_64 systems.
