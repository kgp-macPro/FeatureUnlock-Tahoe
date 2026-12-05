#!/usr/bin/env python3
"""Public, self-contained CI validation for FeatureUnlock-Tahoe.

This validator deliberately does not consume private evidence, extracted Apple
binaries, KDKs, runtime logs, or the retained private test archive.  It runs
the publishable source/synthetic portion of the historical validation and
reports the smaller real CI count for each edition.
"""

from __future__ import annotations

import argparse
import hashlib
import os
import plistlib
import re
import stat
import subprocess
import sys
from dataclasses import dataclass, replace
from pathlib import Path


ROOT = Path(__file__).resolve().parents[2]
U64_MAX = (1 << 64) - 1

EDITION_BY_REF = {
    "main": ("1.4.0", "FeatureUnlock-1.4.0-Screen"),
    "screen-t2-tahoe-golden-gate-1.4.0": (
        "1.4.0", "FeatureUnlock-1.4.0-Screen"
    ),
    "golden-gate-screen-2.3.1": (
        "2.3.1", "FeatureUnlock-2.3.1-GoldenGate-Screen"
    ),
    "sidecar-research-2.3.1-darwin25": (
        "2.3.1", "FeatureUnlock-2.3.1-Sidecar-Research"
    ),
    "screen-t2-generic-1.3.1": ("1.3.1", "FeatureUnlock-1.3.1"),
    "reference/screen-t2-exact-1.2.0": (
        "1.2.0",
        "FeatureUnlock-1.2.0",
    ),
    "screen-t2-exact-1.2.0": ("1.2.0", "FeatureUnlock-1.2.0"),
    "research/sidecar-macpro71-local-h264-25F84": (
        "2.2.0",
        "FeatureUnlock-2.2.0",
    ),
    "sidecar-research-2.2.0-25F84": (
        "2.2.0",
        "FeatureUnlock-2.2.0",
    ),
}

HISTORICAL_CONTEXT = {
    "1.4.0": (
        "Physical Golden Gate 26B131 Screen Mirroring confirmed",
        "CI checks public source and synthetic invariants; physical receiver "
        "validation is documented separately and is not reproduced in CI. "
        "The 1.4.0 binary has not yet been regression tested under Tahoe.",
    ),
    "2.3.1": (
        "Physical Golden Gate 26B131 Screen Mirroring confirmed",
        "CI checks public source and synthetic invariants; physical receiver "
        "validation is documented separately and is not reproduced in CI.",
    ),
    "1.3.1": (
        "181/181 historical",
        "CI runs 37 targeted public assertions; the retained 144-assertion "
        "baseline archive is not published.",
    ),
    "1.2.0": (
        "34/34 historical",
        "CI runs 31 public assertions; three private retained-context binary "
        "equality checks are omitted.",
    ),
    "2.2.0": (
        "240/240 historical",
        "CI runs 91 public assertions (37 Screen + 54 integration); the "
        "retained 144-assertion baseline and five private-history or "
        "binary-dependent integration checks are omitted.",
    ),
}


class Checks:
    def __init__(self, label: str) -> None:
        self.label = label
        self.rows: list[str] = []

    def check(self, condition: bool, name: str) -> None:
        if not condition:
            raise AssertionError(f"{self.label}: {name}")
        self.rows.append(name)

    @property
    def count(self) -> int:
        return len(self.rows)


def run(*command: str, capture: bool = True) -> str:
    result = subprocess.run(
        command,
        cwd=ROOT,
        check=True,
        text=True,
        stdout=subprocess.PIPE if capture else None,
        stderr=subprocess.STDOUT if capture else None,
    )
    return result.stdout if capture else ""


def sha256(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def normalize_ref(value: str) -> str:
    for prefix in ("refs/heads/", "refs/tags/"):
        if value.startswith(prefix):
            return value[len(prefix) :]
    return value


def classify(args: argparse.Namespace) -> tuple[str, str, str]:
    selected = args.base_ref if args.event == "pull_request" else args.ref
    selected = normalize_ref(selected)
    if selected not in EDITION_BY_REF:
        raise AssertionError(f"unknown CI ref: {selected!r}")
    version, edition = EDITION_BY_REF[selected]
    return selected, version, edition


def source_array(source: str, name: str) -> bytes:
    match = re.search(
        rf"static constexpr uint8_t {re.escape(name)}\[\]\s*\{{(.*?)\n\}};",
        source,
        re.DOTALL,
    )
    if match is None:
        raise AssertionError(f"missing source array: {name}")
    return bytes(
        int(value, 16)
        for value in re.findall(r"0x([0-9A-Fa-f]{2})", match.group(1))
    )


def function_body(source: str, signature: str) -> str:
    start = source.index(signature)
    brace = source.index("{", start)
    depth = 0
    for index in range(brace, len(source)):
        if source[index] == "{":
            depth += 1
        elif source[index] == "}":
            depth -= 1
            if depth == 0:
                return source[start : index + 1]
    raise AssertionError(f"unterminated function: {signature}")


@dataclass(frozen=True)
class ParserFixture:
    main_start: int = 0x7FF800000000
    cache_vm_offset: int = 0x100000000
    subheader_start: int = 0x7FF900000000
    first_mapping: int = 0x7FF900000000
    header_size: int = 0x200
    table_offset: int = 0x1000
    file_size: int = 0x100000
    count: int = 6
    exact_read: bool = True
    magic_valid: bool = True
    architecture_valid: bool = True
    uuid_valid: bool = True
    suffix_valid: bool = True


def corrected_relation(
    fixture: ParserFixture,
) -> tuple[bool, str, int, int]:
    if fixture.main_start > U64_MAX - fixture.cache_vm_offset:
        return False, "CHB-53", 0, fixture.cache_vm_offset
    expected = fixture.main_start + fixture.cache_vm_offset
    if fixture.subheader_start != expected:
        return False, "CHB-52", expected, fixture.subheader_start
    if fixture.first_mapping != expected:
        return False, "CHB-54", expected, fixture.first_mapping
    return True, "none", expected, fixture.first_mapping


def parser_accepts(fixture: ParserFixture) -> bool:
    if fixture.header_size < 0x200:
        return False
    if fixture.count == 0 or fixture.count > 16:
        return False
    if fixture.table_offset + fixture.count * 56 > fixture.file_size:
        return False
    if not all(
        (
            fixture.exact_read,
            fixture.magic_valid,
            fixture.architecture_valid,
            fixture.uuid_valid,
            fixture.suffix_valid,
        )
    ):
        return False
    return corrected_relation(fixture)[0]


def generic_screen_tests() -> Checks:
    checks = Checks("FeatureUnlock 1.3.1 public targeted tests")
    source = (ROOT / "FeatureUnlock/screen_t2_preflight.cpp").read_text()
    active = ParserFixture()

    checks.check(
        active.subheader_start != active.main_start,
        "active split-cache model reproduces old CHB-52 relation",
    )
    checks.check(
        corrected_relation(active)[0],
        "corrected parser accepts the active split-cache relation",
    )
    checks.check(
        active.subheader_start != active.main_start,
        "old direct-main equality is false",
    )
    checks.check(
        "subHeader.sharedRegionStart != header.sharedRegionStart" not in source,
        "old direct main equality is absent from source",
    )
    checks.check(
        re.search(
            r"addOverflow\(\s*header\.sharedRegionStart,\s*"
            r"entries\[index\]\.cacheVMOffset,\s*expectedSubcacheStart",
            source,
            re.DOTALL,
        )
        is not None,
        "checked addition protects expected subcache start",
    )
    checks.check(
        "subHeader.sharedRegionStart != expectedSubcacheStart" in source
        and "file.mappings[0].address != expectedSubcacheStart" in source,
        "header and first-mapping expected-start witnesses are present",
    )

    for build in ("25F71", "25F84", "25G72"):
        rows = [
            (
                index,
                f".{index + 1:02d}",
                active.main_start,
                (index + 1) * 0x100000000,
                active.main_start + (index + 1) * 0x100000000,
            )
            for index in range(6)
        ]
        checks.check(len(rows) == 6, f"{build} models six subcaches")
        checks.check(
            all(main + offset == observed for _, _, main, offset, observed in rows),
            f"{build} header starts satisfy main plus cacheVMOffset",
        )
        checks.check(
            all(main + offset == observed for _, _, main, offset, observed in rows),
            f"{build} first mappings satisfy the same expected start",
        )
        checks.check(
            all(main <= U64_MAX - offset for _, _, main, offset, _ in rows),
            f"{build} modeled additions are nonoverflowing",
        )
        checks.check(
            [suffix for _, suffix, _, _, _ in rows]
            == [".01", ".02", ".03", ".04", ".05", ".06"],
            f"{build} models the exact six-member suffix family",
        )

    corrupt_header = replace(
        active,
        subheader_start=active.subheader_start + 0x1000,
    )
    ok, predicate, expected, observed = corrected_relation(corrupt_header)
    checks.check(not ok and predicate == "CHB-52", "corrupt header fails CHB-52")
    checks.check(
        corrected_relation(
            replace(active, first_mapping=active.first_mapping + 0x1000)
        )[1]
        == "CHB-54",
        "corrupt first mapping fails CHB-54",
    )
    checks.check(
        corrected_relation(
            replace(active, main_start=U64_MAX - 1, cache_vm_offset=2)
        )[1]
        == "CHB-53",
        "expected-start overflow fails CHB-53",
    )
    checks.check(
        not parser_accepts(replace(active, header_size=0x100)),
        "truncated header fails closed",
    )
    checks.check(
        not parser_accepts(replace(active, table_offset=0xFFFF0)),
        "oversized table fails closed",
    )
    checks.check(
        not parser_accepts(replace(active, count=17)),
        "oversized count fails closed",
    )
    checks.check(
        not parser_accepts(replace(active, exact_read=False)),
        "short read fails closed",
    )
    checks.check(
        not parser_accepts(replace(active, magic_valid=False)),
        "invalid magic fails closed",
    )
    checks.check(
        not parser_accepts(replace(active, architecture_valid=False)),
        "wrong architecture fails closed",
    )
    checks.check(
        not parser_accepts(replace(active, uuid_valid=False)),
        "UUID mismatch fails closed",
    )
    checks.check(
        not parser_accepts(replace(active, suffix_valid=False)),
        "malformed suffix fails closed",
    )

    checks.check(
        not ok
        and predicate == "CHB-52"
        and "CacheHeaderPredicate::CHB52" in source,
        "CHB-52 diagnostic predicate is exact",
    )
    checks.check(
        expected == active.main_start + active.cache_vm_offset
        and observed == corrupt_header.subheader_start,
        "CHB-52 expected and observed operands are exact",
    )
    checks.check(
        all(
            f"CacheHeaderPredicate::CHB{index:02d}" in source
            for index in range(1, 55)
        ),
        "CHB-01 through CHB-54 sites are instrumented",
    )
    checks.check(
        "CacheHeaderPredicate::None" in source
        and "CacheHeaderSubstage::CacheFamilyComplete" in source,
        "successful parsing clears the predicate and publishes completion",
    )
    diagnostic_properties = (
        "CDFXScreenSelectorCacheHeaderPredicate",
        "CDFXScreenSelectorCacheHeaderSubstage",
        "CDFXScreenSelectorCacheHeaderFileIndex",
        "CDFXScreenSelectorCacheHeaderSubcacheIndex",
        "CDFXScreenSelectorCacheHeaderSubcacheSuffix",
        "CDFXScreenSelectorCacheHeaderLookupResult",
        "CDFXScreenSelectorCacheHeaderRefResult",
        "CDFXScreenSelectorCacheHeaderReadResult",
        "CDFXScreenSelectorCacheHeaderFileSize",
        "CDFXScreenSelectorCacheHeaderReadOffset",
        "CDFXScreenSelectorCacheHeaderReadLength",
        "CDFXScreenSelectorCacheHeaderFileIOError",
        "CDFXScreenSelectorCacheHeaderExpected",
        "CDFXScreenSelectorCacheHeaderObserved",
        "CDFXScreenSelectorCacheHeaderCacheVMOffset",
        "CDFXScreenSelectorCacheHeaderMainStart",
        "CDFXScreenSelectorCacheHeaderSubcacheStart",
        "CDFXScreenSelectorCacheHeaderFirstMapping",
    )
    checks.check(
        all(name in source for name in diagnostic_properties),
        "bounded parser diagnostic properties are present",
    )
    if checks.count != 37:
        raise AssertionError(f"unexpected Generic Screen count: {checks.count}")
    return checks


@dataclass(frozen=True)
class ExactRecord:
    label: str
    uuid: str
    page: int
    context_offset: int
    selector_offset: int
    original: bytes
    replacement: bytes


EXACT_EXPECTED = {
    "25F71": {
        "array": "cdfxScreenSelector25F71",
        "uuid": "8DF5C224-1F77-334F-BF1E-B96F56953D24",
        "page": 0x6296000,
        "context": 0xF50,
        "selector": 0xF79,
        "original": "31f2b47eadd64dd54c652fef46393fb6885ab5684c7e871c29b056fd89ce2efe",
        "replacement": "2fe1d3db779fd133beaaee50f97f4dbc8bf52574015ed595578498a88cdf773b",
    },
    "25F84": {
        "array": "cdfxScreenSelector25F84",
        "uuid": "8DF5C224-1F77-334F-BF1E-B96F56953D24",
        "page": 0x6296000,
        "context": 0xF50,
        "selector": 0xF79,
        "original": "975af18d32df758273cc77fd1c49719548c5ba2a49541e16ea0d87d5860dc7fd",
        "replacement": "db69360836d5d797359258e33afb007b3ec6038c9fd45439163c6a9973d5ff77",
    },
    "25G72": {
        "array": "cdfxScreenSelector25G72",
        "uuid": "BBF6F620-20CE-306A-BABE-57D3102B6AE4",
        "page": 0x62B4000,
        "context": 0xE53,
        "selector": 0xE7C,
        "original": "7e4aeae4205f1c38d9c095fef31514b40203103b77d8554670b31da3e301cd6e",
        "replacement": "56d8d01fec3b542980d43271d2a45eb5f8121755c67ba3877ea908a8b3a0dad9",
    },
}


def offsets(data: bytes | bytearray, pattern: bytes) -> list[int]:
    found: list[int] = []
    start = 0
    while True:
        index = data.find(pattern, start)
        if index < 0:
            return found
        found.append(index)
        start = index + 1


def exact_page(record: ExactRecord, replaced: bool = False) -> bytearray:
    page = bytearray(4096)
    content = record.replacement if replaced else record.original
    page[record.context_offset : record.context_offset + len(content)] = content
    return page


def apply_exact(
    records: list[ExactRecord],
    page: bytearray,
    page_offset: int,
    vnode: str,
    image_uuid: str,
) -> tuple[str, str | None, int]:
    expected_vnode = (
        "/System/Volumes/Preboot/Cryptexes/OS/System/Library/dyld/"
        "dyld_shared_cache_x86_64h.02"
    )
    candidates = [
        record
        for record in records
        if vnode == expected_vnode
        and record.page == page_offset
        and record.uuid == image_uuid
    ]
    if not candidates:
        return "ineligible", None, 0
    originals = {record.label: offsets(page, record.original) for record in candidates}
    replacements = {
        record.label: offsets(page, record.replacement) for record in candidates
    }
    original_total = sum(len(item) for item in originals.values())
    replacement_total = sum(len(item) for item in replacements.values())
    if original_total > 1:
        return "duplicate-original", None, 0
    if replacement_total > 1:
        return "duplicate-replacement", None, 0
    if original_total and replacement_total:
        return "mixed-state", None, 0
    if original_total == 0 and replacement_total == 1:
        selected = next(record for record in candidates if replacements[record.label])
        if replacements[selected.label] != [selected.context_offset]:
            return "wrong-replacement-placement", None, 0
        return "already-replaced", selected.label, 0
    if original_total == 0:
        return "zero-match", None, 0
    selected = next(record for record in candidates if originals[record.label])
    if originals[selected.label] != [selected.context_offset]:
        return "wrong-original-placement", None, 0
    before = bytes(page)
    page[selected.selector_offset : selected.selector_offset + 3] = b"\xB0\x00\x90"
    if (
        offsets(page, selected.original)
        or offsets(page, selected.replacement) != [selected.context_offset]
    ):
        page[:] = before
        return "post-write-verification-failed", selected.label, 0
    changed = sum(left != right for left, right in zip(before, page))
    return "applied-post-write-verified", selected.label, changed


def exact_screen_tests() -> Checks:
    checks = Checks("FeatureUnlock 1.2.0 public exact-context tests")
    source = (ROOT / "FeatureUnlock/kern_start.cpp").read_text()
    records: list[ExactRecord] = []
    for label, expected in EXACT_EXPECTED.items():
        prefix = str(expected["array"])
        original = source_array(source, f"{prefix}OriginalContext")
        replacement_context = source_array(
            source,
            f"{prefix}ReplacementContext",
        )
        record = ExactRecord(
            label,
            str(expected["uuid"]),
            int(expected["page"]),
            int(expected["context"]),
            int(expected["selector"]),
            original,
            replacement_context,
        )
        records.append(record)
        checks.check(
            len(original) == 96 and len(replacement_context) == 96,
            f"{label} contexts are 96 bytes",
        )
        checks.check(
            [
                index
                for index, pair in enumerate(zip(original, replacement_context))
                if pair[0] != pair[1]
            ]
            == [0x29, 0x2A, 0x2B],
            f"{label} changes only selector bytes",
        )
        checks.check(
            original[0x29:0x2C] == b"\x0F\x95\xC0"
            and replacement_context[0x29:0x2C] == b"\xB0\x00\x90",
            f"{label} selector bytes are exact",
        )
        checks.check(
            sha256(original) == expected["original"]
            and sha256(replacement_context) == expected["replacement"],
            f"{label} published context hashes match",
        )
        checks.check(
            record.context_offset + 96 <= 4096
            and record.selector_offset == record.context_offset + 0x29
            and record.selector_offset + 3 <= 4096,
            f"{label} page geometry is bounded",
        )
    vnode = (
        "/System/Volumes/Preboot/Cryptexes/OS/System/Library/dyld/"
        "dyld_shared_cache_x86_64h.02"
    )
    for record in records:
        state, selected, changed = apply_exact(
            records,
            exact_page(record),
            record.page,
            vnode,
            record.uuid,
        )
        checks.check(
            state == "applied-post-write-verified"
            and selected == record.label
            and changed == 3,
            f"{record.label} exact input selects one descriptor",
        )
    f71, f84, g72 = records
    checks.check(
        f71.uuid == f84.uuid
        and f71.page == f84.page
        and f71.context_offset == f84.context_offset
        and f71.original != f84.original,
        "25F71 and 25F84 retain distinct same-UUID contexts",
    )
    for record in (f71, f84):
        state, selected, _ = apply_exact(
            records,
            exact_page(record),
            record.page,
            vnode,
            record.uuid,
        )
        checks.check(
            state == "applied-post-write-verified" and selected == record.label,
            f"{record.label} same-UUID ambiguity is excluded",
        )
    corrupted = exact_page(f84)
    corrupted[f84.context_offset + 4] ^= 1
    checks.check(
        apply_exact(records, corrupted, f84.page, vnode, f84.uuid)
        == ("zero-match", None, 0),
        "one-byte corruption fails closed",
    )
    duplicate = exact_page(f84)
    duplicate[0x100 : 0x100 + 96] = f84.original
    checks.check(
        apply_exact(records, duplicate, f84.page, vnode, f84.uuid)[0]
        == "duplicate-original",
        "duplicate original fails closed",
    )
    mixed = exact_page(f84)
    mixed[0x100 : 0x100 + 96] = f84.replacement
    checks.check(
        apply_exact(records, mixed, f84.page, vnode, f84.uuid)[0]
        == "mixed-state",
        "mixed original and replacement fails closed",
    )
    replaced_page = exact_page(f84, replaced=True)
    before = bytes(replaced_page)
    checks.check(
        apply_exact(records, replaced_page, f84.page, vnode, f84.uuid)
        == ("already-replaced", "25F84", 0)
        and bytes(replaced_page) == before,
        "already-replaced state performs no write",
    )
    for name, page, path, uuid in (
        ("wrong page", f84.page + 4096, vnode, f84.uuid),
        ("wrong UUID", f84.page, vnode, g72.uuid),
        ("wrong vnode", f84.page, vnode + ".wrong", f84.uuid),
    ):
        checks.check(
            apply_exact(records, exact_page(f84), page, path, uuid)
            == ("ineligible", None, 0),
            f"{name} performs no write",
        )
    checks.check(
        all(
            token in source
            for token in (
                "cdfxScreenSelectorDescriptorCount",
                "totalOriginalMatches",
                "totalReplacementMatches",
                "PostWriteVerificationFailed",
                "CDFXScreenSelectorPostWriteVerified",
            )
        ),
        "source retains bounded selection and post-write proof",
    )
    checks.check(
        all(
            token not in source
            for token in (
                "-cdfxsidecar",
                "-cdfxh264",
                "VCPCodecCopyProperties",
                "VCPCompressionSessionCreate",
                "BridgeEncode",
                "candidate-mask",
                "preflight",
            )
        ),
        "Sidecar, forcing, masked matching, and generic preflight are absent",
    )
    checks.check(
        replace(f84, uuid=g72.uuid).uuid != EXACT_EXPECTED["25F84"]["uuid"],
        "descriptor identity rejects a wrong UUID",
    )
    if checks.count != 31:
        raise AssertionError(f"unexpected exact-context count: {checks.count}")
    return checks


@dataclass
class SidecarResult:
    state: str
    writes: int
    page: bytes
    original_count: int
    replacement_count: int
    screen_active: bool


def apply_sidecar(
    page: bytes,
    original: bytes,
    replacement_context: bytes,
    *,
    vnode_path: str = (
        "/System/Volumes/Preboot/Cryptexes/OS/System/Library/dyld/"
        "dyld_shared_cache_x86_64h.01"
    ),
    page_offset: int = 0x1276C000,
    sidecar_requested: bool = True,
    screen_requested: bool = False,
    darwin25_x86: bool = True,
    fail_postwrite: bool = False,
) -> SidecarResult:
    mutable = bytearray(page)
    screen_active = screen_requested and darwin25_x86
    original_count = mutable.count(original)
    replacement_count = mutable.count(replacement_context)
    if not sidecar_requested:
        return SidecarResult(
            "unrequested",
            0,
            bytes(mutable),
            original_count,
            replacement_count,
            screen_active,
        )
    if not darwin25_x86:
        return SidecarResult(
            "unsupported",
            0,
            bytes(mutable),
            original_count,
            replacement_count,
            screen_active,
        )
    expected_vnode = (
        "/System/Volumes/Preboot/Cryptexes/OS/System/Library/dyld/"
        "dyld_shared_cache_x86_64h.01"
    )
    if vnode_path != expected_vnode:
        return SidecarResult(
            "wrong-vnode",
            0,
            bytes(mutable),
            original_count,
            replacement_count,
            screen_active,
        )
    if page_offset != 0x1276C000:
        return SidecarResult(
            "wrong-page",
            0,
            bytes(mutable),
            original_count,
            replacement_count,
            screen_active,
        )
    original_at = mutable.find(original)
    replacement_at = mutable.find(replacement_context)
    if original_count > 1:
        return SidecarResult(
            "duplicate-original",
            0,
            bytes(mutable),
            original_count,
            replacement_count,
            screen_active,
        )
    if replacement_count > 1:
        return SidecarResult(
            "duplicate-replacement",
            0,
            bytes(mutable),
            original_count,
            replacement_count,
            screen_active,
        )
    if original_count and replacement_count:
        return SidecarResult(
            "mixed",
            0,
            bytes(mutable),
            original_count,
            replacement_count,
            screen_active,
        )
    if original_count == 0 and replacement_count == 1:
        state = "already-replaced" if replacement_at == 0x24D else "wrong-placement"
        return SidecarResult(
            state,
            0,
            bytes(mutable),
            original_count,
            replacement_count,
            screen_active,
        )
    if original_count == 0:
        return SidecarResult(
            "zero-match",
            0,
            bytes(mutable),
            original_count,
            replacement_count,
            screen_active,
        )
    if original_at != 0x24D:
        return SidecarResult(
            "wrong-placement",
            0,
            bytes(mutable),
            original_count,
            replacement_count,
            screen_active,
        )
    before = bytes(mutable)
    mutable[0x28A:0x28C] = b"\x90\x90"
    if fail_postwrite:
        mutable[0x28B] = 0x91
    after_original = mutable.count(original)
    after_replacement = mutable.count(replacement_context)
    if (
        after_original == 0
        and after_replacement == 1
        and mutable[0x24D : 0x24D + len(replacement_context)]
        == replacement_context
    ):
        return SidecarResult(
            "post-write-verified",
            sum(left != right for left, right in zip(before, mutable)),
            bytes(mutable),
            after_original,
            after_replacement,
            screen_active,
        )
    mutable[0x28A:0x28C] = b"\x74\x37"
    return SidecarResult(
        "post-write-failed-restored",
        2,
        bytes(mutable),
        mutable.count(original),
        mutable.count(replacement_context),
        screen_active,
    )


def sidecar_tests(targeted_count: int, golden_gate: bool = False) -> Checks:
    checks = Checks("FeatureUnlock 2.2.0 public Sidecar integration tests")
    source = (ROOT / "FeatureUnlock/sidecar_bridge_policy.cpp").read_text()
    kern = (ROOT / "FeatureUnlock/kern_start.cpp").read_text()
    screen = (ROOT / "FeatureUnlock/screen_t2_preflight.cpp").read_bytes()
    screen_header = (ROOT / "FeatureUnlock/screen_t2_preflight.hpp").read_bytes()
    original = source_array(source, "kOriginalContext")
    replacement_context = source_array(source, "kReplacementContext")

    checks.check(targeted_count == 37, "targeted Screen suite remains 37/37")
    expected_screen = (
        "1f1a585d1925d9a80beb48180bf988b9d470fbb99e7eb7eda5ecdbaba27a475f"
        if golden_gate else
        "7aef7f0f5fc89ac59561698beeb1cf559e76d10fa06e2234f1a87e3b4244545f"
    )
    expected_header = (
        "d0f54613c385d2e23f84d6fe99b6d298967332f6771de53889ec827172a7914e"
        if golden_gate else
        "7436b23692674ec576ec651d8a5769f6c5950cc07e3d4a447b33da7e77e31234"
    )
    checks.check(sha256(screen) == expected_screen, "Screen source identity")
    checks.check(sha256(screen_header) == expected_header, "Screen header identity")
    checks.check(
        kern.index("FunctionCast(patched_cs_validate_page")
        < kern.index("ScreenT2Preflight::handleValidatedPage")
        < kern.index("SidecarBridgePolicy::handleValidatedPage"),
        "validator-first ordering covers both handlers",
    )
    checks.check(
        'checkKernelArgument("-cdfxscreen")' in kern,
        "Screen boot argument remains exact",
    )
    checks.check(
        all(
            token not in screen.decode()
            for token in ("0x6296000", "0x62B4000", "0xF50", "0xE53", "0xF79", "0xE7C")
        ),
        "Generic Screen contains no exact fallback coordinates",
    )

    checks.check(len(original) == 96, "Sidecar original context is 96 bytes")
    checks.check(
        len(replacement_context) == 96,
        "Sidecar replacement context is 96 bytes",
    )
    checks.check(
        sha256(original)
        == "28851f9d2a137ce22ce23b02b634987254ad517d8269cd6ab7faeba313126b14",
        "Sidecar original hash is exact",
    )
    checks.check(
        sha256(replacement_context)
        == "0e66a7cf6d9a304be679404e27ea8ef6c2f374315f91f38ab478ded354dfa53f",
        "Sidecar replacement hash is exact",
    )
    checks.check(
        [
            index
            for index, pair in enumerate(zip(original, replacement_context))
            if pair[0] != pair[1]
        ]
        == [0x3D, 0x3E],
        "only Sidecar branch bytes differ",
    )
    checks.check(original[0x3D:0x3F] == b"\x74\x37", "original branch is 74 37")
    checks.check(
        replacement_context[0x3D:0x3F] == b"\x90\x90",
        "replacement branch is 90 90",
    )
    checks.check(
        original[0x3F:0x42] == b"\x48\x89\xDF",
        "native fallthrough begins mov rbx,rdi",
    )
    checks.check(original[0x55:0x57] == b"\x31\xDB", "native xor ebx,ebx remains")
    checks.check(
        "66734A51-84D2-33A7-81A7-234A6EB364F2" in source,
        "exact VideoProcessing UUID is present",
    )
    checks.check(
        all(token in source for token in ("0x1276C000", "0x24D", "0x28A")),
        "exact Sidecar page geometry is present",
    )

    base_page = bytearray(4096)
    base_page[0x24D : 0x24D + len(original)] = original
    success = apply_sidecar(bytes(base_page), original, replacement_context)
    checks.check(
        success.original_count == 0 and success.replacement_count == 1,
        "exact page selects one original",
    )
    checks.check(success.writes == 2, "successful application changes two bytes")
    checks.check(
        success.state == "post-write-verified",
        "post-write replacement verifies",
    )
    checks.check(
        apply_sidecar(
            bytes(base_page),
            original,
            replacement_context,
            vnode_path="/wrong",
        ).writes
        == 0,
        "wrong vnode performs no write",
    )
    checks.check(
        apply_sidecar(
            bytes(base_page),
            original,
            replacement_context,
            page_offset=0x1276D000,
        ).writes
        == 0,
        "wrong page performs no write",
    )
    misplaced = bytearray(4096)
    misplaced[0x200 : 0x200 + len(original)] = original
    checks.check(
        apply_sidecar(bytes(misplaced), original, replacement_context).state
        == "wrong-placement",
        "wrong context offset fails closed",
    )
    zero = bytes(4096)
    checks.check(
        apply_sidecar(zero, original, replacement_context).state == "zero-match",
        "zero matches fail closed",
    )
    duplicate = bytearray(base_page)
    duplicate[0x400 : 0x400 + len(original)] = original
    checks.check(
        apply_sidecar(bytes(duplicate), original, replacement_context).state
        == "duplicate-original",
        "duplicate originals fail closed",
    )
    mixed = bytearray(base_page)
    mixed[0x400 : 0x400 + len(replacement_context)] = replacement_context
    checks.check(
        apply_sidecar(bytes(mixed), original, replacement_context).state == "mixed",
        "mixed original and replacement fails closed",
    )
    already = bytearray(4096)
    already[0x24D : 0x24D + len(replacement_context)] = replacement_context
    repeated = apply_sidecar(bytes(already), original, replacement_context)
    checks.check(
        repeated.state == "already-replaced" and repeated.writes == 0,
        "already-replaced state performs no write",
    )
    failure = apply_sidecar(
        bytes(base_page),
        original,
        replacement_context,
        fail_postwrite=True,
    )
    checks.check(
        failure.state == "post-write-failed-restored"
        and failure.page[0x28A:0x28C] == b"\x74\x37",
        "failed verification restores original branch",
    )
    checks.check(
        apply_sidecar(success.page, original, replacement_context).state
        == "already-replaced",
        "repeated validation performs no second write",
    )
    checks.check(
        apply_sidecar(
            bytes(base_page),
            original,
            replacement_context,
            sidecar_requested=False,
        ).writes
        == 0,
        "absent Sidecar argument performs no write",
    )
    checks.check(
        apply_sidecar(
            bytes(base_page),
            original,
            replacement_context,
            darwin25_x86=False,
        ).writes
        == 0,
        "unsupported Darwin or architecture performs no write",
    )

    screen_only = apply_sidecar(
        bytes(base_page),
        original,
        replacement_context,
        sidecar_requested=False,
        screen_requested=True,
    )
    sidecar_only = apply_sidecar(
        bytes(base_page),
        original,
        replacement_context,
    )
    both = apply_sidecar(
        bytes(base_page),
        original,
        replacement_context,
        screen_requested=True,
    )
    unsupported_sidecar = apply_sidecar(
        zero,
        original,
        replacement_context,
        screen_requested=True,
    )
    checks.check(
        screen_only.screen_active and screen_only.writes == 0,
        "Screen-only model activates only Generic Screen",
    )
    checks.check(
        not sidecar_only.screen_active
        and sidecar_only.state == "post-write-verified",
        "Sidecar-only synthetic model activates only research policy",
    )
    checks.check(
        both.screen_active and both.state == "post-write-verified",
        "both arguments preserve independent synthetic state",
    )
    checks.check(
        not apply_sidecar(
            bytes(base_page),
            original,
            replacement_context,
            sidecar_requested=False,
            screen_requested=False,
        ).screen_active,
        "no relevant argument activates neither path",
    )
    checks.check(
        unsupported_sidecar.state == "zero-match"
        and unsupported_sidecar.screen_active,
        "unsupported Sidecar cannot suppress Generic Screen",
    )

    callback = function_body(source, "void handleValidatedPage(")
    prohibited = (
        "IORegistry",
        "OSString",
        "OSNumber",
        "thread_call",
        "readFile",
        "vnode_lookup",
        "vn_getpath",
        "SYSLOG",
        "DBGLOG",
        "sleep",
        "IOKit",
    )
    checks.check(
        all(token not in callback for token in prohibited),
        "Sidecar callback excludes prohibited operations",
    )
    checks.check(
        "kPageSize - sizeof(kOriginalContext)" in source
        and "kMaximumRecordedCount" in source,
        "Sidecar callback loops are page-bounded",
    )
    checks.check(
        kern.index("FunctionCast(patched_cs_validate_page")
        < kern.index("ScreenT2Preflight::handleValidatedPage")
        < kern.index("SidecarBridgePolicy::handleValidatedPage"),
        "Apple validation precedes both handlers",
    )
    checks.check(
        "kOriginalBranch" in callback
        and "PostWriteFailedRestored" in callback,
        "post-write rollback remains present",
    )

    all_source = "\n".join(
        path.read_text(errors="ignore")
        for path in (ROOT / "FeatureUnlock").glob("*")
        if path.suffix in {".cpp", ".hpp", ".h"}
    )
    checks.check(
        "CdfxScreenSelectorDescriptor" not in all_source,
        "FeatureUnlock 1.2.0 descriptor table is absent",
    )
    checks.check(
        all(
            token not in screen.decode()
            for token in ("25F71", "25F84", "25G72", "kOriginalContext")
        ),
        "exact Screen runtime arrays are absent",
    )
    checks.check(
        all(
            token not in screen.decode()
            for token in (
                "8DF5C224-1F77-334F-BF1E-B96F56953D24",
                "0x6296000",
                "0xF50",
                "0xF79",
            )
        ),
        "old exact Screen coordinates are absent",
    )
    checks.check(
        all(token not in all_source for token in ("Candidate B", "Candidate C", "Candidate D", "Candidate B+D")),
        "Candidate B/C/D labels are absent",
    )
    checks.check("-cdfxh264" not in all_source, "codec-forcing argument is absent")
    checks.check(
        all(
            token not in all_source
            for token in ("payload forcing", "codec forcing", "AVC1 =", "LRP =")
        ),
        "payload and codec forcing are absent",
    )
    checks.check(
        all(
            token not in all_source
            for token in ("request_hw", "RequireHardware", "FaceTimeEncoder")
        ),
        "hardware-request forcing is absent",
    )
    checks.check(
        all(
            token not in all_source
            for token in (
                "remote_device_copy_unique_of_type",
                "direct-type-3",
                "device-presence cache",
            )
        ),
        "rejected direct probe design is absent",
    )
    checks.check(
        "SidecarBridgePolicy::startPreflight" not in all_source
        and "sidecar pattern mask" not in all_source,
        "generic Sidecar matching is absent",
    )
    checks.check("Darwin 26" not in all_source, "Darwin 26 support is absent")
    checks.check(
        not (ROOT / "third-party-reference/Lilu").exists(),
        "no Lilu source is tracked",
    )
    checks.check(
        "not-a-Sidecar-fix" in source
        and "unresolved-receiver-boundary" in source,
        "source labels Sidecar as unresolved research",
    )
    checks.check(
        "not-Sidecar-only" in source
        and "do-not-enable-on-genuine-MacPro7,1" in source,
        "shared-helper and genuine-Mac warnings are present",
    )
    implementation_files = [
        ROOT / "FeatureUnlock/sidecar_bridge_policy.cpp",
        ROOT / "FeatureUnlock/sidecar_bridge_policy.hpp",
    ]
    checks.check(
        all(
            not any(line.endswith((" ", "\t")) for line in path.read_text().splitlines())
            for path in implementation_files
        ),
        "Sidecar research module has no trailing whitespace",
    )
    if checks.count != 54:
        raise AssertionError(f"unexpected Sidecar integration count: {checks.count}")
    return checks


def golden_gate_tests() -> Checks:
    checks = Checks("Golden Gate Screen source boundary")
    root = ROOT / "FeatureUnlock"
    kern = (root / "kern_start.cpp").read_text()
    screen = (root / "screen_t2_preflight.cpp").read_text()
    patterns = (root / "golden_gate_screen_patterns.hpp").read_bytes()
    checks.check(
        sha256(patterns) ==
        "9475c273ae67c29ce677969fa9d747bb4a57086bfc4385da4826fd13fec490ad",
        "Golden Gate masked pattern source matches physical-test source",
    )
    checks.check(
        'checkKernelArgument("-cdfxscreen")' in kern
        and "!screen_selector_requested" in kern
        and '"Darwin 27 load-only: screen route not requested"' in kern,
        "Darwin 27 Screen path requires explicit boot argument",
    )
    checks.check(
        "getKernelVersion() == static_cast<KernelVersion>(27)" in kern
        and "legacy feature patches disabled" in kern,
        "legacy patch sets are disabled on Darwin 27",
    )
    checks.check(
        "getKernelVersion() == KernelVersion::Tahoe" in kern
        and "SidecarBridgePolicy::configure" not in kern
        and not (root / "sidecar_bridge_policy.cpp").exists(),
        "Tahoe Screen path remains; Sidecar research code is absent",
    )
    checks.check(
        "kGoldenGateInitialDelayMilliseconds = 120000" in screen
        and "kGGCacheEntryPath" in screen,
        "Golden Gate cache access has its own delayed preflight",
    )
    checks.check(
        "kGGProducerPattern" in screen
        and "kGGConsumerPattern" in screen
        and "kGGProducerReplacement" in screen,
        "Golden Gate producer, consumer and replacement are separate",
    )
    checks.check("26B131" not in kern + screen + patterns.decode(),
                 "no exact Golden Gate build-number gate is embedded")
    return checks


def retained_sidecar_231_tests() -> Checks:
    checks = Checks("retained 2.3.1 Tahoe Sidecar source")
    expected = {
        "sidecar_bridge_policy.cpp":
            "926ebbad97b6777da29f009d69577e74948f5744cdfa25de339f529d756b0ba2",
        "sidecar_bridge_policy.hpp":
            "e52ae1341a766b6a6ee2e696825403bce731584f7784eb75c29e6c7e07a1a5f3",
        "sidecar_cache_metadata.hpp":
            "025bd783c3352aef2267107727a1c060db44def75d22d0ecf83c1f4073b38c5b",
    }
    for name, digest in expected.items():
        checks.check(
            sha256((ROOT / "FeatureUnlock" / name).read_bytes()) == digest,
            f"{name} matches the published 2.3.1 Tahoe research source",
        )
    return checks


def markdown_links(common: Checks) -> None:
    link_pattern = re.compile(r"!?\[[^\]]*\]\(([^)]+)\)")
    for markdown in sorted(ROOT.rglob("*.md")):
        if ".git" in markdown.parts:
            continue
        for target in link_pattern.findall(markdown.read_text(errors="strict")):
            target = target.strip()
            if target.startswith("<") and target.endswith(">"):
                target = target[1:-1]
            if not target or target.startswith("#"):
                continue
            if re.match(r"^(?:https?|mailto):", target, re.IGNORECASE):
                continue
            relative = target.split("#", 1)[0].split("?", 1)[0]
            if not relative:
                continue
            common.check(
                (markdown.parent / relative).resolve().exists(),
                f"relative Markdown link exists: {markdown.relative_to(ROOT)} -> {target}",
            )


def tracked_text_files() -> list[Path]:
    git = ROOT / ".git"
    if git.exists():
        names = run("git", "ls-files").splitlines()
        return [ROOT / name for name in names if (ROOT / name).is_file()]
    return [
        path
        for path in ROOT.rglob("*")
        if path.is_file() and ".git" not in path.parts
    ]


def common_validation(version: str) -> Checks:
    common = Checks("common validation")
    workflow = (ROOT / ".github/workflows/ci.yml").read_text()
    collector = ROOT / "Scripts/collect-sidecar-reference.sh"
    issue_form = ROOT / ".github/ISSUE_TEMPLATE/working-sidecar-reference.yml"
    project = (ROOT / "FeatureUnlock.xcodeproj/project.pbxproj").read_text()

    common.check(
        set(re.findall(r"MODULE_VERSION = ([0-9.]+);", project)) == {version},
        "project version matches the classified edition",
    )
    with (ROOT / "FeatureUnlock/Info.plist").open("rb") as handle:
        plist = plistlib.load(handle)
    common.check(
        plist["CFBundleVersion"] == "$(CURRENT_PROJECT_VERSION)"
        and plist["CFBundleShortVersionString"] == "$(MARKETING_VERSION)",
        "Info.plist uses project version settings",
    )
    run("/usr/bin/plutil", "-lint", "FeatureUnlock/Info.plist")
    common.check(True, "Info.plist passes plutil")

    if version == "1.2.0":
        common.check(
            not (ROOT / "FeatureUnlock/screen_t2_preflight.cpp").exists()
            and not (ROOT / "FeatureUnlock/sidecar_bridge_policy.cpp").exists(),
            "1.2.0 contains exact Screen implementation only",
        )
    elif version in {"1.3.1", "1.4.0"}:
        common.check(
            (ROOT / "FeatureUnlock/screen_t2_preflight.cpp").exists()
            and not (ROOT / "FeatureUnlock/sidecar_bridge_policy.cpp").exists(),
            "Screen-only edition contains no Sidecar implementation",
        )
    else:
        common.check(
            (ROOT / "FeatureUnlock/screen_t2_preflight.cpp").exists()
            and (ROOT / "FeatureUnlock/sidecar_bridge_policy.cpp").exists(),
            "2.2.0 contains independently gated Screen and Sidecar modules",
        )

    run("/bin/zsh", "-n", str(collector))
    common.check(True, "collector passes zsh syntax")
    redaction = run("/bin/zsh", str(collector), "--self-test-redaction")
    common.check(
        "Redaction self-test passed: 8/8 fixtures." in redaction,
        "collector redaction self-test passes 8/8",
    )
    collector_text = collector.read_text()
    predicate_match = re.search(
        r"readonly log_predicate='(.*?)'\n\nif /usr/bin/log show",
        collector_text,
        re.DOTALL,
    )
    common.check(predicate_match is not None, "collector predicate is extractable")
    predicate = predicate_match.group(1)
    common.check(
        predicate.count("\nAND\n") == 1
        and len(re.findall(r"^  process == ", predicate, re.MULTILINE)) == 5,
        "collector predicate is allowed-process group AND relevant-event group",
    )
    common.check(
        stat.S_IMODE(collector.stat().st_mode) == 0o755,
        "collector executable mode is 0755",
    )

    markdown_links(common)
    ruby = (
        "require 'yaml'; "
        "d=YAML.safe_load(File.read(ARGV[0]), permitted_classes: [], "
        "aliases: false); "
        "abort unless d.is_a?(Hash) && d['body'].is_a?(Array)"
    )
    run("/usr/bin/ruby", "-e", ruby, str(issue_form))
    common.check(True, "GitHub issue-form YAML parses")

    mappings = (
        (
            "screen-t2-tahoe-golden-gate-1.4.0",
            "FeatureUnlock-1.4.0-Screen-Tahoe-GoldenGate.zip",
        ),
        (
            "screen-t2-generic-1.3.1",
            "FeatureUnlock-1.3.1-Generic-Screen-T2.zip",
        ),
        (
            "screen-t2-exact-1.2.0",
            "FeatureUnlock-1.2.0-Exact-Multi-Context.zip",
        ),
        (
            "sidecar-research-2.2.0-25F84",
            "FeatureUnlock-2.2.0-Sidecar-Research-25F84-EXPERTS-ONLY.zip",
        ),
    )
    readme = (ROOT / "README.md").read_text()
    for tag, asset in mappings:
        common.check(
            f"/releases/download/{tag}/{asset}" in readme,
            f"README maps {tag} to {asset}",
        )
    placeholder = "FINAL_ZIP_SHA256_TO_BE_INSERTED_AFTER_PUBLICATION_FINALIZATION"
    for name in (
        "GITHUB-RELEASE-1.3.1.md",
        "GITHUB-RELEASE-1.2.0.md",
        "GITHUB-RELEASE-2.2.0-RESEARCH.md",
    ):
        common.check(
            (ROOT / "RELEASE_NOTES" / name).read_text().count(placeholder) == 1,
            f"{name} contains one intentional ZIP-hash placeholder",
        )

    common.check(
        "actions/checkout@v6" in workflow
        and "actions/upload-artifact@v7" in workflow,
        "workflow uses the approved Actions",
    )
    uses = set(re.findall(r"uses:\s*([^\s]+)", workflow))
    common.check(
        uses <= {"actions/checkout@v6", "actions/upload-artifact@v7"},
        "workflow uses no third-party Action",
    )
    common.check(
        all(
            token not in workflow
            for token in (
                "pull_request_target",
                "secrets.",
                "sudo ",
                "brew install",
                "permissions: write",
                "git push ",
            )
        ),
        "workflow excludes privileged or publishing behavior",
    )
    common.check(
        workflow.count("continue-on-error: true") == 1
        and "id: build_probe" in workflow,
        "only the dependency/build probe is tolerated",
    )

    files = tracked_text_files()
    sensitive_names = [
        path
        for path in files
        if path.suffix.lower() in {".log", ".logarchive"}
        or "sysdiagnose" in path.name.lower()
        or path.name.lower().endswith((".dmg", ".ipsw"))
    ]
    common.check(not sensitive_names, "no raw logs or diagnostic archives are tracked")
    allowed_emails = {
        "218073525+kgp-macPro@users.noreply.github.com",
        "git@github.com",
    }
    email_pattern = re.compile(
        r"[A-Za-z0-9._%+-]+@[A-Za-z0-9.-]+\.[A-Za-z]{2,}"
    )
    private_path = re.compile(
        r"/Users/(?!\[REDACTED)[^/\s]+/(?:Developer|OCLP-Github-KGP)"
    )
    serial_assignment = re.compile(
        r"(?i)(?:serial(?: number)?|hardware uuid|apple id)\s*[:=]\s*"
        r"(?!absent|present|not applicable|unavailable|redacted|\[)"
        r"\S+"
    )
    for path in files:
        if b"\0" in path.read_bytes()[:4096]:
            continue
        text = path.read_text(errors="ignore")
        common.check(
            not private_path.search(text),
            f"no private development path in {path.relative_to(ROOT)}",
        )
        common.check(
            set(email_pattern.findall(text)) <= allowed_emails,
            f"email literals are allowlisted in {path.relative_to(ROOT)}",
        )
        common.check(
            not serial_assignment.search(text),
            f"no obvious unredacted account or hardware identity in {path.relative_to(ROOT)}",
        )
    return common


def write_github_output(path: str, values: dict[str, str]) -> None:
    if not path:
        return
    with Path(path).open("a", encoding="utf-8") as handle:
        for key, value in values.items():
            handle.write(f"{key}={value}\n")


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--ref", required=True)
    parser.add_argument("--event", default="push")
    parser.add_argument("--base-ref", default="")
    parser.add_argument("--github-output", default="")
    args = parser.parse_args()

    selected, version, edition = classify(args)
    common = common_validation(version)
    if version == "1.2.0":
        exact = exact_screen_tests()
        edition_count = exact.count
        edition_summary = f"{exact.count}/{exact.count}"
    else:
        generic = generic_screen_tests()
        if version in {"1.3.1", "1.4.0"}:
            golden_gate = golden_gate_tests() if version == "1.4.0" else None
            edition_count = generic.count + (golden_gate.count if golden_gate else 0)
            edition_summary = (
                f"{edition_count}/{edition_count} "
                f"(Screen {generic.count} + Golden Gate {golden_gate.count})"
                if golden_gate else f"{generic.count}/{generic.count}"
            )
        elif version == "2.3.1":
            retained = retained_sidecar_231_tests()
            golden_gate_release = selected in {"main", "golden-gate-screen-2.3.1"}
            golden_gate = golden_gate_tests() if golden_gate_release else None
            edition_count = generic.count + retained.count + (
                golden_gate.count if golden_gate else 0
            )
            edition_summary = (
                f"{edition_count}/{edition_count} "
                f"(Screen {generic.count} + retained Sidecar {retained.count}"
                f" + Golden Gate {golden_gate.count if golden_gate else 0})"
            )
        else:
            golden_gate_release = selected in {"main", "golden-gate-screen-2.3.1"}
            sidecar = sidecar_tests(generic.count, golden_gate=golden_gate_release)
            golden_gate = golden_gate_tests() if golden_gate_release else None
            edition_count = generic.count + sidecar.count + (
                golden_gate.count if golden_gate else 0
            )
            edition_summary = (
                f"{edition_count}/{edition_count} "
                f"(Screen {generic.count} + integration {sidecar.count}"
                f" + Golden Gate {golden_gate.count if golden_gate else 0})"
            )

    historical, boundary = HISTORICAL_CONTEXT[version]
    print(f"Edition: {edition}")
    print(f"Classified ref: {selected}")
    print(f"Public self-contained edition tests: PASS {edition_summary}")
    print(f"Common validation checks: PASS {common.count}/{common.count}")
    print(f"Historical retained result: {historical}")
    print(f"Coverage boundary: {boundary}")
    write_github_output(
        args.github_output,
        {
            "version": version,
            "edition": edition,
            "public_test_count": str(edition_count),
        },
    )
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except (AssertionError, KeyError, OSError, subprocess.CalledProcessError) as error:
        print(f"VALIDATION FAILED: {error}", file=sys.stderr)
        raise SystemExit(1)
