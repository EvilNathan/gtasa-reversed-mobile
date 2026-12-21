# Batch52 HUD — mode-14 `_ai`: global basi seed-26 + pensiun veto 91

HEAD `ded8bd3`, verified 15.395/18.265.
Input: `~/workspace/gtasa-results/2026-12-21-batch51/hud_wave15.jsonl`
(2.364 case = 931 pass / 27 fail / 1.406 crash; 656 simbol,
578 pernah pass, 78 belum pernah pass).

## TERAMATI: hasil `_ah` (mode-13)

- 76 case = **17 pass / 1 fail / 58 crash, semua signal 11**.
  Signal-6 hilang total (32 di `_ag`): akar tabrakan callback
  txd batch51 terbukti. 13 simbol signal-6 `_ag` kini pass,
  19 lainnya turun ke crash signal-11 (akar lanjutan).
- 7 simbol pass **pertama kali**, hanya di `_ah`:
  `Menu_MapRender`, `CLoadingScreen::RenderSplash`,
  `CRadar::LoadTextures`, `CWidgetPlayerInfo::DrawWanted`,
  `RenderBreathBar`, `RenderHealthBar`,
  `MobileMenu::PrepareToRender`. Ledger: ketujuhnya masih
  `reversed`, ter-veto 13 case crash varian lama masing-masing.
- Fail `_ah` satu-satunya: `CMenuSystem::FillGridWithCarColours`
  diff @6657 orig=7f rev=00 (sama persis `_z`–`_ag`).
- `CMenuManager::DrawStandardMenus` crash `_ah` tapi pass
  mode rendah (`hud_w15_62_5`): bukan pool belum-pass.

## TERAMATI: regresi 18 simbol mode rendah

Pass stabil batch43–50, crash semua varian batch51:
`Menu_Resume`, `LoadTelemetry`, `Menu_LoadSettings`,
`Menu_LoadSlot`, `Menu_PopulateSaves`,
`CMenuManager::Initialise/LoadSettings/ProcessMissionPackNewGame`,
`CText::LoadMissionPackText`, `CHIDKeyboardPC` C1/C2,
`LoadScreen` ConfirmLoad/Load/C2, `MobileMenu::InitForSave`,
`MainMenuScreen::OnStartGame`,
`StartGameScreen::OnLoadGame/OnDeleteGame`.
Fixture mode rendah tidak berubah di commit batch51
(diff test file hanya seedVariant13 mode≥13 + case `_ah` +
pensiun CheckCodes), dan case regresi jalan sebelum blok
`_ah` di urutan JSONL. Jadi akar di perubahan source
batch51 di luar slice HUD. INFERENSI terkuat: library
`NvFOpen` asset-open baru (cabang relatif kini memanggil
`AAssetManager_open(s_manager, ...)`; cluster regresi =
jalur buka-file menu/save/settings) — BELUM TERBUKTI
(JSONL hanya signal 11, tanpa backtrace; `s_manager`
simbol lokal, tidak bisa disemai fixture). Flag untuk
slice library/integrator; 18 simbol ini tetap masuk pool
`_ai` agar dapat A/B fixture diperkaya.

## Diagnosis akar mode-14 (TERAMATI disasm lib lokal)

Disasm `device-test/build/lib/arm64-v8a/libGTASA.so`
(hash `ab39a4ce…`, bukan target terkunci — alamat cocok
ledger, byte-identity BELUM TERBUKTI): closure GOT
(adrp/ldr → relokasi) 58 simbol crash `_ah` × kGlobs.
Global yang dibaca badan crash tapi tidak pernah di-reset
mode 0..13 (stale dari case sebelumnya di proses induk;
fork-per-case, restore hanya kGlobs), frekuensi crash/pass
`_ah`: `lastDevice` 8/1 (HandleInput mengindeks
`pointerState[lastDevice]` tanpa cek), 
`CPostEffects::pRasterFrontBuffer` 6/0,
`SaveGameStateType` 5/0, `CBrightLights::aBrightLights`
4/0, `CRenderer::ms_lodDistScale` 3/0, plus
`maVertices` plain (beda dari `CSprite2d::maVertices`
mangled yang sudah seed-25), `CMessages::PreviousBriefs`
(pMessage basi diwalk BriefScreen/FlowScreen),
`CModelInfo::ms_modelInfoPtrs` (DrawWeaponIcon deref),
`CTheScripts::pActiveScripts/MissionCleanUp/RadarZoomValue`,
`gString2`, `mapModeOpacity`, `CGame::bMissionPackGame/
currArea`, `AND_AppStarted`, `SigningOutfromApp`,
`CStats::m_ThisStatIsABarChart`,
`CEntryExitManager::ms_exitEnterState`,
`CTimeCycle::m_fShadowSideY`,
`CGameLogic::n2PlayerPedInFocus`.
Callee depth-1 0-pass: `CHID::Implements` 9,
`CAudioEngine::ReportFrontendAudioEvent` 7,
`CHID::IsReleased` 6, `NeedsAmazonDownload` 6 — persis
keluarga 6 HandleInput screen; rantai pastinya
(YesNoScreen ctor PushPending vs audio vs download)
BELUM TERBUKTI per simbol.

Akar terbukti satu: fail FillGrid. Badan membaca
`CVehicleModelInfo::ms_vehicleColourTable` (0x200 B BSS,
diisi runtime dari carcols) yang tidak ada di kGlobs:
orig basi (CarColsNum 0x7f), rev nol. Bukan bug source
HUD — tidak ada fix `source/game/HUD/**` batch ini.

## Fix batch52

Hanya `device-test/native/tests/test_wave15_hud.cpp`:

- Mode-14 `_ai`: **78 case** `runCase(c, idx, 1, 14)` =
  semua simbol belum pernah pass (57 crash `_ah` +
  FillGrid fail + 18 regresi + `Menu_RateGame`/
  `CHIDJoystick::InternalIsPressed` akar library/JNI,
  kali ini ikut pool agar lengkap; indeks/simbol cocok
  JSONL, terverifikasi script).
- Seed 26 kGlobs (mode≥14, seed-only, 22 entri di atas;
  jendela klaim untuk array besar: aBrightLights 0x100
  dari 0x700, PreviousBriefs 0x100 dari 0x3C0,
  ms_modelInfoPtrs 0x200 dari 0x27100). Total kGlobs
  214 entri = 0x15E58 ≤ 0x16000 (cek script).
- `seedVariant14`: tabel warna kendaraan distinct kedua
  sisi (scan FillGrid diskriminatif), nilai init .data
  TERAMATI lib lokal (`SaveGameStateType=6`,
  `ms_lodDistScale=1.2f`, `n2PlayerPedInFocus=2`,
  `mapModeOpacity=1.0f`), memset penuh aBrightLights/
  PreviousBriefs di luar jendela klaim, 64 lane pertama
  ms_modelInfoPtrs = objek fake generik.
- Pensiun veto: **91 case** non-pass 7 simbol
  pass-pertama `_ah` dihapus (13 per simbol), pass `_ah`
  tetap. Case file 2.364 → **2.351** (+78 −91).

## Verifikasi lokal

- Script JSONL × DT_TEST: 78 `_ai` unik, indeks/simbol =
  pool belum-pass persis, mode 14 semua; 91 pensiun tidak
  ada lagi, 7 pass `_ah` tetap; total 2.351 case, tanpa
  nama duplikat; kGlobs 0x15E58 ≤ 0x16000.
- Syntax-check host g++ + NDK 26.2.11394342
  `aarch64-linux-android26-clang++ -O2 -std=c++17 -fPIC
  -Wall -Wextra -Idevice-test/native -fsyntax-only`:
  exit 0 keduanya (3 warning unused-const lama).
- Tanpa commit/push/perangkat/file bersama; `cases.inc`
  tidak disentuh. File kotor lain di tree milik worker
  slice lain, tidak disentuh.

## Potensi + risiko (BELUM TERBUKTI sampai rerun)

- Plafon: 7 klaim pensiun veto + 78 `_ai`. Paling
  terbukti: FillGrid (akar tabel warna pasti) + 7
  pensiun (pass `_ah` sudah terbukti, tinggal rerun
  tanpa veto). Keluarga HandleInput/render dapat jatuh
  ke akar lanjutan (YesNoScreen ctor, audio frontend,
  file/cloud) yang belum terbukti; 18 regresi + 2 akar
  library kemungkinan tetap crash/fail sampai slice
  library fix.
- Risiko false-fail: jendela klaim seed-26 lebih kecil
  dari array asli (mutasi di luar jendela tidak
  ter-restore antar iterasi dalam satu case);
  `SigningOutfromApp` import libSCAnd — seeding sisi
  orig bergantung resolusi simbol loader.
- Verified tidak naik dari kerja lokal.

## Permintaan integrator

1. Regen `cases.inc` (2.351 case).
2. Rerun grup HUD / subset `_ai` + 7 pass `_ah` di perangkat.
3. Apply veto pensiun 7 simbol; klaim hanya dari A/B pass.
4. Triase regresi 18 simbol ke slice library (NvFOpen
   asset-open kandidat utama, BELUM TERBUKTI).
