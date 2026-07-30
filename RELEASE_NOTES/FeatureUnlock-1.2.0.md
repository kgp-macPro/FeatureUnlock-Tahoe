# FeatureUnlock 1.2.0 — Exact Multi-Context Screen T2

**Status: Conservative reference**

FeatureUnlock 1.2.0 is an exact-context correction for the later outgoing
Screen Mirroring regression. It does not address the historically separate
Sidecar black-screen condition.

It is only for an affected system reproducing that documented outgoing
Apple-receiver failure on exactly 25F71, 25F84, or 25G72. Unaffected systems
should not download, install, load, or use this exact-context reference.

- Exact fail-closed contexts for 25F71, 25F84, and 25G72.
- Enable with `-cdfxscreen`.
- Same-UUID 25F71/25F84 contexts are disambiguated by exact bytes.
- Activates only on macOS 26.5 / 25F71, macOS 26.5.2 / 25F84, and
  macOS 26.6 / 25G72.
- Every unknown, unlisted, or ambiguous build fails closed.
- The successful mutation changes only `0F 95 C0` to `B0 00 90`.
- Sidecar research and `-cdfxsidecar` are absent.

FeatureUnlock 1.3.1 is recommended for normal use because it safely resolves
layout-only changes dynamically.

The three 1.2.0 builds have human-observed runtime validation. Equivalent
full machine-readable 1.2.0 archives are not claimed for every run.

The persistent black-screen result was also reproduced with both the
established OCLP amfipassbeta configuration and OCLP-Mod 3.1.9 where tested.
This is a bounded exclusion control, not a finding that either configuration
caused or corrected the later regression; see the Incident History for
details.
