#!/usr/bin/env python3
"""Fact-checking corpus check on FACTors (Altuncu et al., SIGIR 2025).

Dataset not redistributed; pass FACTors.csv path as argv[1]
(github.com/altuncu/FACTors). Overlapping claims investigated by
multiple organisations: 2,977 unique claims, 7,327 reports, 39 orgs.

There is no independent ground truth in fact-checking corpora, so the
protocol is leave-one-out prediction: for claim groups with >=3
reports, hide one report whose normalised rating is true/false, and
decide from 2 sampled other reports. Policies may act, ask-more
(reveal one more report, cost cN) or escalate/abstain (cost cB);
acting wrong costs 1. This measures aggregation quality against the
next checker, not against truth.

Rating mapping: true=T, false=F, partially true=B (evidence both
ways), misleading=F, unverifiable/other=N. Sensitivity run maps
misleading=B instead.
"""
import csv, collections, math, random, sys

CB, CN = 0.30, 0.05

def load(path, misleading):
    rows = list(csv.DictReader(open(path, encoding="utf-8", errors="replace")))
    mp = {"true": "T", "false": "F", "partially true": "B",
          "misleading": misleading, "unverifiable": "N", "other": "N"}
    g = collections.defaultdict(list)
    for r in rows:
        g[r["claim_id"]].append((r["organisation"], mp[r["normalised_rating"]],
                                 r["normalised_rating"]))
    groups = [v for v in g.values() if len(v) >= 3]
    return rows, groups

def reputation(cal_groups):
    ok, tot = collections.Counter(), collections.Counter()
    for v in cal_groups:
        t = sum(1 for _, x, _ in v if x == "T")
        f = sum(1 for _, x, _ in v if x == "F")
        if t == f:
            continue
        maj = "T" if t > f else "F"
        for org, x, _ in v:
            if x in "TF":
                tot[org] += 1
                ok[org] += x == maj
    w = {}
    for org in tot:
        p = (ok[org] + 2) / (tot[org] + 4)
        w[org] = max(-4.0, min(4.0, math.log(p / (1 - p))))
    return w

def decide(policy, seen, weights):
    """Return 'T', 'F', 'ASK' or 'ESC'."""
    t = sum(1 for _, x, _ in seen if x in "TB")
    f = sum(1 for _, x, _ in seen if x in "FB")
    if policy == "four":
        if t and f: return "ESC"
        if t: return "T"
        if f: return "F"
        return "ASK"
    if policy == "kleene":
        vals = [x for _, x, _ in seen if x in "TF"]
        if not vals: return "ASK"
        if len(set(vals)) > 1: return "ESC"
        return vals[0]
    if policy == "counters":
        if t == f: return "ESC" if t else "ASK"
        return "T" if t > f else "F"
    if policy in ("weighted", "rep"):
        s = 0.0
        for org, x, _ in seen:
            w = weights.get(org, 0.5) if policy == "rep" else 0.5
            if x == "T": s += w
            elif x == "F": s -= w
        if s > 0.4: return "T"
        if s < -0.4: return "F"
        return "ESC" if (t or f) else "ASK"
    raise ValueError(policy)

def run(groups, weights, policy, trials=40, seed=7):
    rng = random.Random(seed)
    total, n = 0.0, 0
    for _ in range(trials):
        for v in groups:
            targets = [i for i, (_, _, raw) in enumerate(v)
                       if raw in ("true", "false")]
            if not targets:
                continue
            ti = rng.choice(targets)
            truth = "T" if v[ti][2] == "true" else "F"
            pool = [r for i, r in enumerate(v) if i != ti]
            rng.shuffle(pool)
            seen, rest, cost = pool[:2], pool[2:], 0.0
            for _step in range(6):
                d = decide(policy, seen, weights)
                if d in "TF":
                    cost += 0.0 if d == truth else 1.0
                    break
                if d == "ESC" or not rest:
                    cost += CB
                    break
                cost += CN
                seen.append(rest.pop())
            total += cost
            n += 1
    return total / n

def main():
    path = sys.argv[1]
    for misleading in ("F", "B"):
        rows, groups = load(path, misleading)
        rng = random.Random(1)
        idx = list(range(len(groups)))
        rng.shuffle(idx)
        cal = [groups[i] for i in idx[:len(idx)//2]]
        ev = [groups[i] for i in idx[len(idx)//2:]]
        w = reputation(cal)
        print(f"misleading={misleading} groups>=3={len(groups)} "
              f"cal={len(cal)} eval={len(ev)} orgs_with_rep={len(w)}")
        costs = {}
        for pol in ("four", "kleene", "counters", "weighted", "rep"):
            costs[pol] = run(ev, w, pol)
            print(f"  {pol:9s} {costs[pol]:.4f}")
        # runtime: calibration-cost policy selection, as in v0.8 fix
        cal_costs = {p: run(cal, w, p, trials=10)
                     for p in ("four", "weighted", "rep")}
        best = min(cal_costs, key=cal_costs.get)
        print(f"  runtime selects '{best}' on calibration "
              f"({ {k: round(v,4) for k,v in cal_costs.items()} }) "
              f"-> eval {costs[best]:.4f}")

if __name__ == "__main__":
    main()
