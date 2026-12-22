// Host tests for L37_openal. Externals stubbed here only.
#include "../source/library/openal/L37AlBackends.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <pthread.h>
#include <unistd.h>
#include <vector>

// Triase host-suite: side-effect di dalam assert() hilang saat
// -DNDEBUG (Release) -> global tak terinisialisasi -> SEGV.
// Paksa assert selalu dievaluasi.
#undef assert
#define assert(cond)                                                     \
    do {                                                                 \
        if (!(cond)) {                                                   \
            std::fprintf(stderr, "ASSERT FAIL %s:%d: %s\n", __FILE__,    \
                         __LINE__, #cond);                               \
            std::abort();                                                \
        }                                                                \
    } while (0)

// ---- stubs ----
static int gMixCount = 0;
static void* gFakeVM = reinterpret_cast<void*>(static_cast<uintptr_t>(0x1234));
extern "C" {
// Batch66: LoadedHrtfs didefinisikan L32; tes standalone
// L37 menyediakan storage-nya (gHrtfList alias ke sini).
void* LoadedHrtfs = nullptr;
void al_print(const char*, const char*, const char*, ...) {}
void* StartThread(void* (*fn)(void*), void* arg) {
    unsigned char* t = static_cast<unsigned char*>(std::calloc(1, 0x20));
    pthread_create(reinterpret_cast<pthread_t*>(t + 0x18), nullptr, fn, arg);
    return t;
}
uint32_t timeGetTime() {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return static_cast<uint32_t>(ts.tv_sec * 1000 + ts.tv_nsec / 1000000);
}
void aluMixData(L37AlcDevice*, void*, int) { ++gMixCount; }
void ComputeAngleGains(const L37AlcDevice*, float, float, float gain,
                       float* gains) {
    gains[0] = gain;
}
void* GetJavaVM() { return gFakeVM; }
void ALCdevice_LockDefault(L37AlcDevice*) {}
void ALCdevice_UnlockDefault(L37AlcDevice*) {}
int64_t ALCdevice_GetLatencyDefault(L37AlcDevice*) { return 0; }
int null_reset_playback(L37AlcDevice*) { return 0; }
int loopback_reset_playback(L37AlcDevice*) { return 0; }
}
extern "C" { char* alcAllDevicesList = nullptr; std::size_t alcAllDevicesListSize = 0; int LogLevel = 0; }
const uint8_t L37DefaultAzCount[19] = {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1};
const uint16_t L37DefaultEvOffset[19] = {0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18};
const int16_t L37DefaultCoeffs[19 * 32] = {0};
const uint8_t L37DefaultDelays[19] = {0};

static bool near(float a, float b, float eps = 1e-4f) { return std::fabs(a - b) < eps; }
template <typename T> static T& at(void* b, std::size_t o) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(b) + o);
}
static L37AlcDevice* makeDevice(uint32_t rate, uint32_t format = 0x1501) {
    L37AlcDevice* d = static_cast<L37AlcDevice*>(std::calloc(1, sizeof(L37AlcDevice)));
    at<uint32_t>(d, 0x34) = rate;
    at<uint32_t>(d, 0x38) = 480;
    at<uint32_t>(d, 0x40) = format;
    at<uint8_t>(d, 0x04) = 1;
    at<uint32_t>(d, 0x164) = 2;
    at<int32_t>(d, 0x11c) = 0;
    at<int32_t>(d, 0x120) = 1;
    return d;
}

int main() {
    // bs2b
    {
        L37Bs2b b{};
        bs2b_set_srate(&b, 48000);
        assert(bs2b_get_srate(&b) == 48000);
        bs2b_set_level(&b, 3);
        assert(bs2b_get_level(&b) == 3);
        assert(b.gain > 0.0f && b.gain < 2.0f);
        float s[2] = {1.0f, 0.0f};
        for (int i = 0; i < 100; ++i) bs2b_cross_feed(&b, s), s[0] = 1.0f, s[1] = 0.0f;
        assert(std::isfinite(s[0]) && std::isfinite(s[1]));
        bs2b_clear(&b);
        assert(b.lo[0] == 0 && b.hi[1] == 0 && b.last[0] == 0);
        bs2b_set_level(&b, 99); // default preset
        assert(bs2b_get_level(&b) == 6);
        bs2b_set_srate(&b, 100); // out of range -> 44100
        assert(bs2b_get_srate(&b) == 44100);
    }
    // android
    {
        static int suspends = 0, resumes = 0;
        static void* seenVM = nullptr;
        L37AndroidCb.suspend = [] { ++suspends; };
        L37AndroidCb.resume = [] { ++resumes; };
        L37AndroidCb.setJavaVM = [](void* vm) { seenVM = vm; };
        assert(android_JNI_OnLoad(gFakeVM, nullptr) == 0x10004);
        assert(seenVM == gFakeVM && alcGetJavaVM() == gFakeVM);
        alcSuspend(); alcResume();
        assert(suspends == 1 && resumes == 1);
        JNI_OnUnload(nullptr, nullptr);
        assert(seenVM == nullptr);
        OpenAL_Android_Init();
        assert(seenVM == gFakeVM);
    }
    // resample
    {
        float in[8] = {0, 1, 2, 3, 4, 5, 6, 7};
        float out[8] = {0};
        Resample_copy32_C(in, 0, 0x4000, out, 3);
        assert(out[0] == 0 && out[3] == 3);
        Resample_point32_C(in, 0, 0x8000, out, 2); // step 2
        assert(out[0] == 0 && out[1] == 2 && out[2] == 4);
        Resample_lerp32_C(in, 0x2000, 0x4000, out, 2); // frac .5
        assert(near(out[0], 0.5f) && near(out[1], 1.5f));
        float cubicIn[8] = {0, 0, 1, 2, 3, 4, 5, 6};
        Resample_cubic32_C(cubicIn + 1, 0, 0x4000, out, 2);
        assert(near(out[0], 0.0f) && near(out[1], 1.0f));
    }
    // mix
    {
        L37MixVoice* v = static_cast<L37MixVoice*>(std::calloc(1, sizeof(L37MixVoice)));
        std::vector<float> dry(9 * 2048, 0), prev(9, 0), next(9, 0);
        at<float*>(v, 0x00) = dry.data();
        at<float*>(v, 0x08) = prev.data();
        at<float*>(v, 0x10) = next.data();
        at<float>(v, 0x28a0) = 0.5f; // chan0 send0
        float in[4] = {2, 4, 6, 8};
        MixDirect_C(v, in, 0, 0, 3, 3);
        assert(near(dry[0], 1) && near(dry[2], 3));
        assert(near(prev[0], -1) && near(next[0], 4));
        std::vector<float> buf(2200, 0);
        L37MixSend send{buf.data(), 2.0f};
        MixSend_C(&send, in, 0, 3, 3);
        assert(near(buf[64], 4) && near(buf[2112], -4) && near(buf[2113], 16));
        std::free(v);
    }
    // null + loopback backends
    {
        L37BackendFuncs backend{};
        assert(alc_null_init(&backend) == 1);
        assert(backend.fn[0] == reinterpret_cast<void*>(&null_open_playback));
        assert(backend.fn[2] ==
               reinterpret_cast<void*>(&null_reset_playback));
        assert(backend.fn[5] == nullptr && backend.fn[11] != nullptr);
        alc_null_deinit();
        alc_null_probe(1); // capture: no-op
        alc_null_probe(0);
        assert(alcAllDevicesListSize == 10);
        assert(std::strcmp(alcAllDevicesList, "No Output") == 0);
        L37AlcDevice* d = makeDevice(48000);
        assert(null_open_playback(d, "Other") == 0xa004);
        assert(null_open_playback(d, nullptr) == 0);
        assert(std::strcmp(at<char*>(d, 0x48), "No Output") == 0);
        gMixCount = 0;
        assert(null_start_playback(d) == 1);
        usleep(60000);
        null_stop_playback(d);
        assert(gMixCount > 0);
        null_close_playback(d);
        assert(at<void*>(d, 0x16200) == nullptr);
        std::free(at<void*>(d, 0x48));
        std::free(d);

        assert(alc_loopback_init(&backend) == 1);
        assert(backend.fn[2] ==
               reinterpret_cast<void*>(&loopback_reset_playback));
        alc_loopback_deinit();
        alc_loopback_probe(0);
        d = makeDevice(48000);
        assert(loopback_open_playback(d, "Loopback") == 0);
        assert(loopback_start_playback(d) == 1);
        loopback_stop_playback(d);
        loopback_close_playback(d);
        std::free(at<void*>(d, 0x48));
        std::free(d);
    }
    // hrtf coeffs/delta
    {
        uint8_t az[5] = {4, 4, 4, 4, 4};
        uint16_t off[5] = {0, 4, 8, 12, 16};
        std::vector<int16_t> coeffs(20 * 128);
        for (std::size_t i = 0; i < coeffs.size(); ++i) coeffs[i] = 16384;
        uint8_t delaysArr[20];
        std::memset(delaysArr, 10, sizeof(delaysArr));
        L37Hrtf h{48000, 128, 5, {0}, az, off, coeffs.data(), delaysArr, nullptr};
        assert(GetHrtfIrSize(&h) == 128);
        std::vector<float> out(256, 0);
        int32_t delays[2] = {0, 0};
        GetLerpedHrtfCoeffs(&h, 0.0f, 0.0f, 1.0f, reinterpret_cast<float(*)[2]>(out.data()), reinterpret_cast<uint32_t*>(delays));
        assert(delays[0] == (10 << 20) && delays[1] == (10 << 20));
        assert(near(out[0], 0.5f, 1e-3f));
        GetLerpedHrtfCoeffs(&h, 0.0f, 0.0f, 0.0f, reinterpret_cast<float(*)[2]>(out.data()), reinterpret_cast<uint32_t*>(delays));
        assert(out[0] == 0.0f);
        std::vector<float> delta(256, 0);
        int32_t delayDelta[2] = {0, 0};
        int steps = GetMovingHrtfCoeffs(&h, 0.0f, 0.0f, 1.0f, 0.1f, 0,
                                        reinterpret_cast<float(*)[2]>(out.data()),
                                        reinterpret_cast<uint32_t*>(delays),
                                        reinterpret_cast<float(*)[2]>(delta.data()),
                                        delayDelta);
        assert(steps > 1 && near(out[0], 0.5f, 1e-3f));
        float d0[3] = {1, 0, 0}, d1[3] = {1, 0, 0}, d2[3] = {0, 1, 0};
        assert(near(CalcHrtfDelta(d0, d1, 1.0f, 1.0f), 0.0f));
        assert(CalcHrtfDelta(d0, d2, 1.0f, 1.0f) > 0.9f);
    }
    // GetHrtf: file load, cache, default, incompatible
    {
        const char* path = "l37_test.mhr";
        FILE* f = std::fopen(path, "wb");
        std::fwrite("MinPHR01", 1, 8, f);
        uint32_t rate = 48000;
        std::fwrite(&rate, 4, 1, f);
        std::fputc(8, f); // irSize
        std::fputc(5, f); // evCount
        for (int i = 0; i < 5; ++i) std::fputc(1, f); // azCount
        for (int i = 0; i < 5 * 8; ++i) { int16_t c = 1000; std::fwrite(&c, 2, 1, f); }
        for (int i = 0; i < 5; ++i) std::fputc(3, f); // delays
        std::fclose(f);
        L37HrtfPathList = path;
        L37AlcDevice* d = makeDevice(48000);
        const L37Hrtf* h = GetHrtf(d);
        assert(h && h->sampleRate == 48000 && h->irSize == 8 && h->evCount == 5);
        assert(GetHrtf(d) == h); // cache hit
        std::free(d);
        d = makeDevice(44100);
        L37HrtfPathList = "";
        const L37Hrtf* def = GetHrtf(d);
        assert(def && def->sampleRate == 44100 && def->irSize == 32 && def->evCount == 19);
        std::free(d);
        d = makeDevice(48000, 0x1500); // mono: incompatible
        assert(GetHrtf(d) == nullptr);
        std::free(d);
        FreeHrtfs();
        std::remove(path);
    }
    // reverb standard + EAX
    for (int eax = 0; eax < 2; ++eax) {
        L37ReverbState* s = ReverbCreate();
        assert(s);
        assert(at<void*>(s, 0x00) == reinterpret_cast<void*>(&ReverbDestroy));
        L37AlcDevice* d = makeDevice(48000);
        ReverbDeviceUpdate(s, d);
        assert(at<void*>(s, 0x20) != nullptr);
        assert(at<uint32_t>(s, 0x28) > 0);
        L37ReverbProps props{};
        auto PF = [&](std::size_t o, float v) { at<float>(&props, o) = v; };
        at<uint32_t>(&props, 0x00) = eax ? 0x8000u : 1u;
        PF(0x04, 1.0f); PF(0x08, 1.0f); PF(0x0c, 0.32f); PF(0x10, 0.89f);
        PF(0x14, 1.49f); PF(0x18, 0.83f); PF(0x1c, 0.05f); PF(0x20, 0.007f);
        PF(0x24, 1.26f); PF(0x28, 0.011f); PF(0x2c, 0.994f);
        at<uint8_t>(&props, 0x34) = 1;
        PF(0x58, 0.25f); PF(0x5c, 0.0f); PF(0x60, 0.25f); PF(0x64, 0.0f);
        PF(0x68, 5000.0f); PF(0xe0, 1.0f);
        ReverbUpdate(s, d, &props);
        void* expect = eax ? reinterpret_cast<void*>(&EAXVerbProcess)
                           : reinterpret_cast<void*>(&VerbProcess);
        assert(at<void*>(s, 0x18) == expect);
        std::vector<float> in(2048, 0), out(9 * 2048, 0);
        in[0] = 1.0f;
        if (eax) EAXVerbProcess(s, 2048, in.data(), out.data());
        else VerbProcess(s, 2048, in.data(), out.data());
        float peak = 0;
        for (float v : out) { assert(std::isfinite(v)); peak = std::fmax(peak, std::fabs(v)); }
        assert(peak > 0.0f);
        // LateReverb direct smoke
        float lateIn[4] = {1, 0, 0, 0}, lateOut[4] = {0, 0, 0, 0};
        LateReverb(s, lateIn, lateOut);
        for (float v : lateOut) assert(std::isfinite(v));
        ReverbDestroy(s);
        std::free(d);
    }
    ReverbDestroy(nullptr);
    std::printf("test_lib_l37_openal OK\n");
    return 0;
}
