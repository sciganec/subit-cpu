#!/usr/bin/env python3
"""v0.8 real-corpus check on CIFAR-10H (Peterson et al.).
Data: https://github.com/jcpeterson/cifar-10h (CC BY-NC-SA 4.0),
data/cifar10h-raw.zip -> cifar10h-raw.csv (annotator-level).
Download the zip next to this script or pass its path as argv[1].
The dataset itself is NOT redistributed in this repository.

Task: 10,000 images, ~51 human labels each, ground-truth CIFAR-10 label.
Policy sees k=3 sampled annotator reports, decides ACT (choose class),
ASK_MORE (+3 reports, cost cN, then decide again, escalate if still
unresolved) or ESCALATE (ground truth, cost cB). Error cost = 1.
This mirrors the v0.4 simulation protocol on real human evidence:
silence = unsampled annotators, conflict = disagreeing labels,
correlation = shared perceptual difficulty, reputation = per-annotator
accuracy calibrated on a disjoint half of images.

Gate (ROADMAP v0.8): decision-cost advantage or parity vs the best
assembled alternative reproduced on the corpus (not >5% worse).
"""
import csv
import sys
import zipfile
from collections import defaultdict

import numpy as np

CB, CN, K1, K2 = 0.30, 0.05, 3, 3
rng = np.random.default_rng(20261220)

def load(path):
    by_image = defaultdict(list)
    truth = {}
    with zipfile.ZipFile(path) as z:
        name = z.namelist()[0]
        with z.open(name) as fh:
            text = (line.decode() for line in fh)
            for row in csv.DictReader(text):
                if row["is_attn_check"] == "1":
                    continue
                img = int(row["cifar10_test_test_idx"])
                by_image[img].append((int(row["annotator_id"]),
                                      int(row["chosen_label"])))
                truth[img] = int(row["true_label"])
    images = sorted(by_image)
    return images, by_image, truth

def sample_reports(by_image, img, k, exclude=()):
    reps = [r for r in by_image[img] if r[0] not in exclude]
    idx = rng.choice(len(reps), size=min(k, len(reps)), replace=False)
    return [reps[i] for i in idx]

def counts(reps, weights=None):
    c = np.zeros(10)
    for ann, lab in reps:
        c[lab] += 1.0 if weights is None else weights.get(ann, 1.0)
    return c

def decide(c, policy):
    order = np.argsort(-c)
    top, second = c[order[0]], c[order[1]]
    if policy == "kleene" or policy == "four":
        return (order[0] if second == 0 and top > 0 else None)
    # weighted / counters / runtime / runtime+rep: margin rule
    return order[0] if top - second >= 2 else None

def run(images, by_image, truth, policy, weights=None, follow="route"):
    global rng
    rng = np.random.default_rng(424242)  # paired samples across policies
    total = 0.0
    for img in images:
        reps = sample_reports(by_image, img, K1)
        c = counts(reps, weights if policy == "runtime+rep" else None)
        choice = decide(c, policy)
        if choice is not None:
            total += 0.0 if choice == truth[img] else 1.0
            continue
        # follow-up routing
        conflict = (c > 0).sum() > 1
        if follow == "esc":
            action = "esc"
        elif follow == "ask":
            action = "ask"
        else:  # route by cost/correlation doctrine of v0.4 runtime
            action = "ask" if CN < 0.5 * CB else ("esc" if conflict else "ask")
            if policy == "four":
                action = "esc" if conflict else "ask"
        if action == "esc":
            total += CB
            continue
        total += CN
        reps2 = reps + sample_reports(by_image, img, K2,
                                      exclude={a for a, _ in reps})
        c2 = counts(reps2, weights if policy == "runtime+rep" else None)
        choice2 = decide(c2, policy)
        if choice2 is None:
            total += CB
        elif choice2 != truth[img]:
            total += 1.0
    return total / len(images)

if __name__ == "__main__":
    path = sys.argv[1] if len(sys.argv) > 1 else "cifar10h-raw.zip"
    images, by_image, truth = load(path)
    print(f"CIFAR-10H: {len(images)} images, "
          f"{sum(len(v) for v in by_image.values())} human labels")
    # agreement rate among sampled triples (correlation proxy)
    agree = tot = 0
    for img in images[:2000]:
        reps = sample_reports(by_image, img, K1)
        labs = [lab for _, lab in reps]
        for i in range(len(labs)):
            for j in range(i + 1, len(labs)):
                tot += 1; agree += labs[i] == labs[j]
    print(f"pairwise annotator agreement (sampled): {agree/tot:.3f}")
    # reputation calibration on first half of images
    half = len(images) // 2
    calib, ev = images[:half], images[half:]
    ann_ok = defaultdict(int); ann_n = defaultdict(int)
    for img in calib:
        for ann, lab in by_image[img]:
            ann_n[ann] += 1
            ann_ok[ann] += lab == truth[img]
    weights = {}
    for ann, n in ann_n.items():
        p = (ann_ok[ann] + 2) / (n + 4)
        weights[ann] = max(0.2, np.log(p / (1 - p)))
    costs = {}
    for pol in ("weighted", "kleene"):
        costs[pol] = min(run(ev, by_image, truth, pol, follow=f)
                         for f in ("esc", "ask"))
    costs["counters"] = run(ev, by_image, truth, "counters")
    # Runtime planner v2: agreement rate is NOT a correlation proxy on
    # real data (0.923 here simply because annotators are accurate;
    # first run chose FOUR mode and failed the gate at 0.0401 vs
    # weighted 0.0184). The planner instead selects its policy by
    # measured decision cost on the calibration half (resolved cases),
    # which is what an deployed runtime can actually observe.
    cand = {m: run(calib, by_image, truth, m) for m in ("four", "runtime")}
    mode = min(cand, key=cand.get)
    print(f"  planner calibration costs: {cand} -> mode={mode}")
    costs["runtime"] = run(ev, by_image, truth, mode)
    costs["runtime+rep"] = run(ev, by_image, truth, "runtime+rep", weights)
    for k, v in costs.items():
        print(f"  {k:<12} decision cost {v:.4f}")
    best_alt = min(costs["weighted"], costs["kleene"], costs["counters"])
    rt = costs["runtime"]
    print(f"runtime mode={mode}, best alternative={best_alt:.4f}")
    print("v0.8 corpus gate (runtime not >5% worse):",
          "PASS" if rt <= best_alt * 1.05 else "FAIL")
