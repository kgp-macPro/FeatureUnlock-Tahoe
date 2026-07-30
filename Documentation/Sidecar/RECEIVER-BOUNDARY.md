# Sidecar Receiver and RTCP Boundary

## Separate historical baseline

Sidecar was black from the beginning of testing on this Hackintosh; no
previously working visible native Sidecar baseline exists for it. The
Sidecar condition predates the later outgoing Screen Mirroring regression.
The Screen route correction restored Screen Mirroring but did not restore
Sidecar.

The two investigations have useful architectural overlap in Apple
display-transmission, bridgeOS/T2-routing, encoder-policy, and
receiver-feedback components. They do not have a proved common historical
cause, do not use the same mutation, and do not follow the same runtime path.

## State progression

The native MacPro7,1 sender state selected a remote bridgeOS/T2 compression
route, found no usable expected device, failed before a usable encoder
pipeline, and left the iPad black.

The exact 25F84 research policy changed that state to:

```text
payload 123 / codec type 100 / H.264
  -> local VideoProcessing / VideoToolbox path
  -> local VTEncoderXPCService
  -> RTP setup and media transmission
  -> limited FIR-bearing receiver feedback
  -> no sustained RTCP feedback
  -> configured timeout
  -> SidecarErrorDomain (-401)
  -> black iPad
```

This moves the observed failure boundary forward. It does not establish why
the receiver stops progressing.

## Proven sender progress

The detailed 25F84 FeatureUnlock 2.1.0 research archive established:

- coordinated local platform policy;
- payload 123 / codec type 100 / H.264;
- local AppleGVA encoder creation;
- first keyframes;
- packetization;
- hundreds of encoded frames;
- thousands of packets and millions of media bytes.

The later FeatureUnlock 2.2.0 integration archive independently retained the
exact policy application, H.264/payload configuration, local
`VTEncoderXPCService` activation, RTP setup, limited receiver feedback, RTCP
timeout, retries, and black output. It did not repeat every detailed 2.1.0
encoder counter.

## First explicit failing boundary

In the detailed 2.1.0 trace, most stream attempts received one receiver
report:

```text
Fraction=000, Lost=1, Jitter=0, RTT=0.250, FIR=1
```

Continuing feedback did not arrive. The configured eight-second RTCP timeout
then produced `SidecarErrorDomain (-401)` and automatic reconstruction. The
2.2.0 combined run reproduced the same qualitative limited-FIR/timeout
boundary.

The correct statement is not “no feedback.” Media was sent and limited
receiver-originated feedback arrived, but stable receiver progress did not
follow.

## Unresolved comparison targets

The retained Mac-side evidence does not isolate:

- exact SPS/PPS bytes or receiver parameter-set acceptance;
- exact IDR contents and NAL ordering;
- H.264 profile or level details;
- RTP fragmentation, aggregation, marker, or payload-byte layout;
- tile, crop, clean-aperture, VUI, or color-metadata interpretation;
- receiver decoder creation or initialization;
- receiver frame decode;
- sustained RTCP behavior;
- final frame presentation;
- AMD/AppleGVA-specific output differences.

These are hypotheses or comparison targets, not proved causes. Usage 42 is
not a proved independent cause.

## Why a working non-T2 Intel control matters

A healthy Apple-silicon or T2/HEVC trace uses a different codec and encoder
architecture. It is useful as a secondary reference but cannot establish the
native working Intel H.264 contract.

A functioning genuine Intel Mac without T2, preferably using local H.264 /
payload 123 on 25F84, could provide a direct comparison for sender format,
encoder backend, receiver feedback, retry, and teardown. Mac-side logs still
may not expose exact parameter-set bytes, iPad decoder creation, or final
presentation internals.

See
[Working Non-T2 Sidecar Reference Log Request](WORKING-NON-T2-REFERENCE-LOG-REQUEST.md).
Collecting such a trace may narrow the research boundary; it does not
guarantee a Sidecar fix.
