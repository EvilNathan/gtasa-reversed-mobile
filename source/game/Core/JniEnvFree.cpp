#include "JniEnvFree.h"

// JniEnvFree — reimplemented from the arm64 disassembly of
// the locked target build (SHA-256 12527bfd...c6af11).
// Status: reversed, NOT yet verified on device. Claims are
// TERAMATI unless marked INFERENSI / BELUM TERBUKTI.
//
// All seven bodies are byte-identical except the table
// offset loaded before the indirect call (TERAMATI): build
// the va_list over `...`, then forward
// (this, objOrClass, methodID, va_list) to the matching *V
// slot and return its result untouched. No null check on
// this/functions (quirk kept: a null table crashes, exactly
// like the original ldr x8, [x0] / ldr x8, [x8, #off]).
// INFERENSI: the source was the stock r15c jni.h inline
// bodies (va_start / call *V / va_end); the original shows
// no va_end side effect, which is a no-op on arm64 anyway.

// 0x3366AC: blr functions->CallVoidMethodV (+0x1F0)
void _JNIEnv::CallVoidMethod(jobject obj, jmethodID methodID, ...) {
    std::va_list args;
    va_start(args, methodID);
    functions->CallVoidMethodV(this, obj, methodID, args);
    va_end(args);
}

// 0x336728: blr functions->CallBooleanMethodV (+0x130)
jboolean _JNIEnv::CallBooleanMethod(jobject obj, jmethodID methodID, ...) {
    std::va_list args;
    va_start(args, methodID);
    jboolean result = functions->CallBooleanMethodV(this, obj, methodID, args);
    va_end(args);
    return result;
}

// 0x3367B0: blr functions->CallIntMethodV (+0x190)
jint _JNIEnv::CallIntMethod(jobject obj, jmethodID methodID, ...) {
    std::va_list args;
    va_start(args, methodID);
    jint result = functions->CallIntMethodV(this, obj, methodID, args);
    va_end(args);
    return result;
}

// 0x336FF8: blr functions->CallObjectMethodV (+0x118)
jobject _JNIEnv::CallObjectMethod(jobject obj, jmethodID methodID, ...) {
    std::va_list args;
    va_start(args, methodID);
    jobject result = functions->CallObjectMethodV(this, obj, methodID, args);
    va_end(args);
    return result;
}

// 0x337074: blr functions->CallStaticObjectMethodV (+0x398)
jobject _JNIEnv::CallStaticObjectMethod(jclass clazz, jmethodID methodID, ...) {
    std::va_list args;
    va_start(args, methodID);
    jobject result = functions->CallStaticObjectMethodV(this, clazz, methodID, args);
    va_end(args);
    return result;
}

// 0x3370F0: blr functions->CallFloatMethodV (+0x1C0)
jfloat _JNIEnv::CallFloatMethod(jobject obj, jmethodID methodID, ...) {
    std::va_list args;
    va_start(args, methodID);
    jfloat result = functions->CallFloatMethodV(this, obj, methodID, args);
    va_end(args);
    return result;
}

// 0x33716C: blr functions->NewObjectV (+0xE8)
jobject _JNIEnv::NewObject(jclass clazz, jmethodID methodID, ...) {
    std::va_list args;
    va_start(args, methodID);
    jobject result = functions->NewObjectV(this, clazz, methodID, args);
    va_end(args);
    return result;
}
