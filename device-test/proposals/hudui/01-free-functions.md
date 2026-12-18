# HUD/UI kelompok 01 — free functions (class kosong): proposal adapter A/B

Sumber daftar: `ledger/functions-arm64.csv`, filter `subsystem='HUD/UI'`,
`status!='verified'`, `class=''` → **101 fungsi**, semuanya `reversed`.
Implementasi reversed dibaca di `source/game/HUD/{CloudSaves,MobileMenu,
MobileMenuImpl,MobileMenuMap,Telemetry}Free.cpp` (+ header-nya) dan
`source/game/Renderer/Effect2dFree.cpp` untuk 3 dtor. Pola adapter mengikuti
`device-test/native/framework.h`, `test_hud_core2.cpp`, `test_hud_fx.cpp`,
`test_hud_weapons.cpp`. Ini DRAFT proposal: belum dikompilasi, belum jalan di
perangkat, tidak ada status ledger yang berubah dari dokumen ini.

## Ringkasan

| Kelas | Arti | Jumlah |
|---|---|---:|
| **A — bisa A/B langsung** | Adapter bisa ditulis sekarang: input/seed deterministik, oracle teramati (return/buffer/global), tanpa render/network/file destruktif. Query platform bersama (shared) boleh, asal hasilnya teramati. | **29** |
| **P — parsial** | Hanya sebagian cabang yang bisa di-A/B (early-out/gated/fixture file/fake HID), atau oracle bergantung state eksternal yang belum terprobing. Cabang sisanya tetap tidak terverifikasi. | **52** |
| **X — tidak bisa** | Render/texture-DB/audio/network/thread/init platform/destruktif, atau tidak ada oracle teramati sama sekali. Tetap `reversed`, alasan dicatat. | **20** |
| Total | | **101** |

Per file asal: CloudSaves 10 (A2/P6/X2), MobileMenu 45 (A15/P19/X11),
MobileMenuImpl 20 (A3/P14/X3), MobileMenuMap 8 (A3/P4/X1), Telemetry 15
(A6/P9/X0), `__cxx_global_array_dtor` 3 TU (X3).

## Aturan main adapter (dari pola yang sudah ada)

1. **Oracle**: `c.pair(mangled, o, r)` lalu panggil original dan `rev_`
   dengan input identik; bandingkan return + side effect. Integer/bool/byte
   eksak (`expectEq`/`expectMem`); float pakai `expectF32`/`expectMem`
   (toleransi framework: `|a-b| <= 1e-5` atau `2e-5*max`, near-miss dicatat).
   Buffer integer jangan pakai toleransi float (bisa menutupi beda 1 lane) —
   pakai memcmp eksak ala `expectExact` di `test_hud_core2.cpp`.
2. **Global per-side** (didefinisikan di reversed → ada salinan `rev_`):
   seed identik lewat `pairData` sebelum tiap operasi, bandingkan sesudahnya.
   Contoh: `RsGlobal` (w di +8, h di +12; `seedScreen` di hud_core2),
   `TempSignIn`/`NextCheckTime`/`CloudSaveState`/`myCloudSaves`,
   tabel download + totalnya, `ProfileData`/`MenuCounts`/`DailyUse` dst,
   `CGenericGameStorage::ms_Slots/ms_SlotFileName/ms_SlotSaveDate`.
3. **Global shared** (tidak didefinisikan di reversed → `rev_` mengikat
   salinan original): pola snapshot — set sentinel → panggil original →
   snapshot hasil → set sentinel yang sama → panggil rev → bandingkan
   snapshot, lalu restore nilai awal. Berlaku untuk `maVertices` (plain,
   dipakai `SetVert`; beda dengan `_ZN9CSprite2d10maVerticesE` per-side di
   test_hud_weapons), `lastDevice`, `UseCloudSaves`, `AllowMissionReplay`,
   `gGameState`, `skipFrame`, `hasTouchScreen`. Integrator wajib probing
   dulu mana yang benar-benar shared vs per-side (`pairData` gagal = salah
   satu sisi tidak ada; jangan menebak).
4. **`gMobileMenu` asimetris**: original memakai objek plain `gMobileMenu`,
   reversed memakai objek mangled `_Z11gMobileMenu` (definisi
   `MobileMenu.cpp:237`). Seed orig lewat `origFn("gMobileMenu")`, rev lewat
   `revFn("_Z11gMobileMenu")` — persis catatan di `test_hud_core2.cpp`
   ("seed both"). Offset TERAMATI (`MobileMenu.h`): screenStack.dataPtr
   +0x28, pendingScreen +0x30, waypoint_blip +0x68, m_WantsToRestartGame
   +0x6C, WantsToLoad +0x6D, SelectedSlot +0x70, NEW_MAP_SCALE +0x78,
   MAP_OFFSET_X +0x7C, MAP_OFFSET_Y +0x80, MAP_AREA_X +0x84, MAP_AREA_Y
   +0x88, DisplayingMap +0x8C, pointerMode +0x8E, pointerCoords +0x90,
   pointerState +0xB0, pointerPress +0xC0. Pointer di dalam objek
   (screenStack/pendingScreen) di-mask saat membandingkan buffer.
5. **Static fungsi (`_ZL…`/`_ZZ…`)**: di reversed mereka global-binding
   ber-asm-label, jadi `rev_` bisa di-seed; di original mereka lokal dan
   mungkin tidak ada di dynsym. `loader.cpp` hanya fallback ke
   `base+alamat ledger` untuk fungsi ledger, bukan untuk data static.
   Jadi seed static sisi original (`lastUpdateCheck`, `firstTime`,
   `currentDownloadFile`, `fLastAnalogTime`, `bInputDialogActive`,
   `oldDisablePlayerControls`) harus di-probing `origFn(...)` dulu; kalau
   nullptr, turunkan kelasnya (P→hanya cabang yang tidak butuh seed itu)
   dan jangan paksa.
6. **Waktu**: `OS_TimeMS()`/`OS_TimeAccurate()`/`gettimeofday` shared dan
   bergerak di antara dua panggilan. Pakai margin besar (mis. press =
   now−100 vs now−1000 untuk ambang 200 ms) atau toleransi eksplisit
   (stamp hasil ±1000 ms karena `tv_usec` diabaikan, satuan detik×1000).
   Jangan bandingkan stamp waktu secara eksak.
7. **Kredit DT_TEST**: hanya daftarkan mangled yang benar-benar dipanggil di
   kedua sisi. Untuk kelas P, mendaftarkan fungsi berarti mengklaim
   `verified` padahal baru sebagian cabang — ikuti preseden adapter lama
   (early-out alpha-0/textureless tetap dikreditkan) hanya bila cabang yang
   diuji memang jalur representatif; kalau hanya no-op trivial, lebih jujur
   tidak mendaftarkan dan mencatat alasannya. Keputusan akhir di integrator.
8. **File fixture** (kelas P): hanya di direktori eksternal app test, backup
   + restore file yang sudah ada, jangan sentuh cache game
   (`/sdcard/GTASA` read-only per `device-test/README.md`). Urutan selalu:
   tulis fixture → panggil original → baca hasil → tulis ulang fixture
   identik → panggil rev → bandingkan. Mask field waktu di isi file.

Draft adapter untuk subset A yang paling jelas ada di
`01-free-functions.cpp` (sebelah file ini): geometri menu/map, konstanta,
`SetVert`, `IsCloudSlot`, `Menu_DontRetryMission`, `Menu_IsPlayingGame`,
`Menu_ClearSlots`, `Menu_PauseGame`, `AddMenuStat`/`ClearMenuStats`,
`InitProfileData`. Belum dikompilasi; integrator memindahkannya ke
`native/tests/` setelah cek duplikat DT_TEST dan probing simbol global.

---

## 1. `__cxx_global_array_dtor` ×3 — X (3)

| Fungsi | Kelas | Alasan + strategi |
|---|---|---|
| `__cxx_global_array_dtor` (TouchInterface.cpp, 0x2329C4) | X | Tiga TU memakai mangled yang sama persis; `dlsym` original hanya menemukan satu, jadi oracle per-TU tidak ada. Badan 4 byte (ret, array trivially-destructible). Bukti struktural saja; jangan daftarkan ke DT_TEST (nama duplikat juga merusak pemetaan ledger). |
| `__cxx_global_array_dtor` (WidgetListShop.cpp, 0x232C34) | X | Sama seperti di atas. |
| `__cxx_global_array_dtor` (Radar.cpp, 0x235F34) | X | Sama seperti di atas. (Reversed-nya berlabel `__cxx_global_array_dtor.RadarFree`/`.10.RadarFree` di `RadarFree.h`, bukan nama ledger.) |

## 2. CloudSaves (`CloudSavesFree.cpp`) — A2 / P6 / X2

State: `TempSignIn`, `NextCheckTime`, `CloudSaveState`, `myCloudSaves[2]`
(cloudMod 0xC1: IsModified +0, Path +1, Date +0x81), `cloudFilename[2]`,
`isWatching`, static `lastUpdateCheck`/`firstTime`. Callee eksternal shared:
`IsSCSignedIn`, `cloudGetBufferPtr/Len/Free`, `cloudModFind/Reset/AddWatch`,
`cloudStartDownload/Upload/CheckMod`, `scmainUpdate`, `OS_File*`,
`PcSaveHelper`. Semua query SC diasumsikan aman dipanggil di proses fresh
(libSCAnd ikut dibundle di APK test) — probing pertama wajib memastikan
tidak crash; kalau crash, A di bawah turun jadi P/X.

| Fungsi | Kelas | Kebutuhan state | Strategi adapter + toleransi |
|---|---|---|---|
| `IsSCCloudAvailable()` | A | `TempSignIn`, `NextCheckTime` per-side | Dua rezim: (a) cache: seed `NextCheckTime = OS_TimeMS()+60000`, `TempSignIn` ∈ {0,1} → return = cache, global tak berubah, eksak. (b) refresh: seed `NextCheckTime = 0` → kedua sisi memanggil `IsSCSignedIn` shared yang sama; `TempSignIn` hasil harus sama eksak, `NextCheckTime` hasil beda ≤ ±1000 ms (dua panggilan `OS_TimeMS`). |
| `IsSCCloudFree()` | A | — (query shared) | Panggil kedua sisi berurutan, bandingkan bool eksak. Oracle lemah (hanya cek `== nullptr` di atas callee shared) tapi itu seluruh badan fungsinya. |
| `SaveSCCloudGameToDisk(int,void*,int)` | P | `PcSaveHelper`, `OS_File*` | Hanya cabang `nBytes < 1` (0, −1, INT_MIN): no-op, pastikan tidak ada file tercipta/global berubah. Cabang tulis = file save asli slot+6, destruktif → X. Jangan kreditkan hanya dari no-op ini tanpa keputusan integrator. |
| `UpdateCloudSaves()` | P | static `lastUpdateCheck`, `CloudSaveState`, cache cloud | Cabang throttle: seed static (kalau ter-resolve) = now+60 dtk → no-op eksak. Cabang kick: `TempSignIn=1`, `NextCheckTime` jauh di depan, `CloudSaveState=9` → hasil bergantung `IsSCCloudFree()` shared; bila buffer null, state 9→1 di kedua sisi + `lastUpdateCheck` ±1000 ms. Bila static original tak ter-resolve, hanya cabang yang tercapai dari nilai awal proses yang bisa diuji. |
| `WriteCloudInfo()` | P | `myCloudSaves` per-side, `OS_File*` area user | Fixture file: seed `myCloudSaves` pola identik, panggil, baca `gtacloudsave.set` (0x182 byte) sesudah tiap sisi, bandingkan eksak, restore file lama. Butuh `OS_FileOpen(OSFDA_User)` berfungsi di app test — probing dulu. |
| `AddSCCloudWatch()` | P | static `firstTime`, `isWatching`, `myCloudSaves`, `ms_Slots[6/7]` | Cabang no-op: seed `firstTime=isWatching=1` (static original di-probing) → tidak ada perubahan. Cabang nyata: fixture `gtacloudsave.set` + seed `ms_Slots[6/7]` ∈ {0,1} → bandingkan `myCloudSaves` (slot terisi di-nol-kan) eksak; `cloudModAddWatch` shared tak teramati, hanya pastikan tidak crash dan `isWatching` jadi 1. |
| `NewSCCloudSaveAvailable(int)` | P | `CloudSaveState`, `myCloudSaves[slot].Date` | `cloudModFind` shared: di proses fresh hampir pasti null → return false, state tak berubah, untuk slot 0/1 (jangan slot di luar 0..1, indeks `cloudFilename[slot]` OOB). Cabang find-nonnull butuh state SC nyata → tidak bisa diisolasi. |
| `SaveGameToSCCloud(int,const char*,int)` | X | `cloudStartUpload` | Upload jaringan/SC, side effect tak teramati dan tak boleh dipicu dari test. |
| `OS_ApplicationPreinit()` | X | JNI (`AND_GetJNIFunc`/`SetJNEEnvFunc`), `hasTouchScreen`, mungkin `SetupDataDownload` | Init platform sekali jalan; memasang ulang callback JNI dari test berisiko dan oracle-nya hanya `hasTouchScreen`. Jangan panggil. |
| `SCCloudSaveStateUpdate()` | P | `CloudSaveState`, cache cloud | Hanya gerbang: (a) `TempSignIn=0` + cache segar → early return, state tak berubah untuk state 0..10. (b) tersedia + state ≥9 → idle (tapi `scmainUpdate()` shared tetap dipanggil — probing keamanan dulu). State 0..8 = download/tulis file/check-mod nyata → X. |

## 3. MobileMenu (`MobileMenuFree.cpp`) — A15 / P19 / X11

State: `RsGlobal`, `gMobileMenu` (asimetris, lihat aturan 4), `lastDevice`,
`UseCloudSaves`, `AllowMissionReplay`, `maVertices` plain (shared),
tabel `AmazonDownloadFilenames[12]` (entri 0x18: name ptr +0, size +8,
isDownloaded +0xC, percent +0x10) + `DownloadFileCount`,
`TotalDownloadSizeMB/PayloadMB/SizeDownloadedMB`, `needsAmazonDownload`,
`sizeDownloadedMB`, `CurrentDownloadingError`, static
`currentDownloadFile`/`fLastAnalogTime`/`bInputDialogActive`.
Callee shared: `OS_ServiceAppCommand(Value)`, `OS_File*`, `CHID::*`
(per-side, instance di `m_pInstance[4]` + `currentInstanceIndex`),
`LIB_KeyboardState`, `CFont::SetScale/GetHeight` (per-side `Details`),
`TextureDatabaseRuntime::*`, `RwTextureDestroy`, audio frontend.

### 3a. Download Amazon / platform

| Fungsi | Kelas | Kebutuhan state | Strategi |
|---|---|---|---|
| `SCSetCurrentLangauge(const char*)` | X | `OS_ServiceAppCommand("SetLocale")` | Side effect locale platform, void, tak ada oracle. |
| `NeedsAmazonDownload()` | A | Tabel+total per-side; query `IsAmazonBuild` shared | Seed `DownloadFileCount=12` (hindari `SetupDataDownload`), variasikan `TotalDownloadSizeMB` ∈ {0,>0} × `needsAmazonDownload` ∈ {0,1}; bandingkan bool eksak. Hasil akhir bergantung jawaban shared yang sama untuk kedua sisi. |
| `SetupDataDownload()` | A | Tabel+total per-side; query `IsDownloaded` shared ×12 | Seed flag `isDownloaded` campuran (termasuk stale-true untuk quirk "tidak pernah dibersihkan"), total sentinel; panggil kedua sisi; bandingkan `DownloadFileCount`, tiga total, `needsAmazonDownload`, dan flag per entri eksak. Pointer `name` di-mask (beda alamat per-side), `size` harus sama. |
| `AllowNagScreen()` | A | Query shared | Bandingkan bool eksak dua panggilan berurutan. |
| `IsFileDownloaded(int)` | P | `OS_FileOpen` area 0, tabel | Indeks 0..11: file OBB hampir pasti absen di app test → false di kedua sisi. Cabang ukuran-cocok butuh fixture OBB sebesar entri tabel di area data game (read-only) → tidak bisa. Jangan indeks negatif/≥12 (OOB tabel). |
| `GetDownloadFilename(int)` | A | `DownloadFileCount`, tabel | Seed count=12: indeks 0..11 bandingkan isi string (`strcmp`, bukan pointer), indeks 12/100 → nullptr dua sisi. Indeks negatif OOB (quirk) jangan diuji. Varian count=0 memicu `SetupDataDownload` — boleh sebagai kasus tambahan, bandingkan string + total. |
| `UseHiDetailPlayer()` | A | — | Konstanta false; panggil dua sisi, eksak. |
| `AddAmazonFiles(bool)` | P | Tabel+total, ZIP, texture DB | Hanya gerbang `NeedsAmazonDownload()==true` (seed total>0, needs=1, count=12; bergantung `IsAmazonBuild` shared true — kalau false di perangkat test, gerbang tak tercapai dan fungsi jatuh ke jalur ZIP/texture). Jalur nyata memuat 7 texture database → X. |
| `DownloadThread(void*)` | X | Thread, jaringan, `screenStack[0]+0x60` | Loop state download + sleep 5 dtk + tulis persen ke layar; tidak deterministik, tidak boleh dijalankan. |
| `StartDownload(int)` | X | Jaringan, busy-wait, launch thread | Memicu download nyata dan spin tanpa sleep. |
| `ProcessDataDownload()` | P | `CurrentDownloadingError`, static `currentDownloadFile`, tabel | Dua gerbang return-true: (a) `CurrentDownloadingError != 0` (query network shared dibuang), (b) `currentDownloadFile != -1` (static di-probing). Jalur finish/download/audio/texture → X. |

### 3b. Geometri, texture, pointer, HID

| Fungsi | Kelas | Kebutuhan state | Strategi |
|---|---|---|---|
| `MenuToScreen(const CVector2D&)` | A | `RsGlobal` per-side | Seed beberapa resolusi (640×480, 1920×1080, 800×480, h kecil), input tepi + acak (termasuk ±0, denormal; hindari NaN/Inf di RsGlobal karena bukan input fungsi). Bandingkan Vec2 `expectF32`. Ada di draft .cpp. |
| `ScreenToMenu(const CVector2D&)` | A | `RsGlobal` per-side | Sama; h=0 menghasilkan Inf/NaN — boleh diuji, `expectF32` menangani NaN==NaN, Inf eksak. Ada di draft .cpp. |
| `VectorInBox(CVector2D,CVector2D,CVector2D)` | A | — murni | Sapu tepi: di dalam/di batas/luar tiap sisi, min>max, NaN di pos/min/max (urutan cabang quirk: NaN lolos tiga cek pertama). Bool eksak. Ada di draft .cpp. |
| `GetTexture(const char*)` | X | Texture DB | Butuh database texture termuat; hasil null langsung di-deref (`refCount++` tanpa cek) → crash. |
| `DestroyTexture(RwTexture*&)` | P | `RwTextureDestroy` shared | Hanya `tex=nullptr` → tetap nullptr, no-op. Non-null butuh RwTexture asli dari texture DB; pointer palsu akan di-deref callee. |
| `PointerClicked()` | A | `gMobileMenu.pointerState/Press`, `lastDevice` shared | Seed `lastDevice=0` (restore sesudah), state ∈ {0,≠0}, press = now−100 (true) / now−1000 (false) dari `OS_TimeMS` shared dengan margin dari ambang 200. Bool eksak. |
| `PS3MenuActive()` | A | — | Konstanta false. Ada di draft .cpp. |
| `SelectPressed()` | P | `CHID` per-side | Seed `m_pInstance[*]=nullptr`, `currentInstanceIndex=0` → `Implements` false → return false dua sisi. Cabang true butuh fake instance HID (vtable + state mapping) — belum ada preseden fake-nya di adapter; itu pekerjaan lanjutan, bukan langsung. |
| `BackPressed()` | P | `gMobileMenu` pointer*, `RsGlobal`, `lastDevice`, keyboard shared, CHID | Cabang kotak pointer deterministik: `pointerMode=1`, state=0, koordinat di dalam kotak kanan-atas → true eksak untuk beberapa resolusi. Di luar kotak jatuh ke `LIB_KeyboardState(0)` shared yang tak terkontrol di app test (jawaban sama berurutan, tapi makna cabangnya tak terverifikasi) + CHID tanpa instance. |
| `UpPressed/DownPressed/LeftPressed/RightPressed()` (4) | P | CHID per-side, static `fLastAnalogTime` | Tanpa instance HID → false dua sisi. Cabang released/analog+gate 0,25 dtk butuh fake HID + seed static waktu; belum langsung. |
| `UpHeld/DownHeld/LeftHeld/RightHeld()` (4) | P | CHID per-side | Sama: hanya cabang tanpa-instance (false). |
| `ScrollUpHeld/ScrollDownHeld/ScrollLeftHeld/ScrollRightHeld()` (4) | P | CHID per-side | Sama: hanya cabang tanpa-instance (false). |
| `PlayNavSound/PlaySelectSound/PlayBackSound/PlayErrorSound()` (4) | X | Audio frontend, gerbang `NeedsAmazonDownload` | Event audio tak teramati (void, tak ada global yang berubah); cabang tersupresi pun hanya membuktikan tidak crash. Bukan bukti perilaku. |
| `GetTitleSafeFontTop()` | A | `RsGlobal`, `CFont::Details` per-side | Seed resolusi; return float `expectF32`; sekalian bandingkan `Details.ScaleX/ScaleY` hasil `SetScale` per-side (offset +4/+8 di `CFontDetails`). Tidak butuh texture font: `GetHeight(false)` murni dari `Details.ScaleY`. |
| `IsCloudSlot(int)` | A | `UseCloudSaves` shared | Pola snapshot shared: set 0/1 (restore sesudah), sapu slot −2..10; bool eksak (hanya 6/7 true saat aktif). Ada di draft .cpp. |

### 3c. Callback menu + vertex

| Fungsi | Kelas | Kebutuhan state | Strategi |
|---|---|---|---|
| `Menu_RetryMissionWrapped(void*)` | X | Render load screen + transisi game | `Menu_DrawLoadScreen` + `Menu_RetryMission` nyata. |
| `Menu_DontRetryMission(void*)` | A | `AllowMissionReplay` shared | Snapshot: set sentinel 6/−3 → panggil → harus 0; ulangi sisi rev; restore. Argumen nullptr dan pointer sembarang (diabaikan). Ada di draft .cpp. |
| `Menu_LoadFailedOK(void*)` | X | `MobileMenu::InitForSignedOut` | Menghapus screen stack, `Load()`, membuat main menu screen (texture/font/screen nyata). Tidak terisolasi. |
| `Menu_SaveFailedOK(void*)` | A | — | Badan kosong; panggil dua sisi dengan nullptr, pastikan sentinel global pilihan tidak berubah. Ada di draft .cpp. |
| `Menu_RateGame(void*)` | X | `OS_ServiceRateApp`, `CLocalisation::GermanGame` | Membuka store eksternal; side effect tak teramati. |
| `SetVert(int,float,float,float,float,const CRGBA&)` | A | `maVertices` plain shared (0x1C/vertex) | Snapshot shared: isi pola sentinel 8 vertex → panggil original indeks 0..7 → snapshot → isi ulang sentinel → panggil rev → bandingkan 8×0x1C eksak (float bit-exact karena hanya assignment; z=rhw=1). Indeks di luar 0..7 jangan (OOB buffer asli). Ada di draft .cpp. |
| `OnSelectKey(SelectScreen*,int)` | P | static `bInputDialogActive` | Oracle satu-satunya static itu. Rev bisa di-seed/dibaca; original `_ZL18bInputDialogActive` mungkin tak ter-resolve `dlsym`. Kalau probing berhasil → naik A (seed 0, panggil nullptr/0 dan pointer sembarang/−1, harus jadi 1). Kalau tidak, tidak ada oracle. |

## 4. MobileMenuImpl (`MobileMenuImplFree.cpp`) — A3 / P14 / X3

State: `FrontEndMenuManager` (+0x48 `m_PrefsLanguage` int8),
`MobileSettings::settings[37]` (entri 0x28, `value` +0x10), `AudioEngine`,
`TheCamera`, `gMobileMenu`, `AllowMissionReplay`, `gGameState`, `skipFrame`,
static `oldDisablePlayerControls`, `CPad` per-side (gate +0x110),
`CGenericGameStorage::ms_*`, `PcSaveHelper`, `TheText`, `g_fx`.

| Fungsi | Kelas | Kebutuhan state | Strategi |
|---|---|---|---|
| `SettingsBeforeStartingGame()` | P | Stats/cheat/HUD/camera/widget/audio | Gerbang aman: `waypoint_blip=0`, `m_pWidgets[162]=nullptr` dua sisi, seed `FavoriteRadioStationList` pola, `m_bHasPlayerCheated=1`, `gMobileMenu` sentinel. Teramati: list ter-nol, cheat 0, `m_WantsToRestartGame=1`. Tak teramati/berisiko: `AudioEngine.Reset`, fade kamera, `DeleteWidget(156)`, `CHID::RemoveQueuedText` — probing keamanan dulu; cabang waypoint≠0 (ClearBlip) menyusul bila radar state di-seed. |
| `SendLanguageToSC()` | X | `FrontEndMenuManager+0x48`, locale platform | Sama seperti `SCSetCurrentLangauge`: side effect tak teramati; cabang di luar 0..6 hanya no-op. |
| `Menu_ApplyLanguage()` | P | Settings bahasa, `m_PrefsLanguage`, `TheText`, font texture | Hanya cabang tak-berubah: seed `settings[MS_Language].value == m_PrefsLanguage` (beberapa nilai) → tidak ada perubahan teramati. Cabang berubah memuat ulang text + texture font (EFIGS/Russian/Japanese) → X. |
| `Menu_ApplyAudioSettings()` | P | Settings volume/autotune, `AudioEngine`→`AEAudioHardware`/`AERadioTrackManager` | Seed nilai settings tepi (negatif, >127 untuk truncasi int8); oracle hanya bila field scaling factor hardware/radio bisa di-resolve per-side dan dibandingkan float eksak/toleransi. Tanpa itu tak ada oracle → jangan kreditkan. |
| `Menu_SaveSettings()` | P | `CFileMgr`, `gta_sa.set`, settings, `g_fx`, mouse/vehicle flag | Fixture direktori dokumen app test: seed semua sumber, panggil, baca file hasil tiap sisi, bandingkan byte eksak (versi 8 + accel float + 3 byte flag + fxQuality + blob settings), restore. Cabang file-gagal hanya membuktikan `SetDir("")` tak crash. |
| `Menu_LoadSettings()` | P | Sama + `Menu_ApplyAudio/Language` | Fixture `gta_sa.set` buatan: versi <8 (abaikan isi), versi ≥8 lengkap (bandingkan global hasil: accel, inverted, flag mouse dipaksa 0, fxQuality, settings), file absen. Hati-hati quirk lokal `fxQuality` tak terinisialisasi bila read pendek — jangan buat fixture terpotong di titik itu (hasil tak deterministik). Cabang ≥8 juga memicu apply audio/language: seed bahasa sama agar font tak disentuh. |
| `CachePlayerControls()` | P | `CPad::GetPad(0)` per-side, static `oldDisablePlayerControls` | Oracle hanya static; naik A bila `_ZL24oldDisablePlayerControls` original ter-resolve (seed gate pad +0x110 pola, bandingkan static). Kalau tidak, tak teramati. |
| `RestorePlayerControls()` | P | Sama | Kebalikannya: seed static kedua sisi (original di-probing), gate pad sentinel → harus jadi nilai cache. Tanpa seed original, nilai awalnya tak diketahui. |
| `Menu_SwitchOnFromGame()` | X | Render frame RW + pad | `DoRWStuffStartOfFrame/EndOfFrame` butuh render state nyata. |
| `Menu_DrawLoadScreen(bool,int)` | X | `CLoadingScreen::DoPCScreenChange`, `skipFrame` | Menggambar loading screen (texture/font/render); `skipFrame=1` saja bukan bukti cukup untuk memanggilnya. |
| `Menu_RetryMission()` | P | `AllowMissionReplay`, `missionCleanUp`, slot 9, `gGameState`, `gMobileMenu` | Hanya cabang slot-invalid: pastikan tidak ada save slot 9 di fixture (atau `CheckDataNotCorrupt` gagal) → `AllowMissionReplay` jadi 6, `SelectedSlot/WantsToLoad` tak berubah; `missionCleanUp.Process()` tetap jalan — probing keamanan. Cabang valid = transisi load game → X. |
| `Menu_LoadSlot(int)` | P | Sama | Cabang invalid: slot tanpa save (dan slot tepi yang aman menurut `GenerateGameFilename`) → return false, global tak berubah. Cabang valid → X. |
| `ProcessShaderCache()` | P | `CFileMgr`, `settings[MS_Visuals]`, `emu_ShaderListCompile` | Hanya file absen → return tanpa efek, untuk visuals 0 dan ≠0 (dua nama file). File ada = kompilasi shader GL → X. |
| `Menu_NewGame()` | P | Sama seperti `SettingsBeforeStartingGame` | Gerbang yang sama persis + teramati `AllowMissionReplay` 6→0. Kelas mengikuti probing Settings. |
| `Menu_PauseGame(bool)` | A | `CTimer::m_UserPause` per-side | Seed berlawanan, panggil true/false bergantian, bandingkan byte eksak dua sisi. Ada di draft .cpp. |
| `Menu_Resume()` | P | Slot 9, `gMobileMenu` | Hanya cabang slot-invalid → no-op total (bandingkan `SelectedSlot/WantsToLoad` sentinel). Valid → Settings + load, X. |
| `Menu_IsPlayingGame(bool)` | A | `gGameState` (shared/per-side di-probing) | Sapu nilai {0,8,9,10,UINT_MAX} × argumen {false,true} (argumen diabaikan); bool eksak. Pola snapshot bila shared. Ada di draft .cpp. |
| `Menu_DeleteSlot(int)` | P | `PcSaveHelper.DeleteSlot`, file save | Hanya slot yang filenya absen di fixture → return hasil hapus-gagal yang sama dua sisi, tanpa file terhapus. Slot berisi = destruktif → X. Perhatikan cabang cloud slot 6/7 memanggil `GetRockstarID`/`IsCloudSlot`; pakai slot non-cloud untuk fixture absen. |
| `Menu_ClearSlots()` | A | `ms_SlotFileName[9][260]`, `ms_SlotSaveDate[9][70]`, `ms_Slots[9]` per-side | Seed pola penuh, panggil, bandingkan: hanya elemen [0] tiap nama/tanggal jadi 0, sisa pola utuh, semua `ms_Slots[i]=1`. Eksak. Ada di draft .cpp. |
| `Menu_PopulateSaves(bool)` | P | File save 9 slot, `TheText`, `CMessages` | Fixture direktori kosong + `TheText` ter-seed (preseden `ctext_seeded` di hud_core2): hasil = ClearSlots + nama slot terisi string corrupt `FEC_SLC` terformat nomor; bandingkan `ms_*` eksak. Tanpa seed text, `TheText.Get` berisiko. Fixture save valid per slot (header 0x1AC, versi, nama GXT) mungkin tapi pekerjaan fixture besar — tahap dua. |

## 5. MobileMenuMap (`MobileMenuMapFree.cpp`) — A3 / P4 / X1

State: `RsGlobal`, `gMobileMenu` map float (+0x78..0x8C), `mapScroll`,
`lastDevice`, radar transform state (`vec2DRadarOrigin`, `m_radarRange`,
trace/blip), `m_pWidgets[150]`, static lokal `Menu_MapUpdate`
(`fTime`, `fStationaryTime`, `nPressedX/Y`, `bZoomStarted`,
`fPrevDistance`, …), `HideAllFrontEndMapBlips`, `bPlayerIsOffTheMap`.

| Fungsi | Kelas | Kebutuhan state | Strategi |
|---|---|---|---|
| `IsWideScreen()` | A | `RsGlobal` per-side | Sapu rasio di sekitar 1,8 (termasuk tepat 1,8 → false), h=0 (Inf/NaN), w/h negatif. Bool eksak. Ada di draft .cpp. |
| `UpdateMapArea(bool)` | P | CHID input type, `LIB_PointerGetCoordinates` shared, radar transform per-side, `gMobileMenu.MAP_AREA_*` | Seed radar origin/range (preseden `radar_transforms`), resolusi; `bForceTouch=true` memaksa jalur pointer shared — koordinat di app test diasumsikan diam (0,0) di antara dua panggilan, bandingkan `MAP_AREA_X/Y` toleransi float. Jalur input-type-1 (tengah layar) butuh fake HID. Pointer yang bergerak = flaky, catat sebagai risiko. |
| `CalculateMapLimits(float*,float*,float*,float*)` | A | `gMobileMenu` offset/scale, `RsGlobal` | Seed offset/scale tepi (0, negatif, besar) × wide/non-wide; bandingkan 4 output `expectF32`. Ada di draft .cpp. |
| `ProcessMapTeleport(bool,float)` | A | — | Stub false; sapu argumen termasuk NaN/Inf. Ada di draft .cpp. |
| `PlaceRedMarker(bool)` | P | `waypoint_blip`, `MAP_AREA_*`, blip radar, audio, flag script | Cabang tertekan: seed `HideAllFrontEndMapBlips`/`bPlayerIsOffTheMap` (shared/per-side di-probing) =1 → no-op; dan `bClicked=false` tanpa instance HID → no-op. Cabang clear (`waypoint_blip≠0`, klik) teramati di `waypoint_blip→0` + trace, cabang place membuat coord blip (id hasil dibandingkan sebagai pola trace, bukan nilai mentah bila alokasi beda) — keduanya memicu event audio tak teramati; naik kelas hanya setelah probing audio aman. |
| `Menu_MapInitPause()` | P | Map limit/offset, `SetMapCentreToPlayerCoords`, `Menu_MapUpdate(0)` | Teramati: clamp offset dari limit. Tetapi ia selalu lanjut ke centre-to-player (butuh player ped; jalur tanpa player di proses fresh harus di-probing) dan satu frame MapUpdate. Hanya layak bila frame idle MapUpdate terbukti aman (lihat bawah). |
| `Menu_MapUpdate(float)` | P | Semua state map + pointer/HID/pinch/wheel + static waktu | Hanya frame idle: seed resolusi, scale dalam [300,1100], offset/area wajar, radar state, tanpa instance HID, widget 150 nullptr; dt ∈ {0, 0,016}. Teramati: `mapScroll += dt` (toleransi), `DisplayingMap` kembali false, offset/area berubah hanya lewat clamp yang deterministik. Tap/pinch/zoom/pan butuh fake pointer/HID/widget — tahap lanjutan. Static `fTime` dari `OS_TimeAccurate` membuat `fElapsedTime` beda antar sisi; frame idle tidak boleh bergantung padanya. Risiko loop clamp `while` bila area di luar batas — seed area di tengah. |
| `Menu_MapRender()` | X | Render/font/texture/GL/zona/legend | Menggambar peta penuh: `CSprite2d::DrawRect`, section map, gang overlay, blips, `CFont::PrintString`, render state GL. Tidak ada oracle terisolasi. |

## 6. Telemetry (`TelemetryFree.cpp`) — A6 / P9 / X0

State per-side: `firstStartTime`, `ProfileData[406]` (entri 0x10: type +0,
id +4, index +8, lastValue/lastValuef +0xC), `baseID`, `statValue[65536]`,
`statValueLength`, `DailyUse[30]`, `TimeInBackground[30]`,
`currentDayindex`, `DelayBetweenSends`, `OneTimeSend`, `lastUpdateTime`,
`lastUpdateProfilestatsTime`, `DelayBetweenProfilestats`, `MenuCounts[27]`,
`isDirty`, `telemFileName`, `teleheader`. Callee: `IsProfileStatsBusy`
(shared, C linkage), `ProfileStatsSend` (shared), `Telemetry::SendTelemetry`,
`CStats::*` per-side, `MobileSettings::settings`, `OS_File*`,
`CFileMgr::ReadBytes`.

| Fungsi | Kelas | Kebutuhan state | Strategi |
|---|---|---|---|
| `InitProfileData()` | A | `ProfileData`, `baseID`, `firstStartTime` | Seed pola penuh 406 entri + `baseID` ∈ {1, 1000, −5}, `firstStartTime≠0` → bandingkan 406×0x10 eksak (termasuk quirk: 145..182 hanya id=−1, 364..405 utuh, index tak ditulis). Varian `firstStartTime=0`: hasil stamp beda ≤1000 ms, sisanya eksak. Ada di draft .cpp. |
| `DoProfileStats()` | P | `ProfileData`, `MenuCounts`, settings, `CStats` state, `CTimer`, `IsProfileStatsBusy`/`ProfileStatsSend` shared | Cabang tanpa-emit: seed `lastValue/lastValuef` = nilai kini semua entri aktif (stats/settings/menu di-seed dulu) → `statValueLength=0`, tidak ada send, bandingkan `ProfileData`+length eksak. Cabang emit memanggil `ProfileStatsSend` shared (kirim telemetri) → jangan picu; isi `statValue` hasil emit karena itu tak terverifikasi di sini. Bila `IsProfileStatsBusy` shared true di proses fresh, hanya early-return yang teruji — probing menentukan. |
| `updateUsage(bool)` | P | static `lastTime`, `DailyUse/TimeInBackground/currentDayindex`, gerbang kirim | Panggilan pertama (static 0) hanya men-stamp. Berikutnya segera: indeks hari dari waktu nyata sama untuk dua sisi, tambahan menit 0; seed `lastUpdateProfilestatsTime`/`lastUpdateTime` = now agar `CheckProfileAndSend` tidak mengirim. Bandingkan array+index eksak. Static original tak bisa di-reset antar sisi — urutan panggilan harus dirancang (orig dulu mengubah static original saja; static rev terpisah, jadi simetris bila keduanya mulai 0 di proses fork yang sama… catat: fork per case, bukan per sisi, jadi riwayat panggilan dalam case harus identik untuk dua sisi). |
| `UpdateTelemetry()` | P | Gerbang waktu, `IsProfileStatsBusy` shared | Cabang tertahan: seed kedua last-update = now, delay besar → no-op eksak. Cabang profile-stats tanpa-emit seperti `DoProfileStats` + stamp ±1000 ms. Cabang send → X (kirim nyata). |
| `EnterGameFromSC()` | A | `lastUpdateTime` per-side, `IsSCSignedIn` shared | Seed sentinel ≠0 dua sisi, panggil berurutan; hasil harus sama (0 bila signed-in, sentinel bila tidak) eksak. |
| `AddMenuStat(MenuStat,int)` | A | `MenuCounts`, `isDirty` | Stat 0..26, count tepi termasuk overflow wrap (seed dekat INT_MAX), `isDirty` 0→1; bandingkan array+flag eksak. Di luar 0..26 OOB, jangan. Ada di draft .cpp. |
| `ClearMenuStats()` | A | `MenuCounts` | Pola → semua nol eksak; `isDirty` tidak disentuh (seed dan pastikan utuh). Ada di draft .cpp. |
| `SaveMenuStats(void*)` | P | Handle file `OS_File*`, `MenuCounts` | Fixture file temp di direktori app: seed counts pola → sesudah panggilan counts nol (quirk memset sebelum tulis) dan isi file = int32 27 + 27 nol, eksak, untuk dua sisi bergantian dengan file di-truncate. Butuh cara membuka handle OS yang valid dari adapter — probing `OS_FileOpen` area user. |
| `LoadMenuStats(void*)` | P | Handle file, `MenuCounts` | Fixture: count ∈ {0,1,27} + data pola → bandingkan counts eksak (sisa di-nol-kan dulu). Count >27 overflow quirk — jangan diuji. |
| `LoadMenuValues(void*)` | A | — | Badan kosong; panggil nullptr dua sisi. Ada di draft .cpp. |
| `LoadOtherData(void*)` | A | — | Badan kosong; panggil nullptr dua sisi. Ada di draft .cpp. |
| `SaveUsage(void*)` | P | Handle file, usage global | Fixture file: seed `firstStartTime/currentDayindex/DailyUse/TimeInBackground` pola → isi file 6+8+8+4+120+120 byte; mask 8 byte `nowMs` (atau toleransi ±1000 ms), sisanya eksak. |
| `LoadUsage(void*)` | P | Handle file, `CFileMgr::ReadBytes` | Fixture hasil format SaveUsage (termasuk quirk baca 28+28 byte): seed global sentinel → bandingkan hasil eksak; header 6 byte tak dicek, variasikan. Pastikan handle yang diterima `ReadBytes` sama jenisnya dengan `OS_FileRead`. |
| `SaveTelemetry()` | P | `telemFileName` di area user, semua state telemetri | Fixture+restore `gtasatelem.set`: seed state, panggil, baca file (header 10 + lastUpdateTime + menu stats nol + usage), mask waktu, `isDirty` harus 0 sesudah sukses. Ulangi sisi rev dari seed identik. |
| `LoadTelemetry()` | P | Sama | Fixture tiga header: `telemv001` lengkap (bandingkan global hasil eksak), `telemetry` lama (hanya MenuCounts), header asing (return tanpa menutup file — kebocoran handle, uji sekali saja dan jangan ulangi dalam loop). Restore file asli sesudahnya. |

## Urutan pengerjaan yang disarankan

1. **Batch A murni** (draft .cpp): geometri/konstanta/map-limit/telemetry
   array/clear-slots/pause — tanpa probing eksternal.
2. **Batch A probing global**: `PointerClicked`, `GetTitleSafeFontTop`,
   `NeedsAmazonDownload`/`SetupDataDownload`/`AllowNagScreen`,
   `GetDownloadFilename`, cloud query (`IsSCCloudAvailable/Free`,
   `EnterGameFromSC`) — probing keamanan callee shared + shared-vs-per-side
   lebih dulu dalam satu case eksplorasi, baru kreditkan.
3. **Batch P gerbang**: HID tanpa-instance (13 fungsi), gerbang download/
   cloud/map/telemetry tertahan, cabang invalid slot. Putuskan kebijakan
   kredit DT_TEST untuk cabang-sebagian sebelum batch ini.
4. **Batch P fixture file**: telemetry save/load, cloud info, settings
   save/load, populate-saves kosong. Butuh helper fixture+restore bersama.
5. **Lanjutan (di luar proposal ini)**: fake HID instance membuka cabang
   true untuk 13 fungsi HID + `BackPressed` penuh + pan/zoom map; fake
   widget pinch untuk `Menu_MapUpdate`.
6. **X tetap `reversed`** dengan alasan di tabel ini: 3 dtor, render
   (`Menu_MapRender`, `Menu_DrawLoadScreen`, `Menu_SwitchOnFromGame`,
   `Menu_RetryMissionWrapped`, `Menu_LoadFailedOK`), texture
   (`GetTexture`), audio tanpa oracle (4× Play*Sound), jaringan/thread/
   upload/download (4), locale/store/init platform (4).
