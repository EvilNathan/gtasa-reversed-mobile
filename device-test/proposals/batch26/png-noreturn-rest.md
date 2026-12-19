# Batch26 — `png_error` noreturn sisa L14/L17 (+ `png_chunk_error` L14)

Tanggal: 2026-12-19 ±06:56–06:58 WIB. Host saja, tidak ada commit/push,
ledger/TARGET/samptest tidak disentuh, verified tidak naik. Basis:
HEAD `8ca9e6d` + sisa batch24 (`proposals/batch24/png-noreturn.md`
§Sisa: deklarasi `L14PngRutil.h:345` + lokal `L17PngWutil.cpp:20`,
stub test masih return). File worker paralel di tree
(`source/game/Core/Entity.cpp`, `source/game/ModelInfo/VehicleModelInfo.cpp`,
`proposals/batch26/a2-*`, `asan-candidates.md`) bukan milik worker ini.

## Kesimpulan (TERAMATI)

- **DITERAPKAN**: `[[noreturn]]` pada deklarasi `png_error` L14 dan
  deklarasi lokal L17; stub kedua test throw `PngError{message}`
  persis pola L12/L15/L16/L19/L20. Dengan ini **semua** deklarasi
  `png_error` di `source/library/libpng/` sudah noreturn
  (grep `void png_error`: L12, L14, L15, L16, L17, L18, L19, L20).
- **Semantik longjmp terbukti konsisten dari definisi di tree
  sendiri**, bukan hanya fall-through call site: definisi asli
  `png_error` 0x290434 ada di `L18PngRead.cpp:121` — panggil
  `error_fn` bila ada, cetak, lalu `png_longjmp(png_ptr, 1)`
  (noreturn) **tanpa syarat**, jadi handler yang return pun tidak
  membuat `png_error` kembali. Alamat sama dengan deklarasi L17
  (0x290434) dan L12. Call site L14/L17 konsisten: fall-through
  (`png_get_uint_31` return uval sesudah error) atau `return;`
  guard yang kini unreachable secara tipe (dibiarkan, pola batch24).
- **Pendamping dalam header yang sama — `png_chunk_error` L14 juga
  dibuat noreturn.** Alasan: komentar lama header sendiri menyebut
  keduanya diasumsikan noreturn, dan definisinya di
  `L18PngRead.cpp:325` (`[[noreturn]]`, 0x290e48) berakhir di
  `png_error`; meninggalkannya plain = deklarasi yang diketahui
  salah tersisa di file yang sedang disentuh, dan stub test-nya
  berbagi `g_last_error` dengan `png_error`. Ini **di luar bunyi
  harfiah tugas** (`png_error` saja) — hunks-nya terpisah dan mudah
  di-revert integrator bila mau scope persis batch24, tapi maka
  3 situs test chunk-error ikut kembali ke stub return.
- Yang **sengaja tetap plain** (kondisional, bukan noreturn):
  `png_chunk_benign_error` / `png_app_error` / `png_benign_error`
  — definisi L18: mode benign-warn → `png_warning` lalu return,
  selain itu → `png_chunk_error`/`png_error`. Deklarasi plain
  mereka sudah benar.
- **ctest subset libpng 9/9 lulus**, kedua TU source + kedua TU test
  compile `-Wall -Wextra` 0 warning (sebelum juga 0 — tidak ada
  maybe-uninitialized yang disembuhkan di sini, murni hardening
  semantik), arm64 NDK 26.2 kedua TU source exit 0, 0 warning.

## Perubahan (4 file)

| File | Perubahan |
|---|---|
| `source/library/libpng/L14PngRutil.h:339-348` | Komentar TERAMATI (definisi L18) menggantikan "declarations stay plain…"; `[[noreturn]]` pada `png_error` + `png_chunk_error` |
| `source/library/libpng/L17PngWutil.cpp:20-21` | Komentar TERAMATI + `[[noreturn]] void png_error(...); // 0x290434` (deklarasi lokal, header L17 tidak mendeklarasikan `png_error`) |
| `tests/test_lib_l14_libpng.cpp` | `g_last_error` dihapus → `struct PngError{std::string message;}`; stub `png_error`+`png_chunk_error` throw; 5 situs CHECK jadi try/catch (tabel bawah) |
| `tests/test_lib_l17_libpng.cpp` | `g_errors` dihapus → `struct PngError`; stub throw; 4 situs error jadi try/catch, 2 cek `g_errors.empty()` pada jalur valid dihapus (jalur valid kini terbukti oleh tidak-throw + cek output yang sudah ada) |

Konsumen header L14/L17 di `source/`+`tests/` hanya TU-nya sendiri
dan kedua test itu (grep include), jadi tidak ada stub return lain
yang jadi UB oleh deklarasi baru. Tidak ada `.cpp` source selain
baris deklarasi L17 yang diubah.

### Situs test yang disesuaikan

L14 (pesan equality, sama seperti CHECK lama; +4 CHECK `threw`):

| Situs | Pemicu | Pesan | Jalur |
|---|---|---|---|
| uint_31 | `png_get_uint_31(&png, {0x80,0,0,0})` | `PNG unsigned integer out of range` | `png_error` |
| chunk name valid | `png_check_chunk_name(&png, "IHDR")` | tidak throw (`CHECK(!threw)`) | — |
| chunk name invalid | `png_check_chunk_name(&png, "I1DR")` | `invalid chunk type` | `png_chunk_error` |
| chunk length | `png_check_chunk_length(&png, 11)` max 10 | `chunk data is too large` | `png_chunk_error` |
| signature | `png_read_sig` byte {1..8} | `Not a PNG file` | `png_error` |
| IHDR ulang | `png_handle_IHDR` kedua | `out of place` | `png_chunk_error` |

Catatan: cek lama `png_get_uint_31(...) == 0x80000000u` hilang —
nilai return sesudah error memang tidak ada di semantik asli
(longjmp), jadi mempertahankannya = menguji stub, bukan original.

L17 (pesan kini equality; lama hanya `g_errors.size() == 1`, jadi
lebih ketat; +4 CHECK `threw`):

| Situs | Pemicu | Pesan |
|---|---|---|
| IHDR invalid | `png_write_IHDR(p,4,2,4,2,…)` | `Invalid bit depth for RGB image` |
| PLTE | `png_write_PLTE(p,pal,300)` | `Invalid number of colors in palette` |
| iTXt | `png_write_iTXt(p,3,…)` | `iTXt: invalid compression` |
| iCCP | `png_write_iCCP(p,"icc",nullptr,0)` | `No profile for iCCP chunk` |

## Verifikasi (TERAMATI)

```sh
c++ -O3 -DNDEBUG -std=gnu++17 -Isource -Wall -Wextra \
    -Wno-invalid-offsetof -c source/library/libpng/<L14PngRutil|L17PngWutil>.cpp
c++ -O3 -DNDEBUG -std=gnu++17 -Isource -Wall -Wextra \
    -Wno-invalid-offsetof -c tests/test_lib_l{14,17}_libpng.cpp
cmake --build build-host -j4 --target test_lib_l{12,13,14,15,16,17,18,19,20}_libpng
ctest --test-dir build-host -R libpng --output-on-failure
~/Android/Sdk/ndk/26.2.11394342/.../aarch64-linux-android26-clang++ \
    -O2 -std=gnu++17 -Isource -Wall -Wextra -Wno-invalid-offsetof \
    -c source/library/libpng/<L14PngRutil|L17PngWutil>.cpp
```

| TU | warning sebelum → sesudah | objek sebelum → sesudah |
|---|---|---|
| `L14PngRutil.cpp` | 0 → **0** | 61.752 → 60.928 B; SHA-256 `23175ab2…` → `cc02319d…` |
| `L17PngWutil.cpp` | 0 → **0** | 39.920 → 39.976 B; SHA-256 `142c990a…` → `d7ad63f9…` |
| `test_lib_l14_libpng.cpp` | — → **0** | exit 0 |
| `test_lib_l17_libpng.cpp` | — → **0** | exit 0 |

- Bukan nol-codegen (diterima, pola batch24): L14 menyusut 824 B
  (guard return sesudah error/chunk-error tereliminasi), L17
  tumbuh 56 B.
- ctest `-R libpng`: **9/9 Passed** (l12–l20), 0,50 dtk. Binary
  langsung: `test_lib_l14_libpng: all checks passed`,
  `test_lib_l17_libpng: ALL OK`, exit 0 keduanya.
- arm64 (NDK 26.2, `-O2 -Wall -Wextra`) kedua TU source: exit 0,
  0 warning.
- ctest penuh tidak dijalankan worker ini (subset libpng sesuai
  tugas; tree bergerak oleh worker paralel — integrator menjalankan
  ctest penuh saat integrasi).

## Sisa & rekomendasi integrator

- Di luar `source/library/libpng/` masih ada satu deklarasi
  `png_error` plain: `source/game/Renderer/RtPng.cpp:94` (0x290434,
  stub return di `tests/test_rt_png.cpp:337`). Semantik noreturn
  yang sama terbukti, tapi itu chunk game, bukan sisa batch24 —
  tidak disentuh; paket terpisah bila mau menutupnya.
- Integrator: commit 4 file di atas + file ini (putuskan soal
  hunk `png_chunk_error` — rekomendasi: ambil, buktinya definisi
  L18); ctest penuh; verified tidak berubah (host saja).
