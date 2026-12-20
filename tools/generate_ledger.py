#!/usr/bin/env python3
"""Generate the function ledger for gtasa-reversed-mobile.

Inputs (never committed to this repo):
  --lib       path to the target libGTASA.so (arm64-v8a, unstripped)
  --samptest  path to a samptest checkout, used only to cross-reference
              which original functions are already wrapped/hooked there

Output:
  ledger/functions-arm64.csv  one row per function symbol in the target
  docs/PROGRESS.md            summary counts generated from the ledger

Status taxonomy (see docs/WORKFLOW.md):
  unmapped            known only from the symbol table
  wrapper-known       samptest calls the original via a known offset
  hooked-in-samptest  samptest already inline-hooks/redirects it
  reversed            reimplemented here, not yet proven equivalent
  verified            reimplemented here and proven equivalent on device

This script never marks anything reversed/verified: those statuses are
set by hand in ledger/status-overrides.csv after real work + evidence.
"""
import argparse
import csv
import hashlib
import os
import re
import subprocess
import sys
from collections import Counter, defaultdict

LIBRARY_PREFIXES = (
    "_ZSt", "_ZNSt", "_ZNKSt", "_ZTISt", "_ZTVSt", "__gnu", "__cxa",
    "_ZN9__gnu_cxx", "_ZNK9__gnu_cxx", "j__", "_GLOBAL__", "__ThumbV7",
    "_ZN7android", "_ZN4__ndk1", "_ZNK4__ndk1",
)

SUBSYSTEM_RULES = [
    (r"^CTask", "Tasks"),
    (r"^CEvent", "Events"),
    (r"^Fx", "FX"),
    (r"^(Rw|Rp|Rt|_rw|_rp)", "RenderWare"),
    (r"^CAE", "Audio"),
    (r"^CAnim", "Animation"),
    (r"^(CCol|CCollision|CBounding)", "Collision"),
    (r"^C.*ModelInfo$|^CModel", "Models"),
    (r"^(CPed|CPlayerPed|CCopPed|CCivilianPed|CDummyPed|CEventPed)", "Ped"),
    (r"^(CVehicle|CAutomobile|CBike|CBoat|CHeli|CPlane|CTrain|CQuadBike|CBmx|CTrailer|CMonsterTruck)", "Vehicle"),
    (r"^(CWeapon|CBullet|CProjectile|CShot)", "Weapons"),
    (r"^(CRadar|CHud|CMenu|CFont|CSprite|CMessages|CText)", "HUD/UI"),
    (r"^(CCamera|CCam)", "Camera"),
    (r"^(CWorld|CRenderer|CStreaming|CFileLoader|CIpl|CZone|COcclusion|CWater|CWeather|CClock|CCorona|CShadows|CLights|CPointLight)", "World/Streaming"),
    (r"^(CScript|CTheScripts|CRunningScript)", "Scripting"),
    (r"^(CPath|CCarCtrl|CCarGenerator|CPopulation|CGangs|CWanted)", "AI/Population"),
    (r"^(CPhysical|CEntity|CObject|CDummyObject|CBuilding|CTreadable)", "Entity/Physics"),
    (r"^(CVector|CMatrix|CQuaternion|CGeneral|CMaths|CRect|CBox|CSphere|CPlane$)", "Core/Math"),
    (r"^(AND_|OS_|NVEvent|Touch|Keyboard|Mouse|CHID|CJoy)", "Platform/Input"),
    (r"^(MainMenu|Flow|Menu|Screen|Widget|Button|Slider)", "Mobile UI"),
]


def run(cmd, **kw):
    return subprocess.run(cmd, capture_output=True, text=True, **kw)


def sha256(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for chunk in iter(lambda: f.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()


def demangle(names):
    """Batch-demangle with c++filt; returns dict mangled -> demangled."""
    if not names:
        return {}
    proc = run(["c++filt"], input="\n".join(names))
    out = proc.stdout.splitlines()
    if len(out) != len(names):
        return {n: n for n in names}
    return dict(zip(names, out))


def read_symbols(lib):
    """Function symbols from the symtab: (addr, size, mangled)."""
    proc = run(["nm", "-S", "--defined-only", lib])
    syms = []
    for line in proc.stdout.splitlines():
        parts = line.split()
        if len(parts) != 4:
            continue
        addr, size, typ, name = parts
        if typ not in ("T", "t", "W", "w"):
            continue
        try:
            addr_i, size_i = int(addr, 16), int(size, 16)
        except ValueError:
            continue
        if size_i < 4:
            continue
        syms.append((addr_i, size_i, name))
    syms.sort()
    return syms


def dwarf_sources(lib, addrs):
    """addr2line batch: addr -> original source file (basename-ish path)."""
    if not addrs:
        return {}
    proc = run(["addr2line", "-e", lib], input="\n".join(hex(a) for a in addrs))
    lines = proc.stdout.splitlines()
    result = {}
    for addr, line in zip(addrs, lines):
        loc = line.strip()
        if not loc or loc.startswith("?"):
            continue
        path = loc.rsplit(":", 1)[0]
        # Normalise Windows build paths from the original build machine:
        # keep only the part after the AndNSight project dir, resolving ..
        path = path.replace("\\", "/")
        if "/Code/" in path:
            path = path.split("/Code/", 1)[1]
        elif "AndNSight/" in path:
            path = path.split("AndNSight/", 1)[1]
        parts = []
        for part in path.split("/"):
            if part == "..":
                if parts and parts[-1] != "..":
                    parts.pop()
                # leading .. (above project root) is dropped: the next
                # segment is the real source directory (Task/, Core/, ...)
            elif part not in ("", "."):
                parts.append(part)
        result[addr] = "/".join(parts)
    return result


def scan_samptest(root):
    """Offsets samptest calls directly + mangled names it hooks."""
    wrapper_offsets = {}   # arm64 offset -> samptest file (first seen)
    hooked_names = {}      # mangled -> samptest file
    if not root:
        return wrapper_offsets, hooked_names
    cpp_root = os.path.join(root, "app/src/main/cpp")
    call_re = re.compile(
        r"g_libGTASA\s*\+\s*\(VER_x32\s*\?\s*0x[0-9A-Fa-f]+(?:\s*\+\s*1)?\s*:\s*(0x[0-9A-Fa-f]+)\)"
    )
    hook_re = re.compile(r'(?:InlineHook|Redirect)\s*\(\s*"(_Z[^"]+)"')
    for dirpath, _dirs, files in os.walk(cpp_root):
        if "vendor" in dirpath.split(os.sep):
            continue
        for fn in files:
            if not fn.endswith((".cpp", ".h")):
                continue
            path = os.path.join(dirpath, fn)
            rel = os.path.relpath(path, root).replace("\\", "/")
            try:
                text = open(path, encoding="utf-8", errors="ignore").read()
            except OSError:
                continue
            for m in call_re.finditer(text):
                wrapper_offsets.setdefault(int(m.group(1), 16), rel)
            for m in hook_re.finditer(text):
                hooked_names.setdefault(m.group(1), rel)
    return wrapper_offsets, hooked_names


def class_of(demangled):
    m = re.match(r"^([A-Za-z_][\w]*)::", demangled)
    return m.group(1) if m else ""


SOURCE_DIR_SUBSYSTEM = {
    "Task": "Tasks", "Event": "Events", "EventHandler": "Events",
    "Animation": "Animation", "Audio": "Audio", "Collision": "Collision",
    "Control": "Platform/Input", "Core": "Core/Math", "Effects": "FX",
    "FrontEnd": "HUD/UI", "ModelInfo": "Models", "Objects": "Entity/Physics",
    "Peds": "Ped", "Renderer": "World/Streaming", "RwStuff": "RenderWare",
    "SaveLoad": "SaveLoad", "Vehicles": "Vehicle", "Weapons": "Weapons",
    "Clothes": "Ped", "Interiors": "World/Streaming", "Pipes": "RenderWare",
}

LIBRARY_PATH_MARKERS = ("lpng", "jpeg", "mpg123", "OSWrapper", "zlib", "libpng")


def subsystem_of(cls, demangled, source_file=""):
    if source_file:
        top = source_file.split("/")[0]
        if top in SOURCE_DIR_SUBSYSTEM:
            return SOURCE_DIR_SUBSYSTEM[top]
        if "RWMBR" in source_file:
            return "RenderWare"
    target = cls or demangled
    for pattern, name in SUBSYSTEM_RULES:
        if re.search(pattern, target):
            return name
    return "Game/Other"


def load_overrides(path):
    """Hand-set statuses: mangled,status,notes (reversed/verified only)."""
    overrides = {}
    if os.path.exists(path):
        with open(path, newline="", encoding="utf-8") as f:
            for row in csv.DictReader(f):
                if row.get("mangled"):
                    overrides[row["mangled"]] = (row["status"], row.get("notes", ""))
    return overrides


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--lib", required=True, help="path to arm64 libGTASA.so")
    ap.add_argument("--samptest", default="", help="path to samptest checkout")
    ap.add_argument("--repo", default=os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
    args = ap.parse_args()

    digest = sha256(args.lib)
    syms = read_symbols(args.lib)
    demangled = demangle([name for _a, _s, name in syms])
    sources = dwarf_sources(args.lib, [a for a, _s, _n in syms])
    wrapper_offsets, hooked_names = scan_samptest(args.samptest)
    overrides = load_overrides(os.path.join(args.repo, "ledger/status-overrides.csv"))

    rows = []
    for addr, size, name in syms:
        dem = demangled.get(name, name)
        src = sources.get(addr, "")
        scope = "library" if (
            name.startswith(LIBRARY_PREFIXES) or dem.startswith("std::")
            or any(m in src for m in LIBRARY_PATH_MARKERS)
        ) else "game"
        cls = class_of(dem)
        status, ref, notes = "unmapped", "", ""
        if addr in wrapper_offsets:
            status, ref = "wrapper-known", wrapper_offsets[addr]
        if name in hooked_names:
            status, ref = "hooked-in-samptest", hooked_names[name]
        qkey = f"{name}@0x{addr:X}"
        if qkey in overrides:
            status, notes = overrides[qkey]
        elif name in overrides:
            status, notes = overrides[name]
        rows.append({
            "address_arm64": f"0x{addr:X}",
            "size": size,
            "mangled": name,
            "demangled": dem,
            "class": cls,
            "subsystem": subsystem_of(cls, dem, src) if scope == "game" else "Library/CRT",
            "scope": scope,
            "status": status,
            "samptest_ref": ref,
            "source_file_dwarf": src,
            "notes": notes,
        })

    ledger_path = os.path.join(args.repo, "ledger/functions-arm64.csv")
    os.makedirs(os.path.dirname(ledger_path), exist_ok=True)
    with open(ledger_path, "w", newline="", encoding="utf-8") as f:
        writer = csv.DictWriter(f, fieldnames=list(rows[0].keys()))
        writer.writeheader()
        writer.writerows(rows)

    game = [r for r in rows if r["scope"] == "game"]
    library = [r for r in rows if r["scope"] != "game"]
    by_status = Counter(r["status"] for r in game)
    lib_status = Counter(r["status"] for r in library)
    by_sub = defaultdict(Counter)
    for r in game:
        by_sub[r["subsystem"]][r["status"]] += 1
    total_bytes = sum(r["size"] for r in game)
    done = by_status.get("reversed", 0) + by_status.get("verified", 0)
    lib_done = lib_status.get("reversed", 0) + lib_status.get("verified", 0)

    def bucket(src):
        if "zlib" in src: return "zlib"
        if "lpng" in src or "libpng" in src: return "libpng"
        if "jpeg" in src.lower(): return "jpeg"
        if "mpg123" in src.lower(): return "mpg123"
        if "/OAL/" in src: return "OpenAL Soft"
        if "war_media" in src: return "war_media"
        if "war_game_service" in src or "ANDGameService" in src: return "game service"
        if "nv_" in src: return "nv libs"
        if "OS_AND" in src: return "OSWrapper Android"
        if "OS_BASE" in src: return "OSWrapper base"
        if "OSWrapper" in src: return "OSWrapper other"
        return "global ctors / other"

    by_bucket = defaultdict(Counter)
    for r in library:
        by_bucket[bucket(r["source_file_dwarf"])][r["status"]] += 1

    lines = [
        "# Progress",
        "",
        "Generated by `tools/generate_ledger.py` — do not edit by hand.",
        "",
        f"- Target: `libGTASA.so` arm64-v8a, SHA-256 `{digest}`",
        f"- Function symbols in ledger: **{len(rows)}** "
        f"(game scope: **{len(game)}**, library/CRT: {len(rows) - len(game)})",
        f"- Game code size covered by symbols: **{total_bytes} bytes**",
        f"- Game reversed + verified: **{done} / {len(game)}** "
        f"({(100.0 * done / len(game)) if game else 0:.2f}%)",
        f"- Library/CRT reversed + verified: **{lib_done} / {len(library)}** "
        f"({(100.0 * lib_done / len(library)) if library else 0:.2f}%)",
        f"- Total reversed + verified: **{done + lib_done} / {len(rows)}** "
        f"({(100.0 * (done + lib_done) / len(rows)) if rows else 0:.2f}%)",
        "",
        "## By status (game scope)",
        "",
        "| Status | Functions |",
        "|---|---:|",
    ]
    for status in ("verified", "reversed", "hooked-in-samptest", "wrapper-known", "unmapped"):
        lines.append(f"| {status} | {by_status.get(status, 0)} |")
    lines += ["", "## By subsystem (game scope)", "",
              "| Subsystem | Total | Verified | Reversed | Hooked in samptest | Wrapper-known | Unmapped |",
              "|---|---:|---:|---:|---:|---:|---:|"]
    for sub in sorted(by_sub, key=lambda s: -sum(by_sub[s].values())):
        c = by_sub[sub]
        lines.append(
            f"| {sub} | {sum(c.values())} | {c.get('verified',0)} | {c.get('reversed',0)} "
            f"| {c.get('hooked-in-samptest',0)} | {c.get('wrapper-known',0)} | {c.get('unmapped',0)} |"
        )
    lines += ["", "## By status (library/CRT scope)", "",
              "| Status | Functions |", "|---|---:|"]
    for status in ("verified", "reversed", "hooked-in-samptest", "wrapper-known", "unmapped"):
        lines.append(f"| {status} | {lib_status.get(status, 0)} |")
    lines += ["", "## By library (library/CRT scope)", "",
              "| Library | Total | Verified | Reversed | Hooked in samptest | Wrapper-known | Unmapped |",
              "|---|---:|---:|---:|---:|---:|---:|"]
    for name in sorted(by_bucket, key=lambda b: -sum(by_bucket[b].values())):
        c = by_bucket[name]
        lines.append(
            f"| {name} | {sum(c.values())} | {c.get('verified',0)} | {c.get('reversed',0)} "
            f"| {c.get('hooked-in-samptest',0)} | {c.get('wrapper-known',0)} | {c.get('unmapped',0)} |"
        )
    lines.append("")
    with open(os.path.join(args.repo, "docs/PROGRESS.md"), "w", encoding="utf-8") as f:
        f.write("\n".join(lines))

    print(f"ledger: {ledger_path}")
    print(f"symbols={len(rows)} game={len(game)} sha256={digest}")
    print("status(game):", dict(by_status))
    print("status(library):", dict(lib_status))


if __name__ == "__main__":
    sys.exit(main())
