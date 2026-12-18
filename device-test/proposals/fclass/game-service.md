# Klasifikasi fclass — game service

Scope TERAMATI: `ledger/functions-arm64.csv` HEAD 81d6fd2, bucket DWARF war_game_service/ANDGameService, `status != verified`: **71 fungsi**. Audit AUDIT-SISA.md (HEAD b3406e8) mencatat bucket F grup ini **47 (teks audit; kolom F tabel audit tertulis 0, sisa baris tak terjumlah 47)**; sesudah audit, slice library2/02-game-service-billing (langsung-nya sudah verified wave17) mengklasifikasi grup ini (respawn worker paralel), jadi fclass bukan klasifikasi pertama: fclass merekonsiliasi scope audit persis, memeriksa klaim DT_TEST (native + proposals) dan panggilan di body draft, lalu meng-upgrade parsial yang ternyata bisa A/B langsung dengan fixture jujur (ditandai UPGRADE, draft di `game-service.cpp`). Draft belum di-build/dijalankan; tidak ada file di luar `proposals/fclass/` disentuh.

| Kelas | Jumlah |
|---|---:|
| langsung (A) | 0 |
| parsial (B) | 19 |
| tidak (C) | 52 |
| **total** | **71** |

Definisi: **langsung (A)** badan utama A/B di harness fork-per-case dengan fixture adapter, hanya kelas ini boleh diklaim DT_TEST dan simbolnya benar-benar dipanggil di body case. **parsial (B)** hanya sub-jalur guard/marshaling/state tak teramati orig — mengklaimnya menggelembungkan verified. **tidak (C)** trap/main-loop/JNI Java hidup/state dunia hidup. Kolom cover: native=DT_TEST native/tests, proposal=DT_TEST draft proposals lain, fclass-draft=draft folder ini, none=belum.

## Tabel per fungsi (alamat + tier per baris)

| Alamat | Tier | Fungsi | Mangled | Cover | Alasan |
|---|---|---|---|---|---|
| 0x32351C | parsial (B) | `AND_OnSignInChange(bool)` | `_Z18AND_OnSignInChangeb` | native | tulis s_isSignedIn+pending lokal orig (bukan dynsym); teramati hanya via Update->event, yang crash JNI |
| 0x323564 | parsial (B) | `AND_OnSignInFailed()` | `_Z18AND_OnSignInFailedv` | native | sama: flag lokal orig tak teramati |
| 0x3235A4 | tidak (C) | `LIB_GameServiceUpdate()` | `_Z21LIB_GameServiceUpdatev` | none | lazy-create objek Java WarGameService (env=nullptr crash) + dispatch OS_ApplicationEvent ke handler game orig tak teramati/berisiko |
| 0x3237A0 | parsial (B) | `WarGameService_EnsureInitialized()` | `_Z32WarGameService_EnsureInitializedv` | none | early-return bila s_warGameService non-null (seed dynsym; rev mengikat global orig yg sama) teruji; jalur NewObject JNI tidak |
| 0x323860 | tidak (C) | `LIB_GameServiceShowSignInUI()` | `_Z27LIB_GameServiceShowSignInUIv` | none | tail JNI Play Games sign-in UI |
| 0x323864 | tidak (C) | `WarGameService_ShowSignInUI()` | `_Z27WarGameService_ShowSignInUIv` | none | EnsureInitialized+CallVoidMethod Java; env=nullptr crash |
| 0x323984 | tidak (C) | `LIB_GameServiceSignOut()` | `_Z22LIB_GameServiceSignOutv` | none | JNI sign-out dulu (crash), clear-cache native tak tercapai |
| 0x32399C | tidak (C) | `WarGameService_SignOut()` | `_Z22WarGameService_SignOutv` | none | JNI sign-out Play Games |
| 0x323AC0 | tidak (C) | `LIB_GameServiceExists()` | `_Z21LIB_GameServiceExistsv` | none | tail JNI; preseden r8 oswrapper_gameservice crash tanpa JNIEnv |
| 0x323AC4 | tidak (C) | `WarGameService_GameServiceExists()` | `_Z32WarGameService_GameServiceExistsv` | none | JNI boolean; quirk ==1 tak teramati tanpa Java |
| 0x323BEC | tidak (C) | `LIB_GameServiceConnectionStatus()` | `_Z31LIB_GameServiceConnectionStatusv` | none | tail JNI status koneksi Play Games |
| 0x323BF0 | tidak (C) | `WarGameService_GetConnectionStatus()` | `_Z34WarGameService_GetConnectionStatusv` | none | JNI boolean status koneksi |
| 0x323D88 | tidak (C) | `LIB_GameServiceShowAchievementList()` | `_Z34LIB_GameServiceShowAchievementListv` | none | tail JNI UI achievement |
| 0x323D8C | tidak (C) | `WarGameService_ShowAchievementList()` | `_Z34WarGameService_ShowAchievementListv` | none | JNI UI achievement |
| 0x323EAC | parsial (B) | `LIB_GameServiceUnlockAchievement(char const*)` | `_Z32LIB_GameServiceUnlockAchievementPKc` | none | cache-miss/null: lock+return tanpa JNI teruji; cache-hit -> JNI unlock tidak |
| 0x323F44 | tidak (C) | `WarGameService_UnlockAchievement(char const*)` | `_Z32WarGameService_UnlockAchievementPKc` | none | JNI unlock (NewStringUTF+CallVoidMethod) |
| 0x324150 | parsial (B) | `LIB_GameServiceIncrementAchievement(char const*, int)` | `_Z35LIB_GameServiceIncrementAchievementPKci` | none | miss/null no-op teruji; hit -> JNI increment+refresh, clamp steps tak tercapai |
| 0x324210 | tidak (C) | `WarGameService_IncrementAchievement(char const*, int)` | `_Z35WarGameService_IncrementAchievementPKci` | none | JNI increment achievement |
| 0x324378 | tidak (C) | `LIB_GameServiceRefreshData(bool)` | `_Z26LIB_GameServiceRefreshDatab` | none | tail JNI refresh data Play Games |
| 0x324638 | tidak (C) | `WarGameService_RefreshData(bool)` | `_Z26WarGameService_RefreshDatab` | none | JNI refresh |
| 0x32476C | tidak (C) | `LIB_GameServiceShowLeaderboards()` | `_Z31LIB_GameServiceShowLeaderboardsv` | none | tail JNI UI leaderboard |
| 0x324770 | tidak (C) | `WarGameService_ShowLeaderboards()` | `_Z31WarGameService_ShowLeaderboardsv` | none | JNI UI leaderboard |
| 0x324890 | tidak (C) | `LIB_GameServiceShowLeaderboard(char const*)` | `_Z30LIB_GameServiceShowLeaderboardPKc` | none | tail JNI UI leaderboard |
| 0x324894 | tidak (C) | `WarGameService_ShowLeaderboard(char const*)` | `_Z30WarGameService_ShowLeaderboardPKc` | none | JNI UI leaderboard |
| 0x3249F4 | tidak (C) | `LIB_GameServiceSubmitScore(char const*, long long)` | `_Z26LIB_GameServiceSubmitScorePKcx` | none | tail JNI submit skor Play Games (efek jaringan/akun) |
| 0x3249F8 | tidak (C) | `WarGameService_SubmitScore(char const*, long long)` | `_Z26WarGameService_SubmitScorePKcx` | none | JNI submit skor |
| 0x324B60 | tidak (C) | `LIB_GameServiceSaveToCloud(unsigned char const*, unsigned long)` | `_Z26LIB_GameServiceSaveToCloudPKhm` | native | tail JNI cloud save (trunkasi size tak teramati tanpa Java) |
| 0x324B64 | tidak (C) | `WarGameService_SaveToCloud(unsigned char const*, int)` | `_Z26WarGameService_SaveToCloudPKhi` | native | JNI cloud save byte-array |
| 0x324CF4 | tidak (C) | `LIB_GameServiceLoadFromCloud()` | `_Z28LIB_GameServiceLoadFromCloudv` | none | tail JNI cloud load |
| 0x324CF8 | tidak (C) | `WarGameService_LoadFromCloud()` | `_Z28WarGameService_LoadFromCloudv` | none | JNI cloud load |
| 0x324E30 | parsial (B) | `AND_OnStateLoaded(LIB_CloudLoadResultStatus, unsigned char*, int)` | `_Z17AND_OnStateLoaded25LIB_CloudLoadResultStatusPhi` | none | status!=0 early-return + simpan s_loadedData lokal orig tak teramati (rev terbaca, asimetris) |
| 0x324EC4 | tidak (C) | `LIB_GameServiceSaveSnapshot(char const*, char const*, unsigned char const*, int, int)` | `_Z27LIB_GameServiceSaveSnapshotPKcS0_PKhii` | native | tail JNI snapshot Play Games |
| 0x324EC8 | tidak (C) | `WarGameService_SaveSnapshot(char const*, char const*, unsigned char const*, int, int)` | `_Z27WarGameService_SaveSnapshotPKcS0_PKhii` | native | JNI snapshot (playedTime sign-extend tak teramati) |
| 0x3250BC | tidak (C) | `LIB_GameServiceShowSnapshotList()` | `_Z31LIB_GameServiceShowSnapshotListv` | none | tail JNI UI snapshot |
| 0x3250C0 | tidak (C) | `WarGameService_ShowSnapshotList()` | `_Z31WarGameService_ShowSnapshotListv` | none | JNI UI snapshot |
| 0x3251E0 | tidak (C) | `LIB_GameServiceLoadSnapshot()` | `_Z27LIB_GameServiceLoadSnapshotv` | none | tail JNI load snapshot |
| 0x3251E4 | tidak (C) | `WarGameService_LoadSnapshot()` | `_Z27WarGameService_LoadSnapshotv` | none | JNI load snapshot |
| 0x325304 | tidak (C) | `LIB_GameServiceLoadSnapshotCount()` | `_Z32LIB_GameServiceLoadSnapshotCountv` | none | tail JNI hitung snapshot |
| 0x325308 | tidak (C) | `WarGameService_LoadSnapshotCount()` | `_Z32WarGameService_LoadSnapshotCountv` | none | JNI hitung snapshot |
| 0x325428 | tidak (C) | `LIB_GameServiceDeleteSnapshot(char const*)` | `_Z29LIB_GameServiceDeleteSnapshotPKc` | none | tail JNI hapus snapshot (destruktif bila Java ada) |
| 0x32542C | tidak (C) | `WarGameService_DeleteSnapshot(char const*)` | `_Z29WarGameService_DeleteSnapshotPKc` | none | JNI hapus snapshot |
| 0x32557C | tidak (C) | `LIB_GameServiceDeleteAllSnapshots()` | `_Z33LIB_GameServiceDeleteAllSnapshotsv` | none | tail JNI hapus semua snapshot (destruktif) |
| 0x325580 | tidak (C) | `WarGameService_DeleteAllSnapshots()` | `_Z33WarGameService_DeleteAllSnapshotsv` | none | JNI hapus semua snapshot |
| 0x3256A0 | parsial (B) | `AND_OnSnapshotLoading()` | `_Z21AND_OnSnapshotLoadingv` | none | set flag pending lokal orig tanpa lock; tak teramati |
| 0x3256B0 | parsial (B) | `AND_OnSnapshotSelected(unsigned char*, int)` | `_Z22AND_OnSnapshotSelectedPhi` | none | simpan s_snapshotData lokal orig tak teramati (rev terbaca) |
| 0x32575C | parsial (B) | `AND_OnSnapshotCountLoaded(int)` | `_Z25AND_OnSnapshotCountLoadedi` | none | simpan s_snapshotCount lokal orig; teramati hanya via Update |
| 0x325924 | tidak (C) | `LIB_GameServiceCancelLeaderboardQuery(int)` | `_Z37LIB_GameServiceCancelLeaderboardQueryi` | none | tail JNI batal query |
| 0x325928 | tidak (C) | `WarGameService_CancelLeaderboardQuery(int)` | `_Z37WarGameService_CancelLeaderboardQueryi` | none | JNI batal query |
| 0x325A5C | tidak (C) | `LIB_GameServiceSubmitLeaderboardQuery(char const*, int, int, int, bool, bool)` | `_Z37LIB_GameServiceSubmitLeaderboardQueryPKciiibb` | none | tail JNI query leaderboard jaringan |
| 0x325A68 | tidak (C) | `WarGameService_SubmitLeaderboardQuery(char const*, int, int, int, bool, bool)` | `_Z37WarGameService_SubmitLeaderboardQueryPKciiibb` | none | JNI query leaderboard |
| 0x325DD4 | tidak (C) | `LIB_ScreenshotSetData(void const*, int)` | `_Z21LIB_ScreenshotSetDataPKvi` | none | tail JNI save screenshot |
| 0x325DD8 | tidak (C) | `WarGameService_SaveScreenshot(unsigned char const*, int)` | `_Z29WarGameService_SaveScreenshotPKhi` | native | JNI save screenshot byte-array |
| 0x325F78 | tidak (C) | `LIB_GameServiceGetPlayerName()` | `_Z28LIB_GameServiceGetPlayerNamev` | none | tail JNI nama pemain Play Games |
| 0x325F7C | tidak (C) | `WarGameService_GetPlayerName()` | `_Z28WarGameService_GetPlayerNamev` | none | JNI nama pemain; cabang "default" butuh Java return null |
| 0x33390C | tidak (C) | `AND_StartInvitedGame(bool)` | `_Z20AND_StartInvitedGameb` | none | JNI multiplayer Play Games (room/invite) |
| 0x333A40 | tidak (C) | `AND_StartQuickGame()` | `_Z18AND_StartQuickGamev` | none | JNI multiplayer quick game |
| 0x333B60 | tidak (C) | `AND_SetPopupView()` | `_Z16AND_SetPopupViewv` | none | JNI popup view Play Games |
| 0x333C80 | tidak (C) | `AND_LeaveRoom()` | `_Z13AND_LeaveRoomv` | none | JNI keluar room multiplayer |
| 0x333DA0 | tidak (C) | `AND_UpdateMuliplayer()` | `_Z20AND_UpdateMuliplayerv` | none | JNI update multiplayer |
| 0x333EC0 | tidak (C) | `AND_InvitePLayers()` | `_Z17AND_InvitePLayersv` | none | JNI invite pemain |
| 0x333FE0 | tidak (C) | `AND_SendData(char const*, unsigned char const*, unsigned int, bool)` | `_Z12AND_SendDataPKcPKhjb` | none | JNI kirim data room multiplayer |
| 0x3341B8 | parsial (B) | `WarGameService_notifySignInChange(_JNIEnv*, _jobject*, unsigned char)` | `_Z33WarGameService_notifySignInChangeP7_JNIEnvP8_jobjecth` | none | env diabaikan (nullptr aman, quirk ==1); flag lokal orig tak teramati |
| 0x334204 | parsial (B) | `WarGameService_notifySignInFailed(_JNIEnv*, _jobject*)` | `_Z33WarGameService_notifySignInFailedP7_JNIEnvP8_jobject` | none | env diabaikan; flag lokal orig tak teramati |
| 0x334244 | parsial (B) | `WarGameService_notifyAchievementsLoaded(_JNIEnv*, _jobject*, _jobjectArray*, _jbooleanArray*, _jintArray*, _jintArray*)` | `_Z39WarGameService_notifyAchievementsLoadedP7_JNIEnvP8_jobjectP13_jobjectArrayP14_jbooleanArrayP10_jintArrayS8_` | none | env parameter: fake-JNIEnv vtable mungkin, efek cache teramati via getter; marshalling teruji, semantik Java tidak |
| 0x3344DC | parsial (B) | `WarGameService_notifyStateConflict(_JNIEnv*, _jobject*, int, _jstring*, _jbyteArray*, _jbyteArray*)` | `_Z34WarGameService_notifyStateConflictP7_JNIEnvP8_jobjectiP8_jstringP11_jbyteArrayS6_` | none | fake-JNIEnv + handler callback teramati; CallVoidMethod resolveState ke s_warGameService bersama orig/rev berisiko |
| 0x33468C | parsial (B) | `WarGameService_notifyStateLoaded(_JNIEnv*, _jobject*, int, int, _jbyteArray*)` | `_Z32WarGameService_notifyStateLoadedP7_JNIEnvP8_jobjectiiP11_jbyteArray` | none | fake-JNIEnv; s_loadedData lokal orig tak teramati |
| 0x3347C8 | parsial (B) | `Java_com_wardrumstudios_utils_WarGameSerice_notifyConflict(_JNIEnv*, _jobject*, _jbyteArray*, _jbyteArray*)` | `_Z58Java_com_wardrumstudios_utils_WarGameSerice_notifyConflictP7_JNIEnvP8_jobjectP11_jbyteArrayS4_` | none | fake-JNIEnv; efek hanya salin+leak/no-op, teramati via counter fake |
| 0x3348CC | parsial (B) | `WarGameService_notifySnapshotLoading(_JNIEnv*, _jobject*)` | `_Z36WarGameService_notifySnapshotLoadingP7_JNIEnvP8_jobject` | none | env diabaikan, tanpa mutex; flag lokal orig tak teramati |
| 0x3348DC | parsial (B) | `WarGameService_notifySnapshotSelected(_JNIEnv*, _jobject*, _jbyteArray*)` | `_Z37WarGameService_notifySnapshotSelectedP7_JNIEnvP8_jobjectP11_jbyteArray` | none | fake-JNIEnv; s_snapshotData lokal orig tak teramati |
| 0x334A18 | parsial (B) | `WarGameService_notifySnapshotCountLoaded(_JNIEnv*, _jobject*, int)` | `_Z40WarGameService_notifySnapshotCountLoadedP7_JNIEnvP8_jobjecti` | none | fake-JNIEnv utk ExceptionCheck; s_snapshotCount lokal orig tak teramati |
| 0x334AB4 | parsial (B) | `WarGameService_notifyLeaderboardQuery(_JNIEnv*, _jobject*, int, _jfloatArray*, _jobjectArray*)` | `_Z37WarGameService_notifyLeaderboardQueryP7_JNIEnvP8_jobjectiP12_jfloatArrayP13_jobjectArray` | none | fake-JNIEnv; antrean teramati via LeaderboardQueryFinished; quirk float tak di-release + cek ganda via counter fake |

## Catatan fclass (TERAMATI dari L01/L02 + slice02)

- Nol upgrade: 20 langsung slice02 sudah verified wave17, sisa 71 =
  19 parsial + 52 tidak. `game-service.cpp` sengaja tanpa DT_TEST.
- Akar parsial notify/On*: state pending `s_isSignedIn/s_loadedData/
  s_snapshotCount` lokal orig (`_ZL`, bukan dynsym) tak bisa
  di-seed/dibaca orig; fake-JNIEnv env-eksplisit hanya membuktikan
  ekstraksi argumen, dispatch-nya tak teramati. Opsi dladdr+offset
  header mengikat build ab39a4ce vs hash terkunci AGENTS — keputusan
  integrator/Farhan, bukan gelombang adapter.
- 7 simbol sudah terdaftar native DT_TEST tapi parsial/tidak di sini
  (AND_OnSignInChange/Failed, LIB_GameServiceSaveToCloud/SaveSnapshot,
  WarGameService_SaveScreenshot/SaveToCloud/SaveSnapshot): jangan
  naikkan verified dari case guard/JNI-crash itu.
