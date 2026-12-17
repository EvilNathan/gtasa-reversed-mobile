// Host tests for the 7 variadic _JNIEnv wrappers
// (JniEnvFree, reversed, not device-verified). A fake
// JNINativeInterface_ table records what each wrapper
// forwards (this / obj-or-class / methodID / va_list
// contents) and returns a sentinel, so both the dispatch
// slot and the argument forwarding are checked. The table
// offsets themselves are pinned at compile time by the
// VALIDATE_OFFSETs in JniEnvFree.h. No libc/libm/std::/
// vtable/typeinfo stubs: only the fake table above.

#undef NDEBUG
#include "../source/game/Core/JniEnvFree.h"

#include <cstdarg>
#include <cstdio>

static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,     \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)

// What the last fake *V entry received. Every wrapper test
// passes (int 42, double 2.5, const char* "x") as the
// variadic tail — note float would be promoted to double.
static _JNIEnv* seenEnv;
static void* seenObj;
static jmethodID seenMethod;
static int seenInt;
static double seenDouble;
static const char* seenStr;
static int seenCalls;

static void record(_JNIEnv* env, void* obj, jmethodID method,
                   std::va_list args) {
    seenEnv = env;
    seenObj = obj;
    seenMethod = method;
    seenInt = va_arg(args, int);
    seenDouble = va_arg(args, double);
    seenStr = va_arg(args, const char*);
    seenCalls++;
}

struct _jmethodID {}; // complete the opaque type for a sentinel
static _jobject sentinelObj;
static _jclass sentinelClass;
static _jmethodID sentinelMethod;

static void fakeVoidV(_JNIEnv* e, jobject o, jmethodID m, std::va_list a) {
    record(e, o, m, a);
}
static jboolean fakeBooleanV(_JNIEnv* e, jobject o, jmethodID m,
                             std::va_list a) {
    record(e, o, m, a);
    return 1;
}
static jint fakeIntV(_JNIEnv* e, jobject o, jmethodID m, std::va_list a) {
    record(e, o, m, a);
    return -7;
}
static jobject fakeObjectV(_JNIEnv* e, jobject o, jmethodID m,
                           std::va_list a) {
    record(e, o, m, a);
    return &sentinelObj;
}
static jobject fakeStaticObjectV(_JNIEnv* e, jclass c, jmethodID m,
                                 std::va_list a) {
    record(e, c, m, a);
    return &sentinelObj;
}
static jfloat fakeFloatV(_JNIEnv* e, jobject o, jmethodID m,
                         std::va_list a) {
    record(e, o, m, a);
    return 1.25f;
}
static jobject fakeNewObjectV(_JNIEnv* e, jclass c, jmethodID m,
                              std::va_list a) {
    record(e, c, m, a);
    return &sentinelObj;
}

int main() {
    JNINativeInterface_ table{};
    table.NewObjectV = &fakeNewObjectV;
    table.CallObjectMethodV = &fakeObjectV;
    table.CallBooleanMethodV = &fakeBooleanV;
    table.CallIntMethodV = &fakeIntV;
    table.CallFloatMethodV = &fakeFloatV;
    table.CallVoidMethodV = &fakeVoidV;
    table.CallStaticObjectMethodV = &fakeStaticObjectV;
    _JNIEnv env{&table};

    jobject obj = &sentinelObj;
    jclass clazz = &sentinelClass;
    jmethodID method = &sentinelMethod;

    auto checkForwarded = [&](void* expectedObj, int expectedCalls) {
        CHECK(seenEnv == &env);
        CHECK(seenObj == expectedObj);
        CHECK(seenMethod == method);
        CHECK(seenInt == 42);
        CHECK(seenDouble == 2.5);
        CHECK(seenStr != nullptr && seenStr[0] == 'x' && seenStr[1] == '\0');
        CHECK(seenCalls == expectedCalls);
    };

    env.CallVoidMethod(obj, method, 42, 2.5, "x");
    checkForwarded(obj, 1);

    CHECK(env.CallBooleanMethod(obj, method, 42, 2.5, "x") == 1);
    checkForwarded(obj, 2);

    CHECK(env.CallIntMethod(obj, method, 42, 2.5, "x") == -7);
    checkForwarded(obj, 3);

    CHECK(env.CallObjectMethod(obj, method, 42, 2.5, "x") == &sentinelObj);
    checkForwarded(obj, 4);

    CHECK(env.CallStaticObjectMethod(clazz, method, 42, 2.5, "x") ==
          &sentinelObj);
    checkForwarded(clazz, 5);

    CHECK(env.CallFloatMethod(obj, method, 42, 2.5, "x") == 1.25f);
    checkForwarded(obj, 6);

    CHECK(env.NewObject(clazz, method, 42, 2.5, "x") == &sentinelObj);
    checkForwarded(clazz, 7);

    // Zero variadic arguments still dispatch (fake would read
    // garbage, so use a table whose slot only counts calls).
    JNINativeInterface_ countTable{};
    countTable.CallVoidMethodV = [](_JNIEnv*, jobject, jmethodID,
                                    std::va_list) { seenCalls++; };
    _JNIEnv countEnv{&countTable};
    countEnv.CallVoidMethod(obj, method);
    CHECK(seenCalls == 8);

    if (failures == 0)
        std::printf("test_jni_env_free: all checks passed\n");
    return failures ? 1 : 0;
}
