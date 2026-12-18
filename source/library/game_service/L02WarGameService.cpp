#include "L02WarGameService.h"

#include <cstdlib>
#include <cstring>

// war_game_service.cpp reimplementation; see
// L02WarGameService.h for status/labels/quirks.

// ---- externals (other TUs, mangling TERAMATI) --------------
_JNIEnv* NVThreadGetCurrentJNIEnv(); // 0x31DF10
void AND_OnAchievementsLoaded(int count, const char** ids,
                              bool* unlocked,
                              int* currentSteps,
                              int* totalSteps); // 0x3244C8
void AND_OnLeaderboardQuery(int id, int count, float* scores,
                            const char** names); // 0x325798
extern "C" int __android_log_print(int prio, const char* tag,
                                   const char* fmt, ...);

// ---- file-local state (see header shortcut note) -----------
WarGameServiceConflictHandler s_conflictHandler = nullptr;
bool s_isSignedIn = false;
bool s_isPendingSignInChange = false;
bool s_isPendingSignInFailed = false;
bool s_isPendingLoadCompleteNotification = false;
WarGameServiceData s_loadedData = {};
bool s_isPendingSnapshotLoadingNotification = false;
bool s_isPendingSnapshotSelectedNotification = false;
WarGameServiceData s_snapshotData = {};
int s_snapshotCount = 0;

namespace {

// CHECK_JNI_EXCEPTION(line) macro of the original (TERAMATI
// at every call site): log + describe, never clear.
void CheckJniException(_JNIEnv* env, int line) {
    if (env->ExceptionCheck()) {
        __android_log_print(3, "OSWrapper",
                            "JNI Exception (line %d):", line);
        env->ExceptionDescribe();
    }
}

// Common tail of the no-argument Java calls: fetch env again
// (TERAMATI: NVThreadGetCurrentJNIEnv is called a second time
// after the inlined EnsureInitialized), call, check.
void CallVoidNoArgs(_jmethodID* method, int line) {
    WarGameService_EnsureInitialized();
    _JNIEnv* env = NVThreadGetCurrentJNIEnv();
    env->CallVoidMethod(s_warGameService, method);
    CheckJniException(env, line);
}

bool CallBooleanNoArgs(_jmethodID* method, int line) {
    WarGameService_EnsureInitialized();
    _JNIEnv* env = NVThreadGetCurrentJNIEnv();
    unsigned char result =
        env->CallBooleanMethod(s_warGameService, method);
    CheckJniException(env, line);
    // Quirk (TERAMATI cmp #1 / cset eq): only exactly 1 is true.
    return result == 1;
}

void CallVoidBool(_jmethodID* method, bool value, int line) {
    WarGameService_EnsureInitialized();
    _JNIEnv* env = NVThreadGetCurrentJNIEnv();
    env->CallVoidMethod(s_warGameService, method,
                        static_cast<unsigned char>(value ? 1 : 0));
    CheckJniException(env, line);
}

// String-argument call, DeleteLocalRef BEFORE the exception
// check (TERAMATI order for UnlockAchievement 348,
// ShowLeaderboard 383).
void CallVoidStringDeleteFirst(_jmethodID* method,
                               const char* value, int line) {
    WarGameService_EnsureInitialized();
    _JNIEnv* env = NVThreadGetCurrentJNIEnv();
    _jstring* jValue = env->NewStringUTF(value);
    env->CallVoidMethod(s_warGameService, method, jValue);
    env->DeleteLocalRef(jValue);
    CheckJniException(env, line);
}

// Byte-array call. deleteFirst selects the TERAMATI order:
// SaveToCloud (434) deletes before the check, SaveScreenshot
// (713) checks before deleting.
void CallVoidBytes(_jmethodID* method,
                   const unsigned char* data, int size,
                   int line, bool deleteFirst) {
    WarGameService_EnsureInitialized();
    _JNIEnv* env = NVThreadGetCurrentJNIEnv();
    _jbyteArray* jData = env->NewByteArray(size);
    env->SetByteArrayRegion(
        jData, 0, size,
        reinterpret_cast<const signed char*>(data));
    env->CallVoidMethod(s_warGameService, method, jData);
    if (deleteFirst) {
        env->DeleteLocalRef(jData);
        CheckJniException(env, line);
    } else {
        CheckJniException(env, line);
        env->DeleteLocalRef(jData);
    }
}

// Copy a Java byte array into a new[] buffer; null array
// yields {nullptr, 0} (TERAMATI in the notify functions).
unsigned char* CopyByteArray(_JNIEnv* env, _jbyteArray* array,
                             int& size) {
    if (!array) {
        size = 0;
        return nullptr;
    }
    size = env->GetArrayLength(array);
    unsigned char* data = new unsigned char[size];
    env->GetByteArrayRegion(
        array, 0, size, reinterpret_cast<signed char*>(data));
    return data;
}

// Fill names[]/globals[] from a Java String array: UTF chars
// plus a global ref per element, local ref deleted (TERAMATI
// loop shared by notifyAchievementsLoaded and
// notifyLeaderboardQuery).
void FillNames(_JNIEnv* env, _jobjectArray* array, int count,
               const char** names, _jobject** globals) {
    for (int i = 0; i < count; ++i) {
        _jobject* element = env->GetObjectArrayElement(array, i);
        names[i] = env->GetStringUTFChars(
            static_cast<_jstring*>(element), nullptr);
        globals[i] = env->NewGlobalRef(element);
        env->DeleteLocalRef(element);
    }
}

void ReleaseNames(_JNIEnv* env, int count, const char** names,
                  _jobject** globals) {
    for (int i = 0; i < count; ++i) {
        env->ReleaseStringUTFChars(
            static_cast<_jstring*>(globals[i]), names[i]);
        env->DeleteGlobalRef(globals[i]);
    }
}

} // namespace

// 0x3237A0
void WarGameService_EnsureInitialized() {
    if (s_warGameService)
        return;
    _JNIEnv* env = NVThreadGetCurrentJNIEnv();
    // Quirk: local ref stored first, then overwritten with the
    // global ref; the local ref is never deleted.
    s_warGameService = env->NewObject(s_warGameService_class,
                                      s_warGameService_ctor,
                                      s_event_globalThiz);
    s_warGameService = env->NewGlobalRef(s_warGameService);
    CheckJniException(env, 200);
}

// 0x323864
void WarGameService_ShowSignInUI() {
    CallVoidNoArgs(s_showSignInUI, 285);
}

// 0x32399C
void WarGameService_SignOut() { CallVoidNoArgs(s_signOut, 294); }

// 0x323AC4
bool WarGameService_GameServiceExists() {
    return CallBooleanNoArgs(s_GameServiceExists, 315);
}

// 0x323BF0
bool WarGameService_GetConnectionStatus() {
    return CallBooleanNoArgs(s_getConnectionStatus, 304);
}

// 0x323D8C
void WarGameService_ShowAchievementList() {
    CallVoidNoArgs(s_showAchievementList, 337);
}

// 0x323F44
void WarGameService_UnlockAchievement(const char* id) {
    CallVoidStringDeleteFirst(s_unlockAchievement, id, 348);
}

// 0x324210
void WarGameService_IncrementAchievement(const char* id,
                                         int amount) {
    WarGameService_EnsureInitialized();
    _JNIEnv* env = NVThreadGetCurrentJNIEnv();
    _jstring* jId = env->NewStringUTF(id);
    env->CallVoidMethod(s_warGameService, s_incrementAchievement,
                        jId, amount);
    env->DeleteLocalRef(jId);
    CheckJniException(env, 359);
}

// 0x324638
void WarGameService_RefreshData(bool force) {
    CallVoidBool(s_refreshData, force, 325);
}

// 0x324770
void WarGameService_ShowLeaderboards() {
    CallVoidNoArgs(s_showLeaderboards, 372);
}

// 0x324894
void WarGameService_ShowLeaderboard(const char* id) {
    CallVoidStringDeleteFirst(s_showLeaderboard, id, 383);
}

// 0x3249F8
void WarGameService_SubmitScore(const char* id, long long score) {
    WarGameService_EnsureInitialized();
    _JNIEnv* env = NVThreadGetCurrentJNIEnv();
    _jstring* jId = env->NewStringUTF(id);
    env->CallVoidMethod(s_warGameService, s_submitScore, jId,
                        score);
    env->DeleteLocalRef(jId);
    CheckJniException(env, 395);
}

// 0x324B64
void WarGameService_SaveToCloud(const unsigned char* data,
                                int size) {
    CallVoidBytes(s_saveToCloud, data, size, 434, true);
}

// 0x324CF8
void WarGameService_LoadFromCloud() {
    CallVoidNoArgs(s_loadFromCloud, 444);
}

// 0x324EC8. playedTime is passed sign-extended as a 64-bit
// Java argument (TERAMATI sxtw into x6); exception check runs
// BEFORE the three DeleteLocalRefs, in array/name/description
// order (TERAMATI).
void WarGameService_SaveSnapshot(const char* name,
                                 const char* description,
                                 const unsigned char* data,
                                 int size, int playedTime) {
    WarGameService_EnsureInitialized();
    _JNIEnv* env = NVThreadGetCurrentJNIEnv();
    _jstring* jName = env->NewStringUTF(name);
    _jstring* jDescription = env->NewStringUTF(description);
    _jbyteArray* jData = env->NewByteArray(size);
    env->SetByteArrayRegion(
        jData, 0, size,
        reinterpret_cast<const signed char*>(data));
    env->CallVoidMethod(s_warGameService, s_saveSnapshot, jName,
                        jDescription, jData,
                        static_cast<long long>(playedTime));
    CheckJniException(env, 599);
    env->DeleteLocalRef(jData);
    env->DeleteLocalRef(jName);
    env->DeleteLocalRef(jDescription);
}

// 0x3250C0
void WarGameService_ShowSnapshotList() {
    CallVoidNoArgs(s_showSnapshotList, 575);
}

// 0x3251E4
void WarGameService_LoadSnapshot() {
    CallVoidNoArgs(s_loadSnapshot, 584);
}

// 0x325308
void WarGameService_LoadSnapshotCount() {
    CallVoidNoArgs(s_loadSnapshotCount, 613);
}

// 0x32542C. Exception check BEFORE DeleteLocalRef (TERAMATI,
// unlike UnlockAchievement).
void WarGameService_DeleteSnapshot(const char* name) {
    WarGameService_EnsureInitialized();
    _JNIEnv* env = NVThreadGetCurrentJNIEnv();
    _jstring* jName = env->NewStringUTF(name);
    env->CallVoidMethod(s_warGameService, s_deleteSnapshot,
                        jName);
    CheckJniException(env, 623);
    env->DeleteLocalRef(jName);
}

// 0x325580
void WarGameService_DeleteAllSnapshots() {
    CallVoidNoArgs(s_deleteAllSnapshots, 634);
}

// 0x325928
void WarGameService_CancelLeaderboardQuery(int id) {
    WarGameService_EnsureInitialized();
    _JNIEnv* env = NVThreadGetCurrentJNIEnv();
    env->CallVoidMethod(s_warGameService,
                        s_CancelLeaderboardQueryMethod, id);
    CheckJniException(env, 418);
}

// 0x325A68
void WarGameService_SubmitLeaderboardQuery(
    const char* id, int start, int count, int timeSpan,
    bool friendsOnly, bool ascending) {
    WarGameService_EnsureInitialized();
    _JNIEnv* env = NVThreadGetCurrentJNIEnv();
    _jstring* jId = env->NewStringUTF(id);
    env->CallVoidMethod(
        s_warGameService, s_SubmitLeaderboardQueryMethod, jId,
        start, count, timeSpan,
        static_cast<unsigned char>(friendsOnly ? 1 : 0),
        static_cast<unsigned char>(ascending ? 1 : 0));
    env->DeleteLocalRef(jId);
    CheckJniException(env, 409);
}

// 0x325DD8
void WarGameService_SaveScreenshot(const unsigned char* data,
                                   int size) {
    CallVoidBytes(s_saveScreenshot, data, size, 713, false);
}

// 0x325F7C. Returns "default" for a null Java string, else a
// malloc'd copy of strlen+1 bytes via strncpy (TERAMATI; the
// size computation truncates to int). The jstring local ref
// is never deleted.
const char* WarGameService_GetPlayerName() {
    WarGameService_EnsureInitialized();
    _JNIEnv* env = NVThreadGetCurrentJNIEnv();
    _jstring* jName = static_cast<_jstring*>(
        env->CallObjectMethod(s_warGameService, s_getPlayerName));
    if (!jName)
        return "default";
    const char* chars = env->GetStringUTFChars(jName, nullptr);
    int size = static_cast<int>(std::strlen(chars)) + 1;
    char* name = static_cast<char*>(std::malloc(size));
    std::strncpy(name, chars, size);
    env->ReleaseStringUTFChars(jName, chars);
    CheckJniException(env, 737);
    return name;
}

// 0x333908. Bare ret in the original: empty body (TERAMATI).
void WarGameServiceInit(_JNIEnv* /*env*/) {}

// 0x33390C
void AND_StartInvitedGame(bool host) {
    CallVoidBool(s_startInvitedGame, host, 210);
}

// 0x333A40
void AND_StartQuickGame() {
    CallVoidNoArgs(s_startQuickGame, 220);
}

// 0x333B60
void AND_SetPopupView() { CallVoidNoArgs(s_setPopupView, 228); }

// 0x333C80
void AND_LeaveRoom() { CallVoidNoArgs(s_leaveRoom, 238); }

// 0x333DA0 (spelling as in the original symbol)
void AND_UpdateMuliplayer() {
    CallVoidNoArgs(s_updateMuliplayer, 246);
}

// 0x333EC0 (spelling as in the original symbol)
void AND_InvitePLayers() {
    CallVoidNoArgs(s_invitePlayers, 256);
}

// 0x333FE0. Both local refs deleted (name, then data) before
// the exception check (TERAMATI).
void AND_SendData(const char* playerId,
                  const unsigned char* data, unsigned int size,
                  bool reliable) {
    WarGameService_EnsureInitialized();
    _JNIEnv* env = NVThreadGetCurrentJNIEnv();
    _jstring* jPlayerId = env->NewStringUTF(playerId);
    _jbyteArray* jData =
        env->NewByteArray(static_cast<int>(size));
    env->SetByteArrayRegion(
        jData, 0, static_cast<int>(size),
        reinterpret_cast<const signed char*>(data));
    env->CallVoidMethod(
        s_warGameService, s_sendData, jPlayerId, jData,
        static_cast<unsigned char>(reliable ? 1 : 0));
    env->DeleteLocalRef(jPlayerId);
    env->DeleteLocalRef(jData);
    CheckJniException(env, 275);
}

// 0x3341B8. Stores (signedIn == 1), not just nonzero
// (TERAMATI cmp #1 / cset eq).
void WarGameService_notifySignInChange(_JNIEnv* /*env*/,
                                       _jobject* /*thiz*/,
                                       unsigned char signedIn) {
    bool value = signedIn == 1;
    pthread_mutex_lock(gameServiceMutex);
    s_isSignedIn = value;
    s_isPendingSignInChange = true;
    pthread_mutex_unlock(gameServiceMutex);
}

// 0x334204
void WarGameService_notifySignInFailed(_JNIEnv* /*env*/,
                                       _jobject* /*thiz*/) {
    pthread_mutex_lock(gameServiceMutex);
    s_isSignedIn = false;
    s_isPendingSignInFailed = true;
    pthread_mutex_unlock(gameServiceMutex);
}

// 0x334244
void WarGameService_notifyAchievementsLoaded(
    _JNIEnv* env, _jobject* /*thiz*/, _jobjectArray* ids,
    _jbooleanArray* unlocked, _jintArray* currentSteps,
    _jintArray* totalSteps) {
    int count = env->GetArrayLength(ids);
    const char** names = new const char*[count];
    _jobject** globals = new _jobject*[count];
    FillNames(env, ids, count, names, globals);
    unsigned char* unlockedElems =
        env->GetBooleanArrayElements(unlocked, nullptr);
    int* currentElems =
        env->GetIntArrayElements(currentSteps, nullptr);
    int* totalElems =
        env->GetIntArrayElements(totalSteps, nullptr);
    AND_OnAchievementsLoaded(
        count, names, reinterpret_cast<bool*>(unlockedElems),
        currentElems, totalElems);
    // Release mode 2 == JNI_ABORT for all three (TERAMATI).
    env->ReleaseBooleanArrayElements(unlocked, unlockedElems, 2);
    env->ReleaseIntArrayElements(currentSteps, currentElems, 2);
    env->ReleaseIntArrayElements(totalSteps, totalElems, 2);
    ReleaseNames(env, count, names, globals);
    delete[] globals;
    delete[] names;
    CheckJniException(env, 497);
}

// 0x3344DC. The int parameter is unused (TERAMATI: never
// read). s_conflictHandler is called with no null check; the
// resolved outputs are uninitialized locals in the original,
// so a handler that leaves them untouched reads stack
// garbage (quirk; zero-initialized here only to keep host
// behaviour defined — BELUM TERBUKTI that any handler relies
// on the garbage). Resolved data is free()'d, so the handler
// must malloc it (INFERENSI). The resolved jbyteArray local
// ref is never deleted.
void WarGameService_notifyStateConflict(
    _JNIEnv* env, _jobject* /*thiz*/, int /*key*/,
    _jstring* name, _jbyteArray* local, _jbyteArray* server) {
    int localSize = env->GetArrayLength(local);
    int serverSize = env->GetArrayLength(server);
    unsigned char* localData = new unsigned char[localSize];
    unsigned char* serverData = new unsigned char[serverSize];
    env->GetByteArrayRegion(
        local, 0, localSize,
        reinterpret_cast<signed char*>(localData));
    env->GetByteArrayRegion(
        server, 0, serverSize,
        reinterpret_cast<signed char*>(serverData));
    unsigned char* resolvedData = nullptr;
    int resolvedSize = 0;
    s_conflictHandler(localData, localSize, serverData,
                      serverSize, &resolvedData, &resolvedSize);
    if (resolvedSize != 0) {
        _jbyteArray* jResolved = env->NewByteArray(resolvedSize);
        env->SetByteArrayRegion(
            jResolved, 0, resolvedSize,
            reinterpret_cast<const signed char*>(resolvedData));
        env->CallVoidMethod(s_warGameService, s_resolveState,
                            name, jResolved);
    }
    delete[] localData;
    delete[] serverData;
    std::free(resolvedData);
    CheckJniException(env, 522);
}

// 0x33468C. status != 0: the copied buffer is dropped (leak)
// and nothing is stored (TERAMATI). The second int parameter
// is unused. Stored hasData byte is always 0 (quirk, unlike
// snapshot). Old buffer delete[]'d only while the pending
// flag is still 1.
void WarGameService_notifyStateLoaded(_JNIEnv* env,
                                      _jobject* /*thiz*/,
                                      int status, int /*unused*/,
                                      _jbyteArray* data) {
    int size = 0;
    unsigned char* buffer = CopyByteArray(env, data, size);
    if (status == 0) {
        pthread_mutex_lock(gameServiceMutex);
        if (s_isPendingLoadCompleteNotification &&
            s_loadedData.data)
            delete[] s_loadedData.data;
        s_loadedData.hasData = false;
        s_loadedData.data = buffer;
        s_loadedData.size = size;
        s_isPendingLoadCompleteNotification = true;
        pthread_mutex_unlock(gameServiceMutex);
    }
    CheckJniException(env, 539);
}

// 0x3347C8 (WarGameSerice typo is in the original symbol).
// Copies both arrays into new[] buffers and discards them:
// no handler call, no store, buffers leak (TERAMATI — this
// looks like a stubbed-out conflict path).
void Java_com_wardrumstudios_utils_WarGameSerice_notifyConflict(
    _JNIEnv* env, _jobject* /*thiz*/, _jbyteArray* local,
    _jbyteArray* server) {
    int size = 0;
    CopyByteArray(env, local, size);
    CopyByteArray(env, server, size);
    CheckJniException(env, 563);
}

// 0x3348CC. No mutex here, unlike every sibling (TERAMATI).
void WarGameService_notifySnapshotLoading(_JNIEnv* /*env*/,
                                          _jobject* /*thiz*/) {
    s_isPendingSnapshotLoadingNotification = true;
}

// 0x3348DC
void WarGameService_notifySnapshotSelected(_JNIEnv* env,
                                           _jobject* /*thiz*/,
                                           _jbyteArray* data) {
    int size = 0;
    unsigned char* buffer = CopyByteArray(env, data, size);
    pthread_mutex_lock(gameServiceMutex);
    if (s_isPendingSnapshotSelectedNotification &&
        s_snapshotData.data)
        delete[] s_snapshotData.data;
    s_snapshotData.hasData = buffer != nullptr;
    s_snapshotData.data = buffer;
    s_snapshotData.size = buffer ? size : 0;
    s_isPendingSnapshotSelectedNotification = true;
    pthread_mutex_unlock(gameServiceMutex);
    CheckJniException(env, 656);
}

// 0x334A18
void WarGameService_notifySnapshotCountLoaded(_JNIEnv* env,
                                              _jobject* /*thiz*/,
                                              int count) {
    pthread_mutex_lock(gameServiceMutex);
    s_snapshotCount = count;
    pthread_mutex_unlock(gameServiceMutex);
    CheckJniException(env, 665);
}

// 0x334AB4. Float elements are never released, and the
// exception check runs twice (lines 696 and 700) — both
// TERAMATI quirks.
void WarGameService_notifyLeaderboardQuery(
    _JNIEnv* env, _jobject* /*thiz*/, int id,
    _jfloatArray* scores, _jobjectArray* namesArray) {
    float* scoreElems =
        env->GetFloatArrayElements(scores, nullptr);
    int count = env->GetArrayLength(namesArray);
    const char** names = new const char*[count];
    _jobject** globals = new _jobject*[count];
    FillNames(env, namesArray, count, names, globals);
    AND_OnLeaderboardQuery(id, count, scoreElems, names);
    ReleaseNames(env, count, names, globals);
    delete[] globals;
    delete[] names;
    CheckJniException(env, 696);
    CheckJniException(env, 700);
}

// ---- audit storage rev tak terdefinisi (undefined-only arsip rev,
// 636 objek global symtab asli; sisa sesudah wave32/33) ----
// Definisi storage 34 simbol yang sebelumnya hanya extern di
// semua TU: referensi rev mengikat objek libGTASA.so asli dan
// rev_<nama> adapter tidak ada. Ukuran/alamat/init persis
// symtab+.data/.rodata asli (TERAMATI dari ELF target); .bss
// nol. Objek .data berrelokasi pointer diisi string literal /
// alamat callback yang sama dengan target relokasi aslinya.
// Storage byte (bukan tipe canonical) agar layout header tidak
// berubah; alignas(16) >= alignment alamat asli mana pun.
// s_CancelLeaderboardQueryMethod 0x8bdcf8 B 8 B (source-only)
alignas(16) unsigned char revstor_322_s_CancelLeaderboardQueryMethod[8] asm("s_CancelLeaderboardQueryMethod");
// s_GameServiceExists 0x8bdcc0 B 8 B (source-only)
alignas(16) unsigned char revstor_323_s_GameServiceExists[8] asm("s_GameServiceExists");
// s_SubmitLeaderboardQueryMethod 0x8bdcf0 B 8 B (source-only)
alignas(16) unsigned char revstor_324_s_SubmitLeaderboardQueryMethod[8] asm("s_SubmitLeaderboardQueryMethod");
// s_deleteAllSnapshots 0x8bdd50 B 8 B (source-only)
alignas(16) unsigned char revstor_325_s_deleteAllSnapshots[8] asm("s_deleteAllSnapshots");
// s_deleteSnapshot 0x8bdd48 B 8 B (source-only)
alignas(16) unsigned char revstor_326_s_deleteSnapshot[8] asm("s_deleteSnapshot");
// s_getConnectionStatus 0x8bdcb8 B 8 B (source-only)
alignas(16) unsigned char revstor_327_s_getConnectionStatus[8] asm("s_getConnectionStatus");
// s_getPlayerName 0x8bdd60 B 8 B (source-only)
alignas(16) unsigned char revstor_328_s_getPlayerName[8] asm("s_getPlayerName");
// s_incrementAchievement 0x8bdcd0 B 8 B (source-only)
alignas(16) unsigned char revstor_329_s_incrementAchievement[8] asm("s_incrementAchievement");
// s_invitePlayers 0x8bdd78 B 8 B (source-only)
alignas(16) unsigned char revstor_330_s_invitePlayers[8] asm("s_invitePlayers");
// s_leaveRoom 0x8bdd88 B 8 B (source-only)
alignas(16) unsigned char revstor_331_s_leaveRoom[8] asm("s_leaveRoom");
// s_loadFromCloud 0x8bdd20 B 8 B (source-only)
alignas(16) unsigned char revstor_332_s_loadFromCloud[8] asm("s_loadFromCloud");
// s_loadSnapshot 0x8bdd30 B 8 B (source-only)
alignas(16) unsigned char revstor_333_s_loadSnapshot[8] asm("s_loadSnapshot");
// s_loadSnapshotCount 0x8bdd38 B 8 B (source-only)
alignas(16) unsigned char revstor_334_s_loadSnapshotCount[8] asm("s_loadSnapshotCount");
// s_refreshData 0x8bdd00 B 8 B (source-only)
alignas(16) unsigned char revstor_335_s_refreshData[8] asm("s_refreshData");
// s_resolveState 0x8bdd10 B 8 B (source-only)
alignas(16) unsigned char revstor_336_s_resolveState[8] asm("s_resolveState");
// s_saveScreenshot 0x8bdd58 B 8 B (source-only)
alignas(16) unsigned char revstor_337_s_saveScreenshot[8] asm("s_saveScreenshot");
// s_saveSnapshot 0x8bdd40 B 8 B (source-only)
alignas(16) unsigned char revstor_338_s_saveSnapshot[8] asm("s_saveSnapshot");
// s_saveToCloud 0x8bdd18 B 8 B (source-only)
alignas(16) unsigned char revstor_339_s_saveToCloud[8] asm("s_saveToCloud");
// s_sendData 0x8bdd80 B 8 B (source-only)
alignas(16) unsigned char revstor_340_s_sendData[8] asm("s_sendData");
// s_setPopupView 0x8bdd98 B 8 B (source-only)
alignas(16) unsigned char revstor_341_s_setPopupView[8] asm("s_setPopupView");
// s_showAchievementList 0x8bdcb0 B 8 B (source-only)
alignas(16) unsigned char revstor_342_s_showAchievementList[8] asm("s_showAchievementList");
// s_showLeaderboard 0x8bdce0 B 8 B (source-only)
alignas(16) unsigned char revstor_343_s_showLeaderboard[8] asm("s_showLeaderboard");
// s_showLeaderboards 0x8bdcd8 B 8 B (source-only)
alignas(16) unsigned char revstor_344_s_showLeaderboards[8] asm("s_showLeaderboards");
// s_showSignInUI 0x8bdca0 B 8 B (source-only)
alignas(16) unsigned char revstor_345_s_showSignInUI[8] asm("s_showSignInUI");
// s_showSnapshotList 0x8bdd28 B 8 B (source-only)
alignas(16) unsigned char revstor_346_s_showSnapshotList[8] asm("s_showSnapshotList");
// s_signOut 0x8bdca8 B 8 B (source-only)
alignas(16) unsigned char revstor_347_s_signOut[8] asm("s_signOut");
// s_startInvitedGame 0x8bdd70 B 8 B (source-only)
alignas(16) unsigned char revstor_348_s_startInvitedGame[8] asm("s_startInvitedGame");
// s_startQuickGame 0x8bdd68 B 8 B (source-only)
alignas(16) unsigned char revstor_349_s_startQuickGame[8] asm("s_startQuickGame");
// s_submitScore 0x8bdce8 B 8 B (source-only)
alignas(16) unsigned char revstor_350_s_submitScore[8] asm("s_submitScore");
// s_unlockAchievement 0x8bdcc8 B 8 B (source-only)
alignas(16) unsigned char revstor_351_s_unlockAchievement[8] asm("s_unlockAchievement");
// s_updateMuliplayer 0x8bdd90 B 8 B (source-only)
alignas(16) unsigned char revstor_352_s_updateMuliplayer[8] asm("s_updateMuliplayer");
// s_warGameService 0x8bdc90 B 8 B (source-only)
alignas(16) unsigned char revstor_353_s_warGameService[8] asm("s_warGameService");
// s_warGameService_class 0x8bdc98 B 8 B (source-only)
alignas(16) unsigned char revstor_354_s_warGameService_class[8] asm("s_warGameService_class");
// s_warGameService_ctor 0x8bdd08 B 8 B (source-only)
alignas(16) unsigned char revstor_355_s_warGameService_ctor[8] asm("s_warGameService_ctor");
