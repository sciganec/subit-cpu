# Validation and Correctness

## Validation is part of execution
Successful execution and evidence that a result satisfies its contract are distinct. Tests, invariants, differential comparisons, and formal proofs establish different levels of assurance.

## Correctness levels
- **LEVEL 0 — UNVERIFIED:** no relevant evidence recorded.
- **LEVEL 1 — TESTED:** specified examples and unit tests pass.
- **LEVEL 2 — PROPERTY-VERIFIED:** declared properties hold over a tested/generated domain under stated assumptions.
- **LEVEL 3 — FORMALLY VERIFIED:** a formal proof establishes a stated theorem for a defined implementation and assumptions.

Levels apply to a specific component, version, property, and domain. Passing tests is not formal verification.

## Reference implementation
Each optimized backend should be compared with a simple, independently understandable reference. Where practical, do not generate both paths from the same transformation pipeline; shared bugs can make differential tests falsely reassuring.

## Test layers
- Unit tests for operations and type rules.
- Contract tests for preconditions, postconditions, and invariants.
- Property-based tests.
- Differential tests against reference.
- Metamorphic tests for known transformation relations.
- Adversarial tests for boundaries, malformed state, and limits.
- Regression tests for discovered failures.
- Determinism tests across repeated runs/configurations.

## Domain validation
**Maze wavefront:** compare path existence and shortest length against independent BFS; test disconnected mazes, multiple shortest paths, corridors, cycles, and boundaries; verify walls and pointers.

**Cellular automata:** compare every generation with a simple reference; verify synchronous updates; test stable and periodic patterns.

**Graph propagation:** compare reachability/components against independent algorithms; test isolated vertices, self-loops, disconnected graphs, and directed/undirected variants.

**FOUR logic:** exhaustively test truth tables; keep truth and knowledge orders distinct; validate provenance separately from logical value.

## Validation report
Identify program/backend versions, input domain and seed, properties checked, test counts and coverage limitations, reference identity, failures/counterexamples, and claimed correctness level/scope.

## Fail-closed rule
If a required invariant or validation stage fails, the candidate result is not published as valid. Return the last committed state with an explicit failure reason.

