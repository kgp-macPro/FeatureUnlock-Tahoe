**FeatureUnlock 1.4.0 restores visible outgoing Screen Mirroring from our [HAO-X299 macOS 27 Golden Gate project](https://github.com/kgp-macPro/HAO-X299) to a MacBook Pro M1.** This is a regular release, designated **Latest**.

The 1.4.0 kext starts from the proven **1.3.1 Screen-only source**. It keeps the Tahoe Screen path and adds a separate opt-in Golden Gate path. It contains **no Sidecar research code**. The earlier 2.2.0 and 2.3.1 Tahoe Sidecar research releases remain separate historical experiments; neither produced visible Sidecar video.

### Who needs it

Only users whose Hackintosh connects to an Apple Screen Mirroring receiver while the **Apple device stays black**. Install `FeatureUnlock.kext` with compatible Lilu through the usual OpenCore procedure and add `-cdfxscreen`. An unaffected system does not need this correction.

### Verified result

On the physical X299 running Golden Gate **26B131**, FeatureUnlock **1.4.0** loaded and reported `CDFXScreenSelectorApplied = Yes`, `CDFXScreenSelectorPostWriteVerified = Yes`, and `CDFXScreenSelectorFailClosedReason = none`. The MacBook Pro M1 visibly displayed the X299 desktop. The reverse direction also displayed an image on the X299; this confirms its receiver function, separately from the outgoing sender correction.

![Golden Gate X299 desktop visible on the MacBook Pro M1](https://raw.githubusercontent.com/kgp-macPro/FeatureUnlock-Tahoe/main/Documentation/Images/FeatureUnlock-Golden-Gate-Hack-to-MacBook-Pro.jpg)

![MacBook Pro M1 desktop visible on the X299](https://raw.githubusercontent.com/kgp-macPro/FeatureUnlock-Tahoe/main/Documentation/Images/FeatureUnlock-Golden-Gate-MacBook-Pro-to-Hack.jpg)

These new photographs were taken during the **1.4.0 test**. Camera and location metadata were removed without changing their JPEG image scans.

### Scope

The Golden Gate preflight validates the live AirPlaySender route and the exact target bytes before applying and verifying a three-byte selector change. Unknown layouts fail closed. It has no exact 26B131 build allowlist; other Golden Gate builds and hardware still require validation. An isolated HVF VM also reached the login screen with the candidate.

The Darwin 25 Tahoe Screen source remains the 1.3.1 implementation. **This exact 1.4.0 binary has not yet been regression tested under Tahoe.** An intermittent Tahoe connection with a black Apple receiver remains under investigation. [FeatureUnlock 1.3.1](https://github.com/kgp-macPro/FeatureUnlock-Tahoe/releases/tag/screen-t2-generic-1.3.1) remains available as the directly tested Tahoe binary. This release makes no Sidecar video claim.

### Download and verification

Use the attached **`FeatureUnlock-1.4.0-Screen-Tahoe-GoldenGate.zip`**. GitHub's automatic source archives are not prepared kext packages.

- ZIP SHA-256: `a799172185b1aaa3c3a295ccb545a319b34160620cb8f1f8fe46c5f58566d87e`
- Tested and released kext executable SHA-256: `9ab75f4372528a867717edca550fed0cb65257ef1d7ee9fa7739fe89484fb2fa`

The machine-specific EFI is private and is not included. [Read the full release notes](https://github.com/kgp-macPro/FeatureUnlock-Tahoe/blob/main/RELEASE_NOTES/FeatureUnlock-1.4.0-SCREEN.md).

Thanks to [Khronokernel](https://github.com/khronokernel), the [Acidanthera FeatureUnlock contributors](https://github.com/acidanthera/FeatureUnlock/graphs/contributors), and [vit9696](https://github.com/vit9696) with the [Lilu contributors](https://github.com/acidanthera/Lilu/graphs/contributors) for the upstream foundations. This is an independent project, not an official Acidanthera release.
