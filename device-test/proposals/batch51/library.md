# Batch51 LIBRARY — alc LogLevel reset, nvos asset relatif, zlib compat zero, png read path, dsp neg terurut

HEAD `004e8bc`, verified 15345/18265, library sisa 455.
Input batch50: batch2 9/29 (dsp 39c/11f, png 54c/4f;
trio/alc/alsource/nv/mpg123 PASS), batch3 9/53 (png
45c/13f, mpg123 66c/3f, alc 53c/14f, nvos 67c/11f,
jpeg timeout, android 29c/4f), batch4 21/34
(zlib_trees/alc/nv PASS, zlib_deflate 22c/9f,
globalctor 34c/4f). Fix batch50 terbukti: nv batch2,
alc+nv batch4 lulus. Host saja: tanpa
perangkat/commit/push, tanpa klaim kenaikan verified.
Tidak ada registrasi case/check baru.

## Fix source library

1. alc LogLevel reset + Supported >=1 (batch3 alc
   f14): TERAMATI mutasi fixture LogLevel 1^0x10=17
   selama getenv pertama, orig langsung fputs
   "Supported backends: fab-backend" @4 tanpa log
   GetConfigValue/FillCPUCaps (ambang >=3), rev fputs
   GetConfigValue cpu-extensions not found @4.
   INFERENSI kuat: orig LogLevel kembali default 1
   bila ALSOFT_LOGLEVEL absen (assignment sesudah
   getenv menimpa mutasi), dan Supported backends
   ambang >=1 sedangkan Added playback/capture
   tetap >=3 (tidak tercetak orig). Fix keduanya di
   `alc_initconfig`, `L32Alc.cpp`. Efek samping yang
   diharapkan: alcOpenDevice setup initconfig tidak
   lagi jalan di LogLevel 17 sisi rev.
2. nvos asset cabang relatif (batch3 nvos f11):
   TERAMATI OS_FileOpen Game/Read ->
   NvFOpen(nullptr,"data/file.txt",false,true), orig
   AAssetManager_open(mgr=NULL,name="data/file.txt",
   mode=0)=NULL @2, rev fopen("/storagedata/file.txt")
   @2. Cabang filename relatif tanpa path di NvFOpen
   rev langsung fopen storage; kini coba asset dulu
   dengan syarat sama cabang path (!ReadApkAsZip &&
   a4 && !a3, canonicalAssetName). `L29NvFileLog.cpp`.

## Fix fixture / diagnostik

3. zlib compat zero (batch4 zlib_deflate f9):
   TERAMATI orig memcpy(dst=outb,src=pending,n=9005)
   @4, rev langsung "deflate r=3" @4. Akar: field
   compat rev (compat_strm_active) hidup sesudah
   0x1720 orig, fixture zeroObj(0x1720) membiarkan
   pola arena terbaca true -> flush_pending rev skip
   memcpy pending->out. Fixture kini zeroObj(0x1800).
   `test_batch4_library.cpp` makeZFab.
4. png read path sama (batch2 png f4): firstFail
   begin_read_from_file gray8 fopen path orig vs rev
   beda @0, artefak oracle sama write_to_file
   batch50. Path kini sama kedua sisi (sekuensial,
   ditulis ulang+dihapus per sisi).
   `test_batch2_library.cpp`.
5. dsp neg seed terurut (batch2 dsp f11): chanAngles
   device asli selalu terurut naik (aluInitPanning
   sort), seed dspDevice tak terurut [0,pi/2,-pi/2,
   3pi/4] di luar kontrak; orig gains neg
   [0.8633378,0,1,0.8934511] (dari head/sum/sq)
   tidak cocok model tetangga-array/wrap/sort mana
   pun yang disimulasikan. Varian neg kini seed
   terurut [-pi/2,0,pi/2,3pi/4] map [2,0,1,3];
   prediksi rev gains [0.6028,0,1,0.9448].
   Perilaku orig tak-terurut BELUM TERBUKTI, tidak
   ada fix source ComputeAngleGains batch ini.
   `test_batch2_library.cpp`.
6. png direct urutan diagnostik (batch3 png f13):
   direct1 orig malloc(n=50) vs rev free @11; 50 =
   panjang IDAT persis (raw39+zlib stored11).
   Kind7/8 varian lokalisasi batch50 kini jalan
   duluan agar firstFail menunjukkan skala malloc
   orig (kind7 w8 IDAT86, kind8 gray IDAT26).
   Urutan skrip saja, check sama.
   `test_batch3_library.cpp`.
7. globalctor chunk 64B (batch4 f4): chunk256
   TheCamera sama 0..511, beda mulai 512 =
   Cams[0]+136 (Cams +0x178, CCam 0x228, dari
   Camera.h). Chunk kini 64B untuk lokalisasi.
   Ctor CCam di source game, di luar scope library
   batch ini; tidak ada fix source.
   `test_batch4_library.cpp`.

## Belum difix

- png direct malloc50/free: rerun kind7/8 menentukan
  apakah malloc orig = panjang IDAT (read_buffer)
  dan free rev apa.
- dsp sisa f11 di luar neg, alc/nvos sisa sesudah
  fix LogLevel/asset, zlib sisa sesudah compat zero,
  globalctor Cams: rerun menentukan firstFail
  berikutnya.
- mpg123 do_layer1 rc183 vs 314, android
  thread_function mid A+1952 vs A+2000, jpeg
  timeout: di luar cluster batch ini, tidak disentuh.

## Potensi klaim (BELUM TERBUKTI, rerun menentukan)

Pool disentuh: png batch2 7 + dsp 4 + alc batch3 3 +
nvos 3 + zlib_deflate 5 + png batch3 6 (diagnostik)
+ globalctor 2 (diagnostik). Paling dekat: png
batch2 (firstFail artefak path), zlib_deflate
(flush memcpy hilang akar jelas), alc batch3
(LogLevel 17 vs 1 menjelaskan urutan log).

## Compile-check (TERAMATI)

Host g++ -std=c++17 -fPIC -O2 -fsyntax-only, source
`-Isource`, test `-Idevice-test/native -Isource`:
L32Alc, L29NvFileLog, test_batch2/3/4_library
semua exit 0.

File bersama (cases.inc, CMakeLists, ledger/*, docs/*,
RESULTS.md, TARGET.md) tidak disentuh; tidak
commit/push/ADB/APK. Dirty file slice paralel di tree
bukan milik slice ini.

Rerun yang diminta integrator: batch2, batch3, batch4
apa adanya.
