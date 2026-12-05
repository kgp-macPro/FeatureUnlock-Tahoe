# FeatureUnlock 2.3.1 — Golden Gate Screen Mirroring

> Historical record: this combined Screen/Sidecar-source release was superseded
> by the [FeatureUnlock 1.4.0 Screen-only release](FeatureUnlock-1.4.0-SCREEN.md).
> The 2.3.1 Golden Gate release asset is no longer distributed. The separate
> Tahoe 2.3.1 Sidecar research release remains a historical developer download.

**Visible Screen Mirroring from our X299 Hackintosh to a MacBook Pro M1 now works on macOS 27 Golden Gate build 26B131.** This result came from the [HAO-X299 Golden Gate project](https://github.com/kgp-macPro/HAO-X299). The repository keeps its established `FeatureUnlock-Tahoe` address while the project now documents both Tahoe and Golden Gate.

**Who needs this correction:** only users whose Hackintosh connects to an Apple Screen Mirroring receiver but leaves the Apple device's display black. If outgoing Hackintosh → Apple-device mirroring already shows an image, do not install this Screen route correction or add `-cdfxscreen` for it.

This was the earlier combined Golden Gate release. It starts from the 2.3.1 research source and adds the Golden Gate Screen correction. The Tahoe Screen fix remains. The Tahoe Sidecar research path also remains in the kext as an experimental basis for interested developers; it has not produced visible video under Tahoe and is **not enabled or supported under Golden Gate**. The earlier 2.3.1 Sidecar research release has a separate tag and archive. This archive contains the exact `FeatureUnlock.kext` binary used in the successful physical boot, so its embedded version remains `2.3.1`. [FeatureUnlock 1.3.1](https://github.com/kgp-macPro/FeatureUnlock-Tahoe/releases/tag/screen-t2-generic-1.3.1) remains the recommended Tahoe Screen-only download for affected systems.

## Visible result

| Direction | Physical observation |
|---|---|
| **Golden Gate X299 → MacBook Pro M1** | The MacBook Pro displayed the colorful Golden Gate desktop, rather than a black receiver screen. The Golden Gate `-cdfxscreen` patch was applied and post-write verified on this boot. |
| **MacBook Pro M1 → X299** | The X299 display showed the blue MacBook Pro desktop. This confirms visible reception in the reverse direction; the sender-side Golden Gate correction is not required for this direction. |

Both photos show *About This Hack* on the respective desktop. The photograph files in the repository have their camera and location metadata removed without changing the JPEG image scan.

![Golden Gate Hackintosh desktop visible on the MacBook Pro M1 receiver](../Documentation/Images/FeatureUnlock-Golden-Gate-Hack-to-MacBook-Pro.jpg)

![MacBook Pro M1 desktop visible on the X299 receiver](../Documentation/Images/FeatureUnlock-Golden-Gate-MacBook-Pro-to-Hack.jpg)

## Correction and scope

- The opt-in `-cdfxscreen` boot argument selects a separate Darwin 27 x86_64 AirPlaySender Screen preflight. The Tahoe Screen path remains selected on Darwin 25.
- The preflight resolves the active shared cache and validates a unique producer, consumer, native classic Screen constructor, shared route selector, target page, and expected bytes. The subsequent page callback changes only the three selector bytes and verifies the result. Unrecognized or ambiguous layouts fail closed.
- The Golden Gate logic uses semantic checks and masked relocations rather than a hard-coded 26B131 UUID or build-number allowlist. That design does **not** make untested future builds automatically validated.
- On Darwin 27, unrelated legacy FeatureUnlock patch sets and the Tahoe Sidecar research path remain inactive. Use only `-cdfxscreen` for this Golden Gate correction; do not enable `-cdfxsidecar`. Sidecar remains an unsuccessful Tahoe experiment, not a Golden Gate feature.
- A delayed preflight avoids accessing the Golden Gate cache while early root-volume setup is incomplete. If the target page appears before authorization, that boot fails closed; the status must be checked before interpreting a black receiver.

The [implementation and validation report](../Documentation/Screen-Mirroring/GOLDEN-GATE-26B131-SCREEN-ROUTE.md) records the source and test boundary in detail.

## Test evidence

- HVF virtual-machine boot reached the Golden Gate login screen with the candidate loaded; the VM did not have a physical MacBook Pro Screen Mirroring test.
- On the physical X299, the complete deployed EFI was read back as SHA-256 `c9b2d7a1fd2ecc98dc37cbb101f68b5f67eb14a4cffa84d921ff308cde5c3515` before the boot test. This is a private machine-specific EFI image and is **not** a release asset.
- The post-boot diagnostic reported build `26B131`, `CDFXScreenSelectorApplied = Yes`, `CDFXScreenSelectorPostWriteVerified = Yes`, `CDFXScreenSelectorTargetPageObserved = Yes`, and `CDFXScreenSelectorFailClosedReason = none`.
- The user then confirmed the visible Hackintosh desktop on the MacBook Pro and the visible reverse-direction image in the photographs above.

## Use and limits

Use the included kext with a compatible Lilu and the usual OpenCore kext loading procedure. Add `-cdfxscreen` only when testing the affected outgoing Screen Mirroring path. On Golden Gate, this is the only FeatureUnlock-specific boot argument validated for this release. Back up the current EFI and keep a known-good boot option before replacing a working kext. To revert, restore the previous kext and remove `-cdfxscreen` if it was added for this release.

This physical result covers **one X299 system and Golden Gate build 26B131**. Other hardware and future Golden Gate builds require their own validation. The combined binary has **not** yet been regression tested under Tahoe. The existing Tahoe Screen and optional Sidecar research code is retained, but an intermittent Tahoe boot that connects with a black receiver remains unexplained. This release does not claim to fix that Tahoe issue or Sidecar video.

## Artifact identity

| Item | SHA-256 |
|---|---|
| Tested and released `FeatureUnlock` executable | `aff7f671483f00ba9c5269e9a84918ff1ae6fbf397afcedc3a8f242d092147b2` |
| `FeatureUnlock-2.3.1-GoldenGate-Screen.zip` | `0a59a2db4dbeab9878f8bc262617627f52837bff4e84fe1550080ef0ab228522` |

Independent FeatureUnlock-derived project. [Upstream FeatureUnlock](https://github.com/acidanthera/FeatureUnlock), Apple, and OCLP do not endorse this release.
