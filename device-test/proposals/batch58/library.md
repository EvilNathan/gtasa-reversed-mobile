# Batch58 LIBRARY — zlib fill n=0, alc tanpa strdup nama, png filter arg5, jpeg tanda IDCT f/j/l, dsp gain 0x128, diagnostik dsp/mpg

HEAD `6a89b52`, verified 15.566/18.265, library
1665/2108 sisa 443. Input batch57 library: batch2
10/29 (dsp FAIL 39c/10f ReverbUpdate verb @20 dump
state, cos/sin batch57 terbukti lewat); batch3 11/53
(png FAIL 45c/7f colormapped0 buffer hash beda,
colormap/rowStep sama; mpg123 FAIL 66c/3f synthdiag
decwin/bufs identik out0 negasi persis; alc FAIL
53c/7f alcOpenDevice3 orig open dev=1 vs rev
strdup("OpenAL Soft"), TrapAlcError batch57 terbukti
lewat kind2; jpeg FAIL 20c/3f raster0 scanbytes beda
1-2 sistematis); batch4 21/34 (zlib_deflate FAIL
22c/1f fill_window0 orig snap totalIn=436 vs rev
memcpy n=0, mask part batch57 terbukti lewat
deflate4; globalctor slice game). Host saja: tanpa
perangkat/commit/push, tanpa klaim verified. Tanpa
case/check baru.

## Fix source library (semua TERAMATI disasm ab39a4ce)

1. zlib fill_window n=0 (`L47Zlib.cpp`): more=0 +
   avail_in>0 kini return sebelum adler/memcpy.
   Disasm 0x2affa4 cbz w21 -> 0x2b0010 melewati
   adler32+memcpy. Menjelaskan batch57 fill0: panggilan
   kedua more=0, rev memcpy(n=0) terlog recorder.
2. alc tanpa strdup nama default (`L32Alc.cpp`
   alcOpenDevice): baris `if (!dev->DeviceName)
   strdup("OpenAL Soft")` dihapus. Disasm
   0x2fd864-0x2fd8b0: OpenPlayback sukses -> langsung
   cek DefaultEffect, tanpa cek DeviceName. Backend
   yang tak mengisi nama membiarkan nama null (kind3).
   Loopback strdup("Loopback") tidak disentuh.
3. png filter argumen kelima (`L18PngRead.h/.cpp`):
   deklarasi png_read_filter_row 4-arg menempel ke
   definisi extern "C" 5-arg L14 (simbol sama), jadi
   filter terbaca sampah register di png_read_row.
   Disasm 0x2a1f78 sub w8,w4,#1 membuktikan arg5.
   Menjelaskan colormapped0: byte filter fixture
   Sub/Up (raw i%4 menimpa filter byte) tak
   direkonstruksi benar di rev. Berdampak semua
   png_read_row berfilter != 0.
4. jpeg tanda IDCT (`L11Jpeg.cpp` IdctPass): f, j, l
   dibalik ke bentuk fnmsub orig: f=e2-e3*1.414213538
   (0x571f90), j=z5-o3*1.082392216 (0x571fb8),
   l=k-d*1.414213538 (0x571fc8); row pass
   0x5720ac/0x5720f8 sama. Model lama negasi
   ketiganya (g/h tertukar, m terbalik). Menjelaskan
   scanbytes beda 1-2 sistematis per kanal batch57.
5. dsp gain late 0x128 (`L37AlBackends.cpp`
   ReverbUpdate): rate*gain(props+0xc)*lateGain
   (props+0x24), bukan rate*diffusion*lateGain.
   Disasm 0x3046a8 ldp s11,s0,[props,#8]
   (s11=diffusion, s0=gain), 0x3046c0/0x3046c8.
   Catatan jujur: sum decay orig batch57 (5,607,
   max 0,949) tidak cocok nilai rate-scaled mana pun
   di 0x128 — BELUM TERBUKTI kenapa; diagnostik
   pecah dump di bawah yang akan menunjukkan field
   persisnya di rerun. Fix faktor ini tetap dari
   disasm, bukan dari angka dump.

## Fixture / diagnostik (slice library saja)

6. dsp dump reverb dipecah 4 baris
   (`test_batch2_library.cpp`): lp/phase, early,
   decay 0x128..0x144 + decay2 0x148..0x164,
   lateGains/echo/gainsPtr. Satu baris lama terpotong
   di firstFail sebelum sisi rev terbaca.
7. mpg synthdiag dipecah (`test_batch3_library.cpp`):
   baris decwin/bufs + bo akhir, baris out0 sendiri.
   Sign-flip out0 belum terfix: sum A rev cocok
   disasm synth_1to1 0x2e2e68-0x2e2ee4 persis
   (-w0b0+w1b1+w2b2-...), boPre cocok kedua sisi
   tapi nilainya tak terbaca; bo di baris synthdiag
   membedakan paritas jalur dct64 di rerun.

## Potensi klaim (tanpa klaim verified)

- zlib: fill_window0 berpotensi lolos; 1 failure
  tersisa di case itu.
- alc: alcOpenDevice3 berpotensi lolos; failure
  lain di belakangnya belum terlihat.
- png: colormapped0 berpotensi lolos; kind1-5 di
  belakangnya belum terlihat.
- jpeg: raster0 berpotensi lolos bila tanda IDCT
  satu-satunya akar; upsample belum terpisah.
- dsp: belum diharapkan lolos penuh; dump terpecah
  yang dicari, 10 failure di belakang @20.
- mpg123: belum ada fix source; diagnostik bo yang
  dicari, do_layer1 belum diharapkan lolos.

## Compile-check

- NDK aarch64-linux-android26-clang++ -std=c++17
  -fPIC -O2 -Isource -fsyntax-only -Wall -Wextra:
  L47Zlib, L32Alc, L37AlBackends, L18PngRead,
  L11Jpeg bersih.
- Fixture test_batch2_library + test_batch3_library
  syntax-only NDK aarch64 (-Idevice-test/native)
  bersih.
- git diff --check slice library bersih.

## Rerun diminta

batch2, batch3, batch4 apa adanya.
