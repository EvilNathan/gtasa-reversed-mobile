#!/usr/bin/env python3
"""Coverage report: ledger x results.jsonl -> per-subsystem evidence levels.
Usage: coverage.py results.jsonl [ledger.csv]"""
import csv, json, pathlib, sys
from collections import Counter, defaultdict

ROOT = pathlib.Path(__file__).resolve().parents[2]
results = [json.loads(l) for l in open(sys.argv[1]) if l.strip()]
ledger_path = sys.argv[2] if len(sys.argv) > 2 else ROOT / "ledger/functions-arm64.csv"
ledger = {r["mangled"]: r for r in csv.DictReader(open(ledger_path))}

verified, failed, crashed = set(), set(), set()
for r in results:
    syms = r.get("symbols") or []
    if r.get("status") == "pass":
        verified.update(syms)
    elif r.get("status") == "fail":
        failed.update(syms)
    elif r.get("status") in ("crash", "timeout"):
        crashed.update(syms)
failed -= verified
crashed -= verified | failed

by_sub = defaultdict(Counter)
for mangled, row in ledger.items():
    sub = row["subsystem"]
    by_sub[sub]["total"] += 1
    if mangled in verified: by_sub[sub]["ab_pass"] += 1
    elif mangled in failed: by_sub[sub]["ab_fail"] += 1
    elif mangled in crashed: by_sub[sub]["ab_crash"] += 1

print(f"{'subsystem':24} {'total':>6} {'A/B pass':>9} {'A/B fail':>9} {'crash':>6} {'structural only':>15}")
tot = Counter()
for sub in sorted(by_sub, key=lambda s: -by_sub[s]["total"]):
    c = by_sub[sub]
    structural = c["total"] - c["ab_pass"] - c["ab_fail"] - c["ab_crash"]
    print(f"{sub:24} {c['total']:6} {c['ab_pass']:9} {c['ab_fail']:9} {c['ab_crash']:6} {structural:15}")
    tot.update(c)
print(f"{'TOTAL':24} {tot['total']:6} {tot['ab_pass']:9} {tot['ab_fail']:9} {tot['ab_crash']:6} "
      f"{tot['total']-tot['ab_pass']-tot['ab_fail']-tot['ab_crash']:15}")
print(f"\nA/B-verified symbols: {len(verified & set(ledger))} "
      f"({len(verified & set(ledger)) / max(len(ledger),1) * 100:.2f}% of ledger)")
unknown = verified - set(ledger)
if unknown:
    print(f"WARNING {len(unknown)} passing symbols not in ledger: {sorted(unknown)[:5]}")
