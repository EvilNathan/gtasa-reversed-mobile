// Smoke host draft fake-JNIEnv batch21 (bukan tes perangkat).
// Build: c++ -std=c++17 -Wall -Wextra fake-jnienv-smoke.cpp -o /tmp/smoke
#include "fake_jnienv_draft.h"
#include <cstdio>
#include <cstring>
using namespace fakejni;
typedef void* (*FindClassFn)(void*, const char*);
typedef void* (*GetIdFn)(void*, void*, const char*, const char*);
typedef int32_t (*CallIntFn)(void*, void*, void*, ...);
typedef void (*CallVoidFn)(void*, void*, void*, ...);
typedef void (*CallNonvirtualVoidFn)(void*, void*, void*, void*, ...);
typedef int32_t (*GetStaticIntFn)(void*, void*, void*);
typedef uint8_t (*ExcCheckFn)(void*);
typedef void (*ExcClearFn)(void*);
typedef void* (*NewStringFn)(void*, const char*);
typedef const char* (*GetCharsFn)(void*, void*, uint8_t*);
typedef void* (*NewByteArrayFn)(void*, int32_t);
typedef void* (*GetCritFn)(void*, void*, uint8_t*);
typedef void (*RelCritFn)(void*, void*, void*, int32_t);
typedef void (*SetRegionFn)(void*, void*, int32_t, int32_t, void*);
typedef int32_t (*RegisterFn)(void*, void*, const NativeMethod*, int32_t);
typedef int32_t (*AttachFn)(void*, void**, void*);
static void DummyNative(void*, void*) {}
int main() {
    int fails = 0;
    auto check = [&](bool ok, const char* what) {
        std::printf("%s %s\n", ok ? "OK " : "FAIL", what);
        if (!ok) ++fails;
    };
    for (int side = 0; side < 2; ++side) {
        Reset("WarMedia.IsMoviePlaying()I=int:7\n"
              "WarMedia.PlayMovie(Ljava/lang/String;F)V=THROW\n");
        void* env = Env();
        void** t = (void**)Env()->functions;
        auto find = (FindClassFn)t[kFindClass];
        auto getMid = (GetIdFn)t[kGetMethodID];
        auto getFid = (GetIdFn)t[kGetFieldID];
        auto getSFid = (GetIdFn)t[kGetStaticFieldID];
        void* warMedia = find(env, "com/wardrumstudios/utils/WarMedia");
        void* mid = getMid(env, warMedia, "IsMoviePlaying", "()I");
        void* recv = SeedObject("com/nvidia/devtech/NvEventQueueActivity");
        int32_t v = ((CallIntFn)t[kCallInt])(env, recv, mid);
        check(v == 7, "scripted CallIntMethod");
        // finish: nama pendek hasil verifikasi batch21
        void* act = find(env, "com/nvidia/devtech/NvEventQueueActivity");
        void* fin = getMid(env, act, "finish", "()V");
        ((CallVoidFn)t[kCallVoid])(env, recv, fin);
        // RawData field length/data
        void* raw = find(env, "com/nvidia/devtech/NvEventQueueActivity$RawData");
        check(getFid(env, raw, "length", "I") != nullptr, "length field");
        check(getFid(env, raw, "data", "[B") != nullptr, "data field");
        // KeyEvent: nilai asli + BACKSPACE miss + ExceptionClear
        void* ke = find(env, "android/view/KeyEvent");
        void* back = getSFid(env, ke, "KEYCODE_BACK", "I");
        int32_t code = ((GetStaticIntFn)t[kGetStaticIntField])(env, ke, back);
        check(code == 4, "KEYCODE_BACK=4");
        void* bs = getSFid(env, ke, "KEYCODE_BACKSPACE", "I");
        check(bs == nullptr && ((ExcCheckFn)t[kExceptionCheck])(env) == 1,
              "KEYCODE_BACKSPACE miss+pending");
        ((ExcClearFn)t[kExceptionClear])(env);
        // AudioTrack nonvirtual slot 91 + critical 222/223
        void* at = find(env, "android/media/AudioTrack");
        void* play = getMid(env, at, "play", "()V");
        void* track = SeedObject("android/media/AudioTrack");
        ((CallNonvirtualVoidFn)t[kCallNonvirtualVoid])(env, track, at, play);
        void* arr = ((NewByteArrayFn)t[kNewByteArray])(env, 4);
        uint8_t seed[4] = {9, 8, 7, 6};
        ((SetRegionFn)t[kSetByteArrayRegion])(env, arr, 0, 4, seed);
        void* crit = ((GetCritFn)t[kGetPrimitiveArrayCritical])(env, arr, nullptr);
        check(crit && ((uint8_t*)crit)[0] == 9, "critical checkout");
        ((uint8_t*)crit)[0] = 1;
        ((RelCritFn)t[kReleasePrimitiveArrayCritical])(env, arr, crit, 0);
        // THROW script
        void* pm = getMid(env, warMedia, "PlayMovie",
                          "(Ljava/lang/String;F)V");
        void* name = ((NewStringFn)t[kNewStringUTF])(env, "intro");
        const char* chars = ((GetCharsFn)t[kGetStringUTFChars])(env, name, nullptr);
        check(std::strcmp(chars, "intro") == 0, "string roundtrip");
        ((CallVoidFn)t[kCallVoid])(env, recv, pm, name, 1.5f);
        check(((ExcCheckFn)t[kExceptionCheck])(env) == 1, "script THROW pending");
        ((ExcClearFn)t[kExceptionClear])(env);
        // RegisterNatives tercatat tanpa pointer di log
        NativeMethod nm{"init", "(Z)Z", (void*)&DummyNative};
        int32_t rc = ((RegisterFn)t[kRegisterNatives])(env, act, &nm, 1);
        check(rc == 0 && Natives().size() == 1, "RegisterNatives");
        // Attach lewat JavaVM slot 4
        void* env2 = nullptr;
        int32_t arc = ((AttachFn)Vm()->functions[4])(Vm(), &env2, nullptr);
        check(arc == 0 && env2 == env, "AttachCurrentThread");
        std::string dump = Dump();
        std::printf("--- side %d dump ---\n%s", side, dump.c_str());
        if (side == 0) {
            static std::string first;
            first = dump;
            check(true, "side0 recorded");
            // simpan via static untuk banding sisi 1
            extern std::string g_first;
            g_first = dump;
        } else {
            extern std::string g_first;
            check(dump == g_first, "dua sisi dump identik");
        }
    }
    std::printf(fails ? "SMOKE FAIL %d\n" : "SMOKE PASS\n", fails);
    return fails ? 1 : 0;
}
std::string g_first;
