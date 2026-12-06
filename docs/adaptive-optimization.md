# Adaptive Optimization and Backend Planning

## Two-stage decision
Backend selection MUST follow this order:
1. **Semantic eligibility:** determine which implementations satisfy the program contract.
2. **Cost optimization:** compare only eligible implementations.

No performance score can make an ineligible backend acceptable.

## Candidate backends
Reference interpreter, native sequential kernel, vectorized kernel, batched execution, parallel execution, graph-specific execution, and experimental weight-space execution. A backend is not available merely because it is listed; it must be implemented, tested, and registered with declared capabilities.

## Cost accounting
Consider compilation/specialization, planning/profiling, kernel execution, allocations and peak memory, data movement/conversion, synchronization/scheduling, validation, cache and warm-up effects.

For repeated execution, specialization is beneficial only if C + R × Ts < R × Tb, where C is compile cost, Ts is specialized time per run, Tb is baseline time, and R is the number of runs, assuming Tb > Ts.

## Evidence classes
Reports distinguish measured, estimated, and unknown values. Estimates state source and confidence. Estimated speedup is never presented as observed speedup.

## Objectives
Latency, throughput, memory, energy, determinism, and tail latency are distinct objectives. Callers may supply weights or hard constraints. Multi-objective planning may return a Pareto set.

## Adaptation
Change strategy only within the declared semantic equivalence class. If runtime observations invalidate assumptions, stop, re-plan at a safe boundary, or fall back.

## Decision report
Include eligible candidates and rejection reasons, selected backend/version, objective and cost model, measured/estimated/unknown labels, predicted and observed cost, validation result, fallback, and provenance.

