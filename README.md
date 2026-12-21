<div align="center">

# gtasa-reversed-mobile

**GTA: San Andreas (Android), reversed function by function.**

The mobile counterpart of [gta-reversed](https://github.com/gta-reversed/gta-reversed)
(GTA:SA 1.0 US on PC): every function in `libGTASA.so` read from the
disassembly/DWARF, rewritten in modern C++, and replaceable at runtime
through a hook registry — until the result can stand on its own without
the original library.

[![Reversed](https://img.shields.io/badge/reversed-18%2C265%2F18%2C265%20%C2%B7%20100%25-00E676?style=flat-square)](docs/PROGRESS.md)
[![Game](https://img.shields.io/badge/game-16%2C157%2F16%2C157-00E676?style=flat-square)](docs/PROGRESS.md)
[![Library](https://img.shields.io/badge/library%2FCRT-2%2C108%2F2%2C108-00E676?style=flat-square)](docs/PROGRESS.md)
[![Verified](https://img.shields.io/badge/verified%20on%20device-14%2C952%2F18%2C265-orange?style=flat-square)](docs/PROGRESS.md)
[![Target](https://img.shields.io/badge/target-libGTASA.so%20arm64--v8a-blue?style=flat-square)](docs/TARGET.md)

<img src="docs/assets/progress.svg" alt="Reverse progress: 100% — 18,265 of 18,265 functions reversed" width="860">

</div>

## Status

**Reversing is complete; on-device verification is the remaining work.**

| Scope | Reversed | Total | Progress |
|---|---:|---:|---:|
| Game | 16,157 | 16,157 | **100.00%** |
| Library / CRT | 2,108 | 2,108 | **100.00%** |
| **Total** | **18,265** | **18,265** | **100.00%** |
| Verified on device | 15,546 | 18,265 | 85.11% |

- `reversed` = rewritten from the target binary's disassembly/DWARF,
  original quirks preserved, host-tested, arm64 compile-checked.
- `verified` = additionally A/B-tested on a real device against the
  original. Started 2026-12-17 with the standalone differential-test APK
  in [device-test/](device-test/README.md): 98 cases, 757k checks,
  15,546 functions verified so far; the rest is honestly still `reversed`
  (see [device-test/RESULTS.md](device-test/RESULTS.md)).
- Full generated breakdown: [docs/PROGRESS.md](docs/PROGRESS.md) ·
  every function: [ledger/functions-arm64.csv](ledger/functions-arm64.csv)

## What's inside

- **`source/game/`** — the reversed game: Tasks, RenderWare, Core/Math,
  HUD/UI, Platform/Input, Events, Ped, World/Streaming, Audio, Vehicle,
  FX, Animation, Models, Collision, Weapons, Scripting, Camera, and more
  (22 subsystems, 1,087 classes).
- **`source/` library chunks** — the embedded libraries reversed too:
  libpng 1.6.34, OpenAL Soft, mpg123, jpeg, OSWrapper, nv libs, zlib, …
- **`source/hook/`** — hook registry with per-function toggles, an arm64
  inline-hook backend, and target verification (SHA-256 of the locked
  build) so replacements only ever run against the right binary.
- **`ledger/`** — one row per function symbol: address, class, subsystem,
  status (`unmapped` → `wrapper-known`/`hooked-in-samptest` → `reversed`
  → `verified`), and notes. Statuses are only ever raised by hand, with
  evidence.
- **`tools/`** — ledger generator, on-device selftest (bitwise A/B of
  original vs. reversed), and the progress-dashboard generator.
- **`tests/`** — host tests, no device needed.

## Target

One locked build only — offsets are meaningless across builds:

- `libGTASA.so`, arm64-v8a
- Locked SHA-256 `12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11`
  (see [docs/TARGET.md](docs/TARGET.md); the armeabi-v7a build is a later phase)

> Note: the final waves were reversed against a copy hashing to
> `ab39a4ce…073355`. Updating the locked target is still an open decision —
> [docs/PROGRESS.md](docs/PROGRESS.md) records which hash the ledger used.

## How it works

1. Pick a class from the ledger (leaf subsystems first).
2. Read the original from the disassembly/DWARF of the target build.
   gta-reversed (PC) and plugin-sdk are logic/name references only —
   never address or layout sources; those differ on mobile.
3. Rewrite it in modern C++, pinning struct size/offsets with
   `static_assert` (`VALIDATE_SIZE` / `VALIDATE_OFFSET`).
4. Register it in the hook registry; toggle it on device and A/B test
   against the original.
5. Only then mark it `verified` in the ledger, with the evidence noted.

Details: [workflow](docs/WORKFLOW.md) ·
[architecture](docs/ARCHITECTURE.md) · [roadmap](docs/ROADMAP.md) ·
[harness](docs/HARNESS.md)

## Building

Host tests (no device needed):

```sh
cmake -S . -B build-host && cmake --build build-host
./build-host/test_foundation
```

Regenerating the ledger and progress dashboard (needs your own copy of
the target library):

```sh
python3 tools/generate_ledger.py --lib /path/to/libGTASA.so \
    --samptest /path/to/samptest   # optional cross-reference
python3 tools/generate_progress_svg.py
```

## Legal

This repository contains no game assets and no copy of `libGTASA.so`.
You must own the original game. The reversed code here is a
clean-room-style reimplementation written from analysing a binary you
own, for interoperability and preservation research.
