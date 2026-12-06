# Execution Semantics

## Modes

### Synchronous snapshot
All reads in iteration t observe the same committed state S(t). Writes target a separate candidate S(t+1), which is validated and published at the iteration boundary. This is the default for the initial iterative runtime.

### Asynchronous in-place
Updates may become visible to later operations in the same iteration. Results can depend on traversal order. The contract specifies ordering, conflicts, and whether schedule-dependent results are allowed. It is not interchangeable with synchronous execution without an equivalence argument.

### Batched
Independent states or work items are processed together. Batch membership and ordering must not change each item's semantics unless explicitly declared.

### Adaptive
The runtime may select among strategies already proven eligible for the same contract. Changing from synchronous to asynchronous semantics is not a mere optimization.

## Determinism
Determinism is relative to the complete program, state, context, runtime version, and execution policy. Floating-point parallel reductions may change rounding because finite-precision addition is not associative. A deterministic numerical contract defines reduction order or an accepted error bound.

## Commit and failure
Only validated states are published. A failed iteration leaves the last committed state intact. State snapshotting cannot roll back external side effects such as file writes or network requests; these need an explicit effect/transaction policy.

## Parallel execution
Requires read/write dependency analysis, conflict rules, barriers at publication boundaries, stable reductions when promised, and safe memory ownership. Scheduling and synchronization costs must be measured.

## Cancellation and resource limits
Cancellation occurs at defined safe points. Limits may include iterations, wall-clock time, memory, or operation budget. The report records the limit and last committed state.

## Transactions
Transactions apply at meaningful publication boundaries or externally visible effects, not around every arithmetic primitive. Iteration protocol: Prepare candidate → Execute → Validate → Publish or Abort. This is not a claim of database-grade durability.

