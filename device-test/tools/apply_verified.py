#!/usr/bin/env python3
"""Raise ledger status to `verified` for symbols in passing A/B cases.

Usage: apply_verified.py [--dry-run] [--veto] [--require-summary]
                         [--backup] [--root DIR]
                         [--wave15-tiers PATH|none]
                         results.jsonl [date]

Only symbols listed in a case with status=pass are raised; notes get
"device A/B pass <date> SM-A5560 case <group>/<case> (device-test)"
appended once. Existing verified rows are left alone (never
downgraded). Default date is today; give it explicitly at a
checkpoint so notes match the run date.

Wave15 evidence tiers (batch22, from
proposals/batch21/wave15-rw-strengthen.md): when the raising case
named in the note is a group=wave15 case listed in
proposals/batch21/wave15-tiers.csv (case,mangled,tier,pattern;
tier L|S|S+), the note also gets "; wave15 tier=<tier> (batch21)".
This is a label only -- every tier, L included, is raised exactly
as before; nothing is held back. The tier is matched on BOTH case
and mangled name: a wave15 case absent from the CSV, or whose CSV
mangled differs from the claimed symbol, raises without a tier and
prints a WARNING (never a guessed/misapplied label). Already-
verified rows are not retro-labelled. --wave15-tiers PATH overrides
the CSV (a missing/malformed explicit file aborts, exit 2, nothing
written; a missing default file only warns and raises unlabelled);
--wave15-tiers none disables labelling.

Hardening (batch20, from proposals/batch10/apply-verified-audit.md
and proposals/batch19/next-queue.md item 4):

- --dry-run: full validation + report, overrides file untouched.
- Pass-vs-fail veto report: a symbol that passes in one case but
  fails/crashes/times out in another case of the same file is
  reported as VETO-CANDIDATE (exact claim match, or name-only match
  between a bare and a qualified claim of the same mangled name).
  Reporting only by default -- the coordinator decides. With --veto
  such claims are not raised at all. An already-verified symbol that
  now fails is reported too, but never auto-downgraded.
- Summary validation: a {"summary": "DONE cases=.. pass=.. ..."}
  line, when present, must be the last record, appear once, and its
  cases/pass/fail/crash/timeout/checks/failures counts must match
  the case records in the file exactly. No summary = partial file:
  applied with a WARNING (partial results are legitimate), unless
  --require-summary makes it an error.
- Fail closed: malformed JSON, unknown record/status, a pass case
  whose detail contradicts the loader rule (checks>0, failures==0),
  a fatal record, summary mismatch, or an empty file abort the whole
  file with exit 2 and NO write. Per-symbol claim problems (bare
  duplicate name, qualified claim matching !=1 ledger row, unknown
  symbol, unique symbol without an override row) are REFUSED /
  UNRESOLVED per symbol; the rest still applies. Writes are atomic
  (temp file + rename in the same directory) and happen only when a
  row actually changes; --backup first copies the overrides file to
  status-overrides.csv.bak.
- Exit codes: 0 clean; 2 invalid input, nothing written; 3 applied
  (or dry-run) but REFUSED/UNRESOLVED/VETO-CANDIDATE lines need a
  coordinator decision. The RUN-PLAN checkpoint loop has no set -e,
  so exit 3 does not stop later files; it makes the log grep-able.

Duplicate-name ledger rows (jpeg _ZL pairs, __cxx_global_array_dtor
family) are claimed address-qualified as "mangled@0xADDR" (see
gen_includes.py). Such a claim raises/creates ONLY the override row
whose mangled key is exactly "mangled@0xADDR" (address normalized to
ledger format 0x%X); the bare-name override row shared by the other
TU bodies is never touched. tools/generate_ledger.py looks up the
qualified key before the bare name, so a qualified raise propagates
into ledger/functions-arm64.csv on regen (verified batch10 audit);
the sibling duplicate rows stay at their bare status.
"""
import argparse
import csv
import datetime
import json
import os
import pathlib
import re
import shutil
import sys
import tempfile
from collections import Counter, defaultdict

QUALIFIED = re.compile(r"^(.+)@(0[xX][0-9a-fA-F]+)$")
SUMMARY = re.compile(
    r"^DONE cases=(\d+) pass=(\d+) fail=(\d+) crash=(\d+) "
    r"timeout=(\d+) checks=(\d+) failures=(\d+)$")
STATUSES = ("pass", "fail", "crash", "timeout")
WAVE15_TIERS = ("L", "S", "S+")
DEFAULT_WAVE15_TIERS = (pathlib.Path(__file__).resolve().parent.parent
                        / "proposals/batch21/wave15-tiers.csv")


class InputError(Exception):
    """Invalid input file: abort, write nothing, exit 2."""


def canonical(sym):
    """Normalize a claim: qualified addresses to 0x%X, bare as-is."""
    m = QUALIFIED.match(sym)
    return f"{m.group(1)}@0x{int(m.group(2), 16):X}" if m else sym


def name_part(sym):
    m = QUALIFIED.match(sym)
    return m.group(1) if m else sym


def _is_int(v):
    return isinstance(v, int) and not isinstance(v, bool)


def parse_results(path):
    """Return (cases, summary|None, warnings). Raise InputError.

    cases: list of dicts group/case/status/symbols/detail.
    """
    try:
        lines = pathlib.Path(path).read_text().splitlines()
    except OSError as e:
        raise InputError(f"cannot read results file {path}: {e}")
    cases, summary, warnings = [], None, []
    seen_labels = Counter()
    records = 0
    for lineno, line in enumerate(lines, 1):
        if not line.strip():
            continue
        records += 1
        try:
            rec = json.loads(line)
        except json.JSONDecodeError as e:
            raise InputError(f"line {lineno}: invalid JSON ({e.msg}); "
                             "truncated pull? drop only a truncated "
                             "final line, never edit case lines")
        if not isinstance(rec, dict):
            raise InputError(f"line {lineno}: record is not a JSON object")
        if summary is not None:
            raise InputError(f"line {lineno}: record after summary; "
                             "concatenated files must be applied "
                             "one file per run")
        if "fatal" in rec:
            raise InputError(f"line {lineno}: fatal record "
                             f"{rec['fatal']!r}; not a valid run")
        if "summary" in rec:
            m = SUMMARY.match(rec["summary"]) \
                if isinstance(rec["summary"], str) else None
            if not m:
                raise InputError(f"line {lineno}: unparseable summary "
                                 f"{rec['summary']!r}")
            keys = ("cases", "pass", "fail", "crash", "timeout",
                    "checks", "failures")
            summary = dict(zip(keys, (int(x) for x in m.groups())))
            continue
        if "loaded" in rec:
            continue
        if "status" not in rec:
            raise InputError(f"line {lineno}: unknown record "
                             f"(keys {sorted(rec)}); refusing to guess")
        status = rec["status"]
        if status not in STATUSES:
            raise InputError(f"line {lineno}: unknown status "
                             f"{status!r} (want one of {STATUSES})")
        group, case = rec.get("group"), rec.get("case")
        if not (isinstance(group, str) and group
                and isinstance(case, str) and case):
            raise InputError(f"line {lineno}: case record without "
                             "non-empty group/case strings")
        symbols = rec.get("symbols")
        if not (isinstance(symbols, list)
                and all(isinstance(s, str) and s for s in symbols)):
            raise InputError(f"line {lineno} {group}/{case}: symbols "
                             "must be a list of non-empty strings")
        detail = rec.get("detail")
        if status in ("pass", "fail"):
            # Loader rule (loader.cpp runOne): pass iff checks>0 and
            # failures==0. A record contradicting it is not loader
            # output; do not raise anything from this file.
            if not (isinstance(detail, dict)
                    and _is_int(detail.get("checks"))
                    and _is_int(detail.get("failures"))):
                raise InputError(
                    f"line {lineno} {group}/{case}: {status} record "
                    "without integer detail.checks/failures")
            if status == "pass" and not (detail["checks"] > 0
                                         and detail["failures"] == 0):
                raise InputError(
                    f"line {lineno} {group}/{case}: status=pass but "
                    f"checks={detail['checks']} "
                    f"failures={detail['failures']}")
            if status == "fail" and detail["checks"] > 0 \
                    and detail["failures"] == 0:
                raise InputError(
                    f"line {lineno} {group}/{case}: status=fail but "
                    f"checks={detail['checks']} failures=0")
        seen_labels[f"{group}/{case}"] += 1
        cases.append({"group": group, "case": case, "status": status,
                      "symbols": symbols,
                      "detail": detail if isinstance(detail, dict)
                      else {}})
    if records == 0:
        raise InputError("empty results file")
    if not cases:
        raise InputError("no case records in results file")
    for label, n in sorted(seen_labels.items()):
        if n > 1:
            warnings.append(f"duplicate case label {label} x{n} "
                            "(rerun in one file?)")
    if summary is not None:
        counted = Counter(c["status"] for c in cases)
        # Loader adds checks/failures only for pass/fail outcomes;
        # crash/timeout details are {} and contribute nothing.
        actual = {
            "cases": len(cases),
            "pass": counted["pass"], "fail": counted["fail"],
            "crash": counted["crash"], "timeout": counted["timeout"],
            "checks": sum(c["detail"]["checks"] for c in cases
                          if c["status"] in ("pass", "fail")),
            "failures": sum(c["detail"]["failures"] for c in cases
                            if c["status"] in ("pass", "fail")),
        }
        if actual != summary:
            diff = ", ".join(f"{k}: summary={summary[k]} "
                             f"file={actual[k]}"
                             for k in summary
                             if summary[k] != actual[k])
            raise InputError(f"summary mismatch ({diff}); file is "
                             "truncated, concatenated, or edited -- "
                             "nothing applied")
    return cases, summary, warnings


def read_csv(path, required):
    try:
        with open(path, newline="") as f:
            reader = csv.DictReader(f)
            if reader.fieldnames is None or \
                    not set(required) <= set(reader.fieldnames):
                raise InputError(f"{path}: missing columns {required} "
                                 f"(have {reader.fieldnames})")
            return list(reader)
    except OSError as e:
        raise InputError(f"cannot read {path}: {e}")


def load_wave15_tiers(arg):
    """Return ({case: (mangled, tier)}, warnings).

    arg None = default CSV beside this script's proposals tree;
    "none" disables labelling; anything else is an explicit path.
    A malformed CSV (bad columns, unknown tier, duplicate case,
    empty field) is an InputError: a corrupt tier table must not
    silently mislabel or drop labels. Only a missing DEFAULT file
    degrades to warn-and-raise-unlabelled, so a copied script still
    applies results; an explicitly named missing file aborts.
    """
    if arg == "none":
        return {}, []
    explicit = arg is not None
    path = pathlib.Path(arg) if explicit else DEFAULT_WAVE15_TIERS
    if not path.is_file():
        if explicit:
            raise InputError(f"wave15 tiers file {path} not found")
        return {}, [f"wave15 tiers file {path} missing; wave15 "
                    "raises will carry no tier label"]
    tiers = {}
    for row in read_csv(path, ("case", "mangled", "tier")):
        case, mangled, tier = row["case"], row["mangled"], row["tier"]
        if not (case and mangled):
            raise InputError(f"{path}: tier row with empty "
                             f"case/mangled {row!r}")
        if tier not in WAVE15_TIERS:
            raise InputError(f"{path}: case {case} tier {tier!r} "
                             f"not one of {WAVE15_TIERS}")
        if case in tiers:
            raise InputError(f"{path}: duplicate tier row for "
                             f"case {case}")
        tiers[case] = (mangled, tier)
    return tiers, []


def main(argv=None):
    ap = argparse.ArgumentParser(
        description="Raise verified status from device A/B results.")
    ap.add_argument("results", help="results.jsonl from one loader run")
    ap.add_argument("date", nargs="?",
                    default=datetime.date.today().isoformat(),
                    help="YYYY-MM-DD for notes (default: today)")
    ap.add_argument("--dry-run", action="store_true",
                    help="validate and report only; write nothing")
    ap.add_argument("--veto", action="store_true",
                    help="do not raise pass-vs-fail conflicted symbols "
                         "(default: report VETO-CANDIDATE only)")
    ap.add_argument("--require-summary", action="store_true",
                    help="reject a partial file without a summary line")
    ap.add_argument("--backup", action="store_true",
                    help="copy overrides to .bak before writing")
    ap.add_argument("--root", type=pathlib.Path,
                    default=pathlib.Path(__file__).resolve().parents[2],
                    help="repo root holding ledger/ (default: this "
                         "script's repo; for synthetic fixtures)")
    ap.add_argument("--wave15-tiers", metavar="PATH|none",
                    default=None,
                    help="wave15 tier CSV for notes labelling "
                         "(default: proposals/batch21/"
                         "wave15-tiers.csv; 'none' disables)")
    args = ap.parse_args(argv)

    try:
        datetime.date.fromisoformat(args.date)
    except ValueError:
        print(f"ERROR: date {args.date!r} is not YYYY-MM-DD",
              file=sys.stderr)
        return 2

    try:
        cases, summary, warnings = parse_results(args.results)
        if summary is None:
            if args.require_summary:
                raise InputError("no summary line (partial file) and "
                                 "--require-summary given")
            warnings.append("no summary line: partial file, applying "
                            "the case records present")
        wave15_tiers, tier_warnings = load_wave15_tiers(
            args.wave15_tiers)
        warnings.extend(tier_warnings)
        ledger = read_csv(args.root / "ledger/functions-arm64.csv",
                          ("mangled", "address_arm64"))
        overrides_path = args.root / "ledger/status-overrides.csv"
        rows = read_csv(overrides_path, ("mangled", "status", "notes"))
    except InputError as e:
        print(f"ERROR: {e}", file=sys.stderr)
        return 2
    for w in warnings:
        print(f"WARNING {w}")

    ledger_counts = Counter(r["mangled"] for r in ledger)
    ledger_rows = Counter()
    for r in ledger:
        try:
            ledger_rows[(r["mangled"],
                         int(r["address_arm64"], 16))] += 1
        except (TypeError, ValueError):
            print(f"ERROR: ledger row {r['mangled']!r} has bad "
                  f"address_arm64 {r['address_arm64']!r}",
                  file=sys.stderr)
            return 2
    by_key = defaultdict(list)
    for row in rows:
        by_key[row["mangled"]].append(row)

    # Per-symbol pass vs non-pass evidence within this file.
    passing = {}              # canonical -> (group, case, label) of
                              # first passing case (the raising case
                              # named in notes; tier keys off it)
    pass_cases = defaultdict(list)
    nonpass = defaultdict(list)   # canonical -> ["fail:group/case"]
    for c in cases:
        label = f"{c['group']}/{c['case']}"
        for sym in c["symbols"]:
            key = canonical(sym)
            if c["status"] == "pass":
                passing.setdefault(key, (c["group"], c["case"], label))
                if label not in pass_cases[key]:
                    pass_cases[key].append(label)
            else:
                entry = f"{c['status']}:{label}"
                if entry not in nonpass[key]:
                    nonpass[key].append(entry)
    nonpass_by_name = defaultdict(list)  # mangled name -> canonicals
    for key in nonpass:
        nonpass_by_name[name_part(key)].append(key)

    def conflicts(key):
        """(exact entries, name-only entries) against a passing key."""
        exact = list(nonpass.get(key, []))
        name_only = [f"{e} (as {other})"
                     for other in nonpass_by_name.get(name_part(key), [])
                     if other != key
                     for e in nonpass[other]]
        return exact, name_only

    veto_candidates = 0
    vetoed = set()
    for key in sorted(passing):
        exact, name_only = conflicts(key)
        if not (exact or name_only):
            continue
        veto_candidates += 1
        already = any(r["status"] == "verified"
                      for r in by_key.get(key, []))
        if args.veto and not already:
            vetoed.add(key)
            action = "vetoed, not raised"
        elif already:
            action = "already verified, left as-is (no auto-downgrade)"
        else:
            action = "reported only, still raised (use --veto to block)"
        print(f"VETO-CANDIDATE {key} "
              f"pass={','.join(pass_cases[key])} "
              f"nonpass={','.join(exact + name_only)} action={action}")
    # Already-verified symbols failing now, with no pass in this file.
    for key in sorted(nonpass):
        if key in passing:
            continue
        if any(r["status"] == "verified" for r in by_key.get(key, [])):
            veto_candidates += 1
            print(f"VETO-CANDIDATE {key} pass=- "
                  f"nonpass={','.join(nonpass[key])} "
                  "action=already verified, left as-is "
                  "(no auto-downgrade)")

    # Resolve claims to override keys, refusing anything ambiguous.
    claims = {}  # override key -> (group, case, label)
    refused = unresolved = 0
    for key, prov in passing.items():
        if key in vetoed:
            continue
        case = prov[2]
        m = QUALIFIED.match(key)
        if m:
            name, addr = m.group(1), int(m.group(2), 16)
            n = ledger_rows.get((name, addr), 0)
            if n != 1:
                refused += 1
                print(f"REFUSED qualified claim {key} from {case}: "
                      f"(mangled,address) matches {n} ledger rows")
                continue
            claims.setdefault(key, prov)
        elif ledger_counts.get(key, 0) > 1:
            refused += 1
            print(f"REFUSED bare claim {key} from {case}: name "
                  f"duplicated in ledger x{ledger_counts[key]}; "
                  "claim mangled@0xADDR")
        elif ledger_counts.get(key, 0) == 0:
            refused += 1
            print(f"REFUSED bare claim {key} from {case}: not in "
                  "ledger (unknown symbol)")
        elif key not in by_key:
            unresolved += 1
            print(f"UNRESOLVED bare claim {key} from {case}: in "
                  "ledger but no status-overrides row; not created "
                  "here, coordinator to check")
        else:
            claims.setdefault(key, prov)

    def wave15_tier(key, prov):
        """Tier label for a raise, or None. Label only: the caller
        raises identically either way (L is NOT held back). Matched
        on the raising case AND its CSV mangled, so a stale CSV can
        never stick another symbol's tier on this row."""
        group, case, _label = prov
        if group != "wave15" or not wave15_tiers:
            return None
        entry = wave15_tiers.get(case)
        if entry is None:
            print(f"WARNING wave15 case {case} raising {key} has "
                  "no row in wave15-tiers.csv; raised without "
                  "tier label")
            return None
        if entry[0] != name_part(key):
            print(f"WARNING wave15 case {case} tiers.csv mangled "
                  f"{entry[0]} != claimed {name_part(key)}; raised "
                  "without tier label")
            return None
        return entry[1]

    raised = already_verified = 0
    tier_counts = Counter()
    for key, prov in claims.items():
        case = prov[2]
        targets = by_key.get(key)
        if targets and all(r["status"] == "verified"
                           for r in targets):
            # Left alone, and not retro-labelled with a tier.
            already_verified += 1
            continue
        tier = wave15_tier(key, prov)
        if tier:
            tier_counts[tier] += 1
        note = (f"device A/B pass {args.date} SM-A5560 case {case} "
                "(device-test)")
        if tier:
            note += f"; wave15 tier={tier} (batch21)"
        tier_tag = f" tier={tier}" if tier else ""
        if not targets:
            # Only qualified claims reach here without a row (bare
            # no-row claims were UNRESOLVED above): create exactly
            # the qualified row, never a bare duplicate-family row.
            row = {"mangled": key, "status": "verified", "notes": note}
            rows.append(row)
            by_key[key] = [row]
            raised += 1
            print(f"{'DRY-RUN would raise' if args.dry_run else 'RAISED'} "
                  f"{key} case {case}{tier_tag} "
                  "(new qualified override row)")
            continue
        if len(targets) > 1:
            print(f"WARNING duplicate override key {key} "
                  f"x{len(targets)}; all rows raised together")
        for row in targets:
            if row["status"] != "verified":
                row["status"] = "verified"
                row["notes"] = (row["notes"].rstrip("; ") + "; " + note) \
                    if row["notes"] else note
                raised += 1
        print(f"{'DRY-RUN would raise' if args.dry_run else 'RAISED'} "
              f"{key} case {case}{tier_tag}")

    if raised and not args.dry_run:
        if args.backup:
            backup = overrides_path.with_suffix(".csv.bak")
            shutil.copy2(overrides_path, backup)
            print(f"BACKUP {backup}")
        fd, tmp = tempfile.mkstemp(dir=overrides_path.parent,
                                   prefix=".status-overrides.",
                                   suffix=".tmp")
        try:
            with os.fdopen(fd, "w", newline="") as f:
                w = csv.DictWriter(
                    f, fieldnames=["mangled", "status", "notes"])
                w.writeheader()
                w.writerows(rows)
                f.flush()
                os.fsync(f.fileno())
            os.replace(tmp, overrides_path)
        except BaseException:
            try:
                os.unlink(tmp)
            except OSError:
                pass
            raise

    total_verified = sum(1 for r in rows if r["status"] == "verified")
    print(f"passing symbols={len(passing)} claims={len(claims)} "
          f"raised={raised} verified_total={total_verified} "
          f"already_verified={already_verified} refused={refused} "
          f"unresolved={unresolved} "
          f"veto_candidates={veto_candidates} vetoed={len(vetoed)} "
          f"wave15_tier_L={tier_counts['L']} "
          f"wave15_tier_S={tier_counts['S']} "
          f"wave15_tier_Splus={tier_counts['S+']} "
          f"dry_run={1 if args.dry_run else 0}")
    return 3 if (refused or unresolved or veto_candidates) else 0


if __name__ == "__main__":
    sys.exit(main())
