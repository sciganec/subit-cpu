# SUBIT-CPU Roadmap

This roadmap is an evidence-gated sequence, not a promise that every proposed backend will ship.

## v0.2 — Architectural baseline
**Status: specified.** Define architecture, state-transition semantics, IR direction, iterative execution, compression obligations, validation levels, and benchmark protocol.

## v0.3 — Minimal sequential runtime
MUST support typed state, deterministic snapshot transitions, invariant validation, atomic publication, exact fixed-point detection, iteration/time limits, and structured execution reports. SHOULD include bounded cycle detection and an independent reference interpreter.

Exit: unit, property, and differential tests pass for maze wavefront, cellular automaton, and graph reachability examples.

## v0.4 — SUBIT-IR and execution policies
Define typed operations, effects, dependencies, loops, and control-flow regions. Reject invalid programs before execution. Add batch/vector execution only where semantics permit.

## v0.5 — State compression
Implement encode/decode contracts and exact, observational, or approximate equivalence classes. Validate against uncompressed references and include conversion cost.

## v0.6 — Adaptive execution planner
Filter by semantic eligibility before cost comparison. Distinguish measured, estimated, and unknown costs. Record decisions and safe fallback behavior.

## v0.7 — Parallel execution
Add parallelism only with defined dependencies, conflict handling, synchronization, deterministic reductions where promised, and differential validation.

## Experimental track — Weight-space backend
Prototype a narrow deterministic workload independently of the core milestones. Record generated artifacts, parameter count, loop count, generation and runtime cost, memory, input bounds, reference accuracy, and failures. Do not make the core depend on it.

## v1.0 — Stable runtime
Release when the core API, IR compatibility policy, execution semantics, validation suite, and benchmark protocol are stable. Experimental backends need not graduate for v1.0.

