# HUD/UI kelompok 03 — CMenuSystem, screens, widget sisa (65 fungsi)

Status: **DRAFT proposal adapter device-test**. Belum ada case yang
diintegrasikan, di-build sebagai bagian `libdtrev.so`, atau dijalankan
di perangkat untuk kelompok ini. Klasifikasi di bawah adalah hasil
analisis source reversed + pola adapter yang sudah ada, bukan bukti
A/B. `verified` tetap wajib bukti A/B di perangkat (AGENTS.md repo).

Ruang lingkup persis daftar tugas: baris `ledger/functions-arm64.csv`
dengan `subsystem='HUD/UI'`, `status!='verified'`, class di
{CMenuSystem 29, AudioScreen 11, LoadScreen 7, CWidgetRouletteSpin 5,
CWidgetReplay 4, CWidgetButtonEnterCar 3, CloudWaitScreen 2,
CWidgetRegionDriveHybrid 2, CWidgetThumbCircle 2} = **65 baris**
(TERAMATI dari ledger saat proposal ditulis; semua `reversed`).
Alias C1/C2 yang berbagi alamat dihitung sebagai baris ledger
terpisah, sesuai harness.

Source yang dianalisis: `source/game/HUD/MenuSystem.{h,cpp}`,
`AudioScreen.{h,cpp}`, `LoadScreen.{h,cpp}`,
`WidgetRouletteSpin.{h,cpp}`, `WidgetReplay.{h,cpp}`,
`WidgetButtonEnterCar.{h,cpp}`, `CloudWaitScreen.{h,cpp}`,
`WidgetRegionDriveHybrid.{h,cpp}`, `WidgetThumbCircle.{h,cpp}`,
ditambah header/cpp pendukung yang benar-benar disentuh fungsi-fungsi
itu (`Widget.h/.cpp`, `SelectScreen.h/.cpp`, `MobileMenu.h`,
`CharSelectScreen.cpp`, `HID.h/.cpp`, `Core/Pad.h`, `Core/Timer.cpp`,
`Renderer/Sprite2d.cpp`, `Renderer/TextureDatabaseRuntime.cpp`,
`Audio/AudioEngine.cpp`). Pola adapter: `device-test/README.md`,
`device-test/native/framework.h`, `device-test/native/loader.cpp`,
dan terutama `device-test/native/tests/test_hud_core2.cpp`
(widget/menu seeded), dengan preseden fake-vtable dari
`test_entity.cpp`/`test_events.cpp`/`test_platform_world.cpp`.
Semua 65 simbol `rev_<mangled>` ada di
`device-test/build/defined.txt` build terakhir yang tersedia di repo
(TERAMATI; build itu bisa saja basi terhadap source sekarang —
integrator wajib cek ulang sesudah build).

## Definisi klasifikasi

- **Bisa-A/B** — adapter langsung layak: perilaku utama fungsi
  teramati (return value, buffer objek, atau global per-sisi),
  state masukan bisa di-seed identik di kedua sisi, tanpa render
  queue, audio engine hidup, file/cloud IO, texture DB, atau
  ped/vehicle/camera hidup. Jalur tepi yang sengaja dihindari
  (indeks out-of-bounds yang di original memang korup/crash) tidak
  menurunkan klasifikasi.
- **Parsial** — hanya subset jalur aman yang bisa di-A/B (early-out,
  gated/disabled, no-input, objek seeded, tekstur palsu bernama
  sama). Case yang lulus tetap menaikkan simbol yang diklaim ke
  `verified` menurut konvensi harness yang sudah berjalan (mis.
  `Draw` alpha-0 di `test_hud_core2.cpp`), jadi proposal ini
  mencatat subset-nya secara eksplisit agar cakupan tidak diklaim
  lebih dari yang diuji.
- **Tidak-bisa** — tidak ada jalur bermakna yang aman dan teramati
  secara terisolasi: butuh game/render/audio/cloud/file hidup,
  atau satu-satunya efeknya masuk ke state bersama yang tidak
  teramati, atau destruktif tak terkendali. Tetap `reversed`,
  alasan dicatat (sesuai level bukti "Untested" di
  `device-test/README.md`).

## Ringkasan

| Class | Bisa | Parsial | Tidak | Total |
|---|---:|---:|---:|---:|
| CMenuSystem | 24 | 5 | 0 | 29 |
| AudioScreen | 1 | 4 | 6 | 11 |
| LoadScreen | 3 | 1 | 3 | 7 |
| CWidgetRouletteSpin | 1 | 2 | 2 | 5 |
| CWidgetReplay | 4 | 0 | 0 | 4 |
| CWidgetButtonEnterCar | 0 | 1 | 2 | 3 |
| CloudWaitScreen | 1 | 0 | 1 | 2 |
| CWidgetRegionDriveHybrid | 0 | 0 | 2 | 2 |
| CWidgetThumbCircle | 0 | 0 | 2 | 2 |
| **Total** | **34** | **13** | **18** | **65** |

Pola besarnya: CMenuSystem hampir seluruhnya state machine murni di
atas dua slot menu global — ini kelompok HUD/UI yang paling ramah
A/B. Screen MobileMenu (Audio/Load/Cloud) kebalikannya: ctor-nya
menarik tekstur karakter/radio, audio radio, populate saves, dan
cloud upload, jadi yang bisa hanya destruktor seeded, fungsi
kosong, dan early-out. Widget sisa terbelah persis di garis yang
sudah dipakai `test_hud_core2.cpp`: ctor yang force-load tekstur
bernama hardcoded = tidak-bisa; method di objek seeded = bisa/parsial.

## Pola adapter umum untuk kelompok ini

### State per-sisi vs bersama

Aturan harness (header `test_hud_core2.cpp`): global yang
**didefinisikan** kode reversed ada per-sisi sebagai `rev_<nama>`
di `libdtrev.so` dan wajib di-seed dua-duanya; global yang hanya
**direferensikan** kode reversed tidak terdefinisi di `libdtrev`,
mengikat ke salinan original, dan bersama untuk kedua sisi.

| State | Sifat | Cara seed / catatan |
|---|---|---|
| `MenuNumber[2]`, `CMenuSystem::MenuInUse[2]`, `CurrentMenuInUse`, `num_menus_in_use` | per-sisi (didefinisi `MenuSystem.cpp`) | `pairData` per simbol; nama data persis (plain `MenuNumber` vs mangled) verifikasi `nm` saat integrasi — preseden jebakan `gMobileMenu` plain vs `_Z11gMobileMenu` di kasus radar `test_hud_core2.cpp` |
| `CVehicleModelInfo::ms_vehicleColourTable[128]` | per-sisi (didefinisi `VehicleModelInfo.cpp`), nol sampai game memuat warna mobil | seed tabel sintetis identik 128×RGBA sebelum `FillGridWithCarColours`/`CreateNewMenu` grid |
| `RsGlobal` (width@+8, height@+12) | per-sisi (`Skeleton.cpp`) | seed dua sisi, pola `seedScreen` yang sudah ada |
| `gMobileMenu` (stack@+0x20, pending@+0x30, pointerCoords@+0x90, pointerState@+0xB0, pointerMode@+0x8E, isMapMode@+0x8D, CurrentGameNotResumable@+0x74) | per-sisi, **nama beda per sisi** (original plain, reversed mangled `_Z11gMobileMenu`, TERAMATI dari kasus radar) | resolve dua nama berbeda; jangan `pairData("gMobileMenu")` membabi buta |
| `MobileSettings::settings` (stride 0x28, value@+0x10; MS_DefaultStation=14, MS_ReplayKit=36) | per-sisi | pola yang sudah dipakai `test_hud_core2.cpp` (mis. +0x5B0 untuk ReplayKit) |
| `CTimer::m_UserPause/m_CodePause`, `CHID::m_pInstance[4]/currentInstanceIndex/m_nDeadFrames`, `CPad` via `GetPad(0)`, `CGenericGameStorage::ms_Slots[9]`, `CWidget`/`CTouchInterface` statics | per-sisi | seed dua sisi; `seedWG`/`seedPadGate` yang sudah ada untuk widget |
| `AudioEngine`, `HudColour`, `TheCamera`, `lastDevice`, `isRecording`, `GameToSKip`, `skipFrame` | bersama (INFERENSI: tidak ada definisi di `source/` reversed, hanya `extern` asm-labelled; integrator konfirmasi via `nm` undefined/defined) | seed sekali lewat simbol original; kedua sisi membaca/menulis salinan yang sama — urutan panggil orig→rev harus memperhitungkan mutasi bersama (mis. `isRecording`) |
| `m_fLastAnalogTime` (throttle input menu) | file-local static, tidak bisa di-seed di sisi original (bukan simbol ledger, bukan dynsym — INFERENSI dari `loader.cpp`: fallback alamat hanya untuk mangled ledger) | satu gerakan per case (fork segar = throttle 0); lihat risiko float-epoch di bawah |
| `TheText`, `FrontEndMenuManager` | per-sisi (didefinisi `Text.cpp`/`MenuManager.cpp`) tapi isinya butuh GXT/menu hidup | tidak di-seed; jalur yang menyentuhnya diklasifikasi parsial/tidak |

### Tiga trik yang membuka jalur aman

1. **Objek seeded, bukan ctor.** Preseden `case_menu_select` dan
   spec kind `S`/`1` di `test_hud_core2.cpp`: buffer pattern-filled
   identik, vtable per-sisi dipasang (`_ZTV...` + 0x10), field yang
   dibaca fungsi di-seed, method dipanggil langsung. Perbandingan
   buffer exact dengan mask vtable dan field yang memang tidak
   diinisialisasi (quirk original dipertahankan, jadi mask-nya
   harus disebut, bukan disembunyikan).
2. **Tekstur palsu bernama sama.** `CWidget::SetTexture(sprite,
   name, force)` (TERAMATI `Widget.cpp`): bila `sprite.m_pTexture`
   non-null dan nama di `texture+0x20` sama (strcasecmp) dengan
   `name`, fungsi return tanpa menyentuh texture DB. Adapter bisa
   menanam `RwTexture` palsu (buffer dengan nama di +0x20) sebelum
   memanggil method yang force-load nama hardcoded (`"circle"`,
   `"roulred"`, dst). Pilihan cabang tetap teruji secara tidak
   langsung: kalau sisi reversed memilih nama yang salah, ia akan
   mencoba load sungguhan dan crash/berbeda. Yang **tidak** teruji
   adalah load-nya sendiri. Trik ini tidak bisa dipakai di dalam
   ctor, karena member sprite di-default-construct (null) sebelum
   badan ctor jalan.
3. **Instance CHID palsu.** `CHID::IsPressed*` dispatch virtual
   lewat `m_pInstance[currentInstanceIndex]`; tanpa instance semua
   false (TERAMATI `HID.cpp`). Adapter bisa memasang objek palsu
   dengan vtable buatan adapter (slot per `HID.h`: 0 Implements,
   4 IsPressed, 5 IsReleased, 12 IsPressedPositive,
   13 IsPressedNegative) yang menjawab dari mask script per
   mapping. Preseden fake-vtable ada di adapter entity/events/
   platform. Ini yang membuat navigasi `InputGridMenu` bisa-A/B;
   tanpa trik ini ia turun jadi parsial (accept/no-input saja).

### Batas yang tidak dilanggar proposal ini

- Tidak memanggil jalur render sungguhan (`Draw*` alpha>0,
  `Render` screen, `DrawWindow`/`DrawSprite`/`DrawQuad`/
  `PrintString`/`SetScissor`): menulis render queue/font buffer,
  dikecualikan preseden `test_hud_core2.cpp`.
- Tidak memanggil audio engine yang belum diinisialisasi
  (`ReportFrontendAudioEvent`, `Start/Stop/RetuneRadio`,
  `Menu_ApplyAudioSettings`): preseden komentar sliding di
  `case_menu_select`. Efeknya juga tidak teramati per-sisi karena
  `AudioEngine` bersama.
- Tidak menyentuh file save, cloud, atau cache game; tidak ada
  ped/vehicle/camera/script hidup — hanya jalur no-player
  (`FindPlayerPed(-1)==nullptr` di proses segar, preseden header
  `test_hud_core2.cpp`).
- Indeks quirk out-of-bounds (menu ≥2, kolom ≥4, item ≥12,
  `lastDevice` di luar 0..3, string GXT >9 char yang menimpa field
  sebelah) tidak dieksploitasi kecuali yang tetap di dalam buffer
  seeded dan deterministik; yang korup di original tidak dijadikan
  syarat lulus.

## CMenuSystem (29) — 24 bisa, 5 parsial

State: dua slot `MenuNumber[2]` menunjuk `CSelectableMenu`
(0x418 byte, layout `MenuSystem.h`), `MenuInUse[2]`,
`CurrentMenuInUse`, `num_menus_in_use`. Adapter menanam buffer
menu seeded identik per sisi (pattern + field deterministik) atau
membiarkan `CreateNewMenu` mengalokasi, lalu membandingkan buffer
exact + global skalar. Draft `.cpp` pendamping mengimplementasikan
subset ini.

| Fungsi | Kelas | Alasan / state / strategi |
|---|---|---|
| `Initialise()` 0x520EC4 | Bisa | `SwitchOffMenu(0/1)` + `CurrentMenuInUse=0`. Seed kombinasi slot hidup (buffer heap, karena di-`delete`) / mati; bandingkan global. |
| `SwitchOffMenu(u8)` 0x520FC8 | Bisa | Delete slot, `MenuInUse=0`, `num--` (termasuk underflow 0→255), hitung ulang `CurrentMenuInUse`. Hanya menu 0/1. |
| `CreateNewMenu(u8,char*,float,float,float,u8,u8,u8,u8)` 0x52105C | Bisa | Return id + global + isi alokasi teramati. Mask field yang tidak disentuh tiap type (quirk uninitialised): standard mask `CarColsNum`+array nomor+pad; grid mask `Item`/header/nomor/orientasi; type lain hanya byte `type`+global. Seed tabel warna kendaraan untuk grid; `num_menus_in_use` hanya 0/1 (slot ketiga OOB di original); header nullptr aman; clamp kolom 4/8 teruji. Catatan: `ActivateItems` internal membaca `Item[0][0]` sebelum di-nol-kan, tapi hasil `CurrentSelectedItem=0` deterministik di kedua cabang (analisis di draft). |
| `ActivateItems(u8, u8×12)` 0x5213A0 | Bisa | `ItemActive[12]` + `FixSelectedItem` (advance/wrap). Seed `TotalItems`, pola item kosong/isi, `CurrentSelectedItem` -1..12 (tetap di dalam buffer). |
| `FillGridWithCarColours(u8)` 0x5214DC | Bisa | Murni membaca `ms_vehicleColourTable` (di-seed sintetis, termasuk duplikat dan warna berdekatan untuk quirk scan inklusif) dan menulis `CarColsNum[64]`. Terminasi terjamin: accept paksa saat `int8(colour+1)<0`. |
| `Process(i8)` 0x521678 | Parsial | Logika pilih slot/dim hanya teramati lewat `Display`/`Input`. Subset aman: tidak ada menu in-use (no-op), menu standard kosong (border=0, 0 kolom, 0 item → hanya tulis font state), `InputEnabled` on/off. Display/input sungguhan di luar subset. |
| `Display(u8,u8)` 0x521870 | Parsial | Dispatch type 0/1/lain. Type lain no-op; standard kosong dan grid 0-kolom seperti di atas. Menggambar menu isi = render, tidak diuji. |
| `Input(u8)` 0x52189C | Bisa | Dispatch teramati lewat perubahan seleksi grid (fake CHID) dan jalur standard parsial di bawah; type lain no-op. |
| `CheckForAccept(u8)` 0x5218C8 | Bisa | `MenuInUse` 0/1 × `CurrentOptionInUse` termasuk -99; slot mati return -99 tanpa deref. |
| `CheckForSelected(u8)` 0x5218F8 | Bisa | Sama untuk `CurrentSelectedItem`. |
| `InputStandardMenu(u8)` 0x521928 | Parsial | Aman: repair `CurrentMenuInUse`, accept via pad cross saat paused (tanpa audio event, tanpa `LIB_KeyboardPressed` karena cross short-circuit), clear stale option, `TotalItems<2` early-out, no-input dengan CHID null. **Tidak** aman: navigasi up/down selalu `ReportFrontendAudioEvent(3)` ke audio engine belum init, dan accept/triangle saat tidak paused juga event audio. Seed `CPad` New/Old (Cross@0x20/0x50, Triangle@0x1E/0x4E), `CTimer` pause per-sisi. |
| `InputGridMenu(u8)` 0x521CC8 | Bisa* | *Dengan fake CHID (trik 3): accept, stale-clear, throttle, dan empat arah (analog `PED_MOVE_X/Y`=30/31 + DPad `MENU_*`=60..63 bila `UseDPad`) semua teramati di `CurrentSelectedItem`/`CurrentOptionInUse`, tanpa audio event. Satu arah per case karena throttle file-local. Tanpa fake CHID turun parsial. |
| `DisplayStandardMenu(u8,u8)` 0x521EEC | Parsial | Hanya menu kosong border=0/0 kolom/0 item: tulis `CFont` state (style/scale/shadow/orientation) sesudah baca `RsGlobal` per-sisi. Header/item sungguhan butuh `TheText.Get`+`InsertNumberInString`+`PrintString`+`DrawWindow` (render). |
| `DisplayGridMenu(u8,u8)` 0x5226B0 | Parsial | Hanya 0 kolom + border=0 (loop tidak jalan). Border/kolom sungguhan = `DrawWindow`/`CSprite2d::DrawRect` render queue. |
| `ActivateOneItem(u8,u8,u8)` 0x52291C | Bisa | Tulis `ItemActive[item]` + `FixSelectedItem`; item 0..11. |
| `HighlightOneItem(u8,u8,u8)` 0x5229F0 | Bisa | Tulis highlight + quirk paksa `ItemActive=1`. |
| `SetColumnHeader(u8,u8,char*)` 0x522A24 | Bisa | `strcpy` ke field 10 byte; header nullptr dan ≤9 char. |
| `SetDPadInput(u8,u8)` 0x522A58 | Bisa | Tulis byte `UseDPad`, termasuk 255. |
| `GetMenuPosition(u8,float*,float*)` 0x522A70 | Bisa | Out-param exact. |
| `InsertOneMenuItem(u8,u8,u8,char*)` 0x522A9C | Bisa | Tulis item, nomor -1/-1, `RecountItems` (termasuk gap row dan nullptr). |
| `InsertOneMenuItemWithNumber(u8,u8,u8,char*,i32,i32)` 0x522B6C | Bisa | Sama + dua nomor verbatim. |
| `InsertMenu(u8,u8,char*,char*×12)` 0x522C48 | Bisa | Header + 12 item + nomor -1; recount hanya kolom 0 (quirk) teruji dengan membandingkan kolom 0 vs 1. |
| `SetColumnWidth(u8,u8,u16)` 0x52300C | Bisa | `ColumnSize=float(width)`, 0 dan 65535. |
| `SetColumnOrientation(u8,u8,u8)` 0x523034 | Bisa | Tulis byte orientasi. |
| `SetHeaderOrientation(u8,u8,u8)` 0x523054 | Bisa | Cast uint8→int8, nilai >127 wrap. |
| `SetActiveMenuItem(u8,i8)` 0x523074 | Bisa | Tulis `CurrentSelectedItem`, termasuk -99. |
| `GetCarColourFromGrid(u8,u8)` 0x52308C | Bisa | Baca `CarColsNum[index]`, index 0..63. |
| `FindCarColourFromGrid(u8,u8)` 0x5230A8 | Bisa | Scan 64, duplikat ambil pertama, tidak ketemu return quirk 0. |
| `IsCarColourInGrid(u8,u8)` 0x5230DC | Bisa | Scan 64 boolean. |

## AudioScreen (11) — 1 bisa, 4 parsial, 6 tidak

Layout: `AudioScreen` 0x60 (`CharSelectScreen` 0x60, tanpa member
sendiri), `RadioSelection` 0x98 (`SettingSelection` 0x28 +
`radioTex[12]`@0x28 + `ul`@0x88 + `lr`@0x90). Objek seeded dengan
vtable per-sisi; `MobileSettings::settings` dan `gMobileMenu`
di-seed per-sisi, `lastDevice` bersama.

| Fungsi | Kelas | Alasan / state / strategi |
|---|---|---|
| `AudioScreen()` C2 0x363768 | Tidak | `CharSelectScreen` ctor menarik 2 tekstur `menu_char%d` dari texture DB (`refCount++` deref) + `rand()`, 7× `AddItem` heap, `RadioSelection` ctor tekstur, lalu start/service/stop/retune radio di audio engine belum init bila station ≤12. Tidak ada subset yang memanggil ctor ini dengan aman. |
| `RadioSelection()` C2 0x36396C | Tidak | Register database `"txd"` + 11× `GetTexture("radio_*")` + `refCount++`. Texture DB tidak reproducible terisolasi (preseden header `test_hud_core2.cpp`). |
| `OnRestoreDefaults(SelectScreen*,i32)` 0x363AF8 | Tidak | Bagian base (`SelectScreen::OnRestoreDefaults`, items kosong) sebenarnya seedable dan sudah ada presedennya, tapi fungsi ini lalu `Menu_ApplyAudioSettings()` + `RetuneRadio()` ke audio engine/hardware belum init. |
| `~AudioScreen()` D0 0x363B24 | Bisa | Objek heap seeded 0x60, items kosong, `arrowTex=nullptr`: rantai `SelectScreen`/`MenuScreen` dtor + `operator delete` teramati sebagai no-crash + snapshot sebelum. Preseden D0 seeded kosong (`SelectScreen`/`FlowScreen`). Jalur delete items berisi hanya no-crash, tidak dibandingkan isinya. |
| `Update(float)` 0x363B48 | Parsial | Tail-call `CharSelectScreen::Update`. Subset: `charCountdown` besar positif + dt kecil (tidak reload tekstur), `hasBack=0`, items kosong → countdown dan opacity teramati. Cabang countdown habis = destroy/get tekstur karakter + `rand()`; navigasi/pointer `SelectScreen::Update` juga di luar subset. dt NaN/negatif besar memicu cabang reload — dihindari. |
| `Render(i32)` 0x363B4C | Tidak | Tail-call `CharSelectScreen::Render`: selalu menggambar sprite karakter (tidak ada countdown yang membuat alpha cur dan fade dua-duanya nol — analisis source), lalu `SelectScreen::Render` teks/scissor/font buffer. Render murni. |
| `OnBack()` 0x363B50 | Tidak | Manipulasi stack `gMobileMenu` sebenarnya seedable, tapi sesudahnya `RemoveTopScreen` + `StopRadio` + event 35 + `Menu_ApplyAudioSettings` ke audio belum init. |
| `RadioSelection::~RadioSelection()` D2 0x363BD8 | Parsial | Hanya `radioTex[12]` semuanya nullptr (destroy no-op, objek tak berubah). Perilaku utama — destroy 11 tekstur sungguhan — tidak teruji; tekstur palsu tidak aman di-`RwTextureDestroy`. |
| `RadioSelection::~RadioSelection()` D0 0x363CC4 | Parsial | D2 di atas + `operator delete` pada heap seeded null-texture. Sama batasnya. |
| `RadioSelection::Render(SelectScreen*,CVector2D,CVector2D,float)` 0x363CE8 | Tidak | Hitung `ul/lr` teramati, tapi selalu 11× `DrawSprite` (deref `tex->raster`) + `DrawQuad` gradient/border ke render queue; tidak ada early-out. `ul/lr` saja tidak bisa dicapai tanpa draw. |
| `RadioSelection::HandleInput(SelectScreen*,float)` 0x364664 | Parsial | Aman: pointer di luar rect `ul/lr`, station 12 (off), station sama dengan current — semua return tanpa mutasi; delegasi `pointerState!=0` ke `SettingSelection::HandleInput` hanya dengan seed jinak (entry type slider, CHID null, `pointerMode=0`, `curMoveReq` di (-1,1), dt kecil → `changed=false`, `sliding` dibersihkan). **Tidak** aman: pilih station valid menulis `settings[14].value` lalu `RetuneRadio` audio belum init. Seed `gMobileMenu.pointerCoords/pointerState` per-sisi + `lastDevice` bersama 0..3. |

## LoadScreen (7) — 3 bisa, 1 parsial, 3 tidak

Layout: `LoadScreen` 0x60 (`SaveSelectScreen`→`CharSelectScreen`),
`LoadScreenSelection` 0x18 (`slotNum`@0x10, `autosave`@0x14,
`shouldConfirm`@0x15). State: `gMobileMenu` per-sisi,
`CGenericGameStorage::ms_Slots[9]` per-sisi, `lastDevice`/
`GameToSKip`/`skipFrame` bersama.

| Fungsi | Kelas | Alasan / state / strategi |
|---|---|---|
| `LoadScreen(bool)` C2 0x366140 | Tidak | `SaveSelectScreen` inline: ctor karakter bertekstur + `Menu_PopulateSaves(false)` (scan file save) + `AddItem` per slot menurut `GameToSKip`. File IO + tekstur. |
| `~LoadScreen()` D0 0x36624C | Bisa | Heap seeded kosong seperti `AudioScreen` D0. |
| `LoadScreenSelection::~LoadScreenSelection()` D0 0x3662A4 | Bisa | Original bare `operator delete`; reversed menjalankan dtor base kosong lalu delete. Heap seeded 0x18, snapshot sebelum, no-crash dua sisi. |
| `LoadScreenSelection::HandleInput(SelectScreen*,float)` 0x3664F4 | Parsial | Hanya early-out: (a) CHID tidak implements/released mapping 64 (instance null) dan `pointerState[lastDevice]!=0` → return; (b) fake CHID implements+released tapi `ms_Slots[slotNum]!=0` → return sebelum audio event. Jalur utama = `NeedsAmazonDownload` + audio event + push `YesNoScreen` (ctor karakter/`CachePlayerControls`) atau `Load()`. `slotNum` dijaga 0..8 (`ms_Slots` hanya 9; quirk `GameToSKip` negatif tidak dieksploitasi). |
| `LoadScreenSelection::ConfirmLoad(void*)` 0x366694 | Tidak | Tail-call `Load()` pada pointer data; tidak ada subset aman (nullptr crash, slot valid/gagal sama-sama masuk file load atau push `OkScreen` bertekstur). |
| `LoadScreenSelection::Load()` 0x366698 | Tidak | `Menu_LoadSlot` file IO, `gMobileMenu.Unload()`, pop+delete seluruh stack, `Menu_SwitchOffToGame`, atau push `OkScreen`. Butuh game/save hidup. |
| `LoadScreenSelection::LoadFailed(void*)` 0x36680C | Bisa | Badan kosong (TERAMATI source). Panggil dengan nullptr dan pointer seeded; bandingkan snapshot objek/global tidak berubah. Lemah tapi nyata — ini memang seluruh perilakunya. |

## CWidgetRouletteSpin (5) — 1 bisa, 2 parsial, 2 tidak

Layout 0xB8: `m_SpriteBallColor`@0xA8, `m_nBallNumber`@0xB0.
Objek seeded via `CWidget` C2 nullptr + tail di-seed, pola spec
kind `1` yang sudah ada; `seedWG` + `seedScreen` + elapsed.

| Fungsi | Kelas | Alasan / state / strategi |
|---|---|---|
| `CWidgetRouletteSpin()` C1 0x3874F8 | Tidak | Base aman (nullptr, pos {0,0,10,10}, flags 20), tapi badan ctor `SetTexture(m_SpriteBallColor,"roulred",force=true)` load texture DB. Trik tekstur palsu tidak bisa ditanam sebelum member di-default-construct. |
| `CWidgetRouletteSpin()` C2 0x3874F8 | Tidak | Alias alamat sama, alasan sama. |
| `Update()` 0x387574 | Bisa | `CWidget::Update` + `ManageAlpha` di objek seeded; variasi enabled/alpha/elapsed/touch-index, bandingkan buffer 0xB8 (mask vtable). Sama kelasnya dengan `CWidgetThumbCircle::Update` yang sudah diklaim di `test_hud_core2.cpp`. |
| `Draw()` 0x387598 | Parsial | Hanya alpha=0 early-out (byte alpha di `m_Color`@0x55+3). Alpha>0 = sprite + font render. Preseden Draw alpha-0. |
| `SetWidgetValue2(float,float)` 0x3876DC | Parsial | `a` selain 1/2/3 (termasuk NaN): hanya `m_nBallNumber=(int32)b` teramati penuh. `a`=1/2/3: tanam tekstur palsu bernama `roulbla`/`roulred`/`roulgre` sesuai trial (trik 2) sehingga `SetTexture` early-return; pilihan cabang teruji tidak langsung, load-nya tidak. `b` dijaga dalam rentang int32 (cast float besar/NaN adalah UB di C++ walau arm64 saturasi — jangan jadikan syarat). |

## CWidgetReplay (4) — 4 bisa

Layout 0xC0: `mSpriteCrossHairs`@0xA8, lima bool@0xB0..0xB4,
`startRecordTime`@0xB8 (tidak diinisialisasi ctor, quirk).
State: `MobileSettings::settings[36]` (ReplayKit) per-sisi,
`CTimer` pause per-sisi, `isRecording` bersama.

Catatan koreksi preseden: `test_hud_core2.cpp` men-seed Replay
(kind `1`, ctor dikecualikan dengan komentar force-load tekstur).
Analisis source menunjukkan ctor-nya sendiri **tidak** force-load:
base dipanggil dengan nama dari argumen, jadi argumen nullptr aman,
dan tidak ada `SetTexture` hardcoded di badan ctor. Karena itu
ctor di bawah diklasifikasi bisa — integrator tetap wajib
membuktikan di run pertama (fork-per-case mencatat crash jujur
bila analisis ini salah).

| Fungsi | Kelas | Alasan / state / strategi |
|---|---|---|
| `CWidgetReplay(const char*,WidgetPosition const&)` C1 0x3871E8 | Bisa | Argumen nama nullptr: base flags 0x402/mapping REPLAY(108), warna merah alpha 0, `m_fExtraPaddingScale=4`, lima bool false. Bandingkan 0xC0 mask vtable + `startRecordTime` (uninitialised). Variasi `WidgetPosition`. |
| `CWidgetReplay(const char*,WidgetPosition const&)` C2 0x3871E8 | Bisa | Alias alamat sama, strategi sama (trial bergantian C1/C2). |
| `Update()` 0x387270 | Bisa | Semua cabang teramati: base+`ManageAlpha`; paused+`waitingForSave` → `EndUserPause` (tulis `m_UserPause=false` per-sisi) + flag bersih; ReplayKit on + `displayingRecordingTexture` → `SetTexture(m_Sprite,"circle",force)` diganti tekstur palsu `"circle"` (trik 2), dua flag recording bersih. Yang tidak teruji hanya load teksturnya. |
| `ForceStopRecording()` 0x387300 | Bisa | `SetTexture("circle",force)` via tekstur palsu, `isRecording=false` (bersama: seed true sebelum tiap sisi, baca sesudah tiap sisi), `screenRecordingTouched=false`, dan quirk `displayingRecordingTexture`/`waitingForSave` **tidak** dibersihkan teramati di buffer. |

## CWidgetButtonEnterCar (3) — 0 bisa, 1 parsial, 2 tidak

Layout 0xE0: `m_fRadians`@0xC4, `m_RectDot`@0xC8,
`m_SpriteIndicator`@0xD8. Adapter yang sudah ada men-seed kelas
ini kind `S` dan mengklaim D0/GetName/Draw; tiga fungsi di bawah
yang tersisa.

| Fungsi | Kelas | Alasan / state / strategi |
|---|---|---|
| `CWidgetButtonEnterCar(const char*,WidgetPosition const&)` C1 0x375734 | Tidak | `SetTexture(m_SpriteIndicator,"hud_arrow",force=true)` lalu `SetEnterCarVehicleType(0,0,false,zero,-1)` yang membuka texture DB. Dua load hardcoded di dalam ctor. |
| `CWidgetButtonEnterCar(const char*,WidgetPosition const&)` C2 0x375734 | Tidak | Alias alamat sama, alasan sama. |
| `SetEnterCarVehicleType(i32,i32,bool,CVector const&,i32)` 0x3757D8 | Parsial | Prasyarat probe: `LoadTextureDB`/`UnloadTextureDB` tanpa DB terdaftar dianalisis inert (`GetDatabase("mobile")` return nullptr saat `loaded` kosong; `Register/Unregister(nullptr)` hanya operasi list OSArray — TERAMATI source `TextureDatabaseRuntime.cpp`, tapi belum terbukti di harness; case pertama harus terpisah dan crash-nya dicatat jujur). Bila probe lulus, subset teramati di objek seeded kind `S`: `m_RectDot` di-nol-kan, pilihan ikon per `vehicleType` -1..11 dan model 539 via tekstur palsu bernama ikon yang diharapkan di `m_Sprite`, `m_fRadians` tak berubah karena no-player membuat hitung panah dilewati. Di luar subset: override hydraulic (dua `SetTexture` berurutan, nama palsu tidak bisa cocok dua-duanya), cabang jetpack/boat-vehicle, dan matematika panah (`atan2`, rect dot) yang butuh ped+camera hidup. Bila probe DB crash, fungsi ini turun tidak-bisa. |

## CloudWaitScreen (2) — 1 bisa, 1 tidak

Layout 0x80: `ConfirmationScreen` 0x68 + `doneFunc`@0x68 +
`doneData`@0x70 + `startTime` double@0x78.

| Fungsi | Kelas | Alasan / state / strategi |
|---|---|---|
| `~CloudWaitScreen()` D0 0x367308 | Bisa | Heap seeded kosong 0x80 (items kosong, `arrowTex=nullptr`, subtitle menunjuk string statis): rantai dtor + delete, preseden D0 seeded. |
| `Render(i32)` 0x36732C | Tidak | `CharSelectScreen::Render` menggambar, `DrawTextDirect` dengan `TheText.Get(subtitle)`, lalu `GetCloudUploadResult()` — import eksternal cloud yang hasilnya tidak terkontrol terisolasi — dan cabang selesai/timeout 20 detik mem-pop screen ini dan push `OkScreen` (ctor karakter). Tidak ada early-out sebelum draw. |

## CWidgetRegionDriveHybrid (2) — 0 bisa, 0 parsial, 2 tidak

| Fungsi | Kelas | Alasan / state / strategi |
|---|---|---|
| `CWidgetRegionDriveHybrid(const char*,WidgetPosition const&)` C1 0x380754 | Tidak | Base `CWidgetRegion` nullptr aman, tapi badan ctor dua force-load: `"CornerGradient"` dan `"accelerate_solo"`. Adapter yang ada sudah men-seed kelas ini kind `S` dan mengklaim D0/GetName/Update/Draw/IsTouched/D2; ctor memang yang tersisa. |
| `CWidgetRegionDriveHybrid(const char*,WidgetPosition const&)` C2 0x380754 | Tidak | Alias alamat sama, alasan sama. |

## CWidgetThumbCircle (2) — 0 bisa, 0 parsial, 2 tidak

| Fungsi | Kelas | Alasan / state / strategi |
|---|---|---|
| `CWidgetThumbCircle(const char*,WidgetPosition const&)` C1 0x388C9C | Tidak | Force-load `"hud_analognub"` di badan ctor (komentar eksplisit di spec `test_hud_core2.cpp`). Sisa perilakunya (origin/power/rate) sudah teruji lewat Update/Get/Set/OnInitialTouch di objek seeded, tapi ctor-nya sendiri tidak bisa dipanggil terisolasi. |
| `CWidgetThumbCircle(const char*,WidgetPosition const&)` C2 0x388C9C | Tidak | Alias alamat sama, alasan sama. |

## Rencana case untuk integrasi

Urutan disarankan, semua split per-entry/per-skenario mengikuti
pelajaran wave sebelumnya (satu crash tidak memblokir simbol lain;
case timeout 25 detik per `loader.cpp`):

1. `hudui03/menu_state_ops` — 18 simbol bisa CMenuSystem
   (draft .cpp case 1).
2. `hudui03/menu_create_switch` — Initialise/SwitchOff/Create/
   FillGrid (draft case 2).
3. `hudui03/menu_input_grid_{up,down,left,right,accept}` —
   InputGridMenu + Input, satu arah per case (draft case 3).
4. `hudui03/menu_standard_partial` — Process/Display/
   InputStandard/DisplayStandard/DisplayGrid subset parsial
   (draft case 4). Klaim simbolnya jujur parsial sesuai tabel.
5. `hudui03/screen_dtors_seeded` — AudioScreen D0, LoadScreen D0,
   LoadScreenSelection D0, CloudWaitScreen D0, LoadFailed;
   pisahkan RadioSelection D2/D0 parsial ke case sendiri.
6. `hudui03/audio_update_partial`, `hudui03/radio_handle_input_partial`,
   `hudui03/load_handle_input_partial` — subset early-out/delegasi
   jinak di atas, masing-masing case sendiri karena state
   `gMobileMenu`/`settings` berbeda.
7. `hudui03/roulette_seeded` — Update bisa; Draw alpha-0 dan
   SetWidgetValue2 parsial dalam case terpisah agar kegagalan
   trik tekstur palsu tidak menyeret Update.
8. `hudui03/replay_ctor_update` — C1/C2 (trial bergantian),
   Update semua cabang, ForceStopRecording. Run pertama adalah
   pembuktian koreksi ctor di atas.
9. `hudui03/entercar_db_probe` lalu
   `hudui03/entercar_vehicle_type_partial` — probe
   Load/UnloadTextureDB tanpa klaim simbol dulu; hanya lanjut
   bila inert terbukti.

Yang tidak dibuatkan case: 18 fungsi tidak-bisa. Alasannya di
tabel per class; status tetap `reversed`.

## Draft .cpp pendamping

`03-cmenusystem-screens.cpp` di direktori yang sama adalah draft
adapter untuk subset CMenuSystem yang jelas (case 1–4 di atas,
24 bisa + 5 parsial CMenuSystem). Isinya: helper seed/compare
buffer menu exact bermask, resolusi global per-sisi dengan fallback
ejaan nama data, fake CHID bervtable adapter, seed pad/timer, dan
`DT_TEST` dengan daftar simbol persis yang dipanggil. File ini
**belum** dipindah ke `device-test/native/tests/`, belum masuk
`cases.inc`, dan belum dijalankan di perangkat; yang sudah
dilakukan hanya cek sintaks host (`g++ -fsyntax-only`) dan clang
NDK arm64 (`aarch64-linux-android26-clang++ -fsyntax-only`) —
keduanya bersih saat proposal ditulis. Itu bukan bukti A/B.

Screen/widget parsial dan bisa di luar CMenuSystem sengaja tidak
dibuatkan draft .cpp: strategi seed-nya mengikuti pola
`case_menu_select`/`case_widget_misc` yang sudah ada dan lebih
aman ditulis integrator bersamaan dengan run pertamanya, terutama
probe texture DB EnterCar dan pembuktian ctor Replay.

## Risiko dan hal BELUM TERBUKTI

- **Throttle input menu dan float epoch.** `OS_TimeAccurate()`
  adalah detik epoch (TERAMATI `L42AndMisc.cpp`), sedangkan
  `m_fLastAnalogTime` float: truncasinya bergranularitas ~128
  detik di nilai epoch sekarang, jadi sesudah gerakan pertama
  throttle bisa tertutup sampai puluhan detik atau selalu terbuka,
  tergantung pembulatan wall-clock. Kedua sisi menghitung nilai
  yang sama dalam mikrodetik yang sama, jadi perbandingan A/B
  tetap sah, tapi cakupan arah hanya terjamin pada gerakan
  pertama tiap fork — karena itu satu arah per case. Flake batas
  (dua panggilan mengapit batas 128 detik) mungkin secara teori;
  bila muncul, pisahkan trial dispatch dari trial arah.
- **`LIB_KeyboardPressed`** hanya dipanggil `AcceptPressed` saat
  paused dan pad cross tidak ditekan. Draft menghindarinya
  (cross ditekan, atau tidak paused). Jalur keyboard sungguhan
  tidak teruji dan bergantung state eksternal bersama.
- **Nama simbol data** plain vs mangled (`MenuNumber`,
  `gMobileMenu`) dan sifat bersama `AudioEngine`/`lastDevice`/
  `isRecording`/`GameToSKip`/`skipFrame` adalah INFERENSI dari
  source + preseden adapter; konfirmasi `nm` pada build integrasi
  sebelum menyimpulkan seed benar. Seed yang salah alamat akan
  tampak sebagai diff/crash case pertama, bukan lulus palsu,
  selama perbandingan buffer/global tetap exact.
- **Probe texture DB EnterCar** dan **ctor Replay** adalah dua
  koreksi terhadap preseden pengecualian yang ada; keduanya
  BELUM TERBUKTI sampai run perangkat pertama. Fork-per-case
  membuat kegagalannya tercatat per case tanpa merusak run.
- **Field uninitialised** (`CreateNewMenu` per type,
  `startRecordTime` Replay, `ul/lr` RadioSelection sebelum Render)
  di-mask/dihindari secara eksplisit. Membandingkan byte itu apa
  adanya akan menghasilkan diff heap-garbage, bukan bukti bug.
- **`rand()`** di ctor/update karakter screen membuat jalur
  reload tekstur tidak deterministik selain butuh tekstur; tidak
  ada case yang bergantung padanya.
- Angka klasifikasi mengasumsikan trik fake CHID dan tekstur
  palsu diterima integrator. Tanpa fake CHID: InputGridMenu dan
  Input turun parsial (bisa 32, parsial 15). Tanpa tekstur palsu:
  Replay Update/ForceStopRecording dan Roulette SetWidgetValue2
  turun parsial dan EnterCar parsial gugur jadi tidak
  (bisa 32, parsial 14, tidak 19 bila hanya trik ini yang ditolak).
