# Proposal adapter A/B — LIBPNG READ (L18PngRead + L19PngRtran)

Worker 1/10 slice LIBRARY/CRT bagian 1. Draft kode: `png-read.cpp`
di direktori yang sama (17 case, grup `libpngread`). Status draft:
syntax-check lolos host g++ dan NDK clang arm64
(`-std=c++17 -fsyntax-only`), **belum** di-build ke APK, **belum**
dijalankan di perangkat. Tidak ada file bersama yang disentuh.

## 1. Cakupan (TERAMATI dari ledger)

Libpng total 438 fungsi (L12–L20), 196 `verified`, 242 `reversed`.
Kelompok ini L18+L19 = 100 fungsi, 36 sudah verified, **64 target**:

- L18PngRead: 54 fungsi, 2 verified (`png_safecat`,
  `png_set_error_fn`), **52 target**.
- L19PngRtran: 46 fungsi, 34 verified (semua setter transformasi
  sederhana + `png_do_*` kecil, sudah diuji `png_transform` di
  test_lib2.cpp), **12 target**.

Pola yang diikuti: `test_lib2.cpp` (fake `png_struct` 0x520 /
`png_info` 0x168 terseed identik, `c.pair()` per simbol, compare
struct utuh + resync), `test_lib_compress.cpp` (typedef lokal,
tanpa include header source; byte terkompresi tidak dibandingkan),
framework fork-per-case (timeout 25 dtk/case, loader.cpp), dan
konvensi RESULTS.md: simbol verified bila ada case yang
mendaftarkannya lulus — jadi simbol sengaja didaftarkan di
beberapa case kecil, bukan satu case raksasa.

## 2. Klasifikasi 64 fungsi

**A = bisa A/B langsung** (adapter memanggil fungsi itu sendiri di
kedua sisi, output/state dibandingkan). **P = parsial** (hanya
terjangkau lewat API di atasnya, atau cabang tertentu saja, atau
butuh asumsi layout/file). **N = tidak bisa.**

Hasil: **A 55, P 9, N 0.**

### A — error/format/longjmp L18 (23)

`png_error`, `png_format_number`, `png_warning`,
`png_warning_parameter`, `png_warning_parameter_unsigned`,
`png_warning_parameter_signed`, `png_formatted_warning`,
`png_benign_error`, `png_chunk_warning`, `png_chunk_error`,
`png_app_warning`, `png_app_error`, `png_format_buffer`,
`png_chunk_benign_error`, `png_chunk_report`, `png_fixed_error`,
`png_set_longjmp_fn`, `png_free_jmpbuf`, `png_longjmp`,
`png_get_error_ptr`, `png_safe_error`, `png_safe_warning`,
`png_safe_execute`.

Alasan: semua bisa dipanggil pada fake struct terseed
(error_fn/warning_fn/error_ptr di offset 0x118/0x120/0x128,
mode 0x164, flags 0x168, chunk_name 0x250). Fungsi noreturn
ditangkap setjmp adapter: `error_fn` adapter hanya mencatat pesan
lalu return, sehingga `png_error` lanjut ke `png_longjmp` sungguhan
— rantai itu yang diuji, bukan jalan pintas callback. Matriks
flags benign/app-warn/app-err (0x100000/0x200000/0x400000) ×
mode chunk-header menentukan warning-vs-error per fungsi.
`png_safe_*` butuh rakitan image+control+png (layout L18), tetap
panggilan langsung. `sizeof(jmp_buf)` bionic arm64 = 32 long =
0x100, persis `jmp_buf_local`, jadi `png_set_longjmp_fn` ukuran
normal mengambil jalur lokal (`jmp_buf_ptr == png_ptr`); ukuran
0x101/0x400 memaksa jalur heap — keduanya diuji, pointer
diklasifikasikan null/lokal/heap, tidak dibandingkan mentah.

### A — read core L18 (12)

`png_create_read_struct`, `png_create_read_struct_2`,
`png_read_info`, `png_read_update_info`, `png_start_read_image`,
`png_read_row`, `png_read_rows`, `png_read_image`, `png_read_end`,
`png_destroy_read_struct`, `png_set_read_status_fn`, `png_read_png`.

Alasan: decode PNG asli in-memory per sisi dengan callback IO
adapter (`png_set_read_fn`, sudah verified, hanya alat). Tiap sisi
punya png/info sendiri dari fungsi create sisi itu; yang
dibandingkan: tahap yang dicapai, log error/warning/status
(row,pass), field info + isi pointee (palette/trans_alpha/
background/gamma), dan byte piksel exact termasuk sentinel 0xA5
sesudah rowbytes (menangkap overrun). `create_2` diuji dengan
malloc/free pencatat + kegagalan alokasi sesudah N alokasi;
urutan ukuran alokasi dibandingkan persis.

### A — simplified L18 sebagian (9)

`png_image_begin_read_from_memory`, `png_image_begin_read_from_stdio`,
`png_image_read_init`, `png_image_memory_read`,
`png_image_finish_read`, `png_create_colormap_entry`,
`make_ga_colormap`, `make_rgb_colormap`, `decode_gamma`.

Alasan: begin/finish adalah API publik simplified; format keluar
di-set adapter di `image.format` sebelum finish untuk memaksa
jalur. `create_colormap_entry`/`make_*`/`decode_gamma` dipanggil
langsung dengan `png_image_display` rakitan (0x50, layout L18) +
rantai image→control→png palsu; encoding 0..4, format
alpha/color/linear/bgr/alpha-first, alpha tepi 0/1/128/254/255.
Stdio memakai `tmpfile()` per sisi.

### A — setter + state L19 (11)

`png_set_background_fixed`, `png_set_background`,
`png_set_alpha_mode_fixed`, `png_set_alpha_mode`,
`png_set_quantize`, `png_set_gamma_fixed`, `png_set_gamma`,
`png_set_rgb_to_gray_fixed`, `png_set_rgb_to_gray`,
`png_init_read_transformations`, `png_read_transform_info`.

Alasan: pola setter test_lib2 (fake struct, compare 0x520 utuh
sesudah normalisasi pointer). Nilai tepi: gamma
-100000/-50000/-2/-1/0/INT_MAX, alpha_mode -1..4, konflik
background↔alpha_mode, flags bit6 (sudah start) dengan/tanpa
app-err-warn, rgb_to_gray sebelum header (mode bit0), koefisien
di luar rentang, double NaN/1e30 pada varian non-fixed.
Quantize: num_palette × maximum_colors × full × histogram,
palette yang dimutasi + `quantize_index` (0x3b8) +
`palette_lookup` 0x8000 (0x3b0) dibandingkan isinya.
`init_read_transformations`/`read_transform_info` matriks
ct×bd×transformations×gamma/trans/palette pada fake struct,
plus lewat decode sungguhan di case transformasi.

### P — parsial (9)

| Fungsi | Kenapa parsial | Cara draft menjangkaunya |
|---|---|---|
| `png_do_read_transformations` | 10 KB, dispatch semua bit transformasi; jalur gamma/quantize/background butuh tabel pointer (gamma_table, gamma_16_table, palette_lookup) yang seeding fake-nya rapuh | Langsung untuk subset tanpa tabel (expand/strip/bgr/swap/packing/invert/gray/rgb_to_gray) + tidak langsung penuh lewat decode+setter. Integrator boleh tambah seeding tabel gamma untuk menaikkan jadi A |
| `png_image_read_header` | Internal; panggilan langsung butuh meniru isi opaque sesudah `read_init` (memory/read_fn) | Tidak langsung: setiap `begin_read_from_*` menjalankannya. Didaftarkan di case simplified_direct |
| `png_image_read_direct` | Internal, arg `display*` yang normalnya dibangun `finish_read` | Format non-colormap di finish (matriks ct/bd × format keluar × background) |
| `png_image_read_colormap` | idem | Format colormap (bit 8) di finish; ct 0/2/3/4/6 × bd |
| `png_image_read_colormapped` | idem, sesudah colormap | idem; processing 0..4 dipaksa kombinasi ct/format |
| `png_image_read_and_map` | Hanya processing 1..4 (GA/RGB/RGBA→colormap) | Format colormap dari file GA/RGB/RGBA |
| `png_image_read_composite` | Hanya bila alpha dibuang tanpa background (background_needed) | File RGBA/GA → format tanpa alpha, background null |
| `png_image_read_background` | Hanya compose==2 (rgb_to_gray + alpha) | File RGBA → format gray/GA; background ada/tidak |
| `png_image_begin_read_from_file` | Jalur valid butuh path yang bisa ditulis di sandbox app; adapter tidak menerima outDir dari Ctx | Jalur file-hilang + argumen invalid selalu; jalur valid TODO integrator (tulis PNG ke cache app `com.evilnathan.gtasareversed.test` atau lewatkan path) |

Tidak ada N: tidak ada fungsi kelompok ini yang butuh
render/audio/game state; semua state-nya png_struct/info/image
yang bisa dibangun adapter.

**Kejujuran pendaftaran simbol:** draft mendaftarkan fungsi P di
case yang memaksa cabangnya. Itu hanya sah bila cabang memang
terambil — integrator wajib memastikan dari hasil run pertama
(stage/pesan/entries/format) bahwa tiap cabang P benar-benar
jalan di kedua sisi; kalau ragu, keluarkan simbol itu dari daftar
case sampai ada bukti cabang (status tetap reversed, alasan
dicatat). Hal yang sama untuk `png_image_read_header`.

## 3. Desain adapter (png-read.cpp)

17 case grup `libpngread`, nama `pngread_*` (unik terhadap
case lib2 yang sudah ada):

1. `pngread_error_format` — format_number/warning_parameter*/
   formatted_warning/format_buffer/warning/chunk_warning/
   get_error_ptr. Termasuk `@9`/`@x` dan pesan awalan `#`.
2. `pngread_error_longjmp` — semua jalur error + set_longjmp_fn/
   free_jmpbuf/longjmp.
3. `pngread_safe_api` — safe_error/warning/execute.
4. `pngread_setters_bg_gamma`, 5. `pngread_setters_rgb_quant`,
   6. `pngread_transform_state` — setter/state L19 + do_* langsung.
7. `pngread_decode_identity` — 15 kombinasi ct/bd legal
   (gray 1/2/4/8/16, RGB 8/16, palette 1/2/4/8, GA 8/16,
   RGBA 8/16) × interlace × ukuran 1×1/13×7/31×17, filter 0–4
   bergilir, chunk opsional gAMA/sRGB/bKGD/sBIT/pHYs/tEXt/unknown
   ancillary, IDAT terpotong 1–6 potong, status_fn.
8. `pngread_decode_rows_image` — read_rows/read_image/update_info.
9. `pngread_decode_transforms` — expand, strip/scale 16,
   strip_alpha, gray_to_rgb, bgr, swap, packing, packswap, shift,
   filler, add_alpha, swap/invert alpha, invert_mono, background
   (gamma type 1/2, need_expand), gamma fixed (termasuk 16-bit),
   alpha_mode 0–3 + linear, rgb_to_gray action 1–3 + palette,
   quantize full/tidak — semua lewat decode sungguhan.
10. `pngread_read_png_custom_mem` — mask transformasi read_png,
    create_2 malloc kustom/gagal, versi salah/null, destroy null.
11. `pngread_corrupt` — sig rusak, truncasi di beberapa titik,
    CRC IDAT/ancillary rusak, unknown critical, IHDR tidak valid
    (ct=1, bd=3, w=0, interlace=2, RGB bd=4), filter byte 5,
    adler rusak. Yang dibandingkan tahap + pesan, bukan piksel
    parsial.
12. `pngread_simplified_probe` — **jalankan pertama, terisolasi**
    (lihat risiko layout di bawah) + read_init + memory_read.
13. `pngread_simplified_direct`, 14. `pngread_simplified_colormap`,
    15. `pngread_simplified_composite_bg` — matriks format keluar.
16. `pngread_colormap_entry_direct` — entry/make/decode_gamma
    langsung.
17. `pngread_simplified_stdio_file` — stdio tmpfile, file hilang,
    argumen invalid.

Pembangun PNG in-memory di adapter: chunk IHDR/PLTE/tRNS/gAMA/
sRGB/bKGD/sBIT/pHYs/tEXt/unknown, IDAT zlib **stored-block**
implementasi sendiri (CRC32/Adler32 sendiri), filter di-encode
sungguhan per row, Adam7 sub-image ter-pack termasuk sub-byte.
Sampel deterministik; alpha mencakup 0/1/127/254/255 terskala.
Oracle identitas: output decode tanpa transformasi dibandingkan
juga ke row ter-pack yang diharapkan — tanpa ini, bug builder
bisa membuat kedua sisi sama-sama error dan lolos palsu.
Varian deflate sungguhan (opsional): `compress2` hasil `c.pair()`
per sisi; byte terkompresi tidak dibandingkan (pola
test_lib_compress, reversed zlib delegasi platform).

## 4. Risiko utama

1. **Layout `png_image` INFERENSI.** L18 menaruh `opaque` di +0,
   `version` di +8 (beda dari png.h upstream). Kalau original
   sebenarnya version-dulu, semua case simplified adapter salah
   alamat dan bisa crash/menulis sampah. Mitigasi: case probe
   terisolasi membandingkan byte mentah image orig vs rev sesudah
   begin_from_memory (opaque dinormalisasi); jalankan itu dulu
   dengan filter nama case. Hal sama untuk `png_image_display`
   0x50 dan offset `png_control` (error_buf +0x10, memory +0x18).
2. **Interposisi simbol.** libdtrev link ke stub libGTASA.so:
   panggilan plain `png_*`/`compress`/`crc32` dari adapter akan
   masuk original di kedua sisi (A/B palsu yang selalu lulus).
   Draft tidak memanggil nama plain apa pun selain libc
   (setjmp/longjmp/malloc/tmpfile); semua png lewat `c.pair()`,
   CRC/Adler/zlib-stored buatan sendiri. Integrator jangan
   "menyederhanakan" ini.
3. **longjmp/setjmp.** Tanpa jmp_buf terpasang, jalur error
   abort = crash case (memblokir semua simbol case itu), bukan
   fail. Draft memasang setjmp sebelum setiap panggilan yang
   bisa error. Variabel lokal yang diubah sesudah setjmp harus
   volatile/di heap — draft memakai heap (`unique_ptr`) +
   volatile untuk penanda; jangan refactor sembarangan.
   `error_fn` yang return adalah disengaja (menguji png_longjmp);
   error_fn yang longjmp sendiri akan melewatkan png_longjmp.
4. **Normalisasi pointer.** Compare struct utuh harus
   menormalisasi: jmp_buf_local (0x0–0x100, state setjmp),
   zstream (0x170–0x230), dan semua field pointer (palette,
   trans_alpha, gamma tables, row_buf, quantize_*, fn internal
   zalloc/zfree yang sah beda orig/rev). Isi pointee dibandingkan
   terpisah. Daftar offset di `normalizePng()` mungkin perlu
   ditambah sesudah run pertama — beda pertama dilaporkan
   per offset oleh `exactMem`.
5. **Toleransi float framework.** `c.expectMem` menerima beda
   lane float32 dalam toleransi — untuk piksel itu bisa menutupi
   bug. Draft memakai `exactMem` sendiri untuk piksel/struct/
   colormap. Transformasi libpng integer/fixed-point, exact
   adalah ekspektasi benar; beda 1 LSB gamma adalah temuan,
   bukan near-miss.
6. **Shortcut berkomentar di source = target uji.** L18:
   `png_formatted_warning` cabang `@9`/non-digit,
   `png_image_read_direct` validasi format yang disederhanakan,
   `png_create_colormap_entry` premultiply (komentar: binary
   premultiply di domain linear untuk 16-bit), 
   `png_image_read_colormap` cabang ekuivalen bukan transkripsi.
   Matriks draft sengaja menembak titik-titik itu (format
   linear+alpha, `@9`, colormap semua ct). Kegagalan di sana
   kemungkinan besar bug reversed sungguhan, bukan adapter.
7. **Atribusi kegagalan.** Decode rev memakai rev L14 (rutil:
   handle_*, filter, IDAT) dan rev zlib inflate (delegasi
   platform) — kegagalan decode belum tentu L18/L19. Case
   dipecah per keluarga supaya triase bisa memisahkan; bandingkan
   dengan hasil slice L14/zlib worker lain sebelum menyimpulkan.
8. **color_16 index.** L18: `index` u8+pad; L19: u16. Offset
   red/green/blue/gray sama. Draft memakai byte mentah 10 byte
   termasuk index 300 — kalau original memperlakukan index
   sebagai u8, beda akan terlihat di background tersimpan.
9. **Timeout 25 dtk/case.** Matriks simplified (±160–200 decode
   kecil ×2 sisi) dan quantize full (lookup 0x8000 ×
   maximum_colors, kombinasi 256/256 paling berat) adalah yang
   terdekat ke batas. Kalau timeout: pecah case quantize per
   full/maximum_colors dan simplified per ct, simbol yang sama
   didaftarkan di tiap pecahan.
10. **Kepemilikan FILE*.** `begin_from_stdio`: owned_file=0,
    finish/free tidak fclose — adapter yang fclose sesudahnya.
    `begin_from_file`: owned_file=1, free yang fclose — adapter
    jangan fclose. Tertukar = double-close crash.
11. **Leak disengaja.** Beberapa rig (probe, quantize, safe_api)
    membocorkan alokasi di child fork. Aman karena fork-per-case;
    jangan pindahkan pola ini ke kode non-fork.
12. **Builder Adam7/sub-byte** adalah kode adapter yang paling
    rawan salah; oracle identitas + stage==5 original adalah
    penjaganya. Kalau original gagal stage di kombinasi tertentu
    tapi rev sama, curigai builder dulu, bukan libpng.

## 5. Langkah integrasi (untuk integrator)

1. Pindahkan `png-read.cpp` → `device-test/native/tests/
   test_lib_png_read.cpp`; ubah include jadi `../framework.h`.
2. Jalankan `tools/gen_includes.py` (cek nama case unik), build
   APK seperti biasa, run filter `pngread_simplified_probe` dulu.
   Kalau layout probe gagal: berhenti, perbaiki layout/adapter
   simplified sebelum run sisanya.
3. Run filter grup `libpngread`. Triase per case; pecah case
   yang crash/timeout (simbol sama di tiap pecahan).
4. Verifikasi cabang P (bagian 2) sebelum membiarkan simbolnya
   naik verified; lengkapi jalur valid `begin_from_file` bila
   path tulis tersedia.
5. TODO yang ditandai di draft: seeding tabel gamma untuk
   `png_do_read_transformations` langsung, varian builder
   palette-index-di-luar-PLTE, dribble read callback 1 byte
   (butuh read_fn yang mengembalikan parsial — libpng
   mengharapkan tepat n byte, jadi uji lewat potongan IDAT dan
   `png_image_memory_read` saja), user transform fn callback.

## 6. Ringkasan angka

- Kelompok: 100 fungsi (L18 54 + L19 46), sudah verified 36,
  target **64**.
- Klasifikasi target: **A/B langsung 55, parsial 9, tidak bisa 0**.
- Draft: 17 case, semua 64 simbol target terdaftar minimal di
  satu case (dicek mekanis terhadap ledger), tidak ada simbol
  helper/verified yang ikut terdaftar.
- Risiko terbesar: layout png_image INFERENSI, interposisi
  simbol plain, longjmp tanpa jmp_buf, shortcut berkomentar di
  colormap/direct/premultiply.
