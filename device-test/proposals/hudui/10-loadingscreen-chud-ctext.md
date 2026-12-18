# HUD/UI kelompok 10 — CLoadingScreen/CHud/CText/BriefScreen/widget/HID: proposal adapter A/B

Sumber daftar: `ledger/functions-arm64.csv`, filter `subsystem='HUD/UI'`,
`status!='verified'`, class ∈ {CLoadingScreen 19, CHud 16, CText 9,
BriefScreen 6, CWidget 4, CHIDJoystickXbox360 3, CHIDJoystickMogaPocket 2,
CWidgetButtonHydraulics 2, CWidgetRegionLook 2, CWidgetButton 1,
CWidgetRegion 1} → **65 baris**, semuanya `reversed`, 59 alamat unik
(6 pasang alias C1/C2 atau D1/D2 di alamat sama: kedua ctor joystick,
ctor Hydraulics, ctor RegionLook, ctor+dtor CText).
Implementasi dibaca di `source/game/HUD/{LoadingScreen,Hud,BriefScreen,
Widget,WidgetButton,WidgetButtonHydraulics,WidgetRegion,WidgetRegionLook,
HIDJoystickXbox360,HIDJoystickMogaPocket}.cpp` dan
`source/game/Core/Text.cpp`, pola adapter dari
`device-test/native/framework.h` + `tests/test_hud_core2.cpp`.
Ini DRAFT proposal: belum dikompilasi, belum jalan di perangkat, tidak ada
status ledger yang berubah dari dokumen ini. Klaim TERAMATI dari source
di atas kecuali ditandai INFERENSI/BELUM TERBUKTI.

Catatan konteks: `device-test/native/tests/test_wave15_hud.cpp` (belum
commit saat proposal ini ditulis) sudah memuat 63/65 simbol ini di tabel
generik empty-state-nya; yang tidak dimuat hanya 2 D0 (BriefScreen,
CWidget). Proposal ini adalah versi kurasi di atasnya: seed state yang
membuat cabang logika benar-benar terlatih, plus prediksi entri wave15
mana yang akan crash/hang di empty-state (ditandai ⚠W15) supaya triage
tidak mengira crash itu bug reversed. Kalau wave15 sudah jalan dan
sebagian lolos, adapter kurasi tetap berguna sebagai bukti cabang
non-trivial; kredit `DT_TEST` jangan dobel dengan wave15 — integrator
memilih satu pemilik per simbol.

## Ringkasan

| Kelas | Arti | Jumlah |
|---|---|---:|
| **A — bisa A/B langsung** | Seed deterministik, oracle teramati (return/buffer/global per-side), tanpa render/file/texture DB. | **18** |
| **P — parsial** | Sebagian cabang bisa di-A/B: early-out/state-machine dengan teks `*`/alpha-0/fake camera/fake queue/fixture file sintetis. Cabang glyph/texture/live-render tetap tidak terverifikasi. | **43** |
| **X — tidak bisa** | Trap/deleting-dtor fixture, atau butuh aset game + inisialisasi TXD/RW. Tetap `reversed`, alasan dicatat. | **4** |
| Total | | **65** |

Per class: CLoadingScreen A7/P11/X1, CHud P16, CText A5/P4,
BriefScreen A1/P3/X2, CWidget P3/X1, CHIDJoystickXbox360 A3,
CHIDJoystickMogaPocket A2, CWidgetButtonHydraulics P2,
CWidgetRegionLook P2, CWidgetButton P1, CWidgetRegion P1.

## Strategi adapter bersama

1. **Oracle font tanpa glyph.** Kunci hampir semua CHud/BriefScreen:
   `CFont::PrintString` early-out bila `*str==0 || *str=='*'`
   (Font.cpp), dan `MenuScreen::DrawTextDirect` tidak memanggil
   PrintString bila `colour.a==0`. Jadi seed pesan `"*"` (GXT) atau
   alpha 0: seluruh state-machine + rangkaian `CFont::Set*` berjalan,
   yang dibandingkan adalah statics CHud/CLoadingScreen + `CFont::Details`
   (+ `RenderState`) per-side. `Details`/`Size`/`Sprite` didefinisikan di
   reversed Font.cpp → salinan `rev_` ada; seed identik via `pairData`
   (mangled `_ZN5CFont7DetailsE`, `_ZN5CFont4SizeE` — probing dulu).
   Untuk cabang yang mengukur teks (`GetStringWidth`/`GetNumberLines`/
   `GetHeight`), seed metrik sintetis identik: `Size[style].x[]` pola
   tetap, `Details.ScaleX/ScaleY/Style/Proportional` tetap. Itu A/B sah
   walau metriknya bukan font asli; yang tidak terverifikasi hanya
   rasterisasi glyph.
2. **Oracle sprite tanpa texture.** `CSprite2d::Draw*` dengan
   `mpTexture==nullptr` menulis `maVertices[4]` (per-side, Sprite2d.cpp)
   lalu `RenderQuad()`→`RwIm2DRenderPrimitive_BUGFIX` +
   `RwRenderStateSet(1,nullptr)`. BELUM TERBUKTI apakah dua panggilan Rw
   itu aman tanpa inisialisasi RW/GL di proses test — ini probe pertama
   integrator (satu kasus kecil `CSprite2d::DrawRect` alpha>0, fork-per-case
   sudah mengisolasi crash). Kalau aman: oracle = `maVertices` quad
   terakhir + `NearScreenZ`/`RecipNearClip` di-seed. Kalau crash: semua
   P yang bertumpu di sini turun jadi gate-only (jangan kredit DT_TEST).
   Preseden hud_core2: Draw alpha-0/textureless dikreditkan, Draw
   bertexture tidak.
3. **Fake camera untuk loading screen.** `DisplayPCScreen`/
   `DisplayNextSplash` memanggil `RwCameraBeginUpdate(Scene.camera)`;
   kamera null = deref crash (RwCamera.cpp:161). `Scene` shared
   (tidak didefinisikan reversed dengan nama itu — probing), camera di
   +8, `beginUpdate` di +0x30, `endUpdate` di +0x38 (RwCamera.h).
   Seed fake camera: `beginUpdate` mengembalikan nullptr → kedua fungsi
   early-return sesudah state-nya berubah; varian sukses: beginUpdate
   mengembalikan fake camera, endUpdate no-op, dan probing
   `RsCameraShowRaster`/`DefinedState2d`/`emu_*` (shared, kemungkinan
   menulis render queue — BELUM TERBUKTI aman). Restore `Scene.camera`
   sesudah kasus.
4. **Global per-side vs shared.** Statics CLoadingScreen/CHud/CText
   (`TheText`, `GxtErrorString`)/CMessages/CFont/CTxdStore/
   TextureDatabaseRuntime (`registered`/`loaded`)/CHoldEffect chain
   didefinisikan di reversed → seed+bandingkan per-side. Shared
   (undefined di libdtrev, mengikat original): `RsGlobal` TIDAK —
   Skeleton.cpp mendefinisikannya, jadi per-side, seed dua-duanya
   (`seedScreen` hud_core2: w+8, h+12); `TheCamera`, `gMobileMenu`
   (asimetris: orig plain, rev `_Z11gMobileMenu`), `FrontEndMenuManager`,
   `AudioEngine` (per-side? AudioEngine.cpp reversed — probing),
   `renderQueue`, `lastDevice`, `gGxtString`, `Scene`, timer
   `RsTimer`/`OS_*`. Untuk shared yang dimutasi: pola
   sentinel→orig→snapshot→sentinel→rev→bandingkan→restore.
5. **Waktu.** `GetClockTime`/`Continue`/`StartFading`/`Init` membaca
   `RsTimer()` shared yang bergerak antar panggilan: bandingkan delta
   terhadap `m_PauseTime` yang di-seed dengan toleransi ±50 ms, jangan
   eksak. `CTimer::ms_fTimeStep` per-side di-seed tetap (mis. 1.0 →
   DtMs=20) supaya state-machine CHud deterministik.
6. **Kredit DT_TEST.** Ikuti aturan kelompok 01: hanya daftarkan mangled
   yang benar-benar dipanggil dua sisi; untuk P yang hanya no-op trivial
   (DrawVitalStats/DrawMissionTimers gate, Pause) lebih jujur tidak
   mengkreditkan walau A/B-nya jalan — keputusan integrator. Alias
   C1/C2/D1/D2: panggil kedua mangled (alamat sama, kredit dua baris).

## 1. CHIDJoystickXbox360 (3) + CHIDJoystickMogaPocket (2) — A5

Paling bersih di kelompok ini; kerjakan pertama.

| Fungsi | Kelas | Strategi |
|---|---|---|
| `CHIDJoystickXbox360::CHIDJoystickXbox360(char const*)` C1+C2 | A | `name=nullptr` → base ctor melewati texture DB sama sekali; 100× `AddMapping` mengisi `m_Mappings` OSArray (malloc). Bandingkan buffer objek 0x28 (vtable di-mask, `m_Sprite.mpTexture==nullptr`, `m_bContextButtonActive==false`) + isi array mapping (100 entri {buttonID,mapping} eksak, pointer di-mask) + `m_bInstanceEverCreated` per-side. Bebaskan array sesudahnya (dtor base) agar tidak bocor antar iterasi. ⚠W15 memakai `name=""` (non-null): masuk `LoadTextureDB`+`SetTexture("")`→`RwTextureRead("")`, hasil BELUM TERBUKTI. |
| `CHIDJoystickMogaPocket::CHIDJoystickMogaPocket(char const*)` C1+C2 | A | Sama, 66 entri. |
| `CHIDJoystickXbox360::FindUVsFromMapping(char const*, HIDMapping, bool)` | A | Murni atas `m_Mappings`: bangun objek via ctor nullptr di atas (atau seed array sintetis termasuk buttonID tak dikenal 14/70/-1 untuk cabang default), sapu semua HIDMapping 0..~120 × name ∈ {nullptr, "", 6 substring `widget_*`, "lain"} × negated. Return CRect 4 float eksak (sel 0.125). Perhatikan quirk: scan tidak break (match terakhir menang), name tak cocok → `col+=1`. |

Kebutuhan state: tidak ada font/texture/loading. `AddMapping` sendiri
sudah ter-cover wave15/hud lain, bukan bagian kelompok ini.

## 2. CLoadingScreen (19) — A7 / P11 / X1

Semua static, state di statics per-side (daftar lengkap + alamat di
LoadingScreen.h). Seed semua statics sebelum tiap operasi, bandingkan
sesudahnya; `m_aSplashes[2]` adalah CSprite2d 8 byte/sprite
(mpTexture saja).

| Fungsi | Kelas | Strategi / alasan |
|---|---|---|
| `GetClockTime(bool)` | A | Seed `m_PauseTime`; dua arg; toleransi timer (aturan 5). |
| `Pause()` | A | Body kosong (single ret). Oracle: statics tak berubah. Kredit DT_TEST opsional (trivial). |
| `Continue()` | A | Matriks m_bActive×m_bPaused×m_bWantToPause; `m_PauseTime += now-m_ClockTimeOnPause` toleransi. |
| `SetChunksToLoad(int,bool)` | A | Murni: `AddTo?num:num+140`, termasuk negatif. |
| `DisplayMessage(char const*)` | A | strcpy ke `m_PopUpMessage[10]`: uji "", 1..9 char. >9 char overflow ke statics sebelah (quirk) — jangan uji, UB. |
| `SetLoadingBarMsg(char const*,char const*)` | A | Null/non-null ×4; `AsciiToGxtChar` shared murni; bandingkan `m_LoadingGxtMsg1/2[80]` eksak. String >79 char overflow — jangan. |
| `StartFading()` | A | m_bFading=1, m_FadeAlpha=0, m_StartFadeTime≈clock toleransi. |
| `Init(bool,bool)` | P | Cabang `m_bActive=1` no-op dan `dont_reload=1` (curr=-1, time, active) bisa; `dont_reload=0` → LoadSplashes (X). Arg pertama tidak pernah disimpan (quirk) — verifikasi m_bLegalScreen tak berubah. ⚠W15: arg bool bergantian → separuh iterasi masuk LoadSplashes. |
| `Shutdown(bool)` | P | m_bActive=0 + DeleteSplashesAndTxd: sprite null aman, tapi `CTxdStore::FindTxdSlot("loadscs")` dengan pool belum init BELUM TERBUKTI aman (RemoveTxdSlot(-1) deref `ms_pTxdPool->m_pObjects[-1]`). Strategi: seed fake TXD pool per-side (ms_pTxdPool/ms_lastSlotFound di TxdStore.cpp; satu slot hash "loadscs", pTxd=nullptr) atau probing dulu perilaku pool kosong. ⚠W15 empty-state berisiko crash di sini. |
| `NewChunkLoaded()` | P | State persen/chunk (quirk: persen dari count sebelum increment) + DisplayPCScreen diblok fake camera (aturan 3). Gate m_bActive=0. ⚠W15: m_bActive di-seed 0 → hanya gate yang terlatih, lolos trivial. |
| `DisplayPCScreen()` | P | Fake camera beginUpdate=nullptr → return; varian sukses butuh probing DefinedState2d/RsCameraShowRaster + RenderSplash/RenderLoadingBar ter-seed. ⚠W15: Scene.camera apa adanya (kemungkinan null) → crash. |
| `RenderSplash()` | P | Seed curr=1 + `m_aSplashes[1].mpTexture` fake texture (name "mobilesc3" di offset name RwTexture, raster=nullptr) + RsGlobal beberapa aspect (4:3, 16:9, portrait) → oracle maVertices + curr. Cabang curr=0/texture null → LoadSplashes (X) jangan masuk. `CSprite2d::InitPerFrame` deref Scene.camera->nearPlane → fake camera wajib. ⚠W15 crash (LoadSplashes/camera). |
| `DoPCTitleFadeIn()` | P | 51× DisplayPCScreen diblok fake camera; oracle akhir: curr=0, alpha=255, m_bFading=0, fadeInNext=1. Render-nya sendiri tak terverifikasi. |
| `DoPCTitleFadeOut()` | P | 250× diblok; quirk akhir m_bFading tetap 1, alpha=5 — justru itu yang diuji. |
| `DoPCScreenChange(Bool,Bool)` | P | State bLastOne×change×curr + DisplayPCScreen diblok; bLastOne → DeleteSplashesAndTxd (fake pool seperti Shutdown). ⚠W15 arg kecil bergantian, camera null → crash. |
| `RenderLoadingBar()` | P | Seed HudColour per-side (GetRGBA(5) dipanggil 3×), RsGlobal, persen ∈ {-1,0,50,100,101}, m_bLegalScreen; oracle maVertices bar + m_TimeBarAppeared terisi sekali. DrawTitleSafeArea kosong. Bergantung probe Rw aturan 2. |
| `DisplayNextSplash()` | P | Gate curr=1/m_bFading; selain itu fake camera blok + curr++ (perhatikan curr++ tetap jalan walau beginUpdate gagal). |
| `Update()` | P | State-machine persen/fade/legal/signalDelete dengan GetClockTime di-seed lewat m_TimeStartedLoading/m_TimeBarAppeared/m_StartFadeTime relatif now; cabang legal>5.5s → DisplayNextSplash diblok fake camera; ekor `CAudioEngine::ServiceLoadingTune` — seed AudioEngine nol per-side/shared-snapshot, oracle volume tidak langsung teramati (hanya state loading screen + tidak crash). Deviasi stale-register di source dicatat di LoadingScreen.cpp, jangan uji cabang volume=1.0 itu sebagai kebenaran original. |
| `LoadSplashes(bool8,uint8)` | X | File IO + TXD: SetDir MODELS\TXD, AddTxdSlot/LoadTxd "loadscs.txd", menu texture DB, rand, SetTexture "mobilesc<n>". Butuh aset game tersalin + inisialisasi TXD store/RW yang tidak ada di test APK. Tetap reversed. (Jalur fixture masa depan: salin loadscs.txd ke files dir app + init pool — di luar scope adapter biasa.) |

## 3. CHud (16) — P16

Semua Draw*; tidak ada yang A penuh karena glyph/sprite live selalu di
ujung, tapi state-machine-nya kaya dan bisa diuji dengan aturan 1–2.
Seed bersama: statics CHud per-side (zone/vehicle/message/bigMessage/
timer/state, Sprites null), RsGlobal 1920×1080, CTimer timestep tetap,
TheCamera nol (flag +0x43, activeCam +0x5F), Players ped null,
m_pWidgets[161/162/41] null, script globals nol (shared-snapshot).

| Fungsi | Kelas | Strategi / alasan |
|---|---|---|
| `Shutdown()` | P | Sama seperti CLoadingScreen::Shutdown: Sprites null + fake TXD pool untuk slot "hud". ⚠W15 risiko pool kosong. |
| `DrawCrossHairs()` | P | Ped null → return. Seed ped fake (weaponSlot +0x8DC, weapon type, +0x8E0 target, +0x540 flag obj, +0x538 intelligence) + camera mode sapu {7,8,16,34,39..42,45,46,51..53,55,65, lain} × bDrawCrossHair {0,1,2}: cabang tanpa draw membuktikan gate; cabang draw oracle maVertices Sprites[1] null-texture (probe Rw). Scope sniper/camera butuh RwTextureRead/WeaponInfo — batasi weaponType di luar 0x22/0x2B dan mode di luar set scope, atau terima cabang itu tak terverifikasi. FindPlayerVehicle shared dengan Players nol → nullptr. |
| `DrawVitalStats()` | P | Hanya gate CameraFlag43 + `CTouchInterface::IsReleased(0xB7)` hasil dibuang, widget null → false tanpa mutasi. Oracle nyaris tidak ada; jangan kredit DT_TEST. |
| `DrawRadar()` | P | Gate exitEnterState 1/2 dan flash m_ItemToFlash==8+timer. Di luar gate: RwRenderStateSet + CRadar::DrawMap/DrawBlips (render, traces ter-seed kosong) — hanya bila probe Rw aman dan DrawMap empty-state terbukti tidak crash; widget161 null melewati disc/altitude. Cabang vehicle/plane/parachute tidak diuji. ⚠W15 masuk jalur render penuh. |
| `DrawAreaName()` | P | State-machine zone 0..5 × timer/fade × m_pZoneName vs Last × m_Message/BigMessageInUse penekan; m_ZoneToPrint="*" → font setters + PrintString early-out. Oracle state/timer + CFont::Details. Cabang gang-war zoneInfo seed fake bila mau. |
| `DrawVehicleName()` | P | Sama pola zone; bDisplayHud gate di ujung; m_pVehicleNameToPrint="*". |
| `DrawMissionTimers()` | P | Tiga gate + IsReleased dibuang. Seperti DrawVitalStats: jangan kredit. |
| `DrawHelpText()` | P | Gate cutscene/MessageIDString; widget162 null; varian widget fake CWidgetHelpText ter-seed (queue kosong) untuk Process — Process sendiri kelas lain. |
| `DrawScriptText(uint8)` | P | IntroTextLines nol → loop skip, tapi `DrawScriptSpritesAndRectangles` selalu dipanggil: IntroRectangles nol aman (type 0 skip). Seed 1–2 line aktif dengan key tak dikenal → TheText.Get miss = string kosong → PrintString early-out; oracle CFont::Details per line + beforeFade filter. |
| `DrawSubtitles()` | P | m_Message="*" + cabang coop/vehicle/zone state, CameraFlag43×MobileSettings subtitle, bUseMessageFormatting, widget radar enabled/disabled. GetNumberLines dengan metrik sintetis. Oracle Details + state tak berubah. |
| `DrawSuccessFailedMessage()` | P | Slot0="*", BigMessageInUse/X/Alpha sapu fase masuk/tahan/keluar termasuk alpha≤0 membersihkan slot. Oracle BigMessage* + Details. |
| `DrawBustedWastedMessage()` | P | Slot2="*", InUse 0/non-nol, vehicle/zone state reset. PrintStringFromBottom mengukur baris dulu — metrik sintetis. |
| `DrawOddJobMessage(uint8)` | P | Kombinasi slot 1/3/5/6/7="*"/kosong × beforeFade × bDrawOddJobTitleBeforeFade; state-machine OddJob2On 0..3 + XOffset/Timer/OffTimer. Paling kaya di CHud, prioritaskan. |
| `DrawMissionTitle()` | P | Slot1="*": fase init (InUse 0→1, zone reset, help queue clear bila widget162 ada), geser X, fade alpha, slot dibersihkan. Oracle BigMessageX/Alpha/InUse + Details. |
| `Draw()` | P | Gate takePhoto/menu/frameCounter; di luar gate 11× RwRenderStateSet + sub-Draw semua ter-gate kosong + PadGetPad/GetDisplayVitalStats (Pads ter-seed) + emu_GammaSet. Hanya bila probe Rw aman; oracle statics CHud (bDrawingVitalStats, DisplayedHelperTextForTripSkip static fungsi — shared? probing). ⚠W15 jalur penuh. |
| `DrawAfterFade()` | P | RenderState sebelum gate pause/photo (probe Rw menentukan), TouchDrawAll widget null, button41 null, sub-Draw ter-gate. FindPlayerVehicle nullptr cabang drawArea. ⚠W15 jalur penuh. |

Kebutuhan state: font metrik sintetis (aturan 1), texture tidak ada
(Sprites null), loading tidak ada. Yang tetap tak terverifikasi di semua
CHud: rasterisasi glyph, sprite bertexture, radar map/blips live.

## 4. CText (9) — A5 / P4

Objek 0xAB0 tanpa vtable; TheText/GxtErrorString per-side.

| Fungsi | Kelas | Strategi / alasan |
|---|---|---|
| `CText()` C1+C2 | A | Pattern-fill objek 0xAB0, ctor, bandingkan eksak: yang tidak disentuh ctor (bTextIsLoaded +0x42, LoadedCDErrorText, OffsetEntries) harus tetap pola — itu quirk yang diuji. GxtErrorString per-side ter-nol-kan. |
| `~CText()` D1+D2 | A | Seed 4 buffer dengan `new[]` per sisi + count; sesudah dtor pointer null count 0. Varian semua null. |
| `Unload(uint8)` | A | Seed buffer new[] + flag 0/1 (mission text dipertahankan bila flag≠0); CMessages statics per-side di-seed untuk ClearAllMessagesDisplayedByGame(0). Oracle objek + messages. |
| `ReadChunkHeader(ChunkHeader*,u64,uint32*,uint8)` | P | Butuh file handle asli: fixture file sintetis di files dir app, dua handle (orig/rev) atas file sama, seek ulang tiap sisi. Oracle header 8 byte + *offset+=8 + return 1 (flag diabaikan, hasil baca diabaikan — uji juga handle di EOF: header tak berubah). |
| `Load(uint8)` | P | Fixture GXT sintetis: tulis `TEXT/AMERICAN.GXT` mini (4 byte versi + TABL/TKEY/TDAT, termasuk chunk tak dikenal untuk jalur skip dan entri "CDERROR") ke files dir, seed `CFileMgr::ms_rootDirName` per-side ke root fixture, m_PrefsLanguage=0, bMissionPackGame=0, flag=1 (lewati loop mission-pack). Bandingkan KeyArray/Data (pData sebagai offset relatif Data.pBuffer), counts, bUsesMultipleTextChunks, NumberOfEntries, LoadedCDErrorText, bTextIsLoaded. Perhatian: Load membaca TheText global untuk CDERROR, bukan this — panggil pada TheText per-side atau seed global identik. Jangan uji Size=0/odd-size/duplicate chunk (hang/overrun quirk). ⚠W15 tanpa fixture: OpenFile gagal → file 0 → OS_FileRead(0)/loop chunk tak tentu, crash/hang. |
| `LoadMissionPackText()` | P | Fixture `MPACK//MPACK<n>//TEXT.GXT` di area MyDocuments (fileDataArea=1; root-nya BELUM TERBUKTI bisa diarahkan ke files dir — probing OS_FileOpen area 1). Cabang file tak ada dan versi tak nol mudah dan aman; cabang sukses file sengaja tidak ditutup (leak handle per panggilan, batasi iterasi). bMissionPackGame seed 1..2. |
| `LoadMissionText(char*)` | P | Fixture GXT sama dengan Load + MissionTextOffsets ter-seed (stem+offset ke chunk mission di file yang sama); nama ketemu/tak ketemu, bMissionPackGame≠0 early-return. anytimeMissionScript shared-snapshot. CTimer Suspend/Resume per-side. |
| — | | `Get`/`GetUpperCase`/`GetNameOfLoadedMissionText` sudah ter-cover `ctext_seeded` hud_core2, bukan kelompok ini. |

Kebutuhan state: file fixture sintetis (bukan aset game — GXT buatan
adapter, beberapa ratus byte), font/texture/loading tidak ada.

## 5. BriefScreen (6) — A1 / P3 / X2

Objek 0x70 turunan CharSelectScreen; untuk P/A objek di-seed manual
(vtable asli per-side, opacity +0x10, charCountdown +0x58, panelFlip
+0x5C, fBriefDisplay +0x60, numBriefs +0x64, lastCoords +0x68) seperti
pola menu_select hud_core2, PreviousBriefs per-side di-seed.

| Fungsi | Kelas | Strategi / alasan |
|---|---|---|
| `ComputeTotalHeight()` | A | Seed numBriefs 0..20, PreviousBriefs pMessage GXT sintetis (termasuk null di tengah, token ~1~ dan short message), metrik font sintetis; DrawTextDirect alpha 0 → tanpa glyph. Oracle return total + gGxtString (shared-snapshot) + CFont::Details. GetMenuLeft=245 tetap. |
| `Update(float)` | P | Tanpa instance HID: cabang auto-scroll + clamp fBriefDisplay (termasuk quirk batas bawah menang) + CharSelectScreen::Update dengan charCountdown besar (hindari swap texture) + SelectScreen::Update items kosong. Cabang pointer-drag seed gMobileMenu+lastDevice. Cabang tombol HID butuh fake instance CHID (vtable rekaman) — opsional. |
| `Render(int)` | P | Briefs "*" / alpha fade sapu y; charCountdown≤0 agar panel CharSelect alpha 0 (DrawSprite dilewati, curCharTex null aman); SelectScreen::Render items kosong. Oracle Details + gGxtString. |
| `DrawBack(bool)` | P | Arg diabaikan, selalu DrawBack(false): TheText nol → Get("FEDS_TB") string kosong → DrawTextDirect tanpa glyph. Oracle CFont::Details + hover pointerMode cabang. |
| `BriefScreen()` C2 | X | Base CharSelectScreen ctor memanggil GetCharTex: TextureDatabaseRuntime::GetTexture("menu_char<n>") lalu deref tex->refCount — tanpa menu texture DB ter-load, null deref. Butuh fixture texture DB menu + srand terkontrol. ⚠W15 crash di sini. Objek untuk fungsi lain di-seed manual, ctor tidak diuji. |
| `~BriefScreen()` D0 | X | Deleting dtor: SelectScreen dtor + operator delete atas buffer fixture. Sama alasan pengecualian wave15. D1 slot vtable adalah SelectScreen::~SelectScreen (kelas lain). |

## 6. CWidget (4) + CWidgetButton (1) + CWidgetRegion (1) +
##    CWidgetButtonHydraulics (2) + CWidgetRegionLook (2) — P9 / X1

| Fungsi | Kelas | Strategi / alasan |
|---|---|---|
| `CWidget::~CWidget()` D0 | X | 4 byte, bare `brk #1` trap (abstrak). D1/D2 sudah ter-cover hud_core2. |
| `CWidget::Visualize()` | P | Seed widget (rect, flags circular/non, enabled, extraPadding) + RsGlobal; fake vtable slot GetName mengembalikan "" agar PrintString early-out (vtable asli GetName mengembalikan teks → glyph). Oracle maVertices quad/circle terakhir + CFont::Details; bergantung probe Rw aturan 2. ⚠W15: vtable asli + Rw tanpa init. |
| `CWidget::SetScissor(CRect&)` | P | Tulis render queue shared: snapshot-restore pointer `renderQueue`, pasang fake queue buffer: cursor +0x420, committed +0x418, end +0x400 jauh, cmd +0x428, flag +0x3E8=1 (lewati Process), +0x3E9=0 (tanpa mutex), committed+0x400≤end (lewati Flush). Oracle 5 word yang di-push {31,left,bottom,w,h} sebagai uint32 + delta committed. Cabang Process/Flush/mutex tidak diuji. Probing simbol renderQueue dulu. ⚠W15 menulis queue asli apa adanya — berbahaya/crash. |
| `CWidget::SetTextureStatic(CSprite2d&,char*)` | P | Hanya name=nullptr: LoadTextureDB (GetDatabase("mobile") null → Register(nullptr)) + sprite Delete + UnloadTextureDB. Oracle sprite null + registered numEntries kembali seperti semula per-side. Nama non-null → RwTextureRead tanpa DB, tidak diuji. |
| `CWidgetButton::DrawHelpIconExplicit(HIDMapping,char const*,float,float,float,int)` | P | Tanpa instance HID: Implements false → SetTextureStatic(name=nullptr) + SpriteDraw tanpa null-check texture (quirk) → oracle maVertices (probe Rw). Cabang Implements true butuh fake HID instance. |
| `CWidgetButtonHydraulics::CWidgetButtonHydraulics(char const*,WidgetPosition const&)` C1+C2 | P | textureName=nullptr untuk base, tapi ctor memaksa SetTexture(m_SpriteLock,"lock",true) → RwTextureRead("lock") tanpa texture DB/TXD. BELUM TERBUKTI aman (hud_core2 mengecualikan ctor ini karena itu). Probe satu kasus terisolasi: bila RwTextureRead mengembalikan null dengan aman, ctor jadi A-able penuh (bandingkan objek 0xF0, state INACTIVE, fRadians=π); bila crash, turun X. ⚠W15 name="" menambah jalur texture base. |
| `CWidgetRegionLook::CWidgetRegionLook(char const*,WidgetPosition const&)` C1+C2 | P | Sama probe: CreateHoldEffect("hud_ticks") → SetTextureStatic nama non-null. Selain itu oracle objek 0xA8 + hold effect teralokasi (chain statics per-side di-seed null, pointer di-mask, hapus sesudahnya untuk unlink) + m_fHoldEffectPeriod=0.5. |
| `CWidgetRegion::DrawFrame(float,CRect,float)` | P | 9× SpriteDrawUV texture null, tanpa early-out (quirk): oracle hanya maVertices quad terakhir (baris atas kanan) + alpha terpotong dari float. Geometri 8 quad lain tak teramati tanpa intersepsi — catat sebagai parsial jujur. Probe Rw menentukan. |

Kebutuhan state: texture DB sengaja kosong/null, font hanya Details
Visualize, loading tidak ada.

## Urutan pengerjaan yang disarankan

1. **Probe Rw** (aturan 2) + probe pool TXD kosong + probe
   RwTextureRead tanpa DB + probe renderQueue: empat jawaban ini
   menentukan nasib ~20 P di atas. Masing-masing satu kasus fork-isolated.
2. **A murni**: HID ctor/FindUVs (5), CLoadingScreen A (7), CText
   ctor/dtor/Unload (5), BriefScreen::ComputeTotalHeight (1).
3. **P state-machine teks `*`**: CHud DrawOddJob/DrawMissionTitle/
   DrawSuccessFailed/DrawAreaName/DrawVehicleName/DrawSubtitles/
   DrawScriptText/DrawBustedWasted, BriefScreen Update/Render/DrawBack.
4. **P fake camera/queue**: CLoadingScreen fade/display/update,
   CWidget::SetScissor, Visualize/DrawFrame/DrawHelpIconExplicit.
5. **P fixture file**: CText ReadChunkHeader/Load/LoadMissionText/
   LoadMissionPackText dengan GXT sintetis.
6. **Sisa gate-only** (DrawVitalStats, DrawMissionTimers, DrawRadar,
   Draw, DrawAfterFade, DrawCrossHairs, DrawHelpText, Shutdown×2,
   ctor Hydraulics/RegionLook bila probe RwTextureRead gagal): kerjakan
   hanya bila probe mendukung; jangan kredit DT_TEST untuk no-op trivial.
7. **X tetap reversed**: BriefScreen ctor+D0, CWidget D0,
   CLoadingScreen::LoadSplashes — alasan di tabel masing-masing.

Tidak ada .cpp draft menyertai proposal ini: subset A cukup jelas dari
tabel di atas, tetapi seed statics per-side-nya (terutama CFont::Details,
TXD pool, renderQueue) harus di-probing dulu di perangkat sebelum kode
ditulis, supaya draft tidak mengunci asumsi yang salah.
