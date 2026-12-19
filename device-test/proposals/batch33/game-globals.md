# Batch33 host — duplikat global game: gHCM/gIdleCam + overlay revstor

HEAD `58cd5be`, verified 12.710/18.265, ADB offline. READ-ONLY:
tidak ada source diubah, tidak ada commit. Slice: `gHCM`,
`gIdleCam`, `renderQueue`, `gpShadowCarTex`,
`CAutomobile::m_sAllTaxiLights`, `CSpecialFX::bSnapShotActive`
(6 simbol, masing-masing tepat 2 definisi strong — TERAMATI
`nm -g --defined-only -S build-host/libgtarev.a`).

Metode: urutan `CMakeLists.txt` (daftar `gtarev` mulai baris 10),
urutan anggota arsip host (`ar t build-host/libgtarev.a`),
`nm -S`/`readelf -sW` per objek, grep konsumen di `source/`.
Arsip host dibangun 2026-12-19 03:19 UTC; commit HEAD `58cd5be`
(batch32, dedupe 4 fungsi) sesudahnya hanya menyentuh
ScriptFree/TimerFree/Timer.cpp-fungsi-lain — keenam definisi
slice ini identik di source HEAD (TERAMATI `git show --stat`
+ grep baris definisi). Urutan arsip build-android mengikuti
urutan CMakeLists yang sama (INFERENSI, sama seperti audit
batch30; tidak dibangun ulang di sini).

## Aturan "yang menang" — dua rezim link

- **libdtrev (device)**: `--whole-archive` +
  `--allow-multiple-definition` (`device-test/build_apk.sh:94-96`)
  → definisi pertama menurut urutan arsip menang, deterministik.
- **Host test**: `gtarev` arsip statik biasa +
  `--allow-multiple-definition` (`CMakeLists.txt:1362`, komentar
  1355-1361 "First definition wins") → yang menang adalah
  definisi dari anggota arsip pertama yang *tertarik* (pulled)
  ke link itu; bila hanya satu sisi tertarik, sisi itulah
  definisinya, apa pun urutan arsipnya (TERAMATI mekanismenya
  dari komentar CMake + sifat arsip statik).

Konsekuensi dedupe untuk host: sesudah patch, referensi yang
sebelumnya dipenuhi salinan lokal bisa menarik TU pemilik
kanonis ke link test yang sebelumnya tidak memuatnya. Efek
samping per simbol dicatat di bawah; semuanya INFERENSI jinak
tetapi wajib dibuktikan ctest integrator.

## Ringkasan per simbol

| Simbol | Definisi A (CMake / arsip) | Definisi B (CMake / arsip) | Menang whole-archive | Hapus |
|---|---|---|---|---|
| `gHCM` 0x9C | `HeliCamSettings.cpp:11` typed `CHeliCamSettings`, ctor `SetDefault()` (397 / 387) | `Cam.cpp:110` `uint8[0x9C]` (1240 / 1230) | typed + ctor | Cam.cpp:110 |
| `gIdleCam` 0xA8 | `IdleCam.cpp:84` typed `CIdleCam`, ctor `Init()` (1096 / 1086) | `Cam.cpp:108` `uint8[0xA8]` (1240 / 1230) | typed + ctor | Cam.cpp:108 → `extern` |
| `renderQueue` 8 B | `InitOverlay.cpp:6751` revstor_318 `unsigned char[8]`, alignas(16) (158 / 148) | `RenderQueue.cpp:158` `RenderQueue*` (893 / 883) | **overlay** | InitOverlay:6750-6751 |
| `gpShadowCarTex` 8 B | `InitOverlay.cpp:6671` revstor_280 `unsigned char[8]`, alignas(16) (158 / 148) | `Shadows.cpp:44` `RwTexture*` (1193 / 1183) | **overlay** | InitOverlay:6670-6671 |
| `_ZN11CAutomobile16m_sAllTaxiLightsE` 1 B | `InitOverlay.cpp:998` revstor_126 `unsigned char[1]`, alignas(16) (158 / 148) | `Automobile.cpp:954` `uint8 CAutomobile::m_sAllTaxiLights` (1235 / 1225) | **overlay** | InitOverlay:997-998 |
| `_ZN10CSpecialFX15bSnapShotActiveE` 1 B | `SpecialFX.cpp:204` `bool = false` (546 / 536) | `Timer.cpp:34` `uint8 = 0` (1280 / 1270) | bool (SpecialFX) | Timer.cpp:34 |

Ukuran kedua sisi sama persis untuk keenamnya (TERAMATI
`nm -S` per objek: 0x9C, 0xA8, 8, 8, 1, 1). Koreksi
pengelompokan tugas: `bSnapShotActive` **bukan** overlay —
tidak ada revstor untuknya di InitOverlay.cpp (TERAMATI grep);
pasangannya placeholder `CSpecialFX` di `Timer.h:45-48`.

## 1. `gHCM` / `gIdleCam` — typed ber-ctor sudah menang; byte array kalah

- Yang menang whole-archive definisi typed, dan ctor-nya benar
  jalan: `HeliCamSettings.cpp.o` dan `IdleCam.cpp.o` sama-sama
  punya `.init_array` (TERAMATI `readelf -SW`); `Cam.cpp.o`
  tidak punya init untuk kedua array byte ini (BSS nol).
  Menghapus salinan Cam karena itu tidak bisa menghilangkan
  ctor/init apa pun — yang dihapus persis salinan yang kalah.
- Nilai ctor: `CHeliCamSettings()` → `SetDefault()`
  (`HeliCamSettings.h:79`, badan `HeliCamSettings.cpp:59-87`);
  `CIdleCam()` → `Init()` (`IdleCam.h:71`, badan
  `IdleCam.cpp:88-126`). Keduanya juga ditulis ulang manual
  oleh `GlobalSubI_Camera_cpp()` di
  `library/global_ctors/L04GlobalCtors.cpp:571-648` (extern
  `Storage<168>`/`Storage<156>` di `L04GlobalCtors.h:220,229`).
  Perbandingan field-per-field source: nilai L04 identik nilai
  `SetDefault()`/`Init()` (TERAMATI baca kedua sisi), jadi
  init ganda yang sudah terjadi hari ini idempoten dan patch
  ini tidak mengubahnya. Urutan relatif init_array TU typed
  vs pemanggilan L04 di libdtrev BELUM TERBUKTI — tetapi juga
  tidak diubah patch ini (storage tetap satu simbol yang sama).
- Deviasi yang sudah ada dan tidak berubah: ctor typed
  menolkan member `CVector` gHCM yang ctor asli biarkan
  (terdokumentasi `HeliCamSettings.h:28-31`).
- Konsumen Cam.cpp: `gIdleCam` dipakai via `Field<T>(gIdleCam,
  offset)` di `Cam.cpp:376-393,545` → deklarasi pengganti
  harus tetap array byte agar akses offset tidak berubah sama
  sekali. `gHCM` tidak direferensi sama sekali di Cam.cpp
  selain komentar (TERAMATI grep: hanya baris 109-110, 2399,
  2511 komentar) → baris definisinya cukup dihapus, tanpa
  extern. Rewrite akses via `IdleCam.h`/`HeliCamSettings.h`
  seperti disarankan komentar header adalah cleanup terpisah,
  bukan syarat dedupe.
- Efek samping host (INFERENSI): test yang menarik `Cam.cpp.o`
  tanpa `IdleCam.cpp.o` sekarang menarik IdleCam.cpp.o untuk
  memenuhi `gIdleCam`, sehingga ctor `Init()` ikut jalan di
  test itu (sebelumnya storage byte nol sampai `CCam::Init`
  menulis subset field). Itu menyamakan perilaku test dengan
  link penuh; bila ada ekspektasi test yang bergantung pada
  nol-awal, ctest akan menunjukkannya.

## 2. Overlay revstor ×3 — overlay yang menang; hapus overlay, typed jadi pemilik

Untuk `renderQueue`, `gpShadowCarTex`, `m_sAllTaxiLights`
yang menang whole-archive adalah salinan overlay
(InitOverlay arsip 148 mendahului 883/1183/1225), **bukan**
definisi typed. Rekomendasi tetap menghapus overlay dan
mempertahankan typed, dengan alasan:

- Kedua sisi BSS nol ukuran sama, tanpa initializer (TERAMATI
  source + `nm -S`): `RenderQueue* renderQueue;`,
  `RwTexture* gpShadowCarTex;`,
  `uint8 CAutomobile::m_sAllTaxiLights;` semuanya tanpa init;
  revstor `unsigned char[N]` tanpa init. Nilai awal sesudah
  patch tetap 0/nullptr persis.
- Definisi typed adalah pemilik kanonis yang terdokumentasi
  di TU-nya masing-masing (komentar "Definisi storage TU ini"
  di `RenderQueue.cpp:154-157`, `Shadows.cpp:39-43`,
  `Automobile.cpp:950-953`); overlay adalah storage adapter
  generik. Adapter device-test tidak bergantung pada salinan
  mana yang bertahan: prefix `rev_` dibuat dari daftar simbol
  terdefinisi arsip (`build_apk.sh:54-56`), satu definisi
  tersisa tetap menghasilkan `rev_renderQueue` dst.
  (TERAMATI mekanisme; hasil build BELUM TERBUKTI sampai
  integrator membangun libdtrev.)
- Satu-satunya perbedaan fisik: alignment turun dari
  alignas(16) overlay ke alignment alami typed (8 untuk dua
  pointer, 1 untuk uint8) dan posisi .bss bergeser. Tidak ada
  konsumen yang mengasumsikan alignment 16 untuk ketiganya
  (INFERENSI dari grep konsumen: semua akses load/store
  pointer/byte biasa). Alamat absolut memang tidak pernah
  stabil antar-build, jadi pergeseran layout bukan perubahan
  perilaku.
- Nama `revstor_126/280/318` tidak direferensi di mana pun di
  luar InitOverlay.cpp (TERAMATI grep source/tests/device-test)
  → hapus pasangan komentar+barisnya, **jangan** renumber
  revstor lain (celah nomor tidak masalah, renumber = churn
  ratusan baris).
- Efek samping host (INFERENSI): test yang sebelumnya
  memenuhi simbol dari InitOverlay.cpp.o bisa sekarang menarik
  TU typed. `RenderQueue.cpp.o` dan `Automobile.cpp.o` tidak
  punya `.init_array` (TERAMATI readelf); `Shadows.cpp.o`
  punya, isinya menolkan array statiknya sendiri
  (`_GLOBAL__sub_I__ZN8CShadows25ShadowsStoredToBeRenderedE`,
  TERAMATI objdump) — sudah jalan di whole-archive hari ini.

Alternatif yang ditolak: menghapus definisi typed dan
mempertahankan overlay. Secara perilaku sama-sama aman hari
ini, tetapi meninggalkan storage kanonis sebagai byte array
generik dan membatalkan dokumentasi kepemilikan di tiga TU
typed; tidak ada keuntungan.

## 3. `CSpecialFX::bSnapShotActive` — bool DWARF sudah menang; hapus uint8 Timer

- Yang menang `SpecialFX.cpp:204` `bool = false` (arsip 536 <
  1270), sesuai tipe DWARF bool (terdokumentasi
  `SpecialFX.h:20,77`). Salinan `Timer.cpp:34` `uint8 = 0`
  kalah; keduanya 1 B BSS nol (TERAMATI nm).
- Menghapus baris Timer.cpp:34 tidak butuh extern baru:
  deklarasi `static uint8 bSnapShotActive;` di placeholder
  `Timer.h:47` sudah cukup untuk pemakaian satu-satunya di
  TU itu (`Timer.cpp:70`). Ejaan lain tetap sah dan tidak
  berubah: `extern bool` asm-label di `PostEffects.cpp:76`
  dan `Weather.cpp:119-120`, penulisan `= 1`/`= 0` lewat
  deklarasi uint8 di `tests/test_clock_timer.cpp:91,95` —
  semua mengakses byte yang sama yang hari ini pun sudah
  storage bool SpecialFX.
- Yang **tidak** diperbaiki patch ini: ODR dua definisi kelas
  `CSpecialFX` (placeholder Timer.h vs kanonis SpecialFX.h)
  dan komentar konflik `SpecialFX.h:49-56`/`MainFree.h:48-50`.
  Itu pekerjaan terpisah (include header kanonis di Timer);
  dedupe storage ini aman tanpa menunggunya karena storage
  yang bertahan memang yang sudah menang.
- Efek samping host (INFERENSI): test yang menarik
  `Timer.cpp.o` tanpa `SpecialFX.cpp.o` sekarang menarik
  SpecialFX.cpp.o; TU itu tidak punya `.init_array`
  (TERAMATI readelf), hanya BSS statik lain.

## Patch persis untuk integrator

### Wajib (6 simbol)

`source/game/Core/Cam.cpp:106-110`

```diff
-// gIdleCam: 0xA8-byte idle-camera state (layout BELUM TERBUKTI,
-// fields reached by offset; initialised by CCam::Init).
-uint8 gIdleCam[0xA8] asm("gIdleCam");                 // 0xBBB698
-// gHCM: 0x9C-byte hand-cam (?) state, offset access only.
-uint8 gHCM[0x9C] asm("gHCM");                         // 0xBBBA98
+// gIdleCam: 0xA8-byte CIdleCam; typed definition + ctor
+// Init() in IdleCam.cpp, fields reached by offset here.
+extern uint8 gIdleCam[] asm("gIdleCam");              // 0xBBB698
+// gHCM: typed definition + ctor SetDefault() in
+// HeliCamSettings.cpp; not referenced from this TU.
```

`source/game/Core/InitOverlay.cpp:997-998` — hapus kedua baris:

```diff
-// _ZN11CAutomobile16m_sAllTaxiLightsE 0xca1e18 B 1 B (adapter)
-alignas(16) unsigned char revstor_126__ZN11CAutomobile16m_sAllTaxiLightsE[1] asm("_ZN11CAutomobile16m_sAllTaxiLightsE");
```

`source/game/Core/InitOverlay.cpp:6670-6671` — hapus kedua baris:

```diff
-// gpShadowCarTex 0xceb1c0 B 8 B (adapter)
-alignas(16) unsigned char revstor_280_gpShadowCarTex[8] asm("gpShadowCarTex");
```

`source/game/Core/InitOverlay.cpp:6750-6751` — hapus kedua baris:

```diff
-// renderQueue 0x89a238 B 8 B (adapter)
-alignas(16) unsigned char revstor_318_renderQueue[8] asm("renderQueue");
```

`source/game/Core/Timer.cpp:32-35`

```diff
 uint8 CTimer::bSkipProcessThisFrame = 0;
 
-uint8 CSpecialFX::bSnapShotActive = 0;
+// CSpecialFX::bSnapShotActive storage: Renderer/SpecialFX.cpp
+// (bool, DWARF); declared via the Timer.h placeholder.
 TimerDefinition timerDef;
```

### Komentar basi (disarankan satu commit yang sama)

`source/game/Core/HeliCamSettings.cpp:9-10`

```diff
-// Typed definition (0xBBBA98). Cam.cpp still carries the old
-// uint8[0x9C] definition; dedupe at integration (see header).
+// Typed definition (0xBBBA98), sole definition (batch33).
```

`source/game/Core/HeliCamSettings.h:33-37`

```diff
-// Integration conflict (do not edit that file from here; dedupe
-// when integrating): Cam.cpp defines `uint8 gHCM[0x9C]
-// asm("gHCM")` and reaches it by raw offset. Remove that
-// definition (HeliCamSettings.cpp owns the typed one) and
-// rewrite those accesses via this header.
+// Cam.cpp no longer defines a byte-array copy (batch33
+// dedupe); this header's typed definition is the only one.
```

`source/game/Core/IdleCam.cpp:82-83`

```diff
-// Typed definition (0xBBB698). Cam.cpp still carries the old
-// uint8[0xA8] definition; dedupe at integration (see header).
+// Typed definition (0xBBB698), sole definition (batch33);
+// Cam.cpp reaches it by raw offset via an extern byte array.
```

`source/game/Core/IdleCam.h:22-29`

```diff
-// Integration conflicts (do not edit those files from here;
-// dedupe when integrating):
-// - Cam.cpp defines `uint8 gIdleCam[0xA8] asm("gIdleCam")` and
-//   CCam::Init writes its fields by raw offset (the inlined
-//   Reset(true)). Remove that definition (IdleCam.cpp owns the
-//   typed one) and rewrite those writes via this header.
-// - Camera.cpp does not declare CIdleCam at all yet; callers of
-//   gIdleCam there (if added) should include this header.
+// Cam.cpp reaches gIdleCam by raw offset via an extern byte
+// array (batch33 dedupe; CCam::Init writes the inlined
+// Reset(true) fields). Camera.cpp does not declare CIdleCam
+// yet; callers of gIdleCam there (if added) should include
+// this header.
```

`source/game/Core/Timer.h:42-44`

```diff
-// External game global touched by CTimer::Update/UpdateVariables
-// (minimum-time-step gate). Declared + defined here until CSpecialFX
-// is reversed; original at libGTASA+0xCFE388.
+// External game global touched by CTimer::Update/UpdateVariables
+// (minimum-time-step gate). Declared here (placeholder class);
+// storage is the bool in Renderer/SpecialFX.cpp (batch33
+// dedupe). Original at libGTASA+0xCFE388.
```

`source/game/Renderer/SpecialFX.h:49-56`

```diff
-// - Core/Timer.h defines a placeholder CSpecialFX with
-//   uint8 bSnapShotActive (DWARF: bool) and defines the
-//   storage; Renderer/PostEffects.cpp, Renderer/Weather.cpp,
-//   Control/MissionCleanup.cpp and tests reach the statics
-//   via asm labels with bool/uint8/int32 spellings. Same
-//   symbols, so this links, but those declarations must be
-//   replaced by this header and Timer.cpp's definition
-//   removed.
+// - Core/Timer.h defines a placeholder CSpecialFX with
+//   uint8 bSnapShotActive (DWARF: bool); storage is defined
+//   here only (Timer.cpp copy removed, batch33).
+//   Renderer/PostEffects.cpp, Renderer/Weather.cpp and tests
+//   reach the statics via asm labels with bool/uint8
+//   spellings. Same symbols, so this links, but those
+//   declarations should eventually be replaced by this
+//   header.
```

## Risiko & yang tidak berubah

- Ctor/init: tidak ada ctor yang hilang. Dua ctor typed
  (gHCM/gIdleCam) sudah yang menang dan tetap; tiga overlay
  dan bSnapShotActive tidak punya initializer di kedua sisi.
  (TERAMATI)
- Ledger/verified: keenamnya storage, bukan fungsi; tidak ada
  atribusi ledger yang berubah dan tidak ada badan ter-A/B
  yang berganti. A/B ulang tidak diperlukan atas dasar patch
  ini (INFERENSI dari kesamaan ukuran/init di atas).
- Satu-satunya perubahan fisik: pemilik TU + alignment/layout
  .bss untuk tiga simbol overlay, dan kemungkinan TU typed
  tambahan tertarik ke sebagian host test (lihat per simbol).
- BELUM TERBUKTI sampai integrator jalan: build host + ctest,
  kompilasi arm64 file tersentuh, dan build libdtrev
  (rev_renderQueue/rev_gpShadowCarTex/
  rev__ZN11CAutomobile16m_sAllTaxiLightsE tetap terdefinisi
  tunggal).

## Verifikasi yang disarankan integrator

1. `nm -g --defined-only build-host/libgtarev.a` sesudah
   rebuild: keenam simbol tepat 1 definisi; total duplikat
   strong 48 → 42.
2. ctest terarah: test_foundation, test_camera,
   test_idle_cam, test_heli_cam_settings, test_render_queue,
   test_shadows, test_automobile, test_special_fx,
   test_clock_timer; lalu ctest penuh.
3. Kompilasi arm64 (NDK clang) Cam.cpp, InitOverlay.cpp,
   Timer.cpp + header komentar tersentuh.

## Kesimpulan

**6/6 simbol siap dedupe aman** dengan patch di atas:
2 menghapus salinan byte yang kalah dari typed ber-ctor
(gHCM, gIdleCam), 1 menghapus salinan uint8 yang kalah dari
bool DWARF (bSnapShotActive), 3 menghapus salinan overlay
yang menang tetapi identik BSS-nol dari definisi typed
kanonis (renderQueue, gpShadowCarTex, m_sAllTaxiLights).
