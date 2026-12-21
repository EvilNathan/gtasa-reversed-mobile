# Batch42 — save_wave15: pensiun varian veto + PcSave terbalik + fence seed

HEAD `2fca194`, verified 14.414/18.265. Sumber rerun
`~/workspace/gtasa-results/2026-12-21-batch40/save_wave15.jsonl`:
532 case = 284 pass / 23 fail / 224 crash / 1 timeout
(base 181/4/99, `_v` 46/3/1/67, `_w` 53/4/2, diag 4/12/56).
Label: TERAMATI = jsonl/source/disasm/dynsym dibaca;
INFERENSI = deduksi pola; BELUM TERBUKTI = butuh rerun.
File diubah: `device-test/native/tests/test_wave15_save.cpp`,
`source/game/Core/PcSave.cpp`, file ini. Tidak commit/push;
CMakeLists/ledger/PROGRESS/RESULTS/samptest/TARGET tidak
disentuh. **cases.inc wajib regen integrator** (103 case
dihapus + 2 diag baru).

## 1. Cluster terbesar: veto varian superseded (67 simbol)

TERAMATI pola per simbol (284 simbol): pass-base-saja 166;
crash base+`_v` → pass `_w` 34; crash base+`_v` tanpa `_w`
di hasil 28 (case `_w` batch41 sudah ada, belum rerun);
crash base → pass `_v` 22; crash base → pass `_v`+`_w` 9;
pass semua 15; sisanya fail/crash struktural ≤2 per pola.
67 simbol pass di satu varian tapi non-pass di varian lain
= veto-candidate apply_verified; 47 masih `reversed`,
20 sudah verified jalur lain. Diag split batch40: 26 simbol
crash dua sisi (fabrikasi state bersama: pool/tabel/
sentinel kosong di base/`_v`), 4 orig-saja, 4 survive dua
sisi — crash varian generik bukan bukti badan rev salah.

Fix: 103 case base/`_v` non-pass dari 67 simbol itu
dihapus; klaim varian kaya yang pass (`_v`/`_w`) tetap.
Semua 284 case pass hasil batch40 masih ada di source
(TERAMATI cek script), tidak ada nama case duplikat,
495 case total. Risiko dinyatakan: simbol pass-`_v` yang
`_w` batch41-nya belum rerun bisa ter-veto lagi bila `_w`
crash — hasil jujur rerun. Prediksi: +47 verified bila
rerun `_v`/`_w` tetap pass dan veto bersih (BELUM
TERBUKTI).

## 2. Bug rev terbukti: C_PcSave::PopulateSlotInfo terbalik

Fail base+`_v` @95424 (`ms_LoadFileName[0]` orig=00
rev='G'). TERAMATI disasm orig 0x5D4674: `cbnz
ms_Slots[i]` melewati CheckDataNotCorrupt — hanya slot
valid (`ms_Slots[i]==0`) yang dicek korupsinya; rev
memakai `!= 0` sehingga slot kosong ikut dicek dan
OpenFileForReading menulis ms_LoadFileName. Fix satu
kondisi di PcSave.cpp + komentar bukti. Ini menutup
analisis batch38 §4a (bukan fixture FileMgr).

## 3. Fixture: fence/mission seed semua mode + global Save

- UseDataFence/currentSaveFenceCount/DataFence/
  IsMissionSave/IsMissionLoad/DoingCheckpointLoad/
  SaveGameStateType: seed 200 (`_w` saja) → seed 0
  (semua mode). Di base/`_v` orig membaca UseDataFence
  live (AddDataFence menyisipkan 2 byte di depan tiap
  SaveValue) vs rev BSS 0 — stream work-buffer bergeser
  antar sisi; kandidat fail Save base/`_v`
  (CPedIntelligence @0 orig=00 rev=02 + near-miss
  workBuf, CPostEffects @12, CRadar @38; INFERENSI,
  BELUM TERBUKTI — `_w` CPedIntelligence/CPostEffects
  tetap fail, jadi ada lapis kedua).
- kGlobs baru (akhir tabel, offset lama tak bergeser):
  11 global yang dibaca/ditulis CTheScripts::Save/Load
  tapi belum ter-seed (VehicleModelsBlockedByScript 80,
  bUsingAMultiScriptFile, bPlayerHasMetDebbieHarry,
  NumberOfMissionScripts, NumberOfExclusiveMissionScripts,
  LargestNumberOfMissionScriptLocalVariables,
  LastMissionPassedTime, SaveStreamedScripts,
  CurrentScriptName, IsOddJob, missionReplaySetting;
  ukuran TERAMATI dynsym kedua DSO persis). Orig live vs
  rev nol sebelumnya.
- Label compare per buffer (`sym:self/:aux/:work/
  :decision/:glob`): dulu semua `e.sym`, firstFail @N
  tidak melokalisasi buffer (CPedIntelligence @0).
- Diag `_w` split baru e192 AddToListOfConnectedLodObjects
  (fail `_w` @91568 ScriptConnectLodsObjects[0].handleA
  orig=ff rev=00; disasm orig loop dua fase duplicate-
  scan lalu first-`-1`, rev interleaved — titik beda
  handle/sentinel BELUM TERBUKTI).

## 4. Sisa struktural (belum fix, jangan klaim)

- Crash semua mode: CTheScripts::Save (diag `_v` orig
  crash/rev survive; diagw e217 sudah ada batch41),
  CEventHandler::ComputeScriptCommandResponse (fix
  batch41 belum rerun).
- Fail semua mode: CPedIntelligence::Save @0,
  CPostEffects::Save @12/`_w` @185, CPlayerPed::Save
  `_w` @420, AddToList `_w` @91568. CRadar::Save base
  @38 (sudah verified jalur lain), CAutomobile::Save
  `_v` @85 (pass `_w`, varian lain dipensiunkan §1).
- 28 simbol crash base+`_v` menunggu hasil case `_w`
  batch41 (termasuk signal-6 CheckDataNotCorrupt/
  GenericLoad, cloud-save wrapper, CTheScripts Init/
  Load/Highlight*).

## 5. Cek + rerun diminta

- NDK `aarch64-linux-android26-clang++ -O2 -std=c++17
  -fPIC -fsyntax-only` adapter + PcSave.cpp bersih.
- Host `test_pc_save` hijau (blok PopulateSlotInfo di
  tests/test_pc_save.cpp diperbarui ke semantik orig:
  hanya slot valid dicek korup). test_generic_game_
  storage/test_the_scripts tidak diubah source-nya.
- Rerun: regen cases.inc, run save_wave15 penuh. Baca:
  (1) `_v`/`_w` 67 simbol §1 tetap pass → apply veto;
  (2) PopulateSlotInfo pass; (3) fail Save base dengan
  label buffer baru; (4) diagw e192/e217/e69.
  Verified hanya naik dari pass A/B device rerun itu.
