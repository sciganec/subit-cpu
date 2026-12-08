# Lesson 2. Basic FOUR Logic Operators: NOT, AND, OR

**Learning track:** SUBIT-CPU  
**Section:** Foundations of FOUR logic  
**Status:** Introductory learning material

## Lesson objectives

Learn to use the three basic FOUR logic operators: NOT, AND, and OR. The central objective is to understand how each operator transforms two independent information channels: TRUTH and FALSITY.

## 1. Review the FOUR structure

Bit order: **TRUTH first, then FALSITY**.

| State | Code | TRUTH | FALSITY |
|---|---|---|---|
| N | 00 | 0 | 0 |
| F | 01 | 0 | 1 |
| T | 10 | 1 | 0 |
| B | 11 | 1 | 1 |

FOUR is not a four-level scale. Each state is formed by two independent evidence channels.

## 2. The NOT operator

NOT swaps the TRUTH and FALSITY channels:

- output TRUTH = input FALSITY;
- output FALSITY = input TRUTH.

Formula: **NOT(t, f) = (f, t)**.

| Input | Output |
|---|---|
| N (00) | N (00) |
| F (01) | T (10) |
| T (10) | F (01) |
| B (11) | B (11) |

N and B remain unchanged. Negation removes neither the absence of evidence nor the simultaneous presence of both types of evidence.

### Practical experiment A — NOT

1. Add a FOUR Input, a NOT gate, and a FOUR Output.
2. Connect Input → NOT → Output.
3. Set the input to N, F, T, and B in sequence.
4. Predict each result before evaluating the circuit, then compare it with the table.

## 3. The AND operator

AND applies AND to the TRUTH channel and OR to the FALSITY channel:

- output TRUTH = TRUTH(A) AND TRUTH(B);
- output FALSITY = FALSITY(A) OR FALSITY(B).

Formula:

**AND((t₁,f₁),(t₂,f₂)) = (t₁ AND t₂, f₁ OR f₂)**

Complete truth table:

| AND | N | F | T | B |
|---|---|---|---|---|
| N | N | F | N | F |
| F | F | F | F | F |
| T | N | F | T | B |
| B | F | F | B | B |

Examples to verify:

- AND(T,T) = T
- AND(T,F) = F
- AND(T,B) = B
- AND(N,T) = N

### Practical experiment B — AND

1. Add two FOUR Inputs, one AND gate, and a FOUR Output.
2. Connect both inputs to AND, then connect its output to FOUR Output.
3. Test all 16 ordered pairs of states, or use AND's commutativity to test the ten unique unordered pairs.
4. Pay particular attention to AND(T,B) and AND(N,T).

## 4. The OR operator

OR applies OR to the TRUTH channel and AND to the FALSITY channel:

- output TRUTH = TRUTH(A) OR TRUTH(B);
- output FALSITY = FALSITY(A) AND FALSITY(B).

Formula:

**OR((t₁,f₁),(t₂,f₂)) = (t₁ OR t₂, f₁ AND f₂)**

Complete truth table:

| OR | N | F | T | B |
|---|---|---|---|---|
| N | N | N | T | T |
| F | N | F | T | B |
| T | T | T | T | T |
| B | T | B | T | B |

Examples to verify:

- OR(F,F) = F
- OR(T,F) = T
- OR(F,B) = B
- OR(N,T) = T

### Practical experiment C — OR

Repeat the AND experiment, replacing the operator with OR. Test all combinations and compare how the two channels behave.

## 5. Comparing the operators

| Operator | TRUTH channel | FALSITY channel |
|---|---|---|
| NOT | swaps channels | swaps channels |
| AND | AND | OR |
| OR | OR | AND |

Notice that AND and OR process the two channels differently. This is why FOUR cannot be evaluated as a single ordinary value while ignoring its internal structure.

## 6. A compound logic circuit

Build this circuit:

```text
INPUT A ── NOT ──┐
                 ├── AND ── OUTPUT
INPUT B ─────────┘
```

This circuit represents **AND(NOT(A), B)**.

Before evaluating it, calculate the expected result for each pair:

- A = T, B = T
- A = F, B = T
- A = B, B = N
- A = N, B = B

Then build the circuit in LAB and compare your predictions with the results.

## 7. Review questions

1. Why is NOT(B) = B?
2. Why is AND(T,F) = F?
3. Why is OR(T,F) = T?
4. How does AND process the FALSITY channel?
5. How does OR process the FALSITY channel?
6. Why must N not be automatically treated as F?
7. Why must B not be automatically treated as an error?

## 8. Independent assignment

1. Build NOT, AND, and OR circuits in SUBIT-CPU LAB.
2. Verify the operator tables for all four states.
3. Build the compound circuit AND(NOT(A), B).
4. Save your results and circuit using **Export JSON**.
5. For every result, explain separately what happened to TRUTH and FALSITY.

## 9. Learning outcomes

By the end of this lesson, you should be able to:

- explain how NOT, AND, and OR work in FOUR;
- calculate their outputs for all four states;
- track TRUTH and FALSITY transformations independently;
- build and verify compound logic circuits.

## 10. Next lesson

Lesson 3 will cover the composition of logic operators and the construction of functional circuits. We will learn how to combine simple components into more complex structures, preparing the foundation for future SUBIT-CPU arithmetic units.
