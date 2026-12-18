# `-Wall -Wno-invalid-offsetof` untuk build host — HEAD `2ad80d5`

Tanggal: 2026-12-19 ±02:01–02:10 WIB. Menerapkan rekomendasi 1+2
`warnings-triage.md` (batch10). Hijau host bukan verified; tidak
memakai perangkat (ADB offline), tidak menaikkan verified, tidak
ada commit/push — integrator yang memutuskan.

## Perubahan (1 file, +12 baris)

`CMakeLists.txt`, hanya di cabang `else()` (non-Android) sesudah
`enable_testing()`. Cabang `ANDROID` dan `device-test/` tidak
disentuh; tidak ada `-Werror` di mana pun.

```cmake
    # Host-only warning hygiene (warnings-triage, batch10):
    # -Wall surfaces unused/sign regressions in host tests, while
    # -Wno-invalid-offsetof silences the intentional VALIDATE_OFFSET
    # checks on polymorphic/non-standard-layout types (87% of the
    # previous warning noise). Android/device-test flags unchanged.
    # gtarev is defined above this branch, so it needs an explicit
    # target option; add_compile_options covers the test targets
    # defined below.
    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(gtarev PRIVATE -Wall -Wno-invalid-offsetof)
        add_compile_options(-Wall -Wno-invalid-offsetof)
    endif()
```

Catatan penempatan (TERAMATI): `gtarev` didefinisikan **sebelum**
`if(ANDROID)`, jadi `add_compile_options` di cabang `else()` saja
tidak akan menyentuhnya (opsi direktori hanya berlaku untuk target
yang didefinisikan sesudahnya) — karena itu `gtarev` diberi
`target_compile_options` eksplisit, dan `add_compile_options`
mencakup `gtarev_test_stubs` + semua target test di bawahnya.
Guard `GNU|Clang` agar flag GCC/Clang ini tidak masuk ke compiler
host lain.

## Bukti (TERAMATI)

```sh
cmake -S . -B build-host -DCMAKE_BUILD_TYPE=Release   # configure exit 0
grep CXX_FLAGS build-host/CMakeFiles/{gtarev,test_foundation,test_lib_l33_openal}.dir/flags.make
# CXX_FLAGS = -O3 -DNDEBUG -std=gnu++17 -Wall -Wno-invalid-offsetof
# test_lib_l33_openal: ... -Wall -Wno-invalid-offsetof -UNDEBUG

cmake --build build-host -j4 --target gtarev          # 5m19s, exit 0
# [100%] Linking CXX static library libgtarev.a / Built target gtarev
# warning: 539 baris, error: 0, invalid-offsetof: 0

cmake --build build-host -j4 --target test_foundation \
  test_vehicle_model_info test_lib_l33_openal \
  test_lib_l09_jpeg test_lib_l47_zlib                 # exit 0, 0 error
# warning: 31 baris (29 'initialized and declared extern' dari
# collision_stubs, 1 -Wunused-result, 1 -Wsign-compare di
# tests/test_lib_l47_zlib.cpp:165), invalid-offsetof: 0

ctest --test-dir build-host -R '^(foundation|test_vehicle_model_info|test_lib_l33_openal|test_lib_l09_jpeg|test_lib_l47_zlib)$'
# 100% tests passed, 0 tests failed out of 5
```

`-Wall` **tidak** memunculkan error apa pun (0 `error:` di kedua
build); semua temuan baru berbentuk warning, jadi tidak ada yang
dipaksa/disenyapkan tambahan.

## Warning tersisa di `gtarev` (build penuh, `-O3 -Wall`)

539 baris, 392 lokasi unik. `invalid-offsetof` turun dari 1.385
baris (triase, seluruh TU) menjadi **0**. Perbandingan langsung
dengan triase tidak apple-to-apple: angka ini hanya `source/`
(target `gtarev`, semua TU terkompilasi ulang karena flag berubah)
pada `-O3` codegen penuh, sedangkan sapuan `-Wall -Wextra` triase
memakai `-fsyntax-only -O1` untuk `source/`+`tests/` — karena itu
kelas yang butuh codegen (`array-bounds`, `maybe-uninitialized`,
`stringop-truncation`, `strict-aliasing`) baru terlihat sekarang.

| Jenis | Baris | Lokasi unik |
|---|---:|---:|
| `-Wunused-function` | 254 | 120 |
| `used but never defined` | 67 | 67 |
| `-Warray-bounds=` | 88 | 38 |
| `-Wstringop-truncation` | 21 | 17 |
| `-Wattribute-alias=` | 21 | 21 |
| `-Wstrict-aliasing` | 19 | 14 |
| `initialized and declared 'extern'` | 17 | 17 |
| `-Wunused-variable` | 12 | — |
| `-Wmaybe-uninitialized` | 9 | 7 |
| `-Wformat-overflow=` | 7 | — |
| `-Wunused-result` | 5 | — |
| `-Wmismatched-new-delete` | 4 | 3 |
| `-Wclass-memaccess` | 4 | — |
| `operator new must not return NULL` | 3 | 3 |
| `-Wunused-but-set-variable` | 3 | — |
| `-Wnonnull` | 2 | 2 |
| `-Wformat-truncation=` | 2 | 2 |
| `-Wstringop-overread` | 1 | 1 |

Kelas yang sudah divonis di triase (kosmetik/intensional/quirk
TERAMATI) tidak diulang di sini. Yang **baru terlihat** karena
`-Wall`+codegen `-O3` dan belum divonis — bahan triase lanjutan,
bukan difix di tugas ini:

- `-Warray-bounds=` 88/38, terpusat `Core/Entity.cpp:435` (14×),
  `Renderer/EmuLighting.cpp:47-53` (30×).
- `-Wmaybe-uninitialized` 9/7, mis. `library/libpng/L12Png.cpp:1097`,
  `Task/TaskGangHassleVehicle.cpp:554`, `Task/Formation.cpp:118`.
  (Triase mencatat nol, dengan catatan metode `-fsyntax-only`.)
- `-Wstringop-truncation` 21/17, terpusat
  `Vehicles/HandlingDataMgr.cpp:96` (5×).
- `-Wstrict-aliasing` 19/14, terpusat
  `ModelInfo/VehicleModelInfo.cpp` (10×).
- `-Wmismatched-new-delete` 4/3: `Vehicles/CarCtrl.cpp:860`,
  `Vehicles/Heli.cpp:335,340`.
- Satu-satunya `-Wsign-compare` yang teramati ada di test
  (`tests/test_lib_l47_zlib.cpp:165`), bukan di `source/`.

`tests/` secara keseluruhan belum dihitung ulang (hanya 5 target
sampel di atas; build penuh 1.314 target test di luar cakupan
tugas ini). Angka penuh akan muncul alami pada build host bersih
berikutnya, sekarang tanpa 87% noise `invalid-offsetof`.

## Status tree

`git diff --stat`: `CMakeLists.txt` +12. Berkas ini belum
di-commit. (`device-test/proposals/batch10/never-defined.md`
untracked di tree yang sama adalah milik worker lain, bukan
tugas ini.)
