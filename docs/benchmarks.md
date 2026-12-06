# Benchmark Protocol

## Purpose
Evaluate correctness, usefulness, and competitiveness for a defined workload. No universal speedup is assumed.

## Comparisons
As applicable, compare: clear reference; best reasonable baseline; SUBIT reference interpreter; optimized sequential backend; vectorized/parallel backend; experimental weight-space backend. Do not compare only against an intentionally weak baseline.

## Workloads
Initial candidates: maze wavefront/shortest path, cellular automata including Conway's Life, graph reachability/components, FOUR-valued evidence propagation, and later numeric/matrix kernels.

Hanoi is useful for studying compact iterative state, but specify whether the task is generating the next move, producing the full move sequence, or solving an instance. These are different workloads.

## Metrics
Record input dimensions/distribution, output correctness, compilation/planning, warm-up, wall-clock time, per-iteration time, iteration/work counts, peak memory/allocations, data movement/conversion, synchronization/scheduling, validation time, parameter count/generation cost for neural backends, hardware/software/compiler/runtime, and configuration.

## Method
Use identical inputs. Separate cold-start and steady-state. Run multiple repetitions and report median and spread (e.g. interquartile range). Include compilation consistently. Record seeds and generator versions. Verify outputs before accepting timing samples. Report failures and timeouts.

## End-to-end cost
TOTAL_COST = COMPILE + PLAN + EXECUTE + CONVERT + SYNC + VALIDATE.

Report components and total. For amortized workloads, state the number of repeated runs.

## Claims
Specify workload/input range, baseline and implementation versions, hardware/software environment, procedure, correctness evidence, and whether values are measured or estimated.

SPEEDUP = BASELINE_TIME / SUBIT_CPU_TIME.

A ratio above 1 is meaningful only when equivalent correct work and comparable measurement boundaries are used.

