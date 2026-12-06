# SUBIT-IR

## Purpose
SUBIT-IR is the backend-independent intermediate representation for SUBIT-CPU. It represents ordinary dataflow and iterative stateful computation. A DAG is suitable for many kernels but cannot alone express loop semantics, iteration boundaries, and state publication.

## Required program information
A valid IR program defines identity/version, typed inputs/outputs/intermediates, operation signatures, data and control dependencies, side effects and memory regions, errors/traps, invariants and validation points, execution constraints, and observable outputs.

The verifier rejects malformed control flow, type mismatches, invalid memory access, unresolved symbols, and unsupported effects before execution.

## Operation families
Core dataflow: CONSTANT, COPY, CAST, SELECT, PHI, CALL.

Arithmetic/domain: ADD, SUB, MUL, DIV, COMPARE, BIT_AND, BIT_OR, BIT_XOR, BIT_NOT, MATRIX_MUL, VECTOR_REDUCE, DOMAIN_OP. Exact signatures, overflow, precision, and exceptional behavior must be specified before implementation.

State/memory: STATE_INIT, STATE_READ, STATE_WRITE, STATE_SNAPSHOT, STATE_COMMIT, MEMORY_READ, MEMORY_WRITE.

Control/iteration: REGION_BEGIN, REGION_END, LOOP_BEGIN, LOOP_END, LOOP_BREAK, LOOP_CONTINUE, BRANCH, RETURN.

Transition/neighborhood: TRANSITION_APPLY, TRANSITION_VALIDATE, NEIGHBOR_READ, NEIGHBOR_GATHER, NEIGHBOR_SCATTER, ITERATION_BARRIER, ITERATION_REDUCE.

Termination/observation: FIXED_POINT_CHECK, CONVERGENCE_CHECK, CYCLE_CHECK, TARGET_CHECK, EMIT_EVENT.

Representation: STATE_ENCODE, STATE_DECODE, STATE_COMPRESS, STATE_EXPAND.

These names are a proposed vocabulary, not a frozen binary ISA.

## Effects
Every operation that mutates state, performs I/O, reads nondeterministic data, or can fail declares its effects. Pure operations may be reordered only when dependencies and domain semantics permit.

## Loop regions
A loop identifies entry state, transition body, iteration boundary, publication rule, exit conditions, resource budget, determinism, and partial-result policy. Loop-carried values must be well-typed and all exits must define state.

## Backend lowering
Lowering must preserve arithmetic/logic semantics, memory visibility, update order, errors, termination, and observables. A backend that cannot preserve an obligation is ineligible.

## Versioning
Serialization is deterministic and versioned. Unknown mandatory operations cause compatibility errors; they are never silently ignored. Optional metadata may be skipped only when explicitly non-semantic.

