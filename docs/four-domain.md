# FOUR Domain Semantics

## 1. Scope and separation

FOUR is a four-valued evidence logic domain that SUBIT-CPU may execute. It is distinct from SUBIT-64, which is a contextual product of WHO × WHERE × WHEN. The two systems must not be collapsed into one encoding or interpretation.

## 2. Values

Represent a FOUR value as a pair (t, f), where t records evidence for truth and f records evidence for falsity:

- N = (0,0): neither true nor false evidence.
- F = (0,1): false evidence only.
- T = (1,0): true evidence only.
- B = (1,1): both true and false evidence.

The pair representation is semantic. A packed implementation may use bits or bit planes but must preserve the mapping.

## 3. Negation

NOT(t,f) = (f,t).

Therefore NOT(N)=N, NOT(F)=T, NOT(T)=F, and NOT(B)=B.

## 4. Conjunction and disjunction

Using the standard Belnap-Dunn truth-functional operations:

AND(a,b) = (ta AND tb, fa OR fb)

OR(a,b) = (ta OR tb, fa AND fb)

These definitions must be tested exhaustively over all 16 input pairs.

## 5. Knowledge operations

Knowledge join and meet are:

SJOIN(a,b) = (ta OR tb, fa OR fb)

SMEET(a,b) = (ta AND tb, fa AND fb)

These operations describe information accumulation/refinement and are not interchangeable with truth-functional AND/OR.

## 6. Component-wise XOR

A component-wise XOR may be exposed as a bitwise/domain utility:

BXOR(a,b) = (ta XOR tb, fa XOR fb)

It is not one of the standard Belnap-Dunn lattice operations and must be labeled as an extension/utility, not confused with logical exclusive-or unless a domain-specific meaning is established.

## 7. Orders

Truth order and knowledge order are distinct relations. Implementations must define and test them separately. No generic comparison operator may silently choose one order.

## 8. Packed representation

A possible packed word stores multiple FOUR cells in parallel using separate truth and falsity bit planes. For eight FOUR cells, two 8-bit planes require 16 bits total. This is a representation proposal; alignment, lane order, serialization, and endian rules must be specified by an implementation.

## 9. Validation

Required tests:
- Exhaustive truth tables for NOT, AND, OR, SJOIN, SMEET, and any extensions.
- Exhaustive order relations.
- Packed/unpacked equivalence.
- Randomized vectorized equivalence against scalar reference.
- Preservation of provenance outside the logical value representation.

## 10. Provenance

Evidence origin, confidence, source, and time are not automatically encoded in (t,f). They belong in separate metadata unless a specific application defines a richer domain value. The same FOUR value can arise from different evidence histories.

