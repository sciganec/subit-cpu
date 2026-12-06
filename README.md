# SUBIT-CPU

**Universal Adaptive Computational Engine**

SUBIT-CPU is a research and engineering project for a reusable computational core that represents algorithms as explicit state transformations, executes them under well-defined semantics, validates their invariants, and selects among semantically eligible execution backends.

The project is not limited to a FOUR-valued virtual processor. FOUR is one logic domain that may be hosted by the broader runtime. SUBIT-CPU is intended to support numeric, logical, matrix, vector, graph, structural, and iterative workloads.

## Status

The repository is being initialized with the v0.2 architectural documentation. This documentation defines a proposed architecture and implementation contract; it does not claim that the runtime, optimizer, compression engine, parallel executor, or weight-space backend have already been implemented or benchmarked.

## Core model

An algorithm can be expressed as a state transition system:

```text
STS = (S, F, C, I, T)
S(t+1) = F(S(t), C)
```

- `S`: state space and current state.
- `F`: transition function.
- `C`: explicit context and parameters.
- `I`: invariants that must remain true.
- `T`: termination policy.

The runtime separates the program (transition rule and execution policy) from the state (data, context, and provenance). It supports both one-shot computational graphs and iterative programs with explicit loop semantics.

## Architectural layers

1. **Core and types** — typed values, memory ownership, errors, and runtime configuration.
2. **SUBIT-IR** — an explicit intermediate representation for dataflow, control flow, state transitions, loops, and domain operations.
3. **Execution** — sequential, vectorized, batched, parallel, and adaptive execution policies.
4. **Iterative engine** — state transition execution, fixed-point detection, convergence checks, and cycle detection.
5. **Compression** — representation and algorithmic state reduction with equivalence requirements.
6. **Optimization** — semantic eligibility followed by measured cost-based backend selection.
7. **Context and provenance** — records of assumptions, source, execution choices, and transformations.
8. **Validation** — reference implementations, differential tests, properties, invariants, and optional formal proofs.

## Documentation

- [Architecture](docs/architecture.md)
- [State Transition Systems](docs/state-transition-systems.md)
- [SUBIT-IR](docs/subit-ir.md)
- [Execution Semantics](docs/execution-semantics.md)
- [Iterative Computation](docs/iterative-computation.md)
- [State Compression](docs/state-compression.md)
- [Adaptive Optimization](docs/adaptive-optimization.md)
- [Validation and Correctness](docs/validation.md)
- [Benchmarks](docs/benchmarks.md)
- [Experimental Weight-Space Backend](docs/weight-space-backend.md)
- [Roadmap](ROADMAP.md)
- [Glossary](GLOSSARY.md)
- [Decision Records](docs/decisions/README.md)

## Design principles

- **Do not collapse — contextualize.** Keep value, context, provenance, dynamics, rule, and meta-rule distinguishable.
- **Correctness before speed.** An optimization is eligible only when its semantic obligations are met.
- **Measure the whole path.** Include compilation, planning, data movement, synchronization, validation, and execution costs.
- **No assumed speedup.** Performance claims require reproducible comparisons against appropriate baselines.
- **Explicit semantics.** Synchronous and asynchronous updates, determinism, termination, and partial results must be declared.
- **Backends are alternatives, not identities.** Native code, vectorization, parallelism, graph execution, and weight-space programs are possible implementations of a shared contract.

## Initial scope

The first implementation milestone should establish a small, testable sequential runtime for deterministic state transitions, exact fixed-point detection, bounded cycle detection, and reference-based validation. Maze wavefront propagation, cellular automata, and graph reachability are candidate benchmark domains.

## Non-goals for the initial milestone

- Replacing general-purpose CPUs, compilers, or programming languages.
- Claiming a universal speed advantage.
- Treating a neural weight-space representation as inherently superior to native code.
- Treating SUBIT-64 and FOUR as interchangeable systems.
- Accepting compressed state solely because it uses fewer bits.

## Status vocabulary

- **Specified**: documented contract exists.
- **Prototyped**: an experimental implementation exists, but may be incomplete.
- **Tested**: tests have been run and results recorded.
- **Verified**: a defined property has been established under stated assumptions.
- **Benchmarked**: measured against named baselines with reproducible conditions.

A status label applies only to the named component and version.