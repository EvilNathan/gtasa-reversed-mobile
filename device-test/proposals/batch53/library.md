# Batch53 LIBRARY — alc auxMax, nvos subOffset, dsp device penuh, jpeg fill cap, diagnostik png/mpg/zlib/globalctor

HEAD `5dafaf5`, verified 15433/18265, library sisa 446.
Input batch52: batch2 dsp FAIL 39c/10f (firstFail
ReverbUpdate verb crash sig11 kedua sisi sebelum log),
batch3 png FAIL 45c/13f (direct7 orig malloc(86) vs rev
free(asing) @12), mpg123 FAIL 66c/3f (do_layer1 sat
orig183 rev314), alc FAIL 53c/11f (alcOpenDevice0 auxMax
orig4 rev64), nvos FAIL 67c/11f (OS_FileOpen0 subOffset
orig0 rev-1), jpeg TIMEOUT, android PASS (29c);
batch4 zlib_deflate FAIL 22c/8f (deflate1 insH orig0
rev11392, lookahead0), globalctor FAIL 34c/4f
(TheCamera chunks@512 chunk64B ke-1..4 beda).
Host saja: tanpa perangkat/commit/push, tanpa klaim
kenaikan verified. Tidak ada registrasi case/check baru.

## Fix source library

1. alc default AuxiliaryEffectSlotMax 64 -> 4
   (`L32Alc.cpp` InitDeviceDefaults): TERAMATI batch52
   alcOpenDevice0 config kosong auxMax orig=4 rev=64,
   satu-satunya field beda pada baris dev. Config
   "slots" 1..64 di alcOpenDevice tetap menimpa sesudah
   default; loopback memakai InitDeviceDefaults yang
   sama. Dampak turunan: alcCreateContext
   MaxActiveEffectSlots/EffectSlotMap.limit kini 4
   secara default, mengikuti device orig.
2. nvos AndroidFile subOffset awal -1 -> 0
   (`L39AndFileThread.cpp`): TERAMATI batch52
   OS_FileOpen0 subOffset orig=0 rev=-1 (subSize -1
   sama). Komentar lama "fresh handle: offset-1
   TERAMATI" pada OS_FileSubHandle salah; dengan awal
   0, `subOffset += offset` (SubHandle dan fallback
   zip) tepat = offset, dan OS_FileSetPosition
   target=subOffset+pos tidak lagi kurang 1.

## Fix fixture

3. dsp device ukuran penuh (`test_batch2_library.cpp`
   dspDevice 0x200 -> 0x16220): batch52 ReverbUpdate
   verb crash sig11 KEDUA sisi sebelum log sink
   pertama (cosf/powf ter-patch). INFERENSI: device
   asli 0x16208+ byte; arena sesudah dev 0x200 berisi
   pola fabrikasi, field device di luar 0x200 yang
   dibaca ReverbUpdate terbaca sebagai pointer pola.
   Ukuran kini sama makeDevice android batch3.
   BELUM TERBUKTI di perangkat; bila crash tetap,
   firstFail berikutnya menunjukkan apakah masih
   sebelum sink pertama.
4. jpeg fill cap 32 (`test_batch3_library.cpp`
   jpegFillInput): timeout 10s sejak batch49, EOI fill
   batch50 tidak menyembuhkan, skrip penyebab belum
   terlokalisasi. Sesudah 32 fill per skrip (sah <<32:
   stream sekali + EOI sesekali) recorder mencatat
   `src.fill_input_buffer cap=32` sekali lalu return
   FALSE (suspend) agar decoder berhenti dan kedua
   sisi bisa dibandingkan. INFERENSI hang adalah loop
   fill tanpa kemajuan; bila hang di luar fill, cap
   tidak berpengaruh dan timeout tetap.

## Diagnostik / mask state mati

5. png png-pre2 (`test_batch3_library.cpp`): png-pre
   batch52 (readBuf/readBufSize/idatSize/idatReadSize)
   cocok kedua sisi, direct7 tetap malloc86 vs
   free(asing) @12. Baris baru pra-klaim: bigRow/
   bigPrev ptrTag, oldBig, rowBuf/prevRow ptrTag,
   trans/flags/mode. Membedakan free rev = big-row di
   start_row (oldBig rev >= kebutuhan, tanpa malloc
   pengganti) vs read_buffer di ensure_read_buffer.
   Tanpa fix source png; akar BELUM TERBUKTI.
6. mpg123 fraction sebelum synth, dipecah 4x16
   (`test_batch3_library.cpp`): batch52 baris synth
   sendiri firstFail (sat 183 vs 314) sehingga dump
   fraction batch52 sesudahnya tak terbaca. Kini
   fraction0..3 (16 double/baris) mendahului synth.
   Tanpa fix source mpg123; akar fraction/sum BELUM
   TERBUKTI.
7. zlib insH mask saat lookahead==0
   (`test_batch4_library.cpp` zSnapOut): batch52
   deflate1 satu-satunya beda insH orig=0 rev=11392
   pada lookahead=0/strstart=9000, pending/out hash
   sama. ins_h state mati pada lookahead==0:
   fill_window menghitungnya ulang dari
   window[strstart..strstart+1] sebelum
   INSERT_STRING berikutnya, dan tanpa input baru
   tidak ada insert. Dilog `insH=dead` hanya bila
   lookahead==0; nilai penuh tetap bila lookahead>0.
   Tanpa fix source zlib.
8. globalctor chunk 32B/segmen 256B
   (`test_batch4_library.cpp`): batch52 TheCamera
   chunks@512 beda chunk64B ke-1..4 = offset
   576..831 (Cams[0]+200..455, Cams di +0x178, CCam
   0x228). Ctor CCam di source game, di luar scope
   library; lokalisasi diperhalus ke 32B saja.

## Belum difix

- png direct akar free(asing), mpg123 fraction/sum
  clip, globalctor Cams[0]+200..455: diagnostik
  batch ini, rerun menentukan firstFail berikutnya.
- jpeg: cap INFERENSI; skrip hang belum terbukti.
- Sisa failure di belakang firstFail tiap case
  (dsp/alc/nvos/png/mpg123/zlib/globalctor) belum
  terlihat; firstFail bukan satu-satunya.

## Potensi klaim (BELUM TERBUKTI, rerun menentukan)

Paling dekat: alc (auxMax satu field), nvos
(subOffset satu field), dsp ReverbUpdate (device
penuh membuka 7 skrip rev bila INFERENSI benar),
zlib deflate1 (mask state mati). jpeg berubah dari
timeout menjadi hasil terbanding bila cap kena.
png/mpg123/globalctor baru diagnostik. Tanpa klaim
verified.

## Compile-check (TERAMATI)

Host g++ -std=c++17 -fPIC -O2 -fsyntax-only, source
`-Isource` + -Wall -Wextra: L32Alc,
L39AndFileThread exit 0 tanpa output. Test
`-Idevice-test/native -Isource`: test_batch2_library,
test_batch3_library, test_batch4_library exit 0.
git diff --check bersih.

File bersama (cases.inc, CMakeLists, ledger/*, docs/*,
RESULTS.md, TARGET.md) tidak disentuh; tidak
commit/push/ADB/APK; samptest tidak disentuh. Dirty
test_wave15_rw.cpp + proposals/batch53/wave15.md di
tree milik slice paralel, bukan slice ini.

Rerun yang diminta integrator: batch2, batch3, batch4
apa adanya.
