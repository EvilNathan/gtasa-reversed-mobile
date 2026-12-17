#pragma once

#include "../../core/Types.h" // uint8/int32, VALIDATE_*

#include <cstdarg> // std::va_list

// JniEnvFree — the 7 variadic _JNIEnv wrappers from the NDK
// r15c jni.h inlined into the game (ledger scope=game,
// status != reversed, source_file_dwarf contains
// 'AndNSight/C:/NVPACK/android-ndk-r15c/sysroot/usr/include/jni.h'),
// reimplemented in JniEnvFree.cpp from the arm64 disassembly
// of the locked target (libGTASA.so SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11,
// verified). Status: reversed, NOT verified on device.
// Claims are TERAMATI (disassembly/DWARF of the locked build)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Do NOT include the NDK <jni.h> in the same TU: these are
// our own minimal definitions (names chosen so the mangling
// matches the ledger exactly), and the real header would
// clash with them.
//
// Every body is the same 124-byte shape (TERAMATI): build a
// va_list over the variadic arguments (arm64 register save
// area x3..x7 / q0..q7, __gr_offs=-0x28, __vr_offs=-0x80),
// copy it to a second local, then
//   return functions->XxxV(this, objOrClass, methodID, copy);
// No null check on this/functions and no va_end side effect
// (TERAMATI; quirks kept). The table offsets below are read
// from the disassembly (ldr x8, [x8, #off]) and cross-checked
// against the DWARF DW_AT_data_member_location of each *V
// member of JNINativeInterface_ — both agree (TERAMATI).

// DWARF: _jobject class, byte_size 1, jni.h:47 (TERAMATI).
class _jobject {};
VALIDATE_SIZE(_jobject, 0x1);

// DWARF: _jclass only seen as a declaration (TERAMATI);
// r15c jni.h derives it from _jobject (INFERENSI), which
// also gives byte_size 1. Only ever used via pointer here.
class _jclass : public _jobject {};
VALIDATE_SIZE(_jclass, 0x1);

// DWARF: _jmethodID declaration only (TERAMATI) — opaque.
struct _jmethodID;

// DWARF typedefs (TERAMATI): jboolean=uint8_t, jint=int32_t,
// jfloat=float, jobject=_jobject*, jclass=_jclass*,
// jmethodID=_jmethodID*.
using jboolean = uint8;
using jint = int32;
using jfloat = float;
using jobject = _jobject*;
using jclass = _jclass*;
using jmethodID = _jmethodID*;

struct _JNIEnv;

// Minimal JNINativeInterface_: only the seven *V slots these
// wrappers dispatch through, at their observed offsets, with
// padding for everything else. The full table size is
// BELUM TERBUKTI (not needed by these functions), so no
// VALIDATE_SIZE — offsets are pinned instead.
struct JNINativeInterface_ {
    uint8 reserved0[0xE8];
    jobject (*NewObjectV)(_JNIEnv*, jclass, jmethodID, std::va_list); // 0xE8
    uint8 reserved1[0x118 - 0xF0];
    jobject (*CallObjectMethodV)(_JNIEnv*, jobject, jmethodID, std::va_list); // 0x118
    uint8 reserved2[0x130 - 0x120];
    jboolean (*CallBooleanMethodV)(_JNIEnv*, jobject, jmethodID, std::va_list); // 0x130
    uint8 reserved3[0x190 - 0x138];
    jint (*CallIntMethodV)(_JNIEnv*, jobject, jmethodID, std::va_list); // 0x190
    uint8 reserved4[0x1C0 - 0x198];
    jfloat (*CallFloatMethodV)(_JNIEnv*, jobject, jmethodID, std::va_list); // 0x1C0
    uint8 reserved5[0x1F0 - 0x1C8];
    void (*CallVoidMethodV)(_JNIEnv*, jobject, jmethodID, std::va_list); // 0x1F0
    uint8 reserved6[0x398 - 0x1F8];
    jobject (*CallStaticObjectMethodV)(_JNIEnv*, jclass, jmethodID, std::va_list); // 0x398
};
VALIDATE_OFFSET(JNINativeInterface_, NewObjectV, 0xE8);
VALIDATE_OFFSET(JNINativeInterface_, CallObjectMethodV, 0x118);
VALIDATE_OFFSET(JNINativeInterface_, CallBooleanMethodV, 0x130);
VALIDATE_OFFSET(JNINativeInterface_, CallIntMethodV, 0x190);
VALIDATE_OFFSET(JNINativeInterface_, CallFloatMethodV, 0x1C0);
VALIDATE_OFFSET(JNINativeInterface_, CallVoidMethodV, 0x1F0);
VALIDATE_OFFSET(JNINativeInterface_, CallStaticObjectMethodV, 0x398);

// DWARF: _JNIEnv struct, byte_size 8, jni.h:491 (TERAMATI) —
// the single `functions` table pointer at offset 0, which is
// what every wrapper loads first (ldr x8, [x0], TERAMATI).
struct _JNIEnv {
    const JNINativeInterface_* functions;

    // 0x3366AC, size 124 -> functions->CallVoidMethodV (+0x1F0)
    void CallVoidMethod(jobject obj, jmethodID methodID, ...);
    // 0x336728, size 124 -> functions->CallBooleanMethodV (+0x130)
    jboolean CallBooleanMethod(jobject obj, jmethodID methodID, ...);
    // 0x3367B0, size 124 -> functions->CallIntMethodV (+0x190)
    jint CallIntMethod(jobject obj, jmethodID methodID, ...);
    // 0x336FF8, size 124 -> functions->CallObjectMethodV (+0x118)
    jobject CallObjectMethod(jobject obj, jmethodID methodID, ...);
    // 0x337074, size 124 -> functions->CallStaticObjectMethodV (+0x398)
    jobject CallStaticObjectMethod(jclass clazz, jmethodID methodID, ...);
    // 0x3370F0, size 124 -> functions->CallFloatMethodV (+0x1C0)
    jfloat CallFloatMethod(jobject obj, jmethodID methodID, ...);
    // 0x33716C, size 124 -> functions->NewObjectV (+0xE8)
    jobject NewObject(jclass clazz, jmethodID methodID, ...);
};
VALIDATE_SIZE(_JNIEnv, 0x8);
VALIDATE_OFFSET(_JNIEnv, functions, 0x0);
