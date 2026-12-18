# Proposal A/B — HUD/UI kelompok 09: CTouchInterface + CHIDKeyboard + screens + joystick sisa

Status: DRAFT proposal (belum diintegrasikan, belum dijalankan di perangkat, tanpa `.cpp` pendamping — alasan §6).
Sumber: `ledger/functions-arm64.csv` filter `subsystem='HUD/UI'`, `status!='verified'` (termasuk cek `status-overrides.csv`), class sesuai judul; source `source/game/HUD/{TouchInterface,HIDKeyboard,LanguageScreen,StatsScreen,YesNoScreen,OkScreen,HIDJoystickPS3,HIDJoystickIOSSimple,WidgetRegionGang,Telemetry,WidgetRacing}.{h,cpp}`; pola adapter `device-test/native/framework.h` + `device-test/native/tests/test_hud_core2.cpp` (`resolveWG/seedWG/seedScreen/seedPadGate`, `expectObj` mask vtable, objek seeded+vtable asli `case_menu_select`, ctor texture-hardcoded seeded-only, early-out alpha-0/render, eksklusi texture/file/render di header file itu).

## Hitungan

65 baris ledger, semua `reversed` = **21 bisa-A/B, 35 parsial, 9 tidak-bisa**. Alias C1/C2 satu alamat: CHIDJoystickPS3 ctor, CHIDJoystickIOSSimple ctor, CWidgetRegionGang ctor (3 pasang) — kredit keduanya hanya bila adapter memanggil kedua alias bergantian antar trial (pola `widget_region_family`). CHIDKeyboard ctor hanya C2 di ledger kelompok ini; FindUVsFromMapping CHIDJoystickIOSSimple tidak ada di kelompok ini.

| Klasifikasi | CTouchInterface | CHIDKeyboard | LanguageScreen | StatsScreen | YesNoScreen | CHIDJoystickPS3 | CHIDJoystickIOSSimple | OkScreen | CWidgetRegionGang | Telemetry | CWidgetRacing | Total |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| bisa | 3 | 7 | 1 | 3 | 1 | 3 | 2 | 1 | 0 | 0 | 0 | **21** |
| parsial | 13 | 9 | 7 | 1 | 2 | 0 | 0 | 1 | 2 | 0 | 0 | **35** |
| tidak | 3 | 0 | 1 | 2 | 1 | 0 | 0 | 0 | 0 | 1 | 1 | **9** |

Definisi: **bisa** = cabang utama terjangkau adapter langsung pola terbukti, output/objek/global terbandingkan (pengecualian kecil nama-texture non-null dicatat, bukan penentu). **parsial** = hanya jalur gated/kosong/no-input/file-hilang yang aman-teramati, atau efek utama shared-original tak teramati; lulus jalur parsial saja melebih-lebihkan bukti — integrator memutuskan pendaftaran `DT_TEST` per fungsi, konsisten preseden gated-path di `test_hud_core2.cpp`. **tidak** = jalur utama mutlak butuh texture DB/render/font/file/network/ped nyata dan tak ada jalur no-call bermakna.

## 1. Fakta harness yang menentukan

- **Tumpang-tindih wave15 (TERAMATI)**: `device-test/native/tests/test_wave15_hud.cpp` sudah mendaftarkan **61 dari 65** simbol kelompok ini dalam driver generik empty-state; yang dikecualikan tepat 4 D0 screen (Language/Stats/YesNo/Ok) karena self fixture bukan heap. Proposal ini = triase terarah/pengganti untuk yang gagal/crash di wave15 + bukti lebih kuat (state terisi, bukan empty-state), **bukan registrasi dobel**: simbol yang lulus wave15 jangan didaftarkan ulang.
- **State per-side vs shared**: static yang didefinisikan di source reversed ada sebagai `rev_*` di libdtrev (CTouchInterface arrays, CHID instances/mapping-pairs, CCheat::m_bShowMappings, MobileSettings::settings, gMobileMenu mangled `_Z11gMobileMenu`, TexDB registry, RsGlobal) → resolve+seed kedua sisi. Yang hanya `extern` di reversed mengikat copy original dan **shared**: `LIB_KeyboardState/LIB_PointerGetButton/LIB_PointerGetWheel/OS_TimeAccurate/OS_SystemForm/OS_PointerGetNumber/OS_ScreenGetWidth/Height`, `ForceGermanBuild`, `lastDevice`, global Telemetry, `TelemetryDataSend/Flush`. Input pressed/wheel-bergerak karena itu tidak bisa diinjeksi per sisi — akar hampir semua parsial CHIDKeyboard.
- **Dua nama gMobileMenu**: sebagian TU reversed membaca plain `gMobileMenu` (mengikat original), definisi MobileMenu.cpp adalah `_Z11gMobileMenu` (rev copy `rev__Z11gMobileMenu`). Adapter wajib resolve kedua nama di kedua sisi, cek aliasing alamat, seed yang benar-benar dibaca fungsi target (preseden komentar Radar di test_hud_core2). Hal sama untuk RsGlobal: seed kedua copy (`seedScreen`).
- **Touch state**: `seedWG` sudah men-seed m_pWidgets[190]/m_WidgetPosition[138]/touchDown/cachedPos/cachedDelta/maxTouches/pinch + CWidget touch statics + CHID instance null. Itu cukup untuk Update/DrawAll/VisualizeAll gated; `CTouchInterface::Clear` (per-frame touch processing, LIB_Pointer shared) sudah di `touch_dispatch`, bukan kelompok ini.
- **Ctor screen terblokir texture**: MenuScreen ctor deref `arrowTex->refCount`, CharSelectScreen ctor deref hasil GetCharTex — di DB kosong crash. Karena itu Language/Stats ctor tidak, dan D0 screen memakai buffer heap seeded (items kosong, arrowTex null, vtable asli per sisi) seperti preseden SelectScreen D0 malloc di `case_menu_select`.
- **Pop screen tanpa delete**: RemoveTopScreen(false,false) pada stack kosong = return; stack 2 = pendingScreen=stack[0] lalu return (tanpa delete); stack 1 = delete screen + Unload/MenuSwitchOffToGame. Adapter YesNo/Ok hanya memakai stack 0 dan 2 + callback perekam adapter (catat arg/count, reset antar sisi), menghindari jalur exit.
- **Waktu nyata**: InternalIsDoubleTapped/CacheAnalogValues membaca OS_TimeAccurate shared. Seed fLastReleaseTime relatif terhadap panggilan OS_TimeAccurate dari adapter dengan margin besar (0.1 vs 10 dtk terhadap ambang 0.33f); hasil CacheAnalog dibandingkan approx (toleransi detik), bukan bitwise.

## 2. Tabel per fungsi

### CTouchInterface (19)

| Addr | Fungsi | Kelas | Alasan | Kebutuhan state |
|---|---|---|---|---|
| 0x36C1B8 | `CTouchInterface::LoadDefaultConfigFile()` | parsial | Hanya jalur file-hilang aman; parse cfg butuh fixture file | RsGlobal per-side; OS_SystemForm shared; m_WidgetPosition per-side |
| 0x36C274 | `CTouchInterface::LoadFromFile(char const*, bool)` | parsial | File-hilang kedua isDefault; parse SCALE/posisi butuh fixture + root CFileMgr ter-seed (BELUM TERBUKTI) | m_WidgetPosition[138] + nama posisi per-side; CFileMgr dir shared/per-side cek alias |
| 0x36C7D4 | `CTouchInterface::LoadTouchControls()` | parsial | Tabel nama texture 190x128 + m_nMaxTouches teramati penuh; 2 LoadFromFile file-hilang | OS_PointerGetNumber shared; m_pszWidgetTextures/m_nMaxTouches per-side |
| 0x36D0C8 | `CTouchInterface::CreateAll()` | tidak | TexDB mobile + ~190 ctor widget nama-texture non-null + SetupLayout/Steering | Butuh texture DB + widget nyata; ctor per-widget sudah teruji seeded |
| 0x36ED14 | `CTouchInterface::LoadTextureDB()` | parsial | DB kosong: GetDatabase null + Register(null); DB nyata tidak ada | Registry TexDB per-side (registered OSArray) snapshot |
| 0x36ED8C | `CTouchInterface::CreateThumbCircleWidget()` | tidak | Ctor ThumbCircle force-load hud_analognub (preseden eksklusi widget_misc) | Texture DB; nama texture slot di-seed kosong pun cabang force tetap |
| 0x36EDF4 | `CTouchInterface::CreateTapMeterWidget()` | parsial | Ctor TapMeter teruji nama null; di sini nama = string kosong slot (BELUM TERBUKTI beda null) | Seed m_pszWidgetTextures[163]="" + posisi; banding objek 0xD0 mask vtable |
| 0x36EE5C | `CTouchInterface::SetupLayoutObjects()` | parsial | Layout selain 0/1: hapus 6 slot + TexDB null; layout 0/1 ctor Sprint/Swim force-texture | MobileSettings settings[9].value offset 0x178 per-side; slot null |
| 0x36F018 | `CTouchInterface::SetupSteeringMode()` | parsial | Fresh process FindPlayerPed(-1)=null early-return; mode steering butuh ped/pad nyata | Player state shared-original, tidak bisa di-fake aman |
| 0x36F1F4 | `CTouchInterface::UnloadTextureDB(TextureDatabaseRuntime*)` | parsial | Unregister null/sentinel dari registry kosong/ter-seed; DB nyata tidak ada | Registry TexDB per-side; sentinel pointer identik kedua sisi |
| 0x36FA74 | `CTouchInterface::Update()` | bisa | Loop widget seeded Region + gate DisablePlayerControls + Tap/Hold UpdateAll list kosong | seedWG + pad gate per-side; widget Region null-name; no-ped steering return |
| 0x36FB00 | `CTouchInterface::DrawAll(bool)` | parsial | Early-out takePhoto/menu-stack/pending + widget alpha-0/flag alt; render nyata tidak | ms_bTakePhoto + gMobileMenu (cek 2 nama) per-side; CHID instance null |
| 0x36FC04 | `CTouchInterface::VisualizeAll(bool)` | parsial | Slot kosong/disabled force=false + quirk widget-0-skip; Visualize enabled = render queue | seedWG; hanya widget 0 enabled untuk quirk |
| 0x371870 | `CTouchInterface::CreateListTextWidget(char const**, int, CTouchInterface::WidgetIDs, bool, bool, bool)` | bisa | ListText ctor teruji; list kecil, posisi quirk car-cheats vs biasa | Seed nama texture slot kosong; banding objek 0x12108 mask vtable/pointer list |
| 0x37194C | `CTouchInterface::CreateListTextWidget(char const**, int, CTouchInterface::WidgetIDs, WidgetPosition&, bool, bool, bool)` | bisa | Sama, posisi eksplisit dari argumen | WidgetPosition seed; objek 0x12108 mask vtable |
| 0x3719FC | `CTouchInterface::CreateShopWidget(char const*, char const**, int, WidgetPosition&, bool)` | parsial | Count=0 menghindari AssignImage texture per-entry; count>0 butuh texture | Title/list seed; objek 0x12210; RsGlobal per-side |
| 0x371AE0 | `CTouchInterface::LoadAllTextureDBs()` | parsial | Register GetDatabase(mobile/txd)=null dua kali (dedup registry) | Registry TexDB per-side snapshot numEntries |
| 0x371B0C | `CTouchInterface::UnloadAllTextureDBs()` | parsial | Unregister null dari registry ter-seed/kosong | Registry TexDB per-side |
| 0x371B38 | `CTouchInterface::DebugReload()` | tidak | ListShop LoadFromFile + LoadTouchControls + CreateAll (file+texture+190 widget) | Tidak terisolasi |

### CHIDKeyboard (16)

| Addr | Fungsi | Kelas | Alasan | Kebutuhan state |
|---|---|---|---|---|
| 0x34C2C0 | `CHIDKeyboard::CHIDKeyboard(char const*)` | bisa | Nama null: tabel m_KeyPairs penuh terisi ulang; nama non-null = texture DB (pengecualian kecil) | Objek 0x988 mask vtable/dataPtr; m_KeyPairs per-side banding key+string tag |
| 0x350334 | `CHIDKeyboard::InternalDrawHelpIcon(char const*, HIDMapping, float, float, float, int, bool)` | parsial | Sprite texture null early-return; texture ada = Draw render + QueueText | Seed m_Sprite.m_pTexture=null; queued count tetap |
| 0x3504AC | `CHIDKeyboard::QueueTextRender(HIDMapping, float, float, float, int, bool)` | bisa | Cap >99 + entri QueuedText 0x18 murni | Objek seeded; sweep count 0/99/100/101 |
| 0x3504E8 | `CHIDKeyboard::InternalFlushQueuedText()` | parsial | Queued=0 / mapping tak ketemu: font setter + reset count; PrintString butuh TheText/font | RsGlobal per-side; CFont state per-side snapshot bila ada |
| 0x3507B8 | `CHIDKeyboard::InternalRemoveQueuedText()` | bisa | Reset count murni | Seed count acak |
| 0x3507C0 | `CHIDKeyboard::InternalGetHelpSprite(char const*, HIDMapping, CVector2D*, CVector2D*)` | bisa | FindUVs + out pos/size + return &m_Sprite; out null juga | Mappings seeded; cek return = self+0x18 |
| 0x350858 | `CHIDKeyboard::InternalReplaces(HIDMapping)` | bisa | Switch mapping + InternalImplements atas array seeded | CCheat::m_bShowMappings per-side seed on/off; sweep mapping 0..~90 |
| 0x3508A4 | `CHIDKeyboard::InternalIsDoubleTapped(HIDMapping)` | parsial | Released-state saja (no keyboard); fLastReleaseTime relatif OS_TimeAccurate shared | Entry key/mouse/wheel seeded; margin waktu 0.1 vs 10 dtk |
| 0x3509A8 | `CHIDKeyboard::InternalIsJustPressed(HIDMapping)` | parsial | Dispatch ke IsReleased; pressed-state tidak bisa diinjeksi (LIB shared) | Sama IsReleased |
| 0x3509B4 | `CHIDKeyboard::InternalIsPressed(HIDMapping, float*)` | parsial | No-input: false + *value=0; cabang pressed/negate/wheel-bergerak tak terjangkau | LIB_KeyboardState/Pointer/Wheel shared-original |
| 0x350AFC | `CHIDKeyboard::InternalIsReleased(HIDMapping)` | parsial | Released keyboard/mouse teramati; pressed tidak | Entry seeded key<=KK_BACKSPACE1 / mouse / wheel |
| 0x350C38 | `CHIDKeyboard::AddMapping(OSKeyboardKey, HIDMapping, bool, MouseButtons)` | bisa | OSArrayAdd growth (needed*4)/3+3 + entri 0x14 | Banding numEntries/numAlloced/isi; mask dataPtr |
| 0x350D80 | `CHIDKeyboard::InternalCacheAnalogValues(unsigned int)` | parsial | Released: fLastReleaseTime=now (toleransi waktu); pressed & wheel-update quirk sebagian | OS_TimeAccurate shared; banding approx, bukan bitwise |
| 0x350FE4 | `CHIDKeyboard::SaveMappingsToDisk()` | parsial | Tulis KeyboardMappings.cfg area MyDocuments shared; read-back antar-sisi BELUM TERBUKTI | m_MappingPairs per-side seed nama; file shared sequential, cleanup belum jelas |
| 0x351250 | `CHIDKeyboard::LoadMappingsFromDisk(bool)` | parsial | File-hilang false kedua mode; sukses butuh file tertanam (roundtrip Save->Load kandidat) | m_KeyPairs terisi ctor dulu; CFileMgr dir reset sesudah |
| 0x351544 | `CHIDKeyboard::RestoreDefaultMappings()` | bisa | Gate instance[0] null / fake vtable keyboard / bukan keyboard; DoDefaultMappings kosong | CHID m_pInstance/currentInstanceIndex per-side; fake objek vtable asli per sisi |

### LanguageScreen (9)

| Addr | Fungsi | Kelas | Alasan | Kebutuhan state |
|---|---|---|---|---|
| 0x364710 | `LanguageScreen::LanguageScreen()` | tidak | CharSelectScreen ctor GetCharTex deref texture DB + rand; AddItem tak terjangkau | Texture DB menu_char + arrowTex; ForceGermanBuild shared |
| 0x3648F4 | `LanguageScreen::English(SelectScreen*, int)` | parsial | Settings value teramati; SetLocale shared + ApplyLanguage di-gate prefs=sama | MobileSettings[17] per-side; FrontEndMenuManager+0x48 seed = nilai target |
| 0x364924 | `LanguageScreen::Japenese(SelectScreen*, int)` | parsial | Sama English, nilai 6 / ja | Sama |
| 0x364958 | `LanguageScreen::French(SelectScreen*, int)` | parsial | Sama English, nilai 1 / fr | Sama |
| 0x36498C | `LanguageScreen::Italian(SelectScreen*, int)` | parsial | Sama English, nilai 3 / it | Sama |
| 0x3649C0 | `LanguageScreen::German(SelectScreen*, int)` | parsial | Sama English, nilai 2 / de | Sama |
| 0x3649F4 | `LanguageScreen::Spanish(SelectScreen*, int)` | parsial | Sama English, nilai 4 / es | Sama |
| 0x364A28 | `LanguageScreen::Russian(SelectScreen*, int)` | parsial | Sama English, nilai 5 / ru | Sama |
| 0x364A5C | `LanguageScreen::~LanguageScreen()` | bisa | SelectScreen D2 + operator delete; buffer heap seeded items kosong arrowTex null | malloc 0x60 + vtable per sisi (preseden SelectScreen D0; wave15 eksklusi fixture) |

### StatsScreen (6)

| Addr | Fungsi | Kelas | Alasan | Kebutuhan state |
|---|---|---|---|---|
| 0x364A80 | `StatsScreen::StatsScreen()` | tidak | SelectScreen/MenuScreen ctor deref arrowTex texture DB | Texture DB; AddMenuStat tak terjangkau aman |
| 0x364CB4 | `StatsScreen::StatsCat(SelectScreen*, int)` | bisa | Same-category early-return vs ganti: scrollPos=-200 + category + AddMenuStat | Seed offset 0x48/0x4C; counter AddMenuStat per-side bila simbol ketemu |
| 0x364CE0 | `StatsScreen::~StatsScreen()` | bisa | D2+delete heap seeded kosong | malloc 0x58 + vtable per sisi |
| 0x364D04 | `StatsScreen::Update(float)` | parsial | Auto-scroll + drag pointer ter-seed; LOOK_Y pressed butuh CHID instance nyata | gMobileMenu pointerMode/state/coords per-side; lastDevice shared seed+restore; hasBack=false items=0 |
| 0x364E30 | `StatsScreen::Render(int)` | tidak | ConstructStatLine + DrawTextDirect/font + TheText + footer selalu gambar | Render/text state nyata |
| 0x365780 | `StatsScreen::GetMenuRight()` | bisa | Konstanta 200.0f | Tanpa state |

### YesNoScreen (4)

| Addr | Fungsi | Kelas | Alasan | Kebutuhan state |
|---|---|---|---|---|
| 0x367660 | `YesNoScreen::NoFunc(SelectScreen*, int)` | parsial | Pop stack kosong/2 (pending) + callback perekam/null-check; stack-1 delete+exit dihindari | gMobileMenu stack per-side; noFunc offset 0x78; callback adapter pencatat arg |
| 0x3676DC | `YesNoScreen::YesFunc(SelectScreen*, int)` | parsial | Sama NoFunc; yesFunc non-null wajib (quirk tanpa null-check) | yesFunc 0x68 yesData 0x70 sentinel |
| 0x36774C | `YesNoScreen::~YesNoScreen()` | bisa | D2+delete heap seeded kosong | malloc 0x80 + vtable per sisi |
| 0x367770 | `YesNoScreen::Render(int)` | tidak | CharSelect Render panel texture + DrawTextDirect + help sprite CHID | Render/font/texture |

### CHIDJoystickPS3 (3)

| Addr | Fungsi | Kelas | Alasan | Kebutuhan state |
|---|---|---|---|---|
| 0x34A920 | `CHIDJoystickPS3::CHIDJoystickPS3(char const*)` | bisa | Nama null: 90 AddMapping teramati penuh; nama non-null texture (pengecualian) | Objek 0x28 mask vtable/dataPtr; m_bInstanceEverCreated per-side |
| 0x34A920 | `CHIDJoystickPS3::CHIDJoystickPS3(char const*)` | bisa | Alias C1 alamat sama; panggil bergantian antar trial | Sama C1 |
| 0x34AEEC | `CHIDJoystickPS3::FindUVsFromMapping(char const*, HIDMapping, bool)` | bisa | Scan mappings + override nama strstr + col++ quirk; Rect murni | Mappings dari ctor/seeded; sweep mapping+6 nama widget+null |

### CHIDJoystickIOSSimple (2)

| Addr | Fungsi | Kelas | Alasan | Kebutuhan state |
|---|---|---|---|---|
| 0x349674 | `CHIDJoystickIOSSimple::CHIDJoystickIOSSimple(char const*)` | bisa | Nama null: 61 AddMapping penuh | Objek 0x28 mask vtable/dataPtr |
| 0x349674 | `CHIDJoystickIOSSimple::CHIDJoystickIOSSimple(char const*)` | bisa | Alias C1; panggil bergantian | Sama C1 |

### OkScreen (2)

| Addr | Fungsi | Kelas | Alasan | Kebutuhan state |
|---|---|---|---|---|
| 0x3679A0 | `OkScreen::OkFunc(SelectScreen*, int)` | parsial | Pop stack kosong/2 + callback perekam; stack-1 delete+exit dihindari | okFunc/okData offset sesudah subtitle 0x60; stack per-side |
| 0x367A10 | `OkScreen::~OkScreen()` | bisa | D2+delete heap seeded kosong | malloc 0x78 + vtable per sisi |

### CWidgetRegionGang (2)

| Addr | Fungsi | Kelas | Alasan | Kebutuhan state |
|---|---|---|---|---|
| 0x381144 | `CWidgetRegionGang::CWidgetRegionGang(char const*, WidgetPosition const&)` | parsial | SetTexture white/GangBackground force=true di DB kosong BELUM TERBUKTI aman; BuildRects widget gang null | seedWG slot 106-111 null; objek 0xC8 mask vtable/sprite ptr; mTitle 0xA4 banding |
| 0x381144 | `CWidgetRegionGang::CWidgetRegionGang(char const*, WidgetPosition const&)` | parsial | Alias C1 | Sama C1 |

### Telemetry (1)

| Addr | Fungsi | Kelas | Alasan | Kebutuhan state |
|---|---|---|---|---|
| 0x36B950 | `Telemetry::SendTelemetry()` | tidak | TelemetryDataSend/Flush shared-original (network/file) tak teramati + tak bisa di-intercept; payload usage tertimpa device di strforjson | Global shared seedable tapi efek kirim nyata dua kali tidak diterima |

### CWidgetRacing (1)

| Addr | Fungsi | Kelas | Alasan | Kebutuhan state |
|---|---|---|---|---|
| 0x37FB60 | `CWidgetRacing::RenderRowText(char const*, CRect, char const*, float)` | tidak | CFont PrintString/RenderFontBuffer + TheText Get + GetStringWidth font state | Render/font/text nyata; tanpa gate alpha di fungsi ini |

## 3. Rencana adapter (case usulan, belum ditulis)

- `hud09_touch_dispatch2`: CTouchInterface::Update (widget Region seeded, pad gate on/off), CreateListTextWidget x2 (list 0/1/3 entri, id car-cheats vs biasa), parsial CreateTapMeterWidget/SetupLayoutObjects(layout 2)/SetupSteeringMode(no-ped)/DrawAll(gate+alpha0)/VisualizeAll(widget0-quirk)/CreateShopWidget(count 0). Cleanup slot hasil Create* via DeleteWidget terverifikasi (tidak dikreditkan di sini) atau biarkan fork-child mati.
- `hud09_touch_files_texdb`: LoadDefaultConfigFile/LoadFromFile(file-hilang, isDefault t/f)/LoadTouchControls (banding tabel texture penuh + maxTouches)/LoadTextureDB/UnloadTextureDB/LoadAllTextureDBs/UnloadAllTextureDBs (snapshot registry TexDB per-side). Upgrade parse-file hanya bila probe §5 membuktikan seeding `CFileMgr::ms_rootDirName` per-side + fixture cfg di external files dir bekerja; jangan sentuh cache `/sdcard/GTASA`.
- `hud09_hidkeyboard_core`: ctor nama-null (banding m_KeyPairs key+tag string, bukan pointer tag), QueueTextRender cap, InternalRemoveQueuedText, InternalGetHelpSprite (out null/non-null), InternalReplaces sweep, AddMapping growth, RestoreDefaultMappings gate fake-vtable.
- `hud09_hidkeyboard_input`: InternalDrawHelpIcon texture-null, InternalFlushQueuedText queued-0/tak-ketemu, IsDoubleTapped/IsJustPressed/IsPressed/IsReleased/CacheAnalogValues no-input, Save/LoadMappings file-hilang (+roundtrip hanya bila probe §5 lulus). Semua parsial — daftarkan hanya atas keputusan integrator.
- `hud09_screens`: Language callbacks x7 (prefs seed = target agar ApplyLanguage early-return; restore settings/prefs sesudah), D0 x4 heap seeded, StatsCat, StatsScreen::GetMenuRight, StatsScreen::Update auto-scroll+drag, YesNo No/Yes + OkFunc stack 0/2 callback perekam.
- `hud09_joystick_gang`: PS3 ctor C1/C2 bergantian + FindUVsFromMapping sweep nama/mapping, IOSSimple ctor C1/C2, RegionGang ctor C1/C2 parsial (fork-child menampung crash force-texture bila DB kosong tidak aman; bila crash, turunkan ke tidak-bisa dan jangan daftarkan).
- Tidak dibuatkan case: CreateAll, DebugReload, CreateThumbCircleWidget, LanguageScreen ctor, StatsScreen ctor/Render, YesNoScreen::Render, Telemetry::SendTelemetry, CWidgetRacing::RenderRowText.

## 4. Kebutuhan state touch/input (ringkas)

- Touch: seedWG penuh + RsGlobal dua copy + pad DisablePlayerControls per-side; widget dummy = CWidgetRegion ctor nama-null (vtable asli), flags/alpha/enabled di-seed per trial. Pointer LIB shared tidak dipakai fungsi kelompok ini kecuali lewat Clear (di luar kelompok).
- Keyboard/mouse: tidak ada injeksi pressed; andalkan keadaan no-input test APK (released, wheel 0) dan verifikasi asumsi itu di trial pertama (IsPressed harus false kedua sisi; bila tidak, case input batal, bukan dipaksa). Entry mapping di-seed manual (key/mapping/bNegate/MouseButton/fLastReleaseTime, entri 0x14) tanpa lewat AddMapping bila perlu bentuk tak wajar (wheel, key>KK_BACKSPACE1).
- HID instance: CHID m_pInstance[4]/currentInstanceIndex per-side; fake instance = buffer + vtable CHIDKeyboard/CHIDJoystick asli per sisi untuk dispatch virtual (RestoreDefaultMappings, GetInputType). Jangan pasang instance nyata hasil ctor ke slot tanpa membersihkan sesudahnya di child yang sama.
- Menu pointer: gMobileMenu pointerMode 0x8E, pointerCoords 0x90, pointerState 0xB0 per-side; lastDevice shared di-seed lalu direstore; lastCoords StatsScreen selalu di-seed (quirk uninit ctor tidak direproduksi).
- File: CFileMgr dir state di-reset `SetDir("")` sesudah tiap panggilan file; SaveMappings menulis file shared — tanpa read-back+cleanup terbukti, jangan daftarkan Save sebagai bukti.

## 5. Probe BELUM TERBUKTI sebelum integrasi

1. String kosong sebagai nama texture slot (CreateTapMeter/ListText/Shop, RegionGang force white/GangBackground) aman di TexDB kosong, atau crash/null-deref — tentukan parsial vs tidak dari hasil fork-child pertama.
2. Seeding `CFileMgr::ms_rootDirName/ms_dirName/fileDataArea` per-side + fixture `TouchDefault*.cfg`/`Adjustable.cfg`/`KeyboardMappings.cfg` di external files dir: apakah OS_FileOpen area 0/1 menghormatinya di test APK. Bila ya, LoadFromFile/LoadMappings naik bisa (parse penuh termasuk SCALE_* dan quirk KEY_WBD=-1), Save naik parsial-kuat dengan read-back.
3. Registry TexDB: nama simbol data `registered`/`loaded` ter-resolve per sisi dan Register(null) benar menambah entri (bukan no-op/crash).
4. AddMenuStat: simbol counter per-side ter-resolve untuk snapshot StatsCat; bila tidak, bukti StatsCat hanya field objek + early-return.
5. Asumsi no-input: LIB_KeyboardState/LIB_PointerGetButton = 0 dan wheel = 0 di test APK tanpa perangkat; catat nilai mentah di run pertama.

## 6. Kenapa tanpa .cpp

Registrasi case butuh file bersama (`cases.inc`/CMake/ledger) yang di luar izin worker ini, dan 61/65 simbol sudah terdaftar di wave15 — draft .cpp terpisah akan menduplikasi registrasi dan belum bisa dibuktikan compile/run di perangkat dari sini. Yang jelas dan aman diserahkan adalah triase + rencana case di atas; integrator menulis adapter terarah hanya untuk simbol yang gagal/crash di wave15 atau yang butuh bukti state-terisi, memakai pola seedWG/case_menu_select yang sudah terbukti.
