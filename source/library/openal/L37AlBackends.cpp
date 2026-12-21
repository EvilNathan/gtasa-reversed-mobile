// L37_openal implementation. Logic/constants/offsets from disassembly of
// libGTASA.so ab39a4ce... (TERAMATI unless noted). Shortcuts are commented.
#include "L37AlBackends.h"
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cerrno>
#include <pthread.h>

static_assert(sizeof(L37Hrtf) == 0x38, "Hrtf size");
static_assert(offsetof(L37Hrtf, azCount) == 0x10, "Hrtf azCount");
static_assert(offsetof(L37Hrtf, next) == 0x30, "Hrtf next");
static_assert(sizeof(L37Bs2b) == 0x68, "bs2b size");
static_assert(offsetof(L37Bs2b, gain) == 0x30, "bs2b gain");

int L37AlLogLevel = 0;
bool L37DisableEax = false;
float L37EffectGain = 1.0f;
const char* L37HrtfPathList = nullptr;
L37AndroidCallbacks L37AndroidCb = {nullptr, nullptr, nullptr};

namespace {
// Byte-offset accessors for opaque structs (offsets TERAMATI).
template <typename T> T& at(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + off);
}
template <typename T> const T& atc(const void* base, std::size_t off) {
    return *reinterpret_cast<const T*>(static_cast<const unsigned char*>(base) + off);
}
float& F(void* b, std::size_t o) { return at<float>(b, o); }
int32_t& I(void* b, std::size_t o) { return at<int32_t>(b, o); }
uint32_t& U(void* b, std::size_t o) { return at<uint32_t>(b, o); }
void*& P(void* b, std::size_t o) { return at<void*>(b, o); }
float* FP(void* b, std::size_t o) { return static_cast<float*>(P(b, o)); }
uint32_t devRate(L37AlcDevice* d) { return U(d, 0x34); }
constexpr float kPi = 3.1415927410125732f;
constexpr float kTwoPi = 6.2831854820251465f;
} // namespace

// ---------------- bs2b.c ----------------
// Preset tables read from .rodata 0x733650/680/6b0/6e0 (TERAMATI).
namespace {
const double kBs2bFcutHi[5] = {-3147.8758388969727, -4467.344753404685,
                               -6415.132198630357, -3103.8935417467155,
                               -4329.114676646735};
const double kBs2bGain[5] = {0.398107170553497, 0.459726988530872,
                             0.530884444230988, 0.316227766016838,
                             0.354813389233575};
const double kBs2bFeed[5] = {0.205671765275719, 0.228208484414988,
                             0.250105790667544, 0.168236228897329,
                             0.187169483835901};
const double kBs2bFcutLo[5] = {-2261.946710584651, -3141.592653589793,
                               -4398.22971502571, -2261.946710584651,
                               -3141.592653589793};
void bs2bCoeffs(L37Bs2b* b, uint32_t level, double srate) {
    double fhi, gain, feed, flo;
    if (level - 1u < 5u) {
        fhi = kBs2bFcutHi[level - 1]; gain = kBs2bGain[level - 1];
        feed = kBs2bFeed[level - 1]; flo = kBs2bFcutLo[level - 1];
    } else { // default preset, level forced to 6 (TERAMATI)
        flo = -4398.22971502571; feed = 0.205671765275719;
        gain = 0.398107170553497; fhi = -6126.105674500097;
        b->level = 6;
    }
    double e = std::exp(flo / srate);
    b->a0 = gain - e * gain;
    b->b1 = e;
    e = std::exp(fhi / srate);
    b->b0 = e;
    b->b2 = -e;
    b->a1 = 1.0 - feed * (1.0 - e);
    b->gain = static_cast<float>(1.0 / (gain + 1.0 - feed));
}
} // namespace

extern "C" void bs2b_cross_feed(L37Bs2b* b, float* sample) {
    double inL = sample[0], inR = sample[1];
    // FMA order + cross-channel lo TERAMATI 0x3135dc:
    // lo = fmadd(a0,in,b1*lo), hi = fmadd(b0,hi,fmadd(a1,in,b2*last)),
    // outL = hi[0]+lo[1], outR = hi[1]+lo[0].
    b->lo[0] = std::fma(b->a0, inL, b->b1 * b->lo[0]);
    b->lo[1] = std::fma(b->a0, inR, b->b1 * b->lo[1]);
    b->hi[0] = std::fma(b->b0, b->hi[0],
                        std::fma(b->a1, inL, b->b2 * b->last[0]));
    b->hi[1] = std::fma(b->b0, b->hi[1],
                        std::fma(b->a1, inR, b->b2 * b->last[1]));
    b->last[0] = inL;
    b->last[1] = inR;
    sample[0] = static_cast<float>(b->hi[0] + b->lo[1]) * b->gain;
    sample[1] = static_cast<float>(b->hi[1] + b->lo[0]) * b->gain;
}
extern "C" void bs2b_set_level(L37Bs2b* b, uint32_t level) {
    if (static_cast<uint32_t>(b->level) == level) return;
    uint32_t srate = static_cast<uint32_t>(b->srate);
    b->level = static_cast<int32_t>(level);
    // Quirk: valid range here is 2000..191745 (cmp 0x2e631), one more than
    // bs2b_set_srate allows (TERAMATI).
    if (srate - 2000u >= 0x2e631u) { srate = 44100; b->srate = 44100; }
    bs2bCoeffs(b, level, static_cast<double>(srate));
}
extern "C" uint32_t bs2b_get_level(L37Bs2b* b) { return static_cast<uint32_t>(b->level); }
extern "C" void bs2b_set_srate(L37Bs2b* b, uint32_t srate) {
    if (static_cast<uint32_t>(b->srate) == srate) return;
    uint32_t level = static_cast<uint32_t>(b->level);
    bool bad = (srate - 2000u > 0x2e630u);
    b->srate = static_cast<int32_t>(bad ? 44100u : srate);
    bs2bCoeffs(b, level, bad ? 44100.0 : static_cast<double>(srate));
}
extern "C" uint32_t bs2b_get_srate(L37Bs2b* b) { return static_cast<uint32_t>(b->srate); }
extern "C" void bs2b_clear(L37Bs2b* b) {
    std::memset(b->last, 0, sizeof(b->last) + sizeof(b->lo) + sizeof(b->hi));
}

// ---------------- android.c ----------------
namespace { void* gJavaVM = nullptr; }
extern "C" int android_JNI_OnLoad(void* vm, void*) {
    if (L37AndroidCb.setJavaVM) L37AndroidCb.setJavaVM(vm);
    gJavaVM = vm;
    return 0x10004; // JNI_VERSION_1_4 (TERAMATI)
}
extern "C" void OpenAL_Android_Init() {
    void* vm = GetJavaVM();
    gJavaVM = vm;
    if (L37AndroidCb.setJavaVM) L37AndroidCb.setJavaVM(vm);
    gJavaVM = vm;
}
extern "C" void* alcGetJavaVM() {
    if (!gJavaVM) {
        void* vm = GetJavaVM();
        gJavaVM = vm;
        if (L37AndroidCb.setJavaVM) L37AndroidCb.setJavaVM(vm);
        gJavaVM = vm;
    }
    return gJavaVM;
}
extern "C" void JNI_OnUnload(void*, void*) {
    if (L37AndroidCb.setJavaVM) L37AndroidCb.setJavaVM(nullptr);
}
extern "C" void alcSuspend() { if (L37AndroidCb.suspend) L37AndroidCb.suspend(); }
extern "C" void alcResume() { if (L37AndroidCb.resume) L37AndroidCb.resume(); }

// ---------------- mixer_c.c ----------------
extern "C" void Resample_copy32_C(const float* in, uint32_t, uint32_t increment,
                                  float* out, uint32_t samples) {
    if (increment != 0x4000u) { // assert(increment==FRACTIONONE) line 22
        std::fprintf(stderr, "Resample_copy32_C: increment==FRACTIONONE\n");
        std::abort();
    }
    std::memcpy(out, in, (samples + 1u) * sizeof(float));
}
namespace {
template <typename Fn>
void resample(const float* in, uint32_t frac, uint32_t inc, float* out,
              uint32_t samples, Fn fn) {
    uint32_t idx = 0;
    for (uint32_t n = samples + 1u; n-- > 0;) {
        out[0] = fn(in + idx, frac);
        ++out;
        uint32_t sum = frac + inc;
        idx += sum >> 14;
        frac = sum & 0x3fffu;
    }
}
} // namespace
extern "C" void Resample_point32_C(const float* in, uint32_t frac, uint32_t inc,
                                   float* out, uint32_t samples) {
    resample(in, frac, inc, out, samples,
             [](const float* p, uint32_t) { return p[0]; });
}
extern "C" void Resample_lerp32_C(const float* in, uint32_t frac, uint32_t inc,
                                  float* out, uint32_t samples) {
    resample(in, frac, inc, out, samples, [](const float* p, uint32_t f) {
        float mu = static_cast<float>(f) * 6.103515625e-05f; // 1/16384
        return p[0] + mu * (p[1] - p[0]);
    });
}
extern "C" void Resample_cubic32_C(const float* in, uint32_t frac, uint32_t inc,
                                   float* out, uint32_t samples) {
    // Catmull-Rom; reads in[-1] and in[2] (TERAMATI).
    resample(in, frac, inc, out, samples, [](const float* p, uint32_t f) {
        float mu = static_cast<float>(f) * 6.103515625e-05f;
        float a = -0.5f * p[-1] + 1.5f * p[0] - 1.5f * p[1] + 0.5f * p[2];
        float b = p[-1] - 2.5f * p[0] + 2.0f * p[1] - 0.5f * p[2];
        float c = -0.5f * p[-1] + 0.5f * p[1];
        return p[0] + mu * (c + mu * (b + mu * a));
    });
}
extern "C" void MixDirect_C(L37MixVoice* voice, const float* in, uint32_t send,
                            uint32_t outPos, uint32_t bufferSize, uint32_t samples) {
    float* dry = FP(voice, 0x00);        // [chan][2048]
    float* prev = FP(voice, 0x08);       // guard before buffer, per channel
    float* next = FP(voice, 0x10);       // guard after buffer, per channel
    for (uint32_t chan = 0; chan < 9; ++chan) {
        float gain = F(voice, 0x28a0 + send * 36 + chan * 4);
        if (gain < 1e-5f) continue;
        if (outPos == 0) prev[chan] -= gain * in[0];
        float* dst = dry + chan * 2048 + outPos;
        for (uint32_t i = 0; i < samples; ++i) dst[i] += gain * in[i];
        if (samples + outPos == bufferSize) next[chan] += gain * in[samples];
    }
}
extern "C" void MixSend_C(L37MixSend* send, const float* in, uint32_t outPos,
                          uint32_t bufferSize, uint32_t samples) {
    float gain = send->gain;
    if (gain < 1e-5f) return;
    float* buf = send->buffer; // data at +64, guards at +2112/+2113 (TERAMATI)
    if (outPos == 0) buf[2112] -= gain * in[0];
    for (uint32_t i = 0; i < samples; ++i) buf[64 + outPos + i] += gain * in[i];
    if (samples + outPos == bufferSize) buf[2113] += gain * in[samples];
}

// ---------------- null.c / loopback.c ----------------
namespace {
void fillBackend(L37BackendFuncs* b, void* open, void* close, void* reset,
                 void* start, void* stop) {
    // Table copied with memcpy(...,0x70): 5 entries, 6 NULL, lock/unlock/latency.
    void* table[14] = {open, close, reset, start, stop, nullptr, nullptr,
                       nullptr, nullptr, nullptr, nullptr,
                       reinterpret_cast<void*>(&ALCdevice_LockDefault),
                       reinterpret_cast<void*>(&ALCdevice_UnlockDefault),
                       reinterpret_cast<void*>(&ALCdevice_GetLatencyDefault)};
    std::memcpy(b, table, sizeof(table));
}
struct NullData { int32_t killNow; int32_t pad; void* thread; }; // +0x00,+0x08
} // namespace

extern "C" int alc_null_init(L37BackendFuncs* backend) {
    fillBackend(backend, reinterpret_cast<void*>(&null_open_playback),
                reinterpret_cast<void*>(&null_close_playback),
                reinterpret_cast<void*>(&null_reset_playback),
                reinterpret_cast<void*>(&null_start_playback),
                reinterpret_cast<void*>(&null_stop_playback));
    return 1;
}
extern "C" void alc_null_deinit() {}
extern "C" void alc_null_probe(int type) {
    if (type != 0) return; // playback only
    // AppendList(&alcAllDevicesList,"No Output") inlined
    // (TERAMATI orig 0x313a4c: realloc list 0x8b40c0 sebesar
    // size 0x8b40c8 + 11, size += 10, terminator kosong;
    // gate log = LogLevel global, bukan L37AlLogLevel).
    char* list = static_cast<char*>(std::realloc(
        alcAllDevicesList, alcAllDevicesListSize + 11));
    if (!list) {
        if (LogLevel)
            al_print("(EE)", "AppendList", "Realloc failed to add %s!\n", "No Output");
        return;
    }
    std::memcpy(list + alcAllDevicesListSize, "No Output", 10);
    alcAllDevicesListSize += 10;
    list[alcAllDevicesListSize] = '\0';
    alcAllDevicesList = list;
}
extern "C" int null_open_playback(L37AlcDevice* device, const char* name) {
    if (name && std::strcmp(name, "No Output") != 0) return 0xa004;
    if (!name) name = "No Output";
    void* data = std::calloc(1, 16);
    P(device, 0x48) = strdup(name);
    P(device, 0x16200) = data;
    return 0;
}
extern "C" void null_close_playback(L37AlcDevice* device) {
    std::free(P(device, 0x16200));
    P(device, 0x16200) = nullptr;
}
extern "C" int NullProc(void* arg) {
    L37AlcDevice* device = static_cast<L37AlcDevice*>(arg);
    NullData* data = static_cast<NullData*>(P(device, 0x16200));
    uint32_t freq = U(device, 0x34), updateSize = U(device, 0x38);
    uint32_t start = timeGetTime();
    if (data->killNow) return 0;
    // Refresh sleep: half an update period (magic divisions are /1000).
    uint32_t refreshMs = (updateSize * 1000u / freq) >> 1;
    struct timespec req = {static_cast<time_t>(refreshMs / 1000),
                           static_cast<long>(refreshMs % 1000) * 1000000L};
    uint64_t done = 0;
    while (!data->killNow) {
        if (atc<uint8_t>(device, 0x04)) {
            uint64_t samples = static_cast<uint64_t>(timeGetTime() - start) * freq / 1000;
            if (samples < done) samples += freq; // timer wrap guard (TERAMATI)
            if (samples - done >= updateSize) {
                do {
                    aluMixData(device, nullptr, static_cast<int>(updateSize));
                    done += updateSize;
                } while (samples - done >= updateSize);
            } else {
                struct timespec rem = req;
                while (nanosleep(&rem, &rem) == -1 && errno == EINTR) {}
            }
        }
    }
    return 0;
}
extern "C" int null_start_playback(L37AlcDevice* device) {
    NullData* data = static_cast<NullData*>(P(device, 0x16200));
    // Orig meneruskan NullProc langsung ke StartThread
    // (disasm null_start_playback ab39a4ce); NullProc returns
    // int, StartThread wants void* (*)(void*) — cast via
    // uintptr_t to keep the mismatch explicit, not hidden.
    void* thread = StartThread(
        reinterpret_cast<void* (*)(void*)>(
            reinterpret_cast<std::uintptr_t>(&NullProc)),
        device);
    data->thread = thread;
    return thread != nullptr ? 1 : 0;
}
extern "C" void null_stop_playback(L37AlcDevice* device) {
    NullData* data = static_cast<NullData*>(P(device, 0x16200));
    if (!data->thread) return;
    data->killNow = 1;
    // Thread handle at +0x18 in the StartThread allocation (TERAMATI).
    pthread_join(at<pthread_t>(data->thread, 0x18), nullptr);
    std::free(data->thread);
    data->thread = nullptr;
    data->killNow = 0;
}
extern "C" int alc_loopback_init(L37BackendFuncs* backend) {
    fillBackend(backend, reinterpret_cast<void*>(&loopback_open_playback),
                reinterpret_cast<void*>(&loopback_close_playback),
                reinterpret_cast<void*>(&loopback_reset_playback),
                reinterpret_cast<void*>(&loopback_start_playback),
                reinterpret_cast<void*>(&loopback_stop_playback));
    return 1;
}
extern "C" void alc_loopback_deinit() {}
extern "C" void alc_loopback_probe(int) {}
extern "C" int loopback_open_playback(L37AlcDevice* device, const char* name) {
    P(device, 0x48) = strdup(name);
    return 0;
}
extern "C" void loopback_close_playback(L37AlcDevice*) {}
extern "C" int loopback_start_playback(L37AlcDevice*) { return 1; }
extern "C" void loopback_stop_playback(L37AlcDevice*) {}

// ---------------- hrtf.c ----------------
namespace {
L37Hrtf* gHrtfList = nullptr;
struct HrtfWeights {
    float w00, w01, w10, w11;
    uint32_t idxA, idxB, idxC, idxD;   // ev0/az, ev0/az+1, ev1/az, ev1/az+1
    uint32_t mirA, mirB, mirC, mirD;   // mirrored azimuths (right ear)
};
// Bilinear setup shared by GetLerped/GetMoving (TERAMATI, incl. modulo
// azimuth wrap and unclamped elevation index).
HrtfWeights hrtfWeights(const L37Hrtf* h, float elevation, float azimuth) {
    float ev = (elevation + 1.5707963705062866f) *
               static_cast<float>(h->evCount - 1) / kPi;
    uint32_t ev0 = static_cast<uint32_t>(static_cast<int32_t>(ev));
    uint32_t ev1 = ev0 + 1 > static_cast<uint32_t>(h->evCount - 1)
                       ? static_cast<uint32_t>(h->evCount - 1) : ev0 + 1;
    float az = azimuth + kTwoPi;
    uint32_t azc0 = h->azCount[ev0], azc1 = h->azCount[ev1];
    float az0f = az * static_cast<float>(azc0) / kTwoPi;
    float az1f = az * static_cast<float>(azc1) / kTwoPi;
    uint32_t a0 = static_cast<uint32_t>(static_cast<int32_t>(az0f)) % azc0;
    uint32_t a0n = (a0 + 1) % azc0;
    uint32_t a1 = static_cast<uint32_t>(static_cast<int32_t>(az1f)) % azc1;
    uint32_t a1n = (a1 + 1) % azc1;
    float evFrac = ev - static_cast<float>(ev0);
    float az0Frac = az0f - std::floor(az0f);
    float az1Frac = az1f - std::floor(az1f);
    HrtfWeights w;
    w.w00 = (1.0f - evFrac) * (1.0f - az0Frac);
    w.w01 = (1.0f - evFrac) * az0Frac;
    w.w10 = evFrac * (1.0f - az1Frac);
    w.w11 = evFrac * az1Frac;
    uint32_t off0 = h->evOffset[ev0], off1 = h->evOffset[ev1];
    w.idxA = off0 + a0;  w.idxB = off0 + a0n;
    w.idxC = off1 + a1;  w.idxD = off1 + a1n;
    w.mirA = off0 + (azc0 - a0) % azc0;
    w.mirB = off0 + (azc0 - a0n) % azc0;
    w.mirC = off1 + (azc1 - a1) % azc1;
    w.mirD = off1 + (azc1 - a1n) % azc1;
    return w;
}
void hrtfDelays(const L37Hrtf* h, const HrtfWeights& w, int32_t* delays) {
    float l = w.w01 * h->delays[w.idxB] + w.w00 * h->delays[w.idxA] +
              w.w10 * h->delays[w.idxC] + w.w11 * h->delays[w.idxD];
    float r = w.w01 * h->delays[w.mirB] + w.w00 * h->delays[w.mirA] +
              w.w10 * h->delays[w.mirC] + w.w11 * h->delays[w.mirD];
    delays[0] = static_cast<int32_t>(l + 0.5f) << 20;
    delays[1] = static_cast<int32_t>(r + 0.5f) << 20;
}
float hrtfCoeff(const L37Hrtf* h, const HrtfWeights& w, uint32_t i, bool right) {
    uint32_t ir = h->irSize;
    const int16_t* c = h->coeffs;
    if (!right)
        return w.w01 * c[w.idxB * ir + i] + w.w00 * c[w.idxA * ir + i] +
               w.w10 * c[w.idxC * ir + i] + w.w11 * c[w.idxD * ir + i];
    return w.w01 * c[w.mirB * ir + i] + w.w00 * c[w.mirA * ir + i] +
           w.w10 * c[w.mirC * ir + i] + w.w11 * c[w.mirD * ir + i];
}
} // namespace

extern "C" uint32_t GetHrtfIrSize(const L37Hrtf* hrtf) { return hrtf->irSize; }
extern "C" void GetLerpedHrtfCoeffs(const L37Hrtf* h, float elevation,
                                    float azimuth, float gain,
                                    float (*coeffs)[2], uint32_t* delays) {
    float* coeffsFlat = &coeffs[0][0];
    int32_t* delaysI = reinterpret_cast<int32_t*>(delays);
    HrtfWeights w = hrtfWeights(h, elevation, azimuth);
    hrtfDelays(h, w, delaysI);
    if (gain > 1e-4f) {
        float scale = gain * 3.0518509447574615e-05f; // 1/32768
        for (uint32_t i = 0; i < h->irSize; ++i) {
            coeffsFlat[i * 2] = scale * hrtfCoeff(h, w, i, false);
            coeffsFlat[i * 2 + 1] = scale * hrtfCoeff(h, w, i, true);
        }
    } else {
        for (uint32_t i = 0; i < h->irSize; ++i) coeffsFlat[i * 2] = coeffsFlat[i * 2 + 1] = 0.0f;
    }
}
extern "C" float CalcHrtfDelta(const float* oldDir, const float* newDir,
                               float oldGain, float newGain) {
    float gainDelta = std::fabs(-0.25f * ::log10f(
        std::fmax(newGain, 1e-4f) / std::fmax(oldGain, 1e-4f)));
    float angleDelta = 0.0f;
    if (newGain > 1e-4f || gainDelta > 1e-4f) {
        if (oldDir[0] != newDir[0] || oldDir[1] != newDir[1] ||
            oldDir[2] != newDir[2]) {
            // FMA order TERAMATI 0x312340, unclamped: dot near +-1
            // must round identically or acosf NaN-ness diverges.
            float dot = std::fma(oldDir[2], newDir[2],
                                 std::fma(oldDir[0], newDir[0],
                                          oldDir[1] * newDir[1]));
            angleDelta = 25.0f * ::acosf(dot) / kPi;
        }
    }
    return std::fmin(2.0f * std::fmax(angleDelta, gainDelta), 1.0f);
}
extern "C" int GetMovingHrtfCoeffs(const L37Hrtf* h, float elevation,
                                   float azimuth, float gain, float delta,
                                   int updates, float (*coeffs)[2],
                                   uint32_t* delays, float (*coeffStep)[2],
                                   int32_t* delayDelta) {
    float* coeffsFlat = &coeffs[0][0];
    float* coeffDelta = &coeffStep[0][0];
    int32_t* delaysI = reinterpret_cast<int32_t*>(delays);
    HrtfWeights w = hrtfWeights(h, elevation, azimuth);
    int32_t oldDelay[2] = {delaysI[0], delaysI[1]};
    int32_t oldDelta[2] = {delayDelta[0], delayDelta[1]};
    hrtfDelays(h, w, delaysI);
    float steps = std::fmax(
        std::floor(static_cast<float>(h->sampleRate) * 0.015f * delta + 0.5f), 1.0f);
    float invSteps = 1.0f / steps;
    for (int k = 0; k < 2; ++k)
        delayDelta[k] = static_cast<int32_t>(
            (static_cast<float>(delaysI[k]) -
             static_cast<float>(oldDelay[k] - oldDelta[k] * updates)) * invSteps);
    // Quirk: exactly 128 coefficient pairs regardless of irSize (TERAMATI).
    if (gain > 1e-4f) {
        float scale = gain * 3.0518509447574615e-05f;
        for (uint32_t i = 0; i < 128; ++i) {
            for (int k = 0; k < 2; ++k) {
                float nw = scale * hrtfCoeff(h, w, i, k == 1);
                float old = coeffsFlat[i * 2 + k] -
                            coeffDelta[i * 2 + k] * static_cast<float>(updates);
                coeffDelta[i * 2 + k] = (nw - old) * invSteps;
                coeffsFlat[i * 2 + k] = nw;
            }
        }
    } else {
        for (uint32_t i = 0; i < 128; ++i) {
            for (int k = 0; k < 2; ++k) {
                float old = coeffsFlat[i * 2 + k] -
                            coeffDelta[i * 2 + k] * static_cast<float>(updates);
                coeffDelta[i * 2 + k] = -invSteps * old;
                coeffsFlat[i * 2 + k] = 0.0f;
            }
        }
    }
    return static_cast<int>(steps);
}
extern "C" void FreeHrtfs() {
    while (gHrtfList) {
        L37Hrtf* h = gHrtfList;
        gHrtfList = h->next;
        std::free(h->azCount);
        std::free(h->evOffset);
        std::free(h->coeffs);
        std::free(h->delays);
        std::free(h);
    }
}

namespace {
uint32_t readU32LE(FILE* f) {
    uint32_t v = 0;
    for (int i = 0; i < 4; ++i) v |= static_cast<uint32_t>(std::fgetc(f)) << (8 * i);
    return v;
}
uint16_t readU16LE(FILE* f) {
    int a = std::fgetc(f), b = std::fgetc(f);
    return static_cast<uint16_t>(a | (b << 8));
}
bool validIrSize(uint32_t ir) { return (ir & 7u) == 0 && ir - 8u < 121u; }
bool validEvCount(uint32_t ev) { return ev - 5u < 124u; }

// LoadHrtf00/01 inlined into GetHrtf in the binary; split here for clarity
// (shortcut, same validation order/messages).
L37Hrtf* loadHrtfFile(const char* path, uint32_t deviceRate) {
    if (L37AlLogLevel >= 3)
        al_print("(II)", "LoadHrtf", "Loading %s...\n", path);
    FILE* f = std::fopen(path, "rb");
    if (!f) {
        if (L37AlLogLevel) al_print("(EE)", "LoadHrtf", "Could not open %s\n", path);
        return nullptr;
    }
    char magic[8];
    L37Hrtf* result = nullptr;
    uint8_t* azCount = nullptr;
    uint16_t* evOffset = nullptr;
    int16_t* coeffs = nullptr;
    uint8_t* delays = nullptr;
    auto fail = [&](const char* func) {
        if (L37AlLogLevel) al_print("(EE)", func, "Failed to load %s\n", path);
        std::free(azCount); std::free(evOffset);
        std::free(coeffs); std::free(delays);
        std::fclose(f);
        return nullptr;
    };
    if (std::fread(magic, 1, 8, f) != 8) {
        if (L37AlLogLevel)
            al_print("(EE)", "LoadHrtf", "Failed to read header from %s\n", path);
        std::fclose(f);
        return nullptr;
    }
    bool v1;
    if (std::memcmp(magic, "MinPHR00", 8) == 0) v1 = false;
    else if (std::memcmp(magic, "MinPHR01", 8) == 0) v1 = true;
    else {
        if (L37AlLogLevel)
            al_print("(EE)", "LoadHrtf", "Invalid header in %s: \"%.8s\"\n", path, magic);
        std::fclose(f);
        return nullptr;
    }
    const char* func = v1 ? "LoadHrtf01" : "LoadHrtf00";
    if (L37AlLogLevel >= 3)
        al_print("(II)", "LoadHrtf", v1 ? "Detected data set format v1\n"
                                        : "Detected data set format v0\n");
    uint32_t rate = readU32LE(f);
    uint32_t irSize, evCount, irCount = 0;
    bool bad = false;
    if (rate != deviceRate) {
        if (L37AlLogLevel)
            al_print("(EE)", func, "HRIR rate does not match device rate: rate=%d (%d)\n",
                     static_cast<int>(rate), static_cast<int>(deviceRate));
        bad = true;
    }
    if (!v1) {
        irCount = readU16LE(f);
        irSize = readU16LE(f);
        evCount = static_cast<uint8_t>(std::fgetc(f));
    } else {
        irSize = static_cast<uint8_t>(std::fgetc(f));
        evCount = static_cast<uint8_t>(std::fgetc(f));
    }
    if (!validIrSize(irSize)) {
        if (L37AlLogLevel)
            al_print("(EE)", func, "Unsupported HRIR size: irSize=%d (%d to %d by %d)\n",
                     static_cast<int>(irSize), 8, 128, 8);
        bad = true;
    }
    if (!validEvCount(evCount)) {
        if (L37AlLogLevel)
            al_print("(EE)", func, "Unsupported elevation count: evCount=%d (%d to %d)\n",
                     static_cast<int>(evCount), 5, 128);
        return fail(func);
    }
    if (bad) return fail(func);
    azCount = static_cast<uint8_t*>(std::malloc(evCount));
    evOffset = static_cast<uint16_t*>(std::malloc(evCount * 2));
    if (!azCount || !evOffset) {
        if (L37AlLogLevel) al_print("(EE)", func, "Out of memory.\n");
        return fail(func);
    }
    if (!v1) {
        evOffset[0] = readU16LE(f);
        for (uint32_t i = 0; i + 1 < evCount; ++i) {
            evOffset[i + 1] = readU16LE(f);
            if (evOffset[i + 1] <= evOffset[i]) {
                if (L37AlLogLevel)
                    al_print("(EE)", func, "Invalid evOffset: evOffset[%d]=%d (last=%d)\n",
                             static_cast<int>(i + 1), evOffset[i + 1], evOffset[i]);
                bad = true;
            }
            uint32_t az = static_cast<uint16_t>(evOffset[i + 1] - evOffset[i]);
            azCount[i] = static_cast<uint8_t>(az);
            if (az - 1u >= 128u) {
                if (L37AlLogLevel)
                    al_print("(EE)", func, "Unsupported azimuth count: azCount[%d]=%d (%d to %d)\n",
                             static_cast<int>(i), static_cast<int>(az), 1, 128);
                bad = true;
            }
        }
        uint32_t last = evCount - 1;
        if (irCount <= evOffset[last]) {
            if (L37AlLogLevel)
                al_print("(EE)", func, "Invalid evOffset: evOffset[%d]=%d (irCount=%d)\n",
                         static_cast<int>(last), evOffset[last],
                         static_cast<int>(irCount));
            bad = true;
        }
        uint32_t az = irCount - evOffset[last];
        azCount[last] = static_cast<uint8_t>(az);
        if (az - 1u >= 128u) bad = true;
    } else {
        for (uint32_t i = 0; i < evCount; ++i) {
            uint32_t az = static_cast<uint8_t>(std::fgetc(f));
            azCount[i] = static_cast<uint8_t>(az);
            if (az - 1u >= 128u) {
                if (L37AlLogLevel)
                    al_print("(EE)", func, "Unsupported azimuth count: azCount[%d]=%d (%d to %d)\n",
                             static_cast<int>(i), static_cast<int>(az), 1, 128);
                bad = true;
            }
        }
        if (!bad) {
            evOffset[0] = 0;
            irCount = azCount[0];
            for (uint32_t i = 1; i < evCount; ++i) {
                evOffset[i] = static_cast<uint16_t>(evOffset[i - 1] + azCount[i - 1]);
                irCount += azCount[i];
            }
        }
    }
    if (bad) return fail(func);
    coeffs = static_cast<int16_t*>(std::malloc(irCount * irSize * 2));
    delays = static_cast<uint8_t*>(std::malloc(irCount));
    if (!coeffs || !delays) {
        if (L37AlLogLevel) al_print("(EE)", func, "Out of memory.\n");
        return fail(func);
    }
    for (uint32_t i = 0; i < irCount * irSize; ++i)
        coeffs[i] = static_cast<int16_t>(readU16LE(f));
    for (uint32_t i = 0; i < irCount; ++i) {
        uint32_t d = static_cast<uint8_t>(std::fgetc(f));
        delays[i] = static_cast<uint8_t>(d);
        if (d >= 64u) {
            if (L37AlLogLevel)
                al_print("(EE)", func, "Invalid delays[%d]: %d (%d)\n",
                         static_cast<int>(i), static_cast<int>(d), 63);
            bad = true;
        }
    }
    if (std::feof(f)) {
        if (L37AlLogLevel) al_print("(EE)", func, "Premature end of data\n");
        return fail(func);
    }
    if (bad) return fail(func);
    result = static_cast<L37Hrtf*>(std::malloc(sizeof(L37Hrtf)));
    if (!result) {
        if (L37AlLogLevel) al_print("(EE)", func, "Out of memory.\n");
        return fail(func);
    }
    result->sampleRate = rate;
    result->irSize = irSize;
    result->evCount = static_cast<uint8_t>(evCount);
    result->azCount = azCount;
    result->evOffset = evOffset;
    result->coeffs = coeffs;
    result->delays = delays;
    result->next = gHrtfList;
    gHrtfList = result;
    std::fclose(f);
    if (L37AlLogLevel >= 3)
        al_print("(II)", "LoadHrtf", "Loaded HRTF support for format: %s %uhz\n",
                 "Stereo", rate);
    return result;
}
const char* channelName(uint32_t format) {
    switch (format) {
        case 0x1500: return "Mono";
        case 0x1501: return "Stereo";
        case 0x1502: return "Quadraphonic";
        case 0x1503: return "5.1 Surround";
        case 0x1504: return "6.1 Surround";
        case 0x1505: return "7.1 Surround";
        case 0x80000000u: return "5.1 Side";
        default: return "(unknown channels)";
    }
}
} // namespace

extern "C" const L37Hrtf* GetHrtf(L37AlcDevice* device) {
    uint32_t format = U(device, 0x40), rate = devRate(device);
    if (format == 0x1501u) {
        for (L37Hrtf* h = gHrtfList; h; h = h->next)
            if (h->sampleRate == rate) return h;
        if (L37HrtfPathList && L37HrtfPathList[0]) {
            // Comma-separated names; %r expands to rate, %% to % (TERAMATI).
            const char* p = L37HrtfPathList;
            while (*p) {
                while (*p == ',' || *p == ' ' || *p == '\t') ++p;
                if (!*p) break;
                char path[4096];
                std::size_t n = 0;
                while (*p && *p != ',') {
                    if (*p == '%' && p[1] == 'r') {
                        int w = std::snprintf(path + n, sizeof(path) - n, "%u", rate);
                        if (w > 0) n += static_cast<std::size_t>(w);
                        p += 2;
                    } else if (*p == '%' && p[1] == '%') {
                        if (n + 1 < sizeof(path)) path[n++] = '%';
                        p += 2;
                    } else if (*p == '%') {
                        if (L37AlLogLevel)
                            al_print("(EE)", "LoadHrtf", "Invalid marker '%%%c'\n", p[1]);
                        ++p; // shortcut: original resync differs in edge cases
                    } else {
                        if (n + 1 < sizeof(path)) path[n++] = *p;
                        ++p;
                    }
                }
                while (n > 0 && (path[n - 1] == ' ' || path[n - 1] == '\t')) --n;
                path[n < sizeof(path) ? n : sizeof(path) - 1] = '\0';
                if (n > 0) {
                    if (L37Hrtf* h = loadHrtfFile(path, rate)) return h;
                }
            }
        }
        if (rate == 44100u) {
            // Built-in dataset: 44100 Hz, irSize 32, evCount 19 (TERAMATI);
            // table data itself is external to this chunk.
            static L37Hrtf def = {44100, 32, 19, {0},
                                  const_cast<uint8_t*>(L37DefaultAzCount),
                                  const_cast<uint16_t*>(L37DefaultEvOffset),
                                  const_cast<int16_t*>(L37DefaultCoeffs),
                                  const_cast<uint8_t*>(L37DefaultDelays),
                                  nullptr};
            return &def;
        }
    }
    if (L37AlLogLevel)
        al_print("(EE)", "GetHrtf", "Incompatible format: %s %uhz\n",
                 channelName(format), rate);
    return nullptr;
}

// ---------------- alcReverb.c ----------------
extern "C" L37ReverbState* ReverbCreate() {
    L37ReverbState* s = static_cast<L37ReverbState*>(std::malloc(0x102a0));
    if (!s) return nullptr;
    std::memset(s, 0, 0x102a0); // original zeroes field by field (shortcut)
    P(s, 0x00) = reinterpret_cast<void*>(&ReverbDestroy);
    P(s, 0x08) = reinterpret_cast<void*>(&ReverbDeviceUpdate);
    P(s, 0x10) = reinterpret_cast<void*>(&ReverbUpdate);
    P(s, 0x18) = reinterpret_cast<void*>(&VerbProcess);
    U(s, 0x4c) = 1;            // modulation period guard (TERAMATI)
    P(s, 0x298) = s->bytes + 0x218; // late gains pointer
    return s;
}
extern "C" void ReverbDestroy(L37ReverbState* s) {
    if (!s) return;
    std::free(P(s, 0x20)); // shared delay-line buffer
    std::free(s);
}
namespace {
float lpStep(float x, float coeff, float& state) {
    float y = x + coeff * (state - x);
    state = y;
    return y;
}
float lineRead(L37ReverbState* s, std::size_t maskOff, std::size_t bufOff,
               uint32_t offset, uint32_t delay) {
    return FP(s, bufOff)[(offset - delay) & U(s, maskOff)];
}
void lineWrite(L37ReverbState* s, std::size_t maskOff, std::size_t bufOff,
               uint32_t offset, float v) {
    FP(s, bufOff)[offset & U(s, maskOff)] = v;
}
void mixTempToOut(const float* temp, float* out, uint32_t samples, float gain,
                  uint32_t chan) {
    if (gain <= 1e-5f || samples == 0) return;
    float* dst = out + chan * 2048;
    for (uint32_t i = 0; i < samples; ++i) dst[i] += gain * temp[i * 4 + (chan & 3)];
}
// Early-reflection Householder block shared by Verb/EAX (TERAMATI).
void earlyReflections(L37ReverbState* s, uint32_t offset, float early[4]) {
    float g[4] = {F(s, 0x7c), F(s, 0x80), F(s, 0x84), F(s, 0x88)};
    float r[4];
    r[0] = lineRead(s, 0x90, 0x98, offset, U(s, 0xd0));
    r[1] = lineRead(s, 0xa0, 0xa8, offset, U(s, 0xd4));
    r[2] = lineRead(s, 0xb0, 0xb8, offset, U(s, 0xd8));
    r[3] = lineRead(s, 0xc0, 0xc8, offset, U(s, 0xdc));
    float in = lineRead(s, 0x60, 0x68, offset, U(s, 0x70));
    float sum = g[0] * r[0] + g[1] * r[1] + g[2] * r[2] + g[3] * r[3];
    float v = in + 0.5f * sum;
    const std::size_t masks[4] = {0x90, 0xa0, 0xb0, 0xc0};
    const std::size_t bufs[4] = {0x98, 0xa8, 0xb8, 0xc8};
    for (int k = 0; k < 4; ++k) {
        early[k] = v - g[k] * r[k];
        lineWrite(s, masks[k], bufs[k], offset, early[k]);
    }
}
void lateInput(L37ReverbState* s, uint32_t offset, float lateIn[4]) {
    float v = lineRead(s, 0x60, 0x68, offset, U(s, 0x74)) * F(s, 0x12c);
    lineWrite(s, 0x108, 0x110, offset, v);
    lateIn[0] = v;
    lateIn[1] = lineRead(s, 0x108, 0x110, offset, U(s, 0x118));
    lateIn[2] = lineRead(s, 0x108, 0x110, offset, U(s, 0x11c));
    lateIn[3] = lineRead(s, 0x108, 0x110, offset, U(s, 0x120));
}
float inputLowpass(L37ReverbState* s, float x) {
    float coeff = F(s, 0x2c);
    float y = x + coeff * (F(s, 0x30) - x);
    F(s, 0x30) = y;
    y = y + coeff * (F(s, 0x34) - y);
    F(s, 0x34) = y;
    return y;
}
} // namespace

extern "C" void LateReverb(L37ReverbState* s, const float* in, float* out) {
    uint32_t offset = U(s, 0x290);
    // Four decay lines (buf 0x1b0/1c0/1d0/1e0) with lowpass states.
    float t[4];
    t[2] = lpStep(in[2] + F(s, 0x1a0) * lineRead(s, 0x1c8, 0x1d0, offset, U(s, 0x1f0)),
                  F(s, 0x200), F(s, 0x210));
    t[0] = lpStep(in[0] + F(s, 0x198) * lineRead(s, 0x1a8, 0x1b0, offset, U(s, 0x1e8)),
                  F(s, 0x1f8), F(s, 0x208));
    t[3] = lpStep(in[3] + F(s, 0x1a4) * lineRead(s, 0x1d8, 0x1e0, offset, U(s, 0x1ec)),
                  F(s, 0x204), F(s, 0x214));
    t[1] = lpStep(in[1] + F(s, 0x19c) * lineRead(s, 0x1b8, 0x1c0, offset, U(s, 0x1f4)),
                  F(s, 0x1fc), F(s, 0x20c));
    // Four allpass lines, common coeff +0x130, gains +0x138..0x144.
    const std::size_t masks[4] = {0x148, 0x158, 0x168, 0x178};
    const std::size_t bufs[4] = {0x150, 0x160, 0x170, 0x180};
    const std::size_t delays[4] = {0x188, 0x18c, 0x190, 0x194};
    const int order[4] = {2, 0, 3, 1}; // allpass k consumes t[order[k]]
    float a[4];
    float g = F(s, 0x130);
    for (int k = 0; k < 4; ++k) {
        float r = lineRead(s, masks[k], bufs[k], offset, U(s, delays[k]));
        float x = t[order[k]];
        a[k] = F(s, 0x138 + k * 4) * r - g * x; // fnmsub
        lineWrite(s, masks[k], bufs[k], offset, x + g * (r - g * x));
    }
    // Mixing matrix (register trace, TERAMATI; note t[2] term in out[3]).
    float coeff = F(s, 0x134), gain = F(s, 0x128);
    float pre[4];
    pre[0] = a[0] + coeff * ((a[1] - a[2]) + a[3]);
    pre[1] = a[1] + coeff * ((a[2] - a[0]) + a[3]);
    pre[2] = a[2] + coeff * ((a[0] - a[1]) + a[3]);
    pre[3] = a[3] + coeff * (t[2] - a[0] - a[2]);
    for (int k = 0; k < 4; ++k) out[k] = gain * pre[k];
    lineWrite(s, 0x1a8, 0x1b0, offset, pre[0]);
    lineWrite(s, 0x1b8, 0x1c0, offset, pre[1]);
    lineWrite(s, 0x1c8, 0x1d0, offset, pre[2]);
    lineWrite(s, 0x1d8, 0x1e0, offset, pre[3]);
}

extern "C" void VerbProcess(L37ReverbState* s, uint32_t samples, const float* in,
                            float* out) {
    float* temp = reinterpret_cast<float*>(s->bytes + 0x2a0);
    for (uint32_t i = 0; i < samples; ++i) {
        uint32_t offset = U(s, 0x290);
        float y = inputLowpass(s, in[i]);
        lineWrite(s, 0x60, 0x68, offset, y);
        float early[4];
        earlyReflections(s, offset, early);
        float lateIn[4], lateOut[4];
        lateInput(s, offset, lateIn);
        LateReverb(s, lateIn, lateOut);
        for (int k = 0; k < 4; ++k)
            temp[i * 4 + k] = lateOut[k] + early[k] * F(s, 0x78);
        U(s, 0x290) = offset + 1;
    }
    float* gains = FP(s, 0x298);
    for (uint32_t chan = 0; chan < 9; ++chan)
        mixTempToOut(temp, out, samples, gains[chan], chan);
}

extern "C" void EAXVerbProcess(L37ReverbState* s, uint32_t samples, const float* in,
                               float* out) {
    float* tempLate = reinterpret_cast<float*>(s->bytes + 0x2a0);
    float* tempEarly = reinterpret_cast<float*>(s->bytes + 0x82a0);
    for (uint32_t i = 0; i < samples; ++i) {
        uint32_t offset = U(s, 0x290);
        float y = inputLowpass(s, in[i]);
        // Modulated delay (TERAMATI): phase/depth at +0x48/+0x4c/+0x50,
        // smoothing coeff/state +0x54/+0x58, line mask/buf +0x38/+0x40.
        float phase = static_cast<float>(U(s, 0x48));
        float period = static_cast<float>(U(s, 0x4c));
        float mod = 1.0f - ::cosf(phase * kTwoPi / period);
        float depth = F(s, 0x58) + F(s, 0x54) * (F(s, 0x50) - F(s, 0x58));
        F(s, 0x58) = depth;
        float delay = 1.0f + mod * depth;
        uint32_t d = static_cast<uint32_t>(static_cast<int32_t>(delay));
        float frac = delay - static_cast<float>(d);
        float r0 = lineRead(s, 0x38, 0x40, offset, d);
        float r1 = lineRead(s, 0x38, 0x40, offset, d + 1);
        lineWrite(s, 0x38, 0x40, offset, y);
        U(s, 0x48) = (U(s, 0x48) + 1) % U(s, 0x4c);
        lineWrite(s, 0x60, 0x68, offset, r0 + frac * (r1 - r0));

        float early[4];
        earlyReflections(s, offset, early);
        for (int k = 0; k < 4; ++k)
            tempEarly[i * 4 + k] = early[k] * F(s, 0x78);
        float lateIn[4];
        lateInput(s, offset, lateIn);
        LateReverb(s, lateIn, tempLate + i * 4);
        // Echo (TERAMATI).
        float echo = F(s, 0x268) * lineRead(s, 0x248, 0x250, offset, U(s, 0x274));
        float echoIn = F(s, 0x284) * echo;
        for (int k = 0; k < 4; ++k)
            tempLate[i * 4 + k] = echoIn + F(s, 0x288) * tempLate[i * 4 + k];
        float v = echo + F(s, 0x240) * lateIn[0];
        v = lpStep(v, F(s, 0x27c), F(s, 0x280));
        float r = lineRead(s, 0x258, 0x260, offset, U(s, 0x278));
        float scaled = v * F(s, 0x26c);
        lineWrite(s, 0x258, 0x260, offset, v + F(s, 0x26c) * (r - scaled));
        lineWrite(s, 0x248, 0x250, offset, F(s, 0x270) * r - scaled); // fnmsub
        U(s, 0x290) = offset + 1;
    }
    for (uint32_t chan = 0; chan < 9; ++chan) {
        mixTempToOut(tempEarly, out, samples, F(s, 0xe0 + chan * 4), chan);
        mixTempToOut(tempLate, out, samples, F(s, 0x218 + chan * 4), chan);
    }
}

namespace {
uint32_t nextPow2Above(int32_t v) { // AllocLines sizing (TERAMATI)
    if (v == -1) return 1;
    uint32_t x = static_cast<uint32_t>(v);
    x |= x >> 1; x |= x >> 2; x |= x >> 4; x |= x >> 8; x |= x >> 16;
    return x + 1;
}
struct LineSpec { std::size_t maskOff, bufOff; float seconds; };
// Order and lengths from ReverbDeviceUpdate (TERAMATI); first line is
// (1/rate + 0.2) * rate, handled specially below.
const LineSpec kLines[] = {
    {0x38, 0x40, 0.2f},     {0x60, 0x68, 0.4f},     {0x90, 0x98, 0.0015f},
    {0xa0, 0xa8, 0.0045f},  {0xb0, 0xb8, 0.0135f},  {0xc0, 0xc8, 0.0405f},
    {0x108, 0x110, 0.0633f}, {0x148, 0x150, 0.0151f}, {0x158, 0x160, 0.0167f},
    {0x168, 0x170, 0.0183f}, {0x178, 0x180, 0.02f},   {0x1a8, 0x1b0, 0.1055f},
    {0x1b8, 0x1c0, 0.1555f}, {0x1c8, 0x1d0, 0.2305f}, {0x1d8, 0x1e0, 0.34f},
    {0x258, 0x260, 0.0133f}, {0x248, 0x250, 0.25f},
};
} // namespace

extern "C" void ReverbDeviceUpdate(L37ReverbState* s, L37AlcDevice* device) {
    float rate = static_cast<float>(devRate(device));
    uint32_t offsets[17];
    uint32_t total = 0;
    int32_t delays[17];
    for (int i = 0; i < 17; ++i) {
        float len = (i == 0) ? (1.0f / rate + 0.2f) * rate
                             : rate * kLines[i].seconds;
        delays[i] = static_cast<int32_t>(len);
        uint32_t size = nextPow2Above(delays[i]);
        U(s, kLines[i].maskOff) = size - 1;
        offsets[i] = total;
        total += size;
    }
    float* base = FP(s, 0x20);
    if (total != U(s, 0x28)) {
        if (L37AlLogLevel >= 3)
            al_print("(II)", "AllocLines",
                     "New reverb buffer length: %u samples (%f sec)\n",
                     total, static_cast<double>(total / rate));
        float* nb = static_cast<float*>(std::realloc(base, total * sizeof(float)));
        if (!nb) return; // masks updated, pointers left as offsets (quirk)
        base = nb;
        P(s, 0x20) = base;
        U(s, 0x28) = total;
    }
    for (int i = 0; i < 17; ++i) P(s, kLines[i].bufOff) = base + offsets[i];
    std::memset(base, 0, total * sizeof(float));
    F(s, 0x54) = ::powf(0.048f, 100000.0f / rate);
    // Delay taps (TERAMATI): early 0xd0.., allpass 0x188.., echo 0x278.
    I(s, 0xd0) = delays[2];  I(s, 0xd4) = delays[3];
    I(s, 0xd8) = delays[4];  I(s, 0xdc) = delays[5];
    I(s, 0x188) = delays[7]; I(s, 0x18c) = delays[8];
    I(s, 0x190) = delays[9]; I(s, 0x194) = delays[10];
    I(s, 0x278) = delays[15];
}

namespace {
// Lowpass coefficient from gain ratio + cos term (TERAMATI formula).
float lpCoeff(float gain, float cosTerm) {
    if (gain >= 0.9999f) return 0.0f;
    float g = std::fmax(gain, 0.001f);
    // Batch59: urutan FMA orig persis, dipaksa std::fmaf
    // agar kontraksi compiler tak mengubah pembulatan.
    // TERAMATI disasm ReverbUpdate 0x3044a0-0x3044c8:
    // s3=c*c, s6=g*g, s1=fmsub(c,g,1)=1-c*g,
    // s3=fmsub(s3,s6,s6)=g*g-(c*c)*(g*g),
    // s3=fnmsub(1-c,2g,s3)=(1-c)*2g-s3, fsqrt,
    // (s1-sqrt)/(1-g). Batch58 verb lp orig=0.36043027
    // rev=0.360430181 (beda 1 ulp dari kontraksi bebas);
    // simulasi float32 urutan ini = 0.36043027.
    float cc = cosTerm * cosTerm;
    float gg = g * g;
    float t = std::fmaf(-cc, gg, gg);
    float inner = std::fmaf(1.0f - cosTerm, g + g, -t);
    float num = std::fmaf(-cosTerm, g, 1.0f) - std::sqrt(inner);
    return num / (1.0f - g);
}
} // namespace

extern "C" void ReverbUpdate(L37ReverbState* s, L37AlcDevice* device,
                             L37ReverbProps* props) {
    float rate = static_cast<float>(devRate(device));
    uint32_t type = U(props, 0x00);
    bool eax = (type == 0x8000u && !L37DisableEax);
    float cosArg;
    if (eax) {
        P(s, 0x18) = reinterpret_cast<void*>(&EAXVerbProcess);
        cosArg = F(props, 0x68) * kTwoPi; // HF reference
    } else {
        cosArg = 31415.927734375f; // 5000 Hz * 2pi
        if (type == 1 || L37DisableEax)
            P(s, 0x18) = reinterpret_cast<void*>(&VerbProcess);
        // else: process pointer left unchanged (TERAMATI quirk)
    }
    float cosTerm = ::cosf(cosArg / rate);
    F(s, 0x2c) = lpCoeff(F(props, 0x10), cosTerm); // gainHF
    if (eax) {
        float modTime = F(props, 0x60), modDepth = F(props, 0x64);
        uint32_t period = static_cast<uint32_t>(static_cast<int32_t>(modTime * rate));
        if (period <= 1) period = 1;
        U(s, 0x48) = U(s, 0x48) * period / U(s, 0x4c);
        U(s, 0x4c) = period;
        F(s, 0x50) = modTime * (modDepth * 0.1f) * 0.25f * rate;
    }
    float reflDelay = F(props, 0x20), lateDelay = F(props, 0x28);
    I(s, 0x70) = static_cast<int32_t>(reflDelay * rate);
    I(s, 0x74) = static_cast<int32_t>((reflDelay + lateDelay) * rate);
    F(s, 0x78) = 0.5f * F(props, 0x0c) * F(props, 0x1c);
    const float earlySecs[4] = {0.0015f, 0.0045f, 0.0135f, 0.0405f};
    for (int k = 0; k < 4; ++k)
        F(s, 0x7c + k * 4) = ::powf(0.001f, earlySecs[k] / lateDelay);
    float density = F(props, 0x04), diffusion = F(props, 0x08);
    float densityScale = 1.0f + 4.0f * density;
    const float lateTaps[3] = {0.003165f, 0.00633f, 0.01266f};
    for (int k = 0; k < 3; ++k)
        I(s, 0x118 + k * 4) =
            static_cast<int32_t>(densityScale * lateTaps[k] * rate);
    float diffAngle = diffusion * 1.0471975803375244f; // pi/3
    float cosDiff = ::cosf(diffAngle);
    // Batch55: barrier agar compiler tidak menggabung
    // cosf+sinf(diffAngle) jadi sincosf (tak terpatch
    // recorder GOT). TERAMATI batch54 ReverbUpdate verb
    // log @5 orig cosf(x=3f567750) vs rev powf allpass:
    // prefix cosf(lp)+4 powf early cocok, cos/sin
    // diffusion rev hilang dari log = sincosf.
    // Batch57: cosDiff WAJIB jadi input barrier. Tanpa
    // dependensi itu compiler bebas menjadwalkan sinf
    // sebelum cosf (hasil cosDiff tak dipakai nilai,
    // lihat Batch56 di bawah): TERAMATI batch56 dsp
    // verb log @5 orig cosf(x=3f567750)=3f2b4c24 vs rev
    // sinf(x=3f567750)=3f3e3ebe. Input cosDiff memaksa
    // urutan cosf -> barrier -> sinf tanpa mengubah nilai.
#if defined(__aarch64__)
    __asm__ volatile("" : "+w"(diffAngle) : "w"(cosDiff));
#elif defined(__x86_64__)
    __asm__ volatile("" : "+x"(diffAngle) : "x"(cosDiff));
#else
    __asm__ volatile("" : "+m"(diffAngle) : "m"(cosDiff));
#endif
    // Batch60: pembagi terakhir cosDiff, bukan rate.
    // TERAMATI disasm 0x30463c mov v10,v0 sesudah cosf
    // (s10=cosDiff, rate di [sp,#0x1c]), 0x304650/54
    // fdiv s0,s0,sqrt3; fdiv s0,s0,s10 -> [s,#0x134].
    // Batch59 decay[3] orig tan/sqrt3=0,642 (sum cocok),
    // rev sin/sqrt3/rate ~0.
    F(s, 0x134) = ::sinf(diffAngle) / 1.7320507764816284f / cosDiff;
    float decayTime = F(props, 0x14);
    float decayRatio = F(props, 0x18);
    if (atc<uint8_t>(props, 0x34) && F(props, 0x2c) < 1.0f) {
        float limit = 1.0f / (decayTime * ::log10f(F(props, 0x2c)) / -3.0f * 343.3f);
        decayRatio = std::fmin(std::fmax(limit, 0.1f), decayRatio);
    }
    // Batch58: faktor gain props+0xc, bukan diffusion.
    // TERAMATI disasm ReverbUpdate 0x3046a8 ldp s11,s0,
    // [props,#8] (s11=diffusion, s0=gain), 0x3046c0
    // fmul s0,s0,[props,#0x24], 0x3046c8 fmul s0,s10,s0
    // -> [s,#0x128]. Batch60: s10=cosDiff (0x30463c),
    // bukan rate (rate di [sp,#0x1c], dibaca 0x304758).
    // Batch59 decay[0] orig 0,1204435 =
    // cos(0,8*pi/3)*0,6*0,3; rev rate*0,18=7938.
    F(s, 0x128) = cosDiff * (F(props, 0x0c) * F(props, 0x24));
    // Batch56: 0x12c bukan sqrt(1-cosDiff^2). TERAMATI
    // disasm 0x3046cc-0x304720 + batch55 dsp verb log @7
    // powf(0.001, y=3d7f6fd2=0.0623625): powf(0.001,
    // densityScale*0.041575/decayTime) (konstanta rodata
    // 0x7338b8), lalu sqrt(1-hasil^2) -> 0x12c. cosDiff
    // hanya dipanggil (log) untuk 0x12c; cosDiff dipakai
    // di 0x128/0x134/0x198 (batch60).
    float latePow = ::powf(0.001f,
                           densityScale * 0.041575f / decayTime);
    F(s, 0x12c) = std::sqrt(1.0f - latePow * latePow);
    F(s, 0x130) = 0.5f * diffusion * diffusion;
    const float allpassSecs[4] = {0.0151f, 0.0167f, 0.0183f, 0.02f};
    const float lateSecs[4] = {0.0211f, 0.0311f, 0.0461f, 0.068f};
    for (int k = 0; k < 4; ++k) {
        F(s, 0x138 + k * 4) = ::powf(0.001f, allpassSecs[k] / decayTime);
        float lineLen = densityScale * lateSecs[k];
        I(s, 0x1e8 + k * 4) = static_cast<int32_t>(lineLen * rate);
        float decayGain = ::powf(0.001f, lineLen / decayTime);
        // Batch60: cosDiff*decayGain, bukan rate*.
        // TERAMATI 0x3047fc fmul s0,s10,s11 (s10=cosDiff,
        // s11=powf decayGain 0x304778) -> [x26,#0x198].
        F(s, 0x198 + k * 4) = cosDiff * decayGain;
        float coeff = 0.0f;
        if (decayRatio < 4.0f) {
            float ratioGain = ::powf(0.001f, lineLen / (decayRatio * decayTime));
            float r = ratioGain / decayGain;
            coeff = std::fmin(lpCoeff(r * r, cosTerm), 0.98f);
        }
        F(s, 0x1f8 + k * 4) = coeff;
    }
    if (eax) {
        float echoTime = F(props, 0x58), echoDepth = F(props, 0x5c);
        I(s, 0x274) = static_cast<int32_t>(echoTime * rate);
        float echoGain = ::powf(0.001f, echoTime / decayTime);
        F(s, 0x240) = std::sqrt(4.0f - echoGain * echoGain);
        F(s, 0x268) = echoGain;
        F(s, 0x26c) = 0.5f * diffusion * diffusion;
        F(s, 0x270) = ::powf(0.001f, 0.0133f / decayTime);
        float coeff = 0.0f;
        if (decayRatio < 4.0f) {
            float ratioGain = ::powf(0.001f, echoTime / (decayRatio * decayTime));
            float r = ratioGain / echoGain;
            coeff = std::fmin(lpCoeff(r * r, cosTerm), 0.98f);
        }
        F(s, 0x27c) = coeff;
        F(s, 0x284) = diffusion * F(props, 0x24) * echoDepth;
        F(s, 0x288) = 4.0f - (4.0f - diffusion) * echoDepth * 0.5f;
        // Early/late pan gains via ComputeAngleGains (TERAMATI).
        uint32_t numChan = U(device, 0x164);
        float chanScale = std::fmin(std::sqrt(2.0f / static_cast<float>(numChan)), 1.0f);
        float baseGain = F(props, 0xe0) * L37EffectGain;
        const std::size_t panOff[2] = {0x40, 0x4c};
        const std::size_t gainOff[2] = {0xe0, 0x218};
        for (int k = 0; k < 2; ++k) {
            float px = F(props, panOff[k]), py = F(props, panOff[k] + 4),
                  pz = F(props, panOff[k] + 8);
            float norm = std::sqrt(px * px + py * py + pz * pz);
            if (norm > 1.0f) { px /= norm; pz /= norm; }
            // Gain uses |pan.xz| after normalization (TERAMATI).
            float gain = baseGain * (chanScale + (1.0f - chanScale) *
                                     std::sqrt(px * px + pz * pz));
            std::memset(s->bytes + gainOff[k], 0, 9 * sizeof(float));
            // TERAMATI disasm ab39a4ce 0x3049c8..0x304a5c: s0 =
            // atan2f(px, pz), s1 = pi * (1 - sqrt(px*px + pz*pz))
            // sesudah normalisasi, s2 = gain. Deklarasi lama 4-arg
            // (gain, angle) menggeser ketiganya.
            float angle = ::atan2f(px, pz);
            float elevation =
                kPi * (1.0f - std::sqrt(px * px + pz * pz));
            ComputeAngleGains(device, angle, elevation, gain,
                              reinterpret_cast<float*>(s->bytes + gainOff[k]));
        }
    } else {
        float* gains = FP(s, 0x298);
        std::memset(gains, 0, 9 * sizeof(float));
        uint32_t numChan = U(device, 0x164);
        if (numChan) {
            float gain = F(props, 0xe0) * L37EffectGain *
                         std::sqrt(2.0f / static_cast<float>(numChan));
            for (uint32_t i = 0; i < numChan; ++i)
                gains[I(device, 0x11c + i * 4)] = gain;
        }
    }
}
