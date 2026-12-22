# Batch65 — SAVE (save_wave15)

Basis: HEAD `5343bed`, rerun batch64
`gtasa-results/2026-12-22-batch64/save_wave15.jsonl`:
**353 pass / 2 fail / 3 crash, 358 case** (TERAMATI).
Frontier 3 simbol: `CGangWars::Save` (e74 fail),
`CGangWarsSaveStructure::Construct` (e75 fail),
`CCarCtrl::CreateCarForScript` (e62 crash + diagab o/r
crash dua sisi). 302 simbol pass-only, klaim tetap 305.
File diubah hanya
`device-test/native/tests/test_wave15_save.cpp`,
`source/game/Core/GangWars.cpp` (1 init), dan file ini;
tanpa commit/perangkat/file bersama. Syntax-check host
`g++ -std=c++17 -fsyntax-only -Wall -Wextra` bersih untuk
kedua file; arm64/perangkat BELUM TERBUKTI (integrator).
358 case tetap (e62/e74/e75 `_ab`→`_ac` mode8, diagab→
diagac), tanpa nama case duplikat (terverifikasi skrip).

## Akar + fix

- **e75 Construct (source)**: `self` diff @92
  (0x5C `m_ZoneInfoForTraining`) orig=ff rev=00, 4/4 iter.
  `CGangWars::ZoneInfoForTraining` di `.data` orig
  (GangWars.h 0x85F838 TERAMATI) = sentinel -1, rev init
  0. Fix source: init `-1` di GangWars.cpp. Field lain
  Construct cocok semua (diff pertama di field terakhir),
  jadi statik GangWars lain nol dua sisi.
- **e74 Save (adapter)**: `work` diff @5 orig=7c rev=00 =
  pad `GangWarsSaveBlock`+0x01 (work = size4 + block);
  pad tak ditulis Save (source TERAMATI) dan poison stack
  mode7 tak menutup frame Save (nilai bukan 0xA5 dua
  sisi). `_ac` mask 3 rentang pad work saja (5+3, 81+3,
  94+2 = pad block 0x01/0x4D/0x5A); semua field nyata
  tetap dibandingkan, termasuk ZoneInfoForTraining@96
  yang kini cocok sesudah fix init di atas.
- **e62 CreateCarForScript (adapter, dua lapis)**:
  (1) Seed dummy-engine `_ab` memakai nama
  `_ZN20CAEVehicleAudioEntity...` — kelas 21 char, nama
  tak pernah ter-resolve (pelajaran wave14 batch46
  TERAMATI), jadi dummy slot tak pernah ter-seed; seed
  nol yang direncanakan pun jalur salah: slot bebas →
  `RequestBankSlot` masuk `CancelSoundsInBankSlot` +
  `AEAudioHardware::LoadSoundBank` dengan hardware nol
  (AEVehicleAudioEntity.cpp TERAMATI). `_ac`: nama
  `_ZN21...` + dummy all-in-use (BankId=-1, users=1, pola
  wave14 seedVariant4) → `RequestBankSlot`=-1 tanpa
  menyentuh hardware; `s_NextDummyEngineSlot`/
  `s_pPlayerDriver` nama diperbaiki juga. Seed hanya
  mode>=8 agar case `_ab` pass tak berubah.
  (2) `CAEVehicleAudioEntity::Initialise` membaca
  `CAEAudioEntity::m_pAudioEventVolumes[0x4D]` tanpa cek
  null (source TERAMATI; wave14 batch45 akar ctor yang
  sama), global itu BSS-null di proses tes dua sisi dan
  tak pernah di-seed slice ini. `_ac` arahkan ke buffer
  nol 0x100 dua sisi, simpan/pulih.

## Plafon jujur rerun

- `_ac` pass per simbol = +1 verified, maks +3
  (302 → 305 slice ini, tuntas).
- Paling masuk akal hijau (INFERENSI): e74, e75 (akar
  tunggal teramati, fix langsung).
- Taruhan: e62 (ctor+turunan nyata dua sisi; sisa risiko
  `CWorld::Add` orig live di luar mask aux, Process-
  VerticalLine/ClearSpace orig di sektor clamp 9000,
  radio rand audio). Diagac o/r melokalisasi sisi bila
  masih crash; label probe memuat retCls/vehFlag/miType
  bila survive.

## Integrator

1. Regen `cases.inc` (file bersama, di luar izin worker).
2. Rerun grup `save_wave15` saja (358 case).
3. Baca: `_ac` e62/e74/e75; diagac e62 o/r bila e62
   masih crash/fail.
