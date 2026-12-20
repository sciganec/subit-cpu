# SUBIT-CPU v0.3 Specification — Evidence Runtime

**Status: prototyped and tested in part; not a stable API.**
**Date: 2026-12-20.**
**Supersedes:** the direction of v0.2 where the two conflict; v0.2 remains
the architectural baseline for the broader state-transition model.

This specification records the direction selected by the experiment
roadmap R1–R9 in `research/2026-12-20-belnap-cpu/`. Every normative claim
below is labelled with its evidence: an experiment, a prototype test, or
**unverified**. Claims without evidence do not enter the specification.

## 1. What SUBIT-CPU is in v0.3

SUBIT-CPU is a software **evidence runtime** on binary hardware: a typed
state of FOUR (Belnap) values, monotone accumulation of evidence reports,
adaptive choice among execution backends, and a decision layer that routes
conflicting evidence (B) and absent evidence (N) differently instead of
collapsing both into a single number or a single "unknown".

FOUR is the external contract. A weighted sidecar (per-polarity evidence
counters) is optional internal precision. Neither replaces provenance,
source reputation, or retraction, which are separate subsystems
(**unverified**, not yet designed).

## 2. What v0.3 explicitly is not

The following branches are closed by evidence and MUST NOT be revived
without new evidence that overturns the cited result:

- **Native FOUR processor / CPU replacement.** A FOUR value is a pair of
  independent bit channels; each operator costs exactly 2 gates per value,
  SJOIN/SMEET are bitwise OR/AND of the codes, and width/area-normalised
  throughput equals a competent binary implementation. There is no gate,
  memory, or complexity advantage to synthesise. (Round 1 report, R8.)
- **Pure FOUR as the decision layer.** Weighted evidence dominates when
  source reliability is known or heterogeneous; pure FOUR wins mainly
  under high source correlation. Both regimes stay in the planner. (E4, R5.)
- **Planar bit-plane as the universal backend.** On high-diameter grids a
  scalar worklist is 1.3–9.2× faster; incremental gain depends on the
  affected set, not the batch size. (R2.)
- **Four-level signalling (MVL/PAM4) as part of this project.** Belnap
  semantics, two-bit encoding, and four-level signalling are three
  different "fours"; their advantages do not transfer. (Round 1 report.)
- **Functional completeness claims for FOUR primitives.**
  {NOT, AND, OR, SJOIN, SMEET} with constants is knowledge-monotone and
  cannot express is-N, exactly-T, XOR, or an adder sum bit. (Exhaustive
  check, `verify_four.py`.)

## 3. State and semantics

- A value is the pair `(t, f)`: N=(0,0), F=(0,1), T=(1,0), B=(1,1);
  code `(t<<1)|f`. Truth order and knowledge order are distinct and MUST
  NOT be conflated. (`docs/four-domain.md`, unchanged from v0.2.)
- Reports accumulate monotonically: `state[i] = SJOIN(state[i], report)`.
  SJOIN is commutative, associative, and idempotent; replicas that receive
  the same update set in any order, with any pairwise merge order,
  converge to the same state without coordination. Delivery is not
  guaranteed by monotonicity: every update must reach at least one
  replica. (R6 property test.)
- Provenance, confidence, source identity, and time are NOT encoded in
  `(t, f)`. B already has nine distinct histories for a single SJOIN of
  two values. Any component needing origin MUST use the sidecar or a
  provenance subsystem, never infer it from the FOUR value.

## 4. Backends and planner

Three backends implement the same contract; the planner chooses by
measured regime, not by doctrine:

| Backend | Regime | Evidence |
|---|---|---|
| Planar bit-plane | Dense state, batched expressions, streaming merge | 46–50 Gvalues/s single core, memory-bound (E1); batched rule engine ~107× best scalar (E2) |
| Sparse batch | Small update batches, low non-N density | Crossover vs planar at ~0.5% density (E6); sparse wins while K < n/256 (R3) |
| Scalar worklist | Graph/grid propagation, large diameter, small affected set | 1.3–9.2× over planar on grids (R2) |

- Planner regret against an oracle choice was ≤1.9% across
  K=100…1.6M at n=4M in the prototype environment. The threshold was
  fitted on that environment and MUST be re-measured before being treated
  as a constant. (R3; out-of-sample behaviour **unverified**.)
- Runtime overhead against a raw bitset loop was ≈0% under fair
  same-buffer interleaved measurement. The API therefore carries a
  no-alias (`restrict`) contract for streaming kernels. (R3.)
- Parallel streaming merge is memory-bandwidth-bound (2.28× on 4 threads
  in a virtualised environment, noisy). No parallel speedup beyond the
  underlying bitset loop is claimed. (R6.)

## 5. Decision layer

For each value the runtime routes one of:

- **ACT_T / ACT_F** — evidence is one-sided, or the sidecar margin
  `|tcnt − fcnt|` reaches the configured threshold.
- **ESCALATE** — B: conflicting evidence needs a resolver.
- **ASK_MORE** — N: no evidence yet, request more.

Evidence: FOUR and Kleene act on identical cases under a one-cost
deferral model; the B/N distinction pays exactly when escalation and
ask-more costs differ and N is frequent. The sidecar hybrid cut decision
cost by 38–42% versus pure FOUR in sparse/heterogeneous regimes; pure
FOUR was better under high source correlation (rho=0.9). The decision
regime is therefore a planner input, not a fixed policy. (E4, R5;
real decision corpus **unverified** — all results are simulation.)

The sidecar costs +16–39% on sparse batches and MUST be enabled only
when the decision layer uses the counters. (R3.)

## 6. Full-cost accounting

Comparisons MUST include load, conversion, planning, execution,
synchronisation, and validation, against competent baselines (the v0.2
benchmark protocol is unchanged). Reference points from R4: full-cost
13–96× versus SQLite with trigger-maintained counters on a
1M-proposition evidence stream — a representation win, honestly
attributed, not a FOUR-semantics win. The differentiator against a raw
bitset is not kernel speed (parity) but typed semantics, planner,
incremental discipline, and decision routing in one runtime.

Energy has not been measured (no RAPL in the test environment) and no
energy claim is made.

## 7. Reference implementation

`runtime/` contains the v0.3 prototype library (`subit_four.h/.c`) and
first consumers (`consumers.c`), each checked against an independent
scalar reference:

- maze two-sided reachability (B = meeting zone, N = unreachable pocket);
- Conway Life on bit-planes, verified against scalar, ~3.4 Gcell/s at
  1024×1024;
- CSR graph reachability with conflict (B = contested nodes), worklist
  backend.

Status labels per component: **prototyped** and **tested** for the
library and consumers above; **benchmarked** only for the named regimes
in §4–§6; nothing in v0.3 is **verified** in general.

## 8. Open obligations before v1.0

1. Prove differentiation against assembled alternatives (CRDT, Datalog,
   semiring provenance, weighted-only) on one real end-to-end workload
   where B/N routing matters. This is the main open risk.
2. Provenance / reputation / retraction subsystem design.
3. Planner thresholds re-measured out of sample (other state sizes,
   topologies, hardware).
4. Decision layer validated on a real corpus, not only simulation.
5. Structured results, invariant validation, and atomic publication from
   the v0.2 runtime contract, not yet implemented in the prototype.
