# Proposal adapter A/B — OpenAL ALC / config / backend / listener

Worker 6/10, slice LIBRARY/CRT bagian 1. Draft adapter:
`openal-alc-backend.cpp` di direktori yang sama (belum
diintegrasikan, belum dijalankan di perangkat).

## Ringkasan

- Scope: `source/library/openal/L32Alc.*` (55 fungsi),
  `L36AlConfigListener.*` (53), `L37AlBackends.*` (46) =
  154 fungsi ledger. Sudah verified 27 (DevFmt* 4, listener
  12, bs2b 5, resample 4, CalcHrtfDelta 1 — hitungan per file:
  L32 4/55, L36 12/53, L37 11/46). **Belum-verified: 127.**
  Konteks: OpenAL Soft total 424, verified 151, reversed 273
  (`docs/PROGRESS.md`).
- Klasifikasi 127 itu: **bisa 72 / parsial 50 / tidak-bisa 5**
  (definisi + tabel per fungsi di bawah).
- Draft `.cpp` berisi 22 case Tier A + 1 case Tier B gated
  (`#if 0`). Daftar simbol DT_TEST Tier A = tepat 72 simbol
  kelas bisa; Tier B = 18 simbol parsial yang naik kelas
  sesudah prasyarat source beres. Case probe parsial lain
  sengaja **tanpa simbol** agar lulusnya tidak mengangkat
  status melebihi bukti.
- Temuan terpenting: jalur device/context nyata di rev saat
  ini **pasti gagal** bukan karena tidak ada device audio,
  tapi karena registry backend rev tidak pernah diisi,
  layout `BackendFuncs` L32 tidak selaras L36/L37, dan
  konvensi return `OpenPlayback` terbalik. Jalur yang benar
  untuk context+listener tanpa audio nyata adalah **loopback
  device** (`alcLoopbackOpenDeviceSOFT`), bukan OpenSL/
  AudioTrack dan bukan null backend. Tidak ada backend
  AAudio di chunk ini; backend yang ada: OpenSL, AudioTrack
  (JNI), null, loopback.
- Listener 12 fungsi sudah verified, tapi hanya jalur
  no-context (`lib2/openal_state_listener_nocontext_2`).
  Set/get position/velocity/orientation/gain dengan konteks
  hidup belum pernah dibuktikan; Tier B menutup itu tanpa
  menambah simbol listener baru.

Definisi kelas:

- **Bisa** — adapter A/B bermakna bisa ditulis sekarang
  (device/context fabrikasi, vtable palsu, config in-memory,
  error path yang memang inti fungsinya). Bukan jaminan
  lulus: beberapa diperkirakan gagal dan itu temuan source.
- **Parsial** — sebagian jalur bisa diuji sekarang (biasanya
  error/invalid/fabrikasi), jalur utama butuh prasyarat
  source, state yang tidak bisa diseed, atau hardware/JNI.
  Jangan cantumkan simbolnya sebelum jalur utama jalan.
- **Tidak-bisa** — di proses test saat ini tidak ada jalur
  aman/bermakna (crash pasti, JavaVM tidak ada, atau state
  orig tidak terjangkau adapter).

## Fakta proses test yang menentukan desain

TERAMATI dari `device-test/native/loader.cpp`,
`device-test/build_apk.sh`, `device-test/tools/gen_stubs.py`,
`device-test/native/tests/test_lib2.cpp`,
`device-test/AndroidManifest.xml`:

1. Fork per case, timeout 25 detik per case. Orig
   `libGTASA.so` di-dlopen di parent (konstruktor/`alc_init`
   orig sudah jalan, state itu diwarisi tiap fork), rev
   `libdtrev.so` init_array-nya dineuter ke `dt_noop`
   (`neuter_init.py`) sehingga `alc_init` rev **belum** jalan:
   adapter yang menyentuh thread-context rev wajib memanggil
   `rev_alc_init` sendiri (pola `case_openal_state` di
   test_lib2). `pthread_once` config kedua sisi juga baru
   jalan pada panggilan alc pertama di tiap fork.
2. Simbol rev terprefix `rev_`, tetapi undefined `extern "C"`
   yang diekspor orig terikat ke **global orig** lewat
   DT_NEEDED: `LogLevel`, `LogFile`, `TrapALError`,
   `CPUCapFlags`, `ConeScale`, `ZScale`, `DefaultResampler`,
   `EmulateEAXReverb`, `RTPrioLevel`, `ReverbBoost`,
   `DisabledEffects`, `g_mob_configGlobals`,
   `g_ex_configPairs`, `IsAndroidPaused`,
   `apportableOpenALFuncs`, plus fungsi `al_print`,
   `GetJavaVM`, `StartThread`, `timeGetTime`. Ini dibagi dua
   sisi, bukan terisolasi — adapter bisa memanfaatkannya
   (satu tabel MOB untuk dua sisi, snapshot/reset global
   bersama) tapi harus sadar urutan dan memulihkan state.
3. `BackendList`, `PlaybackBackend`, `CaptureBackend`,
   `BackendLoopback`, `enumeration`, `alcFunctions` tidak
   didefinisikan di source rev dan tidak diekspor orig,
   sehingga jadi `.comm` nol dari stub generator
   (`device-test/build/stubs.S`: 576/144/144/144/4160/2448
   byte). Akibat langsung: rev `alcOpenDevice`,
   `alcLoopbackOpenDeviceSOFT`, `alcCaptureOpenDevice`
   selalu null; rev `alcGetEnumValue` selalu 0;
   rev `alcGetProcAddress` selalu null; enumeration rev
   selalu kosong.
4. Manifest test tidak punya `RECORD_AUDIO` (dan tidak ada
   izin audio lain). Capture nyata tidak bisa; playback
   OpenSL/AudioTrack tidak butuh izin.
5. Pola adapter yang diikuti draft: typedef lokal (header
   source tidak di-include), `c.pair` dua sisi, input edge +
   random, sentinel untuk output tak tersentuh, perbandingan
   pointer hanya nullness/identitas dalam sisi, float lewat
   `expectF32`/`expectMem` toleransi framework. Preseden
   jujur yang sudah ada: `test_lib_media.cpp` hanya helper
   murni + no-context, `test_audio_util.cpp` sengaja
   menghindari OpenAL/device/file.

## Prasyarat source (temuan, bukan bagian proposal ini untuk diubah)

Urut dari yang paling menghalangi. Semua label bukti sesuai
source; ukuran simbol orig dari symtab build lokal
`device-test/build/lib/arm64-v8a/libGTASA.so`.

1. **Registry backend rev kosong + bentuknya beda.**
   L32 memodelkan `Backend *BackendList[]` dan
   `Backend *PlaybackBackend` (pointer), komentarnya sendiri
   "BackendList diisi eksternal" — tidak ada yang mengisi.
   Simbol orig: `BackendList` 0x240 byte, `PlaybackBackend`/
   `CaptureBackend`/`BackendLoopback` masing-masing 0x90
   byte (bukan pointer 8 byte). INFERENSI: entri backend
   orig adalah struct 0x90 (BackendFuncs 0x70 inline +
   0x20 nama/init/deinit/probe), BackendList = 4 entri.
   Selama ini belum direverse, `alc_initconfig` rev tidak
   bisa memilih backend apa pun.
2. **Layout BackendFuncs L32 ≠ L36/L37.** L36 (DWARF,
   size 0x70, Lock +0x58) dan tabel yang dibangun
   `alc_*_init` sepakat: Open 0x00, Close 0x08, Reset 0x10,
   Start 0x18, Stop 0x20, OpenCapture 0x28, CloseCapture
   0x30, StartCapture 0x38, StopCapture 0x40, CaptureSamples
   0x48, AvailableSamples 0x50, Lock 0x58, Unlock 0x60,
   GetLatency 0x68. L32 menggeser playback/capture:
   ResetPlayback di 0x20 (= Stop asli), StartPlayback di
   0x30 (= CloseCapture asli, null untuk backend playback
   → crash di `alcCreateContext`), OpenCapture di 0x10
   (= Reset asli), CloseCapture di 0x18 (= Start asli).
   Lock/Unlock/Latency/CaptureSamples/Available kebetulan
   sama. Jadi walau registry diseed, context rev tetap
   rusak.
3. **Konvensi return OpenPlayback terbalik di L32.**
   Backend mengembalikan ALCenum (0 = sukses, 0xa004 =
   invalid device: `null_open_playback`,
   `opensl_open_playback`, `android_open_playback`).
   L32 `alcOpenDevice`/`alcCaptureOpenDevice`/
   `alcLoopbackOpenDeviceSOFT` memeriksa
   `if (!Funcs->OpenPlayback(...))` seolah boolean sukses.
   Reset/Start memang boolean. Dengan backend rev sendiri,
   open yang sukses justru dianggap gagal.
4. **Probe type.** `alc_opensl_probe` dan `alc_null_probe`
   hanya jalan untuk `type == 0` (playback). L32
   `ProbePlayback` dan `ProbeCapture` sama-sama memanggil
   `probe(1)`; `alc_initconfig` memanggil `probe(0)` untuk
   playback dan capture. Enumeration segar rev tidak akan
   pernah terisi lewat `alcGetString` walau registry ada.
5. **Tabel `enumeration`/`alcFunctions` tidak ada di rev**
   (.comm nol, lihat fakta 3). Jalur valid
   `alcGetEnumValue`/`alcGetProcAddress` tidak bisa lulus
   sebelum tabelnya direverse sebagai data. Menyalin tabel
   orig dari memori di adapter akan membuat tesnya
   tautologis untuk isi tabel — jangan.
6. **Global karangan L37.** `alc_null_probe` menambah ke
   `L37PlaybackDeviceList`, bukan `alcAllDevicesList`
   (adapter Tier A diperkirakan **gagal** di sini — memang
   disengaja dipisah case-nya). Serupa: `L37AlLogLevel`
   (bukan `LogLevel` bersama), `L37HrtfPathList` (selalu
   null; jalur file .mhr rev mati), `L37AndroidCb`
   (callback suspend/resume/setJavaVM rev tidak pernah
   terdaftar), `L37DisableEax`/`L37EffectGain`, daftar HRTF
   statis lokal vs `LoadedHrtfs`, dan tabel HRTF built-in
   `L37Default*` adalah .comm nol 64 byte (built-in 44100
   rev mengembalikan struct dengan tabel nol — hanya
   nullness yang bisa dibandingkan).
7. **Parsing MOB config L32 ≠ L36.** L36:
   `g_mob_configGlobals` menunjuk array entri
   {key@0, value@8}. L32 `MobConfigValue` memperlakukannya
   sebagai pointer-ke-pointer dan membaca value di +4.
   Karena globalnya bersama (milik orig), begitu tabel MOB
   dipasang, `UpdateDeviceParams` rev membaca sampah/
   crash. Ini menghalangi `alcCreateContext` rev dengan
   config MOB terpasang.
8. **Arity helper beda antar-chunk.** L37 `NullProc`
   memanggil `aluMixData(device, nullptr)` 2 argumen;
   definisi rev lain 3 argumen (samples sampah).
   L37 `ReverbUpdate` memanggil
   `ComputeAngleGains(device, gains, gain, angle)` 4
   argumen; definisi L38 5 argumen. Keduanya jalur yang
   hanya ketahuan saat fungsi itu benar-benar jalan.
9. **Shortcut lain yang akan ketahuan adapter:**
   `loopback_open_playback(nullptr)` rev `strdup(nullptr)`
   (diperkirakan crash; case probe terpisah);
   `alcGetDeviceReferenceCount` rev menulis LastError ke
   pointer device tak dikenal (adapter membandingkan byte
   itu); alokasi listener `alcCreateContext` 0x14b dan
   default-nya shortcut; `DefaultSlot`/effect alloc size
   shortcut; `ThunkArray` calloc 0x100 "ukuran BELUM
   TERBUKTI"; `alc_deinit` rev me-reinit ListLock
   (penyimpangan tercatat di source).
10. **Capture + JavaVM BELUM TERBUKTI.** Semua tabel backend
    slot capture-nya null; apakah orig `CaptureBackend`
    terisi dan `alcCaptureOpenDevice` valid membuka sesuatu
    belum terbukti, dan tanpa izin RECORD_AUDIO jalur mic
    nyata tertutup. `GetJavaVM` orig mengembalikan
    `globalVM` yang di proses test kemungkinan null
    (JNI_OnLoad libGTASA tidak dipanggil oleh dlopen);
    `android_open_playback` menyentuh VM sebelum cek nama,
    jadi bahkan nama junk diperkirakan crash dua sisi.

## Klasifikasi per fungsi (127 belum-verified)

### L32Alc — bisa 20 / parsial 30 / tidak-bisa 1

| Kelas | Fungsi | Alasan |
|---|---|---|
| Bisa | ALCcontext_DecRef, ALCdevice_IncRef, ALCdevice_DecRef, ALCcontext_IncRef, ReleaseThreadCtx | Device/context fabrikasi penuh (0x16220/0xb8), refcount + free teramati; listener leak quirk dicatat |
| Bisa | AudioSetHRTF, alcDeviceEnableHrtfMOB | Device fabrikasi, Hrtf preset / format-rate tak kompatibel / stereo 44100 built-in (nullness saja) |
| Bisa | PauseOpenSLES | ExtraData + player/play vtable palsu pencatat; jalur sukses + 2 jalur error |
| Bisa | AppendAllDevicesList, AppendCaptureDeviceList | Append sebelum probe pertama, baca balik via alcGetString enumeration |
| Bisa | ALCdevice_LockDefault, ALCdevice_UnlockDefault, ALCdevice_GetLatencyDefault | Mutex fabrikasi + trylock adapter; latency konstan |
| Bisa | SetDefaultWFXChannelOrder, SetDefaultChannelOrder, null_reset_playback, loopback_reset_playback | Sweep FmtChans termasuk Rear/X51Side/unknown, bandingkan ChannelOffsets |
| Bisa | alcGetError | Null/fake device, error dikonsumsi; inti fungsi memang Verify+exchange |
| Bisa | alcSuspendContext, alcProcessContext | Bare ret 4 byte; fabrikasi + nullptr, state tak berubah |
| Parsial | GetContextRef, VerifyContext, ReleaseContext | No-context/fake bisa; positif butuh konteks loopback Tier B |
| Parsial | alcGetString, alcGetIntegerv, alcIsExtensionPresent | String error/ekstensi null/invalid bisa; enumeration + field device butuh registry/Tier B |
| Parsial | alcGetProcAddress, alcGetEnumValue | Invalid saja bisa; tabel rev kosong (prasyarat 5) |
| Parsial | alcCreateContext, alcDestroyContext, alcGetContextsDevice, alcMakeContextCurrent, alcSetThreadContext, alcGetCurrentContext, alcGetThreadContext | Invalid/null bisa; konteks hidup Tier B loopback |
| Parsial | alcOpenDevice, alcCloseDevice, alcGetDeviceReferenceCount | Junk/fake/null bisa; device valid butuh prasyarat 1–4, lalu backend nyata |
| Parsial | alcLoopbackOpenDeviceSOFT, alcIsRenderFormatSupportedSOFT, alcRenderSamplesSOFT | Nama junk/fake bisa; loopback hidup Tier B (tanpa hardware) |
| Parsial | alcCaptureOpenDevice, alcCaptureCloseDevice, alcCaptureStart, alcCaptureStop, alcCaptureSamples | Invalid bisa; capture valid BELUM TERBUKTI + tanpa izin mic |
| Parsial | alc_init, alc_cleanup, alc_initconfig, alc_deinit | State awal tak setara (orig sudah init), global bersama bisa di-snapshot; backend selection rev kosong; deinit terminal |
| Tidak | UnlockLists | Adapter tidak bisa mengunci ListLock orig (lokal, bukan dynsym); unlock tanpa lock = UB. Terlatih tidak langsung di semua panggilan alc, tapi itu bukan bukti langsung |

### L36AlConfigListener — bisa 30 / parsial 7 / tidak-bisa 4

Listener 12 fungsi sudah verified (no-context) dan tidak
masuk tabel ini.

| Kelas | Fungsi | Alasan |
|---|---|---|
| Bisa | ReadALConfig, LoadConfigFromFile, FreeALConfig, GetConfigValue, ConfigValueExists, ConfigValueStr, ConfigValueInt, ConfigValueUInt, ConfigValueFloat, GetConfigValueBool | fmemopen dua sisi (bionic API 23+, minSdk 26), config edge: duplikat, case, komentar, malformed, baris >1024, bool/hex/float; baca balik via getter |
| Bisa | alSetConfigMOB, MOB_ReadALConfig, MOB_FreeALConfig, MOB_Local_ConfigValueStr, MOB_Local_ConfigValueUInt, MOB_Local_ConfigValueInt, MOB_Local_ConfigValueFloat, MOB_Local_FindConfigValue, MOB_Local_ConfigValueExists, MOB_Local_GetConfigValue, MOB_Local_GetConfigValueBool | Tabel MOB sama untuk dua sisi (global bersama), setter teramati dari dua arah, duplikat first-wins, terminator key 0 |
| Bisa | alc_audiotrack_init, alc_opensl_init | Tabel 0x70: pola null + identitas slot lock/unlock/latency per sisi |
| Bisa | alc_audiotrack_probe, alc_opensl_probe, alc_opensl_deinit | Bare ret / append "OpenSL" teramati via enumeration; probe(1) no-op |
| Bisa | android_close_playback, android_reset_playback | ExtraData fabrikasi; reset = kolaps format/channel murni |
| Bisa | opensl_close_playback, opensl_stop_playback | Objek OpenSL palsu Destroy pencatat; buffer fabrikasi |
| Parsial | MOB_ConfigGetEnumByName, MOB_ConfigValueStr_KeyStr | Tabel 30 pasang milik orig dipakai dua sisi; negatif bisa, positif butuh nama pasang asli (dump `g_ex_configPairs` dulu) |
| Parsial | opensl_open_playback | Nama junk bisa; valid = engine OpenSL nyata (tanpa playback) dua sisi bergantian, state hardware |
| Parsial | opensl_reset_playback, opensl_start_playback | Vtable palsu sadar-IID bisa (CreatePlayer/RegisterCb/Enqueue/SetPlayState tercatat); player nyata + callback timing tidak deterministik |
| Parsial | opensl_callback | BufferQueue palsu + aluMixData atas device fabrikasi; efek mix BELUM TERBUKTI aman |
| Parsial | android_stop_playback | running=0 bisa; running=1 butuh thread AudioTrack nyata |
| Tidak | alc_audiotrack_deinit, android_open_playback, android_start_playback, thread_function | Butuh JavaVM/env JNI yang tidak ada di proses test; diperkirakan crash sebelum logika yang mau diuji |

### L37AlBackends — bisa 22 / parsial 13 / tidak-bisa 0

| Kelas | Fungsi | Alasan |
|---|---|---|
| Bisa | alc_null_init, alc_null_deinit, alc_loopback_init, alc_loopback_deinit, alc_loopback_probe | Tabel backend + bare ret |
| Bisa | alc_null_probe | Adapter bisa dan bermakna; diperkirakan **gagal** (global karangan, prasyarat 6) |
| Bisa | null_open_playback, null_close_playback, NullProc | Device fabrikasi; NullProc killNow=1 langsung return tanpa timing |
| Bisa | loopback_close_playback, loopback_start_playback, loopback_stop_playback | No-op/return 1 atas device fabrikasi |
| Bisa | GetHrtfIrSize, GetLerpedHrtfCoeffs, GetMovingHrtfCoeffs | Struct Hrtf + tabel fabrikasi sama dua sisi, sweep elevasi/azimuth/gain + random |
| Bisa | ReverbCreate, ReverbDestroy, ReverbDeviceUpdate, VerbProcess, LateReverb | State 0x102a0 dibandingkan dengan pointer di-mask; koefisien diseed manual sama dua sisi |
| Bisa | MixDirect_C, MixSend_C | Voice/send fabrikasi, guard prev/next, gain threshold, edge outPos/samples |
| Parsial | loopback_open_playback | Nama valid bisa; nullptr diperkirakan crash rev (strdup) |
| Parsial | null_start_playback, null_stop_playback | Thread nyata + mix atas device fabrikasi; return/state akhir saja, count mix timing |
| Parsial | GetHrtf, FreeHrtfs | Format/rate fabrikasi + built-in nullness; tabel built-in rev nol, jalur file/list terisi tidak bisa |
| Parsial | ReverbUpdate, EAXVerbProcess | Props fabrikasi; global karangan + arity ComputeAngleGains (prasyarat 6, 8) |
| Parsial | android_JNI_OnLoad, OpenAL_Android_Init, alcGetJavaVM, JNI_OnUnload, alcSuspend, alcResume | Return/no-callback bisa; callback apportable orig tidak bisa diseed (layout tak dikenal), VM palsu mengotori state |

## Rencana adapter Tier A (draft .cpp, jalan sekarang)

Group `libalc`, prefix case `alc1_`. Integrasi: salin ke
`device-test/native/tests/test_lib_alc.cpp`, ganti include
menjadi `../framework.h`.

| Case | Simbol | Teknik | Catatan risiko |
|---|---:|---|---|
| alc1_config_parse | 10 | ReadALConfig + LoadConfigFromFile fmemopen + semua getter + Free | ALSOFT_CONF di-unset; ReadALConfig orig mungkin sudah pernah jalan — tetap sebanding karena getter sesudah load yang dibandingkan |
| alc1_mob_config | 11 | Tabel MOB bersama, sweep key, setter dua arah, pulihkan global | Global bersama: jangan paralelkan dengan case lain dalam satu fork (fork per case aman) |
| alc1_mob_enum_probe | 0 | Negatif MOB_ConfigGetEnumByName/KeyStr | Positif menunggu dump pasangan |
| alc1_channel_order_reset | 5 | Device fabrikasi sweep format | Termasuk android_reset_playback |
| alc1_refcount_lock | 10 | Refcount/lock/latency/suspend/process fabrikasi | DecRef ke 0 mem-free device fabrikasi — jangan sentuh sesudahnya |
| alc1_alc_error_paths | 1 | Null/fake untuk hampir semua ALC | Hanya alcGetError dicantumkan; enumeration segar sengaja tidak disentuh di sini. `alcGetDeviceReferenceCount(nullptr)` orig BELUM TERBUKTI tidak crash — pisahkan bila crash |
| alc1_append_device_lists | 5 | Append lalu probe no-op/opensl | Urutan append-sebelum-probe wajib; mengasumsikan daftar awal kosong di fork |
| alc1_null_probe_list | 1 | alc_null_probe(0) lalu enumeration | Diperkirakan gagal rev (prasyarat 6); dipisah agar tak memblokir |
| alc1_backend_tables | 15 | Init tabel 4 backend, deinit bare, null/loopback/android/opensl close-stop fabrikasi | alc_audiotrack_deinit tidak dipanggil |
| alc1_loopback_open_probe / _null_probe | 0 | Nama valid / nullptr | Null diperkirakan crash rev |
| alc1_pause_opensles | 1 | Vtable palsu, 5 skenario | Buffer di-free fungsi pada jalur error — adapter cek null sebelum free |
| alc1_opensl_fake_probe | 0 | Open junk, close/reset/start vtable palsu sadar-IID | Callback tidak pernah dipanggil objek palsu |
| alc1_hrtf | 5 | Enable fabrikasi + koefisien tabel fabrikasi | Built-in 44100 hanya nullness |
| alc1_reverb_mix | 7 | Create/DeviceUpdate/Verb/Late + MixDirect/Send | Pointer state di-mask; koefisien manual, bukan dari ReverbUpdate |
| alc1_reverb_update_probe | 0 | Props non-EAX lalu EAX | Diperkirakan beda di pan gains/global karangan |
| alc1_null_proc | 1 | killNow=1 | Tanpa thread/timing |
| alc1_null_start_stop_probe | 0 | Thread null nyata 60 ms lalu stop-join | Risiko hang/crash mix; timeout case 25 dtk jadi pengaman |
| alc1_enum_proc_valid_probe | 0 | Nama valid enum/proc | Diperkirakan gagal rev (tabel kosong) |
| alc1_enumeration_probe | 0 | Enumeration segar tanpa append | Diperkirakan rev null/kosong |
| alc1_open_device_probe | 0 | alcOpenDevice junk + default, langsung close | Orig membuka backend nyata; hanya nullness/nama |
| alc1_init_cleanup_probe | 0 | Env ConeScale/ZScale + snapshot global alc_initconfig | Global bersama di-reset antar sisi; backend selection tidak dibandingkan |
| alc1_deinit_probe | 0 | alc_deinit dua sisi, terminal | Orig deinit bisa menyentuh JavaVM |
| alc1_android_jni_probe | 0 | GetJavaVM/init/suspend/resume/unload, OnLoad VM palsu terakhir | OnLoad mengotori state orig — urutan terakhir disengaja |

Hasil maksimum Tier A bila semua lulus: **+72 verified**.
Realistisnya alc1_null_probe_list gagal sampai prasyarat 6
beres, dan case probe tanpa simbol memang dirancang
menunjukkan kegagalan prasyarat 1–5, 9–10.

## Tier B — loopback context + listener (gated, sesudah prasyarat 1–4, 7)

Case `alc1_loopback_context_listener` di draft (18 simbol):
alcLoopbackOpenDeviceSOFT, alcCreateContext,
alcMakeContextCurrent, alcSetThreadContext,
alcGetCurrentContext, alcGetThreadContext, GetContextRef,
VerifyContext, alcGetContextsDevice, alcDestroyContext,
alcCloseDevice, alcGetDeviceReferenceCount, alcGetString,
alcGetIntegerv, alcIsExtensionPresent,
alcIsRenderFormatSupportedSOFT, alcRenderSamplesSOFT,
ReleaseContext (catatan di draft: ReleaseContext baru
terlatih lewat destroy — cantumkan hanya bila integrator
menambah jalur langsung fabrikasi, atau hapus dari daftar).

Kenapa loopback adalah jawaban jujurnya:

- Tidak butuh device audio Android nyata, izin, JavaVM,
  OpenSL engine, AudioTrack, thread mixer, atau timing.
  `loopback_start/stop` no-op, render sinkron ke buffer
  adapter lewat `alcRenderSamplesSOFT` — deterministik,
  bisa dibandingkan byte-per-byte (hening tanpa source;
  dengan source/buffer nanti bisa dibandingkan sampelnya,
  itu slice lain).
- Context loopback mewajibkan atribut frequency +
  format channels/type; draft memakai 44100/stereo/short +
  mono/stereo sources, lalu membandingkan
  ALC_ALL_ATTRIBUTES, refcount device, DeviceName,
  ALC_EXTENSIONS, dan listener gain/meters/position/
  velocity/orientation set-get termasuk jalur invalid
  (gain negatif, posisi inf — nilai lama harus bertahan).
- Sisi dijalankan bergantian sebagai current context
  (orig selesai + MakeCurrent(nullptr), baru rev), karena
  listener API bekerja atas konteks current masing-masing
  library; operasi identik, hasil get dibandingkan.
  Jangan buat kedua konteks current bersamaan dan jangan
  bandingkan pointer konteks/device antar sisi.
- Null backend bukan pengganti yang setara untuk ini:
  null device tetap butuh registry + StartPlayback thread
  NullProc yang mix berdasarkan jam (timing), dan
  `alcOpenDevice("No Output")` hanya tercapai bila backend
  null terpilih/terdaftar — justru bagian yang belum
  direverse. Null backend cocok untuk open/close/reset
  langsung (Tier A), bukan untuk context/listener.
- OpenSL/AudioTrack nyata hanya perlu untuk membuktikan
  backend itu sendiri (open/reset/start/callback), dan itu
  pun parsial: engine OpenSL bisa dibuka-tutup bergantian
  tanpa playback; begitu start, callback mix + output
  nyata tidak deterministik dan bisa mengganggu audio
  perangkat. AudioTrack tertutup tanpa JavaVM.

Alternatif parsial sebelum prasyarat beres (triase saja,
bukan verified):

1. **Seed registry rev dari adapter.** Adapter ter-link ke
   libdtrev yang sama, jadi bisa mendeklarasikan
   `extern Backend* PlaybackBackend` dsb dan mengisi stub
   .comm dengan struct buatan yang menunjuk fungsi rev.
   Ini menguji logika L32 sesudah registry, tapi menutupi
   fakta registry-nya sendiri belum direverse dan bentuk
   struct-nya tebakan adapter — jangan cantumkan simbol
   alcOpenDevice/alc_initconfig/enumeration atas dasar ini.
   Layout BackendFuncs + return terbalik juga harus
   diakali tabel custom, makin jauh dari kode rev asli.
2. **Konteks palsu rev + loopback orig.** `rev_GlobalContext`
   bisa di-dlsym dan diisi konteks fabrikasi (listener,
   device dengan Funcs lock/unlock pencatat), sementara
   orig memakai loopback nyata. Listener rev lalu teruji
   semantiknya sekarang juga, tapi konteks rev bukan hasil
   alcCreateContext rev — bukti listener saja, dan listener
   sudah verified; nilai tambahnya regresi, bukan status.
3. **Error path device tidak ada** sudah dimaksimalkan di
   Tier A (alc1_alc_error_paths) tanpa mengklaim simbol
   parsialnya.

## Yang tetap tidak bisa / parsial sesudah Tier B

37 fungsi: 5 tidak-bisa di atas + 32 parsial lain —
alcOpenDevice/alc_initconfig (backend nyata + registry),
5 capture, alcGetEnumValue/alcGetProcAddress (tabel data),
alc_init/alc_cleanup/alc_deinit (state awal tak setara),
2 MOB enum (nama pasangan), android_stop_playback,
4 opensl open/reset/start/callback (hardware/timing),
GetHrtf/FreeHrtfs (tabel/file), ReverbUpdate/
EAXVerbProcess (global/arity), 6 android JNI hooks
(callback/VM), null_start/stop (thread timing),
loopback_open_playback (nullptr crash rev). Masing-masing
butuh perbaikan source atau setup khusus yang disebut di
tabel klasifikasi, bukan sekadar adapter lebih berani.

## Risiko integrasi

- State per fork diasumsikan segar kecuali konstruktor
  orig. Case yang memicu probe/enumeration/config
  pthread_once tidak boleh digabung dengan case yang
  mengasumsikan daftar/config kosong dalam satu fork.
- Global bersama (`LogLevel`, `TrapALError`,
  `g_mob_configGlobals`, ConeScale/ZScale, …): pulihkan
  sesudah case; `TrapALError` jangan pernah diset di
  adapter (raise SIGTRAP di jalur error). LogLevel orig
  default menentukan kebisingan al_print, bukan hasil.
- Pointer hasil alcGetString enumeration/default adalah
  cache yang di-free panggilan berikutnya — salin/bandingkan
  segera, jangan simpan lintas panggilan.
- Device fabrikasi harus 0x16220 dan context 0xb8; field
  yang disentuh fungsi di luar dugaan (mutex +0x0c,
  LastError +0x50, Funcs +0x161f8, ExtraData +0x16200,
  ex +0x16208) harus masuk akal, bukan sentinel mentah.
- Thread (null backend) dan engine OpenSL di fork child:
  selalu stop/close sebelum case selesai; _exit child
  membersihkan sisanya, tapi hang tetap memakan timeout
  25 detik dan tercatat timeout, bukan crash.
- Float reverb/HRTF dibandingkan dengan toleransi framework
  (rel 2e-5); perbedaan FMA/approx-math orig adalah
  near-miss tercatat, bukan kegagalan — tapi sign flip
  tetap gagal, sesuai framework.

## Verifikasi draft ini

- Syntax-check bersih: host g++ dan NDK
  aarch64-linux-android26-clang++ `-std=c++17 -Wall -Wextra`
  (Tier B juga dicek dengan `#if 0` sementara diubah jadi
  `#if 1` di salinan sementara, lalu dibuang).
- Daftar simbol DT_TEST dicek lawan
  `ledger/functions-arm64.csv`: Tier A 72 + Tier B 18,
  semua status reversed, tanpa duplikat, nama case unik.
- Belum dijalankan di perangkat dan belum diintegrasikan
  (aturan worker: hanya file proposal). Angka lulus/gagal
  di atas adalah perkiraan dari analisis source, labelnya
  BELUM TERBUKTI sampai integrator menjalankannya.
