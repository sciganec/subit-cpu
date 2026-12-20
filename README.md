# SUBIT-CPU

**Universal Adaptive Computational Engine**

SUBIT-CPU is a reusable computational core for representing algorithms as explicit state transformations, executing them under defined semantics, validating invariants, and selecting among semantically eligible execution backends.

It is not limited to a FOUR-valued virtual processor. FOUR is one logic domain hosted by the broader runtime. Intended domains include numeric, logical, matrix, vector, graph, structural, and iterative computation.

## Status

v1.0 stable runtime (2026-12-20): SUBIT-CPU is a software **evidence runtime** on binary hardware — FOUR semantics as the external contract, weighted sidecar as optional internal precision, provenance log with tombstone retraction and source reputation, planar/sparse/scalar-worklist backends chosen by a planner, and a decision layer that routes conflicting evidence (B) and absent evidence (N) differently. See [specification v1.0](docs/specification-v1.0.md) and [release notes](docs/release-v1.0.md).

The repository contains the v0.2 architectural baseline, the [v1.0 specification](docs/specification-v1.0.md) (superseding v0.3), the runtime library with provenance subsystem, reference interpreter, tests and consumers in [runtime/](runtime/), and the gated experiment record R1–R9 plus roadmap stages v0.4–v0.8 with results in [research/2026-12-20-belnap-cpu/](research/2026-12-20-belnap-cpu/). A native FOUR processor as a classical-CPU replacement was investigated and closed negatively on evidence (same gates, same bytes, no functional completeness); see the v1.0 specification §2 for closed branches. The optimizer, compression engine, parallel backend, SUBIT-IR, and weight-space backend remain unimplemented and unclaimed.

## Core model

STS = (S, F, C, I, T, O)

For deterministic transitions: S(t+1) = F(S(t), C).

- S: state space and current state.
- F: transition function.
- C: explicit context and parameters.
- I: invariants.
- T: termination and resource policy.
- O: declared observables.

The program (transition rule and execution policy) is separate from state (domain data, context, and provenance).

## Architecture

1. Core and typed values.
2. SUBIT-IR for dataflow, control flow, state transitions, and loops.
3. Execution backends: reference, sequential, vectorized, batched, parallel, and experimental alternatives.
4. Iterative engine: fixed-point, convergence, cycle, target, and resource termination.
5. State compression with explicit equivalence obligations.
6. Optimizer: semantic eligibility before cost comparison.
7. Context and provenance.
8. Validation and benchmark infrastructure.

## Documentation

### Normative and architectural
- [SUBIT-CPU v1.0 Specification — Evidence Runtime](docs/specification-v1.0.md)
- [SUBIT-CPU v1.0 Release Notes](docs/release-v1.0.md)
- [SUBIT-CPU v0.3 Specification](docs/specification-v0.3.md) (superseded by v1.0)
- [SUBIT-CPU v0.2 Specification](docs/specification-v0.2.md) (architectural baseline)
- [Architecture](docs/architecture.md)
- [State Transition Systems](docs/state-transition-systems.md)
- [SUBIT-IR](docs/subit-ir.md)
- [Execution Semantics](docs/execution-semantics.md)

### Engines and domains
- [Iterative Computation / SLE and FCE](docs/iterative-computation.md)
- [State Compression Engine](docs/state-compression.md)
- [FOUR Domain Semantics](docs/four-domain.md)
- [Adaptive Optimization](docs/adaptive-optimization.md)
- [Experimental Weight-Space Backend](docs/weight-space-backend.md)

### Engineering and governance
- [Implementation Blueprint](docs/implementation-blueprint.md)
- [Validation and Correctness](docs/validation.md)
- [Benchmark Protocol](docs/benchmarks.md)
- [Roadmap](ROADMAP.md)
- [Glossary](GLOSSARY.md)
- [Architecture Decision Records](docs/decisions/README.md)
- [Contributing](CONTRIBUTING.md)

## Design principles

- **DO NOT COLLAPSE — CONTEXTUALIZE.** Keep value, context, provenance, dynamics, rule, and meta-rule distinguishable.
- **Correctness before speed.** An optimization is eligible only when semantic obligations are met.
- **Measure the whole path.** Include compilation, planning, data movement, synchronization, validation, conversion, and execution.
- **No assumed speedup.** Performance claims require reproducible comparisons against competent baselines.
- **Explicit semantics.** Synchronous/asynchronous updates, determinism, termination, and partial results must be declared.
- **Backends are alternatives, not identities.** They are implementations of a shared contract.

## Implementation status

The v1.0 library (`runtime/subit_four.h/.c`) implements typed FOUR state in bit-plane representation, monotone report accumulation, streaming AND/OR/SJOIN/SMEET/NOT, T/F/B/N counts, a sparse/planar planner with measured threshold, ACT/ESCALATE/ASK_MORE decision routing with an optional weighted sidecar, structured results, invariant validation, atomic publication, and exact fixed-point detection. The provenance subsystem (`runtime/subit_prov.h/.c`) adds immutable report records, tombstone retraction, coordination-free merge, and source reputation; the scalar reference interpreter (`runtime/subit_ref.h/.c`) is the independent semantic reference for differential tests (`runtime/tests.c`). Consumers in `runtime/consumers.c` — maze two-sided reachability, Conway Life on bit-planes, and CSR graph reachability with conflict — are checked against independent scalar references. See the v1.0 specification §8 for open obligations.

## Non-goals

- Replacing general-purpose CPUs, compilers, or programming languages. A native FOUR processor was investigated and closed negatively; SUBIT-CPU runs on binary hardware.
- Claiming universal speed advantage.
- Treating weight-space execution as inherently superior to native code.
- Treating SUBIT-64 and FOUR as interchangeable.
- Accepting compressed state solely because it uses fewer bits.

## Status vocabulary

- **Specified:** a documented contract exists.
- **Prototyped:** an experimental implementation exists.
- **Tested:** tests have been run and results recorded.
- **Verified:** a defined property has been established under stated assumptions.
- **Benchmarked:** measured against named baselines with reproducible conditions.

A status label applies only to the named component and version.


## Interactive FOUR Logic Workbench

The repository includes a browser-based circuit construction laboratory. It is the practical entry point for building SUBIT-CPU from FOUR-valued logic gates upward.

- **Source:** [lab/](lab/)
- **Live application:** [SUBIT-CPU LAB on GitHub Pages](https://sciganec.github.io/subit-cpu/)
- **Deployment:** GitHub Actions workflow at `.github/workflows/deploy-lab.yml`

The lab currently supports FOUR inputs and outputs, NOT, AND, OR, SJOIN and SMEET gates, interactive wiring, circuit evaluation, inspection, a first guided lesson, and JSON export/import. The current execution model is combinational; sequential memory and clocked components are planned next.

To publish, configure the repository's Pages source as **GitHub Actions** in Settings → Pages. Thereafter, pushes that modify `lab/**` deploy the app automatically. See the GitHub Pages publishing guide.
