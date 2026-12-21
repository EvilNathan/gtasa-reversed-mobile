# Batch60 LIBRARY — dsp cosDiff (bukan rate), mpg jsbound disimpan, alc seed hrtf, diagnostik png-pre2

HEAD `f99ea01`, library verified 1670/2108 sisa 438.
Input batch59 library: batch2 10/29 (dsp FAIL 39c/10f
decay[0] orig 0,1204435 rev 7938,001, sisa decay
identik); batch3 11/53 (png FAIL 45c/6f colormapped1
@12 orig free(asing) rev malloc(n=8); mpg123 FAIL
66c/2f do_layer1 jsbound orig 32 rev 0; alc FAIL
53c/5f GetHrtf0 playback/capture orig "" rev NULL;
jpeg FAIL 20c/3f raster0 scanbytes beda 1-2);
batch4 22/34 (zlib/alc/nv PASS; globalctor FAIL
34c/4f TheCamera floats@608 orig pola poison rev 0).
Host saja: tanpa perangkat/commit/push, tanpa klaim
verified. Tanpa case/check baru.

## Fix source library (TERAMATI disasm ab39a4ce)

1. dsp ReverbUpdate s10=cosDiff, bukan rate
   (`L37AlBackends.cpp`): rate disimpan [sp,#0x1c]
   (0x304464, dibaca lagi 0x304758/0x304824);
   0x30463c `mov v10,v0` sesudah cosf(diffAngle)
   menimpa s10 dengan cosDiff. Tiga pemakaian s10
   sesudahnya salah dibaca rate:
   - 0x134 = sinf(diffAngle)/sqrt3/cosDiff
     (0x304650/54), bukan /rate. Decay[3] orig
     tan(0,8*pi/3)/sqrt3=0,642, cocok sum batch59.
   - 0x128 = cosDiff*(gain props+0xc * lateGain
     props+0x24) (0x3046c0/c8). Orig 0,1204435 =
     cos(0,8*pi/3)*0,6*0,3 persis; rev lama
     rate*0,18=7938.
   - 0x198+k = cosDiff*decayGain (0x3047fc fmul
     s0,s10,s11), bukan rate*decayGain. Field ini
     tak ter-dump fixture, akar laten.
   Barrier cos/sin batch57 tetap (urutan log sink).
2. mpg123 do_layer1 jsbound disimpan
   (`L26MpgMisc.cpp`): disasm 0x2d47a4-0x2d47c0
   x11=fr+0x9414, `str w8,[x11]` (mode==1 ?
   mode_ext*4+4 : 32). Batch46 "jsbound lokal"
   salah baca: mh-pre orig 0 adalah handle baru
   (dinolkan batch47), bukan sesudah layer1.
   Batch59 do_layer1 mh orig 32 rev 0 membuktikan.

## Fixture / diagnostik (slice library saja)

3. alc hrtfScript seed backend deterministik
   (`test_batch3_library.cpp`): skrip GetHrtf dulu
   tak seedBackend, snap playback/capture membaca
   sisa skrip open sebelumnya (orig nama "" pointer
   fabrikasi basi, rev NULL; 5 failure = 5 kind
   hrtf). Kini struct orig 0x8B3FA0/0x8B4030
   dinolkan dan pointer rev di-null-kan sebelum
   klaim, seperti seedBackend pra-initconfig.
   GetHrtf tak membaca backend.
4. png colormapped png-pre2 (`test_batch3_library.cpp`):
   png-pre batch59 cocok kedua sisi, divergensi
   tetap free(asing) vs malloc(n=8) @12. Baris baru
   men-tag kandidat free start_row/keep-unknown:
   read_buffer 0x490, row_buf 0x260, prev_row
   0x258, unknown_chunk.data 0x470, zowner 0x170.
   Belum ada fix source png; rerun menunjukkan
   pointer mana yang asing.

## Belum terfix (jujur)

- jpeg raster0: IdctPass diverifikasi ulang
  register-per-register vs disasm jpeg_idct_float
  0x571e24 (kolom+baris, tanda fnmsub f/j/l batch59
  benar, descale ((int)v+4)>>3 &0x3ff benar);
  tabel AAN start_pass 0x56ca10, konstanta YCC
  0x56c2e0, rounding h2v2_fancy 0x57134c, dan
  range-limit table cocok rev. Repro host rev
  (L07-L11, kJpeg16x8) menghasilkan row7 persis
  rev device (12,216,137,...); PIL row7
  (13,215,139,...) dekat orig (14,215,139,...).
  Akar beda 1-2 BELUM TERBUKTI; varian fancy-off,
  tanda lama, descale+0, quant transposed di
  salinan /tmp semua lebih jauh dari orig.
- globalctor TheCamera floats@608: orig pola
  poison (field CCam tak disentuh ctor orig), rev
  0 (ctor CCam source game menolkan). Di luar
  scope library (source/game dilarang slice ini);
  masking dump tidak dilakukan agar klaim tak
  dilemahkan.

## Potensi klaim (tanpa klaim verified)

- dsp: decay 0x128..0x144 berpotensi identik;
  10 failure di belakang @22 belum terlihat
  (echo/lateGains/gainsPtr).
- mpg123: do_layer1 berpotensi lolos; 1 failure
  lain di case itu belum terlihat.
- alc: 5 kind GetHrtf berpotensi lolos bila tak
  ada beda di belakang snap pertama.
- png/jpeg/globalctor: belum diharapkan lolos;
  png-pre2 yang dicari.

## Compile-check

- NDK aarch64-linux-android26-clang++ -std=c++17
  -fPIC -O2 -Isource -fsyntax-only -Wall -Wextra:
  L37AlBackends, L26MpgMisc bersih.
- Fixture test_batch3_library syntax-only NDK
  aarch64 (-Idevice-test/native -Isource) bersih.
- git diff --check file slice ini bersih (peringatan
  blank-line EOF di file wave15 slice lain, bukan
  slice ini).

## Rerun diminta

batch2, batch3, batch4 apa adanya.
