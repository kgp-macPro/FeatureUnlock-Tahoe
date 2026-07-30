# FeatureUnlock 1.3.1 — Generic Screen T2

**Status: Recommended / Latest**

FeatureUnlock 1.3.1 provides the preferred Darwin-25 x86_64 outgoing Screen
Mirroring route restoration for affected systems. It corrects the later
outgoing Screen Mirroring regression described by this project; it does not
address the historically separate Sidecar black-screen condition.

- Runtime validated on 25F71, 25F84, and 25G72.
- Enable with `-cdfxscreen`.
- Resolves layout changes dynamically through bounded exact-image preflight.
- Semantic, uniqueness, cache-format, or page-geometry changes fail closed.
- Restores Apple's existing native classic Screen route.
- Does not replace Apple's Screen Mirroring stack.
- Sidecar research and `-cdfxsidecar` are absent.

Systems that do not reproduce the documented outgoing Apple-receiver
black-screen failure should not download, install, load, or use FeatureUnlock
1.3.1 and should not add `-cdfxscreen`.

The persistent black-screen result was also reproduced with both the
established OCLP amfipassbeta configuration and OCLP-Mod 3.1.9 where tested.
This is a bounded exclusion control, not a finding that either configuration
caused or corrected the later regression; see the Incident History for the
complete boundary.

This release is designed for Darwin 25 as a family, not for a fixed build
list. The three listed builds are the runtime-validated set; compatibility is
not guaranteed for every future macOS 26.x build.

The authoritative environment used OpenCore 1.0.7, Lilu 1.7.2, and
CryptexFixup 1.0.6. CryptexFixup is documented for reproducibility and is not
declared as a required FeatureUnlock-Tahoe dependency.
