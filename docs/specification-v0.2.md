# SUBIT-CPU Specification v0.2

**Document status:** Architectural specification  
**Implementation status:** Not implied by this document  
**Normative language:** MUST, MUST NOT, SHOULD, SHOULD NOT, and MAY are used as requirements keywords.

## 1. Mission

SUBIT-CPU is a reusable computational core for executing and optimizing algorithms across computational domains. It combines typed state, a backend-independent intermediate representation, explicit transition semantics, validation, provenance, and cost-aware backend selection.

It is not merely a FOUR virtual processor. FOUR is a domain logic supported by the broader runtime.

## 2. Scope

The architecture covers:
- Typed values and state.
- Computational graphs and iterative state transitions.
- Numeric, logical, matrix, vector, graph, and structural domains.
- Sequential execution first; vector, batch, parallel, and adaptive modes as later capabilities.
- Fixed-point, convergence, cycle, target, and resource termination.
- Representation and algorithmic state compression.
- Validation and provenance.
- Optional experimental weight-space backend.

The specification does not claim that all components are implemented.

## 3. Fundamental model

STS = (S, F, C, I, T, O)

S is state, F is transition, C is context, I is invariants, T is termination/resource policy, and O is the set of declared observables.

For deterministic transitions:

S(t+1) = F(S(t), C)

The complete execution identity includes program version, initial state, context, execution policy, and runtime version.

## 4. Semantic separation

Implementations MUST preserve distinct representations for:
- Domain value.
- Current state.
- Context and assumptions.
- Program and transition rule.
- Execution policy.
- Provenance.
- Invariants and validation evidence.
- Meta-policy used by the optimizer.

A runtime MAY provide linked metadata or efficient packed representations, but it MUST NOT conflate these concepts in a way that changes domain semantics.

## 5. State and transition contract

A transition MUST declare:
- Stable ID and version.
- Input/output state types.
- Read/write effects.
- Snapshot or in-place semantics.
- Determinism and purity.
- Preconditions and invariants.
- Error behavior.
- Partial-result policy.
- Termination policy or caller-supplied policy.

The default iterative policy SHOULD be synchronous snapshot execution.

## 6. Iteration protocol

For synchronous execution:
1. Read committed state S(t).
2. Evaluate transition against that snapshot.
3. Construct candidate S(t+1).
4. Validate candidate and declared invariants.
5. Publish candidate atomically.
6. Evaluate termination and record an event.

On validation or transition failure, the candidate MUST NOT be published. The last committed state remains the result state.

## 7. Termination semantics

The runtime MUST distinguish:
- COMPLETED — program-defined completion.
- FIXED_POINT — exact state equality after transition.
- TARGET_REACHED — declared predicate true.
- CONVERGED — declared metric meets threshold.
- CYCLE_DETECTED — prior state/signature recurs.
- ITERATION_LIMIT.
- TIME_LIMIT.
- RESOURCE_LIMIT.
- CANCELLED.
- INVARIANT_VIOLATION.
- TRANSITION_ERROR.

A cycle is not a fixed point. A convergence test is not automatically proof of correctness. Hash matches MUST be confirmed by equality before asserting exact recurrence.

## 8. Partial results

An ExecutionResult SHOULD contain:
- Program/runtime/backend identity.
- Last committed state or stable state handle.
- Iterations and work units completed.
- Termination reason.
- Validation outcome.
- Resource metrics.
- Provenance/event reference.
- Error details, if any.

The candidate state from a failed iteration MUST NOT be represented as committed output.

## 9. Intermediate representation

SUBIT-IR MUST support typed dataflow, control flow, loops, state snapshots, state writes, commit boundaries, neighborhood access, reductions, validation, and explicit termination checks.

Every operation MUST declare signature and relevant effects. Unknown mandatory operations MUST fail compatibility validation.

## 10. Execution backends

The architecture MAY support:
- Reference interpreter.
- Native sequential backend.
- Vectorized backend.
- Batched backend.
- Parallel backend.
- Graph-specific backend.
- Weight-space backend.

A backend is eligible only if it satisfies all semantic obligations for the program. Backend availability must be represented as a registered capability, not inferred from this list.

## 11. Optimizer

Optimization MUST use two phases:
1. Semantic eligibility.
2. Cost comparison among eligible candidates.

The cost model SHOULD include compile, plan, execution, memory, data movement, synchronization, validation, conversion, and warm-up costs. The planner MUST distinguish measured, estimated, and unknown values.

The optimizer MUST be allowed to choose the reference implementation or decline optimization.

## 12. Compression

A compression transformation MUST declare whether it preserves:
- Exact state (round-trip equality).
- Transition behavior (commuting transition).
- Declared observables only.
- Approximate behavior under a metric and error bound.

Compression MUST be independently validated. A smaller encoding is not sufficient evidence of a useful optimization.

## 13. Context and provenance

Context contains parameters and assumptions that affect computation. Provenance records where data and programs came from and which transformations, backends, and validations were applied.

The runtime SHOULD provide stable event records for:
- Program load/verification.
- Backend selection.
- Iteration start/commit.
- Validation.
- Termination.
- Fallback and failure.

## 14. FOUR domain

FOUR is a four-valued logic domain with values N, F, T, B and separately defined truth and knowledge orders. It is not SUBIT-64. Its operation semantics are specified in four-domain.md.

## 15. SUBIT-64 relationship

SUBIT-64 is the 64-state contextual product WHO × WHERE × WHEN. It may be used as a context/state domain or domain library. It is not the runtime ISA and must not be equated with FOUR.

## 16. Security and resource boundaries

Implementations SHOULD define limits for memory, iterations, wall-clock time, recursion/depth, and external effects. Untrusted IR must be verified before execution. External side effects require explicit capability and effect declarations.

## 17. Conformance

A conforming implementation of the v0.2 architecture must document which requirements are implemented, tested, or unsupported. It must pass the applicable transition, termination, invariant, and differential tests before claiming conformance for a feature.

## 18. Non-goals

- Universal speedup guarantees.
- Replacement of general-purpose processors or compilers.
- Mandatory neural/weight-space execution.
- Silent changes in update semantics.
- Treating SUBIT-64 and FOUR as equivalent.
- Calling a component formally verified without a proof of a stated property.

