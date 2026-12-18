# Batch24 — `png_error` noreturn L12/L19 (stub throw seperti L15/L16/L20)

Tanggal: 2026-12-19 ±06:07–06:10 WIB. Host saja, ADB mati, tidak ada
commit/push, verified tidak naik. Basis: HEAD `0fb8b60` +
`device-test/proposals/batch23/warnings-p3.md` §4 (paket terpisah
yang diusulkan di sana: stub throw + sesuaikan CHECK + terima
perubahan codegen). File worker paralel (`RUN-PLAN-BATCH.md`,
`proposals/batch24/inventory-refresh.md`, `remaining-queue.md`)
tidak disentuh worker ini.

## Kesimpulan (TERAMATI)

- **DITERAPKAN penuh untuk L12+L19**: deklarasi `[[noreturn]]` di
  kedua header, stub test throw `PngError{message}` persis pola
  L15 (`test_lib_l15:137`) / L20 (`test_lib_l20:42`), semua
  CHECK-sesudah-error diubah jadi try/catch dengan pemeriksaan
  pesan yang sama atau lebih ketat (prefix → equality di L19 gamma).
- **`-Wmaybe-uninitialized` hilang**: `L12Png.cpp:1097`
  (`red`/`green`) 2 → **0**; kedua TU source dan kedua TU test
  compile `-Wall -Wextra` exit 0, **0 warning**.
- **ctest subset libpng 9/9 lulus** (L12–L20 semua chunk libpng),
  target `gtarev` rebuild exit 0.
- **Bukan nol-codegen** (sudah diketahui batch23, diterima paket
  ini): objek L12 74.528 → 73.184 byte, L19 47.264 → 47.880 byte.
  Semantik asli memang noreturn (longjmp/abort — bukti device-test
  lama: `test_lib2.cpp` "png_error abort tanpa handler",
  `test_wave15_lib.cpp` "png_error longjmp"), jadi ini hardening
  jujur, bukan kosmetik.

## Perubahan (4 file)

| File | Perubahan |
|---|---|
| `source/library/libpng/L12Png.h:487-489` | Komentar TERAMATI (pola `L15PngSet.h:335-337`) + `[[noreturn]] void png_error(...); // 0x290434` |
| `source/library/libpng/L19PngRtran.h:171-173` | Idem `[[noreturn]] void png_error(l19::Png*, const char*);` |
| `tests/test_lib_l12_libpng.cpp` | `g_last_error` dihapus → `struct PngError{std::string message;}`; stub `[[noreturn]] … { throw PngError{msg}; }`; 4 situs CHECK jadi try/catch (tabel bawah) |
| `tests/test_lib_l19_libpng.cpp` | `struct PngError` ditambah; stub throw (vektor `errors` kini hanya merekam `png_fixed_error`, dicatat di komentar header file); 4 situs CHECK jadi try/catch |

Tidak ada `.cpp` source yang diubah: `return;` sesudah `png_error`
di L19 (mis. `png_do_read_transformations`) kini unreachable secara
tipe, dibiarkan apa adanya (menghapusnya = churn tanpa bukti baru).
Konsumen header L12/L19 di tree hanya kedua test itu sendiri
(grep `L12Png.h|L19PngRtran.h` di `source/ tests/ device-test/`:
selain komentar, hanya 2 test tersebut), jadi tidak ada stub
return lain yang jadi UB oleh deklarasi baru.

### Situs test yang disesuaikan

L12 (pesan dicek equality, sama seperti CHECK lama):

| Situs | Pemicu | Pesan |
|---|---|---|
| sig bytes | `png_set_sig_bytes(&p, 9)` | `Too many bytes for PNG signature` |
| IHDR valid | `png_check_IHDR(…,64,64,8,2,…)` | tidak throw (`CHECK(!threw)`, pengganti `g_last_error.empty()`) |
| IHDR invalid ×2 | width 0; bit_depth 3 | `Invalid IHDR data` |
| data_freer | `png_data_freer(&p,&info,7,0)` | `Unknown freer parameter in png_data_freer` |

L19:

| Situs | Pemicu | Pesan (kini equality) |
|---|---|---|
| alpha mode | `png_set_alpha_mode_fixed(r,9,100000)` | `invalid alpha mode` (lama: hanya `!errors.empty()`) |
| gamma | `png_set_gamma_fixed(r,100000,0)` | `invalid file gamma in png_set_gamma` (lama: prefix `invalid file gamma`) |
| row NULL | `png_do_read_transformations` tanpa `row_buf` | `NULL row buffer` (lama: `errors.size()==before+1`) |
| row uninitialized | `flags=0x4000` + `row_buf` terisi | `Uninitialized row` (lama: `before+2`) |

Jumlah CHECK tidak berubah (L12 tetap melaporkan **98 checks**).

## Verifikasi (TERAMATI)

```sh
# flag persis batch23 (build-host + -Wextra), objek/log ke /tmp/b24
c++ -O3 -DNDEBUG -std=gnu++17 -Isource -Wall -Wextra \
    -Wno-invalid-offsetof -c source/library/libpng/<L12Png|L19PngRtran>.cpp
cmake --build build-host -j4 --target test_lib_l{12,13,14,15,16,17,18,19,20}_libpng
ctest --test-dir build-host -R libpng --output-on-failure
cmake --build build-host -j4 --target gtarev
```

| TU | warning sebelum → sesudah | maybe-uninit | objek sebelum → sesudah |
|---|---|---|---|
| `L12Png.cpp` | 2 → **0** | 2 → **0** | 74.528 → 73.184 B; SHA-256 `6723297b…` → `6c955a40…` (persis eksperimen /tmp batch23 §4) |
| `L19PngRtran.cpp` | 0 → **0** | 0 → 0 | 47.264 → 47.880 B; SHA-256 `5f1dcce0…` → `d018a1be…` |
| `test_lib_l12_libpng.cpp` | — → **0** | — | exit 0 |
| `test_lib_l19_libpng.cpp` | — → **0** | — | exit 0 |

- ctest `-R libpng`: **9/9 Passed** (l12, l13, l14, l15, l16, l17,
  l18, l19, l20), 0,13 dtk. Binary langsung:
  `test_lib_l12_libpng: 98 checks passed`,
  `test_lib_l19_libpng: all checks passed`, exit 0 keduanya.
- `gtarev`: hanya 2 objek L12/L19 dibangun ulang + arsip ulang,
  exit 0, ukuran objek sama dengan kompilasi manual di atas.
- Kompilasi arm64 (NDK 26.2 `aarch64-linux-android26-clang++`,
  `-O2 -Wall -Wextra`) kedua TU source: exit 0, 0 warning.
- ctest penuh tidak dijalankan worker ini (subset libpng sesuai
  tugas; tree bergerak oleh worker paralel — integrator menjalankan
  ctest penuh saat integrasi).

## Sisa & rekomendasi integrator

- Di luar paket ini (tidak disentuh, keputusan terpisah bila mau):
  deklarasi `png_error` belum noreturn tersisa di
  `L14PngRutil.h:345` dan deklarasi lokal `L17PngWutil.cpp:20`,
  stub test-nya masih return (`test_lib_l14:69`, `test_lib_l17:46`)
  — pola penerapan yang sama persis berlaku, tapi tidak ada warning
  maybe-uninitialized yang menuntutnya saat ini.
- Integrator: commit 4 file di atas + file ini; ctest penuh;
  verified tidak berubah (host saja, tanpa perangkat).
