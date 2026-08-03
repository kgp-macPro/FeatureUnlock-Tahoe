# FeatureUnlock 2.3.1 Three-Build Runtime Validation and Conclusion

## Objective and evidence boundary

This report records the completed FeatureUnlock 2.3.1 Screen -> Sidecar ->
Screen runtime sequence on macOS 26.5 / 25F71, macOS 26.5.2 / 25F84, and
macOS 26.6 / 25G72.

It distinguishes machine-derived FeatureUnlock diagnostics, human-observed
visual results, historical FeatureUnlock 2.2.0 media-path evidence, and
unproven downstream hypotheses. No raw logs, Apple binaries, device
identifiers, private paths, or storage metadata are published here.

## Implementation identity

- Overall version: `2.3.1`
- Screen diagnostic version: `1.3.1`
- Sidecar diagnostic version: `2.3.1`
- Authoritative private source commit:
  `aa4d89a8b937a0846023c789017868c2b37109a9`
- Public implementation commit:
  `467a49df628fae00e53f0f130b7c7349f6a78e7d`
- Private validation result: `479/479 PASS`

The generic Screen source remained byte-identical to FeatureUnlock 1.3.1.
The Sidecar parser correction retained the complete semantic contract and
the exact `74 37 -> 90 90` mutation.

The three retained runtime sessions used the authoritative private 2.3.1
validation build, whose loaded Mach-O UUID was
`EE0CC666-8917-3E54-904B-AE824B00791B`. The public release candidate was
independently rebuilt from the source-identical public implementation commit
`467a49df628fae00e53f0f130b7c7349f6a78e7d`; its Mach-O UUID is
`1E9BB9A9-FBAF-3A6B-88DE-A0832AE9B84C` and its executable SHA-256 is
`a6902a670cb41e5d9e28e4f58de98e48c3ae80936cfef799a578044814c1736f`.
The differing Mach-O UUID and executable hash are expected. Source
identities, versions, architecture, tests, and packaged bundle contents were
independently verified. The public binary itself was not the binary used in
the completed runtime sessions.

## Test method

Each system used the same controlled order with both `-cdfxscreen` and
`-cdfxsidecar` active:

1. verify FeatureUnlock and preflight diagnostics;
2. run Screen Mirroring A and observe the Apple receiver;
3. run Sidecar and observe connection stability and visible iPad output;
4. stop Sidecar;
5. run Screen Mirroring B and observe the Apple receiver;
6. preserve the final FeatureUnlock diagnostics and focused evidence.

Independent component gating is an implementation property. These combined
runtime sessions do not establish a standalone `-cdfxsidecar`-only runtime
validation.

## Normalized machine evidence

| Result | 25F71 | 25F84 | 25G72 |
|---|---|---|---|
| Product version / build | macOS 26.5 / 25F71 | macOS 26.5.2 / 25F84 | macOS 26.6 / 25G72 |
| FeatureUnlock loaded version | 2.3.1 | 2.3.1 | 2.3.1 |
| Loaded Mach-O UUID | `EE0CC666-8917-3E54-904B-AE824B00791B` | `EE0CC666-8917-3E54-904B-AE824B00791B` | `EE0CC666-8917-3E54-904B-AE824B00791B` |
| Screen / Sidecar diagnostic versions | 1.3.1 / 2.3.1 | 1.3.1 / 2.3.1 | 1.3.1 / 2.3.1 |
| Requested and eligible | yes | yes | yes |
| Exact MacPro7,1 gate | passed | passed | passed |
| Expected-T2-absence manual research contract | passed | passed | passed |
| Production parser | success | success | success |
| Cache validation | success | success | success |
| Metadata failure field | none | none | none |
| Source subcache | `.01` | `.01` | `.01` |
| Original / replacement candidates | 1 / 0 | 1 / 0 | 1 / 0 |
| Image-wide helper callers | 2 | 2 | 2 |
| Sidecar stage | post-write-verified | post-write-verified | post-write-verified |
| Sidecar mutation applied | yes | yes | yes |
| Sidecar fail-closed reason | none | none | none |
| Screen exact original page | matched | matched | matched |
| Screen stage | post-write-verified | post-write-verified | post-write-verified |
| Screen fail-closed reason | none | none | none |

The cache and image UUIDs are diagnostic identities, not allowlists:

| Build | Main cache UUID | Source-subcache UUID | VideoProcessing UUID |
|---|---|---|---|
| 25F71 | `97B9420F-4A5E-3C1F-81F8-68A9B02CD063` | `24FF6C25-4A1A-38AA-ADA1-F3687F525AA1` | `66734A51-84D2-33A7-81A7-234A6EB364F2` |
| 25F84 | `7C732BA8-8D23-35B2-9900-285E39708302` | `5C87C1D2-4A3D-3E9C-9C89-D927AAF98760` | `66734A51-84D2-33A7-81A7-234A6EB364F2` |
| 25G72 | `4B449604-7846-3655-8047-E8E50C40D7B1` | `B11918B9-FB7B-3A9A-BF97-53AD9BD9EADF` | `8E8C57D2-8B1D-3E98-AE0E-1F0370A8FC0C` |

All three builds resolved VideoProcessing semantically from `.01`. Different
cache and image identities did not require a build list, UUID allowlist,
fixed page, or fixed offset.

## Human-observed runtime results

### macOS 26.5 / 25F71

- FeatureUnlock 2.3.1 loaded and the generic Sidecar production parser,
  authorization, mutation, and post-write verification succeeded.
- During the first two Screen Mirroring attempts, remote output on the
  MacBook Pro M1 was visible while only the local sender-side Screen
  Mirroring window temporarily showed a gear indicator.
- This was not the documented receiver black-screen failure. No
  FeatureUnlock causality was established.
- Three later pre-Sidecar sessions were fully normal: MacBook Pro M1, the
  established Apple TV receiver, then MacBook Pro M1.
- Sidecar established a stable connection to the tested iPad, but its visible
  video remained black and the connection did not spontaneously disconnect.
- The final post-Sidecar Screen Mirroring session to the MacBook Pro M1 was
  fully functional.

### macOS 26.5.2 / 25F84

- FeatureUnlock 2.3.1 loaded and the generic Sidecar production parser,
  authorization, mutation, and post-write verification succeeded.
- Screen Mirroring A to the MacBook Pro M1 produced visible output.
- Sidecar established a stable connection to the tested iPad, but its visible
  video remained black and the connection did not spontaneously disconnect.
- Screen Mirroring B again produced visible output.

### macOS 26.6 / 25G72

- FeatureUnlock 2.3.1 loaded and the generic Sidecar production parser,
  authorization, mutation, and post-write verification succeeded.
- Screen Mirroring A to the MacBook Pro M1 produced visible output.
- Sidecar established a stable connection to the tested iPad, but its visible
  video remained black and the connection did not spontaneously disconnect.
- Screen Mirroring B again produced visible output.

Stable connection describes session behavior only. It does not mean Sidecar
video was usable or partly functional.

## Focused media-marker audit

| Marker | 25F71 | 25F84 | 25G72 |
|---|---|---|---|
| Focused Sidecar media log retained | no | yes | yes |
| Payload 123 | not captured | present | present |
| Tx/Rx codec type 100 | not captured | present | present |
| RTP | not captured | present | present |
| RTCP | not captured | present | present |
| FIR | not captured | present | present |
| Timeout markers | not captured | present | present |
| Earlier `SidecarErrorDomain (-401)` retry cycles | not captured | present | present |
| First-keyframe text | not captured | present | present |
| Disconnect / teardown | not captured | present | present |
| Literal H.264 or H264 | not captured | absent | absent |
| `VTEncoderXPCService` | not captured | absent | absent |
| `VCPRealtimeEncoder` | not captured | absent | absent |
| SPS / PPS / IDR / NAL | not captured | absent | absent |

No focused Sidecar media log was retained for 25F71. Absence from a focused
capture is not proof that a packet, frame, codec, or encoder event did not
occur.

The earlier exact FeatureUnlock 2.2.0 25F84 evidence separately recorded a
local H.264, payload-123, codec-100, local `VTEncoderXPCService`, RTP, limited
FIR, RTCP-timeout, `-401`, black-video boundary. That historical result is not
silently reattributed to all three FeatureUnlock 2.3.1 runs.

## Accepted conclusions

The retained evidence supports these conclusions:

1. FeatureUnlock 2.3.1 loaded on 25F71, 25F84, and 25G72.
2. The corrected production parser and cache validation succeeded on all
   three.
3. VideoProcessing resolved from the correct build-specific `.01` subcache
   and unique image identity on all three.
4. Every build produced one complete original candidate, zero replacements,
   and two image-wide helper callers.
5. The same semantic MacPro7,1 policy mutation applied and post-write
   verified on all three.
6. The generic locator and runtime authorization are demonstrated across
   three distinct Darwin 25 layouts rather than only 25F84.
7. Screen Mirroring produced visible receiver output before and after the
   Sidecar attempt on all three builds.
8. The Sidecar connection was human-observed as stable on all three.
9. Visible Sidecar video remained black on all three.
10. FeatureUnlock 2.3.1 solves the tested generic parser, locator,
    authorization, mutation, and verification problem but does not solve
    functional Sidecar output.
11. The remaining observed boundary is after connection establishment and
    after successful mutation authorization.

## Unproven conclusions

The retained evidence does not establish which downstream component causes
black video. Parameter-set acceptance, packetization, decoder initialization,
receiver feedback, frame presentation, AMD encoder behavior, and other
media-path differences remain hypotheses. A black image does not prove that
no packets or frames were produced.

The results also do not automatically authorize a future Darwin 25 build.
Each later build must satisfy the complete semantic contract and remains an
independent fail-closed runtime compatibility test.

## Final conclusion

FeatureUnlock 2.3.1 runtime-validates the generic Darwin 25 Sidecar cache
parser and fail-closed semantic preflight at 25F71, 25F84, and 25G72. It also
shows that the unchanged generic Screen correction remained functional before
and after each Sidecar attempt.

The Sidecar connection was stable, but the tested iPad remained black.
FeatureUnlock 2.3.1 is not a Sidecar fix, and functional Sidecar video remains
unresolved.
