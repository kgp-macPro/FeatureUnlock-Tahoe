# GitHub Publication Checklist

These commands and web-interface steps are for the remaining controlled
manual publication. The three publication branches were initially pushed
while the repository was private. The corrected clean-history branch updates,
publication-tag pushes, and GitHub Releases described below have not been
executed.

## 1. Verify the existing private staging repository

Before updating a branch:

1. Verify that `kgp-macPro/FeatureUnlock-Tahoe` exists.
2. Verify that it is **Private**.
3. Verify that only the three intended publication branches are present.
4. Verify their current remote tips:
   - `main`:
     `52e2b932838c7b1d56c71a5b707949bd31dcdc79`;
   - `reference/screen-t2-exact-1.2.0`:
     `2280cefbb8052cc5417ad5e12863ee1815a75b5a`;
   - `research/sidecar-macpro71-local-h264-25F84`:
     `d9a40f0e4c269676ebcdf886ab65f0e55277d2cf`.
5. Verify that none of the three publication tags exists remotely.
6. Keep the repository private until all corrected branches, tag workflows,
   release drafts, assets, hashes, warnings, and links have been reviewed.

## 2. Mandatory local pre-push audit

Run these checks before adding `origin`:

- canonical working tree is clean;
- `main`, `reference/screen-t2-exact-1.2.0`, and
  `research/sidecar-macpro71-local-h264-25F84` point to the approved tips;
- all three annotated tags point to those approved tips;
- repository-local `user.email` is exactly
  `218073525+kgp-macPro@users.noreply.github.com`;
- every reachable non-upstream publication commit and annotated tag object
  uses the approved project identity;
- no reachable publication commit, tag object, or public file contains the
  previously excluded personal email address;
- no public file contains the previously excluded personal first name;
- no public file contains a private donor path, personal identifier, raw log,
  or raw evidence;
- release bundles, manifests, checksums, and final ZIPs match the intended
  branch and tag state;
- `.github/workflows/ci.yml` is the sole workflow and its display name is
  **FeatureUnlock-Tahoe CI**;
- inherited `.github/workflows/main.yml` is intentionally absent;
- no unintended local branch or tag is selected for publication.

Useful local checks include:

```sh
git status --short
git config --local --get user.name
git config --local --get user.email
git show-ref --heads
git show-ref --tags -d
git log --format='%H %P %an <%ae> %cn <%ce> %s' \
  upstream/master..main \
  upstream/master..reference/screen-t2-exact-1.2.0 \
  upstream/master..research/sidecar-macpro71-local-h264-25F84
```

For the excluded email audit, enter the address only into a temporary local
shell variable or audit tool; do not add it to documentation or command
history that will be published. Inspect annotated tag contents with
`git cat-file tag <tag>` and audit all three intended branch trees. Stop if
any identity, target, source, asset, or privacy check differs.

## 3. Verify the existing origin

Only after the pre-push audit succeeds:

```sh
git remote -v
git remote get-url origin
```

Before any corrected-history update, verify that the exact origin URL is:

```text
https://github.com/kgp-macPro/FeatureUnlock-Tahoe.git
```

Stop if it differs or if the remote repository is not the expected private
staging repository.

## 4. Dry-run the three corrected branch updates

The clean local histories changed after the initial private branch push.
Protect every update with the exact expected old remote tip:

```sh
git push --dry-run --force-with-lease=refs/heads/main:52e2b932838c7b1d56c71a5b707949bd31dcdc79 origin main
git push --dry-run --force-with-lease=refs/heads/reference/screen-t2-exact-1.2.0:2280cefbb8052cc5417ad5e12863ee1815a75b5a origin reference/screen-t2-exact-1.2.0
git push --dry-run --force-with-lease=refs/heads/research/sidecar-macpro71-local-h264-25F84:d9a40f0e4c269676ebcdf886ab65f0e55277d2cf origin research/sidecar-macpro71-local-h264-25F84
```

Review every advertised source and destination ref. Never use
plain `--force`, `git push --mirror`, or a blanket `git push --all`. Update
only the three intended branches with the exact force-with-lease guards.

## 5. Update the three private branches explicitly

```sh
git push --force-with-lease=refs/heads/main:52e2b932838c7b1d56c71a5b707949bd31dcdc79 origin main
git push --force-with-lease=refs/heads/reference/screen-t2-exact-1.2.0:2280cefbb8052cc5417ad5e12863ee1815a75b5a origin reference/screen-t2-exact-1.2.0
git push --force-with-lease=refs/heads/research/sidecar-macpro71-local-h264-25F84:d9a40f0e4c269676ebcdf886ab65f0e55277d2cf origin research/sidecar-macpro71-local-h264-25F84
```

Wait for the corrected private **FeatureUnlock-Tahoe CI** run on every branch.
Require a green **Validation and Tests** job for all three editions before
pushing any tag. A warning or failure limited to the explicitly non-blocking
**Unsigned x86_64 Build Probe** does not block publication. Investigate and
correct every red required validation result.

Confirm that the branch runs were classified as:

- `main` -> FeatureUnlock 1.3.1;
- `reference/screen-t2-exact-1.2.0` -> FeatureUnlock 1.2.0;
- `research/sidecar-macpro71-local-h264-25F84` -> FeatureUnlock 2.2.0.

## 6. Push the three tags only after corrected branch validation

The publication tags remain local until all three corrected branch runs are
green. First dry-run each new tag:

```sh
git push --dry-run origin screen-t2-generic-1.3.1
git push --dry-run origin screen-t2-exact-1.2.0
git push --dry-run origin sidecar-research-2.2.0-25F84
```

Then push exactly those annotated tags:

```sh
git push origin screen-t2-generic-1.3.1
git push origin screen-t2-exact-1.2.0
git push origin sidecar-research-2.2.0-25F84
```

Wait for the three **FeatureUnlock-Tahoe CI** tag runs and require a green
**Validation and Tests** job for every tag. Verify the tag-to-edition
classification and inspect any build-probe warning honestly. Set `main` as
the default branch after confirming all six intended refs.

## 7. Three separate GitHub Releases

Publish three separate releases. Do not combine the three prepared kext
packages in one release. Affected-system users and qualified researchers
download the explicitly named ZIP asset for their documented scope and do not
need to switch branches or tags.

| Release title | Tag | Curated release body | Classification | Latest | Pre-release | Prepared ZIP asset |
|---|---|---|---|---|---|---|
| FeatureUnlock 1.2.0 — Exact Multi-Context Screen T2 | `screen-t2-exact-1.2.0` | `RELEASE_NOTES/GITHUB-RELEASE-1.2.0.md` | normal conservative reference release | No | No | `FeatureUnlock-1.2.0-Exact-Multi-Context.zip` |
| FeatureUnlock 2.2.0 — Generic Screen T2 + Sidecar Research Preview | `sidecar-research-2.2.0-25F84` | `RELEASE_NOTES/GITHUB-RELEASE-2.2.0-RESEARCH.md` | experts-only research pre-release | No | Yes | `FeatureUnlock-2.2.0-Sidecar-Research-25F84-EXPERTS-ONLY.zip` |
| FeatureUnlock 1.3.1 — Generic Screen T2 | `screen-t2-generic-1.3.1` | `RELEASE_NOTES/GITHUB-RELEASE-1.3.1.md` | normal recommended release | Yes | No | `FeatureUnlock-1.3.1-Generic-Screen-T2.zip` |

GitHub's automatic **Source code (zip)** and **Source code (tar.gz)**
archives are source snapshots. They are not substitutes for the manually
uploaded, explicitly named FeatureUnlock packages.

## 8. Private release-staging sequence

This sequence is mandatory:

1. Keep the repository **Private**.
2. Confirm that the required **Validation and Tests** job is green for all
   three branches and all three annotated tags.
3. Prepare all three releases as drafts using the exact tags, titles, and
   curated bodies in the table above.
4. Upload the exact prepared asset to each draft:
   - 1.2.0:
     `FeatureUnlock-1.2.0-Exact-Multi-Context.zip`;
   - 2.2.0:
     `FeatureUnlock-2.2.0-Sidecar-Research-25F84-EXPERTS-ONLY.zip`;
   - 1.3.1:
     `FeatureUnlock-1.3.1-Generic-Screen-T2.zip`.
5. Calculate each finalized ZIP SHA-256 and replace the single
   `FINAL_ZIP_SHA256_TO_BE_INSERTED_AFTER_PUBLICATION_FINALIZATION`
   placeholder in its release body.
6. Preview and verify all three rendered release bodies.
7. Verify every tag, title, asset, finalized hash, warning, **Latest**
   setting, **Pre-release** setting, and direct prepared-package URL.
8. Publish FeatureUnlock 1.2.0 while the repository remains private. Leave
   **Latest** off and **Pre-release** off.
9. Publish FeatureUnlock 2.2.0 while the repository remains private. Enable
   **Pre-release** and leave **Latest** off.
10. Publish FeatureUnlock 1.3.1 while the repository remains private. Enable
   **Latest** and leave **Pre-release** off.
11. While authenticated and while the repository is still private, verify all
    three published releases and all three direct prepared-asset URLs.
12. Verify the Actions page shows green required validation for every
    published branch and tag; a warning limited to the non-blocking build
    probe is acceptable only after its log is reviewed.
13. Only after steps 1–12 pass, change repository visibility to **Public**.
14. Perform the complete logged-out or incognito public verification.

Before publishing each release, manually verify:

- correct tag;
- correct release title;
- correct curated release body;
- correct prepared ZIP asset;
- correct finalized ZIP SHA-256;
- correct **Latest** and **Pre-release** settings;
- rendered Markdown preview;
- no unresolved final-ZIP placeholder;
- no obsolete or provisional hash;
- no private path or identity;
- no raw evidence or logs;
- no internal publication instruction in reader-facing body text.

The mandatory publication order is:

1. FeatureUnlock 1.2.0 — normal reference release;
2. FeatureUnlock 2.2.0 — experts-only Pre-release;
3. FeatureUnlock 1.3.1 — normal Latest release.

The repository must not become public while README direct-download links
still point to draft-only, unpublished releases.

## 9. Repository metadata

Description:

> Independent FeatureUnlock-derived project for macOS Tahoe x86_64. Provides
> a runtime-validated outgoing AirPlay Screen Mirroring fix, tested on 25F71,
> 25F84 and 25G72, plus a conservative exact-context reference and a clearly
> separated, unresolved Sidecar research branch. Not an official Acidanthera
> release.

Topics:

```text
featureunlock hackintosh macos-tahoe airplay screen-mirroring sidecar lilu opencore x86-64 research
```

Preserve the distinction between the later Screen Mirroring regression and
the pre-existing Sidecar black-screen baseline throughout the README,
technical reports, Sidecar documents, release notes, and GitHub Release
bodies. The Screen correction is functional; Sidecar remains unresolved.
Require zero wording that claims or implies a proved common historical cause,
one shared mutation, or a functional Sidecar result.

Also require one consistent support and exclusion boundary across all public
documents and release bodies:

- systems that do not reproduce the documented outgoing Apple-receiver
  black-screen failure are told not to install or use FeatureUnlock 1.3.1 or
  1.2.0 and not to add `-cdfxscreen`;
- no recommendation is made about whether an unaffected user might need
  official upstream FeatureUnlock for an unrelated function;
- no package is presented as a general replacement for upstream
  FeatureUnlock;
- FeatureUnlock 2.2.0 is documented as a separate experts-only exception
  solely for its exact 25F84/MacPro7,1 Sidecar research scope;
- 2.2.0's `-cdfxscreen` and `-cdfxsidecar` components are documented as
  independently gated, while the retained combined integration evidence is
  explicitly limited to the test with both arguments active;
- no standalone `-cdfxsidecar`-only runtime validation is claimed;
- `-cdfxsidecar` is never recommended on a genuine Apple MacPro7,1;
- the established OCLP amfipassbeta configuration and OCLP-Mod 3.1.9 are
  recorded only as bounded exclusion controls;
- neither OCLP-derived configuration is described as the proved cause,
  solution, or superior variant;
- OCLP functionality and the FeatureUnlock-Tahoe AirPlaySender route
  correction remain separately attributed;
- OCLP-Mod 3.1.9 is not described as an official OCLP release without an
  authoritative source;
- no text claims that the two OCLP-derived configurations were tested
  identically on every build, disk, EFI, or test combination.

## 10. Visibility gate

Before changing the repository from Private to Public, verify that mandatory
private-staging steps 1–12 are complete:

1. Verify the README and all documentation on the intended branch.
2. Verify all three releases are published privately with their exact assets,
   warnings, and hashes.
3. Verify each direct prepared-package URL and asset filename.
4. Verify the 2.2.0 caution and Sidecar warning file.
5. Verify 1.3.1 is configured as Latest, 1.2.0 is a normal reference release,
   and 2.2.0 is configured as Pre-release.
6. Verify all six branch and tag workflow runs have green required
   **Validation and Tests** jobs.
7. Review any non-blocking build-probe warning without treating it as a
   successful build or a required-validation failure.
8. Obtain final human approval.
9. Change the repository to Public, then immediately perform mandatory
   logged-out/incognito verification.

This ordering prevents users from encountering incomplete releases or broken
prepared-package links during staging.

## 11. Post-publication verification

Perform a logged-out or incognito check and require:

- repository is Public only after approval;
- `main` is the default branch;
- all three intended branches and all three tags are present;
- FeatureUnlock 1.3.1 is marked **Latest**;
- FeatureUnlock 1.2.0 is neither **Latest** nor **Pre-release**;
- FeatureUnlock 2.2.0 is **Pre-release** and not **Latest**;
- all three prepared ZIP assets download successfully;
- all three README direct-download links work;
- generated Source code archives are visibly distinguished from prepared
  packages;
- every published ZIP SHA-256 matches the locally finalized value;
- required **Validation and Tests** jobs remain green for all three branches
  and all three tags;
- any non-blocking build-probe warning is accurately represented and has not
  hidden a required validation failure;
- rendered release Markdown contains no internal publication instruction;
- no final-ZIP placeholder remains;
- no private identity, path, raw log, or raw evidence is public;
- the Screen/Sidecar history and result separation is preserved.

## 12. Notify upstream developers

Notify the original FeatureUnlock developers with:

- the Generic Screen implementation;
- the exact Sidecar research delta;
- the sanitized technical and runtime reports;
- the shared-VideoProcessing-helper warning;
- an explicit statement that the project is independent and Sidecar remains
  unresolved.
