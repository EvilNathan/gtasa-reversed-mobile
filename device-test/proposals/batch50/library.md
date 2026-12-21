# Batch50 LIBRARY — split-storage LogFile, calloc-transform JNI, maxoutburst, strm->state, EOI fill, badan NvFOpen asli

HEAD `1e15657`, verified 15271/18265, library sisa 466.
Input batch49: batch2 library pass trio/alc/alsource/mpg123,
fail nv 90c/1f, dsp 39c/12f, png 54c/5f; batch3 fail png
43c/11f, mpg123 66c/3f, alc 53c/14f, nvos 66c/12f, jpeg
timeout, android 29c/5f; batch4 pass zlib_trees, fail
zlib_deflate 22c/11f, alc 28c/1f, nv 51c/7f, globalctor
34c/4f. Host saja: tanpa perangkat/commit/push, tanpa
klaim kenaikan verified. Tidak ada registrasi case baru;
2 varian skrip baru di case lama (png direct 7/8).

## Fix source library (akar dari log batch49)

1. OpenAL split-storage LogFile/LogLevel/CPUCapFlags/
   TrapALError/RTPrioLevel (alc batch3 f14, android f5,
   alcCapture batch4 f1): TERAMATI L35 mendefinisikan
   salinan namespace gtasa::lib::openal, sedangkan L32
   revstor + L34 extern "C" adalah simbol plain.
   alc_init/alc_initconfig (L32) menulis plain
   LogFile=stderr/LogLevel, al_print (L35) membaca
   namespace yang selalu nullptr -> log rev
   `fputs(...,file=NULL)` (alc_initconfig 0 beda @4) dan
   fputs(NULL) abort sig6 (android_open_playback 2,
   alcCaptureOpenDevice 8). Seed rev_LogFile batch49
   mengisi revstor yang tidak dibaca al_print.
   Fix: deklarasi+definisi L35 asm-label ke simbol plain,
   definisi weak (kuat revstor/L34 menang di link penuh;
   tes host L35-saja tetap punya storage), LogLevel awal
   1 = .data orig. `L35AlHelpers.h/.cpp`; nm objek host:
   weak V di L35, kuat B/D di L32/L34, satu storage.
2. NV `JNI_OnLoad` malloc32 (batch2 nv f1, satu-satunya
   failure): batch49 sudah malloc(0x20) cabang Android
   tapi log rev tetap mulai sigemptyset. INFERENSI kuat:
   malloc+memset(sa,0,32) diubah compiler jadi calloc
   yang tidak direkam GOT malloc. Memset dihapus, field
   diisi eksplisit (flags/pad/handler/mask+rest[1]=0).
   `L28NvEventQuat.cpp`.
3. mpg123 maxoutburst (batch3 mpg123 f3): TERAMATI
   do_layer1 orig maxoutburst=-1000 lastscale=1000, rev
   +1000/+1000, decwinmax/outmax/fill/bo sama persis.
   Inferensi batch48 (maxoutburst ikut disimpan di
   set-volume) salah; assignment dihapus, tanda negatif
   tetap = pakai p_outscale di make_decode_tables.
   `L23MpgFrame.cpp`.
4. NV/OS Log hook kosong (batch4 nv f7): TERAMATI orig
   log `JNI Init (Billing)` @171 sebelum FindClass
   WarBilling, rev langsung FindClass. `Log()` L41
   menelan log bila hook host kosong (pola sama
   LibEvent/AppEvent batch49). Tanpa hook kini
   __android_log_print asli (weak, tes host tetap link).
   `L41AndSystemInput.cpp`, host test l41 lulus.

## Fix fixture / pensiun veto / varian baru

5. zlib strm->state (batch4 zlib_deflate f11): fixture
   tidak mengisi z_stream.state (+0x38). INFERENSI:
   orig read_buf/fill_window deref strm->state->noheader
   -> sig11 sebelum log di deflate 0 (pre-snap batch49
   sama kedua sisi), rev membaca state dari argumen.
   Seed `at<void*>(st,0x38)=s`. `test_batch4_library.cpp`.
6. jpeg fill EOI (batch3 jpeg timeout 10s): kontrak
   fill_input_buffer tidak boleh return FALSE kecuali
   suspend; recorder lama return 0 sesudah stream habis
   -> decoder memanggil fill berulang tanpa kemajuan.
   Kini menyisipkan marker EOI FF D9 seperti source mgr
   standar. `test_batch3_library.cpp`.
7. nvos badan asli (batch3 nvos f12): GOT-recorder
   NvFOpen/FindFromStorage hanya kena rev, orig
   direct-bl badan asli crash sig11 sesudah malloc(16)
   OS_FileOpen 0. Patch keduanya dilepas (pola
   AND_KeyboardEvent batch49); AAssetManager_open
   direkam kedua sisi assetNull (s_manager null tidak
   crash libandroid), storageFiles+s_manager di-nolkan
   per skrip, mutasi pindah ke fopen recorder (1310).
   Risiko BELUM TERBUKTI: canonicalAssetName/assetsFiles
   dan statik baseRoot/ReadApkAsZip orig tidak di-seed;
   load_file tetap recorder rev saja (prog).
   `test_batch3_library.cpp`.
8. png write_to_file path sama (batch2 png f5): nama
   file orig/rev beda membuat fopen log beda @0 murni
   artefak oracle. Path sama kedua sisi (sekuensial,
   dibaca+dihapus). `test_batch2_library.cpp`.
9. Pensiun veto dsp zero-chan (batch2 dsp f12):
   numChan=0 hwidth=-0.5 orig crash sig11 sebelum log,
   rev guard return; input di luar kontrak
   aluInitPanning (numChan>=1). Diganti varian baru
   2-chan hwidth=3.2>pi gain=1.5 angle=0.7
   ("ComputeAngleGains hwidth-pi"). `test_batch2_library.cpp`.
10. Varian baru png direct 7/8 (batch3 png f11, orig
    malloc(n=50) vs rev free @11 direct1 RGB->RGBA):
    kind7 lebar8 RGB->RGBA, kind8 gray->RGBA, untuk
    lokalisasi skala alokasi row buf. Akar malloc50
    BELUM TERBUKTI, tidak ada fix source png batch ini.
    `test_batch3_library.cpp`.
11. Diagnostik globalctor (batch4 f4): chunk hash 256B
    dipindah SEBELUM hash utuh agar firstFail menunjuk
    rentang TheCamera yang beda (batch49 chunk sesudah
    hash tak terbaca). `test_batch4_library.cpp`.

## Belum difix

- png direct malloc50 vs free (6 simbol): varian 7/8
  rerun menentukan formula alokasi.
- dsp sisa f12 di luar zero-chan, alc/nvos sisa sesudah
  fix storage/badan asli, globalctor TheCamera:
  rerun menentukan firstFail berikutnya.
- jpeg: EOI fill INFERENSI akar timeout; bila timeout
  tetap, skrip/sisi terlokalisasi dari log terakhir.

## Potensi klaim (BELUM TERBUKTI, rerun menentukan)

Pool disentuh: nv batch2 9 + alc batch3 3 + android 2 +
alc batch4 1 + mpg123 batch3 7 + nv batch4 1 +
zlib_deflate 5 + jpeg 2 + nvos 3 + png batch2 7 +
dsp 4. Paling dekat: nv batch2 (1 failure), alc batch4
(1 failure), mpg123 (tanda maxoutburst satu-satunya
beda teramati do_layer1), nv batch4 (urutan log).

## Compile-check (TERAMATI)

Host g++ -std=c++17 -fPIC -O2 -fsyntax-only, source
`-Isource`, test `-Idevice-test/native -Isource`:
L28NvEventQuat, L35AlHelpers, L23MpgFrame,
L41AndSystemInput, test_batch2/3/4_library semua exit 0.
Host test: l35 OK (link+run, weak asm), l41 OK
(--unresolved-symbols=ignore-in-object-files sesuai
CMake). Cabang __ANDROID__ L28 tidak dicek host.

File bersama (cases.inc, CMakeLists, ledger/*, docs/*,
RESULTS.md, TARGET.md) tidak disentuh; tidak
commit/push/ADB/APK. Dirty file slice paralel di tree
bukan milik slice ini.

Rerun yang diminta integrator: batch2, batch3, batch4
apa adanya.
