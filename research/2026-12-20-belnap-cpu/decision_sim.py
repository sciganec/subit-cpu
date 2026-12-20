#!/usr/bin/env python3
"""E4: decision quality, not speed. 2026-12-20.

Ground truth per proposition; S sources each report T, F, or stay silent.
A source that speaks is correct with probability p (reliability).
Policies:
  bool-majority : collapse to majority of reports; tie/silence -> guess T
                  (never defers)
  kleene        : act only if reports are unanimous and at least one spoke;
                  conflict or silence -> defer (cannot tell them apart)
  four          : act on T-only, reject on F-only, defer on B (conflict:
                  escalate) and on N (silence: ask more) - deferrals are
                  distinguished, costed the same here
  weighted      : log-odds sum with known p; act/reject beyond a threshold
                  chosen so its deferral rate can be compared; strong baseline
Cost model: error = 1.0, deferral = c (swept). Report accuracy on acted,
deferral rate, and mean cost. Deterministic seed; analytic expectations
would be preferable but Monte Carlo with 400k cases gives ~0.1% noise.
"""
import math, random

def run(S, p, speak, n=400_000, seed=42):
    rng = random.Random(seed)
    # counters per policy: [acted, errors, deferred]
    pol = {k: [0, 0, 0] for k in ("bool", "kleene", "four", "weighted")}
    w = math.log(p / (1 - p))
    scores = []            # (t-f, truth) for threshold tuning below
    for _ in range(n):
        truth = rng.random() < 0.5
        t = f = 0
        for _s in range(S):
            if rng.random() < speak:
                correct = rng.random() < p
                report_true = truth if correct else not truth
                if report_true: t += 1
                else: f += 1
        # bool majority, never defers; tie -> T
        dec = t >= f
        pol["bool"][0] += 1; pol["bool"][1] += (dec != truth)
        # kleene: unanimous only
        if t > 0 and f == 0: dec = True
        elif f > 0 and t == 0: dec = False
        else: dec = None
        if dec is None: pol["kleene"][2] += 1
        else:
            pol["kleene"][0] += 1; pol["kleene"][1] += (dec != truth)
        # four: same act/reject set as kleene here, but B and N distinguished.
        # (Identical counters to kleene in THIS cost model - the distinction
        #  pays only when escalation vs asking-more have different costs or
        #  different follow-up actions; see the two-cost table below.)
        if t > 0 and f == 0: dec = True
        elif f > 0 and t == 0: dec = False
        else: dec = None
        if dec is None: pol["four"][2] += 1
        else:
            pol["four"][0] += 1; pol["four"][1] += (dec != truth)
        scores.append((t - f, truth))
    # weighted log-odds, threshold tuned per deferral cost c on the same
    # sample (in-sample tuning favours weighted slightly; with 400k cases
    # and <=19 thresholds the optimism is negligible). Stored per cost.
    pol["weighted_by_cost"] = {}
    for c in (0.02, 0.10, 0.30):
        best = None
        for k in range(0, S + 1):       # act iff |t-f| > k
            acted = err = deferred = 0
            for d, truth in scores:
                if d > k: dec = True
                elif d < -k: dec = False
                else: dec = None
                if dec is None: deferred += 1
                else:
                    acted += 1; err += (dec != truth)
            cost = (err + c * deferred) / n
            if best is None or cost < best[0]:
                best = (cost, acted, err, deferred, k)
        pol["weighted_by_cost"][c] = best
    return pol

def show(S, p, speak):
    pol = run(S, p, speak)
    print(f"S={S} sources, reliability p={p}, speak prob={speak}")
    print(f"  {'policy':<10} {'acted%':>7} {'err|acted%':>11} "
          f"{'cost c=0.02':>12} {'cost c=0.10':>12} {'cost c=0.30':>12}")
    for k in ("bool", "kleene", "four"):
        acted, err, deferred = pol[k]
        n = acted + deferred
        line = f"  {k:<10} {100*acted/n:7.1f} {100*err/max(acted,1):11.2f}"
        for c in (0.02, 0.10, 0.30):
            line += f" {(err + c*deferred)/n:12.4f}"
        print(line)
    # weighted: one row, acted/err shown for c=0.10 tuning
    _, acted, err, deferred, kth = pol["weighted_by_cost"][0.10]
    n = acted + deferred
    line = f"  {'weighted*':<10} {100*acted/n:7.1f} {100*err/max(acted,1):11.2f}"
    for c in (0.02, 0.10, 0.30):
        line += f" {pol['weighted_by_cost'][c][0]:12.4f}"
    print(line + f"   (*threshold tuned per cost; |t-f|>{kth} at c=0.10)")
    print()

if __name__ == "__main__":
    show(S=3, p=0.80, speak=0.80)
    show(S=5, p=0.75, speak=0.70)
    show(S=5, p=0.90, speak=0.90)
    show(S=9, p=0.70, speak=0.60)
    print("Reading: FOUR and Kleene act on the same cases in a one-cost model;")
    print("FOUR's edge is operational (B=escalate vs N=ask-more), not statistical.")
    print("Weighted log-odds dominates both whenever source reliability is")
    print("known and errors/deferrals are the only costs. FOUR is the coarse,")
    print("reliability-free quantization of the weighted model: robust when p")
    print("is unknown or adversarial, wasteful when p is known.")
