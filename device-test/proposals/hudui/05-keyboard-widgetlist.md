# HUD/UI kelompok 05 — KeyboardControlsScreen / CWidgetList / FlowScreen / SaveScreen / widget sisa: proposal adapter A/B

Sumber daftar: `ledger/functions-arm64.csv` + `ledger/status-overrides.csv`,
filter `subsystem='HUD/UI'`, status efektif `!=verified`, class ∈
{KeyboardControlsScreen 24, CWidgetList 14, FlowScreen 7, SaveScreen 6,
CWidgetRegionTouchLayoutSelection 4, CHIDKeyboardPC 3, DisplayScreen 2,
CWidgetButtonSwim 2, CWidgetRegionSteer 2, CWidgetInfoFrame 1} →
**65 fungsi, semua `reversed`** (TERAMATI dari ledger saat draft ini ditulis;
HUD/UI total 1.147 = 461 verified + 686 reversed).

Implementasi reversed dibaca di `source/game/HUD/`:
`KeyboardControlsScreen.{cpp,h}` (0x2B0), `WidgetList.{cpp,h}` (0x12108),
`FlowScreen.{cpp,h}` (0x78), `SaveScreen.cpp`+`SaveScreenDtor.cpp` (0x68),
`WidgetRegionTouchLayoutSelection.{cpp,h}` (0x118),
`HIDKeyboardPC.{cpp,h}` (0x988) + base `HIDKeyboard.{cpp,h}`,
`DisplayScreen.{cpp,h}` (0x60), `WidgetButtonSwim.{cpp,h}` (0xC8),
`WidgetRegionSteer.{cpp,h}` (0xC0), `WidgetInfoFrame.{cpp,h}` (0xD0),
plus base `MenuScreen/SelectScreen/CharSelectScreen/Widget/WidgetButton`.
Pola adapter mengikuti `device-test/native/framework.h` (`dt::Ctx::pair`,
fork-per-case, `expectMem/expectF32/expectEq`) dan adapter terkurasi
`test_hud_core2.cpp` (seeding `seedScreen`/`seedWG`, objek seeded + vtable
per sisi, D0 di heap copy, Draw alpha-0). Ini **DRAFT**: belum dikompilasi
sebagai bagian harness, belum jalan di perangkat, tidak ada status ledger
yang berubah dari dokumen ini. Subset yang polanya jelas ditulis sebagai
[`05-keyboard-widgetlist.cpp`](05-keyboard-widgetlist.cpp) (draft, belum
terdaftar di `cases.inc`; lolos `g++ -std=c++17 -fsyntax-only` di host,
belum dikompilasi/dijalankan di perangkat).

## Ringkasan

| Kelas | Arti | Jumlah |
|---|---|---:|
| **A — bisa A/B** | Adapter terkurasi bisa ditulis sekarang: fixture buffer + seeding global per sisi menjalankan jalur utama (populated/edge, bukan cuma kosong) dan oracle teramati (return/buffer/global/alokasi). Tanpa render queue, texture DB, file save/cloud. | **32** |
| **P — parsial** | Hanya sebagian cabang terjangkau terisolasi (gate/early-out, no-instance, file-absent, platform query tak bisa di-seed, audio event tak terhindarkan). Lulus = bukti cabang itu saja, bukan seluruh fungsi. | **11** |
| **X — tidak bisa** | Render/font/texture-DB/file-save/cloud yang tidak dapat direproduksi terisolasi secara masuk akal. Tetap `reversed`, alasan dicatat (level bukti `device-test/README.md`). | **22** |
| Total | | **65** |

| Class | A | P | X | Total |
|---|---:|---:|---:|---:|
| KeyboardControlsScreen | 17 | 4 | 3 | 24 |
| CWidgetList | 10 | 2 | 2 | 14 |
| FlowScreen | 0 | 2 | 5 | 7 |
| SaveScreen | 3 | 1 | 2 | 6 |
| CWidgetRegionTouchLayoutSelection | 0 | 0 | 4 | 4 |
| CHIDKeyboardPC | 1 | 2 | 0 | 3 |
| DisplayScreen | 1 | 0 | 1 | 2 |
| CWidgetButtonSwim | 0 | 0 | 2 | 2 |
| CWidgetRegionSteer | 0 | 0 | 2 | 2 |
| CWidgetInfoFrame | 0 | 0 | 1 | 1 |
| **Total** | **32** | **11** | **22** | **65** |

Pola X-nya terkonsentrasi dan bisa dicek silang: 9 render
(Keyboard `Render` + nested `Render`, CWidgetList `Draw`/`Visualize`,
Flow `Render`/`DrawFeatheredQuad`, TouchLayout `DrawClassic/AdaptedButtons`,
InfoFrame `RenderRowText`), 9 ctor yang memaksa texture DB
(Keyboard/Flow/Display C2 + TouchLayout/Swim/Steer C1/C2),
2 `FlowScreen::OnStats/OnBriefs` (ctor screen baru → texture DB),
2 save-file (`SaveScreenSelection::Save/ConfirmSave`).

## Kenapa wave15 generik belum cukup untuk kelompok ini

`device-test/native/tests/test_wave15_hud.cpp` sudah memuat 60 dari 65
simbol ini (yang absen persis 5 D0: KeyboardControlsScreen,
KeyboardMappingSelection, DisplayScreen, SaveScreen, SaveScreenSelection —
dieksklusi di sana karena `self` fixture, bukan heap). Tapi fixture-nya
empty-state generik (buffer nol + argumen kecil), jadi untuk kelompok ini
(INFERENSI dari membaca fixture + source, bukan log device):

1. Ctor X di atas tetap dipanggil generik: `MenuScreen` base ctor
   men-deref `TextureDatabaseRuntime::GetTexture("menu_selector")->refCount++`
   dan widget ctor memanggil `SetTexture(..., force=true)` nama hardcoded
   (`hud_swim`, `hud_analognub`, `white/punch/hud_crouch/...`). Tanpa
   texture DB termuat itu crash/UB di kedua sisi, bukan bukti perilaku.
2. Render X dipanggil dengan alpha/opacity 0, tapi fungsi-fungsi ini
   **tidak** punya early-out alpha-0 (beda dengan Draw widget yang sudah
   verified): CWidgetList::Draw tetap `SetScissor`+`DrawRect` per baris,
   TouchLayout Draw*Buttons menggambar sprite dua kali per tombol,
   RenderRowText tetap `PrintString`, Flow/Keyboard Render tetap
   DrawText/DrawQuad/font. Hasilnya menyentuh render queue/font buffer
   hidup — persis yang dieksklusi `test_hud_core2.cpp`.
3. Fungsi A yang populated (DoOnFoot/DoVehicleMappings, WhitelistAdd,
   IsConflictedControl, Alphebetize, AddItem, DoDefaultMappings) dengan
   argumen generik kosong hanya membuktikan jalur kosong; tabel
   mapping/whitelist/item yang jadi inti fungsi tidak teramati.
4. `Save()` generik akan benar-benar menulis save slot
   (`C_PcSave::SaveSlot`) — efek file yang tidak boleh jadi efek samping
   adapter.

Jadi rekomendasi: kredit `verified` hanya dari adapter terkurasi per
tabel di bawah; entri wave15 untuk 22 X + cabang tak terjangkau 11 P
sebaiknya tidak dikreditkan walau case-nya hijau/crash sama.

## Aturan main adapter (strategi umum)

1. **Oracle**: `c.pair(mangled, o, r)`, input identik, bandingkan return +
   side effect. Integer/bool/byte eksak (memcmp ala `expectExact`
   hud_core2; toleransi float `expectMem` bisa menutupi beda 1 lane
   integer), float `expectF32`. Pointer yang beda konstruksi di-mask/
   dinormalisasi: vtable (+0), `dataPtr` OSArray, `OnSelect` function
   pointer, item/selection heap pointer, `pendingScreen` (bandingkan
   identitas relatif terhadap stack fixture), string literal.
2. **Objek seeded, bukan ctor**: buffer sebesar `VALIDATE_SIZE` diisi
   pattern sama, vtable per sisi (`_ZTV<class>` + 0x10, pola
   `seedVtable` hud_core2), field di-poke di offset header. Ini wajib
   untuk semua screen (ctor base = texture DB) dan cukup untuk semua A
   di bawah. D0 selalu di **heap copy** (`malloc`+`memcpy`, pola
   hud_core2), bukan buffer fixture; alokasi anak (items/mapping
   whitelist) dibuat per sisi lalu kepemilikannya dipindah ke heap copy
   supaya tidak double-free.
3. **Global per-side** (didefinisikan di reversed → salinan `rev_`):
   seed identik lewat `pairData`, bandingkan sesudahnya. Relevan:
   `RsGlobal` (w +8, h +12; `seedScreen`), `CWidget`/`CTouchInterface`
   statics (`seedWG`), `CHID::m_pInstance[4]`+`currentInstanceIndex`,
   `CHIDKeyboard::m_KeyPairs`, `MobileSettings::settings`,
   `CGenericGameStorage::ms_Slots[9]`, `SaveGameStateType`, `TheText`,
   `AudioEngine`, `bInputDialogActive` (`_ZL18bInputDialogActive`;
   di original lokal — probing dulu apakah `origFn` bisa me-resolve-nya;
   kalau tidak, cabang dialog hanya teramati lewat perilaku, turunkan
   OnBack/RemapKey jadi P), function-static `LastSelectedItem`
   (Keyboard Update) dan `lastMouseCoords` (ManageScrolling) — prime
   kedua sisi dengan urutan panggilan yang sama persis.
4. **Global shared** (tidak didefinisikan di reversed → `rev_` mengikat
   salinan original): pola snapshot set→call orig→snapshot→reset→call
   rev→bandingkan→restore. Kandidat: `lastDevice`, `UseCloudSaves`,
   `PcSaveHelper`, `gGameState`, `mapModeOpacity`, `maVertices`.
   Integrator wajib probing shared vs per-side dulu, jangan menebak.
   `gMobileMenu` asimetris: original plain `gMobileMenu`, reversed
   `_Z11gMobileMenu` (catatan hud_core2); offset: stack
   numAlloced/numEntries/dataPtr +0x20/+0x24/+0x28, pendingScreen
   +0x30, initializedForSignOut +0x75, pointerMode +0x8E,
   pointerCoords +0x90, pointerState +0xB0.
5. **Fake HID keyboard instance** (kunci IsConflictedControl/
   GetMappingFromTag): buffer 0x988 per sisi, vtable
   `_ZTV14CHIDKeyboardPC`+0x10, `m_Mappings` OSArray di +0x8 menunjuk
   array `KeyboardButtonMapping` (0x14/entry: key+0, mapping+4,
   negate+8, mouse+0xC, fLastReleaseTime+0x10) milik adapter dengan isi
   identik, `m_KeyPairs` di-seed array KeyPair (key+0, tag[8]+4),
   `CHID::m_pInstance[current]` = instance sisi itu, `TheText` di-nol-kan
   kedua sisi. `GetInputType` lalu menjawab keyboard lewat vtable;
   bandingkan bool + `m_bConflicts` + isi GXT string, bukan alamat
   string. Tanpa instance pun kedua fungsi deterministik (semua tag →
   string key 100) — pakai itu sebagai varian kedua, bukan satu-satunya.
6. **Audio event**: `ReportEvent` = `NeedsAmazonDownload()` gate lalu
   `CAudioEngine::ReportFrontendAudioEvent(AudioEngine, ev, 0, 1)`.
   Di `AudioEngine` yang di-nol-kan efeknya BELUM TERBUKTI aman/teramati;
   hud_core2 menghindari jalur ini. Fungsi yang cabang suksesnya wajib
   melewati audio (HandleInput ×2, RemapKey) karena itu P, kecuali
   integrator memprobing snapshot `AudioEngine` per sisi dan membuktikan
   deterministik — baru naik A.
7. **Platform query shared tak bisa di-seed**: `OS_ScreenGetWidth/Height`,
   `LIB_PointerGetWheel/Button/Coordinates`, `LIB_KeyboardState/Pressed`,
   `Back/Down/Up/Left/RightPressed`, `FindPlayerPed(-1)` (null di proses
   segar), `Menu_IsPlayingGame` (= `gGameState==9`, bisa di-seed per
   sisi). Query ini sama untuk kedua sisi jadi A/B tetap valid, tapi
   cabang yang butuh nilai nonzero/true-nya tidak terjangkau → P untuk
   fungsi yang cabang pentingnya di sana (ManageScrolling, Update ×3).
8. **Jangan sentuh file/cloud**: `SaveMappingsToDisk`,
   `LoadMappingsFromDisk` (kecuali jalur file-absent P di bawah),
   `C_PcSave::SaveSlot`, `IsSCCloudAvailable` sukses-cloud. Adapter
   tidak boleh menghapus/menulis data di luar sandbox APK tes; untuk
   jalur file-absent CHIDKeyboardPC, pastikan `KeyboardMappings.cfg`
   memang absen di direktori dokumen APK tes (cek, jangan hapus file
   pengguna — APK tes punya sandbox sendiri), dan snapshot/restore
   state `CFileMgr` dir bila teramati berubah.

Urutan case yang disarankan (≤8 simbol/case, risiko naik):
(1) getter Keyboard + sort/alpha/selected CWidgetList + SaveFailed +
nested D0; (2) DoOnFoot/DoVehicle/WhitelistAdd + D2/D0 Keyboard;
(3) OnBack/IsScrolling/GetScissorRect + IsConflicted/GetMappingFromTag
(fake HID); (4) CWidgetList ctor/Alphebetize/AddItem/OnInitialTouch/
IsSwiped*/IsReleased; (5) DoDefaultMappings + D0 Display/Save;
(6) parsial terpisah: Update/ManageScrolling/HandleInput/RemapKey,
CWidgetList Update/ShrinkTextToFit, Flow SetPrevious/Update,
Save HandleInput, CHIDKeyboardPC ctor file-absent. Case P jangan
dicampur simbol A supaya kreditnya tidak ikut naik.

## Tabel per fungsi

Kolom: fungsi (alamat ledger) | kelas | alasan | kebutuhan state + strategi adapter.

### KeyboardControlsScreen (24) — A17/P4/X3

Objek 0x2B0; `items` OSArray +0x20, `selectedItem` +0x40 (SelectScreen),
`m_MappingStructs` +0x48, anchorY +0x58, scrollY +0x5C, rect tab
+0x60/+0x70/+0x80, autoScroll +0x90, adjustmentMode +0x94,
initialTouchID +0x98, help/conflict opacity +0x9C/+0xA0/+0xA4,
conflicts +0xA8, helpTop/Bottom +0xA9/+0x1A9. MappingStruct 0x218:
tag[256]+0, helpTag[256]+0x100, mapping+0x200, negate+0x204,
whitelist OSArray+0x208. Nested selection 0x20: tag+0x8, OnSelect+0x10,
data+0x18.

| Fungsi | Kelas | Alasan | State / strategi |
|---|---|---|---|
| `KeyboardControlsScreen()` C2 0x35C524 | X | Base SelectScreen→MenuScreen ctor men-deref texture DB (`menu_selector` refCount++); lalu FindPlayerPed + Do*Mappings. Tanpa texture DB tidak bisa dipanggil aman. | Tetap reversed. Isi ctor teramati tidak langsung lewat DoOnFoot/DoVehicle (A) di objek seeded. |
| `DoOnFootMappings()` 0x35C634 | A | Murni alokasi+tabel: 24 entry, 4 WhitelistAdd, item per struct; tanpa texture/audio/file. | Seeded 0x2B0, items/mapping kosong; bandingkan numEntries, tag/helpTag/mapping/negate tiap struct, whitelist, item tag+data=0 (OnSelect dinormalisasi nonzero). Varian panggil kedua kali: quirk item lama bocor, hanya count reset. Bersihkan via D2 fixture. |
| `DoVehicleMappings()` 0x35DCBC | A | Sama: 30 entry, 6 WhitelistAdd (termasuk mapping duplikat VEHICLE_STEER_X/LOOK_RIGHT → last-match whitelist teruji). | Sama seperti DoOnFoot; urutan DoVehicle→DoOnFoot untuk quirk reset. |
| `~KeyboardControlsScreen()` D2 0x35FB20 | A | Free whitelist+mapping array, lalu SelectScreen D2 menghapus item. | Populated per sisi (fixture DoOnFoot atau alokasi manual identik); bandingkan pointer/count jadi nol + tidak crash; item heap per sisi. |
| `~KeyboardControlsScreen()` D0 0x35FBC8 | A | D2 + operator delete; pola heap-copy hud_core2. | Heap copy populated, kepemilikan alokasi anak dipindah; stack original di-nol-kan sesudahnya. |
| `Update(float)` 0x35FC78 | P | Fade help/conflict + ManageScrolling + SelectScreen::Update + tab pointer terjangkau; cabang dialog (poll LIB_KeyboardState/PointerGetButton/Wheel, RemapKey, RestoreDefaults) dan BackPressed tak bisa di-seed. | Seeded selectedItem -1/valid, dialog=false, pointerState divariasi, gMobileMenu+lastDevice, dt edge (0/negatif/besar); bandingkan opacity/help string/scroll. Function-static LastSelectedItem di-prime urutan sama. Jangan kredit cabang dialog. |
| `Render(int)` 0x3600F8 | X | SelectScreen::Render + DrawTextDirect/TheText + DrawQuad + CSprite2d::DrawRect + CFont print/render buffer; tanpa early-out. | Tetap reversed. Tab-rect yang ditulis Render hanya teramati lewat render hidup. |
| `OnBack()` 0x360A58 | A | Dua cabang murni state: dialog aktif → tutup dialog; stack≥2 → prev.SetPreviousScreen(top) + RemoveTopScreen(false,false) (= pending=stack[-2], tanpa delete bila pending kosong). | Seed bInputDialogActive per sisi; gMobileMenu stack 0/1/2/3 dengan screen seeded bervtable MenuScreen/FlowScreen, pending=null; bandingkan dialog flag, pending (identitas relatif), field prev. Restore stack global sesudahnya. |
| `GetMenuLeft()` 0x360ABC | A | Konstanta 20. | Objek seeded sembarang; expectF32. Di cpp draft. |
| `LoopSelections()` 0x360AC4 | A | Konstanta false. | Sama. Di cpp draft. |
| `GetScrollY()` 0x360ACC | A | Baca m_fScrollY +0x5C. | Poke scrollY edge/NaN/Inf. Di cpp draft. |
| `GetStartY()` 0x360AD4 | A | Konstanta 120. | Di cpp draft. |
| `GetYSize(int)` 0x360AE0 | A | (GetEndY-GetStartY)/10.5, index diabaikan; dispatch virtual ke getter sendiri. | Vtable per sisi wajib; index divariasi. Di cpp draft. |
| `GetEndY()` 0x360B30 | A | Konstanta 410. | Di cpp draft. |
| `GetScissorRect()` 0x360B3C | A | Rumus murni dari OS_ScreenGetWidth/Height (shared, sama kedua sisi; tak bisa divariasi tapi tak ada cabang). | Bandingkan CRect return eksak; catat ukuran device di hasil. Di cpp draft. |
| `IsScrolling()` 0x360BD8 | A | anchorY=0 → false; selain itu \|pointerY-anchorY\| > GetYSize/2. | Seed anchorY, gMobileMenu pointerCoords[lastDevice].y, lastDevice snapshot/restore; nilai di sekitar ambang. |
| `WhitelistAdd(HIDMapping,HIDMapping)` 0x360C48 | A | Cari last-match kedua mapping, push index dua arah; absen → no-op. | Struct seeded manual (mapping duplikat, absen, a==b); bandingkan whitelist array isi+count+alloc growth. |
| `KeyboardMappingSelection::~` D0 0x360F2C | A | Bare operator delete (4 byte). | Heap 0x20 seeded; pola D0 hud_core2. Di cpp draft. |
| `KeyboardMappingSelection::Render(...)` 0x360F30 | X | DrawTextDirect ×2-3 + TheText + GetMappingFromTag; tanpa early-out. | Tetap reversed; logika conflict di bawahnya teruji via IsConflictedControl A. |
| `KeyboardMappingSelection::HandleInput(SelectScreen*,float)` 0x361234 | P | Gate pointerState!=0 terjangkau; cabang sukses wajib ReportEvent audio + OnSelect. CHID null → Implements false. | Seeded selection dengan OnSelect stub perekam adapter + data; pointerState 0/nonzero, CHID instance null; bandingkan panggilan stub. Naik A hanya bila snapshot AudioEngine terbukti deterministik. |
| `IsConflictedControl(char const*)` 0x361398 | A | Perbandingan pointer string mapping + whitelist; set m_bConflicts. | Fake HID instance (aturan 5) + items/structs paralel: konflik, whitelisted, tag absen, case-insensitive; varian tanpa instance. Bandingkan bool+m_bConflicts. |
| `GetMappingFromTag(char const*)` 0x361498 | A | Lookup tag case-insensitive di struct, delegasi GetMappingString; absen/tanpa instance → string key 100. | Fake HID + TheText nol; bandingkan isi GXT, bukan alamat. |
| `RemapKey(OSKeyboardKey,MouseButtons)` 0x36154C | P | Tanpa instance: hanya tutup dialog + ReportEvent. Dengan instance: ReplaceMapping cascade teramati, tapi diakhiri SaveMappingsToDisk (file) + audio. | Kredit hanya cabang no-instance (dialog flag per sisi). Cabang instance jangan dijalankan tanpa isolasi file KeyboardMappings.cfg + snapshot AudioEngine. |
| `ManageScrolling(float)` 0x361850 | P | Scroll clamp/auto-scroll/pointer state 1/2/3 terjangkau; wheel LIB_PointerGetWheel dan Down/UpPressed tak bisa di-seed (shared platform). | Seed scrollY/selectedItem/mapping count/gMobileMenu pointer; function-static lastMouseCoords di-prime; dt edge. Jangan kredit cabang wheel/keyboard. |

### CWidgetList (14) — A10/P2/X2

Objek 0x12108 (static buffer, bukan stack); ItemData[256] +0xA8
(0x120/entry: name[128]+0, price[128]+0x80, sprite+0x100, uv+0x108,
colour+0x118, border+0x11C), rectClient +0x120A8, rectScissor +0x120B8,
entries +0x120C8, rowHeight +0x120CC, scroll +0x120D0, velocity
+0x120D4, selected +0x120D8, equipped +0x120DC, textScale +0x120E0
(ctor tidak menginisialisasi — quirk), lastPress +0x120E4,
lastTouchY +0x120E8, flag +0x120EC..0x120EF, warna +0x120F0..0x12104.
Base CWidget: rectScreen +0x2C, colour +0x55, enabled +0x59,
touchIndex +0x84.

| Fungsi | Kelas | Alasan | State / strategi |
|---|---|---|---|
| `CWidgetList(...)` C2 0x379390 | A | textureName=nullptr menghindari texture DB; sisanya tabel item/warna/rowHeight dari RsGlobal. Subclass ListText ctor sudah A/B di hud_core2 (beda @0x12105 tercatat di sana — adapter ini yang akan menangkapnya langsung). | seedScreen beberapa ukuran; entries 0/1/3/256+, alphabetize/localize/showNumbers semua kombinasi; pattern-fill dulu supaya textScale tak-terinisialisasi sama; bandingkan objek penuh mask vtable. |
| `Alphebetize(char const**,int)` 0x379930 | A | qsort buffer stack 256×128 + salin balik m_nEntries nama; quirk count tak dicek. | Entries tak urut/duplikat/case; m_nEntries <, =, > numEntries dalam batas aman; bandingkan nama item. Di cpp draft (count sama). |
| `Update()` 0x3799F4 | P | Scroll/selection/touch/wheel-pad terjangkau; LIB_KeyboardPressed(79/80) dan IsCheatMenuOpen (false di reversed) + shoulder cheat tak terjangkau; HID menu up/down butuh fake instance bervtable perekam. | seedWG+seedScreen, touch down/anchor, CPad wheel via GetPad/Pads, selected/scroll/velocity edge; bandingkan objek. Function-static isLastInputJoystick di-prime. |
| `Draw()` 0x37A078 | X | SetScissor render queue + DrawRect/DrawRect4 per baris; tanpa early-out alpha. | Tetap reversed (eksklusi sama seperti ListText Draw di hud_core2). |
| `GetAlphaAtIndex(int)` 0x37A59C | A | Rumus fade baris murni. | Seed rectClient/rectScreen/rowHeight; index negatif/di dalam/di luar; rowHeight 0. Di cpp draft. |
| `OnInitialTouch()` 0x37A60C | A | Pilih baris dari anchor + GetTouchPosition; base OnInitialTouch state touch. | seedWG anchor/cachedPos/touchIndex; anchor di tiap baris/tepi/luar; bandingkan selected+lastTouchY+scrolling. |
| `IsSwipedLeft()` 0x37A728 | A | CWidget swipe state + CoordsAreInsideWidget. | seedWG swiped slot/anchor/cachedPos, rectScreen; bandingkan bool. |
| `IsSwipedRight()` 0x37A788 | A | Sama. | Sama. |
| `GetSelectedEntry(char*)` 0x37A7E8 | A | strcpy nama terpilih / -1. | Selected -1/valid, buffer null/pattern; bandingkan return+buffer. Di cpp draft. |
| `AlphabetizeSort(void const*,void const*)` 0x37A838 | A | Static strcmp, quirk tak pernah 0 (equal → -1). | Pasangan string edge termasuk equal/prefix/kosong. Di cpp draft. |
| `ShrinkTextToFit(float)` 0x37A858 | P | Butuh CFont::GetStringWidth + TheText; font tak termuat → lebar miss/0, cabang shrink+SetScale tak teramati bermakna. | Hanya jalur localize-miss/non-localize dengan TheText/font state nol + snapshot CFont RenderState per sisi; jangan kredit metrik font hidup. |
| `AddItem(char const*,char const*)` 0x37A950 | A | Tulis ItemData di m_nEntries lalu ++; quirk tanpa bounds check. | Entries awal 0/255 (jangan 256: overflow), name/price null → "0"; bandingkan entry+count. Di cpp draft. |
| `IsReleased(CVector2D*)` 0x37AAC4 | A | selected!=-1 && CWidget::IsReleased. | seedWG released slot/coords null+isi; selected -1/valid. |
| `Visualize()` 0x37AAE4 | X | CWidget::Visualize + CSprite2d::DrawRect render queue. | Tetap reversed. |

### FlowScreen (7) — A0/P2/X5

Objek 0x78; isPauseScreen +0x15, presentsTex +0x18, hasBriefs +0x20,
curCharTex +0x28, newCharTex +0x30, charCountdown +0x38, panelFlip
+0x3C, statsStart/briefsEnd +0x40/+0x44, selectedItem +0x48,
curItemOffset +0x4C, selectOnScroll +0x50, items OSArray +0x58
(MenuItem 0x18: tex+0, text+8, selected+0x10), lastMouseCoords +0x68,
totalOffset +0x70, timeClicked +0x74. GainedFocus/IsFlowScreen/
IsPauseScreen/IsFlow/D1/D2/D0 sudah verified (hud_core2 seg 3) — bukan
bagian 65 ini.

| Fungsi | Kelas | Alasan | State / strategi |
|---|---|---|---|
| `FlowScreen(bool,bool)` C2 0x357E34 | X | Base MenuScreen texture DB; cabang non-playing GetTextureRef menu_mainpresents + GetCharTex random deref refCount. Cabang playing pun tetap kena base ctor. | Tetap reversed. Seed gGameState=9 tidak menyelamatkan base ctor. |
| `Render(int)` 0x358794 | X | DrawSprite/DrawTextDirect/DrawFeatheredQuad, maVertices+RwRenderStateSet+Im2D primitive, TheText, CHID help sprite. | Tetap reversed. |
| `SetPreviousScreen(MenuScreen*)` 0x3598C4 | P | Non-flow → no-op; flow → adopsi tex (refCount++) + countdown/panelFlip. Cabang destroy tex lama = RwTextureDestroy(texture hidup) tak terisolasi. | Prev seeded MenuScreen vs FlowScreen, tex baru = buffer fake dengan refCount di offset RwTexture, tex lama null; bandingkan field+refCount. Jangan kredit cabang destroy. |
| `Update(float)` 0x359B0C | P | Pointer carousel/selection/offset terjangkau; Left/Right/BackPressed + CHID accept tak bisa di-seed, countdown habis → GetCharTex texture DB, diakhiri TextureDatabaseRuntime::UpdateStreaming. | Seed items dengan selected stub perekam, gMobileMenu pointerMode/state/coords, stack top opacity, gGameState=9 supaya countdown tak jalan, charCountdown besar; bandingkan selected/offset/stub. UpdateStreaming empty-state BELUM TERBUKTI aman — probing dulu, kalau tak aman turun X. |
| `OnStats()` 0x35A244 | X | `new StatsScreen` → ctor texture DB, lalu PushScreen. | Tetap reversed; PushScreen sendiri sudah verified terpisah. |
| `OnBriefs()` 0x35A2B0 | X | `new BriefScreen` → ctor texture DB, lalu PushScreen. | Sama. |
| `DrawFeatheredQuad(CVector2D*,CRGBA*)` 0x3669E8 | X | Mutasi pos/colours teramati, tapi inti fungsi dua DrawQuad ke render queue (RwRenderState/Im2D). | Tetap reversed; jangan kredit hanya mutasi argumennya. |

### SaveScreen (6) — A3/P1/X2

Objek 0x68, deferredSelection +0x60. Selection 0x20: tag+0x8,
autosave/slotNum di SaveSelection base (slotNum dibaca HandleInput/Save),
ownerScreen +0x18. SaveDone (0x3672B4) bukan baris belum-verified
kelompok ini — tidak dibahas.

| Fungsi | Kelas | Alasan | State / strategi |
|---|---|---|---|
| `~SaveScreen()` D0 0x366F14 | A | SelectScreen D2 langsung (tanpa dtor perantara) + operator delete. | Heap copy seeded items kosong/populated heap selection; deferredSelection fake pointer tidak dihapus (quirk) — bandingkan fake utuh sesudahnya. |
| `SaveScreenSelection::~` D0 0x366F38 | A | Bare operator delete. | Heap 0x20. Di cpp draft. |
| `SaveScreenSelection::HandleInput(SelectScreen*,float)` 0x366F3C | P | Gate terjangkau: CHID tak implement/release + pointerState!=0 → return; slot cloud 6/7 + UseCloudSaves + cloud tak tersedia → return. Sukses = audio + Save()/new YesNoScreen (texture DB). | Seed CHID null, pointerState, lastDevice, slotNum 0..8, UseCloudSaves snapshot; bandingkan tidak-ada-efek. Jangan jalankan cabang sukses. |
| `SaveScreenSelection::ConfirmSave(void*)` 0x3670FC | X | Tail-call Save() pada data — seluruh efeknya Save. | Tetap reversed mengikuti Save. |
| `SaveScreenSelection::Save()` 0x367100 | X | SaveGameStateType=6 lalu C_PcSave::SaveSlot menulis file save; lanjutannya new OkScreen/CloudWaitScreen (texture DB) + PushPending; slot cloud mengabaikan hasil SaveSlot. | Tetap reversed. Tidak ada isolasi file save yang masuk akal di adapter. |
| `SaveScreenSelection::SaveFailed(void*)` 0x367304 | A | Body kosong. | Panggil null + pointer pattern; bandingkan tidak crash/tidak ada efek global snapshot. Di cpp draft. |

### CWidgetRegionTouchLayoutSelection (4) — A0/P0/X4

Objek 0x118; tujuh sprite + selection -1/-1, fadeRate 1024. BuildRects/
OnInitialTouch/IsReleased/Update/Draw(alpha-0)/D0/GetName sudah verified
terpisah — sisa kelompok ini persis ctor + dua helper draw tanpa gate.

| Fungsi | Kelas | Alasan | State / strategi |
|---|---|---|---|
| `CWidgetRegionTouchLayoutSelection(...)` C1 0x386054 | X | Tujuh SetTexture(force=true) nama hardcoded → texture DB. Pre-seed sprite tak bisa: member di-default-construct ctor sebelum body. | Tetap reversed. |
| `CWidgetRegionTouchLayoutSelection(...)` C2 0x386054 | X | Alamat sama dengan C1. | Sama. |
| `DrawClassicButtons()` 0x386900 | X | CSprite2d::Draw ×8 (tiap tombol dua kali), tanpa early-out alpha-0. | Tetap reversed. Geometri ButtonRect/AttackRect hanya teramati lewat draw hidup. |
| `DrawAdaptedButtons()` 0x386B60 | X | CSprite2d::Draw ×5 + back plate, tanpa early-out. | Sama. |

### CHIDKeyboardPC (3) — A1/P2/X0

Objek 0x988 = CHIDKeyboard; m_Mappings OSArray +0x8, sprite +0x18,
numTextQueued +0x20, queuedText[100] +0x24. FindUVsFromMapping bukan
baris belum-verified kelompok ini.

| Fungsi | Kelas | Alasan | State / strategi |
|---|---|---|---|
| `CHIDKeyboardPC(char const*)` C1 0x351620 | P | name=nullptr menghindari sprite texture; base ctor refill m_KeyPairs 98; DoDefaultMappings murni; tapi diakhiri LoadMappingsFromDisk(true) — file IO MyDocuments. | Hanya jalur file-absent: pastikan KeyboardMappings.cfg absen di sandbox APK tes, bandingkan 96 mapping + keypairs + sprite null. File ada/ter-stage = di luar kredit. |
| `CHIDKeyboardPC(char const*)` C2 0x351620 | P | Alamat sama dengan C1. | Sama; panggil C1 dan C2 bergantian seperti pola ctor hud_core2. |
| `DoDefaultMappings()` 0x351660 | A | 96 AddMapping murni alokasi; reset numEntries saja (quirk array lama bocor). | Seeded 0x988 mapping kosong + varian prepopulated; bandingkan numEntries + tiap entry (mask padding +0x9..0xB), fLastReleaseTime=0. Di cpp draft. Bebaskan array sesudahnya. |

### DisplayScreen (2) — A1/P0/X1

Objek 0x60 = CharSelectScreen; delapan AddItem di ctor.

| Fungsi | Kelas | Alasan | State / strategi |
|---|---|---|---|
| `DisplayScreen()` C2 0x363560 | X | CharSelectScreen ctor GetCharTex random → texture DB deref refCount (dua tekstur berbeda), sebelum AddItem apa pun. | Tetap reversed. Urutan item teramati hanya dari source/disasm. |
| `~DisplayScreen()` D0 0x363744 | A | SelectScreen D2 + operator delete; tekstur CharSelect tidak dihancurkan (quirk). | Heap copy seeded items kosong/populated; fake char-tex pointer+refCount dibandingkan utuh sesudah D0. |

### CWidgetButtonSwim (2) — A0/P0/X2

Update/GetName/D0 sudah verified (objek seeded via CWidgetButton,
hud_core2 seg 20) — sisa hanya ctor.

| Fungsi | Kelas | Alasan | State / strategi |
|---|---|---|---|
| `CWidgetButtonSwim(...)` C1 0x3763AC | X | SetFillSprite("hud_swim",0.25,0.8) → SetTexture force=true → texture DB, apa pun nama sprite argumen (termasuk nullptr). | Tetap reversed. |
| `CWidgetButtonSwim(...)` C2 0x3763AC | X | Alamat sama dengan C1. | Sama. |

### CWidgetRegionSteer (2) — A0/P0/X2

Update/Draw/IsTouched/OnInitialTouch/ClampInternalTouchAnchor/GetName/D0
sudah verified terpisah — sisa hanya ctor.

| Fungsi | Kelas | Alasan | State / strategi |
|---|---|---|---|
| `CWidgetRegionSteer(...)` C1 0x383A98 | X | SetTexture(m_SpriteIndicator,"hud_analognub",force=true) → texture DB. | Tetap reversed. |
| `CWidgetRegionSteer(...)` C2 0x383A98 | X | Alamat sama dengan C1. | Sama. |

### CWidgetInfoFrame (1) — A0/P0/X1

Ctor/D0/GetName/Update/Draw(alpha-0)/SetWidgetInfo/AnyObjectEnabled
sudah verified terpisah — sisa hanya RenderRowText.

| Fungsi | Kelas | Alasan | State / strategi |
|---|---|---|---|
| `RenderRowText(CRect,char const*,float)` 0x379060 | X | CFont SetWrapx/SetScale/SetOrientation + PrintString(TheText label) selalu jalan sebelum early-return flag; cabang nilai PrintString+RenderFontBuffer. Tanpa gate alpha. | Tetap reversed. Format nilai ($~1~ MONEY, warna per tipe) hanya teramati lewat font buffer hidup. |

## Draft cpp pendamping

`05-keyboard-widgetlist.cpp` mengimplementasikan subset A yang paling
jelas dan tanpa kebutuhan global berisiko, sebagai draft belum
terdaftar: getter KeyboardControlsScreen (GetMenuLeft, LoopSelections,
GetScrollY, GetStartY, GetYSize, GetEndY, GetScissorRect),
CWidgetList murni (AlphabetizeSort, GetAlphaAtIndex, GetSelectedEntry,
AddItem, Alphebetize), CHIDKeyboardPC::DoDefaultMappings, dan D0 bare
delete ×2 + SaveFailed. Sisanya (fixture populated Do*Mappings,
fake HID, gMobileMenu stack, seedWG touch/swipe, D0 populated,
semua P) ditulis integrator mengikuti tabel di atas — sengaja tidak
ditebak di cpp sebelum probing global shared/per-side di perangkat.

## Yang tetap tidak terverifikasi sesudah proposal ini

22 X tetap `reversed` dengan alasan di tabel; 11 P hanya terverifikasi
sebatas cabang yang disebut. Tidak ada klaim perilaku render, texture
DB, font metrics, audio event, file save/mapping, cloud, atau input
platform hidup dari dokumen ini — semua itu BELUM TERBUKTI sampai ada
adapter/tes perangkat yang benar-benar menjalankannya.
