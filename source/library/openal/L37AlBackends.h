// L37_openal: OpenAL Soft backends/effects (null, loopback, android, bs2b,
// hrtf, mixer_c resample/mix, alcReverb) reversed from libGTASA.so
// (SHA-256 ab39a4ce...073355). Status: reversed (not verified on device).
// Struct layouts below match the byte offsets observed in disassembly
// (TERAMATI); field names are INFERENSI from upstream OpenAL Soft logic.
#pragma once
#include <cstddef>
#include <cstdint>

struct L37Bs2b { // offsets TERAMATI
    int32_t level;   // 0x00
    int32_t srate;   // 0x04
    double a0;       // 0x08
    double b1;       // 0x10
    double a1;       // 0x18
    double b2;       // 0x20
    double b0;       // 0x28
    float gain;      // 0x30
    uint32_t pad34;  // 0x34
    double last[2];  // 0x38,0x40
    double lo[2];    // 0x48,0x50
    double hi[2];    // 0x58,0x60
};

struct L37Hrtf { // size 0x38, offsets TERAMATI
    uint32_t sampleRate;      // 0x00
    uint32_t irSize;          // 0x04
    uint8_t evCount;          // 0x08
    uint8_t pad09[7];
    uint8_t* azCount;         // 0x10
    uint16_t* evOffset;       // 0x18
    int16_t* coeffs;          // 0x20
    uint8_t* delays;          // 0x28
    L37Hrtf* next;            // 0x30
};

// ALCdevice is only accessed through observed offsets:
//  +0x04 connected byte, +0x34 Frequency, +0x38 UpdateSize, +0x40 Format,
//  +0x48 DeviceName, +0x11c channel map (int per channel), +0x164 NumChannels,
//  +0x16200 backend private data pointer.
struct L37AlcDevice { alignas(16) unsigned char bytes[0x16208]; };
struct L37ReverbState { alignas(16) unsigned char bytes[0x102a0]; }; // malloc 0x102a0
struct L37ReverbProps { alignas(8) unsigned char bytes[0xe8]; };    // EAX props by offset
struct L37BackendFuncs { void* fn[14]; };                           // 0x70 bytes copied
struct L37MixVoice { alignas(16) unsigned char bytes[0x4000]; };    // MixDirect offsets
struct L37MixSend { float* buffer; float gain; };                   // +0x00, +0x08

// Host-provided externals (stubbed in tests; real ones live in other chunks).
extern "C" {
void al_print(const char* level, const char* func, const char* fmt, ...);
void* StartThread(void* (*fn)(void*), void* arg);
uint32_t timeGetTime();
void aluMixData(L37AlcDevice* device, void* samples, int frames);
void ComputeAngleGains(const L37AlcDevice* device, float angle,
                       float hwidth, float ingain, float* gains);
void* GetJavaVM();
void ALCdevice_LockDefault(L37AlcDevice* device);
void ALCdevice_UnlockDefault(L37AlcDevice* device);
int64_t ALCdevice_GetLatencyDefault(L37AlcDevice* device);
// Reset entry points live in the L32 chunk (null_reset_playback
// 0x319ce8 / loopback_reset_playback 0x31a82c, ledger names).
// Declared with this chunk's device type; the table slot must hold
// the real function, not a chunk-local stub (batch20 audit: the
// previous L37* declarations resolved to .bss stubs in libdtrev, so
// alc_null_init/alc_loopback_init filled ResetPlayback with a
// non-function address while the adapter only checked non-null).
int null_reset_playback(L37AlcDevice* device);
int loopback_reset_playback(L37AlcDevice* device);
}

// Globals that were file-scope in the original (config/log/android hooks).
extern int L37AlLogLevel;                 // al_print gate (0=EE, >=3=II)
extern bool L37DisableEax;                // byte checked in ReverbUpdate
extern float L37EffectGain;               // global gain multiplied in ReverbUpdate
extern const char* L37HrtfPathList;       // config value: comma list, %r = rate
extern "C" char* alcAllDevicesList;        // AppendList target alc_null_probe (orig 0x8b40c0)
extern "C" std::size_t alcAllDevicesListSize; // orig 0x8b40c8, 8 byte
extern "C" int LogLevel;                  // gate al_print orig alc_null_probe
struct L37AndroidCallbacks {
    void (*suspend)();
    void (*resume)();
    void (*setJavaVM)(void* vm);
};
extern L37AndroidCallbacks L37AndroidCb;
// Built-in 44100 Hz HRTF tables (data itself is outside this chunk).
extern const uint8_t L37DefaultAzCount[];
extern const uint16_t L37DefaultEvOffset[];
extern const int16_t L37DefaultCoeffs[];
extern const uint8_t L37DefaultDelays[];

extern "C" {
// alcReverb.c
L37ReverbState* ReverbCreate();
void ReverbDestroy(L37ReverbState* state);
void ReverbDeviceUpdate(L37ReverbState* state, L37AlcDevice* device);
void ReverbUpdate(L37ReverbState* state, L37AlcDevice* device, L37ReverbProps* props);
void VerbProcess(L37ReverbState* state, uint32_t samples, const float* in, float* out);
void EAXVerbProcess(L37ReverbState* state, uint32_t samples, const float* in, float* out);
void LateReverb(L37ReverbState* state, const float* in, float* out);
// hrtf.c
const L37Hrtf* GetHrtf(L37AlcDevice* device);
void GetLerpedHrtfCoeffs(const L37Hrtf* hrtf, float elevation, float azimuth,
                         float gain, float (*coeffs)[2], uint32_t* delays);
uint32_t GetHrtfIrSize(const L37Hrtf* hrtf);
float CalcHrtfDelta(const float* oldDir, const float* newDir, float oldGain, float newGain);
int GetMovingHrtfCoeffs(const L37Hrtf* hrtf, float elevation, float azimuth,
                        float gain, float delta, int counter,
                        float (*coeffs)[2], uint32_t* delays,
                        float (*coeffStep)[2], int32_t* delayStep);
void FreeHrtfs();
// bs2b.c
void bs2b_cross_feed(L37Bs2b* bs2b, float* sample);
void bs2b_set_level(L37Bs2b* bs2b, uint32_t level);
uint32_t bs2b_get_level(L37Bs2b* bs2b);
void bs2b_set_srate(L37Bs2b* bs2b, uint32_t srate);
uint32_t bs2b_get_srate(L37Bs2b* bs2b);
void bs2b_clear(L37Bs2b* bs2b);
// android.c
int android_JNI_OnLoad(void* vm, void* reserved);
void OpenAL_Android_Init();
void* alcGetJavaVM();
void JNI_OnUnload(void* vm, void* reserved);
void alcSuspend();
void alcResume();
// null.c
int alc_null_init(L37BackendFuncs* backend);
void alc_null_deinit();
void alc_null_probe(int type);
int null_open_playback(L37AlcDevice* device, const char* name);
void null_close_playback(L37AlcDevice* device);
int null_start_playback(L37AlcDevice* device);
void null_stop_playback(L37AlcDevice* device);
int NullProc(void* arg);
// loopback.c
int alc_loopback_init(L37BackendFuncs* backend);
void alc_loopback_deinit();
void alc_loopback_probe(int type);
int loopback_open_playback(L37AlcDevice* device, const char* name);
void loopback_close_playback(L37AlcDevice* device);
int loopback_start_playback(L37AlcDevice* device);
void loopback_stop_playback(L37AlcDevice* device);
// mixer_c.c (signatures from assert string, TERAMATI)
void Resample_copy32_C(const float* in, uint32_t frac, uint32_t increment, float* out, uint32_t samples);
void Resample_point32_C(const float* in, uint32_t frac, uint32_t increment, float* out, uint32_t samples);
void Resample_lerp32_C(const float* in, uint32_t frac, uint32_t increment, float* out, uint32_t samples);
void Resample_cubic32_C(const float* in, uint32_t frac, uint32_t increment, float* out, uint32_t samples);
void MixDirect_C(L37MixVoice* voice, const float* in, uint32_t send, uint32_t outPos,
                 uint32_t bufferSize, uint32_t samples);
void MixSend_C(L37MixSend* send, const float* in, uint32_t outPos, uint32_t bufferSize,
               uint32_t samples);
}
