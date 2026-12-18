# Proposal adapter A/B — library2 slice 03: war_media

Status: DRAFT proposal (respawn slice yang dulu error 429).
Draft kode: `03-war-media.cpp`.

## Cakupan (TERAMATI)

`source_file_dwarf` = `war_media.cpp`, `status != verified`:
**48 fungsi** (chunk L46 total 50; `SaveGameToCloud` +
`NewCloudSaveAvailable` sudah verified). Nol yang sudah diklaim
`DT_TEST` existing. Source: `source/library/war_media/L46WarMedia.*`.

| Kelas | Jumlah |
|---|---:|
| langsung | 6 |
| parsial | 42 |
| tidak | 0 |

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

## Fakta yang menentukan klasifikasi (TERAMATI dari L46WarMedia.h/.cpp)

1. `AND_MovieInit(JNIEnv*)` env eksplisit: FindClass WarMedia +
   46 GetMethodID berurutan tetap. Capture nama/sig/urutan kedua
   sisi = badan fungsi — langsung.
2. Stub murni (`LoadGameFromCloud` nullptr, `IsCloudAvailable`
   false, `OS_SendStatEventFlush` bare ret) + `AND_GetJNI/
   AND_GetJNIFunc` tanpa JVM (env nullptr kedua sisi) — langsung.
3. 42 sisanya forward JNI: env diambil sendiri, methodID dari
   cache MovieInit, objek `s_event_globalThiz`. Dengan fake-VM
   wave20 marshaling-nya teramati (termasuk quirk TERAMATI:
   VibratePhone lewat s_ConvertToBitmap, FileRename membuang int,
   MovieClear/DisplayText membuang bool, PlayMovie 4-arg membuang
   bool pertama), tapi perilaku Java-nya tidak — parsial, sama
   seperti perlakuan integrator wave20 atas fake-VM nv.
   Sub-jalur parsial lain: `AND_GetAndroidBuildinfo` di luar
   rentang -> "UNKNOWN" tanpa Java; `AND/OS_GetAppId` jalur cache
   `staticAppId` bila global ter-seed; `NativeNotifyNetworkChange`
   guard `AND_AppInitialized=false`; `LoadAllGamesFromCloud`
   tail-call NVThreadGetCurrentJNIEnv hasil dibuang.
4. Tidak ada kelas tidak: dengan fake-VM semua forward aman
   dipanggil; yang kurang hanya kekuatan buktinya.

## Tabel klasifikasi (48)

| Fungsi | Alamat | Ukuran | Kelas | Alasan |
|---|---|---:|---|---|
| `AND_CreateBitmap(char*, int)` | 0x3334C0 | 168 | parsial | forward JNI: env diambil sendiri via NVThreadGetCurrentJNIEnv + methodID cache + s_event_globalThiz; fake-VM (pola wave20, dropped parsial-bersyarat) hanya membuktikan marshaling, bukan perilaku Java |
| `AND_CreateTextBox(int, int, int, int, int)` | 0x333458 | 104 | parsial | forward JNI: env diambil sendiri via NVThreadGetCurrentJNIEnv + methodID cache + s_event_globalThiz; fake-VM (pola wave20, dropped parsial-bersyarat) hanya membuktikan marshaling, bukan perilaku Java |
| `AND_DeviceIsTV()` | 0x3219C0 | 52 | parsial | forward JNI: env diambil sendiri via NVThreadGetCurrentJNIEnv + methodID cache + s_event_globalThiz; fake-VM (pola wave20, dropped parsial-bersyarat) hanya membuktikan marshaling, bukan perilaku Java |
| `AND_DeviceLocale()` | 0x31E080 | 40 | parsial | forward JNI: env diambil sendiri via NVThreadGetCurrentJNIEnv + methodID cache + s_event_globalThiz; fake-VM (pola wave20, dropped parsial-bersyarat) hanya membuktikan marshaling, bukan perilaku Java |
| `AND_DeviceType()` | 0x31F944 | 40 | parsial | forward JNI: env diambil sendiri via NVThreadGetCurrentJNIEnv + methodID cache + s_event_globalThiz; fake-VM (pola wave20, dropped parsial-bersyarat) hanya membuktikan marshaling, bukan perilaku Java |
| `AND_FileDelete(char const*)` | 0x31C600 | 128 | parsial | forward JNI: env diambil sendiri via NVThreadGetCurrentJNIEnv + methodID cache + s_event_globalThiz; fake-VM (pola wave20, dropped parsial-bersyarat) hanya membuktikan marshaling, bukan perilaku Java |
| `AND_FileGetArchiveName(OSFileArchive)` | 0x31B6A0 | 264 | parsial | forward JNI: env diambil sendiri via NVThreadGetCurrentJNIEnv + methodID cache + s_event_globalThiz; fake-VM (pola wave20, dropped parsial-bersyarat) hanya membuktikan marshaling, bukan perilaku Java |
| `AND_FileRename(char const*, char const*, int)` | 0x31C9C4 | 180 | parsial | forward JNI: env diambil sendiri via NVThreadGetCurrentJNIEnv + methodID cache + s_event_globalThiz; fake-VM (pola wave20, dropped parsial-bersyarat) hanya membuktikan marshaling, bukan perilaku Java |
| `AND_GetAndroidBuildinfo(int)` | 0x321754 | 208 | parsial | forward JNI: env diambil sendiri via NVThreadGetCurrentJNIEnv + methodID cache + s_event_globalThiz; fake-VM (pola wave20, dropped parsial-bersyarat) hanya membuktikan marshaling, bukan perilaku Java |
| `AND_GetAppId()` | 0x3218D8 | 180 | parsial | forward JNI: env diambil sendiri via NVThreadGetCurrentJNIEnv + methodID cache + s_event_globalThiz; fake-VM (pola wave20, dropped parsial-bersyarat) hanya membuktikan marshaling, bukan perilaku Java |
| `AND_GetDeviceID()` | 0x3216A4 | 176 | parsial | forward JNI: env diambil sendiri via NVThreadGetCurrentJNIEnv + methodID cache + s_event_globalThiz; fake-VM (pola wave20, dropped parsial-bersyarat) hanya membuktikan marshaling, bukan perilaku Java |
| `AND_GetDeviceInfo(int)` | 0x3215BC | 56 | parsial | forward JNI: env diambil sendiri via NVThreadGetCurrentJNIEnv + methodID cache + s_event_globalThiz; fake-VM (pola wave20, dropped parsial-bersyarat) hanya membuktikan marshaling, bukan perilaku Java |
| `AND_GetJNI()` | 0x332684 | 4 | langsung | lihat desain adapter draft |
| `AND_GetJNIFunc()` | 0x332678 | 12 | langsung | lihat desain adapter draft |
| `AND_GetSpecialBuildType()` | 0x332F5C | 40 | parsial | forward JNI: env diambil sendiri via NVThreadGetCurrentJNIEnv + methodID cache + s_event_globalThiz; fake-VM (pola wave20, dropped parsial-bersyarat) hanya membuktikan marshaling, bukan perilaku Java |
| `AND_IsAppInstalled(char const*)` | 0x32213C | 128 | parsial | forward JNI: env diambil sendiri via NVThreadGetCurrentJNIEnv + methodID cache + s_event_globalThiz; fake-VM (pola wave20, dropped parsial-bersyarat) hanya membuktikan marshaling, bukan perilaku Java |
| `AND_IsMoviePlaying()` | 0x32060C | 40 | parsial | forward JNI: env diambil sendiri via NVThreadGetCurrentJNIEnv + methodID cache + s_event_globalThiz; fake-VM (pola wave20, dropped parsial-bersyarat) hanya membuktikan marshaling, bukan perilaku Java |
| `AND_MovieClearText(bool)` | 0x32075C | 40 | parsial | forward JNI: env diambil sendiri via NVThreadGetCurrentJNIEnv + methodID cache + s_event_globalThiz; fake-VM (pola wave20, dropped parsial-bersyarat) hanya membuktikan marshaling, bukan perilaku Java |
| `AND_MovieDisplayText(bool)` | 0x3207AC | 40 | parsial | forward JNI: env diambil sendiri via NVThreadGetCurrentJNIEnv + methodID cache + s_event_globalThiz; fake-VM (pola wave20, dropped parsial-bersyarat) hanya membuktikan marshaling, bukan perilaku Java |
| `AND_MovieInit(_JNIEnv*)` | 0x332694 | 2248 | langsung | lihat desain adapter draft |
| `AND_MovieIsSkippable(bool)` | 0x320548 | 56 | parsial | forward JNI: env diambil sendiri via NVThreadGetCurrentJNIEnv + methodID cache + s_event_globalThiz; fake-VM (pola wave20, dropped parsial-bersyarat) hanya membuktikan marshaling, bukan perilaku Java |
| `AND_MoviePlayInWindow(char const*, int, int, int, int, bool, bool, int, int, float)` | 0x320408 | 264 | parsial | forward JNI: env diambil sendiri via NVThreadGetCurrentJNIEnv + methodID cache + s_event_globalThiz; fake-VM (pola wave20, dropped parsial-bersyarat) hanya membuktikan marshaling, bukan perilaku Java |
| `AND_MovieSetText(char const*, bool, bool)` | 0x3206B4 | 128 | parsial | forward JNI: env diambil sendiri via NVThreadGetCurrentJNIEnv + methodID cache + s_event_globalThiz; fake-VM (pola wave20, dropped parsial-bersyarat) hanya membuktikan marshaling, bukan perilaku Java |
| `AND_MovieTextScale(int)` | 0x32080C | 56 | parsial | forward JNI: env diambil sendiri via NVThreadGetCurrentJNIEnv + methodID cache + s_event_globalThiz; fake-VM (pola wave20, dropped parsial-bersyarat) hanya membuktikan marshaling, bukan perilaku Java |
| `AND_OpenLink(char const*)` | 0x322224 | 104 | parsial | forward JNI: env diambil sendiri via NVThreadGetCurrentJNIEnv + methodID cache + s_event_globalThiz; fake-VM (pola wave20, dropped parsial-bersyarat) hanya membuktikan marshaling, bukan perilaku Java |
| `AND_PlayMovie(char const*, bool, bool, float)` | 0x32018C | 180 | parsial | forward JNI: env diambil sendiri via NVThreadGetCurrentJNIEnv + methodID cache + s_event_globalThiz; fake-VM (pola wave20, dropped parsial-bersyarat) hanya membuktikan marshaling, bukan perilaku Java |
| `AND_PlayMovie(char const*, bool, bool, int, int, float)` | 0x3200A0 | 236 | parsial | forward JNI: env diambil sendiri via NVThreadGetCurrentJNIEnv + methodID cache + s_event_globalThiz; fake-VM (pola wave20, dropped parsial-bersyarat) hanya membuktikan marshaling, bukan perilaku Java |
| `AND_ScreenSetWakeLock(bool)` | 0x31FD54 | 56 | parsial | forward JNI: env diambil sendiri via NVThreadGetCurrentJNIEnv + methodID cache + s_event_globalThiz; fake-VM (pola wave20, dropped parsial-bersyarat) hanya membuktikan marshaling, bukan perilaku Java |
| `AND_StopMovie()` | 0x3205A8 | 40 | parsial | forward JNI: env diambil sendiri via NVThreadGetCurrentJNIEnv + methodID cache + s_event_globalThiz; fake-VM (pola wave20, dropped parsial-bersyarat) hanya membuktikan marshaling, bukan perilaku Java |
| `AND_VibratePhone(int)` | 0x333568 | 56 | parsial | forward JNI: env diambil sendiri via NVThreadGetCurrentJNIEnv + methodID cache + s_event_globalThiz; fake-VM (pola wave20, dropped parsial-bersyarat) hanya membuktikan marshaling, bukan perilaku Java |
| `AND_VibratePhoneEffect(int)` | 0x3335A0 | 56 | parsial | forward JNI: env diambil sendiri via NVThreadGetCurrentJNIEnv + methodID cache + s_event_globalThiz; fake-VM (pola wave20, dropped parsial-bersyarat) hanya membuktikan marshaling, bukan perilaku Java |
| `IsCloudAvailable()` | 0x333410 | 8 | langsung | lihat desain adapter draft |
| `Java_com_wardrumstudios_utils_WarMedia_NativeNotifyNetworkChange` | 0x3335D8 | 56 | parsial | forward JNI: env diambil sendiri via NVThreadGetCurrentJNIEnv + methodID cache + s_event_globalThiz; fake-VM (pola wave20, dropped parsial-bersyarat) hanya membuktikan marshaling, bukan perilaku Java |
| `LoadAllGamesFromCloud()` | 0x333400 | 4 | parsial | forward JNI: env diambil sendiri via NVThreadGetCurrentJNIEnv + methodID cache + s_event_globalThiz; fake-VM (pola wave20, dropped parsial-bersyarat) hanya membuktikan marshaling, bukan perilaku Java |
| `LoadGameFromCloud(unsigned int, int*)` | 0x333404 | 8 | langsung | lihat desain adapter draft |
| `OS_MovieKeepAspectRatio(bool)` | 0x333420 | 56 | parsial | forward JNI: env diambil sendiri via NVThreadGetCurrentJNIEnv + methodID cache + s_event_globalThiz; fake-VM (pola wave20, dropped parsial-bersyarat) hanya membuktikan marshaling, bukan perilaku Java |
| `OS_ScreenGetInches()` | 0x3333D8 | 40 | parsial | forward JNI: env diambil sendiri via NVThreadGetCurrentJNIEnv + methodID cache + s_event_globalThiz; fake-VM (pola wave20, dropped parsial-bersyarat) hanya membuktikan marshaling, bukan perilaku Java |
| `OS_SendStatEvent(char const*, bool)` | 0x332F84 | 120 | parsial | forward JNI: env diambil sendiri via NVThreadGetCurrentJNIEnv + methodID cache + s_event_globalThiz; fake-VM (pola wave20, dropped parsial-bersyarat) hanya membuktikan marshaling, bukan perilaku Java |
| `OS_SendStatEventFlush()` | 0x33314C | 4 | langsung | lihat desain adapter draft |
| `OS_SendStatEventValue(char const*, char const*, char const*, bool)` | 0x333064 | 232 | parsial | forward JNI: env diambil sendiri via NVThreadGetCurrentJNIEnv + methodID cache + s_event_globalThiz; fake-VM (pola wave20, dropped parsial-bersyarat) hanya membuktikan marshaling, bukan perilaku Java |
| `OS_SendTimedStatEventEnd(char const*)` | 0x332FFC | 104 | parsial | forward JNI: env diambil sendiri via NVThreadGetCurrentJNIEnv + methodID cache + s_event_globalThiz; fake-VM (pola wave20, dropped parsial-bersyarat) hanya membuktikan marshaling, bukan perilaku Java |
| `OS_ServiceAppCommand(char const*, char const*)` | 0x333150 | 180 | parsial | forward JNI: env diambil sendiri via NVThreadGetCurrentJNIEnv + methodID cache + s_event_globalThiz; fake-VM (pola wave20, dropped parsial-bersyarat) hanya membuktikan marshaling, bukan perilaku Java |
| `OS_ServiceAppCommandInt(char const*, int)` | 0x3332B4 | 136 | parsial | forward JNI: env diambil sendiri via NVThreadGetCurrentJNIEnv + methodID cache + s_event_globalThiz; fake-VM (pola wave20, dropped parsial-bersyarat) hanya membuktikan marshaling, bukan perilaku Java |
| `OS_ServiceAppCommandValue(char const*, char const*)` | 0x333204 | 176 | parsial | forward JNI: env diambil sendiri via NVThreadGetCurrentJNIEnv + methodID cache + s_event_globalThiz; fake-VM (pola wave20, dropped parsial-bersyarat) hanya membuktikan marshaling, bukan perilaku Java |
| `OS_ServiceIsNetworkAvailable()` | 0x31FA50 | 52 | parsial | forward JNI: env diambil sendiri via NVThreadGetCurrentJNIEnv + methodID cache + s_event_globalThiz; fake-VM (pola wave20, dropped parsial-bersyarat) hanya membuktikan marshaling, bukan perilaku Java |
| `OS_ServiceIsWifiAvailable()` | 0x31FA1C | 52 | parsial | forward JNI: env diambil sendiri via NVThreadGetCurrentJNIEnv + methodID cache + s_event_globalThiz; fake-VM (pola wave20, dropped parsial-bersyarat) hanya membuktikan marshaling, bukan perilaku Java |
| `OS_SystemGetAppId()` | 0x321824 | 180 | parsial | forward JNI: env diambil sendiri via NVThreadGetCurrentJNIEnv + methodID cache + s_event_globalThiz; fake-VM (pola wave20, dropped parsial-bersyarat) hanya membuktikan marshaling, bukan perilaku Java |
| `OS_SystemMemoryStats(int*, int*, int*)` | 0x33333C | 156 | parsial | forward JNI: env diambil sendiri via NVThreadGetCurrentJNIEnv + methodID cache + s_event_globalThiz; fake-VM (pola wave20, dropped parsial-bersyarat) hanya membuktikan marshaling, bukan perilaku Java |

