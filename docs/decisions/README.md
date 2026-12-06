# Architecture Decision Records

Decisions constrain implementation. Each record states context, decision, and consequences.

## ADR-0001 — State transitions are first-class
**Status:** Accepted as architectural direction.

**Context:** A reusable runtime must represent both one-shot dataflow and iterative state evolution.

**Decision:** Adopt State Transition Systems (STS) alongside computational graphs.

**Consequences:** IR must represent loops, snapshots, commit boundaries, termination, and invariants. A DAG-only model is insufficient.

## ADR-0002 — Semantic eligibility precedes cost
**Status:** Accepted as architectural direction.

**Context:** Backends may differ in update order, numeric behavior, or state representation.

**Decision:** Backend planning first checks semantic eligibility, then compares costs.

**Consequences:** Keep rejection reasons; correctness cannot be traded for speed.

## ADR-0003 — Weight-space is experimental
**Status:** Accepted as architectural direction.

**Context:** Looped WSP motivates repeated compact transition blocks, but claims are workload-specific and require independent reproduction.

**Decision:** Treat weight-space as optional backend behind the same STS/IR contract.

**Consequences:** Core milestones do not depend on it. Graduation requires independent reference comparisons and whole-cost benchmarks.

## ADR-0004 — Context and provenance are separate from domain values
**Status:** Accepted as architectural direction.

**Context:** SUBIT requires distinctions between value, context, provenance, dynamics, rules, and meta-rules.

**Decision:** Model these as separate concerns with explicit links.

**Consequences:** Implementations must not silently encode context/provenance into values in ways that alter their semantics.

