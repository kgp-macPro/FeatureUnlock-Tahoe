# FeatureUnlock 1.4.0 — Tahoe and Golden Gate Screen Mirroring

**Visible outgoing Screen Mirroring from our [HAO-X299 macOS 27 Golden Gate project](https://github.com/kgp-macPro/HAO-X299) to a MacBook Pro M1 now works with FeatureUnlock 1.4.0 on build 26B131.**

This Screen-only release starts from the 1.3.1 source. It retains the Darwin 25 Tahoe Screen correction and adds a separately gated Darwin 27 x86_64 Screen preflight. It contains **no** Sidecar research code or `-cdfxsidecar` option. The older 2.2.0 and 2.3.1 Tahoe Sidecar research releases remain separate historical developer experiments; neither produced visible Sidecar video.

## Who should use it

Use this kext only if outgoing Screen Mirroring from a Hackintosh connects to an Apple device **but that Apple receiver stays black**. An unaffected system does not need this correction. Install it with a compatible Lilu using the usual OpenCore kext procedure and add `-cdfxscreen`.

## Physical result

On the X299, the complete 1.4.0 test EFI was read back before boot. Golden Gate build **26B131** booted, loaded `com.khronokernel.FeatureUnlock (1.4.0)`, and reported `CDFXScreenSelectorApplied = Yes`, `CDFXScreenSelectorPostWriteVerified = Yes`, `CDFXScreenSelectorTargetPageObserved = Yes`, and `CDFXScreenSelectorFailClosedReason = none`. The MacBook Pro M1 then showed the Golden Gate desktop. Mirroring from the MacBook Pro to the X299 also displayed an image; that reverse-direction observation demonstrates reception on the X299 and does not establish a need for the outgoing sender patch in that direction.

![Golden Gate X299 desktop visible on the MacBook Pro M1](../Documentation/Images/FeatureUnlock-Golden-Gate-Hack-to-MacBook-Pro.jpg)

![MacBook Pro M1 desktop visible on the X299](../Documentation/Images/FeatureUnlock-Golden-Gate-MacBook-Pro-to-Hack.jpg)

These are the **new photographs from the 1.4.0 physical test**. Camera and location metadata were removed without changing their JPEG image scans.

## Implementation and limits

The opt-in Golden Gate preflight checks the live AirPlaySender producer, consumer, native classic Screen constructor, shared route selector, target page, and expected bytes. Only after these checks does the page callback change the validated three selector bytes and verify the write. Unknown or ambiguous layouts fail closed. The code does not pin an exact 26B131 build number, but other Golden Gate builds and hardware have **not** been physically validated.

The Tahoe Screen path is inherited from the physically tested 1.3.1 Screen-only source. **This exact 1.4.0 binary has not yet been regression tested under Tahoe.** The intermittent Tahoe case in which a connection forms but the Apple receiver remains black is still under investigation. This release does not claim to resolve that intermittent case or Sidecar video. [FeatureUnlock 1.3.1](https://github.com/kgp-macPro/FeatureUnlock-Tahoe/releases/tag/screen-t2-generic-1.3.1) remains available as the Tahoe binary with direct physical regression evidence.

The isolated HVF VM reached the Golden Gate login screen with the 1.4.0 candidate and reported an authorized Screen preflight. The VM test checked bootability and patch gating; the MacBook Pro image test was performed on the physical X299. The [implementation report](../Documentation/Screen-Mirroring/GOLDEN-GATE-26B131-SCREEN-ROUTE.md) provides the underlying route analysis.

## Artifact identity

| Item | SHA-256 |
|---|---|
| Physically tested and released `FeatureUnlock` executable | `9ab75f4372528a867717edca550fed0cb65257ef1d7ee9fa7739fe89484fb2fa` |
| `FeatureUnlock-1.4.0-Screen-Tahoe-GoldenGate.zip` | `a799172185b1aaa3c3a295ccb545a319b34160620cb8f1f8fe46c5f58566d87e` |

The EFI image is machine-specific, remains private, and is **not** part of the release. To revert this release, restore the previous kext and remove `-cdfxscreen` if it was added for this correction.

This is an independent FeatureUnlock-derived project. Thanks to [Khronokernel](https://github.com/khronokernel), the [Acidanthera FeatureUnlock contributors](https://github.com/acidanthera/FeatureUnlock/graphs/contributors), and [vit9696](https://github.com/vit9696) with the [Lilu contributors](https://github.com/acidanthera/Lilu/graphs/contributors) for the upstream foundations. Their projects, Apple, and OCLP do not endorse this release.
