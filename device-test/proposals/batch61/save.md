# Batch61 — SAVE (save_wave15)

Basis: HEAD `cef0446`, rerun batch60
`gtasa-results/2026-12-22-batch60/save_wave15.jsonl`:
**319 pass / 52 crash / 25 fail, 396 case** (TERAMATI).
305 simbol terklaim: 275 pass-only, 30 non-pass
(8 tergrup crash `save_w15_20` entry 160–167 + 22 `_x`
crash/fail). Diagx batch60 terjawab (fail checks=0 =
survive): e98 `CPad::CheckPointSave` rev-saja crash,
e69 `ComputeScriptCommandResponse` + e217
`CTheScripts::Save` orig-saja crash, sisa crash dua
sisi; diagx untuk `_x` yang kini pass (e150/169/200/
201/234/247/248/250/301) usang. File diubah hanya
`device-test/native/tests/test_wave15_save.cpp`,
`source/game/Core/Pad.cpp` (fix e98), file ini.
Tanpa commit/perangkat/file bersama. Syntax-check host
`g++ -std=c++17 -fsyntax-only -Wall -Wextra` bersih
untuk kedua file; arm64/perangkat BELUM TERBUKTI
(integrator). Label: TERAMATI / INFERENSI / BELUM
TERBUKTI.

## Source fix (terbukti diag + source)

- `CPad::CheckPointSave` (0x4DC21C, 24 byte): rev
  `SaveGameForPause(4, at<char*>(g_activeScripts,0x10))`
  membaca `*(pActiveScripts+0x10)`; orig survive dengan
  pActiveScripts ter-seed null (diagx_e98_o) sedangkan
  rev crash (diagx_e98_r) — orig meneruskan pointer
  `pActiveScripts+0x10` tanpa deref. Fix: pointer
  arithmetic. Catatan di luar slice: pola sama di
  Pad.cpp:642 (train save) + :654 (`script` name) juga
  deref; tidak diubah di sini (pemilik Pad), kandidat
  fix yang sama.

## Mode baru `_y` (mode 4) untuk 30 simbol non-pass

`save_w15_20` dipecah; 22 `_x` frontier + 8 brains
(160–167) jadi klaim tunggal `save_w15_y_e<entry>`,
diagx dipensiunkan, `_x` pass dipertahankan apa
adanya. `_y` = superset `_x` +:

- **Perbaikan akar fixture batch60**:
  - Nama GOT `RwIm2DRenderLine_BUGFIX` di daftar `_x`
    salah (`_Z27...`, tak ada di ledger; benar `_Z23...`)
    — e41 `ScriptDebugCircle2D` crash dua sisi karena
    sink render asli jalan. `_y` memakai nama benar;
    daftar `_x` tidak disentuh agar case `_x` pass
    tidak berubah.
  - Vtable JNI palsu diisi ctor dynamic-init yang
    neutered di libdtrev.so (pelajaran r16) → nol →
    `env->NewStringUTF` lompat ke 0: INFERENSI kuat
    akar cloud x5 (e232/233/239/240/241) crash dua
    sisi. Kini diisi lazy di `fakeJniEnvX`.
  - e109 `CPedSaveStructure::Extract`: seed `_x` self
    nol membuat `m_nLastEntryExitIndex` (+0x188) = 0
    ≠ -1 → deref pool entry-exit dua sisi. `_y` seed
    -1 + GOT fake `CPed::SetCurrentWeapon`/
    `SetCharCreatedBy`.
- **GOT sink fake lanjutan** (`installGotFakesX`
  extraY, nama TERAMATI ledger/EXT source):
  CTxdStore FindTxdSlot(=-1)/RemoveTxd (e215),
  CCollision::SortOutCollisionAfterLoad +
  CTheScripts::Process + CWorld Process/Add/Remove +
  GangWars ClearSpecificZones (e82), ScriptResource-
  Manager Save/Load/Initialise + CText::
  GetNameOfLoadedMissionText (e202/203/217),
  ReadObjectNames/UpdateObjectIndices/ReadMultiScript-
  FileOffsets/ReadStreamedScriptData/Brains::Init/
  CheckMissionPackValidMenu(=1) (e202 Init),
  IsBoatModel(=0)/GetNewVehicleDependingOnCarModel
  (buffer veh palsu nol+vtable generik)/ClearSpaceFor-
  MissionEntity/JoinCarWithRoadSystem/PlaceOnRoad-
  Properly/AddEntityToList (e62 CreateCarForScript),
  CheckStreamedScriptVersion(=0)/RwStreamRead (e291,
  scope parsial: jalur versi-ditolak), CAEAudio-
  Hardware::IsSoundBankLoaded(=0) (e245, scope
  parsial: jalur bank-belum-load), CTaskManager
  SetTask/ClearTaskEventResponse + GetRecordAssociated-
  WithEvent (e69), dan daftar sink
  `CMissionCleanup::Process` (e90: FindPlayerWanted/
  Ped + CPad::GetPad = buffer palsu, Train/Plane/
  Garages/Pickups/RoadBlocks/Streaming/PathFind/
  VehicleRecording/Camera/AudioEngine/Weather/dll
  noop). Kelemahan sama seperti `_x`: argumen sink
  tidak dibandingkan; slot GOT absen tidak
  menggagalkan case.
- **Seed terarah**: e192 AddToList arg slot pool 1/2
  (handle 0x100/0x200) — `_x` handleA=0 orig tidak
  menulis slot0 tabel (glob@91568 = ScriptConnectLods-
  Objects+0, orig=ff rev=00 TERAMATI); menguji gerbang
  handle-nol orig (INFERENSI). e69 event+0x18 = task
  fake (bukan null).
- **Runner khusus fail** (mask hanya byte quirk
  terbukti source, sisanya dibandingkan penuh):
  - e127 PostEffects (`runPostEffectsY`): work@12 =
    `m_extraMultiplier` yang tidak dicopy CopyValues
    dua arah (quirk TERAMATI PostEffectsSaveStructure)
    = byte stack (orig=39 pola Load, rev=7f); mask
    work[12..15].
  - e129 Radar (`runRadarY`): Load pola 250 record
    dulu (versi slot 4, pEntryExit=0) menyamakan
    ms_RadarTrace, lalu Save; mask bit 14–15
    flagBytes record pertama (work@0x26 & 0xC0,
    carry-over register tak terinisialisasi orig=c0
    stabil, quirk terdokumentasi Radar.cpp).
  - e259 PlayerPed (`runPlayerPedY`): work@420 =
    struct+0x1A0 `m_nField1A0` untouched (header
    TERAMATI) = byte stack (orig=4c, rev=70/90
    berubah antar batch); mask work[420..423].
- **Diagy** tanpa klaim (`save_w15_diagy_e<entry>_o/_r`,
  25 entry crash batch60 + brains): lokalisasi sisi
  crash `_y` yang tersisa.

Hasil hitungan: 396 → **399 case** (−1 grup −22 `_x`
−54 diagx +30 `_y` +50 diagy), klaim tetap 305 simbol
persis (terverifikasi skrip vs jsonl batch60), tanpa
nama case duplikat.

## Plafon jujur rerun

- `_y` pass per simbol = +1 verified, maks +30.
  Paling masuk akal hijau (INFERENSI): brains 160–167
  (badan tabel murni, seed sentinel `_w`), e41 (nama
  GOT), cloud x5 (JNI lazy), e109 (seed -1), e98 (fix
  source), e127/e129/e259 (mask quirk), e215/e245/
  e291 (sink gerbang awal, scope parsial dinyatakan).
- Belum tentu: e62 (veh palsu nol — SetEntityPos/
  virtual veh), e82/e90/e202/e203/e217 (sink hilir
  belum semua ter-fake / global tak ter-seed), e69
  (orig-saja crash batch60, titiknya BELUM TERBUKTI),
  e192 (bila `_y` tetap orig tak menulis: badan rev
  interleaved vs orig dua fase kandidat fix
  TheScripts.cpp sesudah disasm, jangan tebak).
- e129 Radar + e259 PlayerPed adalah verified lama
  sole-variant yang fail batch59/60; `_y` pass =
  regresi tertutup oleh fixture, tetap fail sesudah
  mask = sinyal regresi slice pemilik (Radar/PlayerPed).

## Integrator

1. Regen `cases.inc` (file bersama, di luar izin worker).
2. Rerun grup `save_wave15` saja (399 case).
3. Baca: `_y` per simbol, diagy untuk `_y` crash
   (orig saja = fixture/sink orig; rev saja = kandidat
   badan rev; dua sisi = state bersama).
