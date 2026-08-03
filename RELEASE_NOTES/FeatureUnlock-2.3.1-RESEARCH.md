# FeatureUnlock 2.3.1 — Generic Screen T2 + Generic Darwin 25 Sidecar Research Preview

> [!WARNING]
> This is an experts-only developer research preview, not a functional
> Sidecar fix. The final observed Sidecar connection was stable during
> testing, but visible video remained black.

FeatureUnlock 1.3.1 remains the recommended Screen Mirroring release.
FeatureUnlock 2.3.1 combines the generic Screen component version 1.3.1 with
the generic, fail-closed Darwin-25 Sidecar research preflight version 2.3.1.

FeatureUnlock 2.2.0 remains available as the historical exact-25F84 Sidecar
research implementation and runtime reference. FeatureUnlock 2.3.1 is
preferred for future developer Sidecar research.

## Runtime result

Runtime validation covered:

- macOS 26.5 / 25F71;
- macOS 26.5.2 / 25F84; and
- macOS 26.6 / 25G72.

On every tested build:

- the production split-cache parser and cache validation succeeded;
- VideoProcessing resolved semantically from subcache `.01`;
- exactly one complete original candidate and zero replacements were found;
- exactly two image-wide helper callers were verified;
- the exact policy mutation applied and post-write verification succeeded;
- Screen Mirroring worked before and after the Sidecar session;
- the final observed Sidecar connection was stable; and
- visible iPad video remained black.

Stable connection is not functional video. Sidecar functionality remains
unresolved.

## Parser correction

FeatureUnlock 2.3.0's production parser incorrectly expected the child and
main `sharedRegionStart` values to be equal. FeatureUnlock 2.3.1 uses
overflow-safe arithmetic and requires:

```text
main.sharedRegionStart + entry.cacheVMOffset
    == subcacheHeader.sharedRegionStart
    == firstMapping.address
```

This production relation, semantic image discovery, candidate uniqueness,
immutable authorization, exact write, post-write verification, and rollback
all fail closed on mismatch.

The mutation remains exactly `74 37 -> 90 90`. It neutralizes only the
MacPro7,1 immediate-true branch and falls through to Apple's native
`BridgeEncode` policy. It does not force codec, payload, usage, `request_hw`,
encoder backend, or media format.

## Scope and warnings

- Darwin 25, x86_64, explicit `-cdfxsidecar`, exact MacPro7,1 SMBIOS, and the
  documented Hackintosh expected-T2-absence research contract are required.
- Do not use this research path on genuine Apple MacPro7,1 hardware.
- Future Darwin-25 builds remain independent fail-closed compatibility tests.
- Normal Screen-only users should use FeatureUnlock 1.3.1.
- This package is an independent project and is not an official Apple,
  Acidanthera, or OCLP release.

The new focused 25F84 and 25G72 multi-attempt captures recorded payload 123,
codec type 100, RTP, RTCP, FIR, timeout, earlier `SidecarErrorDomain (-401)`
retry, first-keyframe, disconnect, and teardown markers. The disconnect and
teardown markers belong to those retained multi-attempt captures and
operator-controlled session closure; they do not show that the final observed
connection spontaneously failed. The captures did not contain literal
H.264/H264, `VTEncoderXPCService`, `VCPRealtimeEncoder`, SPS, PPS, IDR, or NAL
markers. No focused Sidecar media log was retained for 25F71.

Historical FeatureUnlock 2.2.0 evidence separately recorded the exact 25F84
local H.264 / payload-123 / codec-100 / `VTEncoderXPCService` / RTP / FIR /
RTCP-timeout / `-401` boundary. That historical evidence is not reattributed
to all three FeatureUnlock 2.3.1 runs.

## Download and verification

Release tag: `sidecar-research-2.3.1-darwin25`

Release classification: Pre-release — FeatureUnlock 1.3.1 remains Latest

Prepared asset:
`FeatureUnlock-2.3.1-Generic-Sidecar-Research-Darwin25-EXPERTS-ONLY.zip`

GitHub's automatically generated Source code ZIP and tar.gz archives are not
the prepared `FeatureUnlock.kext` package. Read `README-FIRST.txt`,
`SIDECAR-RESEARCH-WARNING.txt`, `MANIFEST.txt`, and `SHA256SUMS.txt` before
examining or using the package. The final ZIP SHA-256 is published in the
GitHub release body. The `SHA256SUMS.txt` included in the package verifies
the payload files and the `FeatureUnlock.kext` bundle contents.

- [Project README](https://github.com/kgp-macPro/FeatureUnlock-Tahoe/blob/sidecar-research-2.3.1-darwin25/README.md)
- [Implementation report](https://github.com/kgp-macPro/FeatureUnlock-Tahoe/blob/sidecar-research-2.3.1-darwin25/Documentation/Sidecar/FEATUREUNLOCK_2.3.1_GENERIC_DARWIN25_SIDECAR_RESEARCH_IMPLEMENTATION_AND_BUILD_REPORT.md)
- [Runtime report](https://github.com/kgp-macPro/FeatureUnlock-Tahoe/blob/sidecar-research-2.3.1-darwin25/Documentation/Sidecar/FEATUREUNLOCK_2.3.1_25F71_25F84_25G72_THREE_BUILD_RUNTIME_VALIDATION_AND_CONCLUSION.md)
