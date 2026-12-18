# HUD/UI kelompok 08 — HelpText/AdjustableHUD/menu screens/HID joystick: proposal adapter A/B

Status: DRAFT proposal (belum diintegrasikan, belum diuji di perangkat;
draft .cpp hanya lulus syntax-check host; tidak ada status ledger yang berubah dari dokumen ini).

Sumber daftar: `ledger/functions-arm64.csv`, filter `subsystem='HUD/UI'`,
`status!='verified'`, class ∈ {`CWidgetHelpText` 20, `CAdjustableHUD` 15,
`MainMenuScreen` 9, `DownloadScreen` 6, `DeleteScreen` 4,
`CHIDJoystickMogaPro` 3, `CHIDJoystickIOSExtended` 2,
`ConfirmationScreen` 2, `CWidgetRegionFlick` 2, `CWidgetWager` 2} →
**65 fungsi**, semuanya `reversed` (HUD/UI total 1.147 = 461 verified +
686 reversed saat dibaca). Source dibaca di `source/game/HUD/`
{WidgetHelpText,AdjustableHUD,MainMenuScreen,DownloadScreen,DeleteScreen,
HIDJoystickMogaPro,HIDJoystickIOSExtended,ConfirmationScreen,
WidgetRegionFlick,WidgetWager}.{h,cpp} plus callee penentu
{Widget,TouchInterface,Font,MenuScreen,FlowScreen,SelectScreen,
CharSelectScreen,HIDJoystick}.cpp dan `Renderer/Sprite2d.cpp`.
Pola adapter mengikuti `device-test/native/framework.h`,
`test_hud_core2.cpp`, `test_hud_fx.cpp`, `test_hud_weapons.cpp`,
`device-test/README.md`.

## Ringkasan klasifikasi

| Kelas | Arti | Jumlah |
|---|---|---:|
| **A — bisa A/B** | Jalur utama bermakna bisa dipanggil kedua sisi terisolasi dengan seeding state deterministik; oracle return/buffer/global teramati, tanpa render/texture-DB/file destruktif. | **33** |
| **P — parsial** | Hanya subset cabang yang terisolasi (early-out/gate kosong/fixture file/cabang gagal), atau oracle bergantung probe state eksternal (file save tidak ada, waktu). Cabang sisanya tetap tidak terverifikasi. | **15** |
| **X — tidak bisa** | Jalur utama render RW/font-flush/texture-DB/service/file destruktif tanpa gate bermakna. Tetap `reversed`, alasan dicatat. | **17** |
| Total | | **65** |

Per class: CWidgetHelpText A14/P3/X3, CAdjustableHUD A5/P5/X5,
MainMenuScreen A2/P4/X3, DownloadScreen A4/P0/X2, DeleteScreen A2/P2/X0,
CHIDJoystickMogaPro A3, CHIDJoystickIOSExtended A2, ConfirmationScreen
A1/X1, CWidgetRegionFlick X2, CWidgetWager P2.

Draft adapter subset A yang paling jelas ada di
`08-helptext-adjustablehud.cpp` (sebelah file ini): antrean HelpText,
geometri/EnableButtons AdjustableHUD, ctor+FindUVs MogaPro/IOS-Extended,
callback quit/retry + GetStartY. Syntax-check host lulus
(g++ -fsyntax-only, include disesuaikan); belum di-link/diuji perangkat.

### Peringatan tumpang-tindih wave15 (TERAMATI di tree saat proposal ditulis)

`device-test/native/tests/test_wave15_hud.cpp` (untracked, pekerja lain)
sudah mendaftarkan **60 dari 65** mangled kelompok ini di DT_TEST generik
*empty-state* (self buffer nol, argumen kecil/kosong); yang tidak ada hanya
5 deleting-dtor D0 (HelpText, MainMenuScreen, DownloadScreen, DeleteScreen,
DeleteScreenSelection). Konsekuensi untuk integrator:

1. Jangan daftarkan mangled yang sama dua kali. Draft `.cpp` di sini adalah
   adapter *seeded bermakna* untuk subset A — pakai untuk mengganti/
   memperkuat entri generik wave15, bukan menambah case duplikat.
2. Empty-state wave15 akan crash/gagal persis di fungsi X di bawah
   (texture deref, DrawRect RW, service download) dan hanya menyentuh gate
   kosong di fungsi P. Hasil wave15 per-case adalah bukti triase yang bagus
   untuk menguji klasifikasi dokumen ini, tapi lulus empty-state ≠ jalur
   utama terverifikasi; keputusan kredit `verified` untuk P/X yang lulus
   gate kosong ada di integrator (preseden lama: early-out alpha-0/
   textureless tetap dikreditkan, lihat header `test_hud_core2.cpp`).
3. 5 D0 yang absen di wave15 semuanya **A** di sini lewat pola malloc
   (preseden `widget_region_family`/`menu_select_flow`): self heap, bukan
   fixture statis, jadi `operator delete(this)` sah.

## Aturan main adapter (dari pola yang sudah ada)

1. **Oracle**: `c.pair(mangled, o, r)`, input identik, bandingkan return +
   side effect. Integer/bool/byte/GXT eksak (memcmp; jangan pakai toleransi
   float `expectMem` untuk buffer integer/GXT — bisa menutupi beda 1 lane,
   pakai `expectExact` ala `test_hud_core2.cpp`). Float `expectF32`
   (toleransi framework 1e-5 / 2e-5·max, near-miss dicatat). Buffer objek:
   mask vtable (+0, 8 byte) dan pointer chain/heap yang memang beda alamat;
   sisanya eksak.
2. **Global per-side vs shared**: seed lewat `pairData` (pola
   `resolveWG`/`seedScreen` di hud_core2). `RsGlobal` per-side (w +8, h +12,
   quit-flag int32 +0x14); `CTouchInterface::m_pWidgets[190]`/
   `m_WidgetPosition[138]`/`m_bTouchDown`/`m_vecCachedPos` per-side;
   `CWidget` touch statics + `m_fElapsedTime` (double) per-side;
   `CHID::m_pInstance[4]`/`currentInstanceIndex` per-side (seed null →
   `Implements/IsPressed/IsReleased` false); `MobileSettings::settings`
   (37×0x28, value int32 +0x10) per-side. Yang hanya `extern` di reversed
   bind ke salinan original (**shared**, snapshot→panggil→snapshot→restore):
   `OS_ScreenGetWidth/Height`, `LIB_KeyboardState/Pressed`,
   `LIB_PointerGetCoordinates`, `lastDevice`, `skipFrame`, `GameToSKip`,
   `UseCloudSaves`, `gGameState`. Daftar pasti per simbol BELUM TERBUKTI
   sampai di-probe di build libdtrev (`pairData` gagal / pointer sama =
   shared); helper snapshot aman untuk keduanya.
3. **`gMobileMenu` asimetris**: original objek plain `gMobileMenu`,
   reversed `_Z11gMobileMenu` (catatan hud_core2; wave15 men-seed keduanya).
   Offset TERAMATI: screenStack numAlloced +0x20/numEntries +0x24/dataPtr
   +0x28, pendingScreen +0x30, currentGameNotResumable +0x74, isMapMode
   +0x8D, pointerCoords +0x90, pointerState[4] +0xB0. Pointer di dalam
   objek di-mask saat membandingkan.
4. **Waktu**: `OS_TimeMS()` shared dan bergerak antar-panggilan. Untuk
   `RetryDownload.startDownloadTime` bandingkan dengan toleransi
   (≤1000 ms), jangan eksak.
5. **File fixture** (kelas P AdjustableHUD/Delete/HasCPSave): hanya sesudah
   probing membuktikan path `CFileMgr::SetDirMyDocuments()` di APK test
   menunjuk direktori app-private (bukan cache game `/sdcard/GTASA` yang
   read-only per README). Urutan: backup file lama → tulis fixture →
   panggil original → baca hasil → tulis ulang fixture identik → panggil
   rev → bandingkan → restore. Jangan pernah men-seed save valid untuk
   `ConfirmDelete`/`HasCPSave` (cabang sukses = hapus file/streaming RW).
6. **Kredit DT_TEST**: hanya mangled yang benar-benar dipanggil kedua sisi.
   Untuk P, mendaftarkan = mengklaim `verified` atas subset cabang; ikuti
   preseden hanya bila cabang teruji representatif (mis. dua early-return
   HandleInput), bukan no-op trivial.

## Kebutuhan state font/text (penentu banyak klasifikasi di bawah)

TERAMATI dari `source/game/HUD/Font.{h,cpp}` kecuali ditandai:

- **`CFont::Details`** (0x40, per-side): Color +0, ScaleX +4, ScaleY +8,
  Slope +0xC, Justify +0x18, Centre +0x19, RightJustify +0x1A, Background
  +0x1B, BackgroundOutline +0x1C, Proportional +0x1D, Shadow +0x1E,
  AlphaFade +0x20, BGColor +0x24, WrapEnd +0x28, Centrex +0x2C,
  RightJustifyWrap +0x30, Style +0x34, ExtraFont +0x35, DropAmount +0x36,
  DropColor +0x37 (unaligned), EdgeAmount +0x3B, EdgeSpace +0x3C.
  Seed `AlphaFade=255` agar `SetColor` tidak memudarkan alpha
  (`FadedAlpha`); setter-setter font adalah penulisan Details murni.
- **`CFont::Size[2]`** (CFontSize 0xD2: `x[209]` + NonProportionalWidth
  +0xD1, per-side): tabel lebar glyph. Nol semua → semua lebar 0
  (`GetStringWidth`/`GetNumberLines` tetap jalan, hasil degenerat tapi
  deterministik; preseden `DoesTextWrap` di hud_core2). Untuk oracle
  bermakna seed pola identik kedua sisi, mis. `Size[s].x[i]=8+(i%16)`,
  NonProportionalWidth=12, untuk style 0/1/2 yang dipakai (HelpText style
  1, Wager row style 2/title style 0, AdjustableHUD style 2 lalu 0).
  `GetHeight(false)=18*ScaleY` murni dari Details.
- **`CFont::RenderState`** (0x30, per-side; Style int16 +0x2C, ScaleY
  +0x10): **`PrintString` hanya append record ke `fontBuffer`** (0x400)
  bila `RenderState.Style == Details.Style`, buffer belum penuh
  (`pFontBufferPosn < fontBuffer+0x400-0x34-len*2`), Drop/EdgeAmount=0 dan
  Background=0; selain itu ia memanggil `RenderFontBuffer()` (flush:
  `Sprite[Style].SetRenderState` + `RwRenderStateSet` + `PrintChar` +
  `FlushSpriteBuffer/RenderVertexBuffer` = state RW live, X).
  `fontBuffer`/`pFontBufferPosn` adalah static internal TU Font.cpp —
  **tidak ter-addressable by name** dari adapter (loader hanya fallback
  alamat ledger untuk fungsi), jadi isi buffer hasil PrintString tidak
  teramati langsung; oracle yang tersedia hanya Details/RenderState
  sesudahnya + state objek pemanggil. Teks kosong/`'*'` di awal →
  PrintString return sebelum apa pun (gate P untuk Wager).
  Wager/AdjustableHUD memanggil `RenderFontBuffer()` eksplisit sesudah
  PrintString: teks non-kosong selalu flush → X; teks kosong → buffer
  kosong → no-op.
- **Bahasa**: `UsingJapanese/Russian/Korean/EFIGSLanguage` seed 0, kalau
  tidak `SetFontStyle(2)` dan jalur measure berubah total.
- **`TheText`** (CText 0xAB0): entries ptr +0, count uint32 +8, entri
  0x10 byte {uint16* text +0, uint32 hash +8} **hash-ascending** (binary
  search; seed hash via `CKeyGen::GetUppercaseKey` original, preseden
  `ctext_seeded` hud_core2). Miss → string error yang pointer-nya beda
  per sisi (bandingkan isi, bukan pointer). Untuk gate kosong Wager seed
  hit dengan GXT `""`. Apakah `TheText` per-side atau shared harus
  di-probe (di reversed hanya `extern` di TU-TU ini).
- **GXT**: string `uint16`, helper `toGxt` hud_core2; token `~x~` memicu
  ParseToken (warna/PS2Symbol) di measure/print — pakai teks polos untuk
  A, token hanya sebagai kasus tepi terpisah. `gString`/`gGxtString`
  (RenderStat) shared/per-side di-probe; snapshot-restore bila shared.
- **Audio**: `AudioEngine` (0x2F50) nol + `ReportFrontendAudioEvent`
  mengantre event ke frontend entity; adapter lama sengaja menghindari
  jalur bunyi ke engine belum-init. Cabang bunyi (PlayHelpSound event
  0x20, PlayNav/Select/Error/Back) diperlakukan P: pilih state yang tidak
  memicu bunyi, atau probe dulu antrean nol-nya aman + snapshot AudioEngine.
- **Render RW**: `CSprite2d::DrawRect/DrawBarChart/Draw` →
  `RwRenderStateSet` + `RwIm2DRenderPrimitive_BUGFIX` (tail-call
  RwIm2DRenderPrimitive). Tanpa fake RwEngineInstance (pola
  `setupEngine` test_wave5/test_rw2: engine palsu per-side, curCamera
  null → error return) ini X. Jalur upgrade BELUM TERBUKTI: dengan fake
  engine, `maVertices` per-side sesudah DrawRect bisa jadi oracle dan
  beberapa X render (Visualize, RenderTopStyle, Confirmation/Download
  Render) naik ke P — butuh probe khusus, jangan diklaim sekarang.

---

## 1. CWidgetHelpText (0x20D8) — A14 / P3 / X3

State: base CWidget 0xA8 (m_Sprite +0x10, m_RectScreen +0x2C, m_Color
+0x55, m_bEnabled +0x59, m_bCachedEnabled +0x5A, m_nFlags +0x8C);
derived m_fTextAlpha +0xA4, m_fBackdropAlpha +0xA8, m_fStateTime +0xAC,
m_nState +0xB0 (0 idle..5 animating-out), m_fTextHeight +0xB4,
m_fYOffset +0xB8, m_RectClient +0xBC, `m_messages[10]` +0xCC stride
0x334 (GxtString[400] +0, m_fDisplayPeriod +0x320, m_nStatID +0x324,
m_fStatRate +0x328, m_fStatMaxValue +0x32C, m_nConditionFlag +0x330).
Static `m_pInstance` per-side. Buffer adapter 0x20D8, mask vtable.

| Fungsi | Kelas | Alasan + strategi |
|---|---|---|
| C1/C2 `(const char*, WidgetPosition const&)` 0x3766C4 | A | `textureName=nullptr` → base ctor tanpa texture-DB (flags 4, HID unknown); 10 QueuedMessage Clear (AsciiToGxtChar ""), `m_pInstance=this`, m_fTextHeight dari `GetWidgetPosition(114)` (seed m_WidgetPosition[114]) × RsGlobal.h/448 (seedScreen). Bandingkan objek penuh (mask vtable; sprite ptr null) + m_pInstance == buffer masing-masing. Nama non-null = texture-DB → jangan. |
| D1/D2 0x3768A4 | A | `m_pInstance=nullptr` tanpa syarat (quirk) + base dtor unregister dari touch statics + delete hold-effect (seed null). Seed m_pInstance=sentinel lain, slot statics = this/campuran; bandingkan statics + m_pInstance. |
| D0 0x3768C4 | A | Heap `malloc(0x20D8)` kedua sisi, seed seperti D1, panggil D0 (dtor + operator delete). Oracle: m_pInstance/slot statics bersih. (Absen di wave15.) |
| AddMessageToQueue 0x376904 | A | Murni antrean: penuh (slot 9 terisi) drop diam-diam; duplikat ditolak hanya statID=0; displayPeriod 9/5. Seed antrean pola GXT + field; sweep kosong/sebagian/penuh/duplikat/stat; bandingkan objek eksak. |
| IsStringQueued 0x376AC4 | A | GxtStringCompare 400 atas 10 slot. Seed hit di tiap posisi/miss/prefix; return eksak. |
| Process 0x376BF0 | P | Dispatch UseTopStyle→Top/Mid. Terisolasi hanya antrean kosong: Top idle (SetFontProps + alpha 0 + RectScreen.top=bottom+YOffset, tanpa render) dan Mid early-return (RectClient terhitung). Antrean terisi → render + bunyi transisi. Seed widget id penentu style + Details/Size; bandingkan objek + Details. |
| UseTopStyle 0x376C28 | A | Chain InfoFrame (m_pNext +0xB0) / ButtonAnimated (+0xD0) dengan m_bEnabled +0x59, lalu m_pWidgets {64,65,180,177,181,176,183,156} GetEnabled. Seed chain head per-side null/node enabled-disabled + fake widget; return eksak semua kombinasi. Reset chain head sesudahnya. |
| ProcessTopStyle 0x376CE4 | P | Hanya idle+antrean kosong yang tidak render: state≠idle selalu `RenderTopStyle()` di akhir (DrawRect RW), idle+pesan → PlayHelpSound + render. Oracle subset: SetFontProps(Details), alpha/YOffset/RectScreen.top. State machine lain (waiting/transition, TouchIsReleased(162) dengan widget null = false) tertutup render. |
| ProcessMidScreenStyle 0x377174 | P | Hanya head kosong: RectClient = RectScreen inset 2,5% lalu return. Terisi → SetHelpFont + shrink-loop GetNumberLines + DrawRect4 RW + PrintString/RenderStat. Bandingkan RectClient + objek tak berubah lain. |
| RenderStat 0x377780 | X | Tanpa gate: sprintf STAT%03d ke gString, TheText.Get, GetStringWidth, PrintString, CStats::GetStatValue (stat 336 deref ped+0x540 — jangan), DrawBarChart → RwRenderStateSet/DrawRect. Teks kosong pun tetap DrawBarChart. Upgrade hanya via fake-engine probe. |
| SetFontProps 0x377AF4 | A | Setter Details (style 1, orientation 1, justify 0, background 0, drop 0, warna alpha dari m_fTextAlpha, scale dari m_fTextHeight/GetHeight) + WrapEnd dikurangi lebar widget 41 bila m_bCachedEnabled + return GetNumberLines (measure display=0). Seed Details/Size[1]/bahasa 0, m_RectScreen, fake widget 41; bandingkan return + Details 0x40 eksak. Teks polos + wrap sempit/lebar. |
| RenderTopStyle 0x377C24 | X | DrawRect backdrop tanpa gate (alpha 0 pun memanggil RW) + SetFontProps + PrintString/RenderStat. |
| Visualize 0x377CFC | X | 2× DrawRect tanpa gate. |
| GetNumQueuedMessages 0x377D70 | A | Hitung slot GXT non-kosong. Seed pola lubang; return eksak. |
| ConditionSatisfied 0x377E4C (static) | A | m_pInstance null → no-op; selain itu slot ber-flag cocok → displayPeriod=5. Seed m_pInstance per-side ke buffer masing-masing; bandingkan buffer + reset null. |
| ConditionSatisfiedInstance 0x377F28 | A | Sama tanpa static. Sweep flag cocok/tidak/0. |
| ClearQueue 0x377FF4 | A | Clear slot 1..9; clearCurrent false + head terisi: waiting → stateTime=max(stateTime, period−0,125), selain itu period=0,125; selain itu head Clear + state idle/time 0. AsciiToGxtChar murni. Bandingkan objek eksak semua cabang. |
| Update 0x3781A8 | A | GetWidgetPosition(114/115 menurut UseTopStyle) → origin/scale, lalu CWidget::Update (flags 4: tanpa sliding/pulsate; CHID null → taphold reset; RectScreen/RectPadded dari RsGlobal; hold-effect null). Seed posisi 114/115 beda, elapsed, touch statics; bandingkan objek. Preseden widget Update verified. |

## 2. CAdjustableHUD (0x548, tanpa vtable) — A5 / P5 / X5

State: m_nAdjustmentMode +0, rect tab/dialog +4..+0x63, m_nInitialTouchID
+0x64, `m_AdjustableButtons[19]` +0x68 stride 0x30 (WidgetID +0,
PositionID +4, RectScreen +8, SpriteBackground +0x18, Sprite +0x20,
modeFlags +0x28, shownAsRed +0x2C, enabled +0x2D),
m_SavedButtonPositions[19] +0x3F8, m_nSelectedButton +0x528,
moved/overlap/queuedExit +0x52C..E, dragOffset +0x530, dragAnchor +0x538,
coords +0x540 (dua terakhir tidak diinisialisasi ctor — quirk; di adapter
seed pola identik). Static m_pInstance per-side. `PlainX/ScaleFactor`
membaca OS_ScreenGetWidth/Height **shared** (aspek >1,9 → offset 30) dan
RsGlobal per-side: kedua sisi melihat OS yang sama, jadi hasil tetap
sebanding; catat nilai OS di hasil probe. MobileSettings setting 3
(+0x88) dan 9 (+0x178) value.

| Fungsi | Kelas | Alasan + strategi |
|---|---|---|
| Toggle 0x33D350 (static) | P | Cabang buat = ctor texture-DB (X). Cabang hapus terisolasi sebagai fixture: m_pInstance = heap object tombol=default → delete → dtor SaveToDisk (file) + m_pInstance=null. Hanya sesudah probe path MyDocuments aman + backup Adjustable.cfg. |
| C1/C2 0x33D3A4 | X | LoadTextureDB + 19× sprite SetTexture(m_pszWidgetTextures[id]) (nama char[128] tak bisa null; "" pun RwTextureRead) lalu Update→SetTextures. FindPlayerPed null hanya menentukan mode=1. |
| Update 0x33DA60 | X | Baris kedua SetTextures (texture-DB tanpa gate) menutup seluruh logika drag/tap/keyboard/queued-exit di bawahnya, meski EnableButtons di baris pertama aman. |
| D1/D2 0x33F790 | P | Badan = SaveToDisk + dtor 38 sprite (texture null aman). Fixture file seperti SaveToDisk; bandingkan isi Adjustable.cfg + m_WidgetPosition hasil LoadFromFile. |
| SaveToDisk 0x33F8DC | P | LoadDefaultConfigFile (file "data/…" hilang → early-return, probe) + tulis Adjustable.cfg hanya tombol ≠ default (format `PositionAndScale %d, %d, SCALE_*; nama`, nama dari m_pszWidgetPositionNames — seed pointer nama identik) + LoadFromFile + RepositionAdjustableWidgets bila widget 0 ada (seed null). Fixture backup/restore; bandingkan byte file eksak + posisi. Tanpa probe path: jangan jalan. |
| EnableButtons 0x340270 | A | Murni: shownAsRed subset dari m_bCachedEnabled (+0x5A) widget {21,33,22,29,69,71,70,72,28,16,26,17,27,50,51,12} + setting 3/9 (quirk: menulis shownAsRed, bukan enabled). Seed fake widget/null + settings; sweep setting3=1/≠1, setting9=0/≠0; bandingkan objek eksak. |
| SetTextures 0x340440 | X | LoadTextureDB + SetTexture tanpa syarat untuk banyak tombol (termasuk "hud_circle"/"sprint"/"hud_left"…). Tidak ada gate kosong. |
| ConstrainToDraggableRegion 0x34085C | A | Clamp x [half, W−half], y [GetTopAreaHeight+half, min(H−half−0,067H, H−half)] dari RsGlobal + posisi 112. Sweep dalam/luar/NaN/half negatif; bandingkan Vec2 (expectF32; NaN cek isnan kedua sisi). |
| IsValidPosition 0x34094C | A | Murni geometri 19 tombol: skip selected/disabled/mode-mismatch, overlap dist<threshold, out = pusat overlap terdekat, return best==sentinel. Seed rect/flags/mode/selected; sweep; return + out eksak/float. |
| RestoreButtonPositions 0x340A08 | A | Salin 19 rect tersimpan. Seed pola; bandingkan objek eksak. |
| RestoreDefaults 0x340AF0 | P | Truncate Adjustable.cfg (fixture) + LoadDefault/LoadFromFile (hilang → no-op terprobe) + hitung ulang rect tombol semode dari GetWidgetPosition+PlainX/ScaleFactor (OS shared). Bandingkan objek + file kosong; saved positions tidak ikut berubah (quirk). |
| Draw 0x340EA8 | X | DrawRect4 tab + DrawTitleSafeArea + label font PrintString+RenderFontBuffer (flush) + sprite Draw tiap tombol + dialog overlap. Tanpa gate. Rect tab/cancel/save yang dihitung di awal tidak teramati tanpa render sesudahnya. |
| GetTopAreaHeight 0x341BAC | A | `sx + oy*H/448` dari posisi 112; panggilan OS dibuang (quirk). Seed posisi/RsGlobal sweep; expectF32. |

## 3. MainMenuScreen (0x78 = FlowScreen) — A2 / P4 / X3

State: opacity +0x10, hasBack +0x14, isPauseScreen +0x15, presentsTex
+0x18, cur/newCharTex +0x28/+0x30, selectedItem +0x48, items OSArray
+0x58 (MenuItem 0x18: itemTex +0, text +8, selected +0x10),
lastMouseCoords +0x68. Global: gMobileMenu (asimetris, lihat atas),
RsGlobal quit +0x14, skipFrame, lastSaveForResume, GameToSKip,
CGenericGameStorage::ms_Slots, CMessages::PreviousBriefs (+8 pMessage),
PcSaveHelper, gGameState (Menu_IsPlayingGame = ==9).

| Fungsi | Kelas | Alasan + strategi |
|---|---|---|
| AddAllItems 0x358010 | X | AddItem pertama saja sudah `GetTexture(icon)->refCount++` — texture-DB kosong → nullptr deref, di cabang pause maupun title. (Bukan P: tidak ada gate sebelum AddItem pertama.) |
| D0 0x358708 | A | Heap 0x78 kosong (tex null, items kosong): FlowScreen dtor DestroyTexture null-aman + free items + MenuScreen dtor arrowTex null-aman + operator delete. Varian items terisi: dataPtr malloc berisi itemTex null. (Absen di wave15.) |
| Update 0x35872C | P | Cabang quit (non-pause + LIB_KeyboardState(0)==3) tidak bisa diinjeksi (state keyboard shared). Jalur FlowScreen::Update tanpa input terisolasi: seed items kosong/terisi, selectedItem, gMobileMenu stack top=self opacity 0/1, pointerState/CHID null; bandingkan objek (opacity naik dt*5, selectedItem tetap). Input kiri/kanan/select/back + bunyi error di luar cakupan. |
| OnBack 0x35996C | P | Non-pause = RequestQuit saja (RsGlobal+0x14=1, A-branch). Pause = ExitToGame: MobileMenu::Unload (texture-DB unregister/streaming) + delete stack + Menu_SwitchOffToGame — X. Uji hanya non-pause, jangan kreditkan tanpa catatan cabang. |
| OnResume 0x35A0F8 (static) | X | AddMenuStat + (MenuLoadSlot bila save valid) + ExitToGame tanpa syarat. |
| OnSettings 0x35A208 (static) | X | SettingsScreen ctor → FlowScreen/MenuScreen ctor: `TextureDatabaseGetTexture("menu_selector")->refCount++` deref null + GetCharTex deref. PushScreen tidak pernah tercapai terisolasi. |
| OnStartGame 0x35A31C (static) | X | Menu_PopulateSaves (file) lalu cabang StartGameScreen (ctor texture deref seperti OnSettings) atau Menu_NewGame+ExitToGame. Scan ms_Slots murni tapi tidak teramati terpisah. |
| HasCPSave 0x35A680 | P | Cache lastSaveForResume≠−1 + file save hilang (probe) → CheckSlotDataValid false, PcSaveHelper=7. Recompute: OS_FileGetDate slot 9/8 hilang → tanggal 0 → slot 8. Fixture tanggal file hanya bila path save terprobe aman; cabang save valid (StreamingDeleteAllRwObjects) jangan. |
| OnExit 0x35A758 (static) | A | Hanya RsGlobal+0x14=1. Seed kedua RsGlobal, bandingkan. |

## 4. DownloadScreen (0x68) — A4 / P0 / X2

State: SelectScreen/CharSelectScreen + curPercent +0x60, askedForRetry
+0x64. Global download: DownloadFileCount, TotalDownloadSizeMB/
PayloadMB/SizeDownloadedMB, needsAmazonDownload, CurrentDownloadingError,
IsDownloadBack, startDownloadTime, AmazonDownloadFilenames[12] (0x18:
name +0, size +8, isDownloaded +0xC, percent +0x10).

| Fungsi | Kelas | Alasan + strategi |
|---|---|---|
| C2 0x357C94 | X | CharSelectScreen ctor (MenuScreen arrowTex deref + GetCharTex loop rand/deref) sebelum loop OS_ServiceAppCommand("IsDownloaded")×12. Service + texture, tanpa gate. |
| D0 0x366C0C | A | Heap 0x68 kosong: SelectScreen dtor free items/selected null-aman + operator delete. (Absen di wave15.) |
| Render 0x366C30 | X | CharSelectScreen::Render (panel/texture/font) + DrawTextDirect + DrawSlider tanpa gate; cabang error PushPending YesNoScreen (ctor texture) juga tertutup render. IsDownloadBack toggle tidak teramati terpisah. |
| OnBack 0x366EBC | A | RsGlobal+0x14=1, this diabaikan. |
| RetryDownload 0x366ED0 (static) | A | data->askedForRetry (+0x64)=0, CurrentDownloadingError=0, startDownloadTime=OS_TimeMS() (toleransi ≤1000 ms). Global download di-probe per-side/shared; snapshot-restore bila shared. data null crash — jangan. |
| CancelDownload 0x366F00 (static) | A | RsGlobal+0x14=1, arg diabaikan (termasuk nullptr). |

## 5. DeleteScreen (0x60) + DeleteScreenSelection (0x18) — A2 / P2 / X0

State: selection slotNum +0x10, autosave +0x14. Global: gMobileMenu
pointerState +0xB0, lastDevice (shared), ms_Slots[9], AudioEngine,
CHID instance null.

| Fungsi | Kelas | Alasan + strategi |
|---|---|---|
| DeleteScreen D0 0x366810 | A | Heap 0x60 kosong: SelectScreen dtor langsung (bypass SaveSelectScreen, quirk) + operator delete. (Absen di wave15.) |
| DeleteScreenSelection D0 0x366834 | A | 4 byte bare operator delete. Heap 0x18 seed pola; oracle lemah (tidak crash, preseden selection D0 hud_core2). (Absen di wave15.) |
| HandleInput 0x366838 | P | Dua early-return terisolasi: (1) CHID null + pointerState[lastDevice=0]≠0 → return; (2) pointerState=0 + ms_Slots[slotNum]≠0 → return. Cabang lanjut = bunyi frontend + PushPending YesNoScreen (ctor texture deref) X. Seed gMobileMenu kedua salinan + ms_Slots; bandingkan objek/global tak berubah. slotNum di luar 0..8 jangan (index unchecked). |
| ConfirmDelete 0x3669C0 (static) | P | Hanya cabang gagal: Menu_DeleteSlot(slot hilang/invalid, probe file) → false → tidak ada PopulateSaves. Cabang sukses menghapus file save asli + repopulate — destruktif, jangan di-fixture. Oracle: global/menu tak berubah. |

## 6. CHIDJoystickMogaPro (0x28) — A3; CHIDJoystickIOSExtended (0x28) — A2

State base CHIDJoystick: m_Mappings OSArray +8 (numAlloced +8,
numEntries +0xC, dataPtr +0x10; JoystickButtonMapping 0x14: nButtonID
+0, mapping +4, analog flags +8/+9, fLastAnalogValue +0xC,
fLastReleaseTime +0x10), m_Sprite +0x18, m_bContextButtonActive +0x20.
Static m_bInstanceEverCreated per-side.

| Fungsi | Kelas | Alasan + strategi |
|---|---|---|
| MogaPro C1/C2 0x34A100 | A | `name=nullptr` → base ctor tanpa texture-DB, lalu 90 AddMapping. Bandingkan numEntries=90/numAlloced, 90 entri eksak (button+mapping+field nol), sprite null, context false, mask vtable; free dataPtr manual (jangan D0 di buffer statis: operator delete(this)). Nama non-null = texture-DB. |
| MogaPro FindUVsFromMapping 0x34A6CC | A | Murni scan mappings (tanpa break, match terakhir ber-cell menang, id lain tak mengubah cell, negated diabaikan) + override strstr nama widget (termasuk quirk down/none). Seed array mappings sendiri (dataPtr ke array adapter) sweep id {0..13,14,63,64..69,70,−1} × nama {null,left,right,up,down,steer,asing}; bandingkan CRect eksak (cell 0,125). |
| IOSExtended C1/C2 0x348F98 | A | Sama, 85 AddMapping. (FindUVs/D0-nya sudah verified, di luar kelompok.) |

## 7. ConfirmationScreen (0x68) — A1 / X1

State: CharSelectScreen + subtitle const char* +0x60.

| Fungsi | Kelas | Alasan + strategi |
|---|---|---|
| GetStartY 0x367538 | A | Konstanta 140,0f, this diabaikan. expectF32. |
| Render 0x367544 | X | CharSelectScreen::Render tanpa gate lalu DrawTextDirect subtitle (TheText.Get). Tidak ada gate opacity/teks kosong sebelum base render. |

## 8. CWidgetRegionFlick (0xB0) — X2

| Fungsi | Kelas | Alasan + strategi |
|---|---|---|
| C1/C2 0x380D5C | X | Base CWidgetRegion(textureName,pos,0,unknown) bisa diamankan dengan textureName=nullptr, tapi badan ctor `SetTexture(mSpriteArrow,"Arrow",force=true)` tanpa syarat: sprite segar null → bukan name-match → LoadTextureDB+RwTextureRead. Inilah sebabnya hud_core2 `widget_region_family` memakai ctor base sebagai pengganti (kind 'S') dan D0/GetName/Update/Draw/IsTouched/D2 Flick sudah verified tanpa ctor-nya. Tidak ada seed yang menghindari: mSpriteArrow ctor men-null-kan tekstur sebelum badan jalan. |

## 9. CWidgetWager (0x558) — P2

State: m_szTitle +0xA4, m_DataCell[4] +0x124 stride 0x10C,
m_bExtraCell +0x554. (Ctor/D0/GetName/Update/Draw/SetWidgetInfo2/
SetWidgetValue sudah verified; Draw terverifikasi hanya gate alpha-0/
count-0 di hud_core2.)

| Fungsi | Kelas | Alasan + strategi |
|---|---|---|
| RenderRowText 0x38A52C | P | Gate teks kosong/`'*'`: kedua PrintString early-return, RenderFontBuffer buffer-kosong no-op; oracle Details.Color (atas putih alpha fAlpha, bawah warna index 1 hijau/2 biru/lain putih) + objek tak berubah. Seed Details/RenderState.Style sama, AlphaFade 255, fAlpha sweep, index {0,1,2,3,−1}. Teks non-kosong → flush font RW (X). |
| RenderTitleText 0x38A6C0 | P | Gate judul hit-kosong: seed TheText entri m_szTitle→GXT "" (miss = string error non-kosong → flush, jangan), GetStringWidth("")=0 ≤ limit, PrintString kosong. Oracle Details Style=0/Scale=0,0325·tinggi rect/Color. Judul nyata → shrink-by-width + flush (X); cabang shrink hanya teramati lewat Details.Scale bila teks lebar tapi PrintString tetap flush — tetap X. |

## Urutan integrasi yang disarankan

1. **A tanpa probe** (draft .cpp): HelpText antrean/kondisi, Adjustable
   geometri/EnableButtons, HID ctor/FindUVs, quit/retry/GetStartY —
   sesudah dedupe terhadap wave15.
2. **A sisa**: HelpText ctor/dtor/UseTopStyle/SetFontProps/Update,
   5 D0 malloc, MainMenu OnExit (sudah di draft), Download D0.
   SetFontProps butuh seeding Details/Size/TheText-bahasa di atas.
3. **P gate**: Process/Top/Mid kosong, Wager teks kosong, HandleInput
   early-return, OnBack non-pause, MainMenu Update tanpa input.
4. **P fixture/probe dulu**: Adjustable SaveToDisk/RestoreDefaults/
   dtor/Toggle-hapus, HasCPSave/ConfirmDelete cabang gagal — probe path
   MyDocuments/save + ketiadaan file di APK test sebelum menulis adapter.
5. **X tetap reversed** dengan alasan di tabel; satu-satunya jalur naik
   kelas adalah fake-RwEngineInstance probe (render) atau texture-DB
   fixture berisi DB menu/mobile asli (ctor/AddAllItems/SetTextures) —
   keduanya keputusan integrator, bukan asumsi proposal ini.
