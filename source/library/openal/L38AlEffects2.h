// L38_openal: OpenAL Soft (alcEcho/alcModulator/alcDedicated/alcRing/
// alThunk/ALu/alcThread/alExtension/alError/panning/mixer_inc) -- reversed
// from libGTASA.so arm64 SHA-256 ab39a4ce... (see assignment L38).
// Status: reversed (host tests only, NOT verified on device).
//
// Layout notes (TERAMATI from disassembly): effect states start with 4
// function pointers (Destroy/DeviceUpdate/Update/Process); output is 9
// channels with stride 2048 floats (0x2000 bytes). Device fields used by
// panning: +0x34 Frequency, +0x40 FmtChannels, +0x11c ChanMap[9],
// +0x140 ChanAngles[9], +0x164 NumChan. Context error at +0x60,
// extension string at +0xa8. Other large structs (device/source/voice)
// are modelled with named fields after the observed offsets; the full
// original layouts (device >0x161f8 bytes, source >0x59c8) are NOT
// reproduced -- shortcut, see .cpp comments.
#pragma once
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <pthread.h>

namespace l38 {

constexpr int kMaxChannels = 9;
constexpr int kMixChunk = 2048; // TERAMATI: aluMixData chunk cap 0x800

struct L38Device;
struct L38Context;
struct L38Source;
struct L38EffectState;

// Effect property block; offsets TERAMATI (Echo 0x70..0x80, Modulator
// 0x84..0x8c, Dedicated 0x90, common Gain 0xe0, Type 0x00).
struct L38EffectProps {
    int type = 0;                    // +0x00 (0x9000/0x9001 dedicated)
    char pad04_[0x70 - 0x04];
    float echoDelay = 0;             // +0x70
    float echoLrDelay = 0;           // +0x74
    float echoDamping = 0;           // +0x78
    float echoFeedback = 0;          // +0x7c
    float echoPan = 0;               // +0x80
    float modRate = 0;               // +0x84
    float modHighpass = 0;           // +0x88
    int modWaveform = 0;             // +0x8c
    float dedicatedGain = 0;         // +0x90
    char pad94_[0xe0 - 0x94];
    float gain = 0;                  // +0xe0
};
static_assert(offsetof(L38EffectProps, echoDelay) == 0x70, "");
static_assert(offsetof(L38EffectProps, gain) == 0xe0, "");

using EffectDestroyFn = void (*)(L38EffectState *);
using EffectDeviceUpdateFn = int (*)(L38EffectState *, L38Device *);
using EffectUpdateFn = void (*)(L38EffectState *, L38Device *,
                                const L38EffectProps *);
using EffectProcessFn = void (*)(L38EffectState *, unsigned samples,
                                 const float *in, float *out);

struct L38EffectState {
    EffectDestroyFn destroy = nullptr;          // +0x00
    EffectDeviceUpdateFn deviceUpdate = nullptr;// +0x08
    EffectUpdateFn update = nullptr;            // +0x10
    EffectProcessFn process = nullptr;          // +0x18
    // Echo: +0x20 buffer, +0x28 size, +0x2c/+0x30 delays, +0x34 offset,
    // gains[2][9] at +0x38, feedback +0x80, lpCoeff +0x84, lp[2] +0x88.
    // Modulator: +0x20 waveform, +0x24 index, +0x28 step, gains +0x2c,
    // lpCoeff +0x50, lp +0x54. Dedicated: gains +0x20.
    union {
        struct {
            float *buffer; int size; int delay[2]; int offset;
            float gains[2][kMaxChannels];
            float feedback; float lpCoeff; float lp[2];
        } echo;
        struct {
            int waveform; unsigned index; unsigned step;
            float gains[kMaxChannels]; float lpCoeff; float lp;
        } mod;
        struct { float gains[kMaxChannels]; } ded;
        char raw_[0x90 - 0x20];
    };
};
static_assert(sizeof(L38EffectState) == 0x90, "echo state size TERAMATI");

struct L38AuxEffect {
    L38EffectState *state = nullptr;
    float *input = nullptr; // send buffer (2048 floats)
};

struct L38Source {
    char pad00_[0x80];
    int state = 0;          // +0x80 (0x1012 playing, 0x1014 stopped)
    int fracOffset = 0;     // +0x88 (zeroed on disconnect)
    int loopCount = 0;      // +0x8c (zeroed on disconnect)
    void *bufferQueue = nullptr; // +0x90
    int position = 0;       // +0x98
    int positionSaved = 0;  // +0x9c
    // --- modelled fields (INFERENSI names; original offsets differ) ---
    L38Context *context = nullptr;
    float pos[3] = {0, 0, 0};
    float vel[3] = {0, 0, 0};
    float dir[3] = {0, 0, 0};
    float gain = 1, pitch = 1, minGain = 0, maxGain = 1;
    float refDist = 1, maxDist = 3.4028235e38f, rolloff = 1;
    float coneInner = 360, coneOuter = 360, coneOuterGain = 0;
    float coneOuterGainHF = 1;
    bool relative = false;
    int distanceModel = 0; // 0 none 1 inverse 2 inv-clamped 3 linear
                           // 4 linear-clamped 5 exponent 6 exp-clamped
    const float *data = nullptr; // mono float samples
    int dataLength = 0;
    bool looping = false;
    double step = 1;             // resample step (fixed point in orig)
    float directGains[kMaxChannels] = {};
    float sendGains[4] = {};
    float filterCoeff = 0, filterState = 0; // one-pole lowpass
    bool hrtf = false;
    float hrtfGainL = 0, hrtfGainR = 0;
};

struct L38Context {
    char pad00_[0x60];
    std::atomic<int> error{0};       // +0x60
    char pad64_[0x80 - 0x64];
    L38Source **sources = nullptr;   // +0x80
    int numSources = 0;              // +0x88
    char pad8c_[0x90 - 0x8c];
    L38AuxEffect **effects = nullptr;// +0x90
    int numEffects = 0;              // +0x98
    char pad9c_[0xa8 - 0x9c];
    const char *extensionString = nullptr; // +0xa8
    L38Context *next = nullptr;      // +0xb0
    // modelled listener/context fields
    L38Device *device = nullptr;
    float listenerPos[3] = {0, 0, 0};
    float listenerVel[3] = {0, 0, 0};
    float listenerAt[3] = {0, 0, -1};
    float listenerUp[3] = {0, 1, 0};
    float listenerGain = 1;
    float dopplerFactor = 1, speedOfSound = 343.3f;
    int distanceModel = 2;
    std::atomic<int> refCount{1};
};
static_assert(offsetof(L38Context, error) == 0x60, "");
static_assert(offsetof(L38Context, extensionString) == 0xa8, "");

struct L38Device {
    int type = 0;                    // +0x00 (2 = capture, skips config)
    unsigned char connected = 1;     // +0x04 (aluHandleDisconnect)
    char pad05_[0x34 - 0x05];
    unsigned frequency = 44100;      // +0x34
    char pad38_[0x40 - 0x38];
    int fmtChannels = 0x1501;        // +0x40
    char pad44_[0x11c - 0x44];
    int chanMap[kMaxChannels] = {};  // +0x11c
    float chanAngles[kMaxChannels] = {}; // +0x140
    int numChan = 0;                 // +0x164
    // modelled mixing state
    float *mixBuffers[kMaxChannels] = {}; // 2048 floats each, caller-owned
    int outChannels = 2;
    int outType = 0; // 0 float32, 1 int16, 2 uint8 (INFERENSI mapping)
    float gain = 1;
    L38Context *contexts = nullptr;
    bool hrtfEnabled = false;
};
static_assert(offsetof(L38Device, frequency) == 0x34, "");
static_assert(offsetof(L38Device, chanMap) == 0x11c, "");
static_assert(offsetof(L38Device, numChan) == 0x164, "");

// Ring buffer: +0x00 buf, +0x08 elemSize, +0x0c size, +0x10 readPos,
// +0x14 writePos, +0x18 mutex (TERAMATI). Header allocation 0x40 bytes.
struct L38RingBuffer {
    char *buffer = nullptr;
    int elemSize = 0;
    int size = 0;
    int readPos = 0;
    int writePos = 0;
    pthread_mutex_t mutex;
};

// RW lock (alMain.h): 5 atomic ints TERAMATI from inlined Read/WriteLock
// (+0x00 readCount, +0x04 writeCount, +0x08/+0x0c spin, +0x10 writeSpin).
struct L38RWLock {
    std::atomic<int> f[5];
    L38RWLock() { for (auto &a : f) a.store(0); }
};

struct L38Thread {
    int (*func)(void *) = nullptr; // +0x00
    void *arg = nullptr;           // +0x08
    int result = 0;                // +0x10
    char pad14_[4];
    pthread_t thread{};            // +0x18
};

// HRTF voice/device are accessed at raw offsets (TERAMATI, mixer_inc.c):
// voice+0x00 outL, +0x08 outR, +0x10 tailOut, coeffs pairs at
// +0x30+chan*0x400, delta coeffs +0x2430, delay pair +0x2830+chan*8,
// step pair +0x2878, irSize +0x2880, device +0x2890.
// device+0x04 irSize, history +0x10+chan*0x100 (64 floats),
// accumulators +0x910+chan*0x400 (128 pairs), offset +0x2d10.
struct L38HrtfVoice { alignas(8) char raw[0x2898]; };
struct L38HrtfDevice { alignas(8) char raw[0x2d18]; };

} // namespace l38

// ---- externals provided by other chunks / test stubs ----
extern "C" {
l38::L38Context *GetContextRef();
void ALCcontext_DecRef(l38::L38Context *);
void InitializeCriticalSection(void *mutex);
void al_print(const char *file, const char *func, const char *fmt, ...);
extern bool TrapALError;
extern int LogLevel;
extern float ZScale;
// Returns config string for a layout key or nullptr (mob config lookup
// inlined in original; shortcut).
const char *L38ConfigLayoutValue(const char *key);
void GetLerpedHrtfCoeffs(l38::L38Device *, float azimuth, float elevation,
                         float spread, float *coeffsL, float *coeffsR,
                         int *delayL, int *delayR);
void GetMovingHrtfCoeffs(l38::L38Device *, float azimuth, float elevation,
                         float spread, float *coeffsL, float *coeffsR,
                         int *delayL, int *delayR);
}

// ---- the 42 functions (names exactly as in binary) ----
extern "C" {
void alSetError(l38::L38Context *context, int error);
int NewThunkEntry(unsigned *id);
void FreeThunkEntry(unsigned id);
l38::L38EffectState *EchoCreate();
l38::L38EffectState *ModulatorCreate();
l38::L38EffectState *DedicatedCreate();
void ReadUnlock(l38::L38RWLock *lock);
void ThunkInit();
void aluHandleDisconnect(l38::L38Device *device);
void aluMixData(l38::L38Device *device, void *out, int samples);
void EchoDestroy(l38::L38EffectState *state);
int EchoDeviceUpdate(l38::L38EffectState *state, l38::L38Device *device);
void EchoUpdate(l38::L38EffectState *state, l38::L38Device *device,
                const l38::L38EffectProps *props);
void EchoProcess(l38::L38EffectState *state, unsigned samples,
                 const float *in, float *out);
void ModulatorDestroy(l38::L38EffectState *state);
int ModulatorDeviceUpdate(l38::L38EffectState *state, l38::L38Device *device);
void ModulatorUpdate(l38::L38EffectState *state, l38::L38Device *device,
                     const l38::L38EffectProps *props);
void ModulatorProcess(l38::L38EffectState *state, unsigned samples,
                      const float *in, float *out);
l38::L38RingBuffer *CreateRingBuffer(int elemSize, int count);
void DestroyRingBuffer(l38::L38RingBuffer *ring);
int RingBufferSize(l38::L38RingBuffer *ring);
void WriteRingBuffer(l38::L38RingBuffer *ring, const void *data, int count);
void ReadRingBuffer(l38::L38RingBuffer *ring, void *data, int count);
l38::L38Thread *StartThread(int (*func)(void *), void *arg);
void *StarterFunc(void *arg);
int StopThread(l38::L38Thread *thread);
int alGetError();
int alIsExtensionPresent(const char *name);
void *alGetProcAddress(const char *name);
int alGetEnumValue(const char *name);
void CalcSourceParams(l38::L38Source *voice, l38::L38Source *source);
void CalcNonAttnSourceParams(l38::L38Source *voice, l38::L38Source *source);
void ThunkExit();
void ComputeAngleGains(l38::L38Device *device, float *gains, float angle,
                       float elevation, float gain);
void MixSource(l38::L38Source *source, l38::L38Device *device, int samples);
void aluInitPanning(l38::L38Device *device);
void DedicatedDestroy(l38::L38EffectState *state);
int DedicatedDeviceUpdate(l38::L38EffectState *state, l38::L38Device *device);
void DedicatedUpdate(l38::L38EffectState *state, l38::L38Device *device,
                     const l38::L38EffectProps *props);
void DedicatedProcess(l38::L38EffectState *state, unsigned samples,
                      const float *in, float *out);
void MixDirect_Hrtf_C(l38::L38HrtfVoice *voice, const float *data,
                      unsigned chan, unsigned offset, unsigned total,
                      unsigned samples);
void MixDirect_Hrtf_SUFFIX(l38::L38HrtfVoice *voice, const float *data,
                           unsigned chan, unsigned offset, unsigned total,
                           unsigned samples);
}
