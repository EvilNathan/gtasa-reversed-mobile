# Batch43 — veto-hud: pensiun varian generik hud_wave15 (55 simbol)

HEAD `78365c3`, verified 14.496/18.265. Host saja, tanpa
ADB/perangkat, tidak commit/push. File diubah:
`device-test/native/tests/test_wave15_hud.cpp` + file ini.
CMakeLists/cases.inc/ledger/docs/TARGET/samptest tidak
disentuh. **cases.inc wajib regen integrator** (266 case
dihapus). Label: TERAMATI = parse/jsonl/ledger langsung;
INFERENSI = penilaian; BELUM TERBUKTI = butuh rerun.

## 1. Pool dan bukti (TERAMATI)

Run hud_wave15 terakhir di arsip
`~/workspace/gtasa-results/2026-12-19-58cd5be/hud_wave15.jsonl`:
2.420 case = 778 pass / 19 fail / 1.623 crash (5 case
hudui03/standard dari file lain; 2.415 case file ini).
Parse `DT_TEST` file ini × status ledger
(`ledger/status-overrides.csv`) × hasil run itu:
656 simbol terklaim (442 verified, 214 reversed);
**55 simbol reversed pass di varian kaya tapi non-pass
di varian generik lama** — persis pool hud INVENTORY
batch42 §4/§6.1 dan Cluster 1 `proposals/batch38/world-hud.md`.
Pola: 52 simbol pass hanya `_z` (mode-5 enriched),
5 varian lama (base/`_v`/`_w`/`_x`/`_y`) crash semua
(49 simbol) atau crash+fail (3 simbol:
CWidgetList ctor fail `_w`/`_x`/`_y`, CWidgetListShop
C1/C2 fail `_y` — tail ItemData, pass `_z` sesudah
masking tail);
3 CRadar (DrawBlips/ShowRadarTrace/
ShowRadarTraceWithHeight) pass `_w`/`_x`/`_y`/`_z`,
crash base+`_v`. `--veto` apply_verified memblokir
55 simbol ini walau varian kaya lulus A/B perangkat.

Akar crash varian generik sudah terdiagnosis di header
adapter (TERAMATI dari source, ditulis triage r19):
`registered[]` kosong → GetTexture deref nullptr;
renderQueue tak ter-seed → push queue null; pure-virtual
FindUVsFromMapping/GetName → abort signal 6; FILE* null
di Save/LoadMenuStats + Save/LoadUsage; lane argumen
generik (menu index, file handle). Itu fabrikasi fixture
lama, bukan bukti badan rev salah (INFERENSI, sama dengan
justifikasi pensiun save batch42). Varian `_z` mengklaim
simbol yang sama dengan fixture lebih kuat: seedVariant5
+ seeding per-class + lane argumen terarah + masking tail
terbukti. Tak ada klaim satu-satunya yang dipensiunkan:
266 case yang dihapus semuanya klaim tunggal simbol yang
varian pass-nya tetap ada (cek script: 0 simbol kehilangan
semua klaim, klaim total 2.504 → 2.238, case 2.415 → 2.149).
Dua simbol juga disebut tabel entry file lain
(CWidgetListText::Draw di test_hud_core2,
SetEnterCarVehicleType di test_batch4/5_coremath) tapi
tanpa klaim DT_TEST di sana dan tanpa record grup lain di
arsip — tak ada veto lintas-file untuk 55 ini (TERAMATI).

## 2. Yang dipensiunkan (266 case, pola save batch42)

Blok `DT_TEST` base/`_v`/`_w`/`_x`/`_y` 55 simbol di
bawah dihapus; klaim varian pass tetap. Komentar header
batch43 ditambah di atas daftar case file test.

| Simbol | Varian pass (tetap) | Varian dipensiunkan (hasil run terakhir) |
|---|---|---|
| `LoadMenuStats(void*)` | `hud_w15_e422_z` | `hud_w15_52_6 (crash)`, `hud_w15_52_6_v (crash)`, `hud_w15_52_5_v_w (crash)`, `hud_w15_e422_x (crash)`, `hud_w15_e422_y (crash)` |
| `SaveMenuStats(void*)` | `hud_w15_e445_z` | `hud_w15_55_5 (crash)`, `hud_w15_55_5_v (crash)`, `hud_w15_55_4_v_w (crash)`, `hud_w15_e445_x (crash)`, `hud_w15_e445_y (crash)` |
| `LoadUsage(void*)` | `hud_w15_e426_z` | `hud_w15_53_2 (crash)`, `hud_w15_53_2_v (crash)`, `hud_w15_53_1_v_w (crash)`, `hud_w15_e426_x (crash)`, `hud_w15_e426_y (crash)` |
| `SaveUsage(void*)` | `hud_w15_e448_z` | `hud_w15_56_0 (crash)`, `hud_w15_56_0_v (crash)`, `hud_w15_55_7_v_w (crash)`, `hud_w15_e448_x (crash)`, `hud_w15_e448_y (crash)` |
| `FlowScreen::OnBriefs()` | `hud_w15_e382_z` | `hud_w15_47_6 (crash)`, `hud_w15_47_6_v (crash)`, `hud_w15_47_5_v_w (crash)`, `hud_w15_e382_x (crash)`, `hud_w15_e382_y (crash)` |
| `GameScreen::GameScreen()` | `hud_w15_e256_z` | `hud_w15_32_0 (crash)`, `hud_w15_32_0_v (crash)`, `hud_w15_31_7_v_w (crash)`, `hud_w15_e256_x (crash)`, `hud_w15_e256_y (crash)` |
| `LoadScreen::LoadScreenSelection::ConfirmLoad(void*)` | `hud_w15_e599_z` | `hud_w15_74_7 (crash)`, `hud_w15_74_7_v (crash)`, `hud_w15_74_6_v_w (crash)`, `hud_w15_e599_x (crash)`, `hud_w15_e599_y (crash)` |
| `LoadScreen::LoadScreenSelection::Load()` | `hud_w15_e600_z` | `hud_w15_75_0 (crash)`, `hud_w15_75_0_v (crash)`, `hud_w15_74_7_v_w (crash)`, `hud_w15_e600_x (crash)`, `hud_w15_e600_y (crash)` |
| `LoadScreen::LoadScreen(bool)` | `hud_w15_e602_z` | `hud_w15_75_2 (crash)`, `hud_w15_75_2_v (crash)`, `hud_w15_75_1_v_w (crash)`, `hud_w15_e602_x (crash)`, `hud_w15_e602_y (crash)` |
| `MobileMenu::ProcessPending()` | `hud_w15_e396_z` | `hud_w15_49_4 (crash)`, `hud_w15_49_4_v (crash)`, `hud_w15_49_3_v_w (crash)`, `hud_w15_e396_x (crash)`, `hud_w15_e396_y (crash)` |
| `AudioScreen::OnRestoreDefaults(SelectScreen*, int)` | `hud_w15_e309_z` | `hud_w15_38_5 (crash)`, `hud_w15_38_5_v (crash)`, `hud_w15_38_4_v_w (crash)`, `hud_w15_e309_x (crash)`, `hud_w15_e309_y (crash)` |
| `AudioScreen::AudioScreen()` | `hud_w15_e45_z` | `hud_w15_5_5 (crash)`, `hud_w15_5_5_v (crash)`, `hud_w15_5_4_v_w (crash)`, `hud_w15_e45_x (crash)`, `hud_w15_e45_y (crash)` |
| `BriefScreen::BriefScreen()` | `hud_w15_e48_z` | `hud_w15_6_0 (crash)`, `hud_w15_6_0_v (crash)`, `hud_w15_5_7_v_w (crash)`, `hud_w15_e48_x (crash)`, `hud_w15_e48_y (crash)` |
| `CMenuSystem::InputStandardMenu(unsigned char)` | `hud_w15_e154_z` | `hud_w15_19_2 (crash)`, `hud_w15_19_2_v (crash)`, `hud_w15_19_1_v_w (crash)`, `hud_w15_e154_x (crash)`, `hud_w15_e154_y (crash)` |
| `CWidgetList::Draw()` | `hud_w15_e564_z` | `hud_w15_70_4 (crash)`, `hud_w15_70_4_v (crash)`, `hud_w15_70_3_v_w (crash)`, `hud_w15_e564_x (crash)`, `hud_w15_e564_y (crash)` |
| `CWidgetList::Visualize()` | `hud_w15_e203_z` | `hud_w15_25_3 (crash)`, `hud_w15_25_3_v (crash)`, `hud_w15_25_2_v_w (crash)`, `hud_w15_e203_x (crash)`, `hud_w15_e203_y (crash)` |
| `CWidgetList::CWidgetList(char const*, WidgetPosition const&, char const**, int, bool, bool, bool)` | `hud_w15_e196_z` | `hud_w15_24_4 (crash)`, `hud_w15_24_4_v (crash)`, `hud_w15_24_3_v_w (fail)`, `hud_w15_e196_x (fail)`, `hud_w15_e196_y (fail)` |
| `StatsScreen::Render(int)` | `hud_w15_e654_z` | `hud_w15_81_6 (crash)`, `hud_w15_81_6_v (crash)`, `hud_w15_81_5_v_w (crash)`, `hud_w15_e654_x (crash)`, `hud_w15_e654_y (crash)` |
| `YesNoScreen::YesFunc(SelectScreen*, int)` | `hud_w15_e294_z` | `hud_w15_36_6 (crash)`, `hud_w15_36_6_v (crash)`, `hud_w15_36_5_v_w (crash)`, `hud_w15_e294_x (crash)`, `hud_w15_e294_y (crash)` |
| `CHIDJoystick::InternalGetHelpSprite(char const*, HIDMapping, CVector2D*, CVector2D*)` | `hud_w15_e77_z` | `hud_w15_9_5 (crash)`, `hud_w15_9_5_v (crash)`, `hud_w15_9_4_v_w (crash)`, `hud_w15_e77_x (crash)`, `hud_w15_e77_y (crash)` |
| `CHIDKeyboard::InternalGetHelpSprite(char const*, HIDMapping, CVector2D*, CVector2D*)` | `hud_w15_e111_z` | `hud_w15_13_7 (crash)`, `hud_w15_13_7_v (crash)`, `hud_w15_13_6_v_w (crash)`, `hud_w15_e111_x (crash)`, `hud_w15_e111_y (crash)` |
| `CMenuManager::Initialise()` | `hud_w15_e504_z` | `hud_w15_63_0 (crash)`, `hud_w15_63_0_v (crash)`, `hud_w15_62_7_v_w (crash)`, `hud_w15_e504_x (crash)`, `hud_w15_e504_y (crash)` |
| `DisplayScreen::DisplayScreen()` | `hud_w15_e590_z` | `hud_w15_73_6 (crash)`, `hud_w15_73_6_v (crash)`, `hud_w15_73_5_v_w (crash)`, `hud_w15_e590_x (crash)`, `hud_w15_e590_y (crash)` |
| `CAdjustableHUD::Toggle()` | `hud_w15_e315_z` | `hud_w15_39_3 (crash)`, `hud_w15_39_3_v (crash)`, `hud_w15_39_2_v_w (crash)`, `hud_w15_e315_x (crash)`, `hud_w15_e315_y (crash)` |
| `CLoadingScreen::Init(bool, bool)` | `hud_w15_e486_z` | `hud_w15_60_6 (crash)`, `hud_w15_60_6_v (crash)`, `hud_w15_60_5_v_w (crash)`, `hud_w15_e486_x (crash)`, `hud_w15_e486_y (crash)` |
| `ControlsScreen::DoAdjustableHUD(SelectScreen*, int)` | `hud_w15_e253_z` | `hud_w15_31_5 (crash)`, `hud_w15_31_5_v (crash)`, `hud_w15_31_4_v_w (crash)`, `hud_w15_e253_x (crash)`, `hud_w15_e253_y (crash)` |
| `ControlsScreen::ControlsScreen()` | `hud_w15_e252_z` | `hud_w15_31_4 (crash)`, `hud_w15_31_4_v (crash)`, `hud_w15_31_3_v_w (crash)`, `hud_w15_e252_x (crash)`, `hud_w15_e252_y (crash)` |
| `LanguageScreen::LanguageScreen()` | `hud_w15_e278_z` | `hud_w15_34_6 (crash)`, `hud_w15_34_6_v (crash)`, `hud_w15_34_5_v_w (crash)`, `hud_w15_e278_x (crash)`, `hud_w15_e278_y (crash)` |
| `MainMenuScreen::OnSettings()` | `hud_w15_e392_z` | `hud_w15_49_0 (crash)`, `hud_w15_49_0_v (crash)`, `hud_w15_48_7_v_w (crash)`, `hud_w15_e392_x (crash)`, `hud_w15_e392_y (crash)` |
| `MainMenuScreen::OnStartGame()` | `hud_w15_e393_z` | `hud_w15_49_1 (crash)`, `hud_w15_49_1_v (crash)`, `hud_w15_49_0_v_w (crash)`, `hud_w15_e393_x (crash)`, `hud_w15_e393_y (crash)` |
| `MobileSettings::SaveToFile(unsigned long long)` | `hud_w15_e642_z` | `hud_w15_80_2 (crash)`, `hud_w15_80_2_v (crash)`, `hud_w15_80_1_v_w (crash)`, `hud_w15_e642_x (crash)`, `hud_w15_e642_y (crash)` |
| `MobileSettings::LoadFromFile(unsigned long long)` | `hud_w15_e641_z` | `hud_w15_80_1 (crash)`, `hud_w15_80_1_v (crash)`, `hud_w15_80_0_v_w (crash)`, `hud_w15_e641_x (crash)`, `hud_w15_e641_y (crash)` |
| `SettingsScreen::OnGameOptions()` | `hud_w15_e405_z` | `hud_w15_50_5 (crash)`, `hud_w15_50_5_v (crash)`, `hud_w15_50_4_v_w (crash)`, `hud_w15_e405_x (crash)`, `hud_w15_e405_y (crash)` |
| `SettingsScreen::OnSoundOptions()` | `hud_w15_e407_z` | `hud_w15_50_7 (crash)`, `hud_w15_50_7_v (crash)`, `hud_w15_50_6_v_w (crash)`, `hud_w15_e407_x (crash)`, `hud_w15_e407_y (crash)` |
| `SettingsScreen::OnAdjustControls()` | `hud_w15_e403_z` | `hud_w15_50_3 (crash)`, `hud_w15_50_3_v (crash)`, `hud_w15_50_2_v_w (crash)`, `hud_w15_e403_x (crash)`, `hud_w15_e403_y (crash)` |
| `SettingsScreen::OnDisplayOptions()` | `hud_w15_e652_z` | `hud_w15_81_4 (crash)`, `hud_w15_81_4_v (crash)`, `hud_w15_81_3_v_w (crash)`, `hud_w15_e652_x (crash)`, `hud_w15_e652_y (crash)` |
| `SettingsScreen::OnLanguageOptions()` | `hud_w15_e406_z` | `hud_w15_50_6 (crash)`, `hud_w15_50_6_v (crash)`, `hud_w15_50_5_v_w (crash)`, `hud_w15_e406_x (crash)`, `hud_w15_e406_y (crash)` |
| `SettingsScreen::SettingsScreen()` | `hud_w15_e288_z` | `hud_w15_36_0 (crash)`, `hud_w15_36_0_v (crash)`, `hud_w15_35_7_v_w (crash)`, `hud_w15_e288_x (crash)`, `hud_w15_e288_y (crash)` |
| `CWidgetListShop::Draw()` | `hud_w15_e566_z` | `hud_w15_70_6 (crash)`, `hud_w15_70_6_v (crash)`, `hud_w15_70_5_v_w (crash)`, `hud_w15_e566_x (crash)`, `hud_w15_e566_y (crash)` |
| `CWidgetListShop::CWidgetListShop(char const*, char const*, WidgetPosition const&, char const**, int, bool)` | `hud_w15_e207_z` | `hud_w15_25_7 (crash)`, `hud_w15_25_7_v (crash)`, `hud_w15_25_6_v_w (crash)`, `hud_w15_e207_x (crash)`, `hud_w15_e207_y (fail)` |
| `CWidgetListShop::CWidgetListShop(char const*, char const*, WidgetPosition const&, char const**, int, bool)` | `hud_w15_e208_z` | `hud_w15_26_0 (crash)`, `hud_w15_26_0_v (crash)`, `hud_w15_25_7_v_w (crash)`, `hud_w15_e208_x (crash)`, `hud_w15_e208_y (fail)` |
| `CWidgetListText::Draw()` | `hud_w15_e568_z` | `hud_w15_71_0 (crash)`, `hud_w15_71_0_v (crash)`, `hud_w15_70_7_v_w (crash)`, `hud_w15_e568_x (crash)`, `hud_w15_e568_y (crash)` |
| `StartGameScreen::OnLoadGame()` | `hud_w15_e653_z` | `hud_w15_81_5 (crash)`, `hud_w15_81_5_v (crash)`, `hud_w15_81_4_v_w (crash)`, `hud_w15_e653_x (crash)`, `hud_w15_e653_y (crash)` |
| `StartGameScreen::OnDeleteGame()` | `hud_w15_e408_z` | `hud_w15_51_0 (crash)`, `hud_w15_51_0_v (crash)`, `hud_w15_50_7_v_w (crash)`, `hud_w15_e408_x (crash)`, `hud_w15_e408_y (crash)` |
| `CharSelectScreen::CharSelectScreen(char const*, bool)` | `hud_w15_e250_z` | `hud_w15_31_2 (crash)`, `hud_w15_31_2_v (crash)`, `hud_w15_31_1_v_w (crash)`, `hud_w15_e250_x (crash)`, `hud_w15_e250_y (crash)` |
| `CWidgetButtonEnterCar::SetEnterCarVehicleType(int, int, bool, CVector const&, int)` | `hud_w15_e177_z` | `hud_w15_22_1 (crash)`, `hud_w15_22_1_v (crash)`, `hud_w15_22_0_v_w (crash)`, `hud_w15_e177_x (crash)`, `hud_w15_e177_y (crash)` |
| `CWidgetButtonEnterCar::CWidgetButtonEnterCar(char const*, WidgetPosition const&)` | `hud_w15_e175_z` | `hud_w15_21_7 (crash)`, `hud_w15_21_7_v (crash)`, `hud_w15_21_6_v_w (crash)`, `hud_w15_e175_x (crash)`, `hud_w15_e175_y (crash)` |
| `CWidgetButtonEnterCar::CWidgetButtonEnterCar(char const*, WidgetPosition const&)` | `hud_w15_e176_z` | `hud_w15_22_0 (crash)`, `hud_w15_22_0_v (crash)`, `hud_w15_21_7_v_w (crash)`, `hud_w15_e176_x (crash)`, `hud_w15_e176_y (crash)` |
| `CText::ReadChunkHeader(ChunkHeader*, unsigned long long, unsigned int*, unsigned char)` | `hud_w15_e543_z` | `hud_w15_67_7 (crash)`, `hud_w15_67_7_v (crash)`, `hud_w15_67_6_v_w (crash)`, `hud_w15_e543_x (crash)`, `hud_w15_e543_y (crash)` |
| `CRadar::ShowRadarTrace(float, float, unsigned int, unsigned char, unsigned char, unsigned char, unsigned char)` | `hud_w15_67_0_v_w`, `hud_w15_e537_x`, `hud_w15_e537_y`, `hud_w15_e537_z` | `hud_w15_67_1 (crash)`, `hud_w15_67_1_v (crash)` |
| `CRadar::ShowRadarTraceWithHeight(float, float, unsigned int, unsigned char, unsigned char, unsigned char, unsigned char, unsigned char)` | `hud_w15_67_1_v_w`, `hud_w15_e538_x`, `hud_w15_e538_y`, `hud_w15_e538_z` | `hud_w15_67_2 (crash)`, `hud_w15_67_2_v (crash)` |
| `CRadar::DrawBlips(float)` | `hud_w15_65_0_v_w`, `hud_w15_e521_x`, `hud_w15_e521_y`, `hud_w15_e521_z` | `hud_w15_65_1 (crash)`, `hud_w15_65_1_v (crash)` |
| `CWidget::SetScissor(CRect&)` | `hud_w15_e558_z` | `hud_w15_69_6 (crash)`, `hud_w15_69_6_v (crash)`, `hud_w15_69_5_v_w (crash)`, `hud_w15_e558_x (crash)`, `hud_w15_e558_y (crash)` |
| `CWidget::Visualize()` | `hud_w15_e173_z` | `hud_w15_21_5 (crash)`, `hud_w15_21_5_v (crash)`, `hud_w15_21_4_v_w (crash)`, `hud_w15_e173_x (crash)`, `hud_w15_e173_y (crash)` |
| `OkScreen::OkFunc(SelectScreen*, int)` | `hud_w15_e285_z` | `hud_w15_35_5 (crash)`, `hud_w15_35_5_v (crash)`, `hud_w15_35_4_v_w (crash)`, `hud_w15_e285_x (crash)`, `hud_w15_e285_y (crash)` |

## 3. Yang TIDAK disentuh + risiko

- 195 simbol hud_wave15 sudah verified tapi varian
  lamanya crash/fail (445 case non-pass pola sama).
  Tidak dipensiunkan: pool tugas ini 55 reversed, dan
  apply_verified tak pernah menurunkan verified, jadi
  pensiunnya hanya menghemat waktu rerun — keputusan
  koordinator bila mau sekalian (INFERENSI aman pola
  sama, BELUM TERBUKTI sampai rerun).
- 159 simbol reversed sisanya grup ini (214−55) tak
  pernah pass varian mana pun (crash-only/fail) —
  bukan veto, tak disentuh.
- Risiko utama: `_z` pass run 58cd5be bisa berubah di
  rerun (state/fixture bergeser antar batch); simbol
  yang `_z`-nya crash di rerun tetap reversed — hasil
  jujur rerun, bukan disembunyikan. Pensiun ini
  **bukan menaikkan verified**; verified naik hanya
  bila rerun perangkat koordinator pass + apply
  multi-file `--veto` bersih. Prediksi +55 bila semua
  `_z` tetap pass (BELUM TERBUKTI).

## 4. Cek + rerun diminta

- NDK `aarch64-linux-android26-clang++ -O2 -std=c++17
  -fPIC -fsyntax-only test_wave15_hud.cpp` bersih.
- Cek script parse: 2.415 → 2.149 case, 266 pensiun
  tepat daftar §2, semua klaim pass 55 simbol masih
  ada, 0 simbol kehilangan klaim terakhir, tak ada
  nama case duplikat baru.
- Rerun: regen cases.inc, run hud_wave15 (subset `_z`
  55 simbol cukup untuk pool ini; penuh bila sekalian
  triase 159 crash-only), apply multi-file `--veto`.
