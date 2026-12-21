# Batch64 — SAVE (save_wave15)

Basis: HEAD `acce3f9`, rerun batch63
`gtasa-results/2026-12-22-batch63/save_wave15.jsonl`:
**345 pass / 7 fail / 5 crash, 357 case** (TERAMATI).
`_aa` hijau 7/8 (cloud x5, e69, e217); sisa crash
`_aa_e62` + diagaa e62 dua sisi. Fail/crash lain =
regresi case lama yang pass batch60–62: grup `w15_9`
fail (8 simbol), `11_5_v` fail, `18_3` crash; sisanya
diagaa probe sengaja fail (e69/e217/e240, terjawab).
305 simbol terklaim, 294 pass-only, 11 frontier
(8 grup w15_9 + Process + Object::Save pass+fail +
CreateCarForScript). File diubah hanya
`device-test/native/tests/test_wave15_save.cpp` + file
ini; tanpa source fix (akar semua di adapter, di
bawah), tanpa commit/perangkat/file bersama.
Syntax-check host `g++ -std=c++17 -fsyntax-only
-Wall -Wextra` bersih; arm64/perangkat BELUM
TERBUKTI (integrator). Klaim tetap 305 simbol persis
(terverifikasi skrip vs jsonl batch63), tanpa nama
case duplikat. 357 → **358 case** (grup w15_9 dipecah
8 `_ab`, `11_5_v`/`18_3`/`aa_e62` → `_ab`, diagaa 8
pensiun → diagab e62 o/r 2).

## Akar teramati dari kode (adapter, bukan source)

- **w15_9 + 11_5_v (padding stack)**: diff work@5 =
  `GangWarsSaveBlock` pad01[0] (GangWars.cpp TERAMATI:
  bGangWarsActive@0, pad 0x01–0x03 tak ditulis), diff
  work@22 = `CObjectSaveStructure` compressed-matrix
  tail padding 0x12–0x13 (ObjectSaveStructure.h/
  Matrix.h TERAMATI gap tak disentuh). Mode0/1 tanpa
  `poisonStackHeap`, jadi byte sisa stack beda antar
  sisi/run (orig=7c rev=84; orig=40 rev=85).
  `_ab` mode7 (superset mode>=2: poison identik)
  untuk e72–79 dipecah per entri + e93.
- **18_3 Process (PC runaway)**: bytecode kosong
  opcode 0 = no-op return 0 (Script0Free.cpp
  TERAMATI), loop `Process` jalan terus; PC masuk
  tabel pointer aux+0x700 sehingga byte alamat ASLR
  jadi opcode acak — pass/crash tergantung alamat.
  `_ab`: bytecode WAIT 100 (opcode 1, operand type4
  int8; ActivateTime=timer+100, return 1, loop
  berhenti deterministik dua sisi).
- **e62 crash dua sisi (berlapis, semua TERAMATI
  source)**: (1) clump seed `_aa` atomicList nol,
  bukan sentinel RwLinkList → `RpClumpForAllAtomics`
  node=null deref di `GetFirstAtomic`
  (CreateRwObject) dua sisi. (2) rev `gMatrixList`
  tak ter-init (Init tak pernah jalan) →
  CPhysical ctor `AllocateStaticMatrix` deref
  sentinel nol; rev plugin-offset frame/clump/atomic
  = -1 (PluginAttach tak jalan) →
  `GetFrameHierarchyId` baca frame-1, id raksasa,
  tulis liar `frames[id]`. (3) model arg 0/1 →
  AudioInitialise orig baca
  `gVehicleAudioSettings[model-400]` OOB.
  `_ab`: sentinel clump + satu atomic sah (geometry
  flags 0x208, pipeline pluginID 0), seed identik
  dua sisi `gMatrixList` (pola wave14 seed17) +
  plugin-offset 0xC8/0x60/0xA8 + dummy-engine slot
  audio nol (simpan/pulih semua), model 400
  (arr[400] ter-seed), bAdd=0 (handle pool
  AddEntityToList tak sah di fixture),
  AudioInitialise nyata dua sisi (GOT fake dilepas
  mode7), mi numDoors 4. Mask aux terbatas efek
  dunia-live orig saja (CWorld::Add orig nyata vs
  fake rev: scanCode/areaCode/listEntry/movingNode/
  colEntity/lighting veh + modelling/dirty-link
  frame root); sisanya dibandingkan penuh.

## Plafon jujur rerun

- `_ab` pass per simbol = +1 verified, maks +11
  (294 → 305 slice ini, tuntas).
- Paling masuk akal hijau (INFERENSI): e72–79, e93
  (poison membuktikan pola `_w` e93 hijau), e147
  (WAIT deterministik).
- Taruhan: e62 (ctor+turunan nyata dua sisi; sisa
  risiko ProcessVerticalLine/ClearSpace orig di
  sektor clamp 9000 menemukan entitas live, rand
  audio radio, CWorld::Add orig di luar mask).
  Diagab o/r melokalisasi sisi bila masih crash;
  label probe memuat retCls/vehFlag/miType bila
  survive.

## Integrator

1. Regen `cases.inc` (file bersama, di luar izin worker).
2. Rerun grup `save_wave15` saja (358 case).
3. Baca: `_ab` e62/e72–79/e93/e147; diagab e62 o/r
   bila e62 masih crash/fail.
