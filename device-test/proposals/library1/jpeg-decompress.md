# Proposal adapter A/B — JPEG decompress + memory/error (worker 10/10, LIBRARY/CRT bagian 1)

Draft kode: `jpeg-decompress.cpp` di folder ini (2.657 baris, 11 case,
group `libjpegd`). Syntax-check bersih host g++ dan NDK arm64
(`aarch64-linux-android26-clang++ -std=c++17 -fsyntax-only -Wall -Wextra`,
tanpa warning). **Belum dijalankan di perangkat** — semua klaim perilaku
di bawah TERAMATI dari source `source/library/jpeg/L07..L11Jpeg.*` +
ledger, bukan bukti A/B. Tidak ada file bersama yang disentuh.

## Cakupan ledger

JPEG total 210 fungsi, 43 verified, **167 belum verified**. Kelompok ini
(sisi dekompresor + memory/error): **94 belum verified** =

- 85 dari `jd*`/`jmem*`/`jerror`/`jidct` + `JCOMAPI` (abort/destroy);
  `JDATADST.C` (4) dikecualikan — itu dest kompresor meski berawalan jd.
- 8 helper dekompresor `jpeg/jpeg.cpp` + `jdiv_round_up` (JUTILS).
- Sudah verified di sisi ini (19, tidak diulang): color convert
  dekompresor (6), upsample per-komponen (8), `jpeg_calc_output_dimensions`,
  `jpeg_input_complete`, `jpeg_has_multiple_scans`, alloc quant/huff table.
  Adapter lama `test_lib2.cpp:jpeg_convert_sample*` hanya menguji
  converter/upsampler dengan cinfo seeding tangan + fake mem/err —
  **belum ada decode JPEG asli sama sekali** di device-test.

Draft mendaftarkan 88 mangled unik di 11 case (= 89 fungsi; lihat
duplikat `start_input_pass` di risiko). 5 fungsi tidak didaftarkan
(kelompok C di bawah).

## Fakta build yang menentukan desain (TERAMATI)

1. IJG libjpeg v6b, `JPEG_LIB_VERSION=62`, `sizeof(decompress)=0x258`,
   `error_mgr=0xa8`, `memory_mgr=0x68`, `source_mgr=0x38`,
   `component_info=0x60`, `boolean=unsigned char`.
2. **Trimmed**: hanya `JDCT_FLOAT`; progressive → error 48, arithmetic
   → error 1, full-buffer coef (`need_full_buffer`) → 48, quantize →
   48, merged upsample → 48, CCIR601 → 25, 2-pass quantize → 4.
   Akibatnya `jpeg_read_coefficients`, `buffered_image`, progressive,
   dan multi-scan **selalu berakhir error** di build ini — yang di-A/B
   adalah kode error + state saat error, bukan hasil decode.
3. `DefaultDecompressParms` memasang `dct_method=JDCT_ISLOW`, padahal
   hanya FLOAT ter-compile: caller wajib set `dct_method=2` sesudah
   `jpeg_read_header` (persis `JPegDecompressToRaster`), kalau tidak
   `jpeg_start_decompress` error 48 di `idct->start_pass`. Adapter
   menguji kedua jalur.
4. **Scaling 1/2–1/8 tidak ada**: `jpeg_calc_output_dimensions`
   mengabaikan `scale_num/scale_denom`, `DCT_scaled_size` tetap 8,
   output selalu ukuran penuh. Adapter membuktikan kedua sisi sama-sama
   mengabaikannya (header snapshot + piksel identik dengan 1/1).
5. Output `JCS_RGB` = 4 byte/piksel (RGBA). `output_components`
   sempat `out_color_components+1` sesudah calc dims, diperbaiki
   `jinit_color_deconverter`. Stride adapter diambil sesudah start.
6. Tabel pesan error terpotong `{"No errors"}`,
   `last_jpeg_message=1`: `format_message` dengan `msg_code=1`
   membaca `jpeg_message_table[1]` yang tidak ada (pointer sampah
   .rodata di orig, array 1-elemen di rev). **Jangan** masukkan kode 1
   ke case utama; kalau mau diprobe, case terpisah yang boleh crash.
7. Tidak ada `jpeg_save_markers`; `marker_list` selalu null. Marker
   reader punya `process_COM`/`process_APPn[16]` + `length_limit_*`;
   APP0 JFIF dan APP14 Adobe ditangani `get_interesting_appn`, APPn
   lain + COM default `skip_variable`, DAC/DNL di-skip seperti marker
   tak dikenal, SOF3/5/6/7/11/13/14/15 → error 60, SOF9/10 (arith)
   diterima header lalu error 1 saat start.
8. `MAX_COMPONENTS=4`, `MAX_COMPS_IN_SCAN=4`, blok/MCU ≤ 10,
   dimensi > 0xFFDC/0xFFDD → error 41, presisi ≠ 8 → error 15 di
   `initial_setup` (saat SOS), sampling di luar 1..4 → error 18.
9. TRACEMS/WARNMS memanggil `emit_message` **tanpa syarat** (level
   sebagai argumen). Adapter mengganti emit dengan pencatat urutan
   `(level,msg_code,parm[8])` — sinyal A/B kuat untuk jalur marker.
10. `error_exit` asli: `output_message` + `jpeg_destroy` + `exit(1)`.
    Di pipeline adapter diganti longjmp pencatat `msg_code`+parm;
    aslinya diuji via sub-fork (exit code + stderr persis).

## Desain adapter (pola test_lib_media/test_lib2)

- Resolve kedua sisi by mangled (`c.pair` / `origFn`/`revFn`; loader
  menambahkan `rev_`). Statik lokal orig jatuh ke alamat ledger,
  rev diglobalkan build — kecuali duplikat (risiko 1).
- Satu `Side` heap per sisi: cinfo/err/src/progress sebagai buffer
  offset-faithful (tanpa include header source), `client_data`
  menunjuk Side (dipertahankan `jpeg_CreateDecompress`).
- `jpeg_std_error` tiap sisi, lalu `error_exit`→longjmp,
  `emit_message`→pencatat. Semua panggilan dibungkus `guarded()`
  (setjmp); state hasil di heap agar longjmp aman.
- Source memori adapter: chunked fill (1/7/64 byte), mode suspension
  (`fill=FALSE` di EOF, lalu dilepas) dan mode fake-EOI + warn 120
  meniru stdio. Slot `resync_to_restart` diisi fungsi sisi itu sendiri.
- Perbandingan `Outcome`: stage/error_stage/err_code/parm, return
  header/start/finish, rows, stride, canary sesudah baris, snapshot
  header+start+end (field skalar cinfo + per-komponen + isi tabel
  quant/huff; pointer hanya null-ness), urutan emit, progress log,
  marker-processor log, dan piksel: exact, atau beda ≤1 LSB dicatat
  `nearMisses` (float IDCT orig mungkin beda kontraksi FMA), >1 LSB fail.
- Fixture ter-embed 4.587 byte (7 file): gray 17×13, YCbCr 4:4:4
  16×16, 4:2:2 31×17, 4:2:0 31×17, progressive 4:2:0 31×17,
  CMYK/Adobe 16×16, gray restart DRI=2 32×24 (5 RST). Pola piksel
  sinus+ramp agar IDCT/upsample benar-benar bekerja. Turunan dibuat
  runtime: sisip/hapus segmen APPn/COM/EXIF, mutasi SOF/DHT/DQT/SOS,
  truncasi, flip entropy, rusak urutan RST — tidak perlu file eksternal
  di perangkat.

### Case (11)

| Case | Isi | Simbol |
|---|---|---:|
| `jpegd_lifecycle` | Create versi/structsize salah (12/21), abort/destroy/double-destroy, reuse, consume_input, bad-state 20 | 8 |
| `jpegd_decode_baseline` | 6 fixture valid × batch 1/3/64 × chunk 1/7/64 × fancy off | 6 |
| `jpegd_decode_options` | out colorspace 0–5, scale diabaikan, dct 0/1/2/3, quantize/CCIR/buffered/progressive/coef error, raw planes, stdio, progress, suspension | 6 |
| `jpegd_header_markers` | EXIF/COM/APP2/APP15 skip, custom processor APP1/COM, kode marker salah 68, JFIF 2.0/density/bukan-JFIF/tanpa-JFIF (tebak ID), Adobe transform 0/1/2/9, tables-only require 0/1, SOI ganda/hilang | 4 |
| `jpegd_corrupt_a/b/c` | ±45 mutasi dibagi 3: truncasi, SOF type/presisi/dimensi/ncomp/sampling/quant, DHT/DQT/SOS rusak, entropy flip, RST rusak/hilang, garbage sesudah EOI | 4×3 |
| `jpegd_error_mgr` | std_error slot identity, format (0/2/999/−5/addon %d/%s), emit counting+trace, output stderr capture, reset, error_exit sub-fork, open_backing_store 49 | 7 |
| `jpegd_mem_mgr` | jdiv, jmemnobs, vtable identity 11 slot, alloc align/non-overlap, pool salah 14, huge 54, sarray/barray stride, virt request/realize/access/pre_zero/OOR 22, free_pool, self_destruct, realize max_memory kecil → 49 | 20 |
| `jpegd_huff_idct` | make_d_derived_tbl (std/sparse/overfull 8/tblno 50) byte-compare, fill_bit_buffer+huff_decode seeded, idct_float DC/random/ekstrem, decode_mcu langsung s.d. batas restart, jinit_huff_decoder | 7 |
| `jpegd_internal_controllers` | identity semua slot controller, jinit_* langsung, decompress_onepass, process_data context/simple, marker statics seeded, resync matrix 8×8, input/coef slot, sep_upsample, post 1pass seeded, stdio statics, jpeg.cpp no-op, prepare/finish output pass | 41 |

## Klasifikasi 94 fungsi

### A. Bisa A/B langsung (54)

Dipanggil langsung kedua sisi dengan input identik, hasil dibandingkan:

- API publik: `jpeg_CreateDecompress`, `jpeg_destroy_decompress`,
  `jpeg_abort_decompress`, `jpeg_read_header`, `jpeg_consume_input`,
  `jpeg_finish_decompress`, `jpeg_start_decompress`,
  `jpeg_read_scanlines`, `jpeg_read_raw_data` (plane per komponen),
  `jpeg_read_coefficients` (selalu error 48/1 — langsung sebagai
  error-path), `jpeg_stdio_src`, `jpeg_set_marker_processor`,
  `jpeg_resync_to_restart`, `jpeg_abort`, `jpeg_destroy`.
- `jinit_*`: `jinit_d_coef_controller` (0 ok/1 err48),
  `jinit_color_deconverter`, `jinit_inverse_dct`, `jinit_huff_decoder`,
  `jinit_input_controller`, `jinit_d_main_controller`,
  `jinit_marker_reader`, `jinit_master_decompress`,
  `jinit_d_post_controller`, `jinit_upsampler`, `jinit_memory_mgr`.
- Murni/seeded ringan: `jpeg_make_d_derived_tbl`,
  `jpeg_fill_bit_buffer`, `jpeg_huff_decode`, `jpeg_idct_float`,
  `jdiv_round_up`.
- Error/mem trivial: `jpeg_std_error`, `jpeg_get_small`,
  `jpeg_free_small`, `jpeg_get_large`, `jpeg_free_large`,
  `jpeg_mem_available`, `jpeg_mem_init`, `jpeg_mem_term`,
  `jpeg_open_backing_store` (error 49).
- Mem mgr via slot vtable + identity-check ke statiknya:
  `alloc_small`, `alloc_large`, `alloc_sarray`, `alloc_barray`,
  `request_virt_sarray`, `request_virt_barray`, `realize_virt_arrays`,
  `access_virt_sarray`, `access_virt_barray`, `free_pool`,
  `self_destruct`. Alamat tidak dibandingkan; semantik (alignment,
  stride baris, field control virt, pre_zero, kode error) dibandingkan.
- `InitSource`, `TermSource`, `BufferSkipInputData` (no-op; src utuh).

### B. Parsial (35) — seeded state / slot identity / error-only

Bisa diuji, tapi butuh checkpoint pipeline atau seeding, dan/atau
hanya sebagian jalur yang terjangkau:

- Stdio statics `init_source`, `fill_input_buffer`, `skip_input_data`,
  `term_source`: via slot sesudah `jpeg_stdio_src` + tmpfile;
  fill kosong → 42, truncasi → fake EOI + warn 120.
- Coef: `start_input_pass` (JDCOEFCT), `start_output_pass`,
  `dummy_consume_data`, `decompress_onepass` (langsung di checkpoint
  started; return 0/3/4 + plane dibandingkan).
- Input: `consume_markers`, `reset_input_controller`,
  `start_input_pass` (JDINPUT), `finish_input_pass`.
- Main: `start_pass_main`, `process_data_context_main` (fancy h2v2),
  `process_data_simple_main` (fancy off) — langsung, bukan lewat
  read_scanlines.
- Marker: `next_marker`, `reset_marker_reader`, `read_markers`,
  `read_restart_marker`, `skip_variable`, `get_interesting_appn`,
  `get_sof` — seeded segmen sintetis + checkpoint.
- Master/post/sample/dct: `prepare_for_output_pass`,
  `finish_output_pass`, `start_pass_dpost`, `post_process_1pass`
  (hanya terjangkau seeded: quantize asli error 48 di master, jadi
  fake upsample/quantizer pencatat), `sep_upsample`,
  `start_pass` (IDCT), `start_pass_huff_decoder`, `decode_mcu`
  (langsung di awal scan; blok + state entropy dibandingkan).
- Error statics: `error_exit` (sub-fork, exit(1)+stderr),
  `emit_message`, `output_message` (capture stderr),
  `format_message` (tanpa msg_code=1, lihat fakta 6),
  `reset_error_mgr`.

### C. Tidak bisa terisolasi (5) — jangan daftarkan

Bergantung global game/RenderWare; memanggilnya di adapter akan
menyentuh state game atau crash pada raster palsu:

- `BufferFillInputBuffer` — membaca `FrontEndMenuManager+0x60` +
  `jpegBuffer`/`jpegBufferOffset` global.
- `JPegDecompressToVramFromBuffer` — argumen buffer diabaikan kecuali
  null-check, data dari `FrontEndMenuManager+0x60`,
  `bytes_in_buffer` tak terinisialisasi di aslinya.
- `JPegDecompressToRaster` — `RwRasterLock/Unlock`, `RwRGBAToPixel`,
  512 piksel tetap per baris di offset +0x100. Jalur decode-nya sudah
  tercakup case baseline; sisa yang belum teruji hanya konversi raster.
- `HDFillInputBuffer`, `HDSkipInputData` — `jpegFileHandle` global +
  `CFileMgr::Read_old/Seek`.
  (`HDSkipInputData` secara teori hanya Seek(handle,…) tapi handle
  global kedua sisi tidak bisa di-seed setara tanpa menyentuh file mgr.)

## Risiko / catatan koordinator

1. **Duplikat mangled `start_input_pass`** (JDCOEFCT + JDINPUT,
   `_ZL16start_input_passP22jpeg_decompress_struct`): rev duplikat
   lokal tidak diglobalkan `build_apk.sh` (`uniq -u`), orig by-name
   jatuh ke alamat ledger pertama. Draft memanggil keduanya lewat slot
   vtable dan mendaftarkan mangled yang sama dua kali di satu case;
   `apply_verified.py` berbasis mangled akan menaikkan **kedua** baris
   ledger sekaligus. Itu jujur hanya karena kedua slot benar-benar
   dipanggil; catat di RESULTS.
2. **Suspension src-state**: komentar shortcut L07 — rev memperbarui
   `next_input_byte/bytes_in_buffer` per byte, orig men-cache di
   register dan hanya store-back di jalur sukses, jadi state src saat
   suspension bisa beda. Draft tidak membandingkan offset src mentah
   sesudah suspension, hanya hasil akhir; kalau case suspension fail
   di emit/piksel, itu temuan nyata, bukan adapter.
3. **Piksel ±1 LSB**: float IDCT + fancy upsample; kalau orig memakai
   FMA contraction, diff kecil menyebar. Draft mencatat nearMiss dan
   hanya fail >1 LSB. Kalau ternyata exact semua, pertimbangkan
   perketat ke exact agar regresi tertangkap.
4. **Emit sequence sangat ketat**: urutan TRACEMS termasuk parm tabel
   Huffman (kode 86 dua kali per DHT). Perbedaan urutan/parms sekecil
   apa pun menggagalkan case besar. Kalau triase berisik, pisahkan
   perbandingan emit ke case sendiri (z-variant) agar piksel/header
   tetap bisa verified.
5. **Case internal besar** (41 simbol): satu crash memblokir semuanya
   (pola wave sebelumnya: per-entry split). Draft sudah memisahkan
   decode/corrupt/error/mem/huff; kalau internal crash, pecah per
   kelompok controller sebelum menyimpulkan apa pun.
6. **Mutasi korup bisa crash/hang di salah satu sisi** (mis. ncomp=255
   mengalokasi comp_info besar lalu membaca di luar segmen; dimensi
   65535). Sudah dibagi 3 case + fork-per-case + timeout 25 dtk loader.
   Crash kedua sisi pun tercatat crash, bukan pass — mutasi seperti itu
   harus dikeluarkan dari daftar, bukan dianggap setara.
7. **`jpeg_read_coefficients`/progressive/buffered/quantize** hanya
   membuktikan error-path. Jangan klaim decode progressive terverifikasi.
8. **Fixture restart** hasil encoder tangan (tabel standar, DRI=2);
   terverifikasi bisa didecode PIL, tapi belum tentu melewati
   `decode_mcu` orig tanpa warn resync — justru itu yang diuji.
   4:1:1 dan 4:4:0 tidak ada fixture (PIL tidak mendukung); jalur
   `int_upsample` untuk sampling tak lazim hanya terjangkau mutasi
   sampling factor (yang mengubah geometri tanpa re-encode: kedua sisi
   tetap setara, gambar rusak). Fixture 4:1:1 asli butuh encoder lain.
9. **Build target**: AGENTS.md mengunci SHA `12527bfd…`, sedangkan
   source jpeg + RESULTS memakai `ab39a4ce…`. Adapter tidak bergantung
   alamat (resolve by mangled/ledger), tapi koordinator harus sadar
   ledger alamat statik mengikuti build yang dipakai harness.
10. `format_message` msg_code=1 dan `alloc_small(0)` sengaja tidak
    diuji (UB/sampah). `error_exit` sub-fork menulis stderr; pastikan
    tidak mengotori pipe hasil loader (fd terpisah, sudah di-redirect).

## Integrasi (koordinator)

1. Pindah `jpeg-decompress.cpp` → `device-test/native/tests/test_lib_jpeg_decompress.cpp`
   (include `../framework.h` sudah benar untuk lokasi itu).
2. `python3 device-test/tools/gen_includes.py` (regenerasi cases.inc;
   nama case `jpegd_*` unik, group `libjpegd`).
3. Build APK seperti biasa, jalankan filter `libjpegd` dulu, baru full.
4. Triase per case; pecah `jpegd_internal_controllers` bila crash.
5. `apply_verified.py` hanya sesudah pass nyata; catat duplikat
   `start_input_pass` dan 5 fungsi kelompok C sebagai tetap `reversed`
   dengan alasan global game.

Perkiraan hasil bila semua case pass: +89 fungsi verified
(88 mangled unik), menyisakan 5 jpeg-decompress + sisi kompresor dari
167. Ini perkiraan, bukan klaim — belum ada run perangkat.

## Regenerasi fixture

PIL: pola `r=127+120·sin(x/3.1)·cos(y/2.7)`, `g` ramp x, `b` ramp y
(CMYK alpha/K=64), quality 88, subsampling 0/1/2, progressive untuk
fixture prog. Restart: encoder grayscale baseline tangan (quant
luminance standar, Huffman DC/AC standar, FDCT float, DRI=2, RST
berputar, DC prediction reset tiap restart), 32×24. Byte hasil sudah
ter-embed di draft; script tidak perlu ikut ke repo kecuali koordinator
ingin fixture tambahan (4:1:1, restart interval lain, EXIF asli).
