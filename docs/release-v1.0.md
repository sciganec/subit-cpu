# SUBIT-CPU v1.0 — Release Notes

Date: 2026-12-20.

## The short version

SUBIT-CPU started as a question — can a Belnap-logic CPU beat
classical architecture? — and the evidence answered it in two parts:
as a processor, no; as an evidence runtime on binary hardware, yes,
with measured parity against the best assembled alternatives and a
typed contract they do not provide in one piece. v1.0 is that
runtime, with every gate in the roadmap passed at least once and the
failures kept in the record.

## What shipped

- Core library (`runtime/subit_four.h/.c`): FOUR state, monotone
  accumulation, streaming operators, planner, decision routing,
  validation, structured reports, atomic publication, fixed-point.
- Provenance subsystem (`runtime/subit_prov.h/.c`): immutable report
  log, tombstone retraction, coordination-free merge, derived views,
  source reputation.
- Scalar reference interpreter (`runtime/subit_ref.h/.c`) and
  differential/property tests (`runtime/tests.c`, TESTS PASS).
- Three consumers checked against scalar references
  (`runtime/consumers.c`, CONSUMERS PASS).
- Specification v1.0 (`docs/specification-v1.0.md`), API freeze
  (`docs/api-v0.8.md`), full research record with code
  (`research/2026-12-20-belnap-cpu/`).

## Gates, honestly

- v0.4 differentiation: doctrinal routing failed first; adaptive
  routing tied the best alternative in all 5 simulated regimes.
- v0.5 provenance/reputation/retraction: convergence 50/50;
  reputation -85% decision cost under adversarial sources.
- v0.6 contract: complete, including reference interpreter.
- v0.7 planner: 0.0% regret out of sample.
- v0.8 corpus: first run failed on CIFAR-10H (agreement is not
  correlation); calibration-cost policy selection restored parity,
  0.0186 vs Kleene 0.0410.

## Not claimed

Superiority over assembled alternatives; energy advantage (never
measured); parallel backend; SUBIT-IR; fact-checking-corpus
validation. See specification §8 for the open list.
