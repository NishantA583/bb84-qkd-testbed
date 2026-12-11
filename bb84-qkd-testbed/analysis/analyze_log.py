#!/usr/bin/env python3
"""
Analyze a BB84 hardware log (from alice_logger) and make the figures.

Reads the CSV captured from the Serial Monitor, splits it into the secure
(eavesdropper=0) and attacked (eavesdropper=1) conditions automatically, prints
summary statistics, and saves two plots:
  - qber_over_time.png : QBER per round, coloured by condition
  - qber_histogram.png : QBER distributions for the two conditions

Run:    python analyze_log.py
Needs:  numpy, matplotlib
FILENAME below is the path to the log.
"""

import csv
import numpy as np

FILENAME  = "run1.csv"     # CSV log from alice_logger
THRESHOLD = 11.0           # QBER % above which an eavesdropper is declared

# ---- read the log, skipping comment (#) lines and the header ----
rounds, qber, eaves = [], [], []
with open(FILENAME, newline="") as fh:
    for row in csv.reader(fh):
        if not row or row[0].startswith("#") or row[0].strip() == "round":
            continue
        try:
            rounds.append(int(row[0]))
            qber.append(float(row[4]))      # qber_percent column
            eaves.append(int(row[5]))       # eavesdropper flag column
        except (ValueError, IndexError):
            continue                         # skip any malformed line

rounds = np.array(rounds)
qber   = np.array(qber)
eaves  = np.array(eaves)

clean    = qber[eaves == 0]
attacked = qber[eaves == 1]

def describe(name, x):
    if len(x) == 0:
        print(f"  {name}: no rows")
        return
    print(f"  {name}: n={len(x)}, mean={x.mean():.2f}%, std={x.std():.2f}%, "
          f"min={x.min():.2f}%, max={x.max():.2f}%")

print(f"Loaded {len(qber)} rounds from {FILENAME}\n")
print("Summary:")
describe("Secure (no eavesdropper)", clean)
describe("Attacked (eavesdropper)", attacked)

if len(attacked):
    det = np.mean(attacked > THRESHOLD) * 100
    print(f"\n  Detection rate:   {det:.1f}% of attacked rounds flagged (QBER > {THRESHOLD:.0f}%)")
if len(clean):
    fa = np.mean(clean > THRESHOLD) * 100
    print(f"  False-alarm rate: {fa:.1f}% of secure rounds flagged")

# ---- plots ----
import matplotlib.pyplot as plt

# 1) QBER over time, coloured by condition
plt.figure(figsize=(8, 4))
if len(clean):
    plt.scatter(rounds[eaves == 0], qber[eaves == 0], s=12, color="#2a9d8f", label="secure")
if len(attacked):
    plt.scatter(rounds[eaves == 1], qber[eaves == 1], s=12, color="#e76f51", label="attacked")
plt.axhline(THRESHOLD, color="k", linestyle="--", label=f"threshold ({THRESHOLD:.0f}%)")
plt.xlabel("round"); plt.ylabel("QBER (%)")
plt.title("Measured QBER per round")
plt.legend(); plt.tight_layout()
plt.savefig("qber_over_time.png", dpi=150)

# 2) histograms of the two conditions
edges = np.linspace(0, 50, 26)
plt.figure(figsize=(8, 4))
if len(clean):
    plt.hist(clean, bins=edges, alpha=0.6, color="#2a9d8f", label="secure")
if len(attacked):
    plt.hist(attacked, bins=edges, alpha=0.6, color="#e76f51", label="attacked")
plt.axvline(THRESHOLD, color="k", linestyle="--", label=f"threshold ({THRESHOLD:.0f}%)")
plt.xlabel("QBER (%)"); plt.ylabel("number of rounds")
plt.title("Measured QBER distribution")
plt.legend(); plt.tight_layout()
plt.savefig("qber_histogram.png", dpi=150)

print("\nSaved qber_over_time.png and qber_histogram.png")
plt.show()
