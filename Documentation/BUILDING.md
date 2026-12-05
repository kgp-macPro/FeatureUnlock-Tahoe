# Building FeatureUnlock-Tahoe

## Requirements

- macOS with Xcode;
- a compatible official Lilu development package;
- MacKernelSDK matching the supported FeatureUnlock build workflow;
- x86_64 build destination.

Keep build dependencies and output untracked. Do not vendor local SDKs,
DerivedData, or kext build products into Git.

The official upstream snapshot retained by this project declares no Git
submodules, so no `git submodule update` step is required for this snapshot.
Prepare compatible Lilu development files and MacKernelSDK according to the
upstream FeatureUnlock build layout. In the current Xcode project,
MacKernelSDK headers are referenced under
`$(PROJECT_DIR)/MacKernelSDK/Headers`, its x86_64 library is referenced under
`$(PROJECT_DIR)/MacKernelSDK/Library/x86_64`, and Lilu resources are
referenced under `$(PROJECT_DIR)/Lilu.kext/Contents/Resources`. Do not infer a
universal dependency path for a different upstream snapshot; inspect that
snapshot's Xcode project.

The validated project used Lilu 1.7.2 at commit
`e4748cc081bf060302c7d3c44a643ce1d11b7e1d` and MacKernelSDK at commit
`05094e5e88cec7caedbfb35e8449ed0db94bf95b`, both from their official
Acidanthera repositories. The validated runtime environment also contained
CryptexFixup 1.0.6, but it is recorded as environment context only: it is not
a build dependency, a required FeatureUnlock-Tahoe dependency, or part of the
AirPlaySender selector implementation.

The physically tested **1.4.0** release binary was assembled with the pinned
dependencies and Xcode's direct x86_64 compiler/linker tools. On the Golden
Gate test host, `xcodebuild` itself stopped before compilation because its
CoreSimulator framework was unavailable. The successful direct-tool build is
not a claim that `xcodebuild` or Xcode was repaired on that host.

## Command

```sh
/Applications/Xcode.app/Contents/Developer/usr/bin/xcodebuild \
  -quiet \
  -project FeatureUnlock.xcodeproj \
  -scheme FeatureUnlock \
  -configuration Release \
  -destination 'platform=macOS,arch=x86_64' \
  -derivedDataPath /tmp/FeatureUnlock-Tahoe-DerivedData \
  CONFIGURATION_BUILD_DIR=/tmp/FeatureUnlock-Tahoe-Release \
  CODE_SIGNING_ALLOWED=NO \
  CODE_SIGNING_REQUIRED=NO \
  clean build
```

Do not use the resulting unsigned build without reviewing the matching release
notes and boot-argument requirements.

Building the fork does not make it appropriate for an unaffected system.
Systems that do not reproduce the documented outgoing Apple-receiver
black-screen failure should not download, install, load, or use the 1.3.1 or
1.2.0 Screen release. FeatureUnlock 2.2.0 is a separate experts-only exception
solely for its exact documented Sidecar research scope and is not a general
upstream replacement.

## Reproducibility

Build identity can change with source path, toolchain, SDK, timestamps, or
other nondeterministic Mach-O inputs. Compare:

- source tree and version fields;
- architecture and Mach-O UUID;
- executable and Info.plist SHA-256;
- deterministic bundle-content manifest;
- test-suite results.

Any difference from a reference artifact must be explained before publication.

## Continuous integration

The [CI workflow](CONTINUOUS-INTEGRATION.md) runs a blocking public validation
job and a separate, explicitly non-blocking unsigned x86_64 build probe. The
probe prepares the exact public dependency revisions above in a runner
temporary directory and builds a temporary copy of the source. It never writes
dependencies or products into the checked-out repository.

The probe's environment-sensitive build step alone is tolerated because
dependency availability or runner provisioning may differ. A failure there is
reported visibly and is not described as a successful build. Public source
tests, documentation checks, version checks, collector safety checks, and
privacy checks remain blocking.

The public CI suite intentionally reports smaller reproducible counts than the
retained historical validation:

- FeatureUnlock 1.3.1: 37/37 public assertions; 181/181 historical;
- FeatureUnlock 1.2.0: 31/31 public assertions; 34/34 historical;
- FeatureUnlock 2.2.0: 91/91 public assertions; 240/240 historical.

Private retained contexts, extracted Apple binaries, runtime logs, and
unpublished baseline archives are neither accessed nor represented as CI
coverage. An unsigned Actions artifact, when the build probe succeeds, is a
temporary buildability result rather than an official FeatureUnlock-Tahoe
release package.

The supported runtime contract and tested platform are documented in the
[README](../README.md). Building a binary does not establish compatibility
with an untested future macOS 26.x build or with the exact Sidecar research
path on another build or SMBIOS identity.
