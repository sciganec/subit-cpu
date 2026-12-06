# State Compression Engine (SCE)

## Purpose
SCE seeks smaller or cheaper state representations while preserving declared computational behavior. Compression is accepted only against an explicit equivalence contract.

## Classes
1. **Representation compression:** bit packing, packed arrays, bit planes, safe narrower integer types, sparse encodings.
2. **Domain-specific compression:** finite-state codes, relative coordinates, local neighborhood encodings, modular representations, graph-specific layouts.
3. **Algorithmic state reduction:** remove history or fields unnecessary for future transitions or declared observables, such as retaining a frontier instead of rescanning all nodes.

Algorithmic reduction has the strongest proof obligation: omitted information must be unnecessary for the declared task.

## Correctness contracts
Let E encode an original state and D decode it. Exact round-trip requires D(E(S)) = S.

For exact transition preservation, a compressed transition F' should satisfy E(F(S)) = F'(E(S)). This is a strong criterion. Some applications require only observational equivalence on declared outputs/properties. Approximate compression requires an explicit metric and error bound and must never be called exact.

## Modular encodings
A distance modulo 3 code is not a valid global distance representation by itself. It may be useful in a local algorithm only if the encoding also distinguishes unvisited cells, propagation phases, stale values, and termination. Correctness depends on algorithm and graph assumptions.

## Acceptance report
Record original/compressed state, encode/decode functions, equivalence class, preconditions and input bounds, invariants and evidence, information discarded, encode/decode cost, memory, runtime savings, and worst-case behavior.

A smaller state is not necessarily faster; conversion overhead and locality can outweigh storage savings.

## Safe fallback
If validation fails, reject the compressed result or fall back to the reference representation. Never silently continue with a potentially corrupted state.

