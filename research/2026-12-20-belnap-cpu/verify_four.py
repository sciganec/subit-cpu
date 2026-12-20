#!/usr/bin/env python3
"""Exhaustive checks of the algebraic claims in the 2026-12-20 research note.
Value encoding (Charter v0.1): v = (t<<1)|f ; N=0, F=1, T=2, B=3.
"""
N, F, T, B = 0, 1, 2, 3
NAMES = {N: "N", F: "F", T: "T", B: "B"}
def t(v): return (v >> 1) & 1
def f(v): return v & 1
def mk(tt, ff): return (tt << 1) | ff

def NOT(a):    return mk(f(a), t(a))
def AND(a, b): return mk(t(a) & t(b), f(a) | f(b))
def OR(a, b):  return mk(t(a) | t(b), f(a) & f(b))
def SJOIN(a, b): return mk(t(a) | t(b), f(a) | f(b))   # knowledge join = bitwise OR
def SMEET(a, b): return mk(t(a) & t(b), f(a) & f(b))   # knowledge meet = bitwise AND
OPS = {"NOT": NOT, "AND": AND, "OR": OR, "SJOIN": SJOIN, "SMEET": SMEET}
VALS = [N, F, T, B]

# 1. Restriction to {T,F} is classical logic.
for a in (T, F):
    assert NOT(a) in (T, F)
    for b in (T, F):
        assert AND(a, b) in (T, F) and OR(a, b) in (T, F)
assert AND(T, T) == T and AND(T, F) == F and OR(F, F) == F and OR(T, F) == T
print("1. {T,F} restriction: classical AND/OR/NOT  OK")

# 2. SJOIN/SMEET are literally bitwise OR/AND of the 2-bit codes.
for a in VALS:
    for b in VALS:
        assert SJOIN(a, b) == (a | b) and SMEET(a, b) == (a & b)
print("2. SJOIN = bitwise OR, SMEET = bitwise AND of codes  OK")

# 3. Every primitive is monotone in the knowledge (information) order,
#    i.e. each output bit is a monotone Boolean function of the input bits.
#    Knowledge order: a <=k b  iff  bits(a) subset of bits(b).
def le_k(a, b): return (a & ~b) == 0
for name, op in OPS.items():
    if name == "NOT":
        for a in VALS:
            for a2 in VALS:
                if le_k(a, a2): assert le_k(op(a), op(a2))
    else:
        for a in VALS:
            for b in VALS:
                for a2 in VALS:
                    for b2 in VALS:
                        if le_k(a, a2) and le_k(b, b2):
                            assert le_k(op(a, b), op(a2, b2)), (name, a, b, a2, b2)
print("3. all primitives monotone in knowledge order  OK")
print("   => any circuit from them (+constants) has both output bits monotone")
print("      in all input bits: 'is N' (=~t & ~f), 'exactly T', XOR/parity,")
print("      and adder sum bits are NOT definable without extra primitives.")

# 4. SJOIN is a join-semilattice: commutative, associative, idempotent,
#    identity N. Hence order-independent parallel/distributed reduction.
for a in VALS:
    assert SJOIN(a, a) == a and SJOIN(a, N) == a
    for b in VALS:
        assert SJOIN(a, b) == SJOIN(b, a)
        for c in VALS:
            assert SJOIN(SJOIN(a, b), c) == SJOIN(a, SJOIN(b, c))
print("4. SJOIN: semilattice laws (comm/assoc/idempotent, identity N)  OK")

# 5. Truth-order lattice: AND/OR are meet/join for F <t N,B <t T.
#    Check via designated-value characterisation instead of order tables:
#    t(AND)=t(a)&t(b), f(AND)=f(a)|f(b) etc. already definitional.
#    De Morgan + distributivity spot-exhaustion:
for a in VALS:
    assert NOT(NOT(a)) == a
    for b in VALS:
        assert NOT(AND(a, b)) == OR(NOT(a), NOT(b))
        assert NOT(OR(a, b)) == AND(NOT(a), NOT(b))
        for c in VALS:
            assert AND(a, OR(b, c)) == OR(AND(a, b), AND(a, c))
            assert OR(a, AND(b, c)) == AND(OR(a, b), OR(a, c))
print("5. De Morgan + distributivity (exhaustive)  OK")

# 6. Information loss / provenance: B has several distinct prehistories.
pre = [(a, b) for a in VALS for b in VALS if SJOIN(a, b) == B]
print("6. SJOIN preimages of B:", [(NAMES[a], NAMES[b]) for a, b in pre])
print("   => B records THAT both polarities occurred, not who/when/how often:")
print("      provenance, counts, confidence and retraction are not in FOUR.")

# 7. Gate count per value (exact, by construction): each output bit is one
#    2-input Boolean gate, except NOT which is wiring (channel swap).
print("7. gates/value: AND=2 (1xAND+1xOR) OR=2 SJOIN=2 SMEET=2 NOT=0 (swap)")
print("   A 'native FOUR ALU' in binary CMOS is the same gates with fused control.")
