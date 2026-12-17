#pragma once

// L36_openal — OpenAL Soft (AndNSight/OSWrapper/OAL/Soft) chunk:
// alConfigMob.c, alListener.c, alcConfig.c, audiotrack.c, opensl.c.
// 53 functions reversed from libGTASA.so (SHA-256 ab39a4ce...)
// disassembly + DWARF layouts. Status: reversed, NOT verified.
// Labels: TERAMATI = read directly from disassembly/DWARF,
// INFERENSI = naming/meaning inferred, BELUM TERBUKTI = unproven.

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <pthread.h>

#include "../../core/Types.h"

using ALenum = int;
using ALint = int;
using ALuint = unsigned int;
using ALfloat = float;
using ALboolean = unsigned char;
using ALCenum = int;
using ALCboolean = unsigned char;

// ---- ALlistener (DWARF alListener.h:10, size 0x84) ----
struct ALlistener {
    volatile ALfloat Position[3];     // 0x00
    volatile ALfloat Velocity[3];     // 0x0c
    volatile ALfloat Forward[3];      // 0x18
    volatile ALfloat Up[3];           // 0x24
    volatile ALfloat Gain;            // 0x30
    volatile ALfloat MetersPerUnit;   // 0x34
    struct {
        ALfloat Matrix[4][4];         // 0x38
        ALfloat Velocity[3];          // 0x78
    } Params;
};
VALIDATE_SIZE(ALlistener, 0x84);
VALIDATE_OFFSET(ALlistener, Gain, 0x30);
VALIDATE_OFFSET(ALlistener, Params, 0x38);

struct ALCdevice_struct;
struct ALCcontext_struct;
using ALCdevice = ALCdevice_struct;
using ALCcontext = ALCcontext_struct;

// ---- BackendFuncs (DWARF alMain.h:429, size 0x70) ----
struct BackendFuncs {
    ALCenum (*OpenPlayback)(ALCdevice* device, const char* name);  // 0x00
    void (*ClosePlayback)(ALCdevice* device);                      // 0x08
    ALCboolean (*ResetPlayback)(ALCdevice* device);                // 0x10
    ALCboolean (*StartPlayback)(ALCdevice* device);                // 0x18
    void (*StopPlayback)(ALCdevice* device);                       // 0x20
    void* OpenCapture;                                             // 0x28
    void* CloseCapture;                                            // 0x30
    void* StartCapture;                                            // 0x38
    void* StopCapture;                                             // 0x40
    void* CaptureSamples;                                          // 0x48
    void* AvailableSamples;                                        // 0x50
    void (*Lock)(ALCdevice* device);                               // 0x58
    void (*Unlock)(ALCdevice* device);                             // 0x60
    void* GetLatency;                                              // 0x68
};
VALIDATE_SIZE(BackendFuncs, 0x70);
VALIDATE_OFFSET(BackendFuncs, Lock, 0x58);

// ---- ALCdevice (DWARF alMain.h:595, size 0x16220; only fields
// this chunk touches are named, rest is padding) ----
struct ALCdevice_struct {
    char pad_0000[0x34];
    ALuint Frequency;          // 0x34
    ALuint UpdateSize;         // 0x38
    ALuint NumUpdates;         // 0x3c
    int FmtChans;              // 0x40 DevFmtChannels
    int FmtType;               // 0x44 DevFmtType
    const char* DeviceName;    // 0x48 (char* in DWARF)
    char pad_0050[0xf8 - 0x50];
    ALuint ChannelOffsets[9];  // 0xf8
    char pad_011c[0x161f8 - 0x11c];
    BackendFuncs* Funcs;       // 0x161f8
    void* ExtraData;           // 0x16200
    char pad_16208[0x16220 - 0x16208];
};
VALIDATE_SIZE(ALCdevice_struct, 0x16220);
VALIDATE_OFFSET(ALCdevice_struct, Frequency, 0x34);
VALIDATE_OFFSET(ALCdevice_struct, FmtChans, 0x40);
VALIDATE_OFFSET(ALCdevice_struct, ChannelOffsets, 0xf8);
VALIDATE_OFFSET(ALCdevice_struct, Funcs, 0x161f8);
VALIDATE_OFFSET(ALCdevice_struct, ExtraData, 0x16200);

// DevFmtChannels / DevFmtType (DWARF enumerators, TERAMATI)
enum {
    DevFmtMono = 0x1500, DevFmtStereo = 0x1501, DevFmtQuad = 0x1503,
    DevFmtX51 = 0x1504, DevFmtX61 = 0x1505, DevFmtX71 = 0x1506,
    DevFmtX51Side = static_cast<int>(0x80000000u),
    DevFmtByte = 0x1400, DevFmtUByte = 0x1401, DevFmtShort = 0x1402,
    DevFmtUShort = 0x1403, DevFmtInt = 0x1404, DevFmtUInt = 0x1405,
    DevFmtFloat = 0x1406,
};

// ---- ALCcontext (DWARF alc.h, size 0xb8) ----
struct ALCcontext_struct {
    char pad_0000[0x08];       // ref
    ALlistener* Listener;      // 0x08
    char pad_0010[0x60 - 0x10];
    volatile ALenum LastError; // 0x60 (atomic in original)
    volatile int UpdateSources;// 0x64
    char pad_0068[0xa0 - 0x68];
    ALCdevice* Device;         // 0xa0
    char pad_00a8[0xb8 - 0xa8];
};
VALIDATE_SIZE(ALCcontext_struct, 0xb8);
VALIDATE_OFFSET(ALCcontext_struct, LastError, 0x60);
VALIDATE_OFFSET(ALCcontext_struct, Device, 0xa0);

// ---- alcConfig.c structures (TERAMATI from strides 0x18/0x10) ----
struct CfgEntry {
    char* key;
    char* value;
};
struct CfgBlock {
    char* name;
    CfgEntry* entries;
    unsigned int count;
    unsigned int pad;
};
VALIDATE_SIZE(CfgEntry, 0x10);
VALIDATE_SIZE(CfgBlock, 0x18);

// ---- alConfigMob.c entries (TERAMATI: key at 0, value union at 8,
// array terminated by key==0) ----
struct MobConfigEntry {
    int key;
    int pad;
    union {
        void* ptr;
        const char* str;
        int i;
        unsigned int u;
        float f;
    } value;
};
VALIDATE_SIZE(MobConfigEntry, 0x10);

// ---- backend ExtraData layouts ----
struct AndroidExtra {          // calloc(1,0x10) in android_open_playback
    pthread_t thread;          // 0x00
    volatile int running;      // 0x08
    int pad;
};
struct OpenSLExtra {           // calloc(1,0x30) in opensl_open_playback
    void* engineObject;        // 0x00
    void* engineItf;           // 0x08
    void* outputMix;           // 0x10
    void* playerObject;        // 0x18
    void* buffer;              // 0x20
    unsigned int bufferSize;   // 0x28
    unsigned int frameSize;    // 0x2c
};
VALIDATE_SIZE(OpenSLExtra, 0x30);

// ---- globals defined by this chunk (local b/d/r in original) ----
extern CfgBlock* cfgBlocks;
extern unsigned int cfgCount;
extern char buffer[1024];
extern void* javaVM;
extern void* env;
extern void* cAudioTrack;
extern void* mAudioTrack;
extern void* mGetMinBufferSize;
extern void* mPlay;
extern void* mPause;
extern void* mStop;
extern void* mRelease;
extern void* mWrite;
extern unsigned char audioTrackPlaying;
extern const char android_device[];
extern const char opensl_device[];
extern BackendFuncs android_funcs;
extern BackendFuncs opensl_funcs;

// ---- externals from other chunks / libraries ----
extern int LogLevel;
extern unsigned char TrapALError;
extern MobConfigEntry* g_mob_configGlobals;
extern const char* g_ex_configPairs[30][2];
extern char* alcAllDevicesList;
extern std::size_t alcAllDevicesListSize;
extern int IsAndroidPaused;
extern const void* SL_IID_ENGINE;
extern const void* SL_IID_BUFFERQUEUE;
extern const void* SL_IID_PLAY;
extern const void* SL_IID_ANDROIDSIMPLEBUFFERQUEUE;
struct ApportableOpenALFuncs {
    char pad[0x10];
    void (*onJavaVM)(void* vm);  // +0x10, TERAMATI call site
};
extern ApportableOpenALFuncs apportableOpenALFuncs;

extern "C" {
ALCcontext* GetContextRef();
void ALCcontext_DecRef(ALCcontext* context);
void al_print(const char* level, const char* func, const char* fmt, ...);
void aluMixData(ALCdevice* device, void* data, unsigned int frames);
void* GetJavaVM();
int slCreateEngine(void** engine, unsigned int numOptions, const void* options,
                   unsigned int numInterfaces, const void* interfaceIds,
                   const unsigned char* interfaceRequired);
void ALCdevice_LockDefault(ALCdevice* device);
void ALCdevice_UnlockDefault(ALCdevice* device);
void ALCdevice_GetLatencyDefault(ALCdevice* device);

// ---- the 53 assigned functions (C linkage, original names) ----
// alConfigMob.c / alcConfig.c
int MOB_Local_ConfigValueStr(int key, const char** out);
int ConfigValueStr(const char* block, const char* key, const char** out);
int MOB_Local_ConfigValueUInt(int key, unsigned int* out);
int MOB_Local_ConfigValueInt(int key, int* out);
void ReadALConfig();
void LoadConfigFromFile(std::FILE* file);
void FreeALConfig();
const char* GetConfigValue(const char* block, const char* key, const char* def);
int ConfigValueExists(const char* block, const char* key);
int ConfigValueInt(const char* block, const char* key, int* out);
int ConfigValueUInt(const char* block, const char* key, unsigned int* out);
int ConfigValueFloat(const char* block, const char* key, float* out);
int GetConfigValueBool(const char* block, const char* key, int def);
// alListener.c
void alListenerf(ALenum param, ALfloat value);
void alListener3f(ALenum param, ALfloat v1, ALfloat v2, ALfloat v3);
void alListenerfv(ALenum param, const ALfloat* values);
void alListeneri(ALenum param, ALint value);
void alListener3i(ALenum param, ALint v1, ALint v2, ALint v3);
void alListeneriv(ALenum param, const ALint* values);
void alGetListenerf(ALenum param, ALfloat* value);
void alGetListener3f(ALenum param, ALfloat* v1, ALfloat* v2, ALfloat* v3);
void alGetListenerfv(ALenum param, ALfloat* values);
void alGetListeneri(ALenum param, ALint* value);
void alGetListener3i(ALenum param, ALint* v1, ALint* v2, ALint* v3);
void alGetListeneriv(ALenum param, ALint* values);
// audiotrack.c
ALCboolean alc_audiotrack_init(BackendFuncs* funcs);
void alc_audiotrack_deinit();
void alc_audiotrack_probe(int type);
// alConfigMob.c (continued)
void alSetConfigMOB(MobConfigEntry* config);
void MOB_ReadALConfig();
void MOB_FreeALConfig();
int MOB_ConfigGetEnumByName(const char* block, const char* key);
int MOB_ConfigValueStr_KeyStr(const char* block, const char* key, const char** out);
int MOB_Local_FindConfigValue(int key, void** out);
int MOB_Local_ConfigValueExists(int key);
const char* MOB_Local_GetConfigValue(int key, const char* def);
int MOB_Local_GetConfigValueBool(int key, int def);
int MOB_Local_ConfigValueFloat(int key, float* out);
// opensl.c
ALCboolean alc_opensl_init(BackendFuncs* funcs);
void alc_opensl_deinit();
void alc_opensl_probe(int type);
// audiotrack.c playback
ALCenum android_open_playback(ALCdevice* device, const char* name);
void android_close_playback(ALCdevice* device);
ALCboolean android_reset_playback(ALCdevice* device);
ALCboolean android_start_playback(ALCdevice* device);
void android_stop_playback(ALCdevice* device);
void* thread_function(void* arg);
// opensl.c playback
ALCenum opensl_open_playback(ALCdevice* device, const char* name);
void opensl_close_playback(ALCdevice* device);
ALCboolean opensl_reset_playback(ALCdevice* device);
ALCboolean opensl_start_playback(ALCdevice* device);
void opensl_stop_playback(ALCdevice* device);
void opensl_callback(void* bufferQueue, void* context);
}  // extern "C"
