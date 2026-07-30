# Sidecar Research Status

## Status

**Experts-only pre-release research. Exact macOS 26.5.2 build 25F84 only.
Not a Sidecar fix.**

The research branch combines the byte-identical FeatureUnlock 1.3.1 Generic
Screen module with one exact VideoProcessing policy mutation for a
MacPro7,1-identity Hackintosh without the expected T2/bridgeOS device. The
combined FeatureUnlock 2.2.0 package was runtime tested only on the documented
25F84 X299 system.

## Historical separation from Screen Mirroring

Sidecar had produced black iPad output from the beginning of testing on this
Hackintosh. There is no previously working visible native Sidecar baseline
for this system. That condition predated and was historically separate from
the later unexpected outgoing Screen Mirroring regression.

The successful AirPlaySender Screen route correction did not restore Sidecar,
and the exact Sidecar policy mutation is not the Screen selector mutation.
The Screen investigation provided useful architectural and methodological
evidence because the paths touch neighboring Apple display-transmission,
bridgeOS/T2-routing, encoder-policy, and receiver-feedback boundaries. That
overlap does not prove an identical fault or a shared historical cause.

## Mutation

| Field | Value |
|---|---|
| VideoProcessing UUID | `66734A51-84D2-33A7-81A7-234A6EB364F2` |
| Subcache | `dyld_shared_cache_x86_64h.01` |
| Page | `0x1276C000` |
| Context offset | `0x24D` |
| Branch offset | `0x28A` |
| Mutation | `74 37 -> 90 90` |

It neutralizes only the MacPro7,1 immediate-true branch and falls through to
Apple's unchanged generic `BridgeEncode` policy. The changed helper is shared
by multiple VideoProcessing consumers and is not intrinsically Sidecar-only.

## Native failing state and research state

Earlier/native failing sender state:

```text
remote bridgeOS/T2 route
  -> no usable expected device
  -> VCP compression failure
  -> black iPad
  -> no functional output
```

FeatureUnlock 2.2.0 research state:

```text
payload 123
  -> codec type 100 / H.264
  -> local VTEncoderXPCService
  -> RTP setup
  -> limited FIR-bearing feedback
  -> no sustained RTCP feedback
  -> timeout / error -401
  -> black iPad
  -> no functional output
```

The experiment moved the observed boundary beyond remote encoder selection
and into the receiver-feedback/presentation area. It did not prove the exact
remaining defect.

## Runtime integration result

On 25F84, with `-cdfxscreen` and `-cdfxsidecar` active in one boot:

1. the exact Sidecar policy mutation applied and post-write verified;
2. Screen Mirroring A produced visible functional output;
3. Sidecar reached payload 123, codec type 100, H.264, local
   `VTEncoderXPCService`, RTP setup, limited FIR feedback, RTCP timeout,
   error `-401`, and black iPad output;
4. Screen Mirroring B again produced visible functional output.

No Screen/Sidecar cross-interference was observed in this bounded sequence.
The combined package was not tested on 25F71 or 25G72.

The earlier detailed 2.1.0 archive additionally established local AppleGVA
encoder creation, first keyframes, packetization, hundreds of frames, and
millions of media bytes for the same policy intervention. Those detailed
counters were not remeasured by the narrower 2.2.0 integration archive.

## Remaining boundary

Visible Sidecar output remains absent. The earliest explicit remaining
boundary is loss of sustained receiver feedback followed by RTCP timeout.
Possible comparison targets include SPS/PPS behavior, profile/level,
IDR/NAL construction, RTP packetization, tile/crop metadata, VUI/color
metadata, receiver decoder initialization, sustained RTCP feedback, final
presentation, or encoder-backend differences. These are research hypotheses,
not established causes.

Usage 42 is retained in the successful local-encoder trace and is not a
demonstrated independent cause.

## Working reference request

A functioning genuine non-T2 Intel Sidecar trace, preferably local H.264 /
payload 123 on 25F84, could distinguish native sender-format,
encoder-backend, and RTCP behavior. It may narrow the boundary but is not
guaranteed to expose exact SPS/PPS, receiver decoder creation, or final
presentation state and does not guarantee a fix.

Eligibility, privacy limits, and the focused collection procedure are in
[Working Non-T2 Sidecar Reference Log Request](WORKING-NON-T2-REFERENCE-LOG-REQUEST.md).

## Publication role

The release and branch are for expert review and controlled reproduction
only. The prepared package is a pre-release, not a normal or production-ready
Sidecar release. It does not support 25F71 or 25G72 Sidecar and must not be
enabled on a genuine Apple MacPro7,1. It is not a general FeatureUnlock
replacement, even when `-cdfxsidecar` is absent. Within the exact documented
25F84/MacPro7,1-identity Hackintosh research scope, an expert may load 2.2.0
and enable only the independently gated component required for the intended
experiment. That implementation property is not standalone
`-cdfxsidecar`-only runtime validation: the retained combined integration
evidence used both `-cdfxscreen` and `-cdfxsidecar`. Systems outside this
exact research scope should not use 2.2.0.
