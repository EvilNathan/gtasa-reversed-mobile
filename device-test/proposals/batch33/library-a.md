# Batch33 host — dedupe duplikat library separuh pertama (L39/L40/L41)

HEAD `58cd5be`, verified 12.710/18.265, ADB offline. READ-ONLY:
tidak ada source diubah, tidak commit. Laporan ini saja, patch di
bawah siap diterapkan integrator apa adanya.

## Ringkasan

- Slice: 32 simbol strong terdefinisi ganda — `s_*` jmethodID
  (25), mutex (3), `ANDThreadStorageKey`/`ANDThread_Initted`,
  `accelerometerValues`, `base_time`. Di luar slice (slice lain,
  JANGAN disentuh patch ini): `items`, `numItems`, `pointers`,
  `priceBuffer`, `lastGamepadAxis`, `staticBuildinfo`,
  `staticDeviceID`, `s_event_globalThiz`, `windowSize`,
  `s_GetDeviceLocale` (L42/L46).
- **32/32 siap dedupe aman, 0 berisiko perilaku** di link penuh
  (host `gtarev` + libdtrev): semua pasangan/tripel BSS nol,
  ukuran sama, init sama (TERAMATI `nm -g --defined-only -S`
  atas `build-host/libgtarev.a`; arsip 2026-12-19 03:19 UTC,
  sesudah batch31, dan batch32 tidak menyentuh `source/library/`,
  jadi isi library arsip = source HEAD, TERAMATI `git log`).
  Menghapus definisi yang kalah link tidak mengubah storage,
  nilai awal, maupun penulis/pembaca: hari ini pun sudah satu
  storage (yang menang) yang dipakai semua TU, definisi kalah
  mati. Total penghapusan: 33 definisi kalah (tripel
  `s_GetDeviceType` menyumbang 2).
- Satu-satunya risiko mekanis: tes standalone per-TU
  (`test_lib_l40/l41/l42/l46`, masing-masing mengompilasi satu
  `.cpp` saja, CMakeLists.txt:5282-5310) membaca/menulis simbol
  kalah itu langsung. Tanpa storage pengganti di file tes, link
  tetap lolos (`--unresolved-symbols=ignore-in-object-files`)
  tetapi akses runtime ke alamat 0 crash. Karena itu patch
  menyertakan 33 definisi storage di 4 file tes (pola yang sama
  dengan StorageRootBuffer batch31). Itu wajib, bukan opsional.

## Urutan menang link (TERAMATI)

Urutan anggota arsip host (`ar t build-host/libgtarev.a`),
mengikuti urutan CMakeLists.txt:1290-1306; libdtrev memakai
`--whole-archive` + `--allow-multiple-definition`
(device-test/build_apk.sh:94-96) sehingga definisi pertama
menang; host test memakai `--allow-multiple-definition`
(CMakeLists.txt:1362). Urutan build-android sama mengikuti
CMakeLists yang sama (INFERENSI, tidak dibangun ulang di sini).

`L01GameService #1282 < L39AndFileThread #1291 <
L40AndMainService #1292 < L41AndSystemInput #1293 <
L42AndMisc #1294 < L46WarMedia #1296`

Catatan tipe: ejaan tipe antar-TU beda di beberapa simbol
(`void*` vs `ANDMutex*` vs `pthread_mutex_t*`; `void*` vs
`_jmethodID*`), tetapi semua pointer 8 B host/arm64, representasi
sama, dan perbedaan itu sudah ada hari ini (TERAMATI source).
Patch ini tidak menyamakan ejaan tipe — deklarasi `extern` di
header TU kalah sudah ada untuk semua simbol di bawah, jadi
menghapus definisi saja cukup dan TU tetap compile apa adanya.
`jmethodID` = `_jmethodID*` (L40AndMainService.h:29,
L41AndSystemInput.h:20).

## A. Mutex / thread / accelerometer / base_time (7 simbol)

Semua BSS (nm tipe `B`) kedua sisi; init `nullptr`/`0`/`false`/
`0.0`/`{}`/tanpa init = nol yang sama.

| Simbol | Menang (pertahankan) | Kalah (hapus) | Ukuran |
|---|---|---|---|
| `gameServiceMutex` | L01GameService.cpp:20 `pthread_mutex_t* = nullptr` | L40AndMainService.cpp:33 `ANDMutex*;` | 8 B |
| `fileMutex` | L39AndFileThread.cpp:16 `void* = nullptr` | L40AndMainService.cpp:32 `ANDMutex*;` | 8 B |
| `ANDThreadStorageKey` | L39AndFileThread.cpp:23 `pthread_key_t = 0` | L40AndMainService.cpp:35 `pthread_key_t;` | 4 B |
| `ANDThread_Initted` | L39AndFileThread.cpp:24 `bool = false` | L40AndMainService.cpp:36 `bool;` | 1 B |
| `accelerometerValues` | L40AndMainService.cpp:15 `float[3];` | L41AndSystemInput.cpp:12 `float[3] = {};` | 12 B |
| `billingMutex` | L40AndMainService.cpp:31 `ANDMutex*;` | L41AndSystemInput.cpp:27 `void* = nullptr` | 8 B |
| `base_time` | L40AndMainService.cpp:28 `double;` | L42AndMisc.cpp:23 `double = 0.0` | 8 B |

Penulis lintas TU sudah berbagi storage menang hari ini
(TERAMATI grep): `fileMutex` ditulis L39:113 dan L40:323,
`gameServiceMutex` L01:80 dan L40:346, `billingMutex` L40:345,
`accelerometerValues` L40:267-269 dan L41:206, `base_time`
L40:312 dan L42:215, `ANDThread_Initted` L39:570 dan L40:321.
Dedupe tidak mengubah satu pun jalur itu.

## B. `s_*` dimenangkan L40 (11 simbol, semua 8 B BSS `jmethodID`)

Menang: L40AndMainService.cpp baris di kolom 2 (`jmethodID s_X;`
di dalam blok `extern "C"` 13-53, tanpa init = BSS nol).
Kalah: `= nullptr` BSS nol juga.

| Simbol | Menang L40 | Kalah (hapus) |
|---|---|---|
| `s_ScreenSetWakeLock` | :42 | L46WarMedia.cpp:47 `_jmethodID*` |
| `s_IsAppInstalled` | :43 | L46WarMedia.cpp:26 |
| `s_OpenLink` | :44 | L46WarMedia.cpp:27 |
| `s_GetDeviceType` (tripel) | :45 | L41AndSystemInput.cpp:40 (multi-deklarator) **dan** L46WarMedia.cpp:21 |
| `s_IsWifiAvailable` | :46 | L46WarMedia.cpp:52 |
| `s_IsNetworkAvailable` | :47 | L46WarMedia.cpp:51 |
| `s_addSku` | :48 | L41AndSystemInput.cpp:42 (multi) |
| `s_initBilling` | :49 | L41AndSystemInput.cpp:42 (multi) |
| `s_setBillingKey` | :50 | L41AndSystemInput.cpp:44 (multi) |
| `s_requestPurchase` | :51 | L41AndSystemInput.cpp:43 (multi) |
| `s_localizedPrice` | :52 | L41AndSystemInput.cpp:43 (multi) |

## C. `s_*` dimenangkan L41 atas L46 (12 simbol, 8 B BSS)

Menang: L41AndSystemInput.cpp:33-44 multi-deklarator
`jmethodID ... = nullptr` (baris per simbol di kolom 2).
Kalah: L46WarMedia.cpp `_jmethodID* s_X = nullptr;`.

| Simbol | Menang L41 | Kalah L46 (hapus) |
|---|---|---|
| `s_PlayMovieInWindow` | :36 | :14 |
| `s_MovieIsSkippable` | :36 | :16 |
| `s_StopMovie` | :37 | :15 |
| `s_IsMoviePlaying` | :37 | :17 |
| `s_MovieSetText` | :38 | :34 |
| `s_MovieClearText` | :38 | :37 |
| `s_MovieDisplayText` | :39 | :35 |
| `s_MovieTextScale` | :39 | :36 |
| `s_GetAndroidBuildinfo` | :40 | :23 |
| `s_GetDeviceInfo` | :41 | :22 |
| `s_GetDeviceID` | :41 | :24 |
| `s_IsTV` | :41 | :53 |

## D. `s_*` dimenangkan L39 atas L46 (2 simbol, 8 B BSS)

| Simbol | Menang (pertahankan) | Kalah (hapus) |
|---|---|---|
| `s_DeleteFile` | L39AndFileThread.cpp:25 `void* = nullptr` | L46WarMedia.cpp:18 `_jmethodID* = nullptr` |
| `s_FileRename` | L39AndFileThread.cpp:26 `void* = nullptr` | L46WarMedia.cpp:19 `_jmethodID* = nullptr` |

## Patch persis untuk integrator

### 1. `source/library/os_android/L40AndMainService.cpp` — hapus 4 baris

Hapus baris 32, 33, 35, 36. Blok 31-37 menjadi:

```cpp
ANDMutex* billingMutex;
ANDMutex* AndroidEGLContext;
jobject s_event_globalThiz;
```

(`s_event_globalThiz` slice lain, pertahankan. Deklarasi extern
keempat simbol tetap di L40AndMainService.h:227-231.)

### 2. `source/library/os_android/L41AndSystemInput.cpp` — hapus 2 baris + tulis ulang ekor multi-deklarator

Hapus baris 12 (`float accelerometerValues[3] = {};`) dan baris
27 (`void* billingMutex = nullptr;`). Baris 40-44 saat ini:

```cpp
    s_GetDeviceType = nullptr, s_GetAndroidBuildinfo = nullptr,
    s_GetDeviceInfo = nullptr, s_GetDeviceID = nullptr, s_IsTV = nullptr,
    s_addSku = nullptr, s_initBilling = nullptr,
    s_requestPurchase = nullptr, s_localizedPrice = nullptr,
    s_setBillingKey = nullptr;
```

menjadi (hanya nama kalah yang dibuang; nama menang L41 tetap):

```cpp
    s_GetAndroidBuildinfo = nullptr,
    s_GetDeviceInfo = nullptr, s_GetDeviceID = nullptr, s_IsTV = nullptr;
```

### 3. `source/library/os_android/L42AndMisc.cpp` — hapus 1 baris

Hapus baris 23 (`double base_time = 0.0;`). Extern tetap di
L42AndMisc.h:136.

### 4. `source/library/war_media/L46WarMedia.cpp` — hapus 20 baris

Hapus baris 14, 15, 16, 17, 18, 19, 21, 22, 23, 24, 26, 27, 34,
35, 36, 37, 47, 51, 52, 53 (masing-masing satu definisi
`_jmethodID* s_X = nullptr;`, pemetaan nama di tabel B/C/D).
**Jangan hapus** baris 12, 13, 20 (`s_GetDeviceLocale`, slice
lain), 25, 28-33, 38-46, 48-50, 54-57, 60-61
(`staticBuildinfo`/`staticDeviceID`, slice lain). Extern tetap
di L46WarMedia.h:160-199.

### 5. Storage pengganti di tes standalone (wajib, 33 definisi)

`tests/test_lib_l40_os_android.cpp`, sesudah include baris 2:

```cpp
// Defined by L39/L01 in the full library (batch33 dedupe);
// this standalone test compiles L40 alone, so it provides
// the storage itself.
ANDMutex* fileMutex = nullptr;
ANDMutex* gameServiceMutex = nullptr;
pthread_key_t ANDThreadStorageKey = 0;
bool ANDThread_Initted = false;
```

`tests/test_lib_l41_os_android.cpp`, sesudah include baris 2:

```cpp
// Defined by L40 in the full library (batch33 dedupe);
// this standalone test compiles L41 alone.
float accelerometerValues[3] = {};
void* billingMutex = nullptr;
jmethodID s_GetDeviceType = nullptr, s_addSku = nullptr,
    s_initBilling = nullptr, s_requestPurchase = nullptr,
    s_localizedPrice = nullptr, s_setBillingKey = nullptr;
```

`tests/test_lib_l42_os_android.cpp`, sesudah include baris 20,
**sebelum** `namespace {` baris 22 (di dalam anonymous namespace
simbolnya jadi lokal dan tidak menyelesaikan referensi L42):

```cpp
// Defined by L40 in the full library (batch33 dedupe).
double base_time = 0.0;
```

`tests/test_lib_l46_war_media.cpp`, sesudah baris 41
(`bool AND_AppInitialized = false;`, blok stub globals yang
sudah ada):

```cpp
// Defined by L39/L40/L41 in the full library (batch33
// dedupe); this standalone test compiles L46 alone.
_jmethodID* s_PlayMovieInWindow = nullptr;
_jmethodID* s_StopMovie = nullptr;
_jmethodID* s_MovieIsSkippable = nullptr;
_jmethodID* s_IsMoviePlaying = nullptr;
_jmethodID* s_DeleteFile = nullptr;
_jmethodID* s_FileRename = nullptr;
_jmethodID* s_GetDeviceType = nullptr;
_jmethodID* s_GetDeviceInfo = nullptr;
_jmethodID* s_GetAndroidBuildinfo = nullptr;
_jmethodID* s_GetDeviceID = nullptr;
_jmethodID* s_IsAppInstalled = nullptr;
_jmethodID* s_OpenLink = nullptr;
_jmethodID* s_MovieSetText = nullptr;
_jmethodID* s_MovieDisplayText = nullptr;
_jmethodID* s_MovieTextScale = nullptr;
_jmethodID* s_MovieClearText = nullptr;
_jmethodID* s_ScreenSetWakeLock = nullptr;
_jmethodID* s_IsNetworkAvailable = nullptr;
_jmethodID* s_IsWifiAvailable = nullptr;
_jmethodID* s_IsTV = nullptr;
```

### 6. Komentar header basi (opsional, non-perilaku)

- L46WarMedia.h:156 `globals defined by this TU` — sesudah
  patch, 20 dari daftar itu extern milik TU lain; ubah jadi
  `globals (defined here or extern from L39/L40/L41)`.
- L40AndMainService.h:206-207 komentar `coordinator dedupe`
  masih benar untuk sisa slice lain (`windowSize` dll), biarkan
  sampai slice lain selesai.

Alternatif weak ala `L41_appDenied` (L40AndMainService.cpp:69)
bisa menghindari perubahan tes, tetapi menyisakan duplikat
weak+strong di nm; tidak direkomendasikan — pola extern +
storage tes batch31 lebih bersih (INFERENSI penilaian).

## Risiko & hal yang BELUM TERBUKTI

- Perilaku link penuh: tidak ada risiko yang ditemukan; semua
  init nol/BSS dan ukuran sama TERAMATI. Tidak ada ctor/init
  dinamis di 32 simbol ini.
- Tes host yang menarik anggota arsip secara selektif (bukan
  whole-archive): sesudah dedupe, binary yang menarik L41/L46
  akan ikut menarik TU pemenang (L39/L40/L01) untuk menyelesaikan
  simbol. TU pemenang tidak punya static initializer ber-ctor
  yang teramati di kepala file-nya (TERAMATI baca; globalnya POD
  BSS), jadi efek samping tarikan ekstra diperkirakan nol
  (INFERENSI) — ctest penuh yang membuktikan.
- Urutan arsip build-android = urutan CMakeLists yang sama
  (INFERENSI dari batch30, tidak dibangun ulang di audit ini).
  Karena init/ukuran kedua sisi identik, bahkan bila urutan
  Android berbeda, hasil dedupe tetap sama: yang dipertahankan
  adalah satu-satunya definisi tersisa dengan nilai awal nol
  yang sama.
- Koordinasi slice lain: patch ini sengaja tidak menyentuh
  `s_GetDeviceLocale` (L42 menang atas L46:20), `windowSize`,
  `staticBuildinfo`/`staticDeviceID`, `s_event_globalThiz`,
  `items`/`numItems`/`priceBuffer`/`lastGamepadAxis`/
  `pointers`. Bila kedua slice diterapkan, hitungan duplikat
  strong turun 48 → 6 (48 sesudah batch32, TERAMATI commit
  message; aritmetika INFERENSI).

## Verifikasi yang disarankan sesudah patch

1. Build host + `ctest` penuh (target spesifik minimal:
   `test_lib_l39_os_android`, `test_lib_l40_os_android`,
   `test_lib_l41_os_android`, `test_lib_l42_os_android`,
   `test_lib_l46_war_media`, `test_lib_l01_game_service`).
2. `nm -g --defined-only build-host/libgtarev.a`: 32 simbol di
   atas masing-masing tepat 1 definisi.
3. Kompilasi arm64 NDK untuk 4 file `.cpp` yang diubah.
4. Tidak perlu rerun A/B perangkat untuk slice ini: badan/storage
   yang ter-link tidak berubah (beda dengan batch31). Klaim ini
   INFERENSI dari kesamaan BSS/ukuran/init TERAMATI di atas.
