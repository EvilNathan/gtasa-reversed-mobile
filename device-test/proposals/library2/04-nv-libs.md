# DRAFT adapter A/B — library2 kelompok 4/10: nv libs

Status: **draft proposal, belum dijalankan di perangkat, belum
verified apa pun.** File pendamping: `04-nv-libs.cpp` (draft
adapter, syntax-check host `g++ -std=c++17 -fsyntax-only -Wall
-Wextra` bersih; belum dikompilasi NDK/perangkat).
Label: TERAMATI = dari ledger/source/harness yang dibaca;
INFERENSI = simpulan dari pola itu; BELUM TERBUKTI = butuh bukti
perangkat/integrator.

## Scope dan hitungan (TERAMATI)

Kriteria tugas diterapkan literal ke `ledger/functions-arm64.csv`:
`scope=library`, `status != verified`, dan `source_file_dwarf`
atau `demangled` mengandung `nv_event.cpp`, `nv_apk_file.cpp`,
`nv_`, `NVEvent`, atau `NvAPK`.

- Library total 2.108 (626 verified, 1.482 reversed).
- **Slice ini: 96 fungsi, semuanya `reversed`.**
- Karena `nv_` cocok di path DWARF, slice ikut menarik
  nv_file/nv_log/nv_hhdds/nv_shader/nv_util/nv_thread/
  nv_images/nv_syscaps, bukan hanya event/APK.
- Inti sempit (DWARF nv_event/nv_apk atau demangled
  NVEvent/NvAPK): 46 fungsi.
- Reversed source: L28NvEventQuat.cpp 34, L29NvFileLog.cpp 40,
  L30NvMisc.cpp 20, L40AndMainService.cpp 2 (NVEventApp*).
- Tidak ada adapter existing yang menyebut mangled 96 ini
  (dicek ke `device-test/native/tests/*.cpp`); yang sudah
  verified di sekitarnya: NvQuat*/NvMatrix*, NVEventGetEventStr,
  NvFOpen, NvFIsApkFile, NVLogEnable/LevelString/
  DefaultLogMessage, helper findData*.

## Klasifikasi ringkas

Definisi yang dipakai konsisten di tabel:

- **Langsung** — harness sekarang (fork/case, tanpa ubah
  loader), jalur utama + edge utama dijalankan dan output/
  efek samping dibandingkan (return, buffer, dequeue, file).
  Fixture buatan adapter (tmpfile, buffer seed, fake vtable
  untuk argumen env eksplisit) boleh.
- **Parsial** — hanya sebagian cabang/state, jalur error,
  observasi lemah (ran/log saja), atau butuh fake JavaVM/
  JNIEnv global / fixture file / GL tanpa konteks. Parsial
  **tidak otomatis cukup untuk `verified`**; integrator
  memutuskan simbol mana yang layak didaftarkan di `DT_TEST`
  (daftar = klaim verified bila kasus pass, pola framework).
- **Tidak bisa** — butuh Activity/APK/AAsset/EGL/GL context/
  main loop asli, atau panggilan crash/hang/UB sehingga A/B
  isolasi tidak bermakna meski fork mengisolasi crash.

| Kategori | Jumlah (96) | Inti sempit (46) |
|---|---:|---:|
| Langsung | 23 | 13 |
| Parsial | 58 | 18 |
| Tidak bisa | 15 | 15 |

Per file DWARF asal:

| DWARF | Total | Langsung | Parsial | Tidak bisa |
|---|---:|---:|---:|---:|
| ANDMain.cpp | 2 | 0 | 0 | 2 |
| nv_apk_file.cpp | 10 | 2 | 0 | 8 |
| nv_event.cpp | 34 | 11 | 18 | 5 |
| nv_file.cpp | 9 | 1 | 8 | 0 |
| nv_hhdds.cpp | 10 | 6 | 4 | 0 |
| nv_images.cpp | 3 | 0 | 3 | 0 |
| nv_log.cpp | 9 | 0 | 9 | 0 |
| nv_shader.cpp | 6 | 2 | 4 | 0 |
| nv_syscaps.cpp | 2 | 0 | 2 | 0 |
| nv_thread.cpp | 5 | 1 | 4 | 0 |
| nv_util.cpp | 6 | 0 | 6 | 0 |
## Fakta harness yang menentukan desain (TERAMATI)

- `loader.cpp`: dlopen libGTASA + libdtrev, fork per kasus,
  timeout 25 dtk/kasus. `dt::Ctx` hanya membawa
  origFn/revFn — **tidak ada JNIEnv, Activity, atau outDir**
  yang diteruskan ke kasus.
- dlopen tidak memanggil `JNI_OnLoad`; tidak ada init game.
  State awal kedua sisi: thiz/VM/methodID null, queue nol,
  s_manager AAsset null, StorageRootBuffer kosong,
  IsAndroidPaused 0, g_NVLogMask 255 (.data),
  s_supportPauseResume true (.data).
- `build_apk.sh` + `neuter_init.py`: .init_array libdtrev
  dinetralkan; global constructor reversed tidak jalan.
  Global orig dan rev terpisah — urutan operasi harus
  lockstep per sisi, state tidak bisa di-seed bersama.
- Seeding global data orig hanya mungkin bila simbol data
  ter-export di dynsym (BELUM TERBUKTI untuk
  StorageRootBuffer/g_NVLogMask/IsAndroidPaused/dll.);
  fallback loader base+alamat hanya untuk fungsi ledger.
  Draft tidak mengandalkan seeding global.
- Pola existing yang diikuti: fake context/sentinel dan
  buffer seed (test_lib2), tmpfile FILE* (test_rw2), trik
  ReadApkAsZip (test_lib_media `oswrapper_zip_missing`),
  kasus crash-prone diisolasi dan simbol JNI tidak
  didaftarkan (test_lib2 `oswrapper_archive`).

## Rancangan kasus di draft .cpp (18 kasus, 81 simbol)

Draft mendaftarkan 81 simbol (23 Langsung + 58 Parsial);
15 Tidak-bisa sengaja tidak didaftarkan/dipanggil.
**Peringatan klaim:** beberapa Parsial observasinya lemah
(state awal null, jalur error EGL, log saja, GL tanpa
konteks, Cleanup). Bila kebijakan bukti integrator menolak
itu sebagai `verified`, lepas simbol tersebut dari daftar
`DT_TEST` (kasus tetap jalan sebagai smoke) — terutama:
GetThiz/GetPlatformAppHandle/AND_GetObj/GetJavaVM,
NVEventEGL* (4), scanForEvents, NVEventUnhandledEvent,
NVImeClosed, LoadTextureFromDDSData, nv_set_attrib_* (2),
logExtensionsStrings, NVHHDDSFree, NVCompressFlush,
NVEventCleanup.

| Kasus draft | Simbol | Input & perbandingan |
|---|---:|---|
| `nv_stubs` | 4 | ret-kosong + MultiTouchEvent4 return true, input acak |
| `nv_apk_stubs_divergent` | 2 | sentinel ke NvAPKSize/Close; **ekspektasi rev gagal/crash** (lihat risiko 1) |
| `nv_file_filebranch` | 8 | NvFile type=1 + tmpfile per sisi: read/seek/tell/size/eof/getc/gets/close, edge size/count 0, seek liar |
| `nv_event_queue` | 8 | insert/dequeue 40, WaitForEvents hit/miss/dup/count0, SetWindowSize, Accelerometer, compact Resume/Pause/LowMemory |
| `nv_event_queue_full` | 2 | 300 insert wrap + protected di tengah; skenario loop quirk dihindari |
| `nv_event_touch_key_fakejni` | 3 | fake JNIEnv konstanta Motion/Key; hasil via dequeue; Key hanya char |
| `nv_event_default_state` | 11 | getter null, EGL jalur error, scan no-match, Unhandled, ImeClosed |
| `nv_hhdds_alloc` | 3 | Alloc nol, AllocData matrix cfg (DXT/RGBA/cube/mip0), Free null+valid |
| `nv_hhdds_flip` | 3 | buffer acak count 0/1/2/5/16 + racun sesudah wilayah blok |
| `nv_compress_dxt_texel` | 3 | Compress DXT1/3/5 ±mip, struktur vs byte dipisah; Texel sesudahnya; Flush |
| `nv_syscaps_nogl` | 2 | caps queryGL=false dibandingkan 0x32c byte; logExtensions ran |
| `nv_thread` | 5 | Sleep return+durasi, Spawn nama kosong + join, SpawnProc, env null |
| `nv_fake_vm_util_event` | 10 | fake VM/env: util get/has/set/parameter, orientation, LoadFile, Get/ReleaseTextureData, UtilInit terakhir |
| `nv_log_file_capture` | 9 | file log per sisi di dir eksternal app, semua level + mask on/off, baca balik byte-identik |
| `nv_dds_fixture` | 5 | fixture DDS RGBA/DXT1/DXT5-mip/bad + load_file + CreateTexture out-param; setup ReadApkAsZip |
| `nv_shader_gl_nocontext` | 3 | fixture .vert/.frag, vertString salinan new[]; attrib ran |
| `nv_jni_onload_fakevm` | 1 | GetEnv gagal→-1, sukses→versi; capture RegisterNatives nama+signature |
| `nv_event_cleanup_fakevm` | 1 | fake VM; capture DeleteGlobalRef; destruktif, terisolasi |

Urutan/state penting: kasus queue/touch mengasumsikan queue
awal kosong dan m_block=false; jangan gabung JNIInit/
Cleanup/QuitAndWait ke kasus queue. Kasus fake-VM memasang
s_vm kedua sisi — jangan gabung dengan kasus state-awal.
JNI_OnLoad memasang handler sinyal di anak fork — terpisah.

## Risiko dan temuan

1. **Divergensi stub NvAPKSize/NvAPKClose (TERAMATI ledger,
   BELUM TERBUKTI disasm/perangkat).** Keduanya size=4 di
   alamat berurutan (0x327614, 0x327710) = bare ret; return
   NvAPKSize adalah register argumen apa adanya. Reversed
   L29 memanggil AAsset_getLength/AAsset_close. Adapter
   sentinel akan mengekspos ini (rev crash/gagal). Perbaikan
   reversed di luar tugas ini; jangan klaim verified sebelum
   disasm mengonfirmasi dan source diperbaiki integrator.
2. **flip_blocks_dxtc1 stride (INFERENSI).** Blok DXT1 8B,
   tetapi struct DXTColBlock reversed 16B dan loop memakai
   stride struct. Count=1 aman; count>1 mungkin divergen/
   menulis di luar wilayah blok. Draft memakai buffer
   berlebih + racun agar terdeteksi tanpa korupsi.
3. **NVCompressToDXT byte tidak bit-exact (TERAMATI komentar
   source).** Encoder endpoint shortcut; perbandingan byte
   DXT kemungkinan gagal walau struktur benar. Pisahkan
   penilaian struktur vs byte; verified butuh byte cocok
   atau perbaikan encoder.
4. **Queue zero-init sync (BELUM TERBUKTI).** Mutex/cond
   queue tidak pernah di-init tanpa JNIInit; draft
   mengandalkan initializer nol bionic + m_block=false.
   Jalur blocking asli (m_block=true, PAUSE menunggu
   javaSync, WaitForEvents wakeup) tidak teruji. Skenario
   penuh dengan slot next dan head+2 sama-sama protected
   6..9 adalah loop tak berujung quirk — dihindari draft.
5. **APK/AAsset tidak bisa difake.** AAsset opaque dari
   libandroid; s_manager null membuat NvAPKOpen dan cabang
   asset NvFOpen crash (TERAMATI komentar test_lib_media).
   8 fungsi NvAPK + cabang asset NvF*/NVHHDDSLoad/load_file
   tetap tak teruji tanpa AssetManager dari APK asli
   (Activity yang memanggil jniNvAPKInit). Itu perubahan
   harness/Java, bukan adapter.
6. **Fixture path rapuh (BELUM TERBUKTI).** Log/DDS/shader
   menulis ke `/sdcard/Android/data/com.evilnathan.
   gtasareversed.test/files` (path dari README). Ctx tidak
   membawa outDir; bila path berubah/izin ditolak, draft
   gagal jujur. Perbaikan bersih: loader meneruskan outDir
   ke Ctx (file bersama, keputusan integrator).
7. **Fake JNI vtable (TERAMATI offset, BELUM TERBUKTI
   perilaku orig).** Offset slot dari L28/L30/JniEnvFree;
   stub mengabaikan thiz/methodID/instance null. Bila orig
   membaca argumen lain (mis. MotionEvent jobject ekstra di
   signature RegisterNatives touch/key) atau urutan panggilan
   beda, capture akan menunjukkan bedanya — itu hasil A/B
   yang sah, bukan kegagalan harness. Static init
   Touch/Multi/Key hanya jalan sekali per proses anak.
8. **GL/EGL tanpa konteks = bukti lemah.** CreateTexture
   out-param teramati, upload/compile/link/attrib tidak.
   nv_load_program (nullptr, string) crash di fragment
   load — draft tidak mengujinya; vertString harus salinan
   new[] karena quirk delete[].
9. **Log variadic + mask global.** vsprintf tanpa batas
   (buf 16K): format dijaga pendek. NVLogFile(nullptr)
   meninggalkan dangling FILE* — jangan diuji. Mask diubah
   via NVLogEnable dan dipulihkan di kasus yang sama.
10. **Thread/sinyal/quit.** Spawn nama non-kosong crash
    (env null di thread anak). JNI_OnLoad memasang handler
    untuk 7 sinyal; crash sesudahnya di kasus yang sama
    masuk android_sigaction → old handler mungkin null.
    NVEventQuitAndWait join thread tak valid = UB, tidak
    dijalankan. NVEventCleanup menghancurkan mutex/cond —
    sesudahnya queue tak boleh disentuh.
11. **Syscaps /proc berubah antar panggilan (INFERENSI
    kecil).** MemTotal/cpuinfo stabil; cpufreq bisa beda
    bila file berubah di antara dua panggilan berurutan.
    queryGL=true tidak diuji (glGetString null, strncpy
    tanpa cek di orig menurut komentar shortcut L29).
12. **Texel/Compress global.** s_srcFormat/Type hanya diisi
    Compress; urutan kasus menentukan format Texel. Format
    565/4444/5551/LA belum dicakup draft (perlu Compress
    dari sumber format itu dulu) — perluasan mudah.
13. **KeyEvent terpetakan tidak teruji.** Tanpa JNIInit
    s_keyMapping nol; caps-lock/dedup key asli butuh
    mapping dari KeyEvent Java. Fake env saja tidak cukup
    karena mapping diisi JNIInit yang spawn main thread.

## Yang tidak bisa (15) — alasan kelompok

- **APK/AAsset (8):** NvAPKInit, NvAPKOpen, NvAPKRead,
  NvAPKGetc, NvAPKGets, NvAPKEOF, NvAPKSeek, NvAPKTell —
  butuh AssetManager/AAsset* dari APK asli; null crash.
- **Java/Activity + main loop (5):** NVEventAppInit,
  NVEventAppMain, NVEventJNIInit, NVEventMainLoopThreadFunc,
  Java_..._jniNvAPKInit — spawn/jalankan game atau butuh
  Activity terdaftar.
- **Sinyal/quit (2):** android_sigaction (old handler null),
  NVEventQuitAndWait (join tak valid + tunggu main loop).

Jalur membuka yang tidak bisa (di luar draft ini, keputusan
integrator): Activity tes yang menyediakan AssetManager +
kelas NvEventQueueActivity/NvUtil tiruan dan meneruskan
JNIEnv/outDir ke Ctx; konteks EGL offscreen untuk GL;
itu perubahan loader/Java bersama, bukan adapter saja.

## Integrasi yang disarankan

1. Salin draft ke `device-test/native/tests/test_lib_nv.cpp`,
   sesuaikan include framework, putuskan daftar simbol
   Parsial-lemah (peringatan di atas).
2. Jalankan gen_includes + build_apk seperti biasa; filter
   grup `libnv` dulu, per kasus bila crash (fork sudah
   mengisolasi, hasil per kasus di results.jsonl).
3. Ekspektasi awal: `nv_apk_stubs_divergent` gagal/crash,
   byte DXT di `nv_compress_dxt_texel` mungkin gagal,
   flip dxtc1 count>1 mungkin gagal — ketiganya temuan
   reversed, bukan alasan melonggarkan perbandingan.
4. Hanya simbol dari kasus pass yang naik verified
   (apply_verified pola existing); Parsial yang pass tetap
   dicatat cabang tak terujinya di notes ledger.

## Tabel 96 fungsi

| # | Alamat | Size | DWARF | Fungsi | Kategori | Alasan |
|---:|---|---:|---|---|---|---|
| 1 | `0x31C154` | 60 | nv_file.cpp | `NvFClose(void*)` | Parsial | cabang FILE* via tmpfile; cabang AAsset/APK tidak |
| 2 | `0x31C3E4` | 80 | nv_file.cpp | `NvFTell(void*)` | Parsial | cabang FILE*; AAsset tidak |
| 3 | `0x31C434` | 180 | nv_file.cpp | `NvFRead(void*, unsigned long, unsigned long, void*)` | Parsial | cabang FILE*; AAsset tidak |
| 4 | `0x31C4E8` | 96 | nv_file.cpp | `NvFEOF(void*)` | Parsial | cabang FILE*; AAsset tidak |
| 5 | `0x31C790` | 132 | nv_file.cpp | `NvFSize(void*)` | Parsial | cabang FILE*; AAsset tidak |
| 6 | `0x31C814` | 60 | nv_file.cpp | `NvFSeek(void*, long, int)` | Parsial | cabang FILE*; AAsset tidak |
| 7 | `0x31DF10` | 224 | nv_thread.cpp | `NVThreadGetCurrentJNIEnv()` | Parsial | state awal s_vm null → nullptr; attach JVM asli tidak (fake VM di kasus lain) |
| 8 | `0x31DFF0` | 12 | nv_event.cpp | `GetThiz()` | Parsial | hanya state awal thiz null; non-null butuh JNIInit |
| 9 | `0x31E164` | 104 | nv_event.cpp | `NVEventEGLMakeCurrent()` | Parsial | hanya jalur error env/thiz null; sukses butuh Activity+EGL |
| 10 | `0x31E23C` | 104 | nv_event.cpp | `NVEventEGLUnmakeCurrent()` | Parsial | hanya jalur error; sukses butuh Activity+EGL |
| 11 | `0x31E320` | 104 | nv_event.cpp | `NVEventEGLSwapBuffers()` | Parsial | hanya jalur error; sukses butuh Activity+EGL |
| 12 | `0x31E578` | 96 | nv_event.cpp | `NVEventEGLInit()` | Parsial | hanya jalur error → false; sukses butuh Activity+EGL |
| 13 | `0x31E5D8` | 24 | ANDMain.cpp | `NVEventAppInit(int, char**)` | Tidak bisa | NvUtilInit deref env null → crash; butuh Java NvUtil |
| 14 | `0x31E5F0` | 4 | nv_shader.cpp | `nv_shader_init()` | Langsung | ret kosong, semantik penuh |
| 15 | `0x31E5F4` | 388 | nv_util.cpp | `NvUtilInit()` | Parsial | fake JavaVM/JNIEnv; Java NvUtil asli + StorageRoot tak teramati penuh |
| 16 | `0x31EB04` | 264 | nv_event.cpp | `NVEventGetNextEvent(NVEvent*, int)` | Langsung | insert→dequeue deterministik; jalur blocking antar-thread tidak |
| 17 | `0x31EF78` | 1472 | ANDMain.cpp | `NVEventAppMain(int, char**)` | Tidak bisa | main loop game; jangan panggil isolasi |
| 18 | `0x320860` | 3100 | nv_syscaps.cpp | `nvGetSystemCapabilities(_NvSysCaps*, bool)` | Parsial | queryGL=false baca /sys+/proc; queryGL=true butuh konteks EGL/GL |
| 19 | `0x321D4C` | 148 | nv_thread.cpp | `NVThreadSpawnJNIThread(long*, pthread_attr_t const*, char const*, void* (*)(void*), void*)` | Parsial | func null + nama kosong; nama non-kosong butuh JNIEnv asli |
| 20 | `0x3272FC` | 668 | nv_apk_file.cpp | `NvAPKInit(_jobject*)` | Tidak bisa | butuh AssetManager Java + env; env null crash |
| 21 | `0x327598` | 124 | nv_apk_file.cpp | `NvAPKOpen(char const*)` | Tidak bisa | s_manager null → AAssetManager_open(nullptr) crash; butuh APK assets |
| 22 | `0x327614` | 4 | nv_apk_file.cpp | `NvAPKSize(void*)` | Langsung | stub 4B vs rev AAsset_getLength — divergensi, sentinel (ekspektasi gagal/crash rev) |
| 23 | `0x327618` | 136 | nv_apk_file.cpp | `NvAPKRead(void*, unsigned long, unsigned long, void*)` | Tidak bisa | butuh AAsset* valid dari APK |
| 24 | `0x327710` | 4 | nv_apk_file.cpp | `NvAPKClose(void*)` | Langsung | stub 4B vs rev AAsset_close — divergensi, sentinel (ekspektasi gagal/crash rev) |
| 25 | `0x327714` | 40 | nv_apk_file.cpp | `NvAPKGetc(void*)` | Tidak bisa | butuh AAsset* valid; quirk EOF byte tak terinisialisasi |
| 26 | `0x32773C` | 204 | nv_apk_file.cpp | `NvAPKGets(char*, int, void*)` | Tidak bisa | butuh AAsset* valid dari APK |
| 27 | `0x327808` | 64 | nv_apk_file.cpp | `NvAPKEOF(void*)` | Tidak bisa | butuh AAsset* valid dari APK |
| 28 | `0x327848` | 28 | nv_apk_file.cpp | `NvAPKSeek(void*, long, int)` | Tidak bisa | butuh AAsset* valid dari APK |
| 29 | `0x327864` | 48 | nv_apk_file.cpp | `NvAPKTell(void*)` | Tidak bisa | butuh AAsset* valid dari APK |
| 30 | `0x3278BC` | 36 | nv_event.cpp | `NVEventGetOrientation()` | Parsial | fake VM/env; getOrientation Java asli tidak |
| 31 | `0x3278E0` | 280 | nv_event.cpp | `NVEventLoadFile(char const*)` | Parsial | fake VM/env RawData; loadFile Java asli tidak |
| 32 | `0x3279F8` | 292 | nv_event.cpp | `NVEventGetTextureData(char const*, unsigned char*&, unsigned int&, unsigned int&, unsigned int&, unsigned int&)` | Parsial | fake VM/env RawTexture; loadTexture Java asli tidak |
| 33 | `0x327B1C` | 88 | nv_event.cpp | `NVEventReleaseTextureData(void*, unsigned char*)` | Parsial | fake VM/env capture release; Java asli tidak |
| 34 | `0x327B74` | 252 | nv_event.cpp | `NVEventWaitForEvents(int const*, int, int)` | Langsung | match/no-match non-blocking; wakeup blocking tidak |
| 35 | `0x327C70` | 428 | nv_event.cpp | `scanForEvents(NVEventQueue*)` | Parsial | langsung hanya no-match; match hanya lewat WaitForEvents |
| 36 | `0x327E1C` | 64 | nv_event.cpp | `NVEventUnhandledEvent(NVEvent*)` | Parsial | observasi lemah: log saja, tanpa return/state |
| 37 | `0x327E5C` | 12 | nv_event.cpp | `NVEventGetPlatformAppHandle()` | Parsial | hanya state awal null |
| 38 | `0x327E68` | 48 | nv_event.cpp | `NVImeClosed()` | Parsial | observasi lemah: state internal + OS_ApplicationEvent(10) default |
| 39 | `0x327E98` | 8 | nv_event.cpp | `Java_com_nvidia_devtech_NvEventQueueActivity_jniNvAPKInit` | Tidak bisa | tail-call NvAPKInit: butuh AssetManager Java |
| 40 | `0x327EA0` | 16 | nv_event.cpp | `GetJavaVM` | Parsial | hanya state awal null (non-null sesudah JNI_OnLoad fake) |
| 41 | `0x327EB0` | 124 | nv_event.cpp | `android_sigaction(int, siginfo*, void*)` | Tidak bisa | old_sa handler null → crash; rantai sinyal asli tidak aman |
| 42 | `0x327F2C` | 664 | nv_event.cpp | `JNI_OnLoad` | Parsial | fake VM/env + capture RegisterNatives; pasang handler sinyal di anak fork |
| 43 | `0x3281C4` | 12 | nv_thread.cpp | `NVThreadInit(_JavaVM*)` | Parsial | simpan s_vm saja; teramati lewat GetCurrentJNIEnv fake/null |
| 44 | `0x3281D0` | 8912 | nv_event.cpp | `NVEventJNIInit(_JNIEnv*, _jobject*, bool)` | Tidak bisa | RegisterNatives+WarBilling/Movie/NvUtil+spawn main thread game |
| 45 | `0x32A4A0` | 564 | nv_event.cpp | `NVEventTouchEvent(_JNIEnv*, _jobject*, int, int, int)` | Langsung | fake JNIEnv arg + dequeue; konstanta MotionEvent dari stub |
| 46 | `0x32A6D4` | 1084 | nv_event.cpp | `NVEventMultiTouchEvent(_JNIEnv*, _jobject*, int, int, int, int, int, int)` | Langsung | fake JNIEnv arg + dequeue; termasuk quirk action 0x106/6 |
| 47 | `0x32AB10` | 8 | nv_event.cpp | `NVEventMultiTouchEvent4(_JNIEnv*, _jobject*, int, int, int, int, int, int, int, int, int, int)` | Langsung | return true konstan, semantik penuh |
| 48 | `0x32AB18` | 512 | nv_event.cpp | `NVEventKeyEvent(_JNIEnv*, _jobject*, int, int, int, int)` | Parsial | s_keyMapping kosong tanpa JNIInit: hanya jalur char/dedup |
| 49 | `0x32AD18` | 76 | nv_event.cpp | `NVEventAccelerometerEvent(_JNIEnv*, _jobject*, float, float, float)` | Langsung | insert→dequeue; cabang IsAndroidPaused tidak (global tak bisa di-seed) |
| 50 | `0x32AD64` | 180 | nv_event.cpp | `NVEventCleanup(_JNIEnv*)` | Parsial | fake VM, destruktif (destroy mutex/cond queue); kasus terpisah |
| 51 | `0x32AE18` | 44 | nv_event.cpp | `NVEventSetWindowSize(_JNIEnv*, _jobject*, int, int)` | Langsung | insert→dequeue |
| 52 | `0x32AE44` | 172 | nv_event.cpp | `NVEventQuitAndWait()` | Tidak bisa | pthread_join(s_mainThread tak valid) + tunggu main loop: UB/tidak aman |
| 53 | `0x32AEF0` | 160 | nv_event.cpp | `NVEventResumeEvent()` | Langsung | compact+insert→dequeue; blocking pause-resume antar-thread tidak |
| 54 | `0x32AF90` | 160 | nv_event.cpp | `NVEventPauseEvent()` | Langsung | compact+insert→dequeue; waitJava blocking tidak (m_block=false awal) |
| 55 | `0x32B030` | 160 | nv_event.cpp | `NVLowMemory()` | Langsung | compact+insert→dequeue |
| 56 | `0x32B0D0` | 4 | nv_file.cpp | `NvFInit()` | Langsung | ret kosong, semantik penuh |
| 57 | `0x32B0D4` | 60 | nv_file.cpp | `NvFGetc(void*)` | Parsial | cabang FILE*; AAsset tidak |
| 58 | `0x32B110` | 24 | nv_file.cpp | `NvFGets(char*, int, void*)` | Parsial | cabang FILE*; cabang AAsset (NvAPKGets) tidak |
| 59 | `0x32B128` | 480 | nv_images.cpp | `NvCreateTextureFromDDSEx(char const*, unsigned char, unsigned char, int*, int*, unsigned char*, unsigned char*)` | Parsial | fixture DDS + out-param; upload GL tanpa konteks tak teramati |
| 60 | `0x32B308` | 2660 | nv_hhdds.cpp | `NVHHDDSLoad(char const*, int)` | Parsial | fixture file + setup ReadApkAsZip; cabang asset APK tidak |
| 61 | `0x32BD6C` | 448 | nv_images.cpp | `LoadTextureFromDDSData(unsigned int, int, NVHHDDSImage const*, unsigned char)` | Parsial | observasi lemah: GL tanpa konteks, tanpa return |
| 62 | `0x32BF2C` | 60 | nv_hhdds.cpp | `NVHHDDSFree(NVHHDDSImage*)` | Parsial | observasi lemah: free saja; null+valid aman dijalankan |
| 63 | `0x32BF68` | 432 | nv_images.cpp | `NvCreateTextureFromHHDDSImage(NVHHDDSImage const&, unsigned char, int*, int*, unsigned char*, unsigned char*)` | Parsial | out-param dari image seed; upload GL tak teramati |
| 64 | `0x32C118` | 52 | nv_hhdds.cpp | `NVHHDDSAlloc()` | Langsung | alloc+memset struct dibandingkan |
| 65 | `0x32C14C` | 520 | nv_hhdds.cpp | `NVHHDDSAllocData(NVHHDDSImage*)` | Langsung | seed struct: mip size/dim/offset dibandingkan |
| 66 | `0x32C354` | 8996 | nv_hhdds.cpp | `NVCompressToDXT(NVHHDDSImage*, int, int)` | Langsung | seed image; byte DXT mungkin beda (encoder shortcut tak bit-exact) |
| 67 | `0x32E678` | 600 | nv_hhdds.cpp | `TexelToColor8888(void*)` | Parsial | global s_srcFormat/Type diisi via Compress dulu; format lain terbatas |
| 68 | `0x32E8D0` | 52 | nv_hhdds.cpp | `NVCompressFlush()` | Parsial | observasi lemah: bebaskan temp internal saja |
| 69 | `0x32E904` | 256 | nv_log.cpp | `NVDefaultLog(ENVLogLevel, char const*, char const*, char const*, ...)` | Parsial | capture file log; stdout/logcat tak tertangkap harness |
| 70 | `0x32EB20` | 84 | nv_log.cpp | `NVDefaultLogOutput(char const*)` | Parsial | capture file log sesudah NVLogFile |
| 71 | `0x32EB74` | 240 | nv_log.cpp | `NVDefaultLogDebug(char const*, char const*, ...)` | Parsial | capture file log; mask via NVLogEnable setup |
| 72 | `0x32EC64` | 240 | nv_log.cpp | `NVDefaultLogInfo(char const*, char const*, ...)` | Parsial | capture file log; mask via NVLogEnable setup |
| 73 | `0x32ED54` | 240 | nv_log.cpp | `NVDefaultLogWarn(char const*, char const*, ...)` | Parsial | capture file log; mask via NVLogEnable setup |
| 74 | `0x32EE44` | 240 | nv_log.cpp | `NVDefaultLogError(char const*, char const*, ...)` | Parsial | capture file log; mask via NVLogEnable setup |
| 75 | `0x32EF34` | 240 | nv_log.cpp | `NVDefaultLogFatal(char const*, char const*, ...)` | Parsial | capture file log; mask via NVLogEnable setup |
| 76 | `0x32F024` | 76 | nv_log.cpp | `NVLogFile(char const*)` | Parsial | path file log per sisi + baca balik; nullptr dangling jangan diuji |
| 77 | `0x32F110` | 240 | nv_log.cpp | `NVDefaultLogTrace(char const*, char const*, ...)` | Parsial | capture file log; mask via NVLogEnable setup |
| 78 | `0x3315CC` | 320 | nv_shader.cpp | `load_file(char const*)` | Parsial | fixture file ada + ReadApkAsZip; file hilang crash, cabang asset tidak |
| 79 | `0x33170C` | 868 | nv_shader.cpp | `nv_load_program(char const*, char const*)` | Parsial | fixture .vert/.frag; compile/link GL tanpa konteks tak teramati |
| 80 | `0x331A70` | 96 | nv_shader.cpp | `nv_set_attrib_by_name(unsigned int, char const*, int, unsigned int, unsigned char, int, void*)` | Parsial | observasi lemah: GL tanpa konteks |
| 81 | `0x331AD0` | 36 | nv_shader.cpp | `nv_set_attrib_by_index(int, int, unsigned int, unsigned char, int, void*)` | Parsial | observasi lemah: GL tanpa konteks |
| 82 | `0x331AF4` | 4 | nv_shader.cpp | `nv_flush_tracked_attribs()` | Langsung | ret kosong, semantik penuh |
| 83 | `0x331EEC` | 340 | nv_syscaps.cpp | `logExtensionsStrings(char const*)` | Parsial | observasi lemah: logcat saja |
| 84 | `0x332040` | 328 | nv_thread.cpp | `NVThreadSpawnProc(void*)` | Parsial | nama kosong saja; nama non-kosong butuh JNIEnv asli |
| 85 | `0x332188` | 132 | nv_thread.cpp | `NVThreadSleep(unsigned long)` | Langsung | return 1 + durasi minimal; jalur EINTR tidak |
| 86 | `0x33220C` | 40 | nv_util.cpp | `NvUtilGetLocalAppValue(char*, int, char const*)` | Parsial | fake VM/env; getAppLocalValue Java asli tidak |
| 87 | `0x332234` | 212 | nv_util.cpp | `NvUtilGetStringValue(_jmethodID*, char*, int, char const*)` | Parsial | fake VM/env; copyLen teramati di buffer, len<=0 berbahaya jangan |
| 88 | `0x332308` | 92 | nv_util.cpp | `NvUtilHasLocalAppValue(char const*)` | Parsial | fake VM/env; hasAppLocalValue Java asli tidak |
| 89 | `0x332364` | 116 | nv_util.cpp | `NvUtilSetLocalAppValue(char const*, char const*)` | Parsial | fake VM/env capture argumen; Java asli tidak |
| 90 | `0x3323D8` | 40 | nv_util.cpp | `NvUtilGetParameter(char*, int, char const*)` | Parsial | fake VM/env; getParameter Java asli tidak |
| 91 | `0x332688` | 12 | nv_event.cpp | `AND_GetObj()` | Parsial | hanya state awal null |
| 92 | `0x334FEC` | 88 | nv_event.cpp | `NVEventMainLoopThreadFunc(void*)` | Tidak bisa | NVEventAppMain game + finish Activity |
| 93 | `0x335044` | 732 | nv_event.cpp | `NVEventInsertNewest(NVEventQueue*, NVEvent*)` | Langsung | insert ke queue global (quirk arg1=event); penuh/wrap teruji, loop quirk dihindari |
| 94 | `0x335320` | 60 | nv_hhdds.cpp | `flip_blocks_dxtc1(DXTColBlock*, int)` | Langsung | buffer blok 8B; risiko stride rev 16B pada count>1 |
| 95 | `0x33535C` | 88 | nv_hhdds.cpp | `flip_blocks_dxtc3(DXTColBlock*, int)` | Langsung | buffer blok 16B dibandingkan |
| 96 | `0x3353B4` | 180 | nv_hhdds.cpp | `flip_blocks_dxtc5(DXTColBlock*, int)` | Langsung | buffer blok 16B dibandingkan |