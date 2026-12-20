#!/usr/bin/env python3
"""v0.5 retraction + convergence property test. 2026-12-20.

Design: reports are immutable records (id, proposition, source, value,
epoch). Retraction is a tombstone record naming a report id, never a
mutation. Replica state = set of report ids + set of tombstone ids;
merge = set union (commutative, associative, idempotent). The FOUR
state and reputation counters are derived views over active
(non-tombstoned) reports, so retraction cannot break convergence:
replicas that have seen the same records derive the same view,
regardless of arrival order.

Gate (ROADMAP v0.5, second half): retraction preserves replica
convergence in property tests.
"""
import random

def derive(reports, tombstones, n_props, n_sources):
    t = [0] * n_props; f = [0] * n_props
    src_t = [0] * n_sources; src_f = [0] * n_sources
    for rid, (prop, src, val, epoch) in reports.items():
        if rid in tombstones:
            continue
        if val & 2: t[prop] += 1; src_t[src] += 1
        if val & 1: f[prop] += 1; src_f[src] += 1
    four = tuple((2 if t[i] else 0) | (1 if f[i] else 0)
                 for i in range(n_props))
    return four, tuple(t), tuple(f), tuple(src_t), tuple(src_f)

def trial(seed):
    rng = random.Random(seed)
    n_props, n_sources, n_reports = 500, 12, 4000
    reports = {}
    for rid in range(n_reports):
        reports[rid] = (rng.randrange(n_props), rng.randrange(n_sources),
                        rng.choice((1, 2, 3)), rng.randrange(3))
    tombstones = {rid for rid in reports if rng.random() < 0.15}
    reference = derive(reports, tombstones, n_props, n_sources)
    # 6 replicas, each sees a random subset (every record guaranteed to
    # at least one replica), random pairwise gossip merges
    R = 6
    rep_reports = [dict() for _ in range(R)]
    rep_tombs = [set() for _ in range(R)]
    for rid, rec in reports.items():
        home = rid % R
        for r in range(R):
            if r == home or rng.random() < 0.4:
                rep_reports[r][rid] = rec
    for rid in tombstones:
        home = rid % R
        for r in range(R):
            if r == home or rng.random() < 0.4:
                rep_tombs[r].add(rid)
    for _ in range(60):
        a, b = rng.randrange(R), rng.randrange(R)
        if a == b:
            continue
        rep_reports[a].update(rep_reports[b])
        rep_tombs[a] |= rep_tombs[b]
        rep_reports[b].update(rep_reports[a])
        rep_tombs[b] |= rep_tombs[a]
    # final all-to-all
    for r in range(1, R):
        rep_reports[0].update(rep_reports[r])
        rep_tombs[0] |= rep_tombs[r]
    got = derive(rep_reports[0], rep_tombs[0], n_props, n_sources)
    # also: retraction actually changed the view vs no tombstones
    no_tomb = derive(reports, set(), n_props, n_sources)
    return got == reference, got != no_tomb

if __name__ == "__main__":
    ok = changed = 0
    trials = 50
    for seed in range(trials):
        c, ch = trial(seed)
        ok += c; changed += ch
    print(f"retraction convergence: {ok}/{trials} trials identical to "
          f"single-replica derived view")
    print(f"tombstones changed derived view in {changed}/{trials} trials")
    print("v0.5 retraction gate:", "PASS" if ok == trials else "FAIL")
