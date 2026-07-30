> [!CAUTION]
> RESEARCH PREVIEW FOR EXPERIENCED DEVELOPERS ONLY.
> THIS IS NOT A SIDECAR FIX.

This is an independent FeatureUnlock-derived release. It is not an official
Acidanthera release.

The combined FeatureUnlock 2.2.0 package was runtime tested only under
macOS 26.5.2 / 25F84. The tested system used MacPro7,1 SMBIOS identity on the
documented X299 Hackintosh without the expected T2/bridgeOS device.

The Sidecar black-screen condition was not created by the later Screen
Mirroring regression. Sidecar had remained nonfunctional from the beginning
of testing on this Hackintosh and has no previously working visible baseline
here. FeatureUnlock 2.2.0 combines the proven generic Screen correction with
a separate exact Sidecar research module only to test independent behavior
and possible cross-interference in one controlled 25F84 boot. The modules use
different mutations and do not imply one original failure or a proved common
cause.

Never enable `-cdfxsidecar` on a genuine Apple MacPro7,1. The Sidecar mutation
affects a shared VideoProcessing platform-policy helper and is not
intrinsically Sidecar-only. The iPad remains black, functional Sidecar was not
achieved, and the receiver/RTCP/presentation boundary remains unresolved.
This package is not for normal production use and must not be used as a
general FeatureUnlock replacement, even when `-cdfxsidecar` is absent.
It may be used only for the exact documented 25F84/MacPro7,1-identity
Hackintosh Sidecar research scope.

## Download

**[Download FeatureUnlock 2.2.0 — experts-only Sidecar research](https://github.com/kgp-macPro/FeatureUnlock-Tahoe/releases/download/sidecar-research-2.2.0-25F84/FeatureUnlock-2.2.0-Sidecar-Research-25F84-EXPERTS-ONLY.zip)**

Download the explicitly named prepared ZIP asset:

```text
FeatureUnlock-2.2.0-Sidecar-Research-25F84-EXPERTS-ONLY.zip
```

GitHub's automatically generated **Source code (zip)** and **Source code
(tar.gz)** archives are source snapshots, not the prepared
`FeatureUnlock.kext` research package.

Final ZIP SHA-256:

```text
FINAL_ZIP_SHA256_TO_BE_INSERTED_AFTER_PUBLICATION_FINALIZATION
```

## Critical scope warning

- Combined-package runtime testing: macOS 26.5.2 / 25F84 only.
- Tested identity: MacPro7,1 on the documented X299 Hackintosh.
- Sidecar research authorization: exact 25F84 VideoProcessing image and
  context only.
- Sidecar support on 25F71, 25G72, another build, or another identity is not
  claimed.
- The Sidecar matcher is not generic.
- The shared VideoProcessing policy can affect consumers other than Sidecar.
- Never use `-cdfxsidecar` on a genuine Apple MacPro7,1.
- The iPad remained black; this is not a Sidecar fix.

## Independently gated components

### `-cdfxscreen`

- The Screen module is byte-identical in source to FeatureUnlock 1.3.1.
- It performs the same generic Darwin-25 AirPlaySender preflight and exact
  three-byte selector mutation.
- Visible Screen Mirroring succeeded in the tested 25F84 environment.

### `-cdfxsidecar`

- Optional exact 25F84 MacPro7,1 sender-path research.
- Applies one exact `74 37 -> 90 90` VideoProcessing policy mutation.
- Independently matched, verified, diagnosed, and fail-closed.
- Unresolved, not generic, not production-ready, and not a Sidecar fix.

Either opt-in can remain absent. The combined runtime evidence covers only
the configuration with both arguments active.

Within the exact documented research scope, an expert may enable only the
component required for the intended experiment. This independent gating is an
implementation property, not evidence of a standalone `-cdfxsidecar`-only
runtime validation. The retained Screen A -> Sidecar -> Screen B integration
test used both `-cdfxscreen` and `-cdfxsidecar`.

## Exact integration-test sequence

In one 25F84 boot with both `-cdfxscreen` and `-cdfxsidecar`:

1. The exact Sidecar policy mutation applied and was post-write verified.
2. Screen Mirroring A produced visible functional output.
3. Sidecar reached:
   - payload 123;
   - codec type 100;
   - H.264;
   - local `VTEncoderXPCService`;
   - the local media sender path;
   - RTP setup;
   - limited FIR feedback;
   - RTCP timeout;
   - error `-401`;
   - black iPad output.
4. Screen Mirroring B again produced visible functional output.

Screen Mirroring worked before and after the Sidecar attempt. No
Screen/Sidecar cross-interference was observed in that captured sequence.
The claim is limited to the single tested boot and platform.

The Sidecar sender path advanced beyond the earlier remote bridgeOS/VCP `-18`
boundary. Receiver presentation was not achieved.

## Current unresolved boundary

The research state reaches local H.264 configuration, local encoder-service
activation, RTP setup, media transmission in the retained detailed proof,
and limited FIR-bearing feedback. Sustained receiver feedback does not
continue, the configured RTCP timeout fires, Sidecar reports `-401`, and the
iPad remains black.

The evidence does not establish exact SPS/PPS or IDR contents, NAL/RTP layout,
receiver parameter-set acceptance, iPad decoder creation, frame decode, or
final presentation. Parameter sets, profile/level, packetization, tile/crop,
color/VUI, encoder-backend, decoder, feedback, and presentation differences
remain comparison targets—not proved causes.

## Required boot arguments

Enable only the component or components required for the intended test:

```text
-cdfxscreen
-cdfxsidecar
```

- `-cdfxscreen` requests the Generic Screen T2 path.
- `-cdfxsidecar` requests the exact 25F84 Sidecar research policy.

The retained Screen A -> Sidecar -> Screen B integration sequence used both
arguments. The components remain independently gated.

Do not use `-cdfxsidecar` for ordinary Screen Mirroring or on a genuine Apple
MacPro7,1.

## Installation warning

1. Prefer FeatureUnlock 1.3.1 if only the working Screen Mirroring remedy is
   required.
2. Download the explicitly named 2.2.0 prepared ZIP only for the exact
   experts-only 25F84 research scope.
3. Verify its SHA-256 and inspect both `README-FIRST.txt` and
   `SIDECAR-RESEARCH-WARNING.txt`.
4. Confirm the build, MacPro7,1 Hackintosh identity, absence of the expected
   T2/bridgeOS device, and intended boot arguments.
5. Install the unsigned `FeatureUnlock.kext` with a compatible `Lilu.kext`
   using the normal OpenCore or equivalent kext-loading workflow.
6. Verify both independent diagnostic families before initiating either
   Screen Mirroring or Sidecar research.

The validated environment used OpenCore 1.0.7 and Lilu 1.7.2.
CryptexFixup 1.0.6 was also present for reproducibility but is not a
mandatory FeatureUnlock-Tahoe dependency.

## Working reference logs requested

The highest-value control is a healthy trace from a genuine Intel Mac without
an Apple T2 Security Chip, with visibly functioning Sidecar and preferably a
working local H.264 / payload-123 path on 25F84.

Read the
[Working Non-T2 Sidecar Reference Log Request](https://github.com/kgp-macPro/FeatureUnlock-Tahoe/blob/sidecar-research-2.2.0-25F84/Documentation/Sidecar/WORKING-NON-T2-REFERENCE-LOG-REQUEST.md)
before collecting or sharing evidence.

Do not publicly upload a raw sysdiagnose, full logarchive, unreviewed
collector output, serial number, account identifier, personal device name, or
network identifier. Manually inspect every file and follow the privacy
instructions before sharing. A healthy trace may narrow the boundary; it
does not guarantee a Sidecar fix.

## Verification

Calculate the downloaded ZIP hash:

```sh
shasum -a 256 FeatureUnlock-2.2.0-Sidecar-Research-25F84-EXPERTS-ONLY.zip
```

Compare the downloaded ZIP hash with the final SHA-256 published above. After
extracting the archive, use the included `SHA256SUMS.txt` to verify the
individual package files. Inspect `README-FIRST.txt` and
`SIDECAR-RESEARCH-WARNING.txt`, then confirm that this is the exact 2.2.0
research package rather than the recommended 1.3.1 release or GitHub's
generated Source code archive.

After boot, verify:

- Screen component diagnostic version 1.3.1;
- validated Screen preflight and post-write verification when requested;
- Sidecar component version 2.2.0;
- exact 25F84 Sidecar identity, one original, zero replacements, applied
  mutation, post-write verification, and no fail-closed reason when requested;
- independent component states and expected boot-argument gating.

## Documentation

- [Project README](https://github.com/kgp-macPro/FeatureUnlock-Tahoe/blob/sidecar-research-2.2.0-25F84/README.md)
- [Sidecar research status](https://github.com/kgp-macPro/FeatureUnlock-Tahoe/blob/sidecar-research-2.2.0-25F84/Documentation/Sidecar/RESEARCH-STATUS.md)
- [Receiver and RTCP boundary](https://github.com/kgp-macPro/FeatureUnlock-Tahoe/blob/sidecar-research-2.2.0-25F84/Documentation/Sidecar/RECEIVER-BOUNDARY.md)
- [Expert warning](https://github.com/kgp-macPro/FeatureUnlock-Tahoe/blob/sidecar-research-2.2.0-25F84/Documentation/Sidecar/EXPERT-WARNING.md)
- [Working non-T2 reference request](https://github.com/kgp-macPro/FeatureUnlock-Tahoe/blob/sidecar-research-2.2.0-25F84/Documentation/Sidecar/WORKING-NON-T2-REFERENCE-LOG-REQUEST.md)
- [Screen test matrix](https://github.com/kgp-macPro/FeatureUnlock-Tahoe/blob/sidecar-research-2.2.0-25F84/Documentation/Screen-Mirroring/TEST-MATRIX.md)
- [Building](https://github.com/kgp-macPro/FeatureUnlock-Tahoe/blob/sidecar-research-2.2.0-25F84/Documentation/BUILDING.md)

This project preserves upstream FeatureUnlock attribution and license. It is
maintained independently and is not endorsed by Acidanthera, OpenAI, Apple,
OCLP, or OpenIntelWireless.

## Recommended stable alternative

[FeatureUnlock 1.3.1 — Generic Screen T2](https://github.com/kgp-macPro/FeatureUnlock-Tahoe/releases/tag/screen-t2-generic-1.3.1)
is the recommended release for the working Screen Mirroring remedy.

Use FeatureUnlock 1.3.1 instead when only the working Screen Mirroring remedy
is required.
