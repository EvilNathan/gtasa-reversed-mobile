# Batch57 LIBRARY — dsp urutan cos/sin, png colormap skip alpha-mode, alc TrapAlcError, mpg sum C, zlib snap part mask, diagnostik jpeg/mpg

HEAD `6863ee5`, verified 15.546/18.265, library
1665/2108 sisa 443. Input batch56 library: batch2
10/29 (dsp FAIL 39c/10f, ReverbUpdate verb @5 orig
cosf(x=3f567750)=3f2b4c24 rev sinf=3f3e3ebe);
batch3 11/53 (png FAIL 45c/8f colormap4 @4 orig
flags=00700000 screenGamma=0 rev flags=00704000
screenGamma=219232; mpg123 FAIL 66c/3f synthdiag
decwin+bufs identik, out0 rev negasi persis orig;
alc FAIL 53c/8f alcOpenDevice2 @8 orig raise(5)=0
rev open berikutnya; jpeg FAIL 20c/3f raster0
@4121 rc/buf/pDstNull sama, hash scanline beda);
batch4 21/34 (zlib_deflate FAIL 22c/2f deflate4
@11 heap/lmax/dmax/blmax/bl/blCount sama, dynL/
dynD beda). Host saja: tanpa perangkat/commit/push,
tanpa klaim verified.

## Fix source library

1. dsp urutan cos->sin (`L37AlBackends.cpp`
   ReverbUpdate): cosDiff kini input barrier asm
   (aarch64 `"+w"(diffAngle) : "w"(cosDiff)`, x86_64
   dan fallback setara). INFERENSI kuat: sejak batch56
   hasil cosDiff tak dipakai nilai, barrier batch55
   hanya memuat diffAngle, jadi compiler bebas
   menjadwalkan sinf sebelum cosf — persis firstFail
   batch56. Dependensi cosf->barrier->sinf memaksa
   urutan tanpa mengubah nilai dan tetap mencegah
   sincosf. Compile-check NDK aarch64 -O2: assembly
   `bl cosf` lalu `bl sinf`, tanpa sincosf.
2. png colormap skip alpha-mode (`L18PngRead.cpp`
   png_image_read_colormap): png_set_alpha_mode_fixed
   (0, 219232) dilewati untuk color_type palette (3)
   dan gray bit_depth<=8; jalur lain tetap. TERAMATI
   disasm orig 0x295f54: satu-satunya call alpha-mode
   di 0x297030; palette+gray<=8 selesai di packing
   check 0x296d0c lalu 0x296d34 b 0x297034 melewati
   call, RGB/RGBA/GA/gray16 masuk 0x297020.
   Menjelaskan colormap4 gray4 batch56 (screen_gamma
   orig 0, flags tanpa 0x4000 rtran_begin). Catatan:
   png_set_tRNS_to_alpha palette rev tidak diubah —
   jalur palette sukses belum teramati A/B (fixture
   kind0 berhenti di error background).
3. alc TrapAlcError (`L32Alc.cpp`, komentar header
   `L32Alc.h`): helper SetDeviceError/SetNullError
   kini membaca TrapAlcError (byte 0x8b4648), bukan
   TrapALError (0x8b45fd); definisi TrapAlcError
   dipindah sebelum helper. TERAMATI disasm
   alcOpenDevice 0x2fd860-0x2fd89c: OpenPlayback
   gagal -> mutex destroy + free device, load byte
   0x8b4648, raise(5) bila nonzero, baru simpan
   LastNullDeviceError. Menjelaskan batch56:
   ALSOFT_TRAP_ALC_ERROR=true dari initconfig kind1
   bertahan, orig raise, rev tidak. Jalur AL murni
   (L31/L33/L34/L35/L36/L38) tetap TrapALError,
   tidak disentuh.
4. mpg sum C synth (`L24MpgFormat.cpp` SynthSum
   j=17..31): sum = win[0]*buf[0] -
   sum_{k=1..15} win[-k]*buf[k], win =
   decwin+495+bo1-32(j-17), buf = b0+512-16j.
   TERAMATI disasm synth_1to1 0x2e2fbc-0x2e3064:
   x8=decwin+495+bo1, d2=W[495+bo1]*B[0], fnmadd
   W[494+bo1]*B[1], fmsub berurutan W[-k]*B[k].
   Rumus lama bergeser satu indeks + tanda. Sim host
   fixture layer1: out0 tak berubah (32 sample
   pertama sum A j=0..15), rc clip do_layer1
   227 -> 196, mendekati orig 183. BELUM TERBUKTI
   menyelesaikan sign-flip out0 — akar itu belum
   ketemu, tanda global SynthSum TIDAK dibalik
   (isolasi synth wave15 bo=0 sudah verified).

## Fixture / diagnostik (slice library saja)

5. zlib snap part/noflush maskInternal
   (`test_batch4_library.cpp`): zSnapOut part dan
   noflush kini maskInternal=true seperti snap final
   batch54. Alasan: di luar _tr_flush_block, separuh
   len daun + node internal dyn tree dan heap/depth
   adalah state mati (build_tree/gen_bitlen
   menimpanya sebelum dibaca); freq daun live tetap
   dibandingkan penuh, heapLen/heapMax/lmax/dmax/
   blmax/bl/blCount tetap dilog. Batch56 deflate4
   hanya dynL/dynD yang beda dengan semua field live
   sama. Snap build_tree langsung (trees kind3)
   tetap tanpa mask — di sana internal/len adalah
   produk klaim.
6. jpeg diagnostik scanbytes (`test_batch3_library
   .cpp` rasterScript): sebelum baris raster, dump
   64 byte pertama scanline + hash region
   0x000-0x0ff / 0x100-0x8ff / 0x900-0x9ff. Batch56
   raster0 rc/buf/pDstNull sama, hanya hash scanline
   beda; pixel loop membaca pola lama +0x100..+0x8ff
   (quirk TERAMATI disasm 0x573bcc, row base buffer),
   jadi beda ada di byte decode +0x00.. (row terakhir
   16px x 4B) atau region luar loop. Sim host rev:
   row 4B/pixel, nilai dekat referensi PIL tapi
   beda 1-2 di sebagian sample (IDCT/upsample) —
   BELUM TERBUKTI akar; byte orig dari rerun akan
   membedakan IDCT vs upsample vs region tulis.
   Row pointer TIDAK diubah ke +0x100.
7. mpg diagnostik boPre (`test_batch3_library.cpp`
   doScript): baris setup kini memuat bo + fill
   sebelum do_layer. Sim host: bo awal 1
   mereproduksi out0 rev batch56 persis, bo awal 0
   mereproduksi out0 orig tapi bo akhir 4 (orig 5);
   paritas bo awal menentukan tanda blok pertama.
   Kontradiksi bo akhir vs tanda belum terpecahkan;
   boPre kedua sisi dari rerun membedakan setup
   get_next_frame vs urutan synth do_layer.

## Potensi klaim (tanpa klaim verified)

- dsp: berpotensi membuka case_batch2_dsp bila
  urutan cos/sin satu-satunya akar awal; 10 failure
  di belakang firstFail belum terlihat.
- png: berpotensi membuka colormap kind4; failure
  lain di belakangnya belum terlihat.
- alc: berpotensi membuka alcOpenDevice kind2;
  failure lain di belakangnya belum terlihat.
- zlib: deflate4 berpotensi lolos snap part; resume
  + snap final sesudahnya belum teramati.
- mpg123: sum C mendekatkan rc clip (227->196 host,
  orig 183) tapi sign-flip out0 belum terfix;
  do_layer1 belum diharapkan lolos, diagnostik boPre
  yang dicari.
- jpeg: belum ada fix source; diagnostik scanbytes
  yang dicari, raster0 belum diharapkan lolos.

## Compile-check

- NDK aarch64-linux-android26-clang++ -std=c++17
  -fPIC -O2 -Isource -fsyntax-only -Wall -Wextra:
  L37AlBackends, L32Alc, L18PngRead, L24MpgFormat
  bersih.
- Fixture test_batch3_library + test_batch4_library
  syntax-only NDK aarch64 (-Idevice-test/native)
  bersih.
- Sim host mpg123 (g++ -O2, L2*.cpp): sebelum rc227,
  sesudah sum C rc196, out0 identik, bo akhir 5,
  fill 1536.
- Assembly L37 -O2 aarch64: cosf sebelum sinf,
  tanpa sincosf.
- git diff --check slice library bersih.

## Rerun diminta

batch2, batch3, batch4 apa adanya.
