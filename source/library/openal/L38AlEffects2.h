// L38_openal: OpenAL Soft (alcEcho/alcModulator/alcDedicated/alcRing/
// alThunk/ALu/alcThread/alExtension/alError/panning/mixer_inc) -- reversed
// from libGTASA.so arm64 SHA-256 ab39a4ce... (see assignment L38).
// Status: reversed (host tests only, NOT verified on device).
//
// Layout notes: effect/panning structs below retain the older modelled
// fields used by non-mixer functions. Mixer structs (Mix*) reproduce the
// DWARF layouts from libGTASA.so ab39a4ce OpenAL CU exactly (sizes and
// offsets static_asserted): ALsource 0x59e0, ALCcontext 0xb8,
// ALCdevice 0x16220, ALlistener 0x84, ALbuffer 0x50, ALeffectslot
// 0x2110. There is no separate ALvoice in this build; voice state is
// ALsource.Hrtf + ALsource.Params.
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

// Modulator state exactly as allocated: ModulatorCreate mallocs 0x58
// (TERAMATI 0x2edfa8), not the 0x90 echo-sized L38EffectState above.
// Accessing the allocation through L38EffectState made GCC emit
// -Warray-bounds (object partly outside 'unsigned char [88]') and left
// room to write echo.* fields past the end of the heap block. The
// common 0x20 function-pointer prefix and every modulator field keep
// their observed offsets; the extern "C" Modulator* signatures still
// take/return the generic L38EffectState* (the type callers store),
// and the cast to this exact-size type happens at the boundary of
// ModulatorCreate/Destroy/Update/Process. The union `mod` member
// above is retained only as the generic/test view of the same bytes;
// new code must use this type. Allocation size is unchanged.
struct L38ModulatorState {
    EffectDestroyFn destroy = nullptr;          // +0x00
    EffectDeviceUpdateFn deviceUpdate = nullptr;// +0x08
    EffectUpdateFn update = nullptr;            // +0x10
    EffectProcessFn process = nullptr;          // +0x18
    int waveform;                               // +0x20
    unsigned index;                             // +0x24
    unsigned step;                              // +0x28
    float gains[kMaxChannels];                  // +0x2c..0x50
    float lpCoeff;                              // +0x50
    float lp;                                   // +0x54..0x58
};
static_assert(sizeof(L38ModulatorState) == 0x58,
              "modulator state size TERAMATI (malloc 0x58)");
static_assert(alignof(L38ModulatorState) == alignof(L38EffectState), "");
static_assert(offsetof(L38ModulatorState, destroy) == 0x00, "");
static_assert(offsetof(L38ModulatorState, deviceUpdate) == 0x08, "");
static_assert(offsetof(L38ModulatorState, update) == 0x10, "");
static_assert(offsetof(L38ModulatorState, process) == 0x18, "");
static_assert(offsetof(L38ModulatorState, waveform) == 0x20, "");
static_assert(offsetof(L38ModulatorState, index) == 0x24, "");
static_assert(offsetof(L38ModulatorState, step) == 0x28, "");
static_assert(offsetof(L38ModulatorState, gains) == 0x2c, "");
static_assert(offsetof(L38ModulatorState, lpCoeff) == 0x50, "");
static_assert(offsetof(L38ModulatorState, lp) == 0x54, "");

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


// ---- DWARF mixer layouts (batch6 port) ----
struct MixHrtf;
struct MixEffectSlot;
struct MixContext;
struct MixDevice;
struct MixSourceState;
struct MixBuffer {
    void* data; int frequency; int format; int sampleLen;
    int fmtChannels; int fmtType; int originalChannels; int originalType;
    int originalSize; int loopStart; int loopEnd; int ref; char lock[0x14];
    int id; char pad4c_[4];
};
static_assert(sizeof(MixBuffer)==0x50,"");
static_assert(offsetof(MixBuffer,sampleLen)==0x10,"");
static_assert(offsetof(MixBuffer,loopStart)==0x28,"");
struct MixBufferItem { MixBuffer* buffer; MixBufferItem* next; MixBufferItem* prev; };
static_assert(sizeof(MixBufferItem)==0x18,"");
struct MixHrtf {
    unsigned sampleRate; unsigned irSize; unsigned char evCount; char pad09_[7];
    const unsigned char* azCount; const unsigned short* evOffset;
    const short* coeffs; const unsigned char* delays; MixHrtf* next;
};
static_assert(sizeof(MixHrtf)==0x38,"");
struct MixBs2b {
    int level; int srate; double a0_lo; double b1_lo; double a0_hi;
    double a1_hi; double b1_hi; float gain; char pad34_[4];
    double asis[2]; double lo[2]; double hi[2];
};
static_assert(sizeof(MixBs2b)==104,"");
struct MixHrtfState {
    unsigned char moving; char pad01_[3]; int counter; char pad08_[8];
    float history[9][64]; float values[9][128][2]; int offset; char pad_[12];
};
static_assert(sizeof(MixHrtfState)==0x2d20,"");
static_assert(offsetof(MixHrtfState,offset)==0x2d10,"");
struct MixHrtfParams {
    float gain; float dir[3]; float coeffs[9][128][2];
    float coeffStep[128][2]; unsigned delay[9][2]; int delayStep[2];
    unsigned irSize; char pad_[12];
};
static_assert(sizeof(MixHrtfParams)==0x2870,"");
struct MixDirectParams {
    float (*outBuffer)[2048]; float* clickRemoval; float* pendingClicks;
    char pad18_[8];
    struct { MixHrtfParams params; MixHrtfState* state; char pad_[8]; } hrtf;
    float gains[9][9]; float iirCoeff; float history[18];
};
static_assert(sizeof(MixDirectParams)==0x2a30,"");
static_assert(offsetof(MixDirectParams,gains)==0x28a0,"");
static_assert(offsetof(MixDirectParams,iirCoeff)==0x29e4,"");
struct MixSendParams {
    MixEffectSlot* slot; float gain; float iirCoeff; float history[18];
};
static_assert(sizeof(MixSendParams)==0x58,"");
using MixResampleFn = void (*)(const float*, unsigned, unsigned, float*, unsigned);
using MixDryFn = void (*)(const MixDirectParams*, const float*, unsigned, unsigned, unsigned, unsigned);
using MixWetFn = void (*)(const MixSendParams*, const float*, unsigned, unsigned, unsigned);
struct MixSourceParams {
    MixResampleFn resample; MixDryFn dryMix; MixWetFn wetMix; int step;
    char pad1c_[4]; MixDirectParams direct; MixSendParams send[4];
};
static_assert(sizeof(MixSourceParams)==0x2bb0,"");
static_assert(offsetof(MixSourceParams,direct)==0x20,"");
static_assert(offsetof(MixSourceParams,send)==0x2a50,"");
struct MixSourceSend { MixEffectSlot* slot; float gain; float gainHF; };
struct MixSourceState {
    float pitch; float gain; float outerGain; float minGain; float maxGain;
    float innerAngle; float outerAngle; float refDistance; float maxDistance;
    float rollOffFactor; float position[3]; float velocity[3]; float orientation[3];
    unsigned char headRelative; unsigned char looping; char pad4e_[2];
    int distanceModel; unsigned char directChannels; unsigned char dryGainHFAuto;
    unsigned char wetGainAuto; unsigned char wetGainHFAuto;
    float outerGainHF; float airAbsorptionFactor; float roomRolloffFactor;
    float dopplerFactor; int resampler; char pad6c_[4]; double offset;
    int offsetType; int sourceType; int state; int newState;
    unsigned positionSamples; unsigned positionFraction;
    MixBufferItem* queue; unsigned buffersInQueue; unsigned buffersPlayed;
    unsigned numChannels; unsigned sampleSize; float directGain; float directGainHF;
    MixSourceSend send[4]; MixHrtfState hrtf; MixSourceParams params;
    int needsUpdate; char pad59c4_[4];
    void (*update)(MixSourceState*, const MixContext*); unsigned id; char pad59d4_[12];
};
static_assert(sizeof(MixSourceState)==0x59e0,"");
static_assert(offsetof(MixSourceState,state)==0x80,"");
static_assert(offsetof(MixSourceState,queue)==0x90,"");
static_assert(offsetof(MixSourceState,hrtf)==0xf0,"");
static_assert(offsetof(MixSourceState,params)==0x2e10,"");
static_assert(offsetof(MixSourceState,needsUpdate)==0x59c0,"");
static_assert(offsetof(MixSourceState,update)==0x59c8,"");
struct MixListener {
    float position[3]; float velocity[3]; float forward[3]; float up[3];
    float gain; float metersPerUnit;
    struct { float matrix[16]; float velocity[3]; } params;
};
static_assert(sizeof(MixListener)==0x84,"");
struct MixContext {
    int ref; char pad04_[4]; MixListener* listener; char maps[0x50];
    int lastError; int updateSources; int distanceModel;
    unsigned char sourceDistanceModel; char pad6d_[3];
    float dopplerFactor; float dopplerVelocity; float speedOfSound;
    int deferUpdates; MixSourceState** activeSources; int activeSourceCount;
    int maxActiveSources; MixEffectSlot** activeEffectSlots;
    int activeEffectSlotCount; int maxActiveEffectSlots; MixDevice* device;
    const char* extensionList; MixContext* next;
};
static_assert(sizeof(MixContext)==0xb8,"");
static_assert(offsetof(MixContext,updateSources)==0x64,"");
static_assert(offsetof(MixContext,activeSources)==0x80,"");
static_assert(offsetof(MixContext,device)==0xa0,"");
struct MixEffectState {
    void (*destroy)(MixEffectState*);
    int (*deviceUpdate)(MixEffectState*, MixDevice*);
    void (*update)(MixEffectState*, MixDevice*, const void*);
    void (*process)(MixEffectState*, unsigned, const float*, float*);
};
static_assert(sizeof(MixEffectState)==0x20,"");
struct MixEffectSlot {
    char effect[0xe0]; float gain; unsigned char auxSendAuto; char pade5_[3];
    int needsUpdate; char padec_[4];
};

static_assert(offsetof(MixEffectSlot,gain)==0xe0,"");
static_assert(offsetof(MixEffectSlot,needsUpdate)==0xe8,"");
// Full slot accessed by raw offsets in mixer (WetBuffer +0x100,
// ClickRemoval +0x2100, PendingClicks +0x2104, EffectState +0xf0).
struct MixBackendFuncs {
    void* openPlayback; void* closePlayback; void* resetPlayback;
    void* startPlayback; void* stopPlayback; void* openCapture;
    void* closeCapture; void* startCapture; void* stopCapture;
    void* captureSamples; void* availableSamples;
    void (*lock)(MixDevice*); void (*unlock)(MixDevice*); void* getLatency;
};
static_assert(sizeof(MixBackendFuncs)==0x70,"");
struct MixDevice {
    int ref; unsigned char connected; char pad05_[3]; int type;
    char mutex[0x28]; unsigned frequency; unsigned updateSize; unsigned numUpdates;
    int fmtChans; int fmtType; char* deviceName; int lastError;
    int maxNoOfSources; int auxiliaryEffectSlotMax; int numMonoSources;
    int numStereoSources; unsigned numAuxSends; char maps[0x78];
    const MixHrtf* hrtf; MixBs2b* bs2b; int bs2bLevel; unsigned flags;
    int channelOffsets[9]; int speaker2Chan[9]; float speakerAngle[9];
    unsigned numChan; char pad168_[8];
    float sampleData1[2049]; char pad2174_[12];
    float sampleData2[2049]; char pad4184_[12];
    float dryBuffer[9][2048]; float clickRemoval[9]; char pad161b4_[12];
    float pendingClicks[9]; char pad161e4_[4]; MixEffectSlot* defaultSlot; MixContext* contextList;
    MixBackendFuncs* funcs; void* extraData;
    struct { unsigned char enableHrtf; char pad_[7]; } ex;
    MixDevice* next; char pad16218_[8];
};
static_assert(sizeof(MixDevice)==0x16220,"");
static_assert(offsetof(MixDevice,frequency)==0x34,"");
static_assert(offsetof(MixDevice,fmtChans)==0x40,"");
static_assert(offsetof(MixDevice,hrtf)==0xe0,"");
static_assert(offsetof(MixDevice,channelOffsets)==0xf8,"");
static_assert(offsetof(MixDevice,speaker2Chan)==0x11c,"");
static_assert(offsetof(MixDevice,numChan)==0x164,"");
static_assert(offsetof(MixDevice,sampleData1)==0x170,"");
static_assert(offsetof(MixDevice,dryBuffer)==0x4190,"");
static_assert(offsetof(MixDevice,clickRemoval)==0x16190,"");
static_assert(offsetof(MixDevice,defaultSlot)==0x161e8,"");
static_assert(offsetof(MixDevice,funcs)==0x161f8,"");
static_assert(offsetof(MixDevice,ex)==0x16208,"");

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
extern float ConeScale;
// Returns config string for a layout key or nullptr (mob config lookup
// inlined in original; shortcut).
const char *L38ConfigLayoutValue(const char *key);
void GetLerpedHrtfCoeffs(const l38::MixHrtf *hrtf, float elevation,
                         float azimuth, float gain, float (*coeffs)[2],
                         unsigned *delays);
int GetMovingHrtfCoeffs(const l38::MixHrtf *hrtf, float elevation,
                        float azimuth, float gain, float delta, int counter,
                        float (*coeffs)[2], unsigned *delays,
                        float (*coeffStep)[2], int *delayStep);
void Resample_copy32_C(const float *in, unsigned frac, unsigned increment,
                       float *out, unsigned samples);
void Resample_point32_C(const float *in, unsigned frac, unsigned increment,
                        float *out, unsigned samples);
void Resample_lerp32_C(const float *in, unsigned frac, unsigned increment,
                       float *out, unsigned samples);
void Resample_cubic32_C(const float *in, unsigned frac, unsigned increment,
                        float *out, unsigned samples);
void MixDirect_C(const l38::MixDirectParams *params, const float *in,
                 unsigned chan, unsigned outPos, unsigned bufferSize,
                 unsigned samples);
void MixSend_C(const l38::MixSendParams *params, const float *in,
               unsigned outPos, unsigned bufferSize, unsigned samples);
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
void aluHandleDisconnect(l38::MixDevice *device);
void aluMixData(l38::MixDevice *device, void *out, int samples);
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
void CalcSourceParams(l38::MixSourceState *source, const l38::MixContext *context);
void CalcNonAttnSourceParams(l38::MixSourceState *source, const l38::MixContext *context);
void ThunkExit();
void ComputeAngleGains(const l38::L38Device *device, float angle,
                       float hwidth, float ingain, float *gains);
void MixSource(l38::MixSourceState *source, l38::MixDevice *device, unsigned samples);
void aluInitPanning(l38::L38Device *device);
void DedicatedDestroy(l38::L38EffectState *state);
int DedicatedDeviceUpdate(l38::L38EffectState *state, l38::L38Device *device);
void DedicatedUpdate(l38::L38EffectState *state, l38::L38Device *device,
                     const l38::L38EffectProps *props);
void DedicatedProcess(l38::L38EffectState *state, unsigned samples,
                      const float *in, float *out);
void MixDirect_Hrtf_C(const l38::MixDirectParams *voice, const float *data,
                      unsigned chan, unsigned offset, unsigned total,
                      unsigned samples);
void MixDirect_Hrtf_SUFFIX(const l38::MixDirectParams *voice, const float *data,
                           unsigned chan, unsigned offset, unsigned total,
                           unsigned samples);
}
