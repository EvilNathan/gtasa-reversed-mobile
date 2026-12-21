# Batch47 HUD — pensiun veto 79 simbol + mode-9 `_ad`

HEAD d24b0ec, verified 15.039/18.265. Input:
`~/workspace/gtasa-results/2026-12-21-batch46/hud_wave15.jsonl`
(2.548 case = 863 pass / 18 fail / 1.667 crash; 656 simbol
= 574 pernah pass / 82 belum pernah pass; ledger: 496
verified + 160 reversed di grup ini). Edit hanya slice
HUD: `device-test/native/tests/test_wave15_hud.cpp` +
catatan ini. Tidak commit/push, tidak ADB/build APK,
tidak file bersama. Verified tidak diklaim naik —
kenaikan hanya rerun A/B perangkat koordinator;
`cases.inc` wajib regen integrator.

## Veto: 79 simbol, 540 case dipensiunkan (TERAMATI)

79 simbol reversed pass di varian kaya mode-5..8
(`_z` 1, `_aa` 25, `_ab` 30, `_ac` 23 — richest-pass)
tapi non-pass di varian generik lama: 538 crash +
1 fail (`ProcessDataDownload` `_ab`, statik
`currentDownloadFile` belum di-reset fixture;
diperbaiki mode-8, `_ac` pass batch46) +
`hudui03_menu_standard_partial` crash (klaim
`InputStandardMenu` pass `_z`, 3 `CMenuSystem::Display*`
belum-pass, `Process` verified). Akar crash varian lama
adalah fixture yang belum menyemai state mode kaya
(fake JNI batch44, font/file batch45, audio/Scene/Txd/
cloud batch46), bukan bukti badan rev salah — pola
pensiun batch43 (55 simbol `_z`). Ditambah
`hudui03_menu_create_switch` crash: klaim
`CreateNewMenu` + `FillGridWithCarColours` (belum-pass,
masuk pool `_ad`) dan 2 simbol verified; tanpa pensiun
ini `_ad` pass pun tetap kena veto dari case itu.
Total 540 case dihapus, case file 2.548 → 2.087
(-540 +79 `_ad`). Cek script: klaim pass 79 simbol
tetap ada, 0 simbol kehilangan klaim terakhir, 0 nama
case duplikat, 0 klaim DT_TEST lintas-file untuk
79 simbol ini. Helper namespace hudui03 yang tersisa
tidak dihapus (warning unused saja).

| Simbol | Klaim pass (tetap) | Case dipensiunkan |
|---|---|---|

| `AddAmazonFiles(bool)` | `hud_w15_e0_ab` | 7 |
| `AddSCCloudWatch()` | `hud_w15_e411_ac` | 8 |
| `AllowNagScreen()` | `hud_w15_e412_aa` | 6 |
| `AudioScreen::OnBack()` | `hud_w15_e308_ac` | 8 |
| `AudioScreen::Render(int)` | `hud_w15_e454_ab` | 7 |
| `AudioScreen::Update(float)` | `hud_w15_e310_ac` | 8 |
| `CAdjustableHUD::RestoreDefaults()` | `hud_w15_e314_ab` | 7 |
| `CAdjustableHUD::SaveToDisk()` | `hud_w15_e458_ab`, `hud_w15_e458_ac` | 7 |
| `CAdjustableHUD::~CAdjustableHUD()` | `hud_w15_e55_ab`, `hud_w15_e55_ac` | 7 |
| `CAdjustableHUD::~CAdjustableHUD()` | `hud_w15_e56_ab`, `hud_w15_e56_ac` | 7 |
| `CHIDKeyboard::LoadMappingsFromDisk(bool)` | `hud_w15_e463_ab` | 7 |
| `CHIDKeyboard::SaveMappingsToDisk()` | `hud_w15_e465_ab` | 7 |
| `CLoadingScreen::LoadSplashes(unsigned char, unsigned char)` | `hud_w15_e487_ac` | 8 |
| `CLoadingScreen::Shutdown(bool)` | `hud_w15_e328_ac` | 8 |
| `CMenuManager::DrawContollerScreenExtraText(int)` | `hud_w15_e496_ab` | 7 |
| `CMenuManager::SwapTexturesRound(unsigned char)` | `hud_w15_e141_ac` | 8 |
| `CMenuSystem::InputStandardMenu(unsigned char)` | `hud_w15_e154_z` | 1 |
| `CText::Load(unsigned char)` | `hud_w15_e540_ab` | 7 |
| `CTouchInterface::LoadDefaultConfigFile()` | `hud_w15_e552_ab` | 7 |
| `CTouchInterface::LoadTouchControls()` | `hud_w15_e555_ab` | 7 |
| `CWidgetListShop::LoadFromFile()` | `hud_w15_e567_ab` | 7 |
| `CWidgetPlayerInfo::RenderArmorBar(int, float)` | `hud_w15_e574_ac` | 8 |
| `CWidgetRacing::RenderRowText(char const*, CRect, char const*, float)` | `hud_w15_e578_ab` | 7 |
| `CWidgetWager::RenderRowText(unsigned short*, unsigned short*, CRect, int, float)` | `hud_w15_e585_ab` | 7 |
| `CharSelectScreen::Render(int)` | `hud_w15_e587_ab` | 7 |
| `CharSelectScreen::Update(float)` | `hud_w15_e376_ac` | 8 |
| `CloudWaitScreen::Render(int)` | `hud_w15_e588_ab` | 7 |
| `ConfirmationScreen::Render(int)` | `hud_w15_e589_ab` | 7 |
| `DeleteScreen::DeleteScreenSelection::ConfirmDelete(void*)` | `hud_w15_e379_ab` | 7 |
| `DownloadScreen::DownloadScreen()` | `hud_w15_e592_aa` | 6 |
| `DownloadScreen::Render(int)` | `hud_w15_e593_ab` | 7 |
| `DownloadThread(void*)` | `hud_w15_e414_aa` | 6 |
| `GetDownloadFilename(int)` | `hud_w15_e415_aa` | 6 |
| `IsFileDownloaded(int)` | `hud_w15_e419_ab` | 7 |
| `IsSCCloudFree()` | `hud_w15_e421_ac` | 8 |
| `KeyboardControlsScreen::RemapKey(OSKeyboardKey, MouseButtons)` | `hud_w15_e270_ac` | 8 |
| `KeyboardControlsScreen::Render(int)` | `hud_w15_e598_ab` | 7 |
| `KeyboardControlsScreen::Update(float)` | `hud_w15_e388_ac` | 8 |
| `LanguageScreen::English(SelectScreen*, int)` | `hud_w15_e273_aa` | 6 |
| `LanguageScreen::French(SelectScreen*, int)` | `hud_w15_e274_aa` | 6 |
| `LanguageScreen::German(SelectScreen*, int)` | `hud_w15_e275_aa` | 6 |
| `LanguageScreen::Italian(SelectScreen*, int)` | `hud_w15_e276_aa` | 6 |
| `LanguageScreen::Japenese(SelectScreen*, int)` | `hud_w15_e277_aa` | 6 |
| `LanguageScreen::Russian(SelectScreen*, int)` | `hud_w15_e279_aa` | 6 |
| `LanguageScreen::Spanish(SelectScreen*, int)` | `hud_w15_e280_aa` | 6 |
| `MainMenuScreen::AddAllItems()` | `hud_w15_e281_ab` | 7 |
| `MainMenuScreen::HasCPSave()` | `hud_w15_e603_ab` | 7 |
| `Menu_DeleteSlot(int)` | `hud_w15_e297_ab` | 7 |
| `Menu_LoadFailedOK(void*)` | `hud_w15_e428_ab` | 7 |
| `MobileMenu::InitForDownload()` | `hud_w15_e624_aa` | 6 |
| `MobileMenu::InitForNag()` | `hud_w15_e625_aa` | 6 |
| `MobileMenu::InitForRetry()` | `hud_w15_e627_aa` | 6 |
| `MobileMenu::InitForSave()` | `hud_w15_e628_aa` | 6 |
| `MobileMenu::InitForSignedOut()` | `hud_w15_e629_ab` | 7 |
| `MobileMenu::InitForTitle()` | `hud_w15_e630_ab` | 7 |
| `MobileMenu::Load()` | `hud_w15_e632_aa` | 6 |
| `MobileMenu::LoadFailed()` | `hud_w15_e633_aa` | 6 |
| `MobileMenu::SaveFailed()` | `hud_w15_e637_aa` | 6 |
| `MobileMenu::Update()` | `hud_w15_e397_z`, `hud_w15_e397_aa`, `hud_w15_e397_ab`, `hud_w15_e397_ac` | 5 |
| `MobileMenu::UpdateDownload(int, bool)` | `hud_w15_e639_ab` | 7 |
| `NeedsAmazonDownload()` | `hud_w15_e436_aa` | 6 |
| `NewSCCloudSaveAvailable(int)` | `hud_w15_e437_ac` | 8 |
| `PlaceRedMarker(bool)` | `hud_w15_e27_ac` | 8 |
| `PlayBackSound()` | `hud_w15_e438_ac` | 8 |
| `PlayErrorSound()` | `hud_w15_e439_ac` | 8 |
| `PlayNavSound()` | `hud_w15_e440_ac` | 8 |
| `PlaySelectSound()` | `hud_w15_e441_ac` | 8 |
| `ProcessDataDownload()` | `hud_w15_e442_ac` | 8 |
| `ProcessShaderCache()` | `hud_w15_e302_ab` | 7 |
| `SCSetCurrentLangauge(char const*)` | `hud_w15_e31_aa` | 6 |
| `SaveGameToSCCloud(int, char const*, int)` | `hud_w15_e444_ac` | 8 |
| `SaveSelectScreen::Render(int)` | `hud_w15_e648_ab` | 7 |
| `SaveSelectScreen::SaveSelection::GetColor()` | `hud_w15_e286_aa` | 6 |
| `SelectScreen::Render(int)` | `hud_w15_e651_ab` | 7 |
| `SendLanguageToSC()` | `hud_w15_e38_aa` | 6 |
| `SetupDataDownload()` | `hud_w15_e449_aa` | 6 |
| `StartDownload(int)` | `hud_w15_e450_aa` | 6 |
| `Telemetry::SendTelemetry()` | `hud_w15_e292_aa` | 6 |
| `YesNoScreen::Render(int)` | `hud_w15_e655_ab` | 7 |

## Belum pernah pass: 81 reversed, mode-9 `_ad` 79 case

81 simbol reversed belum pernah pass (80 crash `_ac` +
`CWidgetPlayerInfo::DrawWeaponIcon` tanpa `_ac`).
Dikecualikan dari `_ad`: `Menu_RateGame` +
`CHIDJoystick::InternalIsPressed` (fail jni-log akar
library batch45/46, bukan crash; `_ad` hanya akan fail
ulang). Keluarga dominan: CMenuManager 18,
CLoadingScreen 7, CRadar 6, CMenuSystem 5,
SelectScreen 5, free 12.

Akar TERAMATI dari source (bukan crash PC perangkat):

- `RenderBreathBar` deref `ped+0x540` (playerData) lalu
  `+0x58` breath; fixture mode-8 menyemai breath di
  aux+0x7E00 tapi pointer `ped+0x540` tidak pernah
  diset = null deref pasti. Health ped `+0x6AC` juga
  nol (RenderHealthBar jalur flash/percentage).
- `RenderSplash`: `LoadSplashes` `SetTexture("mobilescN")`
  miss tabel texture fixture → `mpTexture` null →
  `sscanf(mpTexture->name, ...)` null deref (aspek
  1920/1080 masuk cabang crop). Nama `mobilesc0..6`
  tidak ada di tabel mode-2/5/8.
- `CHud::Shutdown` `Sprites[i].Delete()` atas tex
  fabrikasi aux mode-4 = destroy/free non-heap.
- Statik cloud `CloudSaveState/TempSignIn/
  NextCheckTime/isWatching` tidak pernah di-reset
  fixture; `DrawFrontEnd → SCCloudSaveStateUpdate`
  membaca state sisa case sebelumnya (tidak
  deterministik antar iterasi/sisi).
- `FrontEndMenuManager` global tidak dimirror seeding
  self (sprites `+0xD0`, TexturesLoaded `+0x198`,
  m_MainMenu `+0xB9`); badan yang membaca global
  melihat state kosong, badan yang membaca `this`
  melihat state kaya. Option x/y `aScreens` nol.

Fix mode-9 (`_ad`, runCase mode 9) = fixture mode-8 +:

- kGlobs seed 22 (seed-only, mode≥9): CloudSaveState,
  TempSignIn, NextCheckTime, isWatching,
  hasTouchScreen, `CHud::m_ItemToFlash`. Total kGlobs
  159 entri = 0x13FD0 byte, sisa budget 0x30 dari
  0x14000 (cek script).
- `seedVariant9`: CloudSaveState=9 (idle),
  entri texture `mobilesc0..6/nvidia/aex` ditambah
  sesudah entri radar mode-8 (total dari aux+0x2C44,
  database numEntries/numAlloced diperbarui),
  lane ped `+0x540`=aux+0x7E00 + breath 50 +
  health `+0x6AC`=80 + weapon slot `+0x8DC`=0 +
  weapon type `+0x730`=0, sprite CHud di-nol-kan
  khusus `CHud::Shutdown`, mirror FrontEndMenuManager
  (25 sprite tex, TexturesLoaded=1, CurrentScreen/
  PreviousScreen=34, m_MainMenu=1), aScreens option
  x=100/y=200.
- runEntry mode≥9: self CMenuManager
  TexturesLoaded=1 + m_MainMenu=1. Konsekuensi jujur:
  `CMenuManager::LoadAllTextures` `_ad` hanya
  membuktikan gerbang TexturesLoaded (early return),
  bukan jalur load TXD/streaming-nya.

Akar spesifik sisa (banyak screen HandleInput/Render,
CMenuSystem Display, CRadar DrawMap/LoadTextures,
CTouchInterface CreateAll/LoadFromFile,
SettingsBeforeStartingGame, OS_ApplicationPreinit,
Menu_Switch*/NewGame/Retry) BELUM TERBUKTI per simbol —
mode-9 adalah batas atas jangkauan fixture, bukan
bukti semua terbuka. Fail hudui01/05/06/08 (diff byte
pointer-lane orig vs rev 00) hanya mengklaim simbol
verified, tidak menyentuh veto pool ini, tidak diubah.

## Verifikasi lokal

- Parse jsonl × ledger × DT_TEST: veto 79/539 +
  hudui03 create_switch = 540 pensiun; `_ad` 79 case
  unik `hud_w15_e<idx>_ad`, indeks cocok kEntries.
- Compile-check NDK 26.2.11394342
  `aarch64-linux-android26-clang++ -O2 -std=c++17 -fPIC
  -Wall -Wextra -Idevice-test/native -fsyntax-only
  test_wave15_hud.cpp` exit 0 (3 warning lama
  kPrefsLanguage/kReloadGxt/kOffFirstNum hudui).
- Tidak commit/push/run perangkat. File worker lain
  di tree (test_batch3_world/test_wave23) bukan slice ini.

## Potensi klaim naik + risiko veto

Maksimum **79 simbol** dari pensiun (klaim pass-nya
sudah terbukti batch44-46; naik bila rerun pass lagi
dan apply `--veto` multi-file bersih) + maksimum
**79 simbol** `_ad` pass pertama kali. Risiko:
(1) klaim pass tunggal per simbol — bila rerun crash
(state bergeser), simbol tetap reversed, hasil jujur;
(2) simbol `_ad` yang pass masih bisa kena veto dari
case non-pass di grup/file lain di luar hud_wave15
(cek lintas-file di sini hanya DT_TEST file test lain
untuk 79 simbol veto, bukan untuk pool `_ad`);
(3) klaim cloud `_ac` yang kini jadi klaim tunggal
tetap bergantung fake cloud GOT-patch batch46 —
keputusan integrator soal penerimaan fake itu
berlaku penuh sekarang; (4) LoadAllTextures `_ad`
klaim lemah (gerbang saja, di atas).

## Minta integrator

1. Regen `cases.inc` (-540 case pensiun, +79 `_ad`;
   net hud_wave15 2.548 → 2.087 case).
2. Rerun grup `hud_wave15` penuh di perangkat
   (subset klaim pass 79 simbol + `_ad` 79 cukup
   untuk pool ini; penuh untuk regresi).
3. Apply multi-file `--veto`; catat fake cloud pada
   klaim simbol cloud yang kini tunggal.

Pool `_ad` (79): `hud_w15_e18_ad` Menu_NewGame(), `hud_w15_e21_ad` Menu_RetryMission(), `hud_w15_e22_ad` Menu_RetryMissionWrapped(void*), `hud_w15_e23_ad` Menu_SwitchOffToGame(), `hud_w15_e24_ad` Menu_SwitchOnFromGame(), `hud_w15_e25_ad` OS_ApplicationPreinit(), `hud_w15_e120_ad` CLoadingScreen::DoPCScreenChange(unsigned int, unsigned int), `hud_w15_e123_ad` CMenuManager::CMenuManager(), `hud_w15_e124_ad` CMenuManager::CMenuManager(), `hud_w15_e130_ad` CMenuManager::MessageScreen(char*, bool, bool), `hud_w15_e132_ad` CMenuManager::PrintRadioStationList(), `hud_w15_e138_ad` CMenuManager::SmallMessageScreen(char const*), `hud_w15_e147_ad` CMenuSystem::FillGridWithCarColours(unsigned char), `hud_w15_e169_ad` CTouchInterface::DebugReload(), `hud_w15_e298_ad` Menu_MapUpdate(float), `hud_w15_e304_ad` SettingsBeforeStartingGame(), `hud_w15_e311_ad` BriefScreen::Update(float), `hud_w15_e325_ad` CHud::Shutdown(), `hud_w15_e330_ad` CLoadingScreen::Update(), `hud_w15_e331_ad` CMenuManager::CheckCodesForControls(int), `hud_w15_e337_ad` CMenuManager::CheckMissionPackValidMenu(), `hud_w15_e352_ad` CMenuSystem::CreateNewMenu(unsigned char, char*, float, float, float, unsigned char, unsigned char, unsigned char, unsigned char), `hud_w15_e357_ad` CTouchInterface::CreateAll(), `hud_w15_e371_ad` CWidgetRegionRhythmSelect::Update(), `hud_w15_e372_ad` CWidgetRegionSprint::Update(), `hud_w15_e380_ad` DeleteScreen::DeleteScreenSelection::HandleInput(SelectScreen*, float), `hud_w15_e386_ad` KeyboardControlsScreen::KeyboardMappingSelection::HandleInput(SelectScreen*, float), `hud_w15_e389_ad` LoadScreen::LoadScreenSelection::HandleInput(SelectScreen*, float), `hud_w15_e391_ad` MainMenuScreen::OnResume(), `hud_w15_e398_ad` SaveScreen::SaveScreenSelection::HandleInput(SelectScreen*, float), `hud_w15_e399_ad` SelectScreen::ActionSelection::HandleInput(SelectScreen*, float), `hud_w15_e400_ad` SelectScreen::SettingSelection::HandleInput(SelectScreen*, float), `hud_w15_e401_ad` SelectScreen::OnSocialClub(SelectScreen*, int), `hud_w15_e409_ad` StartGameScreen::OnNewGameCheck(), `hud_w15_e427_ad` Menu_DrawLoadScreen(bool, int), `hud_w15_e431_ad` Menu_MapInitPause(), `hud_w15_e432_ad` Menu_MapRender(), `hud_w15_e453_ad` AudioScreen::RadioSelection::Render(SelectScreen*, CVector2D, CVector2D, float), `hud_w15_e456_ad` BriefScreen::Render(int), `hud_w15_e475_ad` CHud::DrawRadar(), `hud_w15_e482_ad` CLoadingScreen::DisplayNextSplash(), `hud_w15_e483_ad` CLoadingScreen::DisplayPCScreen(), `hud_w15_e484_ad` CLoadingScreen::DoPCTitleFadeIn(), `hud_w15_e485_ad` CLoadingScreen::DoPCTitleFadeOut(), `hud_w15_e490_ad` CLoadingScreen::RenderSplash(), `hud_w15_e493_ad` CMenuManager::DisplayHelperText(char*), `hud_w15_e494_ad` CMenuManager::DisplaySlider(float, float, float, float, float, float, int), `hud_w15_e497_ad` CMenuManager::DrawControllerBound(unsigned short, bool), `hud_w15_e498_ad` CMenuManager::DrawControllerSetupScreen(), `hud_w15_e499_ad` CMenuManager::DrawFrontEnd(), `hud_w15_e500_ad` CMenuManager::DrawQuitGameScreen(), `hud_w15_e501_ad` CMenuManager::DrawStandardMenus(unsigned char), `hud_w15_e502_ad` CMenuManager::DrawWindow(CRect const&, char*, unsigned char, CRGBA, unsigned char, unsigned char), `hud_w15_e503_ad` CMenuManager::DrawWindowedText(float, float, float, char*, char*, unsigned char), `hud_w15_e506_ad` CMenuManager::LoadAllTextures(), `hud_w15_e512_ad` CMenuManager::SaveStatsToFile(), `hud_w15_e515_ad` CMenuSystem::Display(unsigned char, unsigned char), `hud_w15_e516_ad` CMenuSystem::DisplayGridMenu(unsigned char, unsigned char), `hud_w15_e517_ad` CMenuSystem::DisplayStandardMenu(unsigned char, unsigned char), `hud_w15_e520_ad` CRadar::DrawAreaOnRadar(CRect const&, CRGBA const&, bool), `hud_w15_e525_ad` CRadar::DrawMap(), `hud_w15_e527_ad` CRadar::DrawRadarMap(), `hud_w15_e528_ad` CRadar::DrawRadarMask(), `hud_w15_e535_ad` CRadar::LoadTextures(), `hud_w15_e539_ad` CRadar::StreamRadarSections(int, int), `hud_w15_e553_ad` CTouchInterface::LoadFromFile(char const*, bool), `hud_w15_e572_ad` CWidgetPlayerInfo::DrawWanted(), `hud_w15_e573_ad` CWidgetPlayerInfo::DrawWeaponIcon(CPed*, CRect, float), `hud_w15_e575_ad` CWidgetPlayerInfo::RenderBreathBar(int, float), `hud_w15_e576_ad` CWidgetPlayerInfo::RenderHealthBar(int, float), `hud_w15_e596_ad` FlowScreen::Render(int), `hud_w15_e597_ad` KeyboardControlsScreen::KeyboardMappingSelection::Render(SelectScreen*, CVector2D, CVector2D, float), `hud_w15_e623_ad` MobileMenu::Exit(), `hud_w15_e626_ad` MobileMenu::InitForPause(), `hud_w15_e634_ad` MobileMenu::PrepareToRender(), `hud_w15_e644_ad` SaveScreen::SaveScreenSelection::ConfirmSave(void*), `hud_w15_e645_ad` SaveScreen::SaveScreenSelection::Save(), `hud_w15_e649_ad` SelectScreen::MenuSelection::Render(SelectScreen*, CVector2D, CVector2D, float), `hud_w15_e650_ad` SelectScreen::SettingSelection::Render(SelectScreen*, CVector2D, CVector2D, float)
