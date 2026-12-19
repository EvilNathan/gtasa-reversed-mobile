# Batch37 — save_wave15: pengelompokan 234 crash + fix work-buffer + diag split script/signal6

HEAD `032e613`, verified 14.098 (tidak naik dari kerja host; ADB offline).
Sumber: `~/workspace/gtasa-results/2026-12-19-batch34/save_wave15.jsonl`
(rerun batch34: 217 pass / 9 fail / 234 crash dari 460 case) +
`2026-12-19-58cd5be/save_wave15.jsonl` (460/460 crash, pra-fix batch34).
Label: TERAMATI = jsonl/source/dynsym yang dibaca; INFERENSI = deduksi
pola; BELUM TERBUKTI = butuh rerun device.
File diubah worker ini: `device-test/native/tests/test_wave15_save.cpp`,
file ini. Tidak commit/push; file bersama/TARGET/samptest tidak disentuh.

## 1. Pengelompokan 234 crash (TERAMATI dari JSONL rerun batch34)

Payload crash tetap hanya `{"crash":"signal N"}` — tidak ada checkpoint,
jadi tahap setup-vs-badan dan sisi orig-vs-rev **tidak teramati** dari
hasil saja; pengelompokan di bawah per mode/signal/kelas/metode/simbol.

Mode × status (460 case, 284 simbol unik):

| mode | pass | fail | crash |
|---|---:|---:|---:|
| base | 180 | 4 | 100 |
| `_v` | 37 | 5 | 75 |
| `_w` | 0 | 0 | 59 |

Signal: 226× signal 11 (base 96, `_v` 71, `_w` 59), 8× signal 6
(base 4 + `_v` 4, simbol sama; di `_w` keempatnya signal 11 / tanpa case).

Pola per simbol (284): pass-base-saja 166; crash base+`_v`+`_w` 43;
crash base+`_v` 27; crash base → pass `_v` 21 (seeding `_v` menyembuhkan);
pass base+`_v` 7; pass base+`_v` → crash `_w` 7; crash base → fail `_v`
→ crash `_w` 3 (CAutomobile/CObject/CVehicle::Save); signal6 base+`_v`
→ crash `_w` 2 + signal6 base+`_v` saja 2; sisa campuran 3.
Total simbol yang pernah crash: 109; crash di semua mode yang ada: 74.

Crash per kelas (case): CRunningScript 46, CTheScripts 43,
CGenericGameStorage 11, CPools 11, CAEScriptAudioEntity 9,
CStreamedScripts 8, CCarCtrl/CDecisionMakerTypes/CEntryExitManager/
CPedType/CPlayerPed/CPlayerPedDataSaveStructure masing-masing 6,
CScriptsForBrains 5, CAutomobile/CVehicle/C_PcSave masing-masing 4,
sisanya ≤3. Dua kelas script = 89/234 (38%) — cluster terbesar.
Crash per metode: Save 35, Load 28, Extract 7, Construct 5, sisanya
≤3 per nama (dominan perintah script CRunningScript/CTheScripts).

Signal 6 (4 simbol × base+`_v`): CGenericGameStorage::CloseFile,
CheckDataNotCorrupt, GenericLoad, CStreamedScripts::
RemoveStreamedScriptFromMemory.

9 fail (7 simbol): 8 di work-buffer scratch aux+0x4000
(CPedIntelligence::Save @16384, CPostEffects::Save @16397 ×2,
CRadar::Save @16422, CAutomobile::Save `_v` @16456, CObject::Save
`_v` @16406, CVehicle::Save `_v` @16469) + C_PcSave::PopulateSlotInfo
@95424 ×2. Offset 95424 = `ms_LoadFileName[0]` persis (TERAMATI hitung
offset kGlobs), orig=00 rev=47 ('G'): rev menulis nama file
("GTASA…") lewat jalur OpenFileForReading/CheckDataNotCorrupt,
orig tidak — kandidat divergensi rev atau beda jalur gagal-buka-file;
BELUM TERBUKTI, jangan fix tanpa disasm orig PopulateSlotInfo.

## 2. Triase + fix terbukti: work-buffer non-heap (fabrikasi fixture)

TERAMATI source adapter (pra-batch37): base/`_v` seed
`_ms_WorkBuffer = aux+0x4000` (pointer fixture, bukan heap); hanya
`_w` yang heap 0x20000. TERAMATI rev
`source/game/Core/GenericGameStorage.cpp:229-235`:
`DeleteWorkBuffer()` = `delete[] _ms_WorkBuffer` + null, dipanggil
CloseFile (baris 255-258) dan jalur gagal GenericLoad/
CheckDataNotCorrupt. INFERENSI kuat: signal 6 base+`_v` CloseFile =
`free()` pointer non-heap (abort allocator), sisi orig jalan duluan
jadi rev bahkan belum tercapai; `_w` heap menghilangkan abort itu
(berubah signal 11 di titik lain, BELUM TERBUKTI titiknya).
RemoveStreamedScriptFromMemory tidak dijelaskan pola ini (rev:
`delete[] script.pStreamedScriptMemory` hanya bila non-null, dan
self/global ter-seed nol di base/`_v`) — tetap masuk diag split.

Fix (hanya `test_wave15_save.cpp`, oracle tidak dilemahkan):
- `resetSide`: workBuf heap 0x20000 ter-nol di **semua** mode
  (sebelumnya `_w` saja); seed 5/6 selalu menunjuk heap itu,
  field ukuran ms_WorkBuffer = 0x20000 (sebelumnya 0x8000 base/`_v`).
- `runEntry`: compare workBuf 0x20000 di semua mode (sebelumnya
  `_w` saja; di base/`_v` byte yang sama dulu ter-compare lewat
  aux scratch +0x4000 — relokasi oracle, bukan masking). Compare
  dilewati hanya bila body membebaskan buffer
  (`_ms_WorkBuffer` ter-null oleh DeleteWorkBuffer; byte-nya sudah
  tidak ada, dan divergensi bebas-vs-tidak tetap tertangkap
  globSnap pointer `_ms_WorkBuffer`). Ini juga menutup UAF-read
  expectNorm atas workBuf yang sudah di-`delete[]` di `_w`.
- Fail Save @16384+ tidak berubah sifatnya: byte padding/global
  live yang sama kini ter-compare di workBuf; tidak ada masking.

## 3. Diag split cluster terbesar (tanpa klaim)

Diag `_w` batch35 (install/onscreen orig/rev + kglobs resolve) sudah
ada dan belum rerun; batch36 mengonfirmasi analisis batch35 tetap
berlaku. Yang belum terlokalisasi: 74 simbol crash-semua-mode.
Batch37 menambah split orig-saja/rev-saja per simbol untuk cluster
terbesar + signal 6: 34 simbol (CRunningScript 15 + CTheScripts 15
crash-semua-mode + 4 signal 6) × 2 = 68 case diag
`save_w15_diag_e<idx>_o/_r`, mode `_v` (seeding live-state terkaya
di luar `_w` yang masih tersangka fixture). Mekanisme: `g_diagSide`
di `runEntry` (jalankan satu sisi saja, tanpa compare, tanpa klaim
DT_TEST). Bacaan rerun: crash `_o` saja = badan/global orig atau
fabrikasi yang hanya orig sentuh; crash `_r` saja = kandidat bug
rev/fabrikasi rev; crash dua-duanya = fabrikasi state bersama;
pass dua-duanya = crash ada di compare/restore, bukan badan.

## 4. Audit lapis berikutnya sesudah fix ukuran/gating batch34

Audit statis semua entri kGlobs vs dynsym OBJECT kedua DSO
(orig samptest read-only + `device-test/build/.../libdtrev.so`),
TERAMATI:
- Tidak ada ukuran adapter yang melebihi OBJECT kedua DSO untuk
  global yang ter-resolve (oversize Players/PlayerInFocus/
  ScriptParams batch34 adalah yang terakhir). globBytes total
  135.104 dari kapasitas snapshot 262.144 — aman.
- `ms_modelInfoPtrs` adapter 8 byte, OBJECT asli 0x27100 di kedua
  DSO: itu array-nya sendiri, bukan pointer; seed 120 menulis
  entri [0..15]+[400] langsung ke array — benar secara efek,
  undersize hanya memengaruhi rentang ptrClass/snapshot (snapshot
  seed 120 memang dilewati). Bukan sumber crash.
- ScriptSpace 339.000 = 0x52c38 kedua DSO persis.
- Tak ter-resolve di kedua DSO (seed dilewati diam-diam, alias
  po=pr): 11 pool CPools (EntryInfoNode/Object/Dummy/ColModel/
  Task/Event/PointRoute/PatrolRoute/NodeRoute/TaskAllocator/
  PedIntelligence), `CEntryExitManager::mp_poolEntryExits`,
  `CPedScriptedTaskRecord::ms_scriptedTasks` (5120, seed 200).
  Badan yang deref pool itu crash di sisi mana pun yang menyentuh
  dulu — INFERENSI penyumbang crash base/`_v` Save/Load pool;
  diag kglobs-resolve batch35 akan mengonfirmasi di device.
  `_Z11gMobileMenu`/`_Z8ThePaths`/`_Z12ScriptParams` ter-resolve
  lewat plain-name fallback loader (gMobileMenu/ThePaths/
  ScriptParams ada di kedua DSO).
- Gating globActive batch34 konsisten di install/seed/snapshot/
  restore (dibaca ulang); tidak ditemukan jalur yang melewatinya.

## 5. Cek

- `aarch64-linux-android26-clang++ -O2 -std=c++17 -fPIC
  -fsyntax-only test_wave15_save.cpp` bersih.
- Host target terkait: `test_generic_game_storage`, `test_pc_save`,
  `test_streamed_scripts`, `test_the_scripts` build + run OK.
- 68 case diag baru perlu masuk cases.inc saat build berikutnya
  (file bersama, integrator).

## 6. Rerun diminta (satu run melokalisasi)

Urutan baca: (1) diag `_w` batch35 (3 case) — pemicu mode 2;
(2) diag batch37 `save_w15_diag_e*_o/_r` (68 case) — sisi crash
cluster script + signal 6; (3) case normal save_wave15 — apakah
signal 6 CloseFile hilang sesudah workBuf heap dan berapa pass
naik. BELUM TERBUKTI sampai rerun: titik crash `_w`, sisi/titik
74 simbol crash-semua-mode, PopulateSlotInfo ms_LoadFileName,
fail padding Save. Verified tidak naik dari kerja host ini.
