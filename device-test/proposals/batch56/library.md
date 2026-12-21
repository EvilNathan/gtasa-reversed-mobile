# Batch56 LIBRARY — dsp latePow, alc gagal tanpa DecRef, png ASSOC_ALPHA, jpeg pool permanen, mpg bo baru, zlib fast tanpa reduksi too-far

HEAD `312c448`, verified 15.498/18.265, library
1665/2108 sisa 443. Input batch55 library: batch2
dsp FAIL 39c/10f (ReverbUpdate verb @7 powf y orig
3d7f6fd2 rev 3bf765fe), sisanya PASS (trio/alc/
alsource/nv/mpg123/png); batch3 png FAIL 45c/9f
(direct6 @4 orig malloc90 rev free), mpg123 FAIL
66c/3f (synthdiag ch0 bergeser, ch1 identik), alc
FAIL 53c/8f (alcOpenDevice2 @7 orig free(H+0) rev
ClosePlayback), jpeg FAIL 20c/5f (raster0 @2 orig
src.init_source rev malloc16072), nvos/android
PASS; batch4 zlib_deflate FAIL 22c/3f (deflate3 @7
memcpy pending orig n=16416 rev 16406), trees/alc/
nv PASS, globalctor slice game. Host saja: tanpa
perangkat/commit/push, tanpa klaim verified. Tanpa
case/check/fixture baru; semua fix source library
dari disasm lib ab39a4ce (llvm-objdump NDK,
read-only).

## Fix source library (semua TERAMATI disasm)

1. dsp latePow (`L37AlBackends.cpp` ReverbUpdate):
   F(s,0x12c) bukan sqrt(1-cosDiff^2). Disasm
   0x3046cc-0x304720: powf(0.001, densityScale *
   0.041575 / decayTime) (konstanta rodata
   0x7338b8), sqrt(1-hasil^2) -> 0x12c, sebelum loop
   allpass/late. Cek angka: density 0,5 ->
   densityScale 3, y=3*0,041575/2=0,0623625 =
   3d7f6fd2 persis log orig @7; rev lama langsung
   powf allpass 0,0151/2=0,00755. cosDiff kini hanya
   dipanggil (log cos/sin tetap), hasil tak dipakai.
2. alc gagal OpenPlayback (`L32Alc.cpp`
   alcOpenDevice): tanpa DecRef/ClosePlayback.
   Disasm 0x2fd864-0x2fd8ac: pthread_mutex_destroy,
   al_free poison-walk (free basis H+0), baru
   SetNullError. Rev lama DecRef -> ClosePlayback
   dulu. Pola sama jalur gagal alcCaptureOpenDevice
   yang sudah PASS batch4.
3. png ASSOC_ALPHA (`L18PngRead.cpp`
   png_image_read_direct): change &= ~0x40 segera
   sesudah png_set_alpha_mode_fixed pertama.
   Disasm 0x297534 `and w22,w28,#~0x40`. Rev lama
   hanya membersihkan 0x40 di cabang linear (change
   &4) / add-alpha, jadi fmt 0x42 (COLOR|ASSOC)
   error "unsupported transformation" sebelum
   StartRow; orig lanjut malloc(90) + baca baris,
   validasi actual memuat format&0x40.
4. jpeg pool inputctl (`L10Jpeg.cpp`
   jinit_input_controller): AllocSmall pool
   PERMANENT (0), bukan IMAGE (1). Disasm
   0x56d87c-0x56d888 alloc_small(cinfo,0,0x30).
   Rev lama memicu chunk pool IMAGE pertama
   malloc(16072)=hdr+48+slop16000 di CreateDecompress
   sebelum init_source.
5. mpg bo baru (`L24MpgFormat.cpp` SynthBegin):
   channel 0 memakai bo sesudah update
   (bo+15)&15, bukan bo lama. Disasm synth_1to1
   0x2e2dac-0x2e2dd0: bo baru disimpan dan w24 itu
   yang dipakai dct64/sum; channel 1 membaca bo
   tersimpan. Menjelaskan synthdiag batch55 persis:
   bufs ch1 identik, ch0 rev buf0 = orig buf1,
   output awal sign-flip, sat 230 vs 183. Berlaku
   semua varian synth yang berbagi SynthBegin
   (plain/ntom, semua format).
6. zlib deflate_fast (`L47Zlib.cpp`): tanpa reduksi
   len<=5 filtered/too-far dan tanpa cap lookahead
   lokal; match_length hidup di state +0x88.
   Disasm 0x2af568-0x2af334: hasil longest_match
   (sudah cap lookahead di return 0x2b0280)
   langsung tally bila >=3. Cabang non-insert
   (0x2af470): match_length=0, ins_h dihitung tanpa
   syarat lookahead; loop insert menurunkan
   s->match_length sampai 0. Menjelaskan deflate3
   random level1: match len3 dist>4096 kini
   di-emit seperti orig, bukan jadi literal.

## Belum difix / risiko rerun

- Failure di belakang firstFail tiap case belum
  terlihat (dsp 10, png 9, alc 8, jpeg 5, zlib 3,
  mpg 3). Fix di atas menyasar akar firstFail;
  mpg layer2/3 dan dsp semua skrip ReverbUpdate
  berbagi akar yang sama, sisanya menunggu rerun.
- mpg SynthBegin dipakai juga synth yang sudah
  verified di isolasi (wave15/library1): bila
  fixture itu mengandalkan bo lama, rerun wave
  terkait bisa menunjukkan regresi — disasm
  synth_1to1 adalah patokan, laporkan apa adanya.
- zlib ins_h tanpa syarat membaca window[strstart+1]
  seperti orig; di luar fixture window harus punya
  1 byte sesudah strstart (kontrak orig sama).
- globalctor: slice game.

## Potensi klaim (BELUM TERBUKTI, rerun menentukan)

dsp, alc, png direct, jpeg, mpg do_layer, zlib
deflate — semua firstFail punya akar disasm yang
sudah difix. Tanpa klaim verified.

## Compile-check (TERAMATI)

NDK aarch64-linux-android26-clang++ -std=c++17
-fPIC -O2 -fsyntax-only -Wall -Wextra: L37AlBackends,
L32Alc, L18PngRead, L10Jpeg, L24MpgFormat, L47Zlib
semua bersih tanpa output. git diff --check
source/library bersih. Cek angka dsp y=3d7f6fd2
persis (float32 host).

File bersama tidak disentuh; tidak commit/push/ADB/
APK; samptest/lib/aset/TARGET.md tidak diubah
(disasm read-only). Dirty coremath/wave14/wave15/
game di tree milik slice paralel, bukan slice ini.

Rerun yang diminta integrator: batch2, batch3,
batch4 apa adanya.
