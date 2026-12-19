# Batch37 library-deep — png gamma/trio/jpeg triase + fix

HEAD 032e613 saat mulai, ADB offline, verified TIDAK naik.
File diubah slice ini: `source/library/libpng/L18PngRead.cpp`,
`source/library/libpng/L12Png.cpp`,
`tests/test_lib_l12_libpng.cpp` (host png),
`device-test/native/tests/test_batch3_library.cpp`, laporan ini.
Tidak commit/push. Trio (§2) fix-nya di luar slice, tidak diedit.

## 1. case_batch3_png "malloc 90 vs 256" — BUKAN gamma

TERAMATI: 90 = 18×5 daftar keep-unknown
(`png_set_keep_unknown_chunks(png,1,NULL,-1)`, 18 chunk dikenal
× 5 byte). Urutan orig `png_image_read_direct` 0x29743C:
set_expand 0x297474 … set_alpha_mode_fixed 0x29761C,
keep_unknown 0x297644+0x29765C, interlace 0x297674,
read_start_row 0x297688 (di sinilah gamma table 256×3 dibangun
rev maupun orig), transform_info 0x297694. Jadi malloc pertama
claim orig memang 90, gamma sesudahnya.

Akar divergensi rev ada di `png_safe_execute`:
- Orig 0x291508: frame 0x150, jmp_buf stack di sp+8
  (0x291524/0x291534), error_buf lama disimpan
  ([opaque+0x10], 0x291538), setjmp 0x291540, bila 0:
  error_buf=&buffer stack (0x291564), panggil fn; error_buf
  lama dipulihkan (0x291570-57C); hasil 0 → png_image_free
  (0x291588). Tanpa malloc sama sekali. Nested call tetap
  setjmp buffer baru, bukan bypass langsung.
- Rev lama: heap-malloc jmp_buf (256 byte arm64 bionic;
  200 host x86_64), nested bypass, free buffer. Itu malloc
  256 pertama claim dan juga +256 heap selama begin
  (orig H+1728 = png 1312 + info 360→368 + control 48;
  rev H+1984).
- Pasangannya: rev `png_image_free_function` mem-png_free
  `copy.error_buf`, padahal orig 0x290004-0x29002C
  png_free(png_ptr, control) — membebaskan png_control
  sendiri (error_buf stack milik safe_execute). Workaround
  heap-jmp_buf ada karena bug ini; control rev bocor dan
  buffer ter-free dua kali di jalur png_image_free.

Fix rev (terbukti disasm di atas):
- L18 `png_safe_execute`: jmp_buf stack, simpan/pulihkan
  error_buf lama, hasil 0 → png_image_free sesudah restore.
- L12 `png_image_free_function`: png_free(copy.png_ptr,
  control).
- Host test L12: control fixture kini heap (calloc) seperti
  png_image_read_init; stack control lama abort di free()
  sesudah fix — test itu ditulis atas semantik salah.

Lapis berikutnya yang sama-sama terbukti di jalur direct:
validasi akhir rev adalah shortcut salah. Disasm orig
0x2976C8-0x297784: actual = color(ct&2) | alpha hanya bila
ct&4 && !background_needed && (compose!=2 || format&1) |
format&0x40 | linear(bit_depth16) | BGR (transformations&1)<<4
| AFIRST hanya compose==2&&format&0x20, lalu swap-alpha
(trans&0x20000 → AFIRST, error bila compose==2) / cabang
trans&0x1000000 (AFIRST bila !(flags&0x80), error bila
compose==2 && !(flags&0x80)); format pembanding dibersihkan
bit BGR bila tanpa warna (0x2976A0) dan AFIRST bila tanpa
alpha (0x2976B0); ct tanpa alpha + background_needed →
"alpha channel lost" (0x2976D8). Rev lama menambah bit alpha
justru saat background_needed/compose, sehingga RGBA→RGB
tanpa background selalu "invalid transformations".
Diimplementasikan persis decode tersebut.

Bukti host (rev, fixture kind0 persis): sebelum fix begin
malloc 1312/360/48/200, direct 200/90/256/256/256/84/84/7160,
rc=0 invalid transformations. Sesudah fix begin 1312/360/48,
direct 90/256/256/256/84/84/7160/16/62/32768, rc=1.
Semua kind direct 0-5 rc=1, kind6 fmt 0x42 rc=0 unsupported
(host repro /tmp, bukan klaim perangkat). Colormap kind
0-3/5 error di rev dengan fmt=8 saja (tanpa bit alpha/color)
— INFERENSI orig sama (cabang format yang sama), A/B rerun
yang membuktikan; tidak diubah.

BELUM TERBUKTI: log A/B perangkat case_batch3_png sesudah
fix (heap offset, free log control, composite/background/
and_map row scripts).

## 2. case_batch2_trio glTexParameterf 0xde1 vs 0x8513

TERAMATI disasm orig LoadTextureFromDDSData 0x32BD6C:
0x32BD94 cmp target,#0xde1; 0x32BD98 mov w8,#0x8513;
0x32BDA0 csel w19,w21,w8,eq → paramTarget =
(target==0xDE1 ? 0xDE1 : 0x8513). Untuk cubemap face
0x8515-0x851A paramTarget=0x8513 (GL_TEXTURE_CUBE_MAP).
Rev `source/library/nv_libs/L30NvMisc.cpp:382` terbalik:
`(target == 0x0DE1) ? 0x8513 : target` (komentar "quirk
swap" salah baca urutan operand csel). Fixture benar.

Fix persis satu baris (DI LUAR slice batch37 ini, tidak
diedit agar tidak tabrakan worker paralel):
`unsigned int paramTarget = (target == 0x0DE1) ? target : 0x8513;`
+ perbaiki komentar quirk. Integrator/pemilik nv_libs
menerapkan; sesudah itu trio tex compressed/cubemap log
glTexParameterf harus cocok target-nya.

## 3. Jpeg leaf/main/comp + case_batch3_jpeg

case_batch3_jpeg (dalam slice) crash signal 6: akar terbukti
host repro rev + disasm.
- mcuScript tidak memasang dct_method. Default sesudah
  header JDCT_ISLOW; hanya IDCT float ter-compile
  (start_pass idct orig 0x56CA10, rev ErrExit 48 bila
  dct_method!=2). JPegDecompressToRaster memasang
  JDCT_FLOAT sebelum start; fixture tidak → error_exit std
  (bukan recorder) abort di setup start_decompress.
  Host: msg=48 sebelum fix, hdr=1 start=1 sesudah
  at<int>(cinfo,0x5c)=2.
- makeSrc mem-preset buffer penuh dan fill_input_buffer
  memutar ulang stream sekali: header terpotong mem-parse
  ulang dari awal → error_exit. Model source yang benar:
  bytes_in_buffer awal 0, fill menyediakan stream sekali.
  Host semua raster kind rc sama seperti sebelumnya
  (0/1:1, 2:0, 3:1), mcu kind0 hdr/start 1.
- Truncasi mcu kind1 lama 3/4×672=504 memotong tengah DHT
  (SOS di 609, header SOS berakhir 623): setup gagal dan
  decode_mcu tetap dipanggil atas entropy null. Diganti
  640 (header utuh, scan kurang); host hdr=1 start=1.
Ketiganya fix fixture test_batch3_library.cpp, oracle A/B
tidak dilemahkan (callback/kind sama, state awal sah).

batch_jpeg_decomp_leaf/main/comp ada di
test_batch_library.cpp (di luar slice; batch36 zeroing
fabrikasi belum rerun). Audit statis lapis berikutnya:
script comp memasang float_divisors untuk forward_DCT_float
dan start_pass_fdctmgr mode3; leaf post_process_1pass
memasang post buffer + cb upsample/quantize; tidak ditemukan
deref null statis yang terbukti sesudah zeroing. Risiko
tersisa BELUM TERBUKTI: overflow blok fabrikasi seedComp
(prep 56B di blok post 48B, fdct mgr 96B di blok idct 56B —
menulis ke blok arena berikutnya, sama kedua sisi) dan
method pointer controller yang tetap null sesudah zeroing
bila ada script yang mencapainya.
Split diag yang diminta bila crash bertahan sesudah rerun
batch36+37 (tanpa klaim, pola batch35): case diag terpisah
per simbol leaf (8) / main (6) / comp (6), masing-masing
orig-saja lalu rev-saja dengan fabrikasi+script yang sama,
satu run; simbol pertama yang crash di satu sisi saja
melokalisasi fixture vs rev. Jangan ubah fabrikasi sebelum
diag itu.

## 4. Sisa fail/crash library batch2/3

Dari JSONL 58cd5be: batch2 trio (§2), alc/alsource/nv/
mpg123/dsp/png crash; batch3 png (§1), mpg123 global,
alc/nvos/jpeg/android crash. Batch36 passthrough+nama
menangani cluster crash alc/nv/mpg123/dsp/android/nvos dan
global mpg123 (BELUM TERBUKTI rerun); batch37 menangani
png batch3, jpeg batch3, dan jalur safe_execute yang juga
dipakai case_batch2_png write/begin (free log berubah:
free(control) sekali, tanpa malloc/free jmp_buf).
Tidak ada fix tambahan yang terbukti statis untuk sisa
cluster itu; jangan normalisasi log.

## 5. Verifikasi host

- aarch64-linux-android26-clang++ -O2 -std=c++17 -fPIC
  -fsyntax-only: L12Png.cpp, L18PngRead.cpp,
  test_batch3_library.cpp lulus.
- Host target terkait: test_lib_l12_libpng 98 checks lulus,
  test_lib_l18_libpng ALL PASSED (build-host bersama;
  test_rt_png gagal link RtPNGImageRead — di luar slice,
  bukan dari perubahan ini, BELUM dicek apakah pre-existing
  di tree bersih karena worker lain aktif di build-host).

## 6. Urutan rerun yang diminta

1. Grup batch3 (png+jpeg dulu): membuktikan §1+§3.
2. Grup batch2: png write/begin sesudah safe_execute fix;
   trio hanya sesudah patch nv_libs §2 diterapkan pemiliknya.
3. Grup batch (jpeg leaf/main/comp): zeroing batch36;
   bila crash, split diag §3 satu run tanpa klaim.
4. Batch4/5 library seperti urutan batch36 §7.
