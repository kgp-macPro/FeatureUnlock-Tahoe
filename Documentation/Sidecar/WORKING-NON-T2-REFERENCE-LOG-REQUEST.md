# Working Non-T2 Sidecar Reference Log Request

## 1. Research objective

This project requests a narrowly scoped reference capture from a Sidecar
session that already produces visible, stable output. The objective is to
compare a healthy Intel sender/receiver-feedback sequence with the exact
25F84 FeatureUnlock 2.2.0 research state.

This is not a generic Sidecar support request and not a request to test
FeatureUnlock-Tahoe on another Mac.

The Sidecar black-screen state was present from the beginning of Sidecar
testing on the research Hackintosh; that system has no previously working
visible native Sidecar baseline. It predates and is historically separate
from the later outgoing Screen Mirroring regression. The Screen result is
methodologically useful, but its AirPlaySender correction did not restore
Sidecar and does not prove that the two paths share a fault or historical
cause.

## 2. Why a genuine non-T2 Intel control matters

FeatureUnlock 2.2.0 reaches local H.264 encoding, RTP setup, media
transmission, limited FIR feedback, then RTCP timeout and black iPad output.
A genuine Intel Mac without an Apple T2 Security Chip can supply the closest
native control for a working local H.264 path.

Healthy Apple-silicon and T2/HEVC traces use different codec and encoder
architectures. They remain useful secondary references, but they are not
equivalent controls for the missing working Intel H.264 contract.

## 3. Primary-control eligibility

The highest-value primary control meets all of these requirements:

- genuine Intel Mac;
- no Apple T2 Security Chip;
- Sidecar produces visible, stable output for at least 30 seconds;
- preferably local H.264 with payload 123;
- preferably macOS 26.5.2 / 25F84;
- no FeatureUnlock-Tahoe;
- no `-cdfxsidecar`;
- no experimental Sidecar, sender, encoder, codec, payload, AVConference,
  VideoProcessing, or encoder-policy patch.

If OCLP is required, report its exact version, root-patch status, and whether
the Mac would otherwise be unsupported by that macOS build.

## 4. Secondary-control classification

The GitHub issue form may accept a primary non-T2 Intel control or one of the
following clearly identified secondary controls:

- another exact macOS 26 build on genuine non-T2 Intel hardware;
- a working different codec or encoder backend;
- a T2 Mac trace, architecturally different from the requested control;
- an Apple-silicon trace, architecturally different from the requested
  control.

No secondary trace should be described as equivalent to a working non-T2
Intel H.264 control. Every submission must explicitly report its processor
architecture and T2 status.

## 5. Required system metadata

Provide only:

- exact Mac model identifier;
- CPU;
- GPU;
- explicit T2 status: absent, present, or not applicable for Apple silicon;
- exact macOS version and build;
- whether OCLP is used;
- exact OCLP version, when applicable;
- root-patch status, when applicable;
- whether that Mac would otherwise be unsupported by the installed macOS;
- exact iPad model;
- exact iPadOS version and build;
- transport: AWDL/wireless or USB;
- mirrored or extended desktop.

Do not provide a serial number, hardware UUID, Apple ID, iCloud information,
account email, SSID, IP address, MAC address, personal device name, or full
user home path.

## 6. Required human observations

Record:

- visible successful duration;
- whether mirrored or extended output is visible;
- pointer behavior;
- touch behavior;
- Apple Pencil behavior, where applicable;
- image stability;
- retries;
- disconnect behavior;
- normal or abnormal teardown.

State clearly which observations were not tested.

## 7. Exact one-session test protocol

1. Boot normally without FeatureUnlock-Tahoe or experimental Sidecar
   modifications.
2. Confirm that `-cdfxsidecar` is absent.
3. Confirm that Sidecar already works visibly before collecting the
   reference.
4. Record the required non-sensitive hardware and software metadata.
5. Start the focused collector.
6. Initiate Sidecar from Mac to iPad.
7. Confirm visible output.
8. Keep the session active for at least 30 seconds.
9. Change visible screen content during the session.
10. Record whether mirrored or extended output is visible, pointer movement is
    visible, touch works, Apple Pencil works, the image remains stable,
    retries occur, or a disconnect occurs.
11. Disconnect Sidecar normally.
12. Finish the collector.
13. Complete the generated human-observation template.
14. Manually review every generated file for private information.
15. Do not publicly attach raw output before completing that review.

## 8. Separate AWDL and USB test requirements

AWDL/wireless and USB require separate captures. Do not combine both
transports in one log interval. Clearly label the transport in the
human-observation template.

A successful capture from either transport is useful. Captures from both
transports are especially valuable only when each follows the clean
one-session protocol.

## 9. Collector usage

Use the repository's
[focused reference collector](../../Scripts/collect-sidecar-reference.sh).
From the repository root:

```sh
./Scripts/collect-sidecar-reference.sh
```

By default, the script creates:

```text
~/Desktop/FeatureUnlock-Tahoe-Sidecar-Reference-<UTC timestamp>
```

An existing local output-parent directory can be selected explicitly:

```sh
./Scripts/collect-sidecar-reference.sh /path/to/output-parent
```

The script refuses a nonexistent output parent, refuses to reuse an existing
output directory, and refuses an output parent that resolves to the
FeatureUnlock-Tahoe Git working tree or any directory below it. It records a
start time and minimal non-sensitive Mac facts, prompts for exactly one
Sidecar session, then collects a focused unified-log view for that bounded
interval after normal disconnection. It prints the local output path to the
terminal but does not store that absolute path inside shareable files.

The script requires no `sudo`, does not change system settings, makes no
network request, and does not upload or compress anything. Read the generated
privacy warning and manually review every file.

## 10. What the collector records

The output directory contains:

- `MINIMAL-SYSTEM-INFO.txt`;
- `SIDECAR-REFERENCE.log`;
- `HUMAN-OBSERVATIONS.md`;
- `PRIVACY-REVIEW-REQUIRED.txt`;
- `MANIFEST.txt`;
- `SHA256SUMS.txt`.

An interrupted run or unexpected input EOF before normal disconnection is
confirmed additionally creates `COLLECTION-INCOMPLETE.txt`. A failed
unified-log query creates `COLLECTION-ERROR.txt`. Partial files are preserved,
marked as incomplete or log-query-failed, and must not be classified as a
valid reference capture.

The system file contains only macOS product/build, Darwin version,
architecture, hardware model identifier, and CPU model string. GPU, T2,
OCLP, iPad, transport, and visible behavior are entered manually.

The metadata and manifest record the collector version, predicate version,
bounded UTC start and end, collector-script SHA-256 when available, and a
result classification of complete, incomplete, or log-query-failed. Manifests
and checksums use relative filenames only.

The focused log view is bounded to relevant processes and Sidecar event
families. Where available, it may expose Sidecar mode, dimensions, tile
geometry, pixel format, payload, codec type, usage, `request_hw`, target,
local or remote backend, encoder service, first keyframe, transmitted frames,
packets and bytes, RTCP, FIR, timeout, retry, and teardown.

The predicate requires both conditions: the emitting process must be
`SidecarDisplayAgent`, `SidecarRelay`, `avconferenced`,
`VTEncoderXPCService`, or `VCPRealtimeEncoder`; and its subsystem or message
must match the focused Sidecar, VideoProcessing, configuration, encoder,
RTP/RTCP, FIR, counter, timeout, retry, disconnect, or teardown terms. Generic
terms such as `frame`, `packet`, `bytes`, `target`, `timeout`, and `retry`
therefore cannot select records from an unrelated process. It is not an
unrestricted log capture. Logging availability varies by build and default
privacy settings; a missing record does not prove that an event did not
occur.

## 11. What Mac-side logs can establish

Depending on macOS logging, a focused capture may establish:

- negotiated sender configuration;
- local or remote encoder selection;
- encoder-service activation;
- first-keyframe events;
- sender frame/packet/byte counters;
- RTP setup;
- first and continuing RTCP feedback;
- FIR, timeout, retry, and teardown behavior.

Absence of a field from a redacted or default-privacy unified log is not proof
that the underlying event did not occur.

## 12. What Mac-side logs may not expose

Mac-side unified logs may not expose:

- exact SPS bytes;
- exact PPS bytes;
- exact IDR contents;
- exact NAL layout;
- exact RTP packet payload bytes;
- iPad decoder creation;
- receiver acceptance of SPS/PPS;
- receiver decode success;
- final receiver presentation internals.

Do not infer those states from sender activity alone.

## 13. Optional iPad-side evidence

Synchronized iPad-side evidence could be uniquely useful for decoder
creation, SPS/PPS acceptance, IDR handling, FIR generation, sustained RTCP
feedback, frame decoding, and presentation.

It is optional. A complete iPad sysdiagnose may contain extensive personal
information and must not be uploaded to a public GitHub issue. Separate
manual privacy review is required. Any private transfer requires prior
agreement; this public project does not promise confidential storage or
automated sanitization. No contributor should weaken iPad security or perform
unsupported device modification.

## 14. Privacy and sanitization requirements

Automated filtering is not sufficient. Manually inspect every generated file
before sharing.

Remove or withhold:

- serial numbers and hardware UUIDs;
- Apple ID, iCloud, email, or account identifiers;
- user names and full home paths;
- personal device names;
- SSIDs, IP addresses, MAC addresses, and other network identifiers;
- unrelated application data;
- private messages, document names, or other personal content.

If safe sanitization is uncertain, do not upload the file publicly.

## 15. Submission procedure

1. Open the **Working Sidecar reference capture** issue form.
2. Enter the required non-sensitive metadata and human observations.
3. State whether sanitized focused logs are available.
4. If appropriate, state: “Sanitized logs may be available privately after
   initial review and prior agreement.”
5. Wait for scope and agreed transfer instructions before providing any
   non-public material.

Public issue text should be sufficient to classify eligibility without
requiring an immediate attachment. The public repository does not provide a
confidential upload service, does not guarantee that a private transfer
channel will be available, and does not promise secure long-term storage.

## 16. What not to upload publicly

Do not publicly upload:

- a complete sysdiagnose;
- a complete unfiltered log archive or logarchive;
- a complete unreviewed collector directory;
- a raw iPad sysdiagnose;
- serial numbers or hardware UUIDs;
- Apple ID or account information;
- personal device names;
- SSIDs, IP addresses, MAC addresses, or other network identifiers;
- any file not manually reviewed for private data.

## 17. Evidence classification

Submissions will be classified as:

- **primary working non-T2 Intel control**;
- **secondary non-T2 Intel control**;
- **architecturally different T2 or Apple-silicon control**;
- **insufficiently scoped or not visibly functional**;
- **privacy review required before use**.

The exact macOS/iPadOS builds, transport, visible result, and architecture
will remain attached to every technical comparison.

## 18. No guarantee of a resulting Sidecar fix

A working reference could narrow native sender-format, encoder-backend, RTCP,
decoder, or presentation differences. It may still omit the decisive
receiver-side state. Collection and analysis do not guarantee that the exact
failure will be identified or that a safe Sidecar fix will result.
