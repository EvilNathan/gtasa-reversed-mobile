# Proposal adapter A/B — library2 slice 02: game service + billing

Status: DRAFT proposal (belum diintegrasikan, belum dijalankan di perangkat).
Kelompok 2/10, slice library2. Hanya file di `device-test/proposals/library2/`.

## Cakupan (TERAMATI dari ledger)

`ledger/functions-arm64.csv`, `scope=library`, `status!=verified`,
`source_file_dwarf` mengandung salah satu dari `ANDGameService.cpp`,
`war_game_service.cpp`, `ANDBilling.cpp`: **99 fungsi**, semua `reversed`.

| DWARF | n | langsung | parsial | tidak |
|---|---:|---:|---:|---:|
| ANDGameService.cpp | 43 | 13 | 8 | 22 |
| war_game_service.cpp | 42 | 1 | 11 | 30 |
| ANDBilling.cpp | 14 | 6 | 7 | 1 |
| **Total** | **99** | **20** | **26** | **53** |

Sumber reversed terkait: `source/library/game_service/L01GameService.{h,cpp}`
(ANDGameService), `L02WarGameService.{h,cpp}` (war_game_service),
`source/library/os_android/L40AndMainService.{h,cpp}` (ANDBilling).
Di luar slice (sudah teruji di `test_lib2.cpp` oswrapper_screenshot/gameservice):
`LIB_GameServiceTrySilentSignIn`, `LIB_ScreenshotIsDone()`/`(bool)`.

## Definisi kelas

- **langsung** — bisa A/B di harness sekarang (fork-per-case, tanpa JNIEnv
  Java/Play Games/billing): efek teramati via return value, getter murni,
  atau global dynsym yang bisa di-seed/dibaca kedua sisi.
- **parsial** — hanya sub-jalur yang teruji (guard/early-return/miss-path),
  atau butuh fake-JNIEnv vtable (env sebagai parameter), atau state
  tersimpan di global lokal orig yang tak teramati. Bukti tak lengkap;
  jangan naikkan ke `verified` hanya dari ini tanpa keputusan integrator.
- **tidak** — semua jalur bermakna menyeberang JNI ke objek Java
  WarGameService / `s_event_globalThiz` (Play Games, billing, multiplayer
  room) atau dispatch event ke handler game. Tanpa sisi Java: crash
  (preseden r8 `oswrapper_gameservice`/`oswrapper_archive` di test_lib2.cpp)
  atau tak teramati. Bila sisi Java ada, beberapa destruktif/berakun
  (purchase, submit skor, hapus snapshot, cloud save) — jangan dipanggil
  di harness A/B.

## Fakta harness yang menentukan klasifikasi (TERAMATI)

1. Tanpa `NVThreadInit(JavaVM)`, `NVThreadGetCurrentJNIEnv()` mengembalikan
   `nullptr` (L30NvMisc.cpp:29-42); semua forward JNI yang mengambil env
   sendiri deref nullptr -> crash kedua sisi. Crash tercatat per-case
   (fork), bukan pass.
2. Global seed terbaca/tertulis kedua sisi: orig dynsym ada untuk `items`,
   `numItems`, `billingMutex`, `gameServiceMutex`, `achievements`,
   `achievementCount`, `queries`, `priceBuffer`, `s_warGameService`
   (llvm-nm -D libGTASA.so build lokal ab39a4ce; alamat cocok header
   L01/L02/L40). Preseden seed global orig: test_events/test_animation
   via `c.origFn("<data symbol>")`.
3. Global pending `s_isSignedIn`, `s_loadedData`, `s_snapshotCount` dll
   adalah lokal orig (`_ZL`, bukan dynsym) — tak bisa di-seed/dibaca orig;
   sisi rev terbaca (`rev_s_loadedData` dst di libdtrev). Asimetris ini
   alasan utama kelas parsial kelompok notify/On*.
   Opsi integrator (BELUM TERBUKTI, tak dipakai draft): base orig via
   `dladdr` + offset header (mis. s_loadedData 0x8B4FC0) — mengikat adapter
   ke build ab39a4ce, padahal AGENTS.md mengunci hash 12527bfd.
4. `s_warGameService`, `s_warGameService_class/ctor`, `s_showSignInUI` dst
   TIDAK terdefinisi di reversed lib: undefined di libdtrev (llvm-nm -D),
   jadi kode rev mengikat global ORIG yang sama lewat DT_NEEDED libGTASA.
   Konsekuensi: seed `s_warGameService` memengaruhi kedua sisi sekaligus
   (dipakai parsial EnsureInitialized), dan isolasi orig/rev untuk state
   Java-bridge tidak ada. Jangan seed methodID/objek palsu tanpa audit.
5. `OS_ApplicationEvent` rev terdefinisi (Osw.cpp) jadi dispatch rev masuk
   handler game rev; orig masuk handler game orig. Tak ada capture event
   di framework — efek dispatch (LIB_GameServiceUpdate, AND_BillingUpdate
   jalur event) tak teramati dan berpotensi menyentuh state game.
6. File-local billing `appUsesBilling`/`appDenied`/`appControlledUpdates`
   (anon namespace L40) bukan dynsym orig; rev-nya ter-globalize
   (`rev__ZN12_GLOBAL__N_1...`). Status billing 0/2 dan jalur event
   karenanya parsial.

## Draft adapter

`02-game-service-billing.cpp` di folder ini: 7 case langsung
(init/mutex, achievement cache, leaderboard queue, conflict handler,
billing cache, billing shutdown+stub kosong) + 1 case guard parsial
TANPA simbol terdaftar di DT_TEST (preseden oswrapper_archive: jangan
klaim verified). Integrasi = pindah ke `device-test/native/tests/`,
regenerasi cases.inc via build_apk.sh, jalankan filter grup `library2`.
Belum dikompilasi/dijalankan oleh penulis proposal ini.

Urutan & kepemilikan memori yang wajib dijaga integrator:

- `AND_GameServiceInit` + `AND_BillingInit` dulu sebelum fungsi ber-lock;
  keduanya menimpa pointer mutex lama (leak) bila dipanggil ulang.
- `AND_GameServiceShutdown` menghancurkan **billingMutex** (quirk) dan
  tak men-null pointer apa pun: taruh di akhir case, jangan sentuh
  billing sesudahnya (UAF), jangan panggil dua kali.
- Seed `items` harus `malloc` (BillingShutdown `free`), `id` menunjuk
  `OS_BillingPurchaseID{const char*}` yang hidup selama case.
- Cache achievement hanya di-seed lewat `AND_OnAchievementsLoaded`
  (deep-copy); jangan tulis `achievements` manual kecuali meniru layout
  ANDAchievementItem 0x18 + kepemilikan `delete[] id`.
- `AND_OnAchievementsLoaded` count negatif / id nullptr = crash;
  `LIB_LeaderboardQueryFinished` membocorkan antrean lama (quirk) —
  adapter jangan `free` copy hasil selain scores/names/struct copy.
- Buffer `AND_OnStateLoaded`/`AND_OnSnapshotSelected` diambil alih
  (delete[] saat pending berikutnya/Update): seed hanya `new unsigned char[]`,
  jangan stack/malloc. Di draft ini keduanya tidak dipanggil (parsial).
- Handler konflik null = crash kedua sisi; pasang handler dulu.
- Jangan panggil fungsi kelas tidak "untuk lihat crash-nya": crash
  kedua sisi bukan bukti kesetaraan dan menelan slot case.

## Risiko / BELUM TERBUKTI

- Fake-JNIEnv untuk notify* (parsial): offset slot vtable standar jni.h
  diasumsikan sama di orig (INFERENSI dari L02 header TERAMATI disasm);
  `CallVoidMethod` variadic + `s_warGameService` bersama (poin 4) membuat
  notifyStateConflict paling berisiko. Buktikan satu notify dulu
  (notifyAchievementsLoaded) sebelum mengklaim pola ini.
- `AND_OnAchievementsLoaded` flag pending, `AND_GameServiceGetAchievement`
  tanpa-lock, dan quirk count-saat-cache-null tak teramati di draft —
  `verified` untuk fungsi ini berarti perilaku cache-nya, bukan flag-nya.
- Alamat global di header = build ab39a4ce; harness memuat lib dari
  GTASA_LIB_DIR. Bila lib diganti build terkunci AGENTS (12527bfd),
  dynsym seed harus dicek ulang sebelum run.
- Billing/Play Games asli (harga, purchase, sign-in, skor, snapshot,
  multiplayer) tetap tak terverifikasi oleh proposal ini; itu butuh
  akun+Java side di luar harness A/B terisolasi.

## Klasifikasi per fungsi

### ANDGameService.cpp

| Alamat | Fungsi | Kelas | Alasan |
|---|---|---|---|
| 0x31F9C0 | `AND_GameServiceInit()` | langsung | mutex rekursif + handler=null; gameServiceMutex dynsym, cek lock rekursif |
| 0x31FCA8 | `AND_GameServiceShutdown()` | langsung | seed cache+billingMutex; cek cache bersih, billingMutex dangling tak di-null (quirk), urutan di akhir case |
| 0x32344C | `AND_ClearAchievementData(bool)` | langsung | seed via OnAchievementsLoaded; verifikasi getter; lock true/false |
| 0x32351C | `AND_OnSignInChange(bool)` | parsial | tulis s_isSignedIn+pending lokal orig (bukan dynsym); teramati hanya via Update->event, yang crash JNI |
| 0x323564 | `AND_OnSignInFailed()` | parsial | sama: flag lokal orig tak teramati |
| 0x3235A4 | `LIB_GameServiceUpdate()` | tidak | lazy-create objek Java WarGameService (env=nullptr crash) + dispatch OS_ApplicationEvent ke handler game orig tak teramati/berisiko |
| 0x323860 | `LIB_GameServiceShowSignInUI()` | tidak | tail JNI Play Games sign-in UI |
| 0x323984 | `LIB_GameServiceSignOut()` | tidak | JNI sign-out dulu (crash), clear-cache native tak tercapai |
| 0x323AC0 | `LIB_GameServiceExists()` | tidak | tail JNI; preseden r8 oswrapper_gameservice crash tanpa JNIEnv |
| 0x323BEC | `LIB_GameServiceConnectionStatus()` | tidak | tail JNI status koneksi Play Games |
| 0x323D18 | `AND_GameServiceGetAchievement(char const*)` | langsung | seed cache; banding field entri/nullptr (tanpa-lock tak teramati single-thread) |
| 0x323D88 | `LIB_GameServiceShowAchievementList()` | tidak | tail JNI UI achievement |
| 0x323EAC | `LIB_GameServiceUnlockAchievement(char const*)` | parsial | cache-miss/null: lock+return tanpa JNI teruji; cache-hit -> JNI unlock tidak |
| 0x3240A4 | `LIB_GameServiceIsAchievementUnlocked(char const*)` | langsung | seed cache; murni |
| 0x324150 | `LIB_GameServiceIncrementAchievement(char const*, int)` | parsial | miss/null no-op teruji; hit -> JNI increment+refresh, clamp steps tak tercapai |
| 0x324378 | `LIB_GameServiceRefreshData(bool)` | tidak | tail JNI refresh data Play Games |
| 0x324380 | `LIB_GameServiceGetAchievementCurrentSteps(char const*)` | langsung | seed cache; -1 bila tak ada |
| 0x324424 | `LIB_GameServiceGetAchievementTotalSteps(char const*)` | langsung | seed cache; -1 bila tak ada |
| 0x3244C8 | `AND_OnAchievementsLoaded(int, char const**, bool*, int*, int*)` | langsung | deep-copy cache terverifikasi via getter/GetAchievement, replace+count 0; flag pending lokal tak teramati (catatan) |
| 0x32476C | `LIB_GameServiceShowLeaderboards()` | tidak | tail JNI UI leaderboard |
| 0x324890 | `LIB_GameServiceShowLeaderboard(char const*)` | tidak | tail JNI UI leaderboard |
| 0x3249F4 | `LIB_GameServiceSubmitScore(char const*, long long)` | tidak | tail JNI submit skor Play Games (efek jaringan/akun) |
| 0x324B60 | `LIB_GameServiceSaveToCloud(unsigned char const*, unsigned long)` | tidak | tail JNI cloud save (trunkasi size tak teramati tanpa Java) |
| 0x324CF4 | `LIB_GameServiceLoadFromCloud()` | tidak | tail JNI cloud load |
| 0x324E18 | `LIB_GameServiceSetConflictHandler(void (*)(unsigned char*, int, unsigned char*, int, unsigned char**, int*))` | langsung | berpasangan OnStateConflict: callback adapter merekam argumen |
| 0x324E24 | `AND_OnStateConflict(unsigned char*, int, unsigned char*, int, unsigned char**, int*)` | langsung | handler terpasang dipanggil; banding argumen+output resolved (handler null=crash, jangan) |
| 0x324E30 | `AND_OnStateLoaded(LIB_CloudLoadResultStatus, unsigned char*, int)` | parsial | status!=0 early-return + simpan s_loadedData lokal orig tak teramati (rev terbaca, asimetris) |
| 0x324EC0 | `AND_ResolveConflict(unsigned char*, int, unsigned char*, int)` | langsung | kosong (bare ret) |
| 0x324EC4 | `LIB_GameServiceSaveSnapshot(char const*, char const*, unsigned char const*, int, int)` | tidak | tail JNI snapshot Play Games |
| 0x3250BC | `LIB_GameServiceShowSnapshotList()` | tidak | tail JNI UI snapshot |
| 0x3251E0 | `LIB_GameServiceLoadSnapshot()` | tidak | tail JNI load snapshot |
| 0x325304 | `LIB_GameServiceLoadSnapshotCount()` | tidak | tail JNI hitung snapshot |
| 0x325428 | `LIB_GameServiceDeleteSnapshot(char const*)` | tidak | tail JNI hapus snapshot (destruktif bila Java ada) |
| 0x32557C | `LIB_GameServiceDeleteAllSnapshots()` | tidak | tail JNI hapus semua snapshot (destruktif) |
| 0x3256A0 | `AND_OnSnapshotLoading()` | parsial | set flag pending lokal orig tanpa lock; tak teramati |
| 0x3256B0 | `AND_OnSnapshotSelected(unsigned char*, int)` | parsial | simpan s_snapshotData lokal orig tak teramati (rev terbaca) |
| 0x32575C | `AND_OnSnapshotCountLoaded(int)` | parsial | simpan s_snapshotCount lokal orig; teramati hanya via Update |
| 0x325798 | `AND_OnLeaderboardQuery(int, int, float*, char const**)` | langsung | push antrean; terverifikasi via LeaderboardQueryFinished + queries dynsym (capacity/count) |
| 0x325924 | `LIB_GameServiceCancelLeaderboardQuery(int)` | tidak | tail JNI batal query |
| 0x325A5C | `LIB_GameServiceSubmitLeaderboardQuery(char const*, int, int, int, bool, bool)` | tidak | tail JNI query leaderboard jaringan |
| 0x325C18 | `LIB_LeaderboardQueryFinished(int, LeaderboardQuerySt*&)` | langsung | hit/miss/count<1, deep-copy, queryId copy=0 (quirk), removal antrean |
| 0x325DD4 | `LIB_ScreenshotSetData(void const*, int)` | tidak | tail JNI save screenshot |
| 0x325F78 | `LIB_GameServiceGetPlayerName()` | tidak | tail JNI nama pemain Play Games |

### war_game_service.cpp

| Alamat | Fungsi | Kelas | Alasan |
|---|---|---|---|
| 0x3237A0 | `WarGameService_EnsureInitialized()` | parsial | early-return bila s_warGameService non-null (seed dynsym; rev mengikat global orig yg sama) teruji; jalur NewObject JNI tidak |
| 0x323864 | `WarGameService_ShowSignInUI()` | tidak | EnsureInitialized+CallVoidMethod Java; env=nullptr crash |
| 0x32399C | `WarGameService_SignOut()` | tidak | JNI sign-out Play Games |
| 0x323AC4 | `WarGameService_GameServiceExists()` | tidak | JNI boolean; quirk ==1 tak teramati tanpa Java |
| 0x323BF0 | `WarGameService_GetConnectionStatus()` | tidak | JNI boolean status koneksi |
| 0x323D8C | `WarGameService_ShowAchievementList()` | tidak | JNI UI achievement |
| 0x323F44 | `WarGameService_UnlockAchievement(char const*)` | tidak | JNI unlock (NewStringUTF+CallVoidMethod) |
| 0x324210 | `WarGameService_IncrementAchievement(char const*, int)` | tidak | JNI increment achievement |
| 0x324638 | `WarGameService_RefreshData(bool)` | tidak | JNI refresh |
| 0x324770 | `WarGameService_ShowLeaderboards()` | tidak | JNI UI leaderboard |
| 0x324894 | `WarGameService_ShowLeaderboard(char const*)` | tidak | JNI UI leaderboard |
| 0x3249F8 | `WarGameService_SubmitScore(char const*, long long)` | tidak | JNI submit skor |
| 0x324B64 | `WarGameService_SaveToCloud(unsigned char const*, int)` | tidak | JNI cloud save byte-array |
| 0x324CF8 | `WarGameService_LoadFromCloud()` | tidak | JNI cloud load |
| 0x324EC8 | `WarGameService_SaveSnapshot(char const*, char const*, unsigned char const*, int, int)` | tidak | JNI snapshot (playedTime sign-extend tak teramati) |
| 0x3250C0 | `WarGameService_ShowSnapshotList()` | tidak | JNI UI snapshot |
| 0x3251E4 | `WarGameService_LoadSnapshot()` | tidak | JNI load snapshot |
| 0x325308 | `WarGameService_LoadSnapshotCount()` | tidak | JNI hitung snapshot |
| 0x32542C | `WarGameService_DeleteSnapshot(char const*)` | tidak | JNI hapus snapshot |
| 0x325580 | `WarGameService_DeleteAllSnapshots()` | tidak | JNI hapus semua snapshot |
| 0x325928 | `WarGameService_CancelLeaderboardQuery(int)` | tidak | JNI batal query |
| 0x325A68 | `WarGameService_SubmitLeaderboardQuery(char const*, int, int, int, bool, bool)` | tidak | JNI query leaderboard |
| 0x325DD8 | `WarGameService_SaveScreenshot(unsigned char const*, int)` | tidak | JNI save screenshot byte-array |
| 0x325F7C | `WarGameService_GetPlayerName()` | tidak | JNI nama pemain; cabang "default" butuh Java return null |
| 0x333908 | `WarGameServiceInit(_JNIEnv*)` | langsung | kosong (bare ret); env nullptr aman |
| 0x33390C | `AND_StartInvitedGame(bool)` | tidak | JNI multiplayer Play Games (room/invite) |
| 0x333A40 | `AND_StartQuickGame()` | tidak | JNI multiplayer quick game |
| 0x333B60 | `AND_SetPopupView()` | tidak | JNI popup view Play Games |
| 0x333C80 | `AND_LeaveRoom()` | tidak | JNI keluar room multiplayer |
| 0x333DA0 | `AND_UpdateMuliplayer()` | tidak | JNI update multiplayer |
| 0x333EC0 | `AND_InvitePLayers()` | tidak | JNI invite pemain |
| 0x333FE0 | `AND_SendData(char const*, unsigned char const*, unsigned int, bool)` | tidak | JNI kirim data room multiplayer |
| 0x3341B8 | `WarGameService_notifySignInChange(_JNIEnv*, _jobject*, unsigned char)` | parsial | env diabaikan (nullptr aman, quirk ==1); flag lokal orig tak teramati |
| 0x334204 | `WarGameService_notifySignInFailed(_JNIEnv*, _jobject*)` | parsial | env diabaikan; flag lokal orig tak teramati |
| 0x334244 | `WarGameService_notifyAchievementsLoaded(_JNIEnv*, _jobject*, _jobjectArray*, _jbooleanArray*, _jintArray*, _jintArray*)` | parsial | env parameter: fake-JNIEnv vtable mungkin, efek cache teramati via getter; marshalling teruji, semantik Java tidak |
| 0x3344DC | `WarGameService_notifyStateConflict(_JNIEnv*, _jobject*, int, _jstring*, _jbyteArray*, _jbyteArray*)` | parsial | fake-JNIEnv + handler callback teramati; CallVoidMethod resolveState ke s_warGameService bersama orig/rev berisiko |
| 0x33468C | `WarGameService_notifyStateLoaded(_JNIEnv*, _jobject*, int, int, _jbyteArray*)` | parsial | fake-JNIEnv; s_loadedData lokal orig tak teramati |
| 0x3347C8 | `Java_com_wardrumstudios_utils_WarGameSerice_notifyConflict(_JNIEnv*, _jobject*, _jbyteArray*, _jbyteArray*)` | parsial | fake-JNIEnv; efek hanya salin+leak/no-op, teramati via counter fake |
| 0x3348CC | `WarGameService_notifySnapshotLoading(_JNIEnv*, _jobject*)` | parsial | env diabaikan, tanpa mutex; flag lokal orig tak teramati |
| 0x3348DC | `WarGameService_notifySnapshotSelected(_JNIEnv*, _jobject*, _jbyteArray*)` | parsial | fake-JNIEnv; s_snapshotData lokal orig tak teramati |
| 0x334A18 | `WarGameService_notifySnapshotCountLoaded(_JNIEnv*, _jobject*, int)` | parsial | fake-JNIEnv utk ExceptionCheck; s_snapshotCount lokal orig tak teramati |
| 0x334AB4 | `WarGameService_notifyLeaderboardQuery(_JNIEnv*, _jobject*, int, _jfloatArray*, _jobjectArray*)` | parsial | fake-JNIEnv; antrean teramati via LeaderboardQueryFinished; quirk float tak di-release + cek ganda via counter fake |

### ANDBilling.cpp

| Alamat | Fungsi | Kelas | Alasan |
|---|---|---|---|
| 0x31F96C | `AND_BillingInit()` | langsung | buat recursive mutex, publish billingMutex (dynsym); cek non-null + lock rekursif |
| 0x31FB34 | `AND_BillingUpdate(bool)` | parsial | guard appControlledUpdates/appUsesBilling file-local orig (bukan dynsym) tak bisa di-seed; jalur event -> OS_ApplicationEvent orig tak teramati. Hanya guard-path |
| 0x31FC40 | `AND_BillingShutdown()` | langsung | seed items/numItems/billingMutex (dynsym), cek free+null+numItems=0 |
| 0x322BD8 | `AND_BillingGetItem(char const*)` | langsung | pencarian murni atas items seed; banding indeks+field |
| 0x322C4C | `AND_ConnectionChange(bool)` | parsial | tulis appDenied file-local orig; teramati hanya via ConnectionStatus bila appUsesBilling=true (tak bisa di-seed) |
| 0x322C90 | `AND_SkuChange(char const*, int)` | langsung | seed items; hasEvent/eventType teramati di struct milik adapter; sku tak dikenal=no-op |
| 0x322D44 | `OS_BillingUpdate()` | parsial | tail AND_BillingUpdate(true); batas sama |
| 0x322D4C | `OS_BillingSubmitPurchaseIDs(OS_BillingPurchaseID*, int)` | parsial | separuh native (malloc+init items, appUsesBilling=true) lalu JNI addSku/initBilling via s_event_globalThiz -> crash tanpa env. Butuh fake-JNIEnv |
| 0x322F30 | `OS_BillingSetKey(char const*)` | tidak | forward JNI murni setBillingKey; tanpa state native |
| 0x323000 | `OS_BillingRestorePurchases()` | langsung | kosong (bare ret); preseden TrySilentSignIn |
| 0x323004 | `OS_BillingPurchaseRequest(char const*)` | parsial | guard false teruji (sudah purchased / !appUsesBilling default); jalur requestPurchase JNI+billing Play tidak |
| 0x323108 | `OS_BillingIsPurchased(char const*)` | langsung | seed items; murni |
| 0x323214 | `OS_BillingPurchasePrice(char const*)` | parsial | guard nullptr teruji (default !appUsesBilling); harga localizedPrice JNI+strcpy priceBuffer tidak |
| 0x32341C | `OS_BillingConnectionStatus()` | parsial | default !appUsesBilling -> 1 teruji; nilai 0/2 butuh seed appUsesBilling/appDenied lokal orig |

## Ringkasan keputusan untuk integrator

1. Integrasikan draft cpp apa adanya dulu (20 fungsi langsung dalam
   7 case + guard tanpa klaim); itu bukti A/B terkuat slice ini.
2. Parsial 26: putuskan per fungsi apakah bukti guard/fake-JNIEnv cukup
   untuk `verified` atau tetap `reversed` dengan alasan tercatat
   (README device-test: untested tetap reversed + alasan).
3. Tidak 53: jangan daftarkan simbolnya di DT_TEST mana pun; tetap
   `reversed`, alasan = JNI Play Games/billing/multiplayer tanpa sisi
   Java di harness terisolasi.
