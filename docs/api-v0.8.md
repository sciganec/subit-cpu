# SUBIT-CPU Runtime API — v0.8 freeze candidate

**Status: freeze candidate, not yet stable.** The core API shape in
`runtime/subit_four.h` is frozen for the v0.8 line: changes to existing
signatures or semantics require a version bump; additive functions are
allowed.

Frozen surface:

- State: `SfState`, `sf_new`, `sf_free`, `sf_clear`, `sf_get`,
  `sf_report`.
- Accumulation: `sf_sjoin_batch`, `sf_sjoin_planar` (no-alias contract).
- Whole-state ops: `sf_and`, `sf_or`, `sf_sjoin`, `sf_smeet`, `sf_not`.
- Observables: `sf_counts`, `sf_report_make` (`SfReport`).
- Planner: `sf_planner_use_sparse` (threshold may be re-measured;
  signature and meaning frozen).
- Decisions: `SfDecision`, `sf_decide` (margin semantics frozen;
  routing policy above it may evolve).
- Contract: `sf_validate`, `sf_publish`, `sf_fixed_point`.

Not frozen: provenance/reputation/retraction subsystem API (v0.5 design
exists as records + tombstones, no C API yet), parallel execution,
SUBIT-IR. These enter additively or not at all.

Compatibility policy: a breaking change bumps the minor version before
v1.0 and the major version after; the specification records which
evidence forced the change.
