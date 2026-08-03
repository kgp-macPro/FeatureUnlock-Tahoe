# FeatureUnlock 2.3.1 Generic Darwin 25 Sidecar Research Implementation and Build Report

## Purpose and scope

FeatureUnlock 2.3.1 combines the unchanged generic Screen T2 component from
FeatureUnlock 1.3.1 with a separate, independently gated generic Darwin 25
Sidecar research preflight. It corrects the production split-cache parser
used by FeatureUnlock 2.3.0 without weakening the semantic authorization
contract or changing the two-byte policy mutation.

This is an experts-only research implementation. It is not a functional
Sidecar fix. Visible Sidecar video remains unresolved.

## Source identities

- Authoritative private implementation commit:
  `aa4d89a8b937a0846023c789017868c2b37109a9`
- Public research branch: `research/sidecar-generic-darwin25-2.3.1`
- Public implementation commit:
  `467a49df628fae00e53f0f130b7c7349f6a78e7d`
- Overall version: `2.3.1`
- Screen diagnostic version: `1.3.1`
- Sidecar diagnostic version: `2.3.1`

The public Sidecar production sources are byte-identical to the authoritative
private implementation:

| File | SHA-256 |
|---|---|
| `FeatureUnlock/kern_start.cpp` | `82f450ee105ba615f11d44c54e21c4c62210fb92f3ae5389a7d6424b7913e8aa` |
| `FeatureUnlock/sidecar_bridge_policy.cpp` | `926ebbad97b6777da29f009d69577e74948f5744cdfa25de339f529d756b0ba2` |
| `FeatureUnlock/sidecar_bridge_policy.hpp` | `e52ae1341a766b6a6ee2e696825403bce731584f7784eb75c29e6c7e07a1a5f3` |
| `FeatureUnlock/sidecar_cache_metadata.hpp` | `025bd783c3352aef2267107727a1c060db44def75d22d0ecf83c1f4073b38c5b` |

The public Xcode project retains its repository-relative Lilu and
MacKernelSDK dependency layout. Its 2.3.1 change is limited to the Sidecar
source references and version; private machine-specific build paths were not
transferred.

## FeatureUnlock 2.3.0 runtime parser failure

FeatureUnlock 2.3.0 had passed independent static analysis, but its production
parser failed closed on macOS 26.5.2 / 25F84 before cache-family identity or
VideoProcessing resolution. The diagnostic result was
`malformed-cache-metadata`, with zero candidates and no attempted mutation.

The exact defect was an invalid equality in the production subcache-family
validator. It expected a child subcache header to repeat the main cache's
`sharedRegionStart`:

```text
subcacheHeader.sharedRegionStart == main.sharedRegionStart
```

For the active Darwin 25 cache family, the main shared-region start was
`0x7FF800000000`, the `.01` entry's `cacheVMOffset` was `0x100000000`, and
the child header plus first mapping correctly began at `0x7FF900000000`.
The parser rejected valid metadata because it omitted the per-subcache VM
offset.

This was a production-versus-harness gap: earlier Python/static analysis used
an independent normalized parser and did not execute this exact C++ predicate.
The failure was not an early-boot partial read or a lifecycle timing defect.

## Corrected production relation

FeatureUnlock 2.3.1 uses overflow-safe arithmetic and requires exactly:

```text
main.sharedRegionStart + entry.cacheVMOffset
    == subcacheHeader.sharedRegionStart
    == firstMapping.address
```

The addition must not overflow. The selected child UUID must match the main
cache entry, the platform and cache roles must be correct, every mapping and
table range must be bounded by the containing file, and VideoProcessing must
resolve uniquely from the supported cache family.

Allocation-free predicates in `sidecar_cache_metadata.hpp` are compiled into
both the kext and the public host-side synthetic test. The test therefore
exercises the same header, mapping, subcache, image-table, image-path, and
VM/file-range predicates used by the production parser rather than a parallel
Python interpretation.

## Semantic authorization contract

Authorization remains limited to all of the following:

- Darwin 25 on x86_64;
- explicit `-cdfxsidecar`;
- exact MacPro7,1 SMBIOS identity;
- the documented Hackintosh and expected-T2-absence manual research
  contract;
- the exact VideoProcessing install name and a supported split-cache family;
- one unique VideoProcessing image;
- complete helper/function boundaries;
- the MacPro7,1 and iMacPro1,1 platform witnesses and their value flow;
- the `BridgeEncode` key and `com.apple.VideoProcessing` preference domain;
- the type-3 remote-device probe;
- the remote/true target and native local/BridgeEncode fall-through meaning;
- exactly one call from each required exported consumer and exactly two
  image-wide helper callers;
- exactly one complete original semantic candidate and zero replacement
  candidates;
- safe page-contained geometry;
- immutable vnode, image, page, offset, UUID, and generation authorization;
- exact original bytes immediately before writing;
- exact replacement verification immediately after writing;
- rollback to the original bytes on post-write mismatch.

The mutation remains exactly:

```text
74 37
  ->
90 90
```

It neutralizes only the MacPro7,1 immediate-true branch and falls through to
Apple's native `BridgeEncode` policy. It does not force codec, payload, usage,
`request_hw`, encoder backend, or media format.

The generic matcher has one 160-byte native semantic form. It retains 101
invariant bytes and masks 20 complete relocation or displacement fields (59
bytes): five RIP-relative `disp32` fields, eight call `rel32` fields, and
seven short-branch `disp8` fields. Opcodes, the platform and policy witnesses,
the branch kind, and semantic destinations are not wildcarded.

Build numbers, cache UUIDs, image UUIDs, page addresses, and offsets are
diagnostic only. They are not activation allowlists or fallbacks. Future
Darwin 25 builds remain independent fail-closed compatibility tests.

## Callback and failure safety

All filesystem access, cache parsing, Mach-O analysis, function discovery,
semantic validation, and candidate counting occur in the deferred preflight.
The validation-page callback performs only bounded immutable identity and
geometry checks, exact comparisons, the two-byte write, verification, and
rollback. It performs no filesystem access, allocation, logging, sleeping,
waiting, or unbounded scan.

Zero matches, duplicate matches, original-plus-replacement state,
replacement-only state, an unsupported cache role, malformed bounds, missing
subcache, ambiguous image, changed policy witness, callback-before-
authorization, authorization mismatch, unsafe page geometry, pre-write
mismatch, post-write mismatch, or rollback failure all fail closed.

Bounded diagnostics identify the cache source, parser substage, metadata
field, expected and observed values, file and read geometry, cache and image
UUIDs, selected suffix, candidate counts, caller counts, authorization state,
mutation state, and final failure reason. These diagnostics do not weaken
authorization.

## Unchanged Screen component

No Screen-specific source changed. The public and authoritative private
hashes remain:

| File | SHA-256 |
|---|---|
| `FeatureUnlock/screen_t2_preflight.cpp` | `7aef7f0f5fc89ac59561698beeb1cf559e76d10fa06e2234f1a87e3b4244545f` |
| `FeatureUnlock/screen_t2_preflight.hpp` | `7436b23692674ec576ec651d8a5769f6c5950cc07e3d4a447b33da7e77e31234` |

The `-cdfxscreen` and `-cdfxsidecar` components remain independently gated.
Independent gating is not a claim that a standalone `-cdfxsidecar`-only
runtime session was validated; the retained Screen -> Sidecar -> Screen runs
used both arguments.

## Validation

The authoritative private suite passed `479/479`. That private result covers
native three-build cache families, retained semantic fixtures, authorization,
callback, write, post-write, rollback, Screen, and integration regressions.
Private Apple cache data and runtime evidence are not published.

The public self-contained suite passed `143/143`:

- generic Screen 1.3.1: `37/37`;
- generic Sidecar 2.3.1: `106/106`, including `53/53` compiled assertions
  against the production cache-metadata predicates and 53 public semantic,
  authorization, mutation, rollback, and integration assertions.

The preserved public editions were also re-run independently from temporary
branch archives: FeatureUnlock 1.3.1 `37/37`, FeatureUnlock 1.2.0 `31/31`,
and FeatureUnlock 2.2.0 `91/91`.

These public and private counts describe different test environments and are
not interchangeable.

## Public unsigned build

The public research source built successfully as an unsigned Release x86_64
kext using the documented repository-local dependency layout.

| Field | Result |
|---|---|
| Bundle identifier | `com.khronokernel.FeatureUnlock` |
| Architecture | x86_64 only |
| Signing | unsigned |
| Overall version | `2.3.1` |
| Screen diagnostic version | `1.3.1` |
| Sidecar diagnostic version | `2.3.1` |
| Mach-O UUID | `1E9BB9A9-FBAF-3A6B-88DE-A0832AE9B84C` |
| Executable SHA-256 | `a6902a670cb41e5d9e28e4f58de98e48c3ae80936cfef799a578044814c1736f` |
| Info.plist SHA-256 | `0da723628e9c8d9e1c13f032c96049a6d525b1eb1f877ba30f40f4ae20a91cc3` |
| Deterministic bundle-manifest SHA-256 | `609aa866fe634fbbfce5d2ac3d1eaf6bc15069f291ba465b9a768f8a88d18a75` |

The independently built private executable had a different Mach-O UUID and
binary hash. This is recorded rather than treated as an error: the public
candidate was independently built from the audited public source and
repository-relative project layout, and its source identities, versions,
architecture, tests, and bundle contents were verified directly.

## Limitations and status

FeatureUnlock 2.3.1 validates generic cache parsing, semantic discovery,
immutable authorization, the exact policy mutation, post-write verification,
and rollback for the tested Darwin 25 layouts. It does not prove compatibility
with an untested later build and does not make genuine Apple MacPro7,1
hardware safe for this research path.

Most importantly, successful authorization and a stable Sidecar connection
are not functional video. Runtime validation on 25F71, 25F84, and 25G72 left
the tested iPad video black. Sidecar remains unresolved.
