# Screen Mirroring Test Matrix

## Runtime matrix

| Release | 25F71 | 25F84 | 25G72 |
|---|---|---|---|
| 1.3.1 Generic Screen | Runtime validated | Runtime validated | Runtime validated |
| 1.2.0 Exact Screen | Human-observed runtime validation | Human-observed runtime validation | Human-observed runtime validation |
| 2.2.0 Generic Screen | Not tested as the combined 2.2.0 package | Visible Screen Mirroring succeeded before and after the Sidecar attempt in the same 25F84 boot | Not tested as the combined 2.2.0 package |
| 2.2.0 Sidecar research | Unsupported | Exact mutation applied and post-write verified; local H.264/payload-123 sender path reached; iPad remained black | Unsupported |

Historical context:

| Release | Result | Role |
|---|---|---|
| 1.1.99 | First exact functional proof on 25F84; its fixed context failed closed on other layouts | Historical proof only |
| 1.3.0 | CHB-52 split-cache parser defect on 25F84; no authorization or write | Obsolete, correctly failed closed |

## Static suites

| Release | Required suite | Result |
|---|---|---|
| 1.2.0 | exact-context selection, ambiguity, corruption, duplicate, mixed-state, placement, identity, rollback | passed |
| 1.3.1 | producer, consumer, parser, authorization, callback, race, future-layout, future-semantic, and exclusion tests | 181/181 passed |
| 2.2.0 | unchanged 181 Screen regressions plus 59 integration/Sidecar tests | 240/240 passed |

## Interpretation

“Runtime validated” combines retained machine-readable authorization and
mutation state with the documented visible functional result.
“Human-observed runtime validation” records the visible result but does not
claim an equivalent machine-readable archive for every older 1.2.0 run.

FeatureUnlock 2.2.0 was tested as a combined package only on 25F84 with both
`-cdfxscreen` and `-cdfxsidecar`. Screen Mirroring produced visible output
before and after the Sidecar attempt in the same boot. The Sidecar policy
applied, but the iPad remained black. No Sidecar row represents functional
visible Sidecar output.

The histories are separate: Screen Mirroring had a working baseline and
later regressed, while Sidecar was black from the beginning of testing on
this Hackintosh and has no proved working visible baseline. The combined test
evaluated independent operation and possible cross-interference; it did not
test one mutation for a shared failure or prove a common cause.

Systems without the documented Screen failure should not download, install,
load, or use 1.3.1 or 1.2.0. FeatureUnlock 2.2.0 is a separate exact
expert-research exception, not a general upstream replacement.
Independent component gating does not establish a standalone
`-cdfxsidecar`-only runtime result: the retained combined test used both
arguments.
