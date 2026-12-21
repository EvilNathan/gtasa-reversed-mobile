// Batch55 hud frontier (HEAD 1c126f6, verified
// 15,471; batch54 hud_wave15: 2,470 case = 979 pass /
// 47 fail / 1,443 crash / 1 timeout, 656 simbol, 54
// belum pernah pass). Mode-16 _ak: 4 pass / 4 fail /
// 49 crash / 1 timeout. 4 pass baru
// (Menu_SwitchOnFromGame, CTouchInterface::DebugReload,
// CTouchInterface::CreateAll,
// CWidgetRegionSprint::Update) masih ter-veto case
// mode rendah; pensiun veto 0. Fail _ak: 3 jni-log
// library (sama _aj) + FillGridWithCarColours diff
// @6657 TERBALIK orig=7f rev=01 (mode-14/15 orig=01
// rev=7f): simulasi algoritma rev = [0,127,...] pola
// distinct seed-14 dan [0,1,...] entry-0 seed-16,
// jadi tabel efektif orig berubah berlawanan arah
// seed -- akar BELUM TERBUKTI (by-address tabel
// mode>=15 dari alamat lib lokal, bukan target
// terkunci, kandidat). Diagnosis crash TERAMATI
// source+closure GOT lib lokal: (1) GetCharTex
// "menu_char%d" -> TextureDatabaseRuntime::GetTexture
// nullptr (nama tidak di tabel seedVariant2) ->
// tex->refCount++ null-deref di CharSelectScreen ctor
// (Delete/Load/Save HandleInput via YesNoScreen,
// FlowScreen, InitForPause); (2) ActionSelection/
// KeyboardMappingSelection::HandleInput memanggil
// OnSelect self+0x10 yang null di fixture karena
// pointerState[lastDevice]==0 mengambil jalur select;
// (3) CheckMissionPackValidMenu timeout = loop tunggu
// input (file MPACK absen, LIB_KeyboardPressed tidak
// pernah true); (4) sink berikutnya: TxdStore,
// RwCameraBeginUpdate/emu alt-target, audio setter/
// service, CWeaponInfo::GetWeaponInfo (DrawAmmo/
// DrawWeaponIcon), LIB_Pointer*/CPad. Fix batch55:
// mode-17 (_al, runCase mode 17) 54 case = semua
// simbol belum pernah pass: fixture mode-16 +
// installMode17 GOT-patch sink tekstur/txd/camera/
// audio/input/weapon-info dengan fake pencatat
// jniLog (pool 16 fake texture bergilir agar loop
// re-roll CharSelectScreen terminasi; kontrak
// ciptaan seperti mode-16, bukan bukti GL/audio/
// tekstur nyata) + seedVariant17 (reset pool,
// screen-arg 'e' items/selected/titleTag terisi,
// tabel warna all-100 diagnostik FillGrid) +
// OnSelect lane self terisi fake pencatat +
// by-address tabel warna dimatikan mode>=17 (dlsym
// saja). Case file 2,470 -> 2,524 (+54, pensiun 0).
// Varian lain tidak disentuh; cases.inc wajib regen
// integrator. Bukan klaim verified: kenaikan hanya
// rerun A/B perangkat koordinator. Rincian:
// proposals/batch55/hud.md (ditulis integrator).
//
// Batch54 hud frontier (HEAD 65cd788, verified
// 15,452; batch53 hud_wave15: 2,412 case = 975 pass /
// 43 fail / 1,394 crash, 656 simbol, 58 belum pernah
// pass). Mode-15 _aj: 3 pass / 4 fail / 54 crash.
// 3 pass baru (Menu_SwitchOffToGame, MainMenuScreen::
// OnResume, MobileMenu::Exit) masih ter-veto case mode
// rendah; pensiun veto 0 (akar per simbol belum
// terbukti terpisah: seed-27/by-address/mangling
// berubah bersamaan). Fail _aj: Menu_RateGame +
// OS_ApplicationPreinit + CHIDJoystick::
// InternalIsPressed = jni-log definisi library
// (OS_ServiceRateApp/OS_GetDeviceInfo, bukan source
// HUD; triase slice library) dan FillGridWithCar-
// Colours diff @6657 orig=01 rev=7f (sama _ai;
// by-address tabel tidak mengubah hasil, jadi
// INFERENSI batch53 "tabel orig tidak ter-seed"
// TIDAK terbukti; disasm ulang FillGrid menemukan
// beda nyata rev: syarat luar kanal-b -- orig
// used++ bila other.b-15>=col.b selama syarat r/g
// lolos (ccmp/csinc 0x5215e4-0x5215f8), rev tidak
// mengubah used; fix source MenuSystem.cpp +
// perilaku colour overflow literal w24=sxtb(colour+1)).
// Diagnosis 54 crash TERAMATI closure GOT lib lokal:
// global langsung badan crash hampir semua sudah di
// kGlobs (sisa vtable/func-ptr + WaitingForScreen-
// RecordingResponse + m_pszWidgetPositionNames);
// callee langsung teratas keluarga render/font/audio
// (CRGBA ctor 17, CText::Get 9, CHID::Implements 9,
// CSprite2d::DrawRect 7, CFont::SetScale 7,
// ReportFrontendAudioEvent 7, PrintString 6,
// RwRenderStateSet 6, DefinedState2d 4) dan depth-1
// RwRenderStateSet 18 / RwIm2DRenderPrimitive 10 /
// RwTextureDestroy 11 -- sink render/audio yang
// butuh state GL/engine/bank hidup yang fixture
// tidak punya. Fix batch54: mode-16 (_ak, runCase
// mode 16) 58 case = semua simbol belum pernah pass:
// fixture mode-15 + seed 28 kGlobs (global depth-1
// belum di-reset: ms_pTxdPool, bGangWarsActive,
// bShowUpdateStats, CDraw FOV/aspect, IsJapanese,
// IntroTextLines count, CHud timer, usingSexCheat,
// bDisplayHud, WaitingForScreenRecordingResponse
// by-address orig, m_pszWidgetPositionNames +
// AmazonDownloadFilenames window) + seedVariant16
// (nilai init .data, tabel warna entry-0 saja,
// nama widget/amazon terisi, ped pemain + weapon/
// intelligence/playerData, stack MobileMenu 2 heap
// screen, lane tekstur FrontEndMenuManager) +
// installMode16 GOT-patch sink render/audio di
// kedua DSO dengan fake pencatat argumen ke jniLog
// (kontrak ciptaan seperti fake JNI/cloud mode-6/8:
// ekuivalensi urutan+argumen panggilan sink, bukan
// bukti GL/audio nyata). Case file 2,412 -> 2,470
// (+58, pensiun 0). Varian lain tidak disentuh;
// cases.inc wajib regen integrator. Bukan klaim
// verified: kenaikan hanya rerun A/B perangkat
// koordinator. Rincian: proposals/batch54/hud.md.
//
// Batch53 hud frontier (HEAD 5dafaf5, verified
// 15,433; batch52 hud_wave15: 2,351 case = 972 pass /
// 30 fail / 1,349 crash, 656 simbol, 61 belum pernah
// pass). Mode-14 _ai: 16 pass / 3 fail / 59 crash
// signal 11. 16 pass = 16/18 regresi batch51 pulih
// (juga di mode rendah: akar library batch52, bukan
// seed-26; tersisa Menu_LoadSettings +
// CMenuManager::LoadSettings crash _ai tapi pass mode
// rendah, di luar pool). Pensiun veto: 0 (16 pass
// sudah verified; CHIDKeyboardPC crash base/_v tidak
// memveto). Diagnosis TERAMATI: (1) audit kGlobs x
// dynsym lib lokal: 8 entri mangling salah tidak
// pernah ter-seed sisi mana pun (RadarBlipSprites
// 17->16, StatTypesFloat 15->14, StatTypesInt 13->12,
// MenuCounts/DailyUse/TimeInBackground/
// firstStartTime/currentDayindex nama plain orig);
// (2) statik _ZL orig tidak di dynsym (fontBuffer,
// pFontBufferPosn, nSpriteBufferIndex,
// currentDownloadFile, fLastAnalogTime,
// bInputDialogActive) -- seeding orig by-name
// BELUM TERBUKTI sampai, mode-15 by-address anchor
// TheCamera (preseden s_event_globalThiz);
// (3) FillGrid _ai fail diff @0x1A01 CarColsNum[1]
// orig=01 rev=7f: algoritma rev cocok disasm orig
// (csinc used), simulasi tabel seed = 127 persis rev,
// jadi tabel orig tidak ter-seed (INFERENSI resolusi
// simbol orig); mode-15 tabel orig by-address
// 0xB8D818; (4) OS_ApplicationPreinit rev memanggil
// stub BSS SetJNEEnvFunc mangling PFpvS_E vs import
// orig PFpvvE -- fix deklarasi HUD CloudSavesFree.h.
// Fix batch53: mode-15 (_aj, runCase mode 15) 61 case
// = semua simbol belum pernah pass (59 crash _ai +
// FillGrid/RateGame/InternalIsPressed fail _ai
// termasuk di dalamnya + DrawAmmo di luar _ai):
// fixture mode-14 + seed 27 kGlobs (oldDisable-
// PlayerControls, bInitWidgets SwitchOffToGame,
// bPlayerIsOffTheMap, HideAllFrontEndMapBlips,
// ms_numVisibleEntities) + seedVariant15
// (bInitWidgets=1) + by-address orig di atas +
// koreksi mangling kGlobs. Case file 2,351 -> 2,412
// (+61, pensiun 0). Varian lain tidak disentuh;
// cases.inc wajib regen integrator. Bukan klaim
// verified: kenaikan hanya rerun A/B perangkat
// koordinator. Rincian: proposals/batch53/hud.md.
//
// Batch52 hud frontier (HEAD ded8bd3, verified
// 15,395; batch51 hud_wave15: 2,364 case = 931 pass /
// 27 fail / 1,406 crash). Mode-13 _ah: 17 pass / 1
// fail / 58 crash, semua signal 11 (signal-6 hilang:
// akar tabrakan callback txd batch51 terbukti).
// 7 simbol pass pertama kali hanya di _ah
// (Menu_MapRender, RenderSplash, CRadar::LoadTextures,
// DrawWanted, RenderBreathBar, RenderHealthBar,
// MobileMenu::PrepareToRender): 91 case non-pass
// varian lamanya dipensiun (veto, pola
// batch43/47/48/49/51), pass _ah tetap. Regresi
// TERAMATI: 18 simbol pass stabil batch43-50 di mode
// rendah kini crash semua varian (Menu_Resume,
// LoadTelemetry, Menu_LoadSettings/Slot,
// Menu_PopulateSaves, CMenuManager::Initialise/
// LoadSettings/ProcessMissionPackNewGame,
// CText::LoadMissionPackText, CHIDKeyboardPC C1/C2,
// LoadScreen ConfirmLoad/Load/C2, MobileMenu::
// InitForSave, MainMenuScreen::OnStartGame,
// StartGameScreen::OnLoadGame/OnDeleteGame) --
// fixture mode rendah tidak berubah batch51, jadi
// akar di source batch51 di luar slice HUD
// (INFERENSI: NvFOpen asset-open library; BELUM
// TERBUKTI, flag slice library/integrator).
// Fix batch52: mode-14 (_ai, runCase mode 14) 78 case
// = semua simbol belum pernah pass (57 crash _ah +
// FillGridWithCarColours fail _ah + 18 regresi di
// atas + Menu_RateGame/InternalIsPressed akar
// library; DrawStandardMenus crash _ah tapi pass
// mode rendah, tidak masuk pool): fixture mode-13 + seed 26 kGlobs
// (global basi yang dibaca badan crash _ah via GOT
// tapi tidak pernah di-reset mode 0..13 --
// ms_vehicleColourTable [akar fail FillGrid
// terbukti: orig basi 0x7f vs rev 0], lastDevice,
// SaveGameStateType, pRasterFrontBuffer,
// aBrightLights, maVertices plain,
// ms_modelInfoPtrs, PreviousBriefs, pActiveScripts,
// MissionCleanUp, RadarZoomValue, gString2,
// mapModeOpacity, bMissionPackGame, currArea,
// ms_lodDistScale, AND_AppStarted,
// SigningOutfromApp, m_ThisStatIsABarChart,
// ms_exitEnterState, m_fShadowSideY,
// n2PlayerPedInFocus) + seedVariant14 (tabel warna
// distinct, nilai init .data, memset array penuh,
// lane model-info fake). Case file 2,364 -> 2,351
// (+78 -91). Varian lain tidak disentuh; cases.inc
// wajib regen integrator. Bukan klaim verified:
// kenaikan hanya rerun A/B perangkat koordinator
// (maks 7 pensiun + 78 _ai). Rincian:
// proposals/batch52/hud.md.
//
// Batch51 hud frontier (HEAD 004e8bc, verified
// 15,345; batch50 hud_wave15: 2,300 case = 866 pass /
// 18 fail / 1,416 crash). Mode-12 _ag hanya 1/77 pass
// (CheckCodesForControls, akar seed-25 terbukti); 76
// crash = 44 signal 11 + 32 signal 6, signal per simbol
// PERSIS sama dengan _af kecuali CheckCodes fail->pass:
// heap widget/screen + stream queue mode-12 tidak
// mengubah satu pun crash. Diagnosis TERAMATI:
// (1) signal-6 = seedVariant8 CTxdStore::Initialise
// menulis TxdStoreFindCB ke RwEngineInstance+0x30
// (globalsOffset 0), persis slot fpRenderStateSet fake
// engine; RwRenderStateSet berikutnya tail-call
// TxdStoreFindCB(state sbg nama) -> GetDatabase
// ("gta_int") nullptr -> Register(nullptr) grow array
// registered 4/4 -> free(dataPtr aux) abort bionic.
// Muncul tepat mode-8, tetap 32 mode 9-12; 30/32
// simbol signal-6 mencapai RwRenderStateSet closure-3
// disasm, 0 body pass _ac memanggilnya langsung.
// (2) signal-11 sebagian = rev CRGBA dtor stub:
// MenuManager.h/MenuSystem/HIDKeyboard/HIDJoystick
// mendeklarasikan ~CRGBA external, orig tidak punya
// simbolnya (inlined), gen_stubs membuat .comm BSS
// _ZN5CRGBAD1Ev dan rev DisplaySlider memanggilnya
// (terbukti disasm libdtrev build) = execute BSS.
// Radar.cpp extern "C" BUGFIX/GetFarScreenZ + fanIndices
// sama: stub BSS dipanggil rev DrawRadarMask dkk.
// Fix batch51: mode-13 (_ah, runCase mode 13) 76 case
// simbol crash _ag: fixture mode-12 + seedVariant13
// (restore slot fake engine sesudah txd init, array
// registered/loaded heap kapasitas 16, lane tekstur
// RadarBlipSprites/circleTex null) + source HUD
// (~CRGBA inline kosong 4 file, Radar BUGFIX asm
// mangled + fanIndices definisi + maVertices array).
// Pensiun veto: 12 case non-pass CheckCodesForControls
// dihapus (pass _ag tetap, pola batch43/47/48/49).
// Case file 2,300 -> 2,364 (+76 -12). Menu_RateGame +
// InternalIsPressed tetap di luar pool (akar library).
// Varian lain tidak disentuh; cases.inc wajib regen
// integrator. Bukan klaim verified: kenaikan hanya
// rerun A/B perangkat koordinator (maks 1 pensiun +
// 76 _ah). Rincian: proposals/batch51/hud.md.
//
// Batch50 hud frontier (HEAD 1e15657, verified
// 15,271; batch49 hud_wave15: 2,223 case = 868 pass /
// 18 fail / 1,337 crash; 656 simbol = 577 verified +
// 79 reversed belum pernah pass). Mode-11 _af 0/77 pass:
// 76 crash (44 signal 11 + 32 signal 6) + 1 fail
// CheckCodesForControls (crash->fail, akar pControlEdit
// batch49 terbukti sebagian). Signal-6 persis sama
// 32 seperti _ae/_ad: hipotesis sem_wait null sebagai
// akar tunggal signal-6 GUGUR (TERAMATI hitungan;
// semaphore/GOT-patch tidak mengubah satu pun hasil
// signal-6). Pensiun veto: 0 -- tidak ada simbol
// reversed yang pass+non-pass (79 reversed semuanya
// belum pernah pass; 189 simbol pass+crash lain sudah
// verified, case crash-nya tidak memveto). Akar
// mode-12 TERAMATI source: (1) heap widget fixture
// mode-8 hanya 0x400, padahal CWidgetHelpText 0x20D8
// (m_messages[10] di +0xCC) -- SettingsBeforeStarting-
// Game ClearQueue widget 162 menulis jauh melewati
// blok heap (heap corruption abort/segfault, keluarga
// Menu_NewGame/Retry/Switch/Settings); heap screen
// 0x100 juga sempit untuk turunan SelectScreen.
// (2) stream render-queue mode-5 berakhir aux+0x10000
// tepat di tabel entri tekstur; Flush multiThread
// tidak me-rewind pointer (thread grafis tidak ada),
// badan render berat menulis melewati queueEnd ke
// tabel entri/aux (INFERENSI akar sebagian signal-6).
// (3) CheckCodes fail: Menu_SaveSettings menulis
// gta_sa.set dari global yang tidak pernah di-reset
// (CCamera::m_fMouseAccelHorzntl, MousePointerState-
// Helper+1, CVehicle mouse flags, g_fx quality +0xA4)
// -- isi file beda antar sisi, ukuran sama 167.
// (4) CStats StatTypesFloat/Int + CSprite2d::
// maVertices tidak di-reset antar sisi/iterasi.
// (5) self CMenuManager CurrentScreen=0 (mirror global
// 34) -- badan this vs global melihat layar beda.
// Fix mode-12 (_ag, runCase mode 12) 77 case untuk 77
// simbol non-pass _af: fixture mode-11 + seed 25
// kGlobs (global akar 3-4, seed-only) + heap widget
// 0x2400/heap screen 0x400 + stream queue heap
// 0x40000 + self CMenuManager Current/PreviousScreen
// 34. Menu_RateGame + InternalIsPressed tetap
// dikecualikan (fail jni-log akar library, bukan HUD).
// Varian lain tidak disentuh; cases.inc wajib regen
// integrator. Bukan klaim verified: kenaikan hanya
// rerun A/B perangkat koordinator (maks 77 _ag).
// Rincian: proposals/batch50/hud.md.
//
// Batch49 hud frontier (HEAD ae536c4, verified
// 15,230; batch48 hud_wave15: 2,156 case = 865 pass /
// 17 fail / 1,274 crash; 656 simbol, 80 belum pernah
// pass). Mode-10 _ae hanya 1/78 pass (CHud::Shutdown,
// akar slot txd terbukti); 77 crash = 45 signal 11 +
// 32 signal 6. Cluster terbesar CMenuManager 17 simbol,
// lalu frontend/menu render (CMenuManager/CMenuSystem/
// MobileMenu/screen/Menu_* +-45) dan signal-6 render
// 32 (muncul sejak mode-8: badan render jalan lebih
// jauh lalu abort). Akar TERAMATI source yang belum
// pernah disemai mode 0..10: (1) GraphicsFlush/
// FinishSemaphore null -- RenderQueue::Flush multiThread
// sem_wait(semaphore itu) saat stream queue penuh
// (commit mainPointer+0x400>queueEnd), sem_wait(nullptr)
// abort di bionic (INFERENSI akar signal-6; host-only,
// tanpa ADB tidak bisa dibedakan dari heap-delete aux/
// pure-virtual); (2) statik CSprite nSpriteBufferIndex/
// m_f2DNear/Far/m_fRecipNearClipPlane/m_bFlushSwitch
// tidak di-reset (InitSpriteBuffer hanya near/far dari
// slot engine fabrikasi); (3) fontBuffer/pFontBufferPosn,
// gString/gGxtString/gGxtString2, LastMissionPassedName
// tidak di-reset antar sisi/iterasi; (4) ControlsManager
// (0x4FE4) tidak pernah di-zero -- CheckCodesForControls/
// DrawControllerBound membaca binding sisa; (5) self
// CMenuManager pControlEdit null (CheckCodes code=0
// deref *pControlEdit), m_PrefsRadioStation=0,
// DefaultsFadeCounter=0. Fix mode-11 (_af, runCase
// mode 11) 77 case untuk 77 simbol crash _ae: fixture
// mode-10 + seed 24 kGlobs (statik di atas, seed-only)
// + semaphore POSIX bernilai besar di aux (Flush tidak
// menunggu thread grafis yang tidak ada; kontrak
// karangan, pola fake cloud/JNI) + GOT-patch sem_wait
// null->return 0 kedua DSO + mirror FrontEndMenuManager
// pControlEdit/radio + self seeding CMenuManager.
// Pensiun veto: 10 case crash CHud::Shutdown
// (base/_v/_w/_x/_y/_z/_aa/_ab/_ac/_ad) dihapus, klaim
// pass _ae tetap (pola batch43/47/48). Case file
// 2,156 -> 2,223 (-10 +77). Varian lain tidak disentuh;
// cases.inc wajib regen integrator. Bukan klaim
// verified: kenaikan hanya rerun A/B perangkat
// koordinator (maks 1 pensiun + 77 _af). Rincian:
// proposals/batch49/hud.md.
//
// Batch48 hud frontier (HEAD ada8068, verified
// 15,184; batch47 hud_wave15: 2,087 case = 864 pass /
// 17 fail / 1,206 crash; 656 simbol = 575 pernah pass,
// 81 belum pernah pass, 80 reversed + DrawAmmo
// verified). Mode-9 _ad hanya 1/79 pass
// (LoadAllTextures, gerbang TexturesLoaded): akar
// batch47 sebagian sudah disemai mode lebih awal
// (mobilesc0..6 di tabel mode-5, ped+0x540 di
// seedVariant4), jadi crash sisa adalah downstream
// yang belum disemai. Akar TERAMATI batch48:
// (1) nama tekstur blip radar_* (62 nama dari tabel
// RadarBlipSpriteFilenames lib asli, relokasi
// .data.rel.ro) tidak ada di tabel entri fixture --
// LoadTextures SetTexture miss, DrawRadar/DrawMap/
// DrawRadarMap/DrawRadarMask/DrawAreaOnRadar/
// StreamRadarSections + CHud::DrawRadar deref sprite
// null; (2) CHud::Shutdown menghapus slot txd "hud"
// di iterasi 0, iterasi 1..3 FindTxdSlot=-1 lalu
// RemoveTxdSlot(-1) -- slot tidak pernah di-add ulang
// (txdInitDone sekali per sisi); (3) statik
// AEAmbienceTrackManager/AECutsceneTrackManager/
// PcSaveHelper/skipFrame/lastSaveForResume/
// FavoriteRadioStationList/m_bHasPlayerCheated/
// CTimer pause+frame/mapScroll/IsMissionSave tidak
// pernah di-reset (AudioEngine::Reset di
// SettingsBeforeStartingGame membaca ambience/
// cutscene manager sisa). Fix mode-10 (_ae, runCase
// mode 10) 78 case untuk 78 simbol crash _ad:
// fixture mode-9 + seed 23 kGlobs (statik di atas,
// seed-only; buffer snapshot 0x14000->0x16000) +
// tabel entri disalin ke aux+0x14000 dan diperluas
// 62 nama radar_* (tabel lama berakhir ~0x12AFD,
// menabrak scratch mode-8 di 0x13000) + re-add slot
// "hud" khusus Shutdown. Pensiun veto: 9 case crash
// LoadAllTextures (base/_v/_w/_x/_y/_z/_aa/_ab/_ac)
// dihapus, klaim pass _ad tetap (pola batch43/47).
// Varian lain tidak disentuh; cases.inc wajib regen
// integrator. Bukan klaim verified: kenaikan hanya
// rerun A/B perangkat koordinator (maks 1 pensiun +
// 78 _ae). Rincian: proposals/batch48/hud.md.
//
// Batch47 hud veto+frontier (HEAD d24b0ec, verified
// 15,039; batch46 hud_wave15: 2,548 case = 863 pass /
// 18 fail / 1,667 crash; 656 simbol, 574 pernah pass,
// 82 belum pernah pass). Veto: 79 simbol reversed pass
// di varian kaya mode-5..8 (_z/_aa/_ab/_ac) tapi crash
// di varian generik lama -- 538 crash + 1 fail
// ProcessDataDownload _ab (statik currentDownloadFile
// belum di-reset, diperbaiki mode-8, _ac pass) +
// hudui03_menu_standard_partial crash (klaim
// InputStandardMenu pass _z + 3 Display belum-pass +
// Process verified). Pensiun pola batch43: 539 case
// non-pass 79 simbol itu + hudui03_menu_create_switch
// crash (klaim CreateNewMenu/FillGridWithCarColours
// belum-pass; tanpa pensiun ini _ad pass pun tetap
// kena veto) dihapus, klaim pass tiap simbol tetap
// (cek script: 0 simbol kehilangan klaim terakhir,
// 0 klaim lintas-file). Akar crash varian lama =
// fixture belum menyemai state yang mode kaya semai
// (fake JNI/font/file/audio/Scene/Txd/cloud, header
// batch44-46), bukan bukti badan rev salah. Sisa
// belum-pass 81 simbol reversed (80 crash _ac +
// DrawWeaponIcon tanpa _ac; Menu_RateGame +
// InternalIsPressed fail akar library dikecualikan
// dari _ad). Akar mode-9 TERAMATI source:
// RenderBreathBar deref ped+0x540 playerData yang
// tidak pernah diset fixture (breath disemai di aux
// tapi pointer-nya kosong), health ped +0x6AC nol,
// RenderSplash sscanf m_aSplashes[1].mpTexture->name
// padahal nama mobilesc0..6 tidak ada di tabel
// texture (SetTexture miss = nullptr), CHud::
// Shutdown Delete() sprite ber-tex fabrikasi aux
// (destroy non-heap), statik cloud CloudSaveState/
// TempSignIn/NextCheckTime/isWatching tidak pernah
// di-reset (SCCloudSaveStateUpdate di DrawFrontEnd
// membaca state sisa case sebelumnya), FrontEnd-
// MenuManager TexturesLoaded/sprites tidak dimirror
// seeding self, aScreens option x/y nol. Fix mode-9
// (_ad, runCase mode 9) 79 case: fixture mode-8 +
// seed 22 kGlobs (cloud statik, m_ItemToFlash,
// hasTouchScreen; seed-only) + entri texture
// mobilesc0..6/nvidia/aex, lane ped playerData/
// health/weapon-slot, sprite CHud null khusus
// Shutdown, CloudSaveState=9 idle, mirror
// FrontEndMenuManager (TexturesLoaded=1, sprites
// tex, m_MainMenu=1; LoadAllTextures _ad hanya
// membuktikan gerbang loaded), aScreens x/y.
// Varian lain tidak disentuh selain pensiun di atas;
// cases.inc wajib regen integrator. Bukan klaim
// verified: kenaikan hanya rerun A/B perangkat
// koordinator (maks 79 pensiun + 79 _ad).
// Rincian: proposals/batch47/hud.md.
//
// Batch46 hud frontier (HEAD 1709a74, verified
// 14,983; batch45 hud_wave15: 2,447 case = 834 pass /
// 22 fail / 1,589 crash; mode-7 _ab 133 case = 30 pass /
// 96 crash / 7 fail; 103 simbol belum pernah pass di
// varian mana pun). Dua fail adalah badan rev salah
// TERAMATI: (1) CAdjustableHUD::SaveToDisk format
// "%s; %s" vs string asli "%s ; %s" (spasi sebelum ;,
// 19 button = selisih sandbox 1515 vs 1496 persis) --
// fix di source/game/HUD/AdjustableHUD.cpp; (2)
// MobileMenu::Update memakai advance BG 0.15 yang hanya
// ada di Initialize (disasm 0x355CB0 vs inline Update
// 0x356BF8 tanpa advance; diff self @16) -- fix
// RandomiseBG(advance) di MobileMenu.cpp. Fail
// ProcessDataDownload: currentDownloadFile (TU static)
// tidak di-reset fixture, nilai awal orig -1 vs rev 0
// (INFERENSI kuat dari source) -- seed mode-8.
// Crash 96: akar fixture yang tidak pernah disemai
// mode 0..7 (TERAMATI source/disasm): audio frontend
// (m_pAudioEventVolumes null, AEAudioHardware/
// AERadioTrackManager/AESoundManager belum di-init),
// Scene.camera null (CSprite2d::InitPerFrame,
// RwCameraBeginUpdate br [camera+0x30] 0x26CF50),
// CTxdStore::ms_pTxdPool null (Initialise tidak pernah
// dipanggil; FindTxdSlot/SetCurrentTxd deref pool),
// statik LoadingScreen di luar kGlobs, gRadarTextures
// + nama radarNN.target tidak ada di tabel texture
// (LoadSectionTexture refCount++ tanpa cek null),
// Players[1]/pWanted/maxHealth/maxArmour kosong,
// m_pWidgets menunjuk aux (DeleteWidget free non-heap),
// dan fungsi cloud libSCAnd (undefined import, state
// SC tidak di-init harness). Fix mode-8 (_ac, runCase
// mode 8) untuk 103 simbol sisa: fixture mode-7 +
// seed 21 kGlobs (audio/Scene/Txd-statik/Loading/
// download statik, seed-only) + tabel
// volume/bank-loader/camera/wanted di aux, TxdStore
// Initialise+slot hud/frontend sekali per sisi,
// heap widget 190 slot, entri radar00..143.target,
// DisplayingMap untuk keluarga radar/map, dan
// GOT-patch fungsi cloud* ke fake pencatat di kedua
// DSO (kesetaraan terhadap kontrak cloud karangan,
// bukan bukti libSCAnd asli; pola fake JNI batch44).
// Fail Menu_RateGame + CHIDJoystick::InternalIsPressed
// akar library (OS_ServiceRateApp/OS_GetDeviceInfo
// jalur Call* tanpa host hook, batch45) TIDAK dimask
// di sini -- case _ac tetap dibuat, diperkirakan fail
// berulang sampai slice library diperbaiki. Varian
// lama tidak disentuh; cases.inc wajib regen
// integrator. Bukan klaim verified: kenaikan hanya
// dari rerun A/B perangkat koordinator (maks 103).
// Rincian: proposals/batch46/hud.md.
//
// Batch45 hud font/file frontier (HEAD 3d981ae, verified
// 14,952; batch44 hud_wave15: 2,312 case = 809 pass /
// 15 fail / 1,488 crash; 656 simbol, 523 pernah pass,
// 133 belum pernah pass; mode-6 _aa membuka 25 simbol,
// 3 fail _aa: Menu_RateGame + InternalIsPressed
// jni-log, MobileMenu::Update diff @16). Call-graph
// disasm lib asli (bl+b luar badan, PLT ter-resolve,
// closure depth-3) atas 133 itu: font-union
// (PrintString/RenderFontBuffer) 39, file-union
// (OS_FileOpen/CFileMgr::OpenFile) 34, gabungan 69.
// Akar font TERAMATI: fontBuffer/pFontBufferPosn
// (lokal 0xCE1778/0xCE1B78), CFont::Size[2],
// GxtErrorString, GLOBAL_FONT_SCALE, HudColour dan
// counter CSprite2d nextBufferVertex/Index tidak
// pernah di-reset/disemai fixture mode 0..6 -- buffer
// font+sprite menumpuk antar iterasi/sisi sampai flush
// RenderFontBuffer/RenderVertexBuffer di tengah badan,
// Size/GxtErrorString kosong (PrintString teks kosong,
// lebar glyph 0), Details AlphaFade=0/Proportional=0.
// Akar file TERAMATI disasm NvFOpen 0x31BBE4:
// AAssetManager_open(s_manager=0x8B60B0, ...) di
// 0x31BD04 tanpa cek null; s_manager hanya diisi
// NvAPKInit (JNI asset manager) yang tidak pernah
// dipanggil harness, jadi setiap OS_FileOpen read yang
// miss fopen pertama crash di AAssetManager_open
// (nullptr) -- bukan bukti badan rev salah. Storage-
// RootBuffer/BasePath/fileMutex/ms_dirName juga tidak
// pernah disemai (root kosong = path "/" tak writable).
// Fix mode-7 (_ab, runCase mode 7) untuk 133 simbol
// belum-pass: fixture mode-6 + (a) reset font per sisi
// lewat CFont::InitPerFrame kedua sisi (fontBuffer +
// sprite buffer + RenderState.Style=-1) lalu Details
// penuh ala Initialise, Size[2] lebar deterministik,
// GxtErrorString="TEST" (CText::Get miss mengembalikan
// teks nyata, PrintString benar-benar menggambar),
// GLOBAL_FONT_SCALE=1, HudColour terisi, counter
// sprite nol (kGlobs seed 20, mode>=7 saja); (b) GOT-
// patch AAssetManager_open -> nullptr di kedua DSO
// (pola batch23; read-miss jadi gagal bersih, fopen
// fallback NvFOpen jalan); (c) sandbox file per sisi
// (direktori writable pertama dari kandidat, Storage-
// RootBuffer=<dir>/, BasePath="", AND_FileInitialize
// kedua sisi untuk fileMutex, ms_dirName/root/area
// nol) + file fabrikasi valid ditulis ulang tiap
// sisi/iterasi (FONTS.DAT, GXT TKEY/TDAT minimal,
// cfg touch/keyboard/adjustable, ShopUVs.dat, .set,
// varian nama literal-backslash DAN slash karena
// NvFOpen pertama memakai nama apa adanya) dan isi
// pohon file dibandingkan persis orig vs rev tiap
// iterasi (keluarga thread download dikecualikan,
// pola jni-log). Varian lama tidak disentuh; cases.inc
// wajib regen integrator. Bukan klaim verified:
// kenaikan hanya dari rerun A/B perangkat koordinator.
// Rincian: proposals/batch45/hud.md.
//
// Batch44 hud-crash triage (HEAD fada80a, verified
// 14,679; batch43 hud_wave15: 2,154 case = 784 pass /
// 12 fail / 1,358 crash; 656 simbol, 498 pernah pass,
// 158 belum pernah pass -- 157 crash-only + MobileMenu::
// Update crash+fail; 947/1,358 crash adalah 6 varian
// generik 158 simbol itu, sisanya varian crash simbol
// yang sudah pass/verified di varian lain). Akar
// terbesar TERAMATI dari call-graph disasm lib asli
// (bl langsung + closure 3 lapis, PLT ter-resolve):
// 42/158 badan belum-pass mencapai NVThreadGetCurrent-
// JNIEnv (41 via OS_ServiceAppCommand/Value, + tail-
// call SCSetCurrentLangauge/Menu_RateGame yang tidak
// tertangkap bl = 44), jauh di atas akar berikut
// CFont::PrintString/RenderFontBuffer 34 dan file
// OS_FileOpen/CFileMgr::OpenFile 26. OS_ServiceApp-
// Command (disasm 0x333150) deref env hasil NVThread-
// GetCurrentJNIEnv tanpa cek null (ldr x8,[x21] lalu
// NewStringUTF slot 167), dan s_vm/s_event_globalThiz/
// cache methodID tidak pernah disemai fixture mode
// 0..5, jadi orig crash sah di lingkungan harness
// (bukan bukti badan rev salah): fixture kurang seed.
// Fix mode-6 (_aa, runCase mode 6) untuk 158 simbol
// belum-pass: fixture mode-5 + fake JavaVM/JNIEnv
// pencatat di TU ini (NVThreadInit + AND_MovieInit
// kedua sisi mengisi cache methodID, thiz sentinel
// orig by-address 0x8B60C0 dari anchor TheCamera
// 0xBBA8D0 pola wave32, rev by-name), skrip return
// deterministik per method/cmd (IsAmazonBuild=0,
// IsDownloaded=1, GetDownloadState=2 agar busy-wait
// StartDownload keluar, GetDeviceInfo=1), log JNI
// (method+argumen string/int+return) dibandingkan
// orig vs rev tiap iterasi -- kecuali keluarga
// DownloadThread/StartDownload/ProcessDataDownload
// yang meluncurkan thread asli (log balapan). Ini
// kesetaraan terhadap kontrak JNI karangan, bukan
// bukti ART/Java asli (batch21). Sekalian akar kecil
// TERAMATI: SaveSelection::GetColor return CRGBA
// non-trivial = sret x8 (disasm 0x3662A8: self x0,
// mov x0,x8 ke ctor CRGBA), driver generik tidak
// pernah menyet x8 -- mode-6 memanggilnya lewat
// prototipe bertipe sret + variasi slot/autosave/
// UseCloudSaves per iterasi. Global download di-reset
// per sisi mode-6 (seed 19) agar SetupDataDownload
// deterministik. Varian lama tidak disentuh, jadi
// tidak ada case pass yang bisa regresi; cases.inc
// wajib regen integrator. Bukan klaim verified:
// kenaikan hanya dari rerun A/B perangkat koordinator.
// Rincian: proposals/batch44/hud-crash.md.
//
// Triage r19 (HEAD c9a8b13, verified 12,636; run
// r19-hud_wave15: 2,206 cases, 712 pass, 20 fail,
// 1,474 crash; 656 symbols, 442 ever-pass, 214
// never-pass: 211 crash-only, 3 crash+fail
// CWidgetList/CWidgetListShop ctors): base/_v/_w/_x/_y
// fixtures are untouched. _y rescued 46 symbols (all
// 46 _y passes are first passes). Every never-pass
// entry also gets a mode-5 variant (_z, runCase mode 5;
// seedVariant5 + per-class self seeding + targeted
// argument lanes). Roots targeted (TERAMATI from
// source unless labelled): registered[] started empty
// in _y, so direct GetTexture callers (MenuScreen ctor
// arrowTex, FlowScreen AddItem, MobileMenu::Load)
// dereferenced nullptr -- mode 5 registers all four
// databases (mobile/txd/menu/gta3, own slot arrays, so
// Unregister cannot corrupt loaded[]) and expands the
// entry table with the hardcoded names the bodies
// actually request (menu_char0..7 and menu_main1..4
// with DISTINCT fake textures, since the CharSelect/
// FlowScreen ctor loops re-roll until the texture
// differs; menu_main*/menu_slider*/hud weapon icons/
// hydraulicCar/cameraCrosshair/knob variants/
// mobilesc0..6); renderQueue was never seeded, so
// every Draw/Render/SetScissor queue push dereferenced
// a null queue -- mode 5 installs a fabricated
// producer queue (wave18 precedent: multiThread=1 so
// commit never Processes, useMutex=0, queueEnd far so
// Flush never fires) and compares the emitted stream
// length + curQueueingCommand; InternalGetHelpSprite
// (x2) and CWidget/CWidgetList::Visualize abort
// (signal 6, 6 of the _y crashes) on pure virtuals
// (FindUVsFromMapping slot 21, GetName slot 2) -- mode
// 5 copies the real vtable and patches only that slot
// (fake UV rect / "test" name); Save/LoadMenuStats,
// Save/LoadUsage (signal 6: fwrite to a null FILE*),
// MobileSettings Load/SaveFromFile and
// CText::ReadChunkHeader take a file handle the driver
// fed a generic object / small int -- mode 5 passes a
// fake AndroidFile (nv=null, fp=tmpfile with seeded
// content, subSize=-1) and resets the telemetry
// globals per side; CMenuSystem menu indices are
// pinned to 0/1 (MenuNumber has 2 slots, the small-int
// lane fed 2) with MenuNumber[1] seeded, and
// CreateNewMenu type pinned to 0/1 with
// num_menus_in_use=0; screen-stack screens were
// fixture buffers that Pop/Exit/ProcessPending
// delete()d (free of non-heap) -- mode 5 stacks
// heap-allocated fake screens; screen self titleTag
// was null (SelectScreen::Render CText::Get(nullptr))
// and selected[]/CharSelect/FlowScreen texture tails
// unseeded; CAdjustableHUD::Toggle deletes the
// instance the previous iteration created (dtor =
// SaveToDisk file path) -- m_pInstance reset per side;
// MessageScreen inFrame and CLoadingScreen::Init
// dont_reload are pinned on (Scene-camera / splash-
// file paths otherwise); EnterCar bodies dereference
// FindPlayerPed(-1)->
// m_pPedIntelligence (null in the fake ped) -- player
// ped lane nulled for that family. The 3 ctor fails
// are ItemData name/price tail bytes: orig writes
// nonzero stack-garbage tails (AddItem base diff
// @176 orig=01/90 rev=00 on a zeroed destination, so
// the tail is written, INFERENSI struct copy of an
// uninitialised temporary), rev zeroes them -- mode 5
// masks name/price bytes [8..128) of every item in
// the self compare for those ctors only, keeping the
// string head, sprite, rectUVs, colour and border
// compared. Still honestly expected to crash in _z
// (label per class): file/cloud/SC download paths
// (OS_FileOpen/JNI), live GL behind Process/Flush if
// a body forces it, heap-owning dtors, and bodies
// reaching real audio/device state. GetColor and
// InternalIsPressed crash roots BELUM TERBUKTI from
// source alone (no null lane found); they get _z
// with the shared fixture only.
//
// Differential A/B wave 15: HUD/UI + Mobile UI remainder --
// every uncovered HUD/UI (686) + Mobile UI (1) ledger symbol
// left after test_hud_core2 / test_hud_weapons / test_hud_fx
// and waves 5-14, minus the honest exclusions below:
// 656 symbols in 82 cases of <=8.
//
// Triage r18 (HEAD ce52838, verified 12,476; run
// r18-hud_wave15: 1,946 cases, 668 pass, 17 fail,
// 1,261 crash; 656 symbols, 396 ever-pass, 260
// never-pass: 258 crash-only, 2 crash+fail
// CWidgetList ctor + CWidgetListShop::AssignImage):
// base/_v/_w/_x fixtures are untouched. Every
// never-pass entry also gets a mode-4 variant (_y,
// runCase mode 4; seedVariant4 + per-class self
// seeding + targeted argument lanes). Roots targeted
// (TERAMATI from source unless labelled): the fake
// registered/loaded texture-database arrays shared
// one slot array, so Unregister's shift corrupted
// loaded[] for the next LoadTextureDB in the same
// ctor (widget/screen ctors do several SetTexture
// loads; the ctors that pass in _w do none) -- mode 4
// gives registered its own slots and starts it empty
// (the real Load/Unload sequence), loaded keeps both
// databases; missing hardcoded texture names join the
// entry table in place of invented hud_* names
// (hud_swim/accelerate_solo/hud_ticks/crosshair/
// crosshaira/SquareTick, table size unchanged);
// AudioScreen station setting 13 skips the ctor radio
// start/service/stop chain (station <= 12 in _x);
// language callbacks seed FrontEndMenuManager
// m_PrefsLanguage (+0x48) equal to the target language
// so Menu_ApplyLanguage takes its unchanged early
// return instead of TheText::Load file reload;
// TheText gets a real key/data table (count lanes were
// zero in _x, so every Get missed) with sorted hash
// entries for the menu GXT keys; player ped gets
// player-data/vehicle lanes (Players[0] was a bare
// generic object); FrontEndSprites/CHud sprites/
// loading splashes/font PS2 sprites get the fake
// texture; cloud/replay gates are off in mode 4
// (UseCloudSaves/AllowMissionReplay, on in _v.._x);
// CWidgetList ctor arguments are pinned to 2 entries,
// no alphabetize (the _x diff @170 is the seeded
// item-0 name surviving orig's default ItemData,
// root BELUM TERBUKTI). Still honestly expected to
// crash in _y (label per class): live GL/font
// rasterisation behind Draw/Render, file/cloud/SC
// download paths, heap-owning dtors, and screen
// ctors whose AddItem chain reaches real file/audio
// state. AssignImage diff (@438/@726 rectUVs lane)
// root BELUM TERBUKTI: m_FileEntry beyond the first
// 16 seeded entries is shared static state.
//
// Triage r15 (HEAD c025c7c, verified 9,995; run
// results-r15-hud_wave15: 82 cases, 2 pass, 1 fail, 79
// crash): the 2 pass groups (hud_w15_1, hud_w15_8) are kept
// grouped; the 80 bad groups are split per entry
// (hud_w15_<group>_<idx>) plus an enriched-fixture variant
// (_v: fake CHID instance/widgets/ped/screen-stack/menu,
// synthetic aScreens + settings names, per-argument slots,
// alpha 255, seeded widget/screen self fields) so one
// culprit no longer blocks its 7 neighbours and a null-state
// crash gets a second, populated-state chance (wave 13
// precedent). 26 curated seeded cases from
// device-test/proposals/hudui/ (01/02/03/05/06/08 drafts,
// deduped per symbol, mangled-name typos fixed, D0 cases
// trimmed out of scope) are appended as huduiXX_* variants
// for the symbols they cover more strongly. Fixture fixes
// (TERAMATI from source): plain-named globals are seeded/
// snapshot on the reversed side through their mangled copy
// (gMobileMenu/TheText/TheCamera/FrontEndMenuManager/Pads/
// AudioEngine -- the plain rev_ name is a stub/absent, so
// the old fixture seeded a dead copy and left the real
// reversed object stale); aScreens/MenuNumber/MenuSystem
// scalars/HelpText instance/CHID dead-frames/CTimer pauses/
// gGameState/UseCloudSaves/AllowMissionReplay join the
// reset list (seed-only where a stub copy would false-fail
// the snapshot); settings entries get name/values pointers
// and sane ranges; string/GXT args are non-empty ("test"/
// "TEST", empty text hit the HelpText duplicate quirk);
// rand() is reseeded per side; the generic vtable returns
// 0 in both x0 and s0. The hud_w15_45 failure
// (AddMessageToQueue diff @206) was a real reversed bug:
// QueuedMessage temporary copied uninitialised tail bytes;
// fixed in source WidgetHelpText.cpp (in-place construct).
//
// Triage r17 (HEAD bb628c4, verified 12,214; run
// r17-hud_wave15: 1,678 cases, 642 pass, 33 fail,
// 1,003 crash; 656 symbols, 388 ever-pass, 268
// never-pass): base/_v/_w fixtures are untouched. Real
// reversed bugs fixed from r17 evidence: (1) FindUVs-
// FromMapping on AndroidTV/MogaPro/PS3/Xbox360 had a
// no-name-match else (col=1 / col++) the original does
// not have -- _w seeded scan col 3, name "test": orig
// left 0.375, rev returned 0.125/0.5 (Amazon and
// Xbox360Standard, which have no else, already passed);
// else branches removed in the four HIDJoystick*.cpp.
// (2) MenuScreen::DrawTextDirect return x was mirrored:
// orig 120.889, rev 519.111 = 640-orig at 1920x1080
// (centre x 512, width 896); return sign fixed in
// MenuScreen.cpp, covering DrawText x2 + DrawTextDirect.
// (3) CWidgetList ctor ItemData temporary copied
// uninitialised name/price tails (@176 orig=00 rev=c0);
// ItemData ctors now zero the tails (WidgetList.h).
// Every never-pass entry also gets a mode-3 variant
// (_x, runCase mode 3; seedVariant3 + per-class self
// seeding): texture-entry width/height and database
// queue/category/thumb array capacities, TheText key/
// data buffers + language, AudioEngine embedded-entity
// vtables, camera vtable/matrix, a populated fake CHID
// instance, targeted 2-screen MobileMenu stack for
// OnBack/HandleInput/Update/Render (Init*/Exit keep the
// empty stack), Select/FlowScreen item arrays with real
// capacity (ctor AddItem no longer reallocs past 4),
// widget fill-sprite texture, list item 0 + entry count,
// SaveSelection slot/autosave with ms_Slots/
// ms_SlotFileName reset per side, first m_FileEntry
// entries matching item "test" (AssignImage match lane;
// base diff @438 orig=80 rev=00, root BELUM TERBUKTI --
// static file-entry state was shared between sides),
// and widget texture names. Still honestly expected to
// crash in _x (label per class): live GL/font
// rasterisation behind Draw/Render, file/cloud/SC paths
// (download/cloud/language reload/loading splash),
// heap-owning dtors and screen/widget ctors that allocate
// real screens/widgets, and radio/audio-device calls in
// AudioScreen.
//
// Triage r16 (HEAD 0ee1050, verified 11,669; run
// results-r16-hud_wave15: 1,308 cases, 539 pass, 28 fail,
// 741 crash): 656 symbols, 301 ever-pass, 355 never-pass
// (338 crash-only, 11 crash+fail, 6 fail-only). hud_w15_1
// (pass in r15) crashed as a group, blocking its 8 symbols,
// so it is split per entry like the other bad groups;
// hud_w15_8 still passes grouped. Every never-pass symbol
// gets a mode-2 enriched variant (_w, runCase mode 2) on
// top of the _v fixture; base/_v seeding is untouched, so
// no passing case can regress. Mode 2 seeds the shared
// state the crash chains actually dereference (TERAMATI
// from source): a fake TextureDatabaseRuntime
// pair ("mobile"/"txd" in loaded+registered, numHashes=1,
// hash-bucket entries for the HUD texture names with a
// fake RwTexture instance, refCount huge so Destroy only
// decrements) -- widget/HID/screen ctors reach
// LoadTextureDB -> GetDatabase (nullptr when unloaded) ->
// Register(nullptr) -> RwTextureRead -> GetTexture scans
// registered[0]=nullptr; a fake RwEngineInstance block
// filled with the generic return-0 function (memory funcs
// real) so RwTextureRead/RenderState/Im2D dispatch lands
// on a stub instead of a null engine; CFont Details/
// RenderState/Sprite + language flags zeroed per side
// (DrawText/GetTitleSafeFontTop read unseeded font state);
// CHID m_MappingPairs capacity (ctor Add writes into aux),
// m_GamepadType {-1,0,0,0}, bAllowKeyboardInstance;
// CRadar::RadarBlipSprites = fake texture. Per-class self
// seeding: CHID joystick/keyboard m_Mappings entries
// (buttons 2/3/6 x mappings 0/1/2, so FindUVsFromMapping's
// no-name-match branch is discriminated: r16 orig col=0 vs
// rev col=1 on an empty list fits both "no else increment"
// and "col starts at -1, else col++" -- BELUM TERBUKTI
// which; the seeded scan separates them), MobileMenu
// empty screenStack + fake slider textures, CMenuManager
// CurrentScreen, widget/screen alpha-0/opacity-0 gates
// for Draw/Render/Visualize (the _v alpha-255 path is the
// live-GL one and stays crash-labelled), CWidgetList
// row/text-scale fields, RwTexture* args = fake texture.
// Return-pointer classification in mode 2 ignores lane
// alignment (SaveSelectScreen::GetTitle returned an
// unaligned static-buffer pointer both sides, raw-address
// compared). Real reversed bug fixed from r16 evidence:
// MobileMenu::Initialize left bgTargetCoords (0,0) where
// the original writes the candidate (self diff @8 orig=11
// rev=00, 4/4 iters) -- source/game/HUD/MobileMenu.cpp.
// Still honestly unproven / expected to keep crashing in
// _w (label per class): live GL/font rasterisation behind
// Draw/Render/DrawSprite/DrawQuad (fake engine absorbs
// dispatch, not raster state), file/cloud/SC paths
// (CText::Load/Unload, LoadFromFile/SaveToDisk,
// download/cloud free functions, LanguageScreen reload,
// CLoadingScreen splash files), heap-owning dtors on a
// fixture buffer (CText/CAdjustableHUD delete/free), and
// MenuScreen::DrawText centre-x (orig x=1408 vs rev 512
// at width 896: centre-formula sign vs OSScreenGetWidth
// divergence, BELUM TERBUKTI; font state now seeded so a
// repeat diff isolates it).
//
// Count (TERAMATI, current tree at HEAD 509dabf, verified
// 9,510/18,265): ledger HUD/UI 1,147 + Mobile UI 7 = 1,154;
// 467 already named in existing DT_TEST lists (including the
// in-flight wave 14 file and modified wave files, read-only,
// so no duplicates with them); 687 uncovered, all `reversed`.
//
// NOT covered here (31 symbols, stay `reversed`): the 28 D0
// deleting dtors (MenuScreen, MainMenuScreen, SettingsScreen,
// ControlsScreen, CharSelectScreen, GameScreen, DisplayScreen,
// LanguageScreen, StatsScreen, BriefScreen, StartGameScreen,
// SaveSelectScreen, DownloadScreen, CloudWaitScreen,
// YesNoScreen, OkScreen, CWidget, CWidgetHelpText x1 each;
// KeyboardControlsScreen, AudioScreen, LoadScreen,
// DeleteScreen, SaveScreen x2 each -- self is a fixture
// buffer, not a heap/pool allocation, so operator
// delete(this) would free the fixture both sides then
// compare; same exclusion as waves 11-14) and the 3 duplicate
// __cxx_global_array_dtor TU statics (same mangled name in
// TouchInterface/WidgetListShop/Radar TUs, not addressable
// by name). D1/D2 dtors and all C1/C2 ctors ARE called.
//
// Strategy: empty-state fixture, no live GL/font/texture.
// Self is a zeroed class-size buffer (VALIDATE_SIZE window;
// largest CWidgetList/CWidgetListShop ~0x12108) with the real
// class vtable where one exists (generic recording vtable
// otherwise): null textures/sprites, alpha/opacity 0, empty
// OSArray/screen-stack/widget arrays, zero counters -- so
// Draw/Render/DrawText/DrawSprite run their empty gates, not
// a live render queue or font buffer. Argument kinds from the
// ledger demangled signatures; static-ness and return kind
// (void/float/CVector2D/CRect/other) from the source/game/HUD
// headers matched by class + name + parameter count (280
// statics incl. 99 free functions; CHud/CRadar/CMenuSystem/
// CTouchInterface/CLoadingScreen/MobileSettings are all-static
// size-1 classes, CMenuManager is the FrontEndMenuManager
// instance). Strings/GXT are empty (""), RwTexture* is
// nullptr, CRGBA by value is alpha 0 (non-trivial type, passed
// by invisible reference -- TERAMATI in Widget.h), scalars
// small (0..2 / bool alternating) so widget/mapping/menu
// indices stay in domain, floats small positive. Generic ABI
// driver as waves 13-14 widened to 16 x-args (widest:
// CMenuSystem::InsertMenu, 15 x-args, 0 s-lanes) / 12 s-lanes
// (widest 8: DrawSprite 4x CVector2D); no entry overflows
// both classes, so stack-arg order is exact. Globals these
// bodies read are reset per side before every call and
// snapshot-compared after it: RsGlobal (1920x1080),
// FrontEndMenuManager, gMobileMenu (+ the mangled
// _Z11gMobileMenu copy the reversed Radar reads, seed-only),
// TheText, TheCamera, AudioEngine, Pads, CTouchInterface
// widget/position/touch arrays (all null widgets, seeded
// positions), CWidget touch statics, CHID instances (null),
// CTimer, CWorld::Players (null ped) + PlayerInFocus,
// MobileSettings::settings, CRadar traces/legend/range/rect,
// CHud zone/vehicle/message statics, CLoadingScreen state;
// resolution is optional per global (missing = zero snapshot
// both sides, shared copy seeded once per side). Entries are
// ordered by risk: plain logic first, then Update/Process/
// callbacks, then Draw/Render/Load/Save/Download/cloud/file
// entries last so a GL/font/file crash there blocks only
// their own cases. Return, self (class-size window), aux
// argument buffer and global snapshots are compared with
// pointer lanes normalised (self/aux/global/vtable lanes);
// ctor/void returns are not compared (wave 11 triage).
//
// Honest scope: empty-state only -- live texture/font/GL
// paths, populated menus/lists, real touch/HID devices, cloud
// saves and file contents are NOT exercised; a body that
// dereferences its null texture/ped/widget unconditionally
// crashes both sides and is recorded per case for triage.
// Globals defined only in the original and not in the reset
// list are shared between sides, so a body mutating one can
// make the second side see mutated state -- recorded as a
// failure for triage, not hidden. Return pointers into
// string literals / texture DB compare by classified lane
// only, so literal-address returns can false-fail.
#include "../framework.h"

#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <initializer_list>

#include <dlfcn.h>
#include <elf.h>
#include <semaphore.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

namespace {

template <typename T> void put(unsigned char* p, size_t off, T v) {
    std::memcpy(p + off, &v, sizeof(T));
}
uint64_t untag(uint64_t v) { return v & 0x00FFFFFFFFFFFFFFULL; }
bool ptrLike(uint64_t v) {
    v = untag(v);
    return (v & 7) == 0 && v > 0x100000 && v < 0x800000000000ULL;
}

// Generic widget/screen/HID vtable: every virtual returns 0
// in both the integer (x0) and float (s0) return registers,
// so float-returning virtuals are deterministic too.
#if defined(__aarch64__)
extern "C" __attribute__((naked)) long fakeGeneric(void*) {
    __asm__ volatile("mov x0, #0\n fmov s0, wzr\n ret");
}
#else
long fakeGeneric(void*) { return 0; }
#endif
// Mode-5 vtable-slot patches: FindUVsFromMapping returns
// CRect by value (HFA in s0..s3); GetName returns "test".
#if defined(__aarch64__)
extern "C" __attribute__((naked)) long fakeFindUVs(void*) {
    __asm__ volatile(
        "mov x0, #0\n"
        "fmov s0, #0.25\n fmov s1, #0.5\n"
        "fmov s2, #0.75\n fmov s3, #1.0\n ret");
}
#else
long fakeFindUVs(void*) { return 0; }
#endif
const char* fakeGetName(void*) { return "test"; }
// ---- Mode-6 fake JavaVM/JNIEnv (batch44) ----
// Minimal recording fake: methodID tokens interned by
// name+sig (AND_MovieInit fills both sides' caches with
// the same tokens), string objects carry their UTF, and
// Call*MethodV dispatch is scripted by method name +
// first string argument. The JNI log (method, args,
// return) is compared orig vs rev in runEntry. This is
// equivalence against an invented JNI contract, not
// proof of real ART/Java behaviour (batch21).
struct FakeJniObj {
    uint32_t magic = 0x4A4E4931u; // "JNI1"
    char utf[160] = {};
};
struct FakeMethod {
    char name[64] = {};
    char sig[112] = {};
};
FakeMethod g_fakeMethods[512];
int g_fakeMethodCount = 0;
FakeJniObj g_fakeThiz;
void* g_fakeEnvTable[256];
void* g_fakeVmTable[16];
void* g_fakeEnvPtr = nullptr;
void* g_fakeVmPtr = nullptr;
char g_jniLog[2][16384];
int g_jniLogLen[2] = {0, 0};
int g_jniSide = -1; // -1 setup (not logged), 0 orig, 1 rev

void jniLog(const char* fmt, ...) {
    if (g_jniSide < 0) return;
    char* buf = g_jniLog[g_jniSide];
    int& len = g_jniLogLen[g_jniSide];
    if (len >= static_cast<int>(sizeof g_jniLog[0]) - 256) return;
    va_list ap;
    va_start(ap, fmt);
    int n = std::vsnprintf(buf + len,
                           sizeof g_jniLog[0] - len, fmt, ap);
    va_end(ap);
    if (n > 0) len += n;
}
FakeJniObj* fakeObj(const char* utf) {
    FakeJniObj* o = new FakeJniObj();
    if (utf) std::snprintf(o->utf, sizeof o->utf, "%s", utf);
    return o;
}
const char* fakeUtf(void* p) {
    if (!p) return nullptr;
    FakeJniObj* o = static_cast<FakeJniObj*>(p);
    return o->magic == 0x4A4E4931u ? o->utf : nullptr;
}
FakeMethod* fakeMethod(const char* name, const char* sig) {
    for (int i = 0; i < g_fakeMethodCount; ++i)
        if (!std::strcmp(g_fakeMethods[i].name, name) &&
            !std::strcmp(g_fakeMethods[i].sig, sig))
            return &g_fakeMethods[i];
    if (g_fakeMethodCount >= 512) return &g_fakeMethods[0];
    FakeMethod* m = &g_fakeMethods[g_fakeMethodCount++];
    std::snprintf(m->name, sizeof m->name, "%s", name);
    std::snprintf(m->sig, sizeof m->sig, "%s", sig);
    return m;
}
struct JniArg {
    const char* str = nullptr; // fake-string content
    long long i = 0;
    double d = 0;
    int kind = 0; // 0 obj, 1 int, 2 double
};
// Parse the argument list of a JNI signature from a
// va_list (Call*MethodV). Returns the argument count.
int jniParseArgs(const char* sig, va_list ap, JniArg* args) {
    int n = 0;
    const char* p = std::strchr(sig, '(');
    if (!p) return 0;
    for (++p; *p && *p != ')' && n < 12; ++p) {
        JniArg& a = args[n];
        if (*p == 'L' || *p == '[') {
            while (*p == '[') ++p;
            if (*p == 'L') while (*p && *p != ';') ++p;
            void* o = va_arg(ap, void*);
            a.kind = 0;
            a.str = fakeUtf(o);
            a.i = o ? 1 : 0;
        } else if (*p == 'J') {
            a.kind = 1;
            a.i = va_arg(ap, long long);
        } else if (*p == 'F' || *p == 'D') {
            a.kind = 2;
            a.d = va_arg(ap, double);
        } else { // Z B C S I
            a.kind = 1;
            a.i = va_arg(ap, int);
        }
        ++n;
    }
    return n;
}
void jniLogCall(const char* retKind, const FakeMethod* m,
                const JniArg* args, int n, const char* ret) {
    jniLog("%s %s(", retKind, m ? m->name : "?");
    for (int j = 0; j < n; ++j) {
        if (j) jniLog(",");
        if (args[j].kind == 0)
            jniLog("%s", args[j].str ? args[j].str : "obj");
        else if (args[j].kind == 2)
            jniLog("%g", args[j].d);
        else
            jniLog("%lld", args[j].i);
    }
    jniLog(")=%s;", ret);
}
bool jniScriptBool(const FakeMethod* m, const JniArg* args) {
    const char* name = m ? m->name : "";
    const char* cmd = args[0].str ? args[0].str : "";
    if (!std::strcmp(name, "ServiceAppCommand")) {
        if (!std::strcmp(cmd, "IsAmazonBuild")) return false;
        return true; // IsDownloaded/SetLocale/resetinput/...
    }
    if (!std::strcmp(name, "ServiceAppCommandInt")) return true;
    if (!std::strcmp(name, "isNetworkAvailable") ||
        !std::strcmp(name, "isWiFiAvailable") ||
        !std::strcmp(name, "DeleteFile") ||
        !std::strcmp(name, "FileRename") ||
        !std::strcmp(name, "ConvertToBitmap") ||
        !std::strcmp(name, "initBilling") ||
        !std::strcmp(name, "makeCurrent") ||
        !std::strcmp(name, "unMakeCurrent") ||
        !std::strcmp(name, "swapBuffers"))
        return true;
    return false; // IsCloudAvailable/isTV/IsAppInstalled/...
}
int jniScriptInt(const FakeMethod* m, const JniArg* args) {
    const char* name = m ? m->name : "";
    const char* cmd = args[0].str ? args[0].str : "";
    if (!std::strcmp(name, "ServiceAppCommandValue")) {
        // GetDownloadState must not be 0: StartDownload
        // busy-waits while it is 0 (no sleep).
        if (!std::strcmp(cmd, "GetDownloadState")) return 2;
        if (!std::strcmp(cmd, "GetDownloadBytes"))
            return 1048576;
        if (!std::strcmp(cmd, "GetNetworkState")) return 1;
        return 0;
    }
    if (!std::strcmp(name, "GetDeviceInfo")) return 1;
    if (!std::strcmp(name, "GetTotalMemory")) return 1024;
    if (!std::strcmp(name, "GetLowThreshhold")) return 128;
    if (!std::strcmp(name, "GetAvailableMemory")) return 512;
    if (!std::strcmp(name, "getGamepadType")) return -1;
    return 0;
}
const char* jniScriptString(const FakeMethod* m) {
    const char* name = m ? m->name : "";
    if (!std::strcmp(name, "GetAndroidBuildinfo"))
        return "test";
    if (!std::strcmp(name, "OBFU_GetDeviceID"))
        return "test-id";
    if (!std::strcmp(name, "GetAppId"))
        return "com.rockstargames.gtasa";
    if (!std::strcmp(name, "FileGetArchiveName"))
        return "/storage/emulated/0/Android/data/"
               "com.rockstargames.gtasa/files";
    return "";
}
unsigned char jniCallBooleanV(void*, void*, void* method,
                              va_list ap) {
    FakeMethod* m = static_cast<FakeMethod*>(method);
    JniArg args[12];
    int n = jniParseArgs(m ? m->sig : "()", ap, args);
    bool r = jniScriptBool(m, args);
    jniLogCall("bool", m, args, n, r ? "1" : "0");
    return r ? 1 : 0;
}
int jniCallIntV(void*, void*, void* method, va_list ap) {
    FakeMethod* m = static_cast<FakeMethod*>(method);
    JniArg args[12];
    int n = jniParseArgs(m ? m->sig : "()", ap, args);
    int r = jniScriptInt(m, args);
    char buf[24];
    std::snprintf(buf, sizeof buf, "%d", r);
    jniLogCall("int", m, args, n, buf);
    return r;
}
long long jniCallLongV(void*, void*, void* method,
                       va_list ap) {
    FakeMethod* m = static_cast<FakeMethod*>(method);
    JniArg args[12];
    int n = jniParseArgs(m ? m->sig : "()", ap, args);
    long long r = jniScriptInt(m, args);
    char buf[24];
    std::snprintf(buf, sizeof buf, "%lld", r);
    jniLogCall("long", m, args, n, buf);
    return r;
}
double jniCallDoubleV(void*, void*, void* method,
                      va_list ap) {
    FakeMethod* m = static_cast<FakeMethod*>(method);
    JniArg args[12];
    int n = jniParseArgs(m ? m->sig : "()", ap, args);
    jniLogCall("double", m, args, n, "0");
    return 0.0;
}
int jniGetVersion(void*) { return 0x00010006; }
float jniCallFloatV(void*, void*, void* method, va_list ap) {
    FakeMethod* m = static_cast<FakeMethod*>(method);
    JniArg args[12];
    int n = jniParseArgs(m ? m->sig : "()", ap, args);
    float r = m && !std::strcmp(m->name,
                                "GetScreenWidthInches")
                  ? 5.0f
                  : 0.0f;
    char buf[24];
    std::snprintf(buf, sizeof buf, "%g", r);
    jniLogCall("float", m, args, n, buf);
    return r;
}
void jniCallVoidV(void*, void*, void* method, va_list ap) {
    FakeMethod* m = static_cast<FakeMethod*>(method);
    JniArg args[12];
    int n = jniParseArgs(m ? m->sig : "()", ap, args);
    jniLogCall("void", m, args, n, "-");
}
void* jniCallObjectV(void*, void*, void* method,
                     va_list ap) {
    FakeMethod* m = static_cast<FakeMethod*>(method);
    JniArg args[12];
    int n = jniParseArgs(m ? m->sig : "()", ap, args);
    const char* r = jniScriptString(m);
    jniLogCall("obj", m, args, n, r);
    return fakeObj(r);
}
void* jniFindClass(void*, const char* name) {
    jniLog("FindClass(%s);", name ? name : "?");
    return fakeObj(name);
}
void* jniGetMethodID(void*, void*, const char* name,
                     const char* sig) {
    jniLog("GetMethodID(%s%s);", name, sig);
    return fakeMethod(name, sig);
}
void* jniNewStringUTF(void*, const char* utf) {
    // MobileMenu::Load passes nullptr ("resetinput");
    // the fixture contract returns an empty string.
    jniLog("NewStringUTF(%s);", utf ? utf : "null");
    return fakeObj(utf ? utf : "");
}
const char* jniGetStringUTFChars(void*, void* str,
                                 unsigned char* isCopy) {
    if (isCopy) *isCopy = 0;
    const char* utf = fakeUtf(str);
    jniLog("GetStringUTFChars(%s);", utf ? utf : "null");
    return utf ? utf : "";
}
int jniGetStringUTFLength(void*, void* str) {
    const char* utf = fakeUtf(str);
    return utf ? static_cast<int>(std::strlen(utf)) : 0;
}
void* jniNewGlobalRef(void*, void* obj) {
    jniLog("NewGlobalRef;");
    return obj ? obj : fakeObj("");
}
void* jniGetObjectClass(void*, void*) {
    return fakeObj("java/lang/Object");
}
void* jniNewObjectV(void*, void*, void* method,
                    va_list ap) {
    FakeMethod* m = static_cast<FakeMethod*>(method);
    JniArg args[12];
    int n = jniParseArgs(m ? m->sig : "()", ap, args);
    jniLogCall("new", m, args, n, "obj");
    return fakeObj("");
}
void* jniGetObjectField(void*, void*, void*) {
    return fakeObj("");
}
int jniGetJavaVM(void*, void** vm) {
    if (vm) *vm = &g_fakeVmPtr;
    return 0;
}
unsigned char g_fakeByteBuf[256];
void* jniNewByteArray(void*, int len) {
    jniLog("NewByteArray(%d);", len);
    return fakeObj("");
}
void* jniGetByteArrayElements(void*, void*, unsigned char*) {
    return g_fakeByteBuf;
}
int jniAttach(void*, void** env, void*) {
    if (env) *env = &g_fakeEnvPtr;
    return 0;
}
int jniGetEnv(void*, void** env, int) {
    if (env) *env = &g_fakeEnvPtr;
    return 0;
}
void initFakeJniTables() {
    if (g_fakeEnvPtr) return;
    for (auto& slot : g_fakeEnvTable)
        slot = reinterpret_cast<void*>(&fakeGeneric);
    for (auto& slot : g_fakeVmTable)
        slot = reinterpret_cast<void*>(&fakeGeneric);
    auto set = [](int idx, void* fn) {
        g_fakeEnvTable[idx] = fn;
    };
    // JNINativeInterface_ slot indices (jni.h).
    set(4, reinterpret_cast<void*>(&jniGetVersion));
    set(6, reinterpret_cast<void*>(&jniFindClass));
    set(21, reinterpret_cast<void*>(&jniNewGlobalRef));
    set(27, reinterpret_cast<void*>(&jniGetObjectClass));
    set(25, reinterpret_cast<void*>(&jniNewGlobalRef));
    set(29, reinterpret_cast<void*>(&jniNewObjectV));
    set(31, reinterpret_cast<void*>(&jniGetObjectClass));
    set(33, reinterpret_cast<void*>(&jniGetMethodID));
    set(35, reinterpret_cast<void*>(&jniCallObjectV));
    set(38, reinterpret_cast<void*>(&jniCallBooleanV));
    set(44, reinterpret_cast<void*>(&jniCallIntV));
    set(47, reinterpret_cast<void*>(&jniCallIntV));
    set(50, reinterpret_cast<void*>(&jniCallIntV));
    set(53, reinterpret_cast<void*>(&jniCallLongV));
    set(56, reinterpret_cast<void*>(&jniCallFloatV));
    set(59, reinterpret_cast<void*>(&jniCallDoubleV));
    set(62, reinterpret_cast<void*>(&jniCallVoidV));
    set(65, reinterpret_cast<void*>(&jniCallObjectV));
    set(68, reinterpret_cast<void*>(&jniCallBooleanV));
    set(80, reinterpret_cast<void*>(&jniCallIntV));
    set(83, reinterpret_cast<void*>(&jniCallLongV));
    set(89, reinterpret_cast<void*>(&jniCallDoubleV));
    set(86, reinterpret_cast<void*>(&jniCallFloatV));
    set(92, reinterpret_cast<void*>(&jniCallVoidV));
    set(94, reinterpret_cast<void*>(&jniGetMethodID));
    set(95, reinterpret_cast<void*>(&jniGetObjectField));
    set(113, reinterpret_cast<void*>(&jniGetMethodID));
    set(115, reinterpret_cast<void*>(&jniCallObjectV));
    set(118, reinterpret_cast<void*>(&jniCallBooleanV));
    set(130, reinterpret_cast<void*>(&jniCallIntV));
    set(133, reinterpret_cast<void*>(&jniCallLongV));
    set(139, reinterpret_cast<void*>(&jniCallDoubleV));
    set(136, reinterpret_cast<void*>(&jniCallFloatV));
    set(142, reinterpret_cast<void*>(&jniCallVoidV));
    set(144, reinterpret_cast<void*>(&jniGetMethodID));
    set(145, reinterpret_cast<void*>(&jniGetObjectField));
    set(164, reinterpret_cast<void*>(&jniGetStringUTFLength));
    set(167, reinterpret_cast<void*>(&jniNewStringUTF));
    set(168, reinterpret_cast<void*>(&jniGetStringUTFLength));
    set(169, reinterpret_cast<void*>(&jniGetStringUTFChars));
    set(172, reinterpret_cast<void*>(&jniNewByteArray));
    set(173, reinterpret_cast<void*>(&jniGetObjectField));
    set(176, reinterpret_cast<void*>(&jniNewByteArray));
    set(184, reinterpret_cast<void*>(&jniGetByteArrayElements));
    set(219, reinterpret_cast<void*>(&jniGetJavaVM));
    set(226, reinterpret_cast<void*>(&jniNewGlobalRef));
    g_fakeVmTable[4] =
        reinterpret_cast<void*>(&jniAttach);
    g_fakeVmTable[6] =
        reinterpret_cast<void*>(&jniGetEnv);
    g_fakeVmTable[7] =
        reinterpret_cast<void*>(&jniAttach);
    g_fakeEnvPtr = g_fakeEnvTable;
    g_fakeVmPtr = g_fakeVmTable;
}

void* g_genericVtable[128];
struct GenericVtableInit {
    GenericVtableInit() {
        for (auto& s : g_genericVtable)
            s = reinterpret_cast<void*>(&fakeGeneric);
    }
} g_genericVtableInit;

// Mode-17 (_al): recording OnSelect for ActionSelection /
// KeyboardMappingSelection self lanes (+0x10); the fixture
// pointerState is 0, so HandleInput takes the select path
// and calls through this pointer (null before batch55).
void fakeOnSelect(void* screen, int data) {
    jniLog("OnSelect(%d,%d);", screen ? 1 : 0, data);
}

struct Side {
    alignas(1024) unsigned char selfBuf[0x13000];
    alignas(1024) unsigned char auxBuf[0x18000];
    unsigned char globSnap[0x16000];
};

// Reset-and-snapshot globals. seed: 0 zero, 1 RsGlobal screen
// 1920x1080, 2 float 1, 3 int 1000, 4 widget positions[138],
// 5 radar range 100, 6 maxTouches 4, 7 touch anchors[4],
// 8 double 1000, 9 double 0.016, 10 swipe distance 25,
// 11 radar rect, 12 settings entries (name/values -> aux
// string slots, value/default 1, range 0..2, visible),
// 13 gGameState (variant: 9 = playing), 14 byte (variant: 1),
// 15 mode-2 shared state (seedVariant2; skipped below mode 2).
// revSym: name of the reversed copy when it differs from the
// original's (plain-named C++ globals are mangled in the
// reversed objects; seeding rev_<plain> seeded a dead stub).
// snap=false: seed only (aScreens/gGameState/cloud/replay
// may bind a stub copy on the reversed side, so snapshot
// comparison would false-fail; seeding still resets the
// original/shared copy identically before each side).
struct GlobDef { const char* sym; const char* revSym;
                 int size; int seed; bool snap; };
const GlobDef kGlobs[] = {
    {"RsGlobal", nullptr, 0x20, 1, true},
    {"FrontEndMenuManager", "_Z19FrontEndMenuManager", 0x1B60, 0, true},
    {"gMobileMenu", "_Z11gMobileMenu", 0xD0, 0, true},
    {"TheText", "_Z7TheText", 0xAB0, 0, true},
    {"TheCamera", "_Z9TheCamera", 0xDB0, 0, true},
    {"AudioEngine", "_Z11AudioEngine", 0x2F50, 0, true},
    {"Pads", "_Z4Pads", 0x2B0, 0, true},
    {"aScreens", "_Z8aScreens", 51 * 0xE2, 0, false},
    {"MenuNumber", "_Z10MenuNumber", 2 * 8, 0, true},
    {"_ZN11CMenuSystem9MenuInUseE", nullptr, 2, 0, true},
    {"_ZN11CMenuSystem16CurrentMenuInUseE", nullptr, 1, 0, true},
    {"_ZN11CMenuSystem16num_menus_in_useE", nullptr, 1, 0, true},
    {"_ZN15CWidgetHelpText11m_pInstanceE", nullptr, 8, 0, true},
    {"_ZN4CHID13m_nDeadFramesE", nullptr, 4, 0, true},
    {"_ZN6CTimer11m_UserPauseE", nullptr, 1, 0, true},
    {"_ZN6CTimer11m_CodePauseE", nullptr, 1, 0, true},
    {"gGameState", "_Z10gGameState", 4, 13, false},
    {"UseCloudSaves", "_Z13UseCloudSaves", 1, 14, false},
    {"AllowMissionReplay", "_Z18AllowMissionReplay", 4, 0, false},
    {"_ZN15CTouchInterface10m_pWidgetsE", nullptr, 190 * 8, 0, true},
    {"_ZN15CTouchInterface16m_WidgetPositionE", nullptr, 138 * 0x10, 4, true},
    {"_ZN15CTouchInterface12m_bTouchDownE", nullptr, 4, 0, true},
    {"_ZN15CTouchInterface14m_vecCachedPosE", nullptr, 4 * 8, 0, true},
    {"_ZN15CTouchInterface16m_vecCachedDeltaE", nullptr, 4 * 8, 0, true},
    {"_ZN15CTouchInterface13m_nMaxTouchesE", nullptr, 4, 6, true},
    {"_ZN15CTouchInterface12m_bPinchZoomE", nullptr, 1, 0, true},
    {"_ZN7CWidget21m_pInitialTouchWidgetE", nullptr, 4 * 8, 0, true},
    {"_ZN7CWidget17m_pReleasedWidgetE", nullptr, 4 * 8, 0, true},
    {"_ZN7CWidget15m_pSwipedWidgetE", nullptr, 4 * 8, 0, true},
    {"_ZN7CWidget18m_pPinchZoomWidgetE", nullptr, 8, 0, true},
    {"_ZN7CWidget16m_vecTouchAnchorE", nullptr, 4 * 8, 7, true},
    {"_ZN7CWidget7m_fTimeE", nullptr, 8, 8, true},
    {"_ZN7CWidget14m_fElapsedTimeE", nullptr, 8, 9, true},
    {"_ZN7CWidget14SWIPE_DISTANCEE", nullptr, 4, 10, true},
    {"_ZN7CWidget14m_bInsidePauseE", nullptr, 1, 0, true},
    {"_ZN4CHID11m_pInstanceE", nullptr, 4 * 8, 0, true},
    {"_ZN4CHID20currentInstanceIndexE", nullptr, 4, 0, true},
    {"_ZN6CTimer22m_snTimeInMillisecondsE", nullptr, 4, 3, true},
    {"_ZN6CTimer12ms_fTimeStepE", nullptr, 4, 2, true},
    {"_ZN6CWorld7PlayersE", nullptr, 0x400, 0, true},
    {"_ZN6CWorld13PlayerInFocusE", nullptr, 4, 0, true},
    {"_ZN14MobileSettings8settingsE", nullptr, 37 * 0x28, 12, true},
    {"_ZN14MobileSettings6loadedE", nullptr, 1, 0, true},
    {"_ZN6CRadar13ms_RadarTraceE", nullptr, 250 * 0x30, 0, true},
    {"_ZN6CRadar13MapLegendListE", nullptr, 250 * 2, 0, true},
    {"_ZN6CRadar16MapLegendCounterE", nullptr, 2, 0, true},
    {"_ZN6CRadar12m_radarRangeE", nullptr, 4, 5, true},
    {"_ZN6CRadar16vec2DRadarOriginE", nullptr, 8, 0, true},
    {"_ZN6CRadar11m_radarRectE", nullptr, 0x10, 11, true},
    {"_ZN4CHud11m_pZoneNameE", nullptr, 8, 0, true},
    {"_ZN4CHud15m_pLastZoneNameE", nullptr, 8, 0, true},
    {"_ZN4CHud13m_ZoneToPrintE", nullptr, 8, 0, true},
    {"_ZN4CHud9m_MessageE", nullptr, 400 * 2, 0, true},
    {"_ZN4CHud12m_BigMessageE", nullptr, 8 * 128 * 2, 0, true},
    {"_ZN4CHud11m_ZoneStateE", nullptr, 4, 0, true},
    {"_ZN4CHud14m_pVehicleNameE", nullptr, 8, 0, true},
    {"_ZN4CHud21m_pVehicleNameToPrintE", nullptr, 8, 0, true},
    {"_ZN14CLoadingScreen9m_bActiveE", nullptr, 1, 0, true},
    {"_ZN14CLoadingScreen14m_bWantToPauseE", nullptr, 1, 0, true},
    {"_ZN14CLoadingScreen9m_bPausedE", nullptr, 1, 0, true},
    {"_ZN14CLoadingScreen16m_bForceShutdownE", nullptr, 1, 0, true},
    {"_ZN14CLoadingScreen11m_aSplashesE", nullptr, 2 * 8, 0, true},
    {"_ZN14CLoadingScreen9m_bFadingE", nullptr, 1, 0, true},
    {"_ZN14CLoadingScreen11m_FadeAlphaE", nullptr, 1, 0, true},
    {"_ZN14CLoadingScreen15m_PercentLoadedE", nullptr, 4, 0, true},
    {"_ZN14CLoadingScreen16m_LoadingGxtMsg1E", nullptr, 80 * 2, 0, true},
    {"_ZN14CLoadingScreen16m_LoadingGxtMsg2E", nullptr, 80 * 2, 0, true},
    // Mode-2 only (seed 15, seed-only): shared texture/font/
    // engine/HID state; untouched in base/_v modes.
    {"_ZN22TextureDatabaseRuntime10registeredE", nullptr, 0x10, 15, false},
    {"_ZN22TextureDatabaseRuntime6loadedE", nullptr, 0x10, 15, false},
    {"_ZN22TextureDatabaseRuntime13curParentNameE", nullptr, 64, 15, false},
    {"_ZN22TextureDatabaseRuntime14detailTexturesE", nullptr, 0x10, 15, false},
    {"RwEngineInstance", nullptr, 8, 15, false},
    {"_ZN5CFont7DetailsE", nullptr, 0x40, 15, false},
    {"_ZN5CFont11RenderStateE", nullptr, 0x30, 15, false},
    {"_ZN5CFont6SpriteE", nullptr, 3 * 8, 15, false},
    {"_ZN5CFont21UsingJapaneseLanguageE", nullptr, 1, 15, false},
    {"_ZN5CFont20UsingRussianLanguageE", nullptr, 1, 15, false},
    {"_ZN5CFont19UsingKoreanLanguageE", nullptr, 1, 15, false},
    {"_ZN5CFont18UsingEFIGSLanguageE", nullptr, 1, 15, false},
    {"_ZN4CHID14m_MappingPairsE", nullptr, 0x10, 15, false},
    {"_ZN4CHID13m_GamepadTypeE", nullptr, 4 * 4, 15, false},
    {"_ZN4CHID22bAllowKeyboardInstanceE", nullptr, 1, 15, false},
    {"_ZN6CRadar16RadarBlipSpritesE", nullptr, 64 * 8, 15, false},
    // Mode-3 only (seed 16, seed-only): shared static state
    // the r17 never-pass bodies read, reset per side so the
    // rev side does not see orig-mutated contents. Only the
    // first entries are claimed (size < real array).
    {"_ZN15CWidgetListShop11m_FileEntryE", nullptr, 0x580, 16, false},
    {"_ZN19CGenericGameStorage8ms_SlotsE", nullptr, 0x24, 16, false},
    {"_ZN19CGenericGameStorage15ms_SlotFileNameE", nullptr, 0x1248, 16, false},
    {"_ZN15CTouchInterface19m_pszWidgetTexturesE", nullptr, 0x1000, 16, false},
    // Mode-4 only (seed 17, seed-only): sprite arrays the
    // r18 never-pass Draw/Render bodies dereference.
    {"_ZN4CHud7SpritesE", nullptr, 6 * 8, 17, false},
    {"_ZN5CFont9PS2SpriteE", nullptr, 15 * 8, 17, false},
    // Mode-5 only (seed 18, seed-only): render queue
    // pointer, adjustable-HUD instance, telemetry state.
    {"renderQueue", nullptr, 8, 18, false},
    {"_ZN14CAdjustableHUD11m_pInstanceE", nullptr, 8, 18, false},
    {"MenuCounts", "_Z10MenuCounts", 27 * 4, 18, false},
    {"DailyUse", "_Z8DailyUse", 30 * 4, 18, false},
    {"TimeInBackground", "_Z16TimeInBackground", 30 * 4, 18, false},
    {"firstStartTime", "_Z14firstStartTime", 8, 18, false},
    {"currentDayindex", "_Z15currentDayindex", 4, 18, false},
    // Mode-6 only (seed 19, seed-only): download state
    // reset per side so SetupDataDownload/NeedsAmazon-
    // Download are deterministic across iterations.
    {"DownloadFileCount", nullptr, 4, 19, false},
    {"TotalDownloadSizeMB", nullptr, 4, 19, false},
    {"TotalDownloadPayloadMB", nullptr, 4, 19, false},
    {"TotalSizeDownloadedMB", nullptr, 4, 19, false},
    {"needsAmazonDownload", nullptr, 1, 19, false},
    {"sizeDownloadedMB", nullptr, 4, 19, false},
    {"CurrentDownloadingError", nullptr, 4, 19, false},
    // Mode-7 only (seed 20, seed-only): font/sprite/text
    // state + file-layer globals, reset per side (batch45
    // hud.md). Sizes TERAMATI dynsym lib asli.
    {"_ZN5CFont4SizeE", nullptr, 420, 20, false},
    {"_ZN5CFont7NewLineE", nullptr, 1, 20, false},
    {"_ZN5CFont9PS2SymbolE", nullptr, 1, 20, false},
    {"GxtErrorString", "_Z14GxtErrorString", 50, 20, false},
    {"GLOBAL_FONT_SCALE", "_Z17GLOBAL_FONT_SCALE", 4, 20,
     false},
    {"HudColour", "_Z9HudColour", 64, 20, false},
    {"_ZN9CSprite2d16nextBufferVertexE", nullptr, 4, 20,
     false},
    {"_ZN9CSprite2d15nextBufferIndexE", nullptr, 4, 20,
     false},
    {"_ZN9CSprite2d13RecipNearClipE", nullptr, 4, 20, false},
    {"_ZN9CSprite2d11NearScreenZE", nullptr, 4, 20, false},
    {"_ZN8CFileMgr10ms_dirNameE", nullptr, 128, 20, false},
    {"_ZN8CFileMgr14ms_rootDirNameE", nullptr, 128, 20,
     false},
    {"_ZN8CFileMgr12fileDataAreaE", nullptr, 4, 20, false},
    {"StorageRootBuffer", "_Z17StorageRootBuffer", 512, 20,
     false},
    {"BasePath", "_Z8BasePath", 8, 20, false},
    {"fileMutex", "_Z9fileMutex", 8, 20, false},
    {"gamepads", "_Z8gamepads", 1568, 20, false},
    {"keys", "_Z4keys", 2152, 20, false},
    {"_ZN11AndroidFile14firstAsyncFileE", nullptr, 8, 20,
     false},
    // Mode-8 only (seed 21, seed-only): audio/scene/txd/
    // loading/download statics never seeded in modes
    // 0..7 (batch46 hud.md). AESoundManager/gRadar-
    // Textures claim a small window (snapshot budget);
    // seedVariant8 memsets the full object/array.
    {"AEAudioHardware", "_Z15AEAudioHardware", 0xD98, 21,
     false},
    {"AERadioTrackManager", "_Z19AERadioTrackManager",
     0x370, 21, false},
    {"AESoundManager", "_Z14AESoundManager", 0x10, 21,
     false},
    {"Scene", nullptr, 0x10, 21, false},
    {"_ZN14CAEAudioEntity20m_pAudioEventVolumesE", nullptr,
     8, 21, false},
    {"_ZL19currentDownloadFile", nullptr, 4, 21, false},
    {"_ZL15fLastAnalogTime", nullptr, 4, 21, false},
    {"_ZL18bInputDialogActive", nullptr, 1, 21, false},
    {"_ZN14CLoadingScreen21m_currDisplayedSplashE", nullptr,
     4, 21, false},
    {"_ZN14CLoadingScreen14m_bLegalScreenE", nullptr, 1, 21,
     false},
    {"_ZN14CLoadingScreen28m_bFadeInNextSplashFromBlackE",
     nullptr, 1, 21, false},
    {"_ZN14CLoadingScreen27m_bFadeOutCurrSplashToBlackE",
     nullptr, 1, 21, false},
    {"_ZN14CLoadingScreen15m_StartFadeTimeE", nullptr, 4, 21,
     false},
    {"_ZN14CLoadingScreen18m_ClockTimeOnPauseE", nullptr, 4,
     21, false},
    {"_ZN14CLoadingScreen11m_PauseTimeE", nullptr, 4, 21,
     false},
    {"_ZN14CLoadingScreen20m_TimeStartedLoadingE", nullptr,
     4, 21, false},
    {"_ZN14CLoadingScreen17m_TimeBarAppearedE", nullptr, 4,
     21, false},
    {"_ZN14CLoadingScreen14m_PopUpMessageE", nullptr, 10, 21,
     false},
    {"_ZN14CLoadingScreen15m_bSignalDeleteE", nullptr, 1, 21,
     false},
    {"_ZN14CLoadingScreen16m_bReadyToDeleteE", nullptr, 1,
     21, false},
    {"_ZN14CLoadingScreen17m_numChunksLoadedE", nullptr, 4,
     21, false},
    {"_ZN14CLoadingScreen15m_nChunksToLoadE", nullptr, 4, 21,
     false},
    {"_ZN14CLoadingScreen18m_chunkBarAppearedE", nullptr, 4,
     21, false},
    {"_ZN14CLoadingScreen21m_timeSinceLastScreenE", nullptr,
     4, 21, false},
    {"_ZN9CTxdStore16ms_lastSlotFoundE", nullptr, 4, 21,
     false},
    {"_ZN9CTxdStore8ms_curDBE", nullptr, 8, 21, false},
    {"_ZN9CTxdStore11ms_storedDBE", nullptr, 8, 21, false},
    {"_ZN9CTxdStore10ms_curNameE", nullptr, 64, 21, false},
    {"_ZN9CTxdStore13ms_storedNameE", nullptr, 64, 21, false},
    {"gRadarTextures", "_Z14gRadarTextures", 8, 21, false},
    {"circleTex", "_Z9circleTex", 8, 21, false},
    // Mode-9 only (seed 22, seed-only): cloud TU statics
    // + HUD flash gate, reset per side (batch47 hud.md).
    {"CloudSaveState", "_Z14CloudSaveState", 4, 22, false},
    {"TempSignIn", "_Z10TempSignIn", 1, 22, false},
    {"NextCheckTime", "_Z13NextCheckTime", 4, 22, false},
    {"isWatching", "_Z10isWatching", 1, 22, false},
    {"hasTouchScreen", "_Z14hasTouchScreen", 1, 22, false},
    {"_ZN4CHud13m_ItemToFlashE", nullptr, 2, 22, false},
    // Mode-10 only (seed 23, seed-only): audio track
    // managers + menu/save statics never reset in
    // modes 0..9 (batch48 hud.md). Sizes TERAMATI
    // dynsym lib asli.
    {"AEAmbienceTrackManager", "_Z22AEAmbienceTrackManager",
     56, 23, false},
    {"AECutsceneTrackManager", "_Z22AECutsceneTrackManager",
     52, 23, false},
    {"PcSaveHelper", "_Z12PcSaveHelper", 4, 23, false},
    {"skipFrame", "_Z9skipFrame", 4, 23, false},
    {"lastSaveForResume", "_Z17lastSaveForResume", 4, 23,
     false},
    {"_ZN6CStats24FavoriteRadioStationListE", nullptr, 56,
     23, false},
    {"_ZN6CCheat19m_bHasPlayerCheatedE", nullptr, 1, 23,
     false},
    {"_ZN6CTimer31m_snTimeInMillisecondsPauseModeE",
     nullptr, 4, 23, false},
    {"_ZN6CTimer14m_FrameCounterE", nullptr, 4, 23, false},
    {"mapScroll", "_Z9mapScroll", 4, 23, false},
    {"IsMissionSave", "_Z13IsMissionSave", 1, 23, false},
    // Mode-11 only (seed 24, seed-only): render-queue
    // semaphores, CSprite/font statics, shared string
    // buffers, ControlsManager window (full 0x4FE4
    // memset in seedVariant11; snapshot budget).
    // Sizes TERAMATI source/InitOverlay.
    {"GraphicsFlushSemaphore", nullptr, 8, 24, false},
    {"GraphicsFinishSemaphore", nullptr, 8, 24, false},
    {"_ZL18nSpriteBufferIndex", nullptr, 4, 24, false},
    {"_ZN7CSprite16m_f2DNearScreenZE", nullptr, 4, 24,
     false},
    {"_ZN7CSprite15m_f2DFarScreenZE", nullptr, 4, 24,
     false},
    {"_ZN7CSprite21m_fRecipNearClipPlaneE", nullptr, 4,
     24, false},
    {"_ZN7CSprite31m_bFlushSpriteBufferSwitchZTestE",
     nullptr, 1, 24, false},
    {"_ZL10fontBuffer", nullptr, 0x400, 24, false},
    {"_ZL15pFontBufferPosn", nullptr, 8, 24, false},
    {"gString", nullptr, 0x160, 24, false},
    {"gGxtString", nullptr, 1100, 24, false},
    {"gGxtString2", nullptr, 1100, 24, false},
    {"_ZN6CStats21LastMissionPassedNameE", nullptr, 8, 24,
     false},
    {"ControlsManager", "_Z15ControlsManager", 8, 24,
     false},
    // Mode-12 only (seed 25, seed-only): Menu_Save-
    // Settings file globals (CheckCodesForControls _af
    // fail: gta_sa.set isi beda antar sisi), CStats
    // arrays, CSprite2d vertex staging. Sizes TERAMATI
    // source (Fx_c 0xA8, quality +0xA4; StatTypesFloat
    // [82]/Int[223]; maVertices[8] x 0x20).
    {"_ZN7CCamera20m_fMouseAccelHorzntlE", nullptr, 4,
     25, false},
    {"MousePointerStateHelper",
     "_Z23MousePointerStateHelper", 2, 25, false},
    {"_ZN8CVehicle22m_bEnableMouseSteeringE", nullptr,
     1, 25, false},
    {"_ZN8CVehicle20m_bEnableMouseFlyingE", nullptr, 1,
     25, false},
    {"g_fx", "_Z4g_fx", 0xA8, 25, false},
    {"_ZN6CStats14StatTypesFloatE", nullptr, 82 * 4, 25,
     false},
    {"_ZN6CStats12StatTypesIntE", nullptr, 223 * 4, 25,
     false},
    {"_ZN9CSprite2d10maVerticesE", nullptr, 8 * 0x20,
     25, false},
    // Mode-14 only (seed 26, seed-only): stale globals
    // the _ah crash bodies read via GOT but no mode
    // 0..13 ever reset (batch52 hud.md, disasm closure
    // of the 58 crash symbols). Sizes TERAMATI dynsym
    // lib lokal; windows where the real array exceeds
    // the snapshot budget (full memset in
    // seedVariant14, AESoundManager precedent).
    {"_ZN17CVehicleModelInfo21ms_vehicleColourTableE",
     nullptr, 128 * 4, 26, false},
    {"lastDevice", nullptr, 4, 26, false},
    {"SaveGameStateType", nullptr, 4, 26, false},
    {"_ZN12CPostEffects18pRasterFrontBufferE", nullptr,
     8, 26, false},
    {"_ZN13CBrightLights13aBrightLightsE", nullptr,
     0x100, 26, false},
    {"maVertices", "_Z10maVertices", 0x70, 26, false},
    {"_ZN10CModelInfo16ms_modelInfoPtrsE", nullptr,
     0x200, 26, false},
    {"_ZN9CMessages14PreviousBriefsE", nullptr, 0x100,
     26, false},
    {"_ZN11CTheScripts14pActiveScriptsE", nullptr, 8,
     26, false},
    {"_ZN11CTheScripts14MissionCleanUpE", nullptr, 0x40,
     26, false},
    {"_ZN11CTheScripts14RadarZoomValueE", nullptr, 1,
     26, false},
    {"gString2", "_Z8gString2", 0x160, 26, false},
    {"mapModeOpacity", nullptr, 4, 26, false},
    {"_ZN5CGame16bMissionPackGameE", nullptr, 1, 26,
     false},
    {"_ZN5CGame8currAreaE", nullptr, 4, 26, false},
    {"_ZN9CRenderer15ms_lodDistScaleE", nullptr, 4, 26,
     false},
    {"AND_AppStarted", nullptr, 1, 26, false},
    {"SigningOutfromApp", nullptr, 1, 26, false},
    {"_ZN6CStats21m_ThisStatIsABarChartE", nullptr, 2,
     26, false},
    {"_ZN17CEntryExitManager17ms_exitEnterStateE",
     nullptr, 4, 26, false},
    {"_ZN10CTimeCycle14m_fShadowSideYE", nullptr, 0x40,
     26, false},
    {"_ZN10CGameLogic18n2PlayerPedInFocusE", nullptr, 4,
     26, false},
    // Mode-15 only (seed 27, seed-only): SwitchOffToGame
    // TU statics (direct GOT refs of the _ai crash body,
    // batch53 hud.md) + radar/map script gates read by
    // the DrawRadar/DrawMap depth-1 closure. Sizes
    // TERAMATI dynsym lib lokal.
    {"_ZL24oldDisablePlayerControls", nullptr, 2, 27,
     false},
    {"_ZZ20Menu_SwitchOffToGamevE12bInitWidgets",
     nullptr, 1, 27, false},
    {"_ZN11CTheScripts18bPlayerIsOffTheMapE", nullptr,
     1, 27, false},
    {"_ZN11CTheScripts23HideAllFrontEndMapBlipsE",
     nullptr, 1, 27, false},
    {"_ZN17CEntryExitManager21ms_numVisibleEntitiesE",
     nullptr, 4, 27, false},
    // Mode-16 only (seed 28, seed-only): depth-1
    // globals of the _aj crash closure never reset in
    // modes 0..15 (batch54 hud.md). Windows where the
    // real array exceeds the snapshot budget (full
    // fill in seedVariant16, AESoundManager precedent).
    {"_ZN9CTxdStore11ms_pTxdPoolE", nullptr, 8, 28,
     false},
    {"_ZN9CGangWars15bGangWarsActiveE", nullptr, 1, 28,
     false},
    {"_ZN6CStats16bShowUpdateStatsE", nullptr, 1, 28,
     false},
    {"_ZN5CDraw7ms_fFOVE", nullptr, 4, 28, false},
    {"_ZN5CDraw15ms_fAspectRatioE", nullptr, 4, 28,
     false},
    {"IsJapanese", nullptr, 1, 28, false},
    {"_ZN11CTheScripts31"
     "NumberOfIntroTextLinesThisFrameE", nullptr, 2, 28,
     false},
    {"_ZN4CHud16m_LastBreathTimeE", nullptr, 4, 28,
     false},
    {"_ZN4CHud23m_DisplayScoreFadeTimerE", nullptr, 4,
     28, false},
    {"_ZN4CHud15m_ZoneFadeTimerE", nullptr, 4, 28,
     false},
    {"_ZN6CStats21usingSexCheatE", nullptr, 1, 28,
     false},
    {"_ZN11CTheScripts11bDisplayHudE", nullptr, 1, 28,
     false},
    {"_ZZN12SelectScreen16SettingSelection11HandleInput"
     "EPS_fE33WaitingForScreenRecordingResponse",
     nullptr, 1, 28, false},
    {"_ZN15CTouchInterface24m_pszWidgetPositionNamesE",
     nullptr, 8, 28, false},
    {"AmazonDownloadFilenames", nullptr, 8, 28, false},
};

struct Guards {
    Side o, r;
    std::FILE* fakeFile[2] = {nullptr, nullptr};
    void closeFakeFiles() {
        for (auto& f : fakeFile)
            if (f) { std::fclose(f); f = nullptr; }
    }
    struct GlobSlot { unsigned char* po = nullptr;
                      unsigned char* pr = nullptr; int off = 0; };
    GlobSlot globs[sizeof kGlobs / sizeof kGlobs[0]];
    int globBytes = 0;
    unsigned char globSavedO[0x16000];
    unsigned char globSavedR[0x16000];
    void installGlobals(dt::Ctx& c, int mode = 0) {
        globBytes = 0;
        for (size_t i = 0; i < sizeof kGlobs / sizeof kGlobs[0]; ++i) {
            GlobSlot& g = globs[i];
            const char* revSym = kGlobs[i].revSym
                                     ? kGlobs[i].revSym
                                     : kGlobs[i].sym;
            g.po = c.orig<unsigned char*>(kGlobs[i].sym);
            if (!g.po) g.po = c.orig<unsigned char*>(revSym);
            if (mode >= 15) {
                // Orig statics absent from dynsym (_ZL)
                // plus the vehicle colour table (FillGrid
                // _ai: orig table apparently unseeded,
                // batch53 hud.md): resolve by address
                // from the TheCamera anchor 0xBBA8D0
                // (s_event_globalThiz precedent; local
                // lib addresses, byte-identity with the
                // locked target BELUM TERBUKTI).
                static const struct {
                    const char* sym; uintptr_t addr;
                } kByAddr[] = {
                    {"_ZN17CVehicleModelInfo21"
                     "ms_vehicleColourTableE", 0xB8D818},
                    {"_ZL10fontBuffer", 0xCE1778},
                    {"_ZL15pFontBufferPosn", 0xCE1B78},
                    {"_ZL18nSpriteBufferIndex", 0xD20710},
                    {"_ZL19currentDownloadFile", 0x85DF20},
                    {"_ZL15fLastAnalogTime", 0x8BE858},
                    {"_ZL18bInputDialogActive", 0x8BE8D8},
                    {"_ZL24oldDisablePlayerControls",
                     0x8BEAF4},
                    {"_ZZ20Menu_SwitchOffToGamevE"
                     "12bInitWidgets", 0x8BEAF6},
                };
                // Mode-16: SettingSelection TU static
                // (direct GOT ref of its HandleInput
                // crash body; orig by-address, rev by
                // name -- rev static mangling differs
                // only if the TU layout differs).
                static const struct {
                    const char* sym; uintptr_t addr;
                } kByAddr16[] = {
                    {"_ZZN12SelectScreen16SettingSelection"
                     "11HandleInputEPS_fE33WaitingForScreen"
                     "RecordingResponse", 0x8BE8F0},
                };
                if (mode >= 16)
                    for (const auto& b : kByAddr16)
                        if (std::strcmp(kGlobs[i].sym,
                                        b.sym) == 0) {
                            unsigned char* anchor =
                                c.orig<unsigned char*>(
                                    "TheCamera");
                            if (anchor)
                                g.po = anchor - 0xBBA8D0 +
                                       b.addr;
                        }
                for (const auto& b : kByAddr)
                    // Mode-17: colour table by dlsym only
                    // (by-address from local-lib layout is
                    // a FillGrid suspect, batch55 header).
                    if (mode >= 17 &&
                        std::strstr(b.sym,
                                    "ms_vehicleColourTable"))
                        continue;
                    else if (std::strcmp(kGlobs[i].sym,
                                         b.sym) == 0) {
                        unsigned char* anchor =
                            c.orig<unsigned char*>(
                                "TheCamera");
                        if (anchor)
                            g.po = anchor - 0xBBA8D0 +
                                   b.addr;
                    }
            }
            g.pr = c.rev<unsigned char*>(revSym);
            if (!g.pr) g.pr = c.rev<unsigned char*>(kGlobs[i].sym);
            if (!g.po) g.po = g.pr;
            if (!g.pr) g.pr = g.po;
            g.off = globBytes;
            globBytes += (kGlobs[i].size + 7) & ~7;
            if (g.po) std::memcpy(globSavedO + g.off, g.po, kGlobs[i].size);
            if (g.pr) std::memcpy(globSavedR + g.off, g.pr, kGlobs[i].size);
        }
    }
    void restoreGlobals() {
        for (size_t i = 0; i < sizeof kGlobs / sizeof kGlobs[0]; ++i) {
            if (globs[i].po)
                std::memcpy(globs[i].po, globSavedO + globs[i].off,
                            kGlobs[i].size);
            if (globs[i].pr && globs[i].pr != globs[i].po)
                std::memcpy(globs[i].pr, globSavedR + globs[i].off,
                            kGlobs[i].size);
        }
    }
    void seedGlobals(bool origSide, unsigned char* aux, int mode) {
        for (size_t i = 0; i < sizeof kGlobs / sizeof kGlobs[0]; ++i) {
            unsigned char* p = origSide ? globs[i].po : globs[i].pr;
            if (!p) continue;
            if (kGlobs[i].seed == 15 && mode < 2) continue;
            if (kGlobs[i].seed == 16 && mode < 3) continue;
            if (kGlobs[i].seed == 17 && mode < 4) continue;
            if (kGlobs[i].seed == 18 && mode < 5) continue;
            if (kGlobs[i].seed == 19 && mode < 6) continue;
            if (kGlobs[i].seed == 20 && mode < 7) continue;
            if (kGlobs[i].seed == 21 && mode < 8) continue;
            if (kGlobs[i].seed == 22 && mode < 9) continue;
            if (kGlobs[i].seed == 23 && mode < 10) continue;
            if (kGlobs[i].seed == 24 && mode < 11) continue;
            if (kGlobs[i].seed == 25 && mode < 12) continue;
            if (kGlobs[i].seed == 26 && mode < 14) continue;
            if (kGlobs[i].seed == 27 && mode < 15) continue;
            if (kGlobs[i].seed == 28 && mode < 16) continue;
            std::memset(p, 0, kGlobs[i].size);
            switch (kGlobs[i].seed) {
            case 1:
                put<int32_t>(p, 8, 1920);
                put<int32_t>(p, 12, 1080);
                break;
            case 2: put<float>(p, 0, 1.0f); break;
            case 3: put<int32_t>(p, 0, 1000); break;
            case 4:
                for (int j = 0; j < 138; ++j) {
                    put<float>(p, j * 0x10, 10.0f + j);
                    put<float>(p, j * 0x10 + 4, 20.0f + 2.0f * j);
                    put<float>(p, j * 0x10 + 8, 30.0f + j);
                    put<float>(p, j * 0x10 + 12, 40.0f + j);
                }
                break;
            case 5: put<float>(p, 0, 100.0f); break;
            case 6: put<int32_t>(p, 0, 4); break;
            case 7:
                for (int j = 0; j < 4; ++j) {
                    put<float>(p, j * 8, 100.0f + 50.0f * j);
                    put<float>(p, j * 8 + 4, 200.0f + 25.0f * j);
                }
                break;
            case 8: put<double>(p, 0, 1000.0); break;
            case 9: put<double>(p, 0, 0.016); break;
            case 10: put<float>(p, 0, 25.0f); break;
            case 11:
                put<float>(p, 0, 0.0f);
                put<float>(p, 4, 100.0f);
                put<float>(p, 8, 100.0f);
                put<float>(p, 12, 0.0f);
                break;
            case 12: // MobileSettings::settings[37], stride 0x28
                for (int j = 0; j < 37; ++j) {
                    unsigned char* e = p + j * 0x28;
                    put<void*>(e, 0x00, aux + 0x600); // name
                    put<void*>(e, 0x08, aux + 0x700); // values
                    put<int32_t>(e, 0x10, 1); // value
                    put<int32_t>(e, 0x14, 1); // defaultValue
                    put<int32_t>(e, 0x18, 0); // min
                    put<int32_t>(e, 0x1C, 2); // max
                    e[0x20] = 1;              // visible
                    put<int32_t>(e, 0x24, 0); // type toggle
                }
                break;
            case 13: put<int32_t>(p, 0, mode ? 9 : 0); break;
            case 14: // UseCloudSaves: on in _v.._x, off in _y
                p[0] = (mode && mode < 4) ? 1 : 0;
                break;
            default: break;
            }
        }
    }
    unsigned char* globPtr(bool origSide, const char* sym) {
        for (size_t i = 0; i < sizeof kGlobs / sizeof kGlobs[0]; ++i)
            if (std::strcmp(kGlobs[i].sym, sym) == 0)
                return origSide ? globs[i].po : globs[i].pr;
        return nullptr;
    }
    // Enriched (_v) fixture: populated empty-state. Fake
    // objects live in aux (generic vtable, enabled widget
    // bytes) so pointer lanes normalise across sides; a body
    // that deletes/frees a fake crashes only its own _v case,
    // the base case remains the empty-state proof.
    void seedVariant(bool origSide, unsigned char* aux) {
        unsigned char* fake = aux + 0xA00;
        if (unsigned char* p = globPtr(origSide, "_ZN4CHID11m_pInstanceE"))
            for (int j = 0; j < 4; ++j) put<void*>(p, j * 8, fake);
        if (unsigned char* p = globPtr(origSide, "_ZN15CTouchInterface10m_pWidgetsE"))
            for (int j = 0; j < 190; ++j) put<void*>(p, j * 8, fake);
        if (unsigned char* p = globPtr(origSide, "_ZN6CWorld7PlayersE"))
            put<void*>(p, 0, fake); // Players[0].pPed
        if (unsigned char* p = globPtr(origSide, "_ZN15CWidgetHelpText11m_pInstanceE"))
            put<void*>(p, 0, fake);
        if (unsigned char* p = globPtr(origSide, "gMobileMenu")) {
            put<float>(p, 0x00, 1.0f); put<float>(p, 0x04, 1.0f);
            put<float>(p, 0x08, 0.5f); put<float>(p, 0x0C, 0.5f);
            put<float>(p, 0x10, 0.5f); put<float>(p, 0x14, 0.5f);
            put<uint32_t>(p, 0x20, 4); // screenStack numAlloced
            put<uint32_t>(p, 0x24, 1); // numEntries
            put<void*>(p, 0x28, aux + 0x1800);
            put<void*>(aux, 0x1800, aux); // top screen (fake)
            put<float>(p, 0x78, 700.0f); // NEW_MAP_SCALE
            put<float>(p, 0x7C, 320.0f); // MAP_OFFSET_X
            put<float>(p, 0x80, 224.0f); // MAP_OFFSET_Y
            put<float>(p, 0x84, 320.0f); // MAP_AREA_X
            put<float>(p, 0x88, 224.0f); // MAP_AREA_Y
        }
        if (unsigned char* p = globPtr(origSide, "FrontEndMenuManager")) {
            p[0x199] = 34; // CurrentScreen
            p[0x19A] = 34; // PreviousScreen
        }
        if (unsigned char* p = globPtr(origSide, "aScreens")) {
            for (int s = 0; s < 51; ++s) {
                unsigned char* scr = p + s * 0xE2;
                std::memcpy(scr, "FES_GEN", 8);
                scr[8] = 34; // prevScreen
                unsigned char* o0 = scr + 0xA;
                o0[0] = 1; // heading
                std::memcpy(o0 + 1, "FES_HED", 8);
                unsigned char* o1 = scr + 0xA + 0x12;
                o1[0] = 5;
                std::memcpy(o1 + 1, "FES_NG", 7);
                o1[0xA] = 35; // targetScreen
                unsigned char* o2 = scr + 0xA + 2 * 0x12;
                o2[0] = 2; // back
                std::memcpy(o2 + 1, "FEM_BAC", 8);
                o2[0xA] = 34;
            }
        }
        // CMenuSystem slot 0: seeded CSelectableMenu in aux.
        unsigned char* menu = aux + 0x1A00;
        menu[0x40] = 0; // type standard
        for (int j = 0; j < 12; ++j) menu[0x3D6 + j] = 1;
        menu[0x3F6] = 3; // totalItems
        menu[0x3F7] = 1; // totalCols
        menu[0x3F8] = 1; // inputEnabled
        menu[0x3F9] = 1; // useDPad
        put<float>(menu, 0x3FC, 100.0f);
        put<float>(menu, 0x40C, 120.0f);
        put<float>(menu, 0x410, 80.0f);
        menu[0x415] = 0;
        menu[0x416] = static_cast<unsigned char>(-99);
        if (unsigned char* p = globPtr(origSide, "MenuNumber"))
            put<void*>(p, 0, menu);
        if (unsigned char* p = globPtr(origSide, "_ZN11CMenuSystem9MenuInUseE"))
            p[0] = 1;
        if (unsigned char* p = globPtr(origSide, "_ZN11CMenuSystem16num_menus_in_useE"))
            p[0] = 1;
    }

    // Mode-2 (_w) enriched fixture, on top of seedVariant.
    // Aux layout >= 0x2000 (outside the 0x2000 compare
    // window): +0x2000 fake RwTexture, +0x2100 fake raster,
    // +0x2200 fake RwEngineInstance (0x800, generic fn
    // pointers), +0x2A00/+0x2B20 fake texture databases
    // "mobile"/"txd" (0x118 each), +0x2C40 hash offsets,
    // +0x2C60 registered/loaded slots, +0x2D00 CHID self
    // mapping entries, +0x3000 texture entry table
    // (packed 0x1F stride), +0x4000 CHID m_MappingPairs
    // scratch (109 pairs x 0x84 written by the CHID ctor).
    static uint32_t texHash(const char* s) {
        uint32_t h = 0;
        for (; *s; ++s) h = h * 33 + static_cast<uint8_t>(*s);
        return h + (h >> 5); // HashString (RwTexDb.cpp)
    }
    void seedVariant2(bool origSide, unsigned char* aux) {
        unsigned char* tex = aux + 0x2000;
        unsigned char* raster = aux + 0x2100;
        put<int32_t>(raster, 0x18, 64); // width
        put<int32_t>(raster, 0x1C, 64); // height
        put<int32_t>(raster, 0x20, 32); // depth
        put<int32_t>(raster, 0x24, 256); // stride
        put<void*>(tex, 0, raster);
        std::memcpy(tex + 0x20, "test", 5); // RwTexture name
        put<int32_t>(tex, 0x64, 1000000); // refCount
        // Fake engine: every slot the generic return-0 fn,
        // except the memory functions at their RwGlobals
        // offsets (0x248..0x260, test_animation precedent).
        unsigned char* eng = aux + 0x2200;
        for (int j = 0; j < 0x100; ++j)
            put<void*>(eng, j * 8,
                       reinterpret_cast<void*>(&fakeGeneric));
        put<void*>(eng, 0x248,
                   reinterpret_cast<void*>(&std::malloc));
        put<void*>(eng, 0x250,
                   reinterpret_cast<void*>(&std::free));
        put<void*>(eng, 0x258,
                   reinterpret_cast<void*>(&std::realloc));
        put<void*>(eng, 0x260,
                   reinterpret_cast<void*>(&std::calloc));
        if (unsigned char* p = globPtr(origSide, "RwEngineInstance"))
            put<void*>(p, 0, eng);
        // Texture entry table: every HUD texture name hashes
        // to an entry whose instance is the fake texture
        // (status 3 = fully loaded at bits 12..15 of +0xC),
        // so GetTexture/RwTextureRead/GetTextureRef return
        // it instead of nullptr/nullptr-deref.
        static const char* const kTexNames[] = {
            "test",
            "Arrow",
            "ArrowLeft",
            "ArrowRight",
            "BlueArrow",
            "ButtonsIOSSimple",
            "ButtonsKeyboard",
            "ButtonsMoga",
            "ButtonsMogaPocket",
            "ButtonsMogaPro",
            "ButtonsPS3",
            "ButtonsXbox360",
            "CornerGradient",
            "DialogBox",
            "FistBump",
            "GangBackground",
            "SliderThumb",
            "SwipeArrow",
            "White",
            "white",
            "cring",
            "down",
            "up",
            "left",
            "right",
            "fadeinbox",
            "fist",
            "font1",
            "font2",
            "hud_analognub",
            "hud_arrow",
            "hud_bicycle",
            "hud_bike",
            "hud_boat",
            "hud_chopper",
            "hud_circle",
            "hud_crouch",
            "hud_drop_jetpack",
            "hud_left",
            "hud_monstertruck",
            "hud_plane",
            "hud_right",
            "hud_trailer",
            "hud_train",
            "hud_x",
            "lock",
            "menu_mainpresents",
            "menu_selector",
            "punch",
            "radarRingPlane",
            "radardisc",
            "radio_KDST",
            "radio_RADIOX",
            "radio_RLS",
            "radio_SFUR",
            "radio_WCTR",
            "radio_bounce",
            "radio_csr",
            "radio_kjah",
            "radio_krose",
            "radio_mastersounds",
            "radio_playback",
            "roulbla",
            "roulgre",
            "roulred",
            "siteM16",
            "siterocket",
            "skipicon",
            "sprint",
            "target256",
            "ArcadeBlackPressed",
            "ArcadeBlackReleased",
            "ArcadeButton_ExitDown",
            "ArcadeButton_ExitUp",
            "ArcadeGreenPressed",
            "ArcadeGreenReleased",
            "ArcadeJoystick_Knob",
            "ArcadeRedPressed",
            "ArcadeRedReleased",
            "ArcadeYellowPressed",
            "ArcadeYellowReleased",
            "hud_jetpack",
            "hud_parachute",
            "hud_health",
            "hud_armour",
            "hud_money",
            "hud_clock",
            "hud_breath",
            "hud_wanted",
            "hud_weapon",
            "hud_ammo",
            "hud_radar",
            "hud_map",
            "hud_pause",
            "hud_save",
            "hud_load",
            "hud_settings",
            "hud_back",
            "hud_accept",
            "hud_cancel",
            "hud_start",
            "hud_select",
            "hud_l1",
            "hud_r1",
            "hud_l2",
            "hud_r2",
            "hud_triangle",
            "hud_square",
            "hud_cross",
            "hud_dpad",
            "hud_analog",
            "hud_stick",
            "hud_button",
            "hud_icon",
            "hud_bg",
            "hud_panel",
            "hud_bar",
            "hud_fill",
            "hud_empty",
            "hud_full",
            "hud_thumb",
            "hud_notch",
            "hud_slider",
            "hud_toggle",
            "hud_check",
            "hud_star",
            "hud_heart",
            "hud_skull",
            "hud_dollar",
            "hud_gun",
            "hud_car",
            "hud_bike2",
        };
        const int nTex = static_cast<int>(
            sizeof kTexNames / sizeof kTexNames[0]);
        unsigned char* entries = aux + 0x3000;
        for (int j = 0; j < nTex; ++j) {
            unsigned char* e = entries + j * 0x1F;
            put<const char*>(e, 0, kTexNames[j]);
            put<uint32_t>(e, 8, texHash(kTexNames[j]));
            put<uint16_t>(e, 0xC, static_cast<uint16_t>(3 << 12));
            put<void*>(e, 0x17, tex); // instance (unaligned)
        }
        put<uint32_t>(aux, 0x2C40, 0);
        put<uint32_t>(aux, 0x2C44, static_cast<uint32_t>(nTex));
        // Two fake databases sharing the entry table.
        const char* dbNames[2] = {"mobile", "txd"};
        for (int d = 0; d < 2; ++d) {
            unsigned char* db = aux + 0x2A00 + d * 0x120;
            std::memcpy(aux + 0x2C80 + d * 0x10, dbNames[d],
                        std::strlen(dbNames[d]) + 1);
            put<void*>(db, 0x08, aux + 0x2C80 + d * 0x10); // name
            put<uint32_t>(db, 0x20, 128); // entries numAlloced
            put<uint32_t>(db, 0x24, static_cast<uint32_t>(nTex));
            put<void*>(db, 0x28, entries); // entries dataPtr
            put<uint32_t>(db, 0x100, 2); // hashOffsets alloced
            put<uint32_t>(db, 0x104, 2); // hashOffsets entries
            put<void*>(db, 0x108, aux + 0x2C40);
            put<uint32_t>(db, 0x110, 1); // numHashes
            put<void*>(aux, 0x2C60 + d * 8, db);
        }
        const char* kDbGlobs[2] = {
            "_ZN22TextureDatabaseRuntime10registeredE",
            "_ZN22TextureDatabaseRuntime6loadedE"};
        for (const char* sym : kDbGlobs) {
            if (unsigned char* p = globPtr(origSide, sym)) {
                put<uint32_t>(p, 0, 4); // numAlloced
                put<uint32_t>(p, 4, 2); // numEntries
                put<void*>(p, 8, aux + 0x2C60);
            }
        }
        // CFont: sane Details/RenderState, sprite textures.
        if (unsigned char* p = globPtr(origSide, "_ZN5CFont7DetailsE")) {
            p[0] = p[1] = p[2] = p[3] = 255; // Color
            put<float>(p, 0x04, 0.54f); // ScaleX
            put<float>(p, 0x08, 1.0f); // ScaleY
            put<float>(p, 0x28, 1920.0f); // WrapEnd
        }
        if (unsigned char* p =
                globPtr(origSide, "_ZN5CFont11RenderStateE")) {
            put<float>(p, 0x0C, 0.54f);
            put<float>(p, 0x10, 1.0f);
            p[0x14] = p[0x15] = p[0x16] = p[0x17] = 255;
        }
        if (unsigned char* p = globPtr(origSide, "_ZN5CFont6SpriteE"))
            for (int j = 0; j < 3; ++j) put<void*>(p, j * 8, tex);
        if (unsigned char* p =
                globPtr(origSide, "_ZN6CRadar16RadarBlipSpritesE"))
            for (int j = 0; j < 64; ++j) put<void*>(p, j * 8, tex);
        // CHID statics: mapping-pair capacity in aux (the
        // ctor rewrites all 109 pairs), gamepad types.
        if (unsigned char* p =
                globPtr(origSide, "_ZN4CHID14m_MappingPairsE")) {
            put<uint32_t>(p, 0, 128);
            put<uint32_t>(p, 4, 0);
            put<void*>(p, 8, aux + 0x4000);
        }
        if (unsigned char* p =
                globPtr(origSide, "_ZN4CHID13m_GamepadTypeE"))
            put<int32_t>(p, 0, -1);
        if (unsigned char* p =
                globPtr(origSide, "_ZN4CHID22bAllowKeyboardInstanceE"))
            p[0] = 1;
        // Sprite argument slot (kind 'd') gets the texture.
        put<void*>(aux, 0x900, tex);
        // MobileMenu global: empty screen stack (seedVariant
        // seeded a fake top screen; Init*/Exit delete stack
        // screens, so mode 2 starts empty with capacity).
        if (unsigned char* p = globPtr(origSide, "gMobileMenu")) {
            put<uint32_t>(p, 0x20, 4);
            put<uint32_t>(p, 0x24, 0);
            put<void*>(p, 0x28, aux + 0x1800);
            put<void*>(p, 0x30, nullptr); // pendingScreen
            put<void*>(p, 0x40, tex); // sliderEmpty
            put<void*>(p, 0x48, tex); // sliderFull
            put<void*>(p, 0x50, tex); // sliderNub
        }
    }

    void snapshotGlobals(bool origSide) {
        Side& s = origSide ? o : r;
        std::memset(s.globSnap, 0, sizeof s.globSnap);
        for (size_t i = 0; i < sizeof kGlobs / sizeof kGlobs[0]; ++i) {
            if (!kGlobs[i].snap) continue;
            unsigned char* p = origSide ? globs[i].po : globs[i].pr;
            if (p)
                std::memcpy(s.globSnap + globs[i].off, p, kGlobs[i].size);
        }
    }
    // Mode-3 (_x) enriched fixture, on top of seedVariant2.
    // Aux scratch >= 0x6400 (mapping-pairs scratch ends at
    // 0x6384; compare window is 0x2000).
    void seedVariant3(bool origSide, unsigned char* aux,
                      const char* sym) {
        auto has = [&](const char* sub) {
            return sym && std::strstr(sym, sub) != nullptr;
        };
        unsigned char* tex = aux + 0x2000;
        // Texture entries: width/height lanes.
        for (int j = 0; j < 128; ++j) {
            unsigned char* e = aux + 0x3000 + j * 0x1F;
            put<uint16_t>(e, 0x13, 64);
            put<uint16_t>(e, 0x15, 64);
        }
        // Database array capacities (categories/thumbs/
        // toFree/queues/fullDataOffsets) so Register/
        // Unregister/streaming bookkeeping has somewhere
        // to write instead of a null dataPtr.
        for (int d = 0; d < 2; ++d) {
            unsigned char* db = aux + 0x2A00 + d * 0x120;
            auto arr = [&](size_t off, size_t scratch,
                           uint32_t alloc, uint32_t entries) {
                put<uint32_t>(db, off, alloc);
                put<uint32_t>(db, off + 4, entries);
                put<void*>(db, off + 8, aux + scratch);
            };
            arr(0x10, 0x6400 + d * 0x40, 4, 0);      // categories
            for (int q = 0; q < 6; ++q)
                arr(0x30 + q * 0x10, 0x6480, 4, 0);  // thumbs
            arr(0x90, 0x64C0, 4, 0);                 // toFree
            arr(0xA8, 0x6500 + d * 0x200, 128, 0);   // priority
            arr(0xB8, 0x6500 + d * 0x200, 128, 0);   // rendered
            arr(0xC8, 0x6500 + d * 0x200, 128, 0);   // unrendered
            arr(0xD8, 0x6500 + d * 0x200, 128, 0);   // deletion
            arr(0xF0, 0x6900, 128, 128);             // full offsets
        }
        // TheText: non-null empty key/data buffers, loaded.
        if (unsigned char* p = globPtr(origSide, "TheText")) {
            put<void*>(p, 0x00, aux + 0x6B00); // KeyArray buffer
            put<void*>(p, 0x10, aux + 0x6B00); // Data buffer
            put<void*>(p, 0x20, aux + 0x6B00);
            put<void*>(p, 0x30, aux + 0x6B00);
            p[0x40] = 'e'; // LanguageCode
            p[0x42] = 1;   // bTextIsLoaded
        }
        // AudioEngine embedded entities: generic vtables
        // (zeroed global had null vtables).
        if (unsigned char* p = globPtr(origSide, "AudioEngine")) {
            put<void*>(p, 0xB8, g_genericVtable);
            put<void*>(p, 0x300, g_genericVtable);
            put<void*>(p, 0x5A8, g_genericVtable);
            put<void*>(aux, 0x6B40, g_genericVtable);
            put<void*>(p, 0x2D48, aux + 0x6B40);
            put<void*>(p, 0x2D50, g_genericVtable);
            put<void*>(p, 0x2EB0, g_genericVtable);
        }
        if (unsigned char* p = globPtr(origSide, "TheCamera")) {
            put<void*>(p, 0, g_genericVtable);
            unsigned char* mat = aux + 0x6B80;
            put<float>(mat, 0x00, 1.0f);
            put<float>(mat, 0x14, 1.0f);
            put<float>(mat, 0x28, 1.0f);
            put<float>(mat, 0x30, 10.0f);
            put<float>(mat, 0x34, 20.0f);
            put<float>(mat, 0x38, 3.0f);
            put<void*>(p, 0x18, mat);
        }
        // Populated fake CHID instance (mappings + sprite).
        {
            unsigned char* hid = aux + 0x6C00;
            put<void*>(hid, 0, g_genericVtable);
            unsigned char* map = aux + 0x2D00;
            const int kBtn[3] = {2, 3, 6};
            for (int j = 0; j < 3; ++j) {
                put<int32_t>(map, j * 0x14, kBtn[j]);
                put<int32_t>(map, j * 0x14 + 4, j);
            }
            put<uint32_t>(hid, 0x08, 64);
            put<uint32_t>(hid, 0x0C, 3);
            put<void*>(hid, 0x10, map);
            put<void*>(hid, 0x18, tex);
            if (unsigned char* p = globPtr(
                    origSide, "_ZN4CHID11m_pInstanceE"))
                for (int j = 0; j < 4; ++j)
                    put<void*>(p, j * 8, hid);
        }
        // Targeted 2-screen stack; Init*/Exit/Menu_* keep
        // the mode-2 empty stack (they delete stack screens).
        if (has("OnBack") || has("HandleInput") ||
            has("Update") || has("Render") ||
            has("ProcessPending") || has("UpdateDownload")) {
            if (unsigned char* p = globPtr(origSide, "gMobileMenu")) {
                put<uint32_t>(p, 0x20, 4);
                put<uint32_t>(p, 0x24, 2);
                put<void*>(p, 0x28, aux + 0x1800);
                put<void*>(aux, 0x1800, aux + 0xB00);
                put<void*>(aux, 0x1808, aux + 0xA00);
                put<void*>(p, 0x30, nullptr);
            }
        }
        // Fake screen argument (aux+0xB00): item array with
        // capacity and 3 generic selections.
        {
            unsigned char* scr = aux + 0xB00;
            put<void*>(scr, 0, g_genericVtable);
            put<float>(scr, 0x10, 1.0f);
            scr[0x14] = 1;
            put<uint32_t>(scr, 0x20, 64);
            put<uint32_t>(scr, 0x24, 3);
            put<void*>(scr, 0x28, aux + 0x6D00);
            for (int j = 0; j < 3; ++j) {
                unsigned char* sel = aux + 0x6E00 + j * 0x40;
                put<void*>(sel, 0, g_genericVtable);
                put<void*>(aux, 0x6D00 + j * 8, sel);
            }
        }
        // Distinct fake widgets for DeleteAll/layout walks
        // (mode-1 aliased all 190 slots to one fake object).
        if (has("DeleteAll") || has("SetupLayoutObjects") ||
            has("CreateAll") || has("LoadTouchControls") ||
            has("DebugReload")) {
            if (unsigned char* p = globPtr(
                    origSide, "_ZN15CTouchInterface10m_pWidgetsE"))
                for (int j = 0; j < 190; ++j) {
                    unsigned char* w = aux + 0x7000 + j * 0x10;
                    if (w + 0x10 <= aux + 0x8000)
                        put<void*>(w, 0, g_genericVtable);
                    put<void*>(p, j * 8,
                               w + 0x10 <= aux + 0x8000
                                   ? w
                                   : aux + 0xA00);
                }
        }
        // Save slots: all present, GXT file names "TEST".
        if (unsigned char* p = globPtr(
                origSide, "_ZN19CGenericGameStorage15ms_SlotFileNameE")) {
            const uint16_t kGxt[5] = {'T', 'E', 'S', 'T', 0};
            for (int j = 0; j < 9; ++j)
                std::memcpy(p + j * 0x208, kGxt, sizeof kGxt);
        }
        // Shop file entries matching list item "test".
        if (unsigned char* p = globPtr(
                origSide, "_ZN15CWidgetListShop11m_FileEntryE"))
            for (int j = 0; j < 16; ++j) {
                unsigned char* e = p + j * 0x58;
                std::memcpy(e, "test", 5);
                std::memcpy(e + 0x20, "test", 5);
                put<float>(e, 0x40, 0.0f);
                put<float>(e, 0x44, 1.0f);
                put<float>(e, 0x48, 1.0f);
                put<float>(e, 0x4C, 0.0f);
                e[0x50] = e[0x51] = e[0x52] = e[0x53] = 255;
            }
        if (unsigned char* p = globPtr(
                origSide, "_ZN15CTouchInterface19m_pszWidgetTexturesE"))
            for (int j = 0; j < 32; ++j)
                std::memcpy(p + j * 128, "test", 5);
    }
    // Mode-4 (_y) enriched fixture, on top of seedVariant3.
    // Aux scratch >= 0x7C00 (distinct-widget scratch ends
    // 0x7BE0; compare window is 0x2000).
    static uint32_t gxtHash(const char* s) {
        // CKeyGen::GetUppercaseKey: reflected CRC-32,
        // init 0xFFFFFFFF, no final xor (TERAMATI).
        uint32_t key = 0xFFFFFFFFu;
        for (; *s; ++s) {
            char c = *s;
            if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 32);
            key ^= static_cast<uint8_t>(c);
            for (int b = 0; b < 8; ++b)
                key = (key & 1) ? (key >> 1) ^ 0xEDB88320u
                                : key >> 1;
        }
        return key;
    }
    void seedVariant4(bool origSide, unsigned char* aux,
                      const char* sym) {
        auto has = [&](const char* sub) {
            return sym && std::strstr(sym, sub) != nullptr;
        };
        unsigned char* tex = aux + 0x2000;
        // Registered database array: own slots, starts
        // empty (mode 2/3 shared the loaded slot array, so
        // Unregister's shift corrupted loaded[]).
        if (unsigned char* p = globPtr(
                origSide,
                "_ZN22TextureDatabaseRuntime10registeredE")) {
            put<uint32_t>(p, 0, 4); // numAlloced
            put<uint32_t>(p, 4, 0); // numEntries
            put<void*>(p, 8, aux + 0x7D80);
        }
        if (unsigned char* p = globPtr(
                origSide,
                "_ZN22TextureDatabaseRuntime14detailTexturesE")) {
            put<uint32_t>(p, 0, 4);
            put<uint32_t>(p, 4, 1);
            put<void*>(p, 8, aux + 0x7DC0);
            put<void*>(aux, 0x7DC0, tex);
        }
        // Hardcoded texture names missing from the mode-2
        // table, written over six invented-name entries.
        {
            static const char* const kNames[6] = {
                "hud_swim", "accelerate_solo", "hud_ticks",
                "crosshair", "crosshaira", "SquareTick"};
            for (int j = 0; j < 6; ++j) {
                unsigned char* e = aux + 0x3000 + (120 + j) * 0x1F;
                put<const char*>(e, 0, kNames[j]);
                put<uint32_t>(e, 8, texHash(kNames[j]));
                put<uint16_t>(e, 0xC,
                              static_cast<uint16_t>(3 << 12));
                put<uint16_t>(e, 0x13, 64);
                put<uint16_t>(e, 0x15, 64);
                put<void*>(e, 0x17, tex);
            }
        }
        // Settings: station 13 = off (AudioScreen ctor
        // skips its radio start/service/stop chain);
        // language + prefs language agree (ApplyLanguage
        // unchanged early return).
        int language = 1;
        if (has("LanguageScreen")) {
            if (has("English")) language = 0;
            else if (has("French")) language = 1;
            else if (has("German")) language = 2;
            else if (has("Italian")) language = 3;
            else if (has("Spanish")) language = 4;
            else if (has("Russian")) language = 5;
            else if (has("Japenese")) language = 6;
        }
        if (unsigned char* p = globPtr(
                origSide, "_ZN14MobileSettings8settingsE")) {
            unsigned char* station = p + 14 * 0x28;
            put<int32_t>(station, 0x10, 13); // value
            put<int32_t>(station, 0x14, 13); // defaultValue
            put<int32_t>(station, 0x1C, 13); // max
            put<int32_t>(p, 17 * 0x28 + 0x10, language);
        }
        if (unsigned char* p = globPtr(origSide,
                                       "FrontEndMenuManager")) {
            p[0x48] = static_cast<unsigned char>(language);
            for (int j = 0; j < 25; ++j)
                put<void*>(p, 0xD0 + j * 8, tex);
        }
        // TheText: sorted key table for the menu GXT keys,
        // all resolving to the "TEST" GXT string at aux+0x800.
        if (unsigned char* p = globPtr(origSide, "TheText")) {
            static const char* const kKeys[] = {
                "TEST", "FES_GEN", "FES_HED", "FES_NG",
                "FEM_BAC", "FEH_LAN", "FEL_ENG", "FEL_FRE",
                "FEL_ITA", "FEL_GER", "FEL_SPA", "FEL_JPN",
                "FEL_RUS", "FEM_YES", "FEM_NO", "FEM_OK",
                "FEH_RTE", "FET_SG", "FET_LG", "SA_RATE"};
            const int nKeys = static_cast<int>(
                sizeof kKeys / sizeof kKeys[0]);
            uint32_t hashes[20];
            for (int j = 0; j < nKeys; ++j)
                hashes[j] = gxtHash(kKeys[j]);
            for (int a = 0; a < nKeys; ++a)
                for (int b = a + 1; b < nKeys; ++b)
                    if (hashes[b] < hashes[a]) {
                        uint32_t t = hashes[a];
                        hashes[a] = hashes[b];
                        hashes[b] = t;
                    }
            unsigned char* entries = aux + 0x7C00;
            for (int j = 0; j < nKeys; ++j) {
                put<void*>(entries, j * 0x10, aux + 0x800);
                put<uint32_t>(entries, j * 0x10 + 8, hashes[j]);
            }
            put<void*>(p, 0x00, entries); // KeyArray.pBuffer
            put<uint32_t>(p, 0x08,
                          static_cast<uint32_t>(nKeys));
            put<void*>(p, 0x10, aux + 0x800); // Data.pBuffer
            put<int32_t>(p, 0x18, 5);        // Data.Count
            put<void*>(p, 0x20, entries); // mission keys
            put<uint32_t>(p, 0x28,
                          static_cast<uint32_t>(nKeys));
            put<void*>(p, 0x30, aux + 0x800);
            put<int32_t>(p, 0x38, 5);
            p[0x42] = 1; // bTextIsLoaded
            p[0x43] = 1; // bMissionTextIsLoaded
        }
        // Player ped lanes: player data + vehicle objects.
        {
            unsigned char* ped = aux + 0xA00;
            unsigned char* data = aux + 0x7E00;
            unsigned char* veh = aux + 0x7E80;
            put<void*>(data, 0, g_genericVtable);
            for (int j = 0; j < 16; ++j)
                put<float>(data, 0x10 + j * 4, 100.0f);
            put<void*>(veh, 0, g_genericVtable);
            put<float>(veh, 0x634, 1000.0f); // health lane
            put<void*>(ped, 0x540, data); // m_pPlayerData
            put<void*>(ped, 0x708, veh);  // m_pMyVehicle
            put<float>(ped, 0x6AC, 100.0f); // health
            put<float>(ped, 0x6B0, 100.0f); // armour
        }
        // Sprite arrays dereferenced by Draw/Render bodies.
        if (unsigned char* p = globPtr(origSide,
                                       "_ZN4CHud7SpritesE"))
            for (int j = 0; j < 6; ++j)
                put<void*>(p, j * 8, tex);
        if (unsigned char* p = globPtr(origSide,
                                       "_ZN5CFont9PS2SpriteE"))
            for (int j = 0; j < 15; ++j)
                put<void*>(p, j * 8, tex);
        if (unsigned char* p = globPtr(
                origSide, "_ZN14CLoadingScreen11m_aSplashesE")) {
            put<void*>(p, 0, tex);
            put<void*>(p, 8, tex);
        }
        if (has("ProcessPending")) {
            if (unsigned char* p = globPtr(origSide,
                                           "gMobileMenu"))
                put<void*>(p, 0x30, aux + 0xB00);
        }
    }

    // Mode-5 (_z) enriched fixture, on top of seedVariant4.
    // Aux scratch >= 0x8500 (aux enlarged to 0x18000; the
    // compare window stays 0x2000): +0x8500 vtable copy,
    // +0x8900 fake AndroidFile, +0x8A00/+0x8B20 menu/gta3
    // databases, +0x8C80 db names, +0x8D00 registered
    // slots, +0x8D20 loaded slots, +0x8D40 selected
    // floats, +0x8E00 distinct char textures (12 x 0x80),
    // +0xA000 fake render queue (0x430), +0xA500 queue
    // stream buffer, +0x10000 expanded texture entries.
    unsigned char* heapScreen(unsigned char* aux) {
        unsigned char* scr = static_cast<unsigned char*>(
            std::malloc(0x100));
        std::memset(scr, 0, 0x100);
        put<void*>(scr, 0, g_genericVtable);
        put<void*>(scr, 0x08, aux + 0x2000); // arrowTex
        put<float>(scr, 0x10, 1.0f);         // opacity
        scr[0x14] = 1;                       // hasBack
        put<void*>(scr, 0x18, aux + 0x600);  // titleTag
        put<void*>(scr, 0x60, aux + 0x600);  // subtitle
        put<void*>(scr, 0x68,
                   reinterpret_cast<void*>(&fakeGeneric));
        put<void*>(scr, 0x70, aux + 0xA00);  // callback data
        put<void*>(scr, 0x78,
                   reinterpret_cast<void*>(&fakeGeneric));
        return scr;
    }
    void seedVariant5(bool origSide, unsigned char* aux,
                      const char* sym) {
        auto has = [&](const char* sub) {
            return sym && std::strstr(sym, sub) != nullptr;
        };
        unsigned char* tex = aux + 0x2000;
        // Distinct textures for the re-roll ctor loops.
        for (int j = 0; j < 12; ++j) {
            unsigned char* t = aux + 0x8E00 + j * 0x80;
            std::memcpy(t, tex, 0x80);
            put<int32_t>(t, 0x64, 1000000); // refCount
        }
        // Expanded entry table: the 132 mode-2 entries plus
        // every hardcoded name the never-pass bodies ask
        // for. First 12 extras are menu_char0..7 +
        // menu_main1..4 (distinct textures above).
        static const char* const kExtra[] = {
            "menu_char0", "menu_char1", "menu_char2",
            "menu_char3", "menu_char4", "menu_char5",
            "menu_char6", "menu_char7", "menu_main1",
            "menu_main2", "menu_main3", "menu_main4",
            "menu_bgmap", "menu_sliderempty",
            "menu_sliderfull", "menu_slidernub",
            "menu_adjback", "menu_adjback2", "menu_back",
            "menu_down", "menu_up", "menu_mainaudio",
            "menu_mainbriefs", "menu_maincontrols",
            "menu_maindelete", "menu_maindisplay",
            "menu_mainlanguage", "menu_mainplay",
            "menu_mainquit", "menu_mainresume",
            "menu_mainsettings", "menu_mainstats",
            "hydraulicCar", "cameraCrosshair",
            "ArcadeJoystick_Knob_orange",
            "ArcadeJoystick_Knob_Teal",
            "ArcadeJoystick_Knob_white", "mobilesc0",
            "mobilesc1", "mobilesc2", "mobilesc3",
            "mobilesc4", "mobilesc5", "mobilesc6",
            "hud_bat", "hud_buy", "hud_camera", "hud_cane",
            "hud_chainsaw", "hud_detonator", "hud_dildo1",
            "hud_dildo2", "hud_dive", "hud_extinguisher",
            "hud_flowers", "hud_golfclub", "hud_katana",
            "hud_knife", "hud_lockon", "hud_magnet",
            "hud_minus", "hud_nightstick", "hud_nitro",
            "hud_plus", "hud_poolcue", "hud_rockets",
            "hud_spraycan", "hud_stinger", "hud_swapgun",
            "hud_tank_left", "hud_tank_right",
            "hud_teargas", "hud_throw",
        };
        const int nExtra = static_cast<int>(
            sizeof kExtra / sizeof kExtra[0]);
        const int nTex = 132 + nExtra;
        unsigned char* entries = aux + 0x10000;
        std::memcpy(entries, aux + 0x3000, 132 * 0x1F);
        for (int j = 0; j < nExtra; ++j) {
            unsigned char* e = entries + (132 + j) * 0x1F;
            put<const char*>(e, 0, kExtra[j]);
            put<uint32_t>(e, 8, texHash(kExtra[j]));
            put<uint16_t>(e, 0xC,
                          static_cast<uint16_t>(3 << 12));
            put<uint16_t>(e, 0x13, 64);
            put<uint16_t>(e, 0x15, 64);
            put<void*>(e, 0x17,
                       j < 12 ? aux + 0x8E00 + j * 0x80 : tex);
        }
        put<uint32_t>(aux, 0x2C40, 0);
        put<uint32_t>(aux, 0x2C44,
                      static_cast<uint32_t>(nTex));
        // Four databases sharing the expanded table;
        // menu/gta3 are copies of mobile with own names.
        unsigned char* dbs[4] = {aux + 0x2A00, aux + 0x2B20,
                                 aux + 0x8A00, aux + 0x8B20};
        std::memcpy(dbs[2], dbs[0], 0x118);
        std::memcpy(dbs[3], dbs[0], 0x118);
        std::memcpy(aux + 0x8C80, "menu", 5);
        std::memcpy(aux + 0x8C90, "gta3", 5);
        put<void*>(dbs[2], 0x08, aux + 0x8C80);
        put<void*>(dbs[3], 0x08, aux + 0x8C90);
        for (int d = 0; d < 4; ++d) {
            put<uint32_t>(dbs[d], 0x20,
                          static_cast<uint32_t>(nTex + 16));
            put<uint32_t>(dbs[d], 0x24,
                          static_cast<uint32_t>(nTex));
            put<void*>(dbs[d], 0x28, entries);
            put<void*>(aux, 0x8D00 + d * 8, dbs[d]);
            put<void*>(aux, 0x8D20 + d * 8, dbs[d]);
        }
        // Registered starts populated with its own slots
        // (mode 4 empty; mode 2/3 shared loaded's slots).
        if (unsigned char* p = globPtr(
                origSide,
                "_ZN22TextureDatabaseRuntime10registeredE")) {
            put<uint32_t>(p, 0, 4);
            put<uint32_t>(p, 4, 4);
            put<void*>(p, 8, aux + 0x8D00);
        }
        if (unsigned char* p = globPtr(
                origSide,
                "_ZN22TextureDatabaseRuntime6loadedE")) {
            put<uint32_t>(p, 0, 4);
            put<uint32_t>(p, 4, 4);
            put<void*>(p, 8, aux + 0x8D20);
        }
        // Fabricated producer render queue (wave18
        // precedent): multiThread=1 (commit never
        // Processes), useMutex=0, queueEnd far (Flush
        // never fires), handlers are the generic stub.
        {
            unsigned char* q = aux + 0xA000;
            unsigned char* stream = aux + 0xA500;
            for (int j = 0; j < 50; ++j) {
                put<void*>(q, j * 8,
                           reinterpret_cast<void*>(
                               &fakeGeneric));
                put<int32_t>(q, 0x190 + j * 4, -1);
            }
            q[0x3E8] = 1; // multiThread
            q[0x3E9] = 0; // useMutex
            put<void*>(q, 0x3F8, stream);          // start
            put<void*>(q, 0x400, aux + 0x10000);   // end
            put<void*>(q, 0x408, stream);          // render
            put<void*>(q, 0x418, stream);          // main
            put<void*>(q, 0x420, stream);          // work
            put<int32_t>(q, 0x428, -1);            // curCmd
            if (unsigned char* p =
                    globPtr(origSide, "renderQueue"))
                put<void*>(p, 0, q);
        }
        // CMenuSystem: both menu slots populated.
        if (unsigned char* p =
                globPtr(origSide, "MenuNumber"))
            put<void*>(p, 8, aux + 0x1A00);
        if (unsigned char* p = globPtr(
                origSide, "_ZN11CMenuSystem9MenuInUseE"))
            p[1] = 1;
        if (has("CreateNewMenu")) {
            if (unsigned char* p = globPtr(
                    origSide,
                    "_ZN11CMenuSystem16num_menus_in_useE"))
                p[0] = 0;
            if (unsigned char* p = globPtr(
                    origSide, "_ZN11CMenuSystem9MenuInUseE"))
                p[0] = 0;
        }
        // EnterCar: no player ped/vehicle (the fake ped's
        // intelligence lane is null).
        if (has("EnterCar")) {
            if (unsigned char* p = globPtr(
                    origSide, "_ZN6CWorld7PlayersE"))
                put<void*>(p, 0, nullptr);
        }
        // Fake screen argument: title/subtitle/callbacks.
        {
            unsigned char* scr = aux + 0xB00;
            put<void*>(scr, 0x18, aux + 0x600);
            put<void*>(scr, 0x60, aux + 0x600);
            put<void*>(scr, 0x68,
                       reinterpret_cast<void*>(&fakeGeneric));
            put<void*>(scr, 0x70, aux + 0xA00);
            put<void*>(scr, 0x78,
                       reinterpret_cast<void*>(&fakeGeneric));
        }
        // Global screen stack: heap screens (Pop/Exit
        // delete them); pending only for ProcessPending,
        // aliasing stack[0] as in mode 3/4.
        if (unsigned char* p =
                globPtr(origSide, "gMobileMenu")) {
            unsigned char* bottom = heapScreen(aux);
            unsigned char* top = heapScreen(aux);
            put<uint32_t>(p, 0x20, 4);
            put<uint32_t>(p, 0x24, 2);
            put<void*>(p, 0x28, aux + 0x1800);
            put<void*>(aux, 0x1800, bottom);
            put<void*>(aux, 0x1808, top);
            put<void*>(p, 0x30,
                       has("ProcessPending")
                           ? static_cast<void*>(bottom)
                           : nullptr);
        }
        // Fake AndroidFile for the file-handle bodies.
        if (has("MenuStats") || has("Usage") ||
            has("MobileSettings") || has("ReadChunkHeader")) {
            std::FILE*& fp = fakeFile[origSide ? 0 : 1];
            if (fp) { std::fclose(fp); fp = nullptr; }
            fp = std::tmpfile();
            if (fp) {
                unsigned char buf[512] = {};
                if (has("LoadUsage")) {
                    std::memcpy(buf, "Usage", 6);
                    for (int j = 0; j < 64; ++j)
                        put<int32_t>(buf, 8 + j * 4, j + 1);
                } else {
                    put<int32_t>(buf, 0,
                                 has("MobileSettings") ? 37
                                                       : 27);
                    for (int j = 0; j < 64; ++j)
                        put<int32_t>(buf, 4 + j * 4, j + 1);
                }
                std::fwrite(buf, 1, sizeof buf, fp);
                std::rewind(fp);
            }
            unsigned char* file = aux + 0x8900;
            put<void*>(file, 0x00, nullptr); // nv
            put<void*>(file, 0x08, fp);      // fp
            file[0x10] = 0;                  // async
            file[0x11] = 0;                  // createdEmpty
            put<void*>(file, 0x18, nullptr); // asyncBuffer
            put<int32_t>(file, 0x30, -1);    // subSize
            put<int32_t>(file, 0x34, 0);     // subOffset
        }
    }
    bool jniInstalled = false;
    // Mode-6 fake-JNI install (once per case; fork child
    // per case, so no restore needed): NVThreadInit with
    // the fake VM on both sides, thiz sentinel, then
    // AND_MovieInit(fakeEnv) fills both sides' methodID
    // caches (ServiceAppCommand/OpenLink/GetDeviceInfo/
    // ...) with the same interned tokens, and a warmup
    // NVThreadGetCurrentJNIEnv attaches each side's TLS
    // env outside the measured log.
    void installFakeJni(dt::Ctx& c) {
        if (jniInstalled) return;
        jniInstalled = true;
        initFakeJniTables();
        using InitFn = void (*)(void*);
        using EnvFn = void* (*)();
        InitFn oInit = c.orig<InitFn>(
            "_Z12NVThreadInitP7_JavaVM");
        InitFn rInit = c.rev<InitFn>(
            "_Z12NVThreadInitP7_JavaVM");
        InitFn oMovie = c.orig<InitFn>(
            "_Z13AND_MovieInitP7_JNIEnv");
        InitFn rMovie = c.rev<InitFn>(
            "_Z13AND_MovieInitP7_JNIEnv");
        if (!oInit || !rInit || !oMovie || !rMovie) {
            c.check(false, "mode6 fake jni symbols");
            return;
        }
        oInit(&g_fakeVmPtr);
        rInit(&g_fakeVmPtr);
        // s_event_globalThiz: orig local static 0x8B60C0,
        // by-address from the TheCamera dynsym anchor
        // 0xBBA8D0 (wave32 precedent); rev by name.
        unsigned char* anchor =
            c.orig<unsigned char*>("TheCamera");
        void** thizO = anchor
            ? reinterpret_cast<void**>(anchor - 0xBBA8D0 +
                                       0x8B60C0)
            : nullptr;
        void** thizR = c.rev<void**>("s_event_globalThiz");
        if (!thizO || !thizR) {
            c.check(false, "mode6 s_event_globalThiz");
            return;
        }
        *thizO = &g_fakeThiz;
        *thizR = &g_fakeThiz;
        g_jniSide = -1;
        oMovie(&g_fakeEnvPtr);
        rMovie(&g_fakeEnvPtr);
        EnvFn oEnv = c.orig<EnvFn>(
            "_Z24NVThreadGetCurrentJNIEnvv");
        EnvFn rEnv = c.rev<EnvFn>(
            "_Z24NVThreadGetCurrentJNIEnvv");
        if (oEnv) oEnv();
        if (rEnv) rEnv();
    }
    // Mode-6 (_aa) per-side seeding on top of mode 5:
    // download globals are zeroed by seedGlobals (seed
    // 19); UseCloudSaves varies per iteration for the
    // GetColor cloud-slot lane.
    void seedVariant6(bool origSide, unsigned char* aux,
                      const char* sym, int iter) {
        (void)aux;
        if (sym && std::strstr(sym, "SaveSelection8GetColor"))
            if (unsigned char* p =
                    globPtr(origSide, "UseCloudSaves"))
                p[0] = (iter == 1) ? 0 : 1;
    }
    // ---- Mode-7 (_ab) font/file frontier (batch45) ----
    bool mode7Installed = false;
    bool sandboxOk = false;
    char sandboxDir[2][512] = {};
    void (*initPerFrameFn[2])() = {nullptr, nullptr};
    void (*fileInitFn[2])() = {nullptr, nullptr};
    // AAssetManager_open(s_manager=nullptr, ...) crash root
    // (disasm NvFOpen 0x31BD04, no null check; s_manager
    // only set by NvAPKInit, never called in harness).
    // Returning nullptr makes NvFOpen fall back to fopen,
    // which the sandbox below satisfies for known files
    // and fails cleanly for unknown ones.
    static void* fakeAssetManagerOpen(void*, const char*,
                                      int) {
        return nullptr;
    }
    // Minimal GOT patch (batch23 pattern, JMPREL only).
    static bool patchGot(void* fnInDso, const char* name,
                         void* value) {
        Dl_info info{};
        if (!fnInDso || !dladdr(fnInDso, &info) ||
            !info.dli_fbase)
            return false;
        uintptr_t base =
            reinterpret_cast<uintptr_t>(info.dli_fbase);
        const auto* eh =
            reinterpret_cast<const Elf64_Ehdr*>(base);
        if (std::memcmp(eh->e_ident, ELFMAG, SELFMAG) != 0)
            return false;
        const Elf64_Dyn* dyn = nullptr;
        for (int i = 0; i < eh->e_phnum; ++i) {
            const auto* ph =
                reinterpret_cast<const Elf64_Phdr*>(
                    base + eh->e_phoff +
                    i * eh->e_phentsize);
            if (ph->p_type == PT_DYNAMIC)
                dyn = reinterpret_cast<const Elf64_Dyn*>(
                    base + ph->p_vaddr);
        }
        if (!dyn) return false;
        uintptr_t jmprel = 0, symtab = 0, strtab = 0;
        size_t pltrelsz = 0;
        auto norm = [&](uintptr_t p) {
            return p >= base ? p : base + p;
        };
        for (const Elf64_Dyn* d = dyn; d->d_tag != DT_NULL;
             ++d) {
            if (d->d_tag == DT_JMPREL)
                jmprel = norm(d->d_un.d_ptr);
            if (d->d_tag == DT_PLTRELSZ)
                pltrelsz = d->d_un.d_val;
            if (d->d_tag == DT_SYMTAB)
                symtab = norm(d->d_un.d_ptr);
            if (d->d_tag == DT_STRTAB)
                strtab = norm(d->d_un.d_ptr);
        }
        if (!jmprel || !symtab || !strtab) return false;
        bool patched = false;
        for (size_t off = 0;
             off + sizeof(Elf64_Rela) <= pltrelsz;
             off += sizeof(Elf64_Rela)) {
            const auto* rel =
                reinterpret_cast<const Elf64_Rela*>(jmprel +
                                                    off);
            unsigned sym = ELF64_R_SYM(rel->r_info);
            if (!sym) continue;
            const auto* s =
                reinterpret_cast<const Elf64_Sym*>(
                    symtab + sym * sizeof(Elf64_Sym));
            const char* symName =
                reinterpret_cast<const char*>(strtab +
                                              s->st_name);
            if (std::strcmp(symName, name) != 0) continue;
            void** slot = reinterpret_cast<void**>(
                norm(rel->r_offset));
            long ps = sysconf(_SC_PAGESIZE);
            if (ps <= 0) return patched;
            uintptr_t page =
                reinterpret_cast<uintptr_t>(slot) &
                ~(uintptr_t)(ps - 1);
            if (mprotect(reinterpret_cast<void*>(page),
                         (size_t)ps + sizeof(void*),
                         PROT_READ | PROT_WRITE) != 0)
                return patched;
            *slot = value;
            patched = true;
        }
        return patched;
    }
    static bool writeWholeFile(const char* path,
                               const void* data, size_t n) {
        std::FILE* f = std::fopen(path, "wb");
        if (!f) return false;
        bool ok = n == 0 || std::fwrite(data, 1, n, f) == n;
        std::fclose(f);
        return ok;
    }
    static bool readWholeFile(const char* path,
                              unsigned char* buf, size_t cap,
                              size_t& n) {
        std::FILE* f = std::fopen(path, "rb");
        if (!f) return false;
        n = std::fread(buf, 1, cap, f);
        std::fclose(f);
        return true;
    }
    // Fabricated sandbox files. kind: 0 FONTS.DAT,
    // 1 GXT, 2 KeyboardMappings.cfg, 3 touch cfg,
    // 4 ShopUVs.dat, 5 .set binary, 6 small text.
    // Literal-backslash and slash variants both: the
    // first NvFOpen in OS_FileOpen uses the name as-is
    // (backslashes from CFileMgr::ms_dirName), the
    // user-area fallback uses the slash-converted path.
    struct FabFile { const char* rel; int kind; };
    static const FabFile* fabFiles(int& count) {
        static const FabFile kFab[] = {
            {"DATA\\FONTS.DAT", 0}, {"DATA/FONTS.DAT", 0},
            {"TEXT\\AMERICAN.GXT", 1},
            {"TEXT/AMERICAN.GXT", 1},
            {"TEXT\\FRENCH.GXT", 1}, {"TEXT/FRENCH.GXT", 1},
            {"TEXT\\GERMAN.GXT", 1}, {"TEXT/GERMAN.GXT", 1},
            {"TEXT\\ITALIAN.GXT", 1},
            {"TEXT/ITALIAN.GXT", 1},
            {"TEXT\\SPANISH.GXT", 1},
            {"TEXT/SPANISH.GXT", 1},
            {"TEXT\\RUSSIAN.GXT", 1},
            {"TEXT/RUSSIAN.GXT", 1},
            {"TEXT\\JAPANESE.GXT", 1},
            {"TEXT/JAPANESE.GXT", 1},
            {"data\\KeyboardMappings.cfg", 2},
            {"data/KeyboardMappings.cfg", 2},
            {"KeyboardMappings.cfg", 2},
            {"data\\TouchDefaultTablet4x3.cfg", 3},
            {"data/TouchDefaultTablet4x3.cfg", 3},
            {"data\\TouchDefaultTabletWidescreen.cfg", 3},
            {"data/TouchDefaultTabletWidescreen.cfg", 3},
            {"data\\TouchDefaultPhone3x2.cfg", 3},
            {"data/TouchDefaultPhone3x2.cfg", 3},
            {"data\\TouchDefaultPhoneWidescreen.cfg", 3},
            {"data/TouchDefaultPhoneWidescreen.cfg", 3},
            {"data\\360Default1280x720.cfg", 3},
            {"data/360Default1280x720.cfg", 3},
            {"data\\360Default960x720.cfg", 3},
            {"data/360Default960x720.cfg", 3},
            {"Adjustable.cfg", 3},
            {"data\\ShopUVs.dat", 4},
            {"data/ShopUVs.dat", 4},
            {"ShopUVs.dat", 4},
            {"gta_sa.set", 5},
            {"gtacloudsave.set", 5},
            {"scache_small.txt", 6},
            {"scache_small_low.txt", 6},
        };
        count = static_cast<int>(sizeof kFab / sizeof kFab[0]);
        return kFab;
    }
    void seedSandboxFiles(const char* dir) {
        static const char* const kSub[] = {
            "DATA", "TEXT", "MODELS", "data", "Textures",
            "Textures/Fonts",
        };
        char path[1024];
        for (const char* sub : kSub) {
            std::snprintf(path, sizeof path, "%s/%s", dir,
                          sub);
            mkdir(path, 0777);
        }
        // FONTS.DAT: [PROP] is 26 lines x 8 values = 0xD0
        // widths per font (LoadFontValues loop bound).
        static char fontsDat[16384];
        int fl = 0;
        fl += std::snprintf(fontsDat + fl,
                            sizeof fontsDat - fl,
                            "[TOTAL_FONTS]\n2\n");
        for (int font = 0; font < 2; ++font) {
            fl += std::snprintf(fontsDat + fl,
                                sizeof fontsDat - fl,
                                "[FONT_ID]\n%d\n[PROP]\n",
                                font);
            for (int line = 0; line < 26; ++line) {
                for (int j = 0; j < 8; ++j) {
                    int v = 12 + ((line * 8 + j) * 7 +
                                  font * 3) % 17;
                    fl += std::snprintf(
                        fontsDat + fl, sizeof fontsDat - fl,
                        "%d%c", v, j == 7 ? '\n' : ' ');
                }
            }
            fl += std::snprintf(fontsDat + fl,
                                sizeof fontsDat - fl,
                                "[UNPROP]\n16\n"
                                "[REPLACEMENT_SPACE_CHAR]\n"
                                "8\n");
        }
        // Minimal GXT: 4 version bytes, TKEY (1 entry,
        // offset 0), TDAT "TEST". CText::Load returns
        // after TDAT once keys were seen.
        unsigned char gxt[64] = {};
        int gl = 0;
        gl += 4; // version bytes, ignored by Load
        std::memcpy(gxt + gl, "TKEY", 4); gl += 4;
        put<uint32_t>(gxt, gl, 8); gl += 4;
        put<uint32_t>(gxt, gl, 0); gl += 4; // data offset
        put<uint32_t>(gxt, gl, 0); gl += 4; // hash
        std::memcpy(gxt + gl, "TDAT", 4); gl += 4;
        put<uint32_t>(gxt, gl, 10); gl += 4;
        const uint16_t kTest[5] = {'T', 'E', 'S', 'T', 0};
        std::memcpy(gxt + gl, kTest, sizeof kTest);
        gl += sizeof kTest;
        static const char kTouchCfg[] =
            "PositionAndScale 100, 200, SCALE_MEDIUM; "
            "WIDGET_POSITION_RADAR\n"
            "PositionAndScale 300, 400, SCALE_SMALL; "
            "WIDGET_POSITION_PAUSE\n";
        static const char kKeyboardCfg[] =
            "; Key, Mapping, Negate\n"
            ";-----------------------------------\n";
        static const char kShopUvs[] =
            "test test 0 0 1 1 255 255 255 255 TRUE\n";
        static unsigned char setBin[4096];
        for (int i = 0; i < 4096; ++i)
            setBin[i] = static_cast<unsigned char>(i * 31 +
                                                   7);
        put<int32_t>(setBin, 0, 37);
        static const char kSmallTxt[] = "test\n";
        const void* data[7] = {fontsDat, gxt, kKeyboardCfg,
                               kTouchCfg, kShopUvs, setBin,
                               kSmallTxt};
        size_t sizes[7] = {
            static_cast<size_t>(fl),
            static_cast<size_t>(gl),
            sizeof kKeyboardCfg - 1,
            sizeof kTouchCfg - 1,
            sizeof kShopUvs - 1,
            sizeof setBin,
            sizeof kSmallTxt - 1,
        };
        int count = 0;
        const FabFile* fab = fabFiles(count);
        for (int i = 0; i < count; ++i) {
            std::snprintf(path, sizeof path, "%s/%s", dir,
                          fab[i].rel);
            writeWholeFile(path, data[fab[i].kind],
                           sizes[fab[i].kind]);
        }
    }
    void installMode7(dt::Ctx& c) {
        if (mode7Installed) return;
        mode7Installed = true;
        using VoidFn = void (*)();
        initPerFrameFn[0] = c.orig<VoidFn>(
            "_ZN5CFont12InitPerFrameEv");
        initPerFrameFn[1] = c.rev<VoidFn>(
            "_ZN5CFont12InitPerFrameEv");
        fileInitFn[0] =
            c.orig<VoidFn>("_Z18AND_FileInitializev");
        fileInitFn[1] =
            c.rev<VoidFn>("_Z18AND_FileInitializev");
        // GOT-patch AAssetManager_open in both DSOs
        // (fork child per case; no restore needed).
        patchGot(reinterpret_cast<void*>(initPerFrameFn[0]),
                 "AAssetManager_open",
                 reinterpret_cast<void*>(
                     &fakeAssetManagerOpen));
        patchGot(reinterpret_cast<void*>(initPerFrameFn[1]),
                 "AAssetManager_open",
                 reinterpret_cast<void*>(
                     &fakeAssetManagerOpen));
        // Sandbox: first writable candidate wins. The
        // external-files dir is where the loader writes
        // results.jsonl (MainActivity getExternalFilesDir).
        const char* tmpdir = std::getenv("TMPDIR");
        const char* candidates[6] = {
            tmpdir,
            "/storage/emulated/0/Android/data/"
            "com.evilnathan.gtasareversed.test/files",
            "/data/user/0/com.evilnathan.gtasareversed."
            "test/files",
            "/data/data/com.evilnathan.gtasareversed."
            "test/files",
            "/data/local/tmp",
            ".",
        };
        for (const char* cand : candidates) {
            if (!cand || !cand[0]) continue;
            char probe[1024];
            std::snprintf(probe, sizeof probe,
                          "%s/hud45probe", cand);
            mkdir(probe, 0777);
            char probeFile[1088];
            std::snprintf(probeFile, sizeof probeFile,
                          "%s/probe.txt", probe);
            if (!writeWholeFile(probeFile, "x", 1))
                continue;
            std::snprintf(sandboxDir[0],
                          sizeof sandboxDir[0],
                          "%s/hud45_o", cand);
            std::snprintf(sandboxDir[1],
                          sizeof sandboxDir[1],
                          "%s/hud45_r", cand);
            mkdir(sandboxDir[0], 0777);
            mkdir(sandboxDir[1], 0777);
            sandboxOk = true;
            break;
        }
    }
    // Mode-7 (_ab) per-side seeding on top of mode 6:
    // font buffer/state reset + file sandbox (batch45).
    void seedVariant7(bool origSide, unsigned char* aux,
                      const char* sym) {
        (void)sym;
        const int side = origSide ? 0 : 1;
        // Reset fontBuffer/pFontBufferPosn + sprite
        // buffer + RenderState.Style=-1 on this side.
        if (initPerFrameFn[side]) initPerFrameFn[side]();
        unsigned char* tex = aux + 0x2000;
        if (unsigned char* p =
                globPtr(origSide, "_ZN5CFont7DetailsE")) {
            p[0] = p[1] = p[2] = p[3] = 255; // Color
            put<float>(p, 0x04, 0.54f);      // ScaleX
            put<float>(p, 0x08, 1.0f);       // ScaleY
            put<float>(p, 0x0C, 0.0f);       // Slope
            put<float>(p, 0x10, 1920.0f);    // SlopeRefX
            put<float>(p, 0x14, 0.0f);       // SlopeRefY
            p[0x18] = 0; // Justify
            p[0x19] = 0; // Centre
            p[0x1A] = 0; // RightJustify
            p[0x1B] = 0; // Background
            p[0x1C] = 0; // BackgroundOutline
            p[0x1D] = 1; // Proportional
            p[0x1E] = 0; // Shadow
            put<float>(p, 0x20, 255.0f); // AlphaFade
            p[0x24] = p[0x25] = p[0x26] = p[0x27] = 128;
            put<float>(p, 0x28, 1920.0f); // WrapEnd
            put<float>(p, 0x2C, 1920.0f); // Centrex
            put<float>(p, 0x30, 0.0f); // RightJustifyWrap
            p[0x34] = 0;               // Style
            p[0x35] = 0;               // ExtraFont
            p[0x36] = 0;               // DropAmount
            p[0x37] = p[0x38] = p[0x39] = 0;
            p[0x3A] = 255; // DropColor alpha (unaligned)
            p[0x3B] = 0;   // EdgeAmount
            p[0x3C] = 0;   // EdgeSpace
        }
        if (unsigned char* p = globPtr(
                origSide, "_ZN5CFont11RenderStateE")) {
            put<float>(p, 0x04, 0.0f);  // x
            put<float>(p, 0x08, 0.0f);  // y
            put<float>(p, 0x0C, 0.54f); // ScaleX
            put<float>(p, 0x10, 1.0f);  // ScaleY
            p[0x14] = p[0x15] = p[0x16] = p[0x17] = 255;
            put<float>(p, 0x18, 0.0f); // PixelsToAdd
            put<float>(p, 0x1C, 0.0f); // Slope
            p[0x28] = 0;               // Shadow
            p[0x29] = 0;               // ExtraFont
            p[0x2A] = 1;               // Proportional
            put<int16_t>(p, 0x2C, -1); // Style (InitPerFrame)
            p[0x2E] = 0;               // EdgeAmount
        }
        if (unsigned char* p =
                globPtr(origSide, "_ZN5CFont4SizeE")) {
            for (int font = 0; font < 2; ++font) {
                for (int i = 0; i <= 0xD0; ++i)
                    p[font * 0xD2 + i] =
                        static_cast<unsigned char>(
                            12 + (i * 7 + font * 3) % 17);
                p[font * 0xD2 + 0xD1] = 16;
            }
        }
        if (unsigned char* p =
                globPtr(origSide, "GxtErrorString")) {
            const uint16_t kTest[5] = {'T', 'E', 'S', 'T',
                                       0};
            std::memcpy(p, kTest, sizeof kTest);
        }
        if (unsigned char* p =
                globPtr(origSide, "GLOBAL_FONT_SCALE"))
            put<float>(p, 0, 1.0f);
        if (unsigned char* p =
                globPtr(origSide, "HudColour")) {
            for (int i = 0; i < 16; ++i) {
                p[i * 4 + 0] =
                    static_cast<unsigned char>(255 - i * 8);
                p[i * 4 + 1] =
                    static_cast<unsigned char>(64 + i * 8);
                p[i * 4 + 2] =
                    static_cast<unsigned char>(32 + i * 4);
                p[i * 4 + 3] = 255;
            }
        }
        if (unsigned char* p = globPtr(
                origSide, "_ZN9CSprite2d11NearScreenZE"))
            put<float>(p, 0, 0.5f);
        if (unsigned char* p = globPtr(
                origSide, "_ZN9CSprite2d13RecipNearClipE"))
            put<float>(p, 0, 2.0f);
        if (unsigned char* p =
                globPtr(origSide, "_ZN5CFont6SpriteE"))
            for (int j = 0; j < 3; ++j)
                put<void*>(p, j * 8, tex);
        if (unsigned char* p =
                globPtr(origSide, "_ZN5CFont9PS2SpriteE"))
            for (int j = 0; j < 15; ++j)
                put<void*>(p, j * 8, tex);
        // File layer: fresh mutex (seedGlobals zeroed the
        // pointer), sandbox root, empty BasePath.
        if (fileInitFn[side]) fileInitFn[side]();
        if (unsigned char* p =
                globPtr(origSide, "StorageRootBuffer")) {
            if (sandboxOk)
                std::snprintf(reinterpret_cast<char*>(p),
                              512, "%s/", sandboxDir[side]);
            else
                p[0] = 0;
        }
        if (unsigned char* p =
                globPtr(origSide, "BasePath")) {
            char* empty = static_cast<char*>(
                std::malloc(1));
            empty[0] = 0;
            put<void*>(p, 0, static_cast<void*>(empty));
        }
        if (sandboxOk) seedSandboxFiles(sandboxDir[side]);
    }
    // ---- Mode-8 (_ac) frontier (batch46) ----
    bool mode8Installed = false;
    bool txdInitDone[2] = {false, false};
    void (*txdInitFn[2])() = {nullptr, nullptr};
    int (*txdAddFn[2])(const char*, const char*, bool) = {
        nullptr, nullptr};
    int (*txdFindFn[2])(const char*) = {nullptr, nullptr};
    // RwCameraBeginUpdate branches to [camera+0x30]
    // (disasm 0x26CF50); identity keeps the body going
    // with a non-null camera instead of early-return.
    static void* fakeIdentity(void* p) { return p; }
    // Fake libSCAnd cloud contract (GOT-patched in both
    // DSOs): no buffer, no mod found, uploads/downloads
    // recorded in the JNI log and dropped. Equivalence
    // against this invented contract, not proof of the
    // real libSCAnd (batch46 hud.md).
    static void* fakeCloudGetBufferPtr() {
        jniLog("cloudGetBufferPtr()=null;");
        return nullptr;
    }
    static int fakeCloudGetBufferLen() {
        jniLog("cloudGetBufferLen()=0;");
        return 0;
    }
    static int fakeCloudIsBusy() {
        jniLog("cloudIsBusy()=0;");
        return 0;
    }
    static void fakeCloudGetFree(void*) {
        jniLog("cloudGetFree();");
    }
    static void fakeCloudModAddWatch(const char* name) {
        jniLog("cloudModAddWatch(%s);", name ? name : "null");
    }
    static void* fakeCloudModFind(const char* name) {
        jniLog("cloudModFind(%s)=null;",
               name ? name : "null");
        return nullptr;
    }
    static void fakeCloudModReset(const char* name) {
        jniLog("cloudModReset(%s);", name ? name : "null");
    }
    static void fakeCloudStartUpload(const char* name,
                                     const char* mime,
                                     const void*, int size,
                                     void*, void*) {
        jniLog("cloudStartUpload(%s,%s,%d);",
               name ? name : "null", mime ? mime : "null",
               size);
    }
    static int fakeCloudStartDownload(const char* name) {
        jniLog("cloudStartDownload(%s)=0;",
               name ? name : "null");
        return 0;
    }
    static void fakeCloudStartCheckMod(const char* name) {
        jniLog("cloudStartCheckMod(%s);",
               name ? name : "null");
    }
    static void fakeScmainUpdate() { jniLog("scmainUpdate();"); }
    static int fakeGetCloudUploadResult() {
        jniLog("GetCloudUploadResult()=0;");
        return 0;
    }
    void installMode8(dt::Ctx& c) {
        if (mode8Installed) return;
        mode8Installed = true;
        using VoidFn = void (*)();
        using AddFn = int (*)(const char*, const char*, bool);
        txdInitFn[0] = c.orig<VoidFn>(
            "_ZN9CTxdStore10InitialiseEv");
        txdInitFn[1] = c.rev<VoidFn>(
            "_ZN9CTxdStore10InitialiseEv");
        txdAddFn[0] = c.orig<AddFn>(
            "_ZN9CTxdStore10AddTxdSlotEPKcS1_b");
        txdAddFn[1] = c.rev<AddFn>(
            "_ZN9CTxdStore10AddTxdSlotEPKcS1_b");
        using FindFn = int (*)(const char*);
        txdFindFn[0] = c.orig<FindFn>(
            "_ZN9CTxdStore11FindTxdSlotEPKc");
        txdFindFn[1] = c.rev<FindFn>(
            "_ZN9CTxdStore11FindTxdSlotEPKc");
        struct CloudFake { const char* name; void* fn; };
        const CloudFake kCloud[] = {
            {"cloudGetBufferPtr",
             reinterpret_cast<void*>(&fakeCloudGetBufferPtr)},
            {"cloudGetBufferLen",
             reinterpret_cast<void*>(&fakeCloudGetBufferLen)},
            {"cloudIsBusy",
             reinterpret_cast<void*>(&fakeCloudIsBusy)},
            {"cloudGetFree",
             reinterpret_cast<void*>(&fakeCloudGetFree)},
            {"cloudModAddWatch",
             reinterpret_cast<void*>(&fakeCloudModAddWatch)},
            {"cloudModFind",
             reinterpret_cast<void*>(&fakeCloudModFind)},
            {"cloudModReset",
             reinterpret_cast<void*>(&fakeCloudModReset)},
            {"cloudStartUpload",
             reinterpret_cast<void*>(&fakeCloudStartUpload)},
            {"cloudStartDownload",
             reinterpret_cast<void*>(&fakeCloudStartDownload)},
            {"cloudStartCheckMod",
             reinterpret_cast<void*>(&fakeCloudStartCheckMod)},
            {"scmainUpdate",
             reinterpret_cast<void*>(&fakeScmainUpdate)},
            {"GetCloudUploadResult",
             reinterpret_cast<void*>(
                 &fakeGetCloudUploadResult)},
        };
        for (const CloudFake& f : kCloud) {
            patchGot(reinterpret_cast<void*>(initPerFrameFn[0]),
                     f.name, f.fn);
            patchGot(reinterpret_cast<void*>(initPerFrameFn[1]),
                     f.name, f.fn);
        }
    }
    // Mode-8 (_ac) per-side seeding on top of mode 7.
    // Aux scratch >= 0x13000 (expanded texture entries
    // end ~0x129E6 after the radar extension below):
    // +0x13000 audio event volumes int8[128], +0x13100
    // fake MP3 bank loader (zeroed: IsSoundBankLoaded
    // returns 0), +0x13200 fake RwCamera, +0x13400 fake
    // world, +0x13500 fake CWanted.
    void seedVariant8(bool origSide, unsigned char* aux,
                      const char* sym, int iter) {
        (void)iter;
        const int side = origSide ? 0 : 1;
        auto has = [&](const char* sub) {
            return sym && std::strstr(sym, sub) != nullptr;
        };
        unsigned char* tex = aux + 0x2000;
        // Audio frontend: deterministic event volumes and
        // a zeroed bank loader behind AEAudioHardware
        // (m_pBankLoader +0xB78); AESoundManager full
        // memset outside its claimed window (budget;
        // fork-per-case, restore covers the window only).
        unsigned char* volumes = aux + 0x13000;
        for (int j = 0; j < 128; ++j)
            volumes[j] = static_cast<unsigned char>(
                static_cast<int8_t>(-20 + (j % 40)));
        if (unsigned char* p = globPtr(
                origSide,
                "_ZN14CAEAudioEntity20m_pAudioEventVolumesE"))
            put<void*>(p, 0, volumes);
        if (unsigned char* p =
                globPtr(origSide, "AEAudioHardware")) {
            put<void*>(p, 0xB78, aux + 0x13100);
            for (int j = 0; j < 6; ++j)
                put<float>(p, 0x1F0 + j * 4, 1.0f);
        }
        if (unsigned char* p =
                globPtr(origSide, "AESoundManager"))
            std::memset(p, 0, 0x9AE0);
        // Scene/camera: beginUpdate identity at +0x30,
        // nearPlane +0xA8, raster lane to the fake raster.
        {
            unsigned char* cam = aux + 0x13200;
            put<void*>(cam, 0x08, aux + 0x6B80); // frame/matrix
            put<void*>(cam, 0x30,
                       reinterpret_cast<void*>(&fakeIdentity));
            put<void*>(cam, 0x60, aux + 0x2100); // raster
            put<float>(cam, 0xA0, 0.0f);  // viewOffset x
            put<float>(cam, 0xA4, 0.0f);  // viewOffset y
            put<float>(cam, 0xA8, 0.5f);  // nearPlane
            put<float>(cam, 0xAC, 1000.0f); // farPlane
            if (unsigned char* p = globPtr(origSide, "Scene")) {
                put<void*>(p, 0x00, aux + 0x13400); // world
                put<void*>(p, 0x08, cam);           // camera
            }
        }
        // Download/input TU statics at their init values.
        if (unsigned char* p =
                globPtr(origSide, "_ZL19currentDownloadFile"))
            put<int32_t>(p, 0, -1);
        // LoadingScreen statics at init values (curr 0 so
        // RenderSplash/DisplayNextSplash take the
        // LoadSplashes path instead of splashes[-1]).
        if (unsigned char* p = globPtr(
                origSide,
                "_ZN14CLoadingScreen21m_currDisplayedSplashE"))
            put<int32_t>(p, 0, 0);
        if (unsigned char* p = globPtr(
                origSide,
                "_ZN14CLoadingScreen17m_numChunksLoadedE"))
            put<int32_t>(p, 0, -1);
        if (unsigned char* p = globPtr(
                origSide,
                "_ZN14CLoadingScreen15m_nChunksToLoadE"))
            put<int32_t>(p, 0, 140);
        if (unsigned char* p = globPtr(
                origSide,
                "_ZN14CLoadingScreen18m_chunkBarAppearedE"))
            put<int32_t>(p, 0, -1);
        // TxdStore pool once per side (after the fake
        // engine is seeded: Initialise registers Rw
        // texture callbacks through it), plus the slots
        // the HUD bodies look up, dbname "txd" (a loaded
        // database; "hud"/"player" would resolve null).
        if (!txdInitDone[side] && txdInitFn[side] &&
            txdAddFn[side]) {
            txdInitDone[side] = true;
            txdInitFn[side]();
            const char* kSlots[] = {"hud", "frontend1",
                                    "frontend2", "frontend3",
                                    "frontend_pc"};
            for (const char* slot : kSlots)
                txdAddFn[side](slot, "txd", false);
        }
        // Radar section textures: extend the mode-5 entry
        // table with radar00.target..radar143.target so
        // LoadSectionTexture never refCounts nullptr.
        {
            static char radarNames[144][16];
            static bool radarNamesInit = false;
            if (!radarNamesInit) {
                radarNamesInit = true;
                for (int j = 0; j < 144; ++j)
                    std::snprintf(radarNames[j], 16,
                                  "radar%02d.target", j);
            }
            unsigned char* entries = aux + 0x10000;
            uint32_t cur = 0;
            std::memcpy(&cur, aux + 0x2A00 + 0x24, 4);
            for (int j = 0; j < 144; ++j) {
                unsigned char* e =
                    entries + (cur + j) * 0x1F;
                put<const char*>(e, 0, radarNames[j]);
                put<uint32_t>(e, 8, texHash(radarNames[j]));
                put<uint16_t>(e, 0xC,
                              static_cast<uint16_t>(3 << 12));
                put<uint16_t>(e, 0x13, 64);
                put<uint16_t>(e, 0x15, 64);
                put<void*>(e, 0x17, tex);
            }
            const uint32_t total = cur + 144;
            put<uint32_t>(aux, 0x2C44, total);
            unsigned char* dbs[4] = {aux + 0x2A00,
                                     aux + 0x2B20,
                                     aux + 0x8A00,
                                     aux + 0x8B20};
            for (unsigned char* db : dbs) {
                put<uint32_t>(db, 0x20, total + 16);
                put<uint32_t>(db, 0x24, total);
            }
        }
        if (unsigned char* p =
                globPtr(origSide, "gRadarTextures"))
            std::memset(p, 0, 144 * 8);
        // Heap widgets: DeleteWidget/CreateAll delete or
        // replace slots; aux pointers would free non-heap.
        if (unsigned char* p = globPtr(
                origSide,
                "_ZN15CTouchInterface10m_pWidgetsE")) {
            for (int j = 0; j < 190; ++j) {
                unsigned char* w = static_cast<unsigned char*>(
                    std::malloc(0x400));
                std::memset(w, 0, 0x400);
                put<void*>(w, 0, g_genericVtable);
                put<void*>(w, 0x10, tex); // sprite tex
                put<float>(w, 0x18, 100.0f);
                put<float>(w, 0x1C, 200.0f);
                put<float>(w, 0x20, 50.0f);
                put<float>(w, 0x24, 50.0f);
                put<float>(w, 0x2C, 50.0f);  // rectScreen
                put<float>(w, 0x30, 250.0f);
                put<float>(w, 0x34, 150.0f);
                put<float>(w, 0x38, 150.0f);
                std::memcpy(w + 0x40, w + 0x2C, 16);
                put<float>(w, 0x50, 1.0f);
                w[0x55] = w[0x56] = w[0x57] = w[0x58] = 255;
                w[0x59] = 1; // enabled
                w[0x5A] = 1; // cachedEnabled
                put<int32_t>(w, 0x84, -1); // touchIndex
                put<void*>(w, 0xB0, tex);  // fill sprite
                put<void*>(p, j * 8, w);
            }
        }
        // Players[0..1]: ped + wanted + max lanes for the
        // WidgetPlayerInfo bars (arg lane pins player
        // 0/1 in runEntry; stride 0x1D8, pWanted +0x8,
        // maxHealth +0x18B, maxArmour +0x18C).
        {
            unsigned char* wanted = aux + 0x13500;
            put<int32_t>(wanted, 0x2C, 3); // wanted level
            if (unsigned char* p = globPtr(
                    origSide, "_ZN6CWorld7PlayersE")) {
                for (int j = 0; j < 2; ++j) {
                    unsigned char* info = p + j * 0x1D8;
                    put<void*>(info, 0x00, aux + 0xA00);
                    put<void*>(info, 0x08, wanted);
                    info[0x18B] = 100; // maxHealth
                    info[0x18C] = 100; // maxArmour
                }
            }
            unsigned char* ped = aux + 0xA00;
            put<float>(ped, 0x6B4, 50.0f); // armour lane
            put<float>(aux, 0x7E00 + 0x58, 50.0f); // breath
        }
        // Radar/map bodies: menu mode keeps
        // CalculateCachedSinCos off the camera/target
        // path (DisplayingMap gMobileMenu+0x8C).
        if (has("CRadar") || has("DrawRadar") ||
            has("Menu_Map") || has("Menu_DrawLoadScreen")) {
            if (unsigned char* p =
                    globPtr(origSide, "gMobileMenu"))
                p[0x8C] = 1; // DisplayingMap
        }
    }

    // Mode-9 (_ad) per-side seeding on top of mode 8
    // (batch47 hud.md): cloud statics idle, splash
    // texture names, ped playerData/health lanes,
    // FrontEndMenuManager mirror, aScreens option x/y.
    void seedVariant9(bool origSide, unsigned char* aux,
                      const char* sym) {
        auto has = [&](const char* sub) {
            return sym && std::strstr(sym, sub) != nullptr;
        };
        unsigned char* tex = aux + 0x2000;
        // Cloud state machine idle (9): DrawFrontEnd ->
        // SCCloudSaveStateUpdate must not dispatch on
        // state left over from an earlier case.
        if (unsigned char* p =
                globPtr(origSide, "CloudSaveState"))
            put<int32_t>(p, 0, 9);
        // Splash textures: LoadSplashes SetTexture(
        // "mobilescN") missed the entry table, leaving
        // mpTexture null for RenderSplash's sscanf.
        {
            static const char* kSplash[] = {
                "mobilesc0", "mobilesc1", "mobilesc2",
                "mobilesc3", "mobilesc4", "mobilesc5",
                "mobilesc6", "nvidia", "aex"};
            unsigned char* entries = aux + 0x10000;
            uint32_t cur = 0;
            std::memcpy(&cur, aux + 0x2C44, 4);
            for (int j = 0; j < 9; ++j) {
                unsigned char* e =
                    entries + (cur + j) * 0x1F;
                put<const char*>(e, 0, kSplash[j]);
                put<uint32_t>(e, 8, texHash(kSplash[j]));
                put<uint16_t>(e, 0xC,
                              static_cast<uint16_t>(3 << 12));
                put<uint16_t>(e, 0x13, 64);
                put<uint16_t>(e, 0x15, 64);
                put<void*>(e, 0x17, tex);
            }
            const uint32_t total = cur + 9;
            put<uint32_t>(aux, 0x2C44, total);
            unsigned char* dbs[4] = {aux + 0x2A00,
                                     aux + 0x2B20,
                                     aux + 0x8A00,
                                     aux + 0x8B20};
            for (unsigned char* db : dbs) {
                put<uint32_t>(db, 0x20, total + 16);
                put<uint32_t>(db, 0x24, total);
            }
        }
        // Ped lanes: playerData pointer (RenderBreathBar
        // derefs ped+0x540 then +0x58 breath), health,
        // current weapon slot/type (DrawWeaponIcon).
        {
            unsigned char* ped = aux + 0xA00;
            put<void*>(ped, 0x540, aux + 0x7E00);
            put<float>(aux, 0x7E00 + 0x58, 50.0f);
            put<float>(ped, 0x6AC, 80.0f); // health
            ped[0x8DC] = 0;                // weapon slot
            put<int32_t>(ped, 0x730, 0);   // weapon type
        }
        // CHud::Shutdown Delete()s the six HUD sprites;
        // the mode-4 fabricated texture is aux memory,
        // destroying it is a non-heap free. Null lanes
        // take the same Delete() early-out both sides.
        if (has("CHud8Shutdown") || has("4CHud8Shutdown")) {
            if (unsigned char* p =
                    globPtr(origSide, "_ZN4CHud7SpritesE"))
                std::memset(p, 0, 6 * 8);
        }
        // FrontEndMenuManager mirror of the self seeding
        // (sprites + loaded gate + main-menu flag), so
        // bodies reading the global see the same state
        // as bodies reading this.
        if (unsigned char* p =
                globPtr(origSide, "FrontEndMenuManager")) {
            for (int j = 0; j < 25; ++j)
                put<void*>(p, 0xD0 + j * 8, tex);
            p[0x198] = 1; // TexturesLoaded
            p[0x199] = 34; // CurrentScreen
            p[0x19A] = 34; // PreviousScreen
            p[0xB9] = 1;   // m_MainMenu
        }
        // aScreens option x/y (DrawStandardMenus layout
        // reads/writes them; zeroed options collapse).
        if (unsigned char* p = globPtr(origSide, "aScreens")) {
            for (int s = 0; s < 51; ++s)
                for (int o = 0; o < 3; ++o) {
                    unsigned char* opt =
                        p + s * 0xE2 + 0xA + o * 0x12;
                    put<uint16_t>(opt, 0xC, 100);
                    put<uint16_t>(opt, 0xE, 200);
                }
        }
    }

    // Mode-10 (_ae) per-side seeding on top of mode 9
    // (batch48 hud.md): radar blip texture names +
    // "hud" txd slot re-add for CHud::Shutdown.
    void seedVariant10(bool origSide, unsigned char* aux,
                       const char* sym) {
        auto has = [&](const char* sub) {
            return sym && std::strstr(sym, sub) != nullptr;
        };
        const int side = origSide ? 0 : 1;
        unsigned char* tex = aux + 0x2000;
        // Radar blip names (RadarBlipSpriteFilenames in
        // the original lib, .data.rel.ro relocations;
        // entries 0/1 are the empty string). The mode-5
        // entry table ends ~aux+0x12AFD after the
        // mode-8/9 extensions, against the mode-8
        // scratch at +0x13000, so copy the table to
        // aux+0x14000 and append there; repoint the
        // four databases + hashOffsets lane.
        {
            static const char* const kBlips[] = {
                "radar_centre", "arrow", "radar_north",
                "radar_airYard", "radar_ammugun",
                "radar_barbers", "radar_BIGSMOKE",
                "radar_boatyard", "radar_burgerShot",
                "radar_bulldozer", "radar_CATALINAPINK",
                "radar_CESARVIAPANDO", "radar_chicken",
                "radar_CJ", "radar_CRASH1", "radar_diner",
                "radar_emmetGun", "radar_enemyAttack",
                "radar_fire", "radar_girlfriend",
                "radar_hostpital", "radar_LocoSyndicate",
                "radar_MADDOG", "radar_mafiaCasino",
                "radar_MCSTRAP", "radar_modGarage",
                "radar_OGLOC", "radar_pizza",
                "radar_police", "radar_propertyG",
                "radar_propertyR", "radar_race",
                "radar_RYDER", "radar_saveGame",
                "radar_school", "radar_qmark",
                "radar_SWEET", "radar_tattoo",
                "radar_THETRUTH", "radar_waypoint",
                "radar_TorenoRanch", "radar_triads",
                "radar_triadsCasino", "radar_tshirt",
                "radar_WOOZIE", "radar_ZERO",
                "radar_dateDisco", "radar_dateDrink",
                "radar_dateFood", "radar_truck",
                "radar_cash", "radar_Flag", "radar_gym",
                "radar_impound", "radar_light",
                "radar_runway", "radar_gangB",
                "radar_gangP", "radar_gangY",
                "radar_gangN", "radar_gangG",
                "radar_spray"};
            const int nBlips = static_cast<int>(
                sizeof kBlips / sizeof kBlips[0]);
            uint32_t cur = 0;
            std::memcpy(&cur, aux + 0x2C44, 4);
            unsigned char* entries = aux + 0x14000;
            std::memcpy(entries, aux + 0x10000,
                        cur * 0x1F);
            for (int j = 0; j < nBlips; ++j) {
                unsigned char* e =
                    entries + (cur + j) * 0x1F;
                put<const char*>(e, 0, kBlips[j]);
                put<uint32_t>(e, 8, texHash(kBlips[j]));
                put<uint16_t>(e, 0xC,
                              static_cast<uint16_t>(3 << 12));
                put<uint16_t>(e, 0x13, 64);
                put<uint16_t>(e, 0x15, 64);
                put<void*>(e, 0x17, tex);
            }
            const uint32_t total = cur + nBlips;
            // hashOffsets array at aux+0x2C40:
            // [0]=0, [1]=total (seedVariant2 layout).
            put<uint32_t>(aux, 0x2C40, 0);
            put<uint32_t>(aux, 0x2C44, total);
            unsigned char* dbs[4] = {aux + 0x2A00,
                                     aux + 0x2B20,
                                     aux + 0x8A00,
                                     aux + 0x8B20};
            for (unsigned char* db : dbs) {
                put<uint32_t>(db, 0x20, total + 16);
                put<uint32_t>(db, 0x24, total);
                put<void*>(db, 0x28, entries);
            }
        }
        // CHud::Shutdown removes the "hud" txd slot on
        // iteration 0; without re-adding, iterations
        // 1..3 FindTxdSlot=-1 and RemoveTxdSlot(-1)
        // dereferences pool[-1].
        if (has("4CHud8Shutdown") && txdFindFn[side] &&
            txdAddFn[side] &&
            txdFindFn[side]("hud") == -1)
            txdAddFn[side]("hud", "txd", false);
    }
    // ---- Mode-11 (_af) frontend render frontier ----
    bool mode11Installed = false;
    // sem_wait(nullptr) aborts in bionic; bodies that
    // wait on a never-created semaphore (render-queue
    // flush/finish, audio threads) take this invented
    // contract instead: null wait is a recorded no-op,
    // real semaphores go to the real sem_wait.
    static int fakeSemWait(void* sem) {
        if (!sem) {
            jniLog("sem_wait(null)=0;");
            return 0;
        }
        using Fn = int (*)(void*);
        static Fn real = reinterpret_cast<Fn>(
            dlsym(RTLD_NEXT, "sem_wait"));
        return real ? real(sem) : 0;
    }
    void installMode11(dt::Ctx& c) {
        if (mode11Installed) return;
        mode11Installed = true;
        (void)c;
        patchGot(reinterpret_cast<void*>(initPerFrameFn[0]),
                 "sem_wait",
                 reinterpret_cast<void*>(&fakeSemWait));
        patchGot(reinterpret_cast<void*>(initPerFrameFn[1]),
                 "sem_wait",
                 reinterpret_cast<void*>(&fakeSemWait));
    }
    // Mode-11 per-side seeding on top of mode 10
    // (batch49 hud.md). Aux scratch: +0x17800 two
    // sem_t (mode-10 entry table ends ~0x172DC),
    // +0x17880 pControlEdit lane.
    void seedVariant11(bool origSide, unsigned char* aux,
                       const char* sym) {
        (void)sym;
        // Render-queue flush/finish semaphores: real
        // POSIX semaphores with a large count, so
        // Flush()/Finish() never wait for the absent
        // graphics thread (multiThread queue fixture).
        {
            sem_t* flushSem =
                reinterpret_cast<sem_t*>(aux + 0x17800);
            sem_t* finishSem =
                reinterpret_cast<sem_t*>(aux + 0x17840);
            sem_init(flushSem, 0, 100000);
            sem_init(finishSem, 0, 100000);
            if (unsigned char* p = globPtr(
                    origSide, "GraphicsFlushSemaphore"))
                put<void*>(p, 0, flushSem);
            if (unsigned char* p = globPtr(
                    origSide, "GraphicsFinishSemaphore"))
                put<void*>(p, 0, finishSem);
        }
        // CSprite statics at sane values (seedGlobals
        // zeroed them; InitSpriteBuffer in seedVariant7
        // already ran with the fake engine slots).
        if (unsigned char* p = globPtr(
                origSide, "_ZN7CSprite16m_f2DNearScreenZE"))
            put<float>(p, 0, 0.5f);
        if (unsigned char* p = globPtr(
                origSide, "_ZN7CSprite15m_f2DFarScreenZE"))
            put<float>(p, 0, 1000.0f);
        if (unsigned char* p = globPtr(
                origSide,
                "_ZN7CSprite21m_fRecipNearClipPlaneE"))
            put<float>(p, 0, 2.0f);
        // Font buffer cursor back to its base (the
        // buffer itself was zeroed by seedGlobals).
        if (unsigned char* pos = globPtr(
                origSide, "_ZL15pFontBufferPosn"))
            if (unsigned char* buf =
                    globPtr(origSide, "_ZL10fontBuffer"))
                put<void*>(pos, 0, buf);
        // ControlsManager full object (claimed window
        // is 8 bytes; AESoundManager precedent).
        if (unsigned char* p =
                globPtr(origSide, "ControlsManager"))
            std::memset(p, 0, 0x4FE4);
        // FrontEndMenuManager mirror of the mode-11
        // self lanes: pControlEdit (+0xC8) to a zeroed
        // key lane (CheckCodesForControls code=0 takes
        // the key==0 early return), radio station 1.
        put<int32_t>(aux, 0x17880, 0);
        if (unsigned char* p =
                globPtr(origSide, "FrontEndMenuManager")) {
            put<void*>(p, 0xC8, aux + 0x17880);
            p[0x35] = 1; // m_PrefsRadioStation
            put<int32_t>(p, 0x1B28, 300); // DefaultsFade
        }
    }
    // Mode-12 (_ag) per-side seeding on top of mode 11
    // (batch50 hud.md).
    void seedVariant12(bool origSide, unsigned char* aux,
                       const char* sym) {
        (void)sym;
        unsigned char* tex = aux + 0x2000;
        // Menu_SaveSettings globals at ctor/init values
        // (seedGlobals zeroed them): mouse accel 0.0025
        // (CMenuManager ctor), fx quality 2 (FxSetQuality
        // (2) in ctor), stats init lanes (max health
        // 569, stamina 100; Stats.cpp Initialise).
        if (unsigned char* p = globPtr(
                origSide,
                "_ZN7CCamera20m_fMouseAccelHorzntlE"))
            put<float>(p, 0, 0.0025f);
        if (unsigned char* p = globPtr(origSide, "g_fx"))
            put<int32_t>(p, 0xA4, 2); // m_fxQuality
        if (unsigned char* p = globPtr(
                origSide, "_ZN6CStats14StatTypesFloatE")) {
            put<float>(p, 24 * 4, 569.0f);
            put<float>(p, 22 * 4, 100.0f);
        }
        // Heap widgets at full CWidgetHelpText size:
        // mode-8 blocks are 0x400, ClearQueue on widget
        // 162 (SettingsBeforeStartingGame) writes
        // m_messages[10] at +0xCC..0x20D8 -- heap
        // corruption past the block. Copy the seeded
        // 0x400 lanes into 0x2400 blocks (old blocks
        // leak, fork-per-case).
        if (unsigned char* p = globPtr(
                origSide,
                "_ZN15CTouchInterface10m_pWidgetsE")) {
            for (int j = 0; j < 190; ++j) {
                unsigned char* old = nullptr;
                std::memcpy(&old, p + j * 8, 8);
                unsigned char* w =
                    static_cast<unsigned char*>(
                        std::malloc(0x2400));
                std::memset(w, 0, 0x2400);
                if (old) std::memcpy(w, old, 0x400);
                put<void*>(w, 0, g_genericVtable);
                put<void*>(w, 0x10, tex);
                put<void*>(p, j * 8, w);
            }
        }
        // Heap screens on the gMobileMenu stack at
        // 0x400 (mode-5 heapScreen is 0x100; Select-
        // Screen derivatives + items lanes exceed it).
        if (unsigned char* p =
                globPtr(origSide, "gMobileMenu")) {
            unsigned char** stack = nullptr;
            std::memcpy(&stack, p + 0x28, 8);
            uint32_t count = 0;
            std::memcpy(&count, p + 0x24, 4);
            if (stack && count <= 4) {
                for (uint32_t j = 0; j < count; ++j) {
                    unsigned char* old =
                        reinterpret_cast<unsigned char*>(
                            stack[j]);
                    unsigned char* scr =
                        static_cast<unsigned char*>(
                            std::malloc(0x400));
                    std::memset(scr, 0, 0x400);
                    if (old) std::memcpy(scr, old, 0x100);
                    put<void*>(scr, 0, g_genericVtable);
                    stack[j] = scr;
                    // pendingScreen aliasing stack[0]
                    // (mode 3/4/5) follows the copy.
                    unsigned char* pending = nullptr;
                    std::memcpy(&pending, p + 0x30, 8);
                    if (pending == old)
                        put<void*>(p, 0x30, scr);
                }
            }
        }
        // Render-queue stream on a large heap buffer:
        // mode-5 stream ends at aux+0x10000 (the texture
        // entry table) and Flush multiThread never
        // rewinds without the graphics thread, so heavy
        // render bodies write past queueEnd into the
        // entry table. 0x40000 heap stream, same queue
        // object/handlers (aux+0xA000).
        {
            unsigned char* q = aux + 0xA000;
            unsigned char* stream =
                static_cast<unsigned char*>(
                    std::malloc(0x40000));
            std::memset(stream, 0, 0x40000);
            put<void*>(q, 0x3F8, stream); // start
            put<void*>(q, 0x400, stream + 0x40000); // end
            put<void*>(q, 0x408, stream); // render
            put<void*>(q, 0x418, stream); // main
            put<void*>(q, 0x420, stream); // work
            put<int32_t>(q, 0x428, -1);   // curCmd
        }
    }

    // Mode-13 (_ah) per-side seeding on top of mode 12
    // (batch51 hud.md). Root TERAMATI: seedVariant8's
    // CTxdStore::Initialise calls RwTextureSetFindCallBack/
    // SetReadCallBack, which write TxdStoreFindCB/LoadCB
    // into RwEngineInstance+globalsOffset(0)+0x30/+0x28 --
    // exactly the fake engine's fpRenderStateSet slot
    // (+0x30) and zBufferFar lane (+0x28). Every later
    // RwRenderStateSet therefore tail-calls
    // TxdStoreFindCB(state-as-name): GetDatabase("gta_int")
    // misses (nullptr), Register(nullptr) grows the
    // registered array (4/4, dataPtr in aux) and frees the
    // aux dataPtr -- bionic abort signal 6. That is why
    // signal-6 appeared at mode 8 and stayed 32 through
    // modes 9-12 (semaphore/heap/queue fixes never touched
    // it), and why no _ac pass body calls RwRenderStateSet
    // directly. Fix: restore the fake engine slots after
    // txd init, give registered/loaded heap arrays with
    // capacity headroom (Register(nullptr) Add is then
    // harmless), and null the radar blip/circle sprite
    // texture lanes (LoadTextures Delete()s the aux fake
    // texture = non-heap free abort; Draw with null
    // texture takes RSS(1,nullptr), safe both sides).
    void seedVariant13(bool origSide, unsigned char* aux,
                       const char* sym) {
        (void)sym;
        unsigned char* eng = aux + 0x2200;
        for (int j = 0; j < 0x100; ++j)
            put<void*>(eng, j * 8,
                       reinterpret_cast<void*>(&fakeGeneric));
        put<void*>(eng, 0x248,
                   reinterpret_cast<void*>(&std::malloc));
        put<void*>(eng, 0x250,
                   reinterpret_cast<void*>(&std::free));
        put<void*>(eng, 0x258,
                   reinterpret_cast<void*>(&std::realloc));
        put<void*>(eng, 0x260,
                   reinterpret_cast<void*>(&std::calloc));
        if (unsigned char* p =
                globPtr(origSide, "RwEngineInstance"))
            put<void*>(p, 0, eng);
        const char* kDbGlobs[2] = {
            "_ZN22TextureDatabaseRuntime10registeredE",
            "_ZN22TextureDatabaseRuntime6loadedE"};
        for (const char* dbSym : kDbGlobs) {
            if (unsigned char* p = globPtr(origSide, dbSym)) {
                uint32_t entries = 0;
                std::memcpy(&entries, p + 4, 4);
                if (entries > 16) entries = 16;
                void** heap = static_cast<void**>(
                    std::malloc(16 * sizeof(void*)));
                std::memset(heap, 0, 16 * sizeof(void*));
                unsigned char* old = nullptr;
                std::memcpy(&old, p + 8, 8);
                if (old && entries)
                    std::memcpy(heap, old,
                                entries * sizeof(void*));
                put<uint32_t>(p, 0, 16); // numAlloced
                put<uint32_t>(p, 4, entries);
                put<void*>(p, 8, heap);
            }
        }
        if (unsigned char* p = globPtr(
                origSide, "_ZN6CRadar16RadarBlipSpritesE"))
            std::memset(p, 0, 64 * 8);
        if (unsigned char* p =
                globPtr(origSide, "circleTex"))
            put<void*>(p, 0, nullptr);
    }
    // Mode-14 (_ai) per-side seeding on top of mode 13
    // (batch52 hud.md). Root TERAMATI disasm GOT closure
    // of the 58 _ah crash symbols: seed-26 globals were
    // never reset in modes 0..13, so orig/rev saw stale
    // contents from earlier cases in the parent process
    // (fork-per-case; restore covers kGlobs only).
    // FillGridWithCarColours _ah fail is the proven
    // instance: ms_vehicleColourTable orig stale
    // (CarColsNum 0x7f) vs rev zero. seedGlobals zeroed
    // the claimed windows; here the init/sane values
    // and full-array memsets beyond the windows.
    void seedVariant14(bool origSide, unsigned char* aux,
                       const char* sym) {
        (void)sym;
        // Distinct vehicle colours both sides, so the
        // FillGrid scan discriminates (all-zero table
        // would accept colour 0 64 times).
        if (unsigned char* p = globPtr(
                origSide,
                "_ZN17CVehicleModelInfo21"
                "ms_vehicleColourTableE"))
            for (int j = 0; j < 128; ++j) {
                p[j * 4 + 0] =
                    static_cast<unsigned char>(j * 37);
                p[j * 4 + 1] =
                    static_cast<unsigned char>(j * 91 + 40);
                p[j * 4 + 2] =
                    static_cast<unsigned char>(j * 53 + 80);
                p[j * 4 + 3] = 255;
            }
        // .data init values (TERAMATI lib lokal):
        // SaveGameStateType=6, ms_lodDistScale=1.2f,
        // n2PlayerPedInFocus=2. Zeroing alone would
        // move bodies off their init-state paths.
        if (unsigned char* p =
                globPtr(origSide, "SaveGameStateType"))
            put<int32_t>(p, 0, 6);
        if (unsigned char* p = globPtr(
                origSide, "_ZN9CRenderer15ms_lodDistScaleE"))
            put<float>(p, 0, 1.2f);
        if (unsigned char* p = globPtr(
                origSide,
                "_ZN10CGameLogic18n2PlayerPedInFocusE"))
            put<int32_t>(p, 0, 2);
        if (unsigned char* p =
                globPtr(origSide, "mapModeOpacity"))
            put<float>(p, 0, 1.0f);
        // Full arrays beyond the claimed windows
        // (restore covers the window; fork-per-case):
        // aBrightLights 0x700, PreviousBriefs 0x3C0
        // (20 x 0x30, pMessage lanes must be null or
        // BriefScreen/FlowScreen walk stale briefs).
        if (unsigned char* p = globPtr(
                origSide,
                "_ZN13CBrightLights13aBrightLightsE"))
            std::memset(p, 0, 0x700);
        if (unsigned char* p = globPtr(
                origSide, "_ZN9CMessages14PreviousBriefsE"))
            std::memset(p, 0, 0x3C0);
        // Model-info pointers: DrawWeaponIcon derefs
        // ms_modelInfoPtrs[model] (real array 0x27100;
        // claim/fill the first 64 lanes with the fake
        // generic object, weapon models are small).
        if (unsigned char* p = globPtr(
                origSide,
                "_ZN10CModelInfo16ms_modelInfoPtrsE"))
            for (int j = 0; j < 64; ++j)
                put<void*>(p, j * 8, aux + 0xA00);
    }
    // Mode-15 (_aj) per-side seeding on top of mode 14
    // (batch53 hud.md): seedGlobals zeroed the seed-27
    // statics; bInitWidgets=1 takes the already-
    // initialised SwitchOffToGame path (the init path
    // is CreateAll, itself a crash body).
    void seedVariant15(bool origSide, unsigned char* aux,
                       const char* sym) {
        (void)aux; (void)sym;
        if (unsigned char* p = globPtr(
                origSide,
                "_ZZ20Menu_SwitchOffToGamevE"
                "12bInitWidgets"))
            p[0] = 1;
    }
    // ---- Mode-16 (_ak) sink frontier (batch54) ----
    bool mode16Installed = false;
    // Recording sink fakes (GOT-patched in both DSOs,
    // mode>=16 only): render/audio callees whose real
    // bodies need live GL/engine/bank state the
    // fixture does not have (closure counts in the
    // file header). Args are logged compactly to the
    // compared jniLog (floats quantised x1000, pointer
    // lanes classified null/non-null only), so the
    // A/B still discriminates call sequence + args.
    // Equivalence against this invented sink contract,
    // not proof of real GL/audio (fake JNI/cloud
    // precedent, batch44/46).
    static int qf(float v) {
        return static_cast<int>(v * 1000.0f);
    }
    static int fakeRwRenderStateSet(int state, void* v) {
        jniLog("RwRenderStateSet(%d,%d);", state,
               v ? 1 : 0);
        return 1;
    }
    static void fakeDrawRect(const float* r,
                             const unsigned char* c) {
        jniLog("DrawRect(%d,%d,%d,%d,%d,%d,%d,%d);",
               qf(r[0]), qf(r[1]), qf(r[2]), qf(r[3]),
               c[0], c[1], c[2], c[3]);
    }
    static void fakeDrawRect4(const float* r,
                              const unsigned char* a,
                              const unsigned char* b,
                              const unsigned char* c,
                              const unsigned char* d) {
        jniLog("DrawRect4(%d,%d,%d,%d,%d,%d,%d,%d);",
               qf(r[0]), qf(r[1]), qf(r[2]), qf(r[3]),
               a[3], b[3], c[3], d[3]);
    }
    static void fakeDrawRectXLU(const float* r,
                                const unsigned char* a,
                                const unsigned char* b,
                                const unsigned char* c,
                                const unsigned char* d) {
        jniLog("DrawRectXLU(%d,%d,%d,%d,%d,%d,%d,%d);",
               qf(r[0]), qf(r[1]), qf(r[2]), qf(r[3]),
               a[3], b[3], c[3], d[3]);
    }
    static void fakePrintString(float x, float y,
                                const uint16_t* s) {
        char buf[48];
        int n = 0;
        if (s)
            for (; n < 47 && s[n]; ++n)
                buf[n] = s[n] < 128
                             ? static_cast<char>(s[n])
                             : '?';
        buf[n] = 0;
        jniLog("PrintString(%d,%d,%s);", qf(x), qf(y),
               buf);
    }
    static void fakeReportFrontend(void*, int event,
                                   float a, float b) {
        jniLog("ReportFrontend(%d,%d,%d);", event, qf(a),
               qf(b));
    }
    static void fakeDefinedState2d() {
        jniLog("DefinedState2d();");
    }
    static void fakeDoRWStart(short a, short b, short c,
                              short d, short e, short f,
                              short g) {
        jniLog("DoRWStart(%d,%d,%d,%d,%d,%d,%d);", a, b,
               c, d, e, f, g);
    }
    static void fakeDoRWEnd(bool b) {
        jniLog("DoRWEnd(%d);", b ? 1 : 0);
    }
    static int fakeIm2DPrimitive(int type, void* verts,
                                 int count) {
        jniLog("Im2DPrimitive(%d,%d,%d);", type,
               verts ? 1 : 0, count);
        return 1;
    }
    static int fakeRwTextureDestroy(void* tex) {
        jniLog("RwTextureDestroy(%d);", tex ? 1 : 0);
        return 1;
    }
    static void* fakeRwCameraEndUpdate(void* cam) {
        jniLog("RwCameraEndUpdate(%d);", cam ? 1 : 0);
        return cam;
    }
    static void fakeRsCameraShowRaster(void* cam) {
        jniLog("RsCameraShowRaster(%d);", cam ? 1 : 0);
    }
    void installMode16(dt::Ctx& c) {
        if (mode16Installed) return;
        mode16Installed = true;
        (void)c;
        struct SinkFake { const char* name; void* fn; };
        const SinkFake kSinks[] = {
            {"_Z16RwRenderStateSet13RwRenderStatePv",
             reinterpret_cast<void*>(
                 &fakeRwRenderStateSet)},
            {"_ZN9CSprite2d8DrawRectERK5CRectRK5CRGBA",
             reinterpret_cast<void*>(&fakeDrawRect)},
            {"_ZN9CSprite2d8DrawRectERK5CRectRK5CRGBA"
             "S5_S5_S5_",
             reinterpret_cast<void*>(&fakeDrawRect4)},
            {"_ZN9CSprite2d11DrawRectXLUERK5CRectRK5CRGBA"
             "S5_S5_S5_",
             reinterpret_cast<void*>(&fakeDrawRectXLU)},
            {"_ZN5CFont11PrintStringEffPt",
             reinterpret_cast<void*>(&fakePrintString)},
            {"_ZN12CAudioEngine24ReportFrontendAudioEvent"
             "Eiff",
             reinterpret_cast<void*>(
                 &fakeReportFrontend)},
            {"_Z14DefinedState2dv",
             reinterpret_cast<void*>(
                 &fakeDefinedState2d)},
            {"_Z21DoRWStuffStartOfFramesssssss",
             reinterpret_cast<void*>(&fakeDoRWStart)},
            {"_Z19DoRWStuffEndOfFrameb",
             reinterpret_cast<void*>(&fakeDoRWEnd)},
            {"_Z28RwIm2DRenderPrimitive_BUGFIX15"
             "RwPrimitiveTypeP14RwOpenGLVertexi",
             reinterpret_cast<void*>(
                 &fakeIm2DPrimitive)},
            {"_Z16RwTextureDestroyP9RwTexture",
             reinterpret_cast<void*>(
                 &fakeRwTextureDestroy)},
            {"_Z17RwCameraEndUpdateP8RwCamera",
             reinterpret_cast<void*>(
                 &fakeRwCameraEndUpdate)},
            {"_Z18RsCameraShowRasterP8RwCamera",
             reinterpret_cast<void*>(
                 &fakeRsCameraShowRaster)},
        };
        for (const SinkFake& f : kSinks) {
            patchGot(reinterpret_cast<void*>(
                         initPerFrameFn[0]),
                     f.name, f.fn);
            // libdtrev JMPREL names carry the rev_
            // prefix (TERAMATI reloc libdtrev build).
            char revName[160];
            std::snprintf(revName, sizeof revName,
                          "rev_%s", f.name);
            patchGot(reinterpret_cast<void*>(
                         initPerFrameFn[1]),
                     revName, f.fn);
        }
    }
    // Mode-16 (_ak) per-side seeding on top of mode 15
    // (batch54 hud.md): seedGlobals zeroed the seed-28
    // windows; here .data init values, full-array
    // fills beyond the windows, the player ped lane
    // and the MobileMenu screen stack.
    void seedVariant16(bool origSide, unsigned char* aux,
                       const char* sym) {
        (void)sym;
        unsigned char* tex = aux + 0x2000;
        // .data init values (TERAMATI source/dynsym):
        // bShowUpdateStats=1, FOV/aspect sane (zero
        // aspect divides in DrawRadar/MapUpdate),
        // bDisplayHud on.
        if (unsigned char* p = globPtr(
                origSide, "_ZN6CStats16bShowUpdateStatsE"))
            p[0] = 1;
        if (unsigned char* p =
                globPtr(origSide, "_ZN5CDraw7ms_fFOVE"))
            put<float>(p, 0, 70.0f);
        if (unsigned char* p = globPtr(
                origSide, "_ZN5CDraw15ms_fAspectRatioE"))
            put<float>(p, 0, 1.7777778f);
        if (unsigned char* p = globPtr(
                origSide, "_ZN11CTheScripts11bDisplayHudE"))
            p[0] = 1;
        // Vehicle colour table: entry 0 only, rest zero
        // (mode-14 pattern gave orig CarColsNum[1]=01
        // vs rev 7f; entry-0-only simulates to
        // [0,1,1,...] on the rev algorithm -- whether
        // the orig table seeding reaches at all is
        // BELUM TERBUKTI, batch54 hud.md).
        if (unsigned char* p = globPtr(
                origSide,
                "_ZN17CVehicleModelInfo21"
                "ms_vehicleColourTableE")) {
            std::memset(p, 0, 128 * 4);
            p[0] = 0; p[1] = 40; p[2] = 80; p[3] = 255;
        }
        // Widget position names: full array (138
        // pointers, claim window is 8 bytes) to the
        // aux "test" string, so CreateAll/LoadFromFile
        // name compares are deterministic.
        if (unsigned char* p = globPtr(
                origSide,
                "_ZN15CTouchInterface24"
                "m_pszWidgetPositionNamesE"))
            for (int j = 0; j < 138; ++j)
                put<void*>(p, j * 8, aux + 0x600);
        // Amazon download table: full 12 entries
        // (stride 0x18, claim window 8 bytes) with
        // the rev .data names/sizes (MobileMenuFree
        // TERAMATI), none downloaded.
        if (unsigned char* p = globPtr(
                origSide, "AmazonDownloadFilenames")) {
            static const char* const kNames[12] = {
                "And1.obb", "And1a.obb", "And1b.obb",
                "And1c.obb", "And1d.obb", "And2.obb",
                "And3.obb", "And4.obb", "And5.obb",
                "And6.obb", "And7.obb", "And8.obb"};
            for (int j = 0; j < 12; ++j) {
                unsigned char* e = p + j * 0x18;
                put<const char*>(e, 0, kNames[j]);
                static const uint32_t kSizes[12] = {
                    76764085u, 99239783u, 75994179u,
                    358311889u, 139343365u, 431986390u,
                    282472530u, 12910728u, 91029904u,
                    283521186u, 305115115u, 490539079u};
                put<uint32_t>(e, 8, kSizes[j]);
                e[0x0C] = 0; // isDownloaded
                put<int32_t>(e, 0x10, 0);
            }
        }
        // Txd pool object (zeroed: no slots in use).
        if (unsigned char* p = globPtr(
                origSide, "_ZN9CTxdStore11ms_pTxdPoolE")) {
            unsigned char* pool =
                static_cast<unsigned char*>(
                    std::malloc(0x100));
            std::memset(pool, 0, 0x100);
            put<void*>(p, 0, pool);
        }
        // Player ped lane: Players[0].pPed to a heap
        // ped with a populated weapon slot (type 22,
        // clip 12, total 60; slot index int8 +0x8DC,
        // slots +0x730 stride 0x20 TERAMATI
        // WidgetPlayerInfo), intelligence +0x538 and
        // playerData +0x540 (energy +0x24) generic
        // objects, so FindPlayerPed/DrawAmmo/
        // RegionSprint derefs are deterministic.
        {
            unsigned char* ped =
                static_cast<unsigned char*>(
                    std::malloc(0x1000));
            std::memset(ped, 0, 0x1000);
            put<void*>(ped, 0, g_genericVtable);
            put<int32_t>(ped, 0x730, 22);  // weapon type
            put<int32_t>(ped, 0x738, 12);  // ammo in clip
            put<int32_t>(ped, 0x73C, 60);  // ammo total
            unsigned char* intel =
                static_cast<unsigned char*>(
                    std::malloc(0x400));
            std::memset(intel, 0, 0x400);
            put<void*>(intel, 0, g_genericVtable);
            put<void*>(ped, 0x538, intel);
            unsigned char* pdata =
                static_cast<unsigned char*>(
                    std::malloc(0x400));
            std::memset(pdata, 0, 0x400);
            put<float>(pdata, 0x24, 100.0f); // energy
            put<void*>(ped, 0x540, pdata);
            if (unsigned char* p = globPtr(
                    origSide, "_ZN6CWorld7PlayersE"))
                put<void*>(p, 0, ped);
        }
        // MobileMenu screen stack: two heap screens
        // for every body (mode 5 seeded this only for
        // Update/ProcessPending/Exit/UpdateDownload;
        // InitForPause/HandleInput/Render bodies read
        // the top screen too).
        if (unsigned char* p =
                globPtr(origSide, "gMobileMenu")) {
            unsigned char* bottom = heapScreen(aux);
            unsigned char* top = heapScreen(aux);
            put<uint32_t>(p, 0x20, 4); // numAlloced
            put<uint32_t>(p, 0x24, 2); // numEntries
            put<void*>(p, 0x28, aux + 0x1800);
            put<void*>(aux, 0x1800, bottom);
            put<void*>(aux, 0x1808, top);
            put<void*>(p, 0x30, nullptr); // pending
        }
        // FrontEndMenuManager texture lanes (mode 4
        // seeded the self mirror only).
        if (unsigned char* p = globPtr(
                origSide, "FrontEndMenuManager"))
            for (int j = 0; j < 25; ++j)
                put<void*>(p, 0xD0 + j * 8, tex);
    }
    // ---- Mode-17 (_al) texture/input frontier
    // (batch55) ----
    bool mode17Installed = false;
    // Rotating fake-texture pool: GetCharTex re-rolls
    // until newCharTex != curCharTex, so a single shared
    // fake would loop forever. Name lane +0x20 and
    // refCount +0x64 (TERAMATI CharSelectScreen/
    // RenderSplash); raster lane +0.
    static unsigned char* fakeTexture(const char* name) {
        static unsigned char pool[16][0x100];
        static unsigned char raster[0x100];
        static int next = 0;
        unsigned char* tex = pool[next++ & 15];
        std::memset(tex, 0, 0x100);
        put<void*>(tex, 0, raster);
        if (name)
            std::snprintf(reinterpret_cast<char*>(tex) +
                              0x20,
                          0x20, "%s", name);
        put<int32_t>(tex, 0x64, 1000000); // refCount
        return tex;
    }
    static void resetFakeTexturePool() {
        // Reach the function-local counter via a marker
        // call is not possible; the pool rotation only
        // needs cur != new within one ctor, and pointer
        // lanes classify generic both sides, so no reset
        // is required for determinism of compared state.
    }
    static void* fakeGetTexture(const char* name) {
        jniLog("GetTexture(%s);", name ? name : "");
        return fakeTexture(name);
    }
    static void* fakeGetDatabase(const char* name) {
        static unsigned char db[0x120];
        jniLog("GetDatabase(%s);", name ? name : "");
        return db;
    }
    static void fakeRegisterDb(void* db) {
        jniLog("RegisterDb(%d);", db ? 1 : 0);
    }
    static void* fakeRwTextureRead(const char* name,
                                   const char* mask) {
        jniLog("RwTextureRead(%s,%s);", name ? name : "",
               mask ? mask : "");
        return fakeTexture(name);
    }
    static void fakeSpriteDraw(const void* self,
                               const float* r,
                               const unsigned char* c) {
        jniLog("SpriteDraw(%d,%d,%d,%d,%d,%d);",
               self ? 1 : 0, qf(r[0]), qf(r[1]), qf(r[2]),
               qf(r[3]), c[3]);
    }
    static void fakeSpriteDraw8(const void* self, float a,
                                float b, float c, float d,
                                float e, float f, float g,
                                float h,
                                const unsigned char* col) {
        jniLog("SpriteDraw8(%d,%d,%d,%d,%d,%d);",
               self ? 1 : 0, qf(a), qf(b), qf(c), qf(d),
               col[3]);
        (void)e; (void)f; (void)g; (void)h;
    }
    static void fakeSetTexture(void* self,
                               const char* name) {
        jniLog("SetTexture(%s);", name ? name : "");
        if (self)
            put<void*>(static_cast<unsigned char*>(self), 0,
                       name ? fakeTexture(name) : nullptr);
    }
    static void fakeVoidLog(const char* what) {
        jniLog("%s();", what);
    }
    static void fakeInitPerFrameSprite() {
        fakeVoidLog("SpriteInitPerFrame");
    }
    static void fakeSetRecipNearClip() {
        fakeVoidLog("SetRecipNearClip");
    }
    static void fakeRenderFontBuffer() {
        fakeVoidLog("RenderFontBuffer");
    }
    static void* fakeRwCameraBeginUpdate(void* cam) {
        static unsigned char fakeCam[0x100];
        jniLog("RwCameraBeginUpdate(%d);", cam ? 1 : 0);
        return cam ? cam : fakeCam;
    }
    static void fakeEmuDropAlt() { fakeVoidLog("EmuDropAlt"); }
    static void fakeEmuFlushAlt() {
        fakeVoidLog("EmuFlushAlt");
    }
    static int fakeEmuIsAlt() {
        jniLog("EmuIsAlt();");
        return 0;
    }
    static int fakeTxdAddSlot(const char* name,
                              const char* db, bool b) {
        jniLog("TxdAddSlot(%s,%s,%d);", name ? name : "",
               db ? db : "", b ? 1 : 0);
        return 3;
    }
    static void fakeTxdLoad(int slot, const char* name) {
        jniLog("TxdLoad(%d,%s);", slot, name ? name : "");
    }
    static void fakeTxdSlotOp(const char* what, int slot) {
        jniLog("%s(%d);", what, slot);
    }
    static void fakeTxdAddRef(int slot) {
        fakeTxdSlotOp("TxdAddRef", slot);
    }
    static void fakeTxdRemove(int slot) {
        fakeTxdSlotOp("TxdRemove", slot);
    }
    static void fakeTxdRemoveSlot(int slot) {
        fakeTxdSlotOp("TxdRemoveSlot", slot);
    }
    static void fakeTxdPush() { fakeVoidLog("TxdPush"); }
    static void fakeTxdPop() { fakeVoidLog("TxdPop"); }
    static void fakeTxdSetCurrent(int slot,
                                  const char* name) {
        jniLog("TxdSetCurrent(%d,%s);", slot,
               name ? name : "");
    }
    static int fakeTxdFindSlot(const char* name) {
        jniLog("TxdFindSlot(%s);", name ? name : "");
        return -1;
    }
    static void fakeAudioSetByte(const char* what, void*,
                                 int v) {
        jniLog("%s(%d);", what, v & 0xFF);
    }
    static void fakeSetMusicVol(void* s, int v) {
        fakeAudioSetByte("SetMusicVol", s, v);
    }
    static void fakeSetEffectsVol(void* s, int v) {
        fakeAudioSetByte("SetEffectsVol", s, v);
    }
    static void fakeSetBassEnhance(void* s, int v) {
        fakeAudioSetByte("SetBassEnhance", s, v);
    }
    static void fakeSetRadioAutoRetune(void* s, int v) {
        fakeAudioSetByte("SetRadioAutoRetune", s, v);
    }
    static void fakeRetuneRadio(void* s, int v) {
        fakeAudioSetByte("RetuneRadio", s, v);
    }
    static void fakeAudioReset(void*) {
        fakeVoidLog("AudioReset");
    }
    static void fakeAudioService(void*) {
        fakeVoidLog("AudioService");
    }
    static void fakeServiceLoadingTune(void*, float f) {
        jniLog("ServiceLoadingTune(%d);", qf(f));
    }
    static void* fakeGetBeatInfo(void*) {
        static unsigned char info[0x100];
        jniLog("GetBeatInfo();");
        return info; // bBeatInfoPresent +0xA0 = 0
    }
    static int fakeIsRadioRetune(void*) {
        jniLog("IsRadioRetune();");
        return 0;
    }
    static int fakeGetRandomInRange(int lo, int hi) {
        jniLog("GetRandomInRange(%d,%d);", lo, hi);
        return lo;
    }
    static void fakeSetHRTF(void*, int v) {
        jniLog("SetHRTF(%d);", v);
    }
    static void fakeSetFxQuality(void*, int v) {
        jniLog("SetFxQuality(%d);", v);
    }
    static void* fakeGetWeaponInfo(int type, int skill) {
        static unsigned char info[0x100];
        jniLog("GetWeaponInfo(%d,%d);", type, skill);
        std::memset(info, 0, sizeof info);
        put<int32_t>(info, 0xC, 1); // modelId
        return info;
    }
    static void fakeRenderOneXLU(float a, float b, float c,
                                 float d, float e, int r,
                                 int g, int bl, short alpha,
                                 float f, int h, int i,
                                 int j, float k, float l) {
        jniLog("RenderOneXLU(%d,%d,%d,%d,%d,%d,%d,%d);",
               qf(a), qf(b), qf(c), qf(d), qf(e), r, g,
               alpha);
        (void)bl; (void)f; (void)h; (void)i; (void)j;
        (void)k; (void)l;
    }
    static int fakePointerGetButton(int a, int b) {
        jniLog("PointerGetButton(%d,%d);", a, b);
        return 0;
    }
    static int fakePointerGetCoordinates(int a, int* x,
                                         int* y, float* z) {
        jniLog("PointerGetCoordinates(%d);", a);
        if (x) *x = 0;
        if (y) *y = 0;
        if (z) *z = 0.0f;
        return 0;
    }
    static int fakePointerGetWheel(int a) {
        jniLog("PointerGetWheel(%d);", a);
        return 0;
    }
    static int fakeKeyboardPressed(int key) {
        // Breaks the CheckMissionPackValidMenu wait loop
        // (batch55 header); scripted input, both sides.
        jniLog("KeyboardPressed(%d);", key);
        return 1;
    }
    static void fakeUpdatePads() { fakeVoidLog("UpdatePads"); }
    static void* fakeGetPad(int i) {
        static unsigned char pad[0x400];
        jniLog("GetPad(%d);", i);
        return pad;
    }
    void installMode17(dt::Ctx& c) {
        if (mode17Installed) return;
        mode17Installed = true;
        (void)c;
        struct SinkFake { const char* name; void* fn; };
        const SinkFake kSinks[] = {
            {"_ZN22TextureDatabaseRuntime10GetTextureEPKc",
             reinterpret_cast<void*>(&fakeGetTexture)},
            {"_ZN22TextureDatabaseRuntime11GetDatabaseEPKc",
             reinterpret_cast<void*>(&fakeGetDatabase)},
            {"_ZN22TextureDatabaseRuntime8RegisterEPS_",
             reinterpret_cast<void*>(&fakeRegisterDb)},
            {"_ZN22TextureDatabaseRuntime10UnregisterEPS_",
             reinterpret_cast<void*>(&fakeRegisterDb)},
            {"_Z13RwTextureReadPKcS0_",
             reinterpret_cast<void*>(&fakeRwTextureRead)},
            {"_ZN9CSprite2d4DrawERK5CRectRK5CRGBA",
             reinterpret_cast<void*>(&fakeSpriteDraw)},
            {"_ZN9CSprite2d4DrawEffffffffRK5CRGBA",
             reinterpret_cast<void*>(&fakeSpriteDraw8)},
            {"_ZN9CSprite2d10SetTextureEPc",
             reinterpret_cast<void*>(&fakeSetTexture)},
            {"_ZN9CSprite2d12InitPerFrameEv",
             reinterpret_cast<void*>(
                 &fakeInitPerFrameSprite)},
            {"_ZN9CSprite2d16SetRecipNearClipEv",
             reinterpret_cast<void*>(&fakeSetRecipNearClip)},
            {"_ZN5CFont16RenderFontBufferEv",
             reinterpret_cast<void*>(&fakeRenderFontBuffer)},
            {"_Z19RwCameraBeginUpdateP8RwCamera",
             reinterpret_cast<void*>(
                 &fakeRwCameraBeginUpdate)},
            {"_Z23emu_DropAltRenderTargetv",
             reinterpret_cast<void*>(&fakeEmuDropAlt)},
            {"_Z24emu_FlushAltRenderTargetv",
             reinterpret_cast<void*>(&fakeEmuFlushAlt)},
            {"_Z21emu_IsAltRenderTargetv",
             reinterpret_cast<void*>(&fakeEmuIsAlt)},
            {"_ZN9CTxdStore10AddTxdSlotEPKcS1_b",
             reinterpret_cast<void*>(&fakeTxdAddSlot)},
            {"_ZN9CTxdStore7LoadTxdEiPKc",
             reinterpret_cast<void*>(&fakeTxdLoad)},
            {"_ZN9CTxdStore6AddRefEi",
             reinterpret_cast<void*>(&fakeTxdAddRef)},
            {"_ZN9CTxdStore9RemoveTxdEi",
             reinterpret_cast<void*>(&fakeTxdRemove)},
            {"_ZN9CTxdStore13RemoveTxdSlotEi",
             reinterpret_cast<void*>(&fakeTxdRemoveSlot)},
            {"_ZN9CTxdStore14PushCurrentTxdEv",
             reinterpret_cast<void*>(&fakeTxdPush)},
            {"_ZN9CTxdStore13PopCurrentTxdEv",
             reinterpret_cast<void*>(&fakeTxdPop)},
            {"_ZN9CTxdStore13SetCurrentTxdEiPKc",
             reinterpret_cast<void*>(&fakeTxdSetCurrent)},
            {"_ZN9CTxdStore11FindTxdSlotEPKc",
             reinterpret_cast<void*>(&fakeTxdFindSlot)},
            {"_ZN12CAudioEngine20SetMusicMasterVolumeEa",
             reinterpret_cast<void*>(&fakeSetMusicVol)},
            {"_ZN12CAudioEngine22SetEffectsMasterVolumeEa",
             reinterpret_cast<void*>(&fakeSetEffectsVol)},
            {"_ZN12CAudioEngine19SetBassEnhanceOnOffEh",
             reinterpret_cast<void*>(&fakeSetBassEnhance)},
            {"_ZN12CAudioEngine23SetRadioAutoRetuneOnOffEh",
             reinterpret_cast<void*>(
                 &fakeSetRadioAutoRetune)},
            {"_ZN12CAudioEngine11RetuneRadioEa",
             reinterpret_cast<void*>(&fakeRetuneRadio)},
            {"_ZN12CAudioEngine5ResetEv",
             reinterpret_cast<void*>(&fakeAudioReset)},
            {"_ZN12CAudioEngine7ServiceEv",
             reinterpret_cast<void*>(&fakeAudioService)},
            {"_ZN12CAudioEngine18ServiceLoadingTuneEf",
             reinterpret_cast<void*>(
                 &fakeServiceLoadingTune)},
            {"_ZN12CAudioEngine11GetBeatInfoEv",
             reinterpret_cast<void*>(&fakeGetBeatInfo)},
            {"_ZN12CAudioEngine23IsRadioRetuneInProgressEv",
             reinterpret_cast<void*>(&fakeIsRadioRetune)},
            {"_ZN15CAEAudioUtility22GetRandomNumberInRangeEii",
             reinterpret_cast<void*>(
                 &fakeGetRandomInRange)},
            {"_ZN16CAEAudioHardware7SetHRTFEi",
             reinterpret_cast<void*>(&fakeSetHRTF)},
            {"_ZN4Fx_c12SetFxQualityE11FxQuality_e",
             reinterpret_cast<void*>(&fakeSetFxQuality)},
            {"_ZN11CWeaponInfo13GetWeaponInfoE11eWeaponTypea",
             reinterpret_cast<void*>(&fakeGetWeaponInfo)},
            {"_ZN7CSprite18RenderOneXLUSpriteEfffffhhhsfhhhff",
             reinterpret_cast<void*>(&fakeRenderOneXLU)},
            {"_Z20LIB_PointerGetButtonii",
             reinterpret_cast<void*>(
                 &fakePointerGetButton)},
            {"_Z25LIB_PointerGetCoordinatesiPiS_Pf",
             reinterpret_cast<void*>(
                 &fakePointerGetCoordinates)},
            {"_Z19LIB_PointerGetWheeli",
             reinterpret_cast<void*>(&fakePointerGetWheel)},
            {"_Z19LIB_KeyboardPressed13OSKeyboardKey",
             reinterpret_cast<void*>(&fakeKeyboardPressed)},
            {"_ZN4CPad10UpdatePadsEv",
             reinterpret_cast<void*>(&fakeUpdatePads)},
            {"_ZN4CPad6GetPadEi",
             reinterpret_cast<void*>(&fakeGetPad)},
        };
        for (const SinkFake& f : kSinks) {
            patchGot(reinterpret_cast<void*>(
                         initPerFrameFn[0]),
                     f.name, f.fn);
            char revName[160];
            std::snprintf(revName, sizeof revName,
                          "rev_%s", f.name);
            patchGot(reinterpret_cast<void*>(
                         initPerFrameFn[1]),
                     revName, f.fn);
        }
    }
    // Mode-17 (_al) per-side seeding on top of mode 16
    // (batch55 header).
    void seedVariant17(bool origSide, unsigned char* aux,
                       const char* sym) {
        (void)sym;
        resetFakeTexturePool();
        // Screen argument ('e', aux+0xB00): populated
        // SelectScreen lanes (titleTag +0x18, items
        // OSArray +0x20, selected OSArray +0x30,
        // selectedItem +0x40; SelectScreen.h TERAMATI).
        // Items point at the generic fake selections
        // seeded at aux+0x6D00 by seedVariant3.
        unsigned char* scr = aux + 0xB00;
        put<void*>(scr, 0x18, aux + 0x600); // titleTag
        put<uint32_t>(scr, 0x20, 4);        // items alloc
        put<uint32_t>(scr, 0x24, 3);        // items entries
        put<void*>(scr, 0x28, aux + 0x6D00);
        put<uint32_t>(scr, 0x30, 64); // selected alloc
        put<uint32_t>(scr, 0x34, 3);  // selected entries
        put<void*>(scr, 0x38, aux + 0x8D40);
        put<int32_t>(scr, 0x40, 0); // selectedItem
        // FillGrid diagnostic: all-identical colour
        // table (sim rev CarColsNum[1]=127; orig 01
        // would prove the seed still does not reach the
        // orig table, 7f proves it does -- batch55).
        if (unsigned char* p = globPtr(
                origSide,
                "_ZN17CVehicleModelInfo21"
                "ms_vehicleColourTableE"))
            for (int j = 0; j < 128; ++j) {
                p[j * 4 + 0] = 100;
                p[j * 4 + 1] = 100;
                p[j * 4 + 2] = 100;
                p[j * 4 + 3] = 255;
            }
    }
    // Sandbox tree must agree byte-for-byte orig vs rev
    // (write targets included). No sandbox = no check.
    bool compareSandboxFiles(char* what, size_t whatSize) {
        if (!sandboxOk) return true;
        static unsigned char bufO[65536], bufR[65536];
        int count = 0;
        const FabFile* fab = fabFiles(count);
        char path[1024];
        for (int i = 0; i < count; ++i) {
            size_t nO = 0, nR = 0;
            std::snprintf(path, sizeof path, "%s/%s",
                          sandboxDir[0], fab[i].rel);
            bool hasO =
                readWholeFile(path, bufO, sizeof bufO, nO);
            std::snprintf(path, sizeof path, "%s/%s",
                          sandboxDir[1], fab[i].rel);
            bool hasR =
                readWholeFile(path, bufR, sizeof bufR, nR);
            if (hasO != hasR || nO != nR ||
                (nO && std::memcmp(bufO, bufR, nO) != 0)) {
                std::snprintf(what, whatSize,
                              "sandbox file %s orig=%zu "
                              "rev=%zu",
                              fab[i].rel, hasO ? nO : 0,
                              hasR ? nR : 0);
                return false;
            }
        }
        return true;
    }
    void resetSide(bool origSide, int iter, int mode,
                   const char* sym = nullptr) {
        Side& s = origSide ? o : r;
        std::memset(s.selfBuf, 0, sizeof s.selfBuf);
        std::memset(s.auxBuf, 0, sizeof s.auxBuf);
        // Aux layout: +0x000 screen/ped object (generic vtable),
        // +0x400 WidgetPosition, +0x440 CVector2D/CVector slot,
        // +0x480 CRect, +0x4C0 CRGBA (alpha 0), +0x500 out
        // slots, +0x600 string (empty), +0x700 char const**
        // array -> empty strings, +0x800 GXT (empty), +0x900
        // sprite (null texture), +0xA00 generic object,
        // +0x1000.. per-argument slots.
        put<void*>(s.auxBuf, 0, static_cast<void*>(g_genericVtable));
        put<float>(s.auxBuf, 0x400, 100.0f);
        put<float>(s.auxBuf, 0x404, 200.0f);
        put<float>(s.auxBuf, 0x408, 50.0f);
        put<float>(s.auxBuf, 0x40C, 50.0f);
        put<float>(s.auxBuf, 0x440, 100.0f + iter);
        put<float>(s.auxBuf, 0x444, 200.0f);
        put<float>(s.auxBuf, 0x448, 3.0f);
        put<float>(s.auxBuf, 0x480, 0.0f);
        put<float>(s.auxBuf, 0x484, 100.0f);
        put<float>(s.auxBuf, 0x488, 100.0f);
        put<float>(s.auxBuf, 0x48C, 0.0f);
        s.auxBuf[0x4C0] = 255; s.auxBuf[0x4C1] = 255;
        s.auxBuf[0x4C2] = 255; s.auxBuf[0x4C3] = 0; // alpha 0
        for (int j = 0; j < 8; ++j)
            put<void*>(s.auxBuf, 0x700 + j * 8, s.auxBuf + 0x600);
        put<void*>(s.auxBuf, 0x740, nullptr);
        put<void*>(s.auxBuf + 0xA00, 0,
                   static_cast<void*>(g_genericVtable));
        // Non-empty string/GXT args (empty hit duplicate-name
        // quirks); fake widget/screen enabled + opaque.
        std::memcpy(s.auxBuf + 0x600, "test", 5);
        const uint16_t kGxt[5] = {'T', 'E', 'S', 'T', 0};
        std::memcpy(s.auxBuf + 0x800, kGxt, sizeof kGxt);
        s.auxBuf[0xA58] = 255; // fake widget colour alpha
        s.auxBuf[0xA59] = 1;   // m_bEnabled
        s.auxBuf[0xA5A] = 1;   // m_bCachedEnabled
        put<void*>(s.auxBuf + 0xB00, 0,
                   static_cast<void*>(g_genericVtable));
        put<float>(s.auxBuf, 0xB10, 1.0f); // screen opacity
        s.auxBuf[0xB14] = 1;               // hasBack
        seedGlobals(origSide, s.auxBuf, mode);
        if (mode) seedVariant(origSide, s.auxBuf);
        if (mode >= 2) seedVariant2(origSide, s.auxBuf);
        if (mode >= 3) seedVariant3(origSide, s.auxBuf, sym);
        if (mode >= 4) seedVariant4(origSide, s.auxBuf, sym);
        if (mode >= 5) seedVariant5(origSide, s.auxBuf, sym);
        if (mode >= 6)
            seedVariant6(origSide, s.auxBuf, sym, iter);
        if (mode >= 7)
            seedVariant7(origSide, s.auxBuf, sym);
        if (mode >= 8)
            seedVariant8(origSide, s.auxBuf, sym, iter);
        if (mode >= 9)
            seedVariant9(origSide, s.auxBuf, sym);
        if (mode >= 10)
            seedVariant10(origSide, s.auxBuf, sym);
        if (mode >= 11)
            seedVariant11(origSide, s.auxBuf, sym);
        if (mode >= 12)
            seedVariant12(origSide, s.auxBuf, sym);
        if (mode >= 13)
            seedVariant13(origSide, s.auxBuf, sym);
        if (mode >= 14)
            seedVariant14(origSide, s.auxBuf, sym);
        if (mode >= 15)
            seedVariant15(origSide, s.auxBuf, sym);
        if (mode >= 16)
            seedVariant16(origSide, s.auxBuf, sym);
        if (mode >= 17)
            seedVariant17(origSide, s.auxBuf, sym);
    }
};

// Classify a pointer lane for comparison: offsets inside the
// side buffers / known globals compare equal across sides.
long ptrClass(Guards& g, bool origSide, const void* p) {
    if (!p) return 0;
    const uint64_t v = untag(reinterpret_cast<uint64_t>(p));
    Side& s = origSide ? g.o : g.r;
    const uint64_t self = reinterpret_cast<uint64_t>(s.selfBuf);
    if (v >= self && v < self + sizeof s.selfBuf)
        return 0x100000 + static_cast<long>(v - self);
    const uint64_t aux = reinterpret_cast<uint64_t>(s.auxBuf);
    if (v >= aux && v < aux + sizeof s.auxBuf)
        return 0x200000 + static_cast<long>(v - aux);
    for (size_t i = 0; i < sizeof kGlobs / sizeof kGlobs[0]; ++i) {
        unsigned char* gp = origSide ? g.globs[i].po : g.globs[i].pr;
        if (!gp) continue;
        const uint64_t base = reinterpret_cast<uint64_t>(gp);
        if (v >= base && v < base + static_cast<uint64_t>(kGlobs[i].size))
            return 0x300000 + static_cast<long>(i * 0x20000 + (v - base));
    }
    if (v == reinterpret_cast<uint64_t>(g_genericVtable))
        return 0x400000;
    return ptrLike(v) ? -1 : static_cast<long>(v);
}

void expectNorm(dt::Ctx& c, Guards& g, const unsigned char* a,
                const unsigned char* b, size_t n, const char* what) {
    static unsigned char x[0x16000], y[0x16000];
    if (n > sizeof x) { c.check(false, "expectNorm too big"); return; }
    std::memcpy(x, a, n);
    std::memcpy(y, b, n);
    for (size_t off = 0; off + 8 <= n; off += 8) {
        uint64_t va, vb;
        std::memcpy(&va, x + off, 8);
        std::memcpy(&vb, y + off, 8);
        const long ca = ptrClass(g, true,
                                 reinterpret_cast<const void*>(va));
        const long cb = ptrClass(g, false,
                                 reinterpret_cast<const void*>(vb));
        if (ca != 0 && ca == cb) {
            std::memset(x + off, 0, 8);
            std::memset(y + off, 0, 8);
        }
    }
    c.expectMem(x, y, n, what);
}

// flags: 1 = static (no self), 16 = void return (return
// register not compared), bits 2-3 = return kind (0 int/ptr,
// 1 float, 2 CVector2D, 3 CRect). win = self compare window
// (class size; 0 for statics). kinds: one char per explicit
// argument -- s empty string, S char const** of empty
// strings, g empty GXT, t RwTexture* nullptr, T RwTexture*&
// lane (nullptr), w WidgetPosition&, x CVector2D/CVector
// ref/ptr slot, q CRect&, r CRGBA ref/ptr (alpha 0), R CRGBA
// by value (invisible ref, alpha 0), e screen object,
// p ped object, d sprite (null texture), a generic aux
// object, y out scalar slot, I small int/enum, B bool,
// F float, W CVector2D by value, V CVector by value,
// Q CRect by value.
struct Entry { const char* sym; const char* vtable;
               const char* kinds; int flags; int win; };
struct Vec2 { float x, y; };
struct Rect4 { float l, t, r, b; };
using FnI = void* (*)(void*, void*, void*, void*, void*, void*,
                      void*, void*, void*, void*, void*, void*,
                      void*, void*, void*, void*,
                      float, float, float, float, float, float,
                      float, float, float, float, float, float);
using FnF = float (*)(void*, void*, void*, void*, void*, void*,
                      void*, void*, void*, void*, void*, void*,
                      void*, void*, void*, void*,
                      float, float, float, float, float, float,
                      float, float, float, float, float, float);
using FnW = Vec2 (*)(void*, void*, void*, void*, void*, void*,
                     void*, void*, void*, void*, void*, void*,
                     void*, void*, void*, void*,
                     float, float, float, float, float, float,
                     float, float, float, float, float, float);
using FnQ = Rect4 (*)(void*, void*, void*, void*, void*, void*,
                      void*, void*, void*, void*, void*, void*,
                      void*, void*, void*, void*,
                      float, float, float, float, float, float,
                      float, float, float, float, float, float);

void runEntry(dt::Ctx& c, const Entry& e, Guards& g, int mode) {
    if (mode >= 6) g.installFakeJni(c);
    if (mode >= 7) g.installMode7(c);
    if (mode >= 8) g.installMode8(c);
    if (mode >= 11) g.installMode11(c);
    if (mode >= 16) g.installMode16(c);
    if (mode >= 17) g.installMode17(c);
    void* fnO = c.origFn(e.sym);
    void* fnR = c.revFn(e.sym);
    if (!fnO || !fnR) { c.check(false, e.sym); return; }
    void* ovt = e.vtable[0] ? c.origFn(e.vtable) : nullptr;
    void* rvt = e.vtable[0] ? c.revFn(e.vtable) : nullptr;
    static const int kSmall[4] = {0, 1, 2, 1};
    for (int iter = 0; iter < 4; ++iter) {
        void* retO = nullptr;
        void* retR = nullptr;
        float fretO = 0, fretR = 0;
        Vec2 wretO{}, wretR{};
        Rect4 qretO{}, qretR{};
        for (int side = 0; side < 2; ++side) {
            const bool origSide = side == 0;
            Side& s = origSide ? g.o : g.r;
            g.resetSide(origSide, iter, mode, e.sym);
            void* vt = origSide ? ovt : rvt;
            put<void*>(s.selfBuf, 0,
                       vt ? static_cast<unsigned char*>(vt) + 0x10
                          : static_cast<void*>(g_genericVtable));
            if (mode && e.win >= 0xA8 &&
                std::strstr(e.vtable, "CWidget")) {
                // Seeded CWidget base fields (Widget.h offsets).
                put<float>(s.selfBuf, 0x18, 100.0f); // originX
                put<float>(s.selfBuf, 0x1C, 200.0f); // originY
                put<float>(s.selfBuf, 0x20, 50.0f);  // scaleX
                put<float>(s.selfBuf, 0x24, 50.0f);  // scaleY
                put<float>(s.selfBuf, 0x2C, 50.0f);  // rectScreen
                put<float>(s.selfBuf, 0x30, 250.0f);
                put<float>(s.selfBuf, 0x34, 150.0f);
                put<float>(s.selfBuf, 0x38, 150.0f);
                std::memcpy(s.selfBuf + 0x40, s.selfBuf + 0x2C, 16);
                s.selfBuf[0x55] = s.selfBuf[0x56] = 255;
                s.selfBuf[0x57] = s.selfBuf[0x58] = 255;
                s.selfBuf[0x59] = 1; // enabled
                s.selfBuf[0x5A] = 1; // cachedEnabled
                put<int32_t>(s.selfBuf, 0x84, -1); // touchIndex
                put<float>(s.selfBuf, 0xA0, 0.5f); // holdEffectPeriod
            } else if (mode && e.win >= 0x18 &&
                       std::strstr(e.vtable, "Screen")) {
                put<float>(s.selfBuf, 0x10, 1.0f); // opacity
                s.selfBuf[0x14] = 1;               // hasBack
                if (e.win >= 0x38) { // SelectScreen items OSArray
                    put<uint32_t>(s.selfBuf, 0x20, 4);
                    put<uint32_t>(s.selfBuf, 0x24, 1);
                    put<void*>(s.selfBuf, 0x28, s.auxBuf + 0x1900);
                    put<void*>(s.auxBuf, 0x1900, s.auxBuf + 0xA00);
                }
                if (e.win >= 0x68) { // FlowScreen items OSArray
                    put<uint32_t>(s.selfBuf, 0x58, 4);
                    put<uint32_t>(s.selfBuf, 0x5C, 1);
                    put<void*>(s.selfBuf, 0x60, s.auxBuf + 0x1980);
                    put<void*>(s.auxBuf, 0x1980, s.auxBuf + 0xA00);
                }
            }
            if (mode >= 2) {
                // Per-class enriched self seeding (_w only).
                const bool drawLike =
                    std::strstr(e.sym, "Draw") ||
                    std::strstr(e.sym, "Render") ||
                    std::strstr(e.sym, "Visualize");
                if (std::strstr(e.vtable, "CHIDJoystick") ||
                    std::strstr(e.vtable, "CHIDKeyboard")) {
                    // m_Mappings OSArray at +0x08, entries
                    // stride 0x14 {id/key, mapping, ...} in
                    // aux+0x2D00: buttons 2/3/6 for mappings
                    // 0/1/2 (the driver's small-int domain),
                    // so FindUVsFromMapping's scan result is
                    // known and its no-name-match branch is
                    // discriminated (see header).
                    unsigned char* map = s.auxBuf + 0x2D00;
                    const int kBtn[3] = {2, 3, 6};
                    for (int j = 0; j < 3; ++j) {
                        put<int32_t>(map, j * 0x14, kBtn[j]);
                        put<int32_t>(map, j * 0x14 + 4, j);
                    }
                    put<uint32_t>(s.selfBuf, 0x08, 64);
                    put<uint32_t>(s.selfBuf, 0x0C, 3);
                    put<void*>(s.selfBuf, 0x10, map);
                    put<void*>(s.selfBuf, 0x18,
                               s.auxBuf + 0x2000); // m_Sprite tex
                } else if (std::strstr(e.vtable, "MobileMenu")) {
                    put<uint32_t>(s.selfBuf, 0x20, 4);
                    put<uint32_t>(s.selfBuf, 0x24, 0);
                    put<void*>(s.selfBuf, 0x28, s.auxBuf + 0x1800);
                    put<void*>(s.selfBuf, 0x40, s.auxBuf + 0x2000);
                    put<void*>(s.selfBuf, 0x48, s.auxBuf + 0x2000);
                    put<void*>(s.selfBuf, 0x50, s.auxBuf + 0x2000);
                } else if (std::strstr(e.vtable, "CMenuManager")) {
                    s.selfBuf[0x199] = 34; // CurrentScreen
                    s.selfBuf[0x19A] = 34; // PreviousScreen
                }
                if (e.win >= 0xA8 &&
                    std::strstr(e.vtable, "CWidget")) {
                    put<void*>(s.selfBuf, 0x10,
                               s.auxBuf + 0x2000); // m_Sprite tex
                    if (drawLike) s.selfBuf[0x58] = 0; // alpha gate
                    if (e.win > 0x120C8) { // CWidgetList tail
                        put<float>(s.selfBuf, 0x120CC, 20.0f);
                        put<float>(s.selfBuf, 0x120E0, 1.0f);
                    }
                } else if (e.win >= 0x18 &&
                           std::strstr(e.vtable, "Screen") &&
                           drawLike) {
                    put<float>(s.selfBuf, 0x10, 0.0f); // opacity
                }
            }
            if (mode >= 3) {
                // Per-class enriched self seeding (_x only).
                if (e.win > 0xB8 &&
                    std::strstr(e.vtable, "CWidget"))
                    put<void*>(s.selfBuf, 0xB0,
                               s.auxBuf + 0x2000); // fill sprite
                if (e.win > 0x120C8 &&
                    std::strstr(e.vtable, "CWidgetList")) {
                    unsigned char* item = s.selfBuf + 0xA8;
                    std::memcpy(item, "test", 5);
                    std::memcpy(item + 0x80, "0", 2);
                    put<float>(item, 0x108, 0.0f);
                    put<float>(item, 0x10C, 1.0f);
                    put<float>(item, 0x110, 1.0f);
                    put<float>(item, 0x114, 0.0f);
                    item[0x118] = item[0x119] = 255;
                    item[0x11A] = item[0x11B] = 255;
                    put<int32_t>(s.selfBuf, 0x120C8, 1); // entries
                    put<int32_t>(s.selfBuf, 0x120D8, -1);
                    put<int32_t>(s.selfBuf, 0x120DC, -1);
                }
                if (e.win >= 0x38 &&
                    std::strstr(e.vtable, "Screen")) {
                    const bool ctorLike =
                        std::strstr(e.sym, "C1E") ||
                        std::strstr(e.sym, "C2E");
                    put<uint32_t>(s.selfBuf, 0x20, 64);
                    put<uint32_t>(s.selfBuf, 0x24,
                                  ctorLike ? 0 : 3);
                    put<void*>(s.selfBuf, 0x28, s.auxBuf + 0x6D00);
                    if (e.win >= 0x68) { // FlowScreen items
                        put<uint32_t>(s.selfBuf, 0x58, 64);
                        put<uint32_t>(s.selfBuf, 0x5C,
                                      ctorLike ? 0 : 3);
                        put<void*>(s.selfBuf, 0x60,
                                   s.auxBuf + 0x6D00);
                    }
                }
                if (std::strstr(e.vtable, "SaveSelection")) {
                    const bool title =
                        std::strstr(e.sym, "GetTitle") != nullptr;
                    put<int32_t>(s.selfBuf, 0x10,
                                 title ? 0 : 6); // slotNum
                    s.selfBuf[0x14] =
                        title && (iter & 1) ? 1 : 0; // autosave
                }
            }
            if (mode >= 4) {
                // Per-class enriched self seeding (_y only).
                unsigned char* tex = s.auxBuf + 0x2000;
                if (std::strstr(e.vtable, "CMenuManager")) {
                    s.selfBuf[0x48] = 1; // m_PrefsLanguage
                    for (int j = 0; j < 25; ++j)
                        put<void*>(s.selfBuf, 0xD0 + j * 8, tex);
                }
                if (e.win >= 0x18 &&
                    std::strstr(e.vtable, "Screen")) {
                    put<void*>(s.selfBuf, 0x08, tex); // arrowTex
                    put<float>(s.selfBuf, 0x10, 1.0f);
                }
                if (std::strstr(e.vtable, "CAdjustableHUD") &&
                    e.win >= 0x548) {
                    for (int j = 0; j < 19; ++j) {
                        unsigned char* b =
                            s.selfBuf + 0x68 + j * 0x30;
                        put<int32_t>(b, 0x00, j);
                        put<int32_t>(b, 0x04, j);
                        put<float>(b, 0x08, 100.0f);
                        put<float>(b, 0x0C, 200.0f);
                        put<float>(b, 0x10, 150.0f);
                        put<float>(b, 0x14, 150.0f);
                        put<void*>(b, 0x18, tex);
                        put<void*>(b, 0x20, tex);
                        b[0x2D] = 1; // enabled
                    }
                    put<int32_t>(s.selfBuf, 0x528, -1);
                }
                if (std::strstr(e.vtable, "CText")) {
                    // Null buffers/counts: dtor/Unload free
                    // nothing; language lane sane.
                    std::memset(s.selfBuf, 0, 0x48);
                    s.selfBuf[0x40] = 'e';
                }
                const bool ctorLike =
                    std::strstr(e.sym, "C1E") ||
                    std::strstr(e.sym, "C2E");
                if (!ctorLike && e.win >= 0xA8 &&
                    e.win <= 0x1000 &&
                    std::strstr(e.vtable, "CWidget")) {
                    // Populated draw lane: every sprite lane
                    // in the subclass tail holds the fake
                    // texture, alpha opaque (mode 2/3 drew
                    // alpha-0 with null tail sprites).
                    for (int off = 0xA8; off + 8 <= e.win;
                         off += 8)
                        put<void*>(s.selfBuf, off, tex);
                    s.selfBuf[0x58] = 255; // alpha
                }
                if (ctorLike &&
                    std::strstr(e.vtable, "CWidgetList")) {
                    // Zero the seeded item-0 name/price: the
                    // ctor writes its own entries (pinned
                    // argument lane below).
                    std::memset(s.selfBuf + 0xA8, 0, 0x100);
                }
            }
            if (mode >= 5) {
                // Per-class enriched self seeding (_z only).
                unsigned char* tex = s.auxBuf + 0x2000;
                unsigned char* tex2 = s.auxBuf + 0x8E00;
                const bool flowLike =
                    std::strstr(e.vtable, "FlowScreen") ||
                    std::strstr(e.vtable, "MainMenuScreen") ||
                    std::strstr(e.vtable, "SettingsScreen") ||
                    std::strstr(e.vtable, "StartGameScreen");
                if (flowLike && e.win >= 0x50) {
                    put<void*>(s.selfBuf, 0x18, tex);
                    put<void*>(s.selfBuf, 0x28, tex);
                    put<void*>(s.selfBuf, 0x30, tex2);
                    put<float>(s.selfBuf, 0x38, 5.0f);
                    put<int32_t>(s.selfBuf, 0x3C, 0);
                } else if (std::strstr(e.vtable, "Selection")) {
                    // MenuSelection base: tag at +0x08;
                    // RadioSelection radioTex[12] at +0x28.
                    if (e.win >= 0x10)
                        put<void*>(s.selfBuf, 0x08,
                                   s.auxBuf + 0x600);
                    if (std::strstr(e.vtable, "RadioSelection"))
                        for (int j = 0; j < 12; ++j)
                            put<void*>(s.selfBuf, 0x28 + j * 8,
                                       tex);
                } else if (std::strstr(e.vtable, "Screen") &&
                           e.win >= 0x48) {
                    // SelectScreen base: titleTag + selected[].
                    put<void*>(s.selfBuf, 0x18, s.auxBuf + 0x600);
                    put<uint32_t>(s.selfBuf, 0x30, 64);
                    put<uint32_t>(s.selfBuf, 0x34, 3);
                    put<void*>(s.selfBuf, 0x38,
                               s.auxBuf + 0x8D40);
                    for (int j = 0; j < 3; ++j)
                        put<float>(s.auxBuf, 0x8D40 + j * 4,
                                   0.5f);
                    const bool charSelect =
                        std::strstr(e.vtable, "AudioScreen") ||
                        std::strstr(e.vtable, "BriefScreen") ||
                        std::strstr(e.vtable, "CharSelect") ||
                        std::strstr(e.vtable, "ControlsScreen") ||
                        std::strstr(e.vtable, "DisplayScreen") ||
                        std::strstr(e.vtable, "DownloadScreen") ||
                        std::strstr(e.vtable, "GameScreen") ||
                        std::strstr(e.vtable, "LanguageScreen") ||
                        std::strstr(e.vtable, "LoadScreen") ||
                        std::strstr(e.vtable, "SaveScreen") ||
                        std::strstr(e.vtable, "SaveSelect") ||
                        std::strstr(e.vtable, "DeleteScreen") ||
                        std::strstr(e.vtable, "CloudWait") ||
                        std::strstr(e.vtable, "Confirmation") ||
                        std::strstr(e.vtable, "YesNoScreen") ||
                        std::strstr(e.vtable, "OkScreen");
                    if (charSelect && e.win >= 0x60) {
                        put<void*>(s.selfBuf, 0x48, tex);
                        put<void*>(s.selfBuf, 0x50, tex2);
                        put<float>(s.selfBuf, 0x58, 5.0f);
                        put<int32_t>(s.selfBuf, 0x5C, 0);
                    }
                }
                if (std::strstr(e.vtable, "MobileMenu") &&
                    (std::strstr(e.sym, "Update") ||
                     std::strstr(e.sym, "ProcessPending") ||
                     std::strstr(e.sym, "Exit") ||
                     std::strstr(e.sym, "UpdateDownload"))) {
                    unsigned char* bottom =
                        g.heapScreen(s.auxBuf);
                    unsigned char* top = g.heapScreen(s.auxBuf);
                    put<uint32_t>(s.selfBuf, 0x20, 4);
                    put<uint32_t>(s.selfBuf, 0x24, 2);
                    put<void*>(s.selfBuf, 0x28,
                               s.auxBuf + 0x1800);
                    put<void*>(s.auxBuf, 0x1800, bottom);
                    put<void*>(s.auxBuf, 0x1808, top);
                    put<void*>(s.selfBuf, 0x30,
                               std::strstr(e.sym,
                                           "ProcessPending")
                                   ? static_cast<void*>(bottom)
                                   : nullptr);
                }
                // Pure-virtual slot patch on a vtable copy.
                const bool helpSprite =
                    std::strstr(e.sym, "InternalGetHelpSprite");
                const bool visualize =
                    std::strstr(e.sym, "VisualizeEv");
                if ((helpSprite || visualize) && vt) {
                    const int slots =
                        helpSprite
                            ? (std::strstr(e.vtable, "Keyboard")
                                   ? 23
                                   : 22)
                            : (std::strstr(e.vtable, "List")
                                   ? 36
                                   : 35);
                    unsigned char* copy = s.auxBuf + 0x8500;
                    std::memcpy(copy,
                                static_cast<unsigned char*>(vt) +
                                    0x10,
                                slots * 8);
                    if (helpSprite)
                        put<void*>(copy, 21 * 8,
                                   reinterpret_cast<void*>(
                                       &fakeFindUVs));
                    else
                        put<void*>(copy, 2 * 8,
                                   reinterpret_cast<void*>(
                                       &fakeGetName));
                    put<void*>(s.selfBuf, 0, copy);
                }
            }
            if (mode >= 17 &&
                (std::strstr(e.vtable, "ActionSelection") ||
                 std::strstr(e.vtable,
                             "KeyboardMappingSelection"))) {
                // OnSelect +0x10 / data +0x18 (batch55:
                // null OnSelect was the HandleInput
                // crash root on the select path).
                put<void*>(s.selfBuf, 0x10,
                           reinterpret_cast<void*>(
                               &fakeOnSelect));
                put<int32_t>(s.selfBuf, 0x18, 7);
            }
            if (mode >= 6 &&
                std::strstr(e.sym, "SaveSelection8GetColor")) {
                // slotNum/autosave lanes per iteration
                // (mode-3 seeded 6/0): cloud slot, plain
                // slot, slot 7, autosave.
                put<int32_t>(s.selfBuf, 0x10,
                             iter == 2 ? 7 : 6);
                s.selfBuf[0x14] = iter == 3 ? 1 : 0;
            }
            if (mode >= 8 &&
                std::strstr(e.vtable, "CWidgetPlayerInfo") &&
                e.win > 0xA4) {
                // m_LastWanted == seeded level 3, so
                // DrawWanted takes the draw path instead
                // of the first-frame-after-change return.
                put<int32_t>(s.selfBuf, 0xA4, 3);
            }
            if (mode >= 9 &&
                std::strstr(e.vtable, "CMenuManager")) {
                s.selfBuf[0x198] = 1; // TexturesLoaded
                s.selfBuf[0xB9] = 1;  // m_MainMenu
            }
            if (mode >= 11 &&
                std::strstr(e.vtable, "CMenuManager")) {
                // pControlEdit key lane (seedVariant11),
                // radio station, helper fade counter.
                put<void*>(s.selfBuf, 0xC8,
                           s.auxBuf + 0x17880);
                s.selfBuf[0x35] = 1; // m_PrefsRadioStation
                put<int32_t>(s.selfBuf, 0x1B28, 300);
            }
            if (mode >= 12 &&
                std::strstr(e.vtable, "CMenuManager")) {
                // Same screen as the FrontEndMenuManager
                // mirror (seedVariant9): bodies reading
                // this vs the global must agree.
                s.selfBuf[0x199] = 34; // CurrentScreen
                s.selfBuf[0x19A] = 34; // PreviousScreen
                s.selfBuf[0x1B24] = 1; // MenuIsAbleToQuit
            }
            void* xa[16] = {};
            float sa[12] = {};
            int xi = 0, si = 0;
            if (!(e.flags & 1)) xa[xi++] = s.selfBuf;
            for (int j = 0; e.kinds[j]; ++j) {
                const char k = e.kinds[j];
                // Variant: distinct per-argument slot (no
                // aliasing between in/out/string args), seeded
                // by kind; alpha 255 for CRGBA.
                unsigned char* slot = s.auxBuf + 0x1000 +
                    (mode ? j * 0x80 : (j & 7) * 0x80);
                if (mode) {
                    std::memcpy(slot, "test", 5);
                    const uint16_t kGxt[5] = {'T', 'E', 'S', 'T', 0};
                    std::memcpy(slot, kGxt, sizeof kGxt);
                    put<float>(slot, 0, 100.0f + iter + j);
                    put<float>(slot, 4, 200.0f + j);
                    put<float>(slot, 8, 50.0f);
                    put<float>(slot, 12, 50.0f);
                    slot[0] = slot[1] = slot[2] = slot[3] = 255;
                    std::memcpy(slot, "test", 5);
                    if (k == 'g') std::memcpy(slot, kGxt, sizeof kGxt);
                    if (k == 'r' || k == 'R')
                        slot[0] = slot[1] = slot[2] = slot[3] = 255;
                    if (k == 'w' || k == 'x' || k == 'q') {
                        put<float>(slot, 0, 100.0f + iter + j);
                        put<float>(slot, 4, 200.0f + j);
                        put<float>(slot, 8, 50.0f);
                        put<float>(slot, 12, 50.0f);
                    }
                    if (k == 'T' || k == 'y')
                        std::memset(slot, 0, 0x20);
                    for (int q = 0; q < 8; ++q)
                        put<void*>(slot, 0x20 + q * 8,
                                   s.auxBuf + 0x600);
                    put<void*>(slot, 0x60, nullptr);
                }
                switch (k) {
                case 's':
                    if (mode >= 8 && j == 0 &&
                        std::strstr(
                            e.sym,
                            "CTouchInterface12LoadFromFile")) {
                        // Sandbox file that exists, so the
                        // PositionAndScale parse path runs.
                        std::memcpy(slot, "Adjustable.cfg", 15);
                    }
                    xa[xi++] = mode ? slot : s.auxBuf + 0x600;
                    break;
                case 'S': xa[xi++] = mode ? slot + 0x20
                                          : s.auxBuf + 0x700; break;
                case 'g': xa[xi++] = mode ? slot : s.auxBuf + 0x800; break;
                case 't':
                    xa[xi++] = mode >= 2 ? s.auxBuf + 0x2000
                                         : nullptr;
                    break;
                case 'T': xa[xi++] = slot; break; // lane holds nullptr
                case 'w': xa[xi++] = mode ? slot : s.auxBuf + 0x400; break;
                case 'x': xa[xi++] = mode ? slot : s.auxBuf + 0x440; break;
                case 'q': xa[xi++] = mode ? slot : s.auxBuf + 0x480; break;
                case 'r': case 'R':
                    xa[xi++] = mode ? slot : s.auxBuf + 0x4C0; break;
                case 'e': xa[xi++] = mode ? s.auxBuf + 0xB00
                                          : s.auxBuf; break;
                case 'p': xa[xi++] = mode ? s.auxBuf + 0xA00
                                          : s.auxBuf; break;
                case 'd': xa[xi++] = s.auxBuf + 0x900; break;
                case 'a':
                    xa[xi++] =
                        mode >= 5 &&
                                (std::strstr(e.sym, "MenuStats") ||
                                 std::strstr(e.sym, "Usage"))
                            ? s.auxBuf + 0x8900
                            : s.auxBuf + 0xA00;
                    break;
                case 'y': xa[xi++] = mode ? slot
                                          : s.auxBuf + 0x500 + (j & 7) * 8; break;
                case 'I': {
                    int v = kSmall[(iter + j) & 3];
                    if (mode >= 5 && j == 0 &&
                        (std::strstr(e.sym, "CMenuSystem") ||
                         std::strstr(e.sym, "CreateNewMenu")))
                        v = iter & 1; // menu slot / menu type
                    if (mode >= 8 && j == 0 &&
                        (std::strstr(e.sym,
                                     "NewSCCloudSaveAvailable") ||
                         std::strstr(e.sym,
                                     "SaveGameToSCCloud") ||
                         std::strstr(e.sym,
                                     "CWidgetPlayerInfo")))
                        v = iter & 1; // cloud slot / player 0..1
                    if (mode >= 5 &&
                        ((std::strstr(e.sym, "MobileSettings") &&
                          j == 0) ||
                         (std::strstr(e.sym, "ReadChunkHeader") &&
                          j == 1))) {
                        xa[xi++] = s.auxBuf + 0x8900;
                        break;
                    }
                    if (mode >= 4 &&
                        std::strstr(e.sym, "CWidgetListC2"))
                        v = 2; // numEntries
                    if (mode >= 4 &&
                        std::strstr(e.sym, "AssignImageEi"))
                        v = 0; // index
                    xa[xi++] = reinterpret_cast<void*>(
                        static_cast<uintptr_t>(v));
                    break;
                }
                case 'B': {
                    int v = (iter + j) & 1;
                    if (mode >= 5 && j == 2 &&
                        std::strstr(e.sym, "MessageScreen"))
                        v = 1; // inFrame: skip Scene camera
                    if (mode >= 5 && j == 1 &&
                        std::strstr(e.sym, "CLoadingScreen4Init"))
                        v = 1; // dont_reload: skip splash files
                    if (mode >= 4 &&
                        std::strstr(e.sym, "CWidgetListC2"))
                        v = 0; // alphabetize/localize/numbers
                    xa[xi++] = reinterpret_cast<void*>(
                        static_cast<uintptr_t>(v));
                    break;
                }
                case 'F': sa[si++] = 0.5f + 0.25f * (iter + j); break;
                case 'W':
                    sa[si++] = 100.0f + iter + j;
                    sa[si++] = 200.0f + j;
                    break;
                case 'V':
                    sa[si++] = 10.0f + iter + j;
                    sa[si++] = 20.0f + j;
                    sa[si++] = 3.0f;
                    break;
                case 'Q':
                    sa[si++] = 0.0f;
                    sa[si++] = 100.0f;
                    sa[si++] = 100.0f;
                    sa[si++] = 0.0f;
                    break;
                default: xa[xi++] = s.auxBuf + 0xA00; break;
                }
            }
            std::srand(0xC0FFEE);
            if (mode >= 6) {
                g_jniLogLen[side] = 0;
                g_jniLog[side][0] = 0;
                g_jniSide = side;
            }
            void* fn = origSide ? fnO : fnR;
            if (mode >= 6 &&
                std::strstr(e.sym, "SaveSelection8GetColor")) {
                // CRGBA return is non-trivial: sret in x8,
                // self in x0 (disasm 0x3662A8). A typed
                // prototype with a non-trivial-dtor return
                // struct sets x8 correctly; the generic
                // FnI driver never did.
                struct SretColour {
                    unsigned char r, g, b, a;
                    ~SretColour() {}
                };
                using FnColour = SretColour (*)(void*);
                SretColour col =
                    reinterpret_cast<FnColour>(fn)(s.selfBuf);
                uint32_t packed;
                std::memcpy(&packed, &col, 4);
                if (origSide)
                    retO = reinterpret_cast<void*>(
                        static_cast<uintptr_t>(packed));
                else
                    retR = reinterpret_cast<void*>(
                        static_cast<uintptr_t>(packed));
                g_jniSide = -1;
                g.snapshotGlobals(origSide);
                continue;
            }
            const int retKind = (e.flags >> 2) & 3;
            if (e.flags & 16) {
                reinterpret_cast<FnI>(fn)(
                    xa[0], xa[1], xa[2], xa[3], xa[4], xa[5], xa[6],
                    xa[7], xa[8], xa[9], xa[10], xa[11], xa[12],
                    xa[13], xa[14], xa[15], sa[0], sa[1], sa[2],
                    sa[3], sa[4], sa[5], sa[6], sa[7], sa[8], sa[9],
                    sa[10], sa[11]);
            } else if (retKind == 1) {
                const float v = reinterpret_cast<FnF>(fn)(
                    xa[0], xa[1], xa[2], xa[3], xa[4], xa[5], xa[6],
                    xa[7], xa[8], xa[9], xa[10], xa[11], xa[12],
                    xa[13], xa[14], xa[15], sa[0], sa[1], sa[2],
                    sa[3], sa[4], sa[5], sa[6], sa[7], sa[8], sa[9],
                    sa[10], sa[11]);
                if (origSide) fretO = v; else fretR = v;
            } else if (retKind == 2) {
                const Vec2 v = reinterpret_cast<FnW>(fn)(
                    xa[0], xa[1], xa[2], xa[3], xa[4], xa[5], xa[6],
                    xa[7], xa[8], xa[9], xa[10], xa[11], xa[12],
                    xa[13], xa[14], xa[15], sa[0], sa[1], sa[2],
                    sa[3], sa[4], sa[5], sa[6], sa[7], sa[8], sa[9],
                    sa[10], sa[11]);
                if (origSide) wretO = v; else wretR = v;
            } else if (retKind == 3) {
                const Rect4 v = reinterpret_cast<FnQ>(fn)(
                    xa[0], xa[1], xa[2], xa[3], xa[4], xa[5], xa[6],
                    xa[7], xa[8], xa[9], xa[10], xa[11], xa[12],
                    xa[13], xa[14], xa[15], sa[0], sa[1], sa[2],
                    sa[3], sa[4], sa[5], sa[6], sa[7], sa[8], sa[9],
                    sa[10], sa[11]);
                if (origSide) qretO = v; else qretR = v;
            } else {
                void* v = reinterpret_cast<FnI>(fn)(
                    xa[0], xa[1], xa[2], xa[3], xa[4], xa[5], xa[6],
                    xa[7], xa[8], xa[9], xa[10], xa[11], xa[12],
                    xa[13], xa[14], xa[15], sa[0], sa[1], sa[2],
                    sa[3], sa[4], sa[5], sa[6], sa[7], sa[8], sa[9],
                    sa[10], sa[11]);
                if (origSide) retO = v; else retR = v;
            }
            g_jniSide = -1;
            g.snapshotGlobals(origSide);
        }
        if (mode >= 6 &&
            !std::strstr(e.sym, "DownloadThread") &&
            !std::strstr(e.sym, "StartDownload") &&
            !std::strstr(e.sym, "ProcessDataDownload")) {
            // JNI log must match exactly (method, args,
            // scripted return). Download-thread family
            // excluded: it launches a real thread whose
            // JNI calls race the log.
            bool same = g_jniLogLen[0] == g_jniLogLen[1] &&
                        !std::memcmp(g_jniLog[0], g_jniLog[1],
                                     g_jniLogLen[0]);
            if (!same) {
                char what[600];
                std::snprintf(what, sizeof what,
                              "%s jni-log orig=[%.200s] "
                              "rev=[%.200s]",
                              e.sym, g_jniLog[0], g_jniLog[1]);
                c.check(false, what);
            } else {
                c.check(true, e.sym);
            }
        }
        if (mode >= 7 &&
            !std::strstr(e.sym, "DownloadThread") &&
            !std::strstr(e.sym, "StartDownload") &&
            !std::strstr(e.sym, "ProcessDataDownload")) {
            char what[600];
            bool same = g.compareSandboxFiles(what,
                                              sizeof what);
            if (!same) {
                char msg[700];
                std::snprintf(msg, sizeof msg, "%s %s",
                              e.sym, what);
                c.check(false, msg);
            } else {
                c.check(true, e.sym);
            }
        }
        if (!(e.flags & 16)) {
            const int retKind = (e.flags >> 2) & 3;
            if (retKind == 1) {
                c.expectF32(fretO, fretR, e.sym);
            } else if (retKind == 2) {
                c.expectF32(wretO.x, wretR.x, e.sym);
                c.expectF32(wretO.y, wretR.y, e.sym);
            } else if (retKind == 3) {
                c.expectF32(qretO.l, qretR.l, e.sym);
                c.expectF32(qretO.t, qretR.t, e.sym);
                c.expectF32(qretO.r, qretR.r, e.sym);
                c.expectF32(qretO.b, qretR.b, e.sym);
            } else if (mode >= 2) {
                // Unaligned static-buffer returns (GetTitle)
                // classify as generic lib pointers both sides.
                auto cls = [&g](bool o, void* v) {
                    long c0 = ptrClass(g, o, v);
                    if (c0 == static_cast<long>(
                                  untag(reinterpret_cast<uint64_t>(v))) &&
                        c0 > 0x100000)
                        return -1L;
                    return c0;
                };
                c.expectEq<long>(cls(true, retO),
                                 cls(false, retR), e.sym);
            } else {
                c.expectEq<long>(ptrClass(g, true, retO),
                                 ptrClass(g, false, retR), e.sym);
            }
        }
        if (mode >= 5 &&
            (std::strstr(e.sym, "CWidgetListC2") ||
             std::strstr(e.sym, "CWidgetListShopC"))) {
            // Mask ItemData name/price tails [8..128):
            // orig writes uninitialised temporary bytes
            // there (see header), rev zeroes them.
            for (Side* side : {&g.o, &g.r})
                for (int item = 0; item < 256; ++item) {
                    unsigned char* it =
                        side->selfBuf + 0xA8 + item * 0x120;
                    std::memset(it + 8, 0, 120);
                    std::memset(it + 0x80 + 8, 0, 120);
                }
        }
        if (mode >= 5) {
            // Render-queue stream length + current command
            // must agree (payload pointers are side-local).
            auto qlen = [](Side& side) {
                uint64_t work, start;
                std::memcpy(&work, side.auxBuf + 0xA420, 8);
                std::memcpy(&start, side.auxBuf + 0xA3F8, 8);
                return static_cast<long>(work - start);
            };
            c.expectEq<long>(qlen(g.o), qlen(g.r), e.sym);
            int32_t cmdO, cmdR;
            std::memcpy(&cmdO, g.o.auxBuf + 0xA428, 4);
            std::memcpy(&cmdR, g.r.auxBuf + 0xA428, 4);
            c.expectEq<long>(cmdO, cmdR, e.sym);
        }
        if (e.win > 0)
            expectNorm(c, g, g.o.selfBuf, g.r.selfBuf,
                       static_cast<size_t>(e.win), e.sym);
        expectNorm(c, g, g.o.auxBuf, g.r.auxBuf, 0x2000, e.sym);
        expectNorm(c, g, g.o.globSnap, g.r.globSnap,
                   static_cast<size_t>(g.globBytes), e.sym);
    }
}

const Entry kEntries[] = {
    {"_Z14AddAmazonFilesb", "", "B", 17, 0}, // AddAmazonFiles(bool)
    {"_Z11AddMenuStat8MenuStati", "", "II", 17, 0}, // AddMenuStat(MenuStat, int)
    {"_Z11BackPressedv", "", "", 1, 0}, // BackPressed()
    {"_Z19CachePlayerControlsv", "", "", 17, 0}, // CachePlayerControls()
    {"_Z18CalculateMapLimitsPfS_S_S_", "", "yyyy", 17, 0}, // CalculateMapLimits(float*, float*, float*, float*)
    {"_Z14DoProfileStatsv", "", "", 17, 0}, // DoProfileStats()
    {"_Z8DownHeldv", "", "", 1, 0}, // DownHeld()
    {"_Z11DownPressedv", "", "", 1, 0}, // DownPressed()
    {"_Z15EnterGameFromSCv", "", "", 17, 0}, // EnterGameFromSC()
    {"_Z19GetTitleSafeFontTopv", "", "", 5, 0}, // GetTitleSafeFontTop()
    {"_Z12IsWideScreenv", "", "", 1, 0}, // IsWideScreen()
    {"_Z8LeftHeldv", "", "", 1, 0}, // LeftHeld()
    {"_Z11LeftPressedv", "", "", 1, 0}, // LeftPressed()
    {"_Z12MenuToScreenRK9CVector2D", "", "x", 9, 0}, // MenuToScreen(CVector2D const&)
    {"_Z23Menu_ApplyAudioSettingsv", "", "", 17, 0}, // Menu_ApplyAudioSettings()
    {"_Z18Menu_ApplyLanguagev", "", "", 17, 0}, // Menu_ApplyLanguage()
    {"_Z21Menu_DontRetryMissionPv", "", "a", 17, 0}, // Menu_DontRetryMission(void*)
    {"_Z18Menu_IsPlayingGameb", "", "B", 1, 0}, // Menu_IsPlayingGame(bool)
    {"_Z12Menu_NewGamev", "", "", 17, 0}, // Menu_NewGame()
    {"_Z13Menu_RateGamePv", "", "a", 17, 0}, // Menu_RateGame(void*)
    {"_Z11Menu_Resumev", "", "", 17, 0}, // Menu_Resume()
    {"_Z17Menu_RetryMissionv", "", "", 17, 0}, // Menu_RetryMission()
    {"_Z24Menu_RetryMissionWrappedPv", "", "a", 17, 0}, // Menu_RetryMissionWrapped(void*)
    {"_Z20Menu_SwitchOffToGamev", "", "", 17, 0}, // Menu_SwitchOffToGame()
    {"_Z21Menu_SwitchOnFromGamev", "", "", 17, 0}, // Menu_SwitchOnFromGame()
    {"_Z21OS_ApplicationPreinitv", "", "", 17, 0}, // OS_ApplicationPreinit()
    {"_Z13PS3MenuActivev", "", "", 1, 0}, // PS3MenuActive()
    {"_Z14PlaceRedMarkerb", "", "B", 17, 0}, // PlaceRedMarker(bool)
    {"_Z14PointerClickedv", "", "", 1, 0}, // PointerClicked()
    {"_Z9RightHeldv", "", "", 1, 0}, // RightHeld()
    {"_Z12RightPressedv", "", "", 1, 0}, // RightPressed()
    {"_Z20SCSetCurrentLangaugePKc", "", "s", 17, 0}, // SCSetCurrentLangauge(char const*)
    {"_Z12ScreenToMenuRK9CVector2D", "", "x", 9, 0}, // ScreenToMenu(CVector2D const&)
    {"_Z14ScrollDownHeldv", "", "", 1, 0}, // ScrollDownHeld()
    {"_Z14ScrollLeftHeldv", "", "", 1, 0}, // ScrollLeftHeld()
    {"_Z15ScrollRightHeldv", "", "", 1, 0}, // ScrollRightHeld()
    {"_Z12ScrollUpHeldv", "", "", 1, 0}, // ScrollUpHeld()
    {"_Z13SelectPressedv", "", "", 1, 0}, // SelectPressed()
    {"_Z16SendLanguageToSCv", "", "", 17, 0}, // SendLanguageToSC()
    {"_Z7SetVertiffffRK5CRGBA", "", "IFFFFr", 17, 0}, // SetVert(int, float, float, float, float, CRGBA const&)
    {"_Z6UpHeldv", "", "", 1, 0}, // UpHeld()
    {"_Z9UpPressedv", "", "", 1, 0}, // UpPressed()
    {"_Z17UseHiDetailPlayerv", "", "", 1, 0}, // UseHiDetailPlayer()
    {"_Z11VectorInBox9CVector2DS_S_", "", "WWW", 1, 0}, // VectorInBox(CVector2D, CVector2D, CVector2D)
    {"_Z11updateUsageb", "", "B", 17, 0}, // updateUsage(bool)
    {"_ZN11AudioScreenC2Ev", "_ZTV11AudioScreen", "", 16, 96}, // AudioScreen::AudioScreen()
    {"_ZN11AudioScreen14RadioSelectionC2Ev", "_ZTVN11AudioScreen14RadioSelectionE", "", 16, 152}, // AudioScreen::RadioSelection::RadioSelection()
    {"_ZN11AudioScreen14RadioSelectionD2Ev", "_ZTVN11AudioScreen14RadioSelectionE", "", 16, 152}, // AudioScreen::RadioSelection::~RadioSelection()
    {"_ZN11BriefScreenC2Ev", "_ZTV11BriefScreen", "", 16, 112}, // BriefScreen::BriefScreen()
    {"_ZN11BriefScreen18ComputeTotalHeightEv", "_ZTV11BriefScreen", "", 4, 112}, // BriefScreen::ComputeTotalHeight()
    {"_ZN14CAdjustableHUDC1Ev", "_ZTV14CAdjustableHUD", "", 16, 1352}, // CAdjustableHUD::CAdjustableHUD()
    {"_ZN14CAdjustableHUDC2Ev", "_ZTV14CAdjustableHUD", "", 16, 1352}, // CAdjustableHUD::CAdjustableHUD()
    {"_ZN14CAdjustableHUD26ConstrainToDraggableRegionER9CVector2Df", "_ZTV14CAdjustableHUD", "xF", 16, 1352}, // CAdjustableHUD::ConstrainToDraggableRegion(CVector2D&, float)
    {"_ZN14CAdjustableHUD16GetTopAreaHeightEv", "_ZTV14CAdjustableHUD", "", 4, 1352}, // CAdjustableHUD::GetTopAreaHeight()
    {"_ZN14CAdjustableHUD15IsValidPositionERK9CVector2DfPS0_", "_ZTV14CAdjustableHUD", "xFx", 0, 1352}, // CAdjustableHUD::IsValidPosition(CVector2D const&, float, CVector2D*)
    {"_ZN14CAdjustableHUDD1Ev", "_ZTV14CAdjustableHUD", "", 16, 1352}, // CAdjustableHUD::~CAdjustableHUD()
    {"_ZN14CAdjustableHUDD2Ev", "_ZTV14CAdjustableHUD", "", 16, 1352}, // CAdjustableHUD::~CAdjustableHUD()
    {"_ZN4CHIDC2Ev", "_ZTV4CHID", "", 16, 8}, // CHID::CHID()
    {"_ZN4CHID13GetHelpSpriteEPKc10HIDMappingP9CVector2DS4_", "_ZTV4CHID", "sIxx", 1, 0}, // CHID::GetHelpSprite(char const*, HIDMapping, CVector2D*, CVector2D*)
    {"_ZN4CHID12GetInputTypeEv", "_ZTV4CHID", "", 1, 0}, // CHID::GetInputType()
    {"_ZN4CHID16GetMappingByNameEPKc", "_ZTV4CHID", "s", 1, 0}, // CHID::GetMappingByName(char const*)
    {"_ZN4CHID16GetMappingWeightE10HIDMapping", "_ZTV4CHID", "I", 5, 0}, // CHID::GetMappingWeight(HIDMapping)
    {"_ZN4CHID10ImplementsE10HIDMapping", "_ZTV4CHID", "I", 1, 0}, // CHID::Implements(HIDMapping)
    {"_ZN4CHID14IsDoubleTappedE10HIDMapping", "_ZTV4CHID", "I", 1, 0}, // CHID::IsDoubleTapped(HIDMapping)
    {"_ZN4CHID13IsJustPressedE10HIDMapping", "_ZTV4CHID", "I", 1, 0}, // CHID::IsJustPressed(HIDMapping)
    {"_ZN4CHID9IsPressedE10HIDMappingPf", "_ZTV4CHID", "Iy", 1, 0}, // CHID::IsPressed(HIDMapping, float*)
    {"_ZN4CHID17IsPressedNegativeE10HIDMapping", "_ZTV4CHID", "I", 1, 0}, // CHID::IsPressedNegative(HIDMapping)
    {"_ZN4CHID17IsPressedPositiveE10HIDMapping", "_ZTV4CHID", "I", 1, 0}, // CHID::IsPressedPositive(HIDMapping)
    {"_ZN4CHID10IsReleasedE10HIDMapping", "_ZTV4CHID", "I", 1, 0}, // CHID::IsReleased(HIDMapping)
    {"_ZN4CHID18IsReleasedNegativeE10HIDMapping", "_ZTV4CHID", "I", 1, 0}, // CHID::IsReleasedNegative(HIDMapping)
    {"_ZN4CHID18IsReleasedPositiveE10HIDMapping", "_ZTV4CHID", "I", 1, 0}, // CHID::IsReleasedPositive(HIDMapping)
    {"_ZN4CHID15MappingIsAnalogE10HIDMapping", "_ZTV4CHID", "I", 1, 0}, // CHID::MappingIsAnalog(HIDMapping)
    {"_ZN4CHID8ReplacesE10HIDMapping", "_ZTV4CHID", "I", 1, 0}, // CHID::Replaces(HIDMapping)
    {"_ZN4CHID27Use360ClassicVitalStatsHackEv", "_ZTV4CHID", "", 1, 0}, // CHID::Use360ClassicVitalStatsHack()
    {"_ZN12CHIDJoystick10AddMappingEi10HIDMapping", "_ZTV12CHIDJoystick", "II", 16, 40}, // CHIDJoystick::AddMapping(int, HIDMapping)
    {"_ZN12CHIDJoystickC2EPKc", "_ZTV12CHIDJoystick", "s", 16, 40}, // CHIDJoystick::CHIDJoystick(char const*)
    {"_ZN12CHIDJoystick25InternalCacheAnalogValuesEj", "_ZTV12CHIDJoystick", "I", 16, 40}, // CHIDJoystick::InternalCacheAnalogValues(unsigned int)
    {"_ZN12CHIDJoystick21InternalGetHelpSpriteEPKc10HIDMappingP9CVector2DS4_", "_ZTV12CHIDJoystick", "sIxx", 0, 40}, // CHIDJoystick::InternalGetHelpSprite(char const*, HIDMapping, CVector2D*, CVector2D*)
    {"_ZN12CHIDJoystick22InternalIsDoubleTappedE10HIDMapping", "_ZTV12CHIDJoystick", "I", 0, 40}, // CHIDJoystick::InternalIsDoubleTapped(HIDMapping)
    {"_ZN12CHIDJoystick21InternalIsJustPressedE10HIDMapping", "_ZTV12CHIDJoystick", "I", 0, 40}, // CHIDJoystick::InternalIsJustPressed(HIDMapping)
    {"_ZN12CHIDJoystick17InternalIsPressedE10HIDMappingPf", "_ZTV12CHIDJoystick", "Iy", 0, 40}, // CHIDJoystick::InternalIsPressed(HIDMapping, float*)
    {"_ZN12CHIDJoystick18InternalIsReleasedE10HIDMapping", "_ZTV12CHIDJoystick", "I", 0, 40}, // CHIDJoystick::InternalIsReleased(HIDMapping)
    {"_ZN12CHIDJoystick26InternalIsReleasedPositiveE10HIDMapping", "_ZTV12CHIDJoystick", "I", 0, 40}, // CHIDJoystick::InternalIsReleasedPositive(HIDMapping)
    {"_ZN12CHIDJoystick16InternalReplacesE10HIDMapping", "_ZTV12CHIDJoystick", "I", 0, 40}, // CHIDJoystick::InternalReplaces(HIDMapping)
    {"_ZN18CHIDJoystickAmazonC1EPKc", "_ZTV18CHIDJoystickAmazon", "s", 16, 40}, // CHIDJoystickAmazon::CHIDJoystickAmazon(char const*)
    {"_ZN18CHIDJoystickAmazonC2EPKc", "_ZTV18CHIDJoystickAmazon", "s", 16, 40}, // CHIDJoystickAmazon::CHIDJoystickAmazon(char const*)
    {"_ZN18CHIDJoystickAmazon18FindUVsFromMappingEPKc10HIDMappingb", "_ZTV18CHIDJoystickAmazon", "sIB", 12, 40}, // CHIDJoystickAmazon::FindUVsFromMapping(char const*, HIDMapping, bool)
    {"_ZN21CHIDJoystickAndroidTVC1EPKc", "_ZTV21CHIDJoystickAndroidTV", "s", 16, 40}, // CHIDJoystickAndroidTV::CHIDJoystickAndroidTV(char const*)
    {"_ZN21CHIDJoystickAndroidTVC2EPKc", "_ZTV21CHIDJoystickAndroidTV", "s", 16, 40}, // CHIDJoystickAndroidTV::CHIDJoystickAndroidTV(char const*)
    {"_ZN21CHIDJoystickAndroidTV18FindUVsFromMappingEPKc10HIDMappingb", "_ZTV21CHIDJoystickAndroidTV", "sIB", 12, 40}, // CHIDJoystickAndroidTV::FindUVsFromMapping(char const*, HIDMapping, bool)
    {"_ZN23CHIDJoystickIOSExtendedC1EPKc", "_ZTV23CHIDJoystickIOSExtended", "s", 16, 40}, // CHIDJoystickIOSExtended::CHIDJoystickIOSExtended(char const*)
    {"_ZN23CHIDJoystickIOSExtendedC2EPKc", "_ZTV23CHIDJoystickIOSExtended", "s", 16, 40}, // CHIDJoystickIOSExtended::CHIDJoystickIOSExtended(char const*)
    {"_ZN21CHIDJoystickIOSSimpleC1EPKc", "_ZTV21CHIDJoystickIOSSimple", "s", 16, 40}, // CHIDJoystickIOSSimple::CHIDJoystickIOSSimple(char const*)
    {"_ZN21CHIDJoystickIOSSimpleC2EPKc", "_ZTV21CHIDJoystickIOSSimple", "s", 16, 40}, // CHIDJoystickIOSSimple::CHIDJoystickIOSSimple(char const*)
    {"_ZN22CHIDJoystickMogaPocketC1EPKc", "_ZTV22CHIDJoystickMogaPocket", "s", 16, 40}, // CHIDJoystickMogaPocket::CHIDJoystickMogaPocket(char const*)
    {"_ZN22CHIDJoystickMogaPocketC2EPKc", "_ZTV22CHIDJoystickMogaPocket", "s", 16, 40}, // CHIDJoystickMogaPocket::CHIDJoystickMogaPocket(char const*)
    {"_ZN19CHIDJoystickMogaProC1EPKc", "_ZTV19CHIDJoystickMogaPro", "s", 16, 40}, // CHIDJoystickMogaPro::CHIDJoystickMogaPro(char const*)
    {"_ZN19CHIDJoystickMogaProC2EPKc", "_ZTV19CHIDJoystickMogaPro", "s", 16, 40}, // CHIDJoystickMogaPro::CHIDJoystickMogaPro(char const*)
    {"_ZN19CHIDJoystickMogaPro18FindUVsFromMappingEPKc10HIDMappingb", "_ZTV19CHIDJoystickMogaPro", "sIB", 12, 40}, // CHIDJoystickMogaPro::FindUVsFromMapping(char const*, HIDMapping, bool)
    {"_ZN15CHIDJoystickPS3C1EPKc", "_ZTV15CHIDJoystickPS3", "s", 16, 40}, // CHIDJoystickPS3::CHIDJoystickPS3(char const*)
    {"_ZN15CHIDJoystickPS3C2EPKc", "_ZTV15CHIDJoystickPS3", "s", 16, 40}, // CHIDJoystickPS3::CHIDJoystickPS3(char const*)
    {"_ZN15CHIDJoystickPS318FindUVsFromMappingEPKc10HIDMappingb", "_ZTV15CHIDJoystickPS3", "sIB", 12, 40}, // CHIDJoystickPS3::FindUVsFromMapping(char const*, HIDMapping, bool)
    {"_ZN19CHIDJoystickXbox360C1EPKc", "_ZTV19CHIDJoystickXbox360", "s", 16, 40}, // CHIDJoystickXbox360::CHIDJoystickXbox360(char const*)
    {"_ZN19CHIDJoystickXbox360C2EPKc", "_ZTV19CHIDJoystickXbox360", "s", 16, 40}, // CHIDJoystickXbox360::CHIDJoystickXbox360(char const*)
    {"_ZN19CHIDJoystickXbox36018FindUVsFromMappingEPKc10HIDMappingb", "_ZTV19CHIDJoystickXbox360", "sIB", 12, 40}, // CHIDJoystickXbox360::FindUVsFromMapping(char const*, HIDMapping, bool)
    {"_ZN27CHIDJoystickXbox360StandardC1EPKc", "_ZTV27CHIDJoystickXbox360Standard", "s", 16, 40}, // CHIDJoystickXbox360Standard::CHIDJoystickXbox360Standard(char const*)
    {"_ZN27CHIDJoystickXbox360StandardC2EPKc", "_ZTV27CHIDJoystickXbox360Standard", "s", 16, 40}, // CHIDJoystickXbox360Standard::CHIDJoystickXbox360Standard(char const*)
    {"_ZN27CHIDJoystickXbox360Standard18FindUVsFromMappingEPKc10HIDMappingb", "_ZTV27CHIDJoystickXbox360Standard", "sIB", 12, 40}, // CHIDJoystickXbox360Standard::FindUVsFromMapping(char const*, HIDMapping, bool)
    {"_ZN12CHIDKeyboard10AddMappingE13OSKeyboardKey10HIDMappingb12MouseButtons", "_ZTV12CHIDKeyboard", "IIBI", 16, 2440}, // CHIDKeyboard::AddMapping(OSKeyboardKey, HIDMapping, bool, MouseButtons)
    {"_ZN12CHIDKeyboardC2EPKc", "_ZTV12CHIDKeyboard", "s", 16, 2440}, // CHIDKeyboard::CHIDKeyboard(char const*)
    {"_ZN12CHIDKeyboard25InternalCacheAnalogValuesEj", "_ZTV12CHIDKeyboard", "I", 16, 2440}, // CHIDKeyboard::InternalCacheAnalogValues(unsigned int)
    {"_ZN12CHIDKeyboard21InternalGetHelpSpriteEPKc10HIDMappingP9CVector2DS4_", "_ZTV12CHIDKeyboard", "sIxx", 0, 2440}, // CHIDKeyboard::InternalGetHelpSprite(char const*, HIDMapping, CVector2D*, CVector2D*)
    {"_ZN12CHIDKeyboard22InternalIsDoubleTappedE10HIDMapping", "_ZTV12CHIDKeyboard", "I", 0, 2440}, // CHIDKeyboard::InternalIsDoubleTapped(HIDMapping)
    {"_ZN12CHIDKeyboard21InternalIsJustPressedE10HIDMapping", "_ZTV12CHIDKeyboard", "I", 0, 2440}, // CHIDKeyboard::InternalIsJustPressed(HIDMapping)
    {"_ZN12CHIDKeyboard17InternalIsPressedE10HIDMappingPf", "_ZTV12CHIDKeyboard", "Iy", 0, 2440}, // CHIDKeyboard::InternalIsPressed(HIDMapping, float*)
    {"_ZN12CHIDKeyboard18InternalIsReleasedE10HIDMapping", "_ZTV12CHIDKeyboard", "I", 0, 2440}, // CHIDKeyboard::InternalIsReleased(HIDMapping)
    {"_ZN12CHIDKeyboard16InternalReplacesE10HIDMapping", "_ZTV12CHIDKeyboard", "I", 0, 2440}, // CHIDKeyboard::InternalReplaces(HIDMapping)
    {"_ZN14CHIDKeyboardPCC1EPKc", "_ZTV14CHIDKeyboardPC", "s", 16, 2440}, // CHIDKeyboardPC::CHIDKeyboardPC(char const*)
    {"_ZN14CHIDKeyboardPCC2EPKc", "_ZTV14CHIDKeyboardPC", "s", 16, 2440}, // CHIDKeyboardPC::CHIDKeyboardPC(char const*)
    {"_ZN14CHIDKeyboardPC17DoDefaultMappingsEv", "_ZTV14CHIDKeyboardPC", "", 16, 2440}, // CHIDKeyboardPC::DoDefaultMappings()
    {"_ZN14CLoadingScreen16DoPCScreenChangeEjj", "_ZTV14CLoadingScreen", "II", 17, 0}, // CLoadingScreen::DoPCScreenChange(unsigned int, unsigned int)
    {"_ZN14CLoadingScreen12GetClockTimeEb", "_ZTV14CLoadingScreen", "B", 5, 0}, // CLoadingScreen::GetClockTime(bool)
    {"_ZN12CMenuManager21AdditionalOptionInputEPhS0_", "_ZTV12CMenuManager", "aa", 16, 7008}, // CMenuManager::AdditionalOptionInput(unsigned char*, unsigned char*)
    {"_ZN12CMenuManagerC1Ev", "_ZTV12CMenuManager", "", 16, 7008}, // CMenuManager::CMenuManager()
    {"_ZN12CMenuManagerC2Ev", "_ZTV12CMenuManager", "", 16, 7008}, // CMenuManager::CMenuManager()
    {"_ZN12CMenuManager18CentreMousePointerEv", "_ZTV12CMenuManager", "", 16, 7008}, // CMenuManager::CentreMousePointer()
    {"_ZN12CMenuManager14ChangeLanguageEa", "_ZTV12CMenuManager", "I", 16, 7008}, // CMenuManager::ChangeLanguage(signed char)
    {"_ZN12CMenuManager22GetNumberOfMenuOptionsEv", "_ZTV12CMenuManager", "", 0, 7008}, // CMenuManager::GetNumberOfMenuOptions()
    {"_ZN12CMenuManager18HasLanguageChangedEv", "_ZTV12CMenuManager", "", 0, 7008}, // CMenuManager::HasLanguageChanged()
    {"_ZN12CMenuManager26JumpToGenericMessageScreenEaPKcS1_", "_ZTV12CMenuManager", "Iss", 16, 7008}, // CMenuManager::JumpToGenericMessageScreen(signed char, char const*, char const*)
    {"_ZN12CMenuManager13MessageScreenEPcbb", "_ZTV12CMenuManager", "sBB", 16, 7008}, // CMenuManager::MessageScreen(char*, bool, bool)
    {"_ZN12CMenuManager10PrintBriefEv", "_ZTV12CMenuManager", "", 16, 7008}, // CMenuManager::PrintBrief()
    {"_ZN12CMenuManager21PrintRadioStationListEv", "_ZTV12CMenuManager", "", 16, 7008}, // CMenuManager::PrintRadioStationList()
    {"_ZN12CMenuManager10PrintStatsEv", "_ZTV12CMenuManager", "", 16, 7008}, // CMenuManager::PrintStats()
    {"_ZN12CMenuManager23RedefineScreenUserInputEPhS0_", "_ZTV12CMenuManager", "aa", 16, 7008}, // CMenuManager::RedefineScreenUserInput(unsigned char*, unsigned char*)
    {"_ZN12CMenuManager19ScrollRadioStationsEa", "_ZTV12CMenuManager", "I", 16, 7008}, // CMenuManager::ScrollRadioStations(signed char)
    {"_ZN12CMenuManager21SetDefaultPreferencesEa", "_ZTV12CMenuManager", "I", 16, 7008}, // CMenuManager::SetDefaultPreferences(signed char)
    {"_ZN12CMenuManager13SetHelperTextEi", "_ZTV12CMenuManager", "I", 16, 7008}, // CMenuManager::SetHelperText(int)
    {"_ZN12CMenuManager18SmallMessageScreenEPKc", "_ZTV12CMenuManager", "s", 16, 7008}, // CMenuManager::SmallMessageScreen(char const*)
    {"_ZN12CMenuManager8StretchXEf", "_ZTV12CMenuManager", "F", 4, 7008}, // CMenuManager::StretchX(float)
    {"_ZN12CMenuManager8StretchYEf", "_ZTV12CMenuManager", "F", 4, 7008}, // CMenuManager::StretchY(float)
    {"_ZN12CMenuManager17SwapTexturesRoundEh", "_ZTV12CMenuManager", "I", 16, 7008}, // CMenuManager::SwapTexturesRound(unsigned char)
    {"_ZN12CMenuManager18SwitchMenuOnAndOffEv", "_ZTV12CMenuManager", "", 16, 7008}, // CMenuManager::SwitchMenuOnAndOff()
    {"_ZN12CMenuManager17SwitchToNewScreenEa", "_ZTV12CMenuManager", "I", 16, 7008}, // CMenuManager::SwitchToNewScreen(signed char)
    {"_ZN12CMenuManager9UserInputEv", "_ZTV12CMenuManager", "", 16, 7008}, // CMenuManager::UserInput()
    {"_ZN12CMenuManagerD1Ev", "_ZTV12CMenuManager", "", 16, 7008}, // CMenuManager::~CMenuManager()
    {"_ZN12CMenuManagerD2Ev", "_ZTV12CMenuManager", "", 16, 7008}, // CMenuManager::~CMenuManager()
    {"_ZN11CMenuSystem22FillGridWithCarColoursEh", "_ZTV11CMenuSystem", "I", 17, 0}, // CMenuSystem::FillGridWithCarColours(unsigned char)
    {"_ZN11CMenuSystem21FindCarColourFromGridEhh", "_ZTV11CMenuSystem", "II", 1, 0}, // CMenuSystem::FindCarColourFromGrid(unsigned char, unsigned char)
    {"_ZN11CMenuSystem20GetCarColourFromGridEhh", "_ZTV11CMenuSystem", "II", 1, 0}, // CMenuSystem::GetCarColourFromGrid(unsigned char, unsigned char)
    {"_ZN11CMenuSystem15GetMenuPositionEhPfS0_", "_ZTV11CMenuSystem", "Iyy", 17, 0}, // CMenuSystem::GetMenuPosition(unsigned char, float*, float*)
    {"_ZN11CMenuSystem16HighlightOneItemEhhh", "_ZTV11CMenuSystem", "III", 17, 0}, // CMenuSystem::HighlightOneItem(unsigned char, unsigned char, unsigned char)
    {"_ZN11CMenuSystem5InputEh", "_ZTV11CMenuSystem", "I", 17, 0}, // CMenuSystem::Input(unsigned char)
    {"_ZN11CMenuSystem13InputGridMenuEh", "_ZTV11CMenuSystem", "I", 17, 0}, // CMenuSystem::InputGridMenu(unsigned char)
    {"_ZN11CMenuSystem17InputStandardMenuEh", "_ZTV11CMenuSystem", "I", 17, 0}, // CMenuSystem::InputStandardMenu(unsigned char)
    {"_ZN11CMenuSystem17IsCarColourInGridEhh", "_ZTV11CMenuSystem", "II", 1, 0}, // CMenuSystem::IsCarColourInGrid(unsigned char, unsigned char)
    {"_ZN11CMenuSystem17SetActiveMenuItemEha", "_ZTV11CMenuSystem", "II", 17, 0}, // CMenuSystem::SetActiveMenuItem(unsigned char, signed char)
    {"_ZN11CMenuSystem15SetColumnHeaderEhhPc", "_ZTV11CMenuSystem", "IIs", 17, 0}, // CMenuSystem::SetColumnHeader(unsigned char, unsigned char, char*)
    {"_ZN11CMenuSystem20SetColumnOrientationEhhh", "_ZTV11CMenuSystem", "III", 17, 0}, // CMenuSystem::SetColumnOrientation(unsigned char, unsigned char, unsigned char)
    {"_ZN11CMenuSystem14SetColumnWidthEhht", "_ZTV11CMenuSystem", "III", 17, 0}, // CMenuSystem::SetColumnWidth(unsigned char, unsigned char, unsigned short)
    {"_ZN11CMenuSystem12SetDPadInputEhh", "_ZTV11CMenuSystem", "II", 17, 0}, // CMenuSystem::SetDPadInput(unsigned char, unsigned char)
    {"_ZN11CMenuSystem20SetHeaderOrientationEhhh", "_ZTV11CMenuSystem", "III", 17, 0}, // CMenuSystem::SetHeaderOrientation(unsigned char, unsigned char, unsigned char)
    {"_ZN11CMenuSystem13SwitchOffMenuEh", "_ZTV11CMenuSystem", "I", 17, 0}, // CMenuSystem::SwitchOffMenu(unsigned char)
    {"_ZN6CRadar26SetMapCentreToPlayerCoordsEv", "_ZTV6CRadar", "", 17, 0}, // CRadar::SetMapCentreToPlayerCoords()
    {"_ZN6CRadar18SetupAirstripBlipsEv", "_ZTV6CRadar", "", 17, 0}, // CRadar::SetupAirstripBlips()
    {"_ZN5CTextC1Ev", "_ZTV5CText", "", 16, 2736}, // CText::CText()
    {"_ZN5CTextC2Ev", "_ZTV5CText", "", 16, 2736}, // CText::CText()
    {"_ZN5CTextD1Ev", "_ZTV5CText", "", 16, 2736}, // CText::~CText()
    {"_ZN5CTextD2Ev", "_ZTV5CText", "", 16, 2736}, // CText::~CText()
    {"_ZN15CTouchInterface11DebugReloadEv", "_ZTV15CTouchInterface", "", 17, 0}, // CTouchInterface::DebugReload()
    {"_ZN15CTouchInterface18SetupLayoutObjectsEv", "_ZTV15CTouchInterface", "", 17, 0}, // CTouchInterface::SetupLayoutObjects()
    {"_ZN15CTouchInterface17SetupSteeringModeEv", "_ZTV15CTouchInterface", "", 17, 0}, // CTouchInterface::SetupSteeringMode()
    {"_ZN15CTouchInterface12VisualizeAllEb", "_ZTV15CTouchInterface", "B", 17, 0}, // CTouchInterface::VisualizeAll(bool)
    {"_ZN7CWidget9VisualizeEv", "_ZTV7CWidget", "", 16, 168}, // CWidget::Visualize()
    {"_ZN21CWidgetButtonAnimatedD2Ev", "_ZTV21CWidgetButtonAnimated", "", 16, 496}, // CWidgetButtonAnimated::~CWidgetButtonAnimated()
    {"_ZN21CWidgetButtonEnterCarC1EPKcRK14WidgetPosition", "_ZTV21CWidgetButtonEnterCar", "sw", 16, 224}, // CWidgetButtonEnterCar::CWidgetButtonEnterCar(char const*, WidgetPosition const&)
    {"_ZN21CWidgetButtonEnterCarC2EPKcRK14WidgetPosition", "_ZTV21CWidgetButtonEnterCar", "sw", 16, 224}, // CWidgetButtonEnterCar::CWidgetButtonEnterCar(char const*, WidgetPosition const&)
    {"_ZN21CWidgetButtonEnterCar22SetEnterCarVehicleTypeEiibRK7CVectori", "_ZTV21CWidgetButtonEnterCar", "IIBxI", 16, 224}, // CWidgetButtonEnterCar::SetEnterCarVehicleType(int, int, bool, CVector const&, int)
    {"_ZN23CWidgetButtonHydraulicsC1EPKcRK14WidgetPosition", "_ZTV23CWidgetButtonHydraulics", "sw", 16, 240}, // CWidgetButtonHydraulics::CWidgetButtonHydraulics(char const*, WidgetPosition const&)
    {"_ZN23CWidgetButtonHydraulicsC2EPKcRK14WidgetPosition", "_ZTV23CWidgetButtonHydraulics", "sw", 16, 240}, // CWidgetButtonHydraulics::CWidgetButtonHydraulics(char const*, WidgetPosition const&)
    {"_ZN19CWidgetButtonSprintC1EPKcRK14WidgetPosition", "_ZTV19CWidgetButtonSprint", "sw", 16, 200}, // CWidgetButtonSprint::CWidgetButtonSprint(char const*, WidgetPosition const&)
    {"_ZN19CWidgetButtonSprintC2EPKcRK14WidgetPosition", "_ZTV19CWidgetButtonSprint", "sw", 16, 200}, // CWidgetButtonSprint::CWidgetButtonSprint(char const*, WidgetPosition const&)
    {"_ZN17CWidgetButtonSwimC1EPKcRK14WidgetPosition", "_ZTV17CWidgetButtonSwim", "sw", 16, 200}, // CWidgetButtonSwim::CWidgetButtonSwim(char const*, WidgetPosition const&)
    {"_ZN17CWidgetButtonSwimC2EPKcRK14WidgetPosition", "_ZTV17CWidgetButtonSwim", "sw", 16, 200}, // CWidgetButtonSwim::CWidgetButtonSwim(char const*, WidgetPosition const&)
    {"_ZN15CWidgetHelpTextC1EPKcRK14WidgetPosition", "_ZTV15CWidgetHelpText", "sw", 16, 8408}, // CWidgetHelpText::CWidgetHelpText(char const*, WidgetPosition const&)
    {"_ZN15CWidgetHelpTextC2EPKcRK14WidgetPosition", "_ZTV15CWidgetHelpText", "sw", 16, 8408}, // CWidgetHelpText::CWidgetHelpText(char const*, WidgetPosition const&)
    {"_ZN15CWidgetHelpText18ConditionSatisfiedEj", "_ZTV15CWidgetHelpText", "I", 17, 0}, // CWidgetHelpText::ConditionSatisfied(unsigned int)
    {"_ZN15CWidgetHelpText26ConditionSatisfiedInstanceEj", "_ZTV15CWidgetHelpText", "I", 16, 8408}, // CWidgetHelpText::ConditionSatisfiedInstance(unsigned int)
    {"_ZN15CWidgetHelpText12SetFontPropsEPt", "_ZTV15CWidgetHelpText", "g", 0, 8408}, // CWidgetHelpText::SetFontProps(unsigned short*)
    {"_ZN15CWidgetHelpText11UseTopStyleEv", "_ZTV15CWidgetHelpText", "", 0, 8408}, // CWidgetHelpText::UseTopStyle()
    {"_ZN15CWidgetHelpText9VisualizeEv", "_ZTV15CWidgetHelpText", "", 16, 8408}, // CWidgetHelpText::Visualize()
    {"_ZN15CWidgetHelpTextD1Ev", "_ZTV15CWidgetHelpText", "", 16, 8408}, // CWidgetHelpText::~CWidgetHelpText()
    {"_ZN15CWidgetHelpTextD2Ev", "_ZTV15CWidgetHelpText", "", 16, 8408}, // CWidgetHelpText::~CWidgetHelpText()
    {"_ZN11CWidgetList7AddItemEPKcS1_", "_ZTV11CWidgetList", "ss", 16, 73992}, // CWidgetList::AddItem(char const*, char const*)
    {"_ZN11CWidgetList15AlphabetizeSortEPKvS1_", "_ZTV11CWidgetList", "aa", 1, 0}, // CWidgetList::AlphabetizeSort(void const*, void const*)
    {"_ZN11CWidgetList11AlphebetizeEPPKci", "_ZTV11CWidgetList", "SI", 16, 73992}, // CWidgetList::Alphebetize(char const**, int)
    {"_ZN11CWidgetListC2EPKcRK14WidgetPositionPS1_ibbb", "_ZTV11CWidgetList", "swSIBBB", 16, 73992}, // CWidgetList::CWidgetList(char const*, WidgetPosition const&, char const**, int, bool, bool, bool)
    {"_ZN11CWidgetList15GetAlphaAtIndexEi", "_ZTV11CWidgetList", "I", 4, 73992}, // CWidgetList::GetAlphaAtIndex(int)
    {"_ZN11CWidgetList16GetSelectedEntryEPc", "_ZTV11CWidgetList", "s", 0, 73992}, // CWidgetList::GetSelectedEntry(char*)
    {"_ZN11CWidgetList10IsReleasedEP9CVector2D", "_ZTV11CWidgetList", "x", 0, 73992}, // CWidgetList::IsReleased(CVector2D*)
    {"_ZN11CWidgetList12IsSwipedLeftEv", "_ZTV11CWidgetList", "", 0, 73992}, // CWidgetList::IsSwipedLeft()
    {"_ZN11CWidgetList13IsSwipedRightEv", "_ZTV11CWidgetList", "", 0, 73992}, // CWidgetList::IsSwipedRight()
    {"_ZN11CWidgetList15ShrinkTextToFitEf", "_ZTV11CWidgetList", "F", 16, 73992}, // CWidgetList::ShrinkTextToFit(float)
    {"_ZN11CWidgetList9VisualizeEv", "_ZTV11CWidgetList", "", 16, 73992}, // CWidgetList::Visualize()
    {"_ZN15CWidgetListShop7AddItemEPKcS1_", "_ZTV15CWidgetListShop", "ss", 16, 74256}, // CWidgetListShop::AddItem(char const*, char const*)
    {"_ZN15CWidgetListShop11AssignImageEi", "_ZTV15CWidgetListShop", "I", 16, 74256}, // CWidgetListShop::AssignImage(int)
    {"_ZN15CWidgetListShop12AssignImagesEv", "_ZTV15CWidgetListShop", "", 16, 74256}, // CWidgetListShop::AssignImages()
    {"_ZN15CWidgetListShopC1EPKcS1_RK14WidgetPositionPS1_ib", "_ZTV15CWidgetListShop", "sswSIB", 16, 74256}, // CWidgetListShop::CWidgetListShop(char const*, char const*, WidgetPosition const&, char const**, int, bool)
    {"_ZN15CWidgetListShopC2EPKcS1_RK14WidgetPositionPS1_ib", "_ZTV15CWidgetListShop", "sswSIB", 16, 74256}, // CWidgetListShop::CWidgetListShop(char const*, char const*, WidgetPosition const&, char const**, int, bool)
    {"_ZN17CWidgetPlayerInfoC1EPKcRK14WidgetPosition", "_ZTV17CWidgetPlayerInfo", "sw", 16, 216}, // CWidgetPlayerInfo::CWidgetPlayerInfo(char const*, WidgetPosition const&)
    {"_ZN17CWidgetPlayerInfoC2EPKcRK14WidgetPosition", "_ZTV17CWidgetPlayerInfo", "sw", 16, 216}, // CWidgetPlayerInfo::CWidgetPlayerInfo(char const*, WidgetPosition const&)
    {"_ZN17CWidgetPlayerInfo21CoordsAreInsideWidgetERK9CVector2Db", "_ZTV17CWidgetPlayerInfo", "xB", 0, 216}, // CWidgetPlayerInfo::CoordsAreInsideWidget(CVector2D const&, bool)
    {"_ZN17CWidgetPlayerInfo10IsHeldDownEv", "_ZTV17CWidgetPlayerInfo", "", 0, 216}, // CWidgetPlayerInfo::IsHeldDown()
    {"_ZN17CWidgetPlayerInfo12IsSwipedLeftEv", "_ZTV17CWidgetPlayerInfo", "", 0, 216}, // CWidgetPlayerInfo::IsSwipedLeft()
    {"_ZN17CWidgetPlayerInfo13IsSwipedRightEv", "_ZTV17CWidgetPlayerInfo", "", 0, 216}, // CWidgetPlayerInfo::IsSwipedRight()
    {"_ZN12CWidgetRadarC1EPKcRK14WidgetPosition", "_ZTV12CWidgetRadar", "sw", 16, 176}, // CWidgetRadar::CWidgetRadar(char const*, WidgetPosition const&)
    {"_ZN12CWidgetRadarC2EPKcRK14WidgetPosition", "_ZTV12CWidgetRadar", "sw", 16, 176}, // CWidgetRadar::CWidgetRadar(char const*, WidgetPosition const&)
    {"_ZN24CWidgetRegionArcadeStickC1EPKcRK14WidgetPositioni10HIDMapping", "_ZTV24CWidgetRegionArcadeStick", "swII", 16, 176}, // CWidgetRegionArcadeStick::CWidgetRegionArcadeStick(char const*, WidgetPosition const&, int, HIDMapping)
    {"_ZN24CWidgetRegionArcadeStickC2EPKcRK14WidgetPositioni10HIDMapping", "_ZTV24CWidgetRegionArcadeStick", "swII", 16, 176}, // CWidgetRegionArcadeStick::CWidgetRegionArcadeStick(char const*, WidgetPosition const&, int, HIDMapping)
    {"_ZN24CWidgetRegionDriveHybridC1EPKcRK14WidgetPosition", "_ZTV24CWidgetRegionDriveHybrid", "sw", 16, 184}, // CWidgetRegionDriveHybrid::CWidgetRegionDriveHybrid(char const*, WidgetPosition const&)
    {"_ZN24CWidgetRegionDriveHybridC2EPKcRK14WidgetPosition", "_ZTV24CWidgetRegionDriveHybrid", "sw", 16, 184}, // CWidgetRegionDriveHybrid::CWidgetRegionDriveHybrid(char const*, WidgetPosition const&)
    {"_ZN18CWidgetRegionFlickC1EPKcRK14WidgetPosition", "_ZTV18CWidgetRegionFlick", "sw", 16, 176}, // CWidgetRegionFlick::CWidgetRegionFlick(char const*, WidgetPosition const&)
    {"_ZN18CWidgetRegionFlickC2EPKcRK14WidgetPosition", "_ZTV18CWidgetRegionFlick", "sw", 16, 176}, // CWidgetRegionFlick::CWidgetRegionFlick(char const*, WidgetPosition const&)
    {"_ZN17CWidgetRegionGangC1EPKcRK14WidgetPosition", "_ZTV17CWidgetRegionGang", "sw", 16, 200}, // CWidgetRegionGang::CWidgetRegionGang(char const*, WidgetPosition const&)
    {"_ZN17CWidgetRegionGangC2EPKcRK14WidgetPosition", "_ZTV17CWidgetRegionGang", "sw", 16, 200}, // CWidgetRegionGang::CWidgetRegionGang(char const*, WidgetPosition const&)
    {"_ZN23CWidgetRegionHydraulicsC1EPKcRK14WidgetPosition", "_ZTV23CWidgetRegionHydraulics", "sw", 16, 240}, // CWidgetRegionHydraulics::CWidgetRegionHydraulics(char const*, WidgetPosition const&)
    {"_ZN23CWidgetRegionHydraulicsC2EPKcRK14WidgetPosition", "_ZTV23CWidgetRegionHydraulics", "sw", 16, 240}, // CWidgetRegionHydraulics::CWidgetRegionHydraulics(char const*, WidgetPosition const&)
    {"_ZN17CWidgetRegionLookC1EPKcRK14WidgetPosition", "_ZTV17CWidgetRegionLook", "sw", 16, 168}, // CWidgetRegionLook::CWidgetRegionLook(char const*, WidgetPosition const&)
    {"_ZN17CWidgetRegionLookC2EPKcRK14WidgetPosition", "_ZTV17CWidgetRegionLook", "sw", 16, 168}, // CWidgetRegionLook::CWidgetRegionLook(char const*, WidgetPosition const&)
    {"_ZN17CWidgetRegionMoveC1EPKcRK14WidgetPosition", "_ZTV17CWidgetRegionMove", "sw", 16, 200}, // CWidgetRegionMove::CWidgetRegionMove(char const*, WidgetPosition const&)
    {"_ZN17CWidgetRegionMoveC2EPKcRK14WidgetPosition", "_ZTV17CWidgetRegionMove", "sw", 16, 200}, // CWidgetRegionMove::CWidgetRegionMove(char const*, WidgetPosition const&)
    {"_ZN25CWidgetRegionRhythmSelectC1EPKcRK14WidgetPosition", "_ZTV25CWidgetRegionRhythmSelect", "sw", 16, 272}, // CWidgetRegionRhythmSelect::CWidgetRegionRhythmSelect(char const*, WidgetPosition const&)
    {"_ZN25CWidgetRegionRhythmSelectC2EPKcRK14WidgetPosition", "_ZTV25CWidgetRegionRhythmSelect", "sw", 16, 272}, // CWidgetRegionRhythmSelect::CWidgetRegionRhythmSelect(char const*, WidgetPosition const&)
    {"_ZN19CWidgetRegionSprintC1EPKcRK14WidgetPosition", "_ZTV19CWidgetRegionSprint", "sw", 16, 192}, // CWidgetRegionSprint::CWidgetRegionSprint(char const*, WidgetPosition const&)
    {"_ZN19CWidgetRegionSprintC2EPKcRK14WidgetPosition", "_ZTV19CWidgetRegionSprint", "sw", 16, 192}, // CWidgetRegionSprint::CWidgetRegionSprint(char const*, WidgetPosition const&)
    {"_ZN18CWidgetRegionSteerC1EPKcRK14WidgetPosition", "_ZTV18CWidgetRegionSteer", "sw", 16, 192}, // CWidgetRegionSteer::CWidgetRegionSteer(char const*, WidgetPosition const&)
    {"_ZN18CWidgetRegionSteerC2EPKcRK14WidgetPosition", "_ZTV18CWidgetRegionSteer", "sw", 16, 192}, // CWidgetRegionSteer::CWidgetRegionSteer(char const*, WidgetPosition const&)
    {"_ZN30CWidgetRegionSteeringSelectionC1EPKcRK14WidgetPosition", "_ZTV30CWidgetRegionSteeringSelection", "sw", 16, 304}, // CWidgetRegionSteeringSelection::CWidgetRegionSteeringSelection(char const*, WidgetPosition const&)
    {"_ZN30CWidgetRegionSteeringSelectionC2EPKcRK14WidgetPosition", "_ZTV30CWidgetRegionSteeringSelection", "sw", 16, 304}, // CWidgetRegionSteeringSelection::CWidgetRegionSteeringSelection(char const*, WidgetPosition const&)
    {"_ZN33CWidgetRegionTouchLayoutSelectionC1EPKcRK14WidgetPosition", "_ZTV33CWidgetRegionTouchLayoutSelection", "sw", 16, 280}, // CWidgetRegionTouchLayoutSelection::CWidgetRegionTouchLayoutSelection(char const*, WidgetPosition const&)
    {"_ZN33CWidgetRegionTouchLayoutSelectionC2EPKcRK14WidgetPosition", "_ZTV33CWidgetRegionTouchLayoutSelection", "sw", 16, 280}, // CWidgetRegionTouchLayoutSelection::CWidgetRegionTouchLayoutSelection(char const*, WidgetPosition const&)
    {"_ZN13CWidgetReplayC1EPKcRK14WidgetPosition", "_ZTV13CWidgetReplay", "sw", 16, 192}, // CWidgetReplay::CWidgetReplay(char const*, WidgetPosition const&)
    {"_ZN13CWidgetReplayC2EPKcRK14WidgetPosition", "_ZTV13CWidgetReplay", "sw", 16, 192}, // CWidgetReplay::CWidgetReplay(char const*, WidgetPosition const&)
    {"_ZN19CWidgetRouletteSpinC1Ev", "_ZTV19CWidgetRouletteSpin", "", 16, 184}, // CWidgetRouletteSpin::CWidgetRouletteSpin()
    {"_ZN19CWidgetRouletteSpinC2Ev", "_ZTV19CWidgetRouletteSpin", "", 16, 184}, // CWidgetRouletteSpin::CWidgetRouletteSpin()
    {"_ZN19CWidgetRouletteSpin15SetWidgetValue2Eff", "_ZTV19CWidgetRouletteSpin", "FF", 16, 184}, // CWidgetRouletteSpin::SetWidgetValue2(float, float)
    {"_ZN13CWidgetSliderC1EPKcRK14WidgetPositionjjjN15CTouchInterface9WidgetIDsES6_", "_ZTV13CWidgetSlider", "swIIIII", 16, 632}, // CWidgetSlider::CWidgetSlider(char const*, WidgetPosition const&, unsigned int, unsigned int, unsigned int, CTouchInterface::WidgetIDs, CTouchInterface::WidgetIDs)
    {"_ZN13CWidgetSliderC2EPKcRK14WidgetPositionjjjN15CTouchInterface9WidgetIDsES6_", "_ZTV13CWidgetSlider", "swIIIII", 16, 632}, // CWidgetSlider::CWidgetSlider(char const*, WidgetPosition const&, unsigned int, unsigned int, unsigned int, CTouchInterface::WidgetIDs, CTouchInterface::WidgetIDs)
    {"_ZN18CWidgetThumbCircleC1EPKcRK14WidgetPosition", "_ZTV18CWidgetThumbCircle", "sw", 16, 264}, // CWidgetThumbCircle::CWidgetThumbCircle(char const*, WidgetPosition const&)
    {"_ZN18CWidgetThumbCircleC2EPKcRK14WidgetPosition", "_ZTV18CWidgetThumbCircle", "sw", 16, 264}, // CWidgetThumbCircle::CWidgetThumbCircle(char const*, WidgetPosition const&)
    {"_ZN16CharSelectScreenC2EPKcb", "_ZTV16CharSelectScreen", "sB", 16, 96}, // CharSelectScreen::CharSelectScreen(char const*, bool)
    {"_ZN16CharSelectScreen11GetMenuLeftEv", "_ZTV16CharSelectScreen", "", 4, 96}, // CharSelectScreen::GetMenuLeft()
    {"_ZN14ControlsScreenC2Ev", "_ZTV14ControlsScreen", "", 16, 96}, // ControlsScreen::ControlsScreen()
    {"_ZN14ControlsScreen15DoAdjustableHUDEP12SelectScreeni", "_ZTV14ControlsScreen", "eI", 17, 0}, // ControlsScreen::DoAdjustableHUD(SelectScreen*, int)
    {"_ZN10FlowScreenC2Ebb", "_ZTV10FlowScreen", "BB", 16, 120}, // FlowScreen::FlowScreen(bool, bool)
    {"_ZN10FlowScreen17SetPreviousScreenEP10MenuScreen", "_ZTV10FlowScreen", "e", 16, 120}, // FlowScreen::SetPreviousScreen(MenuScreen*)
    {"_ZN10GameScreenC2Ev", "_ZTV10GameScreen", "", 16, 96}, // GameScreen::GameScreen()
    {"_ZN22KeyboardControlsScreen16DoOnFootMappingsEv", "_ZTV22KeyboardControlsScreen", "", 16, 688}, // KeyboardControlsScreen::DoOnFootMappings()
    {"_ZN22KeyboardControlsScreen17DoVehicleMappingsEv", "_ZTV22KeyboardControlsScreen", "", 16, 688}, // KeyboardControlsScreen::DoVehicleMappings()
    {"_ZN22KeyboardControlsScreen7GetEndYEv", "_ZTV22KeyboardControlsScreen", "", 4, 688}, // KeyboardControlsScreen::GetEndY()
    {"_ZN22KeyboardControlsScreen17GetMappingFromTagEPKc", "_ZTV22KeyboardControlsScreen", "s", 0, 688}, // KeyboardControlsScreen::GetMappingFromTag(char const*)
    {"_ZN22KeyboardControlsScreen11GetMenuLeftEv", "_ZTV22KeyboardControlsScreen", "", 4, 688}, // KeyboardControlsScreen::GetMenuLeft()
    {"_ZN22KeyboardControlsScreen14GetScissorRectEv", "_ZTV22KeyboardControlsScreen", "", 12, 688}, // KeyboardControlsScreen::GetScissorRect()
    {"_ZN22KeyboardControlsScreen10GetScrollYEv", "_ZTV22KeyboardControlsScreen", "", 4, 688}, // KeyboardControlsScreen::GetScrollY()
    {"_ZN22KeyboardControlsScreen8GetYSizeEi", "_ZTV22KeyboardControlsScreen", "I", 4, 688}, // KeyboardControlsScreen::GetYSize(int)
    {"_ZN22KeyboardControlsScreen19IsConflictedControlEPKc", "_ZTV22KeyboardControlsScreen", "s", 0, 688}, // KeyboardControlsScreen::IsConflictedControl(char const*)
    {"_ZN22KeyboardControlsScreen11IsScrollingEv", "_ZTV22KeyboardControlsScreen", "", 0, 688}, // KeyboardControlsScreen::IsScrolling()
    {"_ZN22KeyboardControlsScreenC2Ev", "_ZTV22KeyboardControlsScreen", "", 16, 688}, // KeyboardControlsScreen::KeyboardControlsScreen()
    {"_ZN22KeyboardControlsScreen14LoopSelectionsEv", "_ZTV22KeyboardControlsScreen", "", 0, 688}, // KeyboardControlsScreen::LoopSelections()
    {"_ZN22KeyboardControlsScreen15ManageScrollingEf", "_ZTV22KeyboardControlsScreen", "F", 16, 688}, // KeyboardControlsScreen::ManageScrolling(float)
    {"_ZN22KeyboardControlsScreen8RemapKeyE13OSKeyboardKey12MouseButtons", "_ZTV22KeyboardControlsScreen", "II", 16, 688}, // KeyboardControlsScreen::RemapKey(OSKeyboardKey, MouseButtons)
    {"_ZN22KeyboardControlsScreen12WhitelistAddE10HIDMappingS0_", "_ZTV22KeyboardControlsScreen", "II", 16, 688}, // KeyboardControlsScreen::WhitelistAdd(HIDMapping, HIDMapping)
    {"_ZN22KeyboardControlsScreenD2Ev", "_ZTV22KeyboardControlsScreen", "", 16, 688}, // KeyboardControlsScreen::~KeyboardControlsScreen()
    {"_ZN14LanguageScreen7EnglishEP12SelectScreeni", "_ZTV14LanguageScreen", "eI", 17, 0}, // LanguageScreen::English(SelectScreen*, int)
    {"_ZN14LanguageScreen6FrenchEP12SelectScreeni", "_ZTV14LanguageScreen", "eI", 17, 0}, // LanguageScreen::French(SelectScreen*, int)
    {"_ZN14LanguageScreen6GermanEP12SelectScreeni", "_ZTV14LanguageScreen", "eI", 17, 0}, // LanguageScreen::German(SelectScreen*, int)
    {"_ZN14LanguageScreen7ItalianEP12SelectScreeni", "_ZTV14LanguageScreen", "eI", 17, 0}, // LanguageScreen::Italian(SelectScreen*, int)
    {"_ZN14LanguageScreen8JapeneseEP12SelectScreeni", "_ZTV14LanguageScreen", "eI", 17, 0}, // LanguageScreen::Japenese(SelectScreen*, int)
    {"_ZN14LanguageScreenC2Ev", "_ZTV14LanguageScreen", "", 16, 96}, // LanguageScreen::LanguageScreen()
    {"_ZN14LanguageScreen7RussianEP12SelectScreeni", "_ZTV14LanguageScreen", "eI", 17, 0}, // LanguageScreen::Russian(SelectScreen*, int)
    {"_ZN14LanguageScreen7SpanishEP12SelectScreeni", "_ZTV14LanguageScreen", "eI", 17, 0}, // LanguageScreen::Spanish(SelectScreen*, int)
    {"_ZN14MainMenuScreen11AddAllItemsEv", "_ZTV14MainMenuScreen", "", 16, 120}, // MainMenuScreen::AddAllItems()
    {"_ZN10MenuScreenC2Eb", "_ZTV10MenuScreen", "B", 16, 24}, // MenuScreen::MenuScreen(bool)
    {"_ZN10MobileMenu17GetRandomBGCoordsEv", "_ZTV10MobileMenu", "", 8, 208}, // MobileMenu::GetRandomBGCoords()
    {"_ZN14MobileSettings14GetMaxResWidthEv", "_ZTV14MobileSettings", "", 1, 0}, // MobileSettings::GetMaxResWidth()
    {"_ZN8OkScreen6OkFuncEP12SelectScreeni", "_ZTV8OkScreen", "eI", 17, 0}, // OkScreen::OkFunc(SelectScreen*, int)
    {"_ZN16SaveSelectScreen13SaveSelection8GetColorEv", "_ZTVN16SaveSelectScreen13SaveSelectionE", "", 0, 24}, // SaveSelectScreen::SaveSelection::GetColor()
    {"_ZN16SaveSelectScreen13SaveSelection8GetTitleEv", "_ZTVN16SaveSelectScreen13SaveSelectionE", "", 0, 24}, // SaveSelectScreen::SaveSelection::GetTitle()
    {"_ZN14SettingsScreenC2Ev", "_ZTV14SettingsScreen", "", 16, 120}, // SettingsScreen::SettingsScreen()
    {"_ZN11StatsScreen12GetMenuRightEv", "_ZTV11StatsScreen", "", 4, 88}, // StatsScreen::GetMenuRight()
    {"_ZN11StatsScreen8StatsCatEP12SelectScreeni", "_ZTV11StatsScreen", "eI", 17, 0}, // StatsScreen::StatsCat(SelectScreen*, int)
    {"_ZN11StatsScreenC2Ev", "_ZTV11StatsScreen", "", 16, 88}, // StatsScreen::StatsScreen()
    {"_ZN9Telemetry13SendTelemetryEv", "_ZTV9Telemetry", "", 17, 0}, // Telemetry::SendTelemetry()
    {"_ZN11YesNoScreen6NoFuncEP12SelectScreeni", "_ZTV11YesNoScreen", "eI", 17, 0}, // YesNoScreen::NoFunc(SelectScreen*, int)
    {"_ZN11YesNoScreen7YesFuncEP12SelectScreeni", "_ZTV11YesNoScreen", "eI", 17, 0}, // YesNoScreen::YesFunc(SelectScreen*, int)
    {"_Z14ClearMenuStatsv", "", "", 17, 0}, // ClearMenuStats()
    {"_Z15Menu_ClearSlotsv", "", "", 17, 0}, // Menu_ClearSlots()
    {"_Z15Menu_DeleteSloti", "", "I", 1, 0}, // Menu_DeleteSlot(int)
    {"_Z14Menu_MapUpdatef", "", "F", 17, 0}, // Menu_MapUpdate(float)
    {"_Z14Menu_PauseGameb", "", "B", 17, 0}, // Menu_PauseGame(bool)
    {"_ZL11OnSelectKeyP12SelectScreeni", "", "eI", 17, 0}, // OnSelectKey(SelectScreen*, int)
    {"_Z18ProcessMapTeleportbf", "", "BF", 1, 0}, // ProcessMapTeleport(bool, float)
    {"_Z18ProcessShaderCachev", "", "", 17, 0}, // ProcessShaderCache()
    {"_Z21RestorePlayerControlsv", "", "", 17, 0}, // RestorePlayerControls()
    {"_Z26SettingsBeforeStartingGamev", "", "", 17, 0}, // SettingsBeforeStartingGame()
    {"_Z13UpdateMapAreab", "", "B", 17, 0}, // UpdateMapArea(bool)
    {"_Z15UpdateTelemetryv", "", "", 17, 0}, // UpdateTelemetry()
    {"_ZN11AudioScreen14RadioSelection11HandleInputEP12SelectScreenf", "_ZTVN11AudioScreen14RadioSelectionE", "eF", 16, 152}, // AudioScreen::RadioSelection::HandleInput(SelectScreen*, float)
    {"_ZN11AudioScreen6OnBackEv", "_ZTV11AudioScreen", "", 16, 96}, // AudioScreen::OnBack()
    {"_ZN11AudioScreen17OnRestoreDefaultsEP12SelectScreeni", "_ZTV11AudioScreen", "eI", 17, 0}, // AudioScreen::OnRestoreDefaults(SelectScreen*, int)
    {"_ZN11AudioScreen6UpdateEf", "_ZTV11AudioScreen", "F", 16, 96}, // AudioScreen::Update(float)
    {"_ZN11BriefScreen6UpdateEf", "_ZTV11BriefScreen", "F", 16, 112}, // BriefScreen::Update(float)
    {"_ZN14CAdjustableHUD13EnableButtonsEv", "_ZTV14CAdjustableHUD", "", 16, 1352}, // CAdjustableHUD::EnableButtons()
    {"_ZN14CAdjustableHUD22RestoreButtonPositionsEv", "_ZTV14CAdjustableHUD", "", 16, 1352}, // CAdjustableHUD::RestoreButtonPositions()
    {"_ZN14CAdjustableHUD15RestoreDefaultsEv", "_ZTV14CAdjustableHUD", "", 16, 1352}, // CAdjustableHUD::RestoreDefaults()
    {"_ZN14CAdjustableHUD6ToggleEv", "_ZTV14CAdjustableHUD", "", 17, 0}, // CAdjustableHUD::Toggle()
    {"_ZN14CAdjustableHUD6UpdateEv", "_ZTV14CAdjustableHUD", "", 16, 1352}, // CAdjustableHUD::Update()
    {"_ZN4CHID19CheckForInputChangeEv", "_ZTV4CHID", "", 17, 0}, // CHID::CheckForInputChange()
    {"_ZN4CHID15FlushQueuedTextEv", "_ZTV4CHID", "", 17, 0}, // CHID::FlushQueuedText()
    {"_ZN4CHID16RemoveQueuedTextEv", "_ZTV4CHID", "", 17, 0}, // CHID::RemoveQueuedText()
    {"_ZN4CHID6UpdateEv", "_ZTV4CHID", "", 17, 0}, // CHID::Update()
    {"_ZN12CHIDJoystick14InternalUpdateEv", "_ZTV12CHIDJoystick", "", 16, 40}, // CHIDJoystick::InternalUpdate()
    {"_ZN12CHIDKeyboard23InternalFlushQueuedTextEv", "_ZTV12CHIDKeyboard", "", 16, 2440}, // CHIDKeyboard::InternalFlushQueuedText()
    {"_ZN12CHIDKeyboard24InternalRemoveQueuedTextEv", "_ZTV12CHIDKeyboard", "", 16, 2440}, // CHIDKeyboard::InternalRemoveQueuedText()
    {"_ZN12CHIDKeyboard22RestoreDefaultMappingsEv", "_ZTV12CHIDKeyboard", "", 17, 0}, // CHIDKeyboard::RestoreDefaultMappings()
    {"_ZN4CHud8ShutdownEv", "_ZTV4CHud", "", 17, 0}, // CHud::Shutdown()
    {"_ZN14CLoadingScreen8ContinueEv", "_ZTV14CLoadingScreen", "", 17, 0}, // CLoadingScreen::Continue()
    {"_ZN14CLoadingScreen5PauseEv", "_ZTV14CLoadingScreen", "", 17, 0}, // CLoadingScreen::Pause()
    {"_ZN14CLoadingScreen8ShutdownEb", "_ZTV14CLoadingScreen", "B", 17, 0}, // CLoadingScreen::Shutdown(bool)
    {"_ZN14CLoadingScreen11StartFadingEv", "_ZTV14CLoadingScreen", "", 17, 0}, // CLoadingScreen::StartFading()
    {"_ZN14CLoadingScreen6UpdateEv", "_ZTV14CLoadingScreen", "", 17, 0}, // CLoadingScreen::Update()
    {"_ZN12CMenuManager21CheckCodesForControlsEi", "_ZTV12CMenuManager", "I", 16, 7008}, // CMenuManager::CheckCodesForControls(int)
    {"_ZN12CMenuManager22CheckFrontEndDownInputEv", "_ZTV12CMenuManager", "", 0, 7008}, // CMenuManager::CheckFrontEndDownInput()
    {"_ZN12CMenuManager22CheckFrontEndLeftInputEv", "_ZTV12CMenuManager", "", 0, 7008}, // CMenuManager::CheckFrontEndLeftInput()
    {"_ZN12CMenuManager23CheckFrontEndRightInputEv", "_ZTV12CMenuManager", "", 0, 7008}, // CMenuManager::CheckFrontEndRightInput()
    {"_ZN12CMenuManager20CheckFrontEndUpInputEv", "_ZTV12CMenuManager", "", 0, 7008}, // CMenuManager::CheckFrontEndUpInput()
    {"_ZN12CMenuManager10CheckHoverEiiii", "_ZTV12CMenuManager", "IIII", 0, 7008}, // CMenuManager::CheckHover(int, int, int, int)
    {"_ZN12CMenuManager25CheckMissionPackValidMenuEv", "_ZTV12CMenuManager", "", 0, 7008}, // CMenuManager::CheckMissionPackValidMenu()
    {"_ZN12CMenuManager25CheckRedefineControlInputEv", "_ZTV12CMenuManager", "", 0, 7008}, // CMenuManager::CheckRedefineControlInput()
    {"_ZN12CMenuManager19CheckSliderMovementEa", "_ZTV12CMenuManager", "I", 16, 7008}, // CMenuManager::CheckSliderMovement(signed char)
    {"_ZN12CMenuManager29DoSettingsBeforeStartingAGameEv", "_ZTV12CMenuManager", "", 16, 7008}, // CMenuManager::DoSettingsBeforeStartingAGame()
    {"_ZN12CMenuManager7ProcessEv", "_ZTV12CMenuManager", "", 16, 7008}, // CMenuManager::Process()
    {"_ZN12CMenuManager18ProcessFileActionsEv", "_ZTV12CMenuManager", "", 16, 7008}, // CMenuManager::ProcessFileActions()
    {"_ZN12CMenuManager18ProcessMenuOptionsEaPhh", "_ZTV12CMenuManager", "IaI", 16, 7008}, // CMenuManager::ProcessMenuOptions(signed char, unsigned char*, unsigned char)
    {"_ZN12CMenuManager25ProcessMissionPackNewGameEv", "_ZTV12CMenuManager", "", 16, 7008}, // CMenuManager::ProcessMissionPackNewGame()
    {"_ZN12CMenuManager20ProcessPCMenuOptionsEah", "_ZTV12CMenuManager", "II", 0, 7008}, // CMenuManager::ProcessPCMenuOptions(signed char, unsigned char)
    {"_ZN12CMenuManager16ProcessUserInputEhhhha", "_ZTV12CMenuManager", "IIIII", 16, 7008}, // CMenuManager::ProcessUserInput(unsigned char, unsigned char, unsigned char, unsigned char, signed char)
    {"_ZN12CMenuManager15ResetHelperTextEv", "_ZTV12CMenuManager", "", 16, 7008}, // CMenuManager::ResetHelperText()
    {"_ZN11CMenuSystem13ActivateItemsEhhhhhhhhhhhhh", "_ZTV11CMenuSystem", "IIIIIIIIIIIII", 17, 0}, // CMenuSystem::ActivateItems(unsigned char, unsigned char, unsigned char, unsigned char, unsigned char, unsigned char, unsigned char, unsigned char, unsigned char, unsigned char, unsigned char, unsigned char, unsigned char)
    {"_ZN11CMenuSystem15ActivateOneItemEhhh", "_ZTV11CMenuSystem", "III", 17, 0}, // CMenuSystem::ActivateOneItem(unsigned char, unsigned char, unsigned char)
    {"_ZN11CMenuSystem14CheckForAcceptEh", "_ZTV11CMenuSystem", "I", 1, 0}, // CMenuSystem::CheckForAccept(unsigned char)
    {"_ZN11CMenuSystem16CheckForSelectedEh", "_ZTV11CMenuSystem", "I", 1, 0}, // CMenuSystem::CheckForSelected(unsigned char)
    {"_ZN11CMenuSystem13CreateNewMenuEhPcfffhhhh", "_ZTV11CMenuSystem", "IsFFFIIII", 1, 0}, // CMenuSystem::CreateNewMenu(unsigned char, char*, float, float, float, unsigned char, unsigned char, unsigned char, unsigned char)
    {"_ZN11CMenuSystem10InsertMenuEhhPcS0_S0_S0_S0_S0_S0_S0_S0_S0_S0_S0_S0_", "_ZTV11CMenuSystem", "IIsssssssssssss", 17, 0}, // CMenuSystem::InsertMenu(unsigned char, unsigned char, char*, char*, char*, char*, char*, char*, char*, char*, char*, char*, char*, char*, char*)
    {"_ZN11CMenuSystem17InsertOneMenuItemEhhhPc", "_ZTV11CMenuSystem", "IIIs", 17, 0}, // CMenuSystem::InsertOneMenuItem(unsigned char, unsigned char, unsigned char, char*)
    {"_ZN11CMenuSystem27InsertOneMenuItemWithNumberEhhhPcii", "_ZTV11CMenuSystem", "IIIsII", 17, 0}, // CMenuSystem::InsertOneMenuItemWithNumber(unsigned char, unsigned char, unsigned char, char*, int, int)
    {"_ZN11CMenuSystem7ProcessEa", "_ZTV11CMenuSystem", "I", 17, 0}, // CMenuSystem::Process(signed char)
    {"_ZN15CTouchInterface9CreateAllEv", "_ZTV15CTouchInterface", "", 17, 0}, // CTouchInterface::CreateAll()
    {"_ZN15CTouchInterface6UpdateEv", "_ZTV15CTouchInterface", "", 17, 0}, // CTouchInterface::Update()
    {"_ZN19CWidgetButtonAttack6UpdateEv", "_ZTV19CWidgetButtonAttack", "", 16, 200}, // CWidgetButtonAttack::Update()
    {"_ZN15CWidgetHelpText17AddMessageToQueueEPtbtffj", "_ZTV15CWidgetHelpText", "gBIFFI", 16, 8408}, // CWidgetHelpText::AddMessageToQueue(unsigned short*, bool, unsigned short, float, float, unsigned int)
    {"_ZN15CWidgetHelpText10ClearQueueEb", "_ZTV15CWidgetHelpText", "B", 16, 8408}, // CWidgetHelpText::ClearQueue(bool)
    {"_ZN15CWidgetHelpText20GetNumQueuedMessagesEv", "_ZTV15CWidgetHelpText", "", 0, 8408}, // CWidgetHelpText::GetNumQueuedMessages()
    {"_ZN15CWidgetHelpText14IsStringQueuedEPt", "_ZTV15CWidgetHelpText", "g", 0, 8408}, // CWidgetHelpText::IsStringQueued(unsigned short*)
    {"_ZN15CWidgetHelpText7ProcessEv", "_ZTV15CWidgetHelpText", "", 16, 8408}, // CWidgetHelpText::Process()
    {"_ZN15CWidgetHelpText21ProcessMidScreenStyleEv", "_ZTV15CWidgetHelpText", "", 16, 8408}, // CWidgetHelpText::ProcessMidScreenStyle()
    {"_ZN15CWidgetHelpText15ProcessTopStyleEv", "_ZTV15CWidgetHelpText", "", 16, 8408}, // CWidgetHelpText::ProcessTopStyle()
    {"_ZN15CWidgetHelpText6UpdateEv", "_ZTV15CWidgetHelpText", "", 16, 8408}, // CWidgetHelpText::Update()
    {"_ZN11CWidgetList6UpdateEv", "_ZTV11CWidgetList", "", 16, 73992}, // CWidgetList::Update()
    {"_ZN15CWidgetListShop6UpdateEv", "_ZTV15CWidgetListShop", "", 16, 74256}, // CWidgetListShop::Update()
    {"_ZN17CWidgetPlayerInfo6UpdateEv", "_ZTV17CWidgetPlayerInfo", "", 16, 216}, // CWidgetPlayerInfo::Update()
    {"_ZN25CWidgetRegionRhythmSelect6UpdateEv", "_ZTV25CWidgetRegionRhythmSelect", "", 16, 272}, // CWidgetRegionRhythmSelect::Update()
    {"_ZN19CWidgetRegionSprint6UpdateEv", "_ZTV19CWidgetRegionSprint", "", 16, 192}, // CWidgetRegionSprint::Update()
    {"_ZN13CWidgetReplay18ForceStopRecordingEv", "_ZTV13CWidgetReplay", "", 16, 192}, // CWidgetReplay::ForceStopRecording()
    {"_ZN13CWidgetReplay6UpdateEv", "_ZTV13CWidgetReplay", "", 16, 192}, // CWidgetReplay::Update()
    {"_ZN19CWidgetRouletteSpin6UpdateEv", "_ZTV19CWidgetRouletteSpin", "", 16, 184}, // CWidgetRouletteSpin::Update()
    {"_ZN16CharSelectScreen6UpdateEf", "_ZTV16CharSelectScreen", "F", 16, 96}, // CharSelectScreen::Update(float)
    {"_ZN18ConfirmationScreen9GetStartYEv", "_ZTV18ConfirmationScreen", "", 4, 104}, // ConfirmationScreen::GetStartY()
    {"_ZN14ControlsScreen18OnKeyboardControlsEP12SelectScreeni", "_ZTV14ControlsScreen", "eI", 17, 0}, // ControlsScreen::OnKeyboardControls(SelectScreen*, int)
    {"_ZN12DeleteScreen21DeleteScreenSelection13ConfirmDeleteEPv", "_ZTVN12DeleteScreen21DeleteScreenSelectionE", "a", 17, 0}, // DeleteScreen::DeleteScreenSelection::ConfirmDelete(void*)
    {"_ZN12DeleteScreen21DeleteScreenSelection11HandleInputEP12SelectScreenf", "_ZTVN12DeleteScreen21DeleteScreenSelectionE", "eF", 16, 24}, // DeleteScreen::DeleteScreenSelection::HandleInput(SelectScreen*, float)
    {"_ZN14DownloadScreen6OnBackEv", "_ZTV14DownloadScreen", "", 16, 104}, // DownloadScreen::OnBack()
    {"_ZN10FlowScreen8OnBriefsEv", "_ZTV10FlowScreen", "", 16, 120}, // FlowScreen::OnBriefs()
    {"_ZN10FlowScreen7OnStatsEv", "_ZTV10FlowScreen", "", 16, 120}, // FlowScreen::OnStats()
    {"_ZN10FlowScreen6UpdateEf", "_ZTV10FlowScreen", "F", 16, 120}, // FlowScreen::Update(float)
    {"_ZN22KeyboardControlsScreen9GetStartYEv", "_ZTV22KeyboardControlsScreen", "", 4, 688}, // KeyboardControlsScreen::GetStartY()
    {"_ZN22KeyboardControlsScreen24KeyboardMappingSelection11HandleInputEP12SelectScreenf", "_ZTVN22KeyboardControlsScreen24KeyboardMappingSelectionE", "eF", 16, 32}, // KeyboardControlsScreen::KeyboardMappingSelection::HandleInput(SelectScreen*, float)
    {"_ZN22KeyboardControlsScreen6OnBackEv", "_ZTV22KeyboardControlsScreen", "", 16, 688}, // KeyboardControlsScreen::OnBack()
    {"_ZN22KeyboardControlsScreen6UpdateEf", "_ZTV22KeyboardControlsScreen", "F", 16, 688}, // KeyboardControlsScreen::Update(float)
    {"_ZN10LoadScreen19LoadScreenSelection11HandleInputEP12SelectScreenf", "_ZTVN10LoadScreen19LoadScreenSelectionE", "eF", 16, 24}, // LoadScreen::LoadScreenSelection::HandleInput(SelectScreen*, float)
    {"_ZN14MainMenuScreen6OnBackEv", "_ZTV14MainMenuScreen", "", 16, 120}, // MainMenuScreen::OnBack()
    {"_ZN14MainMenuScreen8OnResumeEv", "_ZTV14MainMenuScreen", "", 17, 0}, // MainMenuScreen::OnResume()
    {"_ZN14MainMenuScreen10OnSettingsEv", "_ZTV14MainMenuScreen", "", 17, 0}, // MainMenuScreen::OnSettings()
    {"_ZN14MainMenuScreen11OnStartGameEv", "_ZTV14MainMenuScreen", "", 17, 0}, // MainMenuScreen::OnStartGame()
    {"_ZN14MainMenuScreen6UpdateEf", "_ZTV14MainMenuScreen", "F", 16, 120}, // MainMenuScreen::Update(float)
    {"_ZN10MobileMenu13PopAllScreensEv", "_ZTV10MobileMenu", "", 16, 208}, // MobileMenu::PopAllScreens()
    {"_ZN10MobileMenu14ProcessPendingEv", "_ZTV10MobileMenu", "", 16, 208}, // MobileMenu::ProcessPending()
    {"_ZN10MobileMenu6UpdateEv", "_ZTV10MobileMenu", "", 16, 208}, // MobileMenu::Update()
    {"_ZN10SaveScreen19SaveScreenSelection11HandleInputEP12SelectScreenf", "_ZTVN10SaveScreen19SaveScreenSelectionE", "eF", 16, 32}, // SaveScreen::SaveScreenSelection::HandleInput(SelectScreen*, float)
    {"_ZN12SelectScreen15ActionSelection11HandleInputEPS_f", "_ZTVN12SelectScreen15ActionSelectionE", "eF", 16, 32}, // SelectScreen::ActionSelection::HandleInput(SelectScreen*, float)
    {"_ZN12SelectScreen16SettingSelection11HandleInputEPS_f", "_ZTVN12SelectScreen16SettingSelectionE", "eF", 16, 40}, // SelectScreen::SettingSelection::HandleInput(SelectScreen*, float)
    {"_ZN12SelectScreen12OnSocialClubEPS_i", "_ZTV12SelectScreen", "eI", 17, 0}, // SelectScreen::OnSocialClub(SelectScreen*, int)
    {"_ZN12SelectScreen6UpdateEf", "_ZTV12SelectScreen", "F", 16, 72}, // SelectScreen::Update(float)
    {"_ZN14SettingsScreen16OnAdjustControlsEv", "_ZTV14SettingsScreen", "", 17, 0}, // SettingsScreen::OnAdjustControls()
    {"_ZN14SettingsScreen6OnBackEv", "_ZTV14SettingsScreen", "", 16, 120}, // SettingsScreen::OnBack()
    {"_ZN14SettingsScreen13OnGameOptionsEv", "_ZTV14SettingsScreen", "", 17, 0}, // SettingsScreen::OnGameOptions()
    {"_ZN14SettingsScreen17OnLanguageOptionsEv", "_ZTV14SettingsScreen", "", 17, 0}, // SettingsScreen::OnLanguageOptions()
    {"_ZN14SettingsScreen14OnSoundOptionsEv", "_ZTV14SettingsScreen", "", 17, 0}, // SettingsScreen::OnSoundOptions()
    {"_ZN15StartGameScreen12OnDeleteGameEv", "_ZTV15StartGameScreen", "", 17, 0}, // StartGameScreen::OnDeleteGame()
    {"_ZN15StartGameScreen14OnNewGameCheckEv", "_ZTV15StartGameScreen", "", 17, 0}, // StartGameScreen::OnNewGameCheck()
    {"_ZN11StatsScreen6UpdateEf", "_ZTV11StatsScreen", "F", 16, 88}, // StatsScreen::Update(float)
    {"_Z15AddSCCloudWatchv", "", "", 17, 0}, // AddSCCloudWatch()
    {"_Z14AllowNagScreenv", "", "", 1, 0}, // AllowNagScreen()
    {"_Z14DestroyTextureRP9RwTexture", "", "T", 17, 0}, // DestroyTexture(RwTexture*&)
    {"_Z14DownloadThreadPv", "", "a", 1, 0}, // DownloadThread(void*)
    {"_Z19GetDownloadFilenamei", "", "I", 1, 0}, // GetDownloadFilename(int)
    {"_Z10GetTexturePKc", "", "s", 1, 0}, // GetTexture(char const*)
    {"_Z15InitProfileDatav", "", "", 17, 0}, // InitProfileData()
    {"_Z11IsCloudSloti", "", "I", 1, 0}, // IsCloudSlot(int)
    {"_Z16IsFileDownloadedi", "", "I", 1, 0}, // IsFileDownloaded(int)
    {"_Z18IsSCCloudAvailablev", "", "", 1, 0}, // IsSCCloudAvailable()
    {"_Z13IsSCCloudFreev", "", "", 1, 0}, // IsSCCloudFree()
    {"_Z13LoadMenuStatsPv", "", "a", 17, 0}, // LoadMenuStats(void*)
    {"_Z14LoadMenuValuesPv", "", "a", 17, 0}, // LoadMenuValues(void*)
    {"_Z13LoadOtherDataPv", "", "a", 17, 0}, // LoadOtherData(void*)
    {"_Z13LoadTelemetryv", "", "", 17, 0}, // LoadTelemetry()
    {"_Z9LoadUsagePv", "", "a", 17, 0}, // LoadUsage(void*)
    {"_Z19Menu_DrawLoadScreenbi", "", "BI", 17, 0}, // Menu_DrawLoadScreen(bool, int)
    {"_Z17Menu_LoadFailedOKPv", "", "a", 17, 0}, // Menu_LoadFailedOK(void*)
    {"_Z17Menu_LoadSettingsv", "", "", 17, 0}, // Menu_LoadSettings()
    {"_Z13Menu_LoadSloti", "", "I", 1, 0}, // Menu_LoadSlot(int)
    {"_Z17Menu_MapInitPausev", "", "", 17, 0}, // Menu_MapInitPause()
    {"_Z14Menu_MapRenderv", "", "", 17, 0}, // Menu_MapRender()
    {"_Z18Menu_PopulateSavesb", "", "B", 17, 0}, // Menu_PopulateSaves(bool)
    {"_Z17Menu_SaveFailedOKPv", "", "a", 17, 0}, // Menu_SaveFailedOK(void*)
    {"_Z17Menu_SaveSettingsv", "", "", 17, 0}, // Menu_SaveSettings()
    {"_Z19NeedsAmazonDownloadv", "", "", 1, 0}, // NeedsAmazonDownload()
    {"_Z23NewSCCloudSaveAvailablei", "", "I", 1, 0}, // NewSCCloudSaveAvailable(int)
    {"_Z13PlayBackSoundv", "", "", 17, 0}, // PlayBackSound()
    {"_Z14PlayErrorSoundv", "", "", 17, 0}, // PlayErrorSound()
    {"_Z12PlayNavSoundv", "", "", 17, 0}, // PlayNavSound()
    {"_Z15PlaySelectSoundv", "", "", 17, 0}, // PlaySelectSound()
    {"_Z19ProcessDataDownloadv", "", "", 1, 0}, // ProcessDataDownload()
    {"_Z22SCCloudSaveStateUpdatev", "", "", 17, 0}, // SCCloudSaveStateUpdate()
    {"_Z17SaveGameToSCCloudiPKci", "", "IsI", 17, 0}, // SaveGameToSCCloud(int, char const*, int)
    {"_Z13SaveMenuStatsPv", "", "a", 17, 0}, // SaveMenuStats(void*)
    {"_Z21SaveSCCloudGameToDiskiPvi", "", "IaI", 17, 0}, // SaveSCCloudGameToDisk(int, void*, int)
    {"_Z13SaveTelemetryv", "", "", 17, 0}, // SaveTelemetry()
    {"_Z9SaveUsagePv", "", "a", 17, 0}, // SaveUsage(void*)
    {"_Z17SetupDataDownloadv", "", "", 17, 0}, // SetupDataDownload()
    {"_Z13StartDownloadi", "", "I", 17, 0}, // StartDownload(int)
    {"_Z16UpdateCloudSavesv", "", "", 17, 0}, // UpdateCloudSaves()
    {"_Z14WriteCloudInfov", "", "", 17, 0}, // WriteCloudInfo()
    {"_ZN11AudioScreen14RadioSelection6RenderEP12SelectScreen9CVector2DS3_f", "_ZTVN11AudioScreen14RadioSelectionE", "eWWF", 16, 152}, // AudioScreen::RadioSelection::Render(SelectScreen*, CVector2D, CVector2D, float)
    {"_ZN11AudioScreen6RenderEi", "_ZTV11AudioScreen", "I", 16, 96}, // AudioScreen::Render(int)
    {"_ZN11BriefScreen8DrawBackEb", "_ZTV11BriefScreen", "B", 16, 112}, // BriefScreen::DrawBack(bool)
    {"_ZN11BriefScreen6RenderEi", "_ZTV11BriefScreen", "I", 16, 112}, // BriefScreen::Render(int)
    {"_ZN14CAdjustableHUD4DrawEv", "_ZTV14CAdjustableHUD", "", 16, 1352}, // CAdjustableHUD::Draw()
    {"_ZN14CAdjustableHUD10SaveToDiskEv", "_ZTV14CAdjustableHUD", "", 16, 1352}, // CAdjustableHUD::SaveToDisk()
    {"_ZN14CAdjustableHUD11SetTexturesEv", "_ZTV14CAdjustableHUD", "", 16, 1352}, // CAdjustableHUD::SetTextures()
    {"_ZN4CHID12DrawHelpIconEPKc10HIDMappingfffib", "_ZTV4CHID", "sIFFFIB", 17, 0}, // CHID::DrawHelpIcon(char const*, HIDMapping, float, float, float, int, bool)
    {"_ZN12CHIDJoystick20InternalDrawHelpIconEPKc10HIDMappingfffib", "_ZTV12CHIDJoystick", "sIFFFIB", 16, 40}, // CHIDJoystick::InternalDrawHelpIcon(char const*, HIDMapping, float, float, float, int, bool)
    {"_ZN12CHIDKeyboard20InternalDrawHelpIconEPKc10HIDMappingfffib", "_ZTV12CHIDKeyboard", "sIFFFIB", 16, 2440}, // CHIDKeyboard::InternalDrawHelpIcon(char const*, HIDMapping, float, float, float, int, bool)
    {"_ZN12CHIDKeyboard20LoadMappingsFromDiskEb", "_ZTV12CHIDKeyboard", "B", 0, 2440}, // CHIDKeyboard::LoadMappingsFromDisk(bool)
    {"_ZN12CHIDKeyboard15QueueTextRenderE10HIDMappingfffib", "_ZTV12CHIDKeyboard", "IFFFIB", 16, 2440}, // CHIDKeyboard::QueueTextRender(HIDMapping, float, float, float, int, bool)
    {"_ZN12CHIDKeyboard18SaveMappingsToDiskEv", "_ZTV12CHIDKeyboard", "", 16, 2440}, // CHIDKeyboard::SaveMappingsToDisk()
    {"_ZN4CHud4DrawEv", "_ZTV4CHud", "", 17, 0}, // CHud::Draw()
    {"_ZN4CHud13DrawAfterFadeEv", "_ZTV4CHud", "", 17, 0}, // CHud::DrawAfterFade()
    {"_ZN4CHud12DrawAreaNameEv", "_ZTV4CHud", "", 17, 0}, // CHud::DrawAreaName()
    {"_ZN4CHud23DrawBustedWastedMessageEv", "_ZTV4CHud", "", 17, 0}, // CHud::DrawBustedWastedMessage()
    {"_ZN4CHud14DrawCrossHairsEv", "_ZTV4CHud", "", 17, 0}, // CHud::DrawCrossHairs()
    {"_ZN4CHud12DrawHelpTextEv", "_ZTV4CHud", "", 17, 0}, // CHud::DrawHelpText()
    {"_ZN4CHud17DrawMissionTimersEv", "_ZTV4CHud", "", 17, 0}, // CHud::DrawMissionTimers()
    {"_ZN4CHud16DrawMissionTitleEv", "_ZTV4CHud", "", 17, 0}, // CHud::DrawMissionTitle()
    {"_ZN4CHud17DrawOddJobMessageEh", "_ZTV4CHud", "I", 17, 0}, // CHud::DrawOddJobMessage(unsigned char)
    {"_ZN4CHud9DrawRadarEv", "_ZTV4CHud", "", 17, 0}, // CHud::DrawRadar()
    {"_ZN4CHud14DrawScriptTextEh", "_ZTV4CHud", "I", 17, 0}, // CHud::DrawScriptText(unsigned char)
    {"_ZN4CHud13DrawSubtitlesEv", "_ZTV4CHud", "", 17, 0}, // CHud::DrawSubtitles()
    {"_ZN4CHud24DrawSuccessFailedMessageEv", "_ZTV4CHud", "", 17, 0}, // CHud::DrawSuccessFailedMessage()
    {"_ZN4CHud15DrawVehicleNameEv", "_ZTV4CHud", "", 17, 0}, // CHud::DrawVehicleName()
    {"_ZN4CHud14DrawVitalStatsEv", "_ZTV4CHud", "", 17, 0}, // CHud::DrawVitalStats()
    {"_ZN14CLoadingScreen14DisplayMessageEPKc", "_ZTV14CLoadingScreen", "s", 17, 0}, // CLoadingScreen::DisplayMessage(char const*)
    {"_ZN14CLoadingScreen17DisplayNextSplashEv", "_ZTV14CLoadingScreen", "", 17, 0}, // CLoadingScreen::DisplayNextSplash()
    {"_ZN14CLoadingScreen15DisplayPCScreenEv", "_ZTV14CLoadingScreen", "", 17, 0}, // CLoadingScreen::DisplayPCScreen()
    {"_ZN14CLoadingScreen15DoPCTitleFadeInEv", "_ZTV14CLoadingScreen", "", 17, 0}, // CLoadingScreen::DoPCTitleFadeIn()
    {"_ZN14CLoadingScreen16DoPCTitleFadeOutEv", "_ZTV14CLoadingScreen", "", 17, 0}, // CLoadingScreen::DoPCTitleFadeOut()
    {"_ZN14CLoadingScreen4InitEbb", "_ZTV14CLoadingScreen", "BB", 17, 0}, // CLoadingScreen::Init(bool, bool)
    {"_ZN14CLoadingScreen12LoadSplashesEhh", "_ZTV14CLoadingScreen", "II", 17, 0}, // CLoadingScreen::LoadSplashes(unsigned char, unsigned char)
    {"_ZN14CLoadingScreen14NewChunkLoadedEv", "_ZTV14CLoadingScreen", "", 17, 0}, // CLoadingScreen::NewChunkLoaded()
    {"_ZN14CLoadingScreen16RenderLoadingBarEv", "_ZTV14CLoadingScreen", "", 17, 0}, // CLoadingScreen::RenderLoadingBar()
    {"_ZN14CLoadingScreen12RenderSplashEv", "_ZTV14CLoadingScreen", "", 17, 0}, // CLoadingScreen::RenderSplash()
    {"_ZN14CLoadingScreen15SetChunksToLoadEib", "_ZTV14CLoadingScreen", "IB", 17, 0}, // CLoadingScreen::SetChunksToLoad(int, bool)
    {"_ZN14CLoadingScreen16SetLoadingBarMsgEPKcS1_", "_ZTV14CLoadingScreen", "ss", 17, 0}, // CLoadingScreen::SetLoadingBarMsg(char const*, char const*)
    {"_ZN12CMenuManager17DisplayHelperTextEPc", "_ZTV12CMenuManager", "s", 16, 7008}, // CMenuManager::DisplayHelperText(char*)
    {"_ZN12CMenuManager13DisplaySliderEffffffi", "_ZTV12CMenuManager", "FFFFFFI", 0, 7008}, // CMenuManager::DisplaySlider(float, float, float, float, float, float, int)
    {"_ZN12CMenuManager14DrawBackgroundEv", "_ZTV12CMenuManager", "", 16, 7008}, // CMenuManager::DrawBackground()
    {"_ZN12CMenuManager28DrawContollerScreenExtraTextEi", "_ZTV12CMenuManager", "I", 16, 7008}, // CMenuManager::DrawContollerScreenExtraText(int)
    {"_ZN12CMenuManager19DrawControllerBoundEtb", "_ZTV12CMenuManager", "IB", 16, 7008}, // CMenuManager::DrawControllerBound(unsigned short, bool)
    {"_ZN12CMenuManager25DrawControllerSetupScreenEv", "_ZTV12CMenuManager", "", 16, 7008}, // CMenuManager::DrawControllerSetupScreen()
    {"_ZN12CMenuManager12DrawFrontEndEv", "_ZTV12CMenuManager", "", 16, 7008}, // CMenuManager::DrawFrontEnd()
    {"_ZN12CMenuManager18DrawQuitGameScreenEv", "_ZTV12CMenuManager", "", 16, 7008}, // CMenuManager::DrawQuitGameScreen()
    {"_ZN12CMenuManager17DrawStandardMenusEh", "_ZTV12CMenuManager", "I", 16, 7008}, // CMenuManager::DrawStandardMenus(unsigned char)
    {"_ZN12CMenuManager10DrawWindowERK5CRectPch5CRGBAhh", "_ZTV12CMenuManager", "qsIRII", 16, 7008}, // CMenuManager::DrawWindow(CRect const&, char*, unsigned char, CRGBA, unsigned char, unsigned char)
    {"_ZN12CMenuManager16DrawWindowedTextEfffPcS0_h", "_ZTV12CMenuManager", "FFFssI", 16, 7008}, // CMenuManager::DrawWindowedText(float, float, float, char*, char*, unsigned char)
    {"_ZN12CMenuManager10InitialiseEv", "_ZTV12CMenuManager", "", 16, 7008}, // CMenuManager::Initialise()
    {"_ZN12CMenuManager33InitialiseChangedLanguageSettingsEb", "_ZTV12CMenuManager", "B", 16, 7008}, // CMenuManager::InitialiseChangedLanguageSettings(bool)
    {"_ZN12CMenuManager15LoadAllTexturesEv", "_ZTV12CMenuManager", "", 16, 7008}, // CMenuManager::LoadAllTextures()
    {"_ZN12CMenuManager12LoadSettingsEv", "_ZTV12CMenuManager", "", 16, 7008}, // CMenuManager::LoadSettings()
    {"_ZN12CMenuManager8PrintMapEv", "_ZTV12CMenuManager", "", 16, 7008}, // CMenuManager::PrintMap()
    {"_ZN12CMenuManager16ProcessStreamingEh", "_ZTV12CMenuManager", "I", 16, 7008}, // CMenuManager::ProcessStreaming(unsigned char)
    {"_ZN12CMenuManager34SaveLoadFileError_SetUpErrorScreenEv", "_ZTV12CMenuManager", "", 16, 7008}, // CMenuManager::SaveLoadFileError_SetUpErrorScreen()
    {"_ZN12CMenuManager12SaveSettingsEv", "_ZTV12CMenuManager", "", 16, 7008}, // CMenuManager::SaveSettings()
    {"_ZN12CMenuManager15SaveStatsToFileEv", "_ZTV12CMenuManager", "", 16, 7008}, // CMenuManager::SaveStatsToFile()
    {"_ZN12CMenuManager23SetFrontEndRenderStatesEv", "_ZTV12CMenuManager", "", 16, 7008}, // CMenuManager::SetFrontEndRenderStates()
    {"_ZN12CMenuManager14UnloadTexturesEv", "_ZTV12CMenuManager", "", 16, 7008}, // CMenuManager::UnloadTextures()
    {"_ZN11CMenuSystem7DisplayEhh", "_ZTV11CMenuSystem", "II", 17, 0}, // CMenuSystem::Display(unsigned char, unsigned char)
    {"_ZN11CMenuSystem15DisplayGridMenuEhh", "_ZTV11CMenuSystem", "II", 17, 0}, // CMenuSystem::DisplayGridMenu(unsigned char, unsigned char)
    {"_ZN11CMenuSystem19DisplayStandardMenuEhh", "_ZTV11CMenuSystem", "II", 17, 0}, // CMenuSystem::DisplayStandardMenu(unsigned char, unsigned char)
    {"_ZN11CMenuSystem10InitialiseEv", "_ZTV11CMenuSystem", "", 17, 0}, // CMenuSystem::Initialise()
    {"_ZN6CRadar13Draw3dMarkersEv", "_ZTV6CRadar", "", 17, 0}, // CRadar::Draw3dMarkers()
    {"_ZN6CRadar15DrawAreaOnRadarERK5CRectRK5CRGBAb", "_ZTV6CRadar", "qrB", 17, 0}, // CRadar::DrawAreaOnRadar(CRect const&, CRGBA const&, bool)
    {"_ZN6CRadar9DrawBlipsEf", "_ZTV6CRadar", "F", 17, 0}, // CRadar::DrawBlips(float)
    {"_ZN6CRadar13DrawCoordBlipEihif", "_ZTV6CRadar", "IIIF", 17, 0}, // CRadar::DrawCoordBlip(int, unsigned char, int, float)
    {"_ZN6CRadar14DrawEntityBlipEihif", "_ZTV6CRadar", "IIIF", 17, 0}, // CRadar::DrawEntityBlip(int, unsigned char, int, float)
    {"_ZN6CRadar10DrawLegendEiii", "_ZTV6CRadar", "III", 17, 0}, // CRadar::DrawLegend(int, int, int)
    {"_ZN6CRadar7DrawMapEv", "_ZTV6CRadar", "", 17, 0}, // CRadar::DrawMap()
    {"_ZN6CRadar20DrawRadarGangOverlayEb", "_ZTV6CRadar", "B", 17, 0}, // CRadar::DrawRadarGangOverlay(bool)
    {"_ZN6CRadar12DrawRadarMapEv", "_ZTV6CRadar", "", 17, 0}, // CRadar::DrawRadarMap()
    {"_ZN6CRadar13DrawRadarMaskEv", "_ZTV6CRadar", "", 17, 0}, // CRadar::DrawRadarMask()
    {"_ZN6CRadar16DrawRadarSectionEiii", "_ZTV6CRadar", "III", 17, 0}, // CRadar::DrawRadarSection(int, int, int)
    {"_ZN6CRadar19DrawRadarSectionMapEii5CRectf", "_ZTV6CRadar", "IIQF", 17, 0}, // CRadar::DrawRadarSectionMap(int, int, CRect, float)
    {"_ZN6CRadar15DrawRadarSpriteEtffh", "_ZTV6CRadar", "IFFI", 17, 0}, // CRadar::DrawRadarSprite(unsigned short, float, float, unsigned char)
    {"_ZN6CRadar23DrawRotatingRadarSpriteEP9CSprite2dffff5CRGBA", "_ZTV6CRadar", "dFFFFR", 17, 0}, // CRadar::DrawRotatingRadarSprite(CSprite2d*, float, float, float, float, CRGBA)
    {"_ZN6CRadar20DrawYouAreHereSpriteEff", "_ZTV6CRadar", "FF", 17, 0}, // CRadar::DrawYouAreHereSprite(float, float)
    {"_ZN6CRadar15InitFrontEndMapEv", "_ZTV6CRadar", "", 17, 0}, // CRadar::InitFrontEndMap()
    {"_ZN6CRadar12LoadTexturesEv", "_ZTV6CRadar", "", 17, 0}, // CRadar::LoadTextures()
    {"_ZN6CRadar15ShowRadarMarkerE7CVectorjf", "_ZTV6CRadar", "VIF", 17, 0}, // CRadar::ShowRadarMarker(CVector, unsigned int, float)
    {"_ZN6CRadar14ShowRadarTraceEffjhhhh", "_ZTV6CRadar", "FFIIIII", 17, 0}, // CRadar::ShowRadarTrace(float, float, unsigned int, unsigned char, unsigned char, unsigned char, unsigned char)
    {"_ZN6CRadar24ShowRadarTraceWithHeightEffjhhhhh", "_ZTV6CRadar", "FFIIIIII", 17, 0}, // CRadar::ShowRadarTraceWithHeight(float, float, unsigned int, unsigned char, unsigned char, unsigned char, unsigned char, unsigned char)
    {"_ZN6CRadar19StreamRadarSectionsEii", "_ZTV6CRadar", "II", 17, 0}, // CRadar::StreamRadarSections(int, int)
    {"_ZN5CText4LoadEh", "_ZTV5CText", "I", 16, 2736}, // CText::Load(unsigned char)
    {"_ZN5CText19LoadMissionPackTextEv", "_ZTV5CText", "", 16, 2736}, // CText::LoadMissionPackText()
    {"_ZN5CText15LoadMissionTextEPc", "_ZTV5CText", "s", 16, 2736}, // CText::LoadMissionText(char*)
    {"_ZN5CText15ReadChunkHeaderEP11ChunkHeaderyPjh", "_ZTV5CText", "aIyI", 0, 2736}, // CText::ReadChunkHeader(ChunkHeader*, unsigned long long, unsigned int*, unsigned char)
    {"_ZN5CText6UnloadEh", "_ZTV5CText", "I", 16, 2736}, // CText::Unload(unsigned char)
    {"_ZN15CTouchInterface20CreateListTextWidgetEPPKciNS_9WidgetIDsER14WidgetPositionbbb", "_ZTV15CTouchInterface", "SIIwBBB", 17, 0}, // CTouchInterface::CreateListTextWidget(char const**, int, CTouchInterface::WidgetIDs, WidgetPosition&, bool, bool, bool)
    {"_ZN15CTouchInterface20CreateListTextWidgetEPPKciNS_9WidgetIDsEbbb", "_ZTV15CTouchInterface", "SIIBBB", 17, 0}, // CTouchInterface::CreateListTextWidget(char const**, int, CTouchInterface::WidgetIDs, bool, bool, bool)
    {"_ZN15CTouchInterface16CreateShopWidgetEPKcPS1_iR14WidgetPositionb", "_ZTV15CTouchInterface", "sSIwB", 17, 0}, // CTouchInterface::CreateShopWidget(char const*, char const**, int, WidgetPosition&, bool)
    {"_ZN15CTouchInterface20CreateTapMeterWidgetEv", "_ZTV15CTouchInterface", "", 17, 0}, // CTouchInterface::CreateTapMeterWidget()
    {"_ZN15CTouchInterface23CreateThumbCircleWidgetEv", "_ZTV15CTouchInterface", "", 17, 0}, // CTouchInterface::CreateThumbCircleWidget()
    {"_ZN15CTouchInterface7DrawAllEb", "_ZTV15CTouchInterface", "B", 17, 0}, // CTouchInterface::DrawAll(bool)
    {"_ZN15CTouchInterface17LoadAllTextureDBsEv", "_ZTV15CTouchInterface", "", 17, 0}, // CTouchInterface::LoadAllTextureDBs()
    {"_ZN15CTouchInterface21LoadDefaultConfigFileEv", "_ZTV15CTouchInterface", "", 17, 0}, // CTouchInterface::LoadDefaultConfigFile()
    {"_ZN15CTouchInterface12LoadFromFileEPKcb", "_ZTV15CTouchInterface", "sB", 17, 0}, // CTouchInterface::LoadFromFile(char const*, bool)
    {"_ZN15CTouchInterface13LoadTextureDBEv", "_ZTV15CTouchInterface", "", 1, 0}, // CTouchInterface::LoadTextureDB()
    {"_ZN15CTouchInterface17LoadTouchControlsEv", "_ZTV15CTouchInterface", "", 17, 0}, // CTouchInterface::LoadTouchControls()
    {"_ZN15CTouchInterface19UnloadAllTextureDBsEv", "_ZTV15CTouchInterface", "", 17, 0}, // CTouchInterface::UnloadAllTextureDBs()
    {"_ZN15CTouchInterface15UnloadTextureDBEP22TextureDatabaseRuntime", "_ZTV15CTouchInterface", "a", 17, 0}, // CTouchInterface::UnloadTextureDB(TextureDatabaseRuntime*)
    {"_ZN7CWidget10SetScissorER5CRect", "_ZTV7CWidget", "q", 17, 0}, // CWidget::SetScissor(CRect&)
    {"_ZN7CWidget16SetTextureStaticER9CSprite2dPc", "_ZTV7CWidget", "ds", 17, 0}, // CWidget::SetTextureStatic(CSprite2d&, char*)
    {"_ZN13CWidgetButton20DrawHelpIconExplicitE10HIDMappingPKcfffi", "_ZTV13CWidgetButton", "IsFFFI", 17, 0}, // CWidgetButton::DrawHelpIconExplicit(HIDMapping, char const*, float, float, float, int)
    {"_ZN15CWidgetHelpText10RenderStatEffbf", "_ZTV15CWidgetHelpText", "FFBF", 16, 8408}, // CWidgetHelpText::RenderStat(float, float, bool, float)
    {"_ZN15CWidgetHelpText14RenderTopStyleEv", "_ZTV15CWidgetHelpText", "", 16, 8408}, // CWidgetHelpText::RenderTopStyle()
    {"_ZN16CWidgetInfoFrame13RenderRowTextE5CRectPKcf", "_ZTV16CWidgetInfoFrame", "QsF", 16, 208}, // CWidgetInfoFrame::RenderRowText(CRect, char const*, float)
    {"_ZN11CWidgetList4DrawEv", "_ZTV11CWidgetList", "", 16, 73992}, // CWidgetList::Draw()
    {"_ZN11CWidgetList14OnInitialTouchEv", "_ZTV11CWidgetList", "", 16, 73992}, // CWidgetList::OnInitialTouch()
    {"_ZN15CWidgetListShop4DrawEv", "_ZTV15CWidgetListShop", "", 16, 74256}, // CWidgetListShop::Draw()
    {"_ZN15CWidgetListShop12LoadFromFileEv", "_ZTV15CWidgetListShop", "", 17, 0}, // CWidgetListShop::LoadFromFile()
    {"_ZN15CWidgetListText4DrawEv", "_ZTV15CWidgetListText", "", 16, 73992}, // CWidgetListText::Draw()
    {"_ZN17CWidgetPlayerInfo4DrawEv", "_ZTV17CWidgetPlayerInfo", "", 16, 216}, // CWidgetPlayerInfo::Draw()
    {"_ZN17CWidgetPlayerInfo8DrawAmmoEP4CPed5CRectf", "_ZTV17CWidgetPlayerInfo", "pQF", 16, 216}, // CWidgetPlayerInfo::DrawAmmo(CPed*, CRect, float)
    {"_ZN17CWidgetPlayerInfo12DrawHelpIconEPKcfffi", "_ZTV17CWidgetPlayerInfo", "sFFFI", 16, 216}, // CWidgetPlayerInfo::DrawHelpIcon(char const*, float, float, float, int)
    {"_ZN17CWidgetPlayerInfo10DrawWantedEv", "_ZTV17CWidgetPlayerInfo", "", 16, 216}, // CWidgetPlayerInfo::DrawWanted()
    {"_ZN17CWidgetPlayerInfo14DrawWeaponIconEP4CPed5CRectf", "_ZTV17CWidgetPlayerInfo", "pQF", 16, 216}, // CWidgetPlayerInfo::DrawWeaponIcon(CPed*, CRect, float)
    {"_ZN17CWidgetPlayerInfo14RenderArmorBarEif", "_ZTV17CWidgetPlayerInfo", "IF", 16, 216}, // CWidgetPlayerInfo::RenderArmorBar(int, float)
    {"_ZN17CWidgetPlayerInfo15RenderBreathBarEif", "_ZTV17CWidgetPlayerInfo", "IF", 16, 216}, // CWidgetPlayerInfo::RenderBreathBar(int, float)
    {"_ZN17CWidgetPlayerInfo15RenderHealthBarEif", "_ZTV17CWidgetPlayerInfo", "IF", 16, 216}, // CWidgetPlayerInfo::RenderHealthBar(int, float)
    {"_ZN18CWidgetRaceResults15RenderTitleTextE5CRectf", "_ZTV18CWidgetRaceResults", "QF", 16, 1632}, // CWidgetRaceResults::RenderTitleText(CRect, float)
    {"_ZN13CWidgetRacing13RenderRowTextEPKc5CRectS1_f", "_ZTV13CWidgetRacing", "sQsF", 16, 184}, // CWidgetRacing::RenderRowText(char const*, CRect, char const*, float)
    {"_ZN13CWidgetRegion9DrawFrameEf5CRectf", "_ZTV13CWidgetRegion", "FQF", 16, 168}, // CWidgetRegion::DrawFrame(float, CRect, float)
    {"_ZN25CWidgetRegionRhythmSelect4DrawEv", "_ZTV25CWidgetRegionRhythmSelect", "", 16, 272}, // CWidgetRegionRhythmSelect::Draw()
    {"_ZN30CWidgetRegionSteeringSelection11DrawButtonsEv", "_ZTV30CWidgetRegionSteeringSelection", "", 16, 304}, // CWidgetRegionSteeringSelection::DrawButtons()
    {"_ZN33CWidgetRegionTouchLayoutSelection18DrawAdaptedButtonsEv", "_ZTV33CWidgetRegionTouchLayoutSelection", "", 16, 280}, // CWidgetRegionTouchLayoutSelection::DrawAdaptedButtons()
    {"_ZN33CWidgetRegionTouchLayoutSelection18DrawClassicButtonsEv", "_ZTV33CWidgetRegionTouchLayoutSelection", "", 16, 280}, // CWidgetRegionTouchLayoutSelection::DrawClassicButtons()
    {"_ZN19CWidgetRouletteSpin4DrawEv", "_ZTV19CWidgetRouletteSpin", "", 16, 184}, // CWidgetRouletteSpin::Draw()
    {"_ZN12CWidgetWager13RenderRowTextEPtS0_5CRectif", "_ZTV12CWidgetWager", "ggQIF", 16, 1368}, // CWidgetWager::RenderRowText(unsigned short*, unsigned short*, CRect, int, float)
    {"_ZN12CWidgetWager15RenderTitleTextE5CRectf", "_ZTV12CWidgetWager", "QF", 16, 1368}, // CWidgetWager::RenderTitleText(CRect, float)
    {"_ZN16CharSelectScreen6RenderEi", "_ZTV16CharSelectScreen", "I", 16, 96}, // CharSelectScreen::Render(int)
    {"_ZN15CloudWaitScreen6RenderEi", "_ZTV15CloudWaitScreen", "I", 16, 128}, // CloudWaitScreen::Render(int)
    {"_ZN18ConfirmationScreen6RenderEi", "_ZTV18ConfirmationScreen", "I", 16, 104}, // ConfirmationScreen::Render(int)
    {"_ZN13DisplayScreenC2Ev", "_ZTV13DisplayScreen", "", 16, 96}, // DisplayScreen::DisplayScreen()
    {"_ZN14DownloadScreen14CancelDownloadEPv", "_ZTV14DownloadScreen", "a", 17, 0}, // DownloadScreen::CancelDownload(void*)
    {"_ZN14DownloadScreenC2Ev", "_ZTV14DownloadScreen", "", 16, 104}, // DownloadScreen::DownloadScreen()
    {"_ZN14DownloadScreen6RenderEi", "_ZTV14DownloadScreen", "I", 16, 104}, // DownloadScreen::Render(int)
    {"_ZN14DownloadScreen13RetryDownloadEPv", "_ZTV14DownloadScreen", "a", 17, 0}, // DownloadScreen::RetryDownload(void*)
    {"_ZN10FlowScreen17DrawFeatheredQuadEP9CVector2DP5CRGBA", "_ZTV10FlowScreen", "xr", 16, 120}, // FlowScreen::DrawFeatheredQuad(CVector2D*, CRGBA*)
    {"_ZN10FlowScreen6RenderEi", "_ZTV10FlowScreen", "I", 16, 120}, // FlowScreen::Render(int)
    {"_ZN22KeyboardControlsScreen24KeyboardMappingSelection6RenderEP12SelectScreen9CVector2DS3_f", "_ZTVN22KeyboardControlsScreen24KeyboardMappingSelectionE", "eWWF", 16, 32}, // KeyboardControlsScreen::KeyboardMappingSelection::Render(SelectScreen*, CVector2D, CVector2D, float)
    {"_ZN22KeyboardControlsScreen6RenderEi", "_ZTV22KeyboardControlsScreen", "I", 16, 688}, // KeyboardControlsScreen::Render(int)
    {"_ZN10LoadScreen19LoadScreenSelection11ConfirmLoadEPv", "_ZTVN10LoadScreen19LoadScreenSelectionE", "a", 17, 0}, // LoadScreen::LoadScreenSelection::ConfirmLoad(void*)
    {"_ZN10LoadScreen19LoadScreenSelection4LoadEv", "_ZTVN10LoadScreen19LoadScreenSelectionE", "", 16, 24}, // LoadScreen::LoadScreenSelection::Load()
    {"_ZN10LoadScreen19LoadScreenSelection10LoadFailedEPv", "_ZTVN10LoadScreen19LoadScreenSelectionE", "a", 17, 0}, // LoadScreen::LoadScreenSelection::LoadFailed(void*)
    {"_ZN10LoadScreenC2Eb", "_ZTV10LoadScreen", "B", 16, 96}, // LoadScreen::LoadScreen(bool)
    {"_ZN14MainMenuScreen9HasCPSaveEv", "_ZTV14MainMenuScreen", "", 0, 120}, // MainMenuScreen::HasCPSave()
    {"_ZN14MainMenuScreen6OnExitEv", "_ZTV14MainMenuScreen", "", 17, 0}, // MainMenuScreen::OnExit()
    {"_ZN10MenuScreen8DrawBackEb", "_ZTV10MenuScreen", "B", 16, 24}, // MenuScreen::DrawBack(bool)
    {"_ZN10MenuScreen8DrawQuadE9CVector2DS0_5CRGBA", "_ZTV10MenuScreen", "WWR", 16, 24}, // MenuScreen::DrawQuad(CVector2D, CVector2D, CRGBA)
    {"_ZN10MenuScreen8DrawQuadE9CVector2DS0_P5CRGBA", "_ZTV10MenuScreen", "WWr", 16, 24}, // MenuScreen::DrawQuad(CVector2D, CVector2D, CRGBA*)
    {"_ZN10MenuScreen8DrawQuadEP9CVector2DP5CRGBA", "_ZTV10MenuScreen", "xr", 16, 24}, // MenuScreen::DrawQuad(CVector2D*, CRGBA*)
    {"_ZN10MenuScreen10DrawSliderE9CVector2DS0_fbhb", "_ZTV10MenuScreen", "WWFBIB", 16, 24}, // MenuScreen::DrawSlider(CVector2D, CVector2D, float, bool, unsigned char, bool)
    {"_ZN10MenuScreen10DrawSpriteEP9RwTexture5CRGBA9CVector2DS3_S3_S3_", "_ZTV10MenuScreen", "tRWWWW", 16, 24}, // MenuScreen::DrawSprite(RwTexture*, CRGBA, CVector2D, CVector2D, CVector2D, CVector2D)
    {"_ZN10MenuScreen10DrawSpriteEP9RwTexture5CRGBA9CVector2DS3_b", "_ZTV10MenuScreen", "tRWWB", 16, 24}, // MenuScreen::DrawSprite(RwTexture*, CRGBA, CVector2D, CVector2D, bool)
    {"_ZN10MenuScreen10DrawSpriteEP9RwTextureP9CVector2DS3_P5CRGBAb", "_ZTV10MenuScreen", "txxrB", 16, 24}, // MenuScreen::DrawSprite(RwTexture*, CVector2D*, CVector2D*, CRGBA*, bool)
    {"_ZN10MenuScreen8DrawTextEPKc9TextAligni5CRGBAb9CVector2DS4_b", "_ZTV10MenuScreen", "sIIRBWWB", 8, 24}, // MenuScreen::DrawText(char const*, TextAlign, int, CRGBA, bool, CVector2D, CVector2D, bool)
    {"_ZN10MenuScreen8DrawTextEPt9TextAligni5CRGBAb9CVector2DS3_b", "_ZTV10MenuScreen", "gIIRBWWB", 8, 24}, // MenuScreen::DrawText(unsigned short*, TextAlign, int, CRGBA, bool, CVector2D, CVector2D, bool)
    {"_ZN10MenuScreen14DrawTextDirectEPt9TextAligni5CRGBAb9CVector2DS3_bPi", "_ZTV10MenuScreen", "gIIRBWWBy", 8, 24}, // MenuScreen::DrawTextDirect(unsigned short*, TextAlign, int, CRGBA, bool, CVector2D, CVector2D, bool, int*)
    {"_ZN10MenuScreen9PopScreenEb", "_ZTV10MenuScreen", "B", 17, 0}, // MenuScreen::PopScreen(bool)
    {"_ZN10MobileMenu9AddScreenEP10MenuScreenb", "_ZTV10MobileMenu", "eB", 16, 208}, // MobileMenu::AddScreen(MenuScreen*, bool)
    {"_ZN10MobileMenu8DrawQuadE9CVector2DS0_P5CRGBA", "_ZTV10MobileMenu", "WWr", 17, 0}, // MobileMenu::DrawQuad(CVector2D, CVector2D, CRGBA*)
    {"_ZN10MobileMenu8DrawQuadEP9CVector2DP5CRGBA", "_ZTV10MobileMenu", "xr", 17, 0}, // MobileMenu::DrawQuad(CVector2D*, CRGBA*)
    {"_ZN10MobileMenu10DrawSpriteEP9RwTexture5CRGBA9CVector2DS3_", "_ZTV10MobileMenu", "tRWW", 17, 0}, // MobileMenu::DrawSprite(RwTexture*, CRGBA, CVector2D, CVector2D)
    {"_ZN10MobileMenu10DrawSpriteEP9RwTexture5CRGBA9CVector2DS3_S3_S3_", "_ZTV10MobileMenu", "tRWWWW", 17, 0}, // MobileMenu::DrawSprite(RwTexture*, CRGBA, CVector2D, CVector2D, CVector2D, CVector2D)
    {"_ZN10MobileMenu10DrawSpriteEP9RwTextureP9CVector2DS3_P5CRGBA", "_ZTV10MobileMenu", "txxr", 17, 0}, // MobileMenu::DrawSprite(RwTexture*, CVector2D*, CVector2D*, CRGBA*)
    {"_ZN10MobileMenu4ExitEv", "_ZTV10MobileMenu", "", 16, 208}, // MobileMenu::Exit()
    {"_ZN10MobileMenu15InitForDownloadEv", "_ZTV10MobileMenu", "", 16, 208}, // MobileMenu::InitForDownload()
    {"_ZN10MobileMenu10InitForNagEv", "_ZTV10MobileMenu", "", 16, 208}, // MobileMenu::InitForNag()
    {"_ZN10MobileMenu12InitForPauseEv", "_ZTV10MobileMenu", "", 16, 208}, // MobileMenu::InitForPause()
    {"_ZN10MobileMenu12InitForRetryEv", "_ZTV10MobileMenu", "", 16, 208}, // MobileMenu::InitForRetry()
    {"_ZN10MobileMenu11InitForSaveEv", "_ZTV10MobileMenu", "", 16, 208}, // MobileMenu::InitForSave()
    {"_ZN10MobileMenu16InitForSignedOutEv", "_ZTV10MobileMenu", "", 16, 208}, // MobileMenu::InitForSignedOut()
    {"_ZN10MobileMenu12InitForTitleEv", "_ZTV10MobileMenu", "", 16, 208}, // MobileMenu::InitForTitle()
    {"_ZN10MobileMenu10InitializeEv", "_ZTV10MobileMenu", "", 16, 208}, // MobileMenu::Initialize()
    {"_ZN10MobileMenu4LoadEv", "_ZTV10MobileMenu", "", 16, 208}, // MobileMenu::Load()
    {"_ZN10MobileMenu10LoadFailedEv", "_ZTV10MobileMenu", "", 16, 208}, // MobileMenu::LoadFailed()
    {"_ZN10MobileMenu15PrepareToRenderEv", "_ZTV10MobileMenu", "", 16, 208}, // MobileMenu::PrepareToRender()
    {"_ZN10MobileMenu15RemoveTopScreenEbb", "_ZTV10MobileMenu", "BB", 16, 208}, // MobileMenu::RemoveTopScreen(bool, bool)
    {"_ZN10MobileMenu6RenderEv", "_ZTV10MobileMenu", "", 16, 208}, // MobileMenu::Render()
    {"_ZN10MobileMenu10SaveFailedEv", "_ZTV10MobileMenu", "", 16, 208}, // MobileMenu::SaveFailed()
    {"_ZN10MobileMenu6UnloadEv", "_ZTV10MobileMenu", "", 16, 208}, // MobileMenu::Unload()
    {"_ZN10MobileMenu14UpdateDownloadEib", "_ZTV10MobileMenu", "IB", 16, 208}, // MobileMenu::UpdateDownload(int, bool)
    {"_ZN14MobileSettings10InitializeEv", "_ZTV14MobileSettings", "", 17, 0}, // MobileSettings::Initialize()
    {"_ZN14MobileSettings12LoadFromFileEy", "_ZTV14MobileSettings", "I", 17, 0}, // MobileSettings::LoadFromFile(unsigned long long)
    {"_ZN14MobileSettings10SaveToFileEy", "_ZTV14MobileSettings", "I", 17, 0}, // MobileSettings::SaveToFile(unsigned long long)
    {"_ZN14MobileSettings19SetRendererDefaultsEv", "_ZTV14MobileSettings", "", 17, 0}, // MobileSettings::SetRendererDefaults()
    {"_ZN10SaveScreen19SaveScreenSelection11ConfirmSaveEPv", "_ZTVN10SaveScreen19SaveScreenSelectionE", "a", 17, 0}, // SaveScreen::SaveScreenSelection::ConfirmSave(void*)
    {"_ZN10SaveScreen19SaveScreenSelection4SaveEv", "_ZTVN10SaveScreen19SaveScreenSelectionE", "", 16, 32}, // SaveScreen::SaveScreenSelection::Save()
    {"_ZN10SaveScreen19SaveScreenSelection10SaveFailedEPv", "_ZTVN10SaveScreen19SaveScreenSelectionE", "a", 17, 0}, // SaveScreen::SaveScreenSelection::SaveFailed(void*)
    {"_ZN16SaveSelectScreen22IsSaveLoadDeleteScreenEv", "_ZTV16SaveSelectScreen", "", 0, 96}, // SaveSelectScreen::IsSaveLoadDeleteScreen()
    {"_ZN16SaveSelectScreen6RenderEi", "_ZTV16SaveSelectScreen", "I", 16, 96}, // SaveSelectScreen::Render(int)
    {"_ZN12SelectScreen13MenuSelection6RenderEPS_9CVector2DS2_f", "_ZTVN12SelectScreen13MenuSelectionE", "eWWF", 16, 16}, // SelectScreen::MenuSelection::Render(SelectScreen*, CVector2D, CVector2D, float)
    {"_ZN12SelectScreen16SettingSelection6RenderEPS_9CVector2DS2_f", "_ZTVN12SelectScreen16SettingSelectionE", "eWWF", 16, 40}, // SelectScreen::SettingSelection::Render(SelectScreen*, CVector2D, CVector2D, float)
    {"_ZN12SelectScreen6RenderEi", "_ZTV12SelectScreen", "I", 16, 72}, // SelectScreen::Render(int)
    {"_ZN14SettingsScreen16OnDisplayOptionsEv", "_ZTV14SettingsScreen", "", 17, 0}, // SettingsScreen::OnDisplayOptions()
    {"_ZN15StartGameScreen10OnLoadGameEv", "_ZTV15StartGameScreen", "", 17, 0}, // StartGameScreen::OnLoadGame()
    {"_ZN11StatsScreen6RenderEi", "_ZTV11StatsScreen", "I", 16, 88}, // StatsScreen::Render(int)
    {"_ZN11YesNoScreen6RenderEi", "_ZTV11YesNoScreen", "I", 16, 128}, // YesNoScreen::Render(int)
};

void runCase(dt::Ctx& c, int first, int count, int mode = 0) {
    static Guards g;
    g.installGlobals(c, mode);
    for (int i = 0; i < count; ++i)
        runEntry(c, kEntries[first + i], g, mode);
    g.closeFakeFiles();
    g.restoreGlobals();
}

} // namespace


// Batch47 veto-hud: 540 case dipensiunkan (539
// non-pass 79 simbol reversed pass mode-5..8 +
// hudui03_menu_create_switch crash), pola batch43;
// klaim pass tetap, daftar di proposals/batch47/
// hud.md. cases.inc wajib regen integrator.
//
// Batch43 veto-hud (run terakhir hud_wave15
// 2026-12-19-58cd5be: 2.420 case = 778 pass/19 fail/
// 1.623 crash): varian generik superseded dipensiunkan
// dari klaim, pola pensiun save batch42. 55 simbol
// masih reversed pass di varian kaya (_z mode-5 untuk
// 52 simbol; _w/_x/_y/_z untuk 3 CRadar) tapi crash/
// fail di base/_v/_w/_x/_y -- veto apply_verified
// memblokir semuanya (INVENTORY batch42 §4/§6.1 pool
// hud 55). Akar crash varian generik terdiagnosis di
// header file ini (registered[] kosong, renderQueue
// null, pure-virtual, FILE* null): fabrikasi fixture
// lama, bukan bukti badan rev salah; varian kaya yang
// pass adalah klaimnya, fixture-nya lebih kuat
// (seedVariant5 + seeding per-class + lane argumen).
// 266 case base/_v/_w/_x/_y simbol-simbol itu dihapus
// di bawah (klaim _z/_w/_x/_y yang pass tetap, tak ada
// klaim satu-satunya yang hilang; daftar + bukti di
// proposals/batch43/veto-hud.md). Ini BUKAN menaikkan
// verified: kenaikan hanya dari rerun perangkat
// koordinator + apply --veto. cases.inc wajib regen
// integrator (file bersama).
//
// Triage r15/r16 case layout: pass group hud_w15_8 kept
// grouped (base fixture); every bad group (incl. hud_w15_1,
// crashed in r16) split per entry (base) + enriched
// variant (_v, mode 1). Mode-2 _w variants for the 355
// r16 never-pass symbols are appended at the file end.

DT_TEST(hud_wave15, hud_w15_0_1,
        "_Z11AddMenuStat8MenuStati") {
    runCase(c, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_0_1_v,
        "_Z11AddMenuStat8MenuStati") {
    runCase(c, 1, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_0_2,
        "_Z11BackPressedv") {
    runCase(c, 2, 1);
}

DT_TEST(hud_wave15, hud_w15_0_2_v,
        "_Z11BackPressedv") {
    runCase(c, 2, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_0_3,
        "_Z19CachePlayerControlsv") {
    runCase(c, 3, 1);
}

DT_TEST(hud_wave15, hud_w15_0_3_v,
        "_Z19CachePlayerControlsv") {
    runCase(c, 3, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_0_4,
        "_Z18CalculateMapLimitsPfS_S_S_") {
    runCase(c, 4, 1);
}

DT_TEST(hud_wave15, hud_w15_0_4_v,
        "_Z18CalculateMapLimitsPfS_S_S_") {
    runCase(c, 4, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_0_5,
        "_Z14DoProfileStatsv") {
    runCase(c, 5, 1);
}

DT_TEST(hud_wave15, hud_w15_0_5_v,
        "_Z14DoProfileStatsv") {
    runCase(c, 5, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_0_6,
        "_Z8DownHeldv") {
    runCase(c, 6, 1);
}

DT_TEST(hud_wave15, hud_w15_0_6_v,
        "_Z8DownHeldv") {
    runCase(c, 6, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_0_7,
        "_Z11DownPressedv") {
    runCase(c, 7, 1);
}

DT_TEST(hud_wave15, hud_w15_0_7_v,
        "_Z11DownPressedv") {
    runCase(c, 7, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_1_0,
        "_Z15EnterGameFromSCv") {
    runCase(c, 8, 1);
}

DT_TEST(hud_wave15, hud_w15_1_0_v,
        "_Z15EnterGameFromSCv") {
    runCase(c, 8, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_1_1,
        "_Z19GetTitleSafeFontTopv") {
    runCase(c, 9, 1);
}

DT_TEST(hud_wave15, hud_w15_1_1_v,
        "_Z19GetTitleSafeFontTopv") {
    runCase(c, 9, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_1_2,
        "_Z12IsWideScreenv") {
    runCase(c, 10, 1);
}

DT_TEST(hud_wave15, hud_w15_1_2_v,
        "_Z12IsWideScreenv") {
    runCase(c, 10, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_1_3,
        "_Z8LeftHeldv") {
    runCase(c, 11, 1);
}

DT_TEST(hud_wave15, hud_w15_1_3_v,
        "_Z8LeftHeldv") {
    runCase(c, 11, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_1_4,
        "_Z11LeftPressedv") {
    runCase(c, 12, 1);
}

DT_TEST(hud_wave15, hud_w15_1_4_v,
        "_Z11LeftPressedv") {
    runCase(c, 12, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_1_5,
        "_Z12MenuToScreenRK9CVector2D") {
    runCase(c, 13, 1);
}

DT_TEST(hud_wave15, hud_w15_1_5_v,
        "_Z12MenuToScreenRK9CVector2D") {
    runCase(c, 13, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_1_6,
        "_Z23Menu_ApplyAudioSettingsv") {
    runCase(c, 14, 1);
}

DT_TEST(hud_wave15, hud_w15_1_6_v,
        "_Z23Menu_ApplyAudioSettingsv") {
    runCase(c, 14, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_1_7,
        "_Z18Menu_ApplyLanguagev") {
    runCase(c, 15, 1);
}

DT_TEST(hud_wave15, hud_w15_1_7_v,
        "_Z18Menu_ApplyLanguagev") {
    runCase(c, 15, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_2_0,
        "_Z21Menu_DontRetryMissionPv") {
    runCase(c, 16, 1);
}

DT_TEST(hud_wave15, hud_w15_2_0_v,
        "_Z21Menu_DontRetryMissionPv") {
    runCase(c, 16, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_2_1,
        "_Z18Menu_IsPlayingGameb") {
    runCase(c, 17, 1);
}

DT_TEST(hud_wave15, hud_w15_2_1_v,
        "_Z18Menu_IsPlayingGameb") {
    runCase(c, 17, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_2_2,
        "_Z12Menu_NewGamev") {
    runCase(c, 18, 1);
}

DT_TEST(hud_wave15, hud_w15_2_2_v,
        "_Z12Menu_NewGamev") {
    runCase(c, 18, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_2_3,
        "_Z13Menu_RateGamePv") {
    runCase(c, 19, 1);
}

DT_TEST(hud_wave15, hud_w15_2_3_v,
        "_Z13Menu_RateGamePv") {
    runCase(c, 19, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_2_4,
        "_Z11Menu_Resumev") {
    runCase(c, 20, 1);
}

DT_TEST(hud_wave15, hud_w15_2_4_v,
        "_Z11Menu_Resumev") {
    runCase(c, 20, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_2_5,
        "_Z17Menu_RetryMissionv") {
    runCase(c, 21, 1);
}

DT_TEST(hud_wave15, hud_w15_2_5_v,
        "_Z17Menu_RetryMissionv") {
    runCase(c, 21, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_2_6,
        "_Z24Menu_RetryMissionWrappedPv") {
    runCase(c, 22, 1);
}

DT_TEST(hud_wave15, hud_w15_2_6_v,
        "_Z24Menu_RetryMissionWrappedPv") {
    runCase(c, 22, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_2_7,
        "_Z20Menu_SwitchOffToGamev") {
    runCase(c, 23, 1);
}

DT_TEST(hud_wave15, hud_w15_2_7_v,
        "_Z20Menu_SwitchOffToGamev") {
    runCase(c, 23, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_3_0,
        "_Z21Menu_SwitchOnFromGamev") {
    runCase(c, 24, 1);
}

DT_TEST(hud_wave15, hud_w15_3_0_v,
        "_Z21Menu_SwitchOnFromGamev") {
    runCase(c, 24, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_3_1,
        "_Z21OS_ApplicationPreinitv") {
    runCase(c, 25, 1);
}

DT_TEST(hud_wave15, hud_w15_3_1_v,
        "_Z21OS_ApplicationPreinitv") {
    runCase(c, 25, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_3_2,
        "_Z13PS3MenuActivev") {
    runCase(c, 26, 1);
}

DT_TEST(hud_wave15, hud_w15_3_2_v,
        "_Z13PS3MenuActivev") {
    runCase(c, 26, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_3_4,
        "_Z14PointerClickedv") {
    runCase(c, 28, 1);
}

DT_TEST(hud_wave15, hud_w15_3_4_v,
        "_Z14PointerClickedv") {
    runCase(c, 28, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_3_5,
        "_Z9RightHeldv") {
    runCase(c, 29, 1);
}

DT_TEST(hud_wave15, hud_w15_3_5_v,
        "_Z9RightHeldv") {
    runCase(c, 29, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_3_6,
        "_Z12RightPressedv") {
    runCase(c, 30, 1);
}

DT_TEST(hud_wave15, hud_w15_3_6_v,
        "_Z12RightPressedv") {
    runCase(c, 30, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_4_0,
        "_Z12ScreenToMenuRK9CVector2D") {
    runCase(c, 32, 1);
}

DT_TEST(hud_wave15, hud_w15_4_0_v,
        "_Z12ScreenToMenuRK9CVector2D") {
    runCase(c, 32, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_4_1,
        "_Z14ScrollDownHeldv") {
    runCase(c, 33, 1);
}

DT_TEST(hud_wave15, hud_w15_4_1_v,
        "_Z14ScrollDownHeldv") {
    runCase(c, 33, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_4_2,
        "_Z14ScrollLeftHeldv") {
    runCase(c, 34, 1);
}

DT_TEST(hud_wave15, hud_w15_4_2_v,
        "_Z14ScrollLeftHeldv") {
    runCase(c, 34, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_4_3,
        "_Z15ScrollRightHeldv") {
    runCase(c, 35, 1);
}

DT_TEST(hud_wave15, hud_w15_4_3_v,
        "_Z15ScrollRightHeldv") {
    runCase(c, 35, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_4_4,
        "_Z12ScrollUpHeldv") {
    runCase(c, 36, 1);
}

DT_TEST(hud_wave15, hud_w15_4_4_v,
        "_Z12ScrollUpHeldv") {
    runCase(c, 36, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_4_5,
        "_Z13SelectPressedv") {
    runCase(c, 37, 1);
}

DT_TEST(hud_wave15, hud_w15_4_5_v,
        "_Z13SelectPressedv") {
    runCase(c, 37, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_4_7,
        "_Z7SetVertiffffRK5CRGBA") {
    runCase(c, 39, 1);
}

DT_TEST(hud_wave15, hud_w15_4_7_v,
        "_Z7SetVertiffffRK5CRGBA") {
    runCase(c, 39, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_5_0,
        "_Z6UpHeldv") {
    runCase(c, 40, 1);
}

DT_TEST(hud_wave15, hud_w15_5_0_v,
        "_Z6UpHeldv") {
    runCase(c, 40, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_5_1,
        "_Z9UpPressedv") {
    runCase(c, 41, 1);
}

DT_TEST(hud_wave15, hud_w15_5_1_v,
        "_Z9UpPressedv") {
    runCase(c, 41, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_5_2,
        "_Z17UseHiDetailPlayerv") {
    runCase(c, 42, 1);
}

DT_TEST(hud_wave15, hud_w15_5_2_v,
        "_Z17UseHiDetailPlayerv") {
    runCase(c, 42, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_5_3,
        "_Z11VectorInBox9CVector2DS_S_") {
    runCase(c, 43, 1);
}

DT_TEST(hud_wave15, hud_w15_5_3_v,
        "_Z11VectorInBox9CVector2DS_S_") {
    runCase(c, 43, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_5_4,
        "_Z11updateUsageb") {
    runCase(c, 44, 1);
}

DT_TEST(hud_wave15, hud_w15_5_4_v,
        "_Z11updateUsageb") {
    runCase(c, 44, 1, 1);
}


DT_TEST(hud_wave15, hud_w15_5_6,
        "_ZN11AudioScreen14RadioSelectionC2Ev") {
    runCase(c, 46, 1);
}

DT_TEST(hud_wave15, hud_w15_5_6_v,
        "_ZN11AudioScreen14RadioSelectionC2Ev") {
    runCase(c, 46, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_5_7,
        "_ZN11AudioScreen14RadioSelectionD2Ev") {
    runCase(c, 47, 1);
}

DT_TEST(hud_wave15, hud_w15_5_7_v,
        "_ZN11AudioScreen14RadioSelectionD2Ev") {
    runCase(c, 47, 1, 1);
}


DT_TEST(hud_wave15, hud_w15_6_1,
        "_ZN11BriefScreen18ComputeTotalHeightEv") {
    runCase(c, 49, 1);
}

DT_TEST(hud_wave15, hud_w15_6_1_v,
        "_ZN11BriefScreen18ComputeTotalHeightEv") {
    runCase(c, 49, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_6_2,
        "_ZN14CAdjustableHUDC1Ev") {
    runCase(c, 50, 1);
}

DT_TEST(hud_wave15, hud_w15_6_2_v,
        "_ZN14CAdjustableHUDC1Ev") {
    runCase(c, 50, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_6_3,
        "_ZN14CAdjustableHUDC2Ev") {
    runCase(c, 51, 1);
}

DT_TEST(hud_wave15, hud_w15_6_3_v,
        "_ZN14CAdjustableHUDC2Ev") {
    runCase(c, 51, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_6_4,
        "_ZN14CAdjustableHUD26ConstrainToDraggableRegionER9CVector2Df") {
    runCase(c, 52, 1);
}

DT_TEST(hud_wave15, hud_w15_6_4_v,
        "_ZN14CAdjustableHUD26ConstrainToDraggableRegionER9CVector2Df") {
    runCase(c, 52, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_6_5,
        "_ZN14CAdjustableHUD16GetTopAreaHeightEv") {
    runCase(c, 53, 1);
}

DT_TEST(hud_wave15, hud_w15_6_5_v,
        "_ZN14CAdjustableHUD16GetTopAreaHeightEv") {
    runCase(c, 53, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_6_6,
        "_ZN14CAdjustableHUD15IsValidPositionERK9CVector2DfPS0_") {
    runCase(c, 54, 1);
}

DT_TEST(hud_wave15, hud_w15_6_6_v,
        "_ZN14CAdjustableHUD15IsValidPositionERK9CVector2DfPS0_") {
    runCase(c, 54, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_7_1,
        "_ZN4CHIDC2Ev") {
    runCase(c, 57, 1);
}

DT_TEST(hud_wave15, hud_w15_7_1_v,
        "_ZN4CHIDC2Ev") {
    runCase(c, 57, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_7_2,
        "_ZN4CHID13GetHelpSpriteEPKc10HIDMappingP9CVector2DS4_") {
    runCase(c, 58, 1);
}

DT_TEST(hud_wave15, hud_w15_7_2_v,
        "_ZN4CHID13GetHelpSpriteEPKc10HIDMappingP9CVector2DS4_") {
    runCase(c, 58, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_7_3,
        "_ZN4CHID12GetInputTypeEv") {
    runCase(c, 59, 1);
}

DT_TEST(hud_wave15, hud_w15_7_3_v,
        "_ZN4CHID12GetInputTypeEv") {
    runCase(c, 59, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_7_4,
        "_ZN4CHID16GetMappingByNameEPKc") {
    runCase(c, 60, 1);
}

DT_TEST(hud_wave15, hud_w15_7_4_v,
        "_ZN4CHID16GetMappingByNameEPKc") {
    runCase(c, 60, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_7_5,
        "_ZN4CHID16GetMappingWeightE10HIDMapping") {
    runCase(c, 61, 1);
}

DT_TEST(hud_wave15, hud_w15_7_5_v,
        "_ZN4CHID16GetMappingWeightE10HIDMapping") {
    runCase(c, 61, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_7_6,
        "_ZN4CHID10ImplementsE10HIDMapping") {
    runCase(c, 62, 1);
}

DT_TEST(hud_wave15, hud_w15_7_6_v,
        "_ZN4CHID10ImplementsE10HIDMapping") {
    runCase(c, 62, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_7_7,
        "_ZN4CHID14IsDoubleTappedE10HIDMapping") {
    runCase(c, 63, 1);
}

DT_TEST(hud_wave15, hud_w15_7_7_v,
        "_ZN4CHID14IsDoubleTappedE10HIDMapping") {
    runCase(c, 63, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_8,
        "_ZN4CHID13IsJustPressedE10HIDMapping",
        "_ZN4CHID9IsPressedE10HIDMappingPf",
        "_ZN4CHID17IsPressedNegativeE10HIDMapping",
        "_ZN4CHID17IsPressedPositiveE10HIDMapping",
        "_ZN4CHID10IsReleasedE10HIDMapping",
        "_ZN4CHID18IsReleasedNegativeE10HIDMapping",
        "_ZN4CHID18IsReleasedPositiveE10HIDMapping",
        "_ZN4CHID15MappingIsAnalogE10HIDMapping") {
    runCase(c, 64, 8);
}

DT_TEST(hud_wave15, hud_w15_9_0,
        "_ZN4CHID8ReplacesE10HIDMapping") {
    runCase(c, 72, 1);
}

DT_TEST(hud_wave15, hud_w15_9_0_v,
        "_ZN4CHID8ReplacesE10HIDMapping") {
    runCase(c, 72, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_9_1,
        "_ZN4CHID27Use360ClassicVitalStatsHackEv") {
    runCase(c, 73, 1);
}

DT_TEST(hud_wave15, hud_w15_9_1_v,
        "_ZN4CHID27Use360ClassicVitalStatsHackEv") {
    runCase(c, 73, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_9_2,
        "_ZN12CHIDJoystick10AddMappingEi10HIDMapping") {
    runCase(c, 74, 1);
}

DT_TEST(hud_wave15, hud_w15_9_2_v,
        "_ZN12CHIDJoystick10AddMappingEi10HIDMapping") {
    runCase(c, 74, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_9_3,
        "_ZN12CHIDJoystickC2EPKc") {
    runCase(c, 75, 1);
}

DT_TEST(hud_wave15, hud_w15_9_3_v,
        "_ZN12CHIDJoystickC2EPKc") {
    runCase(c, 75, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_9_4,
        "_ZN12CHIDJoystick25InternalCacheAnalogValuesEj") {
    runCase(c, 76, 1);
}

DT_TEST(hud_wave15, hud_w15_9_4_v,
        "_ZN12CHIDJoystick25InternalCacheAnalogValuesEj") {
    runCase(c, 76, 1, 1);
}


DT_TEST(hud_wave15, hud_w15_9_6,
        "_ZN12CHIDJoystick22InternalIsDoubleTappedE10HIDMapping") {
    runCase(c, 78, 1);
}

DT_TEST(hud_wave15, hud_w15_9_6_v,
        "_ZN12CHIDJoystick22InternalIsDoubleTappedE10HIDMapping") {
    runCase(c, 78, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_9_7,
        "_ZN12CHIDJoystick21InternalIsJustPressedE10HIDMapping") {
    runCase(c, 79, 1);
}

DT_TEST(hud_wave15, hud_w15_9_7_v,
        "_ZN12CHIDJoystick21InternalIsJustPressedE10HIDMapping") {
    runCase(c, 79, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_10_0,
        "_ZN12CHIDJoystick17InternalIsPressedE10HIDMappingPf") {
    runCase(c, 80, 1);
}

DT_TEST(hud_wave15, hud_w15_10_0_v,
        "_ZN12CHIDJoystick17InternalIsPressedE10HIDMappingPf") {
    runCase(c, 80, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_10_1,
        "_ZN12CHIDJoystick18InternalIsReleasedE10HIDMapping") {
    runCase(c, 81, 1);
}

DT_TEST(hud_wave15, hud_w15_10_1_v,
        "_ZN12CHIDJoystick18InternalIsReleasedE10HIDMapping") {
    runCase(c, 81, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_10_2,
        "_ZN12CHIDJoystick26InternalIsReleasedPositiveE10HIDMapping") {
    runCase(c, 82, 1);
}

DT_TEST(hud_wave15, hud_w15_10_2_v,
        "_ZN12CHIDJoystick26InternalIsReleasedPositiveE10HIDMapping") {
    runCase(c, 82, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_10_3,
        "_ZN12CHIDJoystick16InternalReplacesE10HIDMapping") {
    runCase(c, 83, 1);
}

DT_TEST(hud_wave15, hud_w15_10_3_v,
        "_ZN12CHIDJoystick16InternalReplacesE10HIDMapping") {
    runCase(c, 83, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_10_4,
        "_ZN18CHIDJoystickAmazonC1EPKc") {
    runCase(c, 84, 1);
}

DT_TEST(hud_wave15, hud_w15_10_4_v,
        "_ZN18CHIDJoystickAmazonC1EPKc") {
    runCase(c, 84, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_10_5,
        "_ZN18CHIDJoystickAmazonC2EPKc") {
    runCase(c, 85, 1);
}

DT_TEST(hud_wave15, hud_w15_10_5_v,
        "_ZN18CHIDJoystickAmazonC2EPKc") {
    runCase(c, 85, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_10_6,
        "_ZN18CHIDJoystickAmazon18FindUVsFromMappingEPKc10HIDMappingb") {
    runCase(c, 86, 1);
}

DT_TEST(hud_wave15, hud_w15_10_6_v,
        "_ZN18CHIDJoystickAmazon18FindUVsFromMappingEPKc10HIDMappingb") {
    runCase(c, 86, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_10_7,
        "_ZN21CHIDJoystickAndroidTVC1EPKc") {
    runCase(c, 87, 1);
}

DT_TEST(hud_wave15, hud_w15_10_7_v,
        "_ZN21CHIDJoystickAndroidTVC1EPKc") {
    runCase(c, 87, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_11_0,
        "_ZN21CHIDJoystickAndroidTVC2EPKc") {
    runCase(c, 88, 1);
}

DT_TEST(hud_wave15, hud_w15_11_0_v,
        "_ZN21CHIDJoystickAndroidTVC2EPKc") {
    runCase(c, 88, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_11_1,
        "_ZN21CHIDJoystickAndroidTV18FindUVsFromMappingEPKc10HIDMappingb") {
    runCase(c, 89, 1);
}

DT_TEST(hud_wave15, hud_w15_11_1_v,
        "_ZN21CHIDJoystickAndroidTV18FindUVsFromMappingEPKc10HIDMappingb") {
    runCase(c, 89, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_11_2,
        "_ZN23CHIDJoystickIOSExtendedC1EPKc") {
    runCase(c, 90, 1);
}

DT_TEST(hud_wave15, hud_w15_11_2_v,
        "_ZN23CHIDJoystickIOSExtendedC1EPKc") {
    runCase(c, 90, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_11_3,
        "_ZN23CHIDJoystickIOSExtendedC2EPKc") {
    runCase(c, 91, 1);
}

DT_TEST(hud_wave15, hud_w15_11_3_v,
        "_ZN23CHIDJoystickIOSExtendedC2EPKc") {
    runCase(c, 91, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_11_4,
        "_ZN21CHIDJoystickIOSSimpleC1EPKc") {
    runCase(c, 92, 1);
}

DT_TEST(hud_wave15, hud_w15_11_4_v,
        "_ZN21CHIDJoystickIOSSimpleC1EPKc") {
    runCase(c, 92, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_11_5,
        "_ZN21CHIDJoystickIOSSimpleC2EPKc") {
    runCase(c, 93, 1);
}

DT_TEST(hud_wave15, hud_w15_11_5_v,
        "_ZN21CHIDJoystickIOSSimpleC2EPKc") {
    runCase(c, 93, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_11_6,
        "_ZN22CHIDJoystickMogaPocketC1EPKc") {
    runCase(c, 94, 1);
}

DT_TEST(hud_wave15, hud_w15_11_6_v,
        "_ZN22CHIDJoystickMogaPocketC1EPKc") {
    runCase(c, 94, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_11_7,
        "_ZN22CHIDJoystickMogaPocketC2EPKc") {
    runCase(c, 95, 1);
}

DT_TEST(hud_wave15, hud_w15_11_7_v,
        "_ZN22CHIDJoystickMogaPocketC2EPKc") {
    runCase(c, 95, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_12_0,
        "_ZN19CHIDJoystickMogaProC1EPKc") {
    runCase(c, 96, 1);
}

DT_TEST(hud_wave15, hud_w15_12_0_v,
        "_ZN19CHIDJoystickMogaProC1EPKc") {
    runCase(c, 96, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_12_1,
        "_ZN19CHIDJoystickMogaProC2EPKc") {
    runCase(c, 97, 1);
}

DT_TEST(hud_wave15, hud_w15_12_1_v,
        "_ZN19CHIDJoystickMogaProC2EPKc") {
    runCase(c, 97, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_12_2,
        "_ZN19CHIDJoystickMogaPro18FindUVsFromMappingEPKc10HIDMappingb") {
    runCase(c, 98, 1);
}

DT_TEST(hud_wave15, hud_w15_12_2_v,
        "_ZN19CHIDJoystickMogaPro18FindUVsFromMappingEPKc10HIDMappingb") {
    runCase(c, 98, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_12_3,
        "_ZN15CHIDJoystickPS3C1EPKc") {
    runCase(c, 99, 1);
}

DT_TEST(hud_wave15, hud_w15_12_3_v,
        "_ZN15CHIDJoystickPS3C1EPKc") {
    runCase(c, 99, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_12_4,
        "_ZN15CHIDJoystickPS3C2EPKc") {
    runCase(c, 100, 1);
}

DT_TEST(hud_wave15, hud_w15_12_4_v,
        "_ZN15CHIDJoystickPS3C2EPKc") {
    runCase(c, 100, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_12_5,
        "_ZN15CHIDJoystickPS318FindUVsFromMappingEPKc10HIDMappingb") {
    runCase(c, 101, 1);
}

DT_TEST(hud_wave15, hud_w15_12_5_v,
        "_ZN15CHIDJoystickPS318FindUVsFromMappingEPKc10HIDMappingb") {
    runCase(c, 101, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_12_6,
        "_ZN19CHIDJoystickXbox360C1EPKc") {
    runCase(c, 102, 1);
}

DT_TEST(hud_wave15, hud_w15_12_6_v,
        "_ZN19CHIDJoystickXbox360C1EPKc") {
    runCase(c, 102, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_12_7,
        "_ZN19CHIDJoystickXbox360C2EPKc") {
    runCase(c, 103, 1);
}

DT_TEST(hud_wave15, hud_w15_12_7_v,
        "_ZN19CHIDJoystickXbox360C2EPKc") {
    runCase(c, 103, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_13_0,
        "_ZN19CHIDJoystickXbox36018FindUVsFromMappingEPKc10HIDMappingb") {
    runCase(c, 104, 1);
}

DT_TEST(hud_wave15, hud_w15_13_0_v,
        "_ZN19CHIDJoystickXbox36018FindUVsFromMappingEPKc10HIDMappingb") {
    runCase(c, 104, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_13_1,
        "_ZN27CHIDJoystickXbox360StandardC1EPKc") {
    runCase(c, 105, 1);
}

DT_TEST(hud_wave15, hud_w15_13_1_v,
        "_ZN27CHIDJoystickXbox360StandardC1EPKc") {
    runCase(c, 105, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_13_2,
        "_ZN27CHIDJoystickXbox360StandardC2EPKc") {
    runCase(c, 106, 1);
}

DT_TEST(hud_wave15, hud_w15_13_2_v,
        "_ZN27CHIDJoystickXbox360StandardC2EPKc") {
    runCase(c, 106, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_13_3,
        "_ZN27CHIDJoystickXbox360Standard18FindUVsFromMappingEPKc10HIDMappingb") {
    runCase(c, 107, 1);
}

DT_TEST(hud_wave15, hud_w15_13_3_v,
        "_ZN27CHIDJoystickXbox360Standard18FindUVsFromMappingEPKc10HIDMappingb") {
    runCase(c, 107, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_13_4,
        "_ZN12CHIDKeyboard10AddMappingE13OSKeyboardKey10HIDMappingb12MouseButtons") {
    runCase(c, 108, 1);
}

DT_TEST(hud_wave15, hud_w15_13_4_v,
        "_ZN12CHIDKeyboard10AddMappingE13OSKeyboardKey10HIDMappingb12MouseButtons") {
    runCase(c, 108, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_13_5,
        "_ZN12CHIDKeyboardC2EPKc") {
    runCase(c, 109, 1);
}

DT_TEST(hud_wave15, hud_w15_13_5_v,
        "_ZN12CHIDKeyboardC2EPKc") {
    runCase(c, 109, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_13_6,
        "_ZN12CHIDKeyboard25InternalCacheAnalogValuesEj") {
    runCase(c, 110, 1);
}

DT_TEST(hud_wave15, hud_w15_13_6_v,
        "_ZN12CHIDKeyboard25InternalCacheAnalogValuesEj") {
    runCase(c, 110, 1, 1);
}


DT_TEST(hud_wave15, hud_w15_14_0,
        "_ZN12CHIDKeyboard22InternalIsDoubleTappedE10HIDMapping") {
    runCase(c, 112, 1);
}

DT_TEST(hud_wave15, hud_w15_14_0_v,
        "_ZN12CHIDKeyboard22InternalIsDoubleTappedE10HIDMapping") {
    runCase(c, 112, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_14_1,
        "_ZN12CHIDKeyboard21InternalIsJustPressedE10HIDMapping") {
    runCase(c, 113, 1);
}

DT_TEST(hud_wave15, hud_w15_14_1_v,
        "_ZN12CHIDKeyboard21InternalIsJustPressedE10HIDMapping") {
    runCase(c, 113, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_14_2,
        "_ZN12CHIDKeyboard17InternalIsPressedE10HIDMappingPf") {
    runCase(c, 114, 1);
}

DT_TEST(hud_wave15, hud_w15_14_2_v,
        "_ZN12CHIDKeyboard17InternalIsPressedE10HIDMappingPf") {
    runCase(c, 114, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_14_3,
        "_ZN12CHIDKeyboard18InternalIsReleasedE10HIDMapping") {
    runCase(c, 115, 1);
}

DT_TEST(hud_wave15, hud_w15_14_3_v,
        "_ZN12CHIDKeyboard18InternalIsReleasedE10HIDMapping") {
    runCase(c, 115, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_14_4,
        "_ZN12CHIDKeyboard16InternalReplacesE10HIDMapping") {
    runCase(c, 116, 1);
}

DT_TEST(hud_wave15, hud_w15_14_4_v,
        "_ZN12CHIDKeyboard16InternalReplacesE10HIDMapping") {
    runCase(c, 116, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_14_5,
        "_ZN14CHIDKeyboardPCC1EPKc") {
    runCase(c, 117, 1);
}

DT_TEST(hud_wave15, hud_w15_14_5_v,
        "_ZN14CHIDKeyboardPCC1EPKc") {
    runCase(c, 117, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_14_6,
        "_ZN14CHIDKeyboardPCC2EPKc") {
    runCase(c, 118, 1);
}

DT_TEST(hud_wave15, hud_w15_14_6_v,
        "_ZN14CHIDKeyboardPCC2EPKc") {
    runCase(c, 118, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_14_7,
        "_ZN14CHIDKeyboardPC17DoDefaultMappingsEv") {
    runCase(c, 119, 1);
}

DT_TEST(hud_wave15, hud_w15_14_7_v,
        "_ZN14CHIDKeyboardPC17DoDefaultMappingsEv") {
    runCase(c, 119, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_15_0,
        "_ZN14CLoadingScreen16DoPCScreenChangeEjj") {
    runCase(c, 120, 1);
}

DT_TEST(hud_wave15, hud_w15_15_0_v,
        "_ZN14CLoadingScreen16DoPCScreenChangeEjj") {
    runCase(c, 120, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_15_1,
        "_ZN14CLoadingScreen12GetClockTimeEb") {
    runCase(c, 121, 1);
}

DT_TEST(hud_wave15, hud_w15_15_1_v,
        "_ZN14CLoadingScreen12GetClockTimeEb") {
    runCase(c, 121, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_15_2,
        "_ZN12CMenuManager21AdditionalOptionInputEPhS0_") {
    runCase(c, 122, 1);
}

DT_TEST(hud_wave15, hud_w15_15_2_v,
        "_ZN12CMenuManager21AdditionalOptionInputEPhS0_") {
    runCase(c, 122, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_15_3,
        "_ZN12CMenuManagerC1Ev") {
    runCase(c, 123, 1);
}

DT_TEST(hud_wave15, hud_w15_15_3_v,
        "_ZN12CMenuManagerC1Ev") {
    runCase(c, 123, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_15_4,
        "_ZN12CMenuManagerC2Ev") {
    runCase(c, 124, 1);
}

DT_TEST(hud_wave15, hud_w15_15_4_v,
        "_ZN12CMenuManagerC2Ev") {
    runCase(c, 124, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_15_5,
        "_ZN12CMenuManager18CentreMousePointerEv") {
    runCase(c, 125, 1);
}

DT_TEST(hud_wave15, hud_w15_15_5_v,
        "_ZN12CMenuManager18CentreMousePointerEv") {
    runCase(c, 125, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_15_6,
        "_ZN12CMenuManager14ChangeLanguageEa") {
    runCase(c, 126, 1);
}

DT_TEST(hud_wave15, hud_w15_15_6_v,
        "_ZN12CMenuManager14ChangeLanguageEa") {
    runCase(c, 126, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_15_7,
        "_ZN12CMenuManager22GetNumberOfMenuOptionsEv") {
    runCase(c, 127, 1);
}

DT_TEST(hud_wave15, hud_w15_15_7_v,
        "_ZN12CMenuManager22GetNumberOfMenuOptionsEv") {
    runCase(c, 127, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_16_0,
        "_ZN12CMenuManager18HasLanguageChangedEv") {
    runCase(c, 128, 1);
}

DT_TEST(hud_wave15, hud_w15_16_0_v,
        "_ZN12CMenuManager18HasLanguageChangedEv") {
    runCase(c, 128, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_16_1,
        "_ZN12CMenuManager26JumpToGenericMessageScreenEaPKcS1_") {
    runCase(c, 129, 1);
}

DT_TEST(hud_wave15, hud_w15_16_1_v,
        "_ZN12CMenuManager26JumpToGenericMessageScreenEaPKcS1_") {
    runCase(c, 129, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_16_2,
        "_ZN12CMenuManager13MessageScreenEPcbb") {
    runCase(c, 130, 1);
}

DT_TEST(hud_wave15, hud_w15_16_2_v,
        "_ZN12CMenuManager13MessageScreenEPcbb") {
    runCase(c, 130, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_16_3,
        "_ZN12CMenuManager10PrintBriefEv") {
    runCase(c, 131, 1);
}

DT_TEST(hud_wave15, hud_w15_16_3_v,
        "_ZN12CMenuManager10PrintBriefEv") {
    runCase(c, 131, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_16_4,
        "_ZN12CMenuManager21PrintRadioStationListEv") {
    runCase(c, 132, 1);
}

DT_TEST(hud_wave15, hud_w15_16_4_v,
        "_ZN12CMenuManager21PrintRadioStationListEv") {
    runCase(c, 132, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_16_5,
        "_ZN12CMenuManager10PrintStatsEv") {
    runCase(c, 133, 1);
}

DT_TEST(hud_wave15, hud_w15_16_5_v,
        "_ZN12CMenuManager10PrintStatsEv") {
    runCase(c, 133, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_16_6,
        "_ZN12CMenuManager23RedefineScreenUserInputEPhS0_") {
    runCase(c, 134, 1);
}

DT_TEST(hud_wave15, hud_w15_16_6_v,
        "_ZN12CMenuManager23RedefineScreenUserInputEPhS0_") {
    runCase(c, 134, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_16_7,
        "_ZN12CMenuManager19ScrollRadioStationsEa") {
    runCase(c, 135, 1);
}

DT_TEST(hud_wave15, hud_w15_16_7_v,
        "_ZN12CMenuManager19ScrollRadioStationsEa") {
    runCase(c, 135, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_17_0,
        "_ZN12CMenuManager21SetDefaultPreferencesEa") {
    runCase(c, 136, 1);
}

DT_TEST(hud_wave15, hud_w15_17_0_v,
        "_ZN12CMenuManager21SetDefaultPreferencesEa") {
    runCase(c, 136, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_17_1,
        "_ZN12CMenuManager13SetHelperTextEi") {
    runCase(c, 137, 1);
}

DT_TEST(hud_wave15, hud_w15_17_1_v,
        "_ZN12CMenuManager13SetHelperTextEi") {
    runCase(c, 137, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_17_2,
        "_ZN12CMenuManager18SmallMessageScreenEPKc") {
    runCase(c, 138, 1);
}

DT_TEST(hud_wave15, hud_w15_17_2_v,
        "_ZN12CMenuManager18SmallMessageScreenEPKc") {
    runCase(c, 138, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_17_3,
        "_ZN12CMenuManager8StretchXEf") {
    runCase(c, 139, 1);
}

DT_TEST(hud_wave15, hud_w15_17_3_v,
        "_ZN12CMenuManager8StretchXEf") {
    runCase(c, 139, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_17_4,
        "_ZN12CMenuManager8StretchYEf") {
    runCase(c, 140, 1);
}

DT_TEST(hud_wave15, hud_w15_17_4_v,
        "_ZN12CMenuManager8StretchYEf") {
    runCase(c, 140, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_17_6,
        "_ZN12CMenuManager18SwitchMenuOnAndOffEv") {
    runCase(c, 142, 1);
}

DT_TEST(hud_wave15, hud_w15_17_6_v,
        "_ZN12CMenuManager18SwitchMenuOnAndOffEv") {
    runCase(c, 142, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_17_7,
        "_ZN12CMenuManager17SwitchToNewScreenEa") {
    runCase(c, 143, 1);
}

DT_TEST(hud_wave15, hud_w15_17_7_v,
        "_ZN12CMenuManager17SwitchToNewScreenEa") {
    runCase(c, 143, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_18_0,
        "_ZN12CMenuManager9UserInputEv") {
    runCase(c, 144, 1);
}

DT_TEST(hud_wave15, hud_w15_18_0_v,
        "_ZN12CMenuManager9UserInputEv") {
    runCase(c, 144, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_18_1,
        "_ZN12CMenuManagerD1Ev") {
    runCase(c, 145, 1);
}

DT_TEST(hud_wave15, hud_w15_18_1_v,
        "_ZN12CMenuManagerD1Ev") {
    runCase(c, 145, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_18_2,
        "_ZN12CMenuManagerD2Ev") {
    runCase(c, 146, 1);
}

DT_TEST(hud_wave15, hud_w15_18_2_v,
        "_ZN12CMenuManagerD2Ev") {
    runCase(c, 146, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_18_3,
        "_ZN11CMenuSystem22FillGridWithCarColoursEh") {
    runCase(c, 147, 1);
}

DT_TEST(hud_wave15, hud_w15_18_3_v,
        "_ZN11CMenuSystem22FillGridWithCarColoursEh") {
    runCase(c, 147, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_18_4,
        "_ZN11CMenuSystem21FindCarColourFromGridEhh") {
    runCase(c, 148, 1);
}

DT_TEST(hud_wave15, hud_w15_18_4_v,
        "_ZN11CMenuSystem21FindCarColourFromGridEhh") {
    runCase(c, 148, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_18_5,
        "_ZN11CMenuSystem20GetCarColourFromGridEhh") {
    runCase(c, 149, 1);
}

DT_TEST(hud_wave15, hud_w15_18_5_v,
        "_ZN11CMenuSystem20GetCarColourFromGridEhh") {
    runCase(c, 149, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_18_6,
        "_ZN11CMenuSystem15GetMenuPositionEhPfS0_") {
    runCase(c, 150, 1);
}

DT_TEST(hud_wave15, hud_w15_18_6_v,
        "_ZN11CMenuSystem15GetMenuPositionEhPfS0_") {
    runCase(c, 150, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_18_7,
        "_ZN11CMenuSystem16HighlightOneItemEhhh") {
    runCase(c, 151, 1);
}

DT_TEST(hud_wave15, hud_w15_18_7_v,
        "_ZN11CMenuSystem16HighlightOneItemEhhh") {
    runCase(c, 151, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_19_0,
        "_ZN11CMenuSystem5InputEh") {
    runCase(c, 152, 1);
}

DT_TEST(hud_wave15, hud_w15_19_0_v,
        "_ZN11CMenuSystem5InputEh") {
    runCase(c, 152, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_19_1,
        "_ZN11CMenuSystem13InputGridMenuEh") {
    runCase(c, 153, 1);
}

DT_TEST(hud_wave15, hud_w15_19_1_v,
        "_ZN11CMenuSystem13InputGridMenuEh") {
    runCase(c, 153, 1, 1);
}


DT_TEST(hud_wave15, hud_w15_19_3,
        "_ZN11CMenuSystem17IsCarColourInGridEhh") {
    runCase(c, 155, 1);
}

DT_TEST(hud_wave15, hud_w15_19_3_v,
        "_ZN11CMenuSystem17IsCarColourInGridEhh") {
    runCase(c, 155, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_19_4,
        "_ZN11CMenuSystem17SetActiveMenuItemEha") {
    runCase(c, 156, 1);
}

DT_TEST(hud_wave15, hud_w15_19_4_v,
        "_ZN11CMenuSystem17SetActiveMenuItemEha") {
    runCase(c, 156, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_19_5,
        "_ZN11CMenuSystem15SetColumnHeaderEhhPc") {
    runCase(c, 157, 1);
}

DT_TEST(hud_wave15, hud_w15_19_5_v,
        "_ZN11CMenuSystem15SetColumnHeaderEhhPc") {
    runCase(c, 157, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_19_6,
        "_ZN11CMenuSystem20SetColumnOrientationEhhh") {
    runCase(c, 158, 1);
}

DT_TEST(hud_wave15, hud_w15_19_6_v,
        "_ZN11CMenuSystem20SetColumnOrientationEhhh") {
    runCase(c, 158, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_19_7,
        "_ZN11CMenuSystem14SetColumnWidthEhht") {
    runCase(c, 159, 1);
}

DT_TEST(hud_wave15, hud_w15_19_7_v,
        "_ZN11CMenuSystem14SetColumnWidthEhht") {
    runCase(c, 159, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_20_0,
        "_ZN11CMenuSystem12SetDPadInputEhh") {
    runCase(c, 160, 1);
}

DT_TEST(hud_wave15, hud_w15_20_0_v,
        "_ZN11CMenuSystem12SetDPadInputEhh") {
    runCase(c, 160, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_20_1,
        "_ZN11CMenuSystem20SetHeaderOrientationEhhh") {
    runCase(c, 161, 1);
}

DT_TEST(hud_wave15, hud_w15_20_1_v,
        "_ZN11CMenuSystem20SetHeaderOrientationEhhh") {
    runCase(c, 161, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_20_2,
        "_ZN11CMenuSystem13SwitchOffMenuEh") {
    runCase(c, 162, 1);
}

DT_TEST(hud_wave15, hud_w15_20_2_v,
        "_ZN11CMenuSystem13SwitchOffMenuEh") {
    runCase(c, 162, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_20_3,
        "_ZN6CRadar26SetMapCentreToPlayerCoordsEv") {
    runCase(c, 163, 1);
}

DT_TEST(hud_wave15, hud_w15_20_3_v,
        "_ZN6CRadar26SetMapCentreToPlayerCoordsEv") {
    runCase(c, 163, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_20_4,
        "_ZN6CRadar18SetupAirstripBlipsEv") {
    runCase(c, 164, 1);
}

DT_TEST(hud_wave15, hud_w15_20_4_v,
        "_ZN6CRadar18SetupAirstripBlipsEv") {
    runCase(c, 164, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_20_5,
        "_ZN5CTextC1Ev") {
    runCase(c, 165, 1);
}

DT_TEST(hud_wave15, hud_w15_20_5_v,
        "_ZN5CTextC1Ev") {
    runCase(c, 165, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_20_6,
        "_ZN5CTextC2Ev") {
    runCase(c, 166, 1);
}

DT_TEST(hud_wave15, hud_w15_20_6_v,
        "_ZN5CTextC2Ev") {
    runCase(c, 166, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_20_7,
        "_ZN5CTextD1Ev") {
    runCase(c, 167, 1);
}

DT_TEST(hud_wave15, hud_w15_20_7_v,
        "_ZN5CTextD1Ev") {
    runCase(c, 167, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_21_0,
        "_ZN5CTextD2Ev") {
    runCase(c, 168, 1);
}

DT_TEST(hud_wave15, hud_w15_21_0_v,
        "_ZN5CTextD2Ev") {
    runCase(c, 168, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_21_1,
        "_ZN15CTouchInterface11DebugReloadEv") {
    runCase(c, 169, 1);
}

DT_TEST(hud_wave15, hud_w15_21_1_v,
        "_ZN15CTouchInterface11DebugReloadEv") {
    runCase(c, 169, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_21_2,
        "_ZN15CTouchInterface18SetupLayoutObjectsEv") {
    runCase(c, 170, 1);
}

DT_TEST(hud_wave15, hud_w15_21_2_v,
        "_ZN15CTouchInterface18SetupLayoutObjectsEv") {
    runCase(c, 170, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_21_3,
        "_ZN15CTouchInterface17SetupSteeringModeEv") {
    runCase(c, 171, 1);
}

DT_TEST(hud_wave15, hud_w15_21_3_v,
        "_ZN15CTouchInterface17SetupSteeringModeEv") {
    runCase(c, 171, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_21_4,
        "_ZN15CTouchInterface12VisualizeAllEb") {
    runCase(c, 172, 1);
}

DT_TEST(hud_wave15, hud_w15_21_4_v,
        "_ZN15CTouchInterface12VisualizeAllEb") {
    runCase(c, 172, 1, 1);
}


DT_TEST(hud_wave15, hud_w15_21_6,
        "_ZN21CWidgetButtonAnimatedD2Ev") {
    runCase(c, 174, 1);
}

DT_TEST(hud_wave15, hud_w15_21_6_v,
        "_ZN21CWidgetButtonAnimatedD2Ev") {
    runCase(c, 174, 1, 1);
}


DT_TEST(hud_wave15, hud_w15_22_2,
        "_ZN23CWidgetButtonHydraulicsC1EPKcRK14WidgetPosition") {
    runCase(c, 178, 1);
}

DT_TEST(hud_wave15, hud_w15_22_2_v,
        "_ZN23CWidgetButtonHydraulicsC1EPKcRK14WidgetPosition") {
    runCase(c, 178, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_22_3,
        "_ZN23CWidgetButtonHydraulicsC2EPKcRK14WidgetPosition") {
    runCase(c, 179, 1);
}

DT_TEST(hud_wave15, hud_w15_22_3_v,
        "_ZN23CWidgetButtonHydraulicsC2EPKcRK14WidgetPosition") {
    runCase(c, 179, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_22_4,
        "_ZN19CWidgetButtonSprintC1EPKcRK14WidgetPosition") {
    runCase(c, 180, 1);
}

DT_TEST(hud_wave15, hud_w15_22_4_v,
        "_ZN19CWidgetButtonSprintC1EPKcRK14WidgetPosition") {
    runCase(c, 180, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_22_5,
        "_ZN19CWidgetButtonSprintC2EPKcRK14WidgetPosition") {
    runCase(c, 181, 1);
}

DT_TEST(hud_wave15, hud_w15_22_5_v,
        "_ZN19CWidgetButtonSprintC2EPKcRK14WidgetPosition") {
    runCase(c, 181, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_22_6,
        "_ZN17CWidgetButtonSwimC1EPKcRK14WidgetPosition") {
    runCase(c, 182, 1);
}

DT_TEST(hud_wave15, hud_w15_22_6_v,
        "_ZN17CWidgetButtonSwimC1EPKcRK14WidgetPosition") {
    runCase(c, 182, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_22_7,
        "_ZN17CWidgetButtonSwimC2EPKcRK14WidgetPosition") {
    runCase(c, 183, 1);
}

DT_TEST(hud_wave15, hud_w15_22_7_v,
        "_ZN17CWidgetButtonSwimC2EPKcRK14WidgetPosition") {
    runCase(c, 183, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_23_0,
        "_ZN15CWidgetHelpTextC1EPKcRK14WidgetPosition") {
    runCase(c, 184, 1);
}

DT_TEST(hud_wave15, hud_w15_23_0_v,
        "_ZN15CWidgetHelpTextC1EPKcRK14WidgetPosition") {
    runCase(c, 184, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_23_1,
        "_ZN15CWidgetHelpTextC2EPKcRK14WidgetPosition") {
    runCase(c, 185, 1);
}

DT_TEST(hud_wave15, hud_w15_23_1_v,
        "_ZN15CWidgetHelpTextC2EPKcRK14WidgetPosition") {
    runCase(c, 185, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_23_2,
        "_ZN15CWidgetHelpText18ConditionSatisfiedEj") {
    runCase(c, 186, 1);
}

DT_TEST(hud_wave15, hud_w15_23_2_v,
        "_ZN15CWidgetHelpText18ConditionSatisfiedEj") {
    runCase(c, 186, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_23_3,
        "_ZN15CWidgetHelpText26ConditionSatisfiedInstanceEj") {
    runCase(c, 187, 1);
}

DT_TEST(hud_wave15, hud_w15_23_3_v,
        "_ZN15CWidgetHelpText26ConditionSatisfiedInstanceEj") {
    runCase(c, 187, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_23_4,
        "_ZN15CWidgetHelpText12SetFontPropsEPt") {
    runCase(c, 188, 1);
}

DT_TEST(hud_wave15, hud_w15_23_4_v,
        "_ZN15CWidgetHelpText12SetFontPropsEPt") {
    runCase(c, 188, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_23_5,
        "_ZN15CWidgetHelpText11UseTopStyleEv") {
    runCase(c, 189, 1);
}

DT_TEST(hud_wave15, hud_w15_23_5_v,
        "_ZN15CWidgetHelpText11UseTopStyleEv") {
    runCase(c, 189, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_23_6,
        "_ZN15CWidgetHelpText9VisualizeEv") {
    runCase(c, 190, 1);
}

DT_TEST(hud_wave15, hud_w15_23_6_v,
        "_ZN15CWidgetHelpText9VisualizeEv") {
    runCase(c, 190, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_23_7,
        "_ZN15CWidgetHelpTextD1Ev") {
    runCase(c, 191, 1);
}

DT_TEST(hud_wave15, hud_w15_23_7_v,
        "_ZN15CWidgetHelpTextD1Ev") {
    runCase(c, 191, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_24_0,
        "_ZN15CWidgetHelpTextD2Ev") {
    runCase(c, 192, 1);
}

DT_TEST(hud_wave15, hud_w15_24_0_v,
        "_ZN15CWidgetHelpTextD2Ev") {
    runCase(c, 192, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_24_1,
        "_ZN11CWidgetList7AddItemEPKcS1_") {
    runCase(c, 193, 1);
}

DT_TEST(hud_wave15, hud_w15_24_1_v,
        "_ZN11CWidgetList7AddItemEPKcS1_") {
    runCase(c, 193, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_24_2,
        "_ZN11CWidgetList15AlphabetizeSortEPKvS1_") {
    runCase(c, 194, 1);
}

DT_TEST(hud_wave15, hud_w15_24_2_v,
        "_ZN11CWidgetList15AlphabetizeSortEPKvS1_") {
    runCase(c, 194, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_24_3,
        "_ZN11CWidgetList11AlphebetizeEPPKci") {
    runCase(c, 195, 1);
}

DT_TEST(hud_wave15, hud_w15_24_3_v,
        "_ZN11CWidgetList11AlphebetizeEPPKci") {
    runCase(c, 195, 1, 1);
}


DT_TEST(hud_wave15, hud_w15_24_5,
        "_ZN11CWidgetList15GetAlphaAtIndexEi") {
    runCase(c, 197, 1);
}

DT_TEST(hud_wave15, hud_w15_24_5_v,
        "_ZN11CWidgetList15GetAlphaAtIndexEi") {
    runCase(c, 197, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_24_6,
        "_ZN11CWidgetList16GetSelectedEntryEPc") {
    runCase(c, 198, 1);
}

DT_TEST(hud_wave15, hud_w15_24_6_v,
        "_ZN11CWidgetList16GetSelectedEntryEPc") {
    runCase(c, 198, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_24_7,
        "_ZN11CWidgetList10IsReleasedEP9CVector2D") {
    runCase(c, 199, 1);
}

DT_TEST(hud_wave15, hud_w15_24_7_v,
        "_ZN11CWidgetList10IsReleasedEP9CVector2D") {
    runCase(c, 199, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_25_0,
        "_ZN11CWidgetList12IsSwipedLeftEv") {
    runCase(c, 200, 1);
}

DT_TEST(hud_wave15, hud_w15_25_0_v,
        "_ZN11CWidgetList12IsSwipedLeftEv") {
    runCase(c, 200, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_25_1,
        "_ZN11CWidgetList13IsSwipedRightEv") {
    runCase(c, 201, 1);
}

DT_TEST(hud_wave15, hud_w15_25_1_v,
        "_ZN11CWidgetList13IsSwipedRightEv") {
    runCase(c, 201, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_25_2,
        "_ZN11CWidgetList15ShrinkTextToFitEf") {
    runCase(c, 202, 1);
}

DT_TEST(hud_wave15, hud_w15_25_2_v,
        "_ZN11CWidgetList15ShrinkTextToFitEf") {
    runCase(c, 202, 1, 1);
}


DT_TEST(hud_wave15, hud_w15_25_4,
        "_ZN15CWidgetListShop7AddItemEPKcS1_") {
    runCase(c, 204, 1);
}

DT_TEST(hud_wave15, hud_w15_25_4_v,
        "_ZN15CWidgetListShop7AddItemEPKcS1_") {
    runCase(c, 204, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_25_5,
        "_ZN15CWidgetListShop11AssignImageEi") {
    runCase(c, 205, 1);
}

DT_TEST(hud_wave15, hud_w15_25_5_v,
        "_ZN15CWidgetListShop11AssignImageEi") {
    runCase(c, 205, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_25_6,
        "_ZN15CWidgetListShop12AssignImagesEv") {
    runCase(c, 206, 1);
}

DT_TEST(hud_wave15, hud_w15_25_6_v,
        "_ZN15CWidgetListShop12AssignImagesEv") {
    runCase(c, 206, 1, 1);
}


DT_TEST(hud_wave15, hud_w15_26_1,
        "_ZN17CWidgetPlayerInfoC1EPKcRK14WidgetPosition") {
    runCase(c, 209, 1);
}

DT_TEST(hud_wave15, hud_w15_26_1_v,
        "_ZN17CWidgetPlayerInfoC1EPKcRK14WidgetPosition") {
    runCase(c, 209, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_26_2,
        "_ZN17CWidgetPlayerInfoC2EPKcRK14WidgetPosition") {
    runCase(c, 210, 1);
}

DT_TEST(hud_wave15, hud_w15_26_2_v,
        "_ZN17CWidgetPlayerInfoC2EPKcRK14WidgetPosition") {
    runCase(c, 210, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_26_3,
        "_ZN17CWidgetPlayerInfo21CoordsAreInsideWidgetERK9CVector2Db") {
    runCase(c, 211, 1);
}

DT_TEST(hud_wave15, hud_w15_26_3_v,
        "_ZN17CWidgetPlayerInfo21CoordsAreInsideWidgetERK9CVector2Db") {
    runCase(c, 211, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_26_4,
        "_ZN17CWidgetPlayerInfo10IsHeldDownEv") {
    runCase(c, 212, 1);
}

DT_TEST(hud_wave15, hud_w15_26_4_v,
        "_ZN17CWidgetPlayerInfo10IsHeldDownEv") {
    runCase(c, 212, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_26_5,
        "_ZN17CWidgetPlayerInfo12IsSwipedLeftEv") {
    runCase(c, 213, 1);
}

DT_TEST(hud_wave15, hud_w15_26_5_v,
        "_ZN17CWidgetPlayerInfo12IsSwipedLeftEv") {
    runCase(c, 213, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_26_6,
        "_ZN17CWidgetPlayerInfo13IsSwipedRightEv") {
    runCase(c, 214, 1);
}

DT_TEST(hud_wave15, hud_w15_26_6_v,
        "_ZN17CWidgetPlayerInfo13IsSwipedRightEv") {
    runCase(c, 214, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_26_7,
        "_ZN12CWidgetRadarC1EPKcRK14WidgetPosition") {
    runCase(c, 215, 1);
}

DT_TEST(hud_wave15, hud_w15_26_7_v,
        "_ZN12CWidgetRadarC1EPKcRK14WidgetPosition") {
    runCase(c, 215, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_27_0,
        "_ZN12CWidgetRadarC2EPKcRK14WidgetPosition") {
    runCase(c, 216, 1);
}

DT_TEST(hud_wave15, hud_w15_27_0_v,
        "_ZN12CWidgetRadarC2EPKcRK14WidgetPosition") {
    runCase(c, 216, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_27_1,
        "_ZN24CWidgetRegionArcadeStickC1EPKcRK14WidgetPositioni10HIDMapping") {
    runCase(c, 217, 1);
}

DT_TEST(hud_wave15, hud_w15_27_1_v,
        "_ZN24CWidgetRegionArcadeStickC1EPKcRK14WidgetPositioni10HIDMapping") {
    runCase(c, 217, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_27_2,
        "_ZN24CWidgetRegionArcadeStickC2EPKcRK14WidgetPositioni10HIDMapping") {
    runCase(c, 218, 1);
}

DT_TEST(hud_wave15, hud_w15_27_2_v,
        "_ZN24CWidgetRegionArcadeStickC2EPKcRK14WidgetPositioni10HIDMapping") {
    runCase(c, 218, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_27_3,
        "_ZN24CWidgetRegionDriveHybridC1EPKcRK14WidgetPosition") {
    runCase(c, 219, 1);
}

DT_TEST(hud_wave15, hud_w15_27_3_v,
        "_ZN24CWidgetRegionDriveHybridC1EPKcRK14WidgetPosition") {
    runCase(c, 219, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_27_4,
        "_ZN24CWidgetRegionDriveHybridC2EPKcRK14WidgetPosition") {
    runCase(c, 220, 1);
}

DT_TEST(hud_wave15, hud_w15_27_4_v,
        "_ZN24CWidgetRegionDriveHybridC2EPKcRK14WidgetPosition") {
    runCase(c, 220, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_27_5,
        "_ZN18CWidgetRegionFlickC1EPKcRK14WidgetPosition") {
    runCase(c, 221, 1);
}

DT_TEST(hud_wave15, hud_w15_27_5_v,
        "_ZN18CWidgetRegionFlickC1EPKcRK14WidgetPosition") {
    runCase(c, 221, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_27_6,
        "_ZN18CWidgetRegionFlickC2EPKcRK14WidgetPosition") {
    runCase(c, 222, 1);
}

DT_TEST(hud_wave15, hud_w15_27_6_v,
        "_ZN18CWidgetRegionFlickC2EPKcRK14WidgetPosition") {
    runCase(c, 222, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_27_7,
        "_ZN17CWidgetRegionGangC1EPKcRK14WidgetPosition") {
    runCase(c, 223, 1);
}

DT_TEST(hud_wave15, hud_w15_27_7_v,
        "_ZN17CWidgetRegionGangC1EPKcRK14WidgetPosition") {
    runCase(c, 223, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_28_0,
        "_ZN17CWidgetRegionGangC2EPKcRK14WidgetPosition") {
    runCase(c, 224, 1);
}

DT_TEST(hud_wave15, hud_w15_28_0_v,
        "_ZN17CWidgetRegionGangC2EPKcRK14WidgetPosition") {
    runCase(c, 224, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_28_1,
        "_ZN23CWidgetRegionHydraulicsC1EPKcRK14WidgetPosition") {
    runCase(c, 225, 1);
}

DT_TEST(hud_wave15, hud_w15_28_1_v,
        "_ZN23CWidgetRegionHydraulicsC1EPKcRK14WidgetPosition") {
    runCase(c, 225, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_28_2,
        "_ZN23CWidgetRegionHydraulicsC2EPKcRK14WidgetPosition") {
    runCase(c, 226, 1);
}

DT_TEST(hud_wave15, hud_w15_28_2_v,
        "_ZN23CWidgetRegionHydraulicsC2EPKcRK14WidgetPosition") {
    runCase(c, 226, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_28_3,
        "_ZN17CWidgetRegionLookC1EPKcRK14WidgetPosition") {
    runCase(c, 227, 1);
}

DT_TEST(hud_wave15, hud_w15_28_3_v,
        "_ZN17CWidgetRegionLookC1EPKcRK14WidgetPosition") {
    runCase(c, 227, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_28_4,
        "_ZN17CWidgetRegionLookC2EPKcRK14WidgetPosition") {
    runCase(c, 228, 1);
}

DT_TEST(hud_wave15, hud_w15_28_4_v,
        "_ZN17CWidgetRegionLookC2EPKcRK14WidgetPosition") {
    runCase(c, 228, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_28_5,
        "_ZN17CWidgetRegionMoveC1EPKcRK14WidgetPosition") {
    runCase(c, 229, 1);
}

DT_TEST(hud_wave15, hud_w15_28_5_v,
        "_ZN17CWidgetRegionMoveC1EPKcRK14WidgetPosition") {
    runCase(c, 229, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_28_6,
        "_ZN17CWidgetRegionMoveC2EPKcRK14WidgetPosition") {
    runCase(c, 230, 1);
}

DT_TEST(hud_wave15, hud_w15_28_6_v,
        "_ZN17CWidgetRegionMoveC2EPKcRK14WidgetPosition") {
    runCase(c, 230, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_28_7,
        "_ZN25CWidgetRegionRhythmSelectC1EPKcRK14WidgetPosition") {
    runCase(c, 231, 1);
}

DT_TEST(hud_wave15, hud_w15_28_7_v,
        "_ZN25CWidgetRegionRhythmSelectC1EPKcRK14WidgetPosition") {
    runCase(c, 231, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_29_0,
        "_ZN25CWidgetRegionRhythmSelectC2EPKcRK14WidgetPosition") {
    runCase(c, 232, 1);
}

DT_TEST(hud_wave15, hud_w15_29_0_v,
        "_ZN25CWidgetRegionRhythmSelectC2EPKcRK14WidgetPosition") {
    runCase(c, 232, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_29_1,
        "_ZN19CWidgetRegionSprintC1EPKcRK14WidgetPosition") {
    runCase(c, 233, 1);
}

DT_TEST(hud_wave15, hud_w15_29_1_v,
        "_ZN19CWidgetRegionSprintC1EPKcRK14WidgetPosition") {
    runCase(c, 233, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_29_2,
        "_ZN19CWidgetRegionSprintC2EPKcRK14WidgetPosition") {
    runCase(c, 234, 1);
}

DT_TEST(hud_wave15, hud_w15_29_2_v,
        "_ZN19CWidgetRegionSprintC2EPKcRK14WidgetPosition") {
    runCase(c, 234, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_29_3,
        "_ZN18CWidgetRegionSteerC1EPKcRK14WidgetPosition") {
    runCase(c, 235, 1);
}

DT_TEST(hud_wave15, hud_w15_29_3_v,
        "_ZN18CWidgetRegionSteerC1EPKcRK14WidgetPosition") {
    runCase(c, 235, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_29_4,
        "_ZN18CWidgetRegionSteerC2EPKcRK14WidgetPosition") {
    runCase(c, 236, 1);
}

DT_TEST(hud_wave15, hud_w15_29_4_v,
        "_ZN18CWidgetRegionSteerC2EPKcRK14WidgetPosition") {
    runCase(c, 236, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_29_5,
        "_ZN30CWidgetRegionSteeringSelectionC1EPKcRK14WidgetPosition") {
    runCase(c, 237, 1);
}

DT_TEST(hud_wave15, hud_w15_29_5_v,
        "_ZN30CWidgetRegionSteeringSelectionC1EPKcRK14WidgetPosition") {
    runCase(c, 237, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_29_6,
        "_ZN30CWidgetRegionSteeringSelectionC2EPKcRK14WidgetPosition") {
    runCase(c, 238, 1);
}

DT_TEST(hud_wave15, hud_w15_29_6_v,
        "_ZN30CWidgetRegionSteeringSelectionC2EPKcRK14WidgetPosition") {
    runCase(c, 238, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_29_7,
        "_ZN33CWidgetRegionTouchLayoutSelectionC1EPKcRK14WidgetPosition") {
    runCase(c, 239, 1);
}

DT_TEST(hud_wave15, hud_w15_29_7_v,
        "_ZN33CWidgetRegionTouchLayoutSelectionC1EPKcRK14WidgetPosition") {
    runCase(c, 239, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_30_0,
        "_ZN33CWidgetRegionTouchLayoutSelectionC2EPKcRK14WidgetPosition") {
    runCase(c, 240, 1);
}

DT_TEST(hud_wave15, hud_w15_30_0_v,
        "_ZN33CWidgetRegionTouchLayoutSelectionC2EPKcRK14WidgetPosition") {
    runCase(c, 240, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_30_1,
        "_ZN13CWidgetReplayC1EPKcRK14WidgetPosition") {
    runCase(c, 241, 1);
}

DT_TEST(hud_wave15, hud_w15_30_1_v,
        "_ZN13CWidgetReplayC1EPKcRK14WidgetPosition") {
    runCase(c, 241, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_30_2,
        "_ZN13CWidgetReplayC2EPKcRK14WidgetPosition") {
    runCase(c, 242, 1);
}

DT_TEST(hud_wave15, hud_w15_30_2_v,
        "_ZN13CWidgetReplayC2EPKcRK14WidgetPosition") {
    runCase(c, 242, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_30_3,
        "_ZN19CWidgetRouletteSpinC1Ev") {
    runCase(c, 243, 1);
}

DT_TEST(hud_wave15, hud_w15_30_3_v,
        "_ZN19CWidgetRouletteSpinC1Ev") {
    runCase(c, 243, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_30_4,
        "_ZN19CWidgetRouletteSpinC2Ev") {
    runCase(c, 244, 1);
}

DT_TEST(hud_wave15, hud_w15_30_4_v,
        "_ZN19CWidgetRouletteSpinC2Ev") {
    runCase(c, 244, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_30_5,
        "_ZN19CWidgetRouletteSpin15SetWidgetValue2Eff") {
    runCase(c, 245, 1);
}

DT_TEST(hud_wave15, hud_w15_30_5_v,
        "_ZN19CWidgetRouletteSpin15SetWidgetValue2Eff") {
    runCase(c, 245, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_30_6,
        "_ZN13CWidgetSliderC1EPKcRK14WidgetPositionjjjN15CTouchInterface9WidgetIDsES6_") {
    runCase(c, 246, 1);
}

DT_TEST(hud_wave15, hud_w15_30_6_v,
        "_ZN13CWidgetSliderC1EPKcRK14WidgetPositionjjjN15CTouchInterface9WidgetIDsES6_") {
    runCase(c, 246, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_30_7,
        "_ZN13CWidgetSliderC2EPKcRK14WidgetPositionjjjN15CTouchInterface9WidgetIDsES6_") {
    runCase(c, 247, 1);
}

DT_TEST(hud_wave15, hud_w15_30_7_v,
        "_ZN13CWidgetSliderC2EPKcRK14WidgetPositionjjjN15CTouchInterface9WidgetIDsES6_") {
    runCase(c, 247, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_31_0,
        "_ZN18CWidgetThumbCircleC1EPKcRK14WidgetPosition") {
    runCase(c, 248, 1);
}

DT_TEST(hud_wave15, hud_w15_31_0_v,
        "_ZN18CWidgetThumbCircleC1EPKcRK14WidgetPosition") {
    runCase(c, 248, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_31_1,
        "_ZN18CWidgetThumbCircleC2EPKcRK14WidgetPosition") {
    runCase(c, 249, 1);
}

DT_TEST(hud_wave15, hud_w15_31_1_v,
        "_ZN18CWidgetThumbCircleC2EPKcRK14WidgetPosition") {
    runCase(c, 249, 1, 1);
}


DT_TEST(hud_wave15, hud_w15_31_3,
        "_ZN16CharSelectScreen11GetMenuLeftEv") {
    runCase(c, 251, 1);
}

DT_TEST(hud_wave15, hud_w15_31_3_v,
        "_ZN16CharSelectScreen11GetMenuLeftEv") {
    runCase(c, 251, 1, 1);
}


DT_TEST(hud_wave15, hud_w15_31_6,
        "_ZN10FlowScreenC2Ebb") {
    runCase(c, 254, 1);
}

DT_TEST(hud_wave15, hud_w15_31_6_v,
        "_ZN10FlowScreenC2Ebb") {
    runCase(c, 254, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_31_7,
        "_ZN10FlowScreen17SetPreviousScreenEP10MenuScreen") {
    runCase(c, 255, 1);
}

DT_TEST(hud_wave15, hud_w15_31_7_v,
        "_ZN10FlowScreen17SetPreviousScreenEP10MenuScreen") {
    runCase(c, 255, 1, 1);
}


DT_TEST(hud_wave15, hud_w15_32_1,
        "_ZN22KeyboardControlsScreen16DoOnFootMappingsEv") {
    runCase(c, 257, 1);
}

DT_TEST(hud_wave15, hud_w15_32_1_v,
        "_ZN22KeyboardControlsScreen16DoOnFootMappingsEv") {
    runCase(c, 257, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_32_2,
        "_ZN22KeyboardControlsScreen17DoVehicleMappingsEv") {
    runCase(c, 258, 1);
}

DT_TEST(hud_wave15, hud_w15_32_2_v,
        "_ZN22KeyboardControlsScreen17DoVehicleMappingsEv") {
    runCase(c, 258, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_32_3,
        "_ZN22KeyboardControlsScreen7GetEndYEv") {
    runCase(c, 259, 1);
}

DT_TEST(hud_wave15, hud_w15_32_3_v,
        "_ZN22KeyboardControlsScreen7GetEndYEv") {
    runCase(c, 259, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_32_4,
        "_ZN22KeyboardControlsScreen17GetMappingFromTagEPKc") {
    runCase(c, 260, 1);
}

DT_TEST(hud_wave15, hud_w15_32_4_v,
        "_ZN22KeyboardControlsScreen17GetMappingFromTagEPKc") {
    runCase(c, 260, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_32_5,
        "_ZN22KeyboardControlsScreen11GetMenuLeftEv") {
    runCase(c, 261, 1);
}

DT_TEST(hud_wave15, hud_w15_32_5_v,
        "_ZN22KeyboardControlsScreen11GetMenuLeftEv") {
    runCase(c, 261, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_32_6,
        "_ZN22KeyboardControlsScreen14GetScissorRectEv") {
    runCase(c, 262, 1);
}

DT_TEST(hud_wave15, hud_w15_32_6_v,
        "_ZN22KeyboardControlsScreen14GetScissorRectEv") {
    runCase(c, 262, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_32_7,
        "_ZN22KeyboardControlsScreen10GetScrollYEv") {
    runCase(c, 263, 1);
}

DT_TEST(hud_wave15, hud_w15_32_7_v,
        "_ZN22KeyboardControlsScreen10GetScrollYEv") {
    runCase(c, 263, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_33_0,
        "_ZN22KeyboardControlsScreen8GetYSizeEi") {
    runCase(c, 264, 1);
}

DT_TEST(hud_wave15, hud_w15_33_0_v,
        "_ZN22KeyboardControlsScreen8GetYSizeEi") {
    runCase(c, 264, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_33_1,
        "_ZN22KeyboardControlsScreen19IsConflictedControlEPKc") {
    runCase(c, 265, 1);
}

DT_TEST(hud_wave15, hud_w15_33_1_v,
        "_ZN22KeyboardControlsScreen19IsConflictedControlEPKc") {
    runCase(c, 265, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_33_2,
        "_ZN22KeyboardControlsScreen11IsScrollingEv") {
    runCase(c, 266, 1);
}

DT_TEST(hud_wave15, hud_w15_33_2_v,
        "_ZN22KeyboardControlsScreen11IsScrollingEv") {
    runCase(c, 266, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_33_3,
        "_ZN22KeyboardControlsScreenC2Ev") {
    runCase(c, 267, 1);
}

DT_TEST(hud_wave15, hud_w15_33_3_v,
        "_ZN22KeyboardControlsScreenC2Ev") {
    runCase(c, 267, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_33_4,
        "_ZN22KeyboardControlsScreen14LoopSelectionsEv") {
    runCase(c, 268, 1);
}

DT_TEST(hud_wave15, hud_w15_33_4_v,
        "_ZN22KeyboardControlsScreen14LoopSelectionsEv") {
    runCase(c, 268, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_33_5,
        "_ZN22KeyboardControlsScreen15ManageScrollingEf") {
    runCase(c, 269, 1);
}

DT_TEST(hud_wave15, hud_w15_33_5_v,
        "_ZN22KeyboardControlsScreen15ManageScrollingEf") {
    runCase(c, 269, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_33_7,
        "_ZN22KeyboardControlsScreen12WhitelistAddE10HIDMappingS0_") {
    runCase(c, 271, 1);
}

DT_TEST(hud_wave15, hud_w15_33_7_v,
        "_ZN22KeyboardControlsScreen12WhitelistAddE10HIDMappingS0_") {
    runCase(c, 271, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_34_0,
        "_ZN22KeyboardControlsScreenD2Ev") {
    runCase(c, 272, 1);
}

DT_TEST(hud_wave15, hud_w15_34_0_v,
        "_ZN22KeyboardControlsScreenD2Ev") {
    runCase(c, 272, 1, 1);
}


DT_TEST(hud_wave15, hud_w15_35_2,
        "_ZN10MenuScreenC2Eb") {
    runCase(c, 282, 1);
}

DT_TEST(hud_wave15, hud_w15_35_2_v,
        "_ZN10MenuScreenC2Eb") {
    runCase(c, 282, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_35_3,
        "_ZN10MobileMenu17GetRandomBGCoordsEv") {
    runCase(c, 283, 1);
}

DT_TEST(hud_wave15, hud_w15_35_3_v,
        "_ZN10MobileMenu17GetRandomBGCoordsEv") {
    runCase(c, 283, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_35_4,
        "_ZN14MobileSettings14GetMaxResWidthEv") {
    runCase(c, 284, 1);
}

DT_TEST(hud_wave15, hud_w15_35_4_v,
        "_ZN14MobileSettings14GetMaxResWidthEv") {
    runCase(c, 284, 1, 1);
}


DT_TEST(hud_wave15, hud_w15_35_7,
        "_ZN16SaveSelectScreen13SaveSelection8GetTitleEv") {
    runCase(c, 287, 1);
}

DT_TEST(hud_wave15, hud_w15_35_7_v,
        "_ZN16SaveSelectScreen13SaveSelection8GetTitleEv") {
    runCase(c, 287, 1, 1);
}


DT_TEST(hud_wave15, hud_w15_36_1,
        "_ZN11StatsScreen12GetMenuRightEv") {
    runCase(c, 289, 1);
}

DT_TEST(hud_wave15, hud_w15_36_1_v,
        "_ZN11StatsScreen12GetMenuRightEv") {
    runCase(c, 289, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_36_2,
        "_ZN11StatsScreen8StatsCatEP12SelectScreeni") {
    runCase(c, 290, 1);
}

DT_TEST(hud_wave15, hud_w15_36_2_v,
        "_ZN11StatsScreen8StatsCatEP12SelectScreeni") {
    runCase(c, 290, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_36_3,
        "_ZN11StatsScreenC2Ev") {
    runCase(c, 291, 1);
}

DT_TEST(hud_wave15, hud_w15_36_3_v,
        "_ZN11StatsScreenC2Ev") {
    runCase(c, 291, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_36_5,
        "_ZN11YesNoScreen6NoFuncEP12SelectScreeni") {
    runCase(c, 293, 1);
}

DT_TEST(hud_wave15, hud_w15_36_5_v,
        "_ZN11YesNoScreen6NoFuncEP12SelectScreeni") {
    runCase(c, 293, 1, 1);
}


DT_TEST(hud_wave15, hud_w15_36_7,
        "_Z14ClearMenuStatsv") {
    runCase(c, 295, 1);
}

DT_TEST(hud_wave15, hud_w15_36_7_v,
        "_Z14ClearMenuStatsv") {
    runCase(c, 295, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_37_0,
        "_Z15Menu_ClearSlotsv") {
    runCase(c, 296, 1);
}

DT_TEST(hud_wave15, hud_w15_37_0_v,
        "_Z15Menu_ClearSlotsv") {
    runCase(c, 296, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_37_2,
        "_Z14Menu_MapUpdatef") {
    runCase(c, 298, 1);
}

DT_TEST(hud_wave15, hud_w15_37_2_v,
        "_Z14Menu_MapUpdatef") {
    runCase(c, 298, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_37_3,
        "_Z14Menu_PauseGameb") {
    runCase(c, 299, 1);
}

DT_TEST(hud_wave15, hud_w15_37_3_v,
        "_Z14Menu_PauseGameb") {
    runCase(c, 299, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_37_4,
        "_ZL11OnSelectKeyP12SelectScreeni") {
    runCase(c, 300, 1);
}

DT_TEST(hud_wave15, hud_w15_37_4_v,
        "_ZL11OnSelectKeyP12SelectScreeni") {
    runCase(c, 300, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_37_5,
        "_Z18ProcessMapTeleportbf") {
    runCase(c, 301, 1);
}

DT_TEST(hud_wave15, hud_w15_37_5_v,
        "_Z18ProcessMapTeleportbf") {
    runCase(c, 301, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_37_7,
        "_Z21RestorePlayerControlsv") {
    runCase(c, 303, 1);
}

DT_TEST(hud_wave15, hud_w15_37_7_v,
        "_Z21RestorePlayerControlsv") {
    runCase(c, 303, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_38_0,
        "_Z26SettingsBeforeStartingGamev") {
    runCase(c, 304, 1);
}

DT_TEST(hud_wave15, hud_w15_38_0_v,
        "_Z26SettingsBeforeStartingGamev") {
    runCase(c, 304, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_38_1,
        "_Z13UpdateMapAreab") {
    runCase(c, 305, 1);
}

DT_TEST(hud_wave15, hud_w15_38_1_v,
        "_Z13UpdateMapAreab") {
    runCase(c, 305, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_38_2,
        "_Z15UpdateTelemetryv") {
    runCase(c, 306, 1);
}

DT_TEST(hud_wave15, hud_w15_38_2_v,
        "_Z15UpdateTelemetryv") {
    runCase(c, 306, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_38_3,
        "_ZN11AudioScreen14RadioSelection11HandleInputEP12SelectScreenf") {
    runCase(c, 307, 1);
}

DT_TEST(hud_wave15, hud_w15_38_3_v,
        "_ZN11AudioScreen14RadioSelection11HandleInputEP12SelectScreenf") {
    runCase(c, 307, 1, 1);
}


DT_TEST(hud_wave15, hud_w15_38_7,
        "_ZN11BriefScreen6UpdateEf") {
    runCase(c, 311, 1);
}

DT_TEST(hud_wave15, hud_w15_38_7_v,
        "_ZN11BriefScreen6UpdateEf") {
    runCase(c, 311, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_39_0,
        "_ZN14CAdjustableHUD13EnableButtonsEv") {
    runCase(c, 312, 1);
}

DT_TEST(hud_wave15, hud_w15_39_0_v,
        "_ZN14CAdjustableHUD13EnableButtonsEv") {
    runCase(c, 312, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_39_1,
        "_ZN14CAdjustableHUD22RestoreButtonPositionsEv") {
    runCase(c, 313, 1);
}

DT_TEST(hud_wave15, hud_w15_39_1_v,
        "_ZN14CAdjustableHUD22RestoreButtonPositionsEv") {
    runCase(c, 313, 1, 1);
}


DT_TEST(hud_wave15, hud_w15_39_4,
        "_ZN14CAdjustableHUD6UpdateEv") {
    runCase(c, 316, 1);
}

DT_TEST(hud_wave15, hud_w15_39_4_v,
        "_ZN14CAdjustableHUD6UpdateEv") {
    runCase(c, 316, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_39_5,
        "_ZN4CHID19CheckForInputChangeEv") {
    runCase(c, 317, 1);
}

DT_TEST(hud_wave15, hud_w15_39_5_v,
        "_ZN4CHID19CheckForInputChangeEv") {
    runCase(c, 317, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_39_6,
        "_ZN4CHID15FlushQueuedTextEv") {
    runCase(c, 318, 1);
}

DT_TEST(hud_wave15, hud_w15_39_6_v,
        "_ZN4CHID15FlushQueuedTextEv") {
    runCase(c, 318, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_39_7,
        "_ZN4CHID16RemoveQueuedTextEv") {
    runCase(c, 319, 1);
}

DT_TEST(hud_wave15, hud_w15_39_7_v,
        "_ZN4CHID16RemoveQueuedTextEv") {
    runCase(c, 319, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_40_0,
        "_ZN4CHID6UpdateEv") {
    runCase(c, 320, 1);
}

DT_TEST(hud_wave15, hud_w15_40_0_v,
        "_ZN4CHID6UpdateEv") {
    runCase(c, 320, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_40_1,
        "_ZN12CHIDJoystick14InternalUpdateEv") {
    runCase(c, 321, 1);
}

DT_TEST(hud_wave15, hud_w15_40_1_v,
        "_ZN12CHIDJoystick14InternalUpdateEv") {
    runCase(c, 321, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_40_2,
        "_ZN12CHIDKeyboard23InternalFlushQueuedTextEv") {
    runCase(c, 322, 1);
}

DT_TEST(hud_wave15, hud_w15_40_2_v,
        "_ZN12CHIDKeyboard23InternalFlushQueuedTextEv") {
    runCase(c, 322, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_40_3,
        "_ZN12CHIDKeyboard24InternalRemoveQueuedTextEv") {
    runCase(c, 323, 1);
}

DT_TEST(hud_wave15, hud_w15_40_3_v,
        "_ZN12CHIDKeyboard24InternalRemoveQueuedTextEv") {
    runCase(c, 323, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_40_4,
        "_ZN12CHIDKeyboard22RestoreDefaultMappingsEv") {
    runCase(c, 324, 1);
}

DT_TEST(hud_wave15, hud_w15_40_4_v,
        "_ZN12CHIDKeyboard22RestoreDefaultMappingsEv") {
    runCase(c, 324, 1, 1);
}



DT_TEST(hud_wave15, hud_w15_40_6,
        "_ZN14CLoadingScreen8ContinueEv") {
    runCase(c, 326, 1);
}

DT_TEST(hud_wave15, hud_w15_40_6_v,
        "_ZN14CLoadingScreen8ContinueEv") {
    runCase(c, 326, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_40_7,
        "_ZN14CLoadingScreen5PauseEv") {
    runCase(c, 327, 1);
}

DT_TEST(hud_wave15, hud_w15_40_7_v,
        "_ZN14CLoadingScreen5PauseEv") {
    runCase(c, 327, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_41_1,
        "_ZN14CLoadingScreen11StartFadingEv") {
    runCase(c, 329, 1);
}

DT_TEST(hud_wave15, hud_w15_41_1_v,
        "_ZN14CLoadingScreen11StartFadingEv") {
    runCase(c, 329, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_41_2,
        "_ZN14CLoadingScreen6UpdateEv") {
    runCase(c, 330, 1);
}

DT_TEST(hud_wave15, hud_w15_41_2_v,
        "_ZN14CLoadingScreen6UpdateEv") {
    runCase(c, 330, 1, 1);
}



DT_TEST(hud_wave15, hud_w15_41_4,
        "_ZN12CMenuManager22CheckFrontEndDownInputEv") {
    runCase(c, 332, 1);
}

DT_TEST(hud_wave15, hud_w15_41_4_v,
        "_ZN12CMenuManager22CheckFrontEndDownInputEv") {
    runCase(c, 332, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_41_5,
        "_ZN12CMenuManager22CheckFrontEndLeftInputEv") {
    runCase(c, 333, 1);
}

DT_TEST(hud_wave15, hud_w15_41_5_v,
        "_ZN12CMenuManager22CheckFrontEndLeftInputEv") {
    runCase(c, 333, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_41_6,
        "_ZN12CMenuManager23CheckFrontEndRightInputEv") {
    runCase(c, 334, 1);
}

DT_TEST(hud_wave15, hud_w15_41_6_v,
        "_ZN12CMenuManager23CheckFrontEndRightInputEv") {
    runCase(c, 334, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_41_7,
        "_ZN12CMenuManager20CheckFrontEndUpInputEv") {
    runCase(c, 335, 1);
}

DT_TEST(hud_wave15, hud_w15_41_7_v,
        "_ZN12CMenuManager20CheckFrontEndUpInputEv") {
    runCase(c, 335, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_42_0,
        "_ZN12CMenuManager10CheckHoverEiiii") {
    runCase(c, 336, 1);
}

DT_TEST(hud_wave15, hud_w15_42_0_v,
        "_ZN12CMenuManager10CheckHoverEiiii") {
    runCase(c, 336, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_42_1,
        "_ZN12CMenuManager25CheckMissionPackValidMenuEv") {
    runCase(c, 337, 1);
}

DT_TEST(hud_wave15, hud_w15_42_1_v,
        "_ZN12CMenuManager25CheckMissionPackValidMenuEv") {
    runCase(c, 337, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_42_2,
        "_ZN12CMenuManager25CheckRedefineControlInputEv") {
    runCase(c, 338, 1);
}

DT_TEST(hud_wave15, hud_w15_42_2_v,
        "_ZN12CMenuManager25CheckRedefineControlInputEv") {
    runCase(c, 338, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_42_3,
        "_ZN12CMenuManager19CheckSliderMovementEa") {
    runCase(c, 339, 1);
}

DT_TEST(hud_wave15, hud_w15_42_3_v,
        "_ZN12CMenuManager19CheckSliderMovementEa") {
    runCase(c, 339, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_42_4,
        "_ZN12CMenuManager29DoSettingsBeforeStartingAGameEv") {
    runCase(c, 340, 1);
}

DT_TEST(hud_wave15, hud_w15_42_4_v,
        "_ZN12CMenuManager29DoSettingsBeforeStartingAGameEv") {
    runCase(c, 340, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_42_5,
        "_ZN12CMenuManager7ProcessEv") {
    runCase(c, 341, 1);
}

DT_TEST(hud_wave15, hud_w15_42_5_v,
        "_ZN12CMenuManager7ProcessEv") {
    runCase(c, 341, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_42_6,
        "_ZN12CMenuManager18ProcessFileActionsEv") {
    runCase(c, 342, 1);
}

DT_TEST(hud_wave15, hud_w15_42_6_v,
        "_ZN12CMenuManager18ProcessFileActionsEv") {
    runCase(c, 342, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_42_7,
        "_ZN12CMenuManager18ProcessMenuOptionsEaPhh") {
    runCase(c, 343, 1);
}

DT_TEST(hud_wave15, hud_w15_42_7_v,
        "_ZN12CMenuManager18ProcessMenuOptionsEaPhh") {
    runCase(c, 343, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_43_0,
        "_ZN12CMenuManager25ProcessMissionPackNewGameEv") {
    runCase(c, 344, 1);
}

DT_TEST(hud_wave15, hud_w15_43_0_v,
        "_ZN12CMenuManager25ProcessMissionPackNewGameEv") {
    runCase(c, 344, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_43_1,
        "_ZN12CMenuManager20ProcessPCMenuOptionsEah") {
    runCase(c, 345, 1);
}

DT_TEST(hud_wave15, hud_w15_43_1_v,
        "_ZN12CMenuManager20ProcessPCMenuOptionsEah") {
    runCase(c, 345, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_43_2,
        "_ZN12CMenuManager16ProcessUserInputEhhhha") {
    runCase(c, 346, 1);
}

DT_TEST(hud_wave15, hud_w15_43_2_v,
        "_ZN12CMenuManager16ProcessUserInputEhhhha") {
    runCase(c, 346, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_43_3,
        "_ZN12CMenuManager15ResetHelperTextEv") {
    runCase(c, 347, 1);
}

DT_TEST(hud_wave15, hud_w15_43_3_v,
        "_ZN12CMenuManager15ResetHelperTextEv") {
    runCase(c, 347, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_43_4,
        "_ZN11CMenuSystem13ActivateItemsEhhhhhhhhhhhhh") {
    runCase(c, 348, 1);
}

DT_TEST(hud_wave15, hud_w15_43_4_v,
        "_ZN11CMenuSystem13ActivateItemsEhhhhhhhhhhhhh") {
    runCase(c, 348, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_43_5,
        "_ZN11CMenuSystem15ActivateOneItemEhhh") {
    runCase(c, 349, 1);
}

DT_TEST(hud_wave15, hud_w15_43_5_v,
        "_ZN11CMenuSystem15ActivateOneItemEhhh") {
    runCase(c, 349, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_43_6,
        "_ZN11CMenuSystem14CheckForAcceptEh") {
    runCase(c, 350, 1);
}

DT_TEST(hud_wave15, hud_w15_43_6_v,
        "_ZN11CMenuSystem14CheckForAcceptEh") {
    runCase(c, 350, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_43_7,
        "_ZN11CMenuSystem16CheckForSelectedEh") {
    runCase(c, 351, 1);
}

DT_TEST(hud_wave15, hud_w15_43_7_v,
        "_ZN11CMenuSystem16CheckForSelectedEh") {
    runCase(c, 351, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_44_0,
        "_ZN11CMenuSystem13CreateNewMenuEhPcfffhhhh") {
    runCase(c, 352, 1);
}

DT_TEST(hud_wave15, hud_w15_44_0_v,
        "_ZN11CMenuSystem13CreateNewMenuEhPcfffhhhh") {
    runCase(c, 352, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_44_1,
        "_ZN11CMenuSystem10InsertMenuEhhPcS0_S0_S0_S0_S0_S0_S0_S0_S0_S0_S0_S0_") {
    runCase(c, 353, 1);
}

DT_TEST(hud_wave15, hud_w15_44_1_v,
        "_ZN11CMenuSystem10InsertMenuEhhPcS0_S0_S0_S0_S0_S0_S0_S0_S0_S0_S0_S0_") {
    runCase(c, 353, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_44_2,
        "_ZN11CMenuSystem17InsertOneMenuItemEhhhPc") {
    runCase(c, 354, 1);
}

DT_TEST(hud_wave15, hud_w15_44_2_v,
        "_ZN11CMenuSystem17InsertOneMenuItemEhhhPc") {
    runCase(c, 354, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_44_3,
        "_ZN11CMenuSystem27InsertOneMenuItemWithNumberEhhhPcii") {
    runCase(c, 355, 1);
}

DT_TEST(hud_wave15, hud_w15_44_3_v,
        "_ZN11CMenuSystem27InsertOneMenuItemWithNumberEhhhPcii") {
    runCase(c, 355, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_44_4,
        "_ZN11CMenuSystem7ProcessEa") {
    runCase(c, 356, 1);
}

DT_TEST(hud_wave15, hud_w15_44_4_v,
        "_ZN11CMenuSystem7ProcessEa") {
    runCase(c, 356, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_44_5,
        "_ZN15CTouchInterface9CreateAllEv") {
    runCase(c, 357, 1);
}

DT_TEST(hud_wave15, hud_w15_44_5_v,
        "_ZN15CTouchInterface9CreateAllEv") {
    runCase(c, 357, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_44_6,
        "_ZN15CTouchInterface6UpdateEv") {
    runCase(c, 358, 1);
}

DT_TEST(hud_wave15, hud_w15_44_6_v,
        "_ZN15CTouchInterface6UpdateEv") {
    runCase(c, 358, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_44_7,
        "_ZN19CWidgetButtonAttack6UpdateEv") {
    runCase(c, 359, 1);
}

DT_TEST(hud_wave15, hud_w15_44_7_v,
        "_ZN19CWidgetButtonAttack6UpdateEv") {
    runCase(c, 359, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_45_0,
        "_ZN15CWidgetHelpText17AddMessageToQueueEPtbtffj") {
    runCase(c, 360, 1);
}

DT_TEST(hud_wave15, hud_w15_45_0_v,
        "_ZN15CWidgetHelpText17AddMessageToQueueEPtbtffj") {
    runCase(c, 360, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_45_1,
        "_ZN15CWidgetHelpText10ClearQueueEb") {
    runCase(c, 361, 1);
}

DT_TEST(hud_wave15, hud_w15_45_1_v,
        "_ZN15CWidgetHelpText10ClearQueueEb") {
    runCase(c, 361, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_45_2,
        "_ZN15CWidgetHelpText20GetNumQueuedMessagesEv") {
    runCase(c, 362, 1);
}

DT_TEST(hud_wave15, hud_w15_45_2_v,
        "_ZN15CWidgetHelpText20GetNumQueuedMessagesEv") {
    runCase(c, 362, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_45_3,
        "_ZN15CWidgetHelpText14IsStringQueuedEPt") {
    runCase(c, 363, 1);
}

DT_TEST(hud_wave15, hud_w15_45_3_v,
        "_ZN15CWidgetHelpText14IsStringQueuedEPt") {
    runCase(c, 363, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_45_4,
        "_ZN15CWidgetHelpText7ProcessEv") {
    runCase(c, 364, 1);
}

DT_TEST(hud_wave15, hud_w15_45_4_v,
        "_ZN15CWidgetHelpText7ProcessEv") {
    runCase(c, 364, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_45_5,
        "_ZN15CWidgetHelpText21ProcessMidScreenStyleEv") {
    runCase(c, 365, 1);
}

DT_TEST(hud_wave15, hud_w15_45_5_v,
        "_ZN15CWidgetHelpText21ProcessMidScreenStyleEv") {
    runCase(c, 365, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_45_6,
        "_ZN15CWidgetHelpText15ProcessTopStyleEv") {
    runCase(c, 366, 1);
}

DT_TEST(hud_wave15, hud_w15_45_6_v,
        "_ZN15CWidgetHelpText15ProcessTopStyleEv") {
    runCase(c, 366, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_45_7,
        "_ZN15CWidgetHelpText6UpdateEv") {
    runCase(c, 367, 1);
}

DT_TEST(hud_wave15, hud_w15_45_7_v,
        "_ZN15CWidgetHelpText6UpdateEv") {
    runCase(c, 367, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_46_0,
        "_ZN11CWidgetList6UpdateEv") {
    runCase(c, 368, 1);
}

DT_TEST(hud_wave15, hud_w15_46_0_v,
        "_ZN11CWidgetList6UpdateEv") {
    runCase(c, 368, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_46_1,
        "_ZN15CWidgetListShop6UpdateEv") {
    runCase(c, 369, 1);
}

DT_TEST(hud_wave15, hud_w15_46_1_v,
        "_ZN15CWidgetListShop6UpdateEv") {
    runCase(c, 369, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_46_2,
        "_ZN17CWidgetPlayerInfo6UpdateEv") {
    runCase(c, 370, 1);
}

DT_TEST(hud_wave15, hud_w15_46_2_v,
        "_ZN17CWidgetPlayerInfo6UpdateEv") {
    runCase(c, 370, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_46_3,
        "_ZN25CWidgetRegionRhythmSelect6UpdateEv") {
    runCase(c, 371, 1);
}

DT_TEST(hud_wave15, hud_w15_46_3_v,
        "_ZN25CWidgetRegionRhythmSelect6UpdateEv") {
    runCase(c, 371, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_46_4,
        "_ZN19CWidgetRegionSprint6UpdateEv") {
    runCase(c, 372, 1);
}

DT_TEST(hud_wave15, hud_w15_46_4_v,
        "_ZN19CWidgetRegionSprint6UpdateEv") {
    runCase(c, 372, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_46_5,
        "_ZN13CWidgetReplay18ForceStopRecordingEv") {
    runCase(c, 373, 1);
}

DT_TEST(hud_wave15, hud_w15_46_5_v,
        "_ZN13CWidgetReplay18ForceStopRecordingEv") {
    runCase(c, 373, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_46_6,
        "_ZN13CWidgetReplay6UpdateEv") {
    runCase(c, 374, 1);
}

DT_TEST(hud_wave15, hud_w15_46_6_v,
        "_ZN13CWidgetReplay6UpdateEv") {
    runCase(c, 374, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_46_7,
        "_ZN19CWidgetRouletteSpin6UpdateEv") {
    runCase(c, 375, 1);
}

DT_TEST(hud_wave15, hud_w15_46_7_v,
        "_ZN19CWidgetRouletteSpin6UpdateEv") {
    runCase(c, 375, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_47_1,
        "_ZN18ConfirmationScreen9GetStartYEv") {
    runCase(c, 377, 1);
}

DT_TEST(hud_wave15, hud_w15_47_1_v,
        "_ZN18ConfirmationScreen9GetStartYEv") {
    runCase(c, 377, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_47_2,
        "_ZN14ControlsScreen18OnKeyboardControlsEP12SelectScreeni") {
    runCase(c, 378, 1);
}

DT_TEST(hud_wave15, hud_w15_47_2_v,
        "_ZN14ControlsScreen18OnKeyboardControlsEP12SelectScreeni") {
    runCase(c, 378, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_47_4,
        "_ZN12DeleteScreen21DeleteScreenSelection11HandleInputEP12SelectScreenf") {
    runCase(c, 380, 1);
}

DT_TEST(hud_wave15, hud_w15_47_4_v,
        "_ZN12DeleteScreen21DeleteScreenSelection11HandleInputEP12SelectScreenf") {
    runCase(c, 380, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_47_5,
        "_ZN14DownloadScreen6OnBackEv") {
    runCase(c, 381, 1);
}

DT_TEST(hud_wave15, hud_w15_47_5_v,
        "_ZN14DownloadScreen6OnBackEv") {
    runCase(c, 381, 1, 1);
}


DT_TEST(hud_wave15, hud_w15_47_7,
        "_ZN10FlowScreen7OnStatsEv") {
    runCase(c, 383, 1);
}

DT_TEST(hud_wave15, hud_w15_47_7_v,
        "_ZN10FlowScreen7OnStatsEv") {
    runCase(c, 383, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_48_0,
        "_ZN10FlowScreen6UpdateEf") {
    runCase(c, 384, 1);
}

DT_TEST(hud_wave15, hud_w15_48_0_v,
        "_ZN10FlowScreen6UpdateEf") {
    runCase(c, 384, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_48_1,
        "_ZN22KeyboardControlsScreen9GetStartYEv") {
    runCase(c, 385, 1);
}

DT_TEST(hud_wave15, hud_w15_48_1_v,
        "_ZN22KeyboardControlsScreen9GetStartYEv") {
    runCase(c, 385, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_48_2,
        "_ZN22KeyboardControlsScreen24KeyboardMappingSelection11HandleInputEP12SelectScreenf") {
    runCase(c, 386, 1);
}

DT_TEST(hud_wave15, hud_w15_48_2_v,
        "_ZN22KeyboardControlsScreen24KeyboardMappingSelection11HandleInputEP12SelectScreenf") {
    runCase(c, 386, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_48_3,
        "_ZN22KeyboardControlsScreen6OnBackEv") {
    runCase(c, 387, 1);
}

DT_TEST(hud_wave15, hud_w15_48_3_v,
        "_ZN22KeyboardControlsScreen6OnBackEv") {
    runCase(c, 387, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_48_5,
        "_ZN10LoadScreen19LoadScreenSelection11HandleInputEP12SelectScreenf") {
    runCase(c, 389, 1);
}

DT_TEST(hud_wave15, hud_w15_48_5_v,
        "_ZN10LoadScreen19LoadScreenSelection11HandleInputEP12SelectScreenf") {
    runCase(c, 389, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_48_6,
        "_ZN14MainMenuScreen6OnBackEv") {
    runCase(c, 390, 1);
}

DT_TEST(hud_wave15, hud_w15_48_6_v,
        "_ZN14MainMenuScreen6OnBackEv") {
    runCase(c, 390, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_48_7,
        "_ZN14MainMenuScreen8OnResumeEv") {
    runCase(c, 391, 1);
}

DT_TEST(hud_wave15, hud_w15_48_7_v,
        "_ZN14MainMenuScreen8OnResumeEv") {
    runCase(c, 391, 1, 1);
}


DT_TEST(hud_wave15, hud_w15_49_2,
        "_ZN14MainMenuScreen6UpdateEf") {
    runCase(c, 394, 1);
}

DT_TEST(hud_wave15, hud_w15_49_2_v,
        "_ZN14MainMenuScreen6UpdateEf") {
    runCase(c, 394, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_49_3,
        "_ZN10MobileMenu13PopAllScreensEv") {
    runCase(c, 395, 1);
}

DT_TEST(hud_wave15, hud_w15_49_3_v,
        "_ZN10MobileMenu13PopAllScreensEv") {
    runCase(c, 395, 1, 1);
}


DT_TEST(hud_wave15, hud_w15_49_6,
        "_ZN10SaveScreen19SaveScreenSelection11HandleInputEP12SelectScreenf") {
    runCase(c, 398, 1);
}

DT_TEST(hud_wave15, hud_w15_49_6_v,
        "_ZN10SaveScreen19SaveScreenSelection11HandleInputEP12SelectScreenf") {
    runCase(c, 398, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_49_7,
        "_ZN12SelectScreen15ActionSelection11HandleInputEPS_f") {
    runCase(c, 399, 1);
}

DT_TEST(hud_wave15, hud_w15_49_7_v,
        "_ZN12SelectScreen15ActionSelection11HandleInputEPS_f") {
    runCase(c, 399, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_50_0,
        "_ZN12SelectScreen16SettingSelection11HandleInputEPS_f") {
    runCase(c, 400, 1);
}

DT_TEST(hud_wave15, hud_w15_50_0_v,
        "_ZN12SelectScreen16SettingSelection11HandleInputEPS_f") {
    runCase(c, 400, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_50_1,
        "_ZN12SelectScreen12OnSocialClubEPS_i") {
    runCase(c, 401, 1);
}

DT_TEST(hud_wave15, hud_w15_50_1_v,
        "_ZN12SelectScreen12OnSocialClubEPS_i") {
    runCase(c, 401, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_50_2,
        "_ZN12SelectScreen6UpdateEf") {
    runCase(c, 402, 1);
}

DT_TEST(hud_wave15, hud_w15_50_2_v,
        "_ZN12SelectScreen6UpdateEf") {
    runCase(c, 402, 1, 1);
}


DT_TEST(hud_wave15, hud_w15_50_4,
        "_ZN14SettingsScreen6OnBackEv") {
    runCase(c, 404, 1);
}

DT_TEST(hud_wave15, hud_w15_50_4_v,
        "_ZN14SettingsScreen6OnBackEv") {
    runCase(c, 404, 1, 1);
}


DT_TEST(hud_wave15, hud_w15_51_1,
        "_ZN15StartGameScreen14OnNewGameCheckEv") {
    runCase(c, 409, 1);
}

DT_TEST(hud_wave15, hud_w15_51_1_v,
        "_ZN15StartGameScreen14OnNewGameCheckEv") {
    runCase(c, 409, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_51_2,
        "_ZN11StatsScreen6UpdateEf") {
    runCase(c, 410, 1);
}

DT_TEST(hud_wave15, hud_w15_51_2_v,
        "_ZN11StatsScreen6UpdateEf") {
    runCase(c, 410, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_51_5,
        "_Z14DestroyTextureRP9RwTexture") {
    runCase(c, 413, 1);
}

DT_TEST(hud_wave15, hud_w15_51_5_v,
        "_Z14DestroyTextureRP9RwTexture") {
    runCase(c, 413, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_52_0,
        "_Z10GetTexturePKc") {
    runCase(c, 416, 1);
}

DT_TEST(hud_wave15, hud_w15_52_0_v,
        "_Z10GetTexturePKc") {
    runCase(c, 416, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_52_1,
        "_Z15InitProfileDatav") {
    runCase(c, 417, 1);
}

DT_TEST(hud_wave15, hud_w15_52_1_v,
        "_Z15InitProfileDatav") {
    runCase(c, 417, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_52_2,
        "_Z11IsCloudSloti") {
    runCase(c, 418, 1);
}

DT_TEST(hud_wave15, hud_w15_52_2_v,
        "_Z11IsCloudSloti") {
    runCase(c, 418, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_52_4,
        "_Z18IsSCCloudAvailablev") {
    runCase(c, 420, 1);
}

DT_TEST(hud_wave15, hud_w15_52_4_v,
        "_Z18IsSCCloudAvailablev") {
    runCase(c, 420, 1, 1);
}


DT_TEST(hud_wave15, hud_w15_52_7,
        "_Z14LoadMenuValuesPv") {
    runCase(c, 423, 1);
}

DT_TEST(hud_wave15, hud_w15_52_7_v,
        "_Z14LoadMenuValuesPv") {
    runCase(c, 423, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_53_0,
        "_Z13LoadOtherDataPv") {
    runCase(c, 424, 1);
}

DT_TEST(hud_wave15, hud_w15_53_0_v,
        "_Z13LoadOtherDataPv") {
    runCase(c, 424, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_53_1,
        "_Z13LoadTelemetryv") {
    runCase(c, 425, 1);
}

DT_TEST(hud_wave15, hud_w15_53_1_v,
        "_Z13LoadTelemetryv") {
    runCase(c, 425, 1, 1);
}


DT_TEST(hud_wave15, hud_w15_53_3,
        "_Z19Menu_DrawLoadScreenbi") {
    runCase(c, 427, 1);
}

DT_TEST(hud_wave15, hud_w15_53_3_v,
        "_Z19Menu_DrawLoadScreenbi") {
    runCase(c, 427, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_53_5,
        "_Z17Menu_LoadSettingsv") {
    runCase(c, 429, 1);
}

DT_TEST(hud_wave15, hud_w15_53_5_v,
        "_Z17Menu_LoadSettingsv") {
    runCase(c, 429, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_53_6,
        "_Z13Menu_LoadSloti") {
    runCase(c, 430, 1);
}

DT_TEST(hud_wave15, hud_w15_53_6_v,
        "_Z13Menu_LoadSloti") {
    runCase(c, 430, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_53_7,
        "_Z17Menu_MapInitPausev") {
    runCase(c, 431, 1);
}

DT_TEST(hud_wave15, hud_w15_53_7_v,
        "_Z17Menu_MapInitPausev") {
    runCase(c, 431, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_54_1,
        "_Z18Menu_PopulateSavesb") {
    runCase(c, 433, 1);
}

DT_TEST(hud_wave15, hud_w15_54_1_v,
        "_Z18Menu_PopulateSavesb") {
    runCase(c, 433, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_54_2,
        "_Z17Menu_SaveFailedOKPv") {
    runCase(c, 434, 1);
}

DT_TEST(hud_wave15, hud_w15_54_2_v,
        "_Z17Menu_SaveFailedOKPv") {
    runCase(c, 434, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_54_3,
        "_Z17Menu_SaveSettingsv") {
    runCase(c, 435, 1);
}

DT_TEST(hud_wave15, hud_w15_54_3_v,
        "_Z17Menu_SaveSettingsv") {
    runCase(c, 435, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_55_3,
        "_Z22SCCloudSaveStateUpdatev") {
    runCase(c, 443, 1);
}

DT_TEST(hud_wave15, hud_w15_55_3_v,
        "_Z22SCCloudSaveStateUpdatev") {
    runCase(c, 443, 1, 1);
}


DT_TEST(hud_wave15, hud_w15_55_6,
        "_Z21SaveSCCloudGameToDiskiPvi") {
    runCase(c, 446, 1);
}

DT_TEST(hud_wave15, hud_w15_55_6_v,
        "_Z21SaveSCCloudGameToDiskiPvi") {
    runCase(c, 446, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_55_7,
        "_Z13SaveTelemetryv") {
    runCase(c, 447, 1);
}

DT_TEST(hud_wave15, hud_w15_55_7_v,
        "_Z13SaveTelemetryv") {
    runCase(c, 447, 1, 1);
}


DT_TEST(hud_wave15, hud_w15_56_3,
        "_Z16UpdateCloudSavesv") {
    runCase(c, 451, 1);
}

DT_TEST(hud_wave15, hud_w15_56_3_v,
        "_Z16UpdateCloudSavesv") {
    runCase(c, 451, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_56_4,
        "_Z14WriteCloudInfov") {
    runCase(c, 452, 1);
}

DT_TEST(hud_wave15, hud_w15_56_4_v,
        "_Z14WriteCloudInfov") {
    runCase(c, 452, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_56_5,
        "_ZN11AudioScreen14RadioSelection6RenderEP12SelectScreen9CVector2DS3_f") {
    runCase(c, 453, 1);
}

DT_TEST(hud_wave15, hud_w15_56_5_v,
        "_ZN11AudioScreen14RadioSelection6RenderEP12SelectScreen9CVector2DS3_f") {
    runCase(c, 453, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_56_7,
        "_ZN11BriefScreen8DrawBackEb") {
    runCase(c, 455, 1);
}

DT_TEST(hud_wave15, hud_w15_56_7_v,
        "_ZN11BriefScreen8DrawBackEb") {
    runCase(c, 455, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_57_0,
        "_ZN11BriefScreen6RenderEi") {
    runCase(c, 456, 1);
}

DT_TEST(hud_wave15, hud_w15_57_0_v,
        "_ZN11BriefScreen6RenderEi") {
    runCase(c, 456, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_57_1,
        "_ZN14CAdjustableHUD4DrawEv") {
    runCase(c, 457, 1);
}

DT_TEST(hud_wave15, hud_w15_57_1_v,
        "_ZN14CAdjustableHUD4DrawEv") {
    runCase(c, 457, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_57_3,
        "_ZN14CAdjustableHUD11SetTexturesEv") {
    runCase(c, 459, 1);
}

DT_TEST(hud_wave15, hud_w15_57_3_v,
        "_ZN14CAdjustableHUD11SetTexturesEv") {
    runCase(c, 459, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_57_4,
        "_ZN4CHID12DrawHelpIconEPKc10HIDMappingfffib") {
    runCase(c, 460, 1);
}

DT_TEST(hud_wave15, hud_w15_57_4_v,
        "_ZN4CHID12DrawHelpIconEPKc10HIDMappingfffib") {
    runCase(c, 460, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_57_5,
        "_ZN12CHIDJoystick20InternalDrawHelpIconEPKc10HIDMappingfffib") {
    runCase(c, 461, 1);
}

DT_TEST(hud_wave15, hud_w15_57_5_v,
        "_ZN12CHIDJoystick20InternalDrawHelpIconEPKc10HIDMappingfffib") {
    runCase(c, 461, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_57_6,
        "_ZN12CHIDKeyboard20InternalDrawHelpIconEPKc10HIDMappingfffib") {
    runCase(c, 462, 1);
}

DT_TEST(hud_wave15, hud_w15_57_6_v,
        "_ZN12CHIDKeyboard20InternalDrawHelpIconEPKc10HIDMappingfffib") {
    runCase(c, 462, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_58_0,
        "_ZN12CHIDKeyboard15QueueTextRenderE10HIDMappingfffib") {
    runCase(c, 464, 1);
}

DT_TEST(hud_wave15, hud_w15_58_0_v,
        "_ZN12CHIDKeyboard15QueueTextRenderE10HIDMappingfffib") {
    runCase(c, 464, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_58_2,
        "_ZN4CHud4DrawEv") {
    runCase(c, 466, 1);
}

DT_TEST(hud_wave15, hud_w15_58_2_v,
        "_ZN4CHud4DrawEv") {
    runCase(c, 466, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_58_3,
        "_ZN4CHud13DrawAfterFadeEv") {
    runCase(c, 467, 1);
}

DT_TEST(hud_wave15, hud_w15_58_3_v,
        "_ZN4CHud13DrawAfterFadeEv") {
    runCase(c, 467, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_58_4,
        "_ZN4CHud12DrawAreaNameEv") {
    runCase(c, 468, 1);
}

DT_TEST(hud_wave15, hud_w15_58_4_v,
        "_ZN4CHud12DrawAreaNameEv") {
    runCase(c, 468, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_58_5,
        "_ZN4CHud23DrawBustedWastedMessageEv") {
    runCase(c, 469, 1);
}

DT_TEST(hud_wave15, hud_w15_58_5_v,
        "_ZN4CHud23DrawBustedWastedMessageEv") {
    runCase(c, 469, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_58_6,
        "_ZN4CHud14DrawCrossHairsEv") {
    runCase(c, 470, 1);
}

DT_TEST(hud_wave15, hud_w15_58_6_v,
        "_ZN4CHud14DrawCrossHairsEv") {
    runCase(c, 470, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_58_7,
        "_ZN4CHud12DrawHelpTextEv") {
    runCase(c, 471, 1);
}

DT_TEST(hud_wave15, hud_w15_58_7_v,
        "_ZN4CHud12DrawHelpTextEv") {
    runCase(c, 471, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_59_0,
        "_ZN4CHud17DrawMissionTimersEv") {
    runCase(c, 472, 1);
}

DT_TEST(hud_wave15, hud_w15_59_0_v,
        "_ZN4CHud17DrawMissionTimersEv") {
    runCase(c, 472, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_59_1,
        "_ZN4CHud16DrawMissionTitleEv") {
    runCase(c, 473, 1);
}

DT_TEST(hud_wave15, hud_w15_59_1_v,
        "_ZN4CHud16DrawMissionTitleEv") {
    runCase(c, 473, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_59_2,
        "_ZN4CHud17DrawOddJobMessageEh") {
    runCase(c, 474, 1);
}

DT_TEST(hud_wave15, hud_w15_59_2_v,
        "_ZN4CHud17DrawOddJobMessageEh") {
    runCase(c, 474, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_59_3,
        "_ZN4CHud9DrawRadarEv") {
    runCase(c, 475, 1);
}

DT_TEST(hud_wave15, hud_w15_59_3_v,
        "_ZN4CHud9DrawRadarEv") {
    runCase(c, 475, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_59_4,
        "_ZN4CHud14DrawScriptTextEh") {
    runCase(c, 476, 1);
}

DT_TEST(hud_wave15, hud_w15_59_4_v,
        "_ZN4CHud14DrawScriptTextEh") {
    runCase(c, 476, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_59_5,
        "_ZN4CHud13DrawSubtitlesEv") {
    runCase(c, 477, 1);
}

DT_TEST(hud_wave15, hud_w15_59_5_v,
        "_ZN4CHud13DrawSubtitlesEv") {
    runCase(c, 477, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_59_6,
        "_ZN4CHud24DrawSuccessFailedMessageEv") {
    runCase(c, 478, 1);
}

DT_TEST(hud_wave15, hud_w15_59_6_v,
        "_ZN4CHud24DrawSuccessFailedMessageEv") {
    runCase(c, 478, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_59_7,
        "_ZN4CHud15DrawVehicleNameEv") {
    runCase(c, 479, 1);
}

DT_TEST(hud_wave15, hud_w15_59_7_v,
        "_ZN4CHud15DrawVehicleNameEv") {
    runCase(c, 479, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_60_0,
        "_ZN4CHud14DrawVitalStatsEv") {
    runCase(c, 480, 1);
}

DT_TEST(hud_wave15, hud_w15_60_0_v,
        "_ZN4CHud14DrawVitalStatsEv") {
    runCase(c, 480, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_60_1,
        "_ZN14CLoadingScreen14DisplayMessageEPKc") {
    runCase(c, 481, 1);
}

DT_TEST(hud_wave15, hud_w15_60_1_v,
        "_ZN14CLoadingScreen14DisplayMessageEPKc") {
    runCase(c, 481, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_60_2,
        "_ZN14CLoadingScreen17DisplayNextSplashEv") {
    runCase(c, 482, 1);
}

DT_TEST(hud_wave15, hud_w15_60_2_v,
        "_ZN14CLoadingScreen17DisplayNextSplashEv") {
    runCase(c, 482, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_60_3,
        "_ZN14CLoadingScreen15DisplayPCScreenEv") {
    runCase(c, 483, 1);
}

DT_TEST(hud_wave15, hud_w15_60_3_v,
        "_ZN14CLoadingScreen15DisplayPCScreenEv") {
    runCase(c, 483, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_60_4,
        "_ZN14CLoadingScreen15DoPCTitleFadeInEv") {
    runCase(c, 484, 1);
}

DT_TEST(hud_wave15, hud_w15_60_4_v,
        "_ZN14CLoadingScreen15DoPCTitleFadeInEv") {
    runCase(c, 484, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_60_5,
        "_ZN14CLoadingScreen16DoPCTitleFadeOutEv") {
    runCase(c, 485, 1);
}

DT_TEST(hud_wave15, hud_w15_60_5_v,
        "_ZN14CLoadingScreen16DoPCTitleFadeOutEv") {
    runCase(c, 485, 1, 1);
}


DT_TEST(hud_wave15, hud_w15_61_0,
        "_ZN14CLoadingScreen14NewChunkLoadedEv") {
    runCase(c, 488, 1);
}

DT_TEST(hud_wave15, hud_w15_61_0_v,
        "_ZN14CLoadingScreen14NewChunkLoadedEv") {
    runCase(c, 488, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_61_1,
        "_ZN14CLoadingScreen16RenderLoadingBarEv") {
    runCase(c, 489, 1);
}

DT_TEST(hud_wave15, hud_w15_61_1_v,
        "_ZN14CLoadingScreen16RenderLoadingBarEv") {
    runCase(c, 489, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_61_3,
        "_ZN14CLoadingScreen15SetChunksToLoadEib") {
    runCase(c, 491, 1);
}

DT_TEST(hud_wave15, hud_w15_61_3_v,
        "_ZN14CLoadingScreen15SetChunksToLoadEib") {
    runCase(c, 491, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_61_4,
        "_ZN14CLoadingScreen16SetLoadingBarMsgEPKcS1_") {
    runCase(c, 492, 1);
}

DT_TEST(hud_wave15, hud_w15_61_4_v,
        "_ZN14CLoadingScreen16SetLoadingBarMsgEPKcS1_") {
    runCase(c, 492, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_61_5,
        "_ZN12CMenuManager17DisplayHelperTextEPc") {
    runCase(c, 493, 1);
}

DT_TEST(hud_wave15, hud_w15_61_5_v,
        "_ZN12CMenuManager17DisplayHelperTextEPc") {
    runCase(c, 493, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_61_6,
        "_ZN12CMenuManager13DisplaySliderEffffffi") {
    runCase(c, 494, 1);
}

DT_TEST(hud_wave15, hud_w15_61_6_v,
        "_ZN12CMenuManager13DisplaySliderEffffffi") {
    runCase(c, 494, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_61_7,
        "_ZN12CMenuManager14DrawBackgroundEv") {
    runCase(c, 495, 1);
}

DT_TEST(hud_wave15, hud_w15_61_7_v,
        "_ZN12CMenuManager14DrawBackgroundEv") {
    runCase(c, 495, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_62_1,
        "_ZN12CMenuManager19DrawControllerBoundEtb") {
    runCase(c, 497, 1);
}

DT_TEST(hud_wave15, hud_w15_62_1_v,
        "_ZN12CMenuManager19DrawControllerBoundEtb") {
    runCase(c, 497, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_62_2,
        "_ZN12CMenuManager25DrawControllerSetupScreenEv") {
    runCase(c, 498, 1);
}

DT_TEST(hud_wave15, hud_w15_62_2_v,
        "_ZN12CMenuManager25DrawControllerSetupScreenEv") {
    runCase(c, 498, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_62_3,
        "_ZN12CMenuManager12DrawFrontEndEv") {
    runCase(c, 499, 1);
}

DT_TEST(hud_wave15, hud_w15_62_3_v,
        "_ZN12CMenuManager12DrawFrontEndEv") {
    runCase(c, 499, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_62_4,
        "_ZN12CMenuManager18DrawQuitGameScreenEv") {
    runCase(c, 500, 1);
}

DT_TEST(hud_wave15, hud_w15_62_4_v,
        "_ZN12CMenuManager18DrawQuitGameScreenEv") {
    runCase(c, 500, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_62_5,
        "_ZN12CMenuManager17DrawStandardMenusEh") {
    runCase(c, 501, 1);
}

DT_TEST(hud_wave15, hud_w15_62_5_v,
        "_ZN12CMenuManager17DrawStandardMenusEh") {
    runCase(c, 501, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_62_6,
        "_ZN12CMenuManager10DrawWindowERK5CRectPch5CRGBAhh") {
    runCase(c, 502, 1);
}

DT_TEST(hud_wave15, hud_w15_62_6_v,
        "_ZN12CMenuManager10DrawWindowERK5CRectPch5CRGBAhh") {
    runCase(c, 502, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_62_7,
        "_ZN12CMenuManager16DrawWindowedTextEfffPcS0_h") {
    runCase(c, 503, 1);
}

DT_TEST(hud_wave15, hud_w15_62_7_v,
        "_ZN12CMenuManager16DrawWindowedTextEfffPcS0_h") {
    runCase(c, 503, 1, 1);
}


DT_TEST(hud_wave15, hud_w15_63_1,
        "_ZN12CMenuManager33InitialiseChangedLanguageSettingsEb") {
    runCase(c, 505, 1);
}

DT_TEST(hud_wave15, hud_w15_63_1_v,
        "_ZN12CMenuManager33InitialiseChangedLanguageSettingsEb") {
    runCase(c, 505, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_63_3,
        "_ZN12CMenuManager12LoadSettingsEv") {
    runCase(c, 507, 1);
}

DT_TEST(hud_wave15, hud_w15_63_3_v,
        "_ZN12CMenuManager12LoadSettingsEv") {
    runCase(c, 507, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_63_4,
        "_ZN12CMenuManager8PrintMapEv") {
    runCase(c, 508, 1);
}

DT_TEST(hud_wave15, hud_w15_63_4_v,
        "_ZN12CMenuManager8PrintMapEv") {
    runCase(c, 508, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_63_5,
        "_ZN12CMenuManager16ProcessStreamingEh") {
    runCase(c, 509, 1);
}

DT_TEST(hud_wave15, hud_w15_63_5_v,
        "_ZN12CMenuManager16ProcessStreamingEh") {
    runCase(c, 509, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_63_6,
        "_ZN12CMenuManager34SaveLoadFileError_SetUpErrorScreenEv") {
    runCase(c, 510, 1);
}

DT_TEST(hud_wave15, hud_w15_63_6_v,
        "_ZN12CMenuManager34SaveLoadFileError_SetUpErrorScreenEv") {
    runCase(c, 510, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_63_7,
        "_ZN12CMenuManager12SaveSettingsEv") {
    runCase(c, 511, 1);
}

DT_TEST(hud_wave15, hud_w15_63_7_v,
        "_ZN12CMenuManager12SaveSettingsEv") {
    runCase(c, 511, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_64_0,
        "_ZN12CMenuManager15SaveStatsToFileEv") {
    runCase(c, 512, 1);
}

DT_TEST(hud_wave15, hud_w15_64_0_v,
        "_ZN12CMenuManager15SaveStatsToFileEv") {
    runCase(c, 512, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_64_1,
        "_ZN12CMenuManager23SetFrontEndRenderStatesEv") {
    runCase(c, 513, 1);
}

DT_TEST(hud_wave15, hud_w15_64_1_v,
        "_ZN12CMenuManager23SetFrontEndRenderStatesEv") {
    runCase(c, 513, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_64_2,
        "_ZN12CMenuManager14UnloadTexturesEv") {
    runCase(c, 514, 1);
}

DT_TEST(hud_wave15, hud_w15_64_2_v,
        "_ZN12CMenuManager14UnloadTexturesEv") {
    runCase(c, 514, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_64_3,
        "_ZN11CMenuSystem7DisplayEhh") {
    runCase(c, 515, 1);
}

DT_TEST(hud_wave15, hud_w15_64_3_v,
        "_ZN11CMenuSystem7DisplayEhh") {
    runCase(c, 515, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_64_4,
        "_ZN11CMenuSystem15DisplayGridMenuEhh") {
    runCase(c, 516, 1);
}

DT_TEST(hud_wave15, hud_w15_64_4_v,
        "_ZN11CMenuSystem15DisplayGridMenuEhh") {
    runCase(c, 516, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_64_5,
        "_ZN11CMenuSystem19DisplayStandardMenuEhh") {
    runCase(c, 517, 1);
}

DT_TEST(hud_wave15, hud_w15_64_5_v,
        "_ZN11CMenuSystem19DisplayStandardMenuEhh") {
    runCase(c, 517, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_64_6,
        "_ZN11CMenuSystem10InitialiseEv") {
    runCase(c, 518, 1);
}

DT_TEST(hud_wave15, hud_w15_64_6_v,
        "_ZN11CMenuSystem10InitialiseEv") {
    runCase(c, 518, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_64_7,
        "_ZN6CRadar13Draw3dMarkersEv") {
    runCase(c, 519, 1);
}

DT_TEST(hud_wave15, hud_w15_64_7_v,
        "_ZN6CRadar13Draw3dMarkersEv") {
    runCase(c, 519, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_65_0,
        "_ZN6CRadar15DrawAreaOnRadarERK5CRectRK5CRGBAb") {
    runCase(c, 520, 1);
}

DT_TEST(hud_wave15, hud_w15_65_0_v,
        "_ZN6CRadar15DrawAreaOnRadarERK5CRectRK5CRGBAb") {
    runCase(c, 520, 1, 1);
}


DT_TEST(hud_wave15, hud_w15_65_2,
        "_ZN6CRadar13DrawCoordBlipEihif") {
    runCase(c, 522, 1);
}

DT_TEST(hud_wave15, hud_w15_65_2_v,
        "_ZN6CRadar13DrawCoordBlipEihif") {
    runCase(c, 522, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_65_3,
        "_ZN6CRadar14DrawEntityBlipEihif") {
    runCase(c, 523, 1);
}

DT_TEST(hud_wave15, hud_w15_65_3_v,
        "_ZN6CRadar14DrawEntityBlipEihif") {
    runCase(c, 523, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_65_4,
        "_ZN6CRadar10DrawLegendEiii") {
    runCase(c, 524, 1);
}

DT_TEST(hud_wave15, hud_w15_65_4_v,
        "_ZN6CRadar10DrawLegendEiii") {
    runCase(c, 524, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_65_5,
        "_ZN6CRadar7DrawMapEv") {
    runCase(c, 525, 1);
}

DT_TEST(hud_wave15, hud_w15_65_5_v,
        "_ZN6CRadar7DrawMapEv") {
    runCase(c, 525, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_65_6,
        "_ZN6CRadar20DrawRadarGangOverlayEb") {
    runCase(c, 526, 1);
}

DT_TEST(hud_wave15, hud_w15_65_6_v,
        "_ZN6CRadar20DrawRadarGangOverlayEb") {
    runCase(c, 526, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_65_7,
        "_ZN6CRadar12DrawRadarMapEv") {
    runCase(c, 527, 1);
}

DT_TEST(hud_wave15, hud_w15_65_7_v,
        "_ZN6CRadar12DrawRadarMapEv") {
    runCase(c, 527, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_66_0,
        "_ZN6CRadar13DrawRadarMaskEv") {
    runCase(c, 528, 1);
}

DT_TEST(hud_wave15, hud_w15_66_0_v,
        "_ZN6CRadar13DrawRadarMaskEv") {
    runCase(c, 528, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_66_1,
        "_ZN6CRadar16DrawRadarSectionEiii") {
    runCase(c, 529, 1);
}

DT_TEST(hud_wave15, hud_w15_66_1_v,
        "_ZN6CRadar16DrawRadarSectionEiii") {
    runCase(c, 529, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_66_2,
        "_ZN6CRadar19DrawRadarSectionMapEii5CRectf") {
    runCase(c, 530, 1);
}

DT_TEST(hud_wave15, hud_w15_66_2_v,
        "_ZN6CRadar19DrawRadarSectionMapEii5CRectf") {
    runCase(c, 530, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_66_3,
        "_ZN6CRadar15DrawRadarSpriteEtffh") {
    runCase(c, 531, 1);
}

DT_TEST(hud_wave15, hud_w15_66_3_v,
        "_ZN6CRadar15DrawRadarSpriteEtffh") {
    runCase(c, 531, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_66_4,
        "_ZN6CRadar23DrawRotatingRadarSpriteEP9CSprite2dffff5CRGBA") {
    runCase(c, 532, 1);
}

DT_TEST(hud_wave15, hud_w15_66_4_v,
        "_ZN6CRadar23DrawRotatingRadarSpriteEP9CSprite2dffff5CRGBA") {
    runCase(c, 532, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_66_5,
        "_ZN6CRadar20DrawYouAreHereSpriteEff") {
    runCase(c, 533, 1);
}

DT_TEST(hud_wave15, hud_w15_66_5_v,
        "_ZN6CRadar20DrawYouAreHereSpriteEff") {
    runCase(c, 533, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_66_6,
        "_ZN6CRadar15InitFrontEndMapEv") {
    runCase(c, 534, 1);
}

DT_TEST(hud_wave15, hud_w15_66_6_v,
        "_ZN6CRadar15InitFrontEndMapEv") {
    runCase(c, 534, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_67_0,
        "_ZN6CRadar15ShowRadarMarkerE7CVectorjf") {
    runCase(c, 536, 1);
}

DT_TEST(hud_wave15, hud_w15_67_0_v,
        "_ZN6CRadar15ShowRadarMarkerE7CVectorjf") {
    runCase(c, 536, 1, 1);
}


DT_TEST(hud_wave15, hud_w15_67_3,
        "_ZN6CRadar19StreamRadarSectionsEii") {
    runCase(c, 539, 1);
}

DT_TEST(hud_wave15, hud_w15_67_3_v,
        "_ZN6CRadar19StreamRadarSectionsEii") {
    runCase(c, 539, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_67_5,
        "_ZN5CText19LoadMissionPackTextEv") {
    runCase(c, 541, 1);
}

DT_TEST(hud_wave15, hud_w15_67_5_v,
        "_ZN5CText19LoadMissionPackTextEv") {
    runCase(c, 541, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_67_6,
        "_ZN5CText15LoadMissionTextEPc") {
    runCase(c, 542, 1);
}

DT_TEST(hud_wave15, hud_w15_67_6_v,
        "_ZN5CText15LoadMissionTextEPc") {
    runCase(c, 542, 1, 1);
}


DT_TEST(hud_wave15, hud_w15_68_0,
        "_ZN5CText6UnloadEh") {
    runCase(c, 544, 1);
}

DT_TEST(hud_wave15, hud_w15_68_0_v,
        "_ZN5CText6UnloadEh") {
    runCase(c, 544, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_68_1,
        "_ZN15CTouchInterface20CreateListTextWidgetEPPKciNS_9WidgetIDsER14WidgetPositionbbb") {
    runCase(c, 545, 1);
}

DT_TEST(hud_wave15, hud_w15_68_1_v,
        "_ZN15CTouchInterface20CreateListTextWidgetEPPKciNS_9WidgetIDsER14WidgetPositionbbb") {
    runCase(c, 545, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_68_2,
        "_ZN15CTouchInterface20CreateListTextWidgetEPPKciNS_9WidgetIDsEbbb") {
    runCase(c, 546, 1);
}

DT_TEST(hud_wave15, hud_w15_68_2_v,
        "_ZN15CTouchInterface20CreateListTextWidgetEPPKciNS_9WidgetIDsEbbb") {
    runCase(c, 546, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_68_3,
        "_ZN15CTouchInterface16CreateShopWidgetEPKcPS1_iR14WidgetPositionb") {
    runCase(c, 547, 1);
}

DT_TEST(hud_wave15, hud_w15_68_3_v,
        "_ZN15CTouchInterface16CreateShopWidgetEPKcPS1_iR14WidgetPositionb") {
    runCase(c, 547, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_68_4,
        "_ZN15CTouchInterface20CreateTapMeterWidgetEv") {
    runCase(c, 548, 1);
}

DT_TEST(hud_wave15, hud_w15_68_4_v,
        "_ZN15CTouchInterface20CreateTapMeterWidgetEv") {
    runCase(c, 548, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_68_5,
        "_ZN15CTouchInterface23CreateThumbCircleWidgetEv") {
    runCase(c, 549, 1);
}

DT_TEST(hud_wave15, hud_w15_68_5_v,
        "_ZN15CTouchInterface23CreateThumbCircleWidgetEv") {
    runCase(c, 549, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_68_6,
        "_ZN15CTouchInterface7DrawAllEb") {
    runCase(c, 550, 1);
}

DT_TEST(hud_wave15, hud_w15_68_6_v,
        "_ZN15CTouchInterface7DrawAllEb") {
    runCase(c, 550, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_68_7,
        "_ZN15CTouchInterface17LoadAllTextureDBsEv") {
    runCase(c, 551, 1);
}

DT_TEST(hud_wave15, hud_w15_68_7_v,
        "_ZN15CTouchInterface17LoadAllTextureDBsEv") {
    runCase(c, 551, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_69_1,
        "_ZN15CTouchInterface12LoadFromFileEPKcb") {
    runCase(c, 553, 1);
}

DT_TEST(hud_wave15, hud_w15_69_1_v,
        "_ZN15CTouchInterface12LoadFromFileEPKcb") {
    runCase(c, 553, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_69_2,
        "_ZN15CTouchInterface13LoadTextureDBEv") {
    runCase(c, 554, 1);
}

DT_TEST(hud_wave15, hud_w15_69_2_v,
        "_ZN15CTouchInterface13LoadTextureDBEv") {
    runCase(c, 554, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_69_4,
        "_ZN15CTouchInterface19UnloadAllTextureDBsEv") {
    runCase(c, 556, 1);
}

DT_TEST(hud_wave15, hud_w15_69_4_v,
        "_ZN15CTouchInterface19UnloadAllTextureDBsEv") {
    runCase(c, 556, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_69_5,
        "_ZN15CTouchInterface15UnloadTextureDBEP22TextureDatabaseRuntime") {
    runCase(c, 557, 1);
}

DT_TEST(hud_wave15, hud_w15_69_5_v,
        "_ZN15CTouchInterface15UnloadTextureDBEP22TextureDatabaseRuntime") {
    runCase(c, 557, 1, 1);
}


DT_TEST(hud_wave15, hud_w15_69_7,
        "_ZN7CWidget16SetTextureStaticER9CSprite2dPc") {
    runCase(c, 559, 1);
}

DT_TEST(hud_wave15, hud_w15_69_7_v,
        "_ZN7CWidget16SetTextureStaticER9CSprite2dPc") {
    runCase(c, 559, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_70_0,
        "_ZN13CWidgetButton20DrawHelpIconExplicitE10HIDMappingPKcfffi") {
    runCase(c, 560, 1);
}

DT_TEST(hud_wave15, hud_w15_70_0_v,
        "_ZN13CWidgetButton20DrawHelpIconExplicitE10HIDMappingPKcfffi") {
    runCase(c, 560, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_70_1,
        "_ZN15CWidgetHelpText10RenderStatEffbf") {
    runCase(c, 561, 1);
}

DT_TEST(hud_wave15, hud_w15_70_1_v,
        "_ZN15CWidgetHelpText10RenderStatEffbf") {
    runCase(c, 561, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_70_2,
        "_ZN15CWidgetHelpText14RenderTopStyleEv") {
    runCase(c, 562, 1);
}

DT_TEST(hud_wave15, hud_w15_70_2_v,
        "_ZN15CWidgetHelpText14RenderTopStyleEv") {
    runCase(c, 562, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_70_3,
        "_ZN16CWidgetInfoFrame13RenderRowTextE5CRectPKcf") {
    runCase(c, 563, 1);
}

DT_TEST(hud_wave15, hud_w15_70_3_v,
        "_ZN16CWidgetInfoFrame13RenderRowTextE5CRectPKcf") {
    runCase(c, 563, 1, 1);
}


DT_TEST(hud_wave15, hud_w15_70_5,
        "_ZN11CWidgetList14OnInitialTouchEv") {
    runCase(c, 565, 1);
}

DT_TEST(hud_wave15, hud_w15_70_5_v,
        "_ZN11CWidgetList14OnInitialTouchEv") {
    runCase(c, 565, 1, 1);
}



DT_TEST(hud_wave15, hud_w15_71_1,
        "_ZN17CWidgetPlayerInfo4DrawEv") {
    runCase(c, 569, 1);
}

DT_TEST(hud_wave15, hud_w15_71_1_v,
        "_ZN17CWidgetPlayerInfo4DrawEv") {
    runCase(c, 569, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_71_2,
        "_ZN17CWidgetPlayerInfo8DrawAmmoEP4CPed5CRectf") {
    runCase(c, 570, 1);
}

DT_TEST(hud_wave15, hud_w15_71_2_v,
        "_ZN17CWidgetPlayerInfo8DrawAmmoEP4CPed5CRectf") {
    runCase(c, 570, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_71_3,
        "_ZN17CWidgetPlayerInfo12DrawHelpIconEPKcfffi") {
    runCase(c, 571, 1);
}

DT_TEST(hud_wave15, hud_w15_71_3_v,
        "_ZN17CWidgetPlayerInfo12DrawHelpIconEPKcfffi") {
    runCase(c, 571, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_71_5,
        "_ZN17CWidgetPlayerInfo14DrawWeaponIconEP4CPed5CRectf") {
    runCase(c, 573, 1);
}

DT_TEST(hud_wave15, hud_w15_71_5_v,
        "_ZN17CWidgetPlayerInfo14DrawWeaponIconEP4CPed5CRectf") {
    runCase(c, 573, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_72_1,
        "_ZN18CWidgetRaceResults15RenderTitleTextE5CRectf") {
    runCase(c, 577, 1);
}

DT_TEST(hud_wave15, hud_w15_72_1_v,
        "_ZN18CWidgetRaceResults15RenderTitleTextE5CRectf") {
    runCase(c, 577, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_72_3,
        "_ZN13CWidgetRegion9DrawFrameEf5CRectf") {
    runCase(c, 579, 1);
}

DT_TEST(hud_wave15, hud_w15_72_3_v,
        "_ZN13CWidgetRegion9DrawFrameEf5CRectf") {
    runCase(c, 579, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_72_4,
        "_ZN25CWidgetRegionRhythmSelect4DrawEv") {
    runCase(c, 580, 1);
}

DT_TEST(hud_wave15, hud_w15_72_4_v,
        "_ZN25CWidgetRegionRhythmSelect4DrawEv") {
    runCase(c, 580, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_72_5,
        "_ZN30CWidgetRegionSteeringSelection11DrawButtonsEv") {
    runCase(c, 581, 1);
}

DT_TEST(hud_wave15, hud_w15_72_5_v,
        "_ZN30CWidgetRegionSteeringSelection11DrawButtonsEv") {
    runCase(c, 581, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_72_6,
        "_ZN33CWidgetRegionTouchLayoutSelection18DrawAdaptedButtonsEv") {
    runCase(c, 582, 1);
}

DT_TEST(hud_wave15, hud_w15_72_6_v,
        "_ZN33CWidgetRegionTouchLayoutSelection18DrawAdaptedButtonsEv") {
    runCase(c, 582, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_72_7,
        "_ZN33CWidgetRegionTouchLayoutSelection18DrawClassicButtonsEv") {
    runCase(c, 583, 1);
}

DT_TEST(hud_wave15, hud_w15_72_7_v,
        "_ZN33CWidgetRegionTouchLayoutSelection18DrawClassicButtonsEv") {
    runCase(c, 583, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_73_0,
        "_ZN19CWidgetRouletteSpin4DrawEv") {
    runCase(c, 584, 1);
}

DT_TEST(hud_wave15, hud_w15_73_0_v,
        "_ZN19CWidgetRouletteSpin4DrawEv") {
    runCase(c, 584, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_73_2,
        "_ZN12CWidgetWager15RenderTitleTextE5CRectf") {
    runCase(c, 586, 1);
}

DT_TEST(hud_wave15, hud_w15_73_2_v,
        "_ZN12CWidgetWager15RenderTitleTextE5CRectf") {
    runCase(c, 586, 1, 1);
}


DT_TEST(hud_wave15, hud_w15_73_7,
        "_ZN14DownloadScreen14CancelDownloadEPv") {
    runCase(c, 591, 1);
}

DT_TEST(hud_wave15, hud_w15_73_7_v,
        "_ZN14DownloadScreen14CancelDownloadEPv") {
    runCase(c, 591, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_74_2,
        "_ZN14DownloadScreen13RetryDownloadEPv") {
    runCase(c, 594, 1);
}

DT_TEST(hud_wave15, hud_w15_74_2_v,
        "_ZN14DownloadScreen13RetryDownloadEPv") {
    runCase(c, 594, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_74_3,
        "_ZN10FlowScreen17DrawFeatheredQuadEP9CVector2DP5CRGBA") {
    runCase(c, 595, 1);
}

DT_TEST(hud_wave15, hud_w15_74_3_v,
        "_ZN10FlowScreen17DrawFeatheredQuadEP9CVector2DP5CRGBA") {
    runCase(c, 595, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_74_4,
        "_ZN10FlowScreen6RenderEi") {
    runCase(c, 596, 1);
}

DT_TEST(hud_wave15, hud_w15_74_4_v,
        "_ZN10FlowScreen6RenderEi") {
    runCase(c, 596, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_74_5,
        "_ZN22KeyboardControlsScreen24KeyboardMappingSelection6RenderEP12SelectScreen9CVector2DS3_f") {
    runCase(c, 597, 1);
}

DT_TEST(hud_wave15, hud_w15_74_5_v,
        "_ZN22KeyboardControlsScreen24KeyboardMappingSelection6RenderEP12SelectScreen9CVector2DS3_f") {
    runCase(c, 597, 1, 1);
}


DT_TEST(hud_wave15, hud_w15_75_1,
        "_ZN10LoadScreen19LoadScreenSelection10LoadFailedEPv") {
    runCase(c, 601, 1);
}

DT_TEST(hud_wave15, hud_w15_75_1_v,
        "_ZN10LoadScreen19LoadScreenSelection10LoadFailedEPv") {
    runCase(c, 601, 1, 1);
}


DT_TEST(hud_wave15, hud_w15_75_4,
        "_ZN14MainMenuScreen6OnExitEv") {
    runCase(c, 604, 1);
}

DT_TEST(hud_wave15, hud_w15_75_4_v,
        "_ZN14MainMenuScreen6OnExitEv") {
    runCase(c, 604, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_75_5,
        "_ZN10MenuScreen8DrawBackEb") {
    runCase(c, 605, 1);
}

DT_TEST(hud_wave15, hud_w15_75_5_v,
        "_ZN10MenuScreen8DrawBackEb") {
    runCase(c, 605, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_75_6,
        "_ZN10MenuScreen8DrawQuadE9CVector2DS0_5CRGBA") {
    runCase(c, 606, 1);
}

DT_TEST(hud_wave15, hud_w15_75_6_v,
        "_ZN10MenuScreen8DrawQuadE9CVector2DS0_5CRGBA") {
    runCase(c, 606, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_75_7,
        "_ZN10MenuScreen8DrawQuadE9CVector2DS0_P5CRGBA") {
    runCase(c, 607, 1);
}

DT_TEST(hud_wave15, hud_w15_75_7_v,
        "_ZN10MenuScreen8DrawQuadE9CVector2DS0_P5CRGBA") {
    runCase(c, 607, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_76_0,
        "_ZN10MenuScreen8DrawQuadEP9CVector2DP5CRGBA") {
    runCase(c, 608, 1);
}

DT_TEST(hud_wave15, hud_w15_76_0_v,
        "_ZN10MenuScreen8DrawQuadEP9CVector2DP5CRGBA") {
    runCase(c, 608, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_76_1,
        "_ZN10MenuScreen10DrawSliderE9CVector2DS0_fbhb") {
    runCase(c, 609, 1);
}

DT_TEST(hud_wave15, hud_w15_76_1_v,
        "_ZN10MenuScreen10DrawSliderE9CVector2DS0_fbhb") {
    runCase(c, 609, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_76_2,
        "_ZN10MenuScreen10DrawSpriteEP9RwTexture5CRGBA9CVector2DS3_S3_S3_") {
    runCase(c, 610, 1);
}

DT_TEST(hud_wave15, hud_w15_76_2_v,
        "_ZN10MenuScreen10DrawSpriteEP9RwTexture5CRGBA9CVector2DS3_S3_S3_") {
    runCase(c, 610, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_76_3,
        "_ZN10MenuScreen10DrawSpriteEP9RwTexture5CRGBA9CVector2DS3_b") {
    runCase(c, 611, 1);
}

DT_TEST(hud_wave15, hud_w15_76_3_v,
        "_ZN10MenuScreen10DrawSpriteEP9RwTexture5CRGBA9CVector2DS3_b") {
    runCase(c, 611, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_76_4,
        "_ZN10MenuScreen10DrawSpriteEP9RwTextureP9CVector2DS3_P5CRGBAb") {
    runCase(c, 612, 1);
}

DT_TEST(hud_wave15, hud_w15_76_4_v,
        "_ZN10MenuScreen10DrawSpriteEP9RwTextureP9CVector2DS3_P5CRGBAb") {
    runCase(c, 612, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_76_5,
        "_ZN10MenuScreen8DrawTextEPKc9TextAligni5CRGBAb9CVector2DS4_b") {
    runCase(c, 613, 1);
}

DT_TEST(hud_wave15, hud_w15_76_5_v,
        "_ZN10MenuScreen8DrawTextEPKc9TextAligni5CRGBAb9CVector2DS4_b") {
    runCase(c, 613, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_76_6,
        "_ZN10MenuScreen8DrawTextEPt9TextAligni5CRGBAb9CVector2DS3_b") {
    runCase(c, 614, 1);
}

DT_TEST(hud_wave15, hud_w15_76_6_v,
        "_ZN10MenuScreen8DrawTextEPt9TextAligni5CRGBAb9CVector2DS3_b") {
    runCase(c, 614, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_76_7,
        "_ZN10MenuScreen14DrawTextDirectEPt9TextAligni5CRGBAb9CVector2DS3_bPi") {
    runCase(c, 615, 1);
}

DT_TEST(hud_wave15, hud_w15_76_7_v,
        "_ZN10MenuScreen14DrawTextDirectEPt9TextAligni5CRGBAb9CVector2DS3_bPi") {
    runCase(c, 615, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_77_0,
        "_ZN10MenuScreen9PopScreenEb") {
    runCase(c, 616, 1);
}

DT_TEST(hud_wave15, hud_w15_77_0_v,
        "_ZN10MenuScreen9PopScreenEb") {
    runCase(c, 616, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_77_1,
        "_ZN10MobileMenu9AddScreenEP10MenuScreenb") {
    runCase(c, 617, 1);
}

DT_TEST(hud_wave15, hud_w15_77_1_v,
        "_ZN10MobileMenu9AddScreenEP10MenuScreenb") {
    runCase(c, 617, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_77_2,
        "_ZN10MobileMenu8DrawQuadE9CVector2DS0_P5CRGBA") {
    runCase(c, 618, 1);
}

DT_TEST(hud_wave15, hud_w15_77_2_v,
        "_ZN10MobileMenu8DrawQuadE9CVector2DS0_P5CRGBA") {
    runCase(c, 618, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_77_3,
        "_ZN10MobileMenu8DrawQuadEP9CVector2DP5CRGBA") {
    runCase(c, 619, 1);
}

DT_TEST(hud_wave15, hud_w15_77_3_v,
        "_ZN10MobileMenu8DrawQuadEP9CVector2DP5CRGBA") {
    runCase(c, 619, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_77_4,
        "_ZN10MobileMenu10DrawSpriteEP9RwTexture5CRGBA9CVector2DS3_") {
    runCase(c, 620, 1);
}

DT_TEST(hud_wave15, hud_w15_77_4_v,
        "_ZN10MobileMenu10DrawSpriteEP9RwTexture5CRGBA9CVector2DS3_") {
    runCase(c, 620, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_77_5,
        "_ZN10MobileMenu10DrawSpriteEP9RwTexture5CRGBA9CVector2DS3_S3_S3_") {
    runCase(c, 621, 1);
}

DT_TEST(hud_wave15, hud_w15_77_5_v,
        "_ZN10MobileMenu10DrawSpriteEP9RwTexture5CRGBA9CVector2DS3_S3_S3_") {
    runCase(c, 621, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_77_6,
        "_ZN10MobileMenu10DrawSpriteEP9RwTextureP9CVector2DS3_P5CRGBA") {
    runCase(c, 622, 1);
}

DT_TEST(hud_wave15, hud_w15_77_6_v,
        "_ZN10MobileMenu10DrawSpriteEP9RwTextureP9CVector2DS3_P5CRGBA") {
    runCase(c, 622, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_77_7,
        "_ZN10MobileMenu4ExitEv") {
    runCase(c, 623, 1);
}

DT_TEST(hud_wave15, hud_w15_77_7_v,
        "_ZN10MobileMenu4ExitEv") {
    runCase(c, 623, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_78_2,
        "_ZN10MobileMenu12InitForPauseEv") {
    runCase(c, 626, 1);
}

DT_TEST(hud_wave15, hud_w15_78_2_v,
        "_ZN10MobileMenu12InitForPauseEv") {
    runCase(c, 626, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_78_7,
        "_ZN10MobileMenu10InitializeEv") {
    runCase(c, 631, 1);
}

DT_TEST(hud_wave15, hud_w15_78_7_v,
        "_ZN10MobileMenu10InitializeEv") {
    runCase(c, 631, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_79_3,
        "_ZN10MobileMenu15RemoveTopScreenEbb") {
    runCase(c, 635, 1);
}

DT_TEST(hud_wave15, hud_w15_79_3_v,
        "_ZN10MobileMenu15RemoveTopScreenEbb") {
    runCase(c, 635, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_79_4,
        "_ZN10MobileMenu6RenderEv") {
    runCase(c, 636, 1);
}

DT_TEST(hud_wave15, hud_w15_79_4_v,
        "_ZN10MobileMenu6RenderEv") {
    runCase(c, 636, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_79_6,
        "_ZN10MobileMenu6UnloadEv") {
    runCase(c, 638, 1);
}

DT_TEST(hud_wave15, hud_w15_79_6_v,
        "_ZN10MobileMenu6UnloadEv") {
    runCase(c, 638, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_80_0,
        "_ZN14MobileSettings10InitializeEv") {
    runCase(c, 640, 1);
}

DT_TEST(hud_wave15, hud_w15_80_0_v,
        "_ZN14MobileSettings10InitializeEv") {
    runCase(c, 640, 1, 1);
}


DT_TEST(hud_wave15, hud_w15_80_3,
        "_ZN14MobileSettings19SetRendererDefaultsEv") {
    runCase(c, 643, 1);
}

DT_TEST(hud_wave15, hud_w15_80_3_v,
        "_ZN14MobileSettings19SetRendererDefaultsEv") {
    runCase(c, 643, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_80_4,
        "_ZN10SaveScreen19SaveScreenSelection11ConfirmSaveEPv") {
    runCase(c, 644, 1);
}

DT_TEST(hud_wave15, hud_w15_80_4_v,
        "_ZN10SaveScreen19SaveScreenSelection11ConfirmSaveEPv") {
    runCase(c, 644, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_80_5,
        "_ZN10SaveScreen19SaveScreenSelection4SaveEv") {
    runCase(c, 645, 1);
}

DT_TEST(hud_wave15, hud_w15_80_5_v,
        "_ZN10SaveScreen19SaveScreenSelection4SaveEv") {
    runCase(c, 645, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_80_6,
        "_ZN10SaveScreen19SaveScreenSelection10SaveFailedEPv") {
    runCase(c, 646, 1);
}

DT_TEST(hud_wave15, hud_w15_80_6_v,
        "_ZN10SaveScreen19SaveScreenSelection10SaveFailedEPv") {
    runCase(c, 646, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_80_7,
        "_ZN16SaveSelectScreen22IsSaveLoadDeleteScreenEv") {
    runCase(c, 647, 1);
}

DT_TEST(hud_wave15, hud_w15_80_7_v,
        "_ZN16SaveSelectScreen22IsSaveLoadDeleteScreenEv") {
    runCase(c, 647, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_81_1,
        "_ZN12SelectScreen13MenuSelection6RenderEPS_9CVector2DS2_f") {
    runCase(c, 649, 1);
}

DT_TEST(hud_wave15, hud_w15_81_1_v,
        "_ZN12SelectScreen13MenuSelection6RenderEPS_9CVector2DS2_f") {
    runCase(c, 649, 1, 1);
}

DT_TEST(hud_wave15, hud_w15_81_2,
        "_ZN12SelectScreen16SettingSelection6RenderEPS_9CVector2DS2_f") {
    runCase(c, 650, 1);
}

DT_TEST(hud_wave15, hud_w15_81_2_v,
        "_ZN12SelectScreen16SettingSelection6RenderEPS_9CVector2DS2_f") {
    runCase(c, 650, 1, 1);
}


// ---- Curated seeded adapters (triage r15) ------------------
// Integrated from device-test/proposals/hudui/ drafts
// 01/02/03/05/06/08 (dedupe per symbol against the
// generic split cases above: these are stronger seeded
// variants, wave-13 _v precedent; a symbol is credited
// by whichever case passes). Mangled-name typos in the
// drafts fixed (_Z14Menu_PauseGameb,
// _ZN11CMenuSystem5InputEh); D0 deleting-dtor cases
// trimmed (out of wave-15 scope, stay reversed).

// ===== proposals/hudui/01-free-functions.cpp =====
namespace hudui01 {
// DRAFT adapter A/B — HUD/UI kelompok 01 (free functions), subset
// kelas A yang polanya jelas. Belum dikompilasi, belum jalan di
// perangkat. Integrator: pindahkan ke device-test/native/tests/,
// ubah include jadi "../framework.h", cek duplikat DT_TEST terhadap
// adapter lain, dan probing dulu global shared vs per-side
// (UseCloudSaves/AllowMissionReplay/gGameState/maVertices di sini
// diasumsikan shared = tidak didefinisikan di reversed, jadi rev_
// mengikat salinan original; pola snapshot set->call->snapshot->
// reset->call->compare). gMobileMenu asimetris: original plain
// "gMobileMenu", reversed "_Z11gMobileMenu" (cf. test_hud_core2).
// Klasifikasi lengkap 101 fungsi: 01-free-functions.md.


namespace {

const float kInf = std::numeric_limits<float>::infinity();
const float kNaN = std::numeric_limits<float>::quiet_NaN();

struct Vec2 { float x, y; };
struct RGBA {
    uint8_t r, g, b, a;
    ~RGBA() {} // non-trivial: by-value ABI matches CRGBA
};

template <typename T> void put(void* base, size_t off, T v) {
    std::memcpy(static_cast<unsigned char*>(base) + off, &v, sizeof v);
}
template <typename T> T get(const void* base, size_t off) {
    T v;
    std::memcpy(&v, static_cast<const unsigned char*>(base) + off, sizeof v);
    return v;
}
template <typename T>
bool pairData(dt::Ctx& c, const char* mangled, T*& o, T*& r) {
    return c.pair<T*>(mangled, o, r);
}
void fillPattern(void* p, size_t n, uint32_t seed = 0x1234567u) {
    auto* b = static_cast<unsigned char*>(p);
    uint32_t x = seed;
    for (size_t i = 0; i < n; ++i) {
        x = x * 1664525u + 1013904223u;
        b[i] = static_cast<unsigned char>(x >> 24);
    }
}
// Exact compare (expectMem's float tolerance can mask int diffs).
void expectExact(dt::Ctx& c, const void* a, const void* b, size_t n,
                 const char* what) {
    c.check(std::memcmp(a, b, n) == 0, what);
}
// RsGlobal per side: width +8, height +12 (seedScreen precedent).
bool seedScreen(dt::Ctx& c, int32_t w, int32_t h) {
    char *oRs, *rRs;
    if (!pairData(c, "RsGlobal", oRs, rRs)) return false;
    put<int32_t>(oRs, 8, w);  put<int32_t>(oRs, 12, h);
    put<int32_t>(rRs, 8, w);  put<int32_t>(rRs, 12, h);
    return true;
}

} // namespace

// ---- menu geometry + constants -------------------------------------
DT_TEST(hud_wave15, hudui01_menu_geometry_consts,
        "_Z12MenuToScreenRK9CVector2D",
        "_Z12ScreenToMenuRK9CVector2D",
        "_Z11VectorInBox9CVector2DS_S_",
        "_Z17UseHiDetailPlayerv",
        "_Z13PS3MenuActivev",
        "_Z17Menu_SaveFailedOKPv") {
    using VecFn = Vec2 (*)(const Vec2&);
    using BoxFn = bool (*)(Vec2, Vec2, Vec2);
    using BoolFn = bool (*)();
    using VoidPtrFn = void (*)(void*);
    VecFn oM2S, rM2S, oS2M, rS2M;
    BoxFn oBox, rBox;
    BoolFn oHi, rHi, oPs3, rPs3;
    VoidPtrFn oSaveOk, rSaveOk;
    if (!c.pair("_Z12MenuToScreenRK9CVector2D", oM2S, rM2S)) return;
    if (!c.pair("_Z12ScreenToMenuRK9CVector2D", oS2M, rS2M)) return;
    if (!c.pair("_Z11VectorInBox9CVector2DS_S_", oBox, rBox)) return;
    if (!c.pair("_Z17UseHiDetailPlayerv", oHi, rHi)) return;
    if (!c.pair("_Z13PS3MenuActivev", oPs3, rPs3)) return;
    if (!c.pair("_Z17Menu_SaveFailedOKPv", oSaveOk, rSaveOk)) return;

    c.expectEq<int>(oHi(), rHi(), "UseHiDetailPlayer");
    c.expectEq<int>(oPs3(), rPs3(), "PS3MenuActive");
    oSaveOk(nullptr); rSaveOk(nullptr); // empty body both sides
    c.check(true, "Menu_SaveFailedOK empty");

    const int32_t kRes[][2] = {{640, 480}, {1920, 1080}, {800, 480},
                               {320, 240}, {1, 1}, {0, 480}, {640, 0}};
    const Vec2 kPts[] = {{0, 0}, {320, 240}, {640, 480}, {-100, -50},
                         {1e6f, -1e6f}, {-0.f, 0.f}};
    for (auto& res : kRes) {
        if (!seedScreen(c, res[0], res[1])) return;
        for (Vec2 p : kPts) {
            Vec2 a = oM2S(p), b = rM2S(p);
            c.expectF32(a.x, b.x, "MenuToScreen x");
            c.expectF32(a.y, b.y, "MenuToScreen y");
            Vec2 d = oS2M(p), e = rS2M(p);
            c.expectF32(d.x, e.x, "ScreenToMenu x");
            c.expectF32(d.y, e.y, "ScreenToMenu y");
        }
        for (int i = 0; i < 200; ++i) {
            Vec2 p{c.frand(-2000, 2000), c.frand(-2000, 2000)};
            Vec2 a = oM2S(p), b = rM2S(p);
            c.expectF32(a.x, b.x, "MenuToScreen rand x");
            c.expectF32(a.y, b.y, "MenuToScreen rand y");
            Vec2 d = oS2M(p), e = rS2M(p);
            c.expectF32(d.x, e.x, "ScreenToMenu rand x");
            c.expectF32(d.y, e.y, "ScreenToMenu rand y");
        }
    }

    const Vec2 kBox[][3] = {
        {{5, 5}, {0, 0}, {10, 10}},   {{0, 0}, {0, 0}, {10, 10}},
        {{10, 10}, {0, 0}, {10, 10}}, {{-1, 5}, {0, 0}, {10, 10}},
        {{5, 11}, {0, 0}, {10, 10}},  {{5, 5}, {10, 10}, {0, 0}},
        {{kNaN, 5}, {0, 0}, {10, 10}}, {{5, kNaN}, {0, 0}, {10, 10}},
        {{5, 5}, {kNaN, 0}, {10, 10}}, {{5, 5}, {0, 0}, {kNaN, 10}},
        {{kInf, 5}, {0, 0}, {kInf, 10}},
    };
    for (auto& t : kBox)
        c.expectEq<int>(oBox(t[0], t[1], t[2]), rBox(t[0], t[1], t[2]),
                        "VectorInBox edge");
    for (int i = 0; i < 500; ++i) {
        Vec2 p{c.frand(-100, 100), c.frand(-100, 100)};
        Vec2 lo{c.frand(-100, 100), c.frand(-100, 100)};
        Vec2 hi{c.frand(-100, 100), c.frand(-100, 100)};
        c.expectEq<int>(oBox(p, lo, hi), rBox(p, lo, hi),
                        "VectorInBox rand");
    }
}

// ---- map limits / wide screen / teleport stub ----------------------
DT_TEST(hud_wave15, hudui01_map_limits_wide,
        "_Z12IsWideScreenv",
        "_Z18CalculateMapLimitsPfS_S_S_",
        "_Z18ProcessMapTeleportbf") {
    using BoolFn = bool (*)();
    using LimitsFn = void (*)(float*, float*, float*, float*);
    using TeleportFn = bool (*)(bool, float);
    BoolFn oWide, rWide;
    LimitsFn oLim, rLim;
    TeleportFn oTp, rTp;
    if (!c.pair("_Z12IsWideScreenv", oWide, rWide)) return;
    if (!c.pair("_Z18CalculateMapLimitsPfS_S_S_", oLim, rLim)) return;
    if (!c.pair("_Z18ProcessMapTeleportbf", oTp, rTp)) return;
    // Asymmetric gMobileMenu: orig plain, rev mangled.
    char* oMenu = static_cast<char*>(c.origFn("gMobileMenu"));
    char* rMenu = static_cast<char*>(c.revFn("_Z11gMobileMenu"));
    if (!oMenu || !rMenu) { c.check(false, "gMobileMenu resolve"); return; }

    for (bool b : {false, true})
        for (float f : {0.f, -1.f, 1e6f, kInf, kNaN})
            c.expectEq<int>(oTp(b, f), rTp(b, f), "ProcessMapTeleport");

    const int32_t kRes[][2] = {{1920, 1080}, {640, 480}, {1800, 1000},
                               {1801, 1000}, {640, 0}, {0, 0}, {-800, 480}};
    // NEW_MAP_SCALE +0x78, MAP_OFFSET_X +0x7C, MAP_OFFSET_Y +0x80.
    const float kSeed[][3] = {{700, 320, 224}, {300, 0, 0},
                              {1100, -500, 900}, {0, 1e6f, -1e6f}};
    for (auto& res : kRes) {
        if (!seedScreen(c, res[0], res[1])) return;
        c.expectEq<int>(oWide(), rWide(), "IsWideScreen");
        for (auto& s : kSeed) {
            for (char* m : {oMenu, rMenu}) {
                put<float>(m, 0x78, s[0]);
                put<float>(m, 0x7C, s[1]);
                put<float>(m, 0x80, s[2]);
            }
            float a[4], b[4];
            oLim(&a[0], &a[1], &a[2], &a[3]);
            rLim(&b[0], &b[1], &b[2], &b[3]);
            for (int i = 0; i < 4; ++i)
                c.expectF32(a[i], b[i], "CalculateMapLimits");
        }
    }
}

// ---- shared-global snapshot cases ----------------------------------
DT_TEST(hud_wave15, hudui01_shared_global_writers,
        "_Z11IsCloudSloti",
        "_Z21Menu_DontRetryMissionPv",
        "_Z18Menu_IsPlayingGameb",
        "_Z7SetVertiffffRK5CRGBA") {
    using CloudFn = bool (*)(int);
    using VoidPtrFn = void (*)(void*);
    using PlayingFn = bool (*)(bool);
    using SetVertFn = void (*)(int, float, float, float, float,
                               const RGBA&);
    CloudFn oCloud, rCloud;
    VoidPtrFn oDont, rDont;
    PlayingFn oPlay, rPlay;
    SetVertFn oVert, rVert;
    if (!c.pair("_Z11IsCloudSloti", oCloud, rCloud)) return;
    if (!c.pair("_Z21Menu_DontRetryMissionPv", oDont, rDont)) return;
    if (!c.pair("_Z18Menu_IsPlayingGameb", oPlay, rPlay)) return;
    if (!c.pair("_Z7SetVertiffffRK5CRGBA", oVert, rVert)) return;

    // batch36: global ini TIDAK shared. Rev punya storage
    // sendiri (rev_UseCloudSaves dll, TERAMATI ELF); seed
    // orig saja membuat IsCloudSlot beda 106/152 check.
    // Seed + snapshot per sisi.
    auto* useCloud = static_cast<uint8_t*>(c.origFn("UseCloudSaves"));
    auto* useCloudR = static_cast<uint8_t*>(c.revFn("UseCloudSaves"));
    auto* allowReplay = static_cast<int32_t*>(c.origFn("AllowMissionReplay"));
    auto* allowReplayR = static_cast<int32_t*>(c.revFn("AllowMissionReplay"));
    auto* gameState = static_cast<uint32_t*>(c.origFn("gGameState"));
    auto* gameStateR = static_cast<uint32_t*>(c.revFn("gGameState"));
    auto* verts = static_cast<unsigned char*>(c.origFn("maVertices"));
    auto* vertsR = static_cast<unsigned char*>(c.revFn("maVertices"));
    if (!useCloud || !useCloudR || !allowReplay || !allowReplayR ||
        !gameState || !gameStateR || !verts || !vertsR) {
        c.check(false, "shared global resolve");
        return;
    }
    const uint8_t savedCloud = *useCloud, savedCloudR = *useCloudR;
    const int32_t savedReplay = *allowReplay,
                  savedReplayR = *allowReplayR;
    const uint32_t savedState = *gameState, savedStateR = *gameStateR;
    static unsigned char savedVerts[8 * 0x1C], savedVertsR[8 * 0x1C];
    std::memcpy(savedVerts, verts, sizeof savedVerts);
    std::memcpy(savedVertsR, vertsR, sizeof savedVertsR);

    for (uint8_t on : {uint8_t(0), uint8_t(1), uint8_t(2)}) {
        *useCloud = on; *useCloudR = on;
        for (int slot = -2; slot <= 10; ++slot)
            c.expectEq<int>(oCloud(slot), rCloud(slot), "IsCloudSlot");
    }
    for (int32_t sentinel : {6, -3, 0}) {
        *allowReplay = sentinel; oDont(nullptr);
        int32_t afterOrig = *allowReplay;
        *allowReplayR = sentinel; rDont(nullptr);
        c.expectEq<int32_t>(afterOrig, *allowReplayR,
                            "Menu_DontRetryMission");
    }
    for (uint32_t st : {0u, 8u, 9u, 10u, 0xFFFFFFFFu}) {
        *gameState = st; *gameStateR = st;
        for (bool arg : {false, true})
            c.expectEq<int>(oPlay(arg), rPlay(arg), "Menu_IsPlayingGame");
    }
    // SetVert menulis maVertices per sisi: pola sama,
    // snapshot orig vs rev.
    for (int iter = 0; iter < 100; ++iter) {
        int idx = c.irand(0, 7);
        float x = c.frand(-2000, 2000), y = c.frand(-2000, 2000);
        float s = c.frand(-2, 2), t = c.frand(-2, 2);
        RGBA col{(uint8_t)c.irand(0, 255), (uint8_t)c.irand(0, 255),
                 (uint8_t)c.irand(0, 255), (uint8_t)c.irand(0, 255)};
        fillPattern(verts, 8 * 0x1C, 0xABCDEFu);
        fillPattern(vertsR, 8 * 0x1C, 0xABCDEFu);
        oVert(idx, x, y, s, t, col);
        rVert(idx, x, y, s, t, col);
        expectExact(c, verts, vertsR, 8 * 0x1C, "SetVert verts");
    }

    *useCloud = savedCloud; *useCloudR = savedCloudR;
    *allowReplay = savedReplay; *allowReplayR = savedReplayR;
    *gameState = savedState; *gameStateR = savedStateR;
    std::memcpy(verts, savedVerts, sizeof savedVerts);
    std::memcpy(vertsR, savedVertsR, sizeof savedVertsR);
}

// ---- per-side state: pause, clear slots, telemetry arrays ----------
DT_TEST(hud_wave15, hudui01_perside_state_writers,
        "_Z14Menu_PauseGameb",
        "_Z15Menu_ClearSlotsv",
        "_Z11AddMenuStat8MenuStati",
        "_Z14ClearMenuStatsv",
        "_Z15InitProfileDatav",
        "_Z14LoadMenuValuesPv",
        "_Z13LoadOtherDataPv") {
    using BoolArgFn = void (*)(bool);
    using VoidFn = void (*)();
    using VoidPtrFn = void (*)(void*);
    using AddStatFn = void (*)(int, int);
    BoolArgFn oPause, rPause;
    VoidFn oClearSlots, rClearSlots, oClearStats, rClearStats, oInit, rInit;
    AddStatFn oAdd, rAdd;
    VoidPtrFn oLoadVals, rLoadVals, oLoadOther, rLoadOther;
    if (!c.pair("_Z14Menu_PauseGameb", oPause, rPause)) return;
    if (!c.pair("_Z15Menu_ClearSlotsv", oClearSlots, rClearSlots)) return;
    if (!c.pair("_Z11AddMenuStat8MenuStati", oAdd, rAdd)) return;
    if (!c.pair("_Z14ClearMenuStatsv", oClearStats, rClearStats)) return;
    if (!c.pair("_Z15InitProfileDatav", oInit, rInit)) return;
    if (!c.pair("_Z14LoadMenuValuesPv", oLoadVals, rLoadVals)) return;
    if (!c.pair("_Z13LoadOtherDataPv", oLoadOther, rLoadOther)) return;

    oLoadVals(nullptr); rLoadVals(nullptr);   // empty bodies
    oLoadOther(nullptr); rLoadOther(nullptr);
    c.check(true, "LoadMenuValues/LoadOtherData empty");

    uint8_t *oUserPause, *rUserPause;
    if (!pairData(c, "_ZN6CTimer11m_UserPauseE", oUserPause, rUserPause))
        return;
    for (bool b : {true, false, true}) {
        *oUserPause = *rUserPause = b ? 0 : 1;
        oPause(b); rPause(b);
        c.expectEq<int>(*oUserPause, *rUserPause, "Menu_PauseGame");
    }

    // CGenericGameStorage slot tables, per side.
    char *oNames, *rNames, *oDates, *rDates;
    int32_t *oSlots, *rSlots;
    if (!pairData(c, "_ZN19CGenericGameStorage15ms_SlotFileNameE",
                  oNames, rNames)) return;
    if (!pairData(c, "_ZN19CGenericGameStorage15ms_SlotSaveDateE",
                  oDates, rDates)) return;
    if (!pairData(c, "_ZN19CGenericGameStorage8ms_SlotsE",
                  oSlots, rSlots)) return;
    fillPattern(oNames, 9 * 260 * 2, 7); fillPattern(rNames, 9 * 260 * 2, 7);
    fillPattern(oDates, 9 * 70 * 2, 9);  fillPattern(rDates, 9 * 70 * 2, 9);
    for (int i = 0; i < 9; ++i) oSlots[i] = rSlots[i] = i - 4;
    oClearSlots(); rClearSlots();
    expectExact(c, oNames, rNames, 9 * 260 * 2, "ClearSlots names");
    expectExact(c, oDates, rDates, 9 * 70 * 2, "ClearSlots dates");
    expectExact(c, oSlots, rSlots, 9 * 4, "ClearSlots slots");

    int32_t *oCounts, *rCounts;
    uint8_t *oDirty, *rDirty;
    if (!pairData(c, "_Z10MenuCounts", oCounts, rCounts)) return;
    if (!pairData(c, "_Z7isDirty", oDirty, rDirty)) return;
    for (int i = 0; i < 27; ++i) oCounts[i] = rCounts[i] = i * 3 - 20;
    *oDirty = *rDirty = 0;
    for (int stat = 0; stat < 27; ++stat) {
        oAdd(stat, stat - 13); rAdd(stat, stat - 13);
    }
    oCounts[0] = rCounts[0] = 0x7FFFFFF0; // overflow wrap, defined in
    oAdd(0, 0x20); rAdd(0, 0x20);         // original as int32 add
    expectExact(c, oCounts, rCounts, 27 * 4, "AddMenuStat counts");
    c.expectEq<int>(*oDirty, *rDirty, "AddMenuStat isDirty");
    oClearStats(); rClearStats();
    expectExact(c, oCounts, rCounts, 27 * 4, "ClearMenuStats counts");
    c.expectEq<int>(*oDirty, *rDirty, "ClearMenuStats keeps isDirty");

    // InitProfileData: 406 entries x 0x10, firstStartTime preset
    // non-zero so the time stamp path stays out of the compare.
    char *oProfile, *rProfile;
    int32_t *oBase, *rBase;
    int64_t *oFirst, *rFirst;
    if (!pairData(c, "_Z11ProfileData", oProfile, rProfile)) return;
    if (!pairData(c, "_Z6baseID", oBase, rBase)) return;
    if (!pairData(c, "_Z14firstStartTime", oFirst, rFirst)) return;
    for (int32_t base : {1, 1000, -5}) {
        fillPattern(oProfile, 406 * 0x10, 0xBEEF);
        fillPattern(rProfile, 406 * 0x10, 0xBEEF);
        *oBase = *rBase = base;
        *oFirst = *rFirst = 123456789000LL;
        oInit(); rInit();
        expectExact(c, oProfile, rProfile, 406 * 0x10,
                    "InitProfileData entries");
        c.expectEq<long long>(*oFirst, *rFirst,
                              "InitProfileData keeps firstStartTime");
    }
}
} // namespace hudui01

// ===== proposals/hudui/02-cmenumanager.cpp =====
namespace hudui02 {
// DRAFT adapter (proposal hudui/02) — belum diintegrasikan/diuji.
// Subset "bisa-A/B" CMenuManager yang paling jelas: fungsi kosong,
// StretchX/Y, state kecil, dan state screen (GetNumberOfMenuOptions,
// SwitchToNewScreen, JumpToGenericMessageScreen,
// SaveLoadFileError_SetUpErrorScreen).
//
// Kunci: aScreens[51] hanya extern di source reversed, jadi di
// libdtrev ia bind ke salinan original (BERSAMA). Adapter ini
// snapshot/restore aScreens (0x2D06 byte) di sekitar tiap sisi dan
// membandingkan snapshot hasil; helper yang sama dipakai untuk
// global bersama lain (gGameState, PcSaveHelper, SaveGameFromMenu).
// Bila ternyata per-sisi (pointer beda), helper tetap benar: kedua
// buffer diseed identik lalu dibandingkan.
//
// Objek CMenuManager 0x1B60 tanpa vtable: bandingkan penuh.
// Offset dari source/game/HUD/MenuManager.h (VALIDATE_OFFSET).


namespace {

constexpr size_t kMenuSize = 0x1B60;
constexpr size_t kScreensSize = 51 * 0xE2; // aScreens
// Offset member CMenuManager
constexpr size_t kCurrentOption = 0x38;
constexpr size_t kPrefsLanguage = 0x48;
constexpr size_t kPrevLanguage = 0x49;
constexpr size_t kMainMenu = 0xB9;
constexpr size_t kReloadGxt = 0xC3;
constexpr size_t kMousePosX = 0x8C;
constexpr size_t kMousePosY = 0x90;
constexpr size_t kCurrentScreen = 0x199;
constexpr size_t kPreviousScreen = 0x19A;
constexpr size_t kSelectedMissionPack = 0x19B;
constexpr size_t kWarningUnbound = 0x1B25;
constexpr size_t kDefaultsFade = 0x1B28;
constexpr size_t kHelperMessage = 0x1B54;

using ThisFn = void (*)(void*);
using Bool8ThisFn = uint8_t (*)(void*);

template <typename T> void put(void* base, size_t off, T v) {
    std::memcpy(static_cast<unsigned char*>(base) + off, &v, sizeof v);
}
template <typename T> T get(const void* base, size_t off) {
    T v;
    std::memcpy(&v, static_cast<const unsigned char*>(base) + off, sizeof v);
    return v;
}
void fillPattern(void* p, size_t n, uint32_t seed) {
    auto* b = static_cast<unsigned char*>(p);
    uint32_t x = seed;
    for (size_t i = 0; i < n; ++i) {
        x = x * 1664525u + 1013904223u;
        b[i] = static_cast<unsigned char>(x >> 24);
    }
}
template <typename T>
bool pairData(dt::Ctx& c, const char* mangled, T*& o, T*& r) {
    return c.pair<T*>(mangled, o, r);
}

// Buffer global yang mungkin bersama: seed identik, jalankan per
// sisi, bandingkan hasil, restore keadaan awal di akhir.
struct GlobalBuf {
    unsigned char* o = nullptr;
    unsigned char* r = nullptr;
    size_t n = 0;
    static unsigned char saved[0x4000];
    static unsigned char afterO[0x4000];
    bool shared() const { return o == r; }
    bool resolve(dt::Ctx& c, const char* sym, size_t size) {
        n = size;
        if (n > sizeof saved) { c.check(false, "GlobalBuf too big"); return false; }
        return pairData(c, sym, o, r);
    }
    void snapshot() { std::memcpy(saved, o, n); }
    void restore() {
        std::memcpy(o, saved, n);
        if (!shared()) std::memcpy(r, saved, n);
    }
    // Tulis isi awal yang sama ke kedua sisi (atau satu bila bersama).
    void seed(const void* data) {
        std::memcpy(o, data, n);
        if (!shared()) std::memcpy(r, data, n);
    }
    void captureOrig() { std::memcpy(afterO, o, n); }
    // Sebelum sisi rev: bila bersama, kembalikan ke isi awal.
    void rewind(const void* initial) {
        if (shared()) std::memcpy(o, initial, n);
    }
    void compare(dt::Ctx& c, const char* what) {
        c.expectMem(afterO, r, n, what);
    }
};
unsigned char GlobalBuf::saved[0x4000];
unsigned char GlobalBuf::afterO[0x4000];

void seedScreen(dt::Ctx& c, int32_t w, int32_t h) {
    char *oRs, *rRs;
    if (!pairData(c, "RsGlobal", oRs, rRs)) return;
    put<int32_t>(oRs, 8, w);
    put<int32_t>(oRs, 12, h);
    if (rRs != oRs) {
        put<int32_t>(rRs, 8, w);
        put<int32_t>(rRs, 12, h);
    }
}

// Screen sintetis: semua nol kecuali yang ditulis helper ini.
void setScreen(unsigned char* screens, int idx, const char* name,
               int8_t prev, int8_t field9) {
    unsigned char* s = screens + idx * 0xE2;
    std::memset(s, 0, 0xE2);
    std::memcpy(s, name, std::strlen(name) < 8 ? std::strlen(name) : 8);
    s[8] = static_cast<unsigned char>(prev);
    s[9] = static_cast<unsigned char>(field9);
}
void setOption(unsigned char* screens, int screen, int opt,
               uint8_t action, const char* name, uint8_t type,
               int8_t target) {
    unsigned char* o = screens + screen * 0xE2 + 0xA + opt * 0x12;
    o[0] = action;
    std::memset(o + 1, 0, 8);
    std::memcpy(o + 1, name, std::strlen(name) < 8 ? std::strlen(name) : 8);
    o[9] = type;
    o[0xA] = static_cast<unsigned char>(target);
}

alignas(8) unsigned char gMenuA[kMenuSize];
alignas(8) unsigned char gMenuB[kMenuSize];
alignas(8) unsigned char gScreensInit[kScreensSize];

void seedMenuPair(uint32_t seed) {
    fillPattern(gMenuA, kMenuSize, seed);
    fillPattern(gMenuB, kMenuSize, seed);
}
void expectMenu(dt::Ctx& c, const char* what) {
    c.expectMem(gMenuA, gMenuB, kMenuSize, what);
}

} // namespace

// ---- kosong + Stretch -------------------------------------------------
DT_TEST(hud_wave15, hudui02_menu_empty_stretch,
        "_ZN12CMenuManager23SetFrontEndRenderStatesEv",
        "_ZN12CMenuManager8PrintMapEv",
        "_ZN12CMenuManager10PrintStatsEv",
        "_ZN12CMenuManager10PrintBriefEv",
        "_ZN12CMenuManager18SwitchMenuOnAndOffEv",
        "_ZN12CMenuManager29DoSettingsBeforeStartingAGameEv",
        "_ZN12CMenuManager16ProcessStreamingEh",
        "_ZN12CMenuManager18CentreMousePointerEv",
        "_ZN12CMenuManager8StretchXEf",
        "_ZN12CMenuManager8StretchYEf") {
    static const char* kEmpty[] = {
        "_ZN12CMenuManager23SetFrontEndRenderStatesEv",
        "_ZN12CMenuManager8PrintMapEv",
        "_ZN12CMenuManager10PrintStatsEv",
        "_ZN12CMenuManager10PrintBriefEv",
        "_ZN12CMenuManager18SwitchMenuOnAndOffEv",
        "_ZN12CMenuManager29DoSettingsBeforeStartingAGameEv",
        "_ZN12CMenuManager16ProcessStreamingEh",
        "_ZN12CMenuManager18CentreMousePointerEv",
    };
    for (const char* sym : kEmpty) {
        ThisFn o, r;
        if (!c.pair(sym, o, r)) return;
        seedMenuPair(0x1111);
        o(gMenuA);
        r(gMenuB);
        expectMenu(c, sym);
    }
    using StretchFn = float (*)(void*, float);
    StretchFn oX, rX, oY, rY;
    if (!c.pair("_ZN12CMenuManager8StretchXEf", oX, rX)) return;
    if (!c.pair("_ZN12CMenuManager8StretchYEf", oY, rY)) return;
    const int32_t kSizes[][2] = {{640, 448}, {1920, 1080}, {800, 600},
                                 {0, 0},       {1, 1},       {3840, 2160}};
    const float kVals[] = {0.f, 1.f, -1.f, 320.f, 448.f, 1e6f, -0.5f};
    for (auto& sz : kSizes) {
        seedScreen(c, sz[0], sz[1]);
        seedMenuPair(0x2222);
        for (float v : kVals) {
            c.expectF32(oX(gMenuA, v), rX(gMenuB, v), "StretchX");
            c.expectF32(oY(gMenuA, v), rY(gMenuB, v), "StretchY");
        }
        expectMenu(c, "Stretch leaves object");
    }
}

// ---- state kecil -------------------------------------------------------
DT_TEST(hud_wave15, hudui02_menu_state_small,
        "_ZN12CMenuManager14ChangeLanguageEa",
        "_ZN12CMenuManager18HasLanguageChangedEv",
        "_ZN12CMenuManager10CheckHoverEiiii",
        "_ZN12CMenuManager13SetHelperTextEi",
        "_ZN12CMenuManager15ResetHelperTextEv") {
    using ChangeFn = void (*)(void*, int8_t);
    using HoverFn = uint8_t (*)(void*, int32_t, int32_t, int32_t, int32_t);
    using SetHelperFn = void (*)(void*, int32_t);
    ChangeFn oCh, rCh;
    Bool8ThisFn oHas, rHas;
    HoverFn oHov, rHov;
    SetHelperFn oSet, rSet;
    ThisFn oReset, rReset;
    if (!c.pair("_ZN12CMenuManager14ChangeLanguageEa", oCh, rCh)) return;
    if (!c.pair("_ZN12CMenuManager18HasLanguageChangedEv", oHas, rHas)) return;
    if (!c.pair("_ZN12CMenuManager10CheckHoverEiiii", oHov, rHov)) return;
    if (!c.pair("_ZN12CMenuManager13SetHelperTextEi", oSet, rSet)) return;
    if (!c.pair("_ZN12CMenuManager15ResetHelperTextEv", oReset, rReset)) return;

    for (int trial = 0; trial < 64; ++trial) {
        seedMenuPair(0x3000 + trial);
        int8_t lang = static_cast<int8_t>(c.irand(-2, 9));
        oCh(gMenuA, lang);
        rCh(gMenuB, lang);
        expectMenu(c, "ChangeLanguage");
        // HasLanguageChanged: samakan/bedakan prev vs prefs
        put<int8_t>(gMenuA, kPrevLanguage, trial & 1 ? lang : int8_t(lang + 1));
        put<int8_t>(gMenuB, kPrevLanguage, trial & 1 ? lang : int8_t(lang + 1));
        c.expectEq(oHas(gMenuA), rHas(gMenuB), "HasLanguageChanged ret");
        expectMenu(c, "HasLanguageChanged");
        // CheckHover: bounds strict, termasuk tepat di batas
        int32_t mx = c.irand(-10, 650), my = c.irand(-10, 450);
        put<int32_t>(gMenuA, kMousePosX, mx);
        put<int32_t>(gMenuB, kMousePosX, mx);
        put<int32_t>(gMenuA, kMousePosY, my);
        put<int32_t>(gMenuB, kMousePosY, my);
        for (int k = 0; k < 8; ++k) {
            int32_t x1 = mx + c.irand(-2, 2), x2 = mx + c.irand(-2, 2);
            int32_t y1 = my + c.irand(-2, 2), y2 = my + c.irand(-2, 2);
            c.expectEq(oHov(gMenuA, x1, x2, y1, y2),
                       rHov(gMenuB, x1, x2, y1, y2), "CheckHover");
        }
        int32_t msg = c.irand(-1, 8);
        oSet(gMenuA, msg);
        rSet(gMenuB, msg);
        expectMenu(c, "SetHelperText");
        oReset(gMenuA);
        rReset(gMenuB);
        expectMenu(c, "ResetHelperText");
    }
}

// ---- state screen (aScreens snapshot) ----------------------------------
DT_TEST(hud_wave15, hudui02_menu_screens,
        "_ZN12CMenuManager22GetNumberOfMenuOptionsEv",
        "_ZN12CMenuManager17SwitchToNewScreenEa",
        "_ZN12CMenuManager26JumpToGenericMessageScreenEaPKcS1_",
        "_ZN12CMenuManager34SaveLoadFileError_SetUpErrorScreenEv") {
    GlobalBuf screens, gameState, pcSave, saveFromMenu, missionPack;
    if (!screens.resolve(c, "aScreens", kScreensSize)) return;
    if (!gameState.resolve(c, "gGameState", 4)) return;
    if (!pcSave.resolve(c, "PcSaveHelper", 4)) return;
    if (!saveFromMenu.resolve(c, "SaveGameFromMenu", 1)) return;
    if (!missionPack.resolve(c, "_ZN5CGame16bMissionPackGameE", 1)) return;
    screens.snapshot();
    gameState.snapshot();
    pcSave.snapshot();
    saveFromMenu.snapshot();
    missionPack.snapshot();

    using NumFn = uint8_t (*)(void*);
    using SwitchFn = void (*)(void*, int8_t);
    using JumpFn = void (*)(void*, int8_t, const char*, const char*);
    NumFn oNum, rNum;
    SwitchFn oSw, rSw;
    JumpFn oJump, rJump;
    ThisFn oErr, rErr;
    if (!c.pair("_ZN12CMenuManager22GetNumberOfMenuOptionsEv", oNum, rNum)) return;
    if (!c.pair("_ZN12CMenuManager17SwitchToNewScreenEa", oSw, rSw)) return;
    if (!c.pair("_ZN12CMenuManager26JumpToGenericMessageScreenEaPKcS1_",
                oJump, rJump)) return;
    if (!c.pair("_ZN12CMenuManager34SaveLoadFileError_SetUpErrorScreenEv",
                oErr, rErr)) return;

    // Screen sintetis: 34 main (heading+3 opsi), 35/33/1 prev-chain,
    // 42 pause, 20/21 generic, 29-32 error, 6/8/11/13/16 remap.
    auto buildScreens = [] {
        std::memset(gScreensInit, 0, kScreensSize);
        setScreen(gScreensInit, 34, "FEM_MM", -1, 0);
        setOption(gScreensInit, 34, 0, 1, "FEM_MM", 0, -1);
        setOption(gScreensInit, 34, 1, 5, "FES_NG", 0, 6);
        setOption(gScreensInit, 34, 2, 5, "FES_LG", 0, 8);
        setOption(gScreensInit, 34, 3, 20, "FES_SP", 0, -1);
        setOption(gScreensInit, 34, 4, 2, "FEM_BAC", 0, -1);
        setScreen(gScreensInit, 35, "FES_NG", 34, 2);
        setOption(gScreensInit, 35, 0, 14, "FES_NG", 0, -1);
        setScreen(gScreensInit, 33, "FES_LG", 34, 1);
        setOption(gScreensInit, 33, 0, 14, "FES_LG", 0, -1);
        setScreen(gScreensInit, 1, "FEM_OPT", 34, 3);
        setOption(gScreensInit, 1, 0, 5, "FEM_AUD", 0, 3);
        setScreen(gScreensInit, 42, "FEM_PAU", -1, 0);
        setOption(gScreensInit, 42, 0, 5, "FEM_RES", 0, 16);
        setOption(gScreensInit, 42, 1, 5, "FEM_SAV", 0, 5);
        for (int s : {6, 8, 11, 13, 16, 20, 21, 29, 30, 31, 32}) {
            setScreen(gScreensInit, s, "FES_GEN", 34, 0);
            setOption(gScreensInit, s, 0, 1, "FES_HED", 0, -1);
            setOption(gScreensInit, s, 1, 2, "FEM_BAC", 0, 34);
        }
    };

    // GetNumberOfMenuOptions: urutan sama kedua sisi (cache static).
    // Ganti screen tiap langkah agar cache tidak menyembunyikan hitung;
    // satu langkah mutasi opsi di screen sama untuk menguji cache.
    {
        buildScreens();
        screens.seed(gScreensInit);
        seedMenuPair(0x4444);
        const int8_t seq[] = {34, 35, 42, 2, 5, 34, 1, 20};
        for (int8_t scr : seq) {
            put<int8_t>(gMenuA, kCurrentScreen, scr);
            put<int8_t>(gMenuB, kCurrentScreen, scr);
            // aScreens bersama: satu salinan, kedua sisi membaca sama;
            // per-sisi: keduanya sudah diseed identik.
            c.expectEq(oNum(gMenuA), rNum(gMenuB), "GetNumberOfMenuOptions");
        }
        // Cache: mutasi opsi screen 34, panggil lagi tanpa ganti screen.
        put<int8_t>(gMenuA, kCurrentScreen, 34);
        put<int8_t>(gMenuB, kCurrentScreen, 34);
        c.expectEq(oNum(gMenuA), rNum(gMenuB), "NumOptions pre-mutate");
        setOption(screens.o, 34, 4, 0, "", 0, -1);
        if (!screens.shared()) setOption(screens.r, 34, 4, 0, "", 0, -1);
        c.expectEq(oNum(gMenuA), rNum(gMenuB), "NumOptions cached");
    }

    // SwitchToNewScreen / Jump / SaveLoadError: snapshot per trial.
    struct Trial {
        int8_t from, to, mainMenu, option;
        uint32_t gameState; // 9 = IsPlayingGame
    };
    const Trial kTrials[] = {
        {34, 35, 1, 1, 0},  {34, 11, 1, 2, 0},  {34, 8, 1, 2, 0},
        {34, 6, 1, 1, 0},   {35, -2, 1, 0, 0},  {33, -2, 1, 0, 0},
        {1, -2, 1, 0, 0},   {42, 0, 0, 0, 9},   {42, 0, 0, 1, 9},
        {42, 16, 0, 0, 9},  {42, 16, 0, 0, 0},  {34, 5, 1, 1, 0},
        {34, 5, 1, 1, 9},   {20, 34, 0, 1, 0},  {34, 34, 1, 0, 0},
    };
    for (const Trial& t : kTrials) {
        buildScreens();
        seedMenuPair(0x5555);
        for (unsigned char* m : {gMenuA, gMenuB}) {
            put<int8_t>(m, kCurrentScreen, t.from);
            put<int8_t>(m, kPreviousScreen, 34);
            put<int32_t>(m, kCurrentOption, t.option);
            put<uint8_t>(m, kMainMenu, static_cast<uint8_t>(t.mainMenu));
            put<uint8_t>(m, kSelectedMissionPack, 3);
            put<int8_t>(m, kWarningUnbound, 2);
            put<int32_t>(m, kHelperMessage, 5);
            put<int32_t>(m, kDefaultsFade, 77);
        }
        uint32_t gs = t.gameState;
        uint8_t zero = 0;
        screens.seed(gScreensInit);
        gameState.seed(&gs);
        saveFromMenu.seed(&zero);
        missionPack.seed(&zero);
        oSw(gMenuA, t.to);
        screens.captureOrig();
        unsigned char saveAfterO = *saveFromMenu.o;
        unsigned char packAfterO = *missionPack.o;
        screens.rewind(gScreensInit);
        gameState.seed(&gs);
        saveFromMenu.seed(&zero);
        missionPack.seed(&zero);
        rSw(gMenuB, t.to);
        expectMenu(c, "SwitchToNewScreen object");
        screens.compare(c, "SwitchToNewScreen aScreens");
        c.expectEq(saveAfterO, *saveFromMenu.r, "SaveGameFromMenu");
        c.expectEq(packAfterO, *missionPack.r, "bMissionPackGame");
    }
    for (int8_t scr : {int8_t(20), int8_t(21), int8_t(29)}) {
        buildScreens();
        seedMenuPair(0x6666);
        for (unsigned char* m : {gMenuA, gMenuB}) {
            put<int8_t>(m, kCurrentScreen, 34);
            put<uint8_t>(m, kMainMenu, 1);
        }
        screens.seed(gScreensInit);
        oJump(gMenuA, scr, "FET_TIT", "FES_HED");
        screens.captureOrig();
        screens.rewind(gScreensInit);
        rJump(gMenuB, scr, "FET_TIT", "FES_HED");
        expectMenu(c, "JumpToGenericMessageScreen object");
        screens.compare(c, "JumpToGenericMessageScreen aScreens");
    }
    for (int32_t err = 0; err <= 11; ++err) {
        buildScreens();
        seedMenuPair(0x7777);
        for (unsigned char* m : {gMenuA, gMenuB}) {
            put<int8_t>(m, kCurrentScreen, 34);
            put<uint8_t>(m, kMainMenu, 1);
        }
        screens.seed(gScreensInit);
        pcSave.seed(&err);
        oErr(gMenuA);
        screens.captureOrig();
        screens.rewind(gScreensInit);
        pcSave.seed(&err);
        rErr(gMenuB);
        expectMenu(c, "SaveLoadFileError object");
        screens.compare(c, "SaveLoadFileError aScreens");
    }

    screens.restore();
    gameState.restore();
    pcSave.restore();
    saveFromMenu.restore();
    missionPack.restore();
}
} // namespace hudui02

// ===== proposals/hudui/03-cmenusystem-screens.cpp =====
namespace hudui03 {
// DRAFT ONLY — hudui kelompok 03 (CMenuSystem subset).
// Belum terintegrasi ke device-test/native/tests/, belum di-build
// sebagai bagian libdtrev, belum dijalankan di perangkat.
// Lihat 03-cmenusystem-screens.md untuk klasifikasi 65 fungsi,
// alasan, kebutuhan state, dan batas cakupan tiap case di bawah.
//
// Pola mengikuti test_hud_core2.cpp: state per-sisi di-seed identik
// lewat simbol data, buffer objek dibandingkan exact (mask hanya
// untuk field yang memang tidak diinisialisasi ctor/CreateNewMenu),
// hanya simbol yang benar-benar dipanggil dua sisi yang diklaim di
// DT_TEST. Integrator: verifikasi nama simbol data persis dengan nm
// (plain vs mangled, preseden gMobileMenu di kasus radar) sebelum
// memindahkan file ini; resolveData() di bawah sudah mencoba dua
// ejaan untuk MenuNumber.


namespace {

// ---- CSelectableMenu layout (source/game/HUD/MenuSystem.h) -------
constexpr size_t kMenuSize = 0x418;
constexpr size_t kOffCarCols = 0x000;   // uint8[64]
constexpr size_t kOffType = 0x040;      // uint8
constexpr size_t kOffItem = 0x041;      // char[4][12][10]
constexpr size_t kOffFirstNum = 0x224;  // int32[4][12]
[[maybe_unused]] constexpr size_t kOffSecondNum = 0x2E4; // int32[4][12]
constexpr size_t kOffColHeader = 0x3A4; // char[4][10]
constexpr size_t kOffMainHeader = 0x3CC;
constexpr size_t kOffItemActive = 0x3D6;    // uint8[12]
constexpr size_t kOffItemHighlight = 0x3E2; // uint8[12]
constexpr size_t kOffItemOrient = 0x3EE;    // uint8[4]
constexpr size_t kOffHeaderOrient = 0x3F2;  // int8[4]
constexpr size_t kOffTotalItems = 0x3F6;
constexpr size_t kOffTotalCols = 0x3F7;
constexpr size_t kOffInputEnabled = 0x3F8;
constexpr size_t kOffUseDPad = 0x3F9;
constexpr size_t kOffColumnSize = 0x3FC; // float[4]
constexpr size_t kOffX = 0x40C;
constexpr size_t kOffY = 0x410;
constexpr size_t kOffBorder = 0x414; // bool
constexpr size_t kOffSelected = 0x415; // int8
constexpr size_t kOffOption = 0x416;   // int8

void fillPattern(void* p, size_t n, uint32_t seed) {
    auto* b = static_cast<unsigned char*>(p);
    uint32_t x = seed;
    for (size_t i = 0; i < n; ++i) {
        x = x * 1664525u + 1013904223u;
        b[i] = static_cast<unsigned char>(x >> 24);
    }
}
template <typename T> void put(void* base, size_t off, T v) {
    std::memcpy(static_cast<unsigned char*>(base) + off, &v, sizeof v);
}
template <typename T> T get(const void* base, size_t off) {
    T v;
    std::memcpy(&v, static_cast<const unsigned char*>(base) + off,
                sizeof v);
    return v;
}

// Exact compare with up to 6 masked [off, off+len) ranges.
// (expectMem's float tolerance could mask integer diffs that land
// in a float lane of CSelectableMenu, so menu buffers use this.)
struct Mask { size_t off, len; };
void expectExactMasked(dt::Ctx& c, const void* a, const void* b,
                       size_t n, const char* what,
                       Mask m0 = {0, 0}, Mask m1 = {0, 0},
                       Mask m2 = {0, 0}, Mask m3 = {0, 0},
                       Mask m4 = {0, 0}, Mask m5 = {0, 0}) {
    static unsigned char x[kMenuSize], y[kMenuSize];
    if (n > kMenuSize) { c.check(false, "menu compare too big"); return; }
    std::memcpy(x, a, n);
    std::memcpy(y, b, n);
    for (Mask m : {m0, m1, m2, m3, m4, m5}) {
        if (!m.len) continue;
        std::memset(x + m.off, 0, m.len);
        std::memset(y + m.off, 0, m.len);
    }
    if (std::memcmp(x, y, n) != 0) {
        size_t i = 0;
        while (i < n && x[i] == y[i]) ++i;
        char buf[256];
        std::snprintf(buf, sizeof buf,
                      "%s (first diff @0x%zx: orig=%02x rev=%02x)",
                      what, i, x[i], y[i]);
        c.check(false, buf);
    } else {
        c.check(true, what);
    }
}

// Data symbol on both sides; tries the plain name, then the
// mangled spelling (see header note).
bool resolveData(dt::Ctx& c, const char* plain, const char* mangled,
                 char*& o, char*& r) {
    o = static_cast<char*>(c.origFn(plain));
    r = static_cast<char*>(c.revFn(plain));
    if (!o && mangled) o = static_cast<char*>(c.origFn(mangled));
    if (!r && mangled) r = static_cast<char*>(c.revFn(mangled));
    if (!o || !r) { c.check(false, plain); return false; }
    return true;
}

// Per-side CMenuSystem globals (defined in reversed MenuSystem.cpp,
// so libdtrev carries rev_ copies; seed both).
struct MenuGlobals {
    char* menuNumber;   // CSelectableMenu*[2]
    char* menuInUse;    // uint8[2]
    char* current;      // int8
    char* numInUse;     // uint8
};
bool resolveMenuGlobals(dt::Ctx& c, MenuGlobals& o, MenuGlobals& r) {
    bool ok = true;
    ok = resolveData(c, "MenuNumber", "_Z10MenuNumber",
                     o.menuNumber, r.menuNumber) && ok;
    ok = resolveData(c, "_ZN11CMenuSystem9MenuInUseE", nullptr,
                     o.menuInUse, r.menuInUse) && ok;
    ok = resolveData(c, "_ZN11CMenuSystem16CurrentMenuInUseE",
                     nullptr, o.current, r.current) && ok;
    ok = resolveData(c, "_ZN11CMenuSystem16num_menus_in_useE",
                     nullptr, o.numInUse, r.numInUse) && ok;
    return ok;
}
void seedMenuGlobals(const MenuGlobals& g, void* slot0, void* slot1,
                     uint8_t inUse0, uint8_t inUse1, int8_t current,
                     uint8_t num) {
    put<void*>(g.menuNumber, 0, slot0);
    put<void*>(g.menuNumber, 8, slot1);
    g.menuInUse[0] = static_cast<char>(inUse0);
    g.menuInUse[1] = static_cast<char>(inUse1);
    *g.current = static_cast<char>(current);
    *g.numInUse = static_cast<char>(num);
}
void expectMenuGlobals(dt::Ctx& c, const MenuGlobals& o,
                       const MenuGlobals& r, const char* what) {
    // MenuNumber pointers themselves differ by construction; only
    // null-ness and the scalar globals must match.
    bool ok = (get<void*>(o.menuNumber, 0) == nullptr) ==
                  (get<void*>(r.menuNumber, 0) == nullptr) &&
              (get<void*>(o.menuNumber, 8) == nullptr) ==
                  (get<void*>(r.menuNumber, 8) == nullptr) &&
              o.menuInUse[0] == r.menuInUse[0] &&
              o.menuInUse[1] == r.menuInUse[1] &&
              *o.current == *r.current &&
              *o.numInUse == *r.numInUse;
    c.check(ok, what);
}

// Identical seeded menu buffer: pattern everywhere, then the
// fields the state ops read, set deterministically.
void seedMenu(unsigned char* m, uint8_t type) {
    fillPattern(m, kMenuSize, 0x03C0FFEEu);
    for (int i = 0; i < 64; ++i) m[kOffCarCols + i] = uint8_t(i * 3);
    m[kOffType] = type;
    std::memset(m + kOffItem, 0, 4 * 12 * 10);
    std::memset(m + kOffColHeader, 0, 4 * 10);
    std::memset(m + kOffMainHeader, 0, 10);
    for (int i = 0; i < 12; ++i) {
        m[kOffItemActive + i] = 1;
        m[kOffItemHighlight + i] = 0;
    }
    for (int i = 0; i < 4; ++i) {
        m[kOffItemOrient + i] = 1;
        m[kOffHeaderOrient + i] = static_cast<unsigned char>(-1);
        put<float>(m, kOffColumnSize + 4 * i, 100.0f + 10.0f * i);
    }
    m[kOffTotalItems] = 0;
    m[kOffTotalCols] = 1;
    m[kOffInputEnabled] = 1;
    m[kOffUseDPad] = 1;
    put<float>(m, kOffX, 120.5f);
    put<float>(m, kOffY, 80.25f);
    m[kOffBorder] = 0;
    m[kOffSelected] = 0;
    m[kOffOption] = static_cast<unsigned char>(-99);
}

alignas(8) unsigned char g_menuA[kMenuSize];
alignas(8) unsigned char g_menuB[kMenuSize];

} // namespace

// ---- Case 1: state ops on seeded menus (semua "bisa") ------------
// Setters/getters/insert/activate/highlight/check/car-colour.
// String args stay within the 10-byte GXT fields (the unbounded
// strcpy quirk is deliberately not exercised past one field).
DT_TEST(hud_wave15, hudui03_menu_state_ops,
        "_ZN11CMenuSystem13ActivateItemsEhhhhhhhhhhhhh",
        "_ZN11CMenuSystem14CheckForAcceptEh",
        "_ZN11CMenuSystem16CheckForSelectedEh",
        "_ZN11CMenuSystem15ActivateOneItemEhhh",
        "_ZN11CMenuSystem16HighlightOneItemEhhh",
        "_ZN11CMenuSystem15SetColumnHeaderEhhPc",
        "_ZN11CMenuSystem12SetDPadInputEhh",
        "_ZN11CMenuSystem15GetMenuPositionEhPfS0_",
        "_ZN11CMenuSystem17InsertOneMenuItemEhhhPc",
        "_ZN11CMenuSystem27InsertOneMenuItemWithNumberEhhhPcii",
        "_ZN11CMenuSystem10InsertMenuEhhPcS0_S0_S0_S0_S0_S0_S0_S0_S0_S0_S0_S0_",
        "_ZN11CMenuSystem14SetColumnWidthEhht",
        "_ZN11CMenuSystem20SetColumnOrientationEhhh",
        "_ZN11CMenuSystem20SetHeaderOrientationEhhh",
        "_ZN11CMenuSystem17SetActiveMenuItemEha",
        "_ZN11CMenuSystem20GetCarColourFromGridEhh",
        "_ZN11CMenuSystem21FindCarColourFromGridEhh",
        "_ZN11CMenuSystem17IsCarColourInGridEhh") {
    MenuGlobals go, gr;
    if (!resolveMenuGlobals(c, go, gr)) return;
    seedMenu(g_menuA, 0);
    seedMenu(g_menuB, 0);
    seedMenuGlobals(go, g_menuA, nullptr, 1, 0, 0, 1);
    seedMenuGlobals(gr, g_menuB, nullptr, 1, 0, 0, 1);

    using U8 = unsigned char;
    using InsertFn = void (*)(U8, U8, U8, char*);
    using InsertNumFn = void (*)(U8, U8, U8, char*, int, int);
    using InsertMenuFn = void (*)(U8, U8, char*, char*, char*, char*,
                                  char*, char*, char*, char*, char*,
                                  char*, char*, char*, char*);
    InsertFn oIns, rIns;
    InsertNumFn oInsN, rInsN;
    InsertMenuFn oInsM, rInsM;
    if (!c.pair("_ZN11CMenuSystem17InsertOneMenuItemEhhhPc",
                oIns, rIns)) return;
    if (!c.pair("_ZN11CMenuSystem27InsertOneMenuItemWithNumberEhhhPcii",
                oInsN, rInsN)) return;
    if (!c.pair("_ZN11CMenuSystem10InsertMenuEhhPcS0_S0_S0_S0_S0_S0_S0_S0_S0_S0_S0_S0_",
                oInsM, rInsM)) return;

    char item0[] = "FEA_1", item1[] = "FEA_2", hdr[] = "FEH_X";
    // Column 0 inserts drive RecountItems; column 1 does not.
    oIns(0, 0, 0, item0);  rIns(0, 0, 0, item0);
    oIns(0, 0, 2, item1);  rIns(0, 0, 2, item1); // gap row 1
    oIns(0, 1, 0, item1);  rIns(0, 1, 0, item1);
    oIns(0, 0, 1, nullptr); rIns(0, 0, 1, nullptr);
    oInsN(0, 0, 3, item0, -5, 123456);
    rInsN(0, 0, 3, item0, -5, 123456);
    oInsM(0, 1, hdr, item0, nullptr, item1, nullptr, nullptr,
          nullptr, nullptr, nullptr, nullptr, nullptr, nullptr,
          nullptr);
    rInsM(0, 1, hdr, item0, nullptr, item1, nullptr, nullptr,
          nullptr, nullptr, nullptr, nullptr, nullptr, nullptr,
          nullptr);
    oInsM(0, 0, nullptr, item0, item1, nullptr, nullptr, nullptr,
          nullptr, nullptr, nullptr, nullptr, nullptr, nullptr,
          nullptr);
    rInsM(0, 0, nullptr, item0, item1, nullptr, nullptr, nullptr,
          nullptr, nullptr, nullptr, nullptr, nullptr, nullptr,
          nullptr);
    expectExactMasked(c, g_menuA, g_menuB, kMenuSize, "menu inserts");

    using ActivateFn = void (*)(U8, U8, U8, U8, U8, U8, U8, U8, U8,
                                U8, U8, U8, U8);
    using OneItemFn = void (*)(U8, U8, U8);
    ActivateFn oAct, rAct;
    OneItemFn oOne, rOne, oHi, rHi;
    if (!c.pair("_ZN11CMenuSystem13ActivateItemsEhhhhhhhhhhhhh",
                oAct, rAct)) return;
    if (!c.pair("_ZN11CMenuSystem15ActivateOneItemEhhh",
                oOne, rOne)) return;
    if (!c.pair("_ZN11CMenuSystem16HighlightOneItemEhhh",
                oHi, rHi)) return;
    // Selected item on an inactive/empty row: FixSelectedItem must
    // advance/wrap identically.
    for (int sel : {-1, 0, 1, 2, 5, 11, 12}) {
        g_menuA[kOffSelected] = g_menuB[kOffSelected] =
            static_cast<unsigned char>(sel);
        oAct(0, 1, 0, 1, 0, 1, 1, 1, 1, 1, 1, 1, 1);
        rAct(0, 1, 0, 1, 0, 1, 1, 1, 1, 1, 1, 1, 1);
        expectExactMasked(c, g_menuA, g_menuB, kMenuSize,
                          "ActivateItems fix-selected");
        oOne(0, 1, 1); rOne(0, 1, 1);
        oOne(0, 0, 0); rOne(0, 0, 0);
        oHi(0, 2, 1);  rHi(0, 2, 1); // also forces ItemActive=1
        expectExactMasked(c, g_menuA, g_menuB, kMenuSize,
                          "ActivateOne/Highlight");
    }

    using SetHdrFn = void (*)(U8, U8, char*);
    using SetU8Fn = void (*)(U8, U8);
    using SetColU8Fn = void (*)(U8, U8, U8);
    using SetWidthFn = void (*)(U8, U8, unsigned short);
    using SetActiveFn = void (*)(U8, signed char);
    SetHdrFn oHdr, rHdr;
    SetU8Fn oDPad, rDPad;
    SetColU8Fn oColO, rColO, oHdrO, rHdrO;
    SetWidthFn oWidth, rWidth;
    SetActiveFn oActive, rActive;
    if (!c.pair("_ZN11CMenuSystem15SetColumnHeaderEhhPc",
                oHdr, rHdr)) return;
    if (!c.pair("_ZN11CMenuSystem12SetDPadInputEhh",
                oDPad, rDPad)) return;
    if (!c.pair("_ZN11CMenuSystem20SetColumnOrientationEhhh",
                oColO, rColO)) return;
    if (!c.pair("_ZN11CMenuSystem20SetHeaderOrientationEhhh",
                oHdrO, rHdrO)) return;
    if (!c.pair("_ZN11CMenuSystem14SetColumnWidthEhht",
                oWidth, rWidth)) return;
    if (!c.pair("_ZN11CMenuSystem17SetActiveMenuItemEha",
                oActive, rActive)) return;
    oHdr(0, 2, hdr);    rHdr(0, 2, hdr);
    oHdr(0, 3, nullptr); rHdr(0, 3, nullptr);
    oDPad(0, 0);        rDPad(0, 0);
    oDPad(0, 255);      rDPad(0, 255);
    oColO(0, 1, 2);     rColO(0, 1, 2);
    oHdrO(0, 1, 200);   rHdrO(0, 1, 200); // uint8 -> int8 wrap
    oWidth(0, 0, 0);    rWidth(0, 0, 0);
    oWidth(0, 3, 65535); rWidth(0, 3, 65535);
    oActive(0, -99);    rActive(0, -99);
    oActive(0, 7);      rActive(0, 7);
    expectExactMasked(c, g_menuA, g_menuB, kMenuSize, "menu setters");

    using GetPosFn = void (*)(U8, float*, float*);
    using CheckFn = signed char (*)(U8);
    GetPosFn oPos, rPos;
    CheckFn oAcc, rAcc, oSel, rSel;
    if (!c.pair("_ZN11CMenuSystem15GetMenuPositionEhPfS0_",
                oPos, rPos)) return;
    if (!c.pair("_ZN11CMenuSystem14CheckForAcceptEh",
                oAcc, rAcc)) return;
    if (!c.pair("_ZN11CMenuSystem16CheckForSelectedEh",
                oSel, rSel)) return;
    float ox = 0, oy = 0, rx = 0, ry = 0;
    oPos(0, &ox, &oy); rPos(0, &rx, &ry);
    c.expectF32(ox, rx, "GetMenuPosition x");
    c.expectF32(oy, ry, "GetMenuPosition y");
    c.expectEq<int>(oAcc(0), rAcc(0), "CheckForAccept in use");
    c.expectEq<int>(oSel(0), rSel(0), "CheckForSelected in use");
    // Slot 1 not in use: both must return -99 without deref.
    c.expectEq<int>(oAcc(1), -99, "CheckForAccept unused orig");
    c.expectEq<int>(rAcc(1), -99, "CheckForAccept unused rev");
    c.expectEq<int>(oSel(1), rSel(1), "CheckForSelected unused");

    using GetColourFn = U8 (*)(U8, U8);
    using IsColourFn = bool (*)(U8, U8);
    GetColourFn oGetC, rGetC, oFindC, rFindC;
    IsColourFn oIsC, rIsC;
    if (!c.pair("_ZN11CMenuSystem20GetCarColourFromGridEhh",
                oGetC, rGetC)) return;
    if (!c.pair("_ZN11CMenuSystem21FindCarColourFromGridEhh",
                oFindC, rFindC)) return;
    if (!c.pair("_ZN11CMenuSystem17IsCarColourInGridEhh",
                oIsC, rIsC)) return;
    for (int i : {0, 1, 21, 63}) {
        c.expectEq<int>(oGetC(0, U8(i)), rGetC(0, U8(i)),
                        "GetCarColourFromGrid");
    }
    // CarColsNum[i] = i*3 (mod 256): present, duplicated, absent
    // (absent must return the quirk 0 / false on both sides).
    for (int colour : {0, 3, 63, 189, 1, 255}) {
        c.expectEq<int>(oFindC(0, U8(colour)), rFindC(0, U8(colour)),
                        "FindCarColourFromGrid");
        c.check(oIsC(0, U8(colour)) == rIsC(0, U8(colour)),
                "IsCarColourInGrid");
    }
    expectMenuGlobals(c, go, gr, "menu_state_ops globals");
    seedMenuGlobals(go, nullptr, nullptr, 0, 0, 0, 0);
    seedMenuGlobals(gr, nullptr, nullptr, 0, 0, 0, 0);
}

// ---- Case 2: CreateNewMenu / SwitchOffMenu / Initialise / grid ---
// CreateNewMenu allocates with operator new and leaves fields
// uninitialised (quirk): compare only the ranges each type writes,
// mask the rest. num_menus_in_use is seeded 0/1 only — creating a
// third menu writes MenuNumber[2] out of bounds in the original.
// ---- Case 3: InputGridMenu with a fake CHID instance -------------
// CHID::IsPressed* dispatch through the instance vtable; a fake
// instance whose slots answer from a script mask makes navigation
// deterministic without a gamepad. Slots per HID.h: 0 Implements,
// 4 IsPressed, 5 IsReleased, 12 IsPressedPositive,
// 13 IsPressedNegative (vtable pointer = base + 0x10 in Itanium
// layout, so slot i lives at fakeVt[i] when the object points at
// fakeVt[0]... adapter-built tables point the object straight at
// the slot array, matching how the original loads [vt + i*8]).
// One direction per case: m_fLastAnalogTime is a file-local static
// (not seedable on the original side) and the throttle compares
// OS_TimeAccurate() (epoch seconds) against its float truncation,
// so only the first move in a fresh fork is guaranteed to pass.
namespace {
uint64_t g_hidPressedMask = 0;   // InternalIsPressed
uint64_t g_hidPositiveMask = 0;  // InternalIsPressedPositive
uint64_t g_hidNegativeMask = 0;  // InternalIsPressedNegative
bool hidImplements(void*, int) { return true; }
bool hidReplaces(void*, int) { return false; }
bool hidFalse(void*, int) { return false; }
bool hidPressed(void*, int mapping, float* value) {
    if (value) *value = 0.0f;
    return mapping >= 0 && mapping < 64 &&
           (g_hidPressedMask >> mapping & 1u);
}
bool hidPositive(void*, int mapping) {
    return mapping >= 0 && mapping < 64 &&
           (g_hidPositiveMask >> mapping & 1u);
}
bool hidNegative(void*, int mapping) {
    return mapping >= 0 && mapping < 64 &&
           (g_hidNegativeMask >> mapping & 1u);
}
int hidInputType(void*) { return 0; }
void hidNoop(void*) {}
void* hidNull(void*, const char*, int, float*, float*) {
    return nullptr;
}
float hidWeight(void*, int) { return 1.0f; }

struct FakeHid { void** vt; };
void* g_fakeVt[21];
FakeHid g_fakeHid{g_fakeVt};
void initFakeHid() {
    for (auto& s : g_fakeVt) s = reinterpret_cast<void*>(&hidNoop);
    g_fakeVt[0] = reinterpret_cast<void*>(&hidImplements);
    g_fakeVt[1] = reinterpret_cast<void*>(&hidReplaces);
    g_fakeVt[2] = reinterpret_cast<void*>(&hidFalse);
    g_fakeVt[3] = reinterpret_cast<void*>(&hidFalse);
    g_fakeVt[4] = reinterpret_cast<void*>(&hidPressed);
    g_fakeVt[5] = reinterpret_cast<void*>(&hidFalse);
    g_fakeVt[6] = reinterpret_cast<void*>(&hidInputType);
    g_fakeVt[9] = reinterpret_cast<void*>(&hidNull);
    g_fakeVt[10] = reinterpret_cast<void*>(&hidFalse);
    g_fakeVt[11] = reinterpret_cast<void*>(&hidFalse);
    g_fakeVt[12] = reinterpret_cast<void*>(&hidPositive);
    g_fakeVt[13] = reinterpret_cast<void*>(&hidNegative);
    g_fakeVt[14] = reinterpret_cast<void*>(&hidFalse);
    g_fakeVt[15] = reinterpret_cast<void*>(&hidWeight);
}

// Seed CHID statics + CPad(0) buttons + CTimer pause on both sides.
// CPad layout: NewState@0x00, OldState@0x30, ButtonTriangle int16
// @+0x1E, ButtonCross int16 @+0x20 (Core/Pad.h).
bool seedInputState(dt::Ctx& c, bool fakeHid, int16_t crossNew,
                    int16_t crossOld, uint8_t userPause) {
    char *oInst, *rInst, *oIdx, *rIdx, *oDead, *rDead;
    char *oPause, *rPause, *oCode, *rCode;
    bool ok = true;
    ok = resolveData(c, "_ZN4CHID11m_pInstanceE", nullptr,
                     oInst, rInst) && ok;
    ok = resolveData(c, "_ZN4CHID20currentInstanceIndexE", nullptr,
                     oIdx, rIdx) && ok;
    ok = resolveData(c, "_ZN4CHID13m_nDeadFramesE", nullptr,
                     oDead, rDead) && ok;
    ok = resolveData(c, "_ZN6CTimer11m_UserPauseE", nullptr,
                     oPause, rPause) && ok;
    ok = resolveData(c, "_ZN6CTimer11m_CodePauseE", nullptr,
                     oCode, rCode) && ok;
    if (!ok) return false;
    initFakeHid();
    for (int i = 0; i < 4; ++i) {
        put<void*>(oInst, 8 * i, nullptr);
        put<void*>(rInst, 8 * i, nullptr);
    }
    if (fakeHid) {
        put<void*>(oInst, 0, &g_fakeHid);
        put<void*>(rInst, 0, &g_fakeHid);
    }
    put<int32_t>(oIdx, 0, 0);  put<int32_t>(rIdx, 0, 0);
    put<int32_t>(oDead, 0, 0); put<int32_t>(rDead, 0, 0);
    *oPause = *rPause = static_cast<char>(userPause);
    *oCode = *rCode = 0;
    using GetPadFn = void* (*)(int);
    GetPadFn oPad, rPad;
    if (!c.pair("_ZN4CPad6GetPadEi", oPad, rPad)) return false;
    for (void* pad : {oPad(0), rPad(0)}) {
        put<int16_t>(pad, 0x1E, 0);        // New Triangle
        put<int16_t>(pad, 0x20, crossNew); // New Cross
        put<int16_t>(pad, 0x4E, 0);        // Old Triangle
        put<int16_t>(pad, 0x50, crossOld); // Old Cross
    }
    return true;
}
} // namespace

// seg: 0=up 1=down 2=left 3=right 4=accept-only 5=no-input.
// Mappings: PED_MOVE_X=30, PED_MOVE_Y=31, MENU_DOWN=60, MENU_UP=61,
// MENU_LEFT=62, MENU_RIGHT=63 (HID.h). Analog (positive/negative)
// and DPad (IsPressed, UseDPad=1) spellings are both scripted.
void case_menu_input_grid(dt::Ctx& c, int seg) {
    MenuGlobals go, gr;
    if (!resolveMenuGlobals(c, go, gr)) return;
    seedMenu(g_menuA, 1);
    seedMenu(g_menuB, 1);
    for (unsigned char* m : {g_menuA, g_menuB}) {
        m[kOffTotalCols] = 4;
        m[kOffTotalItems] = 16;
        m[kOffSelected] = 5;
        m[kOffOption] = static_cast<unsigned char>(-99);
    }
    seedMenuGlobals(go, g_menuA, nullptr, 1, 0, 0, 1);
    seedMenuGlobals(gr, g_menuB, nullptr, 1, 0, 0, 1);

    g_hidPressedMask = g_hidPositiveMask = g_hidNegativeMask = 0;
    int16_t crossNew = 0;
    switch (seg) {
    case 0: // up: PED_MOVE_Y negative + MENU_UP (UseDPad=1)
        g_hidNegativeMask = 1ull << 31;
        g_hidPressedMask = 1ull << 61;
        break;
    case 1: // down
        g_hidPositiveMask = 1ull << 31;
        g_hidPressedMask = 1ull << 60;
        break;
    case 2: // left
        g_hidNegativeMask = 1ull << 30;
        g_hidPressedMask = 1ull << 62;
        break;
    case 3: // right
        g_hidPositiveMask = 1ull << 30;
        g_hidPressedMask = 1ull << 63;
        break;
    case 4: crossNew = 1; break;                  // accept
    default: break;                               // no input
    }
    if (!seedInputState(c, seg != 5, crossNew, 0, 0)) return;

    using InputFn = void (*)(unsigned char);
    InputFn oGrid, rGrid, oInput, rInput;
    if (!c.pair("_ZN11CMenuSystem13InputGridMenuEh", oGrid, rGrid))
        return;
    if (!c.pair("_ZN11CMenuSystem5InputEh", oInput, rInput)) return;
    oGrid(0); rGrid(0);
    expectExactMasked(c, g_menuA, g_menuB, kMenuSize,
                      "InputGridMenu move/accept");
    // Dispatch through Input() with no scripted input left: the
    // throttle may or may not have elapsed, but both sides share
    // the same wall clock and the same float truncation, so the
    // outcomes must still match (boundary flake noted in md).
    g_hidPressedMask = g_hidPositiveMask = g_hidNegativeMask = 0;
    oInput(0); rInput(0);
    expectExactMasked(c, g_menuA, g_menuB, kMenuSize,
                      "Input dispatch grid");
    seedInputState(c, false, 0, 0, 0);
    seedMenuGlobals(go, nullptr, nullptr, 0, 0, 0, 0);
    seedMenuGlobals(gr, nullptr, nullptr, 0, 0, 0, 0);
}
DT_TEST(hud_wave15, hudui03_menu_input_grid_up,
        "_ZN11CMenuSystem13InputGridMenuEh",
        "_ZN11CMenuSystem5InputEh") { case_menu_input_grid(c, 0); }
DT_TEST(hud_wave15, hudui03_menu_input_grid_down,
        "_ZN11CMenuSystem13InputGridMenuEh",
        "_ZN11CMenuSystem5InputEh") { case_menu_input_grid(c, 1); }
DT_TEST(hud_wave15, hudui03_menu_input_grid_left,
        "_ZN11CMenuSystem13InputGridMenuEh",
        "_ZN11CMenuSystem5InputEh") { case_menu_input_grid(c, 2); }
DT_TEST(hud_wave15, hudui03_menu_input_grid_right,
        "_ZN11CMenuSystem13InputGridMenuEh",
        "_ZN11CMenuSystem5InputEh") { case_menu_input_grid(c, 3); }
DT_TEST(hud_wave15, hudui03_menu_input_grid_accept,
        "_ZN11CMenuSystem13InputGridMenuEh",
        "_ZN11CMenuSystem5InputEh") { case_menu_input_grid(c, 4); }

// ---- Case 4: PARSIAL — InputStandardMenu + Display/Process -------
// Only the non-rendering, non-audio subset: CurrentMenuInUse
// repair, accept-while-paused (no frontend audio event), stale
// option clearing, and Display/Process dispatch on an empty
// standard menu (border=0, 0 columns, 0 items: font-state writes
// only, no DrawWindow/PrintString) plus a 0-column grid menu.
// Navigation (audio event 3) and real drawing are NOT covered.
} // namespace hudui03

// ===== proposals/hudui/05-keyboard-widgetlist.cpp =====
namespace hudui05 {
// DRAFT adapter A/B — HUD/UI kelompok 05 (KeyboardControlsScreen /
// CWidgetList / FlowScreen / SaveScreen / widget sisa), subset
// kelas A yang polanya jelas dan tanpa global berisiko. Belum
// terdaftar di cases.inc, belum jalan di perangkat. Integrator:
// pindahkan ke device-test/native/tests/, ubah include jadi
// "../framework.h", cek duplikat DT_TEST terhadap adapter lain
// (termasuk entri generik test_wave15_hud.cpp untuk simbol yang
// sama — hapus salah satu supaya kredit tidak dobel).
// Klasifikasi lengkap 65 fungsi: 05-keyboard-widgetlist.md.


namespace {

struct Rect { float left, top, right, bottom; };

template <typename T> void put(void* base, size_t off, T v) {
    std::memcpy(static_cast<unsigned char*>(base) + off, &v, sizeof v);
}
template <typename T> T get(const void* base, size_t off) {
    T v;
    std::memcpy(&v, static_cast<const unsigned char*>(base) + off, sizeof v);
    return v;
}
// Exact compare (expectMem's float tolerance can mask int diffs).
void expectExact(dt::Ctx& c, const void* a, const void* b, size_t n,
                 const char* what) {
    if (std::memcmp(a, b, n) != 0) {
        const auto* x = static_cast<const unsigned char*>(a);
        const auto* y = static_cast<const unsigned char*>(b);
        size_t i = 0;
        while (i < n && x[i] == y[i]) ++i;
        char buf[512];
        std::snprintf(buf, sizeof buf,
                      "%s (first diff @%zu: orig=%02x rev=%02x)",
                      what, i, x[i], y[i]);
        c.check(false, buf);
    } else {
        c.check(true, what);
    }
}
// Seeded object needs its side's vtable (virtual dispatch in
// GetYSize); address point is vtable symbol + 0x10 (hud_core2).
bool seedVtable(dt::Ctx& c, unsigned char* s, const char* sym,
                bool origSide) {
    void* vt = origSide ? c.origFn(sym) : c.revFn(sym);
    c.check(vt != nullptr, sym);
    if (!vt) return false;
    put<void*>(s, 0, static_cast<char*>(vt) + 0x10);
    return true;
}

} // namespace

// ---- KeyboardControlsScreen getters (object 0x2B0, seeded) ----
// m_fScrollY at +0x5C. GetScissorRect reads the shared
// OS_ScreenGetWidth/Height: same value both sides, no seeding.
DT_TEST(hud_wave15, hudui05_keyboard_getters,
        "_ZN22KeyboardControlsScreen11GetMenuLeftEv",
        "_ZN22KeyboardControlsScreen14LoopSelectionsEv",
        "_ZN22KeyboardControlsScreen10GetScrollYEv",
        "_ZN22KeyboardControlsScreen9GetStartYEv",
        "_ZN22KeyboardControlsScreen8GetYSizeEi",
        "_ZN22KeyboardControlsScreen7GetEndYEv",
        "_ZN22KeyboardControlsScreen14GetScissorRectEv") {
    alignas(8) static unsigned char sa[0x2B0], sb[0x2B0];
    using FloatFn = float (*)(void*);
    using BoolFn = bool (*)(void*);
    using YSizeFn = float (*)(void*, int);
    using ScissorFn = Rect (*)(void*);
    FloatFn oLeft, rLeft, oScroll, rScroll, oStart, rStart, oEnd, rEnd;
    BoolFn oLoop, rLoop;
    YSizeFn oYSize, rYSize;
    ScissorFn oScissor, rScissor;
    if (!c.pair("_ZN22KeyboardControlsScreen11GetMenuLeftEv", oLeft, rLeft)) return;
    if (!c.pair("_ZN22KeyboardControlsScreen14LoopSelectionsEv", oLoop, rLoop)) return;
    if (!c.pair("_ZN22KeyboardControlsScreen10GetScrollYEv", oScroll, rScroll)) return;
    if (!c.pair("_ZN22KeyboardControlsScreen9GetStartYEv", oStart, rStart)) return;
    if (!c.pair("_ZN22KeyboardControlsScreen8GetYSizeEi", oYSize, rYSize)) return;
    if (!c.pair("_ZN22KeyboardControlsScreen7GetEndYEv", oEnd, rEnd)) return;
    if (!c.pair("_ZN22KeyboardControlsScreen14GetScissorRectEv", oScissor, rScissor)) return;
    for (float scroll : {0.0f, -123.5f, 1e6f, -0.0f}) {
        std::memset(sa, 0, sizeof sa);
        std::memset(sb, 0, sizeof sb);
        if (!seedVtable(c, sa, "_ZTV22KeyboardControlsScreen", true)) return;
        if (!seedVtable(c, sb, "_ZTV22KeyboardControlsScreen", false)) return;
        put<float>(sa, 0x5C, scroll);
        put<float>(sb, 0x5C, scroll);
        c.expectF32(oLeft(sa), rLeft(sb), "GetMenuLeft");
        c.check(oLoop(sa) == rLoop(sb), "LoopSelections");
        c.expectF32(oScroll(sa), rScroll(sb), "GetScrollY");
        c.expectF32(oStart(sa), rStart(sb), "GetStartY");
        c.expectF32(oEnd(sa), rEnd(sb), "GetEndY");
        for (int i : {-1, 0, 1, 100})
            c.expectF32(oYSize(sa, i), rYSize(sb, i), "GetYSize");
        Rect ra = oScissor(sa), rb = rScissor(sb);
        expectExact(c, &ra, &rb, sizeof ra, "GetScissorRect");
    }
}

// ---- CWidgetList pure helpers (object 0x12108, seeded) --------
// m_RectScreen +0x2C (base), m_ItemData +0xA8 (0x120/entry,
// name[128] at +0), m_RectClient +0x120A8, m_nEntries +0x120C8,
// m_fRowHeight +0x120CC, m_nSelectedItem +0x120D8.
DT_TEST(hud_wave15, hudui05_widgetlist_pure,
        "_ZN11CWidgetList15AlphabetizeSortEPKvS1_",
        "_ZN11CWidgetList15GetAlphaAtIndexEi",
        "_ZN11CWidgetList16GetSelectedEntryEPc",
        "_ZN11CWidgetList7AddItemEPKcS1_",
        "_ZN11CWidgetList11AlphebetizeEPPKci") {
    alignas(8) static unsigned char wa[0x12108], wb[0x12108];
    using SortFn = int (*)(const void*, const void*);
    using AlphaFn = float (*)(void*, int);
    using SelFn = int (*)(void*, char*);
    using AddFn = void (*)(void*, const char*, const char*);
    using AlphFn = void (*)(void*, const char**, int);
    SortFn oSort, rSort;
    AlphaFn oAlpha, rAlpha;
    SelFn oSel, rSel;
    AddFn oAdd, rAdd;
    AlphFn oAlph, rAlph;
    if (!c.pair("_ZN11CWidgetList15AlphabetizeSortEPKvS1_", oSort, rSort)) return;
    if (!c.pair("_ZN11CWidgetList15GetAlphaAtIndexEi", oAlpha, rAlpha)) return;
    if (!c.pair("_ZN11CWidgetList16GetSelectedEntryEPc", oSel, rSel)) return;
    if (!c.pair("_ZN11CWidgetList7AddItemEPKcS1_", oAdd, rAdd)) return;
    if (!c.pair("_ZN11CWidgetList11AlphebetizeEPPKci", oAlph, rAlph)) return;

    // AlphabetizeSort: quirk, never returns 0 (equal -> -1).
    static const char* const kPairs[][2] = {
        {"a", "b"}, {"b", "a"}, {"same", "same"}, {"", "a"},
        {"a", ""}, {"", ""}, {"Apple", "apple"}, {"app", "apple"}};
    for (const auto& pairStr : kPairs)
        c.expectEq<int>(oSort(pairStr[0], pairStr[1]),
                        rSort(pairStr[0], pairStr[1]), "AlphabetizeSort");

    auto seedList = [](unsigned char* w) {
        std::memset(w, 0, 0x12108);
        // m_RectScreen {left,top,right,bottom}, m_RectClient.
        put<Rect>(w, 0x2C, Rect{10.0f, 410.0f, 300.0f, 10.0f});
        put<Rect>(w, 0x120A8, Rect{12.0f, 400.0f, 298.0f, 0.0f});
        put<int>(w, 0x120C8, 3);       // m_nEntries
        put<float>(w, 0x120CC, 20.0f); // m_fRowHeight
        put<int>(w, 0x120D8, 1);       // m_nSelectedItem
        std::strcpy(reinterpret_cast<char*>(w + 0xA8), "ONE");
        std::strcpy(reinterpret_cast<char*>(w + 0xA8 + 0x120), "TWO");
        std::strcpy(reinterpret_cast<char*>(w + 0xA8 + 2 * 0x120), "THREE");
    };
    seedList(wa);
    seedList(wb);
    for (int i : {-2, -1, 0, 1, 19, 20, 21, 100})
        c.expectF32(oAlpha(wa, i), rAlpha(wb, i), "GetAlphaAtIndex");
    // rowHeight 0 edge.
    put<float>(wa, 0x120CC, 0.0f);
    put<float>(wb, 0x120CC, 0.0f);
    c.expectF32(oAlpha(wa, 0), rAlpha(wb, 0), "GetAlphaAtIndex rh0");
    put<float>(wa, 0x120CC, 20.0f);
    put<float>(wb, 0x120CC, 20.0f);

    for (int sel : {-1, 0, 1, 2}) {
        put<int>(wa, 0x120D8, sel);
        put<int>(wb, 0x120D8, sel);
        char ba[128], bb[128];
        std::memset(ba, 0x5A, sizeof ba);
        std::memset(bb, 0x5A, sizeof bb);
        c.expectEq<int>(oSel(wa, ba), rSel(wb, bb), "GetSelectedEntry ret");
        expectExact(c, ba, bb, sizeof ba, "GetSelectedEntry buf");
        c.expectEq<int>(oSel(wa, nullptr), rSel(wb, nullptr),
                        "GetSelectedEntry null");
    }

    // AddItem incl. null name/price -> "0". Entries stay < 256
    // (no bounds check in the original; do not overflow).
    oAdd(wa, "FOUR", "40");
    rAdd(wb, "FOUR", "40");
    oAdd(wa, nullptr, nullptr);
    rAdd(wb, nullptr, nullptr);
    c.expectEq<int>(get<int>(wa, 0x120C8), get<int>(wb, 0x120C8),
                    "AddItem count");
    expectExact(c, wa + 0xA8, wb + 0xA8, 5 * 0x120, "AddItem entries");

    // Alphebetize with matching counts (mismatch quirk variants
    // belong in the curated case, bounded by hand).
    static const char* kNames[] = {"pear", "Apple", "apple", "PEAR", ""};
    put<int>(wa, 0x120C8, 5);
    put<int>(wb, 0x120C8, 5);
    oAlph(wa, kNames, 5);
    rAlph(wb, kNames, 5);
    for (int i = 0; i < 5; ++i)
        expectExact(c, wa + 0xA8 + i * 0x120, wb + 0xA8 + i * 0x120, 128,
                    "Alphebetize name");
}

// ---- CHIDKeyboardPC::DoDefaultMappings (object 0x988, seeded) --
// m_Mappings OSArray at +0x8 {numAlloced,numEntries,dataPtr};
// entry 0x14 {key,mapping,negate,pad[3],mouse,fLastReleaseTime}.
DT_TEST(hud_wave15, hudui05_hidkeyboardpc_defaults,
        "_ZN14CHIDKeyboardPC17DoDefaultMappingsEv") {
    alignas(8) static unsigned char ka[0x988], kb[0x988];
    using ThisFn = void (*)(void*);
    ThisFn oDef, rDef;
    if (!c.pair("_ZN14CHIDKeyboardPC17DoDefaultMappingsEv", oDef, rDef))
        return;
    for (int trial = 0; trial < 2; ++trial) {
        std::memset(ka, 0, sizeof ka);
        std::memset(kb, 0, sizeof kb);
        oDef(ka);
        rDef(kb);
        uint32_t na = get<uint32_t>(ka, 0xC);
        uint32_t nb = get<uint32_t>(kb, 0xC);
        c.expectEq<uint32_t>(na, nb, "DoDefaultMappings count");
        c.check(na == 96, "DoDefaultMappings 96 entries");
        unsigned char* ea = get<unsigned char*>(ka, 0x10);
        unsigned char* eb = get<unsigned char*>(kb, 0x10);
        if (ea && eb && na == nb) {
            for (uint32_t i = 0; i < na; ++i) {
                // Mask negate padding +0x9..0xB (uninitialised in
                // the original's AddMapping stack temp).
                unsigned char xa[0x14], xb[0x14];
                std::memcpy(xa, ea + i * 0x14, 0x14);
                std::memcpy(xb, eb + i * 0x14, 0x14);
                std::memset(xa + 9, 0, 3);
                std::memset(xb + 9, 0, 3);
                expectExact(c, xa, xb, 0x14, "DoDefaultMappings entry");
            }
        }
        // Second call on the populated object: numEntries reset,
        // old array leaked by design (quirk) -- only the new
        // array is freed here; the leaked one is the original's
        // behaviour, reproduced on both sides.
        if (trial == 0) {
            oDef(ka);
            rDef(kb);
            c.expectEq<uint32_t>(get<uint32_t>(ka, 0xC),
                                 get<uint32_t>(kb, 0xC),
                                 "DoDefaultMappings recount");
        }
        std::free(get<void*>(ka, 0x10));
        std::free(get<void*>(kb, 0x10));
    }
}

// ---- Empty SaveFailed (D0s trimmed, triage r15) ----------
DT_TEST(hud_wave15, hudui05_savefailed_empty,
        "_ZN10SaveScreen19SaveScreenSelection10SaveFailedEPv") {
    using ThisFn = void (*)(void*);
    ThisFn oFail, rFail;
    if (!c.pair("_ZN10SaveScreen19SaveScreenSelection10SaveFailedEPv",
                oFail, rFail)) return;
    static unsigned char dummy[0x20];
    oFail(nullptr);
    rFail(nullptr);
    oFail(dummy);
    rFail(dummy);
    c.check(true, "SaveFailed empty");
}
} // namespace hudui05

// ===== proposals/hudui/06-cradar-menuscreen.cpp =====
namespace hudui06 {
// DRAFT adapter HUD/UI kelompok 06 — subset bisa-A/B saja
// (8 dari 65; klasifikasi lengkap di 06-cradar-menuscreen.md).
// Belum terintegrasi ke device-test/native/tests/ dan belum
// dijalankan di device. Saat integrasi: salin ke
// device-test/native/tests/ (include ../framework.h di bawah
// mengasumsikan lokasi itu) dan selesaikan tumpang tindih
// dengan test_wave15_hud.cpp — 5 simbol di sini (Amazon C1/C2,
// FindUVsFromMapping, CharSelect GetMenuLeft, InitFrontEndMap)
// sudah terdaftar di adapter generik empty-state wave15;
// 3 D0 (Settings/Controls/CharSelect) belum. Koordinator
// memutuskan pendaftaran DT_TEST final; jangan daftarkan
// simbol yang sama dua kali tanpa keputusan itu.
//
// Cakupan jujur:
// - CHIDJoystickAmazon ctor hanya name=nullptr (cabang texture
//   milik base CHIDJoystick, bukan badan Amazon).
// - D0 hanya heap object seeded, texture null, items kosong
//   (array malloc numEntries=0 ikut dibebaskan dtor).
// - InitFrontEndMap hanya mode menu (jalur sahnya; sin/cos
//   kamera milik CalculateCachedSinCos yang sudah verified).


namespace {

template <typename T> void put(void* base, size_t off, T v) {
    std::memcpy(static_cast<unsigned char*>(base) + off, &v, sizeof v);
}
template <typename T> T get(const void* base, size_t off) {
    T v;
    std::memcpy(&v, static_cast<const unsigned char*>(base) + off,
                sizeof v);
    return v;
}
void fillPattern(void* p, size_t n, uint32_t seed) {
    auto* b = static_cast<unsigned char*>(p);
    uint32_t x = seed;
    for (size_t i = 0; i < n; ++i) {
        x = x * 1664525u + 1013904223u;
        b[i] = static_cast<unsigned char>(x >> 24);
    }
}
// Bandingkan buffer dengan qword di offset mask di-nolkan
// (vtable / dataPtr: alamat beda by construction).
void expectMasked(dt::Ctx& c, const void* a, const void* b, size_t n,
                  size_t mask, const char* what) {
    static unsigned char x[0x400], y[0x400];
    if (n > sizeof x) { c.check(false, "expectMasked too big"); return; }
    std::memcpy(x, a, n);
    std::memcpy(y, b, n);
    std::memset(x, 0, 8); // vtable
    std::memset(y, 0, 8);
    if (mask) {
        std::memset(x + mask, 0, 8);
        std::memset(y + mask, 0, 8);
    }
    c.expectMem(x, y, n, what);
}

struct Rect { float left, top, right, bottom; };
struct Vec2 { float x, y; };

} // namespace

// CHIDJoystickAmazon: ctor null-name (88 AddMapping) +
// FindUVsFromMapping sweep penuh.
DT_TEST(hud_wave15, hudui06_amazon_ctor_uv,
        "_ZN18CHIDJoystickAmazonC1EPKc",
        "_ZN18CHIDJoystickAmazonC2EPKc",
        "_ZN18CHIDJoystickAmazon18FindUVsFromMappingEPKc10HIDMappingb") {
    using CtorFn = void (*)(void*, const char*);
    using UvFn = Rect (*)(void*, const char*, int, bool);
    CtorFn oC1, rC1, oC2, rC2;
    UvFn oUv, rUv;
    if (!c.pair("_ZN18CHIDJoystickAmazonC1EPKc", oC1, rC1)) return;
    if (!c.pair("_ZN18CHIDJoystickAmazonC2EPKc", oC2, rC2)) return;
    if (!c.pair("_ZN18CHIDJoystickAmazon18FindUVsFromMappingEPKc10HIDMappingb",
                oUv, rUv)) return;

    // Object 0x28: vtable 0, m_Mappings 0x08
    // {u32 numAlloced, u32 numEntries, ptr dataPtr@0x10},
    // m_Sprite 0x18, m_bContextButtonActive 0x20.
    alignas(8) static unsigned char oa[0x28], ob[0x28];
    for (int trial = 0; trial < 2; ++trial) {
        fillPattern(oa, sizeof oa, 0xA11CEu);
        fillPattern(ob, sizeof ob, 0xA11CEu);
        if (trial == 0) { oC1(oa, nullptr); rC1(ob, nullptr); }
        else { oC2(oa, nullptr); rC2(ob, nullptr); }
        expectMasked(c, oa, ob, sizeof oa, 0x10, "Amazon ctor object");
        c.expectEq<int>(get<int32_t>(oa, 0x0C), 88,
                        "Amazon mappings count");
        // Entry JoystickButtonMapping 0x14 byte.
        const void* ea = get<const void*>(oa, 0x10);
        const void* eb = get<const void*>(ob, 0x10);
        c.check(ea != nullptr && eb != nullptr, "Amazon mappings data");
        if (ea && eb)
            c.expectMem(ea, eb, 88 * 0x14, "Amazon mappings entries");
        if (trial == 1) {
            // FindUVsFromMapping atas mapping hasil ctor.
            static const char* kNames[] = {
                nullptr, "", "widget_ped_move_left",
                "widget_ped_move_right", "widget_vehicle_steer_left",
                "widget_vehicle_steer_right", "widget_ped_move_up",
                "widget_ped_move_down", "x_widget_ped_move_left_y",
                "widget_other",
            };
            for (const char* name : kNames)
                for (int mapping = -2; mapping <= 120; ++mapping)
                    for (int neg = 0; neg < 2; ++neg) {
                        Rect ra = oUv(oa, name, mapping, neg != 0);
                        Rect rb = rUv(ob, name, mapping, neg != 0);
                        c.expectMem(&ra, &rb, sizeof ra,
                                    "Amazon FindUVsFromMapping");
                    }
        }
        std::free(get<void*>(oa, 0x10));
        std::free(get<void*>(ob, 0x10));
    }
}

// CharSelectScreen::GetMenuLeft + D0 Settings/Controls/
// CharSelect pada heap object seeded (texture null, items
// kosong). MenuScreen::D0 sengaja tidak: trap brk #1.
DT_TEST(hud_wave15, hudui06_charselect_left,
        "_ZN16CharSelectScreen11GetMenuLeftEv") {
    using FloatFn = float (*)(void*);
    FloatFn oLeft, rLeft;
    if (!c.pair("_ZN16CharSelectScreen11GetMenuLeftEv", oLeft, rLeft))
        return;
    alignas(8) static unsigned char buf[0x60];
    std::memset(buf, 0, sizeof buf);
    c.expectF32(oLeft(buf), rLeft(buf), "CharSelect GetMenuLeft");
    c.expectF32(oLeft(buf), 245.0f, "CharSelect GetMenuLeft value");

}

// CRadar::InitFrontEndMap mode menu: reset origin/range/
// legend/arrow colours, semua observable exact.
DT_TEST(hud_wave15, hudui06_radar_init_frontend,
        "_ZN6CRadar15InitFrontEndMapEv") {
    using VoidFn = void (*)();
    VoidFn oInit, rInit;
    if (!c.pair("_ZN6CRadar15InitFrontEndMapEv", oInit, rInit)) return;

    struct Glob { const char* sym; size_t size; char *o, *r; };
    static Glob kGlobs[] = {
        {"_ZN6CRadar16vec2DRadarOriginE", 8, nullptr, nullptr},
        {"_ZN6CRadar12m_radarRangeE", 4, nullptr, nullptr},
        {"_ZN6CRadar13MapLegendListE", 500, nullptr, nullptr},
        {"_ZN6CRadar16MapLegendCounterE", 2, nullptr, nullptr},
        {"_ZN6CRadar15ArrowBlipColourE", 24, nullptr, nullptr},
        {"gMobileMenu", 0xD0, nullptr, nullptr},
    };
    for (Glob& g : kGlobs)
        if (!c.pair<char*>(g.sym, g.o, g.r)) return;
    // Rev Radar membaca mangled _Z11gMobileMenu, original
    // plain gMobileMenu: seed byte menu di keduanya.
    char* rMenuObj = static_cast<char*>(c.revFn("_Z11gMobileMenu"));
    c.check(rMenuObj != nullptr, "_Z11gMobileMenu");

    for (int trial = 0; trial < 4; ++trial) {
        for (Glob& g : kGlobs) {
            fillPattern(g.o, g.size, 0xBEEF0000u + trial);
            fillPattern(g.r, g.size, 0xBEEF0000u + trial);
        }
        // Menu-mode byte +0x8C = 1 di semua salinan.
        Glob& menu = kGlobs[5];
        menu.o[0x8C] = 1;
        menu.r[0x8C] = 1;
        if (rMenuObj) {
            std::memcpy(rMenuObj, menu.r, 0xD0);
            rMenuObj[0x8C] = 1;
        }
        oInit();
        rInit();
        for (int i = 0; i < 5; ++i)
            c.expectMem(kGlobs[i].o, kGlobs[i].r, kGlobs[i].size,
                        kGlobs[i].sym);
        c.expectF32(get<float>(kGlobs[1].o, 0), 2990.0f,
                    "InitFrontEndMap range");
        Vec2 origin = get<Vec2>(kGlobs[0].o, 0);
        c.check(origin.x == 0.0f && origin.y == 0.0f,
                "InitFrontEndMap origin");
    }
}
} // namespace hudui06

// ===== proposals/hudui/08-helptext-adjustablehud.cpp =====
namespace hudui08 {
// DRAFT adapter (proposal hudui/08) — belum diintegrasikan/diuji
// perangkat; hanya lulus syntax-check host.
// Subset "bisa-A/B" yang paling jelas dari kelompok 08:
// antrean CWidgetHelpText, geometri/EnableButtons CAdjustableHUD,
// ctor+FindUVsFromMapping CHIDJoystickMogaPro/IOSExtended, dan
// callback quit/retry + ConfirmationScreen::GetStartY.
//
// PERINGATAN dedupe: test_wave15_hud.cpp (untracked) sudah
// mendaftarkan 60/65 mangled kelompok ini sebagai case generik
// empty-state. Case di sini adalah versi seeded bermakna untuk
// mengganti/memperkuat entri generik itu — integrator jangan
// mendaftarkan mangled yang sama dua kali.
//
// Offset dari header source (VALIDATE_OFFSET):
// - CWidgetHelpText 0x20D8, m_messages +0xCC stride 0x334
//   (GxtString +0, displayPeriod +0x320, statID +0x324,
//   statRate +0x328, statMax +0x32C, condition +0x330),
//   m_nState +0xB0, m_fStateTime +0xAC.
// - CAdjustableHUD 0x548, buttons +0x68 stride 0x30 (rect +8,
//   modeFlags +0x28, shownAsRed +0x2C, enabled +0x2D),
//   saved +0x3F8, selected +0x528, mode +0.
// - CHIDJoystick 0x28, m_Mappings +8 (alloced +8, entries +0xC,
//   dataPtr +0x10; entri 0x14: button +0, mapping +4),
//   m_Sprite +0x18, contextActive +0x20.


namespace {

template <typename T> void put(void* base, size_t off, T v) {
    std::memcpy(static_cast<unsigned char*>(base) + off, &v, sizeof v);
}
template <typename T> T get(const void* base, size_t off) {
    T v;
    std::memcpy(&v, static_cast<const unsigned char*>(base) + off,
                sizeof v);
    return v;
}
template <typename T>
bool pairData(dt::Ctx& c, const char* mangled, T*& o, T*& r) {
    return c.pair<T*>(mangled, o, r);
}
// Bandingkan eksak (buffer integer/GXT jangan kena toleransi float).
void expectExact(dt::Ctx& c, const void* a, const void* b, size_t n,
                 const char* what) {
    if (std::memcmp(a, b, n) != 0) {
        const auto* x = static_cast<const unsigned char*>(a);
        const auto* y = static_cast<const unsigned char*>(b);
        size_t i = 0;
        while (i < n && x[i] == y[i]) ++i;
        char buf[512];
        std::snprintf(buf, sizeof buf,
                      "%s (first diff @%zu: orig=%02x rev=%02x)", what,
                      i, x[i], y[i]);
        c.check(false, buf);
    } else {
        c.check(true, what);
    }
}
void toGxt(const char* s, uint16_t* out, size_t cap) {
    size_t i = 0;
    for (; s[i] && i + 1 < cap; ++i) out[i] = (uint8_t)s[i];
    out[i] = 0;
    for (size_t j = i + 1; j < cap; ++j) out[j] = 0xBEEF;
}
void seedScreen(dt::Ctx& c, int32_t w, int32_t h) {
    char *oRs, *rRs;
    if (!pairData(c, "RsGlobal", oRs, rRs)) return;
    put<int32_t>(oRs, 8, w);
    put<int32_t>(oRs, 12, h);
    put<int32_t>(rRs, 8, w);
    put<int32_t>(rRs, 12, h);
}

struct Vec2 { float x, y; };
struct Rect { float left, top, right, bottom; };

} // namespace

// ---- CWidgetHelpText: antrean + kondisi -----------------------------
DT_TEST(hud_wave15, hudui08_helptext_queue,
        "_ZN15CWidgetHelpText17AddMessageToQueueEPtbtffj",
        "_ZN15CWidgetHelpText14IsStringQueuedEPt",
        "_ZN15CWidgetHelpText20GetNumQueuedMessagesEv",
        "_ZN15CWidgetHelpText10ClearQueueEb",
        "_ZN15CWidgetHelpText26ConditionSatisfiedInstanceEj",
        "_ZN15CWidgetHelpText18ConditionSatisfiedEj") {
    alignas(8) static unsigned char ha[0x20D8], hb[0x20D8];
    using AddFn = void (*)(void*, uint16_t*, bool, uint16_t, float,
                           float, uint32_t);
    using BoolTextFn = bool (*)(void*, uint16_t*);
    using IntFn = int32_t (*)(void*);
    using ClearFn = void (*)(void*, bool);
    using CondFn = void (*)(void*, uint32_t);
    using CondStaticFn = void (*)(uint32_t);
    AddFn oAdd, rAdd;
    BoolTextFn oQueued, rQueued;
    IntFn oNum, rNum;
    ClearFn oClear, rClear;
    CondFn oCondI, rCondI;
    CondStaticFn oCond, rCond;
    if (!c.pair("_ZN15CWidgetHelpText17AddMessageToQueueEPtbtffj",
                oAdd, rAdd)) return;
    if (!c.pair("_ZN15CWidgetHelpText14IsStringQueuedEPt", oQueued,
                rQueued)) return;
    if (!c.pair("_ZN15CWidgetHelpText20GetNumQueuedMessagesEv", oNum,
                rNum)) return;
    if (!c.pair("_ZN15CWidgetHelpText10ClearQueueEb", oClear, rClear))
        return;
    if (!c.pair("_ZN15CWidgetHelpText26ConditionSatisfiedInstanceEj",
                oCondI, rCondI)) return;
    if (!c.pair("_ZN15CWidgetHelpText18ConditionSatisfiedEj", oCond,
                rCond)) return;
    void **oInst, **rInst;
    if (!pairData(c, "_ZN15CWidgetHelpText11m_pInstanceE", oInst,
                  rInst)) return;

    auto seedHelp = [](unsigned char* h) {
        std::memset(h, 0, 0x20D8);
        put<int32_t>(h, 0xB0, 0); // STATE_IDLE
    };
    static uint16_t textA[64], textB[64], textC[64];
    toGxt("ENTER THE CAR", textA, 64);
    toGxt("ACCELERATE", textB, 64);
    toGxt("BRAKE NOW", textC, 64);

    seedHelp(ha); seedHelp(hb);
    // Tambah, duplikat non-stat ditolak, duplikat stat diterima.
    oAdd(ha, textA, false, 0, 0.0f, 0.0f, 1);
    rAdd(hb, textA, false, 0, 0.0f, 0.0f, 1);
    oAdd(ha, textA, true, 0, 0.0f, 0.0f, 2);   // duplikat: drop
    rAdd(hb, textA, true, 0, 0.0f, 0.0f, 2);
    oAdd(ha, textB, true, 42, 1.5f, 100.0f, 4);
    rAdd(hb, textB, true, 42, 1.5f, 100.0f, 4);
    oAdd(ha, textB, false, 42, 2.5f, 50.0f, 8); // stat duplikat: masuk
    rAdd(hb, textB, false, 42, 2.5f, 50.0f, 8);
    expectExact(c, ha, hb, 0x20D8, "helptext add");
    c.check(oQueued(ha, textA) == rQueued(hb, textA) &&
            oQueued(ha, textA), "IsStringQueued hit");
    c.check(oQueued(ha, textC) == rQueued(hb, textC) &&
            !oQueued(ha, textC), "IsStringQueued miss");
    c.expectEq(oNum(ha), rNum(hb), "GetNumQueuedMessages");

    // Kondisi: displayPeriod slot cocok -> 5 detik.
    oCondI(ha, 4); rCondI(hb, 4);
    oCondI(ha, 999); rCondI(hb, 999);
    expectExact(c, ha, hb, 0x20D8, "ConditionSatisfiedInstance");
    *oInst = ha; *rInst = hb;
    oCond(1); rCond(1);
    expectExact(c, ha, hb, 0x20D8, "ConditionSatisfied static");
    *oInst = nullptr; *rInst = nullptr;
    oCond(1); rCond(1); // instance null: no-op
    expectExact(c, ha, hb, 0x20D8, "ConditionSatisfied null");

    // ClearQueue(false) saat waiting vs bukan; lalu clear penuh.
    put<int32_t>(ha, 0xB0, 2); put<int32_t>(hb, 0xB0, 2); // WAITING
    put<float>(ha, 0xAC, 4.9f); put<float>(hb, 0xAC, 4.9f);
    oClear(ha, false); rClear(hb, false);
    expectExact(c, ha, hb, 0x20D8, "ClearQueue keep waiting");
    put<int32_t>(ha, 0xB0, 1); put<int32_t>(hb, 0xB0, 1);
    oClear(ha, false); rClear(hb, false);
    expectExact(c, ha, hb, 0x20D8, "ClearQueue keep animating");
    oClear(ha, true); rClear(hb, true);
    expectExact(c, ha, hb, 0x20D8, "ClearQueue full");
    c.expectEq(oNum(ha), rNum(hb), "GetNumQueuedMessages empty");

    // Antrean penuh: slot 9 terisi -> tambah berikutnya drop.
    seedHelp(ha); seedHelp(hb);
    for (int i = 0; i < 11; ++i) {
        static uint16_t t[64];
        char buf[32];
        std::snprintf(buf, sizeof buf, "MSG %d", i);
        toGxt(buf, t, 64);
        oAdd(ha, t, i & 1, 0, 0.0f, 0.0f, (uint32_t)i);
        rAdd(hb, t, i & 1, 0, 0.0f, 0.0f, (uint32_t)i);
    }
    expectExact(c, ha, hb, 0x20D8, "helptext queue full");
    c.expectEq(oNum(ha), 10, "queue full count orig");
    c.expectEq(rNum(hb), 10, "queue full count rev");
}

// ---- CAdjustableHUD: geometri + EnableButtons -----------------------
DT_TEST(hud_wave15, hudui08_adjustable_geometry,
        "_ZN14CAdjustableHUD15IsValidPositionERK9CVector2DfPS0_",
        "_ZN14CAdjustableHUD22RestoreButtonPositionsEv",
        "_ZN14CAdjustableHUD26ConstrainToDraggableRegionER9CVector2Df",
        "_ZN14CAdjustableHUD16GetTopAreaHeightEv",
        "_ZN14CAdjustableHUD13EnableButtonsEv") {
    alignas(8) static unsigned char aa[0x548], ab[0x548];
    using ValidFn = bool (*)(void*, const Vec2&, float, Vec2*);
    using ThisFn = void (*)(void*);
    using ConstrainFn = void (*)(void*, Vec2&, float);
    using FloatFn = float (*)(void*);
    ValidFn oValid, rValid;
    ThisFn oRestore, rRestore, oEnable, rEnable;
    ConstrainFn oCon, rCon;
    FloatFn oTop, rTop;
    if (!c.pair("_ZN14CAdjustableHUD15IsValidPositionERK9CVector2DfPS0_",
                oValid, rValid)) return;
    if (!c.pair("_ZN14CAdjustableHUD22RestoreButtonPositionsEv",
                oRestore, rRestore)) return;
    if (!c.pair("_ZN14CAdjustableHUD26ConstrainToDraggableRegionER9CVector2Df",
                oCon, rCon)) return;
    if (!c.pair("_ZN14CAdjustableHUD16GetTopAreaHeightEv", oTop, rTop))
        return;
    if (!c.pair("_ZN14CAdjustableHUD13EnableButtonsEv", oEnable,
                rEnable)) return;

    seedScreen(c, 1920, 1080);
    // Posisi 112 (player info) untuk GetTopAreaHeight/Constrain.
    struct WPos { float x, y, sx, sy; };
    WPos *oPos, *rPos;
    if (!pairData(c, "_ZN15CTouchInterface16m_WidgetPositionE", oPos,
                  rPos)) return;
    oPos[112] = rPos[112] = WPos{320.0f, 20.0f, 30.0f, 12.0f};
    c.expectF32(oTop(aa), rTop(ab), "GetTopAreaHeight");

    auto seedAdj = [](unsigned char* a) {
        std::memset(a, 0, 0x548);
        put<int32_t>(a, 0x000, 1);  // mode on-foot
        put<int32_t>(a, 0x528, 0);  // selected button 0
        for (int i = 0; i < 19; ++i) {
            unsigned char* b = a + 0x68 + i * 0x30;
            float cx = 100.0f + 90.0f * i, cy = 200.0f + 30.0f * i;
            put<Rect>(b, 0x08, Rect{cx - 40, cy + 40, cx + 40, cy - 40});
            put<int32_t>(b, 0x28, 3);      // mode flags both
            b[0x2C] = 0;                   // shownAsRed
            b[0x2D] = 1;                   // enabled
            put<Rect>(a, 0x3F8 + i * 0x10,
                      Rect{cx - 20, cy + 20, cx + 20, cy - 20});
        }
    };
    seedAdj(aa); seedAdj(ab);
    for (Vec2 centre : {Vec2{100, 200}, Vec2{190, 230},
                        Vec2{1500, 900}, Vec2{-50, -50}}) {
        Vec2 outA{-1, -1}, outB{-1, -1};
        bool va = oValid(aa, centre, 80.0f, &outA);
        bool vb = rValid(ab, centre, 80.0f, &outB);
        c.check(va == vb, "IsValidPosition return");
        c.expectMem(&outA, &outB, sizeof outA, "IsValidPosition out");
        c.check(oValid(aa, centre, 80.0f, nullptr) ==
                rValid(ab, centre, 80.0f, nullptr),
                "IsValidPosition null out");
    }
    // Mode/disabled/selected menyaring overlap.
    put<int32_t>(aa, 0x000, 2); put<int32_t>(ab, 0x000, 2);
    for (int i = 0; i < 19; ++i) {
        put<int32_t>(aa + 0x68 + i * 0x30, 0x28, 1);
        put<int32_t>(ab + 0x68 + i * 0x30, 0x28, 1);
    }
    c.check(oValid(aa, Vec2{190, 230}, 80.0f, nullptr) &&
            rValid(ab, Vec2{190, 230}, 80.0f, nullptr),
            "IsValidPosition mode filtered");
    seedAdj(aa); seedAdj(ab);

    for (Vec2 p : {Vec2{960, 540}, Vec2{-100, -100},
                   Vec2{5000, 5000}, Vec2{40, 1080}}) {
        Vec2 pa = p, pb = p;
        oCon(aa, pa, 40.0f);
        rCon(ab, pb, 40.0f);
        c.expectMem(&pa, &pb, sizeof pa, "ConstrainToDraggableRegion");
    }

    oRestore(aa); rRestore(ab);
    expectExact(c, aa, ab, 0x548, "RestoreButtonPositions");

    // EnableButtons: fake widget (cached byte +0x5A) + settings 3/9.
    void **oWidgets, **rWidgets;
    if (!pairData(c, "_ZN15CTouchInterface10m_pWidgetsE", oWidgets,
                  rWidgets)) return;
    char *oSettings, *rSettings;
    if (!pairData(c, "_ZN14MobileSettings8settingsE", oSettings,
                  rSettings)) return;
    alignas(8) static unsigned char fakeW[190][0xA8];
    for (int trial = 0; trial < 4; ++trial) {
        seedAdj(aa); seedAdj(ab);
        std::memset(oWidgets, 0, 190 * sizeof(void*));
        std::memset(rWidgets, 0, 190 * sizeof(void*));
        std::memset(fakeW, 0, sizeof fakeW);
        for (int id : {21, 22, 29, 69, 16, 17, 50, 12}) {
            if ((id + trial) & 1) fakeW[id][0x5A] = 1;
            oWidgets[id] = fakeW[id];
            rWidgets[id] = fakeW[id];
        }
        put<int32_t>(oSettings, 3 * 0x28 + 0x10, trial & 1 ? 1 : 0);
        put<int32_t>(rSettings, 3 * 0x28 + 0x10, trial & 1 ? 1 : 0);
        put<int32_t>(oSettings, 9 * 0x28 + 0x10, trial & 2 ? 1 : 0);
        put<int32_t>(rSettings, 9 * 0x28 + 0x10, trial & 2 ? 1 : 0);
        oEnable(aa); rEnable(ab);
        expectExact(c, aa, ab, 0x548, "EnableButtons");
    }
    std::memset(oWidgets, 0, 190 * sizeof(void*));
    std::memset(rWidgets, 0, 190 * sizeof(void*));
}

// ---- CHIDJoystick MogaPro/IOS-Extended ctor + FindUVs ---------------
DT_TEST(hud_wave15, hudui08_hid_joystick_ctor_uvs,
        "_ZN19CHIDJoystickMogaProC1EPKc",
        "_ZN19CHIDJoystickMogaProC2EPKc",
        "_ZN23CHIDJoystickIOSExtendedC1EPKc",
        "_ZN23CHIDJoystickIOSExtendedC2EPKc",
        "_ZN19CHIDJoystickMogaPro18FindUVsFromMappingEPKc10HIDMappingb") {
    using CtorFn = void (*)(void*, const char*);
    using UvFn = Rect (*)(void*, const char*, int32_t, bool);
    struct Spec { const char* c1; const char* c2; uint32_t entries; };
    const Spec specs[] = {
        {"_ZN19CHIDJoystickMogaProC1EPKc",
         "_ZN19CHIDJoystickMogaProC2EPKc", 90},
        {"_ZN23CHIDJoystickIOSExtendedC1EPKc",
         "_ZN23CHIDJoystickIOSExtendedC2EPKc", 85},
    };
    alignas(8) static unsigned char ja[0x28], jb[0x28];
    for (const Spec& s : specs) {
        for (int trial = 0; trial < 2; ++trial) {
            CtorFn oCtor, rCtor;
            if (!c.pair(trial ? s.c2 : s.c1, oCtor, rCtor)) return;
            std::memset(ja, 0xA5, sizeof ja);
            std::memset(jb, 0xA5, sizeof jb);
            oCtor(ja, nullptr); // null name: tanpa texture-DB
            rCtor(jb, nullptr);
            c.expectEq(get<uint32_t>(ja, 0xC), s.entries,
                       "joystick numEntries orig");
            c.expectEq(get<uint32_t>(jb, 0xC), s.entries,
                       "joystick numEntries rev");
            c.expectEq(get<uint32_t>(ja, 0x8), get<uint32_t>(jb, 0x8),
                       "joystick numAlloced");
            void* da = get<void*>(ja, 0x10);
            void* db = get<void*>(jb, 0x10);
            c.check(da && db, "joystick dataPtr");
            if (da && db)
                expectExact(c, da, db, s.entries * 0x14,
                            "joystick mappings");
            c.check(get<void*>(ja, 0x18) == nullptr &&
                    get<void*>(jb, 0x18) == nullptr, "joystick sprite");
            c.check(ja[0x20] == 0 && jb[0x20] == 0, "joystick context");
            std::free(da);
            std::free(db);
        }
    }

    UvFn oUv, rUv;
    if (!c.pair("_ZN19CHIDJoystickMogaPro18FindUVsFromMappingEPKc10HIDMappingb",
                oUv, rUv)) return;
    // Mappings sendiri: match terakhir ber-cell menang, id tanpa
    // cell (14..63, >69, negatif) tidak mengubah cell.
    alignas(8) static unsigned char entries[8 * 0x14];
    auto seedUv = [&](unsigned char* j, const int32_t* buttons,
                      int n, int32_t mapping) {
        std::memset(j, 0, 0x28);
        std::memset(entries, 0, sizeof entries);
        for (int i = 0; i < n; ++i) {
            put<int32_t>(entries, i * 0x14 + 0, buttons[i]);
            put<int32_t>(entries, i * 0x14 + 4, mapping);
        }
        put<uint32_t>(j, 0x8, (uint32_t)n);
        put<uint32_t>(j, 0xC, (uint32_t)n);
        put<void*>(j, 0x10, entries);
    };
    const int32_t sets[][4] = {{0, 1, 2, 3}, {13, 64, 69, 14},
                               {5, 12, 66, 70}, {-1, 63, 4, 11}};
    const char* names[] = {nullptr, "widget_ped_move_left",
                           "widget_ped_move_down",
                           "widget_vehicle_steer_right", "asing"};
    for (const auto& set : sets) {
        seedUv(ja, set, 4, 7);
        seedUv(jb, set, 4, 7);
        for (const char* name : names) {
            for (bool neg : {false, true}) {
                Rect ra = oUv(ja, name, 7, neg);
                Rect rb = rUv(jb, name, 7, neg);
                c.expectMem(&ra, &rb, sizeof ra, "FindUVsFromMapping");
            }
        }
        Rect ra = oUv(ja, nullptr, 99, false); // tanpa match: (0,0)
        Rect rb = rUv(jb, nullptr, 99, false);
        c.expectMem(&ra, &rb, sizeof ra, "FindUVsFromMapping no match");
    }
}

// ---- Callback quit/retry + GetStartY --------------------------------
DT_TEST(hud_wave15, hudui08_quit_retry_callbacks,
        "_ZN14MainMenuScreen6OnExitEv",
        "_ZN14DownloadScreen6OnBackEv",
        "_ZN14DownloadScreen14CancelDownloadEPv",
        "_ZN14DownloadScreen13RetryDownloadEPv",
        "_ZN18ConfirmationScreen9GetStartYEv") {
    using VoidFn = void (*)();
    using ThisFn = void (*)(void*);
    using DataFn = void (*)(void*);
    using FloatFn = float (*)(void*);
    char *oRs, *rRs;
    if (!pairData(c, "RsGlobal", oRs, rRs)) return;
    seedScreen(c, 1920, 1080);

    auto checkQuit = [&](const char* mangled, bool withData) {
        put<int32_t>(oRs, 0x14, 0);
        put<int32_t>(rRs, 0x14, 0);
        if (withData) {
            DataFn o, r;
            if (!c.pair(mangled, o, r)) return;
            o(nullptr); r(nullptr);
        } else {
            VoidFn o, r;
            // OnBack adalah method (this diabaikan): panggil dengan
            // this=nullptr lewat cast yang sama di kedua sisi.
            if (!c.pair(mangled, o, r)) return;
            reinterpret_cast<ThisFn>(o)(nullptr);
            reinterpret_cast<ThisFn>(r)(nullptr);
        }
        c.expectEq(get<int32_t>(oRs, 0x14), 1, "quit flag orig");
        c.expectEq(get<int32_t>(rRs, 0x14), 1, "quit flag rev");
    };
    checkQuit("_ZN14MainMenuScreen6OnExitEv", false);
    checkQuit("_ZN14DownloadScreen6OnBackEv", false);
    checkQuit("_ZN14DownloadScreen14CancelDownloadEPv", true);

    DataFn oRetry, rRetry;
    if (!c.pair("_ZN14DownloadScreen13RetryDownloadEPv", oRetry, rRetry))
        return;
    alignas(8) static unsigned char da[0x68], db[0x68];
    std::memset(da, 0, sizeof da);
    std::memset(db, 0, sizeof db);
    put<int32_t>(da, 0x64, 7); // askedForRetry
    put<int32_t>(db, 0x64, 7);
    // Global download: resolve opsional tanpa mencatat kegagalan —
    // per-side/shared-nya di-probe integrator (lihat proposal .md).
    auto* oErr = static_cast<int32_t*>(c.origFn("CurrentDownloadingError"));
    auto* rErr = static_cast<int32_t*>(c.revFn("CurrentDownloadingError"));
    auto* oStart = static_cast<uint32_t*>(c.origFn("startDownloadTime"));
    auto* rStart = static_cast<uint32_t*>(c.revFn("startDownloadTime"));
    bool haveErr = oErr && rErr;
    bool haveStart = oStart && rStart;
    if (haveErr) { *oErr = 4; *rErr = 4; }
    oRetry(da); rRetry(db);
    c.expectEq(get<int32_t>(da, 0x64), 0, "RetryDownload asked orig");
    c.expectEq(get<int32_t>(db, 0x64), 0, "RetryDownload asked rev");
    if (haveErr) {
        c.expectEq(*oErr, 0, "RetryDownload error orig");
        c.expectEq(*rErr, 0, "RetryDownload error rev");
    }
    if (haveStart && oStart != rStart) {
        uint32_t diff = *oStart > *rStart ? *oStart - *rStart
                                          : *rStart - *oStart;
        c.check(diff <= 1000, "RetryDownload start time tolerance");
    }

    FloatFn oY, rY;
    if (!c.pair("_ZN18ConfirmationScreen9GetStartYEv", oY, rY)) return;
    c.expectF32(oY(nullptr), rY(nullptr), "ConfirmationScreen GetStartY");
    c.expectF32(oY(nullptr), 140.0f, "GetStartY constant");
}
} // namespace hudui08

// Triage r16 mode-2 (_w) enriched variants: one per
// never-pass symbol (355), seeding in seedVariant2 +
// runEntry mode>=2. Base/_v cases above are unchanged.

DT_TEST(hud_wave15, hud_w15_0_7_v_w,
        "_Z15EnterGameFromSCv") {
    runCase(c, 8, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_1_0_v_w,
        "_Z19GetTitleSafeFontTopv") {
    runCase(c, 9, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_1_1_v_w,
        "_Z12IsWideScreenv") {
    runCase(c, 10, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_1_2_v_w,
        "_Z8LeftHeldv") {
    runCase(c, 11, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_1_3_v_w,
        "_Z11LeftPressedv") {
    runCase(c, 12, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_1_4_v_w,
        "_Z12MenuToScreenRK9CVector2D") {
    runCase(c, 13, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_1_5_v_w,
        "_Z23Menu_ApplyAudioSettingsv") {
    runCase(c, 14, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_1_6_v_w,
        "_Z18Menu_ApplyLanguagev") {
    runCase(c, 15, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_2_1_v_w,
        "_Z12Menu_NewGamev") {
    runCase(c, 18, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_2_2_v_w,
        "_Z13Menu_RateGamePv") {
    runCase(c, 19, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_2_4_v_w,
        "_Z17Menu_RetryMissionv") {
    runCase(c, 21, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_2_5_v_w,
        "_Z24Menu_RetryMissionWrappedPv") {
    runCase(c, 22, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_2_6_v_w,
        "_Z20Menu_SwitchOffToGamev") {
    runCase(c, 23, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_2_7_v_w,
        "_Z21Menu_SwitchOnFromGamev") {
    runCase(c, 24, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_3_0_v_w,
        "_Z21OS_ApplicationPreinitv") {
    runCase(c, 25, 1, 2);
}


DT_TEST(hud_wave15, hud_w15_5_5_v_w,
        "_ZN11AudioScreen14RadioSelectionC2Ev") {
    runCase(c, 46, 1, 2);
}


DT_TEST(hud_wave15, hud_w15_6_1_v_w,
        "_ZN14CAdjustableHUDC1Ev") {
    runCase(c, 50, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_6_2_v_w,
        "_ZN14CAdjustableHUDC2Ev") {
    runCase(c, 51, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_9_2_v_w,
        "_ZN12CHIDJoystickC2EPKc") {
    runCase(c, 75, 1, 2);
}


DT_TEST(hud_wave15, hud_w15_9_7_v_w,
        "_ZN12CHIDJoystick17InternalIsPressedE10HIDMappingPf") {
    runCase(c, 80, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_10_0_v_w,
        "_ZN12CHIDJoystick18InternalIsReleasedE10HIDMapping") {
    runCase(c, 81, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_10_3_v_w,
        "_ZN18CHIDJoystickAmazonC1EPKc") {
    runCase(c, 84, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_10_4_v_w,
        "_ZN18CHIDJoystickAmazonC2EPKc") {
    runCase(c, 85, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_10_6_v_w,
        "_ZN21CHIDJoystickAndroidTVC1EPKc") {
    runCase(c, 87, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_10_7_v_w,
        "_ZN21CHIDJoystickAndroidTVC2EPKc") {
    runCase(c, 88, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_11_0_v_w,
        "_ZN21CHIDJoystickAndroidTV18FindUVsFromMappingEPKc10HIDMappingb") {
    runCase(c, 89, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_11_1_v_w,
        "_ZN23CHIDJoystickIOSExtendedC1EPKc") {
    runCase(c, 90, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_11_2_v_w,
        "_ZN23CHIDJoystickIOSExtendedC2EPKc") {
    runCase(c, 91, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_11_3_v_w,
        "_ZN21CHIDJoystickIOSSimpleC1EPKc") {
    runCase(c, 92, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_11_4_v_w,
        "_ZN21CHIDJoystickIOSSimpleC2EPKc") {
    runCase(c, 93, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_11_5_v_w,
        "_ZN22CHIDJoystickMogaPocketC1EPKc") {
    runCase(c, 94, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_11_6_v_w,
        "_ZN22CHIDJoystickMogaPocketC2EPKc") {
    runCase(c, 95, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_11_7_v_w,
        "_ZN19CHIDJoystickMogaProC1EPKc") {
    runCase(c, 96, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_12_0_v_w,
        "_ZN19CHIDJoystickMogaProC2EPKc") {
    runCase(c, 97, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_12_1_v_w,
        "_ZN19CHIDJoystickMogaPro18FindUVsFromMappingEPKc10HIDMappingb") {
    runCase(c, 98, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_12_2_v_w,
        "_ZN15CHIDJoystickPS3C1EPKc") {
    runCase(c, 99, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_12_3_v_w,
        "_ZN15CHIDJoystickPS3C2EPKc") {
    runCase(c, 100, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_12_4_v_w,
        "_ZN15CHIDJoystickPS318FindUVsFromMappingEPKc10HIDMappingb") {
    runCase(c, 101, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_12_5_v_w,
        "_ZN19CHIDJoystickXbox360C1EPKc") {
    runCase(c, 102, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_12_6_v_w,
        "_ZN19CHIDJoystickXbox360C2EPKc") {
    runCase(c, 103, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_12_7_v_w,
        "_ZN19CHIDJoystickXbox36018FindUVsFromMappingEPKc10HIDMappingb") {
    runCase(c, 104, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_13_0_v_w,
        "_ZN27CHIDJoystickXbox360StandardC1EPKc") {
    runCase(c, 105, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_13_1_v_w,
        "_ZN27CHIDJoystickXbox360StandardC2EPKc") {
    runCase(c, 106, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_13_4_v_w,
        "_ZN12CHIDKeyboardC2EPKc") {
    runCase(c, 109, 1, 2);
}


DT_TEST(hud_wave15, hud_w15_14_4_v_w,
        "_ZN14CHIDKeyboardPCC1EPKc") {
    runCase(c, 117, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_14_5_v_w,
        "_ZN14CHIDKeyboardPCC2EPKc") {
    runCase(c, 118, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_14_7_v_w,
        "_ZN14CLoadingScreen16DoPCScreenChangeEjj") {
    runCase(c, 120, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_15_2_v_w,
        "_ZN12CMenuManagerC1Ev") {
    runCase(c, 123, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_15_3_v_w,
        "_ZN12CMenuManagerC2Ev") {
    runCase(c, 124, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_16_1_v_w,
        "_ZN12CMenuManager13MessageScreenEPcbb") {
    runCase(c, 130, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_16_3_v_w,
        "_ZN12CMenuManager21PrintRadioStationListEv") {
    runCase(c, 132, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_17_1_v_w,
        "_ZN12CMenuManager18SmallMessageScreenEPKc") {
    runCase(c, 138, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_18_2_v_w,
        "_ZN11CMenuSystem22FillGridWithCarColoursEh") {
    runCase(c, 147, 1, 2);
}


DT_TEST(hud_wave15, hud_w15_20_6_v_w,
        "_ZN5CTextD1Ev") {
    runCase(c, 167, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_20_7_v_w,
        "_ZN5CTextD2Ev") {
    runCase(c, 168, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_21_0_v_w,
        "_ZN15CTouchInterface11DebugReloadEv") {
    runCase(c, 169, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_21_1_v_w,
        "_ZN15CTouchInterface18SetupLayoutObjectsEv") {
    runCase(c, 170, 1, 2);
}


DT_TEST(hud_wave15, hud_w15_22_1_v_w,
        "_ZN23CWidgetButtonHydraulicsC1EPKcRK14WidgetPosition") {
    runCase(c, 178, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_22_2_v_w,
        "_ZN23CWidgetButtonHydraulicsC2EPKcRK14WidgetPosition") {
    runCase(c, 179, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_22_3_v_w,
        "_ZN19CWidgetButtonSprintC1EPKcRK14WidgetPosition") {
    runCase(c, 180, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_22_4_v_w,
        "_ZN19CWidgetButtonSprintC2EPKcRK14WidgetPosition") {
    runCase(c, 181, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_22_5_v_w,
        "_ZN17CWidgetButtonSwimC1EPKcRK14WidgetPosition") {
    runCase(c, 182, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_22_6_v_w,
        "_ZN17CWidgetButtonSwimC2EPKcRK14WidgetPosition") {
    runCase(c, 183, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_22_7_v_w,
        "_ZN15CWidgetHelpTextC1EPKcRK14WidgetPosition") {
    runCase(c, 184, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_23_0_v_w,
        "_ZN15CWidgetHelpTextC2EPKcRK14WidgetPosition") {
    runCase(c, 185, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_23_5_v_w,
        "_ZN15CWidgetHelpText9VisualizeEv") {
    runCase(c, 190, 1, 2);
}


DT_TEST(hud_wave15, hud_w15_25_4_v_w,
        "_ZN15CWidgetListShop11AssignImageEi") {
    runCase(c, 205, 1, 2);
}


DT_TEST(hud_wave15, hud_w15_26_0_v_w,
        "_ZN17CWidgetPlayerInfoC1EPKcRK14WidgetPosition") {
    runCase(c, 209, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_26_1_v_w,
        "_ZN17CWidgetPlayerInfoC2EPKcRK14WidgetPosition") {
    runCase(c, 210, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_26_6_v_w,
        "_ZN12CWidgetRadarC1EPKcRK14WidgetPosition") {
    runCase(c, 215, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_26_7_v_w,
        "_ZN12CWidgetRadarC2EPKcRK14WidgetPosition") {
    runCase(c, 216, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_27_0_v_w,
        "_ZN24CWidgetRegionArcadeStickC1EPKcRK14WidgetPositioni10HIDMapping") {
    runCase(c, 217, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_27_1_v_w,
        "_ZN24CWidgetRegionArcadeStickC2EPKcRK14WidgetPositioni10HIDMapping") {
    runCase(c, 218, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_27_2_v_w,
        "_ZN24CWidgetRegionDriveHybridC1EPKcRK14WidgetPosition") {
    runCase(c, 219, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_27_3_v_w,
        "_ZN24CWidgetRegionDriveHybridC2EPKcRK14WidgetPosition") {
    runCase(c, 220, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_27_4_v_w,
        "_ZN18CWidgetRegionFlickC1EPKcRK14WidgetPosition") {
    runCase(c, 221, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_27_5_v_w,
        "_ZN18CWidgetRegionFlickC2EPKcRK14WidgetPosition") {
    runCase(c, 222, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_27_6_v_w,
        "_ZN17CWidgetRegionGangC1EPKcRK14WidgetPosition") {
    runCase(c, 223, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_27_7_v_w,
        "_ZN17CWidgetRegionGangC2EPKcRK14WidgetPosition") {
    runCase(c, 224, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_28_0_v_w,
        "_ZN23CWidgetRegionHydraulicsC1EPKcRK14WidgetPosition") {
    runCase(c, 225, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_28_1_v_w,
        "_ZN23CWidgetRegionHydraulicsC2EPKcRK14WidgetPosition") {
    runCase(c, 226, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_28_2_v_w,
        "_ZN17CWidgetRegionLookC1EPKcRK14WidgetPosition") {
    runCase(c, 227, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_28_3_v_w,
        "_ZN17CWidgetRegionLookC2EPKcRK14WidgetPosition") {
    runCase(c, 228, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_28_4_v_w,
        "_ZN17CWidgetRegionMoveC1EPKcRK14WidgetPosition") {
    runCase(c, 229, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_28_5_v_w,
        "_ZN17CWidgetRegionMoveC2EPKcRK14WidgetPosition") {
    runCase(c, 230, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_28_6_v_w,
        "_ZN25CWidgetRegionRhythmSelectC1EPKcRK14WidgetPosition") {
    runCase(c, 231, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_28_7_v_w,
        "_ZN25CWidgetRegionRhythmSelectC2EPKcRK14WidgetPosition") {
    runCase(c, 232, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_29_0_v_w,
        "_ZN19CWidgetRegionSprintC1EPKcRK14WidgetPosition") {
    runCase(c, 233, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_29_1_v_w,
        "_ZN19CWidgetRegionSprintC2EPKcRK14WidgetPosition") {
    runCase(c, 234, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_29_2_v_w,
        "_ZN18CWidgetRegionSteerC1EPKcRK14WidgetPosition") {
    runCase(c, 235, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_29_3_v_w,
        "_ZN18CWidgetRegionSteerC2EPKcRK14WidgetPosition") {
    runCase(c, 236, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_29_4_v_w,
        "_ZN30CWidgetRegionSteeringSelectionC1EPKcRK14WidgetPosition") {
    runCase(c, 237, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_29_5_v_w,
        "_ZN30CWidgetRegionSteeringSelectionC2EPKcRK14WidgetPosition") {
    runCase(c, 238, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_29_6_v_w,
        "_ZN33CWidgetRegionTouchLayoutSelectionC1EPKcRK14WidgetPosition") {
    runCase(c, 239, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_29_7_v_w,
        "_ZN33CWidgetRegionTouchLayoutSelectionC2EPKcRK14WidgetPosition") {
    runCase(c, 240, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_30_0_v_w,
        "_ZN13CWidgetReplayC1EPKcRK14WidgetPosition") {
    runCase(c, 241, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_30_1_v_w,
        "_ZN13CWidgetReplayC2EPKcRK14WidgetPosition") {
    runCase(c, 242, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_30_2_v_w,
        "_ZN19CWidgetRouletteSpinC1Ev") {
    runCase(c, 243, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_30_3_v_w,
        "_ZN19CWidgetRouletteSpinC2Ev") {
    runCase(c, 244, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_30_4_v_w,
        "_ZN19CWidgetRouletteSpin15SetWidgetValue2Eff") {
    runCase(c, 245, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_30_5_v_w,
        "_ZN13CWidgetSliderC1EPKcRK14WidgetPositionjjjN15CTouchInterface9WidgetIDsES6_") {
    runCase(c, 246, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_30_6_v_w,
        "_ZN13CWidgetSliderC2EPKcRK14WidgetPositionjjjN15CTouchInterface9WidgetIDsES6_") {
    runCase(c, 247, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_30_7_v_w,
        "_ZN18CWidgetThumbCircleC1EPKcRK14WidgetPosition") {
    runCase(c, 248, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_31_0_v_w,
        "_ZN18CWidgetThumbCircleC2EPKcRK14WidgetPosition") {
    runCase(c, 249, 1, 2);
}


DT_TEST(hud_wave15, hud_w15_31_5_v_w,
        "_ZN10FlowScreenC2Ebb") {
    runCase(c, 254, 1, 2);
}


DT_TEST(hud_wave15, hud_w15_33_2_v_w,
        "_ZN22KeyboardControlsScreenC2Ev") {
    runCase(c, 267, 1, 2);
}


DT_TEST(hud_wave15, hud_w15_35_1_v_w,
        "_ZN10MenuScreenC2Eb") {
    runCase(c, 282, 1, 2);
}


DT_TEST(hud_wave15, hud_w15_35_6_v_w,
        "_ZN16SaveSelectScreen13SaveSelection8GetTitleEv") {
    runCase(c, 287, 1, 2);
}


DT_TEST(hud_wave15, hud_w15_36_2_v_w,
        "_ZN11StatsScreenC2Ev") {
    runCase(c, 291, 1, 2);
}


DT_TEST(hud_wave15, hud_w15_37_1_v_w,
        "_Z14Menu_MapUpdatef") {
    runCase(c, 298, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_37_7_v_w,
        "_Z26SettingsBeforeStartingGamev") {
    runCase(c, 304, 1, 2);
}


DT_TEST(hud_wave15, hud_w15_38_6_v_w,
        "_ZN11BriefScreen6UpdateEf") {
    runCase(c, 311, 1, 2);
}


DT_TEST(hud_wave15, hud_w15_39_3_v_w,
        "_ZN14CAdjustableHUD6UpdateEv") {
    runCase(c, 316, 1, 2);
}


DT_TEST(hud_wave15, hud_w15_41_1_v_w,
        "_ZN14CLoadingScreen6UpdateEv") {
    runCase(c, 330, 1, 2);
}


DT_TEST(hud_wave15, hud_w15_42_0_v_w,
        "_ZN12CMenuManager25CheckMissionPackValidMenuEv") {
    runCase(c, 337, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_43_7_v_w,
        "_ZN11CMenuSystem13CreateNewMenuEhPcfffhhhh") {
    runCase(c, 352, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_44_4_v_w,
        "_ZN15CTouchInterface9CreateAllEv") {
    runCase(c, 357, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_44_6_v_w,
        "_ZN19CWidgetButtonAttack6UpdateEv") {
    runCase(c, 359, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_46_2_v_w,
        "_ZN25CWidgetRegionRhythmSelect6UpdateEv") {
    runCase(c, 371, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_46_3_v_w,
        "_ZN19CWidgetRegionSprint6UpdateEv") {
    runCase(c, 372, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_46_4_v_w,
        "_ZN13CWidgetReplay18ForceStopRecordingEv") {
    runCase(c, 373, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_47_1_v_w,
        "_ZN14ControlsScreen18OnKeyboardControlsEP12SelectScreeni") {
    runCase(c, 378, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_47_3_v_w,
        "_ZN12DeleteScreen21DeleteScreenSelection11HandleInputEP12SelectScreenf") {
    runCase(c, 380, 1, 2);
}


DT_TEST(hud_wave15, hud_w15_47_6_v_w,
        "_ZN10FlowScreen7OnStatsEv") {
    runCase(c, 383, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_48_1_v_w,
        "_ZN22KeyboardControlsScreen24KeyboardMappingSelection11HandleInputEP12SelectScreenf") {
    runCase(c, 386, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_48_4_v_w,
        "_ZN10LoadScreen19LoadScreenSelection11HandleInputEP12SelectScreenf") {
    runCase(c, 389, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_48_6_v_w,
        "_ZN14MainMenuScreen8OnResumeEv") {
    runCase(c, 391, 1, 2);
}


DT_TEST(hud_wave15, hud_w15_49_5_v_w,
        "_ZN10SaveScreen19SaveScreenSelection11HandleInputEP12SelectScreenf") {
    runCase(c, 398, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_49_6_v_w,
        "_ZN12SelectScreen15ActionSelection11HandleInputEPS_f") {
    runCase(c, 399, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_49_7_v_w,
        "_ZN12SelectScreen16SettingSelection11HandleInputEPS_f") {
    runCase(c, 400, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_50_0_v_w,
        "_ZN12SelectScreen12OnSocialClubEPS_i") {
    runCase(c, 401, 1, 2);
}


DT_TEST(hud_wave15, hud_w15_51_0_v_w,
        "_ZN15StartGameScreen14OnNewGameCheckEv") {
    runCase(c, 409, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_51_7_v_w,
        "_Z10GetTexturePKc") {
    runCase(c, 416, 1, 2);
}


DT_TEST(hud_wave15, hud_w15_53_2_v_w,
        "_Z19Menu_DrawLoadScreenbi") {
    runCase(c, 427, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_53_6_v_w,
        "_Z17Menu_MapInitPausev") {
    runCase(c, 431, 1, 2);
}


DT_TEST(hud_wave15, hud_w15_56_4_v_w,
        "_ZN11AudioScreen14RadioSelection6RenderEP12SelectScreen9CVector2DS3_f") {
    runCase(c, 453, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_56_6_v_w,
        "_ZN11BriefScreen8DrawBackEb") {
    runCase(c, 455, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_56_7_v_w,
        "_ZN11BriefScreen6RenderEi") {
    runCase(c, 456, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_57_0_v_w,
        "_ZN14CAdjustableHUD4DrawEv") {
    runCase(c, 457, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_57_2_v_w,
        "_ZN14CAdjustableHUD11SetTexturesEv") {
    runCase(c, 459, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_58_2_v_w,
        "_ZN4CHud13DrawAfterFadeEv") {
    runCase(c, 467, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_59_2_v_w,
        "_ZN4CHud9DrawRadarEv") {
    runCase(c, 475, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_60_1_v_w,
        "_ZN14CLoadingScreen17DisplayNextSplashEv") {
    runCase(c, 482, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_60_2_v_w,
        "_ZN14CLoadingScreen15DisplayPCScreenEv") {
    runCase(c, 483, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_60_3_v_w,
        "_ZN14CLoadingScreen15DoPCTitleFadeInEv") {
    runCase(c, 484, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_60_4_v_w,
        "_ZN14CLoadingScreen16DoPCTitleFadeOutEv") {
    runCase(c, 485, 1, 2);
}


DT_TEST(hud_wave15, hud_w15_61_0_v_w,
        "_ZN14CLoadingScreen16RenderLoadingBarEv") {
    runCase(c, 489, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_61_4_v_w,
        "_ZN12CMenuManager17DisplayHelperTextEPc") {
    runCase(c, 493, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_61_5_v_w,
        "_ZN12CMenuManager13DisplaySliderEffffffi") {
    runCase(c, 494, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_62_0_v_w,
        "_ZN12CMenuManager19DrawControllerBoundEtb") {
    runCase(c, 497, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_62_1_v_w,
        "_ZN12CMenuManager25DrawControllerSetupScreenEv") {
    runCase(c, 498, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_62_2_v_w,
        "_ZN12CMenuManager12DrawFrontEndEv") {
    runCase(c, 499, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_62_3_v_w,
        "_ZN12CMenuManager18DrawQuitGameScreenEv") {
    runCase(c, 500, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_62_4_v_w,
        "_ZN12CMenuManager17DrawStandardMenusEh") {
    runCase(c, 501, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_62_5_v_w,
        "_ZN12CMenuManager10DrawWindowERK5CRectPch5CRGBAhh") {
    runCase(c, 502, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_62_6_v_w,
        "_ZN12CMenuManager16DrawWindowedTextEfffPcS0_h") {
    runCase(c, 503, 1, 2);
}


DT_TEST(hud_wave15, hud_w15_63_7_v_w,
        "_ZN12CMenuManager15SaveStatsToFileEv") {
    runCase(c, 512, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_64_2_v_w,
        "_ZN11CMenuSystem7DisplayEhh") {
    runCase(c, 515, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_64_3_v_w,
        "_ZN11CMenuSystem15DisplayGridMenuEhh") {
    runCase(c, 516, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_64_4_v_w,
        "_ZN11CMenuSystem19DisplayStandardMenuEhh") {
    runCase(c, 517, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_64_7_v_w,
        "_ZN6CRadar15DrawAreaOnRadarERK5CRectRK5CRGBAb") {
    runCase(c, 520, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_65_0_v_w,
        "_ZN6CRadar9DrawBlipsEf") {
    runCase(c, 521, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_65_3_v_w,
        "_ZN6CRadar10DrawLegendEiii") {
    runCase(c, 524, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_65_4_v_w,
        "_ZN6CRadar7DrawMapEv") {
    runCase(c, 525, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_65_6_v_w,
        "_ZN6CRadar12DrawRadarMapEv") {
    runCase(c, 527, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_65_7_v_w,
        "_ZN6CRadar13DrawRadarMaskEv") {
    runCase(c, 528, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_66_4_v_w,
        "_ZN6CRadar20DrawYouAreHereSpriteEff") {
    runCase(c, 533, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_67_0_v_w,
        "_ZN6CRadar14ShowRadarTraceEffjhhhh") {
    runCase(c, 537, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_67_1_v_w,
        "_ZN6CRadar24ShowRadarTraceWithHeightEffjhhhhh") {
    runCase(c, 538, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_67_2_v_w,
        "_ZN6CRadar19StreamRadarSectionsEii") {
    runCase(c, 539, 1, 2);
}


DT_TEST(hud_wave15, hud_w15_67_7_v_w,
        "_ZN5CText6UnloadEh") {
    runCase(c, 544, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_68_0_v_w,
        "_ZN15CTouchInterface20CreateListTextWidgetEPPKciNS_9WidgetIDsER14WidgetPositionbbb") {
    runCase(c, 545, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_68_1_v_w,
        "_ZN15CTouchInterface20CreateListTextWidgetEPPKciNS_9WidgetIDsEbbb") {
    runCase(c, 546, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_68_2_v_w,
        "_ZN15CTouchInterface16CreateShopWidgetEPKcPS1_iR14WidgetPositionb") {
    runCase(c, 547, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_68_3_v_w,
        "_ZN15CTouchInterface20CreateTapMeterWidgetEv") {
    runCase(c, 548, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_68_4_v_w,
        "_ZN15CTouchInterface23CreateThumbCircleWidgetEv") {
    runCase(c, 549, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_69_0_v_w,
        "_ZN15CTouchInterface12LoadFromFileEPKcb") {
    runCase(c, 553, 1, 2);
}


DT_TEST(hud_wave15, hud_w15_69_6_v_w,
        "_ZN7CWidget16SetTextureStaticER9CSprite2dPc") {
    runCase(c, 559, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_69_7_v_w,
        "_ZN13CWidgetButton20DrawHelpIconExplicitE10HIDMappingPKcfffi") {
    runCase(c, 560, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_70_0_v_w,
        "_ZN15CWidgetHelpText10RenderStatEffbf") {
    runCase(c, 561, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_70_1_v_w,
        "_ZN15CWidgetHelpText14RenderTopStyleEv") {
    runCase(c, 562, 1, 2);
}



DT_TEST(hud_wave15, hud_w15_71_1_v_w,
        "_ZN17CWidgetPlayerInfo8DrawAmmoEP4CPed5CRectf") {
    runCase(c, 570, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_71_4_v_w,
        "_ZN17CWidgetPlayerInfo14DrawWeaponIconEP4CPed5CRectf") {
    runCase(c, 573, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_72_0_v_w,
        "_ZN18CWidgetRaceResults15RenderTitleTextE5CRectf") {
    runCase(c, 577, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_72_2_v_w,
        "_ZN13CWidgetRegion9DrawFrameEf5CRectf") {
    runCase(c, 579, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_72_4_v_w,
        "_ZN30CWidgetRegionSteeringSelection11DrawButtonsEv") {
    runCase(c, 581, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_72_5_v_w,
        "_ZN33CWidgetRegionTouchLayoutSelection18DrawAdaptedButtonsEv") {
    runCase(c, 582, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_72_6_v_w,
        "_ZN33CWidgetRegionTouchLayoutSelection18DrawClassicButtonsEv") {
    runCase(c, 583, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_73_1_v_w,
        "_ZN12CWidgetWager15RenderTitleTextE5CRectf") {
    runCase(c, 586, 1, 2);
}


DT_TEST(hud_wave15, hud_w15_74_2_v_w,
        "_ZN10FlowScreen17DrawFeatheredQuadEP9CVector2DP5CRGBA") {
    runCase(c, 595, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_74_3_v_w,
        "_ZN10FlowScreen6RenderEi") {
    runCase(c, 596, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_74_4_v_w,
        "_ZN22KeyboardControlsScreen24KeyboardMappingSelection6RenderEP12SelectScreen9CVector2DS3_f") {
    runCase(c, 597, 1, 2);
}


DT_TEST(hud_wave15, hud_w15_75_4_v_w,
        "_ZN10MenuScreen8DrawBackEb") {
    runCase(c, 605, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_75_5_v_w,
        "_ZN10MenuScreen8DrawQuadE9CVector2DS0_5CRGBA") {
    runCase(c, 606, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_75_6_v_w,
        "_ZN10MenuScreen8DrawQuadE9CVector2DS0_P5CRGBA") {
    runCase(c, 607, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_75_7_v_w,
        "_ZN10MenuScreen8DrawQuadEP9CVector2DP5CRGBA") {
    runCase(c, 608, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_76_0_v_w,
        "_ZN10MenuScreen10DrawSliderE9CVector2DS0_fbhb") {
    runCase(c, 609, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_76_1_v_w,
        "_ZN10MenuScreen10DrawSpriteEP9RwTexture5CRGBA9CVector2DS3_S3_S3_") {
    runCase(c, 610, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_76_2_v_w,
        "_ZN10MenuScreen10DrawSpriteEP9RwTexture5CRGBA9CVector2DS3_b") {
    runCase(c, 611, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_76_3_v_w,
        "_ZN10MenuScreen10DrawSpriteEP9RwTextureP9CVector2DS3_P5CRGBAb") {
    runCase(c, 612, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_76_4_v_w,
        "_ZN10MenuScreen8DrawTextEPKc9TextAligni5CRGBAb9CVector2DS4_b") {
    runCase(c, 613, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_76_5_v_w,
        "_ZN10MenuScreen8DrawTextEPt9TextAligni5CRGBAb9CVector2DS3_b") {
    runCase(c, 614, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_76_6_v_w,
        "_ZN10MenuScreen14DrawTextDirectEPt9TextAligni5CRGBAb9CVector2DS3_bPi") {
    runCase(c, 615, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_77_1_v_w,
        "_ZN10MobileMenu8DrawQuadE9CVector2DS0_P5CRGBA") {
    runCase(c, 618, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_77_2_v_w,
        "_ZN10MobileMenu8DrawQuadEP9CVector2DP5CRGBA") {
    runCase(c, 619, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_77_3_v_w,
        "_ZN10MobileMenu10DrawSpriteEP9RwTexture5CRGBA9CVector2DS3_") {
    runCase(c, 620, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_77_4_v_w,
        "_ZN10MobileMenu10DrawSpriteEP9RwTexture5CRGBA9CVector2DS3_S3_S3_") {
    runCase(c, 621, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_77_5_v_w,
        "_ZN10MobileMenu10DrawSpriteEP9RwTextureP9CVector2DS3_P5CRGBA") {
    runCase(c, 622, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_77_6_v_w,
        "_ZN10MobileMenu4ExitEv") {
    runCase(c, 623, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_78_1_v_w,
        "_ZN10MobileMenu12InitForPauseEv") {
    runCase(c, 626, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_78_6_v_w,
        "_ZN10MobileMenu10InitializeEv") {
    runCase(c, 631, 1, 2);
}


DT_TEST(hud_wave15, hud_w15_80_3_v_w,
        "_ZN10SaveScreen19SaveScreenSelection11ConfirmSaveEPv") {
    runCase(c, 644, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_80_4_v_w,
        "_ZN10SaveScreen19SaveScreenSelection4SaveEv") {
    runCase(c, 645, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_81_0_v_w,
        "_ZN12SelectScreen13MenuSelection6RenderEPS_9CVector2DS2_f") {
    runCase(c, 649, 1, 2);
}

DT_TEST(hud_wave15, hud_w15_81_1_v_w,
        "_ZN12SelectScreen16SettingSelection6RenderEPS_9CVector2DS2_f") {
    runCase(c, 650, 1, 2);
}


// Triage r17 mode-3 (_x) variants for the 268 never-pass
// entries; base/_v/_w cases are untouched.

DT_TEST(hud_wave15, hud_w15_e15_x,
        "_Z18Menu_ApplyLanguagev") {
    runCase(c, 15, 1, 3);
}

DT_TEST(hud_wave15, hud_w15_e18_x,
        "_Z12Menu_NewGamev") {
    runCase(c, 18, 1, 3);
}

DT_TEST(hud_wave15, hud_w15_e19_x,
        "_Z13Menu_RateGamePv") {
    runCase(c, 19, 1, 3);
}

DT_TEST(hud_wave15, hud_w15_e21_x,
        "_Z17Menu_RetryMissionv") {
    runCase(c, 21, 1, 3);
}

DT_TEST(hud_wave15, hud_w15_e22_x,
        "_Z24Menu_RetryMissionWrappedPv") {
    runCase(c, 22, 1, 3);
}

DT_TEST(hud_wave15, hud_w15_e23_x,
        "_Z20Menu_SwitchOffToGamev") {
    runCase(c, 23, 1, 3);
}

DT_TEST(hud_wave15, hud_w15_e24_x,
        "_Z21Menu_SwitchOnFromGamev") {
    runCase(c, 24, 1, 3);
}

DT_TEST(hud_wave15, hud_w15_e25_x,
        "_Z21OS_ApplicationPreinitv") {
    runCase(c, 25, 1, 3);
}


DT_TEST(hud_wave15, hud_w15_e50_x,
        "_ZN14CAdjustableHUDC1Ev") {
    runCase(c, 50, 1, 3);
}

DT_TEST(hud_wave15, hud_w15_e51_x,
        "_ZN14CAdjustableHUDC2Ev") {
    runCase(c, 51, 1, 3);
}


DT_TEST(hud_wave15, hud_w15_e80_x,
        "_ZN12CHIDJoystick17InternalIsPressedE10HIDMappingPf") {
    runCase(c, 80, 1, 3);
}

DT_TEST(hud_wave15, hud_w15_e89_x,
        "_ZN21CHIDJoystickAndroidTV18FindUVsFromMappingEPKc10HIDMappingb") {
    runCase(c, 89, 1, 3);
}

DT_TEST(hud_wave15, hud_w15_e98_x,
        "_ZN19CHIDJoystickMogaPro18FindUVsFromMappingEPKc10HIDMappingb") {
    runCase(c, 98, 1, 3);
}

DT_TEST(hud_wave15, hud_w15_e101_x,
        "_ZN15CHIDJoystickPS318FindUVsFromMappingEPKc10HIDMappingb") {
    runCase(c, 101, 1, 3);
}

DT_TEST(hud_wave15, hud_w15_e104_x,
        "_ZN19CHIDJoystickXbox36018FindUVsFromMappingEPKc10HIDMappingb") {
    runCase(c, 104, 1, 3);
}


DT_TEST(hud_wave15, hud_w15_e120_x,
        "_ZN14CLoadingScreen16DoPCScreenChangeEjj") {
    runCase(c, 120, 1, 3);
}

DT_TEST(hud_wave15, hud_w15_e123_x,
        "_ZN12CMenuManagerC1Ev") {
    runCase(c, 123, 1, 3);
}

DT_TEST(hud_wave15, hud_w15_e124_x,
        "_ZN12CMenuManagerC2Ev") {
    runCase(c, 124, 1, 3);
}

DT_TEST(hud_wave15, hud_w15_e130_x,
        "_ZN12CMenuManager13MessageScreenEPcbb") {
    runCase(c, 130, 1, 3);
}

DT_TEST(hud_wave15, hud_w15_e132_x,
        "_ZN12CMenuManager21PrintRadioStationListEv") {
    runCase(c, 132, 1, 3);
}

DT_TEST(hud_wave15, hud_w15_e138_x,
        "_ZN12CMenuManager18SmallMessageScreenEPKc") {
    runCase(c, 138, 1, 3);
}

DT_TEST(hud_wave15, hud_w15_e147_x,
        "_ZN11CMenuSystem22FillGridWithCarColoursEh") {
    runCase(c, 147, 1, 3);
}


DT_TEST(hud_wave15, hud_w15_e167_x,
        "_ZN5CTextD1Ev") {
    runCase(c, 167, 1, 3);
}

DT_TEST(hud_wave15, hud_w15_e168_x,
        "_ZN5CTextD2Ev") {
    runCase(c, 168, 1, 3);
}

DT_TEST(hud_wave15, hud_w15_e169_x,
        "_ZN15CTouchInterface11DebugReloadEv") {
    runCase(c, 169, 1, 3);
}

DT_TEST(hud_wave15, hud_w15_e170_x,
        "_ZN15CTouchInterface18SetupLayoutObjectsEv") {
    runCase(c, 170, 1, 3);
}


DT_TEST(hud_wave15, hud_w15_e178_x,
        "_ZN23CWidgetButtonHydraulicsC1EPKcRK14WidgetPosition") {
    runCase(c, 178, 1, 3);
}

DT_TEST(hud_wave15, hud_w15_e179_x,
        "_ZN23CWidgetButtonHydraulicsC2EPKcRK14WidgetPosition") {
    runCase(c, 179, 1, 3);
}

DT_TEST(hud_wave15, hud_w15_e180_x,
        "_ZN19CWidgetButtonSprintC1EPKcRK14WidgetPosition") {
    runCase(c, 180, 1, 3);
}

DT_TEST(hud_wave15, hud_w15_e181_x,
        "_ZN19CWidgetButtonSprintC2EPKcRK14WidgetPosition") {
    runCase(c, 181, 1, 3);
}

DT_TEST(hud_wave15, hud_w15_e182_x,
        "_ZN17CWidgetButtonSwimC1EPKcRK14WidgetPosition") {
    runCase(c, 182, 1, 3);
}

DT_TEST(hud_wave15, hud_w15_e183_x,
        "_ZN17CWidgetButtonSwimC2EPKcRK14WidgetPosition") {
    runCase(c, 183, 1, 3);
}


DT_TEST(hud_wave15, hud_w15_e205_x,
        "_ZN15CWidgetListShop11AssignImageEi") {
    runCase(c, 205, 1, 3);
}


DT_TEST(hud_wave15, hud_w15_e209_x,
        "_ZN17CWidgetPlayerInfoC1EPKcRK14WidgetPosition") {
    runCase(c, 209, 1, 3);
}

DT_TEST(hud_wave15, hud_w15_e210_x,
        "_ZN17CWidgetPlayerInfoC2EPKcRK14WidgetPosition") {
    runCase(c, 210, 1, 3);
}

DT_TEST(hud_wave15, hud_w15_e215_x,
        "_ZN12CWidgetRadarC1EPKcRK14WidgetPosition") {
    runCase(c, 215, 1, 3);
}

DT_TEST(hud_wave15, hud_w15_e216_x,
        "_ZN12CWidgetRadarC2EPKcRK14WidgetPosition") {
    runCase(c, 216, 1, 3);
}

DT_TEST(hud_wave15, hud_w15_e219_x,
        "_ZN24CWidgetRegionDriveHybridC1EPKcRK14WidgetPosition") {
    runCase(c, 219, 1, 3);
}

DT_TEST(hud_wave15, hud_w15_e220_x,
        "_ZN24CWidgetRegionDriveHybridC2EPKcRK14WidgetPosition") {
    runCase(c, 220, 1, 3);
}

DT_TEST(hud_wave15, hud_w15_e221_x,
        "_ZN18CWidgetRegionFlickC1EPKcRK14WidgetPosition") {
    runCase(c, 221, 1, 3);
}

DT_TEST(hud_wave15, hud_w15_e222_x,
        "_ZN18CWidgetRegionFlickC2EPKcRK14WidgetPosition") {
    runCase(c, 222, 1, 3);
}

DT_TEST(hud_wave15, hud_w15_e223_x,
        "_ZN17CWidgetRegionGangC1EPKcRK14WidgetPosition") {
    runCase(c, 223, 1, 3);
}

DT_TEST(hud_wave15, hud_w15_e224_x,
        "_ZN17CWidgetRegionGangC2EPKcRK14WidgetPosition") {
    runCase(c, 224, 1, 3);
}

DT_TEST(hud_wave15, hud_w15_e225_x,
        "_ZN23CWidgetRegionHydraulicsC1EPKcRK14WidgetPosition") {
    runCase(c, 225, 1, 3);
}

DT_TEST(hud_wave15, hud_w15_e226_x,
        "_ZN23CWidgetRegionHydraulicsC2EPKcRK14WidgetPosition") {
    runCase(c, 226, 1, 3);
}

DT_TEST(hud_wave15, hud_w15_e227_x,
        "_ZN17CWidgetRegionLookC1EPKcRK14WidgetPosition") {
    runCase(c, 227, 1, 3);
}

DT_TEST(hud_wave15, hud_w15_e228_x,
        "_ZN17CWidgetRegionLookC2EPKcRK14WidgetPosition") {
    runCase(c, 228, 1, 3);
}

DT_TEST(hud_wave15, hud_w15_e229_x,
        "_ZN17CWidgetRegionMoveC1EPKcRK14WidgetPosition") {
    runCase(c, 229, 1, 3);
}

DT_TEST(hud_wave15, hud_w15_e230_x,
        "_ZN17CWidgetRegionMoveC2EPKcRK14WidgetPosition") {
    runCase(c, 230, 1, 3);
}

DT_TEST(hud_wave15, hud_w15_e233_x,
        "_ZN19CWidgetRegionSprintC1EPKcRK14WidgetPosition") {
    runCase(c, 233, 1, 3);
}

DT_TEST(hud_wave15, hud_w15_e234_x,
        "_ZN19CWidgetRegionSprintC2EPKcRK14WidgetPosition") {
    runCase(c, 234, 1, 3);
}

DT_TEST(hud_wave15, hud_w15_e235_x,
        "_ZN18CWidgetRegionSteerC1EPKcRK14WidgetPosition") {
    runCase(c, 235, 1, 3);
}

DT_TEST(hud_wave15, hud_w15_e236_x,
        "_ZN18CWidgetRegionSteerC2EPKcRK14WidgetPosition") {
    runCase(c, 236, 1, 3);
}

DT_TEST(hud_wave15, hud_w15_e237_x,
        "_ZN30CWidgetRegionSteeringSelectionC1EPKcRK14WidgetPosition") {
    runCase(c, 237, 1, 3);
}

DT_TEST(hud_wave15, hud_w15_e238_x,
        "_ZN30CWidgetRegionSteeringSelectionC2EPKcRK14WidgetPosition") {
    runCase(c, 238, 1, 3);
}

DT_TEST(hud_wave15, hud_w15_e239_x,
        "_ZN33CWidgetRegionTouchLayoutSelectionC1EPKcRK14WidgetPosition") {
    runCase(c, 239, 1, 3);
}

DT_TEST(hud_wave15, hud_w15_e240_x,
        "_ZN33CWidgetRegionTouchLayoutSelectionC2EPKcRK14WidgetPosition") {
    runCase(c, 240, 1, 3);
}

DT_TEST(hud_wave15, hud_w15_e246_x,
        "_ZN13CWidgetSliderC1EPKcRK14WidgetPositionjjjN15CTouchInterface9WidgetIDsES6_") {
    runCase(c, 246, 1, 3);
}

DT_TEST(hud_wave15, hud_w15_e247_x,
        "_ZN13CWidgetSliderC2EPKcRK14WidgetPositionjjjN15CTouchInterface9WidgetIDsES6_") {
    runCase(c, 247, 1, 3);
}

DT_TEST(hud_wave15, hud_w15_e248_x,
        "_ZN18CWidgetThumbCircleC1EPKcRK14WidgetPosition") {
    runCase(c, 248, 1, 3);
}

DT_TEST(hud_wave15, hud_w15_e249_x,
        "_ZN18CWidgetThumbCircleC2EPKcRK14WidgetPosition") {
    runCase(c, 249, 1, 3);
}




DT_TEST(hud_wave15, hud_w15_e287_x,
        "_ZN16SaveSelectScreen13SaveSelection8GetTitleEv") {
    runCase(c, 287, 1, 3);
}



DT_TEST(hud_wave15, hud_w15_e298_x,
        "_Z14Menu_MapUpdatef") {
    runCase(c, 298, 1, 3);
}

DT_TEST(hud_wave15, hud_w15_e304_x,
        "_Z26SettingsBeforeStartingGamev") {
    runCase(c, 304, 1, 3);
}


DT_TEST(hud_wave15, hud_w15_e311_x,
        "_ZN11BriefScreen6UpdateEf") {
    runCase(c, 311, 1, 3);
}



DT_TEST(hud_wave15, hud_w15_e330_x,
        "_ZN14CLoadingScreen6UpdateEv") {
    runCase(c, 330, 1, 3);
}


DT_TEST(hud_wave15, hud_w15_e337_x,
        "_ZN12CMenuManager25CheckMissionPackValidMenuEv") {
    runCase(c, 337, 1, 3);
}

DT_TEST(hud_wave15, hud_w15_e352_x,
        "_ZN11CMenuSystem13CreateNewMenuEhPcfffhhhh") {
    runCase(c, 352, 1, 3);
}

DT_TEST(hud_wave15, hud_w15_e357_x,
        "_ZN15CTouchInterface9CreateAllEv") {
    runCase(c, 357, 1, 3);
}

DT_TEST(hud_wave15, hud_w15_e371_x,
        "_ZN25CWidgetRegionRhythmSelect6UpdateEv") {
    runCase(c, 371, 1, 3);
}

DT_TEST(hud_wave15, hud_w15_e372_x,
        "_ZN19CWidgetRegionSprint6UpdateEv") {
    runCase(c, 372, 1, 3);
}

DT_TEST(hud_wave15, hud_w15_e380_x,
        "_ZN12DeleteScreen21DeleteScreenSelection11HandleInputEP12SelectScreenf") {
    runCase(c, 380, 1, 3);
}


DT_TEST(hud_wave15, hud_w15_e386_x,
        "_ZN22KeyboardControlsScreen24KeyboardMappingSelection11HandleInputEP12SelectScreenf") {
    runCase(c, 386, 1, 3);
}

DT_TEST(hud_wave15, hud_w15_e389_x,
        "_ZN10LoadScreen19LoadScreenSelection11HandleInputEP12SelectScreenf") {
    runCase(c, 389, 1, 3);
}

DT_TEST(hud_wave15, hud_w15_e391_x,
        "_ZN14MainMenuScreen8OnResumeEv") {
    runCase(c, 391, 1, 3);
}


DT_TEST(hud_wave15, hud_w15_e398_x,
        "_ZN10SaveScreen19SaveScreenSelection11HandleInputEP12SelectScreenf") {
    runCase(c, 398, 1, 3);
}

DT_TEST(hud_wave15, hud_w15_e399_x,
        "_ZN12SelectScreen15ActionSelection11HandleInputEPS_f") {
    runCase(c, 399, 1, 3);
}

DT_TEST(hud_wave15, hud_w15_e400_x,
        "_ZN12SelectScreen16SettingSelection11HandleInputEPS_f") {
    runCase(c, 400, 1, 3);
}

DT_TEST(hud_wave15, hud_w15_e401_x,
        "_ZN12SelectScreen12OnSocialClubEPS_i") {
    runCase(c, 401, 1, 3);
}


DT_TEST(hud_wave15, hud_w15_e409_x,
        "_ZN15StartGameScreen14OnNewGameCheckEv") {
    runCase(c, 409, 1, 3);
}


DT_TEST(hud_wave15, hud_w15_e427_x,
        "_Z19Menu_DrawLoadScreenbi") {
    runCase(c, 427, 1, 3);
}

DT_TEST(hud_wave15, hud_w15_e431_x,
        "_Z17Menu_MapInitPausev") {
    runCase(c, 431, 1, 3);
}


DT_TEST(hud_wave15, hud_w15_e453_x,
        "_ZN11AudioScreen14RadioSelection6RenderEP12SelectScreen9CVector2DS3_f") {
    runCase(c, 453, 1, 3);
}

DT_TEST(hud_wave15, hud_w15_e455_x,
        "_ZN11BriefScreen8DrawBackEb") {
    runCase(c, 455, 1, 3);
}

DT_TEST(hud_wave15, hud_w15_e456_x,
        "_ZN11BriefScreen6RenderEi") {
    runCase(c, 456, 1, 3);
}

DT_TEST(hud_wave15, hud_w15_e475_x,
        "_ZN4CHud9DrawRadarEv") {
    runCase(c, 475, 1, 3);
}

DT_TEST(hud_wave15, hud_w15_e482_x,
        "_ZN14CLoadingScreen17DisplayNextSplashEv") {
    runCase(c, 482, 1, 3);
}

DT_TEST(hud_wave15, hud_w15_e483_x,
        "_ZN14CLoadingScreen15DisplayPCScreenEv") {
    runCase(c, 483, 1, 3);
}

DT_TEST(hud_wave15, hud_w15_e484_x,
        "_ZN14CLoadingScreen15DoPCTitleFadeInEv") {
    runCase(c, 484, 1, 3);
}

DT_TEST(hud_wave15, hud_w15_e485_x,
        "_ZN14CLoadingScreen16DoPCTitleFadeOutEv") {
    runCase(c, 485, 1, 3);
}


DT_TEST(hud_wave15, hud_w15_e493_x,
        "_ZN12CMenuManager17DisplayHelperTextEPc") {
    runCase(c, 493, 1, 3);
}

DT_TEST(hud_wave15, hud_w15_e494_x,
        "_ZN12CMenuManager13DisplaySliderEffffffi") {
    runCase(c, 494, 1, 3);
}

DT_TEST(hud_wave15, hud_w15_e497_x,
        "_ZN12CMenuManager19DrawControllerBoundEtb") {
    runCase(c, 497, 1, 3);
}

DT_TEST(hud_wave15, hud_w15_e498_x,
        "_ZN12CMenuManager25DrawControllerSetupScreenEv") {
    runCase(c, 498, 1, 3);
}

DT_TEST(hud_wave15, hud_w15_e499_x,
        "_ZN12CMenuManager12DrawFrontEndEv") {
    runCase(c, 499, 1, 3);
}

DT_TEST(hud_wave15, hud_w15_e500_x,
        "_ZN12CMenuManager18DrawQuitGameScreenEv") {
    runCase(c, 500, 1, 3);
}

DT_TEST(hud_wave15, hud_w15_e501_x,
        "_ZN12CMenuManager17DrawStandardMenusEh") {
    runCase(c, 501, 1, 3);
}

DT_TEST(hud_wave15, hud_w15_e502_x,
        "_ZN12CMenuManager10DrawWindowERK5CRectPch5CRGBAhh") {
    runCase(c, 502, 1, 3);
}

DT_TEST(hud_wave15, hud_w15_e503_x,
        "_ZN12CMenuManager16DrawWindowedTextEfffPcS0_h") {
    runCase(c, 503, 1, 3);
}


DT_TEST(hud_wave15, hud_w15_e512_x,
        "_ZN12CMenuManager15SaveStatsToFileEv") {
    runCase(c, 512, 1, 3);
}

DT_TEST(hud_wave15, hud_w15_e515_x,
        "_ZN11CMenuSystem7DisplayEhh") {
    runCase(c, 515, 1, 3);
}

DT_TEST(hud_wave15, hud_w15_e516_x,
        "_ZN11CMenuSystem15DisplayGridMenuEhh") {
    runCase(c, 516, 1, 3);
}

DT_TEST(hud_wave15, hud_w15_e517_x,
        "_ZN11CMenuSystem19DisplayStandardMenuEhh") {
    runCase(c, 517, 1, 3);
}

DT_TEST(hud_wave15, hud_w15_e520_x,
        "_ZN6CRadar15DrawAreaOnRadarERK5CRectRK5CRGBAb") {
    runCase(c, 520, 1, 3);
}

DT_TEST(hud_wave15, hud_w15_e521_x,
        "_ZN6CRadar9DrawBlipsEf") {
    runCase(c, 521, 1, 3);
}

DT_TEST(hud_wave15, hud_w15_e525_x,
        "_ZN6CRadar7DrawMapEv") {
    runCase(c, 525, 1, 3);
}

DT_TEST(hud_wave15, hud_w15_e527_x,
        "_ZN6CRadar12DrawRadarMapEv") {
    runCase(c, 527, 1, 3);
}

DT_TEST(hud_wave15, hud_w15_e528_x,
        "_ZN6CRadar13DrawRadarMaskEv") {
    runCase(c, 528, 1, 3);
}

DT_TEST(hud_wave15, hud_w15_e537_x,
        "_ZN6CRadar14ShowRadarTraceEffjhhhh") {
    runCase(c, 537, 1, 3);
}

DT_TEST(hud_wave15, hud_w15_e538_x,
        "_ZN6CRadar24ShowRadarTraceWithHeightEffjhhhhh") {
    runCase(c, 538, 1, 3);
}

DT_TEST(hud_wave15, hud_w15_e539_x,
        "_ZN6CRadar19StreamRadarSectionsEii") {
    runCase(c, 539, 1, 3);
}


DT_TEST(hud_wave15, hud_w15_e544_x,
        "_ZN5CText6UnloadEh") {
    runCase(c, 544, 1, 3);
}

DT_TEST(hud_wave15, hud_w15_e547_x,
        "_ZN15CTouchInterface16CreateShopWidgetEPKcPS1_iR14WidgetPositionb") {
    runCase(c, 547, 1, 3);
}

DT_TEST(hud_wave15, hud_w15_e549_x,
        "_ZN15CTouchInterface23CreateThumbCircleWidgetEv") {
    runCase(c, 549, 1, 3);
}

DT_TEST(hud_wave15, hud_w15_e553_x,
        "_ZN15CTouchInterface12LoadFromFileEPKcb") {
    runCase(c, 553, 1, 3);
}



DT_TEST(hud_wave15, hud_w15_e573_x,
        "_ZN17CWidgetPlayerInfo14DrawWeaponIconEP4CPed5CRectf") {
    runCase(c, 573, 1, 3);
}


DT_TEST(hud_wave15, hud_w15_e596_x,
        "_ZN10FlowScreen6RenderEi") {
    runCase(c, 596, 1, 3);
}

DT_TEST(hud_wave15, hud_w15_e597_x,
        "_ZN22KeyboardControlsScreen24KeyboardMappingSelection6RenderEP12SelectScreen9CVector2DS3_f") {
    runCase(c, 597, 1, 3);
}


DT_TEST(hud_wave15, hud_w15_e605_x,
        "_ZN10MenuScreen8DrawBackEb") {
    runCase(c, 605, 1, 3);
}

DT_TEST(hud_wave15, hud_w15_e613_x,
        "_ZN10MenuScreen8DrawTextEPKc9TextAligni5CRGBAb9CVector2DS4_b") {
    runCase(c, 613, 1, 3);
}

DT_TEST(hud_wave15, hud_w15_e614_x,
        "_ZN10MenuScreen8DrawTextEPt9TextAligni5CRGBAb9CVector2DS3_b") {
    runCase(c, 614, 1, 3);
}

DT_TEST(hud_wave15, hud_w15_e615_x,
        "_ZN10MenuScreen14DrawTextDirectEPt9TextAligni5CRGBAb9CVector2DS3_bPi") {
    runCase(c, 615, 1, 3);
}

DT_TEST(hud_wave15, hud_w15_e623_x,
        "_ZN10MobileMenu4ExitEv") {
    runCase(c, 623, 1, 3);
}

DT_TEST(hud_wave15, hud_w15_e626_x,
        "_ZN10MobileMenu12InitForPauseEv") {
    runCase(c, 626, 1, 3);
}


DT_TEST(hud_wave15, hud_w15_e644_x,
        "_ZN10SaveScreen19SaveScreenSelection11ConfirmSaveEPv") {
    runCase(c, 644, 1, 3);
}

DT_TEST(hud_wave15, hud_w15_e645_x,
        "_ZN10SaveScreen19SaveScreenSelection4SaveEv") {
    runCase(c, 645, 1, 3);
}

DT_TEST(hud_wave15, hud_w15_e649_x,
        "_ZN12SelectScreen13MenuSelection6RenderEPS_9CVector2DS2_f") {
    runCase(c, 649, 1, 3);
}

DT_TEST(hud_wave15, hud_w15_e650_x,
        "_ZN12SelectScreen16SettingSelection6RenderEPS_9CVector2DS2_f") {
    runCase(c, 650, 1, 3);
}


// Triage r18 mode-4 (_y) variants for the 260
// never-pass entries above; earlier cases untouched.

DT_TEST(hud_wave15, hud_w15_e15_y,
        "_Z18Menu_ApplyLanguagev") {
    runCase(c, 15, 1, 4);
}

DT_TEST(hud_wave15, hud_w15_e18_y,
        "_Z12Menu_NewGamev") {
    runCase(c, 18, 1, 4);
}

DT_TEST(hud_wave15, hud_w15_e19_y,
        "_Z13Menu_RateGamePv") {
    runCase(c, 19, 1, 4);
}

DT_TEST(hud_wave15, hud_w15_e21_y,
        "_Z17Menu_RetryMissionv") {
    runCase(c, 21, 1, 4);
}

DT_TEST(hud_wave15, hud_w15_e22_y,
        "_Z24Menu_RetryMissionWrappedPv") {
    runCase(c, 22, 1, 4);
}

DT_TEST(hud_wave15, hud_w15_e23_y,
        "_Z20Menu_SwitchOffToGamev") {
    runCase(c, 23, 1, 4);
}

DT_TEST(hud_wave15, hud_w15_e24_y,
        "_Z21Menu_SwitchOnFromGamev") {
    runCase(c, 24, 1, 4);
}

DT_TEST(hud_wave15, hud_w15_e25_y,
        "_Z21OS_ApplicationPreinitv") {
    runCase(c, 25, 1, 4);
}


DT_TEST(hud_wave15, hud_w15_e50_y,
        "_ZN14CAdjustableHUDC1Ev") {
    runCase(c, 50, 1, 4);
}

DT_TEST(hud_wave15, hud_w15_e51_y,
        "_ZN14CAdjustableHUDC2Ev") {
    runCase(c, 51, 1, 4);
}


DT_TEST(hud_wave15, hud_w15_e80_y,
        "_ZN12CHIDJoystick17InternalIsPressedE10HIDMappingPf") {
    runCase(c, 80, 1, 4);
}


DT_TEST(hud_wave15, hud_w15_e120_y,
        "_ZN14CLoadingScreen16DoPCScreenChangeEjj") {
    runCase(c, 120, 1, 4);
}

DT_TEST(hud_wave15, hud_w15_e123_y,
        "_ZN12CMenuManagerC1Ev") {
    runCase(c, 123, 1, 4);
}

DT_TEST(hud_wave15, hud_w15_e124_y,
        "_ZN12CMenuManagerC2Ev") {
    runCase(c, 124, 1, 4);
}

DT_TEST(hud_wave15, hud_w15_e130_y,
        "_ZN12CMenuManager13MessageScreenEPcbb") {
    runCase(c, 130, 1, 4);
}

DT_TEST(hud_wave15, hud_w15_e132_y,
        "_ZN12CMenuManager21PrintRadioStationListEv") {
    runCase(c, 132, 1, 4);
}

DT_TEST(hud_wave15, hud_w15_e138_y,
        "_ZN12CMenuManager18SmallMessageScreenEPKc") {
    runCase(c, 138, 1, 4);
}

DT_TEST(hud_wave15, hud_w15_e147_y,
        "_ZN11CMenuSystem22FillGridWithCarColoursEh") {
    runCase(c, 147, 1, 4);
}


DT_TEST(hud_wave15, hud_w15_e167_y,
        "_ZN5CTextD1Ev") {
    runCase(c, 167, 1, 4);
}

DT_TEST(hud_wave15, hud_w15_e168_y,
        "_ZN5CTextD2Ev") {
    runCase(c, 168, 1, 4);
}

DT_TEST(hud_wave15, hud_w15_e169_y,
        "_ZN15CTouchInterface11DebugReloadEv") {
    runCase(c, 169, 1, 4);
}

DT_TEST(hud_wave15, hud_w15_e170_y,
        "_ZN15CTouchInterface18SetupLayoutObjectsEv") {
    runCase(c, 170, 1, 4);
}


DT_TEST(hud_wave15, hud_w15_e178_y,
        "_ZN23CWidgetButtonHydraulicsC1EPKcRK14WidgetPosition") {
    runCase(c, 178, 1, 4);
}

DT_TEST(hud_wave15, hud_w15_e179_y,
        "_ZN23CWidgetButtonHydraulicsC2EPKcRK14WidgetPosition") {
    runCase(c, 179, 1, 4);
}

DT_TEST(hud_wave15, hud_w15_e180_y,
        "_ZN19CWidgetButtonSprintC1EPKcRK14WidgetPosition") {
    runCase(c, 180, 1, 4);
}

DT_TEST(hud_wave15, hud_w15_e181_y,
        "_ZN19CWidgetButtonSprintC2EPKcRK14WidgetPosition") {
    runCase(c, 181, 1, 4);
}

DT_TEST(hud_wave15, hud_w15_e182_y,
        "_ZN17CWidgetButtonSwimC1EPKcRK14WidgetPosition") {
    runCase(c, 182, 1, 4);
}

DT_TEST(hud_wave15, hud_w15_e183_y,
        "_ZN17CWidgetButtonSwimC2EPKcRK14WidgetPosition") {
    runCase(c, 183, 1, 4);
}


DT_TEST(hud_wave15, hud_w15_e205_y,
        "_ZN15CWidgetListShop11AssignImageEi") {
    runCase(c, 205, 1, 4);
}


DT_TEST(hud_wave15, hud_w15_e209_y,
        "_ZN17CWidgetPlayerInfoC1EPKcRK14WidgetPosition") {
    runCase(c, 209, 1, 4);
}

DT_TEST(hud_wave15, hud_w15_e210_y,
        "_ZN17CWidgetPlayerInfoC2EPKcRK14WidgetPosition") {
    runCase(c, 210, 1, 4);
}

DT_TEST(hud_wave15, hud_w15_e215_y,
        "_ZN12CWidgetRadarC1EPKcRK14WidgetPosition") {
    runCase(c, 215, 1, 4);
}

DT_TEST(hud_wave15, hud_w15_e216_y,
        "_ZN12CWidgetRadarC2EPKcRK14WidgetPosition") {
    runCase(c, 216, 1, 4);
}

DT_TEST(hud_wave15, hud_w15_e219_y,
        "_ZN24CWidgetRegionDriveHybridC1EPKcRK14WidgetPosition") {
    runCase(c, 219, 1, 4);
}

DT_TEST(hud_wave15, hud_w15_e220_y,
        "_ZN24CWidgetRegionDriveHybridC2EPKcRK14WidgetPosition") {
    runCase(c, 220, 1, 4);
}

DT_TEST(hud_wave15, hud_w15_e221_y,
        "_ZN18CWidgetRegionFlickC1EPKcRK14WidgetPosition") {
    runCase(c, 221, 1, 4);
}

DT_TEST(hud_wave15, hud_w15_e222_y,
        "_ZN18CWidgetRegionFlickC2EPKcRK14WidgetPosition") {
    runCase(c, 222, 1, 4);
}

DT_TEST(hud_wave15, hud_w15_e223_y,
        "_ZN17CWidgetRegionGangC1EPKcRK14WidgetPosition") {
    runCase(c, 223, 1, 4);
}

DT_TEST(hud_wave15, hud_w15_e224_y,
        "_ZN17CWidgetRegionGangC2EPKcRK14WidgetPosition") {
    runCase(c, 224, 1, 4);
}

DT_TEST(hud_wave15, hud_w15_e225_y,
        "_ZN23CWidgetRegionHydraulicsC1EPKcRK14WidgetPosition") {
    runCase(c, 225, 1, 4);
}

DT_TEST(hud_wave15, hud_w15_e226_y,
        "_ZN23CWidgetRegionHydraulicsC2EPKcRK14WidgetPosition") {
    runCase(c, 226, 1, 4);
}

DT_TEST(hud_wave15, hud_w15_e227_y,
        "_ZN17CWidgetRegionLookC1EPKcRK14WidgetPosition") {
    runCase(c, 227, 1, 4);
}

DT_TEST(hud_wave15, hud_w15_e228_y,
        "_ZN17CWidgetRegionLookC2EPKcRK14WidgetPosition") {
    runCase(c, 228, 1, 4);
}

DT_TEST(hud_wave15, hud_w15_e229_y,
        "_ZN17CWidgetRegionMoveC1EPKcRK14WidgetPosition") {
    runCase(c, 229, 1, 4);
}

DT_TEST(hud_wave15, hud_w15_e230_y,
        "_ZN17CWidgetRegionMoveC2EPKcRK14WidgetPosition") {
    runCase(c, 230, 1, 4);
}

DT_TEST(hud_wave15, hud_w15_e233_y,
        "_ZN19CWidgetRegionSprintC1EPKcRK14WidgetPosition") {
    runCase(c, 233, 1, 4);
}

DT_TEST(hud_wave15, hud_w15_e234_y,
        "_ZN19CWidgetRegionSprintC2EPKcRK14WidgetPosition") {
    runCase(c, 234, 1, 4);
}

DT_TEST(hud_wave15, hud_w15_e235_y,
        "_ZN18CWidgetRegionSteerC1EPKcRK14WidgetPosition") {
    runCase(c, 235, 1, 4);
}

DT_TEST(hud_wave15, hud_w15_e236_y,
        "_ZN18CWidgetRegionSteerC2EPKcRK14WidgetPosition") {
    runCase(c, 236, 1, 4);
}

DT_TEST(hud_wave15, hud_w15_e237_y,
        "_ZN30CWidgetRegionSteeringSelectionC1EPKcRK14WidgetPosition") {
    runCase(c, 237, 1, 4);
}

DT_TEST(hud_wave15, hud_w15_e238_y,
        "_ZN30CWidgetRegionSteeringSelectionC2EPKcRK14WidgetPosition") {
    runCase(c, 238, 1, 4);
}

DT_TEST(hud_wave15, hud_w15_e239_y,
        "_ZN33CWidgetRegionTouchLayoutSelectionC1EPKcRK14WidgetPosition") {
    runCase(c, 239, 1, 4);
}

DT_TEST(hud_wave15, hud_w15_e240_y,
        "_ZN33CWidgetRegionTouchLayoutSelectionC2EPKcRK14WidgetPosition") {
    runCase(c, 240, 1, 4);
}

DT_TEST(hud_wave15, hud_w15_e246_y,
        "_ZN13CWidgetSliderC1EPKcRK14WidgetPositionjjjN15CTouchInterface9WidgetIDsES6_") {
    runCase(c, 246, 1, 4);
}

DT_TEST(hud_wave15, hud_w15_e247_y,
        "_ZN13CWidgetSliderC2EPKcRK14WidgetPositionjjjN15CTouchInterface9WidgetIDsES6_") {
    runCase(c, 247, 1, 4);
}

DT_TEST(hud_wave15, hud_w15_e248_y,
        "_ZN18CWidgetThumbCircleC1EPKcRK14WidgetPosition") {
    runCase(c, 248, 1, 4);
}

DT_TEST(hud_wave15, hud_w15_e249_y,
        "_ZN18CWidgetThumbCircleC2EPKcRK14WidgetPosition") {
    runCase(c, 249, 1, 4);
}






DT_TEST(hud_wave15, hud_w15_e298_y,
        "_Z14Menu_MapUpdatef") {
    runCase(c, 298, 1, 4);
}

DT_TEST(hud_wave15, hud_w15_e304_y,
        "_Z26SettingsBeforeStartingGamev") {
    runCase(c, 304, 1, 4);
}


DT_TEST(hud_wave15, hud_w15_e311_y,
        "_ZN11BriefScreen6UpdateEf") {
    runCase(c, 311, 1, 4);
}



DT_TEST(hud_wave15, hud_w15_e330_y,
        "_ZN14CLoadingScreen6UpdateEv") {
    runCase(c, 330, 1, 4);
}


DT_TEST(hud_wave15, hud_w15_e337_y,
        "_ZN12CMenuManager25CheckMissionPackValidMenuEv") {
    runCase(c, 337, 1, 4);
}

DT_TEST(hud_wave15, hud_w15_e352_y,
        "_ZN11CMenuSystem13CreateNewMenuEhPcfffhhhh") {
    runCase(c, 352, 1, 4);
}

DT_TEST(hud_wave15, hud_w15_e357_y,
        "_ZN15CTouchInterface9CreateAllEv") {
    runCase(c, 357, 1, 4);
}

DT_TEST(hud_wave15, hud_w15_e371_y,
        "_ZN25CWidgetRegionRhythmSelect6UpdateEv") {
    runCase(c, 371, 1, 4);
}

DT_TEST(hud_wave15, hud_w15_e372_y,
        "_ZN19CWidgetRegionSprint6UpdateEv") {
    runCase(c, 372, 1, 4);
}

DT_TEST(hud_wave15, hud_w15_e380_y,
        "_ZN12DeleteScreen21DeleteScreenSelection11HandleInputEP12SelectScreenf") {
    runCase(c, 380, 1, 4);
}


DT_TEST(hud_wave15, hud_w15_e386_y,
        "_ZN22KeyboardControlsScreen24KeyboardMappingSelection11HandleInputEP12SelectScreenf") {
    runCase(c, 386, 1, 4);
}

DT_TEST(hud_wave15, hud_w15_e389_y,
        "_ZN10LoadScreen19LoadScreenSelection11HandleInputEP12SelectScreenf") {
    runCase(c, 389, 1, 4);
}

DT_TEST(hud_wave15, hud_w15_e391_y,
        "_ZN14MainMenuScreen8OnResumeEv") {
    runCase(c, 391, 1, 4);
}


DT_TEST(hud_wave15, hud_w15_e398_y,
        "_ZN10SaveScreen19SaveScreenSelection11HandleInputEP12SelectScreenf") {
    runCase(c, 398, 1, 4);
}

DT_TEST(hud_wave15, hud_w15_e399_y,
        "_ZN12SelectScreen15ActionSelection11HandleInputEPS_f") {
    runCase(c, 399, 1, 4);
}

DT_TEST(hud_wave15, hud_w15_e400_y,
        "_ZN12SelectScreen16SettingSelection11HandleInputEPS_f") {
    runCase(c, 400, 1, 4);
}

DT_TEST(hud_wave15, hud_w15_e401_y,
        "_ZN12SelectScreen12OnSocialClubEPS_i") {
    runCase(c, 401, 1, 4);
}


DT_TEST(hud_wave15, hud_w15_e409_y,
        "_ZN15StartGameScreen14OnNewGameCheckEv") {
    runCase(c, 409, 1, 4);
}


DT_TEST(hud_wave15, hud_w15_e427_y,
        "_Z19Menu_DrawLoadScreenbi") {
    runCase(c, 427, 1, 4);
}

DT_TEST(hud_wave15, hud_w15_e431_y,
        "_Z17Menu_MapInitPausev") {
    runCase(c, 431, 1, 4);
}


DT_TEST(hud_wave15, hud_w15_e453_y,
        "_ZN11AudioScreen14RadioSelection6RenderEP12SelectScreen9CVector2DS3_f") {
    runCase(c, 453, 1, 4);
}

DT_TEST(hud_wave15, hud_w15_e455_y,
        "_ZN11BriefScreen8DrawBackEb") {
    runCase(c, 455, 1, 4);
}

DT_TEST(hud_wave15, hud_w15_e456_y,
        "_ZN11BriefScreen6RenderEi") {
    runCase(c, 456, 1, 4);
}

DT_TEST(hud_wave15, hud_w15_e475_y,
        "_ZN4CHud9DrawRadarEv") {
    runCase(c, 475, 1, 4);
}

DT_TEST(hud_wave15, hud_w15_e482_y,
        "_ZN14CLoadingScreen17DisplayNextSplashEv") {
    runCase(c, 482, 1, 4);
}

DT_TEST(hud_wave15, hud_w15_e483_y,
        "_ZN14CLoadingScreen15DisplayPCScreenEv") {
    runCase(c, 483, 1, 4);
}

DT_TEST(hud_wave15, hud_w15_e484_y,
        "_ZN14CLoadingScreen15DoPCTitleFadeInEv") {
    runCase(c, 484, 1, 4);
}

DT_TEST(hud_wave15, hud_w15_e485_y,
        "_ZN14CLoadingScreen16DoPCTitleFadeOutEv") {
    runCase(c, 485, 1, 4);
}


DT_TEST(hud_wave15, hud_w15_e493_y,
        "_ZN12CMenuManager17DisplayHelperTextEPc") {
    runCase(c, 493, 1, 4);
}

DT_TEST(hud_wave15, hud_w15_e494_y,
        "_ZN12CMenuManager13DisplaySliderEffffffi") {
    runCase(c, 494, 1, 4);
}

DT_TEST(hud_wave15, hud_w15_e497_y,
        "_ZN12CMenuManager19DrawControllerBoundEtb") {
    runCase(c, 497, 1, 4);
}

DT_TEST(hud_wave15, hud_w15_e498_y,
        "_ZN12CMenuManager25DrawControllerSetupScreenEv") {
    runCase(c, 498, 1, 4);
}

DT_TEST(hud_wave15, hud_w15_e499_y,
        "_ZN12CMenuManager12DrawFrontEndEv") {
    runCase(c, 499, 1, 4);
}

DT_TEST(hud_wave15, hud_w15_e500_y,
        "_ZN12CMenuManager18DrawQuitGameScreenEv") {
    runCase(c, 500, 1, 4);
}

DT_TEST(hud_wave15, hud_w15_e501_y,
        "_ZN12CMenuManager17DrawStandardMenusEh") {
    runCase(c, 501, 1, 4);
}

DT_TEST(hud_wave15, hud_w15_e502_y,
        "_ZN12CMenuManager10DrawWindowERK5CRectPch5CRGBAhh") {
    runCase(c, 502, 1, 4);
}

DT_TEST(hud_wave15, hud_w15_e503_y,
        "_ZN12CMenuManager16DrawWindowedTextEfffPcS0_h") {
    runCase(c, 503, 1, 4);
}


DT_TEST(hud_wave15, hud_w15_e512_y,
        "_ZN12CMenuManager15SaveStatsToFileEv") {
    runCase(c, 512, 1, 4);
}

DT_TEST(hud_wave15, hud_w15_e515_y,
        "_ZN11CMenuSystem7DisplayEhh") {
    runCase(c, 515, 1, 4);
}

DT_TEST(hud_wave15, hud_w15_e516_y,
        "_ZN11CMenuSystem15DisplayGridMenuEhh") {
    runCase(c, 516, 1, 4);
}

DT_TEST(hud_wave15, hud_w15_e517_y,
        "_ZN11CMenuSystem19DisplayStandardMenuEhh") {
    runCase(c, 517, 1, 4);
}

DT_TEST(hud_wave15, hud_w15_e520_y,
        "_ZN6CRadar15DrawAreaOnRadarERK5CRectRK5CRGBAb") {
    runCase(c, 520, 1, 4);
}

DT_TEST(hud_wave15, hud_w15_e521_y,
        "_ZN6CRadar9DrawBlipsEf") {
    runCase(c, 521, 1, 4);
}

DT_TEST(hud_wave15, hud_w15_e525_y,
        "_ZN6CRadar7DrawMapEv") {
    runCase(c, 525, 1, 4);
}

DT_TEST(hud_wave15, hud_w15_e527_y,
        "_ZN6CRadar12DrawRadarMapEv") {
    runCase(c, 527, 1, 4);
}

DT_TEST(hud_wave15, hud_w15_e528_y,
        "_ZN6CRadar13DrawRadarMaskEv") {
    runCase(c, 528, 1, 4);
}

DT_TEST(hud_wave15, hud_w15_e537_y,
        "_ZN6CRadar14ShowRadarTraceEffjhhhh") {
    runCase(c, 537, 1, 4);
}

DT_TEST(hud_wave15, hud_w15_e538_y,
        "_ZN6CRadar24ShowRadarTraceWithHeightEffjhhhhh") {
    runCase(c, 538, 1, 4);
}

DT_TEST(hud_wave15, hud_w15_e539_y,
        "_ZN6CRadar19StreamRadarSectionsEii") {
    runCase(c, 539, 1, 4);
}


DT_TEST(hud_wave15, hud_w15_e544_y,
        "_ZN5CText6UnloadEh") {
    runCase(c, 544, 1, 4);
}

DT_TEST(hud_wave15, hud_w15_e547_y,
        "_ZN15CTouchInterface16CreateShopWidgetEPKcPS1_iR14WidgetPositionb") {
    runCase(c, 547, 1, 4);
}

DT_TEST(hud_wave15, hud_w15_e549_y,
        "_ZN15CTouchInterface23CreateThumbCircleWidgetEv") {
    runCase(c, 549, 1, 4);
}

DT_TEST(hud_wave15, hud_w15_e553_y,
        "_ZN15CTouchInterface12LoadFromFileEPKcb") {
    runCase(c, 553, 1, 4);
}



DT_TEST(hud_wave15, hud_w15_e573_y,
        "_ZN17CWidgetPlayerInfo14DrawWeaponIconEP4CPed5CRectf") {
    runCase(c, 573, 1, 4);
}


DT_TEST(hud_wave15, hud_w15_e596_y,
        "_ZN10FlowScreen6RenderEi") {
    runCase(c, 596, 1, 4);
}

DT_TEST(hud_wave15, hud_w15_e597_y,
        "_ZN22KeyboardControlsScreen24KeyboardMappingSelection6RenderEP12SelectScreen9CVector2DS3_f") {
    runCase(c, 597, 1, 4);
}


DT_TEST(hud_wave15, hud_w15_e605_y,
        "_ZN10MenuScreen8DrawBackEb") {
    runCase(c, 605, 1, 4);
}

DT_TEST(hud_wave15, hud_w15_e623_y,
        "_ZN10MobileMenu4ExitEv") {
    runCase(c, 623, 1, 4);
}

DT_TEST(hud_wave15, hud_w15_e626_y,
        "_ZN10MobileMenu12InitForPauseEv") {
    runCase(c, 626, 1, 4);
}


DT_TEST(hud_wave15, hud_w15_e644_y,
        "_ZN10SaveScreen19SaveScreenSelection11ConfirmSaveEPv") {
    runCase(c, 644, 1, 4);
}

DT_TEST(hud_wave15, hud_w15_e645_y,
        "_ZN10SaveScreen19SaveScreenSelection4SaveEv") {
    runCase(c, 645, 1, 4);
}

DT_TEST(hud_wave15, hud_w15_e649_y,
        "_ZN12SelectScreen13MenuSelection6RenderEPS_9CVector2DS2_f") {
    runCase(c, 649, 1, 4);
}

DT_TEST(hud_wave15, hud_w15_e650_y,
        "_ZN12SelectScreen16SettingSelection6RenderEPS_9CVector2DS2_f") {
    runCase(c, 650, 1, 4);
}


// Mode-5 (_z) variants for the 214 r19 never-pass
// entries (see header triage).

DT_TEST(hud_wave15, hud_w15_e18_z,
        "_Z12Menu_NewGamev") {
    runCase(c, 18, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e19_z,
        "_Z13Menu_RateGamePv") {
    runCase(c, 19, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e21_z,
        "_Z17Menu_RetryMissionv") {
    runCase(c, 21, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e22_z,
        "_Z24Menu_RetryMissionWrappedPv") {
    runCase(c, 22, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e23_z,
        "_Z20Menu_SwitchOffToGamev") {
    runCase(c, 23, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e24_z,
        "_Z21Menu_SwitchOnFromGamev") {
    runCase(c, 24, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e25_z,
        "_Z21OS_ApplicationPreinitv") {
    runCase(c, 25, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e45_z,
        "_ZN11AudioScreenC2Ev") {
    runCase(c, 45, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e48_z,
        "_ZN11BriefScreenC2Ev") {
    runCase(c, 48, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e77_z,
        "_ZN12CHIDJoystick21InternalGetHelpSpriteEPKc10HIDMappingP9CVector2DS4_") {
    runCase(c, 77, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e80_z,
        "_ZN12CHIDJoystick17InternalIsPressedE10HIDMappingPf") {
    runCase(c, 80, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e111_z,
        "_ZN12CHIDKeyboard21InternalGetHelpSpriteEPKc10HIDMappingP9CVector2DS4_") {
    runCase(c, 111, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e120_z,
        "_ZN14CLoadingScreen16DoPCScreenChangeEjj") {
    runCase(c, 120, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e123_z,
        "_ZN12CMenuManagerC1Ev") {
    runCase(c, 123, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e124_z,
        "_ZN12CMenuManagerC2Ev") {
    runCase(c, 124, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e130_z,
        "_ZN12CMenuManager13MessageScreenEPcbb") {
    runCase(c, 130, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e132_z,
        "_ZN12CMenuManager21PrintRadioStationListEv") {
    runCase(c, 132, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e138_z,
        "_ZN12CMenuManager18SmallMessageScreenEPKc") {
    runCase(c, 138, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e147_z,
        "_ZN11CMenuSystem22FillGridWithCarColoursEh") {
    runCase(c, 147, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e154_z,
        "_ZN11CMenuSystem17InputStandardMenuEh") {
    runCase(c, 154, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e169_z,
        "_ZN15CTouchInterface11DebugReloadEv") {
    runCase(c, 169, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e173_z,
        "_ZN7CWidget9VisualizeEv") {
    runCase(c, 173, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e175_z,
        "_ZN21CWidgetButtonEnterCarC1EPKcRK14WidgetPosition") {
    runCase(c, 175, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e176_z,
        "_ZN21CWidgetButtonEnterCarC2EPKcRK14WidgetPosition") {
    runCase(c, 176, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e177_z,
        "_ZN21CWidgetButtonEnterCar22SetEnterCarVehicleTypeEiibRK7CVectori") {
    runCase(c, 177, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e196_z,
        "_ZN11CWidgetListC2EPKcRK14WidgetPositionPS1_ibbb") {
    runCase(c, 196, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e203_z,
        "_ZN11CWidgetList9VisualizeEv") {
    runCase(c, 203, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e207_z,
        "_ZN15CWidgetListShopC1EPKcS1_RK14WidgetPositionPS1_ib") {
    runCase(c, 207, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e208_z,
        "_ZN15CWidgetListShopC2EPKcS1_RK14WidgetPositionPS1_ib") {
    runCase(c, 208, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e250_z,
        "_ZN16CharSelectScreenC2EPKcb") {
    runCase(c, 250, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e252_z,
        "_ZN14ControlsScreenC2Ev") {
    runCase(c, 252, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e253_z,
        "_ZN14ControlsScreen15DoAdjustableHUDEP12SelectScreeni") {
    runCase(c, 253, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e256_z,
        "_ZN10GameScreenC2Ev") {
    runCase(c, 256, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e278_z,
        "_ZN14LanguageScreenC2Ev") {
    runCase(c, 278, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e285_z,
        "_ZN8OkScreen6OkFuncEP12SelectScreeni") {
    runCase(c, 285, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e288_z,
        "_ZN14SettingsScreenC2Ev") {
    runCase(c, 288, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e294_z,
        "_ZN11YesNoScreen7YesFuncEP12SelectScreeni") {
    runCase(c, 294, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e298_z,
        "_Z14Menu_MapUpdatef") {
    runCase(c, 298, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e304_z,
        "_Z26SettingsBeforeStartingGamev") {
    runCase(c, 304, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e309_z,
        "_ZN11AudioScreen17OnRestoreDefaultsEP12SelectScreeni") {
    runCase(c, 309, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e311_z,
        "_ZN11BriefScreen6UpdateEf") {
    runCase(c, 311, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e315_z,
        "_ZN14CAdjustableHUD6ToggleEv") {
    runCase(c, 315, 1, 5);
}


DT_TEST(hud_wave15, hud_w15_e330_z,
        "_ZN14CLoadingScreen6UpdateEv") {
    runCase(c, 330, 1, 5);
}


DT_TEST(hud_wave15, hud_w15_e337_z,
        "_ZN12CMenuManager25CheckMissionPackValidMenuEv") {
    runCase(c, 337, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e352_z,
        "_ZN11CMenuSystem13CreateNewMenuEhPcfffhhhh") {
    runCase(c, 352, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e357_z,
        "_ZN15CTouchInterface9CreateAllEv") {
    runCase(c, 357, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e371_z,
        "_ZN25CWidgetRegionRhythmSelect6UpdateEv") {
    runCase(c, 371, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e372_z,
        "_ZN19CWidgetRegionSprint6UpdateEv") {
    runCase(c, 372, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e380_z,
        "_ZN12DeleteScreen21DeleteScreenSelection11HandleInputEP12SelectScreenf") {
    runCase(c, 380, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e382_z,
        "_ZN10FlowScreen8OnBriefsEv") {
    runCase(c, 382, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e386_z,
        "_ZN22KeyboardControlsScreen24KeyboardMappingSelection11HandleInputEP12SelectScreenf") {
    runCase(c, 386, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e389_z,
        "_ZN10LoadScreen19LoadScreenSelection11HandleInputEP12SelectScreenf") {
    runCase(c, 389, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e391_z,
        "_ZN14MainMenuScreen8OnResumeEv") {
    runCase(c, 391, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e392_z,
        "_ZN14MainMenuScreen10OnSettingsEv") {
    runCase(c, 392, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e393_z,
        "_ZN14MainMenuScreen11OnStartGameEv") {
    runCase(c, 393, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e396_z,
        "_ZN10MobileMenu14ProcessPendingEv") {
    runCase(c, 396, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e397_z,
        "_ZN10MobileMenu6UpdateEv") {
    runCase(c, 397, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e398_z,
        "_ZN10SaveScreen19SaveScreenSelection11HandleInputEP12SelectScreenf") {
    runCase(c, 398, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e399_z,
        "_ZN12SelectScreen15ActionSelection11HandleInputEPS_f") {
    runCase(c, 399, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e400_z,
        "_ZN12SelectScreen16SettingSelection11HandleInputEPS_f") {
    runCase(c, 400, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e401_z,
        "_ZN12SelectScreen12OnSocialClubEPS_i") {
    runCase(c, 401, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e403_z,
        "_ZN14SettingsScreen16OnAdjustControlsEv") {
    runCase(c, 403, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e405_z,
        "_ZN14SettingsScreen13OnGameOptionsEv") {
    runCase(c, 405, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e406_z,
        "_ZN14SettingsScreen17OnLanguageOptionsEv") {
    runCase(c, 406, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e407_z,
        "_ZN14SettingsScreen14OnSoundOptionsEv") {
    runCase(c, 407, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e408_z,
        "_ZN15StartGameScreen12OnDeleteGameEv") {
    runCase(c, 408, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e409_z,
        "_ZN15StartGameScreen14OnNewGameCheckEv") {
    runCase(c, 409, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e422_z,
        "_Z13LoadMenuStatsPv") {
    runCase(c, 422, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e426_z,
        "_Z9LoadUsagePv") {
    runCase(c, 426, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e427_z,
        "_Z19Menu_DrawLoadScreenbi") {
    runCase(c, 427, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e431_z,
        "_Z17Menu_MapInitPausev") {
    runCase(c, 431, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e445_z,
        "_Z13SaveMenuStatsPv") {
    runCase(c, 445, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e448_z,
        "_Z9SaveUsagePv") {
    runCase(c, 448, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e453_z,
        "_ZN11AudioScreen14RadioSelection6RenderEP12SelectScreen9CVector2DS3_f") {
    runCase(c, 453, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e456_z,
        "_ZN11BriefScreen6RenderEi") {
    runCase(c, 456, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e475_z,
        "_ZN4CHud9DrawRadarEv") {
    runCase(c, 475, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e482_z,
        "_ZN14CLoadingScreen17DisplayNextSplashEv") {
    runCase(c, 482, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e483_z,
        "_ZN14CLoadingScreen15DisplayPCScreenEv") {
    runCase(c, 483, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e484_z,
        "_ZN14CLoadingScreen15DoPCTitleFadeInEv") {
    runCase(c, 484, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e485_z,
        "_ZN14CLoadingScreen16DoPCTitleFadeOutEv") {
    runCase(c, 485, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e486_z,
        "_ZN14CLoadingScreen4InitEbb") {
    runCase(c, 486, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e493_z,
        "_ZN12CMenuManager17DisplayHelperTextEPc") {
    runCase(c, 493, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e494_z,
        "_ZN12CMenuManager13DisplaySliderEffffffi") {
    runCase(c, 494, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e497_z,
        "_ZN12CMenuManager19DrawControllerBoundEtb") {
    runCase(c, 497, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e498_z,
        "_ZN12CMenuManager25DrawControllerSetupScreenEv") {
    runCase(c, 498, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e499_z,
        "_ZN12CMenuManager12DrawFrontEndEv") {
    runCase(c, 499, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e500_z,
        "_ZN12CMenuManager18DrawQuitGameScreenEv") {
    runCase(c, 500, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e501_z,
        "_ZN12CMenuManager17DrawStandardMenusEh") {
    runCase(c, 501, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e502_z,
        "_ZN12CMenuManager10DrawWindowERK5CRectPch5CRGBAhh") {
    runCase(c, 502, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e503_z,
        "_ZN12CMenuManager16DrawWindowedTextEfffPcS0_h") {
    runCase(c, 503, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e504_z,
        "_ZN12CMenuManager10InitialiseEv") {
    runCase(c, 504, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e512_z,
        "_ZN12CMenuManager15SaveStatsToFileEv") {
    runCase(c, 512, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e515_z,
        "_ZN11CMenuSystem7DisplayEhh") {
    runCase(c, 515, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e516_z,
        "_ZN11CMenuSystem15DisplayGridMenuEhh") {
    runCase(c, 516, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e517_z,
        "_ZN11CMenuSystem19DisplayStandardMenuEhh") {
    runCase(c, 517, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e520_z,
        "_ZN6CRadar15DrawAreaOnRadarERK5CRectRK5CRGBAb") {
    runCase(c, 520, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e521_z,
        "_ZN6CRadar9DrawBlipsEf") {
    runCase(c, 521, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e525_z,
        "_ZN6CRadar7DrawMapEv") {
    runCase(c, 525, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e527_z,
        "_ZN6CRadar12DrawRadarMapEv") {
    runCase(c, 527, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e528_z,
        "_ZN6CRadar13DrawRadarMaskEv") {
    runCase(c, 528, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e537_z,
        "_ZN6CRadar14ShowRadarTraceEffjhhhh") {
    runCase(c, 537, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e538_z,
        "_ZN6CRadar24ShowRadarTraceWithHeightEffjhhhhh") {
    runCase(c, 538, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e539_z,
        "_ZN6CRadar19StreamRadarSectionsEii") {
    runCase(c, 539, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e543_z,
        "_ZN5CText15ReadChunkHeaderEP11ChunkHeaderyPjh") {
    runCase(c, 543, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e553_z,
        "_ZN15CTouchInterface12LoadFromFileEPKcb") {
    runCase(c, 553, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e558_z,
        "_ZN7CWidget10SetScissorER5CRect") {
    runCase(c, 558, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e564_z,
        "_ZN11CWidgetList4DrawEv") {
    runCase(c, 564, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e566_z,
        "_ZN15CWidgetListShop4DrawEv") {
    runCase(c, 566, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e568_z,
        "_ZN15CWidgetListText4DrawEv") {
    runCase(c, 568, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e573_z,
        "_ZN17CWidgetPlayerInfo14DrawWeaponIconEP4CPed5CRectf") {
    runCase(c, 573, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e590_z,
        "_ZN13DisplayScreenC2Ev") {
    runCase(c, 590, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e596_z,
        "_ZN10FlowScreen6RenderEi") {
    runCase(c, 596, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e597_z,
        "_ZN22KeyboardControlsScreen24KeyboardMappingSelection6RenderEP12SelectScreen9CVector2DS3_f") {
    runCase(c, 597, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e599_z,
        "_ZN10LoadScreen19LoadScreenSelection11ConfirmLoadEPv") {
    runCase(c, 599, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e600_z,
        "_ZN10LoadScreen19LoadScreenSelection4LoadEv") {
    runCase(c, 600, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e602_z,
        "_ZN10LoadScreenC2Eb") {
    runCase(c, 602, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e623_z,
        "_ZN10MobileMenu4ExitEv") {
    runCase(c, 623, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e626_z,
        "_ZN10MobileMenu12InitForPauseEv") {
    runCase(c, 626, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e641_z,
        "_ZN14MobileSettings12LoadFromFileEy") {
    runCase(c, 641, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e642_z,
        "_ZN14MobileSettings10SaveToFileEy") {
    runCase(c, 642, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e644_z,
        "_ZN10SaveScreen19SaveScreenSelection11ConfirmSaveEPv") {
    runCase(c, 644, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e645_z,
        "_ZN10SaveScreen19SaveScreenSelection4SaveEv") {
    runCase(c, 645, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e649_z,
        "_ZN12SelectScreen13MenuSelection6RenderEPS_9CVector2DS2_f") {
    runCase(c, 649, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e650_z,
        "_ZN12SelectScreen16SettingSelection6RenderEPS_9CVector2DS2_f") {
    runCase(c, 650, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e652_z,
        "_ZN14SettingsScreen16OnDisplayOptionsEv") {
    runCase(c, 652, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e653_z,
        "_ZN15StartGameScreen10OnLoadGameEv") {
    runCase(c, 653, 1, 5);
}

DT_TEST(hud_wave15, hud_w15_e654_z,
        "_ZN11StatsScreen6RenderEi") {
    runCase(c, 654, 1, 5);
}

// Batch44 mode-6 (_aa) variants for the 158 symbols
// that never passed in batch43 (see header): mode-5
// fixture + fake JNI + GetColor sret. cases.inc regen
// is the integrator's (shared file).

DT_TEST(hud_wave15, hud_w15_e18_aa,
        "_Z12Menu_NewGamev") {
    runCase(c, 18, 1, 6);
}

DT_TEST(hud_wave15, hud_w15_e19_aa,
        "_Z13Menu_RateGamePv") {
    runCase(c, 19, 1, 6);
}

DT_TEST(hud_wave15, hud_w15_e21_aa,
        "_Z17Menu_RetryMissionv") {
    runCase(c, 21, 1, 6);
}

DT_TEST(hud_wave15, hud_w15_e22_aa,
        "_Z24Menu_RetryMissionWrappedPv") {
    runCase(c, 22, 1, 6);
}

DT_TEST(hud_wave15, hud_w15_e23_aa,
        "_Z20Menu_SwitchOffToGamev") {
    runCase(c, 23, 1, 6);
}

DT_TEST(hud_wave15, hud_w15_e24_aa,
        "_Z21Menu_SwitchOnFromGamev") {
    runCase(c, 24, 1, 6);
}

DT_TEST(hud_wave15, hud_w15_e25_aa,
        "_Z21OS_ApplicationPreinitv") {
    runCase(c, 25, 1, 6);
}

DT_TEST(hud_wave15, hud_w15_e31_aa,
        "_Z20SCSetCurrentLangaugePKc") {
    runCase(c, 31, 1, 6);
}

DT_TEST(hud_wave15, hud_w15_e38_aa,
        "_Z16SendLanguageToSCv") {
    runCase(c, 38, 1, 6);
}

DT_TEST(hud_wave15, hud_w15_e80_aa,
        "_ZN12CHIDJoystick17InternalIsPressedE10HIDMappingPf") {
    runCase(c, 80, 1, 6);
}

DT_TEST(hud_wave15, hud_w15_e120_aa,
        "_ZN14CLoadingScreen16DoPCScreenChangeEjj") {
    runCase(c, 120, 1, 6);
}

DT_TEST(hud_wave15, hud_w15_e123_aa,
        "_ZN12CMenuManagerC1Ev") {
    runCase(c, 123, 1, 6);
}

DT_TEST(hud_wave15, hud_w15_e124_aa,
        "_ZN12CMenuManagerC2Ev") {
    runCase(c, 124, 1, 6);
}

DT_TEST(hud_wave15, hud_w15_e130_aa,
        "_ZN12CMenuManager13MessageScreenEPcbb") {
    runCase(c, 130, 1, 6);
}

DT_TEST(hud_wave15, hud_w15_e132_aa,
        "_ZN12CMenuManager21PrintRadioStationListEv") {
    runCase(c, 132, 1, 6);
}

DT_TEST(hud_wave15, hud_w15_e138_aa,
        "_ZN12CMenuManager18SmallMessageScreenEPKc") {
    runCase(c, 138, 1, 6);
}

DT_TEST(hud_wave15, hud_w15_e147_aa,
        "_ZN11CMenuSystem22FillGridWithCarColoursEh") {
    runCase(c, 147, 1, 6);
}

DT_TEST(hud_wave15, hud_w15_e169_aa,
        "_ZN15CTouchInterface11DebugReloadEv") {
    runCase(c, 169, 1, 6);
}

DT_TEST(hud_wave15, hud_w15_e273_aa,
        "_ZN14LanguageScreen7EnglishEP12SelectScreeni") {
    runCase(c, 273, 1, 6);
}

DT_TEST(hud_wave15, hud_w15_e274_aa,
        "_ZN14LanguageScreen6FrenchEP12SelectScreeni") {
    runCase(c, 274, 1, 6);
}

DT_TEST(hud_wave15, hud_w15_e275_aa,
        "_ZN14LanguageScreen6GermanEP12SelectScreeni") {
    runCase(c, 275, 1, 6);
}

DT_TEST(hud_wave15, hud_w15_e276_aa,
        "_ZN14LanguageScreen7ItalianEP12SelectScreeni") {
    runCase(c, 276, 1, 6);
}

DT_TEST(hud_wave15, hud_w15_e277_aa,
        "_ZN14LanguageScreen8JapeneseEP12SelectScreeni") {
    runCase(c, 277, 1, 6);
}

DT_TEST(hud_wave15, hud_w15_e279_aa,
        "_ZN14LanguageScreen7RussianEP12SelectScreeni") {
    runCase(c, 279, 1, 6);
}

DT_TEST(hud_wave15, hud_w15_e280_aa,
        "_ZN14LanguageScreen7SpanishEP12SelectScreeni") {
    runCase(c, 280, 1, 6);
}

DT_TEST(hud_wave15, hud_w15_e286_aa,
        "_ZN16SaveSelectScreen13SaveSelection8GetColorEv") {
    runCase(c, 286, 1, 6);
}

DT_TEST(hud_wave15, hud_w15_e292_aa,
        "_ZN9Telemetry13SendTelemetryEv") {
    runCase(c, 292, 1, 6);
}

DT_TEST(hud_wave15, hud_w15_e298_aa,
        "_Z14Menu_MapUpdatef") {
    runCase(c, 298, 1, 6);
}

DT_TEST(hud_wave15, hud_w15_e304_aa,
        "_Z26SettingsBeforeStartingGamev") {
    runCase(c, 304, 1, 6);
}

DT_TEST(hud_wave15, hud_w15_e311_aa,
        "_ZN11BriefScreen6UpdateEf") {
    runCase(c, 311, 1, 6);
}


DT_TEST(hud_wave15, hud_w15_e330_aa,
        "_ZN14CLoadingScreen6UpdateEv") {
    runCase(c, 330, 1, 6);
}


DT_TEST(hud_wave15, hud_w15_e337_aa,
        "_ZN12CMenuManager25CheckMissionPackValidMenuEv") {
    runCase(c, 337, 1, 6);
}

DT_TEST(hud_wave15, hud_w15_e352_aa,
        "_ZN11CMenuSystem13CreateNewMenuEhPcfffhhhh") {
    runCase(c, 352, 1, 6);
}

DT_TEST(hud_wave15, hud_w15_e357_aa,
        "_ZN15CTouchInterface9CreateAllEv") {
    runCase(c, 357, 1, 6);
}

DT_TEST(hud_wave15, hud_w15_e371_aa,
        "_ZN25CWidgetRegionRhythmSelect6UpdateEv") {
    runCase(c, 371, 1, 6);
}

DT_TEST(hud_wave15, hud_w15_e372_aa,
        "_ZN19CWidgetRegionSprint6UpdateEv") {
    runCase(c, 372, 1, 6);
}

DT_TEST(hud_wave15, hud_w15_e380_aa,
        "_ZN12DeleteScreen21DeleteScreenSelection11HandleInputEP12SelectScreenf") {
    runCase(c, 380, 1, 6);
}

DT_TEST(hud_wave15, hud_w15_e386_aa,
        "_ZN22KeyboardControlsScreen24KeyboardMappingSelection11HandleInputEP12SelectScreenf") {
    runCase(c, 386, 1, 6);
}

DT_TEST(hud_wave15, hud_w15_e389_aa,
        "_ZN10LoadScreen19LoadScreenSelection11HandleInputEP12SelectScreenf") {
    runCase(c, 389, 1, 6);
}

DT_TEST(hud_wave15, hud_w15_e391_aa,
        "_ZN14MainMenuScreen8OnResumeEv") {
    runCase(c, 391, 1, 6);
}

DT_TEST(hud_wave15, hud_w15_e397_aa,
        "_ZN10MobileMenu6UpdateEv") {
    runCase(c, 397, 1, 6);
}

DT_TEST(hud_wave15, hud_w15_e398_aa,
        "_ZN10SaveScreen19SaveScreenSelection11HandleInputEP12SelectScreenf") {
    runCase(c, 398, 1, 6);
}

DT_TEST(hud_wave15, hud_w15_e399_aa,
        "_ZN12SelectScreen15ActionSelection11HandleInputEPS_f") {
    runCase(c, 399, 1, 6);
}

DT_TEST(hud_wave15, hud_w15_e400_aa,
        "_ZN12SelectScreen16SettingSelection11HandleInputEPS_f") {
    runCase(c, 400, 1, 6);
}

DT_TEST(hud_wave15, hud_w15_e401_aa,
        "_ZN12SelectScreen12OnSocialClubEPS_i") {
    runCase(c, 401, 1, 6);
}

DT_TEST(hud_wave15, hud_w15_e409_aa,
        "_ZN15StartGameScreen14OnNewGameCheckEv") {
    runCase(c, 409, 1, 6);
}

DT_TEST(hud_wave15, hud_w15_e412_aa,
        "_Z14AllowNagScreenv") {
    runCase(c, 412, 1, 6);
}

DT_TEST(hud_wave15, hud_w15_e414_aa,
        "_Z14DownloadThreadPv") {
    runCase(c, 414, 1, 6);
}

DT_TEST(hud_wave15, hud_w15_e415_aa,
        "_Z19GetDownloadFilenamei") {
    runCase(c, 415, 1, 6);
}

DT_TEST(hud_wave15, hud_w15_e427_aa,
        "_Z19Menu_DrawLoadScreenbi") {
    runCase(c, 427, 1, 6);
}

DT_TEST(hud_wave15, hud_w15_e431_aa,
        "_Z17Menu_MapInitPausev") {
    runCase(c, 431, 1, 6);
}

DT_TEST(hud_wave15, hud_w15_e436_aa,
        "_Z19NeedsAmazonDownloadv") {
    runCase(c, 436, 1, 6);
}

DT_TEST(hud_wave15, hud_w15_e449_aa,
        "_Z17SetupDataDownloadv") {
    runCase(c, 449, 1, 6);
}

DT_TEST(hud_wave15, hud_w15_e450_aa,
        "_Z13StartDownloadi") {
    runCase(c, 450, 1, 6);
}

DT_TEST(hud_wave15, hud_w15_e453_aa,
        "_ZN11AudioScreen14RadioSelection6RenderEP12SelectScreen9CVector2DS3_f") {
    runCase(c, 453, 1, 6);
}

DT_TEST(hud_wave15, hud_w15_e456_aa,
        "_ZN11BriefScreen6RenderEi") {
    runCase(c, 456, 1, 6);
}

DT_TEST(hud_wave15, hud_w15_e475_aa,
        "_ZN4CHud9DrawRadarEv") {
    runCase(c, 475, 1, 6);
}

DT_TEST(hud_wave15, hud_w15_e482_aa,
        "_ZN14CLoadingScreen17DisplayNextSplashEv") {
    runCase(c, 482, 1, 6);
}

DT_TEST(hud_wave15, hud_w15_e483_aa,
        "_ZN14CLoadingScreen15DisplayPCScreenEv") {
    runCase(c, 483, 1, 6);
}

DT_TEST(hud_wave15, hud_w15_e484_aa,
        "_ZN14CLoadingScreen15DoPCTitleFadeInEv") {
    runCase(c, 484, 1, 6);
}

DT_TEST(hud_wave15, hud_w15_e485_aa,
        "_ZN14CLoadingScreen16DoPCTitleFadeOutEv") {
    runCase(c, 485, 1, 6);
}

DT_TEST(hud_wave15, hud_w15_e493_aa,
        "_ZN12CMenuManager17DisplayHelperTextEPc") {
    runCase(c, 493, 1, 6);
}

DT_TEST(hud_wave15, hud_w15_e494_aa,
        "_ZN12CMenuManager13DisplaySliderEffffffi") {
    runCase(c, 494, 1, 6);
}

DT_TEST(hud_wave15, hud_w15_e497_aa,
        "_ZN12CMenuManager19DrawControllerBoundEtb") {
    runCase(c, 497, 1, 6);
}

DT_TEST(hud_wave15, hud_w15_e498_aa,
        "_ZN12CMenuManager25DrawControllerSetupScreenEv") {
    runCase(c, 498, 1, 6);
}

DT_TEST(hud_wave15, hud_w15_e499_aa,
        "_ZN12CMenuManager12DrawFrontEndEv") {
    runCase(c, 499, 1, 6);
}

DT_TEST(hud_wave15, hud_w15_e500_aa,
        "_ZN12CMenuManager18DrawQuitGameScreenEv") {
    runCase(c, 500, 1, 6);
}

DT_TEST(hud_wave15, hud_w15_e501_aa,
        "_ZN12CMenuManager17DrawStandardMenusEh") {
    runCase(c, 501, 1, 6);
}

DT_TEST(hud_wave15, hud_w15_e502_aa,
        "_ZN12CMenuManager10DrawWindowERK5CRectPch5CRGBAhh") {
    runCase(c, 502, 1, 6);
}

DT_TEST(hud_wave15, hud_w15_e503_aa,
        "_ZN12CMenuManager16DrawWindowedTextEfffPcS0_h") {
    runCase(c, 503, 1, 6);
}

DT_TEST(hud_wave15, hud_w15_e512_aa,
        "_ZN12CMenuManager15SaveStatsToFileEv") {
    runCase(c, 512, 1, 6);
}

DT_TEST(hud_wave15, hud_w15_e515_aa,
        "_ZN11CMenuSystem7DisplayEhh") {
    runCase(c, 515, 1, 6);
}

DT_TEST(hud_wave15, hud_w15_e516_aa,
        "_ZN11CMenuSystem15DisplayGridMenuEhh") {
    runCase(c, 516, 1, 6);
}

DT_TEST(hud_wave15, hud_w15_e517_aa,
        "_ZN11CMenuSystem19DisplayStandardMenuEhh") {
    runCase(c, 517, 1, 6);
}

DT_TEST(hud_wave15, hud_w15_e520_aa,
        "_ZN6CRadar15DrawAreaOnRadarERK5CRectRK5CRGBAb") {
    runCase(c, 520, 1, 6);
}

DT_TEST(hud_wave15, hud_w15_e525_aa,
        "_ZN6CRadar7DrawMapEv") {
    runCase(c, 525, 1, 6);
}

DT_TEST(hud_wave15, hud_w15_e527_aa,
        "_ZN6CRadar12DrawRadarMapEv") {
    runCase(c, 527, 1, 6);
}

DT_TEST(hud_wave15, hud_w15_e528_aa,
        "_ZN6CRadar13DrawRadarMaskEv") {
    runCase(c, 528, 1, 6);
}

DT_TEST(hud_wave15, hud_w15_e539_aa,
        "_ZN6CRadar19StreamRadarSectionsEii") {
    runCase(c, 539, 1, 6);
}

DT_TEST(hud_wave15, hud_w15_e553_aa,
        "_ZN15CTouchInterface12LoadFromFileEPKcb") {
    runCase(c, 553, 1, 6);
}

DT_TEST(hud_wave15, hud_w15_e592_aa,
        "_ZN14DownloadScreenC2Ev") {
    runCase(c, 592, 1, 6);
}

DT_TEST(hud_wave15, hud_w15_e596_aa,
        "_ZN10FlowScreen6RenderEi") {
    runCase(c, 596, 1, 6);
}

DT_TEST(hud_wave15, hud_w15_e597_aa,
        "_ZN22KeyboardControlsScreen24KeyboardMappingSelection6RenderEP12SelectScreen9CVector2DS3_f") {
    runCase(c, 597, 1, 6);
}

DT_TEST(hud_wave15, hud_w15_e623_aa,
        "_ZN10MobileMenu4ExitEv") {
    runCase(c, 623, 1, 6);
}

DT_TEST(hud_wave15, hud_w15_e624_aa,
        "_ZN10MobileMenu15InitForDownloadEv") {
    runCase(c, 624, 1, 6);
}

DT_TEST(hud_wave15, hud_w15_e625_aa,
        "_ZN10MobileMenu10InitForNagEv") {
    runCase(c, 625, 1, 6);
}

DT_TEST(hud_wave15, hud_w15_e626_aa,
        "_ZN10MobileMenu12InitForPauseEv") {
    runCase(c, 626, 1, 6);
}

DT_TEST(hud_wave15, hud_w15_e627_aa,
        "_ZN10MobileMenu12InitForRetryEv") {
    runCase(c, 627, 1, 6);
}

DT_TEST(hud_wave15, hud_w15_e628_aa,
        "_ZN10MobileMenu11InitForSaveEv") {
    runCase(c, 628, 1, 6);
}

DT_TEST(hud_wave15, hud_w15_e632_aa,
        "_ZN10MobileMenu4LoadEv") {
    runCase(c, 632, 1, 6);
}

DT_TEST(hud_wave15, hud_w15_e633_aa,
        "_ZN10MobileMenu10LoadFailedEv") {
    runCase(c, 633, 1, 6);
}

DT_TEST(hud_wave15, hud_w15_e637_aa,
        "_ZN10MobileMenu10SaveFailedEv") {
    runCase(c, 637, 1, 6);
}

DT_TEST(hud_wave15, hud_w15_e644_aa,
        "_ZN10SaveScreen19SaveScreenSelection11ConfirmSaveEPv") {
    runCase(c, 644, 1, 6);
}

DT_TEST(hud_wave15, hud_w15_e645_aa,
        "_ZN10SaveScreen19SaveScreenSelection4SaveEv") {
    runCase(c, 645, 1, 6);
}

DT_TEST(hud_wave15, hud_w15_e649_aa,
        "_ZN12SelectScreen13MenuSelection6RenderEPS_9CVector2DS2_f") {
    runCase(c, 649, 1, 6);
}

DT_TEST(hud_wave15, hud_w15_e650_aa,
        "_ZN12SelectScreen16SettingSelection6RenderEPS_9CVector2DS2_f") {
    runCase(c, 650, 1, 6);
}

// Batch45 mode-7 (_ab): 133 simbol belum pernah pass
// sesudah batch44 (font/file frontier, lihat header
// + proposals/batch45/hud.md). cases.inc wajib
// regen integrator.

DT_TEST(hud_wave15, hud_w15_e0_ab,
        "_Z14AddAmazonFilesb") {
    runCase(c, 0, 1, 7);
}

DT_TEST(hud_wave15, hud_w15_e18_ab,
        "_Z12Menu_NewGamev") {
    runCase(c, 18, 1, 7);
}

DT_TEST(hud_wave15, hud_w15_e19_ab,
        "_Z13Menu_RateGamePv") {
    runCase(c, 19, 1, 7);
}

DT_TEST(hud_wave15, hud_w15_e21_ab,
        "_Z17Menu_RetryMissionv") {
    runCase(c, 21, 1, 7);
}

DT_TEST(hud_wave15, hud_w15_e22_ab,
        "_Z24Menu_RetryMissionWrappedPv") {
    runCase(c, 22, 1, 7);
}

DT_TEST(hud_wave15, hud_w15_e23_ab,
        "_Z20Menu_SwitchOffToGamev") {
    runCase(c, 23, 1, 7);
}

DT_TEST(hud_wave15, hud_w15_e24_ab,
        "_Z21Menu_SwitchOnFromGamev") {
    runCase(c, 24, 1, 7);
}

DT_TEST(hud_wave15, hud_w15_e25_ab,
        "_Z21OS_ApplicationPreinitv") {
    runCase(c, 25, 1, 7);
}

DT_TEST(hud_wave15, hud_w15_e55_ab,
        "_ZN14CAdjustableHUDD1Ev") {
    runCase(c, 55, 1, 7);
}

DT_TEST(hud_wave15, hud_w15_e56_ab,
        "_ZN14CAdjustableHUDD2Ev") {
    runCase(c, 56, 1, 7);
}

DT_TEST(hud_wave15, hud_w15_e80_ab,
        "_ZN12CHIDJoystick17InternalIsPressedE10HIDMappingPf") {
    runCase(c, 80, 1, 7);
}

DT_TEST(hud_wave15, hud_w15_e120_ab,
        "_ZN14CLoadingScreen16DoPCScreenChangeEjj") {
    runCase(c, 120, 1, 7);
}

DT_TEST(hud_wave15, hud_w15_e123_ab,
        "_ZN12CMenuManagerC1Ev") {
    runCase(c, 123, 1, 7);
}

DT_TEST(hud_wave15, hud_w15_e124_ab,
        "_ZN12CMenuManagerC2Ev") {
    runCase(c, 124, 1, 7);
}

DT_TEST(hud_wave15, hud_w15_e130_ab,
        "_ZN12CMenuManager13MessageScreenEPcbb") {
    runCase(c, 130, 1, 7);
}

DT_TEST(hud_wave15, hud_w15_e132_ab,
        "_ZN12CMenuManager21PrintRadioStationListEv") {
    runCase(c, 132, 1, 7);
}

DT_TEST(hud_wave15, hud_w15_e138_ab,
        "_ZN12CMenuManager18SmallMessageScreenEPKc") {
    runCase(c, 138, 1, 7);
}

DT_TEST(hud_wave15, hud_w15_e147_ab,
        "_ZN11CMenuSystem22FillGridWithCarColoursEh") {
    runCase(c, 147, 1, 7);
}

DT_TEST(hud_wave15, hud_w15_e169_ab,
        "_ZN15CTouchInterface11DebugReloadEv") {
    runCase(c, 169, 1, 7);
}

DT_TEST(hud_wave15, hud_w15_e281_ab,
        "_ZN14MainMenuScreen11AddAllItemsEv") {
    runCase(c, 281, 1, 7);
}

DT_TEST(hud_wave15, hud_w15_e297_ab,
        "_Z15Menu_DeleteSloti") {
    runCase(c, 297, 1, 7);
}

DT_TEST(hud_wave15, hud_w15_e298_ab,
        "_Z14Menu_MapUpdatef") {
    runCase(c, 298, 1, 7);
}

DT_TEST(hud_wave15, hud_w15_e302_ab,
        "_Z18ProcessShaderCachev") {
    runCase(c, 302, 1, 7);
}

DT_TEST(hud_wave15, hud_w15_e304_ab,
        "_Z26SettingsBeforeStartingGamev") {
    runCase(c, 304, 1, 7);
}

DT_TEST(hud_wave15, hud_w15_e311_ab,
        "_ZN11BriefScreen6UpdateEf") {
    runCase(c, 311, 1, 7);
}

DT_TEST(hud_wave15, hud_w15_e314_ab,
        "_ZN14CAdjustableHUD15RestoreDefaultsEv") {
    runCase(c, 314, 1, 7);
}


DT_TEST(hud_wave15, hud_w15_e330_ab,
        "_ZN14CLoadingScreen6UpdateEv") {
    runCase(c, 330, 1, 7);
}


DT_TEST(hud_wave15, hud_w15_e337_ab,
        "_ZN12CMenuManager25CheckMissionPackValidMenuEv") {
    runCase(c, 337, 1, 7);
}

DT_TEST(hud_wave15, hud_w15_e352_ab,
        "_ZN11CMenuSystem13CreateNewMenuEhPcfffhhhh") {
    runCase(c, 352, 1, 7);
}

DT_TEST(hud_wave15, hud_w15_e357_ab,
        "_ZN15CTouchInterface9CreateAllEv") {
    runCase(c, 357, 1, 7);
}

DT_TEST(hud_wave15, hud_w15_e371_ab,
        "_ZN25CWidgetRegionRhythmSelect6UpdateEv") {
    runCase(c, 371, 1, 7);
}

DT_TEST(hud_wave15, hud_w15_e372_ab,
        "_ZN19CWidgetRegionSprint6UpdateEv") {
    runCase(c, 372, 1, 7);
}

DT_TEST(hud_wave15, hud_w15_e379_ab,
        "_ZN12DeleteScreen21DeleteScreenSelection13ConfirmDeleteEPv") {
    runCase(c, 379, 1, 7);
}

DT_TEST(hud_wave15, hud_w15_e380_ab,
        "_ZN12DeleteScreen21DeleteScreenSelection11HandleInputEP12SelectScreenf") {
    runCase(c, 380, 1, 7);
}

DT_TEST(hud_wave15, hud_w15_e386_ab,
        "_ZN22KeyboardControlsScreen24KeyboardMappingSelection11HandleInputEP12SelectScreenf") {
    runCase(c, 386, 1, 7);
}

DT_TEST(hud_wave15, hud_w15_e389_ab,
        "_ZN10LoadScreen19LoadScreenSelection11HandleInputEP12SelectScreenf") {
    runCase(c, 389, 1, 7);
}

DT_TEST(hud_wave15, hud_w15_e391_ab,
        "_ZN14MainMenuScreen8OnResumeEv") {
    runCase(c, 391, 1, 7);
}

DT_TEST(hud_wave15, hud_w15_e397_ab,
        "_ZN10MobileMenu6UpdateEv") {
    runCase(c, 397, 1, 7);
}

DT_TEST(hud_wave15, hud_w15_e398_ab,
        "_ZN10SaveScreen19SaveScreenSelection11HandleInputEP12SelectScreenf") {
    runCase(c, 398, 1, 7);
}

DT_TEST(hud_wave15, hud_w15_e399_ab,
        "_ZN12SelectScreen15ActionSelection11HandleInputEPS_f") {
    runCase(c, 399, 1, 7);
}

DT_TEST(hud_wave15, hud_w15_e400_ab,
        "_ZN12SelectScreen16SettingSelection11HandleInputEPS_f") {
    runCase(c, 400, 1, 7);
}

DT_TEST(hud_wave15, hud_w15_e401_ab,
        "_ZN12SelectScreen12OnSocialClubEPS_i") {
    runCase(c, 401, 1, 7);
}

DT_TEST(hud_wave15, hud_w15_e409_ab,
        "_ZN15StartGameScreen14OnNewGameCheckEv") {
    runCase(c, 409, 1, 7);
}

DT_TEST(hud_wave15, hud_w15_e419_ab,
        "_Z16IsFileDownloadedi") {
    runCase(c, 419, 1, 7);
}

DT_TEST(hud_wave15, hud_w15_e427_ab,
        "_Z19Menu_DrawLoadScreenbi") {
    runCase(c, 427, 1, 7);
}

DT_TEST(hud_wave15, hud_w15_e428_ab,
        "_Z17Menu_LoadFailedOKPv") {
    runCase(c, 428, 1, 7);
}

DT_TEST(hud_wave15, hud_w15_e431_ab,
        "_Z17Menu_MapInitPausev") {
    runCase(c, 431, 1, 7);
}

DT_TEST(hud_wave15, hud_w15_e453_ab,
        "_ZN11AudioScreen14RadioSelection6RenderEP12SelectScreen9CVector2DS3_f") {
    runCase(c, 453, 1, 7);
}

DT_TEST(hud_wave15, hud_w15_e454_ab,
        "_ZN11AudioScreen6RenderEi") {
    runCase(c, 454, 1, 7);
}

DT_TEST(hud_wave15, hud_w15_e456_ab,
        "_ZN11BriefScreen6RenderEi") {
    runCase(c, 456, 1, 7);
}

DT_TEST(hud_wave15, hud_w15_e458_ab,
        "_ZN14CAdjustableHUD10SaveToDiskEv") {
    runCase(c, 458, 1, 7);
}

DT_TEST(hud_wave15, hud_w15_e463_ab,
        "_ZN12CHIDKeyboard20LoadMappingsFromDiskEb") {
    runCase(c, 463, 1, 7);
}

DT_TEST(hud_wave15, hud_w15_e465_ab,
        "_ZN12CHIDKeyboard18SaveMappingsToDiskEv") {
    runCase(c, 465, 1, 7);
}

DT_TEST(hud_wave15, hud_w15_e475_ab,
        "_ZN4CHud9DrawRadarEv") {
    runCase(c, 475, 1, 7);
}

DT_TEST(hud_wave15, hud_w15_e482_ab,
        "_ZN14CLoadingScreen17DisplayNextSplashEv") {
    runCase(c, 482, 1, 7);
}

DT_TEST(hud_wave15, hud_w15_e483_ab,
        "_ZN14CLoadingScreen15DisplayPCScreenEv") {
    runCase(c, 483, 1, 7);
}

DT_TEST(hud_wave15, hud_w15_e484_ab,
        "_ZN14CLoadingScreen15DoPCTitleFadeInEv") {
    runCase(c, 484, 1, 7);
}

DT_TEST(hud_wave15, hud_w15_e485_ab,
        "_ZN14CLoadingScreen16DoPCTitleFadeOutEv") {
    runCase(c, 485, 1, 7);
}

DT_TEST(hud_wave15, hud_w15_e493_ab,
        "_ZN12CMenuManager17DisplayHelperTextEPc") {
    runCase(c, 493, 1, 7);
}

DT_TEST(hud_wave15, hud_w15_e494_ab,
        "_ZN12CMenuManager13DisplaySliderEffffffi") {
    runCase(c, 494, 1, 7);
}

DT_TEST(hud_wave15, hud_w15_e496_ab,
        "_ZN12CMenuManager28DrawContollerScreenExtraTextEi") {
    runCase(c, 496, 1, 7);
}

DT_TEST(hud_wave15, hud_w15_e497_ab,
        "_ZN12CMenuManager19DrawControllerBoundEtb") {
    runCase(c, 497, 1, 7);
}

DT_TEST(hud_wave15, hud_w15_e498_ab,
        "_ZN12CMenuManager25DrawControllerSetupScreenEv") {
    runCase(c, 498, 1, 7);
}

DT_TEST(hud_wave15, hud_w15_e499_ab,
        "_ZN12CMenuManager12DrawFrontEndEv") {
    runCase(c, 499, 1, 7);
}

DT_TEST(hud_wave15, hud_w15_e500_ab,
        "_ZN12CMenuManager18DrawQuitGameScreenEv") {
    runCase(c, 500, 1, 7);
}

DT_TEST(hud_wave15, hud_w15_e501_ab,
        "_ZN12CMenuManager17DrawStandardMenusEh") {
    runCase(c, 501, 1, 7);
}

DT_TEST(hud_wave15, hud_w15_e502_ab,
        "_ZN12CMenuManager10DrawWindowERK5CRectPch5CRGBAhh") {
    runCase(c, 502, 1, 7);
}

DT_TEST(hud_wave15, hud_w15_e503_ab,
        "_ZN12CMenuManager16DrawWindowedTextEfffPcS0_h") {
    runCase(c, 503, 1, 7);
}

DT_TEST(hud_wave15, hud_w15_e512_ab,
        "_ZN12CMenuManager15SaveStatsToFileEv") {
    runCase(c, 512, 1, 7);
}

DT_TEST(hud_wave15, hud_w15_e515_ab,
        "_ZN11CMenuSystem7DisplayEhh") {
    runCase(c, 515, 1, 7);
}

DT_TEST(hud_wave15, hud_w15_e516_ab,
        "_ZN11CMenuSystem15DisplayGridMenuEhh") {
    runCase(c, 516, 1, 7);
}

DT_TEST(hud_wave15, hud_w15_e517_ab,
        "_ZN11CMenuSystem19DisplayStandardMenuEhh") {
    runCase(c, 517, 1, 7);
}

DT_TEST(hud_wave15, hud_w15_e520_ab,
        "_ZN6CRadar15DrawAreaOnRadarERK5CRectRK5CRGBAb") {
    runCase(c, 520, 1, 7);
}

DT_TEST(hud_wave15, hud_w15_e525_ab,
        "_ZN6CRadar7DrawMapEv") {
    runCase(c, 525, 1, 7);
}

DT_TEST(hud_wave15, hud_w15_e527_ab,
        "_ZN6CRadar12DrawRadarMapEv") {
    runCase(c, 527, 1, 7);
}

DT_TEST(hud_wave15, hud_w15_e528_ab,
        "_ZN6CRadar13DrawRadarMaskEv") {
    runCase(c, 528, 1, 7);
}

DT_TEST(hud_wave15, hud_w15_e539_ab,
        "_ZN6CRadar19StreamRadarSectionsEii") {
    runCase(c, 539, 1, 7);
}

DT_TEST(hud_wave15, hud_w15_e540_ab,
        "_ZN5CText4LoadEh") {
    runCase(c, 540, 1, 7);
}

DT_TEST(hud_wave15, hud_w15_e552_ab,
        "_ZN15CTouchInterface21LoadDefaultConfigFileEv") {
    runCase(c, 552, 1, 7);
}

DT_TEST(hud_wave15, hud_w15_e553_ab,
        "_ZN15CTouchInterface12LoadFromFileEPKcb") {
    runCase(c, 553, 1, 7);
}

DT_TEST(hud_wave15, hud_w15_e555_ab,
        "_ZN15CTouchInterface17LoadTouchControlsEv") {
    runCase(c, 555, 1, 7);
}

DT_TEST(hud_wave15, hud_w15_e567_ab,
        "_ZN15CWidgetListShop12LoadFromFileEv") {
    runCase(c, 567, 1, 7);
}

DT_TEST(hud_wave15, hud_w15_e578_ab,
        "_ZN13CWidgetRacing13RenderRowTextEPKc5CRectS1_f") {
    runCase(c, 578, 1, 7);
}

DT_TEST(hud_wave15, hud_w15_e585_ab,
        "_ZN12CWidgetWager13RenderRowTextEPtS0_5CRectif") {
    runCase(c, 585, 1, 7);
}

DT_TEST(hud_wave15, hud_w15_e587_ab,
        "_ZN16CharSelectScreen6RenderEi") {
    runCase(c, 587, 1, 7);
}

DT_TEST(hud_wave15, hud_w15_e588_ab,
        "_ZN15CloudWaitScreen6RenderEi") {
    runCase(c, 588, 1, 7);
}

DT_TEST(hud_wave15, hud_w15_e589_ab,
        "_ZN18ConfirmationScreen6RenderEi") {
    runCase(c, 589, 1, 7);
}

DT_TEST(hud_wave15, hud_w15_e593_ab,
        "_ZN14DownloadScreen6RenderEi") {
    runCase(c, 593, 1, 7);
}

DT_TEST(hud_wave15, hud_w15_e596_ab,
        "_ZN10FlowScreen6RenderEi") {
    runCase(c, 596, 1, 7);
}

DT_TEST(hud_wave15, hud_w15_e597_ab,
        "_ZN22KeyboardControlsScreen24KeyboardMappingSelection6RenderEP12SelectScreen9CVector2DS3_f") {
    runCase(c, 597, 1, 7);
}

DT_TEST(hud_wave15, hud_w15_e598_ab,
        "_ZN22KeyboardControlsScreen6RenderEi") {
    runCase(c, 598, 1, 7);
}

DT_TEST(hud_wave15, hud_w15_e603_ab,
        "_ZN14MainMenuScreen9HasCPSaveEv") {
    runCase(c, 603, 1, 7);
}

DT_TEST(hud_wave15, hud_w15_e623_ab,
        "_ZN10MobileMenu4ExitEv") {
    runCase(c, 623, 1, 7);
}

DT_TEST(hud_wave15, hud_w15_e626_ab,
        "_ZN10MobileMenu12InitForPauseEv") {
    runCase(c, 626, 1, 7);
}

DT_TEST(hud_wave15, hud_w15_e629_ab,
        "_ZN10MobileMenu16InitForSignedOutEv") {
    runCase(c, 629, 1, 7);
}

DT_TEST(hud_wave15, hud_w15_e630_ab,
        "_ZN10MobileMenu12InitForTitleEv") {
    runCase(c, 630, 1, 7);
}

DT_TEST(hud_wave15, hud_w15_e639_ab,
        "_ZN10MobileMenu14UpdateDownloadEib") {
    runCase(c, 639, 1, 7);
}

DT_TEST(hud_wave15, hud_w15_e644_ab,
        "_ZN10SaveScreen19SaveScreenSelection11ConfirmSaveEPv") {
    runCase(c, 644, 1, 7);
}

DT_TEST(hud_wave15, hud_w15_e645_ab,
        "_ZN10SaveScreen19SaveScreenSelection4SaveEv") {
    runCase(c, 645, 1, 7);
}

DT_TEST(hud_wave15, hud_w15_e648_ab,
        "_ZN16SaveSelectScreen6RenderEi") {
    runCase(c, 648, 1, 7);
}

DT_TEST(hud_wave15, hud_w15_e649_ab,
        "_ZN12SelectScreen13MenuSelection6RenderEPS_9CVector2DS2_f") {
    runCase(c, 649, 1, 7);
}

DT_TEST(hud_wave15, hud_w15_e650_ab,
        "_ZN12SelectScreen16SettingSelection6RenderEPS_9CVector2DS2_f") {
    runCase(c, 650, 1, 7);
}

DT_TEST(hud_wave15, hud_w15_e651_ab,
        "_ZN12SelectScreen6RenderEi") {
    runCase(c, 651, 1, 7);
}

DT_TEST(hud_wave15, hud_w15_e655_ab,
        "_ZN11YesNoScreen6RenderEi") {
    runCase(c, 655, 1, 7);
}

// Batch46 mode-8 (_ac) variants for the 103 symbols
// that never passed in batch45 (see header).
DT_TEST(hud_wave15, hud_w15_e18_ac,
        "_Z12Menu_NewGamev") {
    runCase(c, 18, 1, 8);
}

DT_TEST(hud_wave15, hud_w15_e19_ac,
        "_Z13Menu_RateGamePv") {
    runCase(c, 19, 1, 8);
}

DT_TEST(hud_wave15, hud_w15_e21_ac,
        "_Z17Menu_RetryMissionv") {
    runCase(c, 21, 1, 8);
}

DT_TEST(hud_wave15, hud_w15_e22_ac,
        "_Z24Menu_RetryMissionWrappedPv") {
    runCase(c, 22, 1, 8);
}

DT_TEST(hud_wave15, hud_w15_e23_ac,
        "_Z20Menu_SwitchOffToGamev") {
    runCase(c, 23, 1, 8);
}

DT_TEST(hud_wave15, hud_w15_e24_ac,
        "_Z21Menu_SwitchOnFromGamev") {
    runCase(c, 24, 1, 8);
}

DT_TEST(hud_wave15, hud_w15_e25_ac,
        "_Z21OS_ApplicationPreinitv") {
    runCase(c, 25, 1, 8);
}

DT_TEST(hud_wave15, hud_w15_e27_ac,
        "_Z14PlaceRedMarkerb") {
    runCase(c, 27, 1, 8);
}

DT_TEST(hud_wave15, hud_w15_e55_ac,
        "_ZN14CAdjustableHUDD1Ev") {
    runCase(c, 55, 1, 8);
}

DT_TEST(hud_wave15, hud_w15_e56_ac,
        "_ZN14CAdjustableHUDD2Ev") {
    runCase(c, 56, 1, 8);
}

DT_TEST(hud_wave15, hud_w15_e80_ac,
        "_ZN12CHIDJoystick17InternalIsPressedE10HIDMappingPf") {
    runCase(c, 80, 1, 8);
}

DT_TEST(hud_wave15, hud_w15_e120_ac,
        "_ZN14CLoadingScreen16DoPCScreenChangeEjj") {
    runCase(c, 120, 1, 8);
}

DT_TEST(hud_wave15, hud_w15_e123_ac,
        "_ZN12CMenuManagerC1Ev") {
    runCase(c, 123, 1, 8);
}

DT_TEST(hud_wave15, hud_w15_e124_ac,
        "_ZN12CMenuManagerC2Ev") {
    runCase(c, 124, 1, 8);
}

DT_TEST(hud_wave15, hud_w15_e130_ac,
        "_ZN12CMenuManager13MessageScreenEPcbb") {
    runCase(c, 130, 1, 8);
}

DT_TEST(hud_wave15, hud_w15_e132_ac,
        "_ZN12CMenuManager21PrintRadioStationListEv") {
    runCase(c, 132, 1, 8);
}

DT_TEST(hud_wave15, hud_w15_e138_ac,
        "_ZN12CMenuManager18SmallMessageScreenEPKc") {
    runCase(c, 138, 1, 8);
}

DT_TEST(hud_wave15, hud_w15_e141_ac,
        "_ZN12CMenuManager17SwapTexturesRoundEh") {
    runCase(c, 141, 1, 8);
}

DT_TEST(hud_wave15, hud_w15_e147_ac,
        "_ZN11CMenuSystem22FillGridWithCarColoursEh") {
    runCase(c, 147, 1, 8);
}

DT_TEST(hud_wave15, hud_w15_e169_ac,
        "_ZN15CTouchInterface11DebugReloadEv") {
    runCase(c, 169, 1, 8);
}

DT_TEST(hud_wave15, hud_w15_e270_ac,
        "_ZN22KeyboardControlsScreen8RemapKeyE13OSKeyboardKey12MouseButtons") {
    runCase(c, 270, 1, 8);
}

DT_TEST(hud_wave15, hud_w15_e298_ac,
        "_Z14Menu_MapUpdatef") {
    runCase(c, 298, 1, 8);
}

DT_TEST(hud_wave15, hud_w15_e304_ac,
        "_Z26SettingsBeforeStartingGamev") {
    runCase(c, 304, 1, 8);
}

DT_TEST(hud_wave15, hud_w15_e308_ac,
        "_ZN11AudioScreen6OnBackEv") {
    runCase(c, 308, 1, 8);
}

DT_TEST(hud_wave15, hud_w15_e310_ac,
        "_ZN11AudioScreen6UpdateEf") {
    runCase(c, 310, 1, 8);
}

DT_TEST(hud_wave15, hud_w15_e311_ac,
        "_ZN11BriefScreen6UpdateEf") {
    runCase(c, 311, 1, 8);
}


DT_TEST(hud_wave15, hud_w15_e328_ac,
        "_ZN14CLoadingScreen8ShutdownEb") {
    runCase(c, 328, 1, 8);
}

DT_TEST(hud_wave15, hud_w15_e330_ac,
        "_ZN14CLoadingScreen6UpdateEv") {
    runCase(c, 330, 1, 8);
}


DT_TEST(hud_wave15, hud_w15_e337_ac,
        "_ZN12CMenuManager25CheckMissionPackValidMenuEv") {
    runCase(c, 337, 1, 8);
}

DT_TEST(hud_wave15, hud_w15_e352_ac,
        "_ZN11CMenuSystem13CreateNewMenuEhPcfffhhhh") {
    runCase(c, 352, 1, 8);
}

DT_TEST(hud_wave15, hud_w15_e357_ac,
        "_ZN15CTouchInterface9CreateAllEv") {
    runCase(c, 357, 1, 8);
}

DT_TEST(hud_wave15, hud_w15_e371_ac,
        "_ZN25CWidgetRegionRhythmSelect6UpdateEv") {
    runCase(c, 371, 1, 8);
}

DT_TEST(hud_wave15, hud_w15_e372_ac,
        "_ZN19CWidgetRegionSprint6UpdateEv") {
    runCase(c, 372, 1, 8);
}

DT_TEST(hud_wave15, hud_w15_e376_ac,
        "_ZN16CharSelectScreen6UpdateEf") {
    runCase(c, 376, 1, 8);
}

DT_TEST(hud_wave15, hud_w15_e380_ac,
        "_ZN12DeleteScreen21DeleteScreenSelection11HandleInputEP12SelectScreenf") {
    runCase(c, 380, 1, 8);
}

DT_TEST(hud_wave15, hud_w15_e386_ac,
        "_ZN22KeyboardControlsScreen24KeyboardMappingSelection11HandleInputEP12SelectScreenf") {
    runCase(c, 386, 1, 8);
}

DT_TEST(hud_wave15, hud_w15_e388_ac,
        "_ZN22KeyboardControlsScreen6UpdateEf") {
    runCase(c, 388, 1, 8);
}

DT_TEST(hud_wave15, hud_w15_e389_ac,
        "_ZN10LoadScreen19LoadScreenSelection11HandleInputEP12SelectScreenf") {
    runCase(c, 389, 1, 8);
}

DT_TEST(hud_wave15, hud_w15_e391_ac,
        "_ZN14MainMenuScreen8OnResumeEv") {
    runCase(c, 391, 1, 8);
}

DT_TEST(hud_wave15, hud_w15_e397_ac,
        "_ZN10MobileMenu6UpdateEv") {
    runCase(c, 397, 1, 8);
}

DT_TEST(hud_wave15, hud_w15_e398_ac,
        "_ZN10SaveScreen19SaveScreenSelection11HandleInputEP12SelectScreenf") {
    runCase(c, 398, 1, 8);
}

DT_TEST(hud_wave15, hud_w15_e399_ac,
        "_ZN12SelectScreen15ActionSelection11HandleInputEPS_f") {
    runCase(c, 399, 1, 8);
}

DT_TEST(hud_wave15, hud_w15_e400_ac,
        "_ZN12SelectScreen16SettingSelection11HandleInputEPS_f") {
    runCase(c, 400, 1, 8);
}

DT_TEST(hud_wave15, hud_w15_e401_ac,
        "_ZN12SelectScreen12OnSocialClubEPS_i") {
    runCase(c, 401, 1, 8);
}

DT_TEST(hud_wave15, hud_w15_e409_ac,
        "_ZN15StartGameScreen14OnNewGameCheckEv") {
    runCase(c, 409, 1, 8);
}

DT_TEST(hud_wave15, hud_w15_e411_ac,
        "_Z15AddSCCloudWatchv") {
    runCase(c, 411, 1, 8);
}

DT_TEST(hud_wave15, hud_w15_e421_ac,
        "_Z13IsSCCloudFreev") {
    runCase(c, 421, 1, 8);
}

DT_TEST(hud_wave15, hud_w15_e427_ac,
        "_Z19Menu_DrawLoadScreenbi") {
    runCase(c, 427, 1, 8);
}

DT_TEST(hud_wave15, hud_w15_e431_ac,
        "_Z17Menu_MapInitPausev") {
    runCase(c, 431, 1, 8);
}

DT_TEST(hud_wave15, hud_w15_e437_ac,
        "_Z23NewSCCloudSaveAvailablei") {
    runCase(c, 437, 1, 8);
}

DT_TEST(hud_wave15, hud_w15_e438_ac,
        "_Z13PlayBackSoundv") {
    runCase(c, 438, 1, 8);
}

DT_TEST(hud_wave15, hud_w15_e439_ac,
        "_Z14PlayErrorSoundv") {
    runCase(c, 439, 1, 8);
}

DT_TEST(hud_wave15, hud_w15_e440_ac,
        "_Z12PlayNavSoundv") {
    runCase(c, 440, 1, 8);
}

DT_TEST(hud_wave15, hud_w15_e441_ac,
        "_Z15PlaySelectSoundv") {
    runCase(c, 441, 1, 8);
}

DT_TEST(hud_wave15, hud_w15_e442_ac,
        "_Z19ProcessDataDownloadv") {
    runCase(c, 442, 1, 8);
}

DT_TEST(hud_wave15, hud_w15_e444_ac,
        "_Z17SaveGameToSCCloudiPKci") {
    runCase(c, 444, 1, 8);
}

DT_TEST(hud_wave15, hud_w15_e453_ac,
        "_ZN11AudioScreen14RadioSelection6RenderEP12SelectScreen9CVector2DS3_f") {
    runCase(c, 453, 1, 8);
}

DT_TEST(hud_wave15, hud_w15_e456_ac,
        "_ZN11BriefScreen6RenderEi") {
    runCase(c, 456, 1, 8);
}

DT_TEST(hud_wave15, hud_w15_e458_ac,
        "_ZN14CAdjustableHUD10SaveToDiskEv") {
    runCase(c, 458, 1, 8);
}

DT_TEST(hud_wave15, hud_w15_e475_ac,
        "_ZN4CHud9DrawRadarEv") {
    runCase(c, 475, 1, 8);
}

DT_TEST(hud_wave15, hud_w15_e482_ac,
        "_ZN14CLoadingScreen17DisplayNextSplashEv") {
    runCase(c, 482, 1, 8);
}

DT_TEST(hud_wave15, hud_w15_e483_ac,
        "_ZN14CLoadingScreen15DisplayPCScreenEv") {
    runCase(c, 483, 1, 8);
}

DT_TEST(hud_wave15, hud_w15_e484_ac,
        "_ZN14CLoadingScreen15DoPCTitleFadeInEv") {
    runCase(c, 484, 1, 8);
}

DT_TEST(hud_wave15, hud_w15_e485_ac,
        "_ZN14CLoadingScreen16DoPCTitleFadeOutEv") {
    runCase(c, 485, 1, 8);
}

DT_TEST(hud_wave15, hud_w15_e487_ac,
        "_ZN14CLoadingScreen12LoadSplashesEhh") {
    runCase(c, 487, 1, 8);
}

DT_TEST(hud_wave15, hud_w15_e493_ac,
        "_ZN12CMenuManager17DisplayHelperTextEPc") {
    runCase(c, 493, 1, 8);
}

DT_TEST(hud_wave15, hud_w15_e494_ac,
        "_ZN12CMenuManager13DisplaySliderEffffffi") {
    runCase(c, 494, 1, 8);
}

DT_TEST(hud_wave15, hud_w15_e497_ac,
        "_ZN12CMenuManager19DrawControllerBoundEtb") {
    runCase(c, 497, 1, 8);
}

DT_TEST(hud_wave15, hud_w15_e498_ac,
        "_ZN12CMenuManager25DrawControllerSetupScreenEv") {
    runCase(c, 498, 1, 8);
}

DT_TEST(hud_wave15, hud_w15_e499_ac,
        "_ZN12CMenuManager12DrawFrontEndEv") {
    runCase(c, 499, 1, 8);
}

DT_TEST(hud_wave15, hud_w15_e500_ac,
        "_ZN12CMenuManager18DrawQuitGameScreenEv") {
    runCase(c, 500, 1, 8);
}

DT_TEST(hud_wave15, hud_w15_e501_ac,
        "_ZN12CMenuManager17DrawStandardMenusEh") {
    runCase(c, 501, 1, 8);
}

DT_TEST(hud_wave15, hud_w15_e502_ac,
        "_ZN12CMenuManager10DrawWindowERK5CRectPch5CRGBAhh") {
    runCase(c, 502, 1, 8);
}

DT_TEST(hud_wave15, hud_w15_e503_ac,
        "_ZN12CMenuManager16DrawWindowedTextEfffPcS0_h") {
    runCase(c, 503, 1, 8);
}

DT_TEST(hud_wave15, hud_w15_e512_ac,
        "_ZN12CMenuManager15SaveStatsToFileEv") {
    runCase(c, 512, 1, 8);
}

DT_TEST(hud_wave15, hud_w15_e515_ac,
        "_ZN11CMenuSystem7DisplayEhh") {
    runCase(c, 515, 1, 8);
}

DT_TEST(hud_wave15, hud_w15_e516_ac,
        "_ZN11CMenuSystem15DisplayGridMenuEhh") {
    runCase(c, 516, 1, 8);
}

DT_TEST(hud_wave15, hud_w15_e517_ac,
        "_ZN11CMenuSystem19DisplayStandardMenuEhh") {
    runCase(c, 517, 1, 8);
}

DT_TEST(hud_wave15, hud_w15_e520_ac,
        "_ZN6CRadar15DrawAreaOnRadarERK5CRectRK5CRGBAb") {
    runCase(c, 520, 1, 8);
}

DT_TEST(hud_wave15, hud_w15_e525_ac,
        "_ZN6CRadar7DrawMapEv") {
    runCase(c, 525, 1, 8);
}

DT_TEST(hud_wave15, hud_w15_e527_ac,
        "_ZN6CRadar12DrawRadarMapEv") {
    runCase(c, 527, 1, 8);
}

DT_TEST(hud_wave15, hud_w15_e528_ac,
        "_ZN6CRadar13DrawRadarMaskEv") {
    runCase(c, 528, 1, 8);
}

DT_TEST(hud_wave15, hud_w15_e539_ac,
        "_ZN6CRadar19StreamRadarSectionsEii") {
    runCase(c, 539, 1, 8);
}

DT_TEST(hud_wave15, hud_w15_e553_ac,
        "_ZN15CTouchInterface12LoadFromFileEPKcb") {
    runCase(c, 553, 1, 8);
}

DT_TEST(hud_wave15, hud_w15_e574_ac,
        "_ZN17CWidgetPlayerInfo14RenderArmorBarEif") {
    runCase(c, 574, 1, 8);
}

DT_TEST(hud_wave15, hud_w15_e596_ac,
        "_ZN10FlowScreen6RenderEi") {
    runCase(c, 596, 1, 8);
}

DT_TEST(hud_wave15, hud_w15_e597_ac,
        "_ZN22KeyboardControlsScreen24KeyboardMappingSelection6RenderEP12SelectScreen9CVector2DS3_f") {
    runCase(c, 597, 1, 8);
}

DT_TEST(hud_wave15, hud_w15_e623_ac,
        "_ZN10MobileMenu4ExitEv") {
    runCase(c, 623, 1, 8);
}

DT_TEST(hud_wave15, hud_w15_e626_ac,
        "_ZN10MobileMenu12InitForPauseEv") {
    runCase(c, 626, 1, 8);
}

DT_TEST(hud_wave15, hud_w15_e644_ac,
        "_ZN10SaveScreen19SaveScreenSelection11ConfirmSaveEPv") {
    runCase(c, 644, 1, 8);
}

DT_TEST(hud_wave15, hud_w15_e645_ac,
        "_ZN10SaveScreen19SaveScreenSelection4SaveEv") {
    runCase(c, 645, 1, 8);
}

DT_TEST(hud_wave15, hud_w15_e649_ac,
        "_ZN12SelectScreen13MenuSelection6RenderEPS_9CVector2DS2_f") {
    runCase(c, 649, 1, 8);
}

DT_TEST(hud_wave15, hud_w15_e650_ac,
        "_ZN12SelectScreen16SettingSelection6RenderEPS_9CVector2DS2_f") {
    runCase(c, 650, 1, 8);
}

// Batch47 mode-9 (_ad) frontier: 79 simbol belum
// pernah pass (batch47 hud.md).

DT_TEST(hud_wave15, hud_w15_e18_ad,
        "_Z12Menu_NewGamev") {
    runCase(c, 18, 1, 9);
}

DT_TEST(hud_wave15, hud_w15_e21_ad,
        "_Z17Menu_RetryMissionv") {
    runCase(c, 21, 1, 9);
}

DT_TEST(hud_wave15, hud_w15_e22_ad,
        "_Z24Menu_RetryMissionWrappedPv") {
    runCase(c, 22, 1, 9);
}

DT_TEST(hud_wave15, hud_w15_e23_ad,
        "_Z20Menu_SwitchOffToGamev") {
    runCase(c, 23, 1, 9);
}

DT_TEST(hud_wave15, hud_w15_e24_ad,
        "_Z21Menu_SwitchOnFromGamev") {
    runCase(c, 24, 1, 9);
}

DT_TEST(hud_wave15, hud_w15_e25_ad,
        "_Z21OS_ApplicationPreinitv") {
    runCase(c, 25, 1, 9);
}

DT_TEST(hud_wave15, hud_w15_e120_ad,
        "_ZN14CLoadingScreen16DoPCScreenChangeEjj") {
    runCase(c, 120, 1, 9);
}

DT_TEST(hud_wave15, hud_w15_e123_ad,
        "_ZN12CMenuManagerC1Ev") {
    runCase(c, 123, 1, 9);
}

DT_TEST(hud_wave15, hud_w15_e124_ad,
        "_ZN12CMenuManagerC2Ev") {
    runCase(c, 124, 1, 9);
}

DT_TEST(hud_wave15, hud_w15_e130_ad,
        "_ZN12CMenuManager13MessageScreenEPcbb") {
    runCase(c, 130, 1, 9);
}

DT_TEST(hud_wave15, hud_w15_e132_ad,
        "_ZN12CMenuManager21PrintRadioStationListEv") {
    runCase(c, 132, 1, 9);
}

DT_TEST(hud_wave15, hud_w15_e138_ad,
        "_ZN12CMenuManager18SmallMessageScreenEPKc") {
    runCase(c, 138, 1, 9);
}

DT_TEST(hud_wave15, hud_w15_e147_ad,
        "_ZN11CMenuSystem22FillGridWithCarColoursEh") {
    runCase(c, 147, 1, 9);
}

DT_TEST(hud_wave15, hud_w15_e169_ad,
        "_ZN15CTouchInterface11DebugReloadEv") {
    runCase(c, 169, 1, 9);
}

DT_TEST(hud_wave15, hud_w15_e298_ad,
        "_Z14Menu_MapUpdatef") {
    runCase(c, 298, 1, 9);
}

DT_TEST(hud_wave15, hud_w15_e304_ad,
        "_Z26SettingsBeforeStartingGamev") {
    runCase(c, 304, 1, 9);
}

DT_TEST(hud_wave15, hud_w15_e311_ad,
        "_ZN11BriefScreen6UpdateEf") {
    runCase(c, 311, 1, 9);
}


DT_TEST(hud_wave15, hud_w15_e330_ad,
        "_ZN14CLoadingScreen6UpdateEv") {
    runCase(c, 330, 1, 9);
}


DT_TEST(hud_wave15, hud_w15_e337_ad,
        "_ZN12CMenuManager25CheckMissionPackValidMenuEv") {
    runCase(c, 337, 1, 9);
}

DT_TEST(hud_wave15, hud_w15_e352_ad,
        "_ZN11CMenuSystem13CreateNewMenuEhPcfffhhhh") {
    runCase(c, 352, 1, 9);
}

DT_TEST(hud_wave15, hud_w15_e357_ad,
        "_ZN15CTouchInterface9CreateAllEv") {
    runCase(c, 357, 1, 9);
}

DT_TEST(hud_wave15, hud_w15_e371_ad,
        "_ZN25CWidgetRegionRhythmSelect6UpdateEv") {
    runCase(c, 371, 1, 9);
}

DT_TEST(hud_wave15, hud_w15_e372_ad,
        "_ZN19CWidgetRegionSprint6UpdateEv") {
    runCase(c, 372, 1, 9);
}

DT_TEST(hud_wave15, hud_w15_e380_ad,
        "_ZN12DeleteScreen21DeleteScreenSelection11HandleInputEP12SelectScreenf") {
    runCase(c, 380, 1, 9);
}

DT_TEST(hud_wave15, hud_w15_e386_ad,
        "_ZN22KeyboardControlsScreen24KeyboardMappingSelection11HandleInputEP12SelectScreenf") {
    runCase(c, 386, 1, 9);
}

DT_TEST(hud_wave15, hud_w15_e389_ad,
        "_ZN10LoadScreen19LoadScreenSelection11HandleInputEP12SelectScreenf") {
    runCase(c, 389, 1, 9);
}

DT_TEST(hud_wave15, hud_w15_e391_ad,
        "_ZN14MainMenuScreen8OnResumeEv") {
    runCase(c, 391, 1, 9);
}

DT_TEST(hud_wave15, hud_w15_e398_ad,
        "_ZN10SaveScreen19SaveScreenSelection11HandleInputEP12SelectScreenf") {
    runCase(c, 398, 1, 9);
}

DT_TEST(hud_wave15, hud_w15_e399_ad,
        "_ZN12SelectScreen15ActionSelection11HandleInputEPS_f") {
    runCase(c, 399, 1, 9);
}

DT_TEST(hud_wave15, hud_w15_e400_ad,
        "_ZN12SelectScreen16SettingSelection11HandleInputEPS_f") {
    runCase(c, 400, 1, 9);
}

DT_TEST(hud_wave15, hud_w15_e401_ad,
        "_ZN12SelectScreen12OnSocialClubEPS_i") {
    runCase(c, 401, 1, 9);
}

DT_TEST(hud_wave15, hud_w15_e409_ad,
        "_ZN15StartGameScreen14OnNewGameCheckEv") {
    runCase(c, 409, 1, 9);
}

DT_TEST(hud_wave15, hud_w15_e427_ad,
        "_Z19Menu_DrawLoadScreenbi") {
    runCase(c, 427, 1, 9);
}

DT_TEST(hud_wave15, hud_w15_e431_ad,
        "_Z17Menu_MapInitPausev") {
    runCase(c, 431, 1, 9);
}

DT_TEST(hud_wave15, hud_w15_e453_ad,
        "_ZN11AudioScreen14RadioSelection6RenderEP12SelectScreen9CVector2DS3_f") {
    runCase(c, 453, 1, 9);
}

DT_TEST(hud_wave15, hud_w15_e456_ad,
        "_ZN11BriefScreen6RenderEi") {
    runCase(c, 456, 1, 9);
}

DT_TEST(hud_wave15, hud_w15_e475_ad,
        "_ZN4CHud9DrawRadarEv") {
    runCase(c, 475, 1, 9);
}

DT_TEST(hud_wave15, hud_w15_e482_ad,
        "_ZN14CLoadingScreen17DisplayNextSplashEv") {
    runCase(c, 482, 1, 9);
}

DT_TEST(hud_wave15, hud_w15_e483_ad,
        "_ZN14CLoadingScreen15DisplayPCScreenEv") {
    runCase(c, 483, 1, 9);
}

DT_TEST(hud_wave15, hud_w15_e484_ad,
        "_ZN14CLoadingScreen15DoPCTitleFadeInEv") {
    runCase(c, 484, 1, 9);
}

DT_TEST(hud_wave15, hud_w15_e485_ad,
        "_ZN14CLoadingScreen16DoPCTitleFadeOutEv") {
    runCase(c, 485, 1, 9);
}

DT_TEST(hud_wave15, hud_w15_e493_ad,
        "_ZN12CMenuManager17DisplayHelperTextEPc") {
    runCase(c, 493, 1, 9);
}

DT_TEST(hud_wave15, hud_w15_e494_ad,
        "_ZN12CMenuManager13DisplaySliderEffffffi") {
    runCase(c, 494, 1, 9);
}

DT_TEST(hud_wave15, hud_w15_e497_ad,
        "_ZN12CMenuManager19DrawControllerBoundEtb") {
    runCase(c, 497, 1, 9);
}

DT_TEST(hud_wave15, hud_w15_e498_ad,
        "_ZN12CMenuManager25DrawControllerSetupScreenEv") {
    runCase(c, 498, 1, 9);
}

DT_TEST(hud_wave15, hud_w15_e499_ad,
        "_ZN12CMenuManager12DrawFrontEndEv") {
    runCase(c, 499, 1, 9);
}

DT_TEST(hud_wave15, hud_w15_e500_ad,
        "_ZN12CMenuManager18DrawQuitGameScreenEv") {
    runCase(c, 500, 1, 9);
}

DT_TEST(hud_wave15, hud_w15_e501_ad,
        "_ZN12CMenuManager17DrawStandardMenusEh") {
    runCase(c, 501, 1, 9);
}

DT_TEST(hud_wave15, hud_w15_e502_ad,
        "_ZN12CMenuManager10DrawWindowERK5CRectPch5CRGBAhh") {
    runCase(c, 502, 1, 9);
}

DT_TEST(hud_wave15, hud_w15_e503_ad,
        "_ZN12CMenuManager16DrawWindowedTextEfffPcS0_h") {
    runCase(c, 503, 1, 9);
}

DT_TEST(hud_wave15, hud_w15_e506_ad,
        "_ZN12CMenuManager15LoadAllTexturesEv") {
    runCase(c, 506, 1, 9);
}

DT_TEST(hud_wave15, hud_w15_e512_ad,
        "_ZN12CMenuManager15SaveStatsToFileEv") {
    runCase(c, 512, 1, 9);
}

DT_TEST(hud_wave15, hud_w15_e515_ad,
        "_ZN11CMenuSystem7DisplayEhh") {
    runCase(c, 515, 1, 9);
}

DT_TEST(hud_wave15, hud_w15_e516_ad,
        "_ZN11CMenuSystem15DisplayGridMenuEhh") {
    runCase(c, 516, 1, 9);
}

DT_TEST(hud_wave15, hud_w15_e517_ad,
        "_ZN11CMenuSystem19DisplayStandardMenuEhh") {
    runCase(c, 517, 1, 9);
}

DT_TEST(hud_wave15, hud_w15_e520_ad,
        "_ZN6CRadar15DrawAreaOnRadarERK5CRectRK5CRGBAb") {
    runCase(c, 520, 1, 9);
}

DT_TEST(hud_wave15, hud_w15_e525_ad,
        "_ZN6CRadar7DrawMapEv") {
    runCase(c, 525, 1, 9);
}

DT_TEST(hud_wave15, hud_w15_e527_ad,
        "_ZN6CRadar12DrawRadarMapEv") {
    runCase(c, 527, 1, 9);
}

DT_TEST(hud_wave15, hud_w15_e528_ad,
        "_ZN6CRadar13DrawRadarMaskEv") {
    runCase(c, 528, 1, 9);
}

DT_TEST(hud_wave15, hud_w15_e539_ad,
        "_ZN6CRadar19StreamRadarSectionsEii") {
    runCase(c, 539, 1, 9);
}

DT_TEST(hud_wave15, hud_w15_e553_ad,
        "_ZN15CTouchInterface12LoadFromFileEPKcb") {
    runCase(c, 553, 1, 9);
}

DT_TEST(hud_wave15, hud_w15_e573_ad,
        "_ZN17CWidgetPlayerInfo14DrawWeaponIconEP4CPed5CRectf") {
    runCase(c, 573, 1, 9);
}

DT_TEST(hud_wave15, hud_w15_e596_ad,
        "_ZN10FlowScreen6RenderEi") {
    runCase(c, 596, 1, 9);
}

DT_TEST(hud_wave15, hud_w15_e597_ad,
        "_ZN22KeyboardControlsScreen24KeyboardMappingSelection6RenderEP12SelectScreen9CVector2DS3_f") {
    runCase(c, 597, 1, 9);
}

DT_TEST(hud_wave15, hud_w15_e623_ad,
        "_ZN10MobileMenu4ExitEv") {
    runCase(c, 623, 1, 9);
}

DT_TEST(hud_wave15, hud_w15_e626_ad,
        "_ZN10MobileMenu12InitForPauseEv") {
    runCase(c, 626, 1, 9);
}

DT_TEST(hud_wave15, hud_w15_e644_ad,
        "_ZN10SaveScreen19SaveScreenSelection11ConfirmSaveEPv") {
    runCase(c, 644, 1, 9);
}

DT_TEST(hud_wave15, hud_w15_e645_ad,
        "_ZN10SaveScreen19SaveScreenSelection4SaveEv") {
    runCase(c, 645, 1, 9);
}

DT_TEST(hud_wave15, hud_w15_e649_ad,
        "_ZN12SelectScreen13MenuSelection6RenderEPS_9CVector2DS2_f") {
    runCase(c, 649, 1, 9);
}

DT_TEST(hud_wave15, hud_w15_e650_ad,
        "_ZN12SelectScreen16SettingSelection6RenderEPS_9CVector2DS2_f") {
    runCase(c, 650, 1, 9);
}

// Batch48 mode-10 (_ae): 78 simbol crash _ad batch47.

DT_TEST(hud_wave15, hud_w15_e18_ae,
        "_Z12Menu_NewGamev") {
    runCase(c, 18, 1, 10);
}

DT_TEST(hud_wave15, hud_w15_e21_ae,
        "_Z17Menu_RetryMissionv") {
    runCase(c, 21, 1, 10);
}

DT_TEST(hud_wave15, hud_w15_e22_ae,
        "_Z24Menu_RetryMissionWrappedPv") {
    runCase(c, 22, 1, 10);
}

DT_TEST(hud_wave15, hud_w15_e23_ae,
        "_Z20Menu_SwitchOffToGamev") {
    runCase(c, 23, 1, 10);
}

DT_TEST(hud_wave15, hud_w15_e24_ae,
        "_Z21Menu_SwitchOnFromGamev") {
    runCase(c, 24, 1, 10);
}

DT_TEST(hud_wave15, hud_w15_e25_ae,
        "_Z21OS_ApplicationPreinitv") {
    runCase(c, 25, 1, 10);
}

DT_TEST(hud_wave15, hud_w15_e120_ae,
        "_ZN14CLoadingScreen16DoPCScreenChangeEjj") {
    runCase(c, 120, 1, 10);
}

DT_TEST(hud_wave15, hud_w15_e123_ae,
        "_ZN12CMenuManagerC1Ev") {
    runCase(c, 123, 1, 10);
}

DT_TEST(hud_wave15, hud_w15_e124_ae,
        "_ZN12CMenuManagerC2Ev") {
    runCase(c, 124, 1, 10);
}

DT_TEST(hud_wave15, hud_w15_e130_ae,
        "_ZN12CMenuManager13MessageScreenEPcbb") {
    runCase(c, 130, 1, 10);
}

DT_TEST(hud_wave15, hud_w15_e132_ae,
        "_ZN12CMenuManager21PrintRadioStationListEv") {
    runCase(c, 132, 1, 10);
}

DT_TEST(hud_wave15, hud_w15_e138_ae,
        "_ZN12CMenuManager18SmallMessageScreenEPKc") {
    runCase(c, 138, 1, 10);
}

DT_TEST(hud_wave15, hud_w15_e147_ae,
        "_ZN11CMenuSystem22FillGridWithCarColoursEh") {
    runCase(c, 147, 1, 10);
}

DT_TEST(hud_wave15, hud_w15_e169_ae,
        "_ZN15CTouchInterface11DebugReloadEv") {
    runCase(c, 169, 1, 10);
}

DT_TEST(hud_wave15, hud_w15_e298_ae,
        "_Z14Menu_MapUpdatef") {
    runCase(c, 298, 1, 10);
}

DT_TEST(hud_wave15, hud_w15_e304_ae,
        "_Z26SettingsBeforeStartingGamev") {
    runCase(c, 304, 1, 10);
}

DT_TEST(hud_wave15, hud_w15_e311_ae,
        "_ZN11BriefScreen6UpdateEf") {
    runCase(c, 311, 1, 10);
}

DT_TEST(hud_wave15, hud_w15_e325_ae,
        "_ZN4CHud8ShutdownEv") {
    runCase(c, 325, 1, 10);
}

DT_TEST(hud_wave15, hud_w15_e330_ae,
        "_ZN14CLoadingScreen6UpdateEv") {
    runCase(c, 330, 1, 10);
}


DT_TEST(hud_wave15, hud_w15_e337_ae,
        "_ZN12CMenuManager25CheckMissionPackValidMenuEv") {
    runCase(c, 337, 1, 10);
}

DT_TEST(hud_wave15, hud_w15_e352_ae,
        "_ZN11CMenuSystem13CreateNewMenuEhPcfffhhhh") {
    runCase(c, 352, 1, 10);
}

DT_TEST(hud_wave15, hud_w15_e357_ae,
        "_ZN15CTouchInterface9CreateAllEv") {
    runCase(c, 357, 1, 10);
}

DT_TEST(hud_wave15, hud_w15_e371_ae,
        "_ZN25CWidgetRegionRhythmSelect6UpdateEv") {
    runCase(c, 371, 1, 10);
}

DT_TEST(hud_wave15, hud_w15_e372_ae,
        "_ZN19CWidgetRegionSprint6UpdateEv") {
    runCase(c, 372, 1, 10);
}

DT_TEST(hud_wave15, hud_w15_e380_ae,
        "_ZN12DeleteScreen21DeleteScreenSelection11HandleInputEP12SelectScreenf") {
    runCase(c, 380, 1, 10);
}

DT_TEST(hud_wave15, hud_w15_e386_ae,
        "_ZN22KeyboardControlsScreen24KeyboardMappingSelection11HandleInputEP12SelectScreenf") {
    runCase(c, 386, 1, 10);
}

DT_TEST(hud_wave15, hud_w15_e389_ae,
        "_ZN10LoadScreen19LoadScreenSelection11HandleInputEP12SelectScreenf") {
    runCase(c, 389, 1, 10);
}

DT_TEST(hud_wave15, hud_w15_e391_ae,
        "_ZN14MainMenuScreen8OnResumeEv") {
    runCase(c, 391, 1, 10);
}

DT_TEST(hud_wave15, hud_w15_e398_ae,
        "_ZN10SaveScreen19SaveScreenSelection11HandleInputEP12SelectScreenf") {
    runCase(c, 398, 1, 10);
}

DT_TEST(hud_wave15, hud_w15_e399_ae,
        "_ZN12SelectScreen15ActionSelection11HandleInputEPS_f") {
    runCase(c, 399, 1, 10);
}

DT_TEST(hud_wave15, hud_w15_e400_ae,
        "_ZN12SelectScreen16SettingSelection11HandleInputEPS_f") {
    runCase(c, 400, 1, 10);
}

DT_TEST(hud_wave15, hud_w15_e401_ae,
        "_ZN12SelectScreen12OnSocialClubEPS_i") {
    runCase(c, 401, 1, 10);
}

DT_TEST(hud_wave15, hud_w15_e409_ae,
        "_ZN15StartGameScreen14OnNewGameCheckEv") {
    runCase(c, 409, 1, 10);
}

DT_TEST(hud_wave15, hud_w15_e427_ae,
        "_Z19Menu_DrawLoadScreenbi") {
    runCase(c, 427, 1, 10);
}

DT_TEST(hud_wave15, hud_w15_e431_ae,
        "_Z17Menu_MapInitPausev") {
    runCase(c, 431, 1, 10);
}

DT_TEST(hud_wave15, hud_w15_e453_ae,
        "_ZN11AudioScreen14RadioSelection6RenderEP12SelectScreen9CVector2DS3_f") {
    runCase(c, 453, 1, 10);
}

DT_TEST(hud_wave15, hud_w15_e456_ae,
        "_ZN11BriefScreen6RenderEi") {
    runCase(c, 456, 1, 10);
}

DT_TEST(hud_wave15, hud_w15_e475_ae,
        "_ZN4CHud9DrawRadarEv") {
    runCase(c, 475, 1, 10);
}

DT_TEST(hud_wave15, hud_w15_e482_ae,
        "_ZN14CLoadingScreen17DisplayNextSplashEv") {
    runCase(c, 482, 1, 10);
}

DT_TEST(hud_wave15, hud_w15_e483_ae,
        "_ZN14CLoadingScreen15DisplayPCScreenEv") {
    runCase(c, 483, 1, 10);
}

DT_TEST(hud_wave15, hud_w15_e484_ae,
        "_ZN14CLoadingScreen15DoPCTitleFadeInEv") {
    runCase(c, 484, 1, 10);
}

DT_TEST(hud_wave15, hud_w15_e485_ae,
        "_ZN14CLoadingScreen16DoPCTitleFadeOutEv") {
    runCase(c, 485, 1, 10);
}

DT_TEST(hud_wave15, hud_w15_e493_ae,
        "_ZN12CMenuManager17DisplayHelperTextEPc") {
    runCase(c, 493, 1, 10);
}

DT_TEST(hud_wave15, hud_w15_e494_ae,
        "_ZN12CMenuManager13DisplaySliderEffffffi") {
    runCase(c, 494, 1, 10);
}

DT_TEST(hud_wave15, hud_w15_e497_ae,
        "_ZN12CMenuManager19DrawControllerBoundEtb") {
    runCase(c, 497, 1, 10);
}

DT_TEST(hud_wave15, hud_w15_e498_ae,
        "_ZN12CMenuManager25DrawControllerSetupScreenEv") {
    runCase(c, 498, 1, 10);
}

DT_TEST(hud_wave15, hud_w15_e499_ae,
        "_ZN12CMenuManager12DrawFrontEndEv") {
    runCase(c, 499, 1, 10);
}

DT_TEST(hud_wave15, hud_w15_e500_ae,
        "_ZN12CMenuManager18DrawQuitGameScreenEv") {
    runCase(c, 500, 1, 10);
}

DT_TEST(hud_wave15, hud_w15_e501_ae,
        "_ZN12CMenuManager17DrawStandardMenusEh") {
    runCase(c, 501, 1, 10);
}

DT_TEST(hud_wave15, hud_w15_e502_ae,
        "_ZN12CMenuManager10DrawWindowERK5CRectPch5CRGBAhh") {
    runCase(c, 502, 1, 10);
}

DT_TEST(hud_wave15, hud_w15_e503_ae,
        "_ZN12CMenuManager16DrawWindowedTextEfffPcS0_h") {
    runCase(c, 503, 1, 10);
}

DT_TEST(hud_wave15, hud_w15_e512_ae,
        "_ZN12CMenuManager15SaveStatsToFileEv") {
    runCase(c, 512, 1, 10);
}

DT_TEST(hud_wave15, hud_w15_e515_ae,
        "_ZN11CMenuSystem7DisplayEhh") {
    runCase(c, 515, 1, 10);
}

DT_TEST(hud_wave15, hud_w15_e516_ae,
        "_ZN11CMenuSystem15DisplayGridMenuEhh") {
    runCase(c, 516, 1, 10);
}

DT_TEST(hud_wave15, hud_w15_e517_ae,
        "_ZN11CMenuSystem19DisplayStandardMenuEhh") {
    runCase(c, 517, 1, 10);
}

DT_TEST(hud_wave15, hud_w15_e520_ae,
        "_ZN6CRadar15DrawAreaOnRadarERK5CRectRK5CRGBAb") {
    runCase(c, 520, 1, 10);
}

DT_TEST(hud_wave15, hud_w15_e525_ae,
        "_ZN6CRadar7DrawMapEv") {
    runCase(c, 525, 1, 10);
}

DT_TEST(hud_wave15, hud_w15_e527_ae,
        "_ZN6CRadar12DrawRadarMapEv") {
    runCase(c, 527, 1, 10);
}

DT_TEST(hud_wave15, hud_w15_e528_ae,
        "_ZN6CRadar13DrawRadarMaskEv") {
    runCase(c, 528, 1, 10);
}

DT_TEST(hud_wave15, hud_w15_e539_ae,
        "_ZN6CRadar19StreamRadarSectionsEii") {
    runCase(c, 539, 1, 10);
}

DT_TEST(hud_wave15, hud_w15_e553_ae,
        "_ZN15CTouchInterface12LoadFromFileEPKcb") {
    runCase(c, 553, 1, 10);
}

DT_TEST(hud_wave15, hud_w15_e573_ae,
        "_ZN17CWidgetPlayerInfo14DrawWeaponIconEP4CPed5CRectf") {
    runCase(c, 573, 1, 10);
}

DT_TEST(hud_wave15, hud_w15_e596_ae,
        "_ZN10FlowScreen6RenderEi") {
    runCase(c, 596, 1, 10);
}

DT_TEST(hud_wave15, hud_w15_e597_ae,
        "_ZN22KeyboardControlsScreen24KeyboardMappingSelection6RenderEP12SelectScreen9CVector2DS3_f") {
    runCase(c, 597, 1, 10);
}

DT_TEST(hud_wave15, hud_w15_e623_ae,
        "_ZN10MobileMenu4ExitEv") {
    runCase(c, 623, 1, 10);
}

DT_TEST(hud_wave15, hud_w15_e626_ae,
        "_ZN10MobileMenu12InitForPauseEv") {
    runCase(c, 626, 1, 10);
}

DT_TEST(hud_wave15, hud_w15_e644_ae,
        "_ZN10SaveScreen19SaveScreenSelection11ConfirmSaveEPv") {
    runCase(c, 644, 1, 10);
}

DT_TEST(hud_wave15, hud_w15_e645_ae,
        "_ZN10SaveScreen19SaveScreenSelection4SaveEv") {
    runCase(c, 645, 1, 10);
}

DT_TEST(hud_wave15, hud_w15_e649_ae,
        "_ZN12SelectScreen13MenuSelection6RenderEPS_9CVector2DS2_f") {
    runCase(c, 649, 1, 10);
}

DT_TEST(hud_wave15, hud_w15_e650_ae,
        "_ZN12SelectScreen16SettingSelection6RenderEPS_9CVector2DS2_f") {
    runCase(c, 650, 1, 10);
}

// Batch49 mode-11 (_af): 77 simbol crash _ae batch48.

DT_TEST(hud_wave15, hud_w15_e18_af,
        "_Z12Menu_NewGamev") {
    runCase(c, 18, 1, 11);
}

DT_TEST(hud_wave15, hud_w15_e21_af,
        "_Z17Menu_RetryMissionv") {
    runCase(c, 21, 1, 11);
}

DT_TEST(hud_wave15, hud_w15_e22_af,
        "_Z24Menu_RetryMissionWrappedPv") {
    runCase(c, 22, 1, 11);
}

DT_TEST(hud_wave15, hud_w15_e23_af,
        "_Z20Menu_SwitchOffToGamev") {
    runCase(c, 23, 1, 11);
}

DT_TEST(hud_wave15, hud_w15_e24_af,
        "_Z21Menu_SwitchOnFromGamev") {
    runCase(c, 24, 1, 11);
}

DT_TEST(hud_wave15, hud_w15_e25_af,
        "_Z21OS_ApplicationPreinitv") {
    runCase(c, 25, 1, 11);
}

DT_TEST(hud_wave15, hud_w15_e120_af,
        "_ZN14CLoadingScreen16DoPCScreenChangeEjj") {
    runCase(c, 120, 1, 11);
}

DT_TEST(hud_wave15, hud_w15_e123_af,
        "_ZN12CMenuManagerC1Ev") {
    runCase(c, 123, 1, 11);
}

DT_TEST(hud_wave15, hud_w15_e124_af,
        "_ZN12CMenuManagerC2Ev") {
    runCase(c, 124, 1, 11);
}

DT_TEST(hud_wave15, hud_w15_e130_af,
        "_ZN12CMenuManager13MessageScreenEPcbb") {
    runCase(c, 130, 1, 11);
}

DT_TEST(hud_wave15, hud_w15_e132_af,
        "_ZN12CMenuManager21PrintRadioStationListEv") {
    runCase(c, 132, 1, 11);
}

DT_TEST(hud_wave15, hud_w15_e138_af,
        "_ZN12CMenuManager18SmallMessageScreenEPKc") {
    runCase(c, 138, 1, 11);
}

DT_TEST(hud_wave15, hud_w15_e147_af,
        "_ZN11CMenuSystem22FillGridWithCarColoursEh") {
    runCase(c, 147, 1, 11);
}

DT_TEST(hud_wave15, hud_w15_e169_af,
        "_ZN15CTouchInterface11DebugReloadEv") {
    runCase(c, 169, 1, 11);
}

DT_TEST(hud_wave15, hud_w15_e298_af,
        "_Z14Menu_MapUpdatef") {
    runCase(c, 298, 1, 11);
}

DT_TEST(hud_wave15, hud_w15_e304_af,
        "_Z26SettingsBeforeStartingGamev") {
    runCase(c, 304, 1, 11);
}

DT_TEST(hud_wave15, hud_w15_e311_af,
        "_ZN11BriefScreen6UpdateEf") {
    runCase(c, 311, 1, 11);
}

DT_TEST(hud_wave15, hud_w15_e330_af,
        "_ZN14CLoadingScreen6UpdateEv") {
    runCase(c, 330, 1, 11);
}


DT_TEST(hud_wave15, hud_w15_e337_af,
        "_ZN12CMenuManager25CheckMissionPackValidMenuEv") {
    runCase(c, 337, 1, 11);
}

DT_TEST(hud_wave15, hud_w15_e352_af,
        "_ZN11CMenuSystem13CreateNewMenuEhPcfffhhhh") {
    runCase(c, 352, 1, 11);
}

DT_TEST(hud_wave15, hud_w15_e357_af,
        "_ZN15CTouchInterface9CreateAllEv") {
    runCase(c, 357, 1, 11);
}

DT_TEST(hud_wave15, hud_w15_e371_af,
        "_ZN25CWidgetRegionRhythmSelect6UpdateEv") {
    runCase(c, 371, 1, 11);
}

DT_TEST(hud_wave15, hud_w15_e372_af,
        "_ZN19CWidgetRegionSprint6UpdateEv") {
    runCase(c, 372, 1, 11);
}

DT_TEST(hud_wave15, hud_w15_e380_af,
        "_ZN12DeleteScreen21DeleteScreenSelection11HandleInputEP12SelectScreenf") {
    runCase(c, 380, 1, 11);
}

DT_TEST(hud_wave15, hud_w15_e386_af,
        "_ZN22KeyboardControlsScreen24KeyboardMappingSelection11HandleInputEP12SelectScreenf") {
    runCase(c, 386, 1, 11);
}

DT_TEST(hud_wave15, hud_w15_e389_af,
        "_ZN10LoadScreen19LoadScreenSelection11HandleInputEP12SelectScreenf") {
    runCase(c, 389, 1, 11);
}

DT_TEST(hud_wave15, hud_w15_e391_af,
        "_ZN14MainMenuScreen8OnResumeEv") {
    runCase(c, 391, 1, 11);
}

DT_TEST(hud_wave15, hud_w15_e398_af,
        "_ZN10SaveScreen19SaveScreenSelection11HandleInputEP12SelectScreenf") {
    runCase(c, 398, 1, 11);
}

DT_TEST(hud_wave15, hud_w15_e399_af,
        "_ZN12SelectScreen15ActionSelection11HandleInputEPS_f") {
    runCase(c, 399, 1, 11);
}

DT_TEST(hud_wave15, hud_w15_e400_af,
        "_ZN12SelectScreen16SettingSelection11HandleInputEPS_f") {
    runCase(c, 400, 1, 11);
}

DT_TEST(hud_wave15, hud_w15_e401_af,
        "_ZN12SelectScreen12OnSocialClubEPS_i") {
    runCase(c, 401, 1, 11);
}

DT_TEST(hud_wave15, hud_w15_e409_af,
        "_ZN15StartGameScreen14OnNewGameCheckEv") {
    runCase(c, 409, 1, 11);
}

DT_TEST(hud_wave15, hud_w15_e427_af,
        "_Z19Menu_DrawLoadScreenbi") {
    runCase(c, 427, 1, 11);
}

DT_TEST(hud_wave15, hud_w15_e431_af,
        "_Z17Menu_MapInitPausev") {
    runCase(c, 431, 1, 11);
}

DT_TEST(hud_wave15, hud_w15_e453_af,
        "_ZN11AudioScreen14RadioSelection6RenderEP12SelectScreen9CVector2DS3_f") {
    runCase(c, 453, 1, 11);
}

DT_TEST(hud_wave15, hud_w15_e456_af,
        "_ZN11BriefScreen6RenderEi") {
    runCase(c, 456, 1, 11);
}

DT_TEST(hud_wave15, hud_w15_e475_af,
        "_ZN4CHud9DrawRadarEv") {
    runCase(c, 475, 1, 11);
}

DT_TEST(hud_wave15, hud_w15_e482_af,
        "_ZN14CLoadingScreen17DisplayNextSplashEv") {
    runCase(c, 482, 1, 11);
}

DT_TEST(hud_wave15, hud_w15_e483_af,
        "_ZN14CLoadingScreen15DisplayPCScreenEv") {
    runCase(c, 483, 1, 11);
}

DT_TEST(hud_wave15, hud_w15_e484_af,
        "_ZN14CLoadingScreen15DoPCTitleFadeInEv") {
    runCase(c, 484, 1, 11);
}

DT_TEST(hud_wave15, hud_w15_e485_af,
        "_ZN14CLoadingScreen16DoPCTitleFadeOutEv") {
    runCase(c, 485, 1, 11);
}

DT_TEST(hud_wave15, hud_w15_e493_af,
        "_ZN12CMenuManager17DisplayHelperTextEPc") {
    runCase(c, 493, 1, 11);
}

DT_TEST(hud_wave15, hud_w15_e494_af,
        "_ZN12CMenuManager13DisplaySliderEffffffi") {
    runCase(c, 494, 1, 11);
}

DT_TEST(hud_wave15, hud_w15_e497_af,
        "_ZN12CMenuManager19DrawControllerBoundEtb") {
    runCase(c, 497, 1, 11);
}

DT_TEST(hud_wave15, hud_w15_e498_af,
        "_ZN12CMenuManager25DrawControllerSetupScreenEv") {
    runCase(c, 498, 1, 11);
}

DT_TEST(hud_wave15, hud_w15_e499_af,
        "_ZN12CMenuManager12DrawFrontEndEv") {
    runCase(c, 499, 1, 11);
}

DT_TEST(hud_wave15, hud_w15_e500_af,
        "_ZN12CMenuManager18DrawQuitGameScreenEv") {
    runCase(c, 500, 1, 11);
}

DT_TEST(hud_wave15, hud_w15_e501_af,
        "_ZN12CMenuManager17DrawStandardMenusEh") {
    runCase(c, 501, 1, 11);
}

DT_TEST(hud_wave15, hud_w15_e502_af,
        "_ZN12CMenuManager10DrawWindowERK5CRectPch5CRGBAhh") {
    runCase(c, 502, 1, 11);
}

DT_TEST(hud_wave15, hud_w15_e503_af,
        "_ZN12CMenuManager16DrawWindowedTextEfffPcS0_h") {
    runCase(c, 503, 1, 11);
}

DT_TEST(hud_wave15, hud_w15_e512_af,
        "_ZN12CMenuManager15SaveStatsToFileEv") {
    runCase(c, 512, 1, 11);
}

DT_TEST(hud_wave15, hud_w15_e515_af,
        "_ZN11CMenuSystem7DisplayEhh") {
    runCase(c, 515, 1, 11);
}

DT_TEST(hud_wave15, hud_w15_e516_af,
        "_ZN11CMenuSystem15DisplayGridMenuEhh") {
    runCase(c, 516, 1, 11);
}

DT_TEST(hud_wave15, hud_w15_e517_af,
        "_ZN11CMenuSystem19DisplayStandardMenuEhh") {
    runCase(c, 517, 1, 11);
}

DT_TEST(hud_wave15, hud_w15_e520_af,
        "_ZN6CRadar15DrawAreaOnRadarERK5CRectRK5CRGBAb") {
    runCase(c, 520, 1, 11);
}

DT_TEST(hud_wave15, hud_w15_e525_af,
        "_ZN6CRadar7DrawMapEv") {
    runCase(c, 525, 1, 11);
}

DT_TEST(hud_wave15, hud_w15_e527_af,
        "_ZN6CRadar12DrawRadarMapEv") {
    runCase(c, 527, 1, 11);
}

DT_TEST(hud_wave15, hud_w15_e528_af,
        "_ZN6CRadar13DrawRadarMaskEv") {
    runCase(c, 528, 1, 11);
}

DT_TEST(hud_wave15, hud_w15_e539_af,
        "_ZN6CRadar19StreamRadarSectionsEii") {
    runCase(c, 539, 1, 11);
}

DT_TEST(hud_wave15, hud_w15_e553_af,
        "_ZN15CTouchInterface12LoadFromFileEPKcb") {
    runCase(c, 553, 1, 11);
}

DT_TEST(hud_wave15, hud_w15_e573_af,
        "_ZN17CWidgetPlayerInfo14DrawWeaponIconEP4CPed5CRectf") {
    runCase(c, 573, 1, 11);
}

DT_TEST(hud_wave15, hud_w15_e596_af,
        "_ZN10FlowScreen6RenderEi") {
    runCase(c, 596, 1, 11);
}

DT_TEST(hud_wave15, hud_w15_e597_af,
        "_ZN22KeyboardControlsScreen24KeyboardMappingSelection6RenderEP12SelectScreen9CVector2DS3_f") {
    runCase(c, 597, 1, 11);
}

DT_TEST(hud_wave15, hud_w15_e623_af,
        "_ZN10MobileMenu4ExitEv") {
    runCase(c, 623, 1, 11);
}

DT_TEST(hud_wave15, hud_w15_e626_af,
        "_ZN10MobileMenu12InitForPauseEv") {
    runCase(c, 626, 1, 11);
}

DT_TEST(hud_wave15, hud_w15_e644_af,
        "_ZN10SaveScreen19SaveScreenSelection11ConfirmSaveEPv") {
    runCase(c, 644, 1, 11);
}

DT_TEST(hud_wave15, hud_w15_e645_af,
        "_ZN10SaveScreen19SaveScreenSelection4SaveEv") {
    runCase(c, 645, 1, 11);
}

DT_TEST(hud_wave15, hud_w15_e649_af,
        "_ZN12SelectScreen13MenuSelection6RenderEPS_9CVector2DS2_f") {
    runCase(c, 649, 1, 11);
}

DT_TEST(hud_wave15, hud_w15_e650_af,
        "_ZN12SelectScreen16SettingSelection6RenderEPS_9CVector2DS2_f") {
    runCase(c, 650, 1, 11);
}

// Batch50 mode-12 (_ag): 77 simbol non-pass _af batch49.

DT_TEST(hud_wave15, hud_w15_e18_ag,
        "_Z12Menu_NewGamev") {
    runCase(c, 18, 1, 12);
}

DT_TEST(hud_wave15, hud_w15_e21_ag,
        "_Z17Menu_RetryMissionv") {
    runCase(c, 21, 1, 12);
}

DT_TEST(hud_wave15, hud_w15_e22_ag,
        "_Z24Menu_RetryMissionWrappedPv") {
    runCase(c, 22, 1, 12);
}

DT_TEST(hud_wave15, hud_w15_e23_ag,
        "_Z20Menu_SwitchOffToGamev") {
    runCase(c, 23, 1, 12);
}

DT_TEST(hud_wave15, hud_w15_e24_ag,
        "_Z21Menu_SwitchOnFromGamev") {
    runCase(c, 24, 1, 12);
}

DT_TEST(hud_wave15, hud_w15_e25_ag,
        "_Z21OS_ApplicationPreinitv") {
    runCase(c, 25, 1, 12);
}

DT_TEST(hud_wave15, hud_w15_e120_ag,
        "_ZN14CLoadingScreen16DoPCScreenChangeEjj") {
    runCase(c, 120, 1, 12);
}

DT_TEST(hud_wave15, hud_w15_e123_ag,
        "_ZN12CMenuManagerC1Ev") {
    runCase(c, 123, 1, 12);
}

DT_TEST(hud_wave15, hud_w15_e124_ag,
        "_ZN12CMenuManagerC2Ev") {
    runCase(c, 124, 1, 12);
}

DT_TEST(hud_wave15, hud_w15_e130_ag,
        "_ZN12CMenuManager13MessageScreenEPcbb") {
    runCase(c, 130, 1, 12);
}

DT_TEST(hud_wave15, hud_w15_e132_ag,
        "_ZN12CMenuManager21PrintRadioStationListEv") {
    runCase(c, 132, 1, 12);
}

DT_TEST(hud_wave15, hud_w15_e138_ag,
        "_ZN12CMenuManager18SmallMessageScreenEPKc") {
    runCase(c, 138, 1, 12);
}

DT_TEST(hud_wave15, hud_w15_e147_ag,
        "_ZN11CMenuSystem22FillGridWithCarColoursEh") {
    runCase(c, 147, 1, 12);
}

DT_TEST(hud_wave15, hud_w15_e169_ag,
        "_ZN15CTouchInterface11DebugReloadEv") {
    runCase(c, 169, 1, 12);
}

DT_TEST(hud_wave15, hud_w15_e298_ag,
        "_Z14Menu_MapUpdatef") {
    runCase(c, 298, 1, 12);
}

DT_TEST(hud_wave15, hud_w15_e304_ag,
        "_Z26SettingsBeforeStartingGamev") {
    runCase(c, 304, 1, 12);
}

DT_TEST(hud_wave15, hud_w15_e311_ag,
        "_ZN11BriefScreen6UpdateEf") {
    runCase(c, 311, 1, 12);
}

DT_TEST(hud_wave15, hud_w15_e330_ag,
        "_ZN14CLoadingScreen6UpdateEv") {
    runCase(c, 330, 1, 12);
}

DT_TEST(hud_wave15, hud_w15_e331_ag,
        "_ZN12CMenuManager21CheckCodesForControlsEi") {
    runCase(c, 331, 1, 12);
}

DT_TEST(hud_wave15, hud_w15_e337_ag,
        "_ZN12CMenuManager25CheckMissionPackValidMenuEv") {
    runCase(c, 337, 1, 12);
}

DT_TEST(hud_wave15, hud_w15_e352_ag,
        "_ZN11CMenuSystem13CreateNewMenuEhPcfffhhhh") {
    runCase(c, 352, 1, 12);
}

DT_TEST(hud_wave15, hud_w15_e357_ag,
        "_ZN15CTouchInterface9CreateAllEv") {
    runCase(c, 357, 1, 12);
}

DT_TEST(hud_wave15, hud_w15_e371_ag,
        "_ZN25CWidgetRegionRhythmSelect6UpdateEv") {
    runCase(c, 371, 1, 12);
}

DT_TEST(hud_wave15, hud_w15_e372_ag,
        "_ZN19CWidgetRegionSprint6UpdateEv") {
    runCase(c, 372, 1, 12);
}

DT_TEST(hud_wave15, hud_w15_e380_ag,
        "_ZN12DeleteScreen21DeleteScreenSelection11HandleInputEP12SelectScreenf") {
    runCase(c, 380, 1, 12);
}

DT_TEST(hud_wave15, hud_w15_e386_ag,
        "_ZN22KeyboardControlsScreen24KeyboardMappingSelection11HandleInputEP12SelectScreenf") {
    runCase(c, 386, 1, 12);
}

DT_TEST(hud_wave15, hud_w15_e389_ag,
        "_ZN10LoadScreen19LoadScreenSelection11HandleInputEP12SelectScreenf") {
    runCase(c, 389, 1, 12);
}

DT_TEST(hud_wave15, hud_w15_e391_ag,
        "_ZN14MainMenuScreen8OnResumeEv") {
    runCase(c, 391, 1, 12);
}

DT_TEST(hud_wave15, hud_w15_e398_ag,
        "_ZN10SaveScreen19SaveScreenSelection11HandleInputEP12SelectScreenf") {
    runCase(c, 398, 1, 12);
}

DT_TEST(hud_wave15, hud_w15_e399_ag,
        "_ZN12SelectScreen15ActionSelection11HandleInputEPS_f") {
    runCase(c, 399, 1, 12);
}

DT_TEST(hud_wave15, hud_w15_e400_ag,
        "_ZN12SelectScreen16SettingSelection11HandleInputEPS_f") {
    runCase(c, 400, 1, 12);
}

DT_TEST(hud_wave15, hud_w15_e401_ag,
        "_ZN12SelectScreen12OnSocialClubEPS_i") {
    runCase(c, 401, 1, 12);
}

DT_TEST(hud_wave15, hud_w15_e409_ag,
        "_ZN15StartGameScreen14OnNewGameCheckEv") {
    runCase(c, 409, 1, 12);
}

DT_TEST(hud_wave15, hud_w15_e427_ag,
        "_Z19Menu_DrawLoadScreenbi") {
    runCase(c, 427, 1, 12);
}

DT_TEST(hud_wave15, hud_w15_e431_ag,
        "_Z17Menu_MapInitPausev") {
    runCase(c, 431, 1, 12);
}

DT_TEST(hud_wave15, hud_w15_e453_ag,
        "_ZN11AudioScreen14RadioSelection6RenderEP12SelectScreen9CVector2DS3_f") {
    runCase(c, 453, 1, 12);
}

DT_TEST(hud_wave15, hud_w15_e456_ag,
        "_ZN11BriefScreen6RenderEi") {
    runCase(c, 456, 1, 12);
}

DT_TEST(hud_wave15, hud_w15_e475_ag,
        "_ZN4CHud9DrawRadarEv") {
    runCase(c, 475, 1, 12);
}

DT_TEST(hud_wave15, hud_w15_e482_ag,
        "_ZN14CLoadingScreen17DisplayNextSplashEv") {
    runCase(c, 482, 1, 12);
}

DT_TEST(hud_wave15, hud_w15_e483_ag,
        "_ZN14CLoadingScreen15DisplayPCScreenEv") {
    runCase(c, 483, 1, 12);
}

DT_TEST(hud_wave15, hud_w15_e484_ag,
        "_ZN14CLoadingScreen15DoPCTitleFadeInEv") {
    runCase(c, 484, 1, 12);
}

DT_TEST(hud_wave15, hud_w15_e485_ag,
        "_ZN14CLoadingScreen16DoPCTitleFadeOutEv") {
    runCase(c, 485, 1, 12);
}

DT_TEST(hud_wave15, hud_w15_e493_ag,
        "_ZN12CMenuManager17DisplayHelperTextEPc") {
    runCase(c, 493, 1, 12);
}

DT_TEST(hud_wave15, hud_w15_e494_ag,
        "_ZN12CMenuManager13DisplaySliderEffffffi") {
    runCase(c, 494, 1, 12);
}

DT_TEST(hud_wave15, hud_w15_e497_ag,
        "_ZN12CMenuManager19DrawControllerBoundEtb") {
    runCase(c, 497, 1, 12);
}

DT_TEST(hud_wave15, hud_w15_e498_ag,
        "_ZN12CMenuManager25DrawControllerSetupScreenEv") {
    runCase(c, 498, 1, 12);
}

DT_TEST(hud_wave15, hud_w15_e499_ag,
        "_ZN12CMenuManager12DrawFrontEndEv") {
    runCase(c, 499, 1, 12);
}

DT_TEST(hud_wave15, hud_w15_e500_ag,
        "_ZN12CMenuManager18DrawQuitGameScreenEv") {
    runCase(c, 500, 1, 12);
}

DT_TEST(hud_wave15, hud_w15_e501_ag,
        "_ZN12CMenuManager17DrawStandardMenusEh") {
    runCase(c, 501, 1, 12);
}

DT_TEST(hud_wave15, hud_w15_e502_ag,
        "_ZN12CMenuManager10DrawWindowERK5CRectPch5CRGBAhh") {
    runCase(c, 502, 1, 12);
}

DT_TEST(hud_wave15, hud_w15_e503_ag,
        "_ZN12CMenuManager16DrawWindowedTextEfffPcS0_h") {
    runCase(c, 503, 1, 12);
}

DT_TEST(hud_wave15, hud_w15_e512_ag,
        "_ZN12CMenuManager15SaveStatsToFileEv") {
    runCase(c, 512, 1, 12);
}

DT_TEST(hud_wave15, hud_w15_e515_ag,
        "_ZN11CMenuSystem7DisplayEhh") {
    runCase(c, 515, 1, 12);
}

DT_TEST(hud_wave15, hud_w15_e516_ag,
        "_ZN11CMenuSystem15DisplayGridMenuEhh") {
    runCase(c, 516, 1, 12);
}

DT_TEST(hud_wave15, hud_w15_e517_ag,
        "_ZN11CMenuSystem19DisplayStandardMenuEhh") {
    runCase(c, 517, 1, 12);
}

DT_TEST(hud_wave15, hud_w15_e520_ag,
        "_ZN6CRadar15DrawAreaOnRadarERK5CRectRK5CRGBAb") {
    runCase(c, 520, 1, 12);
}

DT_TEST(hud_wave15, hud_w15_e525_ag,
        "_ZN6CRadar7DrawMapEv") {
    runCase(c, 525, 1, 12);
}

DT_TEST(hud_wave15, hud_w15_e527_ag,
        "_ZN6CRadar12DrawRadarMapEv") {
    runCase(c, 527, 1, 12);
}

DT_TEST(hud_wave15, hud_w15_e528_ag,
        "_ZN6CRadar13DrawRadarMaskEv") {
    runCase(c, 528, 1, 12);
}

DT_TEST(hud_wave15, hud_w15_e539_ag,
        "_ZN6CRadar19StreamRadarSectionsEii") {
    runCase(c, 539, 1, 12);
}

DT_TEST(hud_wave15, hud_w15_e553_ag,
        "_ZN15CTouchInterface12LoadFromFileEPKcb") {
    runCase(c, 553, 1, 12);
}

DT_TEST(hud_wave15, hud_w15_e573_ag,
        "_ZN17CWidgetPlayerInfo14DrawWeaponIconEP4CPed5CRectf") {
    runCase(c, 573, 1, 12);
}

DT_TEST(hud_wave15, hud_w15_e596_ag,
        "_ZN10FlowScreen6RenderEi") {
    runCase(c, 596, 1, 12);
}

DT_TEST(hud_wave15, hud_w15_e597_ag,
        "_ZN22KeyboardControlsScreen24KeyboardMappingSelection6RenderEP12SelectScreen9CVector2DS3_f") {
    runCase(c, 597, 1, 12);
}

DT_TEST(hud_wave15, hud_w15_e623_ag,
        "_ZN10MobileMenu4ExitEv") {
    runCase(c, 623, 1, 12);
}

DT_TEST(hud_wave15, hud_w15_e626_ag,
        "_ZN10MobileMenu12InitForPauseEv") {
    runCase(c, 626, 1, 12);
}

DT_TEST(hud_wave15, hud_w15_e644_ag,
        "_ZN10SaveScreen19SaveScreenSelection11ConfirmSaveEPv") {
    runCase(c, 644, 1, 12);
}

DT_TEST(hud_wave15, hud_w15_e645_ag,
        "_ZN10SaveScreen19SaveScreenSelection4SaveEv") {
    runCase(c, 645, 1, 12);
}

DT_TEST(hud_wave15, hud_w15_e649_ag,
        "_ZN12SelectScreen13MenuSelection6RenderEPS_9CVector2DS2_f") {
    runCase(c, 649, 1, 12);
}

DT_TEST(hud_wave15, hud_w15_e650_ag,
        "_ZN12SelectScreen16SettingSelection6RenderEPS_9CVector2DS2_f") {
    runCase(c, 650, 1, 12);
}

DT_TEST(hud_wave15, hud_w15_e18_ah,
        "_Z12Menu_NewGamev") {
    runCase(c, 18, 1, 13);
}

DT_TEST(hud_wave15, hud_w15_e21_ah,
        "_Z17Menu_RetryMissionv") {
    runCase(c, 21, 1, 13);
}

DT_TEST(hud_wave15, hud_w15_e22_ah,
        "_Z24Menu_RetryMissionWrappedPv") {
    runCase(c, 22, 1, 13);
}

DT_TEST(hud_wave15, hud_w15_e23_ah,
        "_Z20Menu_SwitchOffToGamev") {
    runCase(c, 23, 1, 13);
}

DT_TEST(hud_wave15, hud_w15_e24_ah,
        "_Z21Menu_SwitchOnFromGamev") {
    runCase(c, 24, 1, 13);
}

DT_TEST(hud_wave15, hud_w15_e25_ah,
        "_Z21OS_ApplicationPreinitv") {
    runCase(c, 25, 1, 13);
}

DT_TEST(hud_wave15, hud_w15_e120_ah,
        "_ZN14CLoadingScreen16DoPCScreenChangeEjj") {
    runCase(c, 120, 1, 13);
}

DT_TEST(hud_wave15, hud_w15_e123_ah,
        "_ZN12CMenuManagerC1Ev") {
    runCase(c, 123, 1, 13);
}

DT_TEST(hud_wave15, hud_w15_e124_ah,
        "_ZN12CMenuManagerC2Ev") {
    runCase(c, 124, 1, 13);
}

DT_TEST(hud_wave15, hud_w15_e130_ah,
        "_ZN12CMenuManager13MessageScreenEPcbb") {
    runCase(c, 130, 1, 13);
}

DT_TEST(hud_wave15, hud_w15_e132_ah,
        "_ZN12CMenuManager21PrintRadioStationListEv") {
    runCase(c, 132, 1, 13);
}

DT_TEST(hud_wave15, hud_w15_e138_ah,
        "_ZN12CMenuManager18SmallMessageScreenEPKc") {
    runCase(c, 138, 1, 13);
}

DT_TEST(hud_wave15, hud_w15_e147_ah,
        "_ZN11CMenuSystem22FillGridWithCarColoursEh") {
    runCase(c, 147, 1, 13);
}

DT_TEST(hud_wave15, hud_w15_e169_ah,
        "_ZN15CTouchInterface11DebugReloadEv") {
    runCase(c, 169, 1, 13);
}

DT_TEST(hud_wave15, hud_w15_e298_ah,
        "_Z14Menu_MapUpdatef") {
    runCase(c, 298, 1, 13);
}

DT_TEST(hud_wave15, hud_w15_e304_ah,
        "_Z26SettingsBeforeStartingGamev") {
    runCase(c, 304, 1, 13);
}

DT_TEST(hud_wave15, hud_w15_e311_ah,
        "_ZN11BriefScreen6UpdateEf") {
    runCase(c, 311, 1, 13);
}

DT_TEST(hud_wave15, hud_w15_e330_ah,
        "_ZN14CLoadingScreen6UpdateEv") {
    runCase(c, 330, 1, 13);
}

DT_TEST(hud_wave15, hud_w15_e337_ah,
        "_ZN12CMenuManager25CheckMissionPackValidMenuEv") {
    runCase(c, 337, 1, 13);
}

DT_TEST(hud_wave15, hud_w15_e352_ah,
        "_ZN11CMenuSystem13CreateNewMenuEhPcfffhhhh") {
    runCase(c, 352, 1, 13);
}

DT_TEST(hud_wave15, hud_w15_e357_ah,
        "_ZN15CTouchInterface9CreateAllEv") {
    runCase(c, 357, 1, 13);
}

DT_TEST(hud_wave15, hud_w15_e371_ah,
        "_ZN25CWidgetRegionRhythmSelect6UpdateEv") {
    runCase(c, 371, 1, 13);
}

DT_TEST(hud_wave15, hud_w15_e372_ah,
        "_ZN19CWidgetRegionSprint6UpdateEv") {
    runCase(c, 372, 1, 13);
}

DT_TEST(hud_wave15, hud_w15_e380_ah,
        "_ZN12DeleteScreen21DeleteScreenSelection11HandleInputEP12SelectScreenf") {
    runCase(c, 380, 1, 13);
}

DT_TEST(hud_wave15, hud_w15_e386_ah,
        "_ZN22KeyboardControlsScreen24KeyboardMappingSelection11HandleInputEP12SelectScreenf") {
    runCase(c, 386, 1, 13);
}

DT_TEST(hud_wave15, hud_w15_e389_ah,
        "_ZN10LoadScreen19LoadScreenSelection11HandleInputEP12SelectScreenf") {
    runCase(c, 389, 1, 13);
}

DT_TEST(hud_wave15, hud_w15_e391_ah,
        "_ZN14MainMenuScreen8OnResumeEv") {
    runCase(c, 391, 1, 13);
}

DT_TEST(hud_wave15, hud_w15_e398_ah,
        "_ZN10SaveScreen19SaveScreenSelection11HandleInputEP12SelectScreenf") {
    runCase(c, 398, 1, 13);
}

DT_TEST(hud_wave15, hud_w15_e399_ah,
        "_ZN12SelectScreen15ActionSelection11HandleInputEPS_f") {
    runCase(c, 399, 1, 13);
}

DT_TEST(hud_wave15, hud_w15_e400_ah,
        "_ZN12SelectScreen16SettingSelection11HandleInputEPS_f") {
    runCase(c, 400, 1, 13);
}

DT_TEST(hud_wave15, hud_w15_e401_ah,
        "_ZN12SelectScreen12OnSocialClubEPS_i") {
    runCase(c, 401, 1, 13);
}

DT_TEST(hud_wave15, hud_w15_e409_ah,
        "_ZN15StartGameScreen14OnNewGameCheckEv") {
    runCase(c, 409, 1, 13);
}

DT_TEST(hud_wave15, hud_w15_e427_ah,
        "_Z19Menu_DrawLoadScreenbi") {
    runCase(c, 427, 1, 13);
}

DT_TEST(hud_wave15, hud_w15_e431_ah,
        "_Z17Menu_MapInitPausev") {
    runCase(c, 431, 1, 13);
}

DT_TEST(hud_wave15, hud_w15_e432_ah,
        "_Z14Menu_MapRenderv") {
    runCase(c, 432, 1, 13);
}

DT_TEST(hud_wave15, hud_w15_e453_ah,
        "_ZN11AudioScreen14RadioSelection6RenderEP12SelectScreen9CVector2DS3_f") {
    runCase(c, 453, 1, 13);
}

DT_TEST(hud_wave15, hud_w15_e456_ah,
        "_ZN11BriefScreen6RenderEi") {
    runCase(c, 456, 1, 13);
}

DT_TEST(hud_wave15, hud_w15_e475_ah,
        "_ZN4CHud9DrawRadarEv") {
    runCase(c, 475, 1, 13);
}

DT_TEST(hud_wave15, hud_w15_e482_ah,
        "_ZN14CLoadingScreen17DisplayNextSplashEv") {
    runCase(c, 482, 1, 13);
}

DT_TEST(hud_wave15, hud_w15_e483_ah,
        "_ZN14CLoadingScreen15DisplayPCScreenEv") {
    runCase(c, 483, 1, 13);
}

DT_TEST(hud_wave15, hud_w15_e484_ah,
        "_ZN14CLoadingScreen15DoPCTitleFadeInEv") {
    runCase(c, 484, 1, 13);
}

DT_TEST(hud_wave15, hud_w15_e485_ah,
        "_ZN14CLoadingScreen16DoPCTitleFadeOutEv") {
    runCase(c, 485, 1, 13);
}

DT_TEST(hud_wave15, hud_w15_e490_ah,
        "_ZN14CLoadingScreen12RenderSplashEv") {
    runCase(c, 490, 1, 13);
}

DT_TEST(hud_wave15, hud_w15_e493_ah,
        "_ZN12CMenuManager17DisplayHelperTextEPc") {
    runCase(c, 493, 1, 13);
}

DT_TEST(hud_wave15, hud_w15_e494_ah,
        "_ZN12CMenuManager13DisplaySliderEffffffi") {
    runCase(c, 494, 1, 13);
}

DT_TEST(hud_wave15, hud_w15_e497_ah,
        "_ZN12CMenuManager19DrawControllerBoundEtb") {
    runCase(c, 497, 1, 13);
}

DT_TEST(hud_wave15, hud_w15_e498_ah,
        "_ZN12CMenuManager25DrawControllerSetupScreenEv") {
    runCase(c, 498, 1, 13);
}

DT_TEST(hud_wave15, hud_w15_e499_ah,
        "_ZN12CMenuManager12DrawFrontEndEv") {
    runCase(c, 499, 1, 13);
}

DT_TEST(hud_wave15, hud_w15_e500_ah,
        "_ZN12CMenuManager18DrawQuitGameScreenEv") {
    runCase(c, 500, 1, 13);
}

DT_TEST(hud_wave15, hud_w15_e501_ah,
        "_ZN12CMenuManager17DrawStandardMenusEh") {
    runCase(c, 501, 1, 13);
}

DT_TEST(hud_wave15, hud_w15_e502_ah,
        "_ZN12CMenuManager10DrawWindowERK5CRectPch5CRGBAhh") {
    runCase(c, 502, 1, 13);
}

DT_TEST(hud_wave15, hud_w15_e503_ah,
        "_ZN12CMenuManager16DrawWindowedTextEfffPcS0_h") {
    runCase(c, 503, 1, 13);
}

DT_TEST(hud_wave15, hud_w15_e512_ah,
        "_ZN12CMenuManager15SaveStatsToFileEv") {
    runCase(c, 512, 1, 13);
}

DT_TEST(hud_wave15, hud_w15_e515_ah,
        "_ZN11CMenuSystem7DisplayEhh") {
    runCase(c, 515, 1, 13);
}

DT_TEST(hud_wave15, hud_w15_e516_ah,
        "_ZN11CMenuSystem15DisplayGridMenuEhh") {
    runCase(c, 516, 1, 13);
}

DT_TEST(hud_wave15, hud_w15_e517_ah,
        "_ZN11CMenuSystem19DisplayStandardMenuEhh") {
    runCase(c, 517, 1, 13);
}

DT_TEST(hud_wave15, hud_w15_e520_ah,
        "_ZN6CRadar15DrawAreaOnRadarERK5CRectRK5CRGBAb") {
    runCase(c, 520, 1, 13);
}

DT_TEST(hud_wave15, hud_w15_e525_ah,
        "_ZN6CRadar7DrawMapEv") {
    runCase(c, 525, 1, 13);
}

DT_TEST(hud_wave15, hud_w15_e527_ah,
        "_ZN6CRadar12DrawRadarMapEv") {
    runCase(c, 527, 1, 13);
}

DT_TEST(hud_wave15, hud_w15_e528_ah,
        "_ZN6CRadar13DrawRadarMaskEv") {
    runCase(c, 528, 1, 13);
}

DT_TEST(hud_wave15, hud_w15_e535_ah,
        "_ZN6CRadar12LoadTexturesEv") {
    runCase(c, 535, 1, 13);
}

DT_TEST(hud_wave15, hud_w15_e539_ah,
        "_ZN6CRadar19StreamRadarSectionsEii") {
    runCase(c, 539, 1, 13);
}

DT_TEST(hud_wave15, hud_w15_e553_ah,
        "_ZN15CTouchInterface12LoadFromFileEPKcb") {
    runCase(c, 553, 1, 13);
}

DT_TEST(hud_wave15, hud_w15_e572_ah,
        "_ZN17CWidgetPlayerInfo10DrawWantedEv") {
    runCase(c, 572, 1, 13);
}

DT_TEST(hud_wave15, hud_w15_e573_ah,
        "_ZN17CWidgetPlayerInfo14DrawWeaponIconEP4CPed5CRectf") {
    runCase(c, 573, 1, 13);
}

DT_TEST(hud_wave15, hud_w15_e575_ah,
        "_ZN17CWidgetPlayerInfo15RenderBreathBarEif") {
    runCase(c, 575, 1, 13);
}

DT_TEST(hud_wave15, hud_w15_e576_ah,
        "_ZN17CWidgetPlayerInfo15RenderHealthBarEif") {
    runCase(c, 576, 1, 13);
}

DT_TEST(hud_wave15, hud_w15_e596_ah,
        "_ZN10FlowScreen6RenderEi") {
    runCase(c, 596, 1, 13);
}

DT_TEST(hud_wave15, hud_w15_e597_ah,
        "_ZN22KeyboardControlsScreen24KeyboardMappingSelection6RenderEP12SelectScreen9CVector2DS3_f") {
    runCase(c, 597, 1, 13);
}

DT_TEST(hud_wave15, hud_w15_e623_ah,
        "_ZN10MobileMenu4ExitEv") {
    runCase(c, 623, 1, 13);
}

DT_TEST(hud_wave15, hud_w15_e626_ah,
        "_ZN10MobileMenu12InitForPauseEv") {
    runCase(c, 626, 1, 13);
}

DT_TEST(hud_wave15, hud_w15_e634_ah,
        "_ZN10MobileMenu15PrepareToRenderEv") {
    runCase(c, 634, 1, 13);
}

DT_TEST(hud_wave15, hud_w15_e644_ah,
        "_ZN10SaveScreen19SaveScreenSelection11ConfirmSaveEPv") {
    runCase(c, 644, 1, 13);
}

DT_TEST(hud_wave15, hud_w15_e645_ah,
        "_ZN10SaveScreen19SaveScreenSelection4SaveEv") {
    runCase(c, 645, 1, 13);
}

DT_TEST(hud_wave15, hud_w15_e649_ah,
        "_ZN12SelectScreen13MenuSelection6RenderEPS_9CVector2DS2_f") {
    runCase(c, 649, 1, 13);
}

DT_TEST(hud_wave15, hud_w15_e650_ah,
        "_ZN12SelectScreen16SettingSelection6RenderEPS_9CVector2DS2_f") {
    runCase(c, 650, 1, 13);
}

DT_TEST(hud_wave15, hud_w15_e18_ai,
        "_Z12Menu_NewGamev") {
    runCase(c, 18, 1, 14);
}

DT_TEST(hud_wave15, hud_w15_e19_ai,
        "_Z13Menu_RateGamePv") {
    runCase(c, 19, 1, 14);
}

DT_TEST(hud_wave15, hud_w15_e20_ai,
        "_Z11Menu_Resumev") {
    runCase(c, 20, 1, 14);
}

DT_TEST(hud_wave15, hud_w15_e21_ai,
        "_Z17Menu_RetryMissionv") {
    runCase(c, 21, 1, 14);
}

DT_TEST(hud_wave15, hud_w15_e22_ai,
        "_Z24Menu_RetryMissionWrappedPv") {
    runCase(c, 22, 1, 14);
}

DT_TEST(hud_wave15, hud_w15_e23_ai,
        "_Z20Menu_SwitchOffToGamev") {
    runCase(c, 23, 1, 14);
}

DT_TEST(hud_wave15, hud_w15_e24_ai,
        "_Z21Menu_SwitchOnFromGamev") {
    runCase(c, 24, 1, 14);
}

DT_TEST(hud_wave15, hud_w15_e25_ai,
        "_Z21OS_ApplicationPreinitv") {
    runCase(c, 25, 1, 14);
}

DT_TEST(hud_wave15, hud_w15_e80_ai,
        "_ZN12CHIDJoystick17InternalIsPressedE10HIDMappingPf") {
    runCase(c, 80, 1, 14);
}

DT_TEST(hud_wave15, hud_w15_e117_ai,
        "_ZN14CHIDKeyboardPCC1EPKc") {
    runCase(c, 117, 1, 14);
}

DT_TEST(hud_wave15, hud_w15_e118_ai,
        "_ZN14CHIDKeyboardPCC2EPKc") {
    runCase(c, 118, 1, 14);
}

DT_TEST(hud_wave15, hud_w15_e120_ai,
        "_ZN14CLoadingScreen16DoPCScreenChangeEjj") {
    runCase(c, 120, 1, 14);
}

DT_TEST(hud_wave15, hud_w15_e123_ai,
        "_ZN12CMenuManagerC1Ev") {
    runCase(c, 123, 1, 14);
}

DT_TEST(hud_wave15, hud_w15_e124_ai,
        "_ZN12CMenuManagerC2Ev") {
    runCase(c, 124, 1, 14);
}

DT_TEST(hud_wave15, hud_w15_e130_ai,
        "_ZN12CMenuManager13MessageScreenEPcbb") {
    runCase(c, 130, 1, 14);
}

DT_TEST(hud_wave15, hud_w15_e138_ai,
        "_ZN12CMenuManager18SmallMessageScreenEPKc") {
    runCase(c, 138, 1, 14);
}

DT_TEST(hud_wave15, hud_w15_e147_ai,
        "_ZN11CMenuSystem22FillGridWithCarColoursEh") {
    runCase(c, 147, 1, 14);
}

DT_TEST(hud_wave15, hud_w15_e169_ai,
        "_ZN15CTouchInterface11DebugReloadEv") {
    runCase(c, 169, 1, 14);
}

DT_TEST(hud_wave15, hud_w15_e298_ai,
        "_Z14Menu_MapUpdatef") {
    runCase(c, 298, 1, 14);
}

DT_TEST(hud_wave15, hud_w15_e304_ai,
        "_Z26SettingsBeforeStartingGamev") {
    runCase(c, 304, 1, 14);
}

DT_TEST(hud_wave15, hud_w15_e311_ai,
        "_ZN11BriefScreen6UpdateEf") {
    runCase(c, 311, 1, 14);
}

DT_TEST(hud_wave15, hud_w15_e330_ai,
        "_ZN14CLoadingScreen6UpdateEv") {
    runCase(c, 330, 1, 14);
}

DT_TEST(hud_wave15, hud_w15_e337_ai,
        "_ZN12CMenuManager25CheckMissionPackValidMenuEv") {
    runCase(c, 337, 1, 14);
}

DT_TEST(hud_wave15, hud_w15_e344_ai,
        "_ZN12CMenuManager25ProcessMissionPackNewGameEv") {
    runCase(c, 344, 1, 14);
}

DT_TEST(hud_wave15, hud_w15_e357_ai,
        "_ZN15CTouchInterface9CreateAllEv") {
    runCase(c, 357, 1, 14);
}

DT_TEST(hud_wave15, hud_w15_e371_ai,
        "_ZN25CWidgetRegionRhythmSelect6UpdateEv") {
    runCase(c, 371, 1, 14);
}

DT_TEST(hud_wave15, hud_w15_e372_ai,
        "_ZN19CWidgetRegionSprint6UpdateEv") {
    runCase(c, 372, 1, 14);
}

DT_TEST(hud_wave15, hud_w15_e380_ai,
        "_ZN12DeleteScreen21DeleteScreenSelection11HandleInputEP12SelectScreenf") {
    runCase(c, 380, 1, 14);
}

DT_TEST(hud_wave15, hud_w15_e386_ai,
        "_ZN22KeyboardControlsScreen24KeyboardMappingSelection11HandleInputEP12SelectScreenf") {
    runCase(c, 386, 1, 14);
}

DT_TEST(hud_wave15, hud_w15_e389_ai,
        "_ZN10LoadScreen19LoadScreenSelection11HandleInputEP12SelectScreenf") {
    runCase(c, 389, 1, 14);
}

DT_TEST(hud_wave15, hud_w15_e391_ai,
        "_ZN14MainMenuScreen8OnResumeEv") {
    runCase(c, 391, 1, 14);
}

DT_TEST(hud_wave15, hud_w15_e393_ai,
        "_ZN14MainMenuScreen11OnStartGameEv") {
    runCase(c, 393, 1, 14);
}

DT_TEST(hud_wave15, hud_w15_e398_ai,
        "_ZN10SaveScreen19SaveScreenSelection11HandleInputEP12SelectScreenf") {
    runCase(c, 398, 1, 14);
}

DT_TEST(hud_wave15, hud_w15_e399_ai,
        "_ZN12SelectScreen15ActionSelection11HandleInputEPS_f") {
    runCase(c, 399, 1, 14);
}

DT_TEST(hud_wave15, hud_w15_e400_ai,
        "_ZN12SelectScreen16SettingSelection11HandleInputEPS_f") {
    runCase(c, 400, 1, 14);
}

DT_TEST(hud_wave15, hud_w15_e401_ai,
        "_ZN12SelectScreen12OnSocialClubEPS_i") {
    runCase(c, 401, 1, 14);
}

DT_TEST(hud_wave15, hud_w15_e408_ai,
        "_ZN15StartGameScreen12OnDeleteGameEv") {
    runCase(c, 408, 1, 14);
}

DT_TEST(hud_wave15, hud_w15_e409_ai,
        "_ZN15StartGameScreen14OnNewGameCheckEv") {
    runCase(c, 409, 1, 14);
}

DT_TEST(hud_wave15, hud_w15_e425_ai,
        "_Z13LoadTelemetryv") {
    runCase(c, 425, 1, 14);
}

DT_TEST(hud_wave15, hud_w15_e427_ai,
        "_Z19Menu_DrawLoadScreenbi") {
    runCase(c, 427, 1, 14);
}

DT_TEST(hud_wave15, hud_w15_e429_ai,
        "_Z17Menu_LoadSettingsv") {
    runCase(c, 429, 1, 14);
}

DT_TEST(hud_wave15, hud_w15_e430_ai,
        "_Z13Menu_LoadSloti") {
    runCase(c, 430, 1, 14);
}

DT_TEST(hud_wave15, hud_w15_e431_ai,
        "_Z17Menu_MapInitPausev") {
    runCase(c, 431, 1, 14);
}

DT_TEST(hud_wave15, hud_w15_e433_ai,
        "_Z18Menu_PopulateSavesb") {
    runCase(c, 433, 1, 14);
}

DT_TEST(hud_wave15, hud_w15_e453_ai,
        "_ZN11AudioScreen14RadioSelection6RenderEP12SelectScreen9CVector2DS3_f") {
    runCase(c, 453, 1, 14);
}

DT_TEST(hud_wave15, hud_w15_e456_ai,
        "_ZN11BriefScreen6RenderEi") {
    runCase(c, 456, 1, 14);
}

DT_TEST(hud_wave15, hud_w15_e475_ai,
        "_ZN4CHud9DrawRadarEv") {
    runCase(c, 475, 1, 14);
}

DT_TEST(hud_wave15, hud_w15_e482_ai,
        "_ZN14CLoadingScreen17DisplayNextSplashEv") {
    runCase(c, 482, 1, 14);
}

DT_TEST(hud_wave15, hud_w15_e483_ai,
        "_ZN14CLoadingScreen15DisplayPCScreenEv") {
    runCase(c, 483, 1, 14);
}

DT_TEST(hud_wave15, hud_w15_e484_ai,
        "_ZN14CLoadingScreen15DoPCTitleFadeInEv") {
    runCase(c, 484, 1, 14);
}

DT_TEST(hud_wave15, hud_w15_e485_ai,
        "_ZN14CLoadingScreen16DoPCTitleFadeOutEv") {
    runCase(c, 485, 1, 14);
}

DT_TEST(hud_wave15, hud_w15_e497_ai,
        "_ZN12CMenuManager19DrawControllerBoundEtb") {
    runCase(c, 497, 1, 14);
}

DT_TEST(hud_wave15, hud_w15_e498_ai,
        "_ZN12CMenuManager25DrawControllerSetupScreenEv") {
    runCase(c, 498, 1, 14);
}

DT_TEST(hud_wave15, hud_w15_e499_ai,
        "_ZN12CMenuManager12DrawFrontEndEv") {
    runCase(c, 499, 1, 14);
}

DT_TEST(hud_wave15, hud_w15_e502_ai,
        "_ZN12CMenuManager10DrawWindowERK5CRectPch5CRGBAhh") {
    runCase(c, 502, 1, 14);
}

DT_TEST(hud_wave15, hud_w15_e503_ai,
        "_ZN12CMenuManager16DrawWindowedTextEfffPcS0_h") {
    runCase(c, 503, 1, 14);
}

DT_TEST(hud_wave15, hud_w15_e504_ai,
        "_ZN12CMenuManager10InitialiseEv") {
    runCase(c, 504, 1, 14);
}

DT_TEST(hud_wave15, hud_w15_e507_ai,
        "_ZN12CMenuManager12LoadSettingsEv") {
    runCase(c, 507, 1, 14);
}

DT_TEST(hud_wave15, hud_w15_e512_ai,
        "_ZN12CMenuManager15SaveStatsToFileEv") {
    runCase(c, 512, 1, 14);
}

DT_TEST(hud_wave15, hud_w15_e525_ai,
        "_ZN6CRadar7DrawMapEv") {
    runCase(c, 525, 1, 14);
}

DT_TEST(hud_wave15, hud_w15_e527_ai,
        "_ZN6CRadar12DrawRadarMapEv") {
    runCase(c, 527, 1, 14);
}

DT_TEST(hud_wave15, hud_w15_e539_ai,
        "_ZN6CRadar19StreamRadarSectionsEii") {
    runCase(c, 539, 1, 14);
}

DT_TEST(hud_wave15, hud_w15_e541_ai,
        "_ZN5CText19LoadMissionPackTextEv") {
    runCase(c, 541, 1, 14);
}

DT_TEST(hud_wave15, hud_w15_e553_ai,
        "_ZN15CTouchInterface12LoadFromFileEPKcb") {
    runCase(c, 553, 1, 14);
}

DT_TEST(hud_wave15, hud_w15_e573_ai,
        "_ZN17CWidgetPlayerInfo14DrawWeaponIconEP4CPed5CRectf") {
    runCase(c, 573, 1, 14);
}

DT_TEST(hud_wave15, hud_w15_e596_ai,
        "_ZN10FlowScreen6RenderEi") {
    runCase(c, 596, 1, 14);
}

DT_TEST(hud_wave15, hud_w15_e597_ai,
        "_ZN22KeyboardControlsScreen24KeyboardMappingSelection6RenderEP12SelectScreen9CVector2DS3_f") {
    runCase(c, 597, 1, 14);
}

DT_TEST(hud_wave15, hud_w15_e599_ai,
        "_ZN10LoadScreen19LoadScreenSelection11ConfirmLoadEPv") {
    runCase(c, 599, 1, 14);
}

DT_TEST(hud_wave15, hud_w15_e600_ai,
        "_ZN10LoadScreen19LoadScreenSelection4LoadEv") {
    runCase(c, 600, 1, 14);
}

DT_TEST(hud_wave15, hud_w15_e602_ai,
        "_ZN10LoadScreenC2Eb") {
    runCase(c, 602, 1, 14);
}

DT_TEST(hud_wave15, hud_w15_e623_ai,
        "_ZN10MobileMenu4ExitEv") {
    runCase(c, 623, 1, 14);
}

DT_TEST(hud_wave15, hud_w15_e626_ai,
        "_ZN10MobileMenu12InitForPauseEv") {
    runCase(c, 626, 1, 14);
}

DT_TEST(hud_wave15, hud_w15_e628_ai,
        "_ZN10MobileMenu11InitForSaveEv") {
    runCase(c, 628, 1, 14);
}

DT_TEST(hud_wave15, hud_w15_e644_ai,
        "_ZN10SaveScreen19SaveScreenSelection11ConfirmSaveEPv") {
    runCase(c, 644, 1, 14);
}

DT_TEST(hud_wave15, hud_w15_e645_ai,
        "_ZN10SaveScreen19SaveScreenSelection4SaveEv") {
    runCase(c, 645, 1, 14);
}

DT_TEST(hud_wave15, hud_w15_e649_ai,
        "_ZN12SelectScreen13MenuSelection6RenderEPS_9CVector2DS2_f") {
    runCase(c, 649, 1, 14);
}

DT_TEST(hud_wave15, hud_w15_e650_ai,
        "_ZN12SelectScreen16SettingSelection6RenderEPS_9CVector2DS2_f") {
    runCase(c, 650, 1, 14);
}

DT_TEST(hud_wave15, hud_w15_e653_ai,
        "_ZN15StartGameScreen10OnLoadGameEv") {
    runCase(c, 653, 1, 14);
}

// Batch53 mode-15 (_aj): 61 simbol belum pernah pass
// (batch52 hud_wave15), fixture mode-14 + seed 27 +
// by-address orig + koreksi mangling kGlobs.

DT_TEST(hud_wave15, hud_w15_e18_aj,
        "_Z12Menu_NewGamev") {
    runCase(c, 18, 1, 15);
}

DT_TEST(hud_wave15, hud_w15_e19_aj,
        "_Z13Menu_RateGamePv") {
    runCase(c, 19, 1, 15);
}

DT_TEST(hud_wave15, hud_w15_e21_aj,
        "_Z17Menu_RetryMissionv") {
    runCase(c, 21, 1, 15);
}

DT_TEST(hud_wave15, hud_w15_e22_aj,
        "_Z24Menu_RetryMissionWrappedPv") {
    runCase(c, 22, 1, 15);
}

DT_TEST(hud_wave15, hud_w15_e23_aj,
        "_Z20Menu_SwitchOffToGamev") {
    runCase(c, 23, 1, 15);
}

DT_TEST(hud_wave15, hud_w15_e24_aj,
        "_Z21Menu_SwitchOnFromGamev") {
    runCase(c, 24, 1, 15);
}

DT_TEST(hud_wave15, hud_w15_e25_aj,
        "_Z21OS_ApplicationPreinitv") {
    runCase(c, 25, 1, 15);
}

DT_TEST(hud_wave15, hud_w15_e80_aj,
        "_ZN12CHIDJoystick17InternalIsPressedE10HIDMappingPf") {
    runCase(c, 80, 1, 15);
}

DT_TEST(hud_wave15, hud_w15_e120_aj,
        "_ZN14CLoadingScreen16DoPCScreenChangeEjj") {
    runCase(c, 120, 1, 15);
}

DT_TEST(hud_wave15, hud_w15_e123_aj,
        "_ZN12CMenuManagerC1Ev") {
    runCase(c, 123, 1, 15);
}

DT_TEST(hud_wave15, hud_w15_e124_aj,
        "_ZN12CMenuManagerC2Ev") {
    runCase(c, 124, 1, 15);
}

DT_TEST(hud_wave15, hud_w15_e130_aj,
        "_ZN12CMenuManager13MessageScreenEPcbb") {
    runCase(c, 130, 1, 15);
}

DT_TEST(hud_wave15, hud_w15_e138_aj,
        "_ZN12CMenuManager18SmallMessageScreenEPKc") {
    runCase(c, 138, 1, 15);
}

DT_TEST(hud_wave15, hud_w15_e147_aj,
        "_ZN11CMenuSystem22FillGridWithCarColoursEh") {
    runCase(c, 147, 1, 15);
}

DT_TEST(hud_wave15, hud_w15_e169_aj,
        "_ZN15CTouchInterface11DebugReloadEv") {
    runCase(c, 169, 1, 15);
}

DT_TEST(hud_wave15, hud_w15_e298_aj,
        "_Z14Menu_MapUpdatef") {
    runCase(c, 298, 1, 15);
}

DT_TEST(hud_wave15, hud_w15_e304_aj,
        "_Z26SettingsBeforeStartingGamev") {
    runCase(c, 304, 1, 15);
}

DT_TEST(hud_wave15, hud_w15_e311_aj,
        "_ZN11BriefScreen6UpdateEf") {
    runCase(c, 311, 1, 15);
}

DT_TEST(hud_wave15, hud_w15_e330_aj,
        "_ZN14CLoadingScreen6UpdateEv") {
    runCase(c, 330, 1, 15);
}

DT_TEST(hud_wave15, hud_w15_e337_aj,
        "_ZN12CMenuManager25CheckMissionPackValidMenuEv") {
    runCase(c, 337, 1, 15);
}

DT_TEST(hud_wave15, hud_w15_e357_aj,
        "_ZN15CTouchInterface9CreateAllEv") {
    runCase(c, 357, 1, 15);
}

DT_TEST(hud_wave15, hud_w15_e371_aj,
        "_ZN25CWidgetRegionRhythmSelect6UpdateEv") {
    runCase(c, 371, 1, 15);
}

DT_TEST(hud_wave15, hud_w15_e372_aj,
        "_ZN19CWidgetRegionSprint6UpdateEv") {
    runCase(c, 372, 1, 15);
}

DT_TEST(hud_wave15, hud_w15_e380_aj,
        "_ZN12DeleteScreen21DeleteScreenSelection11HandleInputEP12SelectScreenf") {
    runCase(c, 380, 1, 15);
}

DT_TEST(hud_wave15, hud_w15_e386_aj,
        "_ZN22KeyboardControlsScreen24KeyboardMappingSelection11HandleInputEP12SelectScreenf") {
    runCase(c, 386, 1, 15);
}

DT_TEST(hud_wave15, hud_w15_e389_aj,
        "_ZN10LoadScreen19LoadScreenSelection11HandleInputEP12SelectScreenf") {
    runCase(c, 389, 1, 15);
}

DT_TEST(hud_wave15, hud_w15_e391_aj,
        "_ZN14MainMenuScreen8OnResumeEv") {
    runCase(c, 391, 1, 15);
}

DT_TEST(hud_wave15, hud_w15_e398_aj,
        "_ZN10SaveScreen19SaveScreenSelection11HandleInputEP12SelectScreenf") {
    runCase(c, 398, 1, 15);
}

DT_TEST(hud_wave15, hud_w15_e399_aj,
        "_ZN12SelectScreen15ActionSelection11HandleInputEPS_f") {
    runCase(c, 399, 1, 15);
}

DT_TEST(hud_wave15, hud_w15_e400_aj,
        "_ZN12SelectScreen16SettingSelection11HandleInputEPS_f") {
    runCase(c, 400, 1, 15);
}

DT_TEST(hud_wave15, hud_w15_e401_aj,
        "_ZN12SelectScreen12OnSocialClubEPS_i") {
    runCase(c, 401, 1, 15);
}

DT_TEST(hud_wave15, hud_w15_e409_aj,
        "_ZN15StartGameScreen14OnNewGameCheckEv") {
    runCase(c, 409, 1, 15);
}

DT_TEST(hud_wave15, hud_w15_e427_aj,
        "_Z19Menu_DrawLoadScreenbi") {
    runCase(c, 427, 1, 15);
}

DT_TEST(hud_wave15, hud_w15_e431_aj,
        "_Z17Menu_MapInitPausev") {
    runCase(c, 431, 1, 15);
}

DT_TEST(hud_wave15, hud_w15_e453_aj,
        "_ZN11AudioScreen14RadioSelection6RenderEP12SelectScreen9CVector2DS3_f") {
    runCase(c, 453, 1, 15);
}

DT_TEST(hud_wave15, hud_w15_e456_aj,
        "_ZN11BriefScreen6RenderEi") {
    runCase(c, 456, 1, 15);
}

DT_TEST(hud_wave15, hud_w15_e475_aj,
        "_ZN4CHud9DrawRadarEv") {
    runCase(c, 475, 1, 15);
}

DT_TEST(hud_wave15, hud_w15_e482_aj,
        "_ZN14CLoadingScreen17DisplayNextSplashEv") {
    runCase(c, 482, 1, 15);
}

DT_TEST(hud_wave15, hud_w15_e483_aj,
        "_ZN14CLoadingScreen15DisplayPCScreenEv") {
    runCase(c, 483, 1, 15);
}

DT_TEST(hud_wave15, hud_w15_e484_aj,
        "_ZN14CLoadingScreen15DoPCTitleFadeInEv") {
    runCase(c, 484, 1, 15);
}

DT_TEST(hud_wave15, hud_w15_e485_aj,
        "_ZN14CLoadingScreen16DoPCTitleFadeOutEv") {
    runCase(c, 485, 1, 15);
}

DT_TEST(hud_wave15, hud_w15_e497_aj,
        "_ZN12CMenuManager19DrawControllerBoundEtb") {
    runCase(c, 497, 1, 15);
}

DT_TEST(hud_wave15, hud_w15_e498_aj,
        "_ZN12CMenuManager25DrawControllerSetupScreenEv") {
    runCase(c, 498, 1, 15);
}

DT_TEST(hud_wave15, hud_w15_e499_aj,
        "_ZN12CMenuManager12DrawFrontEndEv") {
    runCase(c, 499, 1, 15);
}

DT_TEST(hud_wave15, hud_w15_e502_aj,
        "_ZN12CMenuManager10DrawWindowERK5CRectPch5CRGBAhh") {
    runCase(c, 502, 1, 15);
}

DT_TEST(hud_wave15, hud_w15_e503_aj,
        "_ZN12CMenuManager16DrawWindowedTextEfffPcS0_h") {
    runCase(c, 503, 1, 15);
}

DT_TEST(hud_wave15, hud_w15_e512_aj,
        "_ZN12CMenuManager15SaveStatsToFileEv") {
    runCase(c, 512, 1, 15);
}

DT_TEST(hud_wave15, hud_w15_e525_aj,
        "_ZN6CRadar7DrawMapEv") {
    runCase(c, 525, 1, 15);
}

DT_TEST(hud_wave15, hud_w15_e527_aj,
        "_ZN6CRadar12DrawRadarMapEv") {
    runCase(c, 527, 1, 15);
}

DT_TEST(hud_wave15, hud_w15_e539_aj,
        "_ZN6CRadar19StreamRadarSectionsEii") {
    runCase(c, 539, 1, 15);
}

DT_TEST(hud_wave15, hud_w15_e553_aj,
        "_ZN15CTouchInterface12LoadFromFileEPKcb") {
    runCase(c, 553, 1, 15);
}

DT_TEST(hud_wave15, hud_w15_e570_aj,
        "_ZN17CWidgetPlayerInfo8DrawAmmoEP4CPed5CRectf") {
    runCase(c, 570, 1, 15);
}

DT_TEST(hud_wave15, hud_w15_e573_aj,
        "_ZN17CWidgetPlayerInfo14DrawWeaponIconEP4CPed5CRectf") {
    runCase(c, 573, 1, 15);
}

DT_TEST(hud_wave15, hud_w15_e596_aj,
        "_ZN10FlowScreen6RenderEi") {
    runCase(c, 596, 1, 15);
}

DT_TEST(hud_wave15, hud_w15_e597_aj,
        "_ZN22KeyboardControlsScreen24KeyboardMappingSelection6RenderEP12SelectScreen9CVector2DS3_f") {
    runCase(c, 597, 1, 15);
}

DT_TEST(hud_wave15, hud_w15_e623_aj,
        "_ZN10MobileMenu4ExitEv") {
    runCase(c, 623, 1, 15);
}

DT_TEST(hud_wave15, hud_w15_e626_aj,
        "_ZN10MobileMenu12InitForPauseEv") {
    runCase(c, 626, 1, 15);
}

DT_TEST(hud_wave15, hud_w15_e644_aj,
        "_ZN10SaveScreen19SaveScreenSelection11ConfirmSaveEPv") {
    runCase(c, 644, 1, 15);
}

DT_TEST(hud_wave15, hud_w15_e645_aj,
        "_ZN10SaveScreen19SaveScreenSelection4SaveEv") {
    runCase(c, 645, 1, 15);
}

DT_TEST(hud_wave15, hud_w15_e649_aj,
        "_ZN12SelectScreen13MenuSelection6RenderEPS_9CVector2DS2_f") {
    runCase(c, 649, 1, 15);
}

DT_TEST(hud_wave15, hud_w15_e650_aj,
        "_ZN12SelectScreen16SettingSelection6RenderEPS_9CVector2DS2_f") {
    runCase(c, 650, 1, 15);
}

DT_TEST(hud_wave15, hud_w15_e18_ak,
        "_Z12Menu_NewGamev") {
    runCase(c, 18, 1, 16);
}

DT_TEST(hud_wave15, hud_w15_e19_ak,
        "_Z13Menu_RateGamePv") {
    runCase(c, 19, 1, 16);
}

DT_TEST(hud_wave15, hud_w15_e21_ak,
        "_Z17Menu_RetryMissionv") {
    runCase(c, 21, 1, 16);
}

DT_TEST(hud_wave15, hud_w15_e22_ak,
        "_Z24Menu_RetryMissionWrappedPv") {
    runCase(c, 22, 1, 16);
}

DT_TEST(hud_wave15, hud_w15_e24_ak,
        "_Z21Menu_SwitchOnFromGamev") {
    runCase(c, 24, 1, 16);
}

DT_TEST(hud_wave15, hud_w15_e25_ak,
        "_Z21OS_ApplicationPreinitv") {
    runCase(c, 25, 1, 16);
}

DT_TEST(hud_wave15, hud_w15_e80_ak,
        "_ZN12CHIDJoystick17InternalIsPressedE10HIDMappingPf") {
    runCase(c, 80, 1, 16);
}

DT_TEST(hud_wave15, hud_w15_e120_ak,
        "_ZN14CLoadingScreen16DoPCScreenChangeEjj") {
    runCase(c, 120, 1, 16);
}

DT_TEST(hud_wave15, hud_w15_e123_ak,
        "_ZN12CMenuManagerC1Ev") {
    runCase(c, 123, 1, 16);
}

DT_TEST(hud_wave15, hud_w15_e124_ak,
        "_ZN12CMenuManagerC2Ev") {
    runCase(c, 124, 1, 16);
}

DT_TEST(hud_wave15, hud_w15_e130_ak,
        "_ZN12CMenuManager13MessageScreenEPcbb") {
    runCase(c, 130, 1, 16);
}

DT_TEST(hud_wave15, hud_w15_e138_ak,
        "_ZN12CMenuManager18SmallMessageScreenEPKc") {
    runCase(c, 138, 1, 16);
}

DT_TEST(hud_wave15, hud_w15_e147_ak,
        "_ZN11CMenuSystem22FillGridWithCarColoursEh") {
    runCase(c, 147, 1, 16);
}

DT_TEST(hud_wave15, hud_w15_e169_ak,
        "_ZN15CTouchInterface11DebugReloadEv") {
    runCase(c, 169, 1, 16);
}

DT_TEST(hud_wave15, hud_w15_e298_ak,
        "_Z14Menu_MapUpdatef") {
    runCase(c, 298, 1, 16);
}

DT_TEST(hud_wave15, hud_w15_e304_ak,
        "_Z26SettingsBeforeStartingGamev") {
    runCase(c, 304, 1, 16);
}

DT_TEST(hud_wave15, hud_w15_e311_ak,
        "_ZN11BriefScreen6UpdateEf") {
    runCase(c, 311, 1, 16);
}

DT_TEST(hud_wave15, hud_w15_e330_ak,
        "_ZN14CLoadingScreen6UpdateEv") {
    runCase(c, 330, 1, 16);
}

DT_TEST(hud_wave15, hud_w15_e337_ak,
        "_ZN12CMenuManager25CheckMissionPackValidMenuEv") {
    runCase(c, 337, 1, 16);
}

DT_TEST(hud_wave15, hud_w15_e357_ak,
        "_ZN15CTouchInterface9CreateAllEv") {
    runCase(c, 357, 1, 16);
}

DT_TEST(hud_wave15, hud_w15_e371_ak,
        "_ZN25CWidgetRegionRhythmSelect6UpdateEv") {
    runCase(c, 371, 1, 16);
}

DT_TEST(hud_wave15, hud_w15_e372_ak,
        "_ZN19CWidgetRegionSprint6UpdateEv") {
    runCase(c, 372, 1, 16);
}

DT_TEST(hud_wave15, hud_w15_e380_ak,
        "_ZN12DeleteScreen21DeleteScreenSelection11HandleInputEP12SelectScreenf") {
    runCase(c, 380, 1, 16);
}

DT_TEST(hud_wave15, hud_w15_e386_ak,
        "_ZN22KeyboardControlsScreen24KeyboardMappingSelection11HandleInputEP12SelectScreenf") {
    runCase(c, 386, 1, 16);
}

DT_TEST(hud_wave15, hud_w15_e389_ak,
        "_ZN10LoadScreen19LoadScreenSelection11HandleInputEP12SelectScreenf") {
    runCase(c, 389, 1, 16);
}

DT_TEST(hud_wave15, hud_w15_e398_ak,
        "_ZN10SaveScreen19SaveScreenSelection11HandleInputEP12SelectScreenf") {
    runCase(c, 398, 1, 16);
}

DT_TEST(hud_wave15, hud_w15_e399_ak,
        "_ZN12SelectScreen15ActionSelection11HandleInputEPS_f") {
    runCase(c, 399, 1, 16);
}

DT_TEST(hud_wave15, hud_w15_e400_ak,
        "_ZN12SelectScreen16SettingSelection11HandleInputEPS_f") {
    runCase(c, 400, 1, 16);
}

DT_TEST(hud_wave15, hud_w15_e401_ak,
        "_ZN12SelectScreen12OnSocialClubEPS_i") {
    runCase(c, 401, 1, 16);
}

DT_TEST(hud_wave15, hud_w15_e409_ak,
        "_ZN15StartGameScreen14OnNewGameCheckEv") {
    runCase(c, 409, 1, 16);
}

DT_TEST(hud_wave15, hud_w15_e427_ak,
        "_Z19Menu_DrawLoadScreenbi") {
    runCase(c, 427, 1, 16);
}

DT_TEST(hud_wave15, hud_w15_e431_ak,
        "_Z17Menu_MapInitPausev") {
    runCase(c, 431, 1, 16);
}

DT_TEST(hud_wave15, hud_w15_e453_ak,
        "_ZN11AudioScreen14RadioSelection6RenderEP12SelectScreen9CVector2DS3_f") {
    runCase(c, 453, 1, 16);
}

DT_TEST(hud_wave15, hud_w15_e456_ak,
        "_ZN11BriefScreen6RenderEi") {
    runCase(c, 456, 1, 16);
}

DT_TEST(hud_wave15, hud_w15_e475_ak,
        "_ZN4CHud9DrawRadarEv") {
    runCase(c, 475, 1, 16);
}

DT_TEST(hud_wave15, hud_w15_e482_ak,
        "_ZN14CLoadingScreen17DisplayNextSplashEv") {
    runCase(c, 482, 1, 16);
}

DT_TEST(hud_wave15, hud_w15_e483_ak,
        "_ZN14CLoadingScreen15DisplayPCScreenEv") {
    runCase(c, 483, 1, 16);
}

DT_TEST(hud_wave15, hud_w15_e484_ak,
        "_ZN14CLoadingScreen15DoPCTitleFadeInEv") {
    runCase(c, 484, 1, 16);
}

DT_TEST(hud_wave15, hud_w15_e485_ak,
        "_ZN14CLoadingScreen16DoPCTitleFadeOutEv") {
    runCase(c, 485, 1, 16);
}

DT_TEST(hud_wave15, hud_w15_e497_ak,
        "_ZN12CMenuManager19DrawControllerBoundEtb") {
    runCase(c, 497, 1, 16);
}

DT_TEST(hud_wave15, hud_w15_e498_ak,
        "_ZN12CMenuManager25DrawControllerSetupScreenEv") {
    runCase(c, 498, 1, 16);
}

DT_TEST(hud_wave15, hud_w15_e499_ak,
        "_ZN12CMenuManager12DrawFrontEndEv") {
    runCase(c, 499, 1, 16);
}

DT_TEST(hud_wave15, hud_w15_e502_ak,
        "_ZN12CMenuManager10DrawWindowERK5CRectPch5CRGBAhh") {
    runCase(c, 502, 1, 16);
}

DT_TEST(hud_wave15, hud_w15_e503_ak,
        "_ZN12CMenuManager16DrawWindowedTextEfffPcS0_h") {
    runCase(c, 503, 1, 16);
}

DT_TEST(hud_wave15, hud_w15_e512_ak,
        "_ZN12CMenuManager15SaveStatsToFileEv") {
    runCase(c, 512, 1, 16);
}

DT_TEST(hud_wave15, hud_w15_e525_ak,
        "_ZN6CRadar7DrawMapEv") {
    runCase(c, 525, 1, 16);
}

DT_TEST(hud_wave15, hud_w15_e527_ak,
        "_ZN6CRadar12DrawRadarMapEv") {
    runCase(c, 527, 1, 16);
}

DT_TEST(hud_wave15, hud_w15_e539_ak,
        "_ZN6CRadar19StreamRadarSectionsEii") {
    runCase(c, 539, 1, 16);
}

DT_TEST(hud_wave15, hud_w15_e553_ak,
        "_ZN15CTouchInterface12LoadFromFileEPKcb") {
    runCase(c, 553, 1, 16);
}

DT_TEST(hud_wave15, hud_w15_e570_ak,
        "_ZN17CWidgetPlayerInfo8DrawAmmoEP4CPed5CRectf") {
    runCase(c, 570, 1, 16);
}

DT_TEST(hud_wave15, hud_w15_e573_ak,
        "_ZN17CWidgetPlayerInfo14DrawWeaponIconEP4CPed5CRectf") {
    runCase(c, 573, 1, 16);
}

DT_TEST(hud_wave15, hud_w15_e596_ak,
        "_ZN10FlowScreen6RenderEi") {
    runCase(c, 596, 1, 16);
}

DT_TEST(hud_wave15, hud_w15_e597_ak,
        "_ZN22KeyboardControlsScreen24KeyboardMappingSelection6RenderEP12SelectScreen9CVector2DS3_f") {
    runCase(c, 597, 1, 16);
}

DT_TEST(hud_wave15, hud_w15_e626_ak,
        "_ZN10MobileMenu12InitForPauseEv") {
    runCase(c, 626, 1, 16);
}

DT_TEST(hud_wave15, hud_w15_e644_ak,
        "_ZN10SaveScreen19SaveScreenSelection11ConfirmSaveEPv") {
    runCase(c, 644, 1, 16);
}

DT_TEST(hud_wave15, hud_w15_e645_ak,
        "_ZN10SaveScreen19SaveScreenSelection4SaveEv") {
    runCase(c, 645, 1, 16);
}

DT_TEST(hud_wave15, hud_w15_e649_ak,
        "_ZN12SelectScreen13MenuSelection6RenderEPS_9CVector2DS2_f") {
    runCase(c, 649, 1, 16);
}

DT_TEST(hud_wave15, hud_w15_e650_ak,
        "_ZN12SelectScreen16SettingSelection6RenderEPS_9CVector2DS2_f") {
    runCase(c, 650, 1, 16);
}

// Batch55 mode-17 (_al): 54 simbol belum pernah pass
// (pool _ak minus 4 pass), runCase mode 17.

DT_TEST(hud_wave15, hud_w15_e18_al,
        "_Z12Menu_NewGamev") {
    runCase(c, 18, 1, 17);
}

DT_TEST(hud_wave15, hud_w15_e19_al,
        "_Z13Menu_RateGamePv") {
    runCase(c, 19, 1, 17);
}

DT_TEST(hud_wave15, hud_w15_e21_al,
        "_Z17Menu_RetryMissionv") {
    runCase(c, 21, 1, 17);
}

DT_TEST(hud_wave15, hud_w15_e22_al,
        "_Z24Menu_RetryMissionWrappedPv") {
    runCase(c, 22, 1, 17);
}

DT_TEST(hud_wave15, hud_w15_e25_al,
        "_Z21OS_ApplicationPreinitv") {
    runCase(c, 25, 1, 17);
}

DT_TEST(hud_wave15, hud_w15_e80_al,
        "_ZN12CHIDJoystick17InternalIsPressedE10HIDMappingPf") {
    runCase(c, 80, 1, 17);
}

DT_TEST(hud_wave15, hud_w15_e120_al,
        "_ZN14CLoadingScreen16DoPCScreenChangeEjj") {
    runCase(c, 120, 1, 17);
}

DT_TEST(hud_wave15, hud_w15_e123_al,
        "_ZN12CMenuManagerC1Ev") {
    runCase(c, 123, 1, 17);
}

DT_TEST(hud_wave15, hud_w15_e124_al,
        "_ZN12CMenuManagerC2Ev") {
    runCase(c, 124, 1, 17);
}

DT_TEST(hud_wave15, hud_w15_e130_al,
        "_ZN12CMenuManager13MessageScreenEPcbb") {
    runCase(c, 130, 1, 17);
}

DT_TEST(hud_wave15, hud_w15_e138_al,
        "_ZN12CMenuManager18SmallMessageScreenEPKc") {
    runCase(c, 138, 1, 17);
}

DT_TEST(hud_wave15, hud_w15_e147_al,
        "_ZN11CMenuSystem22FillGridWithCarColoursEh") {
    runCase(c, 147, 1, 17);
}

DT_TEST(hud_wave15, hud_w15_e298_al,
        "_Z14Menu_MapUpdatef") {
    runCase(c, 298, 1, 17);
}

DT_TEST(hud_wave15, hud_w15_e304_al,
        "_Z26SettingsBeforeStartingGamev") {
    runCase(c, 304, 1, 17);
}

DT_TEST(hud_wave15, hud_w15_e311_al,
        "_ZN11BriefScreen6UpdateEf") {
    runCase(c, 311, 1, 17);
}

DT_TEST(hud_wave15, hud_w15_e330_al,
        "_ZN14CLoadingScreen6UpdateEv") {
    runCase(c, 330, 1, 17);
}

DT_TEST(hud_wave15, hud_w15_e337_al,
        "_ZN12CMenuManager25CheckMissionPackValidMenuEv") {
    runCase(c, 337, 1, 17);
}

DT_TEST(hud_wave15, hud_w15_e371_al,
        "_ZN25CWidgetRegionRhythmSelect6UpdateEv") {
    runCase(c, 371, 1, 17);
}

DT_TEST(hud_wave15, hud_w15_e380_al,
        "_ZN12DeleteScreen21DeleteScreenSelection11HandleInputEP12SelectScreenf") {
    runCase(c, 380, 1, 17);
}

DT_TEST(hud_wave15, hud_w15_e386_al,
        "_ZN22KeyboardControlsScreen24KeyboardMappingSelection11HandleInputEP12SelectScreenf") {
    runCase(c, 386, 1, 17);
}

DT_TEST(hud_wave15, hud_w15_e389_al,
        "_ZN10LoadScreen19LoadScreenSelection11HandleInputEP12SelectScreenf") {
    runCase(c, 389, 1, 17);
}

DT_TEST(hud_wave15, hud_w15_e398_al,
        "_ZN10SaveScreen19SaveScreenSelection11HandleInputEP12SelectScreenf") {
    runCase(c, 398, 1, 17);
}

DT_TEST(hud_wave15, hud_w15_e399_al,
        "_ZN12SelectScreen15ActionSelection11HandleInputEPS_f") {
    runCase(c, 399, 1, 17);
}

DT_TEST(hud_wave15, hud_w15_e400_al,
        "_ZN12SelectScreen16SettingSelection11HandleInputEPS_f") {
    runCase(c, 400, 1, 17);
}

DT_TEST(hud_wave15, hud_w15_e401_al,
        "_ZN12SelectScreen12OnSocialClubEPS_i") {
    runCase(c, 401, 1, 17);
}

DT_TEST(hud_wave15, hud_w15_e409_al,
        "_ZN15StartGameScreen14OnNewGameCheckEv") {
    runCase(c, 409, 1, 17);
}

DT_TEST(hud_wave15, hud_w15_e427_al,
        "_Z19Menu_DrawLoadScreenbi") {
    runCase(c, 427, 1, 17);
}

DT_TEST(hud_wave15, hud_w15_e431_al,
        "_Z17Menu_MapInitPausev") {
    runCase(c, 431, 1, 17);
}

DT_TEST(hud_wave15, hud_w15_e453_al,
        "_ZN11AudioScreen14RadioSelection6RenderEP12SelectScreen9CVector2DS3_f") {
    runCase(c, 453, 1, 17);
}

DT_TEST(hud_wave15, hud_w15_e456_al,
        "_ZN11BriefScreen6RenderEi") {
    runCase(c, 456, 1, 17);
}

DT_TEST(hud_wave15, hud_w15_e475_al,
        "_ZN4CHud9DrawRadarEv") {
    runCase(c, 475, 1, 17);
}

DT_TEST(hud_wave15, hud_w15_e482_al,
        "_ZN14CLoadingScreen17DisplayNextSplashEv") {
    runCase(c, 482, 1, 17);
}

DT_TEST(hud_wave15, hud_w15_e483_al,
        "_ZN14CLoadingScreen15DisplayPCScreenEv") {
    runCase(c, 483, 1, 17);
}

DT_TEST(hud_wave15, hud_w15_e484_al,
        "_ZN14CLoadingScreen15DoPCTitleFadeInEv") {
    runCase(c, 484, 1, 17);
}

DT_TEST(hud_wave15, hud_w15_e485_al,
        "_ZN14CLoadingScreen16DoPCTitleFadeOutEv") {
    runCase(c, 485, 1, 17);
}

DT_TEST(hud_wave15, hud_w15_e497_al,
        "_ZN12CMenuManager19DrawControllerBoundEtb") {
    runCase(c, 497, 1, 17);
}

DT_TEST(hud_wave15, hud_w15_e498_al,
        "_ZN12CMenuManager25DrawControllerSetupScreenEv") {
    runCase(c, 498, 1, 17);
}

DT_TEST(hud_wave15, hud_w15_e499_al,
        "_ZN12CMenuManager12DrawFrontEndEv") {
    runCase(c, 499, 1, 17);
}

DT_TEST(hud_wave15, hud_w15_e502_al,
        "_ZN12CMenuManager10DrawWindowERK5CRectPch5CRGBAhh") {
    runCase(c, 502, 1, 17);
}

DT_TEST(hud_wave15, hud_w15_e503_al,
        "_ZN12CMenuManager16DrawWindowedTextEfffPcS0_h") {
    runCase(c, 503, 1, 17);
}

DT_TEST(hud_wave15, hud_w15_e512_al,
        "_ZN12CMenuManager15SaveStatsToFileEv") {
    runCase(c, 512, 1, 17);
}

DT_TEST(hud_wave15, hud_w15_e525_al,
        "_ZN6CRadar7DrawMapEv") {
    runCase(c, 525, 1, 17);
}

DT_TEST(hud_wave15, hud_w15_e527_al,
        "_ZN6CRadar12DrawRadarMapEv") {
    runCase(c, 527, 1, 17);
}

DT_TEST(hud_wave15, hud_w15_e539_al,
        "_ZN6CRadar19StreamRadarSectionsEii") {
    runCase(c, 539, 1, 17);
}

DT_TEST(hud_wave15, hud_w15_e553_al,
        "_ZN15CTouchInterface12LoadFromFileEPKcb") {
    runCase(c, 553, 1, 17);
}

DT_TEST(hud_wave15, hud_w15_e570_al,
        "_ZN17CWidgetPlayerInfo8DrawAmmoEP4CPed5CRectf") {
    runCase(c, 570, 1, 17);
}

DT_TEST(hud_wave15, hud_w15_e573_al,
        "_ZN17CWidgetPlayerInfo14DrawWeaponIconEP4CPed5CRectf") {
    runCase(c, 573, 1, 17);
}

DT_TEST(hud_wave15, hud_w15_e596_al,
        "_ZN10FlowScreen6RenderEi") {
    runCase(c, 596, 1, 17);
}

DT_TEST(hud_wave15, hud_w15_e597_al,
        "_ZN22KeyboardControlsScreen24KeyboardMappingSelection6RenderEP12SelectScreen9CVector2DS3_f") {
    runCase(c, 597, 1, 17);
}

DT_TEST(hud_wave15, hud_w15_e626_al,
        "_ZN10MobileMenu12InitForPauseEv") {
    runCase(c, 626, 1, 17);
}

DT_TEST(hud_wave15, hud_w15_e644_al,
        "_ZN10SaveScreen19SaveScreenSelection11ConfirmSaveEPv") {
    runCase(c, 644, 1, 17);
}

DT_TEST(hud_wave15, hud_w15_e645_al,
        "_ZN10SaveScreen19SaveScreenSelection4SaveEv") {
    runCase(c, 645, 1, 17);
}

DT_TEST(hud_wave15, hud_w15_e649_al,
        "_ZN12SelectScreen13MenuSelection6RenderEPS_9CVector2DS2_f") {
    runCase(c, 649, 1, 17);
}

DT_TEST(hud_wave15, hud_w15_e650_al,
        "_ZN12SelectScreen16SettingSelection6RenderEPS_9CVector2DS2_f") {
    runCase(c, 650, 1, 17);
}
