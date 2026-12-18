# HUD/UI kelompok 02 — CMenuManager (64) + CWidgetButtonAnimated (1): proposal adapter A/B

Status: DRAFT proposal (belum diintegrasikan, belum diuji di perangkat).
Sumber daftar: `ledger/functions-arm64.csv`, `subsystem='HUD/UI'`,
`status!='verified'`, class `CMenuManager`/`CWidgetButtonAnimated` —
65 baris, semua `reversed`. CMenuManager 64 baris = 62 alamat unik
(C1/C2 dan D1/D2 alias di alamat sama). Source dianalisis:
`source/game/HUD/MenuManager.{h,cpp}` (3301 baris, objek 0x1B60,
tanpa vtable), `WidgetButtonAnimated.cpp`, pola adapter
`device-test/native/tests/test_hud_core2.cpp` + `test_hud_fx.cpp`,
`device-test/native/framework.h`, `device-test/README.md`.

## Ringkasan klasifikasi

| Kelas | Jumlah | Arti |
|---|---:|---|
| bisa-A/B | 24 | Jalur utama bermakna bisa dipanggil kedua sisi terisolasi dengan seeding state; output/efek state dibandingkan bitwise |
| parsial | 32 | Hanya gate/early-out/subset aksi/jalur tanpa-file yang terisolasi; jalur utama butuh render/texture/file/keyboard yang tidak terinjeksi |
| tidak-bisa | 9 | Tanpa gate bermakna; jalur utama render RW/font/texture/platform live |
| **Total** | **65** | |

Temuan tercepat: 1 dari 65 (`CWidgetButtonAnimated::~…D2`) sebenarnya
sudah dipanggil adapter lama tapi belum terdaftar di `DT_TEST` — lihat
baris 1 tabel. 8 fungsi CMenuManager kosong 4-byte di original.

## Temuan kunci state (TERAMATI dari source, kecuali ditandai)

1. **Objek**: `CMenuManager` 0x1B60, tanpa vtable, member pertama di
   offset 0. Buffer adapter 0x1B60 pattern-filled/zero kedua sisi,
   bandingkan penuh (tidak perlu mask vtable). Offset penting:
   CurrentOption 0x38, m_PrefsLanguage 0x48, m_previousLanguage 0x49,
   m_MainMenu 0xB9, bFrontEnd_ReloadObrTxtGxt 0xC3, MousePosX/Y
   0x8C/0x90, FrontEndSprites[25] 0xD0, TexturesLoaded 0x198,
   CurrentScreen 0x199, PreviousScreen 0x19A,
   CurrentSelectedMissionPack 0x19B, MissionPack[25] 0x19C,
   DefaultsFadeCounter 0x1B28, CurrentHelperMessage 0x1B54.
2. **`aScreens[51]` BERSAMA (shared), bukan per-sisi.** Di source
   reversed hanya `extern sMenuScreen aScreens[51]` (MenuManager.h:147),
   tidak ada definisi di `source/` — jadi di libdtrev simbol ini
   undefined dan bind ke salinan original (pola yang sama seperti
   global undefined lain di README/framework). Konsekuensi adapter:
   jangan seed dua salinan; **snapshot 51×0xE2=0x2D06 byte, tulis
   screen sintetis, panggil orig, snapshot hasil, restore, panggil
   rev, bandingkan snapshot hasil, restore akhir**. Layout screen
   0xE2: name[8] 0, prevScreen 8, field9 9, options[12] 0xA;
   option 0x12: action 0, name[8] 1, type 9, targetScreen 0xA,
   x 0xC, y 0xE, align 0x10.
3. **`FrontEndMenuManager` per-sisi** (didefinisikan MenuManager.cpp:241
   → `rev_FrontEndMenuManager`). Ctor/SetDefaultPreferences membaca
   prefs audio dari global ini, bukan `this` (quirk) — seed kedua
   global identik sebelum trial, bandingkan sesudah.
4. **Global lain campuran per-sisi/bersama** — perlakukan seragam
   lewat helper `pairData`: bila pointer orig==rev (bersama:
   aScreens, gGameState, PcSaveHelper, gMobileMenu, gString,
   SaveGameFromMenu, CMessages::PreviousBriefs, Scene, TheText
   raw fields) pakai snapshot/restore; bila beda (per-sisi:
   FrontEndMenuManager, CGame::bMissionPackGame, AudioEngine,
   g_fx, CPad state, CTimer, ControlsManager, MobileSettings,
   RsGlobal) seed identik + bandingkan. Daftar pasti per simbol
   BELUM TERBUKTI sampai dicek di build libdtrev; helper snapshot
   aman untuk keduanya.
5. **Function-local static per-sisi, tidak bisa diseed langsung**:
   GetNumberOfMenuOptions (cache screen), SwapTexturesRound
   (TexturesSwapped), ProcessFileActions (CurrentlyLoading/Saving/
   Deleting), DrawBackground (LastFrame/GetNewTime/anim_x),
   UserInput (oldOption, LastKeyPressLeft/Right),
   RedefineScreenUserInput (LastPressed), DrawControllerBound/
   DrawContollerScreenExtraText (ColourSwitch/LastFlash),
   DisplayHelperText (LastFlash). Strategi: fork-per-case memberi
   static segar; jalankan urutan panggilan yang sama persis di
   kedua sisi dan bandingkan per langkah (state machine A/B),
   pisahkan case per fungsi agar static tidak tercemar fungsi lain.
6. **Font/render**: CFont::PrintString hanya append ke fontBuffer
   per-sisi, tapi adapter lama sengaja tidak menguji PrintString/
   GetStringWidth (font data) dan semua Draw* bertekstur/alpha>0;
   CSprite2d::DrawRect/Draw langsung RwRenderStateSet +
   RwIm2DRenderPrimitive (state RW bersama, tidak ada di proses
   segar). CSprite2d::InitPerFrame deref `Scene.camera->nearPlane`.
   Maka Draw* tanpa gate = tidak-bisa; gate alpha-0/textureless/
   TexturesLoaded=0 = parsial, mengikuti preseden test_hud_core2.
   CText::Get tanpa GXT ter-load mengembalikan ErrorString
   deterministik, tapi itu tidak menyelamatkan jalur render.
7. **File**: Menu_SaveSettings/LoadSettings (tail Save/LoadSettings
   dan banyak aksi menu) menulis/membaca `gta_sa.set` di direktori
   MyDocuments; ProcessFileActions/ProcessMissionPackNewGame/
   CheckMissionPackValidMenu menyentuh slot save + MPACK. Strategi
   file-compare: jalankan satu sisi, baca+hash file, hapus, jalankan
   sisi lain, bandingkan; fixture (MPACK0, gta_sa.set) dibuat di
   direktori eksternal app test, bukan cache game. Tanpa itu
   klasifikasinya parsial.
8. **Keyboard tidak bisa diinjeksi**: LIB_KeyboardPressed/IsDown/State
   platform bersama; di harness selalu false. Semua Check*Input/
   UserInput hanya terverifikasi jalur pad/mouse-nya → parsial.
   CPad New/OldState + mouse state diseed per-sisi via GetPad(0)
   (preseden seedPadGate di test_hud_core2).

## Strategi adapter konkret (urutan implementasi)

Draft siap-integrasi untuk subset bisa yang paling jelas ada di
`02-cmenumanager.cpp` (3 case: kosong+Stretch, state kecil,
screen-state dengan snapshot aScreens). Sisanya:

1. **Case `menu_ctor_prefs`** (bisa): ctor C1/C2 + SetDefaultPreferences.
   srand(seed) sebelum tiap sisi; seed global FrontEndMenuManager,
   nolkan AudioEngine/g_fx per-sisi; bandingkan objek 0x1B60 +
   global terkait. Risiko: setter audio/FxSetQuality di proses
   segar BELUM TERBUKTI murni state — trial pertama menentukan;
   bila crash, turunkan ke parsial (screen default saja).
2. **Case `menu_process_user_input`** (bisa): aScreens sintetis
   2-3 screen, navigasi down/up/select/slider, screen 44.
3. **Case `menu_gates`** (parsial, satu case banyak gate):
   dtor/UnloadTextures/LoadAllTextures/SwapTexturesRound/
   InitialiseChangedLanguageSettings/DrawBackground/DrawWindow/
   DrawControllerBound/DrawContollerScreenExtraText gate saja.
   Daftarkan di DT_TEST hanya bila integrator menerima gate-only
   sebagai bukti (preseden alpha-0 Draw di test_hud_core2: ya).
4. **Case `menu_input_pad`** (parsial): CheckFrontEnd*Input ×4 +
   AdditionalOptionInput + UserInput/RedefineScreenUserInput/
   CheckRedefineControlInput subset pad/mouse.
5. **Case `menu_options`** (parsial): ProcessMenuOptions +
   ProcessPCMenuOptions + CheckSliderMovement + ScrollRadioStations
   + CheckCodesForControls subset aksi aman; trial SaveSettings
   dipisah dengan file-compare.
6. **Case `menu_file`** (parsial): Save/LoadSettings round-trip,
   ProcessFileActions slot kosong, ProcessMissionPackNewGame
   tanpa/dengan fixture, CheckMissionPackValidMenu HANYA dengan
   fixture, SaveStatsToFile gate fopen-gagal, Initialise,
   Process subset.
7. **Tidak dibuatkan adapter**: 9 tidak-bisa di tabel; alasannya
   dicatat di sini sesuai README (Untested, reason recorded).
   DrawStandardMenus parsial-sintetis adalah satu-satunya kandidat
   naik kelas bila terbukti screen kosong tidak menyentuh DrawRect.

Integrator: salin case ke `device-test/native/tests/` (file baru
mis. test_hud_menu.cpp), daftarkan di cases.inc, tambahkan mangled
D2 CWidgetButtonAnimated ke DT_TEST lama, build+run di perangkat,
baru naikkan status lewat ledger/status-overrides.csv. Proposal ini
tidak mengubah kode reversed/ledger/file bersama.

## Tabel per fungsi (65)

| # | Alamat | Fungsi | Kelas | Alasan + kebutuhan state + strategi |
|---:|---|---|---|---|
| 1 | 0x373CFC | `CWidgetButtonAnimated::~CWidgetButtonAnimated() [D2]` | bisa-A/B | Sudah dipanggil adapter lama (test_hud_core2.cpp:826, bergantian D1/D2) tapi D2 tidak terdaftar di DT_TEST — itu sebabnya tetap reversed sedangkan D1/D0 verified di alamat sama. Integrator: tambahkan mangled D2 ke DT_TEST widget_button_family_1; tidak perlu adapter baru. Unlink chain m_pPrev/m_pNext + dtor sprite/base, tekstur null. |
| 2 | 0x5132BC | `CMenuManager::CMenuManager() [C1]` | bisa-A/B | Buffer objek 0x1B60 pattern-filled kedua sisi, bandingkan penuh (sprite member-ctor menolkan m_pTexture). Seed FrontEndMenuManager global per-sisi (audio setter membaca global, bukan this — quirk), srand(seed) sebelum tiap sisi untuk GetRandomNumberInRange(1,13) (rand libc bersama), AudioEngine/g_fx per-sisi dinolkan. BELUM TERBUKTI setter audio/FxSetQuality murni state di proses segar; bila crash turunkan parsial. |
| 3 | 0x5132BC | `CMenuManager::CMenuManager() [C2 alias C1]` | bisa-A/B | Sama C1; panggil kedua alias bergantian per trial. |
| 4 | 0x513580 | `CMenuManager::SetDefaultPreferences(int8)` | bisa-A/B | Screen 3/4/27/37/default. Seed global FrontEndMenuManager per-sisi (audio membaca global), bandingkan objek + ms_lodDistScale + MousePointerStateHelper[1] + mouseAccel/vehicle flags (snapshot/seed via pairData). |
| 5 | 0x5136D0 | `CMenuManager::~CMenuManager() [D1]` | parsial | TexturesLoaded=0: UnloadTextures no-op + 25 dtor CSprite2d (m_pTexture null). Jalur tekstur ter-load butuh TXD/RwTextureDestroy — tidak diuji. |
| 6 | 0x5136D0 | `CMenuManager::~CMenuManager() [D2 alias D1]` | parsial | Sama D1. |
| 7 | 0x5137B8 | `CMenuManager::UnloadTextures()` | parsial | Hanya gate TexturesLoaded=0. Jalur utama: SwapTexturesRound + CTxdStore Find/Remove + sprite Delete (texture DB) tidak reproduksibel terisolasi. |
| 8 | 0x5138EC | `CMenuManager::Initialise()` | parsial | State menu bisa dibandingkan, tapi emu_SetAltRenderTarget/OS_ScreenGet* (platform bersama), PcSavePopulateSlotInfo (baca direktori save), CTimer::StartUserPause, AudioEngine.GetCurrentRadioStationID, CPad::StopPadsShaking. Uji dengan direktori save kosong + snapshot bSaveSettings/gMobileMenu; efek platform tidak terverifikasi. |
| 9 | 0x513990 | `CMenuManager::LoadAllTextures()` | parsial | Hanya gate TexturesLoaded=1. Jalur utama memuat MODELS\\FRONTEN1/2.TXD + frontend_pc via streaming/TXD store — butuh aset game + RW. |
| 10 | 0x513CAC | `CMenuManager::SwapTexturesRound(uint8)` | parsial | Hanya no-op TexturesSwapped==swapped (static per-sisi, awal 0 di fork segar: panggil 0 dulu). Jalur swap = TXD load/delete tekstur frontend2/3. |
| 11 | 0x513F7C | `CMenuManager::InitialiseChangedLanguageSettings(bool)` | parsial | Hanya gate bFrontEnd_ReloadObrTxtGxt=0. Jalur utama: CText::Load GXT dari file, AddEFIGS/Russian/Japanese font texture, localisation, ReinitControls. |
| 12 | 0x5140B8 | `CMenuManager::DrawFrontEnd()` | tidak-bisa | Tanpa gate: emu flush, SCCloudSaveStateUpdate, CSprite2d::InitPerFrame (deref Scene.camera->nearPlane, camera null di proses segar), CFont::InitPerFrame, DefinedState2d (RW render state bersama), DrawBackground. Render state live tidak reproduksibel. |
| 13 | 0x514178 | `CMenuManager::SetFrontEndRenderStates()` | bisa-A/B | Kosong 4 byte di original. Panggil kedua sisi, objek tidak berubah. |
| 14 | 0x51417C | `CMenuManager::DrawBackground()` | parsial | Hanya gate TexturesLoaded=0. Jalur utama DrawRect/DrawStandardMenus/DrawQuit/DrawControllerSetup + warning screen (font, timer static, pad escape). |
| 15 | 0x514618 | `CMenuManager::StretchX(float)` | bisa-A/B | Seed RsGlobal width kedua sisi (640 native, lain, 0); this tidak dipakai. Bandingkan float (expectF32). |
| 16 | 0x514644 | `CMenuManager::StretchY(float)` | bisa-A/B | Seed RsGlobal height (448 native, lain, 0). |
| 17 | 0x514670 | `CMenuManager::PrintMap()` | bisa-A/B | Kosong. |
| 18 | 0x514674 | `CMenuManager::DrawStandardMenus(uint8)` | parsial | Jalur utama render: CFont state+PrintString, CText::Get, sprite Draw, DisplaySlider, cloud/save-slot. Satu-satunya jalur terisolasi: aScreens sintetis semua action=0 + drawTitle=0 + bandingkan CFont::Details per-sisi + mutasi aScreens (snapshot) — BELUM TERBUKTI tidak ada DrawRect di screen pilihan; verifikasi saat implementasi, bila ada turunkan tidak-bisa. |
| 19 | 0x5163D8 | `CMenuManager::MessageScreen(char*,bool,bool)` | tidak-bisa | inFrame=true menghindari RsCameraBeginUpdate tapi tetap CSprite2d::InitPerFrame (Scene.camera deref), DefinedState2d, SmallMessageScreen, RenderFontBuffer (RW). |
| 20 | 0x5164DC | `CMenuManager::DisplaySlider(float x6,int)` | tidak-bisa | Return value murni hitungan segmen, tapi tak terpisahkan dari 32x CSprite2d::DrawRect -> RwRenderStateSet/RwIm2DRenderPrimitive bersama. Konvensi adapter lama: render tidak diuji. |
| 21 | 0x5166BC | `CMenuManager::PrintRadioStationList()` | tidak-bisa | FrontEndSprites[i].Draw (RW) untuk semua station; tekstur null pun tetap SetTextureState+RenderQuad. Tanpa gate. |
| 22 | 0x5168E0 | `CMenuManager::PrintStats()` | bisa-A/B | Kosong. |
| 23 | 0x5168E4 | `CMenuManager::PrintBrief()` | bisa-A/B | Kosong. |
| 24 | 0x5168E8 | `CMenuManager::JumpToGenericMessageScreen(int8,const char*,const char*)` | bisa-A/B | SwitchToNewScreen + tulis name/heading 8-byte ke aScreens (snapshot/restore, lihat strategi) + targetScreen opsi[1] untuk screen 20/21. Hindari screen 16/5 atau seed gGameState. |
| 25 | 0x5169A4 | `CMenuManager::SwitchToNewScreen(int8)` | bisa-A/B | Murni state menu: Current/PreviousScreen, CurrentOption, helper/warning reset, remap main-menu 11->13, bMissionPackGame (per-sisi), SaveGameFromMenu (snapshot). Seed aScreens sintetis/nyata via snapshot, gGameState (bersama, snapshot) untuk gate 16/5, m_MainMenu, CurrentSelectedMissionPack. Cakup -2/0/normal/16/5/8/6/11. |
| 26 | 0x516B74 | `CMenuManager::ChangeLanguage(int8)` | bisa-A/B | m_PrefsLanguage + bFrontEnd_ReloadObrTxtGxt=1. Bandingkan objek. |
| 27 | 0x516B84 | `CMenuManager::Process()` | parsial | Subset: flag reload=0, screen bukan 50 (50 = OS_ServiceOpenLink, jangan panggil), bukan 13/14/18, input pad/mouse diseed. UserInput+ProcessFileActions terdelegasi; jalur OS-link tidak diuji. |
| 28 | 0x516BD8 | `CMenuManager::ProcessFileActions()` | parsial | Screen selain 13/14/18 no-op; pola dua-panggilan static Currently* per-sisi (urutan trial harus sama kedua sisi, fork segar). 13/14 dengan slot kosong (CheckSlotDataValid/PcSaveDeleteSlot), 18 menulis save slot — bandingkan state + file, bersihkan antar sisi. Fixture save valid = pekerjaan lanjutan. |
| 29 | 0x517030 | `CMenuManager::ProcessUserInput(uint8,uint8,uint8,uint8,int8)` | bisa-A/B | Navigasi murni di atas aScreens sintetis (snapshot): down/up wrap+skip action 20/heading, select->ProcessMenuOptions aksi aman, slider type 15. Gate CheckRedefineControlInput dimatikan (m_EditingControlOptions=0,pControlEdit=null), DisplayTheMouse=0. Screen 44 early-return termasuk. |
| 30 | 0x5172C0 | `CMenuManager::GetNumberOfMenuOptions()` | bisa-A/B | aScreens sintetis + cache static oldCurrentScreen/numOptions per-sisi: uji urutan ganti screen, mutasi opsi di screen sama (cache), screen 2/5 return 2. |
| 31 | 0x517504 | `CMenuManager::ProcessMenuOptions(int8,uint8*,uint8)` | parsial | Subset aksi aman: 2 back, 3/4/5 switch, 11/12/13/14/18 slot+missionpack (ms_Slots/gMobileMenu snapshot), 23/33/70 toggle, hover-gate DisplayTheMouse. Aksi 25/26/30/31/35/36/32 menyentuh SaveSettings(file)/audio/language-reload — pisahkan trial file-compare atau kecualikan. |
| 32 | 0x5179D8 | `CMenuManager::CheckSliderMovement(int8)` | parsial | Aksi 28/29 volume (audio setter per-sisi), 64 LOD, 65 mouseAccel, default no-op; semua jalur aktif memanggil SaveSettings -> file gta_sa.set: bandingkan state + bytes file lalu hapus antar sisi, atau terima efek file tak terverifikasi (label parsial). |
| 33 | 0x517B30 | `CMenuManager::SwitchMenuOnAndOff()` | bisa-A/B | Kosong. |
| 34 | 0x517B34 | `CMenuManager::DoSettingsBeforeStartingAGame()` | bisa-A/B | Kosong. |
| 35 | 0x517B38 | `CMenuManager::ScrollRadioStations(int8)` | parsial | Gate station=0 + wrap 1..13; AudioEngine.IsCutsceneTrackActive per-sisi dinolkan, SaveSettings file seperti CheckSliderMovement. |
| 36 | 0x517BB0 | `CMenuManager::CheckFrontEndUpInput()` | parsial | Jalur pad bisa: seed CPad New/OldState.DPadUp per-sisi via GetPad(0). Jalur LIB_KeyboardPressed(0x4F) platform bersama, tidak bisa diinjeksi (selalu false di harness). |
| 37 | 0x517C04 | `CMenuManager::CheckFrontEndDownInput()` | parsial | Sama, DPadDown / key 0x50. |
| 38 | 0x517C58 | `CMenuManager::CheckFrontEndLeftInput()` | parsial | Sama, DPadLeft / key 0x51. |
| 39 | 0x517CAC | `CMenuManager::CheckFrontEndRightInput()` | parsial | Sama, DPadRight / key 0x52. |
| 40 | 0x517D00 | `CMenuManager::AdditionalOptionInput(uint8*,uint8*)` | parsial | Screen!=2 gate + screen 2 dengan pad diseed + CMessages::PreviousBriefs (bersama, snapshot pointer di BriefDisplay*0x30+0x38). Keyboard branch tak terinjeksi. |
| 41 | 0x517DE0 | `CMenuManager::HasLanguageChanged()` | bisa-A/B | m_previousLanguage vs m_PrefsLanguage, mutasi saat beda. |
| 42 | 0x517E04 | `CMenuManager::ProcessStreaming(uint8)` | bisa-A/B | Kosong. |
| 43 | 0x517E08 | `CMenuManager::DrawWindow(CRect const&,char*,uint8,CRGBA,uint8,uint8)` | parsial | Hanya gate drawRect=0 + title null/kosong (no-op). drawRect=1 = DrawRect RW; title = CFont+CText::Get. |
| 44 | 0x517F50 | `CMenuManager::DrawWindowedText(float,float,float,char*,char*,uint8)` | tidak-bisa | Tanpa gate: CFont::GetTextRect/PrintString + DrawRect + CText::Get (font/texture data). |
| 45 | 0x5182F0 | `CMenuManager::SmallMessageScreen(const char*)` | tidak-bisa | DrawRect + CFont GetNumberLines/PrintString + CText::Get + TheText+0x42/0x4C. Tanpa gate. |
| 46 | 0x5185C8 | `CMenuManager::UserInput()` | parsial | Subset: warning flags=0, aScreens sintetis action<2 (hindari FontGetStringWidth), pad/mouse state diseed per-sisi, RsGlobal diseed, timer pause diseed untuk debounce static LastKeyPress*. Keyboard LIB_* tak terinjeksi; audio event ReportFrontendAudioEvent per-sisi. |
| 47 | 0x518E10 | `CMenuManager::RedefineScreenUserInput(uint8*,uint8*)` | parsial | Gate m_EditingControlOptions=1 + navigasi ListSelection pad/wheel + key_pressed static LastPressed (seed CTimer pause). Jalur back+MenuIsAbleToQuit memanggil DrawControllerBound(check=true, font/controls) — kecualikan (seed MenuIsAbleToQuit=0). Keyboard tak terinjeksi. |
| 48 | 0x5191C4 | `CMenuManager::DrawControllerBound(uint16,bool)` | parsial | Gate RedefiningControls selain 0/1 return. check=true menekan PrintString tapi tetap FontSet*, ControlsManager.GetControllerSettingTextWithOrderNumber, DisplayHelperText (print), mutasi MenuIsAbleToQuit/OptionToChange/CanBeDefined — hanya mutasi state yang dibandingkan, render tidak. |
| 49 | 0x519988 | `CMenuManager::DrawQuitGameScreen()` | tidak-bisa | DrawRect RW + Menu_SaveSettings file + RsEventHandler(30,nullptr) event quit platform. Jangan panggil di harness. |
| 50 | 0x5199F8 | `CMenuManager::SaveSettings()` | parsial | Tail Menu_SaveSettings: tulis gta_sa.set di MyDocuments (MobileSettings per-sisi diseed). Bandingkan bytes file antar sisi + hapus; bergantung direktori app writable. |
| 51 | 0x5199FC | `CMenuManager::DrawControllerSetupScreen()` | tidak-bisa | CText::Get 44 label + CFont PrintString + DrawRect + hover mouse + DrawControllerBound. Render penuh. |
| 52 | 0x51A46C | `CMenuManager::DrawContollerScreenExtraText(int)` | parsial | Hanya gate RedefiningControls selain 0/1. Jalur utama PrintString teks binding ControlsManager. |
| 53 | 0x51A728 | `CMenuManager::DisplayHelperText(char*)` | tidak-bisa | Selalu CFont PrintStringFromBottom + CText::Get; mutasi DefaultsFadeCounter/CurrentHelperMessage tak terpisahkan. Rute riset: bandingkan fontBuffer per-sisi bila simbol buffer/Details bisa diseed (adapter lama menghindari PrintString: font data). |
| 54 | 0x51AA3C | `CMenuManager::CheckCodesForControls(int)` | parsial | code selain 0/2/3 = cleanup+SaveSettings; code 0 key khusus (1000/1001../0) + binding ControlsManager per-sisi dibandingkan; code 2/3 mouse/joy dari field objek. Audio event + file SaveSettings menyertai. |
| 55 | 0x51ACEC | `CMenuManager::SaveLoadFileError_SetUpErrorScreen()` | bisa-A/B | Seed PcSaveHelper error code (bersama, snapshot) 0..11 -> SwitchToNewScreen 29/30/31/32/default. Bandingkan objek + aScreens snapshot. |
| 56 | 0x51AD3C | `CMenuManager::CheckHover(int,int,int,int)` | bisa-A/B | MousePosX/Y vs bounds strict (x1,x2,y1,y2). Edge sama-dengan-batas. |
| 57 | 0x51AD74 | `CMenuManager::CentreMousePointer()` | bisa-A/B | Kosong. |
| 58 | 0x51AD78 | `CMenuManager::LoadSettings()` | parsial | Tail Menu_LoadSettings: baca gta_sa.set; tanpa file = no-op terbandingkan, dengan fixture file hasil SaveSettings sisi lawan = round-trip. Language/audio apply di jalur file-valid tidak penuh. |
| 59 | 0x51AD7C | `CMenuManager::SaveStatsToFile()` | parsial | Hanya gate fopen stats.html gagal (cwd tak writable): SetDirMyDocuments + helper fields. Jalur sukses: CText/CStats + function pointer *RwEngineInstance+0x228 (null di proses segar -> crash) + file HTML. |
| 60 | 0x51B410 | `CMenuManager::SetHelperText(int)` | bisa-A/B | CurrentHelperMessage + DefaultsFadeCounter=300. |
| 61 | 0x51B420 | `CMenuManager::ResetHelperText()` | bisa-A/B | CurrentHelperMessage=0 + DefaultsFadeCounter=300. |
| 62 | 0x51B430 | `CMenuManager::ProcessPCMenuOptions(int8,uint8)` | parsial | Subset aksi aman: 6,7,8,9,24,45(FxQuality),47,48,49-55,56,58,59,61,62,63,66,67,68,71-82(MobileSettings),85,default; return value dibandingkan. Kecualikan 37-44 language reload GXT, 46 RwTextureSetMipmapping, 57/83/84 slot/OS-rate, 60 defaults+ReinitControls, 69 AdjustableHUD toggle. Banyak aksi SaveSettings file. |
| 63 | 0x51B8D4 | `CMenuManager::CheckRedefineControlInput()` | parsial | Gate m_EditingControlOptions=0 (return pControlEdit!=null) + m_bJustEnteredOption. Jalur editing: CPad::EditCodesForControls, mouse/joy just-down per-sisi, ControlsManager.GetJoyButtonJustDown, delegasi CheckCodesForControls+file. |
| 64 | 0x51BAF0 | `CMenuManager::ProcessMissionPackNewGame()` | parsial | Tanpa file MPACK: id[25] dinolkan + SwitchToNewScreen(6)+nama screen. Dengan fixture MPACK0/MPACK.DAT di direktori app: parsing token id/nama + screen 7. gString bersama snapshot; SetDirMyDocuments efek samping. |
| 65 | 0x51BD88 | `CMenuManager::CheckMissionPackValidMenu()` | parsial | HANYA dengan fixture MPACK<n>/SCR.SCM+TEXT.GXT ada -> return 1. Tanpa file: loop tak berujung MessageScreen+frame RW menunggu input — jangan pernah panggil tanpa fixture (timeout/crash). |

## Catatan kejujuran klasifikasi

- "Bisa" untuk ctor/SetDefaultPreferences/ProcessUserInput
  bersyarat seeding di atas; belum ada bukti perangkat untuk
  kelompok ini (semua 65 masih `reversed`).
- Parsial gate-only (mis. LoadAllTextures TexturesLoaded=1) adalah
  bukti lemah: hanya early-out yang terverifikasi, bukan jalur
  utama. Bila integrator tidak menerima gate-only sebagai
  `verified`, 10 fungsi gate murni (dtor×2, UnloadTextures,
  LoadAllTextures, SwapTexturesRound, InitialiseChangedLanguageSettings,
  DrawBackground, DrawWindow, DrawContollerScreenExtraText,
  SaveStatsToFile) harus tetap `reversed` meski adapter-nya lulus.
- Alias C1/C2 dan D1/D2 dihitung sebagai baris ledger terpisah
  sesuai daftar tugas; bukti satu alamat menutup kedua alias bila
  kedua mangled benar-benar dipanggil.
