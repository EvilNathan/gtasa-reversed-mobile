# Batch49 LIBRARY — dsp rotate, png filler/write-fn, LogFile stderr, nv JNI 170/malloc32, nvos badan asli, bsbuf ptrTag

HEAD `ae536c4`, library verified 1.636/2.108 (sisa 472).
Hasil batch48 library: batch2 7/29 simbol pass (nv f1,
mpg123 f2, dsp f13, png f11), batch3 9/53 (png f11,
mpg123 f3, alc f14, nvos f15, jpeg timeout, android f5),
batch4 19/34 (zlib_deflate f11, alc f1, nv f7,
globalctor f4; zlib_trees PASS). Host saja: tanpa
perangkat/commit/push, tanpa klaim kenaikan verified.
Label TERAMATI/INFERENSI/BELUM TERBUKTI. Tidak ada
registrasi case baru.

## Fix source library (akar dari log batch48)

1. OpenAL `ComputeAngleGains` hwidth>0 (case_batch2_dsp
   c39/f13, 4 simbol): elev-gain angle=0.7 hwidth=0.5
   gain=2, chanAngles tak terurut [0,pi/2,-pi/2,3pi/4],
   orig gains head 1.868343/1.748078 min 1.481986 sum
   51.7783791. Formula yang mereproduksi keempat gain
   persis 6 digit (simulasi host: 1.868343/1.748078/
   1.481986/1.679973, sum+45=51.778379): rotate SEMUA
   sudut relatif -angle wrap [-pi,pi), TANPA sort
   (tetangga = tetangga array), factor tunggal
   1-(-hwidth-a)/(next-a) di kiri, 1-(a-hwidth)/(a-prev)
   di kanan. Model lama rotate hanya bila
   |angle|+hwidth>pi + sort + blend dua sisi +
   t=(hwidth-prev)/(a-prev) memberi rev 2/1.651291/
   min1.375029. `L38AlEffects2.cpp`, host test l38 lulus.
2. libpng `png_image_read_direct` add-alpha
   (case_batch3_png c43/f11, 6 simbol): direct1 RGB->RGBA
   buffer hash beda, rowStep sama. Flags filler rev
   `(format & 0x20) == 0` terbalik: 1=PNG_FILLER_BEFORE
   hanya bila AFIRST (0x20), jadi rev menulis A,R,G,B.
   Diubah `!= 0`. `L18PngRead.cpp`.
3. NV `JNI_OnLoad` (case_batch2_nv c90/f1, 9 simbol):
   satu-satunya failure orig `malloc(n=32)` sebelum
   `sigemptyset`, rev sigemptyset dari struct stack.
   Jalur Android kini malloc(0x20) layout bionic
   (flags=4 +0, handler +8, mask +0x10), tidak di-free
   seperti orig; jalur host glibc tetap struct host
   (mask 128 byte). `L28NvEventQuat.cpp`.
4. OS `AND_KeyboardEvent` event drop (case_batch3_nvos
   c64/f15, 3 simbol): `LibEvent`/`AppEvent` L41 menelan
   event bila hook host kosong. Orig ProcessEvents ->
   AND_KeyboardEvent -> LIB_InputEvent ->
   pendingChanges.Add malloc(128) adalah log pertama
   orig. Tanpa hook kini diteruskan ke LIB_InputEvent
   (0x31CF84)/OS_ApplicationEvent (0x70AFEC) asli;
   deklarasi global (mangling terverifikasi nm).
   `L41AndSystemInput.cpp`, host test l41 lulus.

## Fix fixture (seed/oracle, bukan masking perilaku)

5. png write_main tanpa write-fn (case_batch2_png
   c54/f11, 7 simbol): kind ganjil memanggil
   png_image_write_main langsung, padahal memasang
   write fn adalah kerja write_memory; write_fn null
   -> abort sig6 KEDUA sisi sebelum log (pertama rgb8).
   Kind ganjil kini memasang capture callback
   (png_set_write_fn setup) dan ringkasan dari capture.
   `test_batch2_library.cpp`.
6. mpg123 bsbufOff oracle alamat (case_batch2_mpg123
   c60/f2, 6 simbol): do_the_seek at-target satu-satunya
   beda bsbufOff selisih tepat 0x100000 -- bsbuf menunjuk
   heap recorder, mh arena, selisih mentah beda dari
   layout arena/heap antar sisi. Kini `bsbuf=ptrTag(...)`
   (heap H+off ternormalisasi). `test_batch2_library.cpp`.
7. LogFile null (case_batch3_alc c51/f14 3 simbol,
   case_batch3_android c28/f5 2 simbol, case_batch4_alc
   c28/f1 1 simbol): LogFile sesudah alc_init adalah
   stderr. Seed null + logLevel>=3 (mutasi ^0x10 alc,
   kind8 capture) -> al_print fputs(NULL) abort sig6
   kedua sisi; android rev storage nol -> abort rev saja
   di al_print FindClass-null. Seed LogFile=stderr di
   ketiga case (+slot global android), sink fputs/fflush
   direkam di alc batch3 (FILE fabrikasi fopen recorder
   kind LOGFILE tidak ditulis/di-fflush asli).
   `test_batch3_library.cpp`, `test_batch4_library.cpp`.
8. NV JNI tabel indeks 170 (case_batch4_nv c51/f7,
   1 simbol): ReleaseStringUTFChars ditaruh di
   table[171] (GetArrayLength), slot 170 null ->
   NvUtilGetStringValue call null sig11 kedua sisi
   sesudah GetStringUTFChars "/fab/storage". Dipindah
   ke table[170]. `test_batch4_library.cpp`.
9. nvos badan keyboard/touch (case_batch3_nvos f15):
   GOT-recorder AND_KeyboardEvent/AND_TouchEvent hanya
   kena rev (orig direct-bl, badan jalan) -- asimetri
   akar. Patch keduanya dilepas, badan verified jalan
   asli kedua sisi; efek lewat malloc/OS_Application-
   Event/snapshot. Container keys/pointers/Points
   di-nolkan per skrip, AND_KeyboardInitialize setup,
   mutasi eksplisit antar klaim. Risiko BELUM TERBUKTI:
   OS_ApplicationEvent orig direct-bl vs GOT (handler
   game Pause/Resume berat bila direct), AccurateNow
   touch (isi event tidak dilog, hanya type+ptrTag).
   `test_batch3_library.cpp`.
10. Diagnostik agar firstFail terbaca: mpg123 batch3
    log synth decwinmax/maxoutburst/bo/fill/outmax
    dipindah SEBELUM baris rc (batch48 rc 183 vs 314
    adalah beda pertama, diagnostik tak terbaca);
    zlib_deflate log snap pra-klaim + seed status=42
    INIT_STATE + noheader int (batch48 deflate0 orig
    sig11 tanpa log, rev jalan; akar crash BELUM
    terlokalisasi); globalctor hash chunk 256B objek
    >512B (TheCamera hash utuh masih beda sesudah
    normalisasi pointer DSO batch48, chunk menunjuk
    rentang field CCamera ctor).

## Belum difix

- jpeg timeout 10s (2 simbol): belum terlokalisasi
  skrip/sisi.
- mpg123 do_layer clip 183 vs 314 (7 simbol): diagnostik
  kini terbaca di rerun.
- zlib_deflate orig crash (5 simbol): pra-log + status
  seed, rerun menentukan.
- globalctor TheCamera (2 simbol): chunk hash rerun.

## Potensi klaim (BELUM TERBUKTI, rerun menentukan)

Pool disentuh: dsp 4 + png 6+7 + nv 9+1 + nvos 3 +
mpg123 batch2 6 + alc 3+1 + android 2 = 42 simbol
fail/crash; diagnostik mpg123 batch3 7 + zlib_deflate
5 + globalctor 2. Paling dekat: nv batch2 (1 failure
malloc32 tertutup), alc batch4 (1 failure LogFile),
mpg123 batch2 (bsbuf oracle), dsp (formula persis
angka orig). Tidak ada kenaikan diklaim dari host ini.

## Compile-check (TERAMATI)

Host g++ -std=c++17 -fPIC -O2 -fsyntax-only, source
`-Isource`, test `-Idevice-test/native -Isource`:
L38AlEffects2, L18PngRead, L28NvEventQuat,
L41AndSystemInput, test_batch2/3/4_library semua
exit 0. Host test: l38 ALL PASSED, l41 OK; l18 link
gagal multiple-definition png_sRGB_* (sudah ada,
bukan dari perubahan ini). Cabang __ANDROID__ L28
tidak bisa dicek host (-D__ANDROID__ mematahkan header
bionic lama: siginfo/pthread layout), hanya review
tipe. NDK tidak ditemukan di VM ini.

File bersama (cases.inc, CMakeLists, ledger/*, docs/*,
RESULTS.md, TARGET.md) tidak disentuh; tidak
commit/push/ADB/APK. Dirty file slice paralel di tree
bukan milik slice ini.

Rerun yang diminta integrator: batch2, batch3, batch4
apa adanya.
