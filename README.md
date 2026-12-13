# gtasa-reversed-mobile

Reimplementation of GTA: San Andreas (Android) — the mobile counterpart
of [gta-reversed](https://github.com/gta-reversed/gta-reversed), which
does the same for GTA:SA 1.0 US on PC.

The goal is to reverse `libGTASA.so` function by function, rewrite each
function in modern C++, and replace the original at runtime through a
hook registry — verifying on device that behaviour stays identical.
Long term, when enough of the game is reversed, the result should stand
on its own without the original library.

## Status

Foundation phase. The ledger of every function in the target build is
generated and cross-referenced against the samptest SAMP client, which
already wraps/hooks hundreds of original functions.

- **18,265** function symbols in the ledger (**16,157** game scope,
  2,108 library/CRT), across **1,087** classes
- **404** functions already known as wrappers in samptest,
  **139** already hooked there
- **2** functions reversed here so far (`CVector::Normalise`,
  `CVector::NormaliseAndMag`), host-tested, device A/B pending

See [docs/PROGRESS.md](docs/PROGRESS.md) for the generated breakdown and
[ledger/functions-arm64.csv](ledger/functions-arm64.csv) for every row.

## Target

One locked build only — offsets are meaningless across builds:

- `libGTASA.so`, arm64-v8a
- SHA-256 `12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11`

Details in [docs/TARGET.md](docs/TARGET.md). The armeabi-v7a build is a
later phase.

## How it works

1. Pick a class from the ledger (leaf subsystems first: Core/Math,
   Animation, Collision, Models, ...).
2. Read the original from the disassembly/DWARF of the target build,
   using gta-reversed (PC) and plugin-sdk as logic references — never
   as address/layout sources, those differ on mobile.
3. Rewrite it in `source/game/...`, pinning struct size/offsets with
   `static_assert`.
4. Register it in the hook registry; toggle it on device and A/B test
   against the original.
5. Only then mark it `verified` in the ledger, with the evidence noted.

Full workflow: [docs/WORKFLOW.md](docs/WORKFLOW.md).
Architecture: [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md).
Roadmap: [docs/ROADMAP.md](docs/ROADMAP.md).

## Building the foundation

Host tests (no device needed):

```sh
cmake -S . -B build-host && cmake --build build-host
./build-host/test_foundation
```

Regenerating the ledger (needs your own copy of the target library):

```sh
python3 tools/generate_ledger.py --lib /path/to/libGTASA.so \
    --samptest /path/to/samptest   # optional cross-reference
```

## Legal

This repository contains no game assets and no copy of `libGTASA.so`.
You must own the original game. Reversed code here is a clean-room-style
reimplementation written from analysing a binary you own, for
interoperability and preservation research.
