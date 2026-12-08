# Lesson 1. How Does a Computer Understand Information?

**Learning track:** SUBIT-CPU  
**Section:** Foundations of FOUR Logic  
**Status:** Introductory learning material

## Lesson objectives

Understand how SUBIT-CPU represents information using the four FOUR states, why each state has two independent evidence channels, and how the SJOIN and SMEET operators transform these channels.

Before building a processor, you need to learn how to read signals, construct logic circuits, and explain their outputs.

## 1. The four FOUR states

Classical binary logic uses two basic values: 0 and 1. FOUR uses four states formed by two independent bits.

Bit order: **TRUTH first, then FALSITY**.

- **N = 00** — there is neither evidence of truth nor evidence of falsity.
- **F = 01** — there is evidence of falsity only.
- **T = 10** — there is evidence of truth only.
- **B = 11** — both types of evidence are present.

TRUTH and FALSITY are two separate channels. FOUR should not be treated as an ordinary four-level scale, and B should not be reduced to an error. B is a full-fledged state that preserves the simultaneous presence of both types of evidence.

## 2. How SJOIN works

SJOIN combines evidence independently in each channel:

- output TRUTH = TRUTH(A) OR TRUTH(B);
- output FALSITY = FALSITY(A) OR FALSITY(B).

Consider this example:

```text
A = T = 10
B = F = 01

TRUTH:   1 OR 0 = 1
FALSITY: 0 OR 1 = 1

SJOIN(T, F) = B = 11
```

The two inputs provide different types of evidence. SJOIN preserves both, so the result is B.

### Practical circuit

In SUBIT-CPU LAB, create two **FOUR Input** components, one **SJOIN**, and one **FOUR Output**.

Connect them:

```text
INPUT A (T) ──┐
              ├── SJOIN ── OUTPUT
INPUT B (F) ──┘
```

Set A = T and B = F. Press **Run**. The expected result is **B (11)**.

## 3. Exploring SJOIN combinations

Test all ten unique unordered pairs of states. Since SJOIN is commutative, swapping the inputs does not change the result.

| Input A | Input B | SJOIN |
|---|---|---|
| N | N | N |
| N | F | F |
| N | T | T |
| N | B | B |
| F | F | F |
| F | T | B |
| F | B | B |
| T | T | T |
| T | B | B |
| B | B | B |

Pay particular attention to these cases:

- N + B = B — absence of evidence does not erase evidence that is already present.
- F + T = B — different types of evidence accumulate.
- T + T = T — repeating truth evidence does not create FALSITY.
- F + F = F — repeating falsity evidence does not create TRUTH.

The plus sign (+) here is only shorthand for combination through SJOIN; it does not mean arithmetic addition.

## 4. Comparing SJOIN and SMEET

SMEET intersects evidence independently in each channel:

- output TRUTH = TRUTH(A) AND TRUTH(B);
- output FALSITY = FALSITY(A) AND FALSITY(B).

For A = T and B = F:

```text
SJOIN(T, F) = B = 11
SMEET(T, F) = N = 00
```

With SJOIN, a channel preserves evidence if it is present at either input. With SMEET, a channel preserves evidence only if it is present at both inputs.

### Practical experiment

Build two branches from the same inputs, A = T and B = F:

```text
              ┌── SJOIN ── OUTPUT 1
INPUT A ──┬───┤
          │   └── SMEET ── OUTPUT 2
INPUT B ──┘
```

Compare the two outputs. Confirm that they are B and N, respectively.

## 5. Summary

By the end of this lesson, you should understand three principles:

1. FOUR consists of two independent channels: TRUTH and FALSITY.
2. Logic operators transform each channel according to a defined rule.
3. B is a full-fledged combination of both types of evidence, not an error or an undefined intermediate result.

## 6. Review questions

1. What bit order is used in the FOUR code?
2. How do N and B differ?
3. Why does SJOIN(T, F) produce B?
4. Why does SMEET(T, F) produce N?
5. Can SJOIN destroy evidence that is already present?
6. Why should B not be treated as an error?

## 7. Independent assignment

In SUBIT-CPU LAB:

1. Build an SJOIN circuit and test all ten pairs of states from the table.
2. Build an SMEET circuit and test the same pairs.
3. For each result, explain separately what happened to TRUTH and FALSITY.
4. Save your circuit using **Export JSON**.

## 8. What comes next

The next lesson covers the **NOT, AND, and OR** operators. We will explore their FOUR truth tables and then begin combining basic operators into larger logic structures.

Only after mastering these foundations will we move on to memory, registers, the arithmetic logic unit (ALU), and the SUBIT-CPU architecture.
