# Batch56 HUD — mode-18 `_am`, pensiun veto 413, 3 fix source

Basis: HEAD `312c448`, verified 15.498/18.265.
Batch55: `hud_wave15` 2.524 case = 1.002 pass /
63 fail / 1.458 crash / 1 timeout, 656 simbol,
55 belum pernah pass. Tidak ada klaim verified di
sini; verified hanya dari rerun A/B di perangkat
oleh integrator sesudah regen `cases.inc`. Tanpa
commit/push/perangkat/file bersama/samptest/lib/
aset/TARGET.md; syntax-check NDK saja (bawah).
File kotor slice lain di tree (coremath, Camera)
tidak disentuh.

## Triase batch55 (TERAMATI dari jsonl)

- Mode-17 `_al` (54 case): **13 pass / 15 fail /
  26 crash**. 13 pass pertama: Menu_NewGame,
  CLoadingScreen DoPCScreenChange/Update/
  DisplayNextSplash/DisplayPCScreen/
  DoPCTitleFadeIn/FadeOut, SettingsBeforeStarting-
  Game, CWidgetRegionRhythmSelect::Update,
  KeyboardMappingSelection::HandleInput,
  ActionSelection::HandleInput,
  StartGameScreen::OnNewGameCheck,
  Menu_DrawLoadScreen.
- Pensiun veto: **413 varian non-pass** dihapus,
  klaim pass dipertahankan semua (terverifikasi
  script). Rincian: 221 dari 13 pass-pertama
  `_al`, 64 dari 4 pass-pertama `_ak`
  (Menu_SwitchOnFromGame, DebugReload, CreateAll,
  CWidgetRegionSprint::Update), 45 dari 3
  pass-pertama `_aj` (Menu_SwitchOffToGame,
  MainMenuScreen::OnResume, MobileMenu::Exit),
  72 dari 11 simbol pass lama yang ledger-nya
  masih `reversed` (CMenuSystem Display/
  DisplayStandardMenu/DisplayGridMenu,
  CMenuManager DisplaySlider/DisplayHelperText/
  DrawStandardMenus/DrawQuitGameScreen/
  PrintRadioStationList, CRadar DrawRadarMask/
  DrawAreaOnRadar, DrawWeaponIcon), 4 DrawAmmo
  (sudah verified; varian `_ak`/`_al` fail pola
  alamat). Total simbol ter-veto yang dibersihkan:
  31 + DrawAmmo.
- 55 belum pernah pass semuanya dapat varian
  mode-18 `_am`: 39 non-pass `_al` yang belum
  pass (26 crash + 13 fail; 2 fail `_al` lain =
  DrawAmmo/DrawWeaponIcon sudah pass) + **16
  CMenuSystem yang selama ini hanya punya
  base/`_v`** (Find/GetCarColourFromGrid,
  GetMenuPosition, HighlightOneItem, Input,
  IsCarColourInGrid, SetActiveMenuItem,
  SetColumnHeader/Orientation/Width, SetDPadInput,
  SetHeaderOrientation, ActivateOneItem,
  InsertMenu, InsertOneMenuItem(+WithNumber);
  indeks e148-e161, e349, e353-e355).
  Case 2.524 -> **2.166** (-413 +55).

## Akar fail `_al` (label jujur)

- TERAMATI+disasm (FillGrid): tabel all-100
  mode-17, diff @6658 CarColsNum[2] orig=7f
  rev=80. Simulasi algoritma rev = [0,127,128,..],
  orig = [0,127,127,..]. Disasm lib lokal
  0x521614-0x521654: jalur overflow-accept jatuh
  ke blok accept yang menolkan register
  next-colour w11 (0x52162c), sama seperti jalur
  used==0; rev menyetel colour=int8(128)=-128.
  Fix: overflow accept `colour = 0`.
- TERAMATI (CMenuManager C1/C2): log
  SetFxQuality orig=2 rev=0. Deklarasi rev
  `FxSetQuality(int32)` kehilangan `this` member
  Fx_c, kualitas mendarat di register this.
  Fix: `FxSetQuality(gFxRaw, n)` +
  `FxGetQuality(gFxRaw)` (kelas bug sama).
- TERAMATI (Menu_MapUpdate/MapInitPause/
  CRadar::StreamRadarSections): GetTexture
  orig=radar26/radar25/radar00.. rev kosong.
  Rev Radar.cpp mendeklarasikan GetTexture
  non-static (`database->GetTexture(name)`,
  pointer database jadi argumen nama); orig +
  header kanonis: static. Fix deklarasi+panggilan.
  Sisa beda MapUpdate/MapInitPause (GetWheel
  orig 3x vs rev 2x) BELUM TERBUKTI terpisah dari
  akar ini; `_am` yang membedakan.
- TERAMATI (DrawAmmo/DrawWeaponIcon): argumen
  GetWeaponInfo type = pola alamat berbeda per
  sisi (522357248 vs 522623488); lane weapon ped
  argumen (aux+0xA00) tidak ter-seed sesudah
  varian terakhir. seedVariant18 menyetel
  slot/type/clip/total = 0/22/12/60 paling akhir.
- Library (bukan source HUD): Menu_RateGame
  (OpenLink obj vs NewStringUTF+OpenLink),
  OS_ApplicationPreinit + CHIDJoystick::
  InternalIsPressed (GetDeviceInfo(1) orig saja)
  — sama batch53-55, triase slice library.
- BELUM TERBUKTI: CHud::DrawRadar, CRadar::
  DrawMap/DrawRadarMap, MobileMenu::InitForPause
  — jni-log identik sampai batas truncasi detail;
  divergensi sesudahnya tidak terlihat dari jsonl.

## Akar crash `_al` 26 + mode-18

Closure GOT lib lokal (disasm badan crash,
frekuensi callee langsung): CRGBA ctor 11,
CText::Get 9, CFont SetScale 6 / SetFontStyle 5 /
SetColor 5 / SetOrientation 5 / PrintString 5
(sudah patch) / SetWrapx 4, CHID::Implements 6,
MenuScreen::DrawTextDirect 5, CHID::IsReleased
4, NeedsAmazonDownload 4, operator new 4,
ReportFrontendAudioEvent 4 (sudah patch),
CFileMgr SetDirMyDocuments 3 / SetDir 3 /
OpenFile 2 / CloseFile 2, CachePlayerControls 3,
CHudColours::GetRGBA 3.

`installMode18` GOT-patch 61 sink di kedua DSO
dengan fake pencatat jniLog (kontrak ciptaan
seperti mode-16/17, bukan bukti font/GL/file
nyata): CRGBA C1/C2 (menulis byte warna persis),
CText::Get (GXT dari key), 16 CFont setter/getter,
5 CHID, NeedsAmazonDownload/IsSCCloudAvailable
(=0), Cache/RestorePlayerControls, 4 CFileMgr
(OpenFile=0, jalur file-absen kedua sisi),
MenuScreen DrawTextDirect/DrawText/DrawSprite x3/
DrawQuad x3/DrawBack/DrawSlider, CHudColours
GetRGBA/GetRGB, AsciiToGxtChar (konversi persis),
CMessages InsertNumber/String, CTimer
Start/EndUserPause, RsCameraBeginUpdate,
SetAndroidPaused, Left/Right/Up/DownPressed (=0),
GetControllerSettingTextWithOrderNumber,
CheckSlotDataValid (=0), CMissionCleanup::Process,
CTouchInterface::SetupLayoutObjects.

`seedVariant18`: weapon ped argumen (atas),
selection generik aux+0x6E00 OnSelect/data/
titleTag, blok RwEngineInstance aux+0x2200 semua
lane fn generic (termasuk +0x228 transform yang
dipanggil SaveStatsToFile) + glob diarahkan ke
sana. Seeding/argumen mode<18 tidak berubah.

BELUM TERBUKTI: CharSelectScreen ctor /
SelectScreen::AddItem / MobileMenu::ProcessPending
sengaja TIDAK di-patch (badan nyata); crash
HandleInput/Render dapat jatuh ke sana atau ke
heap operator new. DrawFrontEnd/DrawWindow/
DrawController* dapat jatuh ke lane tekstur
FrontEndMenuManager di luar jendela seed.

## Perubahan

- `source/game/HUD/MenuSystem.cpp`: FillGrid
  overflow accept colour=0.
- `source/game/HUD/MenuManager.cpp`: FxSetQuality/
  FxGetQuality this=g_fx (8 titik panggilan).
- `source/game/HUD/Radar.cpp`: GetTexture static.
- `device-test/native/tests/test_wave15_hud.cpp`:
  header batch56, installMode18+seedVariant18+
  dispatch mode 18, 413 case veto dipensiunkan,
  55 case `_am` baru.
- `device-test/proposals/batch56/hud.md` — file ini.

## Verifikasi lokal

- Script jsonl x DT_TEST: 2.166 case unik tanpa
  duplikat; 55 `_am` indeks/simbol = pool
  belum-pass persis, mode 18 semua; 413 pensiun
  tidak ada lagi; 31 simbol ter-veto + DrawAmmo
  masing-masing masih punya klaim pass di file.
- Syntax-check NDK 26.2.11394342
  `aarch64-linux-android26-clang++ -O2 -std=c++17
  -fPIC -Wall -Wextra -Idevice-test/native
  -fsyntax-only test_wave15_hud.cpp`: exit 0
  (3 warning unused-const lama).
- Syntax-check NDK sama untuk MenuSystem.cpp,
  MenuManager.cpp, Radar.cpp (`-Isource`): OK
  ketiganya.

## Permintaan integrator

1. Regen `cases.inc` (2.166 case hud_wave15).
2. Rerun grup HUD di perangkat; klaim hanya dari
   A/B pass + apply veto (plafon pensiun 31
   simbol + 55 `_am`).
3. Triase library: Menu_RateGame /
   OS_ApplicationPreinit / InternalIsPressed
   jni-log tetap fail sampai slice library fix.
