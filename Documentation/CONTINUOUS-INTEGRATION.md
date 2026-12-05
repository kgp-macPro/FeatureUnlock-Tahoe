# Continuous Integration

FeatureUnlock-Tahoe uses one read-only GitHub Actions workflow for the public
source editions. Its sole workflow file is `.github/workflows/ci.yml`, and
GitHub displays it as **FeatureUnlock-Tahoe CI**. The inherited upstream
`.github/workflows/main.yml` is intentionally absent. The workflow validates
public source and documentation on an Intel macOS runner and separately probes
unsigned x86_64 buildability.

CI is a publication and contributor-safety control. It is not a replacement
for physical runtime testing on the documented Hackintosh and receivers. A
green workflow does not prove outgoing Screen Mirroring or Sidecar
functionality on arbitrary hardware.

## Triggers and edition selection

The workflow runs for pushes and pull requests affecting:

- `main`;
- `reference/screen-t2-exact-1.2.0`;
- `research/sidecar-macpro71-local-h264-25F84`.

It also runs when any of these annotated release tags is pushed:

- `screen-t2-generic-1.3.1`;
- `screen-t2-exact-1.2.0`;
- `sidecar-research-2.2.0-25F84`.

The 1.4.0 release tag itself is not in the workflow's tag trigger list; the
same exact source is validated when pushed to `main`. Manual
`workflow_dispatch` runs are supported. Pull requests are classified
from their target branch; branch and tag runs are classified from the checked
out ref. Any unknown ref fails explicitly.

| Branch or tag | Edition |
|---|---|
| `main` | FeatureUnlock 1.4.0 Screen-only |
| `screen-t2-generic-1.3.1` | FeatureUnlock 1.3.1 |
| `reference/screen-t2-exact-1.2.0` or `screen-t2-exact-1.2.0` | FeatureUnlock 1.2.0 |
| `research/sidecar-macpro71-local-h264-25F84` or `sidecar-research-2.2.0-25F84` | FeatureUnlock 2.2.0 |

## Blocking Validation and Tests job

The required job is blocking and does not tolerate real test or validation
failures. It checks:

- the public, self-contained source and synthetic tests for the selected
  edition;
- Python syntax for public CI scripts;
- collector zsh syntax and its redaction self-test;
- the collector's allowed-process AND relevant-event predicate structure;
- Markdown relative links and README prepared-package mappings;
- GitHub issue-form YAML;
- the three tracked GitHub Release-template placeholders;
- branch, tag, product-version, and implementation-file consistency;
- `Info.plist` syntax and version;
- collector executable mode;
- accidental publication of raw logs, evidence archives, private development
  paths, non-public account addresses, or obvious unredacted identifiers.

The validator contains no private evidence, extracted Apple binary, KDK,
runtime log, or retained private test archive.

## Public test counts and historical coverage boundary

The public repository can reproduce the following real CI counts:

| Edition | Public CI result | Retained historical result | Omitted private-only coverage |
|---|---:|---:|---|
| FeatureUnlock 1.3.1 | 37/37 | 181/181 | 144-assertion retained baseline archive |
| FeatureUnlock 1.4.0 | 44/44 (37 Tahoe Screen source + 7 Golden Gate checks) | Physical Golden Gate 26B131 result documented separately | Physical receiver behavior cannot be reproduced in CI; 1.4.0 Tahoe binary not yet regression tested |
| FeatureUnlock 1.2.0 | 31/31 | 34/34 | three retained-context binary-equality checks |
| FeatureUnlock 2.2.0 | 91/91 | 240/240 | 144-assertion retained baseline plus five private-history or binary-dependent integration checks |

These smaller CI counts are intentional and exact. CI does not claim to
reproduce unpublished coverage.

The commands are:

```sh
python3 Scripts/ci/validate.py --event push --ref main
python3 Scripts/ci/validate.py --event push \
  --ref reference/screen-t2-exact-1.2.0
python3 Scripts/ci/validate.py --event push \
  --ref research/sidecar-macpro71-local-h264-25F84
```

## Non-blocking unsigned x86_64 build probe

The build-probe job starts only after the required job succeeds. Its actual
dependency/build step alone uses narrowly scoped failure tolerance. Reporting
still shows the real outcome, and no successful-build claim is printed when
the probe fails or is skipped.

The probe prepares official public dependencies at the documented revisions:

- Lilu 1.7.2 commit
  `e4748cc081bf060302c7d3c44a643ce1d11b7e1d`;
- MacKernelSDK commit
  `05094e5e88cec7caedbfb35e8449ed0db94bf95b`.

It builds a temporary copy outside the checkout with the direct Xcode command
documented in [Building](BUILDING.md). A successful probe verifies the kext,
x86_64 executable architecture, property list, selected edition version, and
clean source checkout.

Dependency availability and GitHub-runner provisioning may differ from the
retained local build environment. A failure limited to this explicitly
non-blocking step does not override a green required validation result.
Physical runtime validation and fully reproduced dependency provisioning are
outside the initial CI contract.

When the probe succeeds, its unsigned kext is packaged only as a temporary
Actions artifact retained for 14 days. It is not an official GitHub Release
package and is not a supported substitute for the prepared release ZIP.

## Workflow safety

The workflow:

- runs on `macos-26-intel`;
- grants only `contents: read`;
- uses only `actions/checkout@v6` and `actions/upload-artifact@v7`;
- uses no secret, write permission, `pull_request_target`, `sudo`, package
  manager, release action, tag action, or repository mutation;
- cancels a superseded run for the same workflow/ref or pull request;
- writes build dependencies and products only under the runner's temporary
  directory.

Official downloads remain the explicitly named prepared ZIP assets on the
GitHub Releases. GitHub-generated source archives and temporary Actions
artifacts are different products.
