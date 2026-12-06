# Iterative Computation

## SUBIT Loop Engine (SLE)
SLE repeatedly applies a declared transition to a state. Conceptual interface:

    run(initial_state, transition, context, policy) -> ExecutionResult

Each iteration reads the last committed state, evaluates the transition, validates the candidate, commits it, then checks termination.

## Termination
Supported categories:
- Exact fixed point: F(S) = S.
- Target reached: declared predicate becomes true.
- Convergence: declared metric falls below a threshold.
- Cycle detected: prior state or equivalent signature recurs.
- Resource limit: iteration, time, memory, or operation budget exhausted.
- External cancellation.

A fixed point is not a cycle. A → B → A is periodic behavior, not convergence to a fixed point.

## Fixed-point detection
Exact equality is preferred initially when state equality is well-defined. Hashes may accelerate candidate matching, but a hash match must be confirmed by equality before declaring a cycle or fixed point.

Approximate convergence specifies metric/norm, threshold and units, NaN/infinity handling, maximum iterations, and whether convergence implies domain correctness. A small change between successive states does not by itself prove a correct solution.

## Cycle detection
- Full history: simple but memory-intensive.
- Bounded hash window: lower memory, but only detects cycles within the retained horizon.
- Floyd/Brent: lower memory for deterministic transitions, but may require extra transition evaluations and does not retain all intermediate states.

The report states detector and coverage. A bounded detector cannot claim that no cycle exists outside its window.

## Adaptive iteration
Batch size, scheduling, or backend may change only when alternatives preserve transition semantics. Update order cannot silently change when it affects results.

## Result object
Contains last committed state/reference, iterations completed, termination reason, target status, validation status, resource use, detector configuration/coverage, and provenance/runtime identity.

## WSP connection
Looped Weight-Space Programming motivates reusing a compact transition block over an evolving state. SUBIT-CPU asks the broader question: which repeated transition representation and backend best preserve the algorithm contract? Weight-space is one experimental backend, not the definition of SLE.

