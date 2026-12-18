# Proposal adapter A/B — library1 slice 9: JPEG COMPRESS (jc*)

Status: DRAFT proposal (belum diintegrasikan, belum dijalankan di perangkat,
belum ada klaim `verified` baru). Worker 9/10, slice LIBRARY/CRT bagian 1.
Hanya file di `device-test/proposals/library1/` (`jpeg-compress.md` +
`jpeg-compress.cpp`). Tidak menyentuh `source/`, ledger, atau file bersama.

## Cakupan (TERAMATI dari ledger)

`ledger/functions-arm64.csv`: jpeg total **210**, `verified` **43**,
belum-verified (`reversed`) **167** (cocok `docs/PROGRESS.md` baris jpeg).
Slice kompresor ini = fungsi belum-verified dengan `source_file_dwarf`
sisi kompresor `jc*`/`Jcapimin.c`/`JCAPISTD.C` di
`source/library/jpeg/L07..L11Jpeg.*`, **ditambah** pendukung kompresor yang
tak terpisahkan (`JCOMAPI.C` abort/destroy, `JDATADST.C` dest stdio,
`JFDCTFLT.C`) dan wrapper kompresor `jpeg.cpp`:

| DWARF | belum-verified | langsung | parsial | tidak |
|---|---:|---:|---:|---:|
| Jcapimin.c | 8 | 8 | 0 | 0 |
| JCAPISTD.C | 3 | 3 | 0 | 0 |
| JCCOEFCT.C | 5 | 3 | 2 | 0 |
| JCCOLOR.C (`jinit_color_converter`; 7 converter lain sudah verified) | 1 | 1 | 0 | 0 |
| JCDCTMGR.C | 3 | 3 | 0 | 0 |
| JCHUFF.C | 8 | 8 | 0 | 0 |
| JCINIT.C | 1 | 1 | 0 | 0 |
| JCMAINCT.C | 3 | 3 | 0 | 0 |
| JCMARKER.C | 11 | 11 | 0 | 0 |
| JCMASTER.C | 5 | 5 | 0 | 0 |
| JCPARAM.C (`jpeg_quality_scaling`, `add_huff_table`; 6 lain verified) | 2 | 2 | 0 | 0 |
| JCPREPCT.C | 3 | 3 | 0 | 0 |
| JCSAMPLE.C (`jinit_downsampler`; 6 downsample lain verified) | 1 | 1 | 0 | 0 |
| JCTRANS.C | 4 | 1 | 3 | 0 |
| **Subtotal jc\*** | **58** | **53** | **5** | **0** |
| JCOMAPI.C (`jpeg_abort`, `jpeg_destroy`) | 2 | 2 | 0 | 0 |
| JDATADST.C (dest stdio) | 4 | 4 | 0 | 0 |
| JFDCTFLT.C (`jpeg_fdct_float`) | 1 | 1 | 0 | 0 |
| jpeg.cpp wrapper kompresor | 9 | 0 | 6 | 3 |
| **Total slice** | **74** | **60** | **11** | **3** |

Di luar slice tapi dependensi encode penuh (jangan diklaim dari case ini):
`JMEMMGR.C`/`JMEMNOBS.C` (alloc/virt array), `JERROR.C`
(`jpeg_std_error` dkk), `JUTILS.C` `jdiv_round_up` (belum-verified, dipakai
JCMASTER), dan sisi dekompresor (slice lain). Helper yang sudah `verified`
dan dipakai draft sebagai alat (tidak didaftarkan ulang di `DT_TEST`):
`jpeg_set_defaults`, `jpeg_set_quality`, `jpeg_set_linear_quality`,
`jpeg_set_colorspace`, `jpeg_default_colorspace`, `jpeg_add_quant_table`,
`jpeg_suppress_tables`, converter/downsampler JCCOLOR/JCSAMPLE.

## Definisi kelas

- **langsung** — bisa dipanggil A/B di kedua sisi via `c.pair(mangled)`
  (statik unik ter-resolve lewat fallback alamat ledger di `loader.cpp`)
  dengan `jpeg_compress_struct` raw 0x1F8 yang di-seed identik
  (offset DWARF dari header L07–L11), lalu output/state teramati
  dibandingkan: byte stream dest, return value, `msg_code`/parm error,
  isi tabel, atau rekaman panggilan slot callback palsu. Subgrade:
  *langsung-draft* = sudah diimplementasikan di `jpeg-compress.cpp`
  (23 simbol, lihat di bawah); *langsung-seed* = resep seeding-nya jelas
  dari layout privat di source (tabel di bawah) tapi belum ditulis di
  draft — integrator menambahkannya sebelum simbol itu didaftarkan.
- **parsial** — hanya terlatih lewat encode publik (function-pointer slot
  internal, global galeri, atau mangled duplikat). Bukti end-to-end ada,
  isolasi tidak. **Jangan** daftarkan di `DT_TEST` hanya dari encode
  publik: komentar `framework.h` tegas daftar mangled = fungsi yang
  di-A/B *langsung*, dan `RESULTS.md` menaikkan `verified` dari case yang
  lulus. Mendaftarkan internal yang cuma ikut terlatih = klaim berlebih.
- **tidak** — jalur bermakna menyeberang ke global file galeri
  (`jpegFileHandle` + `CFileMgr`) yang tak bisa di-seed simetris di kedua
  sisi dari harness sekarang.

## Fakta source yang menentukan desain (TERAMATI)

1. **Libjpeg 6b fork terpotong** (`JPEG_LIB_VERSION 62`, L08Jpeg.h):
   hanya `JDCT_FLOAT` (2); `dct_method` lain → error 48 di
   `jinit_forward_dct`/`start_pass_fdctmgr` (L10). Jebakan utama:
   `jpeg_set_defaults` menyetel `dct_method = JDCT_ISLOW` (0), jadi
   adapter **wajib** menulis `dct_method=2` (offset 0x108) sesudah
   `set_defaults`, persis seperti `JPegCompressScreen` (L07). Tanpa itu
   semua encode gagal error 48 di kedua sisi (lulus semu sebagai
   error-case, bukan bukti encode).
2. **Progressive/arithmetic tidak ter-compile.** `scan_info != nullptr`
   → error 48 di `jinit_c_master_control` (yang juga memaksa
   `progressive_mode=FALSE`, `num_scans=1`); `arith_code=1` → error 1 di
   `jinit_compress_master`/`jpeg_write_coefficients`. Jadi "progressive"
   di matriks = **error path saja**; cabang SOF2/SOF9 di
   `write_frame_header` tak terjangkau lewat API publik (hanya seeding
   langsung statik JCMARKER). `smoothing_factor` tidak dibaca jalur
   kompresor mana pun (grep L07–L11) — jangan berharap efek byte.
   `CCIR601_sampling=1` → error 25 di `jinit_downsampler`.
3. **RGB = RGBA stride 4** (quirk fork, L08): `JCS_RGB`/`JCS_CMYK`/
   `JCS_YCCK` menuntut `input_components==4`, `JCS_GRAYSCALE` 1,
   `JCS_YCbCr` 3, selain itu error 9 di `jinit_color_converter`.
   `jpeg_color_space=JCS_RGB` selalu error 27 (bahkan RGB→RGB).
   Default: RGB/YCbCr→YCbCr 2x2 (JFIF), gray→gray 1x1 (JFIF),
   CMYK→CMYK 1x1 (Adobe), YCCK→YCCK 2x2+K 1x1 (Adobe transform 2).
   YCbCr→gray memakai `rgb_gray_convert` ber-stride 4 padahal input
   3 komponen (over-read) — hindari kombinasi itu atau beri padding baris.
4. **Tabel default Annex K identik di kedua sisi secara konstruksi**:
   quant luminansi/krominansi + Huffman DC/AC std (L08 JCPARAM,
   alamat .rodata dicatat), `set_defaults` = `set_linear_quality(50,
   force_baseline=1)` (bukan quality 75), JFIF 1.1 density 1x1,
   restart 0, optimize 0. `jpeg_quality_scaling`: clamp 1..100,
   `q<50 → 5000/q`, else `200-2q` (q=100 → scale 0 → quant semua 1).
   `force_baseline=0` + quality rendah → quant >255 → DQT 16-bit,
   SOF1 (bukan SOF0), warning 75 bila baseline lain terpenuhi.
5. **Dua jalur koefisien** (`jinit_compress_master`, L11):
   `need_full_buffer = (num_components>1 || optimize_coding)`.
   Grayscale non-optimize = `compress_data` pass-thru; multi-komponen /
   optimize = `compress_first_pass` + `compress_output` (virt barray).
   Matriks harus memuat keduanya, plus `optimize_coding=1` (pass gather
   `encode_mcu_gather`/`finish_pass_gather` + `jpeg_gen_optimal_table`,
   DHT hasil optimal, header ditulis di pass output).
6. **Error tidak pernah return secara sah.** `error_exit` bawaan
   (`JERROR.C`) mencetak lalu `exit(1)` — di fork-per-case itu membunuh
   child tanpa payload (bukan pass). Draft memakai error manager adapter
   sendiri di kedua sisi: `error_exit` mencatat `msg_code` (0x28) +
   `msg_parm` (0x2C) lalu `longjmp`; `emit_message` mencatat
   (level, code, parm) tanpa mencetak; `reset_error_mgr` meniru aslinya
   (`num_warnings=0`, `msg_code=0`). Ini juga satu-satunya cara menguji
   error path secara simetris. `trace_level` dibiarkan 0; trace
   TRACEMS/WARNMS tetap tercatat lewat `emit_message` adapter (beberapa
   chunk memanggilnya tanpa syarat level, L07).
7. **Suspensi dest tidak bisa di-resume.** `encode_mcu_huff` return
   FALSE saat `empty_output_buffer` gagal **tanpa** menyimpan state
   lokal (quirk L08: dest/entropy/`last_dc` tak diperbarui) — retry
   akan menduplikasi/mengacaukan scan. `finish_pass_huff` dan
   `EmitByte` marker mengubah suspensi jadi error 24. Maka dest adapter
   utama adalah buffer tumbuh yang `empty_output_buffer`-nya selalu
   TRUE (chunk staging 1/7/64/4096 byte untuk memaksa flush; byte hasil
   harus invarian terhadap chunk). Suspensi hanya probe terpisah:
   bandingkan byte parsial + kode error, **tanpa** resume dan tanpa
   klaim verified untuk perilaku resume.
8. **Mangled duplikat statik** (ledger): `_ZL15start_pass_coef...`
   (JCCOEFCT 0x5631E4 vs JCTRANS 0x56ADC8) dan
   `_ZL15compress_output...` (0x5638E0 vs 0x56AE54) — dua badan berbeda,
   layout `my_c_coef_controller` pun beda (0x90 vs 120 byte).
   `OrigSym` mengambil entri ledger pertama yang cocok; `RevSym` hanya
   punya satu `rev_<mangled>`. `c.pair()` tak bisa membedakan pasangan
   ini → kelas parsial (terlatih via encode publik untuk JCCOEFCT,
   via `jpeg_write_coefficients` untuk JCTRANS). Perbaikan harness
   (integrator, di luar proposal): resolusi orig per alamat ledger +
   rename simbol rev per object, baru keduanya bisa langsung.
   Enum `J_BUF_MODE` juga beda antar-chunk (L09: SAVE_AND_PASS=3;
   L10/L11: =1) — nilai yang benar untuk seeding langsung
   `start_pass_*` harus diputuskan dari disassembly/encode publik dulu
   (BELUM TERBUKTI dari source saja); draft menghindari seeding itu.
9. **`expectMem` framework tidak aman untuk byte JPEG**: buffer
   kelipatan 4 yang beda hanya di lane float32 dalam toleransi dihitung
   near-miss lulus. Byte stream harus dibandingkan `memcmp` ketat +
   panjang + offset beda pertama (draft: `expectBytesStrict`).
   Toleransi float hanya untuk `jpeg_fdct_float` per elemen
   (`expectF32`).

## Perbedaan byte yang sah vs bug

Dengan piksel, setting, tabel, dan chunk dest yang sama, output orig vs
rev diharapkan **identik byte-per-byte** — tidak ada sumber perbedaan
sah dari tabel default: quant/Huffman default, JFIF/Adobe, DRI/RST,
dan DHT optimal semuanya deterministik integer dari input yang sama.
Perbedaan hanya sah bila adapter sendiri yang membedakan setting, dan
itu pun diuji sebagai invarian terpisah, bukan toleransi:

- `optimize_coding` mengubah DHT + scan (tabel optimal) — sama di kedua
  sisi tetap harus identik.
- `suppress_tables`/`write_all_tables=0` menghilangkan DQT/DHT yang
  `sent_table`-nya sudah terkirim; `jpeg_write_tables` = SOI+DQT/DHT+EOI
  saja. Urutan/state `sent_table` harus di-seed sama (fresh cinfo).
- `restart_interval`/`restart_in_rows` menambah DRI + RSTn dan mereset
  DC; `restart_in_rows` dikonversi di `per_scan_setup`
  (`MCUs_per_row * rows`, clamp 65535).
- Quality/`force_baseline`, sampling factor, density/JFIF/Adobe flag,
  marker APPn/COM sisipan — semua tercermin di header; beda header =
  bug nyata (atau seeding adapter tak simetris), bukan toleransi.
- **Satu-satunya sumber beda yang mungkin sah: float FDCT.**
  `jpeg_fdct_float` + divisor `1/(quant*AAN[u]*AAN[v]*8)` (double→float)
  bisa beda ~1 ULP antar-compiler/flag (kontraksi FMA), dan koefisien
  tepat di batas pembulatan `±16384.5` bisa flip ±1 → scan byte beda
  walau header sama. Triase integrator: beda di header/DQT/DHT/SOF/SOS
  = bug; beda hanya di scan + `jpeg_fdct_float` langsung lulus dalam
  toleransi + pola flat/gradien lulus ketat = dugaan kuat FP, catat
  sebagai near-miss terdiagnosis, jangan longgarkan perbandingan byte
  secara umum dan jangan klaim verified dari case yang beda scan itu.

## Matriks encode draft (`jpeg-compress.cpp`)

Piksel deterministik sama persis di kedua sisi (flat, gradien,
checkerboard, LCG random, ekstrem 0/255), ukuran tepi 1x1, 8x8, 17x13,
31x7, 64x48, satu 130x97 (padding MCU/iMCU row, `last_col_width`/
`last_row_height`, expand tepi kanan/bawah downsampler). Feeding
scanline sekaligus vs per baris vs per iMCU row harus invarian.

| Case draft | Isi | Simbol didaftarkan |
|---|---|---|
| `jpeg_compress_gray_quality` | gray 1 komp, quality 10/25/50/75/90/100 + clamp 0/101, force_baseline 0/1 di q10, default linear-50 | Create/start/write_scanlines/finish/destroy_compress |
| `jpeg_compress_color_sampling` | RGBA→YCbCr 2x2 default, 1x1, 2x1, 1x2, 4x1 (int_downsample), YCbCr→YCbCr, RGB→gray, CMYK, CMYK→YCCK, UNKNOWN 2-komp | sama |
| `jpeg_compress_restart_optimize` | restart_interval 1/2/7, restart_in_rows 1, optimize gray+warna, suppress+write_all_tables 0/1, write_tables, marker COM/APP0 via write_marker/m_header/m_byte, density/JFIF/Adobe override, progress mgr | + write_marker, write_m_header, write_m_byte, write_tables |
| `jpeg_compress_raw_destchunk` | raw_data_in gray + YCbCr 2x2 (tinggi 32 dan 20), chunk dest 1/7/4096 invarian, feeding per baris invarian | Create/start/write_raw_data/finish/destroy |
| `jpeg_compress_errors` | versi/structsize salah (12/21), state salah (20), finish data kurang (67), data berlebih (warn 123, return 0), arith (1), scan_info/progressive (48), dct 0/1 (48), CCIR601 (25), colorspace 9/10/27, dimensi 0 (32), sampling 0/5 (18), quant_tbl_no rusak (52), huff tbl hilang (50) — bandingkan err+parm+pesan+byte parsial | Create/start/write_scanlines/finish/destroy |
| `jpeg_compress_statics` | `jpeg_quality_scaling` -10..110, `add_huff_table`, `jpeg_make_c_derived_tbl` DC/AC 0/1, `jpeg_gen_optimal_table`, `jpeg_fdct_float`, `jpeg_copy_critical_parameters` seed, `jpeg_stdio_dest`+init/empty/term via tmpfile + encode penuh ke file | statik tsb + Create/destroy |
| `jpeg_compress_lifecycle` | abort di tengah scan lalu reuse cinfo yang sama, destroy (state 0, mem null), `jpeg_abort`/`jpeg_destroy` langsung, wrapper abort/destroy_compress | Create/start/write_scanlines/finish/abort_compress/destroy_compress/jpeg_abort/jpeg_destroy |

Total simbol langsung-draft terdaftar: **23** (11 Jcapimin/JCAPISTD
termasuk write_raw_data, quality_scaling, add_huff_table,
make_c_derived_tbl, gen_optimal_table, fdct_float,
copy_critical_parameters, stdio_dest, init/empty/term_destination,
jpeg_abort, jpeg_destroy). Timeout per case 25 dtk (loader) — matriks
dipecah per tema seperti di atas, gambar kecil; jangan gabung semua
quality×sampling×ukuran dalam satu case.

Catatan seeding statik di draft: `add_huff_table`/`make_c_derived_tbl`
hanya membandingkan bagian yang benar-benar ditulis fungsi
(bits + huffval sejumlah simbol + sent_table; ehufsi semua + ehufco
yang ehufsi-nya nonzero) karena sisa tabel alokasi malloc tak
terinisialisasi di kedua sisi. `jpeg_copy_critical_parameters` di-seed
dari `jpeg_decompress_struct` raw 0x258 (comp_info 0x120, quant ptr
0xB8, saw_JFIF 0x160 dst) dan dibandingkan field terpilih + isi tabel,
pointer di-mask.

## Klasifikasi per fungsi (yang tidak di draft)

### Langsung-seed (resep jelas, belum ditulis; 37 fungsi)

Pola umum: seed cinfo identik + controller privat sesuai layout source,
slot callback diisi fungsi adapter pencatat yang sama di kedua sisi,
bandingkan rekaman panggilan + state sesudahnya (pointer slot sendiri
hanya dicek non-null — nilainya menunjuk kode masing-masing sisi dan
tak bisa dibandingkan; kebenaran assignment dibuktikan dengan memanggil
slotnya / encode sesudahnya).

- JCCOLOR `jinit_color_converter`: matriks in×jpeg colorspace ×
  input_components → error 9/10/27 atau slot start/convert non-null;
  panggil slot convert, bandingkan output (converter-nya sudah verified).
- JCDCTMGR `jinit_forward_dct` (dct≠2 → 48; slot forward_DCT),
  `start_pass_fdctmgr` (quant hilang → 52; divisor float per tabel,
  bandingkan toleransi float), `forward_DCT_float` (seed
  `my_fdct_mgr` 96B, float_divisors di +64, do_float_dct = fdct_float
  sisi masing-masing; blok koefisien int16 dibandingkan ketat, dengan
  catatan flip batas FP di atas).
- JCHUFF `jinit_huff_encoder` (slot + derived/count ptr nol),
  `start_pass_huff` gather vs encode (derived tbl / count array 257
  long nol, last_dc/restarts reset; tbl_no ≥4 → 50),
  `encode_mcu_huff`/`encode_mcu_gather`/`finish_pass_huff`/
  `finish_pass_gather` (seed `huff_entropy_encoder` 0xB8: put_buffer
  0x18, last_dc 0x20, restarts 0x30, derived 0x38/0x58, count
  0x78/0x98; blok MCU int16 ekstrem termasuk koefisien tak valid →
  error 6, restart RSTn, byte dest ketat; suspensi dest = probe
  parsial saja, lihat fakta 7).
- JCINIT `jinit_compress_master`: urutan init + error arith 1 /
  scan_info 48; semua slot controller non-null lalu encode.
- JCMAINCT `jinit_c_main_controller` (need_full_buffer → 4; raw →
  early return), `start_pass_main` (mode≠PASS_THRU → 4),
  `process_data_simple_main` (slot prep/coef palsu pencatat; jalur
  suspended rollback `in_row_ctr`).
- JCMARKER `jinit_marker_writer` + 10 statik
  (`write_file_header/frame_header/scan_header/file_trailer/
  tables_only/marker_header/marker_byte/emit_dqt/emit_sof/emit_dht`):
  seed dest adapter + `my_marker_writer` 0x40 (restart_interval 0x38)
  + tabel/comp_info; bandingkan byte ketat. Ini satu-satunya jalan
  menguji cabang SOF2/SOF9, DQT 16-bit, DHT sent_table, DRI berubah,
  datalen marker ≥0xFFFE (error), dimensi >0xFFFF (41).
- JCMASTER `jinit_c_master_control` (validasi 32/41/70/15/26/18,
  scan_info 48, hitung width/height_in_blocks, total_iMCU_rows),
  `per_scan_setup` (MCU geometry 1 vs multi komp, restart_in_rows
  clamp), `prepare_for_pass` (pass_type 0/1/2, slot palsu pencatat
  urutan start_pass), `pass_startup`, `finish_pass_master`
  (transisi pass_type/scan_number/pass_number).
- JCPREPCT `jinit_c_prep_controller` (need_full_buffer → 4,
  need_context_rows → 48), `start_pass_prep` (mode salah → 4),
  `pre_process_data` (slot cconvert/downsample palsu; expand tepi
  bawah saat rows_to_go habis di tengah iMCU row).
- JCSAMPLE `jinit_downsampler`: pemilihan metode per sampling
  (fullsize/h2v1/h2v2/int) dibuktikan memanggil slot downsample;
  CCIR601 → 25; sampling tak terbagi → 38.
- JCCOEFCT `jinit_c_coef_controller` (full vs buffer 10 blok),
  `compress_data`, `compress_first_pass` (slot fdct/entropy palsu
  pencatat blok + padding DC tepi kanan/bawah; layout controller
  0x90, buffer 0x20, whole_image 0x70; virt barray dari mem mgr sisi
  masing-masing — dependensi JMEMMGR belum-verified, catat).

### Parsial (11)

- JCCOEFCT `start_pass_coef`, `compress_output` + JCTRANS
  `start_pass_coef`, `compress_output`: mangled duplikat (fakta 8).
  Terlatih end-to-end (encode multi-komponen/optimize untuk JCCOEFCT;
  `jpeg_write_coefficients` untuk JCTRANS) tapi tak terisolasi.
- JCTRANS `jpeg_write_coefficients`: butuh `jvirt_barray_control**`
  sah dari mem mgr (request_virt_barray + realize + access) atau dari
  `jpeg_read_coefficients` sisi dekompresor — lintas slice. Resep:
  bangun coef array sintetis per sisi lewat mem mgr masing-masing,
  isi blok, write_coefficients + finish, bandingkan byte; optimize
  on/off, arith → 1, progressive → 48. Sampai itu ditulis: parsial.
- jpeg.cpp `BufferInitDestination`, `BufferEmptyOutputBuffer`,
  `BufferTermDestination`, `InitDestination`: menulis ke global
  `jpegBuffer` 0x32000 + `g_tmp_buffer*` milik masing-masing sisi;
  yang teramati simetris hanya `free_in_buffer=0x32000` dan perilaku
  offset (termasuk quirk term memajukan offset sebesar buffer penuh).
  Seed global orig butuh simbol data dynsym/alamat — BELUM TERBUKTI
  tersedia; jangan tebak offset (AGENTS.md: target terkunci).
- jpeg.cpp `JPegCompressScreen`, `JPegCompressScreenToBuffer`:
  memanggil `RsGrabScreen(camera)`/`RwImageDestroy` sisi masing-masing;
  kamera palsu tak bisa diinjeksi ke orig. Encode di dalamnya
  (RGBA→YCbCr 2x2, dct FLOAT, quality linear-50, quirk counter baris
  +4) sudah tercakup matriks publik dengan setting yang sama.

### Tidak (3)

- jpeg.cpp `JPegCompressScreenToFile`, `HDEmptyOutputBuffer`,
  `HDTermDestination`: bergantung global `jpegFileHandle` +
  `CFileMgr::OpenFile/Write/CloseFile` sisi masing-masing; tanpa
  seeding global + filesystem game yang simetris, tak ada output
  teramati yang jujur di harness sekarang. Jalur dest file yang setara
  sudah diuji lewat `jpeg_stdio_dest` (langsung).

## Risiko / catatan integrator

1. Draft belum dikompilasi ke `libdtrev.so` dan belum dijalankan;
   include-nya `../../native/framework.h` agar bisa syntax-check di
   tempat proposal — saat integrasi pindah ke
   `device-test/native/tests/` ubah jadi `../framework.h` (pola
   test_lib_media/test_lib2) dan regenerasi `cases.inc` via
   `build_apk.sh`. Nama grup draft `library1`.
2. `setjmp`/`longjmp` di adapter: outcome disimpan di heap (`RunCtx`)
   agar tak ada lokal termodifikasi sesudah `setjmp` yang dibaca;
   cleanup `destroy_compress` sesudah error dibungkus `setjmp` kedua.
   Jangan ganti dengan `jpeg_std_error` (exit) atau error_exit yang
   return (chunk L09 `abort()` sesudahnya, chunk lain fall-through —
   perilaku tak simetris).
3. Alokasi per sisi lewat mem mgr masing-masing (pool permanent vs
   image): jangan bandingkan pointer mentah antar sisi; mask pointer
   (pola `expectMemMasked` test_lib2) dan bandingkan isi tabel.
   `jpeg_finish_compress` memanggil `jpeg_abort` (state kembali 100,
   pool image bebas, tabel permanent tetap) — reuse sesudah finish
   maupun abort harus `set_defaults` + `dct_method=2` lagi.
4. Ukuran gambar besar / quality 100 random = scan besar; jaga case
   <25 dtk. Satu-satunya gambar >64px di draft 130x97.
5. **Dua dugaan celah reversed yang A/B pertama harus putuskan**
   (TERAMATI di source rev, BELUM TERBUKTI terhadap orig):
   (a) `write_file_header` (SOI/JFIF/Adobe) di rev hanya dipanggil dari
   `jpeg_write_coefficients`; `pass_startup` rev (JCMASTER) hanya
   menulis frame+scan header, jadi encode normal rev diduga mulai dari
   DQT tanpa SOI. (b) `jpeg_finish_compress` rev cabang scanning hanya
   memanggil `master->finish_pass` sekali tanpa loop crank pass output,
   jadi `optimize_coding=1` diduga tak pernah mengeluarkan scan.
   Keduanya bisa juga quirk fork asli. Draft sengaja tidak menambalnya
   (tidak menyisipkan SOI manual, tidak memanggil pass tambahan):
   byte-compare + cek SOI/EOI sisi orig akan menunjukkannya sebagai
   beda header/scan yang nyata untuk ditriase dari disassembly.
6. Klaim verified hanya untuk simbol terdaftar di case yang lulus
   penuh; internal yang terlatih lewat encode (53 langsung-seed +
   parsial) tetap `reversed` sampai case seeding-nya benar-benar ada
   dan lulus. Duplikat mangled JCCOEFCT/JCTRANS jangan didaftarkan
   sebelum harness bisa membedakan kedua badan.
