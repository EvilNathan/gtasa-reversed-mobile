# Batch58 ped proposal (mode 15, variant `_d`)

Frontier at HEAD `6a89b52`: batch57 `ped_wave13` 482/493 pass,
11 crash, 0 timeout; verified 15566/18265. This slice moves only
the 11 crash cases from `_c` mode 14 to `_d` mode 15
(16, 17, 21, 22, 52, 53, 271, 272, 301, 312, 325). Passing `_b`
mode-13 cases, `_w344` mode 11, and passing `_u` mode-10 cases are
unchanged. No new glob entries (167 entries, snapshot 0x13D00 of
0x14000 budget, capacity 192).

Method: local qemu-aarch64 manual-loader reproduction of the exact
DT_TEST cases against the batch57 build libraries, iterated per
crash PC/stack. Qemu is local evidence only, **not** device
verification. No verified claim.

## Files changed (this slice only)

- `device-test/native/tests/test_wave13.cpp` — mode-15 adapter
  seeds/fixtures below, header rewritten with roots.
- `source/game/Peds/Ped.cpp` — one real source fix (item 3).
- `device-test/proposals/batch58/ped.md` — this file.

No shared files, CMake, `cases.inc`, ledger, PROGRESS, README, or
RESULTS touched. No commit/push/device run.

## Roots and fixes

1. **Ped ctor x6** (civilian/cop/emergency C1/C2) — TERAMATI:
   `RwMatrixMultiply` branches through
   `*(engine + matrixModule.globalsOffset + 0x10)`; only
   vectorModule's offset (orig+0x89A970) was seeded (mode 10), the
   matrix one (orig+0x89A870) stayed 0, so multFn read `eng+0x10`
   = 0 and `blr 0`. Mode 15 seeds matrixModule offset 0x340 with a
   real matrix-multiply fake at `eng+0x350`.
   Cop ctor downstream — TERAMATI: weapon types 28/31 had modelId
   0 (mode 14 seeded only types 0/3/22), so `AddWeaponModel(0)`
   aliased the fixture ped clump as the weapon clump and
   `RemoveWeaponModel` RemoveRef'd a pattern lane. Mode 15 sets
   every `aWeaponInfo` model/model2 to -1. Frame visibility slot
   (+0xF0) holds the model fixture; frame dirty link
   (+0x10/+0x18) self-linked.
2. **ProcessControl x2** — TERAMATI: `PlayFootSteps` derefs
   `GetFirstAssociation(clump)+0x44` unchecked;
   `RpAnimBlendClumpIsInitialized` needs clumpData+0x10 numBones
   (fixture 0), so mode 15 sets 19. `ManageTasks` then called
   recording-task vtable slot 9 as `ProcessPed`; the shared fake
   slot is `fakeSetSubTask`, which wrote the ped into the subtask
   lane. Mode 15 plants a task-vtable copy with slot 9 =
   `fakeGeneric` (returns false).
3. **Real source bug, `Ped.cpp` `CPed::SetMoveAnim`** — TERAMATI
   disasm: orig 0x596CD4 compares `(pedState & ~1)` with 0x36 =
   `PED_DIE`; rev compared `PED_DEAD` (55), unreachable after
   masking bit 0. With fixture pedState 55, orig returns early and
   rev changed association `m_fBlendDelta` (aux diff @4790,
   orig=00 rev=80). Fixed to `PED_DIE` with comment. Qemu still
   shows the diff because its libdtrev is the batch57 build
   without this fix — INFERENSI kuat it disappears after rebuild;
   BELUM TERBUKTI until device A/B rerun.
4. **PreInstanceClump** — TERAMATI: `RpClumpDestroy` frees atomic
   repEntry (+0x28), which the old fixture left as atomic+0x20
   (lFrame self-link seed); `RwResourcesFreeResEntry` wrote
   through the bounding-sphere lane. Mode 15 sets repEntry null,
   lFrame (+0x10/+0x18) self-linked, sync (+0x20) identity, for
   the fixture atomic and cutscene fat/ripped atomics.
5. **ConstructTextures** — TERAMATI: registered/loaded list data
   (`aux+0x12C0`/`0x1240`) and the `"player"` string
   (`aux+0x12E0`) alias the mode-10 association fixture
   (`aux+0x1280`, 0x80 bytes) and are memset away in enrich, so
   `GetDatabase`/`Register`/`GetTexture` scanned a null db.
   Mode 15 moves list data + name to objBuf tail
   (0x11400/0x11440/0x11480) and re-points the db name there.
6. **RebuildCutscenePlayer** — TERAMATI chain:
   - CdStream state null (`gpReadInfo` orig+0x8EAA18, queue,
     `gNumChannels`, `cdSemaphore`; CdStreamInit never runs).
     Mode 15 seeds 2 channels + queue in objBuf tail and
     semaphores/mutexes via each side's own OS layer.
   - No CdStream worker thread in the harness, so a queued read
     left channel size != 0 and `CdStreamSync` blocked. Mode 15
     GOT-patches `OS_SemaphorePost` in both DSOs (plain and
     `rev_` PLT names — the rev patch initially missed, qemu
     futex wait TERAMATI): posting cdSemaphore completes that
     side's channels instantly, then forwards to the real post.
   - Txd pool seed wrote pool fields into the `ms_pTxdPool`
     pointer slot itself, so the pool aliased the TxdDef and
     dict resolution read the clumpData sentinel. Mode 15 seeds
     a real pool object (`objBuf+0x11680`, storage `aux+0x11A0`,
     flags `objBuf+0x11600`, size 16, freeIndex 1).
   - `textureModule` globalsOffset (orig+0x89A760) unseeded, so
     `RwTexDictionaryCreate` inserted its instance link into
     `eng+0`. Mode 15 seeds offset 0x380 + RwTextureGlobals at
     `eng+0x380`.
   - `gCdImageNames` empty BSS: `ConvertBufferToObject` does
     `strchr(name,'\\')+1` unchecked (pointer 1). Mode 15 seeds
     all 32 entries `"texdb\player.img"`.
   - Orig `RequestGeometry` leaves posn/size uninitialised on a
     `FindItem` miss (disasm 0x541B50: stack slots never zeroed;
     rev zeroes them — a rev deviation, not changed here), so
     the empty PLAYER.IMG directory made `RequestFile` take
     stack residue (-1/-1 in qemu) as cdPosn/cdSize and the
     streaming convert parsed a 0xFFFFF800-byte zero buffer
     (`RwStreamFindChunk` walking past the buffer end). Mode 15
     writes real PLAYER.IMG directory entries for
     torso/head/hands/legs/feet.dff (posn 0, size 1 sector),
     shares the streaming buffer with channel 1 (it takes the
     first request; its buffer was null), and seeds chunk
     headers (clump 0x10 + struct 1 with bad version) so
     `RpClumpStreamRead` returns null and
     `ConvertBufferToObject` takes its clean fail path
     (RemoveModel + re-request, bounded by LoadAll attempts).
   - Engine uppercase dispatch `eng+0x230` was zero
     (`GetModelCDName` branches through it; orig single-deref,
     rev double-deref via eng[0] table). Mode 15 seeds a real
     uppercase fake at both `eng+0x230` and
     `objBuf+0x8000+0x230`.
   - `gPlayerImageDir`/`directoryBuffer` orig TU statics
     (0xC3EC50/0xC3F170) do not resolve by name; `po` aliased rev
     storage, so orig `LoadCdDirectory` wrote its own directory
     while seed/snapshot read the rev one (glob diff once both
     sides complete). Mode 15 seeds/snapshots the real orig
     statics directly.
   - Freelist ring enlarged 256 -> 1024 blocks of 0x400.

Qemu-only artifacts found and fixed in the runner (not repo):
weak-import `toupper`/`strcat` unresolved in the static runner
(orig `GetUppercaseKey` hashed length-only, fixture texture
names became `bandanaskull_torso` etc.; rev `OS_FileOpen`
`strlen(strcat(...))` null). On device both resolve to real
libc, so no adapter change was needed for those.

## Qemu results (batch57 libs, mode 15 adapter)

- c16/c17/c21/c22/c52/c53: DONE checks=300 failures=0 near=68
- c271/c272: DONE checks=228 failures=8 near=12, aux diff @4790
  orig=00 rev=80 — explained by item 3, libdtrev predates fix
- c301: DONE checks=224 failures=0 near=0
- c312: DONE checks=220 failures=0 near=0
- c325: DONE checks=220 failures=0 near=0
- control w344: DONE checks=220 failures=0 near=4

Mechanical checks: 493 DT_TEST cases, no duplicates; exactly 11
`_d` cases (16,17,21,22,52,53,271,272,301,312,325); no `_c` ped
cases remain; 9 `_b` cases and `_w344` present; globs 167,
0x13D00/0x14000. Compile checks pass: `test_wave13.cpp` object
and `source/game/Peds/Ped.cpp` object with NDK clang++
(`-Isource` for Ped.cpp; one pre-existing warning).

## Risks / BELUM TERBUKTI

- Everything above is qemu + disasm evidence. Device A/B rerun
  is still the verified gate; ProcessControl aux diff must be
  rechecked after libdtrev rebuild with the Ped.cpp fix.
- Orig `RequestGeometry` uninitialised posn/size on directory
  miss is now deterministic only because the fixture directory
  hits. If a future desc names a model outside the five seeded
  DFF entries, orig takes stack residue again (rev zeroes).
- The streaming-buffer chunk-header seed makes
  `ConvertBufferToObject` fail cleanly rather than load a real
  clump; `BlendGeometry`/`StoreBoneArray` then run on the
  fixture clump. That is fixture shaping, not proof of the real
  DFF load path.
- GOT-patched `OS_SemaphorePost` completes CdStream reads
  instantly with whatever is already in the streaming buffer;
  no real image bytes are read. Same caveat as above.
- Freelist ring 1024: retained from iteration; the specific
  claim that the cutscene path keeps >256 freelist objects live
  was not independently proven.

## Integrator rerun

Regen `cases.inc`, rebuild libdtrev/APK (must include the
Ped.cpp `PED_DIE` fix), install, run `ped_wave13` full 493.
Focus: the 11 `_d` cases; regression controls: 9 `_b` mode-13
cases, `_w344` mode 11, 8 `_u` mode-10 cases
(205-208, 317, 318, 323, 341). Update ledger/RESULTS/PROGRESS
only from the device result. No verified claim from this slice.
