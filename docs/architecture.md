# SUBIT-CPU Architecture

## Purpose
SUBIT-CPU is a reusable computational runtime for representing and executing algorithms across numeric, logical, matrix, vector, graph, structural, and iterative domains. Its defining capability is the combination of explicit state, transition semantics, intermediate representation, validation, and backend selection—not a novel instruction set alone.

## Conceptual separation
- **Value:** typed datum.
- **State:** domain data at a point in execution.
- **Context:** explicit parameters, assumptions, and relevant environment.
- **Program:** operations, transition rules, dependencies, and control flow.
- **Execution policy:** ordering, synchronization, determinism, resource limits, and termination.
- **Provenance:** origin and transformation history of inputs, programs, plans, and outputs.
- **Invariant:** property required at a declared boundary.
- **Meta-policy:** rules governing strategy selection and adaptation.

These entities are not interchangeable. Context must not silently alter a value; provenance is not part of a domain value unless the domain explicitly defines it.

## Layers
1. **Core:** runtime lifecycle, typed values, errors, resource accounting, stable APIs.
2. **Domain libraries:** numeric, Boolean, FOUR-valued logic, matrix, vector, graph, and structural operations.
3. **SUBIT-IR:** backend-independent dataflow, control flow, loops, snapshots, neighborhood access, reductions, and validation points.
4. **Execution engine:** interprets or compiles IR under a declared policy.
5. **Iterative engine:** transition execution, fixed-point and convergence checks, cycle detection, limits, and termination reports.
6. **Optimizer/planner:** semantics-preserving transformations, eligibility, cost estimates, and backend selection.
7. **Compression engine:** state representation changes and algorithmic state reduction with equivalence obligations.
8. **Context/provenance:** assumptions, input origins, versions, decisions, and validation evidence.
9. **Validation:** reference execution, differential tests, invariants, properties, adversarial tests, and formal proofs where available.

## Backend model
Possible backends include a reference interpreter, optimized native sequential code, vectorized and batched execution, parallel execution, graph-specific execution, and experimental weight-space execution. A backend is an implementation of a program contract, not a new definition of the algorithm.

## Planning pipeline
1. Parse and validate the program.
2. Resolve types, effects, dependencies, and invariants.
3. Establish semantics and observables.
4. Generate candidate implementations.
5. Reject semantically ineligible candidates.
6. Estimate total cost for remaining candidates.
7. Select only when evidence supports the choice.
8. Execute with monitoring and validation.
9. Record plan, measurements, and outcome.

The reference implementation remains a valid choice when alternatives are unsafe, unsupported, or more expensive.

## Cost model
TOTAL = COMPILE + PLAN + EXECUTE + DATA_MOVEMENT + SYNC + VALIDATE + CONVERT.

Latency, throughput, memory, energy, and tail latency may be separate objectives. Do not collapse them into one score without an explicit weighting policy.

## Initial boundary
Start with a small sequential runtime. Do not attempt a universal compiler, neural backend, distributed scheduler, and optimizer simultaneously.

## Relationship to SUBIT
SUBIT-64 is a contextual state space defined by WHO × WHERE × WHEN. FOUR is a four-valued evidence logic. Neither is identical to the runtime architecture. SUBIT-CPU may host operations using these systems while preserving their distinct semantics.

**DO NOT COLLAPSE — CONTEXTUALIZE.**

