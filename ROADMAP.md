# SUBIT-CPU Roadmap

This roadmap is an evidence-gated sequence, not a promise that every proposed backend will ship. Each stage states its gate before the work; a failed gate narrows the claims or closes the branch, it does not weaken the baseline.

## v0.2 — Architectural baseline
**Status: specified.** Architecture, state-transition semantics, IR direction, iterative execution, compression obligations, validation levels, and benchmark protocol.

## v0.3 — Evidence runtime
**Status: prototyped and tested in part (2026-12-20).** Direction selected by the gated experiment roadmap R1–R9 (`research/2026-12-20-belnap-cpu/`); see `docs/specification-v0.3.md`. The prototype library in `runtime/` supports typed FOUR state, monotone accumulation, planar/sparse/worklist backends with a measured planner, optional weighted sidecar, and B/N decision routing. Maze, cellular automaton, and graph reachability consumers pass differential checks against scalar references.

Closed by evidence (specification §2): native FOUR processor, pure FOUR decision layer, planar as universal backend, four-level signalling in this project, functional-completeness claims for FOUR primitives.

## v0.4 — Differentiation proof
**Status: gate passed on first workload (2026-12-20), simulation only.** Runtime tied the best assembled alternative in all 5 regimes by adapting policy to correlation and follow-up costs; doctrinal B-always-escalate routing failed first and was replaced by cost-based routing. See `research/2026-12-20-belnap-cpu/DIFFERENTIATION_uk.md`. Real-corpus confirmation remains v0.8.
End-to-end streaming workload where B/N routing matters (multi-source fact verification with deadlines, escalation and ask-more follow-ups), compared against competently assembled alternatives: weighted-only log-odds, Kleene/NULL semantics, and counter-CRDT majority. Full cost: decision errors, follow-up costs, and state/merge behaviour.

Gate: the runtime must not lose to the best assembled alternative by more than 5% decision cost in any regime, and must win at least one regime, while providing typed routing and coordination-free merge in one contract. Failure narrows the project claim to a typed library over commodity parts.

## v0.5 — Provenance, reputation, retraction
**Status: reputation measured, retraction convergence PASS, C API implemented (2026-12-20).** `runtime/subit_prov.h/.c`: immutable records, tombstone retraction, union merge, derived FOUR view, reputation weights; covered by `runtime/tests.c`. Tombstone retraction over immutable report records preserves replica convergence 50/50 in property tests (`research/2026-12-20-belnap-cpu/ROADMAP_STEPS_uk.md`). Learned source weights cut decision cost by 85% under adversarial sources and 11% under sparse heterogeneity, slightly hurt under uniform known reliability, and did not help under high correlation.
Source identity and reputation learning from resolved escalations; retraction semantics that do not break monotone merge (epoch/versioned reports). FOUR state alone does not encode origin; this stage designs the subsystem the specification requires.

Gate: reputation weighting must beat the plain sidecar under heterogeneous/adversarial sources, and retraction must preserve replica convergence in property tests.

## v0.6 — Contract completion
**Status: done (2026-12-20).** `sf_validate`, structured `SfReport`, atomic `sf_publish`, exact `sf_fixed_point`, differential tests for every public operation (`runtime/tests.c`, PASS), and an independent scalar reference interpreter (`runtime/subit_ref.h/.c`) differentially tested against the library.
Close the remaining v0.2 runtime contract in the library: invariant validation, atomic publication, exact fixed-point detection, structured execution reports, independent reference interpreter, unit/property/differential test suite.

Gate: all consumers run through the structured contract; differential tests cover every public operation.

## v0.7 — Planner out of sample and parallel execution
**Status: planner PASS (2026-12-20).** Worst regret 0.0% at n=256K/1M/16M against the n=4M-fitted threshold. Parallel scaling remains R6-level (memory-bound parity); no parallel backend added without a win hypothesis.
Re-measure planner thresholds on other state sizes, topologies, and hardware; distinguish measured, estimated, and unknown costs; record planner decisions. Parallel merge/propagation only with defined dependencies, deterministic reductions where promised, and differential validation.

Gate: planner regret ≤10% out of sample; parallel scaling no worse than the raw bitset baseline.

## v0.8 — Decision corpus and API stabilisation
**Status: real-corpus gate PASS on CIFAR-10H (2026-12-20); API freeze candidate.** Held-out simulation first failed (correlation threshold 0.85 missed rho=0.7), passed at 0.80. On CIFAR-10H the agreement-rate correlation proxy broke (0.923 from accurate annotators, FOUR mode failed); planner selection by calibration-half decision cost restored parity with the best alternative (0.0186). See `research/2026-12-20-belnap-cpu/CORPUS_uk.md`. One corpus, one task; fact-checking corpora untested.
Validate the decision layer on a real corpus instead of simulation; freeze the core API shape and compatibility policy; SUBIT-IR only if a consumer needs it, with typed operations and rejection of invalid programs before execution.

Gate: decision-cost advantage or parity reproduced on the corpus; API changes after this stage require a version bump.

## Experimental track — Weight-space backend
Prototype a narrow deterministic workload independently of the core milestones. Record generated artifacts, parameter count, loop count, generation and runtime cost, memory, input bounds, reference accuracy, and failures. Do not make the core depend on it.

## v1.0 — Stable runtime
**Status: released (2026-12-20).** All gates v0.4–v0.8 passed at least once with caveats recorded; see `docs/specification-v1.0.md` and `docs/release-v1.0.md`. Differentiation claim is parity plus adaptivity plus typed contract, not superiority. Open after v1.0: a workload where B/N routing demonstrably wins, parallel backend, SUBIT-IR (only if a consumer needs it). Fact-checking corpus checked 2026-12-20 (FACTors): parity held via policy selection, pure FOUR lost 3x, graded verdicts are not B evidence; see `research/2026-12-20-belnap-cpu/FACTORS_uk.md`.
Release when the core API, execution semantics, validation suite, and benchmark protocol are stable, and the v0.4 differentiation gate has passed. Experimental backends need not graduate for v1.0.
