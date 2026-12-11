# Lesson 4. Functional Completeness and Building Logic Blocks

**Learning track:** SUBIT-CPU  
**Section:** FOUR Logic Fundamentals  
**Prerequisites:** Lessons 1–3  
**Status:** Introductory learning material

## Learning objectives

Understand functional completeness, construct NAND and NOR as compound operators, and verify that NAND alone can implement every Boolean function over the classical two-valued subset. Then identify why this result cannot automatically be extended to the full FOUR domain.

## 1. What functional completeness means

A set of logic operators is functionally complete relative to a specified value domain if composition of operators from that set can construct every function of the required arity over that domain.

The qualification matters: completeness is always relative to a particular semantics and value domain. A statement about Boolean logic is not automatically a statement about FOUR.

Classical Boolean logic has two values, F and T. FOUR has four states:

- N = 00 — neither TRUTH nor FALSITY evidence;
- F = 01 — FALSITY evidence only;
- T = 10 — TRUTH evidence only;
- B = 11 — both types of evidence.

Bit order: TRUTH, then FALSITY.

## 2. Constructing NAND

NAND is defined as the negation of AND:

`NAND(A,B) = NOT(AND(A,B))`

In the LAB, this is not a new primitive component. It is a composition of existing components:

```text
A ─────────┐
           ├── AND ── NOT ── OUTPUT
B ─────────┘
```

FOUR examples:

- NAND(T,T) = F
- NAND(T,B) = B
- NAND(F,T) = T
- NAND(N,N) = N

Notice that NAND(T,B) = B. FOUR cannot be reduced to an ordinary Boolean truth table by simply renaming its states.

## 3. Constructing NOR

NOR is defined as the negation of OR:

`NOR(A,B) = NOT(OR(A,B))`

Circuit:

```text
A ─────────┐
           ├── OR ─── NOT ── OUTPUT
B ─────────┘
```

FOUR examples:

- NOR(N,N) = N
- NOR(T,F) = F
- NOR(F,F) = T
- NOR(B,N) = F

NAND and NOR are compound operators. Their FOUR behavior follows from the NOT, AND, and OR rules introduced in previous lessons.

## 4. Why NAND is functionally complete for Boolean logic

Over the classical Boolean subset {F,T}, NAND can implement NOT, AND, and OR:

```text
NOT(A) = NAND(A,A)

AND(A,B) = NOT(NAND(A,B))
         = NAND(NAND(A,B), NAND(A,B))

OR(A,B) = NAND(NOT(A), NOT(B))
        = NAND(NAND(A,A), NAND(B,B))
```

NOT, AND, and OR form a functionally complete basis for Boolean functions. Since each can be implemented using NAND, NAND is functionally complete for classical Boolean logic.

This claim concerns inputs and intermediate values in {F,T}. It does not, by itself, establish NAND's functional completeness over the full set {N,F,T,B}.

## 5. The important boundary: Boolean completeness is not FOUR completeness

FOUR operators act on two channels of evidence. N and B are not merely two more versions of classical F and T: they represent absence of both kinds of evidence and simultaneous presence of both kinds.

Therefore, distinguish these claims:

- “NAND is functionally complete for Boolean functions over {F,T}” — yes.
- “NAND is functionally complete for every FOUR function over {N,F,T,B}” — this does not follow and requires a separate formal proof.

To establish completeness over FOUR, one must define the target function class, permitted constants, and composition rules. Then prove that every function in that class is representable, or identify an invariant or counterexample that limits expressiveness. Testing a few input combinations is not enough.

## 6. Experiment A — NAND in LAB

Build NAND from AND and NOT:

```text
FOUR Input A ──┐
               ├── AND ── NOT ── FOUR Output
FOUR Input B ──┘
```

Test at least these pairs:

- (T,T)
- (T,B)
- (F,T)
- (N,N)

For each pair:
1. calculate AND(A,B);
2. apply NOT to the intermediate result;
3. record the final state;
4. compare the manual result with LAB.

## 7. Experiment B — NOR in LAB

Build NOR from OR and NOT:

```text
FOUR Input A ──┐
               ├── OR ─── NOT ── FOUR Output
FOUR Input B ──┘
```

Test (N,N), (T,F), (F,F), and (B,N). Record the intermediate OR result.

## 8. Experiment C — NAND-only circuits over the Boolean subset

Build separate circuits using NAND components only:

1. NOT(A) = NAND(A,A)
2. AND(A,B) = NAND(NAND(A,B), NAND(A,B))
3. OR(A,B) = NAND(NAND(A,A), NAND(B,B))

For each circuit, test all Boolean input pairs: (F,F), (F,T), (T,F), and (T,T).

Then repeat the tests with N and B. Record the results, but do not treat these tests as a proof of FOUR functional completeness.

## 9. Verification method and limits of conclusions

Keep three levels separate when studying functional completeness:

1. **Construction:** the circuit implements the specified expression.
2. **Testing:** the circuit produces expected results for the tested inputs.
3. **Proof:** an argument establishes the property for every function in a precisely defined class.

Exhaustively testing a finite operator table verifies that operator's table. It does not replace a general proof of functional completeness for functions of arbitrary arity.

The current LAB is a combinational-circuit environment. It has no clock, registers, or memory. NAND and NOR in this lesson are built from existing components rather than added as new primitives.

## 10. Review questions

1. What does functional completeness mean, and why must the value domain be specified?
2. How do you build NAND from AND and NOT?
3. How do you build NOR from OR and NOT?
4. How can NOT, AND, and OR be implemented using only NAND in Boolean logic?
5. Why does Boolean functional completeness not prove FOUR functional completeness?
6. Why should N and B not be treated as ordinary Boolean values?
7. How does testing a particular circuit differ from proving functional completeness?

## 11. Independent assignment

1. Build NAND and NOR in LAB from the basic components.
2. Test all 16 ordered FOUR input pairs for each operator.
3. Build NAND-only implementations of NOT, AND, and OR.
4. Test those implementations on all four Boolean input pairs.
5. Repeat with N and B and describe what changes.
6. Save one of the circuits using **Export JSON**.
7. Write a short conclusion that separates confirmed results from open questions about FOUR completeness.

## 12. Expected learning outcomes

After this lesson, you should be able to:

- explain functional completeness relative to a specified domain;
- construct NAND and NOR from basic operators;
- implement Boolean NOT, AND, and OR using NAND;
- test compound circuits over all required input sets;
- avoid extending Boolean conclusions to FOUR without proof;
- distinguish empirical testing from mathematical proof.

## 13. Next lesson

The next stage moves from logic blocks to arithmetic constructions: building an adder, analyzing carry, and investigating how FOUR states affect computation. This requires an explicit definition of arithmetic semantics rather than simply transferring Boolean formulas.
