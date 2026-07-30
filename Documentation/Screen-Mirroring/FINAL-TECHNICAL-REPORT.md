# Final Screen Mirroring Technical Report

## Conclusion

FeatureUnlock-Tahoe is an opt-in remedy for affected Darwin 25 x86_64
Hackintosh systems whose outgoing Apple-receiver Screen sessions select the
UDP/T2-dependent route and produce black output. Systems that do not
reproduce this documented failure should not download, install, load, or use
FeatureUnlock 1.3.1 or 1.2.0. FeatureUnlock 2.2.0 is a separate exact
experts-only Sidecar research exception, not a general upstream replacement.

FeatureUnlock 1.3.1 is runtime validated on 25F71, 25F84, and 25G72 and is the
recommended implementation. FeatureUnlock 1.2.0 is the conservative,
three-build exact reference. The original event that changed the formerly
working system remains unknown; the captured failing route and the corrective
route-selection result are proved.

## Validated environment

The final validation platform used an ASUS WS X299 Sage/10G, Intel Core
i9-7980XE, AMD Radeon VII 16 GB, 128 GB DDR4, MacPro7,1 identity, OpenCore
1.0.7, BCM943602CDP, Lilu 1.7.2, and separate Tahoe system disks. OCLP root
patches appropriate to the configuration were present where required.

CryptexFixup 1.0.6 was present in the validated system configuration and is
recorded for reproducibility. It is not a required FeatureUnlock-Tahoe
dependency or part of the selector implementation.

Outgoing Screen Mirroring remained black where tested with both the
established OCLP amfipassbeta configuration and OCLP-Mod 3.1.9. This bounded
exclusion shows that the persistent result was not confined to one tested
OCLP-derived patcher or AMFI-handling variant. It does not identify the
historical trigger, prove OCLP unrelated to the earlier transition, or claim
identical testing on every build, disk, EFI, or test combination.

Screen receivers included Apple TV 4K A2843 and MacBook Pro M1. The iPad Pro
M4 was used only for the exact 25F84 Sidecar research sequence.

## Native selector contract

The producer ends with:

```text
test rax, rax
setne al
```

The Boolean is stored at endpoint offset `+0x111`. The consumer contract is:

| Value | Constructor |
|---|---|
| nonzero | `APEndpointStreamScreenUDPCreate` |
| zero | `APEndpointStreamScreenCreate` |

The sole mutation is:

```text
0F 95 C0 -> B0 00 90
```

It preserves instruction length, flags, stack state, registers other than the
intended `AL` result, and Apple's common result/store path.

## Captured failing route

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
  -> black receiver output
```

Payload type and codec type are distinct. Usage 42, hardware request, payload
100, codec type 102, HEVC, and remote selection describe the captured
architecture; no one field is proved causal in isolation and none is patched
by FeatureUnlock-Tahoe.

## Restored route

```text
AirPlaySender
  -> APEndpointStreamScreenCreate
  -> Apple's existing classic Screen architecture
  -> FigVirtualDisplayProcessor
  -> native codec-capability evaluation
  -> local H.264 / avc1 in the retained proof
  -> VideoToolbox / AppleGVA / AMD encoder
  -> unbuffered TCP Screen transport
  -> receiver decoding and presentation
  -> visible functional Screen Mirroring
```

FeatureUnlock-Tahoe intervenes before the failed UDP/AVConference/bridgeOS
architecture. It does not implement Screen Capture, AirPlaySender, capture,
codec negotiation, encoding, packetization, transport, receiver negotiation,
decoding, composition, or presentation.

## Responsibility boundary

Apple continues to provide:

- AirPlaySender and the endpoint lifecycle;
- the classic `APEndpointStreamScreen` route;
- FigVirtualDisplayProcessor capture;
- VideoToolbox/AppleGVA encoding;
- transport, packetization, setup, and teardown;
- receiver negotiation, decoding, composition, and display.

FeatureUnlock-Tahoe provides only:

- target discovery and semantic validation;
- exact selector normalization;
- fail-closed authorization, mutation, verification, and rollback.

## Generic preflight

FeatureUnlock 1.3.1:

1. gates on Darwin 25, x86_64, and `-cdfxscreen`;
2. installs the validator observer before preflight;
3. resolves the active x86_64h cache family with bounded reads;
4. resolves exactly one AirPlaySender install name and its `__TEXT`;
5. requires one original and zero replacement producer matches;
6. validates the endpoint `+0x111` store;
7. validates exactly one consumer and both constructor targets;
8. publishes one immutable vnode/page/offset authorization;
9. mutates only the pre-authorized page after Apple's validator;
10. verifies the complete expected window and rolls back on failure.

Layout-only movement can continue safely only when the complete recognized
semantic and metadata contract remains unchanged. Semantic, format,
uniqueness, timing, or geometry changes fail closed.

## Portability result

| Build | AirPlaySender UUID | Page | Context | Selector | Result |
|---|---|---|---|---|---|
| 25F71 | `8DF5C224-1F77-334F-BF1E-B96F56953D24` | `0x6296000` | `0xF50` | `0xF79` | runtime validated |
| 25F84 | `8DF5C224-1F77-334F-BF1E-B96F56953D24` | `0x6296000` | `0xF50` | `0xF79` | runtime validated |
| 25G72 | `BBF6F620-20CE-306A-BABE-57D3102B6AE4` | `0x62B4000` | `0xE53` | `0xE7C` | runtime validated |

25G72 is the strongest portability proof: image UUID and target layout moved,
while normalized producer and consumer semantics remained unchanged. The same
unchanged kext dynamically authorized the moved target without a build-
specific runtime context table.

## Relationship to the separate Sidecar research

Sidecar black output was present from the beginning of Sidecar testing on
this Hackintosh; no previously working visible Sidecar baseline exists for
the system. That condition predates and is historically separate from the
later Screen Mirroring regression described here.

The Screen correction changes the final AirPlaySender selector and restores
visible Screen output. It does not change the Sidecar VideoProcessing policy
boundary and does not restore Sidecar. The two investigations are compared
only because they expose neighboring Apple display-transmission,
bridgeOS/T2-routing, encoder-policy, and receiver-feedback behavior. No common
historical cause or identical runtime fault is proved.

## Exact and combined release boundaries

- FeatureUnlock 1.2.0 contains exactly three build-specific Screen contexts
  and fails closed on every unlisted build.
- FeatureUnlock 1.3.1 is designed for Darwin 25 as a family but is not
  guaranteed on every future macOS 26.x build.
- FeatureUnlock 2.2.0 contains the byte-identical 1.3.1 Screen module plus an
  optional exact 25F84 Sidecar research component. The combined package was
  runtime tested only on 25F84 with the documented MacPro7,1-identity system.

## Limitations

- Darwin 25 x86_64 only.
- Screen releases 1.3.1 and 1.2.0 are opt-in and intended only for affected
  systems; systems without the Screen failure should not download, install,
  load, or use them. The exact 2.2.0 Sidecar research scope remains a separate
  experts-only exception.
- No claim that every future Tahoe build is already tested.
- Equivalent-but-byte-different compiler output fails closed in this version.
- No Sidecar code is present in the recommended 1.3.1 release.
- FeatureUnlock 2.2.0 does not provide functional Sidecar output.
- The historical event that caused the formerly working system to enter the
  persistent failing state remains unknown.

See [Incident History and Exclusions](INCIDENT-HISTORY-AND-EXCLUSIONS.md) for
the chronology and control matrix.
