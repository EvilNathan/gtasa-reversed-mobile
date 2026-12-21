# Batch60 — SAVE (save_wave15)

Basis: HEAD `f99ea01`, rerun batch59
`gtasa-results/2026-12-22-batch59/save_wave15.jsonl`:
**308 pass / 152 crash / 35 fail, 495 case** (TERAMATI;
bukan 309). 305 simbol terklaim: 267 verified pass-only,
34 `reversed` crash/fail, 4 verified ter-veto varian
non-pass. File diubah hanya
`device-test/native/tests/test_wave15_save.cpp` + file ini.
Tanpa commit/perangkat/file bersama. Syntax-check host
`g++ -std=c++17 -fsyntax-only -Wall -Wextra` bersih;
arm64/perangkat BELUM TERBUKTI (integrator).
Label: TERAMATI / INFERENSI / BELUM TERBUKTI.

## Yang dikerjakan

### 1. Pensiun veto (plafon +3, tanpa kode baru)

Pass `_w`, crash base+`_v` (pola batch59-next S1):
`DoGameSpecificStuffBeforeSave` (e83), `CPed::Load`
(e102), `C_PcSave::SaveSlot` (e303) — 6 case base/`_v`
dihapus, `_w` dipertahankan. Syarat rerun: `_w` tetap
pass. Verified ter-veto: `_w` crash
`ScriptGenerateOneEmergencyServicesCar` (e63) dihapus,
`_v` pass dipertahankan.

### 2. Mode baru `_x` (mode 3) untuk 31 reversed + 3 verified sole

Varian base/`_v`/`_w` crash/fail 34 simbol frontier
dipensiunkan; `_x` jadi klaim tunggal
(`save_w15_x_e<entry>`), preseden batch42/58, cakupan
menyempit ke fixture `_x` dinyatakan. `_x` = superset
`_w` (semua gating `g_mode>=2` ikut) +:

- **GOT sink fake kedua DSO** (`installGotFakesX`, pola
  wave41-43): CFileMgr Open/Read/Close/SetDir/Seek/
  GetTotalSize(=0)/Write, OS_FileDelete,
  CStreaming RequestModel/RequestSpecialChar/
  LoadAllRequestedModels/LoadScene(Collision)/
  RemoveInappropriatePedModels, RwRenderStateSet,
  RwIm2D BUGFIX, CShadows::RenderIndicatorShadow,
  CWorld::FindGroundZForCoord, CSprite2d::Delete,
  SaveGameForPause, CTimer Suspend/Resume,
  RwStreamOpen/TexDictionaryStreamWrite/StreamClose,
  ScriptAttachAnimGroupToCharModel, CText::Load,
  CGame::TidyUpMemory, CCamera::Fade,
  CTagManager::UpdateNumTagged, CClothes::RebuildPlayer,
  CPopCycle::Update, CTheZones::FillZonesWithGangColours,
  NVThreadGetCurrentJNIEnv (env palsu, vtable 320 slot
  return handle non-null), WarGameService_EnsureInitialized.
  Fake OpenFile = handle non-null (jalur file-ada).
  Kelemahan dinyatakan: argumen sink tidak dibandingkan
  (driver generik tanpa log sink); slot GOT absen di orig
  (panggilan langsung/inline, pelajaran ProcessShake
  wave55) tidak menggagalkan case — sink asli jalan dan
  hasil crash/fail-nya jujur.
- **Seed terarah** (blok `g_mode>=3` di runEntry):
  AddToListOfConnectedLodObjects (tabel (-1,-1), objek
  kedua slot pool 1 flags=0, arg a!=b — `_w` a==b +
  handleB tabel 0, INFERENSI gerbang handle-sama orig);
  CPedIntelligence::Save (slot0 task fake vtable generik,
  count=1 dua sisi bila quirk +2 hanya saat slot0 null);
  CScriptResourceManager::Load (stream count=1 slot=0
  script=0 model=0 type=0, tanpa Request*);
  CTheScripts Init/Load/Save (stream nol, tabel nol,
  anim-group model -1 `_w` dipertahankan);
  CPedSaveStructure::Extract (struktur nol, 13 senjata
  UNARMED, posisi 10/20/30, ped aux m_pMat valid);
  LoadStreamedScript (stream arg nol);
  StartOrRequestNewStreamedScriptBrain (index 0, entity
  type ped, type 0); ComputeScriptCommandResponse (task
  arg dibedakan dari event nol); LoadMissionScript
  (index 0).
- **CPostEffects::Save khusus** (`runPostEffectsX`):
  Load pola deterministik dulu (CopyValues load=true
  menyamakan 112 statics dua sisi dari stream sama —
  akar fail batch59 work@12 orig=a4 rev=7f / _w @185
  adalah statics tak ter-seed, TERAMATI source), reset
  WorkBufferPos, Save, bandingkan work+glob. 2 iter pola.
- **Diagx** tanpa klaim (`save_w15_diagx_e<entry>_o/_r`,
  27 entry crash-semua-mode): lokalisasi sisi crash `_x`
  yang tersisa. Diag batch37/41/42 dihapus (pertanyaan
  sisi terjawab jsonl batch59); diag_w + kglobs_resolve
  (pass) dipertahankan.

Hasil hitungan: 495 -> **396 case**, klaim tetap 305
simbol persis (terverifikasi skrip vs jsonl), tanpa nama
case duplikat.

## Plafon jujur rerun

- +3 pensiun veto S1 (syarat `_w` pass lagi).
- `_x` pass per simbol = +1 verified (31 reversed);
  yang paling masuk akal hijau dari seed/sink di atas
  (INFERENSI, BELUM TERBUKTI): Highlight x2,
  ScriptDebugCircle2D, RemoveScriptTextureDictionary,
  CPad::CheckPointSave, CScriptResourceManager::Load,
  CPedSaveStructure::Extract, CPostEffects::Save,
  AddToListOfConnectedLodObjects, CPedIntelligence::Save,
  DeleteSlot, SaveTexDictionary, CTheScripts::Init.
- Scope parsial dinyatakan, bukan janji: GenericLoad
  (GetTotalSize=0 berhenti di gerbang awal, bukan
  29-block), CheckDataNotCorrupt (checksum atas stream
  kosong), DoGameSpecificStuffAfterSucessLoad (sink
  di-fake, yang teruji urutan/flag), cloud LIB/War x5
  (JNI env palsu; methodID statis null bisa tetap crash
  — kelas scope koordinator), CreateCarForScript /
  PlayResidentSoundEvent / CMissionCleanup::Process /
  ComputeScriptCommandResponse (sink hilir belum semua
  ter-fake, diagx yang menjawab).
- 3 verified sole-variant non-pass batch59
  (CAutomobile::Save `_w` fail work@72 orig=00 rev=2a,
  CRadar::Save base fail work@38 orig=c0 rev=00,
  StartOrRequest...WithThisName base crash) kini klaim
  `_x`; varian lama mereka sudah dipensiunkan batch42
  sebagai non-pass dan sole-variant-nya dulu pass —
  INFERENSI regresi source atau drift live-state sejak
  verified. Bila `_x` tetap fail/crash: jangan pensiunkan
  klaimnya, itu sinyal regresi untuk slice pemilik
  (Vehicle/Radar/ScriptsForBrains), bukan fixture.

## Source fix — dicatat saja, tidak diedit

- `CTheScripts::AddToListOfConnectedLodObjects`
  (0x3FFB84, Scripting 1): bila `_x` a!=b tetap fail
  slot0 tidak ditulis orig, badan rev interleaved
  (duplikat+slot -1 satu loop) vs orig dua fase
  (batch42) adalah kandidat fix TheScripts.cpp sesudah
  disasm. Bila `_x` pass, akar batch59 adalah fixture
  a==b, bukan badan.
- `CPedIntelligence::Save` (0x577574): bila `_x` slot0
  terisi tetap beda count, syarat +2 rev terbalik/beda;
  disasm sebelum edit PedIntelligence.cpp, jangan tebak
  arah dari log.
- `CPlayerPed::Save` (0x577390): fail `_w` work@420
  orig=4c rev=90 = byte ekor blok CPedSaveStructure
  0x1A4; `_x` tidak mengubah seed-nya (sengaja).
  Disasm ekor Construct 0x576758 + layout 0x1A0 dulu;
  mask byte hanya bila terbukti padding murni.

## Integrator

1. Regen `cases.inc` (file bersama, di luar izin worker).
2. Rerun grup `save_wave15` saja (396 case).
3. Baca: `_w` S1 (plafon +3), `_x` per simbol, diagx
   untuk `_x` crash (sisi orig saja = fixture/sink orig
   belum sah; rev saja = kandidat badan rev; dua sisi =
   state bersama belum konsisten).
