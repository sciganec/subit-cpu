# SUBIT-CPU Specification v1.0 — Evidence Runtime

Date: 2026-12-20. Status: stable runtime contract. This document
supersedes `specification-v0.3.md` as the normative description of
what is implemented and what is claimed. Every claim below is either
backed by a named experiment/test in
`research/2026-12-20-belnap-cpu/` or explicitly marked unverified.

## 1. What SUBIT-CPU is

A software evidence runtime on binary hardware. The external contract
is Belnap FOUR semantics — each proposition is N (no evidence),
F (false evidence), T (true evidence), or B (both) — with an optional
weighted sidecar as internal precision, a provenance log as the record
of origin, and a decision layer that routes B (conflict) and N
(absence) differently. CPU in the name means computational core, not a
processor: a native FOUR processor as a classical-CPU replacement was
investigated and closed negatively (same gates, same bytes, no
functional completeness; research REPORT_uk.md).

## 2. Closed branches (evidence, not taste)

- Native FOUR CPU / ALU advantage in binary CMOS: FOUR is a pair of
  independent bit channels; each operator is exactly 2 gates per
  value; SJOIN/SMEET are bitwise OR/AND of codes.
- Pure FOUR decision layer: weighted log-odds dominates when source
  reliability is known (decision_r5.py).
- Doctrinal B-always-escalate routing: loses when ask-more is cheap
  (DIFFERENTIATION_uk.md). Routing is cost/correlation-adaptive.
- Planar bit-plane as universal backend: scalar worklist wins on
  grids by 1.3–9.2x (graph_prop.c).
- Agreement rate as correlation proxy: broke on CIFAR-10H (CORPUS_uk.md).
- Four-level signalling (PAM4) advantages do not transfer to FOUR
  semantics; multi-valued logic hardware is a separate project.

## 3. Semantics

Encoding `code = (t<<1)|f`: N=0, F=1, T=2, B=3. Operators:
NOT swaps channels; AND=(t1∧t2, f1∨f2); OR=(t1∨t2, f1∧f2);
SJOIN=(t1∨t2, f1∨f2); SMEET=(t1∧t2, f1∧f2). All primitives are
knowledge-monotone; the set is not functionally complete on FOUR
(no is-N, exactly-T, XOR). On {T,F} it restricts to classical logic.
FOUR preserves polarity structure, not provenance: origin, counts,
confidence, and time live in the provenance log and sidecar, never
in the FOUR value.

## 4. Components (implemented, tested)

- Core library `runtime/subit_four.h/.c`: planar state, monotone
  reports/batches, streaming AND/OR/SJOIN/SMEET/NOT, T/F/B/N counts,
  sparse/planar planner (sparse iff K < n/256, out-of-sample regret
  0.0% at 256K/1M/16M), ACT/ESCALATE/ASK_MORE routing with optional
  sidecar margin, `sf_validate`, structured `SfReport`, atomic
  `sf_publish`, exact `sf_fixed_point`. No-alias API contract.
- Provenance `runtime/subit_prov.h/.c`: immutable report records,
  tombstone retraction (order-independent), union merge, derived
  FOUR view, reputation weights log(p/(1-p)) clamped to [-4,4].
- Reference interpreter `runtime/subit_ref.h/.c`: independent scalar
  semantics from the (t,f) definitions; differential tests against
  the library in `runtime/tests.c` (TESTS PASS).
- Consumers `runtime/consumers.c`: maze two-sided reachability,
  Conway Life bit-planes, CSR graph reachability with conflict, all
  checked against scalar references (CONSUMERS PASS).

## 5. Decision layer (measured)

Policy is selected by measured decision cost on a calibration set of
resolved cases, not by doctrine or agreement statistics. Evidence:
simulation regimes tied the best assembled alternative in all 5
regimes (v0.4, thresholds in-sample; held-out passed after one
threshold correction); on CIFAR-10H (10k images, 514,200 human
labels) decision cost 0.0186, equal to weighted and counter
baselines, vs Kleene 0.0410. This is parity plus adaptivity plus a
typed contract — not demonstrated superiority. Learned reputation
helps under heterogeneous/adversarial sources (-85% adversarial,
-11% sparse heterogeneous in simulation), slightly hurts under
homogeneous accurate sources (0.0195 vs 0.0186 on CIFAR-10H), and
does not help under high source correlation.

## 6. Performance (measured, named regimes only)

Streaming FOUR ops on one binary core reach ~46–50 Gvalues/s
(memory-bound, AVX-512 VM); batched planar rule evaluation ~107x
best scalar packed implementation; incremental monotone merge up to
42x vs full recompute on small batches, identical to bitset OR (the
win belongs to algorithm and discipline, not to FOUR); library
overhead vs raw bitset ≈0% under fair same-buffer measurement;
full-cost vs SQLite 13–96x (representation win). Energy was never
measured; no energy claims are made.

## 7. Compatibility

The v0.8 API shape (`docs/api-v0.8.md`) is frozen for the v1.0 line;
additions are additive only. Breaking changes require a major
version bump.

## 8. Open obligations (honest list)

- Two real corpora (CIFAR-10H; FACTors fact-checking, leave-one-out
  protocol, `research/2026-12-20-belnap-cpu/FACTORS_uk.md`): parity
  held in both, via calibration-cost policy selection; pure FOUR
  lost 3x on FACTors because graded verdicts are not B evidence.
- Differentiation claim is parity-level; a workload where B/N routing
  demonstrably beats assembled alternatives is still open.
- Parallel backend, SUBIT-IR, optimizer, compression engine, and
  weight-space backend are unimplemented and not claimed.
- Planner thresholds measured on one VM class; re-measure per target.
- Decision costs cB/cN in corpus work were assumed, not measured.

## 9. Non-goals

Replacing general-purpose CPUs; four-level signalling hardware;
encoding provenance/confidence in FOUR values; claiming advantage
against weak baselines (byte-per-value, unbatched scalar).
