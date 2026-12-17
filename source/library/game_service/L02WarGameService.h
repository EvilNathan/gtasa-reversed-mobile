#pragma once

#include <cstddef>
#include <pthread.h>

#include "../../core/Types.h" // VALIDATE_SIZE/OFFSET

// L02WarGameService — original war_game_service.cpp
// (AndNSight/C:/Projects/OSWrapper/OS_AND/BUILD/jnilibs/
// war_game_service/war_game_service.cpp, DWARF decl_file).
// All 42 ledger symbols of chunk L02_game_service
// (0x3237A0..0x334AB4 range, see .cpp per-function addresses)
// reimplemented from the arm64 disassembly + DWARF of
// libGTASA.so SHA-256 ab39a4ce...073355.
// Status: reversed, NOT verified (verified only by Farhan
// after a real-device test).
// Claims are TERAMATI (disassembly/relocations/symtab/DWARF)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Shape of the TU (TERAMATI): every WarGameService_*/AND_*
// entry first runs WarGameService_EnsureInitialized inlined
// (lazy NewObject(s_warGameService_class, s_warGameService_ctor,
// s_event_globalThiz) + NewGlobalRef into s_warGameService),
// then fetches NVThreadGetCurrentJNIEnv() again and calls one
// Java method on s_warGameService through a cached jmethodID
// global. After the call a CHECK_JNI_EXCEPTION(line) macro
// runs: if ExceptionCheck() then
// __android_log_print(3, "OSWrapper",
//                     "JNI Exception (line %d):", line)
// and ExceptionDescribe(). The exception is NEVER cleared
// (quirk, TERAMATI: no ExceptionClear slot 0x88 anywhere in
// the chunk), so a pending exception stays pending.
// EnsureInitialized's own check is line 200 in every caller.
// Here the inlined copy is a plain call to
// WarGameService_EnsureInitialized (same observable order).
//
// Quirks preserved (TERAMATI, details in .cpp):
// - EnsureInitialized stores the local ref into
//   s_warGameService, then overwrites it with the global ref;
//   the local ref is never deleted.
// - DeleteLocalRef vs exception-check order differs per
//   function (some delete first, SaveSnapshot/DeleteSnapshot/
//   SaveScreenshot check first); kept per function.
// - GameServiceExists/GetConnectionStatus return
//   (jboolean == 1), so any other nonzero byte reads false.
// - GetPlayerName returns the literal "default" when Java
//   returns null, else a malloc'd strncpy copy (caller frees,
//   INFERENSI); the jstring local ref leaks.
// - SaveSnapshot passes its last int sign-extended as a
//   64-bit (jlong) Java argument.
// - notifySignInChange stores (value == 1) into s_isSignedIn.
// - notifySnapshotLoading sets its pending flag WITHOUT the
//   gameServiceMutex every sibling takes.
// - notifyStateLoaded with status != 0 drops the copied data
//   (leaks it) and stores nothing; the second int parameter
//   is unused. notifyStateConflict's int parameter is unused
//   too, and s_conflictHandler is called with no null check.
// - Old s_loadedData/s_snapshotData buffers are delete[]'d
//   only when the pending flag is still 1 (else they leak).
// - Java_..._WarGameSerice_notifyConflict (typo in the
//   original symbol) copies both byte arrays into new[]
//   buffers and then discards them: no handler call, no
//   store, buffers leak.
// - notifyLeaderboardQuery never releases the float array
//   elements and runs the exception check twice (lines 696
//   and 700).
// - WarGameServiceInit is a bare ret (empty body).
//
// shortcut: the originally file-local statics (s_isSignedIn,
// s_loadedData, ...) are given external linkage here so host
// tests and the integrator can observe them; make them static
// again once a consumer TU owns the pending-flag polling.

// ---- minimal JNI types (names TERAMATI from mangling) ------
struct _jobject { virtual ~_jobject() = default; };
struct _jclass : _jobject {};
struct _jstring : _jobject {};
struct _jarray : _jobject {};
struct _jobjectArray : _jarray {};
struct _jbooleanArray : _jarray {};
struct _jbyteArray : _jarray {};
struct _jintArray : _jarray {};
struct _jfloatArray : _jarray {};
struct _jmethodID;
struct _JNIEnv;

// JNINativeInterface layout: only the slots this chunk calls
// are typed; the rest are named padding so offsets match the
// real table (TERAMATI vtable offsets in disassembly, slot
// order cross-checked against NDK jni.h).
struct JNINativeInterface_ {
    void* reserved0;
    void* reserved1;
    void* reserved2;
    void* reserved3;
    void* unused_GetVersion; // 0x20
    void* unused_DefineClass; // 0x28
    void* unused_FindClass; // 0x30
    void* unused_FromReflectedMethod; // 0x38
    void* unused_FromReflectedField; // 0x40
    void* unused_ToReflectedMethod; // 0x48
    void* unused_GetSuperclass; // 0x50
    void* unused_IsAssignableFrom; // 0x58
    void* unused_ToReflectedField; // 0x60
    void* unused_Throw; // 0x68
    void* unused_ThrowNew; // 0x70
    void* unused_ExceptionOccurred; // 0x78
    void (*ExceptionDescribe)(_JNIEnv*); // 0x80
    void* unused_ExceptionClear; // 0x88
    void* unused_FatalError; // 0x90
    void* unused_PushLocalFrame; // 0x98
    void* unused_PopLocalFrame; // 0xa0
    _jobject* (*NewGlobalRef)(_JNIEnv*, _jobject*); // 0xa8
    void (*DeleteGlobalRef)(_JNIEnv*, _jobject*); // 0xb0
    void (*DeleteLocalRef)(_JNIEnv*, _jobject*); // 0xb8
    void* unused_IsSameObject; // 0xc0
    void* unused_NewLocalRef; // 0xc8
    void* unused_EnsureLocalCapacity; // 0xd0
    void* unused_AllocObject; // 0xd8
    void* unused_NewObject; // 0xe0
    void* unused_NewObjectV; // 0xe8
    void* unused_NewObjectA; // 0xf0
    void* unused_GetObjectClass; // 0xf8
    void* unused_IsInstanceOf; // 0x100
    void* unused_GetMethodID; // 0x108
    void* unused_CallObjectMethod; // 0x110
    void* unused_CallObjectMethodV; // 0x118
    void* unused_CallObjectMethodA; // 0x120
    void* unused_CallBooleanMethod; // 0x128
    void* unused_CallBooleanMethodV; // 0x130
    void* unused_CallBooleanMethodA; // 0x138
    void* unused_CallByteMethod; // 0x140
    void* unused_CallByteMethodV; // 0x148
    void* unused_CallByteMethodA; // 0x150
    void* unused_CallCharMethod; // 0x158
    void* unused_CallCharMethodV; // 0x160
    void* unused_CallCharMethodA; // 0x168
    void* unused_CallShortMethod; // 0x170
    void* unused_CallShortMethodV; // 0x178
    void* unused_CallShortMethodA; // 0x180
    void* unused_CallIntMethod; // 0x188
    void* unused_CallIntMethodV; // 0x190
    void* unused_CallIntMethodA; // 0x198
    void* unused_CallLongMethod; // 0x1a0
    void* unused_CallLongMethodV; // 0x1a8
    void* unused_CallLongMethodA; // 0x1b0
    void* unused_CallFloatMethod; // 0x1b8
    void* unused_CallFloatMethodV; // 0x1c0
    void* unused_CallFloatMethodA; // 0x1c8
    void* unused_CallDoubleMethod; // 0x1d0
    void* unused_CallDoubleMethodV; // 0x1d8
    void* unused_CallDoubleMethodA; // 0x1e0
    void* unused_CallVoidMethod; // 0x1e8
    void* unused_CallVoidMethodV; // 0x1f0
    void* unused_CallVoidMethodA; // 0x1f8
    void* unused_CallNonvirtualObjectMethod; // 0x200
    void* unused_CallNonvirtualObjectMethodV; // 0x208
    void* unused_CallNonvirtualObjectMethodA; // 0x210
    void* unused_CallNonvirtualBooleanMethod; // 0x218
    void* unused_CallNonvirtualBooleanMethodV; // 0x220
    void* unused_CallNonvirtualBooleanMethodA; // 0x228
    void* unused_CallNonvirtualByteMethod; // 0x230
    void* unused_CallNonvirtualByteMethodV; // 0x238
    void* unused_CallNonvirtualByteMethodA; // 0x240
    void* unused_CallNonvirtualCharMethod; // 0x248
    void* unused_CallNonvirtualCharMethodV; // 0x250
    void* unused_CallNonvirtualCharMethodA; // 0x258
    void* unused_CallNonvirtualShortMethod; // 0x260
    void* unused_CallNonvirtualShortMethodV; // 0x268
    void* unused_CallNonvirtualShortMethodA; // 0x270
    void* unused_CallNonvirtualIntMethod; // 0x278
    void* unused_CallNonvirtualIntMethodV; // 0x280
    void* unused_CallNonvirtualIntMethodA; // 0x288
    void* unused_CallNonvirtualLongMethod; // 0x290
    void* unused_CallNonvirtualLongMethodV; // 0x298
    void* unused_CallNonvirtualLongMethodA; // 0x2a0
    void* unused_CallNonvirtualFloatMethod; // 0x2a8
    void* unused_CallNonvirtualFloatMethodV; // 0x2b0
    void* unused_CallNonvirtualFloatMethodA; // 0x2b8
    void* unused_CallNonvirtualDoubleMethod; // 0x2c0
    void* unused_CallNonvirtualDoubleMethodV; // 0x2c8
    void* unused_CallNonvirtualDoubleMethodA; // 0x2d0
    void* unused_CallNonvirtualVoidMethod; // 0x2d8
    void* unused_CallNonvirtualVoidMethodV; // 0x2e0
    void* unused_CallNonvirtualVoidMethodA; // 0x2e8
    void* unused_GetFieldID; // 0x2f0
    void* unused_GetObjectField; // 0x2f8
    void* unused_GetBooleanField; // 0x300
    void* unused_GetByteField; // 0x308
    void* unused_GetCharField; // 0x310
    void* unused_GetShortField; // 0x318
    void* unused_GetIntField; // 0x320
    void* unused_GetLongField; // 0x328
    void* unused_GetFloatField; // 0x330
    void* unused_GetDoubleField; // 0x338
    void* unused_SetObjectField; // 0x340
    void* unused_SetBooleanField; // 0x348
    void* unused_SetByteField; // 0x350
    void* unused_SetCharField; // 0x358
    void* unused_SetShortField; // 0x360
    void* unused_SetIntField; // 0x368
    void* unused_SetLongField; // 0x370
    void* unused_SetFloatField; // 0x378
    void* unused_SetDoubleField; // 0x380
    void* unused_GetStaticMethodID; // 0x388
    void* unused_CallStaticObjectMethod; // 0x390
    void* unused_CallStaticObjectMethodV; // 0x398
    void* unused_CallStaticObjectMethodA; // 0x3a0
    void* unused_CallStaticBooleanMethod; // 0x3a8
    void* unused_CallStaticBooleanMethodV; // 0x3b0
    void* unused_CallStaticBooleanMethodA; // 0x3b8
    void* unused_CallStaticByteMethod; // 0x3c0
    void* unused_CallStaticByteMethodV; // 0x3c8
    void* unused_CallStaticByteMethodA; // 0x3d0
    void* unused_CallStaticCharMethod; // 0x3d8
    void* unused_CallStaticCharMethodV; // 0x3e0
    void* unused_CallStaticCharMethodA; // 0x3e8
    void* unused_CallStaticShortMethod; // 0x3f0
    void* unused_CallStaticShortMethodV; // 0x3f8
    void* unused_CallStaticShortMethodA; // 0x400
    void* unused_CallStaticIntMethod; // 0x408
    void* unused_CallStaticIntMethodV; // 0x410
    void* unused_CallStaticIntMethodA; // 0x418
    void* unused_CallStaticLongMethod; // 0x420
    void* unused_CallStaticLongMethodV; // 0x428
    void* unused_CallStaticLongMethodA; // 0x430
    void* unused_CallStaticFloatMethod; // 0x438
    void* unused_CallStaticFloatMethodV; // 0x440
    void* unused_CallStaticFloatMethodA; // 0x448
    void* unused_CallStaticDoubleMethod; // 0x450
    void* unused_CallStaticDoubleMethodV; // 0x458
    void* unused_CallStaticDoubleMethodA; // 0x460
    void* unused_CallStaticVoidMethod; // 0x468
    void* unused_CallStaticVoidMethodV; // 0x470
    void* unused_CallStaticVoidMethodA; // 0x478
    void* unused_GetStaticFieldID; // 0x480
    void* unused_GetStaticObjectField; // 0x488
    void* unused_GetStaticBooleanField; // 0x490
    void* unused_GetStaticByteField; // 0x498
    void* unused_GetStaticCharField; // 0x4a0
    void* unused_GetStaticShortField; // 0x4a8
    void* unused_GetStaticIntField; // 0x4b0
    void* unused_GetStaticLongField; // 0x4b8
    void* unused_GetStaticFloatField; // 0x4c0
    void* unused_GetStaticDoubleField; // 0x4c8
    void* unused_SetStaticObjectField; // 0x4d0
    void* unused_SetStaticBooleanField; // 0x4d8
    void* unused_SetStaticByteField; // 0x4e0
    void* unused_SetStaticCharField; // 0x4e8
    void* unused_SetStaticShortField; // 0x4f0
    void* unused_SetStaticIntField; // 0x4f8
    void* unused_SetStaticLongField; // 0x500
    void* unused_SetStaticFloatField; // 0x508
    void* unused_SetStaticDoubleField; // 0x510
    void* unused_NewString; // 0x518
    void* unused_GetStringLength; // 0x520
    void* unused_GetStringChars; // 0x528
    void* unused_ReleaseStringChars; // 0x530
    _jstring* (*NewStringUTF)(_JNIEnv*, const char*); // 0x538
    void* unused_GetStringUTFLength; // 0x540
    const char* (*GetStringUTFChars)(_JNIEnv*, _jstring*, unsigned char*); // 0x548
    void (*ReleaseStringUTFChars)(_JNIEnv*, _jstring*, const char*); // 0x550
    int (*GetArrayLength)(_JNIEnv*, _jarray*); // 0x558
    void* unused_NewObjectArray; // 0x560
    _jobject* (*GetObjectArrayElement)(_JNIEnv*, _jobjectArray*, int); // 0x568
    void* unused_SetObjectArrayElement; // 0x570
    void* unused_NewBooleanArray; // 0x578
    _jbyteArray* (*NewByteArray)(_JNIEnv*, int); // 0x580
    void* unused_NewCharArray; // 0x588
    void* unused_NewShortArray; // 0x590
    void* unused_NewIntArray; // 0x598
    void* unused_NewLongArray; // 0x5a0
    void* unused_NewFloatArray; // 0x5a8
    void* unused_NewDoubleArray; // 0x5b0
    unsigned char* (*GetBooleanArrayElements)(_JNIEnv*, _jbooleanArray*, unsigned char*); // 0x5b8
    void* unused_GetByteArrayElements; // 0x5c0
    void* unused_GetCharArrayElements; // 0x5c8
    void* unused_GetShortArrayElements; // 0x5d0
    int* (*GetIntArrayElements)(_JNIEnv*, _jintArray*, unsigned char*); // 0x5d8
    void* unused_GetLongArrayElements; // 0x5e0
    float* (*GetFloatArrayElements)(_JNIEnv*, _jfloatArray*, unsigned char*); // 0x5e8
    void* unused_GetDoubleArrayElements; // 0x5f0
    void (*ReleaseBooleanArrayElements)(_JNIEnv*, _jbooleanArray*, unsigned char*, int); // 0x5f8
    void* unused_ReleaseByteArrayElements; // 0x600
    void* unused_ReleaseCharArrayElements; // 0x608
    void* unused_ReleaseShortArrayElements; // 0x610
    void (*ReleaseIntArrayElements)(_JNIEnv*, _jintArray*, int*, int); // 0x618
    void* unused_ReleaseLongArrayElements; // 0x620
    void* unused_ReleaseFloatArrayElements; // 0x628
    void* unused_ReleaseDoubleArrayElements; // 0x630
    void* unused_GetBooleanArrayRegion; // 0x638
    void (*GetByteArrayRegion)(_JNIEnv*, _jbyteArray*, int, int, signed char*); // 0x640
    void* unused_GetCharArrayRegion; // 0x648
    void* unused_GetShortArrayRegion; // 0x650
    void* unused_GetIntArrayRegion; // 0x658
    void* unused_GetLongArrayRegion; // 0x660
    void* unused_GetFloatArrayRegion; // 0x668
    void* unused_GetDoubleArrayRegion; // 0x670
    void* unused_SetBooleanArrayRegion; // 0x678
    void (*SetByteArrayRegion)(_JNIEnv*, _jbyteArray*, int, int, const signed char*); // 0x680
    void* unused_SetCharArrayRegion; // 0x688
    void* unused_SetShortArrayRegion; // 0x690
    void* unused_SetIntArrayRegion; // 0x698
    void* unused_SetLongArrayRegion; // 0x6a0
    void* unused_SetFloatArrayRegion; // 0x6a8
    void* unused_SetDoubleArrayRegion; // 0x6b0
    void* unused_RegisterNatives; // 0x6b8
    void* unused_UnregisterNatives; // 0x6c0
    void* unused_MonitorEnter; // 0x6c8
    void* unused_MonitorExit; // 0x6d0
    void* unused_GetJavaVM; // 0x6d8
    void* unused_GetStringRegion; // 0x6e0
    void* unused_GetStringUTFRegion; // 0x6e8
    void* unused_GetPrimitiveArrayCritical; // 0x6f0
    void* unused_ReleasePrimitiveArrayCritical; // 0x6f8
    void* unused_GetStringCritical; // 0x700
    void* unused_ReleaseStringCritical; // 0x708
    void* unused_NewWeakGlobalRef; // 0x710
    void* unused_DeleteWeakGlobalRef; // 0x718
    unsigned char (*ExceptionCheck)(_JNIEnv*); // 0x720
};

struct _JNIEnv {
    const JNINativeInterface_* functions;

    // Variadic wrappers: in the original these are the jni.h
    // C++ members, reached through the PLT (TERAMATI
    // relocations _ZN7_JNIEnv9NewObject... etc.), so they stay
    // declared-not-defined here; the integrator/test supplies
    // them (on Android they come from jni.h itself).
    _jobject* NewObject(_jclass* clazz, _jmethodID* methodID, ...);
    void CallVoidMethod(_jobject* obj, _jmethodID* methodID, ...);
    unsigned char CallBooleanMethod(_jobject* obj,
                                    _jmethodID* methodID, ...);
    _jobject* CallObjectMethod(_jobject* obj,
                               _jmethodID* methodID, ...);

    // Direct vtable calls (TERAMATI blr through these slots).
    void ExceptionDescribe() { functions->ExceptionDescribe(this); }
    _jobject* NewGlobalRef(_jobject* obj) {
        return functions->NewGlobalRef(this, obj);
    }
    void DeleteGlobalRef(_jobject* obj) {
        functions->DeleteGlobalRef(this, obj);
    }
    void DeleteLocalRef(_jobject* obj) {
        functions->DeleteLocalRef(this, obj);
    }
    _jstring* NewStringUTF(const char* str) {
        return functions->NewStringUTF(this, str);
    }
    const char* GetStringUTFChars(_jstring* str,
                                  unsigned char* isCopy) {
        return functions->GetStringUTFChars(this, str, isCopy);
    }
    void ReleaseStringUTFChars(_jstring* str, const char* chars) {
        functions->ReleaseStringUTFChars(this, str, chars);
    }
    int GetArrayLength(_jarray* array) {
        return functions->GetArrayLength(this, array);
    }
    _jobject* GetObjectArrayElement(_jobjectArray* array,
                                    int index) {
        return functions->GetObjectArrayElement(this, array, index);
    }
    _jbyteArray* NewByteArray(int length) {
        return functions->NewByteArray(this, length);
    }
    unsigned char* GetBooleanArrayElements(
        _jbooleanArray* array, unsigned char* isCopy) {
        return functions->GetBooleanArrayElements(this, array,
                                                  isCopy);
    }
    int* GetIntArrayElements(_jintArray* array,
                             unsigned char* isCopy) {
        return functions->GetIntArrayElements(this, array, isCopy);
    }
    float* GetFloatArrayElements(_jfloatArray* array,
                                 unsigned char* isCopy) {
        return functions->GetFloatArrayElements(this, array,
                                                isCopy);
    }
    void ReleaseBooleanArrayElements(_jbooleanArray* array,
                                     unsigned char* elems,
                                     int mode) {
        functions->ReleaseBooleanArrayElements(this, array, elems,
                                               mode);
    }
    void ReleaseIntArrayElements(_jintArray* array, int* elems,
                                 int mode) {
        functions->ReleaseIntArrayElements(this, array, elems,
                                           mode);
    }
    void GetByteArrayRegion(_jbyteArray* array, int start,
                            int len, signed char* buf) {
        functions->GetByteArrayRegion(this, array, start, len,
                                      buf);
    }
    void SetByteArrayRegion(_jbyteArray* array, int start,
                            int len, const signed char* buf) {
        functions->SetByteArrayRegion(this, array, start, len,
                                      buf);
    }
    unsigned char ExceptionCheck() {
        return functions->ExceptionCheck(this);
    }
};

VALIDATE_OFFSET(JNINativeInterface_, ExceptionDescribe, 0x80);
VALIDATE_OFFSET(JNINativeInterface_, NewGlobalRef, 0xa8);
VALIDATE_OFFSET(JNINativeInterface_, ExceptionCheck, 0x720);

// Stored cloud/snapshot payload (s_loadedData 0x8B4FC0 and
// s_snapshotData 0x8B4FE0, both 24 bytes in symtab; field
// offsets TERAMATI from the notify stores). Field names
// INFERENSI: snapshot stores hasData=(data != nullptr),
// loaded always stores 0 in the first byte (quirk).
struct WarGameServiceData {
    bool hasData;        // +0x0
    unsigned char* data; // +0x8
    long size;           // +0x10 (sign-extended jint)
};
VALIDATE_SIZE(WarGameServiceData, 0x18);
VALIDATE_OFFSET(WarGameServiceData, data, 0x8);
VALIDATE_OFFSET(WarGameServiceData, size, 0x10);

// s_conflictHandler signature INFERENSI from the call site
// (and matches AND_OnStateConflict 0x324E24's mangling
// PhiS_iPS_Pi, the likely registered handler).
using WarGameServiceConflictHandler =
    void (*)(unsigned char* localData, int localSize,
             unsigned char* serverData, int serverSize,
             unsigned char** resolvedData, int* resolvedSize);

// ---- globals defined in other TUs (addresses TERAMATI) -----
extern _jobject* s_warGameService;        // 0x8BDC90
extern _jclass* s_warGameService_class;   // 0x8BDC98
extern _jmethodID* s_warGameService_ctor; // 0x8BDD08
extern _jobject* s_event_globalThiz;      // 0x8B60C0 (static
                                          // in its own TU)
extern pthread_mutex_t* gameServiceMutex; // 0x8B4F88

extern _jmethodID* s_showSignInUI;        // 0x8BDCA0
extern _jmethodID* s_signOut;             // 0x8BDCA8
extern _jmethodID* s_showAchievementList; // 0x8BDCB0
extern _jmethodID* s_getConnectionStatus; // 0x8BDCB8
extern _jmethodID* s_GameServiceExists;   // 0x8BDCC0
extern _jmethodID* s_unlockAchievement;   // 0x8BDCC8
extern _jmethodID* s_incrementAchievement;// 0x8BDCD0
extern _jmethodID* s_showLeaderboards;    // 0x8BDCD8
extern _jmethodID* s_showLeaderboard;     // 0x8BDCE0
extern _jmethodID* s_submitScore;         // 0x8BDCE8
extern _jmethodID* s_SubmitLeaderboardQueryMethod; // 0x8BDCF0
extern _jmethodID* s_CancelLeaderboardQueryMethod; // 0x8BDCF8
extern _jmethodID* s_refreshData;         // 0x8BDD00
extern _jmethodID* s_resolveState;        // 0x8BDD10
extern _jmethodID* s_saveToCloud;         // 0x8BDD18
extern _jmethodID* s_loadFromCloud;       // 0x8BDD20
extern _jmethodID* s_showSnapshotList;    // 0x8BDD28
extern _jmethodID* s_loadSnapshot;        // 0x8BDD30
extern _jmethodID* s_loadSnapshotCount;   // 0x8BDD38
extern _jmethodID* s_saveSnapshot;        // 0x8BDD40
extern _jmethodID* s_deleteSnapshot;      // 0x8BDD48
extern _jmethodID* s_deleteAllSnapshots;  // 0x8BDD50
extern _jmethodID* s_saveScreenshot;      // 0x8BDD58
extern _jmethodID* s_getPlayerName;       // 0x8BDD60
extern _jmethodID* s_startQuickGame;      // 0x8BDD68
extern _jmethodID* s_startInvitedGame;    // 0x8BDD70
extern _jmethodID* s_invitePlayers;       // 0x8BDD78
extern _jmethodID* s_sendData;            // 0x8BDD80
extern _jmethodID* s_leaveRoom;           // 0x8BDD88
extern _jmethodID* s_updateMuliplayer;    // 0x8BDD90
extern _jmethodID* s_setPopupView;        // 0x8BDD98

// ---- file-local state of the original TU -------------------
// (external linkage here, see shortcut note above; addresses
// TERAMATI from symtab _ZL symbols)
extern WarGameServiceConflictHandler s_conflictHandler; // 0x8B4FB0
extern bool s_isSignedIn;                  // 0x8B4FB8
extern bool s_isPendingSignInChange;       // 0x8B4FB9
extern bool s_isPendingSignInFailed;       // 0x8B4FBA
extern bool s_isPendingLoadCompleteNotification; // 0x8B4FBC
extern WarGameServiceData s_loadedData;    // 0x8B4FC0
extern bool s_isPendingSnapshotLoadingNotification;  // 0x8B4FD8
extern bool s_isPendingSnapshotSelectedNotification; // 0x8B4FD9
extern WarGameServiceData s_snapshotData;  // 0x8B4FE0
extern int s_snapshotCount;                // 0x85DC7C

// ---- the 42 functions of chunk L02 -------------------------
void WarGameService_EnsureInitialized();   // 0x3237A0
void WarGameService_ShowSignInUI();        // 0x323864
void WarGameService_SignOut();             // 0x32399C
bool WarGameService_GameServiceExists();   // 0x323AC4
bool WarGameService_GetConnectionStatus(); // 0x323BF0
void WarGameService_ShowAchievementList(); // 0x323D8C
void WarGameService_UnlockAchievement(const char* id); // 0x323F44
void WarGameService_IncrementAchievement(const char* id,
                                         int amount); // 0x324210
void WarGameService_RefreshData(bool force);          // 0x324638
void WarGameService_ShowLeaderboards();               // 0x324770
void WarGameService_ShowLeaderboard(const char* id);  // 0x324894
void WarGameService_SubmitScore(const char* id,
                                long long score);     // 0x3249F8
void WarGameService_SaveToCloud(const unsigned char* data,
                                int size);            // 0x324B64
void WarGameService_LoadFromCloud();                  // 0x324CF8
void WarGameService_SaveSnapshot(const char* name,
                                 const char* description,
                                 const unsigned char* data,
                                 int size,
                                 int playedTime);     // 0x324EC8
void WarGameService_ShowSnapshotList();               // 0x3250C0
void WarGameService_LoadSnapshot();                   // 0x3251E4
void WarGameService_LoadSnapshotCount();              // 0x325308
void WarGameService_DeleteSnapshot(const char* name); // 0x32542C
void WarGameService_DeleteAllSnapshots();             // 0x325580
void WarGameService_CancelLeaderboardQuery(int id);   // 0x325928
void WarGameService_SubmitLeaderboardQuery(
    const char* id, int start, int count, int timeSpan,
    bool friendsOnly, bool ascending);                // 0x325A68
void WarGameService_SaveScreenshot(const unsigned char* data,
                                   int size);         // 0x325DD8
const char* WarGameService_GetPlayerName();           // 0x325F7C

void WarGameServiceInit(_JNIEnv* env);                // 0x333908
void AND_StartInvitedGame(bool host);                 // 0x33390C
void AND_StartQuickGame();                            // 0x333A40
void AND_SetPopupView();                              // 0x333B60
void AND_LeaveRoom();                                 // 0x333C80
void AND_UpdateMuliplayer();                          // 0x333DA0
void AND_InvitePLayers();                             // 0x333EC0
void AND_SendData(const char* playerId,
                  const unsigned char* data, unsigned int size,
                  bool reliable);                     // 0x333FE0

void WarGameService_notifySignInChange(
    _JNIEnv* env, _jobject* thiz, unsigned char signedIn);
                                                      // 0x3341B8
void WarGameService_notifySignInFailed(_JNIEnv* env,
                                       _jobject* thiz);
                                                      // 0x334204
void WarGameService_notifyAchievementsLoaded(
    _JNIEnv* env, _jobject* thiz, _jobjectArray* ids,
    _jbooleanArray* unlocked, _jintArray* currentSteps,
    _jintArray* totalSteps);                          // 0x334244
void WarGameService_notifyStateConflict(
    _JNIEnv* env, _jobject* thiz, int key, _jstring* name,
    _jbyteArray* localData, _jbyteArray* serverData);
                                                      // 0x3344DC
void WarGameService_notifyStateLoaded(
    _JNIEnv* env, _jobject* thiz, int status, int unused,
    _jbyteArray* data);                               // 0x33468C
void Java_com_wardrumstudios_utils_WarGameSerice_notifyConflict(
    _JNIEnv* env, _jobject* thiz, _jbyteArray* localData,
    _jbyteArray* serverData);                         // 0x3347C8
void WarGameService_notifySnapshotLoading(_JNIEnv* env,
                                          _jobject* thiz);
                                                      // 0x3348CC
void WarGameService_notifySnapshotSelected(
    _JNIEnv* env, _jobject* thiz, _jbyteArray* data);
                                                      // 0x3348DC
void WarGameService_notifySnapshotCountLoaded(
    _JNIEnv* env, _jobject* thiz, int count);         // 0x334A18
void WarGameService_notifyLeaderboardQuery(
    _JNIEnv* env, _jobject* thiz, int id,
    _jfloatArray* scores, _jobjectArray* names);      // 0x334AB4
