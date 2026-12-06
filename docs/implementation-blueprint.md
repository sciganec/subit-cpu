# Implementation Blueprint

## 1. Recommended first implementation

Begin with a small sequential runtime and a reference interpreter. Rust is a suitable candidate for the native core because of its type system and memory-safety model; TypeScript/JavaScript can serve as a prototype harness or developer-facing layer. This is a recommendation, not a locked language decision.

Do not begin by implementing a custom 16-bit ISA. Stabilize semantic contracts and IR first.

## 2. Suggested module boundaries

- core: IDs, errors, runtime configuration, resource limits.
- types: scalar, packed, vector, matrix, and domain types.
- state: state handles, snapshots, candidate states, commit.
- ir: program model, verifier, serialization.
- domains/four: FOUR values, operators, order relations, packed operations.
- iterative: transition runner, fixed-point, convergence, cycle detection.
- execution/reference: clear reference interpreter.
- execution/native: optimized sequential kernels.
- compression: codecs and equivalence declarations.
- optimizer: candidate eligibility and cost planner.
- context: run context and immutable parameters.
- provenance: event records and execution metadata.
- validation: assertions, property tests, differential harness.
- benchmarks: workload generators and measurement harness.

## 3. Minimal public API (conceptual)

    compile(program, target) -> CompiledProgram
    verify(program) -> VerificationReport
    run(program, initial_state, context, policy) -> ExecutionResult
    step(program, state, context) -> CandidateState
    compare(reference, candidate, observables) -> ValidationReport

The first release may expose fewer functions. Avoid freezing APIs before one end-to-end workload is implemented.

## 4. Core data contracts

ExecutionPolicy should include update mode, maximum iterations, optional time/memory/work limits, cancellation behavior, validation mode, and determinism requirement.

ExecutionResult should include last committed state, termination reason, iteration/work counts, validation result, resource metrics, and provenance reference.

BackendCapabilities should declare supported operations/types, determinism, update semantics, numeric constraints, and known limitations.

## 5. Implementation order

1. Typed state and deterministic transition trait.
2. Reference sequential loop.
3. Invariant validation and candidate commit.
4. Exact fixed-point detection.
5. Iteration/time limits and structured result.
6. Bounded cycle detection with documented coverage.
7. SUBIT-IR verifier and interpreter.
8. FOUR domain and exhaustive truth/order tests.
9. Maze, cellular automaton, and graph examples.
10. Compression experiment and backend planner.

## 6. First acceptance workloads

### Maze wavefront
Independent BFS oracle; explicit wall, distance, visited, pointer, and tie-breaking semantics. Test unreachable goals and multiple shortest paths.

### Cellular automaton
Synchronous generation semantics; compare each generation with a simple scalar reference; include stable and periodic patterns.

### Graph reachability
Explicit directed/undirected semantics; compare with independent DFS/BFS; include isolated vertices, self-loops, and disconnected graphs.

## 7. Engineering rules
- Keep the reference path simple and auditable.
- No third-party dependency is required by this architectural specification; any dependency added later must be justified and reviewed.
- Benchmark equivalent work and include setup/validation costs.
- Do not claim speedups before reproducible measurements.
- Do not mark formal verification based only on tests.
- Keep experimental backends optional.

