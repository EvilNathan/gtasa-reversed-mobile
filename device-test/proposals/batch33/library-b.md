# Batch33 host — audit dedupe library separuh kedua (9 simbol)

HEAD `58cd5be`, verified 12.710/18.265, ADB offline. READ-ONLY
source; laporan ini saja, patch di bawah untuk integrator.
Slice: `items`, `numItems`, `pointers`, `priceBuffer`,
`lastGamepadAxis`, `staticBuildinfo`, `staticDeviceID`,
`s_event_globalThiz`, `windowSize`.

## Metode & dasar urutan link

- TERAMATI: `nm -A -g --defined-only -S build-host/libgtarev.a`
  (arsip dibangun 2026-12-19 03:19 UTC, sesudah batch31;
  batch32 `58cd5be` hanya menyentuh `source/game/`, jadi objek
  library di arsip identik source HEAD) + `ar t` untuk urutan
  anggota + baca definisi/header/pemakaian kedua sisi + target
  tes standalone di `CMakeLists.txt`.
- TERAMATI urutan arsip host: L39=1291, L40=1292, L41=1293,
  L42=1294, L44=1295, L46=1296, L28=1311, L43=1312 (mengikuti
  urutan `CMakeLists.txt:1301-1306,1321-1322`).
- TERAMATI kedua link menoleransi duplikat dan definisi pertama
  menang: host `CMakeLists.txt:1362`
  (`--allow-multiple-definition`), libdtrev
  `device-test/build_apk.sh:94-96` (`--whole-archive` +
  `--allow-multiple-definition`). INFERENSI (dari batch30,
  tidak dibangun ulang di sini): urutan arsip build-android
  sama dengan host, jadi pemenang di bawah juga pemenang APK.
- TERAMATI L01/L30 tidak mendefinisikan satu pun dari 9 simbol
  ini: L01 hanya membaca `s_event_globalThiz`
  (`L01GameService.cpp:136`, deklarasi lewat
  `L02WarGameService.h:439` yang di-include
  `L01GameService.h:7`); L30 tidak menyebut kesembilannya.
  Jadi tidak ada patch L01/L30 di slice ini.
- Pola patch mengikuti preseden batch31 (StorageRootBuffer):
  hapus definisi yang KALAH link (header sisi kalah sudah
  `extern` semua, TERAMATI di tabel), dan sediakan storage
  pengganti di tes standalone TU kalah. Ini wajib satu paket:
  tes standalone (`CMakeLists.txt:5282,5288,5306,5402`)
  mengompilasi satu TU + `-Wl,--unresolved-symbols=ignore-in-object-files`,
  jadi tanpa storage pengganti referensi jadi alamat 0 dan tes
  yang menyentuh simbolnya crash — bukan sekadar gagal link.

## Tabel per simbol (ukuran/tipe/init kedua sisi, pemenang)

| Simbol | Definisi menang link | Definisi kalah | Ukuran/init |
|---|---|---|---|
| `items` | `L40AndMainService.cpp:30` `ANDBillingItem* items;` (extern "C" blok :13-51) | `L41AndSystemInput.cpp:25` `L41BillingItem* items = nullptr;` | 8 B, BSS nol keduanya (TERAMATI nm `B`) |
| `numItems` | `L40AndMainService.cpp:29` `int numItems;` | `L41AndSystemInput.cpp:26` `int numItems = 0;` | 4 B, BSS nol |
| `priceBuffer` | `L40AndMainService.cpp:16` `char priceBuffer[128];` | `L41AndSystemInput.cpp:24` `char priceBuffer[128] = {};` | 128 B, BSS nol, tipe identik |
| `lastGamepadAxis` | `L40AndMainService.cpp:17` `char lastGamepadAxis[96];` | `L41AndSystemInput.cpp:11` `float lastGamepadAxis[4][6] = {};` | 96 B, BSS nol; tipe beda (lihat risiko) |
| `windowSize` | `L40AndMainService.cpp:14` `int windowSize[2] = {1024, 600};` | `L41AndSystemInput.cpp:18` `int windowSize[2] = {1024, 600};` | 8 B, `.data` identik (TERAMATI objdump: `00040000 58020000` kedua objek) |
| `staticBuildinfo` | `L41AndSystemInput.cpp:22` `char staticBuildinfo[3][256] = {};` | `L46WarMedia.cpp:60` `char staticBuildinfo[3][256] = {};` | 768 B, BSS nol, tipe identik |
| `staticDeviceID` | `L41AndSystemInput.cpp:23` `char staticDeviceID[256] = {};` | `L46WarMedia.cpp:61` `char staticDeviceID[256] = {};` | 256 B, BSS nol, tipe identik |
| `pointers` | `L42AndMisc.cpp:27` `L42PointerContainer pointers[4]{};` | `L43LibInputZip.cpp:16-17` raw `unsigned char pointers_storage[sizeof(ButtonContainer<3>)*4] asm("pointers")` alignas `ButtonContainer<3>` | 480 B = 4×0x78, BSS nol; tipe/alignment beda (lihat risiko) |
| `s_event_globalThiz` | `L39AndFileThread.cpp:27` `void* s_event_globalThiz = nullptr;` | `L40AndMainService.cpp:37` `jobject s_event_globalThiz;` (extern "C") | 8 B, BSS nol; `jobject`=`_jobject*` |

Header sisi kalah sudah `extern` (tidak perlu diubah untuk
link): L41 `L41AndSystemInput.h:103,110,116,117,118`;
L46 `L46WarMedia.h:206,207`; L43 `L43LibInputZip.h:216`;
L40 `L40AndMainService.h:232`. Pembaca eksternal lain juga
sudah extern: `windowSize` di `L43LibInputZip.h:220` +
`L46WarMedia.h:153`, `pointers` asm-extern di
`L44LibStringUtils.h:91`, `s_event_globalThiz` di
`L02WarGameService.h:439` + `L46WarMedia.h:152`.

## Patch persis siap integrator (4 kelompok, 9 simbol)

Prinsip: hanya definisi kalah yang dihapus, pemenang tidak
disentuh sama sekali → storage, ukuran, init, dan layout BSS
link penuh/APK persis seperti sekarang. Komentar pengganti
meniru gaya batch31 di `L39AndFileThread.cpp:15-18`.

### 1. L41 kalah 5 simbol ke L40 (`items`, `numItems`, `priceBuffer`, `lastGamepadAxis`, `windowSize`)

Hapus di `source/library/os_android/L41AndSystemInput.cpp`:
baris 11 (`float lastGamepadAxis[4][6] = {};`), 18
(`int windowSize[2] = {1024, 600};`), 24
(`char priceBuffer[128] = {};`), 25
(`L41BillingItem* items = nullptr;`), 26
(`int numItems = 0;`). Ganti dengan satu komentar di bekas
baris 24-26, mis.:

```cpp
// items/numItems/priceBuffer/lastGamepadAxis/windowSize:
// extern only (header). Sole definitions in
// L40AndMainService.cpp (batch33 dedupe; sizes/inits were
// identical, L40 won the archive order).
```

Tambah storage tes di `tests/test_lib_l41_os_android.cpp`
sesudah include header (baris 6), karena tes menyentuh
kelimanya (TERAMATI: `lastGamepadAxis` :128,154;
`windowSize` via `OS_MoviePlay` `L41AndSystemInput.cpp:409`;
`priceBuffer` via `WarBilling_LocalizedPrice` :490;
`items`/`numItems` :269):

```cpp
// Defined by L40AndMainService.cpp in the full library
// (batch33 dedupe); this standalone test compiles L41 alone.
float lastGamepadAxis[4][6] = {};
int windowSize[2] = {1024, 600};
char priceBuffer[128] = {};
L41BillingItem* items = nullptr;
int numItems = 0;
```

### 2. L46 kalah 2 simbol ke L41 (`staticBuildinfo`, `staticDeviceID`)

Hapus `source/library/war_media/L46WarMedia.cpp:60-61`
(kedua baris `char static... = {};`), ganti komentar
extern-only menunjuk `L41AndSystemInput.cpp:22-23`.
Opsional komentar saja: `L46WarMedia.h:206-207` kini di bawah
heading "globals defined by this TU" (:156) — pindahkan ke
blok externals (:149-154) atau beri catatan "defined in L41".

Tambah storage tes di `tests/test_lib_l46_war_media.cpp`
di blok stub globals sesudah baris 41
(`bool AND_AppInitialized = false;`), karena tes menyentuh
keduanya (TERAMATI :452 `AND_GetDeviceID`, :457
`staticBuildinfo[1] == AND_GetAndroidBuildinfo(1)`):

```cpp
char staticBuildinfo[3][256] = {};  // defined in L41 (batch33)
char staticDeviceID[256] = {};      // defined in L41 (batch33)
```

### 3. L43 kalah `pointers` ke L42

Hapus `source/library/os_base/L43LibInputZip.cpp:16-17`
(raw storage asm `pointers`; `keys`/`gamepads` :18-21 tetap),
ganti komentar extern-only menunjuk `L42AndMisc.cpp:27`.
Opsional komentar saja: `L43LibInputZip.h:19-23` menyebut
pointers/keys/gamepads semua didefinisikan raw di .cpp —
persempit jadi keys/gamepads, pointers extern dari L42.

Tambah storage tes di `tests/test_lib_l43_os_base.cpp`
sesudah stub `windowSize` baris 30 (tes menyentuh `pointers`
TERAMATI :163,206,260). Pakai raw storage persis yang dihapus,
BUKAN `ButtonContainer<3> pointers[4];` — definisi typed akan
mendaftarkan dtor array (`~ButtonContainer` hanya dideklarasikan
`L43LibInputZip.h:194`, definisi <3> tidak ada) dan mengubah
perilaku exit tes:

```cpp
alignas(ButtonContainer<3>) unsigned char pointers_storage
    [sizeof(ButtonContainer<3>) * 4] asm("pointers");
```

### 4. L40 kalah `s_event_globalThiz` ke L39

Hapus `source/library/os_android/L40AndMainService.cpp:37`
(`jobject s_event_globalThiz;` di dalam blok extern "C"),
ganti komentar extern-only menunjuk `L39AndFileThread.cpp:27`.
Header `L40AndMainService.h:232` sudah extern, tak berubah.

Tambah storage tes di `tests/test_lib_l40_os_android.cpp`
sesudah include (baris 9), karena tes meng-assign dan memakai
simbolnya (TERAMATI :179 `s_event_globalThiz = &g_thizObj;`):

```cpp
jobject s_event_globalThiz = nullptr;  // defined in L39 (batch33)
```

Verifikasi integrator sesudah patch: `nm` duplikat strong
turun 48 → 39 (9 simbol slice ini), ctest penuh hijau
(termasuk 4 tes standalone di atas), kompilasi arm64 file
yang diubah. INFERENSI: tidak ada rerun A/B yang wajib —
badan/storage yang ter-link tidak berubah sama sekali
(pemenang dipertahankan byte-per-byte); keputusan akhir
tetap integrator.

## Risiko / divergensi yang TIDAK diubah patch ini

Patch di atas aman mekanis untuk 9/9 simbol, tetapi tiga
divergensi lama berikut tetap ada sesudah dedupe dan jangan
dianggap ikut terfix:

1. `items` — interpretasi elemen beda antar TU (TERAMATI).
   Elemen 16 B keduanya, tetapi L40 membaca +0 sebagai
   `OS_BillingPurchaseID* id` lalu `items[i].id->id`
   (`L40AndMainService.cpp:131`, alokasi+init :620-628,
   `purchased` +8, `hasEvent` +9, `eventType` +12;
   `L40AndMainService.h:162-168`), sedangkan L41 membaca +0
   sebagai `const char* name` langsung di `strcmp`
   (`L41AndSystemInput.cpp:557`, `changed` +9, `state` +12;
   `L41AndSystemInput.h:77-83`). Karena storage-nya memang
   sudah satu (L40 menang), dedupe tidak mengubah apa pun;
   tetapi salah satu transkripsi +0 (dan +8 `purchased` vs
   pad) patut dicurigai — BELUM TERBUKTI mana yang cocok
   disasm `WarBilling_notifyChange` vs
   `OS_BillingSubmitPurchaseIDs`. Itu audit disasm terpisah,
   di luar dedupe; jangan "perbaiki" sekalian tanpa bukti.
2. `s_event_globalThiz` — fragmentasi storage (TERAMATI).
   Simbol polos yang didedupe ini tidak pernah di-assign di
   source rev mana pun (penulis aslinya salinan
   anonymous-namespace L28 `L28NvEventQuat.cpp:20,444`,
   simbol `_ZN12_GLOBAL__N_118s_event_globalThizE`, plus
   salinan berprefix `L41_s_event_globalThiz`
   `L41AndSystemInput.cpp:28` dan `L42_s_event_globalThiz`
   `L42AndMisc.cpp:36`); konsisten dengan flag
   `kNeverAssignedRev` di `device-test/native/fake_jni_adapter.h:119-120`.
   Menghapus salinan L40 aman dan tidak mengubah perilaku,
   tetapi menyatukan L28/L41/L42 ke simbol polos ADALAH
   perubahan perilaku (pembaca L39/L40/L46/L01/L02 mulai
   melihat thiz asli) + mengubah nama rev di fake-JNI
   adapter — berisiko, keputusan terpisah, bukan batch ini.
3. Alignment/tipe pemenang lebih lemah dari yang kalah
   (TERAMATI tipe, INFERENSI alignment dari tipe):
   `lastGamepadAxis` pemenang `char[96]` (align 1) vs kalah
   `float[4][6]` (align 4) — L40 hanya `memset(...,0x60)`
   (`L40AndMainService.cpp:309`), akses float semua di L41
   (:165,189); `pointers` pemenang `L42PointerContainer[4]`
   (align 4, hanya +0x18/+0x1c/+0x20 disentuh L42) vs kalah
   raw alignas `ButtonContainer<3>` (align 8, berisi
   OSArray/double). Mempertahankan pemenang = layout persis
   sekarang (aman). Menukar pemenang demi tipe/alignment
   yang lebih setia mengubah layout BSS — mungkin benar
   secara DWARF, tetapi itu perubahan terpisah yang perlu
   justifikasi + tes sendiri, bukan dedupe diam-diam.

Sisanya bersih: `numItems`, `priceBuffer`, `windowSize`,
`staticBuildinfo`, `staticDeviceID` identik tipe+ukuran+init
kedua sisi (TERAMATI tabel di atas), tanpa catatan.

## Ringkasan hitungan

- Siap dedupe aman: **9/9 simbol** (4 kelompok patch di atas),
  dengan syarat storage tes standalone ikut dalam commit yang
  sama. Tanpa pendamping tes itu, 4 tes standalone crash —
  itu satu-satunya cara patch ini bisa merusak.
- Berisiko bila diperluas melampaui dedupe mekanis: 3 hal
  lama di atas (`items` interpretasi elemen, fragmentasi
  `s_event_globalThiz`, alignment pemenang
  `lastGamepadAxis`/`pointers`) — semuanya pra-ada, tidak
  diciptakan maupun diperbaiki patch ini.
- Efek hitungan: duplikat strong 48 → 39 bila slice ini
  diterapkan utuh.
