# Golden Gate 26B131 Screen route — implementation and validation

**Current release:** [FeatureUnlock 1.4.0 Screen-only](../../RELEASE_NOTES/FeatureUnlock-1.4.0-SCREEN.md) starts from the 1.3.1 Screen-only source. Its exact binary was loaded on the physical X299 with the selector applied and post-write verified; new photographs show visible mirroring in both directions. The original 2.3.1 experiment and its validation sequence below remain a historical route-development record. The Sidecar research source from that experiment is absent from 1.4.0.

## Context

The [HAO-X299 macOS 27 Golden Gate project](https://github.com/kgp-macPro/HAO-X299) had working Control Center Screen Mirroring controls and a successful connection to a MacBook Pro M1, but the MacBook Pro receiver stayed black. The established Tahoe Screen selector used a different AirPlaySender cache and instruction layout and could not simply be assumed correct on Darwin 27.

This change extends the 2.3.1 FeatureUnlock research source with a separate Darwin 27 x86_64 Screen route preflight behind the existing `-cdfxscreen` argument. The repository name stays `FeatureUnlock-Tahoe` for link continuity. The public source for this release is on `main`; the release archive contains the exact physical-test binary.

## Source boundary

- `FeatureUnlock/kern_start.cpp` accepts Darwin 27 only for the explicit Screen request. Unrelated legacy dyld feature patches are disabled on Darwin 27; the Sidecar research module remains Darwin 25-only.
- `FeatureUnlock/screen_t2_preflight.cpp` chooses the Darwin 27 x86_64 shared cache path and the Golden Gate producer/consumer signatures while retaining the existing Darwin 25 path.
- `FeatureUnlock/golden_gate_screen_patterns.hpp` holds masked producer/consumer instruction contexts. Relocations may vary; selector, control flow, call relation, constructor and page relations must still satisfy the preflight.
- The preflight authorizes one vnode, page and offset. The validated-page callback runs after Apple's validator and changes only the three-byte selector instruction, then verifies the post-write bytes. Unknown, changed, duplicated, or early-arriving targets fail closed.
- Golden Gate preflight starts after a 120-second delay because immediate cache access caused an early-root-volume failure in an isolated HVF run. The delay is a current limitation: if the target page arrives first, no correction is applied on that boot.

The patch has no exact 26B131 build allowlist. It is intended to tolerate layout movement only while the whole semantic contract is preserved. It is **not** a blanket compatibility claim for later Golden Gate versions.

## Validation sequence

1. The source change was compiled into a 2.3.1 `FeatureUnlock.kext`, and the candidate executable was reproduced byte-for-byte (`aff7f671483f00ba9c5269e9a84918ff1ae6fbf397afcedc3a8f242d092147b2`).
2. The HVF Golden Gate guest reached its login screen with the candidate loaded and the read-only preflight authorized. No real receiver was connected to that VM.
3. The physical X299 EFI was prepared from its prior working image. Only the FeatureUnlock executable and the `-cdfxscreen` boot argument changed. The complete EFI image was validated and read back with SHA-256 `c9b2d7a1fd2ecc98dc37cbb101f68b5f67eb14a4cffa84d921ff308cde5c3515`. That private EFI is not in this repository or release.
4. The Golden Gate APFS snapshot XID 421804 remained selected. XIDs 416177 and 380024 remained available as fallback points.
5. After the physical boot, the read-only diagnostic reported build 26B131, `CDFXScreenSelectorEligible = Yes`, `CDFXScreenSelectorApplied = Yes`, `CDFXScreenSelectorPostWriteVerified = Yes`, and `CDFXScreenSelectorFailClosedReason = none`.
6. Outgoing X299 → MacBook Pro M1 Screen Mirroring displayed the Golden Gate desktop. Reverse MacBook Pro M1 → X299 mirroring also displayed the MacBook Pro desktop. The reverse result tests the receiver direction and is not attributed to the outgoing Screen patch.

## Boundaries for publication

The visible result is verified on one physical system and one Golden Gate build. The exact combined binary has not been boot-tested under Tahoe. The Darwin 25 code paths are retained, but the reported intermittent Tahoe connection with a black MacBook Pro receiver remains unclassified. Sidecar remains a research path with black video, and Golden Gate Sidecar is not enabled. This release is marked Latest; the established 1.3.1 Tahoe Screen-only release remains the recommended Tahoe download for affected systems.

The two [publication photographs](../Images/FeatureUnlock-Golden-Gate-Hack-to-MacBook-Pro.jpg) and [reverse-direction photograph](../Images/FeatureUnlock-Golden-Gate-MacBook-Pro-to-Hack.jpg) are losslessly stripped of camera and location metadata.
