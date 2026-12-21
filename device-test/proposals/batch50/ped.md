# Batch50 — ped frontier (ped_wave13 fail 73 + crash 47)

HEAD `1e15657`, verified 15.271/18.265. Basis jsonl
`~/workspace/gtasa-results/2026-12-21-batch49/ped_wave13.jsonl`:
**390 pass / 73 fail / 47 crash, 510 case**, 103 simbol
tanpa pass. File diubah hanya ped:
`device-test/native/tests/test_wave13.cpp`,
`source/game/Peds/PedType.h`, dan file ini.
Tidak commit/push/perangkat/file bersama. Disasm dari lib
lokal di `device-test/build/lib/arm64-v8a/` (offset simbol
cocok ledger; bukan target terkunci, target tidak diubah).
Tidak ada klaim verified; verified hanya dari rerun A/B
integrator sesudah regen `cases.inc`.

## Klaster TERAMATI

- Mode 1–3: 390/390 pass. Mode ≥4: **0 pass** — 73 fail +
  47 crash semuanya mode 4/5/6. Batch48 446 pass, jadi ini
  regresi fixture, bukan 103 simbol rusak.
- 72/73 fail identik: `[aux][head@13312]` diff @8
  `orig=52 rev=80`, 4 failures = 1/iter, termasuk guard
  no-op (placer, `CPedGroups::Process`, `GetGrpDMName`
  indeks 0, `PitchForSlope` band no-op). Satu-satunya fail
  lain: manager `BroadcastArrival` z251 padding pair.
- 47 crash `_q` mode 6: clothes/file/DB 22, ped
  ctor/dtor/ProcessControl 11, IK 4, decision loader 3,
  PedType 3, attractor/group/debug/Flush 4.

## Akar difix (TERAMATI kecuali ditandai)

1. **`vd[3] |= 3` merusak lane pointer** (akar 72 fail +
   `FindAtomicFromNameCB` crash): mode-4 enrich menulis
   "privateFlags" ke byte 3 dari `vd[0]`, padahal lane itu
   pointer nama `aux+0x700` untuk callback `v` lain.
   Pointer bergeser +0x03000000, `classify()` gagal
   mengenali range fixture, heap-head compare membaca
   memori apa pun di aux+48MB (`R` vs `P`). Di batch48
   alamat itu tak terpetakan dan ter-mask same-arena;
   pergeseran layout batch49 mengeksposnya (INFERENSI
   soal layout, TERAMATI soal korupsi lane). Fix:
   `vd[0]` tetap pointer nama; hanya
   `RecurseFrameChildrenToCloneCB` (data = frame) yang
   dapat header frame di sana.
2. **Typo Flush belum terfix**: literal masih
   `_ZN11CPedTaskPair5FlushEv`, mangling asli `_ZN12...`.
   Header batch49 mengklaim fix, kode tidak berubah;
   seeding pair-shaped self tak pernah jalan, q229 crash.
   Literal diperbaiki.
3. **Bug source nyata `CPedType` cookie**: orig
   `Initialise` `new[]` 0x288 = cookie(32)+32×0x14 dan
   `Shutdown` membebaskan ptr−8 (disasm
   0x5C0294/0x5C077C); rev `CAcquaintance` trivially
   destructible sehingga rev alokasi 0x280 tanpa cookie
   dan membebaskan ptr. Fixture heap+8 memuaskan orig,
   abort di rev (q232 sig6). Fix source: dtor inline
   user-declared `~CAcquaintance` di `PedType.h`.
   Bukti host: objek hasil compile `Initialise` kini
   `mov $0x288` + cookie `0x20`, persis orig. Fixture
   juga memisah heap: `ms_apPedTypes` +8 cookie 32,
   `ms_apPedStats` +0 (trivial kedua sisi, `Initialise`
   0x8BC tanpa cookie TERAMATI).
4. **`BroadcastArrival` sig6 = pure virtual**: `GetType`
   slot 0 pure di vtable base `CPedAttractor`
   (`__cxa_pure_virtual` abort). Manager arrival di
   fixture generic-vtable jalan (z251). Mode 7 memakai
   generic vtable untuk self attractor, dan men-seed
   pair entries fixture manager =1 agar `SetTaskForPed`
   update di tempat, bukan salinan stack pair berpadding
   tak terinisialisasi (z251 diff @26 `orig=89 rev=00`).
5. **`CPedGroup::Process` wanted null**:
   `ProcessIgnorePlayerGroup` deref
   `FindPlayerWanted(-1)+0x1E`; lane wanted
   `Players[0]+0x08` nol. Mode 7 men-seed-nya
   (`aux+0x1000`, byte flags bersih).
6. **Offset node-name rev tak pernah ter-seed**: storage
   rev adalah TU static tak tereksport; seed61 menulis
   storage orig di sisi rev lewat fallback glob, jadi rev
   `GetFrameNodeName` mengembalikan null dan `strcasecmp`
   crash di Blend/CopyGeometry/StoreBoneArray. Mode ≥6
   kini men-decode pasangan adrp/ldr di rev
   `GetFrameNodeName` untuk menemukan word offset-nya
   dan men-seed 0xB0 di sana.
7. **`RpGeometryUnlock` rebuild mesh**: Lock menghancurkan
   mesh header nol lalu mengosongkan lane-nya; Unlock
   membangun ulang mesh dari segitiga fixture. Mode 7
   menolkan `numTriangles` agar rebuild kosong.

## Varian mode 7 `_r` + pensiun veto

- 47 case crash `_q` → `_r` mode 7 (superset mode 6:
  seed di atas + desc clothes key 0, arg asli
  `ConstructGeometryAndSkinArrays`, `TryClothes`
  `"-"/"-"/"torso"`, `RequestGeometry` 0/0, decision
  loader arg 0, torso IK di dalam limit).
- z251 manager `BroadcastArrival` → r251 mode 7.
- **Pensiun veto: 17 case mode-4 `_y` dihapus** — tiap
  simbol mempertahankan `_z` mode 5 yang lebih kuat
  (`_z` pass di batch48; `_y` hanya risiko veto duplikat).
- Total **493 case** (510−17): 48 `_r`, 17 `_q` fail
  mode 6 (diharapkan pass sesudah fix vd, BELUM
  TERBUKTI), 38 `_z`, sisanya base/`_v`/`_x` pass.
- Klaster yang mungkin tetap crash di `_r`
  (diskriminator, bukan klaim): file/texture-DB/streaming
  (`CClothes` Init/Load/Rebuild*, `TryClothes`,
  `SetFatStat`/`SetMuscleStat`, `CPedType`
  Initialise/LoadPedData, decision loader,
  `LoadCdDirectory`, `RequestGeometry`,
  `ConstructTextures`, `CreateSkinnedClump`,
  `ConstructPedModel`), ctor/dtor/`ProcessControl`
  subkelas ped, IK `PointGun*`/`RotateTorso*`,
  `CloneAtomicToFrameCB`/`PreInstanceClump`,
  `SetRenderStates`. Akar klaster itu BELUM TERBUKTI;
  tidak ada state file/DB palsu yang dikarang.

## Rerun + cek

- Regen `cases.inc`, run `ped_wave13` penuh (493 case).
  Fokus: 17 `_q` + 38 `_z` (regresi vd), r229 Flush,
  r232 Shutdown, r246/r251 BroadcastArrival, r283
  PedGroup::Process, r297/r298 clone/find atomic,
  r317/r318/r326/r343 geometry, r205–r208 IK.
- Compile-check TERAMATI bersih (host clang++ 23
  `/usr/lib/llvm-23/bin/clang++`, `-O2 -std=c++17 -fPIC
  -fsyntax-only` untuk `test_wave13.cpp` dan
  `PedType.cpp`, exit 0; sysroot Android tidak ada di VM
  ini sehingga target aarch64-android tidak bisa dicek
  lokal).
- Cek mekanis: 493 `DT_TEST`, 48 `_r`, 17 `_q`, 0 `_y`,
  tanpa nama case duplikat, simbol case cocok entri
  `kEntries` (351 entri, 0 mismatch).
- Diff slice ini hanya 3 file ped di atas; perubahan
  worker lain di tree tidak disentuh.
