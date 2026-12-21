# Batch62 LIBRARY — LogLevel tunggal, echo raw-late, pan-norm EAX, png aliran nyata, veto TheCamera, varian jpeg gray

HEAD `67acde9`, library verified 1679/2108 sisa 429
(libpng 10, OpenAL 105, mpg123 62, jpeg 87,
OSWrapper Android 34, nv 57, global 14, game
service 6, OS base 6, zlib 5, war_media 41,
other 2). Input batch61 library: batch2 dsp FAIL
39c/4f (eax-pan-norm model hilang, 6 case lain
PASS termasuk mpg123 batch3 + trio/alc/alsource/
nv/mpg/png batch2); batch3 png FAIL 45c/6f
(colormapped1 @13 orig free(asing) caller-chain
png_safe_execute+0x64 < png_image_free+0x38 <
png_safe_execute+0x88, rev malloc n=8), alc FAIL
53c/2f (GetHrtf2 orig fputs Incompatible format
Stereo 22050hz, rev tanpa log), jpeg FAIL 20c/3f
(raster0 scanbytes beda 1-2), mpg/nvos/android
PASS; batch4 globalctor FAIL 34c/4f (TheCamera
floats@608 orig poison rev 0), zlib/alc/nv PASS.
Fix batch61 terbukti: dsp echo eax lolos (firstFail
pindah ke pan-norm), alc HRTF builtin kind1/4
lolos (failure 4->2), mpg123 PASS.
Plafon scope slice ini: klaim batch2-5 belum
verified 55 (batch2 dsp 4 + batch3 png6/alc3/
jpeg2 + batch4 globalctor2 = 17 gagal aktif;
batch5 dorman 38 belum rerun batch61). Sisa 374
di luar scope file ini (batch1 + tak terklaim).
Host saja: tanpa perangkat/commit/push, tanpa
klaim verified. Tanpa case/check baru.

## Fix source library (TERAMATI disasm orig)

1. alc LogLevel tunggal (`L37AlBackends.cpp/.h`):
   gate log GetHrtf orig 0x302804 GOT 0x851e60 ->
   LogLevel 0x85d958, cbz 0x302810 sebelum
   al_print Incompatible format 0x3028bc. Rev
   memakai L37AlLogLevel terpisah (=0, tak pernah
   di-seed alc_initconfig/fixture yang menulis
   rev_LogLevel), jadi kind2 (22050) + kind3
   (mono) rev tak log. Semua gate L37 kini
   LogLevel; definisi/extern L37AlLogLevel
   dihapus (tak ada pemakai lain di source/test).
2. dsp EAXVerbProcess echo raw-late
   (`L37AlBackends.cpp`): s11 orig = raw late
   line68 read (0x3166a4), lateIn[0]=s11*0x12c
   (0x3166b0), tapi echo v 0x316780
   `fmadd s0,s11,[s,#0x240],echo` memakai s11
   mentah. Rev lama v=echo+0x240*lateIn[0]
   (beda faktor 0x12c=0,8 fixture). Kini rawLate
   ditangkap sebelum lateInput, v=fmaf(rawLate,
   0x240, echo). lpStep dipaksa fmaf (fmadd
   LateReverb 0x3169d4 / echo 0x31678c).
   Ini kandidat akar 3 failure dsp sesudah
   pan-norm (eax one/64/impulse; zero lolos) —
   INFERENSI dari urutan check, belum firstFail
   langsung.

## Fixture (slice library saja)

3. dsp eax-pan-norm type (`test_batch2_library.cpp`):
   kind6 pan (0x40=2,0) tapi type props=1, jadi
   VerbProcess kedua sisi, log identik, model
   EAXVerbProcess hilang. Type kind6 kini 0x8000
   seperti kind1/2.
4. png colormapped aliran nyata
   (`test_batch3_library.cpp`): colormapped hanya
   dipanggil finish_read sesudah colormap sukses.
   Seed fabrikasi lama (processing+screen_gamma
   saja, fmt=8, background null) di luar kontrak:
   caller-chain batch61 membuktikan orig error ->
   png_image_free -> free(asing), rev lanjut
   malloc row_buf. Kini setup colormap diungkap
   (klaim case ini) dengan fmt penghasil
   processing kind (palette8->0, GA8->1, GA9->2,
   RGB10->3, RGBA11->4) + background terisi;
   kind5 bad tetap fabrikasi processing=9.
   Akar rev-vs-orig pada state fabrikasi BELUM
   TERBUKTI sebagai bug source (state tak pernah
   terjadi di aliran nyata).
5. globalctor pensiun veto TheCamera poison
   (`test_batch4_library.cpp`): floats@608 orig
   pola poison, rev 0 = field CCam tak disentuh
   ctor orig, dinolkan ctor CCam rev (source
   game, luar scope). Startup nyata TheCamera
   .bss nol sebelum _GLOBAL__sub_I, beda tak
   teramati. Seed TheCamera kini nol seperti
   .bss; global lain tetap poison, field yang
   diisi ctor tetap dibandingkan penuh.
6. jpeg varian grayscale (`test_batch3_library.cpp`):
   raster kind1 kini JPEG grayscale 16x8 q90
   (gradien x*16+y*8, tanpa h2v2 fancy/YCC
   chroma), bukan varian format-byte. Membedakan
   akar IDCT float vs upsample/YCC raster0.
   Akar raster0 tetap BELUM TERBUKTI (batch60:
   IdctPass/tabel AAN/YCC/fancy/rounding/
   range-limit cocok rev; orig idct fmadd2+
   fnmsub6 persis ekspresi rev).

## Potensi klaim (tanpa klaim verified)

- dsp 4: pan-norm + eax one/64/impulse
  berpotensi lolos semua.
- alc 3: GetHrtf kind2/3 log kini berpotensi
  cocok; alc_initconfig/alcOpenDevice sudah
  lolos di skrip sebelum GetHrtf.
- png 6: colormapped kind0-4 aliran nyata
  berpotensi lolos; kind5 + row kind lain di
  belakang 6 failure belum terlihat semua.
- globalctor 2: berpotensi lolos sesudah veto
  poison (frontend kind4/5 sudah lolos).
- jpeg 2: belum diharapkan lolos; hasil gray
  kind1 yang dicari untuk lokalisasi.
- batch5 dorman 38: minta rerun apa adanya
  (gz2/decode1/alc4/echo1/backend4/opensl3/
  osnv12/system2/jpeg9; menu sudah verified).

## Compile-check

- NDK aarch64-linux-android26-clang++ -std=c++17
  -fPIC -O2 -fsyntax-only -Wall -Wextra bersih:
  L37AlBackends.cpp, test_batch2/3/4_library.cpp.

## Rerun diminta

batch2, batch3, batch4, batch5 apa adanya.
