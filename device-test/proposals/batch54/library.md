# Batch54 LIBRARY — alc nama, png AFIRST, mpg muls[ba+1], dsp math-recorder rekursi, nvos load_file asli, jpeg cap raise, zlib mask final, globalctor dump float

HEAD `65cd788`, verified 15452/18265, library sisa 446.
Input batch53: batch2 dsp FAIL 39c/10f (ReverbUpdate verb
crash sig11 kedua sisi sebelum log, device penuh batch53
tidak menyembuhkan), batch3 png FAIL 45c/13f (direct7
orig malloc(86) vs rev free(asing) @13, png-pre/pre2
cocok), mpg123 FAIL 66c/3f (do_layer1 fraction0 head
orig -1.079932,-1.714286 rev -2.519842,-4), alc FAIL
53c/11f (alcOpenDevice1 orig strcasecmp("Fab Device",
"OpenAL Soft")=-9 vs rev malloc(99151) @1), nvos FAIL
67c/4f (nv_load_program0 crash orig sig11 sesudah
fopen("/storage/shader/fab.vert")=H+16), jpeg TIMEOUT
10s (cap fill 32 batch53 tidak kena), android PASS;
batch4 zlib_deflate FAIL 22c/8f (deflate1 dynL/dynD beda,
bl/blCount/heapLen sama; insH mask batch53 bekerja),
globalctor FAIL 34c/4f (TheCamera chunks@512 chunk0-2
sama, chunk3 beda, rev chunk4-6 hash identik).
Host saja: tanpa perangkat/commit/push, tanpa klaim
kenaikan verified. Tidak ada registrasi case/check baru.

## Fix source library

1. alcOpenDevice normalisasi nama (`L32Alc.cpp`):
   kosong/"OpenAL Soft" (strcasecmp)/"openal-soft"
   (strcmp, tak terlog) -> nullptr sebelum AllocDevice,
   pola alcCaptureOpenDevice. TERAMATI batch53 log
   pertama orig strcasecmp nama vs "OpenAL Soft" sebelum
   malloc device; rev langsung malloc. Urutan sesudah
   cek backend, seperti capture.
2. png validasi AFIRST terbalik (`L18PngRead.cpp`
   png_image_read_direct): flags 0x80 = filler at_start
   (set_filler flags==1, row transform L19
   at_start=flags&0x80), jadi actual|=0x20 hanya bila
   bit SET, bukan clear. Kondisi lama membuat
   RGB->RGBA filler-after selalu "invalid
   transformations" di rev: direct7 orig lanjut baca
   IDAT malloc(86), rev error + free cleanup.
   TERAMATI sim host rev (PNG direct7 sama): sebelum
   fix rc=0 "invalid transformations" tanpa malloc86;
   sesudah fix rc=1, malloc(86) muncul.
3. mpg123 do_layer1 muls[ba+1] (`L26MpgMisc.cpp`, 3
   situs): kScale[m]=2/(2^m-1) untuk m>=2 adalah faktor
   requantisasi alokasi ba=m-1 (sample ba+1 bit); baris
   1/2 = -/+2/3 grouped layer2. TERAMATI rasio head
   fraction0 orig/rev = 3/7 = kScale[3]/kScale[2].
   Layer2 muls[bits] tetap (bits = bit sample).
   TERAMATI sim host rev frame do_layer1 sama: fraction0
   head kini -1.07993233,-1.71428571 persis orig
   batch53; rc clip sim 230 vs orig 183, jadi sisa beda
   synth/clip BELUM TERBUKTI tuntas.

## Fix fixture

4. dsp math recorder rekursi (`test_batch2_library.cpp`
   + `test_batch3_library.cpp` rec_cosf/sinf/log10f/
   powf/atan2f/sqrtf): hasil math kini lewat realFor
   (slot GOT lama), bukan std::cos/pow/dst. Adapter
   hidup di DSO rev yang sama, jadi std::cos(float)
   memanggil GOT cosf yang sudah di-patch ke rec_cosf
   sendiri: rekursi tak berujung, crash sig11 kedua sisi
   sebelum log pertama (log math sesudah hasil dihitung).
   Itu akar ReverbUpdate verb crash batch52+53, bukan
   ukuran device; sim host ReverbUpdate rev seed sama
   aman. Want substring dsp "math.cosf" dst yang tak
   pernah cocok format log diperbaiki ke "cosf(x=",
   "atan2f(y=", "log10f(x=".
5. nvos load_file badan asli kedua sisi
   (`test_batch3_library.cpp`): recorder load_file
   rev-saja dilepas (pola NvFOpen batch50); orig crash
   batch53 adalah ftell(FILE fabrikasi fopen recorder)
   di badan load_file asli. Sink baru fabrikasi-aman
   ftell/fseek/fread (isi deterministik 41 byte shader,
   posisi reset tiap fopen) + fclose/ferror
   fabrikasi-aman (pola fflush batch49) + operator
   new[]/new ke rec_malloc agar buffer shader heap-tag
   deterministik. progScript seed eksplisit
   storageRoot="/storage"/basePath/sManager/
   storageFiles/assetNull (sebelumnya sisa skrip
   OS_FileOpen); mutasi pindah ke fread pertama (1318).
6. jpeg cap raise (`test_batch3_library.cpp`): cap fill
   32 batch53 return FALSE tidak menyembuhkan timeout;
   pemanggil yang mengabaikan suspend bisa mengulang
   fill tanpa log baru. Cap fill kini log + raise
   SIGSEGV (crash-guard: fail bernama skrip+sisi+log
   cap). Cap baru RwRGBAToPixel 8192 (sah 512x8=4096
   per skrip raster), skip_input_data 1000,
   resync_to_restart 1000, semua log+raise; counter
   reset di makeSrc. Hang berubah jadi crash
   terlokalisasi, bukan timeout tanpa firstFail.
   Akar hang sendiri BELUM TERBUKTI.
7. zlib mask snap deflate final
   (`test_batch4_library.cpp`): zSnapOut "deflate"
   sesudah flush finish kini maskInternal=true (analisis
   state mati batch48 snap flush trees: separuh len/dad
   daun basi + node internal + heap/depth ditimpa
   build_tree berikut). Batch53 deflate1 hanya dynL/
   dynD beda, pending/out/bl/blCount/heapLen sama.
   Snap part/noflush tetap tanpa mask.

## Diagnostik

8. globalctor dump float TheCamera offset 608..767
   (`test_batch4_library.cpp`, 4 baris x10 float sebelum
   chunk): batch53 chunk3 (608..639, Cams[0]+232..263)
   beda, rev chunk4-6 (640..735) hash identik = nol,
   orig semua beda. Nilai float menunjukkan field CCam
   yang diisi ctor orig tapi nol di rev. Ctor CCam di
   source game, di luar scope library; tanpa fix.

## Belum difix

- mpg123 sisa clip synth (rc sim host 230 vs orig 183)
  sesudah fraction cocok di head; rerun menentukan
  apakah fraction penuh kini sama dan firstFail pindah
  ke synth.
- jpeg akar hang: cap raise hanya melokalisasi.
- globalctor Cams[0]+232..: diagnostik float, fix di
  slice game.
- Sisa failure di belakang firstFail tiap case
  (dsp/alc/nvos/png/mpg123/zlib) belum terlihat.

## Potensi klaim (BELUM TERBUKTI, rerun menentukan)

Paling dekat: dsp ReverbUpdate/EAX (rekursi recorder
adalah akar crash kedua sisi), alc alcOpenDevice
(normalisasi satu log), png direct (sim host rc 0->1
+ malloc86), nvos nv_load_program (badan asli +
sink FILE fabrikasi), zlib deflate1 (mask state mati).
mpg123 fraction membaik terukur di sim host, clip
masih beda. jpeg berubah timeout -> hasil terbanding
atau crash bernama. Tanpa klaim verified.

## Compile-check (TERAMATI)

Host g++ -std=c++17 -fPIC -O2 -fsyntax-only -Wall
-Wextra: source `-Isource` L32Alc, L18PngRead,
L26MpgMisc exit 0 tanpa output. Test
`-Idevice-test/native -Isource`: test_batch2_library,
test_batch3_library, test_batch4_library exit 0 tanpa
output. git diff --check bersih. Sim host: png direct7
rc=1 + malloc(86) sesudah fix; mpg123 do_layer1
fraction0 head persis orig, rc 230 vs orig 183;
ReverbUpdate rev seed dsp aman di host.

File bersama (cases.inc, CMakeLists, ledger/*, docs/*,
RESULTS.md, TARGET.md) tidak disentuh; tidak
commit/push/ADB/APK; samptest tidak disentuh. Dirty
file coremath/world/wave13/14/15 + source game +
proposals/batch54/{coremath-world,hud,ped,vehicle}.md
di tree milik slice paralel, bukan slice ini.

Rerun yang diminta integrator: batch2, batch3, batch4
apa adanya.
