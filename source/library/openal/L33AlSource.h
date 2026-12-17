#pragma once

// L33_openal: OpenAL Soft alSource.c (47 fungsi) — reimplementation
// dari disassembly/DWARF libGTASA.so (SHA-256
// ab39a4ce9f3e83ef8a54e7772b42fd86772ab720e30eb4f50ce38fb79a073355).
// Status: reversed, NOT verified on device.
// TERAMATI: layout/offset struct (DWARF), set param valid per wrapper
//   (bitmask/range di disassembly), kode error 0xA001..0xA005, urutan
//   validasi, tabel kanal/byte/IMA4, rumus offset/latency, pola
//   WriteLock/WriteUnlock + FreeThunkEntry yang ter-inline.
// INFERENSI: nama field/fungsi eksternal (DWARF), nama enum AL dari
//   nilai numeriknya, semantik Device->Funcs+0x58/0x60/0x68 sebagai
//   Lock/Unlock/GetClockTime.
// BELUM TERBUKTI: perilaku di perangkat nyata; nilai return
//   SetSourceiv (buffer/aux/offset) dan SetSourcei64v (error) di
//   original adalah sisa register (return Unlock / pointer source),
//   di sini dinormalkan ke 0 / kode error (shortcut, lihat .cpp).
//
// shortcut: semua tipe di namespace gtasa_lib_l33 agar tidak tabrakan
// dengan chunk openal lain yang mendefinisikan ALbuffer dkk sendiri;
// upgrade saat integrasi: satukan definisi struct bersama.

#include <cstddef>
#include <cstdint>

namespace gtasa_lib_l33 {

using ALenum = int;
using ALint = int;
using ALuint = unsigned int;
using ALsizei = int;
using ALfloat = float;
using ALdouble = double;
using ALboolean = unsigned char;
using ALint64 = long long;

// Error (TERAMATI sebagai immediate)
enum : ALenum {
    AL_NO_ERROR = 0, AL_INVALID_NAME = 0xA001, AL_INVALID_ENUM = 0xA002,
    AL_INVALID_VALUE = 0xA003, AL_INVALID_OPERATION = 0xA004,
    AL_OUT_OF_MEMORY = 0xA005,
};
// Param source yang disentuh chunk ini (nilai TERAMATI)
enum : ALenum {
    AL_SOURCE_RELATIVE = 0x202,
    AL_CONE_INNER_ANGLE = 0x1001, AL_CONE_OUTER_ANGLE = 0x1002,
    AL_PITCH = 0x1003, AL_POSITION = 0x1004, AL_DIRECTION = 0x1005,
    AL_VELOCITY = 0x1006, AL_LOOPING = 0x1007, AL_BUFFER = 0x1009,
    AL_GAIN = 0x100A, AL_MIN_GAIN = 0x100D, AL_MAX_GAIN = 0x100E,
    AL_SOURCE_STATE = 0x1010, AL_INITIAL = 0x1011, AL_PLAYING = 0x1012,
    AL_PAUSED = 0x1013, AL_STOPPED = 0x1014, AL_BUFFERS_QUEUED = 0x1015,
    AL_BUFFERS_PROCESSED = 0x1016, AL_REFERENCE_DISTANCE = 0x1020,
    AL_ROLLOFF_FACTOR = 0x1021, AL_CONE_OUTER_GAIN = 0x1022,
    AL_MAX_DISTANCE = 0x1023, AL_SEC_OFFSET = 0x1024,
    AL_SAMPLE_OFFSET = 0x1025, AL_BYTE_OFFSET = 0x1026,
    AL_SOURCE_TYPE = 0x1027, AL_STATIC = 0x1028, AL_STREAMING = 0x1029,
    AL_UNDETERMINED = 0x1030,
    // 0x1031/0x1032: pasangan offset byte/sample (latency, 2 nilai)
    AL_BYTE_OFFSET_LATENCY_SOFT = 0x1031,
    AL_SAMPLE_OFFSET_LATENCY_SOFT_1032 = 0x1032,
    AL_DIRECT_CHANNELS_SOFT = 0x1033,
    AL_SAMPLE_OFFSET_LATENCY_SOFT = 0x1200,
    AL_SEC_OFFSET_LATENCY_SOFT = 0x1201,
    AL_DOPPLER_FACTOR = 0xC000, AL_DISTANCE_MODEL = 0xD000,
    AL_DIRECT_FILTER = 0x20005, AL_AUXILIARY_SEND_FILTER = 0x20006,
    AL_AIR_ABSORPTION_FACTOR = 0x20007, AL_ROOM_ROLLOFF_FACTOR = 0x20008,
    AL_CONE_OUTER_GAINHF = 0x20009, AL_DIRECT_FILTER_GAINHF_AUTO = 0x2000A,
    AL_AUXILIARY_SEND_FILTER_GAIN_AUTO = 0x2000B,
    AL_AUXILIARY_SEND_FILTER_GAINHF_AUTO = 0x2000C,
};

// RWLock DWARF 0x14; operasi atomik via __atomic builtin di .cpp
// agar layout persis (shortcut: bukan std::atomic member).
struct RWLock {
    int read_count;      // +0x00
    int write_count;     // +0x04
    int read_lock;       // +0x08
    int read_entry_lock; // +0x0C
    int write_lock;      // +0x10
};
static_assert(sizeof(RWLock) == 0x14, "RWLock size");

struct UIntMapEntry {
    ALuint key;   // +0x00
    char pad04[4];
    void* value;  // +0x08
};
struct UIntMap {          // DWARF 0x28
    UIntMapEntry* array;  // +0x00
    ALint size;           // +0x08
    ALint maxsize;        // +0x0C
    ALint limit;          // +0x10
    RWLock lock;          // +0x14
};
static_assert(sizeof(UIntMap) == 0x28, "UIntMap size");
static_assert(offsetof(UIntMap, lock) == 0x14, "UIntMap lock offset");

struct ALbuffer {           // DWARF 0x50
    void* data;             // +0x00
    ALsizei Frequency;      // +0x08
    ALenum Format;          // +0x0C
    ALsizei SampleLen;      // +0x10
    ALenum FmtChannels;     // +0x14 (0x1500..0x1506)
    ALenum FmtType;         // +0x18 (0x1400/0x1402/0x1406)
    ALenum OriginalChannels;// +0x1C
    ALenum OriginalType;    // +0x20 (0x1400..0x140C)
    ALsizei OriginalSize;   // +0x24
    ALsizei LoopStart;      // +0x28
    ALsizei LoopEnd;        // +0x2C
    int ref;                // +0x30 (atomik)
    RWLock lock;            // +0x34
    ALuint id;              // +0x48
    char pad4c[4];
};
static_assert(sizeof(ALbuffer) == 0x50, "ALbuffer size");
static_assert(offsetof(ALbuffer, id) == 0x48, "ALbuffer id offset");

struct ALbufferlistitem {   // DWARF 0x18
    ALbuffer* buffer;       // +0x00
    ALbufferlistitem* next; // +0x08
    ALbufferlistitem* prev; // +0x10
};
static_assert(sizeof(ALbufferlistitem) == 0x18, "listitem size");

struct ALeffectslot {       // DWARF 0x2110, hanya ref/id disentuh
    char pad00[0x2108];
    int ref;                // +0x2108 (atomik)
    ALuint id;              // +0x210C
};
static_assert(sizeof(ALeffectslot) == 0x2110, "ALeffectslot size");

struct ALfilter {           // DWARF 0x58
    ALenum type;            // +0x00
    ALfloat Gain;           // +0x04
    ALfloat GainHF;         // +0x08
    char pad0c[0x50 - 0x0C];
    ALuint id;              // +0x50
    char pad54[4];
};
static_assert(sizeof(ALfilter) == 0x58, "ALfilter size");

struct ALsource;
struct ALCcontext;
using SourceUpdateFunc = void (*)(ALsource*, const ALCcontext*);

struct ALsource {                    // DWARF 0x59E0
    volatile ALfloat Pitch;          // +0x00
    volatile ALfloat Gain;           // +0x04
    volatile ALfloat OuterGain;      // +0x08
    volatile ALfloat MinGain;        // +0x0C
    volatile ALfloat MaxGain;        // +0x10
    volatile ALfloat InnerAngle;     // +0x14
    volatile ALfloat OuterAngle;     // +0x18
    volatile ALfloat RefDistance;    // +0x1C
    volatile ALfloat MaxDistance;    // +0x20
    volatile ALfloat RollOffFactor;  // +0x24
    volatile ALfloat Position[3];    // +0x28
    volatile ALfloat Velocity[3];    // +0x34
    volatile ALfloat Orientation[3]; // +0x40
    volatile ALboolean HeadRelative; // +0x4C
    volatile ALboolean Looping;      // +0x4D
    char pad4e[2];
    volatile int DistanceModel;      // +0x50
    volatile ALboolean DirectChannels; // +0x54
    volatile ALboolean DryGainHFAuto;  // +0x55
    volatile ALboolean WetGainAuto;    // +0x56
    volatile ALboolean WetGainHFAuto;  // +0x57
    volatile ALfloat OuterGainHF;    // +0x58
    volatile ALfloat AirAbsorptionFactor; // +0x5C
    volatile ALfloat RoomRolloffFactor;   // +0x60
    volatile ALfloat DopplerFactor;  // +0x64
    int Resampler;                   // +0x68
    char pad6c[4];
    ALdouble Offset;                 // +0x70
    ALenum OffsetType;               // +0x78
    volatile ALint SourceType;       // +0x7C
    volatile ALenum state;           // +0x80
    ALenum new_state;                // +0x84
    ALuint position;                 // +0x88
    ALuint position_fraction;        // +0x8C (14-bit fraction)
    ALbufferlistitem* queue;         // +0x90
    ALuint BuffersInQueue;           // +0x98
    ALuint BuffersPlayed;            // +0x9C
    ALuint NumChannels;              // +0xA0
    ALuint SampleSize;               // +0xA4
    ALfloat DirectGain;              // +0xA8
    ALfloat DirectGainHF;            // +0xAC
    struct SendEntry {
        ALeffectslot* Slot;          // +0x00
        ALfloat Gain;                // +0x08
        ALfloat GainHF;              // +0x0C
    } Send[4];                       // +0xB0
    char Hrtf[0x2D20];               // +0xF0 (Moving byte di +0xF0)
    char Params[0x2BB0];             // +0x2E10
    volatile ALenum NeedsUpdate;     // +0x59C0
    char pad59c4[4];
    SourceUpdateFunc Update;         // +0x59C8
    ALuint id;                       // +0x59D0
    char pad59d4[0x59E0 - 0x59D4];
};
static_assert(sizeof(ALsource) == 0x59E0, "ALsource size");
static_assert(offsetof(ALsource, queue) == 0x90, "queue offset");
static_assert(offsetof(ALsource, Send) == 0xB0, "Send offset");
static_assert(offsetof(ALsource, Hrtf) == 0xF0, "Hrtf offset");
static_assert(offsetof(ALsource, NeedsUpdate) == 0x59C0, "NeedsUpdate");
static_assert(offsetof(ALsource, id) == 0x59D0, "id offset");

// Device->Funcs: hanya 3 slot yang dipakai chunk ini (INFERENSI nama)
struct ALCdeviceFuncs {
    char pad00[0x58];
    void (*Lock)(void* device);          // +0x58
    void (*Unlock)(void* device);        // +0x60
    ALint64 (*GetClockTime)(void* device); // +0x68
};
struct ALCdevice {                  // DWARF 0x16220
    int ref;                        // +0x00
    ALboolean Connected;            // +0x04
    char pad05[0x34 - 0x05];
    ALuint Frequency;               // +0x34
    ALuint UpdateSize;              // +0x38
    char pad3c[0x64 - 0x3C];
    ALint NumAuxSends;              // +0x64
    UIntMap BufferMap;              // +0x68
    char pad90[0xB8 - 0x90];
    UIntMap FilterMap;              // +0xB8
    char pade0[0x161F8 - 0xE0];
    ALCdeviceFuncs* Funcs;          // +0x161F8
    char pad16200[0x16220 - 0x16200];
};
static_assert(sizeof(ALCdevice) == 0x16220, "ALCdevice size");
static_assert(offsetof(ALCdevice, BufferMap) == 0x68, "BufferMap");
static_assert(offsetof(ALCdevice, Funcs) == 0x161F8, "Funcs offset");

struct ALCcontext {                 // DWARF 0xB8
    int ref;                        // +0x00
    char pad04[4];
    void* Listener;                 // +0x08
    UIntMap SourceMap;              // +0x10
    UIntMap EffectSlotMap;          // +0x38
    ALenum LastError;               // +0x60 (CAS atomik)
    volatile ALenum UpdateSources;  // +0x64
    volatile int DistanceModel;     // +0x68
    volatile ALboolean SourceDistanceModel; // +0x6C
    char pad6d[3];
    volatile ALfloat DopplerFactor; // +0x70
    volatile ALfloat DopplerVelocity; // +0x74
    volatile ALfloat SpeedOfSound;  // +0x78
    volatile ALenum DeferUpdates;   // +0x7C
    ALsource** ActiveSources;       // +0x80
    ALsizei ActiveSourceCount;      // +0x88
    ALsizei MaxActiveSources;       // +0x8C
    char pad90[0xA0 - 0x90];
    ALCdevice* Device;              // +0xA0
    char pada8[0xB8 - 0xA8];
};
static_assert(sizeof(ALCcontext) == 0xB8, "ALCcontext size");
static_assert(offsetof(ALCcontext, LastError) == 0x60, "LastError");
static_assert(offsetof(ALCcontext, ActiveSources) == 0x80, "Active");
static_assert(offsetof(ALCcontext, Device) == 0xA0, "Device offset");

extern "C" {
// ---- eksternal (chunk lain / libc OpenAL) -------------------------
ALCcontext* GetContextRef();
void ALCcontext_DecRef(ALCcontext* context);
void* LookupUIntMapKey(UIntMap* map, ALuint key);
ALenum InsertUIntMapEntry(UIntMap* map, ALuint key, void* value);
void* RemoveUIntMapKey(UIntMap* map, ALuint key);
ALenum NewThunkEntry(ALuint* id);
void FreeThunkEntry(ALuint id); // single definition in L38
void al_print(const char* level, const char* func, const char* fmt, ...);
extern ALboolean TrapALError;
extern int LogLevel;
extern int DefaultResampler;
extern RWLock ThunkLock;
extern ALuint ThunkArraySize;
extern ALuint* ThunkArray;
void CalcSourceParams(ALsource* source, const ALCcontext* context);
void CalcNonAttnSourceParams(ALsource* source, const ALCcontext* context);

// ---- 47 fungsi chunk L33 (urutan assignment) ----------------------
void alGenSources(ALsizei n, ALuint* sources);                    // 0x308B94
void alDeleteSources(ALsizei n, const ALuint* sources);           // 0x308FB0
ALboolean alIsSource(ALuint source);                              // 0x30935C
void alSourcef(ALuint source, ALenum param, ALfloat value);       // 0x3093AC
ALenum SetSourcefv(ALsource* source, ALCcontext* context,
                   ALenum prop, const ALfloat* values);           // 0x3094E4
void alSource3f(ALuint source, ALenum param, ALfloat v1,
                ALfloat v2, ALfloat v3);                          // 0x309E6C
void alSourcefv(ALuint source, ALenum param, const ALfloat* values); // 0x309F74
void alSourcedSOFT(ALuint source, ALenum param, ALdouble value);  // 0x30A0F0
void alSource3dSOFT(ALuint source, ALenum param, ALdouble v1,
                    ALdouble v2, ALdouble v3);                    // 0x30A240
void alSourcedvSOFT(ALuint source, ALenum param,
                    const ALdouble* values);                      // 0x30A354
void alSourcei(ALuint source, ALenum param, ALint value);         // 0x30A544
ALenum SetSourceiv(ALsource* source, ALCcontext* context,
                   ALenum prop, const ALint* values);             // 0x30A690
void alSource3i(ALuint source, ALenum param, ALint v1, ALint v2,
                ALint v3);                                        // 0x30B0B0
void alSourceiv(ALuint source, ALenum param, const ALint* values); // 0x30B1C0
void alSourcei64SOFT(ALuint source, ALenum param, ALint64 value); // 0x30B350
ALenum SetSourcei64v(ALsource* source, ALCcontext* context,
                     ALenum prop, const ALint64* values);         // 0x30B4A8
void alSource3i64SOFT(ALuint source, ALenum param, ALint64 v1,
                      ALint64 v2, ALint64 v3);                    // 0x30B768
void alSourcei64vSOFT(ALuint source, ALenum param,
                      const ALint64* values);                     // 0x30B88C
void alGetSourcef(ALuint source, ALenum param, ALfloat* value);   // 0x30BA3C
ALenum GetSourcedv(ALsource* source, ALCcontext* context,
                   ALenum prop, ALdouble* values);                // 0x30BBC4
void alGetSource3f(ALuint source, ALenum param, ALfloat* v1,
                   ALfloat* v2, ALfloat* v3);                     // 0x30C010
void alGetSourcefv(ALuint source, ALenum param, ALfloat* values); // 0x30C170
void alGetSourcedSOFT(ALuint source, ALenum param, ALdouble* value); // 0x30C348
void alGetSource3dSOFT(ALuint source, ALenum param, ALdouble* v1,
                       ALdouble* v2, ALdouble* v3);               // 0x30C4C4
void alGetSourcedvSOFT(ALuint source, ALenum param,
                       ALdouble* values);                         // 0x30C618
void alGetSourcei(ALuint source, ALenum param, ALint* value);     // 0x30C7B8
ALenum GetSourceiv(ALsource* source, ALCcontext* context,
                   ALenum prop, ALint* values);                   // 0x30C948
void alGetSource3i(ALuint source, ALenum param, ALint* v1,
                   ALint* v2, ALint* v3);                         // 0x30CC18
void alGetSourceiv(ALuint source, ALenum param, ALint* values);   // 0x30CD90
void alGetSourcei64SOFT(ALuint source, ALenum param,
                        ALint64* value);                          // 0x30CF20
ALenum GetSourcei64v(ALsource* source, ALCcontext* context,
                     ALenum prop, ALint64* values);               // 0x30D0B0
void alGetSource3i64SOFT(ALuint source, ALenum param, ALint64* v1,
                         ALint64* v2, ALint64* v3);               // 0x30D3B8
void alGetSourcei64vSOFT(ALuint source, ALenum param,
                         ALint64* values);                        // 0x30D530
void alSourcePlay(ALuint source);                                 // 0x30D6E0
void alSourcePlayv(ALsizei n, const ALuint* sources);             // 0x30D708
void SetSourceState(ALsource* source, ALCcontext* context,
                    ALenum state);                                // 0x30D904
void alSourcePause(ALuint source);                                // 0x30DAA4
void alSourcePausev(ALsizei n, const ALuint* sources);            // 0x30DACC
void alSourceStop(ALuint source);                                 // 0x30DC54
void alSourceStopv(ALsizei n, const ALuint* sources);             // 0x30DC7C
void alSourceRewind(ALuint source);                               // 0x30DE08
void alSourceRewindv(ALsizei n, const ALuint* sources);           // 0x30DE30
void alSourceQueueBuffers(ALuint source, ALsizei nb,
                          const ALuint* buffers);                 // 0x30DFAC
void alSourceUnqueueBuffers(ALuint source, ALsizei nb,
                            ALuint* buffers);                     // 0x30FF84
ALboolean ApplyOffset(ALsource* source);                          // 0x310180
void ReleaseALSources(ALCcontext* context);                       // 0x310310
void GetSourceOffsets(ALsource* source, ALenum name,
                      ALdouble* offsets, ALdouble updateLen);     // 0x3199E4

} // extern "C"
} // namespace gtasa_lib_l33
