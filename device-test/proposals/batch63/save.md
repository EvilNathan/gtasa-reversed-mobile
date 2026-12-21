# Batch63 — SAVE (save_wave15)

Basis: HEAD `88871f5`, rerun batch62
`gtasa-results/2026-12-22-batch62/save_wave15.jsonl`:
**341 pass / 4 fail / 13 crash, 358 case** (TERAMATI).
305 simbol terklaim: 297 pass-only (+5 dari batch62:
e127/e129/e192/e202/e203 `_z` hijau), 8 frontier
sole-variant crash `_z` e62/e69/e217 + cloud x5
(e232/233/239/240/241). Fail 4 = diagz probe
e192 x3 + e202 (terjawab, `_z`-nya pass). Crash 13 =
8 `_z` + 5 diagz (e62 type9, e69, e217 x2, e240).
File diubah hanya
`device-test/native/tests/test_wave15_save.cpp` + file
ini; tanpa source fix (akar semua di adapter, di bawah),
tanpa commit/perangkat/file bersama. Syntax-check host
`g++ -std=c++17 -fsyntax-only -Wall -Wextra` bersih;
arm64/perangkat BELUM TERBUKTI (integrator). Klaim
tetap 305 simbol persis (terverifikasi skrip vs jsonl
batch62), tanpa nama case duplikat. 358 → **357 case**
(−8 `_z` crash −9 diagz +8 `_aa` +8 diagaa; `_z` pass
dipertahankan apa adanya).

## Akar teramati dari kode (adapter, bukan source)

- **Cloud x5**: seed batch62 memakai
  `origAt(0x8BD520/0x8BDC90)`, tetapi `OrigSymAt`
  loader hanya menerima alamat baris ledger
  (framework.h/loader.cpp TERAMATI: "address must be a
  ledger row address"); alamat `.bss` bukan baris
  ledger → selalu null → seed `s_vm`/`s_warGameService`
  orig tak pernah terpasang (INFERENSI kuat akar crash
  `_z` persis seperti `_y`). `_aa`: base orig via
  `dladdr` anchor (pola batch26) + offset `.bss`
  TERAMATI header L30/L02, `s_envKey` 0x8BD528
  di-nol-kan dua sisi (paksa key_create + Attach fake,
  bukan env sisa induk; probe 7 melewati), dan
  ExceptionCheck JNI slot 228 = 0 di mode 6 (fake
  generik mengembalikan handle non-null →
  CheckJniException log+describe tiap panggilan).
- **e69**: seed `_y` event+0x18=task terhapus
  `memset(aux+0x1000)` di override xa mode>=2 yang
  jalan sesudah blok seed (urutan TERAMATI di
  runEntry), dan event tak punya vtable: jalur
  `CEventGroup::Add` → `Clone()` null →
  tulis `m_bIsPersistent` ke null (EventGroup.cpp
  TERAMATI). `_aa`: vtable event khusus (Clone slot 5
  → buffer clone statis non-null), event+0x18 dipasang
  ulang sesudah override ke task sederhana kedua
  (aux+0x1300), tm[0] di-seed task sederhana agar
  cabang MakeAbortable/Add sama dua sisi (probe 6
  tanpa tm[0] membelah asumsi primary ini,
  INFERENSI).
- **e62**: ctor `CAutomobile` orig deref mi/clump
  yang tak ter-seed: `FillFrameArray(m_pRwObject)`
  (CreateInstance generic return 0 → clump null) dan
  `GetWheelPosn` frame roda dari clump mi
  (Automobile/VehicleModelInfo.cpp TERAMATI). `_aa`:
  mi vtable khusus (CreateInstance slot 11/12 →
  clump seed mi+0x40), clump+frame root/4 anak roda
  id 5,7,2,4 (child/next/root 0xB0/0xB8/0xC0
  INFERENSI layout RwFrame DWARF; id ditulis di
  offset plugin orig 0x88F628 via base + rev
  by-name), wheelScale/handlingId/warna di-seed,
  handling entry 0 disamakan dua sisi
  (simpan/pulih 0xE0), GOT fake
  GetNewVehicle/PlaceOnRoad/ClearSpace/JoinCar/
  IsBoat dilepas agar rev ctor+turunan nyata seperti
  orig, sink audio/dunia live di-fake rev
  (AudioInitialise/ProcessVerticalLine/
  FindObjectsKindaColliding), pos (9000,9000,3) di
  luar dunia agar hasil orig nol seperti fake
  (INFERENSI). CWorld::Add/AddEntityToList tetap
  fake rev (daftar sektor orig live) — selisih field
  veh dari Add orig BELUM TERBUKTI tertoleransi.
- **e217**: bFailed=1 tetap crash (diagz TERAMATI) →
  bukan write-path; jalur rev source bersih. `_aa`
  taruhan berlabel: satu script aktif sah
  (ScriptsArray[0] noname, brain -1, PC/Base =
  ScriptSpace sisi itu agar PC−ScriptSpace = 0 dua
  sisi, pActive menunjuknya). Probe 5 tanpa seed ini
  + probe bFailed membelah traversal vs global lain
  yang dibaca orig di luar source rev (BELUM
  TERBUKTI).

## Plafon jujur rerun

- `_aa` pass per simbol = +1 verified, maks +8
  (297 → 305 slice ini, tuntas).
- Paling masuk akal hijau (INFERENSI): cloud x5
  (akar seed terbukti dari kode loader), e69
  (Clone/vtable + urutan memset terbukti).
- Taruhan: e62 (ctor nyata dua sisi; rand-count/
  Add-orig/audio bisa beda aux), e217 (akar belum
  terlokalisasi; probe dulu).
- Diagaa 8 case sengaja fail-berlabel (probe) atau
  crash: bukan veto (tanpa klaim), firstFail-nya
  data triase batch64.

## Integrator

1. Regen `cases.inc` (file bersama, di luar izin worker).
2. Rerun grup `save_wave15` saja (357 case).
3. Baca: `_aa` per simbol; diagaa label untuk yang
   masih crash/fail (e62 orig vs rev, e69 notm,
   e217 noactive/bfailed, e240 noenvkey/orig/rev).
