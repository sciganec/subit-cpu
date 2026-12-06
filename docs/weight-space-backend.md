# Experimental Weight-Space Backend

## Motivation
Looped Weight-Space Programming (WSP) motivates a question: can a compact parameterized transition block be reused over many iterations while an encoded state evolves? SUBIT-CPU treats this as one candidate backend, not the runtime definition, and assumes no superiority over native code.

## Model
X(t+1) = Gθ(X(t), C), where X(t) is encoded state, Gθ is a fixed parameterized transition block, and C is task context. The same block is reused across iterations.

## Initial scope
Prefer narrow deterministic workloads: finite-state systems, local neighborhood updates, small Boolean/bitwise algorithms, and bounded propagation. Maze wavefront is a candidate only after state encoding, boundaries, distance representation, pointer updates, and tie-breaking are fully specified.

## Pipeline
1. Analyze algorithm and contract.
2. Define encoded state and observable outputs.
3. Generate candidate architecture/parameters.
4. Freeze the generated artifact.
5. Execute under declared loop policy.
6. Compare with an independent reference.
7. Record failures, resource use, and reproducibility.

A language model may assist with analysis and candidate generation. It is not an independent correctness oracle for its own output.

## Evidence
Record architecture/parameter count, state width/encoding, iteration count/stopping rule, generation/compile time, execution time/memory, input bounds/distributions, exact comparison or tolerance, independent reference, seeds/artifacts, reproduction steps, and failures.

Externally reported results remain source-reported until independently reproduced. Parameter count or one successful demonstration does not establish general algorithmic superiority.

## Core integration
The backend must implement the same IR/STS contract as other candidates. Lost information required by future transitions makes it ineligible. Restricted input domains must be visible to the planner.

## Graduation
Require reproducible compiler/artifacts, independent differential tests over a declared domain, documented semantics and limits, whole-cost comparison with competent native baselines, and defined failure/fallback behavior. Until then, optional and experimental.

