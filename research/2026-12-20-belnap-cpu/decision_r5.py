#!/usr/bin/env python3
"""R5: decision quality under harder conditions. 2026-12-20.

Extensions over E4:
 1. Unknown/heterogeneous reliability: each source has its own p drawn from
    a range; weighted policy assumes a single nominal p. Adversarial case:
    a minority of sources are systematically flipped (p<0.5).
 2. Correlated sources: with prob rho a source copies a common signal
    instead of judging independently (double-counting trap for weighted).
 3. Different follow-up costs: B (conflict) -> escalate, cost cB, resolves
    correctly; N (silence) -> ask more, cost cN, resolves correctly.
    Kleene cannot distinguish B from N, so it must pick one action for both:
    escalate-all (pays cB for N too) or ask-all (B then still needs
    escalation: cN + cB). FOUR routes each correctly.
 4. Weighted sidecar: act when |t-f| >= 2 even under conflict, else route
    B/N as FOUR does.
Error cost = 1. Follow-up resolution is assumed correct; this isolates the
routing/quantisation effect. Monte Carlo, fixed seed, 300k cases/scenario.
"""
import random

def simulate(S, speak, p_mode, rho, cB, cN, n=300_000, seed=7):
    rng = random.Random(seed)
    # per-source reliability
    if p_mode == "known":
        ps = [0.8] * S
    elif p_mode == "hetero":
        ps = [rng.uniform(0.55, 0.95) for _ in range(S)]
    elif p_mode == "adversarial":
        ps = [0.85] * S
        for i in range(max(1, S // 4)):
            ps[i] = 0.15            # systematically flipped sources
    # cost accumulators
    cost = {k: 0.0 for k in ("bool", "kleene-esc", "kleene-ask",
                             "four", "weighted", "sidecar")}
    acted_err = {k: [0, 0] for k in cost}
    for _ in range(n):
        truth = rng.random() < 0.5
        common = truth if rng.random() < 0.8 else not truth
        t = f = 0
        for s in range(S):
            if rng.random() >= speak:
                continue
            if rng.random() < rho:
                report = common
            else:
                report = truth if rng.random() < ps[s] else not truth
            if report: t += 1
            else: f += 1
        state = (2 if t else 0) | (1 if f else 0)   # N=0 F=1 T=2 B=3

        def act(policy, dec):
            acted_err[policy][0] += 1
            if dec != truth:
                acted_err[policy][1] += 1
                cost[policy] += 1.0
        # bool majority, never defers
        act("bool", t >= f)
        # kleene / four shared act set: unanimous only
        if state == 2:
            for p in ("kleene-esc", "kleene-ask", "four"): act(p, True)
        elif state == 1:
            for p in ("kleene-esc", "kleene-ask", "four"): act(p, False)
        elif state == 3:      # B
            cost["kleene-esc"] += cB
            cost["kleene-ask"] += cN + cB
            cost["four"] += cB
        else:                 # N
            cost["kleene-esc"] += cB
            cost["kleene-ask"] += cN
            cost["four"] += cN
        # weighted: nominal p=0.8 log-odds, act if |t-f|>=2, else defer at
        # the cheaper follow-up it can justify: it sees counts, so it can
        # also route B/N like FOUR (sidecar) - plain weighted defers all
        # non-acted at max(cB,cN) to model a policy without B/N routing.
        if t - f >= 2:
            act("weighted", True); act("sidecar", True)
        elif f - t >= 2:
            act("weighted", False); act("sidecar", False)
        else:
            cost["weighted"] += max(cB, cN)
            cost["sidecar"] += cB if state == 3 else cN
    return {k: cost[k] / n for k in cost}

if __name__ == "__main__":
    scenarios = [
        ("known p=0.8, indep",      dict(S=5, speak=0.8, p_mode="known",       rho=0.0)),
        ("hetero p in [.55,.95]",   dict(S=5, speak=0.8, p_mode="hetero",      rho=0.0)),
        ("adversarial flipped 1/4", dict(S=8, speak=0.8, p_mode="adversarial", rho=0.0)),
        ("correlated rho=0.5",      dict(S=5, speak=0.8, p_mode="known",       rho=0.5)),
        ("correlated rho=0.9",      dict(S=9, speak=0.8, p_mode="known",       rho=0.9)),
        ("sparse evidence speak=.3",dict(S=5, speak=0.3, p_mode="known",       rho=0.0)),
        ("sparse+hetero",           dict(S=5, speak=0.3, p_mode="hetero",      rho=0.0)),
    ]
    for cB, cN in ((0.30, 0.05), (0.10, 0.10)):
        print(f"follow-up costs: escalate B cB={cB}, ask-more N cN={cN}, error=1")
        for name, kw in scenarios:
            c = simulate(cB=cB, cN=cN, **kw)
            row = "  ".join(f"{k}={v:.4f}" for k, v in c.items())
            print(f"  {name:<26} {row}")
        print()
    print("Reading: FOUR's routing edge over Kleene appears exactly when")
    print("cB != cN. Sidecar (act on |t-f|>=2, route the rest) is the hybrid")
    print("to beat; plain weighted pays for not distinguishing B from N.")
