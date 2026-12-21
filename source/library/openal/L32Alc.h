// L32_openal: OpenAL Soft ALc.c (55 fungsi) — reversed dari libGTASA.so
// SHA-256 ab39a4ce9f3e83ef8a54e7772b42fd86772ab720e30eb4f50ce38fb79a073355
// Layout ALCdevice/ALCcontext: TERAMATI dari DWARF (alMain.h:595/712).
// Status maks: reversed (belum verified di perangkat).
#pragma once
#include <cstddef>
#include <cstdint>
#include <pthread.h>
#include <cstdio>
#define ALC_FALSE 0
#define ALC_TRUE 1

using ALCboolean = unsigned char;
using ALCchar = char;
using ALCbyte = signed char;
using ALCubyte = unsigned char;
using ALCshort = short;
using ALCushort = unsigned short;
using ALCint = int;
using ALCuint = unsigned int;
using ALCsizei = int;
using ALCenum = int;
using ALCvoid = void;
using ALboolean = unsigned char;
using ALchar = char;
using ALbyte = signed char;
using ALubyte = unsigned char;
using ALshort = short;
using ALushort = unsigned short;
using ALint = int;
using ALuint = unsigned int;
using ALsizei = int;
using ALenum = int;
using ALfloat = float;
using ALdouble = double;
using ALvoid = void;
using RefCount = unsigned int;

enum : ALCenum {
    ALC_NO_ERROR = 0, ALC_INVALID_DEVICE = 0xA001, ALC_INVALID_CONTEXT = 0xA002,
    ALC_INVALID_ENUM = 0xA003, ALC_INVALID_VALUE = 0xA004, ALC_OUT_OF_MEMORY = 0xA005,
    ALC_MAJOR_VERSION = 0x1000, ALC_MINOR_VERSION = 0x1001, ALC_ATTRIBUTES_SIZE = 0x1002,
    ALC_ALL_ATTRIBUTES = 0x1003, ALC_DEFAULT_DEVICE_SPECIFIER = 0x1004,
    ALC_DEVICE_SPECIFIER = 0x1005, ALC_EXTENSIONS = 0x1006, ALC_FREQUENCY = 0x1007,
    ALC_REFRESH = 0x1008, ALC_SYNC = 0x1009, ALC_MONO_SOURCES = 0x1010,
    ALC_STEREO_SOURCES = 0x1011, ALC_DEFAULT_ALL_DEVICES_SPECIFIER = 0x1012,
    ALC_ALL_DEVICES_SPECIFIER = 0x1013, ALC_CAPTURE_DEVICE_SPECIFIER = 0x310,
    ALC_CAPTURE_DEFAULT_DEVICE_SPECIFIER = 0x311, ALC_CAPTURE_SAMPLES = 0x312,
    ALC_CONNECTED = 0x313,
    ALC_FORMAT_CHANNELS_SOFT = 0x1990, ALC_FORMAT_TYPE_SOFT = 0x1991,
    ALC_EFX_MAJOR_VERSION = 0x20001, ALC_EFX_MINOR_VERSION = 0x20002,
    ALC_MAX_AUXILIARY_SENDS = 0x20003,
};
// TERAMATI: DevFmtChannels 0x1500..0x1506 + 0x80000000 (5.1 Side); idx2 (Rear)
// menghasilkan "(unknown channels)"/0. DevFmtType 0x1400..0x1406.
enum DevFmtChannels : int {
    DevFmtMono = 0x1500, DevFmtStereo = 0x1501, DevFmtRear = 0x1502,
    DevFmtQuad = 0x1503, DevFmtX51 = 0x1504, DevFmtX61 = 0x1505,
    DevFmtX71 = 0x1506, DevFmtX51Side = (int)0x80000000
};
enum DevFmtType : int {
    DevFmtByte = 0x1400, DevFmtUByte = 0x1401, DevFmtShort = 0x1402,
    DevFmtUShort = 0x1403, DevFmtInt = 0x1404, DevFmtUInt = 0x1405,
    DevFmtFloat = 0x1406
};
enum DeviceType : int { Playback = 0, Capture = 1, Loopback = 2 }; // INFERENSI urutan, TERAMATI nilai 1=capture,2=loopback
enum Channel : int {
    FrontLeft = 0, FrontRight, FrontCenter, LFE, BackLeft, BackRight,
    BackCenter, SideLeft, SideRight // TERAMATI batch39 disasm WFX 0x2f9bf0: X51Side str [0x114]=4,5 (SL=7,SR=8), X71 o[6]=-1; rev lama SL=6,SR=7,BC=8 -> fail @24 orig=ff rev=06
};

struct ALCdevice_struct;
struct ALCcontext_struct;
using ALCdevice = ALCdevice_struct;
using ALCcontext = ALCcontext_struct;
struct HrtfStruct; using Hrtf = HrtfStruct;
struct bs2bStruct; using bs2b = bs2bStruct;
struct ALeffectslot;
struct ALlistener;

// UIntMap DWARF: size 0x28, array@0 size@8 maxsize@0xc limit@0x10 lock@0x14
// (lock adalah spinlock int + reader count; INFERENSI dari pola ldaxr/stlxr).
struct UIntMapEntry { ALuint key; void *value; };
struct UIntMap {
    UIntMapEntry *array;
    ALsizei size;
    ALsizei maxsize;
    ALuint limit;
    volatile int lock;       // 0x14 writer spinlock
    volatile int readCount;  // 0x18
    char _pad[0x28 - 0x1c];
};
static_assert(sizeof(UIntMap) == 0x28, "UIntMap size");
static_assert(offsetof(UIntMap, lock) == 0x14, "UIntMap.lock");

// BackendFuncs: urutan slot DWARF BackendFuncs alMain.h:429 +
// disasm ab39a4ce (OpenCapture Funcs+0x28 di alcCaptureOpen-
// Device 0x2fec90; Lock 0x58, Unlock 0x60, CaptureSamples
// 0x48, AvailableSamples 0x50, StartCapture 0x38,
// StopCapture 0x40). Batch4: urutan lama rev salah
// (OpenCapture 0x10, ResetPlayback 0x20, tanpa StopPlayback).
struct BackendFuncs {
    // Open* return ALCenum: 0 sukses, nonzero kode error
    // (TERAMATI disasm ab39a4ce alcOpenDevice 0x2fd860).
    ALCenum (*OpenPlayback)(ALCdevice *, const ALCchar *);  // 0x00
    void (*ClosePlayback)(ALCdevice *);                     // 0x08
    ALCboolean (*ResetPlayback)(ALCdevice *);               // 0x10
    void (*StartPlayback)(ALCdevice *);                     // 0x18
    void (*StopPlayback)(ALCdevice *);                      // 0x20
    ALCenum (*OpenCapture)(ALCdevice *, const ALCchar *);   // 0x28
    void (*CloseCapture)(ALCdevice *);                      // 0x30
    void (*StartCapture)(ALCdevice *);                      // 0x38
    void (*StopCapture)(ALCdevice *);                       // 0x40
    // CaptureSamples return ALCenum (TERAMATI alcCaptureSamples
    // 0x2FF6C8: w0 disimpan sebagai kode error, batch43).
    ALCenum (*CaptureSamples)(ALCdevice *, ALCvoid *, ALCuint); // 0x48
    ALCuint (*AvailableSamples)(ALCdevice *);               // 0x50
    void (*Lock)(ALCdevice *);                              // 0x58
    void (*Unlock)(ALCdevice *);                            // 0x60
    int64_t (*GetLatency)(ALCdevice *);                     // 0x68
};
static_assert(offsetof(BackendFuncs, OpenCapture) == 0x28, "OpenCapture");
static_assert(offsetof(BackendFuncs, ResetPlayback) == 0x10, "ResetPlayback");
static_assert(sizeof(BackendFuncs) == 0x70, "BackendFuncs size DWARF");
struct Backend {
    const char *name;
    BackendFuncs *funcs;
    void (*deinit)();
    ALCboolean (*probe)(int); // probe(1) TERAMATI di alcGetString
};

// ALCdevice_EX @0x16208, byte pertama = EnableHrtf (TERAMATI alcDeviceEnableHrtfMOB)
struct ALCdevice_EX { ALCboolean EnableHrtf; char _pad[7]; };

struct ALCdevice_struct {
    volatile RefCount ref;          // 0x00
    ALCboolean Connected;           // 0x04
    DeviceType Type;                // 0x08
    alignas(4) char MutexStorage[0x28]; // 0x0c CRITICAL_SECTION (pthread_mutex_t di dalamnya)
    pthread_mutex_t *MutexPtr() { return (pthread_mutex_t *)MutexStorage; }
    ALuint Frequency;               // 0x34
    ALuint UpdateSize;              // 0x38
    ALuint NumUpdates;              // 0x3c
    DevFmtChannels FmtChans;        // 0x40
    DevFmtType FmtType;             // 0x44
    ALCchar *DeviceName;            // 0x48
    volatile ALCenum LastError;     // 0x50
    ALuint MaxNoOfSources;          // 0x54
    ALuint AuxiliaryEffectSlotMax;  // 0x58
    ALCuint NumMonoSources;         // 0x5c
    ALCuint NumStereoSources;       // 0x60
    ALuint NumAuxSends;             // 0x64
    UIntMap BufferMap;              // 0x68
    UIntMap EffectMap;              // 0x90
    UIntMap FilterMap;              // 0xb8
    const struct HrtfStruct *Hrtf;               // 0xe0
    struct bs2bStruct *Bs2b;                     // 0xe8
    ALCint Bs2bLevel;               // 0xf0
    ALuint Flags;                   // 0xf4 (bit31 = running TERAMATI)
    ALuint ChannelOffsets[9];       // 0xf8
    Channel Speaker2Chan[9];        // 0x11c
    ALfloat SpeakerAngle[9];        // 0x140
    ALuint NumChan;                 // 0x164
    char _pad1[0x170 - 0x168];
    alignas(16) ALfloat SampleData1[2049];   // 0x170
    char _pad2[0x2180 - (0x170 + 2049 * 4)];
    alignas(16) ALfloat SampleData2[2049];   // 0x2180
    char _pad3[0x4190 - (0x2180 + 2049 * 4)];
    alignas(16) ALfloat DryBuffer[9][2048];  // 0x4190
    char _pad4[0x16190 - (0x4190 + 9 * 2048 * 4)];
    alignas(16) ALfloat ClickRemoval[9];     // 0x16190
    char _pad5[0x161c0 - (0x16190 + 36)];
    alignas(16) ALfloat PendingClicks[9];    // 0x161c0
    char _pad6[0x161e8 - (0x161c0 + 36)];
    ALeffectslot *DefaultSlot;      // 0x161e8
    ALCcontext *volatile ContextList; // 0x161f0
    BackendFuncs *Funcs;            // 0x161f8
    void *ExtraData;                // 0x16200
    ALCdevice_EX ex;                // 0x16208
    ALCdevice *volatile next;       // 0x16210
    char _pad7[0x16220 - 0x16218];
};
static_assert(sizeof(ALCdevice_struct) == 0x16220, "ALCdevice size DWARF");
static_assert(offsetof(ALCdevice_struct, MutexStorage) == 0x0c, "Mutex");
static_assert(offsetof(ALCdevice_struct, Frequency) == 0x34, "Frequency");
static_assert(offsetof(ALCdevice_struct, DeviceName) == 0x48, "DeviceName");
static_assert(offsetof(ALCdevice_struct, Flags) == 0xf4, "Flags");
static_assert(offsetof(ALCdevice_struct, ChannelOffsets) == 0xf8, "ChannelOffsets");
static_assert(offsetof(ALCdevice_struct, ContextList) == 0x161f0, "ContextList");
static_assert(offsetof(ALCdevice_struct, Funcs) == 0x161f8, "Funcs");
static_assert(offsetof(ALCdevice_struct, next) == 0x16210, "next");

struct ALCcontext_struct {
    volatile RefCount ref;          // 0x00
    ALlistener *Listener;           // 0x08
    UIntMap SourceMap;              // 0x10
    UIntMap EffectSlotMap;          // 0x38
    ALenum LastError;               // 0x60
    volatile ALenum UpdateSources;  // 0x64
    volatile int DistanceModel;     // 0x68
    volatile ALboolean SourceDistanceModel; // 0x6c
    volatile ALfloat DopplerFactor; // 0x70
    volatile ALfloat DopplerVelocity; // 0x74
    volatile ALfloat SpeedOfSound;  // 0x78
    volatile ALenum DeferUpdates;   // 0x7c
    void **ActiveSources;           // 0x80
    ALsizei ActiveSourceCount;      // 0x88
    ALsizei MaxActiveSources;       // 0x8c
    ALeffectslot **ActiveEffectSlots; // 0x90
    ALsizei ActiveEffectSlotCount;  // 0x98
    ALsizei MaxActiveEffectSlots;   // 0x9c
    ALCdevice *Device;              // 0xa0
    const ALCchar *ExtensionList;   // 0xa8
    ALCcontext *volatile next;      // 0xb0
};
static_assert(sizeof(ALCcontext_struct) == 0xb8, "ALCcontext size DWARF");
static_assert(offsetof(ALCcontext_struct, Device) == 0xa0, "ctx Device");
static_assert(offsetof(ALCcontext_struct, next) == 0xb0, "ctx next");

// --- 55 fungsi assignment (nama persis) ---
extern "C" {
ALCcontext *GetContextRef();
void ALCcontext_DecRef(ALCcontext *context);
ALCboolean AudioSetHRTF(ALCdevice *device, ALCboolean enable);
ALCboolean alcDeviceEnableHrtfMOB(ALCdevice *device, ALCboolean enable);
void PauseOpenSLES(ALCdevice *device, ALCboolean pause);
void alc_init();
void ReleaseThreadCtx(ALCcontext *context);
void alc_deinit();
void alc_cleanup();
void AppendAllDevicesList(const ALCchar *name);
void AppendCaptureDeviceList(const ALCchar *name);
const char *DevFmtTypeString(DevFmtType type);
const char *DevFmtChannelsString(DevFmtChannels chans);
ALuint BytesFromDevFmt(DevFmtType type);
ALuint ChannelsFromDevFmt(DevFmtChannels chans);
void ALCdevice_LockDefault(ALCdevice *device);
void ALCdevice_UnlockDefault(ALCdevice *device);
int64_t ALCdevice_GetLatencyDefault(ALCdevice *device);
void SetDefaultWFXChannelOrder(ALCdevice *device);
void SetDefaultChannelOrder(ALCdevice *device);
void ALCdevice_IncRef(ALCdevice *device);
void ALCdevice_DecRef(ALCdevice *device);
void ALCcontext_IncRef(ALCcontext *context);
void UnlockLists();
ALCenum alcGetError(ALCdevice *device);
void alcSuspendContext(ALCcontext *context);
void alcProcessContext(ALCcontext *context);
const ALCchar *alcGetString(ALCdevice *device, ALCenum param);
void alcGetIntegerv(ALCdevice *device, ALCenum param, ALCsizei size, ALCint *values);
ALCboolean alcIsExtensionPresent(ALCdevice *device, const ALCchar *extName);
void *alcGetProcAddress(ALCdevice *device, const ALCchar *funcName);
ALCenum alcGetEnumValue(ALCdevice *device, const ALCchar *enumName);
ALCcontext *alcCreateContext(ALCdevice *device, const ALCint *attrList);
void alcDestroyContext(ALCcontext *context);
ALCdevice *alcGetContextsDevice(ALCcontext *context);
void ReleaseContext(ALCcontext *context, ALCdevice *device);
ALCcontext *alcGetCurrentContext();
ALCcontext *alcGetThreadContext();
ALCboolean alcMakeContextCurrent(ALCcontext *context);
ALCcontext *VerifyContext(ALCcontext *context);
ALCboolean alcSetThreadContext(ALCcontext *context);
ALCdevice *alcOpenDevice(const ALCchar *deviceName);
void alc_initconfig();
ALCboolean alcCloseDevice(ALCdevice *device);
ALCint alcGetDeviceReferenceCount(ALCdevice *device);
ALCdevice *alcCaptureOpenDevice(const ALCchar *deviceName, ALCuint frequency,
                                ALCenum format, ALCsizei buffersize);
ALCboolean alcCaptureCloseDevice(ALCdevice *device);
void alcCaptureStart(ALCdevice *device);
void alcCaptureStop(ALCdevice *device);
void alcCaptureSamples(ALCdevice *device, ALCvoid *buffer, ALCsizei samples);
ALCdevice *alcLoopbackOpenDeviceSOFT(const ALCchar *deviceName);
ALCboolean alcIsRenderFormatSupportedSOFT(ALCdevice *device, ALCsizei freq,
                                          ALCenum channels, ALCenum type);
void alcRenderSamplesSOFT(ALCdevice *device, ALCvoid *buffer, ALCsizei samples);
ALCboolean null_reset_playback(ALCdevice *device);
ALCboolean loopback_reset_playback(ALCdevice *device);

// --- eksternal (stub di tes) ---
extern int LogLevel;
extern FILE *LogFile;
extern unsigned char TrapALError; // byte AL @0x8b45fd (raise SIGTRAP bila set); byte ALC 0x8b4648 = TrapAlcError lokal L32Alc.cpp
void al_print(const char *level, const char *func, const char *fmt, ...);
const Hrtf *GetHrtf(ALCdevice *device);
void ReleaseALSources(ALCcontext *context);
void ReleaseALAuxiliaryEffectSlots(ALCcontext *context);
void ReleaseALBuffers(ALCdevice *device);
void ReleaseALEffects(ALCdevice *device);
void ReleaseALFilters(ALCdevice *device);
ALenum InitEffect(void *effect); // 0x305678 alEffect.c
ALenum InitEffectSlot(ALeffectslot *slot); // 0x2ec070, alias nama polos di L35
ALenum InitializeEffect(ALCdevice *device, ALeffectslot *slot, const void *effect); // 0x2ed3f8
extern unsigned char DefaultEffect[0xe0]; // 0x8b4108 ALeffect, type @+0
const char *GetConfigValue(const char *section, const char *key, const char *def);
void aluInitPanning(ALCdevice *device);
void aluMixData(ALCdevice *device, ALvoid *buffer, ALsizei samples);
void LoadReverbPreset(const char *name, void *effect); // 0x3065cc
extern unsigned int CPUCapFlags;
extern float ConeScale, ZScale;
extern int DefaultResampler, EmulateEAXReverb, RTPrioLevel;
extern float ReverbBoost;
extern unsigned int DisabledEffects;
extern void *LoadedHrtfs;   // array {char* name; Hrtf* ...} INFERENSI
// ThunkLock/ThunkArraySize/ThunkArray are a 0x14 RWLock + size +
// array defined once in L38; alc_init/alc_deinit go through
// ThunkInit/ThunkExit, never pthread_mutex_init on the RWLock.
void ThunkInit();
void ThunkExit();
extern void *g_mob_configGlobals; // War Drum config; entry {int key; int value;...} stride 16 TERAMATI
extern const void *SL_IID_PLAY;
struct AlcEnumEntry { const char *name; ALenum value; };
extern const AlcEnumEntry enumeration[];
struct AlcFuncEntry { const char *name; void *func; };
extern const AlcFuncEntry alcFunctions[];
extern Backend *BackendList[]; // NULL-terminated INFERENSI
extern Backend *PlaybackBackend, *CaptureBackend, *BackendLoopback;
} // extern "C"

// global milik chunk ini (didefinisikan di .cpp)
extern "C" {
extern ALCdevice *volatile DeviceList;
extern ALCcontext *volatile GlobalContext;
extern pthread_key_t LocalContext;
extern pthread_mutex_t ListLock;
extern volatile ALCenum LastNullDeviceError;
extern ALCchar *alcAllDevicesList, *alcCaptureDeviceList;
extern std::size_t alcAllDevicesListSize, alcCaptureDeviceListSize; // orig 8 byte (0x8b40c8/0x8b40d8); ALCsizei 4 byte = akar hang alc1_append_device_lists (opensl_probe baca 8 byte)
extern ALCchar *alcDefaultAllDevicesSpecifier, *alcCaptureDefaultDeviceSpecifier;
extern pthread_once_t alc_config_once;
}
