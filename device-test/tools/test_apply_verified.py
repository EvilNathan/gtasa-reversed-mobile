#!/usr/bin/env python3
"""Synthetic-fixture tests for apply_verified.py (batch25).

Focus: multi-file aggregation / cross-file veto (batch24 queue S2),
with single-file CLI compatibility checks in the batch20 fixture
pattern (mini ledger, --root to a temp fixture, real ledger never
touched). Run: python3 device-test/tools/test_apply_verified.py
"""
import hashlib
import json
import pathlib
import subprocess
import sys
import tempfile
import unittest

SCRIPT = pathlib.Path(__file__).resolve().parent / "apply_verified.py"
DATE = "2026-12-19"

LEDGER = """mangled,address_arm64
symA,0x1000
symB,0x2000
symC,0x3000
dup,0x5000
dup,0x6000
symNoOverride,0x7000
symVerified,0x8000
symWave,0x9000
"""
OVERRIDES = """mangled,status,notes
symA,reversed,
symB,reversed,
symC,reversed,
dup,reversed,
symVerified,verified,device A/B pass 2026-12-17 SM-A5560 case g/old (device-test)
symWave,reversed,
"""


def case(group, name, status, symbols):
    detail = {}
    if status == "pass":
        detail = {"checks": 3, "failures": 0}
    elif status == "fail":
        detail = {"checks": 3, "failures": 1}
    return {"group": group, "case": name, "status": status,
            "symbols": symbols, "detail": detail}


class ApplyVerifiedTest(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.root = pathlib.Path(self.tmp.name)
        (self.root / "ledger").mkdir()
        (self.root / "ledger/functions-arm64.csv").write_text(LEDGER)
        self.overrides = self.root / "ledger/status-overrides.csv"
        self.overrides.write_text(OVERRIDES)

    def tearDown(self):
        self.tmp.cleanup()

    def write_results(self, name, cases, summary=True):
        path = self.root / name
        lines = [json.dumps(c) for c in cases]
        if summary:
            n = {s: sum(1 for c in cases if c["status"] == s)
                 for s in ("pass", "fail", "crash", "timeout")}
            checks = sum(c["detail"].get("checks", 0) for c in cases
                         if c["status"] in ("pass", "fail"))
            failures = sum(c["detail"].get("failures", 0) for c in cases
                           if c["status"] in ("pass", "fail"))
            lines.append(json.dumps({"summary":
                f"DONE cases={len(cases)} pass={n['pass']} "
                f"fail={n['fail']} crash={n['crash']} "
                f"timeout={n['timeout']} checks={checks} "
                f"failures={failures}"}))
        path.write_text("\n".join(lines) + "\n")
        return str(path)

    def run_apply(self, *args):
        return subprocess.run(
            [sys.executable, str(SCRIPT), "--root", str(self.root),
             "--wave15-tiers", "none", *args],
            capture_output=True, text=True)

    def digest(self):
        return hashlib.sha256(self.overrides.read_bytes()).hexdigest()

    def rows(self):
        out = {}
        for line in self.overrides.read_text().splitlines()[1:]:
            mangled, status, notes = line.split(",", 2)
            out[mangled] = (status, notes)
        return out

    # --- single-file compatibility (batch20 CLI) ---

    def test_single_file_positional_date_unchanged(self):
        f1 = self.write_results("a.jsonl", [case("g", "a", "pass", ["symA"])])
        r = self.run_apply(f1, DATE)
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        self.assertIn("RAISED symA case g/a\n", r.stdout)
        self.assertNotIn("FILE f1", r.stdout)
        self.assertNotIn("files=", r.stdout)
        self.assertEqual(self.rows()["symA"], (
            "verified",
            f"device A/B pass {DATE} SM-A5560 case g/a (device-test)"))

    def test_single_file_bad_date_still_exit2(self):
        f1 = self.write_results("a.jsonl", [case("g", "a", "pass", ["symA"])])
        before = self.digest()
        r = self.run_apply(f1, "2026-99-99")
        self.assertEqual(r.returncode, 2)
        self.assertIn("is not YYYY-MM-DD", r.stderr)
        self.assertEqual(self.digest(), before)

    # --- cross-file veto ---

    def test_cross_file_veto_combined_dry_run(self):
        f1 = self.write_results("a.jsonl", [
            case("g", "a", "pass", ["symA", "symB"])])
        f2 = self.write_results("b.jsonl", [
            case("h", "b", "fail", ["symA"])])
        before = self.digest()
        r = self.run_apply("--dry-run", f1, f2, DATE)
        self.assertEqual(r.returncode, 3, r.stdout + r.stderr)
        self.assertIn(f"FILE f1 {f1} cases=1 pass=1", r.stdout)
        self.assertIn(f"FILE f2 {f2} cases=1 pass=0 fail=1", r.stdout)
        self.assertIn(
            "VETO-CANDIDATE symA pass=f1:g/a nonpass=fail:f2:h/b "
            "action=reported only, still raised", r.stdout)
        self.assertIn("DRY-RUN would raise symA case f1:g/a", r.stdout)
        self.assertIn("DRY-RUN would raise symB case f1:g/a", r.stdout)
        self.assertIn("veto_candidates=1 vetoed=0", r.stdout)
        self.assertIn("dry_run=1 files=2", r.stdout)
        self.assertEqual(self.digest(), before)

    def test_cross_file_veto_blocks_only_conflicted(self):
        f1 = self.write_results("a.jsonl", [
            case("g", "a", "pass", ["symA", "symB"])])
        f2 = self.write_results("b.jsonl", [
            case("h", "b", "crash", ["symA"])])
        r = self.run_apply("--veto", f1, f2, DATE)
        self.assertEqual(r.returncode, 3, r.stdout + r.stderr)
        self.assertIn("nonpass=crash:f2:h/b action=vetoed, not raised",
                      r.stdout)
        self.assertIn("vetoed=1", r.stdout)
        rows = self.rows()
        self.assertEqual(rows["symA"][0], "reversed")
        # Ledger note keeps the plain group/case, no f1: prefix.
        self.assertEqual(rows["symB"], (
            "verified",
            f"device A/B pass {DATE} SM-A5560 case g/a (device-test)"))

    def test_fail_file_first_still_vetoes(self):
        # Pooling happens before any apply, so argument order of the
        # conflicting evidence does not matter.
        f1 = self.write_results("a.jsonl", [
            case("h", "b", "timeout", ["symA"])])
        f2 = self.write_results("b.jsonl", [
            case("g", "a", "pass", ["symA", "symB"])])
        r = self.run_apply("--veto", f1, f2, DATE)
        self.assertEqual(r.returncode, 3, r.stdout + r.stderr)
        self.assertIn("pass=f2:g/a nonpass=timeout:f1:h/b", r.stdout)
        self.assertEqual(self.rows()["symA"][0], "reversed")
        self.assertEqual(self.rows()["symB"][0], "verified")

    def test_name_only_conflict_across_files(self):
        f1 = self.write_results("a.jsonl", [
            case("g", "a", "pass", ["dup@0x5000"])])
        f2 = self.write_results("b.jsonl", [
            case("h", "b", "fail", ["dup"])])
        r = self.run_apply("--veto", f1, f2, DATE)
        self.assertEqual(r.returncode, 3, r.stdout + r.stderr)
        self.assertIn(
            "VETO-CANDIDATE dup@0x5000 pass=f1:g/a "
            "nonpass=fail:f2:h/b (as dup)", r.stdout)
        self.assertNotIn("dup@0x5000", self.rows())

    def test_already_verified_failing_in_other_file(self):
        f1 = self.write_results("a.jsonl", [
            case("g", "a", "pass", ["symB"])])
        f2 = self.write_results("b.jsonl", [
            case("h", "b", "crash", ["symVerified"])])
        r = self.run_apply("--veto", f1, f2, DATE)
        self.assertEqual(r.returncode, 3, r.stdout + r.stderr)
        self.assertIn(
            "VETO-CANDIDATE symVerified pass=- nonpass=crash:f2:h/b "
            "action=already verified, left as-is", r.stdout)
        self.assertEqual(self.rows()["symVerified"][0], "verified")
        self.assertEqual(self.rows()["symB"][0], "verified")

    def test_duplicate_case_label_across_files_warns_and_vetoes(self):
        f1 = self.write_results("a.jsonl", [
            case("g", "a", "pass", ["symA"])])
        f2 = self.write_results("b.jsonl", [
            case("g", "a", "fail", ["symA"])])
        r = self.run_apply("--veto", f1, f2, DATE)
        self.assertEqual(r.returncode, 3, r.stdout + r.stderr)
        self.assertIn("WARNING duplicate case label g/a in files f1,f2",
                      r.stdout)
        self.assertIn("pass=f1:g/a nonpass=fail:f2:g/a", r.stdout)
        self.assertEqual(self.rows()["symA"][0], "reversed")

    # --- fail closed over the aggregate ---

    def test_invalid_second_file_aborts_everything(self):
        f1 = self.write_results("a.jsonl", [
            case("g", "a", "pass", ["symA"])])
        f2 = self.write_results("b.jsonl", [
            case("h", "b", "pass", ["symB"])])
        # Corrupt f2's summary counts.
        text = pathlib.Path(f2).read_text().replace("pass=1", "pass=2")
        pathlib.Path(f2).write_text(text)
        before = self.digest()
        r = self.run_apply(f1, f2, DATE)
        self.assertEqual(r.returncode, 2, r.stdout + r.stderr)
        self.assertIn(f"ERROR: {f2}: summary mismatch", r.stderr)
        self.assertEqual(self.digest(), before)
        self.assertEqual(self.rows()["symA"][0], "reversed")

    def test_malformed_second_file_aborts_everything(self):
        f1 = self.write_results("a.jsonl", [
            case("g", "a", "pass", ["symA"])])
        bad = self.root / "b.jsonl"
        bad.write_text('{"group": "h", "case": "b", "status": "pass",')
        before = self.digest()
        r = self.run_apply(f1, str(bad), DATE)
        self.assertEqual(r.returncode, 2, r.stdout + r.stderr)
        self.assertIn(f"ERROR: {bad}: line 1: invalid JSON", r.stderr)
        self.assertEqual(self.digest(), before)

    def test_require_summary_applies_per_file(self):
        f1 = self.write_results("a.jsonl", [
            case("g", "a", "pass", ["symA"])])
        f2 = self.write_results("b.jsonl", [
            case("h", "b", "pass", ["symB"])], summary=False)
        before = self.digest()
        r = self.run_apply("--require-summary", f1, f2, DATE)
        self.assertEqual(r.returncode, 2, r.stdout + r.stderr)
        self.assertIn(f"ERROR: {f2}: no summary line", r.stderr)
        self.assertEqual(self.digest(), before)
        # Without the flag the partial file applies, warning names it.
        r = self.run_apply(f1, f2, DATE)
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        self.assertIn(f"WARNING {f2}: no summary line", r.stdout)
        self.assertEqual(self.rows()["symB"][0], "verified")

    def test_same_file_twice_refused(self):
        f1 = self.write_results("a.jsonl", [
            case("g", "a", "pass", ["symA"])])
        before = self.digest()
        for args in [(f1, f1, DATE),
                     (f1, str(self.root / "./a.jsonl"), DATE)]:
            r = self.run_apply(*args)
            self.assertEqual(r.returncode, 2, r.stdout + r.stderr)
            self.assertIn("given twice", r.stderr)
            self.assertEqual(self.digest(), before)

    # --- CLI shape ---

    def test_date_flag_with_multiple_files(self):
        f1 = self.write_results("a.jsonl", [
            case("g", "a", "pass", ["symA"])])
        f2 = self.write_results("b.jsonl", [
            case("h", "b", "pass", ["symB"])])
        r = self.run_apply("--date", DATE, f1, f2)
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        self.assertIn(f"pass {DATE} ", self.rows()["symA"][1])
        self.assertIn("files=2", r.stdout)

    def test_refused_label_qualified_in_multi_mode(self):
        f1 = self.write_results("a.jsonl", [
            case("g", "a", "pass", ["symB"])])
        f2 = self.write_results("b.jsonl", [
            case("h", "b", "pass", ["dup", "symNoOverride"])])
        r = self.run_apply(f1, f2, DATE)
        self.assertEqual(r.returncode, 3, r.stdout + r.stderr)
        self.assertIn("REFUSED bare claim dup from f2:h/b", r.stdout)
        self.assertIn("UNRESOLVED bare claim symNoOverride from f2:h/b",
                      r.stdout)
        self.assertEqual(self.rows()["symB"][0], "verified")

    def test_wave15_tier_still_labels_in_multi_mode(self):
        tiers = self.root / "tiers.csv"
        tiers.write_text("case,mangled,tier,pattern\n"
                         "rw15_x,symWave,L,fixture\n")
        f1 = self.write_results("a.jsonl", [
            case("wave15", "rw15_x", "pass", ["symWave"])])
        f2 = self.write_results("b.jsonl", [
            case("h", "b", "pass", ["symB"])])
        r = subprocess.run(
            [sys.executable, str(SCRIPT), "--root", str(self.root),
             "--wave15-tiers", str(tiers), f1, f2, DATE],
            capture_output=True, text=True)
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        self.assertIn("RAISED symWave case f1:wave15/rw15_x tier=L",
                      r.stdout)
        self.assertTrue(self.rows()["symWave"][1].endswith(
            "; wave15 tier=L (batch21)"))

    def test_multi_rerun_idempotent(self):
        f1 = self.write_results("a.jsonl", [
            case("g", "a", "pass", ["symA"])])
        f2 = self.write_results("b.jsonl", [
            case("h", "b", "pass", ["symB"])])
        r = self.run_apply(f1, f2, DATE)
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        after_first = self.overrides.read_bytes()
        r = self.run_apply(f1, f2, DATE)
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        self.assertIn("raised=0", r.stdout)
        self.assertIn("already_verified=2", r.stdout)
        self.assertEqual(self.overrides.read_bytes(), after_first)


if __name__ == "__main__":
    unittest.main(verbosity=2)
