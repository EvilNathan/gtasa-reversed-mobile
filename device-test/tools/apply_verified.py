#!/usr/bin/env python3
"""Raise ledger status to `verified` for symbols in passing A/B cases.

Usage: apply_verified.py results.jsonl [date]
Only symbols listed in a case with status=pass are raised; notes get
"device A/B pass <date> SM-A5560 case <group>/<case> (device-test)"
appended once. Existing verified rows are left alone.
"""
import csv, json, pathlib, sys

ROOT = pathlib.Path(__file__).resolve().parents[2]
results = [json.loads(l) for l in open(sys.argv[1]) if l.strip()]
date = sys.argv[2] if len(sys.argv) > 2 else "2026-12-17"

passing = {}  # mangled -> case label (first passing case wins)
for r in results:
    if r.get("status") == "pass":
        for s in r.get("symbols") or []:
            passing.setdefault(s, f"{r['group']}/{r['case']}")

path = ROOT / "ledger/status-overrides.csv"
rows = list(csv.DictReader(open(path)))
raised = 0
for row in rows:
    sym = row["mangled"]
    if sym in passing and row["status"] != "verified":
        row["status"] = "verified"
        note = f"device A/B pass {date} SM-A5560 case {passing[sym]} (device-test)"
        row["notes"] = (row["notes"].rstrip("; ") + "; " + note) if row["notes"] else note
        raised += 1

with open(path, "w", newline="") as f:
    w = csv.DictWriter(f, fieldnames=["mangled", "status", "notes"])
    w.writeheader()
    w.writerows(rows)

total_verified = sum(1 for r in rows if r["status"] == "verified")
print(f"passing symbols={len(passing)} raised={raised} verified_total={total_verified}")
