// L34_openal: OpenAL Soft alBuffer.c + alFilter.c (59 fungsi).
// Sumber kebenaran: disassembly/DWARF libGTASA.so SHA-256
// ab39a4ce9f3e83ef8a54e7772b42fd86772ab720e30eb4f50ce38fb79a073355.
// TERAMATI: ukuran/offset struct, tabel format/kanal/byte, kode error,
//   urutan validasi, rumus lpCoeffCalc, tabel IMA/mu-law/A-law.
// INFERENSI: nama field (dari perilaku), semantik konversi antar-tipe
//   langka di ConvertData (skala maks 127/32767/8388607/2147483647).
// BELUM TERBUKTI: perilaku di perangkat nyata (status maks reversed).
#pragma once
#include <atomic>
#include <cstddef>
#include <cstdint>

using ALenum = int;
using ALint = int;
using ALuint = unsigned int;
using ALsizei = int;
using ALfloat = float;
using ALboolean = unsigned char;

// Error (TERAMATI sebagai immediate di disassembly)
enum : ALenum {
    AL_NO_ERROR_L34 = 0, AL_INVALID_NAME_L34 = 0xA001,
    AL_INVALID_ENUM_L34 = 0xA002, AL_INVALID_VALUE_L34 = 0xA003,
    AL_INVALID_OPERATION_L34 = 0xA004, AL_OUT_OF_MEMORY_L34 = 0xA005,
};
// Tipe sampel user (AL_SOFT_buffer_samples): 0x1400..0x140C
enum : ALenum {
    AL_BYTE_SOFT_L34 = 0x1400, AL_UNSIGNED_BYTE_SOFT_L34 = 0x1401,
    AL_SHORT_SOFT_L34 = 0x1402, AL_UNSIGNED_SHORT_SOFT_L34 = 0x1403,
    AL_INT_SOFT_L34 = 0x1404, AL_UNSIGNED_INT_SOFT_L34 = 0x1405,
    AL_FLOAT_SOFT_L34 = 0x1406, AL_DOUBLE_SOFT_L34 = 0x1407,
    AL_BYTE3_SOFT_L34 = 0x1408, AL_UNSIGNED_BYTE3_SOFT_L34 = 0x1409,
    AL_MULAW_SOFT_L34 = 0x140A, AL_ALAW_SOFT_L34 = 0x140B,
    AL_IMA4_SOFT_L34 = 0x140C,
};
// Konfigurasi kanal 0x1500..0x1506 (mono,stereo,rear,quad,5.1,6.1,7.1)

struct L34RWLock { // 0x14 byte, TERAMATI dari ReadLock/WriteLock inlined
    std::atomic<int> ReadCount{0};   // +0x00
    std::atomic<int> WriteCount{0};  // +0x04
    std::atomic<int> WriteMutex{0};  // +0x08
    std::atomic<int> ReadMutex{0};   // +0x0C
    std::atomic<int> ReadWriteMutex{0}; // +0x10
};
static_assert(sizeof(L34RWLock) == 0x14, "RWLock size");

struct ALbuffer { // DWARF byte_size 0x50
    void *Data;              // +0x00
    ALint Frequency;         // +0x08
    ALenum Format;           // +0x0C
    ALint Samples;           // +0x10 (per kanal)
    ALenum ChanConfig;       // +0x14
    ALenum SampleType;       // +0x18 (internal: 1400/1402/1406)
    ALenum OriginalChanConfig; // +0x1C
    ALenum OriginalType;     // +0x20
    ALint OriginalSize;      // +0x24 (byte data user)
    ALint LoopStart;         // +0x28
    ALint LoopEnd;           // +0x2C
    std::atomic<int> RefCount; // +0x30
    L34RWLock Lock;          // +0x34
    ALuint Id;               // +0x48
    ALint Pad4C;
};
static_assert(sizeof(ALbuffer) == 0x50, "ALbuffer size");
static_assert(offsetof(ALbuffer, Lock) == 0x34, "lock offset");
static_assert(offsetof(ALbuffer, Id) == 0x48, "id offset");

struct ALCcontext;
struct ALfilter { // DWARF byte_size 0x58
    ALenum Type;             // +0x00 (0=null,1=lowpass)
    union {                  // +0x04
        struct { ALfloat Gain; ALfloat GainHF; } LowPass;
        char Raw[12];
    } State;
    char Pad10[0x10 - 0x10]; // (State berakhir 0x10)
    // Vtable 8 penunjuk fungsi +0x10..+0x4F, urutan TERAMATI:
    void (*SetParami)(ALfilter *, ALCcontext *, ALenum, ALint);
    void (*SetParamiv)(ALfilter *, ALCcontext *, ALenum, const ALint *);
    void (*SetParamf)(ALfilter *, ALCcontext *, ALenum, ALfloat);
    void (*SetParamfv)(ALfilter *, ALCcontext *, ALenum, const ALfloat *);
    void (*GetParami)(ALfilter *, ALCcontext *, ALenum, ALint *);
    void (*GetParamiv)(ALfilter *, ALCcontext *, ALenum, ALint *);
    void (*GetParamf)(ALfilter *, ALCcontext *, ALenum, ALfloat *);
    void (*GetParamfv)(ALfilter *, ALCcontext *, ALenum, ALfloat *);
    ALuint Id;               // +0x50
    ALint Pad54;
};
static_assert(sizeof(ALfilter) == 0x58, "ALfilter size");
static_assert(offsetof(ALfilter, SetParami) == 0x10, "vtable offset");
static_assert(offsetof(ALfilter, Id) == 0x50, "filter id offset");

struct L34UIntMapEntry { ALuint Key; ALuint Pad; void *Value; };
struct L34UIntMap { L34UIntMapEntry *Entries; ALint Size; ALint Pad; };
struct ALCdevice {
    char Pad00[0x68];
    L34UIntMap BufferMap;    // +0x68 (entries +0x68, size +0x70)
    char Pad78[0xB8 - 0x78];
    L34UIntMap FilterMap;    // +0xB8 (entries +0xB8, size +0xC0)
};
struct ALCcontext {
    char Pad00[0x60];
    std::atomic<int> LastError; // +0x60
    char Pad64[0xA0 - 0x64];
    ALCdevice *Device;       // +0xA0
};
static_assert(offsetof(ALCcontext, LastError) == 0x60, "error offset");
static_assert(offsetof(ALCcontext, Device) == 0xA0, "device offset");
static_assert(offsetof(ALCdevice, BufferMap) == 0x68, "buffer map");
static_assert(offsetof(ALCdevice, FilterMap) == 0xB8, "filter map");

// Eksternal (chunk lain; di-stub hanya di tes).
extern "C" {
ALCcontext *GetContextRef();
void ALCcontext_DecRef(ALCcontext *context);
ALenum NewThunkEntry(ALuint *id);       // menulis id baru, return error
void FreeThunkEntry(ALuint id);         // 0x2ec6f8, definisi L38 (bukan DeleteThunkEntry: simbol itu tidak ada di original)
ALenum InsertUIntMapEntry(L34UIntMap *map, ALuint key, void *value);
void *LookupUIntMapKey(L34UIntMap *map, ALuint key);
void *RemoveUIntMapKey(L34UIntMap *map, ALuint key);
extern bool TrapALError; // byte global: raise(5) sebelum set error
}

extern "C" {
// alBuffer.c
void alGenBuffers(ALsizei n, ALuint *buffers);
void alDeleteBuffers(ALsizei n, const ALuint *buffers);
ALboolean alIsBuffer(ALuint buffer);
void alBufferData(ALuint buffer, ALenum format, const void *data,
                  ALsizei size, ALsizei freq);
ALenum LoadData(ALbuffer *buffer, ALint freq, ALenum format, ALint samples,
                ALenum chanConfig, ALenum type, const void *data,
                bool userFormat);
ALint ChannelsFromUserFmt(ALenum chanConfig);
void alBufferSubDataSOFT(ALuint buffer, ALenum format, const void *data,
                         ALsizei offset, ALsizei length);
ALint ChannelsFromFmt(ALenum chanConfig);
ALint BytesFromFmt(ALenum type);
ALint BytesFromUserFmt(ALenum type);
void ConvertData(void *dst, ALenum dstType, const void *src, ALenum srcType,
                 ALint chans, ALint samples);
void alBufferSamplesSOFT(ALuint buffer, ALuint samplerate, ALenum format,
                         ALsizei samples, ALenum channels, ALenum type,
                         const void *data);
void alBufferSubSamplesSOFT(ALuint buffer, ALsizei offset, ALsizei samples,
                            ALenum channels, ALenum type, const void *data);
void alGetBufferSamplesSOFT(ALuint buffer, ALsizei offset, ALsizei samples,
                            ALenum channels, ALenum type, void *data);
ALboolean alIsBufferFormatSupportedSOFT(ALenum format);
void alBufferf(ALuint buffer, ALenum param, ALfloat value);
void alBuffer3f(ALuint buffer, ALenum param, ALfloat v1, ALfloat v2, ALfloat v3);
void alBufferfv(ALuint buffer, ALenum param, const ALfloat *values);
void alBufferi(ALuint buffer, ALenum param, ALint value);
void alBuffer3i(ALuint buffer, ALenum param, ALint v1, ALint v2, ALint v3);
void alBufferiv(ALuint buffer, ALenum param, const ALint *values);
void alGetBufferf(ALuint buffer, ALenum param, ALfloat *value);
void alGetBuffer3f(ALuint buffer, ALenum param, ALfloat *v1, ALfloat *v2, ALfloat *v3);
void alGetBufferfv(ALuint buffer, ALenum param, ALfloat *values);
void alGetBufferi(ALuint buffer, ALenum param, ALint *value);
void alGetBuffer3i(ALuint buffer, ALenum param, ALint *v1, ALint *v2, ALint *v3);
void alGetBufferiv(ALuint buffer, ALenum param, ALint *values);
void ReleaseALBuffers(ALCdevice *device);
// alFilter.c
void alGenFilters(ALsizei n, ALuint *filters);
void alDeleteFilters(ALsizei n, const ALuint *filters);
ALboolean alIsFilter(ALuint filter);
void alFilteri(ALuint filter, ALenum param, ALint value);
void alFilteriv(ALuint filter, ALenum param, const ALint *values);
void alFilterf(ALuint filter, ALenum param, ALfloat value);
void alFilterfv(ALuint filter, ALenum param, const ALfloat *values);
void alGetFilteri(ALuint filter, ALenum param, ALint *value);
void alGetFilteriv(ALuint filter, ALenum param, ALint *values);
void alGetFilterf(ALuint filter, ALenum param, ALfloat *value);
void alGetFilterfv(ALuint filter, ALenum param, ALfloat *values);
ALfloat lpCoeffCalc(ALfloat gain, ALfloat gainHF);
void ReleaseALFilters(ALCdevice *device);
// IMA4 (di alBuffer.c menurut DWARF)
void DecodeIMA4Block(int16_t *dst, const uint8_t *src, ALint chans);
void EncodeIMA4Block(uint8_t *dst, const int16_t *src, ALint *predictor,
                     ALint *index, ALint chans);
// Vtable lowpass / null
void lp_SetParami(ALfilter *, ALCcontext *, ALenum, ALint);
void lp_SetParamiv(ALfilter *, ALCcontext *, ALenum, const ALint *);
void lp_SetParamf(ALfilter *, ALCcontext *, ALenum, ALfloat);
void lp_SetParamfv(ALfilter *, ALCcontext *, ALenum, const ALfloat *);
void lp_GetParami(ALfilter *, ALCcontext *, ALenum, ALint *);
void lp_GetParamiv(ALfilter *, ALCcontext *, ALenum, ALint *);
void lp_GetParamf(ALfilter *, ALCcontext *, ALenum, ALfloat *);
void lp_GetParamfv(ALfilter *, ALCcontext *, ALenum, ALfloat *);
void null_SetParami(ALfilter *, ALCcontext *, ALenum, ALint);
void null_SetParamiv(ALfilter *, ALCcontext *, ALenum, const ALint *);
void null_SetParamf(ALfilter *, ALCcontext *, ALenum, ALfloat);
void null_SetParamfv(ALfilter *, ALCcontext *, ALenum, const ALfloat *);
void null_GetParami(ALfilter *, ALCcontext *, ALenum, ALint *);
void null_GetParamiv(ALfilter *, ALCcontext *, ALenum, ALint *);
void null_GetParamf(ALfilter *, ALCcontext *, ALenum, ALfloat *);
void null_GetParamfv(ALfilter *, ALCcontext *, ALenum, ALfloat *);
}
