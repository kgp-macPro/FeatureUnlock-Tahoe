# Sanitized Evidence Index

No raw evidence, logs, Apple binaries, device identifiers, account data, or
private paths are included in this repository.

## Authoritative report identities

| Sanitized source report | SHA-256 |
|---|---|
| Final 1.1.99/1.2.0/1.3.1 three-build Screen conclusion | `181bd6cf1b0caa4c790cbef9c95925d0b97a5311f03296703b4781a4db663fef` |
| FeatureUnlock 1.3.1 implementation/build report | `6bd8493eb8dd3b34f6b02057fcffec1e0d851ce1aca0d791be695239abe99578` |
| FeatureUnlock 1.2.0 implementation/build report | `e7bc44421bcd4b40ec01a6569e70d82af2e34ea0226a37b3da52e4b73cdeec28` |
| FeatureUnlock 2.2.0 implementation/build report | `8fa912314742e4e592de86496db6838b49cc79f1a7a846e28453acad67661614` |
| FeatureUnlock 2.2.0 integration runtime conclusion | `347c4fc43ccc93f5da75111c017c1479b65627def491cfb97cd22d2ee82a564d` |
| Sidecar 2.1.0 receiver/RTCP boundary audit | `3fc2091f47ee12a70721c11f687ace4806d9ef99b435d3abb5bc93718fbe00ad` |

FeatureUnlock 2.3.1 public-safe conclusions are documented in the
[implementation and build report](Sidecar/FEATUREUNLOCK_2.3.1_GENERIC_DARWIN25_SIDECAR_RESEARCH_IMPLEMENTATION_AND_BUILD_REPORT.md)
and the
[25F71/25F84/25G72 runtime conclusion](Sidecar/FEATUREUNLOCK_2.3.1_25F71_25F84_25G72_THREE_BUILD_RUNTIME_VALIDATION_AND_CONCLUSION.md).

## Runtime evidence manifest identities

| Evidence set | Classification | Manifest SHA-256 |
|---|---|---|
| FeatureUnlock 1.3.1, 25F71 | runtime validated | `4bbd7c6360606161d8a112369818adc202167b44d0615eee6384ff29ee92b4e3` |
| FeatureUnlock 1.3.1, 25F84 | runtime validated | `6f614dab57ddb759de1c26f48b4d439cd19a6ae0e0ad065ef1c1397a502db683` |
| FeatureUnlock 1.3.1, 25G72 | runtime validated | `2d61aca170266e231943bdd46a0264e59c6359734a800d3bcf26d7fd5b4fc908` |
| FeatureUnlock 2.2.0 Screen–Sidecar–Screen integration, 25F84 | Screen and exact policy mutation runtime validated; functional Sidecar not proven | `c6b63e6f76060891c76f05880b19350bbf2f70feb54fd32b389280f33ac0c52c` |

Hashes identify the retained private evidence sets without publishing their
contents.

## Evidence boundaries

- The 1.3.1 runtime archives prove preflight, authorization, exact mutation,
  post-write verification, and the documented visible result on 25F71,
  25F84, and 25G72.
- The 1.2.0 three-build result is human-observed runtime validation; equivalent
  complete machine-readable archives are not claimed for all three runs.
- The 2.2.0 archive proves the exact 25F84 Screen and Sidecar component states
  and corroborates the Screen A -> Sidecar -> Screen B order. It does not
  prove functional Sidecar output.
- The Screen incident and Sidecar baseline are historically distinct.
  Screen Mirroring had worked before its later regression; Sidecar was black
  from the beginning of testing on this Hackintosh. The combined archive
  tests coexistence and does not prove a shared cause or common mutation.
- Detailed AppleGVA, first-keyframe, packet, frame, and byte evidence belongs
  to the earlier 2.1.0 Sidecar archive and is not silently reattributed to the
  narrower 2.2.0 integration archive.
- Outgoing Screen Mirroring remained black where tested with both the
  established OCLP amfipassbeta configuration and OCLP-Mod 3.1.9. This is a
  bounded exclusion control, not a causal finding; equivalent complete
  machine-readable evidence archives are not claimed for both
  OCLP-derived configurations.

## Public-reference submissions

No contributor reference log is included in this repository. A future
working non-T2 Intel Sidecar reference must be classified by exact platform,
build, transport, and visible result and must pass manual privacy review.
Raw sysdiagnoses, full logarchives, unreviewed collector directories, and
identifying data must not be published.

See
[Working Non-T2 Sidecar Reference Log Request](Sidecar/WORKING-NON-T2-REFERENCE-LOG-REQUEST.md).
