# Lesson 3. Composing Logic Operators and Building Functional Circuits

**Learning track:** SUBIT-CPU  
**Section:** FOUR Logic Fundamentals  
**Prerequisites:** Lessons 1–2  
**Status:** Introductory learning material

## Learning objectives

Learn to build functional circuits from multiple logic components, read them as computational graphs, and trace both FOUR channels at every stage.

Previous lessons introduced individual operators. This lesson moves from isolated operations to composition: the output of one component becomes the input of another.

## 1. From an operator to a circuit

A logic operator is a rule for transforming a signal. A functional circuit is an organized network of such transformations.

For example, the expression `AND(NOT(A), B)` means:
1. receive signal A;
2. apply NOT to it;
3. connect the NOT result to one input of AND;
4. connect B to the other AND input;
5. read the final result.

```text
A ── NOT ──┐
           ├── AND ── OUTPUT
B ─────────┘
```

The computation is determined by connection direction, not by component names or their visual positions.

## 2. Evaluate a compound circuit by hand

Let `A = F`, `B = T`, and consider `AND(NOT(A), B)`.

First evaluate NOT(A):

```text
A = F = 01
NOT(F) = T = 10
```

Then evaluate AND:

```text
AND(T, T) = T = 10
```

Therefore, `AND(NOT(F), T) = T`.

Record each intermediate state instead of jumping directly to the final answer. This makes it possible to locate the exact stage where an error occurs.

## 3. Experiment A — sequential transformation

Build this circuit in SUBIT-CPU LAB:

```text
FOUR Input ── NOT ── NOT ── FOUR Output
```

Test all four possible inputs: N, F, T, and B.

Predict the result before running the circuit. Two consecutive NOT operations restore the original state: NOT(NOT(x)) = x.

This is a first test of a composition property.

## 4. Experiment B — branching a signal

One output can feed multiple downstream components, provided each target input has only one driver.

Build:

```text
                 ┌── NOT ── OUTPUT 1
FOUR Input ──────┤
                 └── NOT ── NOT ── OUTPUT 2
```

Set the input to B. Compare the branches:
- the first branch applies one negation;
- the second branch applies two negations.

Explain why the outputs differ even though both branches start from the same signal.

## 5. Experiment C — two different compositions

Build two circuits:

```text
A ── NOT ──┐
           ├── AND ── OUTPUT 1
B ─────────┘

A ── NOT ──┐
           ├── OR ─── OUTPUT 2
B ─────────┘
```

Test these input pairs:
- A = F, B = T
- A = T, B = F
- A = B, B = N
- A = N, B = B

For each pair, determine NOT(A), then calculate AND(NOT(A), B) and OR(NOT(A), B). Explain the TRUTH and FALSITY channels separately.

## 6. Reading a computational graph

A circuit can be viewed as a directed graph:
- nodes are inputs, logic operators, and outputs;
- edges are directed connections between ports;
- sources are FOUR Input components;
- endpoints are FOUR Output components.

For a valid computation, signals need a clear path from input to output. A cycle in a combinational circuit is not an ordinary sequential computation and requires a separate model.

The current LAB evaluates combinational circuits. It does not yet model a clock, temporal sequence, or memory state. **Step / Evaluate** evaluates the circuit; it does not advance a processor clock.

## 7. A reliable circuit-testing method

1. Write the logical expression the circuit should implement.
2. Build the circuit from components and connections.
3. Assign FOUR states to the inputs.
4. Calculate the result manually, component by component.
5. Run the circuit in LAB.
6. Compare expected and actual results.
7. If they differ, inspect connection direction and intermediate values.

One matching test does not prove complete correctness. For stronger testing, use all four input states or all 16 ordered pairs for a two-input function.

## 8. Review questions

1. What does composition of logic operators mean?
2. Why does NOT → NOT restore the original state?
3. What is the difference between a node and an edge in a computational graph?
4. Can one output signal feed multiple inputs?
5. Why should intermediate results be checked?
6. Why is a combinational cycle not an ordinary sequence of operations?
7. How does combinational evaluation differ from a clock step in a system with memory?

## 9. Independent assignment

Build a circuit implementing:

`OR(AND(A, B), NOT(C))`.

Use:
- three FOUR Inputs;
- one AND;
- one NOT;
- one OR;
- one FOUR Output.

Test at least these input sets:
- A = T, B = T, C = F
- A = F, B = T, C = N
- A = B, B = N, C = T
- A = N, B = B, C = B

Record all intermediate results and the final state for each set. Save the circuit with **Export JSON**.

## 10. Expected learning outcomes

After this lesson, you should be able to:
- translate a logical expression into a network of components;
- build sequential and branching circuits;
- read a circuit as a directed computational graph;
- trace TRUTH and FALSITY at every stage;
- verify simulator results independently;
- distinguish combinational evaluation from the temporal behavior of memory.

## 11. Next lesson

Lesson 4 will focus on functional completeness and constructing more complex logic blocks. We will examine which structures can be implemented with the available operators, how to test their properties, and how to prepare for designing arithmetic circuits.
