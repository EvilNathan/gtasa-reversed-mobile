#!/usr/bin/env python3
"""Raise ledger status to `verified` for symbols in passing A/B cases.

Usage: apply_verified.py results.jsonl [date]
Only symbols listed in a case with status=pass are raised; notes get
"device A/B pass <date> SM-A5560 case <group>/<case> (device-test)"
appended once. Existing verified rows are left alone.

Duplicate-name ledger rows (jpeg _ZL pairs, __cxx_global_array_dtor
family) are claimed address-qualified as "mangled@0xADDR" (see
gen_includes.py). Such a claim raises/creates ONLY the override row
whose mangled key is exactly "mangled@0xADDR" (address normalized to
ledger format 0x%X); the bare-name override row shared by the other
TU bodies is never touched. A bare claim naming a mangled name that
is duplicated in the ledger is refused (fail closed), as is a
qualified claim whose (mangled, address) is not exactly one ledger
row. NOTE: tools/generate_ledger.py must learn the same key
(look up f"{name}@0x{addr:X}" before the bare name) for a qualified
raise to propagate into ledger/functions-arm64.csv; until then the
qualified override row is inert there (row stays `reversed`, never
falsely verified) but is the auditable record of the device pass.
"""
import csv, json, pathlib, re, sys
from collections import Counter

ROOT = pathlib.Path(__file__).resolve().parents[2]
results = [json.loads(l) for l in open(sys.argv[1]) if l.strip()]
date = sys.argv[2] if len(sys.argv) > 2 else "2026-12-17"

passing = {}  # claim string -> case label (first passing case wins)
for r in results:
    if r.get("status") == "pass":
        for s in r.get("symbols") or []:
            passing.setdefault(s, f"{r['group']}/{r['case']}")

ledger = list(csv.DictReader(open(ROOT / "ledger/functions-arm64.csv")))
ledger_counts = Counter(r["mangled"] for r in ledger)
ledger_rows = Counter((r["mangled"], int(r["address_arm64"], 16))
                      for r in ledger)
QUALIFIED = re.compile(r"^(.+)@(0[xX][0-9a-fA-F]+)$")

# Resolve claims to override keys, refusing anything ambiguous.
claims = {}  # override key -> case label
for sym, case in passing.items():
    m = QUALIFIED.match(sym)
    if m:
        name, addr = m.group(1), int(m.group(2), 16)
        if ledger_rows.get((name, addr), 0) != 1:
            print(f"REFUSED qualified claim {sym} from {case}: "
                  f"(mangled,address) matches "
                  f"{ledger_rows.get((name, addr), 0)} ledger rows")
            continue
        claims.setdefault(f"{name}@0x{addr:X}", case)
    elif ledger_counts.get(sym, 0) > 1:
        print(f"REFUSED bare claim {sym} from {case}: name duplicated "
              f"in ledger x{ledger_counts[sym]}; claim mangled@0xADDR")
    else:
        claims.setdefault(sym, case)

path = ROOT / "ledger/status-overrides.csv"
rows = list(csv.DictReader(open(path)))
by_key = {}
for row in rows:
    by_key.setdefault(row["mangled"], []).append(row)

raised = 0
for key, case in claims.items():
    note = f"device A/B pass {date} SM-A5560 case {case} (device-test)"
    targets = by_key.get(key)
    if not targets:
        # Only qualified claims may create a row: the bare-name row
        # for a duplicate family must never be created/raised here,
        # and a bare claim with no override row has nothing to raise.
        if QUALIFIED.match(key):
            row = {"mangled": key, "status": "verified", "notes": note}
            rows.append(row)
            by_key[key] = [row]
            raised += 1
        continue
    for row in targets:
        if row["status"] != "verified":
            row["status"] = "verified"
            row["notes"] = (row["notes"].rstrip("; ") + "; " + note) \
                if row["notes"] else note
            raised += 1

with open(path, "w", newline="") as f:
    w = csv.DictWriter(f, fieldnames=["mangled", "status", "notes"])
    w.writeheader()
    w.writerows(rows)

total_verified = sum(1 for r in rows if r["status"] == "verified")
print(f"passing symbols={len(passing)} claims={len(claims)} "
      f"raised={raised} verified_total={total_verified}")
