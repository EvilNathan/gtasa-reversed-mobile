# Proposal adapter A/B — library2 slice 01: OSWrapper-core

Status: DRAFT proposal (respawn slice yang dulu error 429).
Draft kode: `01-oswrapper-core.cpp` di direktori yang sama.

## Cakupan (TERAMATI dari ledger, HEAD b3406e8)

Definisi slice ini (definisi asli tidak tercatat di repo, jadi
dinyatakan eksplisit): `ledger/functions-arm64.csv`,
`status != verified`, source reversed chunk
`L39AndFileThread/L40AndMainService/L41AndSystemInput/
L42AndMisc/L43LibInputZip/L44LibStringUtils`, dikurangi
`ANDBilling.cpp` (sudah slice 02) dan 5 global-ctor
(`_GLOBAL__sub_I_HID/HIDKeyboard/OSWrapperInt/native` +
`__cxx_global_array_dtor.42`, milik slice 05/06): **133 fungsi**,
semua `reversed`. Tidak ada satu pun yang sudah diklaim di
`device-test/native/tests/*.cpp` (dicek terhadap daftar mangled
`DT_TEST` existing). WarBilling/war_gamepad/war_http ikut di sini
karena chunk-nya L41/L42; slice 02 hanya ANDBilling/ANDGameService/
war_game_service.

| Kelas | Jumlah |
|---|---:|
| langsung | 45 |
| parsial | 85 |
| tidak | 3 |

## Definisi kelas

- **langsung** — A/B di harness sekarang (fork-per-case): badan utama
  dijalankan kedua sisi dengan fixture adapter (buffer crafted, fake
  pool/global di-seed + restore, fake JNIEnv argumen-eksplisit,
  tmpfile, srand identik), output/efek dibandingkan. Hanya kelas ini
  yang masuk daftar `DT_TEST` draft; simbol klaim benar-benar
  dipanggil di badan case.
- **parsial** — hanya sub-jalur (guard/empty-state/taskType tertentu)
  atau butuh fake JavaVM/global Java, file/APK/TXD, pohon RW, atau
  state world/player yang tak bisa disamakan jujur. **Tidak** boleh
  naik `verified` dari bukti ini saja (preseden integrator wave20:
  parsial dipangkas dari daftar klaim).
- **tidak** — trap, main/event loop, atau inti perilaku butuh state
  hidup (ped/vehicle/world/anim/RW skin) sehingga A/B isolasi tidak
  bermakna meski fork menahan crash.

Label: TERAMATI = dibaca dari ledger/source/harness di disk;
INFERENSI/BELUM TERBUKTI ditandai. Draft belum di-build/dijalankan
di perangkat; tidak ada file bersama/ledger/source disentuh.

## Fakta yang menentukan klasifikasi (TERAMATI)

1. Forward JNI OS_*/War* mengambil env sendiri via
   `NVThreadGetCurrentJNIEnv()` (nullptr tanpa JavaVM,
   L30NvMisc.cpp) + `s_event_globalThiz` + methodID cache hasil
   Init. Fake-JavaVM pola wave20 membuktikan marshaling saja dan
   di wave20 berlabel parsial-bersyarat/dropped — jadi parsial.
   Sebaliknya Init keluarga War* menerima env eksplisit: capture
   FindClass/NewGlobalRef/GetMethodID/RegisterNatives adalah badan
   fungsinya sendiri (slot 6/21/33/215 TERAMATI L41/L42) — langsung.
2. Keluarga OS_File* di atas `FILE*` (fp langsung / nv type=1)
   deterministik dengan tmpfile + AndroidFile crafted 0x38
   (layout L39AndFileThread.h). Jalur async/AAsset/APK/storage-root
   parsial: butuh AAssetManager/storage path asli.
3. `OS_TimeMS/OS_TimeAccurate/OS_GetDateTime` membaca jam dinding:
   hanya rentang/monoton yang bisa dibandingkan — parsial.
4. `OS_DebugBreak` = trap; `NVEventAppMain`/`ProcessEvents` =
   main/event loop + graphics — tidak.
5. Risiko draft: blok mutex 0x30 layout bionic (attr +0x28);
   di host pthread lebih besar, draft alokasi 0x80 — integrator
   verifikasi di perangkat. Global gamepad `lastGamepad*` simbol
   plain; bila tak ter-dlsym di orig, case gagal tercatat (bukan
   klaim diam-diam).

## Tabel klasifikasi (133)

| Fungsi | Alamat | Ukuran | Kelas | Alasan |
|---|---|---:|---|---|
| `ANDRunThread(void*)` | 0x321A90 | 232 | parsial | forward JNI via NVThreadGetCurrentJNIEnv/s_event_globalThiz atau state global/file/APK yang hanya sub-jalur guard-nya terisolasi; fake-VM wave20 = parsial-bersyarat, bukan klaim |
| `ANDThreadData::Destroy(void*)` | 0x3367A4 | 12 | langsung | lihat desain adapter draft |
| `AND_CurrentThreadAffinityMask(char const*, int)` | 0x3219F4 | 156 | parsial | forward JNI via NVThreadGetCurrentJNIEnv/s_event_globalThiz atau state global/file/APK yang hanya sub-jalur guard-nya terisolasi; fake-VM wave20 = parsial-bersyarat, bukan klaim |
| `AND_FileCleanup()` | 0x31B50C | 68 | langsung | lihat desain adapter draft |
| `AND_FileInitialize()` | 0x31B46C | 84 | langsung | lihat desain adapter draft |
| `AND_FileUpdate(double)` | 0x31B5B8 | 164 | parsial | forward JNI via NVThreadGetCurrentJNIEnv/s_event_globalThiz atau state global/file/APK yang hanya sub-jalur guard-nya terisolasi; fake-VM wave20 = parsial-bersyarat, bukan klaim |
| `AND_GamepadUpdate()` | 0x31CCD4 | 576 | parsial | forward JNI via NVThreadGetCurrentJNIEnv/s_event_globalThiz atau state global/file/APK yang hanya sub-jalur guard-nya terisolasi; fake-VM wave20 = parsial-bersyarat, bukan klaim |
| `AND_SystemInitialize()` | 0x31F5F0 | 852 | parsial | forward JNI via NVThreadGetCurrentJNIEnv/s_event_globalThiz atau state global/file/APK yang hanya sub-jalur guard-nya terisolasi; fake-VM wave20 = parsial-bersyarat, bukan klaim |
| `AND_ThreadCleanup()` | 0x31FC30 | 16 | parsial | forward JNI via NVThreadGetCurrentJNIEnv/s_event_globalThiz atau state global/file/APK yang hanya sub-jalur guard-nya terisolasi; fake-VM wave20 = parsial-bersyarat, bukan klaim |
| `AND_ThreadInitialize()` | 0x31F588 | 104 | parsial | forward JNI via NVThreadGetCurrentJNIEnv/s_event_globalThiz atau state global/file/APK yang hanya sub-jalur guard-nya terisolasi; fake-VM wave20 = parsial-bersyarat, bukan klaim |
| `AND_ThreadOnMain()` | 0x321E94 | 44 | parsial | forward JNI via NVThreadGetCurrentJNIEnv/s_event_globalThiz atau state global/file/APK yang hanya sub-jalur guard-nya terisolasi; fake-VM wave20 = parsial-bersyarat, bukan klaim |
| `APKFile::Find(char const*)` | 0x3371E8 | 168 | parsial | forward JNI via NVThreadGetCurrentJNIEnv/s_event_globalThiz atau state global/file/APK yang hanya sub-jalur guard-nya terisolasi; fake-VM wave20 = parsial-bersyarat, bukan klaim |
| `AndroidFile::AsyncFlush()` | 0x3365DC | 208 | parsial | forward JNI via NVThreadGetCurrentJNIEnv/s_event_globalThiz atau state global/file/APK yang hanya sub-jalur guard-nya terisolasi; fake-VM wave20 = parsial-bersyarat, bukan klaim |
| `AndroidFile::UpdateRead(int)` | 0x336468 | 372 | parsial | forward JNI via NVThreadGetCurrentJNIEnv/s_event_globalThiz atau state global/file/APK yang hanya sub-jalur guard-nya terisolasi; fake-VM wave20 = parsial-bersyarat, bukan klaim |
| `AndroidPause()` | 0x31EF64 | 20 | parsial | forward JNI via NVThreadGetCurrentJNIEnv/s_event_globalThiz atau state global/file/APK yang hanya sub-jalur guard-nya terisolasi; fake-VM wave20 = parsial-bersyarat, bukan klaim |
| `AsyncFileLock()` | 0x31B590 | 16 | langsung | lihat desain adapter draft |
| `AsyncFileUnlock()` | 0x31B5A4 | 16 | langsung | lihat desain adapter draft |
| `Java_com_wardrumstudios_utils_WarAdMob_jniWarAdMob` | 0x322534 | 176 | langsung | lihat desain adapter draft |
| `Java_com_wardrumstudios_utils_WarService_jniWarService` | 0x322480 | 180 | langsung | lihat desain adapter draft |
| `Menu_ShowMissionRetry()` | 0x368108 | 40 | parsial | forward JNI via NVThreadGetCurrentJNIEnv/s_event_globalThiz atau state global/file/APK yang hanya sub-jalur guard-nya terisolasi; fake-VM wave20 = parsial-bersyarat, bukan klaim |
| `Menu_ShowNag()` | 0x368130 | 40 | parsial | forward JNI via NVThreadGetCurrentJNIEnv/s_event_globalThiz atau state global/file/APK yang hanya sub-jalur guard-nya terisolasi; fake-VM wave20 = parsial-bersyarat, bukan klaim |
| `NVEventAppInit(int, char**)` | 0x31E5D8 | 24 | parsial | forward JNI via NVThreadGetCurrentJNIEnv/s_event_globalThiz atau state global/file/APK yang hanya sub-jalur guard-nya terisolasi; fake-VM wave20 = parsial-bersyarat, bukan klaim |
| `NVEventAppMain(int, char**)` | 0x31EF78 | 1472 | tidak | trap/main-loop/event-loop asli: tidak terisolasi di harness fork-per-case |
| `OSArray<KeyPair>::~OSArray()` | 0x351590 | 52 | langsung | lihat desain adapter draft |
| `OSArray<LeaderboardQuerySt*>::~OSArray()` | 0x33682C | 52 | langsung | lihat desain adapter draft |
| `OSArray<MappingPair>::~OSArray()` | 0x3472F4 | 52 | langsung | lihat desain adapter draft |
| `OSArray<ZIPFile*>::~OSArray()` | 0x336860 | 52 | langsung | lihat desain adapter draft |
| `OS_DebugBreak()` | 0x31B438 | 36 | tidak | trap/main-loop/event-loop asli: tidak terisolasi di harness fork-per-case |
| `OS_DeviceIsTV()` | 0x32198C | 52 | parsial | forward JNI via NVThreadGetCurrentJNIEnv/s_event_globalThiz atau state global/file/APK yang hanya sub-jalur guard-nya terisolasi; fake-VM wave20 = parsial-bersyarat, bukan klaim |
| `OS_FileClose(void*)` | 0x31C04C | 264 | langsung | lihat desain adapter draft |
| `OS_FileCreateDirectory(OSFileDataArea, char const*)` | 0x31CB78 | 8 | langsung | lihat desain adapter draft |
| `OS_FileDelete(OSFileDataArea, char const*)` | 0x31C590 | 112 | parsial | forward JNI via NVThreadGetCurrentJNIEnv/s_event_globalThiz atau state global/file/APK yang hanya sub-jalur guard-nya terisolasi; fake-VM wave20 = parsial-bersyarat, bukan klaim |
| `OS_FileFlush(void*)` | 0x31C8F8 | 20 | langsung | lihat desain adapter draft |
| `OS_FileFromApk(void**)` | 0x31B7A8 | 20 | langsung | lihat desain adapter draft |
| `OS_FileGetArchiveName(OSFileArchive)` | 0x31B69C | 4 | parsial | forward JNI via NVThreadGetCurrentJNIEnv/s_event_globalThiz atau state global/file/APK yang hanya sub-jalur guard-nya terisolasi; fake-VM wave20 = parsial-bersyarat, bukan klaim |
| `OS_FileGetDate(OSFileDataArea, char const*)` | 0x31CA7C | 252 | parsial | forward JNI via NVThreadGetCurrentJNIEnv/s_event_globalThiz atau state global/file/APK yang hanya sub-jalur guard-nya terisolasi; fake-VM wave20 = parsial-bersyarat, bukan klaim |
| `OS_FileGetPosition(void*)` | 0x31C850 | 132 | langsung | lihat desain adapter draft |
| `OS_FileGetState(void*)` | 0x31C8D4 | 36 | langsung | lihat desain adapter draft |
| `OS_FileListUserFiles()` | 0x31CB80 | 304 | parsial | forward JNI via NVThreadGetCurrentJNIEnv/s_event_globalThiz atau state global/file/APK yang hanya sub-jalur guard-nya terisolasi; fake-VM wave20 = parsial-bersyarat, bukan klaim |
| `OS_FileOpen(OSFileDataArea, void**, char const*, OSFileAccessType)` | 0x31B7CC | 1048 | parsial | forward JNI via NVThreadGetCurrentJNIEnv/s_event_globalThiz atau state global/file/APK yang hanya sub-jalur guard-nya terisolasi; fake-VM wave20 = parsial-bersyarat, bukan klaim |
| `OS_FileRead(void*, void*, int)` | 0x31C190 | 596 | langsung | lihat desain adapter draft |
| `OS_FileRename(OSFileDataArea, char const*, char const*, bool)` | 0x31C90C | 184 | parsial | forward JNI via NVThreadGetCurrentJNIEnv/s_event_globalThiz atau state global/file/APK yang hanya sub-jalur guard-nya terisolasi; fake-VM wave20 = parsial-bersyarat, bukan klaim |
| `OS_FileSetAsyncReadMultiple(int)` | 0x31B45C | 16 | parsial | forward JNI via NVThreadGetCurrentJNIEnv/s_event_globalThiz atau state global/file/APK yang hanya sub-jalur guard-nya terisolasi; fake-VM wave20 = parsial-bersyarat, bukan klaim |
| `OS_FileSetNoBackup(char const*)` | 0x31CA78 | 4 | langsung | lihat desain adapter draft |
| `OS_FileSetPosition(void*, int)` | 0x31BF34 | 280 | langsung | lihat desain adapter draft |
| `OS_FileSize(void*)` | 0x31C680 | 272 | langsung | lihat desain adapter draft |
| `OS_FileSubHandle(void*, int, int)` | 0x31BEF8 | 60 | langsung | lihat desain adapter draft |
| `OS_FileWrite(void*, void const*, int)` | 0x31C548 | 72 | langsung | lihat desain adapter draft |
| `OS_GamepadAxis(unsigned int, unsigned int)` | 0x31D754 | 64 | langsung | lihat desain adapter draft |
| `OS_GamepadButton(unsigned int, unsigned int)` | 0x31D704 | 80 | langsung | lihat desain adapter draft |
| `OS_GamepadIsConnected(unsigned int, OSGamepadType*)` | 0x31D6D8 | 44 | langsung | lihat desain adapter draft |
| `OS_GamepadTouchpad(unsigned int, unsigned int, float*, float*)` | 0x31D794 | 212 | parsial | forward JNI via NVThreadGetCurrentJNIEnv/s_event_globalThiz atau state global/file/APK yang hanya sub-jalur guard-nya terisolasi; fake-VM wave20 = parsial-bersyarat, bukan klaim |
| `OS_GetDateTime(DateTime*)` | 0x322028 | 148 | parsial | forward JNI via NVThreadGetCurrentJNIEnv/s_event_globalThiz atau state global/file/APK yang hanya sub-jalur guard-nya terisolasi; fake-VM wave20 = parsial-bersyarat, bukan klaim |
| `OS_GetDeviceInfo(int)` | 0x321584 | 56 | parsial | forward JNI via NVThreadGetCurrentJNIEnv/s_event_globalThiz atau state global/file/APK yang hanya sub-jalur guard-nya terisolasi; fake-VM wave20 = parsial-bersyarat, bukan klaim |
| `OS_HTTPGet(char const*)` | 0x322840 | 4 | parsial | forward JNI via NVThreadGetCurrentJNIEnv/s_event_globalThiz atau state global/file/APK yang hanya sub-jalur guard-nya terisolasi; fake-VM wave20 = parsial-bersyarat, bukan klaim |
| `OS_HTTPGetData(char const*, char**)` | 0x3229F4 | 4 | parsial | forward JNI via NVThreadGetCurrentJNIEnv/s_event_globalThiz atau state global/file/APK yang hanya sub-jalur guard-nya terisolasi; fake-VM wave20 = parsial-bersyarat, bukan klaim |
| `OS_HTTPPost(char const*)` | 0x32268C | 4 | parsial | forward JNI via NVThreadGetCurrentJNIEnv/s_event_globalThiz atau state global/file/APK yang hanya sub-jalur guard-nya terisolasi; fake-VM wave20 = parsial-bersyarat, bukan klaim |
| `OS_KeyboardIsSoftVisible()` | 0x31DEA4 | 108 | parsial | forward JNI via NVThreadGetCurrentJNIEnv/s_event_globalThiz atau state global/file/APK yang hanya sub-jalur guard-nya terisolasi; fake-VM wave20 = parsial-bersyarat, bukan klaim |
| `OS_KeyboardRequest(int)` | 0x31DDEC | 184 | parsial | forward JNI via NVThreadGetCurrentJNIEnv/s_event_globalThiz atau state global/file/APK yang hanya sub-jalur guard-nya terisolasi; fake-VM wave20 = parsial-bersyarat, bukan klaim |
| `OS_LanguageUserSelected()` | 0x31E02C | 84 | parsial | forward JNI via NVThreadGetCurrentJNIEnv/s_event_globalThiz atau state global/file/APK yang hanya sub-jalur guard-nya terisolasi; fake-VM wave20 = parsial-bersyarat, bukan klaim |
| `OS_MovieClearText(bool)` | 0x320734 | 40 | parsial | forward JNI via NVThreadGetCurrentJNIEnv/s_event_globalThiz atau state global/file/APK yang hanya sub-jalur guard-nya terisolasi; fake-VM wave20 = parsial-bersyarat, bukan klaim |
| `OS_MovieDisplayText(bool)` | 0x320784 | 40 | parsial | forward JNI via NVThreadGetCurrentJNIEnv/s_event_globalThiz atau state global/file/APK yang hanya sub-jalur guard-nya terisolasi; fake-VM wave20 = parsial-bersyarat, bukan klaim |
| `OS_MovieIsPlaying(int*)` | 0x3205D0 | 60 | parsial | forward JNI via NVThreadGetCurrentJNIEnv/s_event_globalThiz atau state global/file/APK yang hanya sub-jalur guard-nya terisolasi; fake-VM wave20 = parsial-bersyarat, bukan klaim |
| `OS_MoviePlay(char const*, bool, bool, float)` | 0x31FE1C | 400 | parsial | forward JNI via NVThreadGetCurrentJNIEnv/s_event_globalThiz atau state global/file/APK yang hanya sub-jalur guard-nya terisolasi; fake-VM wave20 = parsial-bersyarat, bukan klaim |
| `OS_MoviePlayinWindow(char const*, int, int, int, int, bool, bool, float)` | 0x320240 | 456 | parsial | forward JNI via NVThreadGetCurrentJNIEnv/s_event_globalThiz atau state global/file/APK yang hanya sub-jalur guard-nya terisolasi; fake-VM wave20 = parsial-bersyarat, bukan klaim |
| `OS_MovieSetSkippable(bool)` | 0x320510 | 56 | parsial | forward JNI via NVThreadGetCurrentJNIEnv/s_event_globalThiz atau state global/file/APK yang hanya sub-jalur guard-nya terisolasi; fake-VM wave20 = parsial-bersyarat, bukan klaim |
| `OS_MovieSetText(char const*, bool, bool)` | 0x320634 | 128 | parsial | forward JNI via NVThreadGetCurrentJNIEnv/s_event_globalThiz atau state global/file/APK yang hanya sub-jalur guard-nya terisolasi; fake-VM wave20 = parsial-bersyarat, bukan klaim |
| `OS_MovieStop()` | 0x320580 | 40 | parsial | forward JNI via NVThreadGetCurrentJNIEnv/s_event_globalThiz atau state global/file/APK yang hanya sub-jalur guard-nya terisolasi; fake-VM wave20 = parsial-bersyarat, bukan klaim |
| `OS_MovieTextScale(int)` | 0x3207D4 | 56 | parsial | forward JNI via NVThreadGetCurrentJNIEnv/s_event_globalThiz atau state global/file/APK yang hanya sub-jalur guard-nya terisolasi; fake-VM wave20 = parsial-bersyarat, bukan klaim |
| `OS_MutexDelete(void*)` | 0x31B550 | 64 | langsung | lihat desain adapter draft |
| `OS_MutexObtain(void*)` | 0x31B5A0 | 4 | langsung | lihat desain adapter draft |
| `OS_MutexRelease(void*)` | 0x31B5B4 | 4 | langsung | lihat desain adapter draft |
| `OS_ScreenSetWakeLock(bool)` | 0x31FCF8 | 92 | parsial | forward JNI via NVThreadGetCurrentJNIEnv/s_event_globalThiz atau state global/file/APK yang hanya sub-jalur guard-nya terisolasi; fake-VM wave20 = parsial-bersyarat, bukan klaim |
| `OS_ScreenSwapBuffers()` | 0x31E2A4 | 124 | parsial | forward JNI via NVThreadGetCurrentJNIEnv/s_event_globalThiz atau state global/file/APK yang hanya sub-jalur guard-nya terisolasi; fake-VM wave20 = parsial-bersyarat, bukan klaim |
| `OS_SemaphoreDelete(void*)` | 0x321EF8 | 4 | langsung | lihat desain adapter draft |
| `OS_SemaphoreGet(void*)` | 0x321F40 | 40 | langsung | lihat desain adapter draft |
| `OS_SemaphorePost(void*)` | 0x321EFC | 4 | langsung | lihat desain adapter draft |
| `OS_SemaphoreTryWait(void*)` | 0x321F04 | 60 | langsung | lihat desain adapter draft |
| `OS_SemaphoreWait(void*)` | 0x321F00 | 4 | langsung | lihat desain adapter draft |
| `OS_ServiceCancelAd()` | 0x322688 | 4 | langsung | lihat desain adapter draft |
| `OS_ServiceGetAdState(int)` | 0x32242C | 84 | parsial | forward JNI via NVThreadGetCurrentJNIEnv/s_event_globalThiz atau state global/file/APK yang hanya sub-jalur guard-nya terisolasi; fake-VM wave20 = parsial-bersyarat, bukan klaim |
| `OS_ServiceIsAppInstalled(char const*)` | 0x3220BC | 128 | parsial | forward JNI via NVThreadGetCurrentJNIEnv/s_event_globalThiz atau state global/file/APK yang hanya sub-jalur guard-nya terisolasi; fake-VM wave20 = parsial-bersyarat, bukan klaim |
| `OS_ServiceLocalNotification(int, char const*, char const*)` | 0x3225E4 | 124 | parsial | forward JNI via NVThreadGetCurrentJNIEnv/s_event_globalThiz atau state global/file/APK yang hanya sub-jalur guard-nya terisolasi; fake-VM wave20 = parsial-bersyarat, bukan klaim |
| `OS_ServiceLocalNotificationAskPermission()` | 0x322660 | 4 | langsung | lihat desain adapter draft |
| `OS_ServiceLocalNotificationCancel()` | 0x322664 | 36 | parsial | forward JNI via NVThreadGetCurrentJNIEnv/s_event_globalThiz atau state global/file/APK yang hanya sub-jalur guard-nya terisolasi; fake-VM wave20 = parsial-bersyarat, bukan klaim |
| `OS_ServiceOpenLink(char const*)` | 0x3221BC | 104 | parsial | forward JNI via NVThreadGetCurrentJNIEnv/s_event_globalThiz atau state global/file/APK yang hanya sub-jalur guard-nya terisolasi; fake-VM wave20 = parsial-bersyarat, bukan klaim |
| `OS_ServiceRateApp(char const*)` | 0x32228C | 180 | parsial | forward JNI via NVThreadGetCurrentJNIEnv/s_event_globalThiz atau state global/file/APK yang hanya sub-jalur guard-nya terisolasi; fake-VM wave20 = parsial-bersyarat, bukan klaim |
| `OS_ServiceShowAd()` | 0x3223F4 | 56 | parsial | forward JNI via NVThreadGetCurrentJNIEnv/s_event_globalThiz atau state global/file/APK yang hanya sub-jalur guard-nya terisolasi; fake-VM wave20 = parsial-bersyarat, bukan klaim |
| `OS_ServiceUpdateApp(char const*)` | 0x322340 | 180 | parsial | forward JNI via NVThreadGetCurrentJNIEnv/s_event_globalThiz atau state global/file/APK yang hanya sub-jalur guard-nya terisolasi; fake-VM wave20 = parsial-bersyarat, bukan klaim |
| `OS_SetFilePathOffset(char const*)` | 0x31B65C | 64 | parsial | forward JNI via NVThreadGetCurrentJNIEnv/s_event_globalThiz atau state global/file/APK yang hanya sub-jalur guard-nya terisolasi; fake-VM wave20 = parsial-bersyarat, bukan klaim |
| `OS_SystemCheckPause(int)` | 0x31FD8C | 124 | parsial | forward JNI via NVThreadGetCurrentJNIEnv/s_event_globalThiz atau state global/file/APK yang hanya sub-jalur guard-nya terisolasi; fake-VM wave20 = parsial-bersyarat, bukan klaim |
| `OS_SystemGetBuildinfo(int)` | 0x32147C | 208 | parsial | forward JNI via NVThreadGetCurrentJNIEnv/s_event_globalThiz atau state global/file/APK yang hanya sub-jalur guard-nya terisolasi; fake-VM wave20 = parsial-bersyarat, bukan klaim |
| `OS_SystemGetDeviceID()` | 0x3215F4 | 176 | parsial | forward JNI via NVThreadGetCurrentJNIEnv/s_event_globalThiz atau state global/file/APK yang hanya sub-jalur guard-nya terisolasi; fake-VM wave20 = parsial-bersyarat, bukan klaim |
| `OS_ThreadClose(void*)` | 0x321E6C | 40 | langsung | lihat desain adapter draft |
| `OS_ThreadIsRunning(void*)` | 0x321E44 | 20 | langsung | lihat desain adapter draft |
| `OS_ThreadLaunch(unsigned int (*)(void*), void*, unsigned int, char const*, int, OSThreadPriority)` | 0x321B78 | 468 | parsial | forward JNI via NVThreadGetCurrentJNIEnv/s_event_globalThiz atau state global/file/APK yang hanya sub-jalur guard-nya terisolasi; fake-VM wave20 = parsial-bersyarat, bukan klaim |
| `OS_ThreadMakeCurrent()` | 0x31E0EC | 120 | parsial | forward JNI via NVThreadGetCurrentJNIEnv/s_event_globalThiz atau state global/file/APK yang hanya sub-jalur guard-nya terisolasi; fake-VM wave20 = parsial-bersyarat, bukan klaim |
| `OS_ThreadUnmakeCurrent()` | 0x31E1CC | 112 | parsial | forward JNI via NVThreadGetCurrentJNIEnv/s_event_globalThiz atau state global/file/APK yang hanya sub-jalur guard-nya terisolasi; fake-VM wave20 = parsial-bersyarat, bukan klaim |
| `OS_ThreadWait(void*)` | 0x321E58 | 20 | langsung | lihat desain adapter draft |
| `OS_TimeAccurate()` | 0x31FA84 | 176 | parsial | forward JNI via NVThreadGetCurrentJNIEnv/s_event_globalThiz atau state global/file/APK yang hanya sub-jalur guard-nya terisolasi; fake-VM wave20 = parsial-bersyarat, bukan klaim |
| `OS_TimeMS()` | 0x321F68 | 192 | parsial | forward JNI via NVThreadGetCurrentJNIEnv/s_event_globalThiz atau state global/file/APK yang hanya sub-jalur guard-nya terisolasi; fake-VM wave20 = parsial-bersyarat, bukan klaim |
| `ProcessEvents(bool)` | 0x31E778 | 908 | tidak | trap/main-loop/event-loop asli: tidak terisolasi di harness fork-per-case |
| `UnlockStorage()` | 0x326DDC | 16 | parsial | forward JNI via NVThreadGetCurrentJNIEnv/s_event_globalThiz atau state global/file/APK yang hanya sub-jalur guard-nya terisolasi; fake-VM wave20 = parsial-bersyarat, bukan klaim |
| `WarBillingInit(_JNIEnv*)` | 0x333610 | 472 | langsung | lihat desain adapter draft |
| `WarBillingShutdown()` | 0x333904 | 4 | langsung | lihat desain adapter draft |
| `WarBilling_AddSku(char const*)` | 0x322E94 | 104 | parsial | forward JNI via NVThreadGetCurrentJNIEnv/s_event_globalThiz atau state global/file/APK yang hanya sub-jalur guard-nya terisolasi; fake-VM wave20 = parsial-bersyarat, bukan klaim |
| `WarBilling_InitBilling()` | 0x322EFC | 52 | parsial | forward JNI via NVThreadGetCurrentJNIEnv/s_event_globalThiz atau state global/file/APK yang hanya sub-jalur guard-nya terisolasi; fake-VM wave20 = parsial-bersyarat, bukan klaim |
| `WarBilling_LocalizedPrice(char const*)` | 0x323358 | 196 | parsial | forward JNI via NVThreadGetCurrentJNIEnv/s_event_globalThiz atau state global/file/APK yang hanya sub-jalur guard-nya terisolasi; fake-VM wave20 = parsial-bersyarat, bukan klaim |
| `WarBilling_RequestPurchase(char const*)` | 0x323190 | 132 | parsial | forward JNI via NVThreadGetCurrentJNIEnv/s_event_globalThiz atau state global/file/APK yang hanya sub-jalur guard-nya terisolasi; fake-VM wave20 = parsial-bersyarat, bukan klaim |
| `WarBilling_SetBillingKey(char const*)` | 0x322F98 | 104 | parsial | forward JNI via NVThreadGetCurrentJNIEnv/s_event_globalThiz atau state global/file/APK yang hanya sub-jalur guard-nya terisolasi; fake-VM wave20 = parsial-bersyarat, bukan klaim |
| `WarBilling_changeConnection(_JNIEnv*, _jobject*, unsigned char)` | 0x3338C4 | 64 | parsial | forward JNI via NVThreadGetCurrentJNIEnv/s_event_globalThiz atau state global/file/APK yang hanya sub-jalur guard-nya terisolasi; fake-VM wave20 = parsial-bersyarat, bukan klaim |
| `WarBilling_notifyChange(_JNIEnv*, _jobject*, _jstring*, int)` | 0x3337E8 | 220 | parsial | forward JNI via NVThreadGetCurrentJNIEnv/s_event_globalThiz atau state global/file/APK yang hanya sub-jalur guard-nya terisolasi; fake-VM wave20 = parsial-bersyarat, bukan klaim |
| `WarGamepadInit(_JNIEnv*)` | 0x332400 | 364 | langsung | lihat desain adapter draft |
| `WarGamepad_GetGamepadAxis(int, int)` | 0x31D698 | 64 | parsial | forward JNI via NVThreadGetCurrentJNIEnv/s_event_globalThiz atau state global/file/APK yang hanya sub-jalur guard-nya terisolasi; fake-VM wave20 = parsial-bersyarat, bukan klaim |
| `WarGamepad_GetGamepadButtons(int)` | 0x31CF4C | 56 | parsial | forward JNI via NVThreadGetCurrentJNIEnv/s_event_globalThiz atau state global/file/APK yang hanya sub-jalur guard-nya terisolasi; fake-VM wave20 = parsial-bersyarat, bukan klaim |
| `WarGamepad_GetGamepadTrack(int, int, int*, int*)` | 0x31D868 | 144 | parsial | forward JNI via NVThreadGetCurrentJNIEnv/s_event_globalThiz atau state global/file/APK yang hanya sub-jalur guard-nya terisolasi; fake-VM wave20 = parsial-bersyarat, bukan klaim |
| `WarGamepad_GetGamepadType(int)` | 0x31CF14 | 56 | parsial | forward JNI via NVThreadGetCurrentJNIEnv/s_event_globalThiz atau state global/file/APK yang hanya sub-jalur guard-nya terisolasi; fake-VM wave20 = parsial-bersyarat, bukan klaim |
| `WarGamepad_ProcessTouchpadAsPointer(_JNIEnv*, _jobject*, _jobject*, unsigned char)` | 0x33256C | 264 | parsial | forward JNI via NVThreadGetCurrentJNIEnv/s_event_globalThiz atau state global/file/APK yang hanya sub-jalur guard-nya terisolasi; fake-VM wave20 = parsial-bersyarat, bukan klaim |
| `WarHttpInit(_JNIEnv*)` | 0x334CFC | 340 | langsung | lihat desain adapter draft |
| `WarHttp_EnsureInitialized()` | 0x334E50 | 192 | parsial | forward JNI via NVThreadGetCurrentJNIEnv/s_event_globalThiz atau state global/file/APK yang hanya sub-jalur guard-nya terisolasi; fake-VM wave20 = parsial-bersyarat, bukan klaim |
| `WarKeyboardInit(_JNIEnv*)` | 0x31D930 | 160 | langsung | lihat desain adapter draft |
| `War_AddHttpGetLineFeeds(bool)` | 0x334F10 | 220 | parsial | forward JNI via NVThreadGetCurrentJNIEnv/s_event_globalThiz atau state global/file/APK yang hanya sub-jalur guard-nya terisolasi; fake-VM wave20 = parsial-bersyarat, bukan klaim |
| `War_HttpGet(char const*)` | 0x322844 | 432 | parsial | forward JNI via NVThreadGetCurrentJNIEnv/s_event_globalThiz atau state global/file/APK yang hanya sub-jalur guard-nya terisolasi; fake-VM wave20 = parsial-bersyarat, bukan klaim |
| `War_HttpGetData(char const*, char**)` | 0x3229F8 | 480 | parsial | forward JNI via NVThreadGetCurrentJNIEnv/s_event_globalThiz atau state global/file/APK yang hanya sub-jalur guard-nya terisolasi; fake-VM wave20 = parsial-bersyarat, bukan klaim |
| `War_HttpPost(char const*)` | 0x322690 | 432 | parsial | forward JNI via NVThreadGetCurrentJNIEnv/s_event_globalThiz atau state global/file/APK yang hanya sub-jalur guard-nya terisolasi; fake-VM wave20 = parsial-bersyarat, bukan klaim |
| `ZIPFile::FindFromStorage(char const*, ZIPFile**)` | 0x31FFAC | 244 | parsial | forward JNI via NVThreadGetCurrentJNIEnv/s_event_globalThiz atau state global/file/APK yang hanya sub-jalur guard-nya terisolasi; fake-VM wave20 = parsial-bersyarat, bukan klaim |
| `ZIPFile::Initialize(char const*)` | 0x32624C | 2020 | parsial | forward JNI via NVThreadGetCurrentJNIEnv/s_event_globalThiz atau state global/file/APK yang hanya sub-jalur guard-nya terisolasi; fake-VM wave20 = parsial-bersyarat, bukan klaim |
| `ZIPFile::Open(int, OSFileAccessType, unsigned int*)` | 0x326B64 | 184 | parsial | forward JNI via NVThreadGetCurrentJNIEnv/s_event_globalThiz atau state global/file/APK yang hanya sub-jalur guard-nya terisolasi; fake-VM wave20 = parsial-bersyarat, bukan klaim |
| `ZIPFile::OpenFromStorage(char const*, OSFileAccessType)` | 0x31BE44 | 180 | parsial | forward JNI via NVThreadGetCurrentJNIEnv/s_event_globalThiz atau state global/file/APK yang hanya sub-jalur guard-nya terisolasi; fake-VM wave20 = parsial-bersyarat, bukan klaim |
| `ZIPFile::ReadExisting(void*, int, void*, unsigned int)` | 0x326C1C | 92 | parsial | forward JNI via NVThreadGetCurrentJNIEnv/s_event_globalThiz atau state global/file/APK yang hanya sub-jalur guard-nya terisolasi; fake-VM wave20 = parsial-bersyarat, bukan klaim |
| `ZIPFile::~ZIPFile()` | 0x3261B8 | 148 | langsung | lihat desain adapter draft |
| `ZIP_AddStorage(ZIPFile*)` | 0x326DEC | 332 | parsial | forward JNI via NVThreadGetCurrentJNIEnv/s_event_globalThiz atau state global/file/APK yang hanya sub-jalur guard-nya terisolasi; fake-VM wave20 = parsial-bersyarat, bukan klaim |
| `initGraphics()` | 0x31E4AC | 204 | parsial | forward JNI via NVThreadGetCurrentJNIEnv/s_event_globalThiz atau state global/file/APK yang hanya sub-jalur guard-nya terisolasi; fake-VM wave20 = parsial-bersyarat, bukan klaim |

