# State Transition Systems (STS)

## Formal object
An STS is represented as STS = (S, F, C, I, T, O):
- S — state domain and current state.
- F — transition function or relation.
- C — explicit context and immutable run parameters.
- I — invariants and pre/postconditions.
- T — termination and resource policy.
- O — declared observables used to define result equivalence.

For deterministic execution: S(t+1) = F(S(t), C). Nondeterministic systems may produce a set or distribution of successors; the initial runtime should support deterministic transitions first.

## Transition contract
A contract MUST specify identity/version, input/output types, read/write effects, update semantics, determinism and purity claims, preconditions, invariants, error behavior, partial-result behavior, and termination policy.

Illustrative contract:

    id: maze.wavefront.step
    version: 0.1.0
    inputState: MazeState
    outputState: MazeState
    readPolicy: SNAPSHOT
    writePolicy: NEXT_STATE
    deterministic: true
    invariants:
      - WALLS_REMAIN_WALLS
      - DISTANCE_ENCODING_IS_VALID
      - POINTERS_REFERENCE_VALID_NEIGHBORS

This is a conceptual schema, not a claim that a parser currently accepts it.

## State lifecycle
A synchronous iteration follows Read → Evaluate → Validate → Commit → Observe. Reads use a stable snapshot of S(t); writes produce a candidate S(t+1). Validation precedes publication. If validation fails, the candidate is rejected and the last committed state remains visible.

## Program and state
The program defines transition rules and execution policy. State contains current domain data. A program can run on many states; a state can be processed by different valid programs. Caching requires all relevant context and version data in its key.

## Invariants
The contract states whether invariants are checked before every transition, after every transition, at checkpoints, statically, or by proof. An invariant not checked at runtime must not be described as runtime-enforced.

## Determinism
A deterministic transition produces the same successor for the same complete state, context, and program version. Hidden environmental inputs, unstable traversal order, clocks, random seeds, and concurrent writes must be prohibited or made explicit.

## Partial results and failures
Distinguish Completed, FixedPoint, TargetReached, CycleDetected, IterationLimit, TimeLimit, ResourceLimit, InvariantViolation, TransitionError, and Cancelled. A partial result identifies the last committed state and stop reason. An uncommitted candidate is never presented as a completed result.

