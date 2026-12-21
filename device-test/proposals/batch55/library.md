# Batch55 LIBRARY — alc strcasecmp kedua, dsp sincosf barrier, png filler-after bit, zlib tally inline tanpa matches, jpeg fill EOI-sekali+suspend, mpg diagnostik synth

HEAD `1c126f6`, library verified 1665/2108 sisa 443.
Input batch54 library: batch2 dsp FAIL 39c/10f
(ReverbUpdate verb log @5 orig cosf diffusion vs rev
powf allpass), batch3 png FAIL 45c/13f (direct7 flags
orig 007050ca rev 0070504a), mpg123 FAIL 66c/3f
(fraction cocok, sat synth 183 vs 230), alc FAIL
53c/11f->9f (alcOpenDevice1 log @2 orig
strcasecmp "openal-soft" vs rev malloc), nvos PASS,
jpeg TIMEOUT 10s (cap raise batch54 tak kena),
android PASS; batch4 zlib_deflate FAIL 22c/4f
(deflate2 noflush matches orig 0 rev 36), globalctor
FAIL (slice game, di luar scope), trees/alc/nv PASS.
Host saja: tanpa perangkat/commit/push, tanpa klaim
kenaikan verified. Tanpa case/check baru.

## Fix source library

1. alc cek nama kedua strcasecmp (`L32Alc.cpp`):
   strcmp lama tak terlog recorder; TERAMATI batch54
   orig strcasecmp("Fab Device","openal-soft")=-9.
2. dsp sincosf barrier (`L37AlBackends.cpp`
   ReverbUpdate): compiler menggabung
   cosf+sinf(diffAngle) jadi sincosf yang tak
   terpatch recorder GOT, jadi log cos/sin diffusion
   rev hilang (prefix cosf lp + 4 powf early cocok,
   log @5 rev langsung powf allpass). Barrier asm
   per-arch di antara kedua call. TERAMATI host -O2:
   versi HEAD 1 call sincosf, sesudah barrier 0,
   cosf+sinf terpisah.
3. png bit 0x80 = filler AFTER (`L18PngRead.cpp`,
   `L19PngRtran.cpp`, `L16PngWrite.cpp`): model lama
   terbalik di tiga situs yang saling mengompensasi
   piksel (arg add_alpha bool AFIRST, row
   at_start=bit set, validasi AFIRST=bit set) tapi
   snapshot flags beda (direct7 orig bit set untuk
   filler-after). Kini arg 1=after/2=before,
   at_start=bit clear (pola TERAMATI write L20
   at_start=1&~(flags>>7)), validasi AFIRST=bit
   clear, write_png arg 2/1. set_filler flags==1 ->
   bit set terverifikasi lib2, tidak diubah.
4. zlib tally inline tanpa matches (`L47Zlib.cpp`):
   deflate_fast/slow kini tally_inline (replikasi
   _tr_tally tanpa matches++). TERAMATI batch54
   deflate2 matches orig 0 rev 36 field lain sama;
   _tr_tally langsung trees orig menaikkan matches,
   jadi beda di jalur deflate. matches tak dibaca
   siapa pun di rev; _tr_tally sendiri tak diubah.

## Fix fixture

5. jpeg fill (`test_batch3_library.cpp`): EOI hanya
   sekali lalu return FALSE (suspend), fill tak
   pernah buffer 0 byte, cap raise backstop 40.
   Sim host rev: kind3 len0 fill 0 byte -> INPUT_BYTE
   underflow bytes_in_buffer, decoder membaca memori
   sesudah copy tanpa fill lagi (hang tanpa cap,
   timeout batch54); kind2 terpotong EOI berulang
   dikonsumsi data DQT -> fill loop. kind3 len 0->4
   (SOI+APP0 tanpa length): len0 EOI -> JERR_NO_SOI
   error_exit exit(1) kedua sisi tak terbanding;
   len4 header suspend rc0. Sim host rev sesudah
   fix: raster 0/1 rc1 1 fill, kind2 rc0 3 fill,
   kind3 rc0, mcu 0/1 rc1.
6. mpg diagnostik synth (`test_batch3_library.cpp`):
   baris synthdiag sebelum synth: hash decwin penuh
   544 double, hash buf0/buf1 kedua kanal 256
   double, 32 sample output pertama. Fraction+
   decwinmax+bo cocok batch54 tapi sat 183 vs 230;
   diagnostik membedakan tabel decwin vs riwayat
   dct64 vs sum synth. Tanpa fix mpg batch ini.

## Belum difix

- mpg123 sat synth: menunggu synthdiag rerun.
- jpeg: orig sisi belum teramati; fill semantics
  baru bisa mengubah log mcu kind1 bila orig minta
  fill ketiga (FALSE suspend vs EOI lama).
- png AFIRST format (arg 2) belum ada skrip fixture;
  model dari konsistensi bit, BELUM TERBUKTI A/B.
- Sisa failure di belakang firstFail tiap case
  (dsp/alc/png/zlib) belum terlihat.
- globalctor: slice game.

## Potensi klaim (BELUM TERBUKTI, rerun menentukan)

Paling dekat: dsp (sincosf terbukti host), alc
(satu log), zlib deflate2 (matches), png direct
(flags), jpeg timeout -> hasil terbanding.
mpg123 hanya diagnostik. Tanpa klaim verified.

## Compile-check (TERAMATI)

Host g++ -std=c++17 -fPIC -O2 -fsyntax-only -Wall
-Wextra: L32Alc, L37AlBackends, L16PngWrite,
L18PngRead, L19PngRtran, L47Zlib, test_batch3_library
exit 0 tanpa output. Asm L37 -O2: sincosf 1->0.
Sim host jpeg rev di atas. git diff --check bersih.

File bersama tidak disentuh; tidak commit/push/ADB/
APK; samptest/lib/aset/TARGET.md tidak disentuh.
Dirty coremath/wave14/wave15/game Vehicles di tree
milik slice paralel, bukan slice ini.

Rerun yang diminta integrator: batch2, batch3, batch4
apa adanya.
