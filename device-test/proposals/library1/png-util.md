# Proposal adapter A/B — LIBPNG util internal (Worker 3/10, slice LIBRARY/CRT-1)

Chunk: `source/library/libpng/L12Png.*`, `L14PngRutil.*`, `L17PngWutil.*`,
`L20PngMisc.*`. Draft kode: `png-util.cpp` di folder ini (belum dikompilasi,
belum dijalankan di perangkat — BELUM TERBUKTI sampai integrator menjalankannya).

## 1. Cakupan (TERAMATI dari ledger)

`ledger/functions-arm64.csv`: libpng total 438 fungsi, 242 `reversed`
(belum-verified), 196 `verified`. Slice ini menyumbang **138** dari 242 itu:

| Chunk | Total | Verified | Belum-verified (slice ini) |
|---|---:|---:|---:|
| L12Png (png.c) | 65 | 39 | 26 |
| L14PngRutil (pngrutil.c) | 50 | 0 | 50 |
| L17PngWutil (pngwutil.c) | 37 | 1 | 36 |
| L20PngMisc (pngmem/pread/rio/wio/wtran) | 40 | 14 | 26 |
| **Jumlah slice** | **192** | **54** | **138** |

Sisa 104 belum-verified libpng ada di L16PngWrite (40), L18PngRead (52),
L19PngRtran (12) — bukan slice ini, tetapi jadi dependensi (lihat §6).
Catatan versi: header L12/L14/L17 menyatakan kode tertanam libpng 1.6.34
(bukan 1.0.12 seperti path DWARF); L20 masih berlabel 1.0.12. Semua simbol
slice ini C linkage, nama mangled = nama polos, jadi `c.pair("png_...", o, r)`
langsung bekerja seperti adapter png yang sudah ada.

Yang sudah verified dan jadi fondasi: getter L13 (65/65), setter L15 (41/41),
`png_do_expand`/`png_do_gray_to_rgb` (expand palette/gray, L19), CRC
`png_reset_crc`/`png_calculate_crc`, alokasi `png_malloc*`/`png_free*`/
`png_calloc`, `png_set_error_fn`/`png_set_mem_fn`/`png_set_read_fn`,
`png_save_uint_32`, `png_sig_cmp`, `png_zalloc`/`png_zfree`. Jadi
"expand palette" yang disebut tugas sudah tertutup di L19; di slice ini
palette hanya lewat `png_handle_PLTE`, `png_write_PLTE`, `png_free_data`.

## 2. Pola yang sudah terbukti (test_lib2.cpp) dan celahnya

Adapter png yang ada (`png_get_fields`, `png_get_chunks`, `png_set_fields`,
`png_set_alloc`, `png_transform`, `png_misc_*`) memakai:

- `png_struct_def` mentah 0x520 + `png_info_def` 0x168 di-seed identik
  (`seedPng`), pointer sentinel bersama agar getter pointer dibandingkan
  persis, alokasi per-sisi di-mask (`expectMemMasked`) + isi dibandingkan,
  `resync` sesudah tiap langkah, case di-split (seg/sub, varian per-simbol)
  agar satu crash tidak memblokir simbol lain (RESULTS.md wave 5–13).
- `flags |= 0x700000` (benign/app-warn/app-error) agar error lunak jadi
  warning.
- **Jalur `png_error` sengaja dihindari**: komentar di test_lib2 berulang
  kali mencatat "png_error abort tanpa jmpbuf" (mis. `png_malloc(0)`,
  `png_set_sig_bytes(>8)`, `png_data_freer(freer=0)`). Tanpa error handler,
  `png_error` (L18) mencetak lalu `png_longjmp` → `abort()` karena
  `longjmp_fn`/`jmp_buf_ptr` kosong.
- Tidak ada adapter yang memasang `read_data_fn`/`write_data_fn` sungguhan,
  sehingga seluruh handler chunk (L14) dan writer chunk (L17) — 86 dari 138
  fungsi slice ini — belum pernah dipanggil langsung. `test_lib_media.cpp`
  tidak menyentuh png sama sekali (mpg123/OpenAL/OSWrapper).

## 3. Kunci draft ini: error capture + MemIO

Dua tambahan kecil membuka hampir semua slice untuk panggilan langsung:

1. **error_fn/warning_fn kustom** (offset 0x118/0x120, `error_ptr` 0x128
   menunjuk state per-sisi). `png_error` memanggil `error_fn` lebih dulu;
   adapter mencatat pesan lalu `longjmp` ke `setjmp` adapter. Jalur error
   jadi bisa dibandingkan (pesan persis + state struct saat throw +
   warning yang mendahului), bukan dihindari. Syarat: jangan uji
   `png_error` dengan `png_ptr == nullptr` (error_fn tidak dipanggil →
   abort; itu jalur tidak-bisa, lihat §5).
2. **MemIO**: `read_data_fn` (0x138)/`write_data_fn` (0x130)/
   `output_flush_fn` (0x2c8) menunjuk callback adapter, `io_ptr` (0x140)
   menunjuk buffer per-sisi. Handler membaca `[data][crc]` dari memori,
   writer menulis chunk utuh ke memori; output dibandingkan byte-per-byte
   termasuk CRC. Callback baca saat EOF mengisi nol + mencatat short-read
   (jangan `png_error` dari callback — itu mengubah semantik yang diuji).

Seed dasar (`seedUtil` di draft): mode `0x8000` (chunk header), flags
`0x700000`, `zbuffer_size=8192`, parameter zlib IDAT+text
(level 6/method 8/wbits 15/mem 8/strategy 0), user limits
1.000.000/1.000.000, `chunk_cache_max=1000`, `chunk_malloc_max=8.000.000`,
`IDAT_read_size=0x2000`, `mng_features_permitted=1`, info 4×3 RGBA8.
Ini **bukan** struct hasil `png_create_read/write_struct` (L16/L18, belum
verified): field yang tidak di-seed bernilai 0, jadi tiap kasus wajib
men-seed field yang dibaca fungsinya (color_type/bit_depth png di
0x29f/0x2a0 untuk tRNS/bKGD/sBIT, `num_palette` info untuk hIST, dst).
Klaim jujurnya: A/B langsung atas state ter-seed, sama seperti bukti
getter/setter yang sudah diterima sebagai `verified`.

Pembantu masukan tanpa bergantung sisi mana pun: CRC32 PNG dan adler32
dihitung lokal di adapter (jangan link `crc32`/`deflate` — simbol rev_
terprefix, yang ter-resolve bisa zlib sistem), chunk dibangun
`[len][name][data][crc]`, dan stream zlib *stored* (header `78 01` + blok
tanpa kompresi + adler) untuk masukan inflate iCCP/zTXt/iTXt/IDAT.

## 4. Klasifikasi 138 fungsi

**BISA langsung (108)** — dipanggil `orig`/`rev_` dengan seed §3,
hasil/state/output deterministik:

- L12 (22): `png_create_png_struct`, `png_create_info_struct`,
  `png_destroy_info_struct`, `png_free_data`, `png_reset_zstream`,
  `png_zstream_error`, `png_colorspace_set_gamma`,
  `png_colorspace_sync_info`, `png_colorspace_sync`,
  `png_colorspace_set_chromaticities`, `png_colorspace_set_endpoints`,
  `png_colorspace_set_sRGB`, `png_icc_profile_error`,
  `png_icc_check_header`, `png_icc_check_tag_table`, `png_icc_set_sRGB`,
  `png_colorspace_set_ICC`, `png_colorspace_set_rgb_coefficients`,
  `png_check_IHDR`, `png_destroy_gamma_table`, `png_build_16bit_table`,
  `png_xy_from_XYZ`.
- L14 (39): `png_get_uint_31`, `png_get_uint_32`, `png_get_int_32`,
  `png_get_uint_16`, `png_read_sig`, `png_read_chunk_header`,
  `png_check_chunk_name`, `png_check_chunk_length`, `png_crc_read`,
  `png_crc_finish`, `png_crc_error`, `png_handle_IHDR`, `png_handle_PLTE`,
  `png_handle_IEND`, `png_handle_gAMA`, `png_handle_sBIT`,
  `png_handle_cHRM`, `png_handle_sRGB`, `png_handle_sPLT`,
  `png_handle_tRNS`, `png_handle_bKGD`, `png_handle_eXIf`,
  `png_handle_hIST`, `png_handle_pHYs`, `png_handle_oFFs`,
  `png_handle_pCAL`, `png_handle_sCAL`, `png_handle_tIME`,
  `png_handle_tEXt`, `png_handle_unknown`, `png_cache_unknown_chunk`,
  `png_combine_row`, `png_do_read_interlace`, `png_read_filter_row`,
  `png_read_filter_row_sub`, `png_read_filter_row_up`,
  `png_read_filter_row_avg`, `png_read_filter_row_paeth_1byte_pixel`,
  `png_read_filter_row_paeth_multibyte_pixel`.
- L17 (28): `png_save_uint_16`, `png_write_sig`, `png_write_chunk_start`,
  `png_write_chunk_data`, `png_write_chunk_end`, `png_write_chunk`,
  `png_free_buffer_list`, `png_write_IHDR`, `png_write_PLTE`,
  `png_image_size`, `png_write_IEND`, `png_write_gAMA_fixed`,
  `png_write_sRGB`, `png_write_sPLT`, `png_write_sBIT`,
  `png_write_cHRM_fixed`, `png_write_tRNS`, `png_write_bKGD`,
  `png_write_eXIf`, `png_write_hIST`, `png_write_tEXt`, `png_write_oFFs`,
  `png_write_pCAL`, `png_write_sCAL_s`, `png_write_pHYs`, `png_write_tIME`,
  `png_write_start_row`, `png_do_write_interlace`.
- L20 (19): `png_destroy_png_struct`, `png_push_restore_buffer`,
  `png_process_data_pause`, `png_push_save_buffer`,
  `png_process_data_skip`, `png_push_read_sig`, `png_push_fill_buffer`,
  `png_push_have_end`, `png_push_have_info`, `png_push_have_row`,
  `png_progressive_combine_row`, `png_read_data`,
  `png_default_read_data`, `png_write_data`, `png_default_write_data`,
  `png_flush`, `png_default_flush`, `png_set_write_fn`,
  `png_do_write_transformations`.

Catatan per kelompok BISA:

- *Murni tanpa struct*: `png_get_uint_32/int_32/uint_16`,
  `png_save_uint_16`, `png_xy_from_XYZ`, lima `png_read_filter_row_*`,
  `png_do_read/write_interlace` (row_info 0x18 saja). Variasikan
  pixel_depth 1/2/4/8/16/24/32/64 dan pass Adam7 0–6; filter sub-byte
  (paeth/avg) paling rawan beda.
- *Chunk read*: handler menerima `length` dan membaca data+CRC sendiri;
  beri `[data][crc]`, set `chunk_name` (0x250) sesuai handler. Kasus wajib:
  data valid, length terpotong, CRC rusak (uji flags benign vs tidak),
  length 0, duplikat. `png_crc_finish(skip)` uji skip 0/sebagian/melebihi.
  `png_read_chunk_header` ret=length + state chunk_name/crc/io_state.
- *Chunk write*: output MemIO byte-per-byte; `png_write_IHDR` juga menguji
  validasi error + `sig_bytes`/`mode`; `png_write_start_row` alokasi
  row_buf/try_row/tst_row/prev_row di-mask, isi prev_row (calloc) dan
  `row_buf[0]` dibandingkan; `png_free_buffer_list` bangun rantai
  `png_compression_buffer` manual per sisi.
- *Colorspace/ICC*: colorspace 0x4c di png+0x4d0/info+0x34 atau buffer
  lepas; profil ICC minimal 132 byte seperti kasus `png_set_alloc`
  (mntr/RGB/XYZ/acsp) + varian rusak per field agar
  `png_icc_profile_error` terpicu dan pesannya dibandingkan.
  `png_icc_set_sRGB` membaca adler/crc profil — beri profil konsisten.
- *Gamma*: `png_build_16bit_table` gamma_shift 0–7, bandingkan isi tabel
  (segments×256 u16); cleanup sekaligus menguji `png_destroy_gamma_table`
  (termasuk quirk gamma_shift=31). `png_zstream_error` murni tabel pesan
  (msg sudah terisi → no-op; err −7..2).
- *Create/destroy/free*: `png_create_png_struct` bandingkan struct hasil
  dengan mask zalloc/zfree/opaque (alamat fn per-sisi sah beda), versi
  salah → nullptr; bebas-kan hasil dengan `free()` biasa, jangan panggil
  destroy slice lain di case ini. `png_free_data`/`png_destroy_info_struct`:
  alokasi milik masing-masing sisi (pola `png_set_alloc`), free_mask ×
  free_me × num (−1 dan indeks; quirk text hanya key yang dibebaskan).
  `png_destroy_png_struct`: free_fn pencatat — argumen pertamanya alamat
  salinan stack (TERAMATI di L20), jangan dibandingkan sebagai pointer;
  uji jmp_buf_size 0 vs terisi.
- *I/O default*: `png_default_read_data/write_data/flush` dengan
  `io_ptr = tmpfile()` per sisi (FILE* asli); `png_read_data/write_data/
  flush` uji callback terisi vs null (null → default). `png_set_write_fn`
  murni penulisan field + warning bila write fn null.
- *Transformasi tulis*: `png_do_write_transformations` row di `row_buf+1`,
  bit transformations satu-satu + kombinasi, user transform pencatat.
  `png_combine_row`: transformed_pixel_depth 1/2/4/8/16/32, pass 0–6,
  display 0/1, info_rowbytes cocok/tidak (jalur error).
  `png_read_filter_row`: filter 0–4 + tak dikenal (error).

**PARSIAL (30)** — tetap dipanggil langsung, tetapi cakupan/dependensinya
harus dilabeli parsial di RESULTS/ledger notes, bukan diklaim penuh:

- L12 (4): `png_build_gamma_table` (alokasi banyak tabel + `pow`;
  bandingkan isi tabel ter-mask, bit_depth 8/16, gamma signifikan/tidak —
  jalur OOM hanya via malloc_fn gagal), `png_image_free`,
  `png_image_free_function`, `png_image_error` (dependensi
  `png_safe_execute` + `png_destroy_read/write_struct` slice L16/L18 yang
  belum verified; jalur trivial opaque=null/error_buf terisi terpisah dari
  jalur penuh, owned_file memakai tmpfile per sisi).
- L14 (11): `png_handle_iCCP`, `png_inflate_claim`, `png_inflate_read`,
  `png_handle_zTXt`, `png_decompress_chunk`, `png_handle_iTXt`,
  `png_read_IDAT_data`, `png_read_finish_IDAT`, `png_read_finish_row`,
  `png_read_start_row`, `png_inflate`. Alasan: state zlib hidup
  (zowner/flags bit1/zstream.state), urutan claim→read→finish, dan
  `png_read_start_row` memanggil `png_init_read_transformations` (L19,
  belum verified) + mengalokasi row buffer dari banyak field. Masukan
  inflate memakai stream stored §3; `png_inflate_read` quirk ABI 6 argumen
  dan return tak terdefinisi saat zowner≠chunk_name (TERAMATI L14) — jangan
  bandingkan ret di jalur itu.
- L17 (8): `png_compress_IDAT`, `png_deflate_claim`, `png_text_compress`,
  `png_write_iCCP`, `png_write_zTXt`, `png_write_iTXt`,
  `png_write_finish_row`, `png_write_find_filter`. Alasan: keluaran deflate
  dibandingkan byte-per-byte hanya sah bila parameter zlib di-seed identik;
  perbedaan byte adalah temuan zlib/deflate dulu, bukan vonis png_*.
  `png_write_find_filter` (3592 byte, terbesar di slice) butuh
  row_buf/prev_row/try_row/tst_row teralokasi adapter + do_filter tiap bit
  dan kombinasi; yang dibandingkan filter byte + row hasil + output IDAT.
  Quirk: `png_write_iCCP` mengabaikan argumen proflen, membaca panjang dari
  4 byte pertama profil (TERAMATI L17).
- L20 progressive (7): `png_process_data`, `png_process_some_data`,
  `png_push_read_chunk`, `png_push_read_IDAT`, `png_process_IDAT_data`,
  `png_push_process_row`, `png_read_push_finish_row`. Alasan: mesin state
  push (save/current buffer, process_mode, callback info/row/end) hanya
  bermakna sebagai urutan feed — uji potongan 1 byte dan split di tengah
  chunk/IDAT/CRC, callback pencatat dibandingkan urutannya. State awal
  hasil seed tangan, bukan hasil `png_create_read_struct` +
  `png_set_progressive_read_fn` penuh (yang terakhir sudah verified).

**TIDAK-BISA (0 fungsi secara mutlak; jalur berikut tidak boleh diuji/
diklaim):**

- Jalur `png_error` dengan `png_ptr == nullptr` atau tanpa error_fn+jmp_buf
  (abort; fork-per-case mencatat crash, bukan bukti).
- Internal yang hanya terlewati lewat API publik
  (`png_read_info`/`png_write_info`/`png_read_row`/`png_write_row`/
  `png_process_data` sebagai pintu masuk): itu bukti tidak langsung.
  **Jangan daftarkan simbol internal di DT_TEST kasus publik** — daftar
  DT_TEST = hanya yang dipanggil langsung di kedua sisi (aturan framework).
  Kasus publik tetap berguna sebagai smoke/regression, dilabeli
  "tidak langsung, tidak menaikkan verified".
- OOM sungguhan dan alokasi raksasa (chunk_malloc_max, gamma 16-bit penuh
  berkali-kali): ganti malloc_fn pencatat yang gagal pada panggilan ke-N
  bila jalur OOM mau diuji; itu parsial, bukan bukti OOM nyata.
- `png_default_*` dengan FILE* yang bukan milik adapter (stdin/stdout,
  file game): hanya tmpfile per sisi.

## 5. Usulan pembagian case (draft png-util.cpp)

Enam case awal, lalu integrator split per-simbol (varian z/s) seperti
wave 11–13 sebelum run penuh:

1. `png_util_pure` (12) — get/save integer, xy_from_XYZ, filter row,
   interlace. Implementasi penuh di draft.
2. `png_util_chunk_read` (28) — get_uint_31, read_sig, chunk header,
   check name/length, crc read/finish/error, 19 handler + unknown/cache.
3. `png_util_chunk_write` (26) — sig/chunk start-data-end, 17 writer,
   free_buffer_list, image_size, write_start_row.
4. `png_util_colorspace_gamma` (21) — create/destroy/free_data,
   reset_zstream, zstream_error, colorspace/ICC, check_IHDR,
   destroy_gamma_table, build_16bit_table.
5. `png_util_io_misc` (21) — destroy_png_struct, push buffer/have_*,
   progressive_combine_row, read/write/flush default+callback,
   set_write_fn, do_write_transformations, combine_row, read_filter_row.
6. `png_util_zlib_progressive_partial` (30) — semua PARSIAL §4, dilabeli
   parsial; jangan campur ke case BISA agar kegagalan zlib/progressive
   tidak memblokir 108 simbol BISA.

Total terdaftar draft: 12+28+26+21+21+30 = 138, tepat slice ini, tanpa
simbol yang sudah verified. (Draft case 2–6 masih kerangka berkomentar;
case 1 + infrastruktur seed/MemIO/error-capture/CRC/stored-zlib sudah
tertulis penuh. Integrator mengisi pair+kasus mengikuti pola case 1 dan
`png_set_alloc`.)

## 6. Risiko / catatan integrasi

- **Konflik offset antar-header**: L20PngMisc.h menulis field push berbeda
  dari L12Png.h (`process_mode` 0x3a8 vs 0x3a0; `push_length`/`skip_length`
  u32+pad vs size_t di 0x380/0x384; nama current_buffer_ptr/buffer tertukar
  di 0x370/0x378; `save_buffer_max`/`buffer_size`/`current_buffer_size`
  bergeser). Draft memakai offset L12. Sebelum case progressive dijalankan,
  integrator wajib memastikan offset dari source L20 yang benar-benar
  diakses, atau seed lewat perilaku (feed lalu baca state), bukan menebak.
- **Mask pointer**: png_struct mask di draft mencakup error_ptr/io_ptr,
  zstream msg/state/zalloc/zfree/opaque, row/gamma/palette/trans_alpha,
  save/current buffer, chunk_list, unknown_chunk.data, read_buffer, dan
  field quantize/big row. Bila case baru mengalokasi field lain
  (mis. `palette_lookup` 0x3a8, `read_filter[4]` 0x4b0), tambahkan ke mask
  + bandingkan isinya; null-ness tetap dicek oleh expectMasked.
- **State zlib tidak bisa di-resync membabi buta**: sesudah claim/inflate/
  deflate, zstream.state menunjuk alokasi per-sisi; menyalin struct orig
  ke rev (resync pola test_lib2) akan membuat rev memakai state orig.
  Untuk case zlib/progressive: bangun ulang kedua sisi dari seed untuk
  tiap sub-kasus, jangan resync di tengah urutan. Draft `runBoth` hanya
  untuk case non-zlib.
- **setjmp/longjmp**: state yang diubah sesudah setjmp dan dibaca sesudah
  longjmp harus `volatile` atau di heap (Side di draft memenuhi ini);
  jangan simpan iterator/pointer lokal melintasi panggilan yang bisa error.
- **Warning persis**: pesan warning dibandingkan apa adanya, termasuk
  awalan chunk `png_format_buffer` dan quirk '#' di `png_warning`.
  Perbedaan pesan = temuan nyata, jangan dinormalisasi diam-diam.
- **Dependensi belum-verified**: png_error/warning/benign/chunk_* (L18),
  png_safe_execute (L18), destroy_read/write (L16/L18),
  png_init_read_transformations (L19), png_write_flush (L16), zlib
  inflate/deflate (sudah verified). A/B langsung tetap sah — kedua sisi
  menjalankan dependensinya masing-masing — tetapi kegagalan harus
  ditriase: bisa berasal dari dependensi, bukan fungsi yang didaftarkan.
- **Determinisme deflate**: samakan level/method/wbits/mem/strategy +
  zbuffer_size + ukuran masukan; catat FixZlibHeader (quirk header zlib
  untuk masukan kecil, L17) sebagai perilaku yang memang diuji.
- Jangan sentuh file bersama dari proposal ini: integrasi menyentuh
  `device-test/native/tests/` + regenerasi `cases.inc`/`ledger.inc`
  (tools/gen_includes.py) dan RESULTS.md — itu pekerjaan integrator,
  bukan worker ini.
