# Batch27 — `png_error` noreturn terakhir: `RtPng.cpp:94`

Tanggal: 2026-12-19 ±07:21 WIB. Host saja, tidak ada commit/push,
ledger/TARGET/samptest tidak disentuh, verified tidak naik. Basis:
HEAD `95948c3` + sisa scope `proposals/batch26/png-noreturn-rest.md`
§Sisa (satu deklarasi plain di luar `source/library/libpng/`).
File untracked worker paralel (`device-test/tools/sanitizer-*`)
bukan milik worker ini.

## Kesimpulan (TERAMATI)

- **DITERAPKAN**: `[[noreturn]]` pada deklarasi `png_error`
  `source/game/Renderer/RtPng.cpp:94` (0x290434, sama dengan
  deklarasi libpng L12/L14/L17 dan definisi `L18PngRead.cpp:121`
  yang berakhir `png_longjmp` tanpa syarat — bukti batch26).
  Stub `tests/test_rt_png.cpp` throw `PngError{msg ? msg : ""}`
  persis pola batch26 (L14/L17).
- Dengan ini **tidak ada lagi deklarasi/definisi `void png_error`
  plain di `source/`+`tests/`**: `grep -rn "void png_error" source
  tests --include='*.cpp' --include='*.h' | grep -v noreturn`
  kosong (exit 1). Rangkaian batch24→26→27 tertutup.
- Kedua call site (`PNGWrite`/`PNGRead`, `png_error(png_ptr,
  nullptr)` saat `io_ptr` null) sebelumnya **tidak pernah
  terlatih test** — stub lama hanya mencatat ke
  `g_pngErrorMsg`/`g_pngErrorNull` yang tidak pernah di-CHECK.
  Blok test baru menangkap callback write/read dari jalur sukses
  lalu memanggilnya dengan `io_ptr == nullptr`: keduanya throw,
  pesan kosong (quirk pesan nullptr), log `pngError;pngError`.
  Ini cakupan baru, bukan sekadar ganti stub.
- **ctest subset terkait 10/10 lulus** (`test_rt_png` + 9 libpng
  l12–l20), kedua TU compile `-Wall -Wextra` 0 warning sebelum
  dan sesudah, arm64 NDK 26.2 TU source exit 0, 0 warning.

## Perubahan (2 file)

| File | Perubahan |
|---|---|
| `source/game/Renderer/RtPng.cpp:94-97` | Komentar TERAMATI (definisi L18, 0x290434) + `[[noreturn]] void png_error(...)` |
| `tests/test_rt_png.cpp` | `g_pngErrorMsg`/`g_pngErrorNull` dihapus → `struct PngError{std::string message;}`; stub `[[noreturn]]` throw (log `pngError` dipertahankan); blok try/catch baru untuk `PNGWrite`+`PNGRead` null-`io_ptr` (+2 CHECK `threw`, +2 CHECK pesan kosong, +1 CHECK log) |

Tidak ada konsumen lain deklarasi ini (deklarasi lokal di dalam
`extern "C"` RtPng.cpp, bukan header), jadi tidak ada stub return
lain yang jadi UB. `RtPng.h` tidak diubah (komentarnya soal
`png_error(png_ptr, nullptr)` tetap akurat).

## Verifikasi (TERAMATI)

```sh
c++ -O3 -DNDEBUG -std=gnu++17 -Isource -Wall -Wextra \
    -Wno-invalid-offsetof -c source/game/Renderer/RtPng.cpp
c++ -O3 -DNDEBUG -std=gnu++17 -Isource -Wall -Wextra \
    -Wno-invalid-offsetof -c tests/test_rt_png.cpp
cmake --build build-host -j4 --target test_rt_png \
    test_lib_l{12,13,14,15,16,17,18,19,20}_libpng
ctest --test-dir build-host -R 'rt_png|libpng' --output-on-failure
~/Android/Sdk/ndk/26.2.11394342/.../aarch64-linux-android26-clang++ \
    -O2 -std=gnu++17 -Isource -Wall -Wextra -Wno-invalid-offsetof \
    -c source/game/Renderer/RtPng.cpp
```

| TU | warning sebelum → sesudah | objek sebelum → sesudah |
|---|---|---|
| `RtPng.cpp` | 0 → **0** | 11.360 → 11.328 B (−32); SHA-256 `baadd40e…` → `35f774ff…` |
| `test_rt_png.cpp` | 0 → **0** | exit 0 |

- Bukan nol-codegen (diterima, pola batch24/26): objek menyusut
  32 B (jalur return sesudah `png_error` di PNGWrite/PNGRead
  tereliminasi).
- ctest `-R 'rt_png|libpng'`: **10/10 Passed**, 0,25 dtk. Binary
  langsung: `test_rt_png: all checks passed`, exit 0.
- arm64 (NDK 26.2, `-O2 -Wall -Wextra`): exit 0, 0 warning.
- ctest penuh tidak dijalankan worker ini (subset terkait sesuai
  tugas; tree bergerak oleh worker paralel — integrator
  menjalankan ctest penuh saat integrasi).

## Sisa & rekomendasi integrator

- Sisa deklarasi `png_error` plain: **tidak ada** (grep di atas).
  Yang sengaja tetap plain dari batch26 (`png_chunk_benign_error`
  / `png_app_error` / `png_benign_error`, kondisional) tidak
  berubah.
- Integrator: commit 2 file di atas + file ini; ctest penuh;
  verified tidak berubah (host saja).
