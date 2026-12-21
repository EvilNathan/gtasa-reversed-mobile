// L35_openal: OpenAL Soft helpers.c + alAuxEffectSlot.c + alState.c
// (60 fungsi). Sumber kebenaran: disassembly/DWARF libGTASA.so
// SHA-256 ab39a4ce... Layout dari DWARF (ALeffectslot 0x2110,
// UIntMap 0x28, ALCcontext 0xb8, ALCdevice 0x16220, ALeffect 0xe0,
// ALeffectState 0x20). Status: reversed, bukan verified.
#pragma once

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <pthread.h>

namespace gtasa::lib::openal {

using ALboolean = std::uint8_t;
using ALchar = char;
using ALenum = std::int32_t;
using ALint = std::int32_t;
using ALsizei = std::int32_t;
using ALuint = std::uint32_t;
using ALfloat = float;
using ALdouble = double;
using ALvoid = void;

// RWLock: 5x ALint atomik (TERAMATI WriteLock/ReadLock/RWLockInit).
// Nama field INFERENSI dari pola akses.
struct RWLock {
    std::atomic<ALint> readCount;   // +0x00
    std::atomic<ALint> writeCount;  // +0x04
    std::atomic<ALint> readEntry;   // +0x08
    std::atomic<ALint> readLock;    // +0x0c
    std::atomic<ALint> writeLock;   // +0x10
};
static_assert(sizeof(RWLock) == 0x14, "RWLock");

struct UIntMap {
    struct Entry {
        ALuint key;    // +0x00
        ALvoid* value; // +0x08
    };
    Entry* array;   // +0x00
    ALsizei size;   // +0x08
    ALsizei maxsize;// +0x0c
    ALsizei limit;  // +0x10
    RWLock lock;    // +0x14
};
static_assert(sizeof(UIntMap) == 0x28, "UIntMap");
static_assert(offsetof(UIntMap, lock) == 0x14, "UIntMap.lock");

struct ALeffect {
    ALenum type;                 // +0x00
    std::uint8_t params[0xd4];   // +0x04..0xd7 (union Reverb/Echo/Modulator/Dedicated + Set/GetParam*)
    ALuint id;                   // +0xd8
    std::uint8_t tail[4];        // +0xdc
};
static_assert(sizeof(ALeffect) == 0xe0, "ALeffect");
static_assert(offsetof(ALeffect, id) == 0xd8, "ALeffect.id");

struct ALCdevice;
struct ALeffectslot;
struct ALeffectState {
    void (*Destroy)(ALeffectState*);                                  // +0x00
    ALboolean (*DeviceUpdate)(ALeffectState*, ALCdevice*);            // +0x08
    void (*Update)(ALeffectState*, ALCdevice*, ALeffectslot*);        // +0x10
    void (*Process)(ALeffectState*, ALsizei, const ALfloat*, ALfloat*); // +0x18 (INFERENSI signature)
};
static_assert(sizeof(ALeffectState) == 0x20, "ALeffectState");

struct ALeffectslot {
    ALeffect effect;                       // +0x0000
    volatile ALfloat Gain;                 // +0x00e0
    volatile ALboolean AuxSendAuto;        // +0x00e4
    std::uint8_t pad0[3];
    std::atomic<ALint> NeedsUpdate;           // +0x00e8
    std::uint8_t pad1[4];
    ALeffectState* EffectState;            // +0x00f0
    std::uint8_t pad2[8];
    alignas(16) ALfloat WetBuffer[1][2048];// +0x0100
    ALfloat ClickRemoval[1];               // +0x2100
    ALfloat PendingClicks[1];              // +0x2104
    std::atomic<ALint> ref;                // +0x2108 (RefCount)
    ALuint id;                             // +0x210c
};
static_assert(sizeof(ALeffectslot) == 0x2110, "ALeffectslot");
static_assert(offsetof(ALeffectslot, Gain) == 0xe0, "Gain");
static_assert(offsetof(ALeffectslot, EffectState) == 0xf0, "EffectState");
static_assert(offsetof(ALeffectslot, WetBuffer) == 0x100, "WetBuffer");
static_assert(offsetof(ALeffectslot, id) == 0x210c, "id");

// BackendFuncs: hanya Lock(+0x58)/Unlock(+0x60) teramati di chunk ini.
struct BackendFuncs {
    std::uint8_t pad[0x58];
    void (*Lock)(ALCdevice*);
    void (*Unlock)(ALCdevice*);
};

struct ALCdevice {
    std::uint8_t pad0[0x90];
    UIntMap EffectMap;              // +0x90 (DWARF)
    std::uint8_t pad1[0x161f8 - 0xb8];
    BackendFuncs* Funcs;            // +0x161f8 (DWARF)
    std::uint8_t pad2[0x16220 - 0x16200];
};
static_assert(sizeof(ALCdevice) == 0x16220, "ALCdevice");
static_assert(offsetof(ALCdevice, EffectMap) == 0x90, "EffectMap");
static_assert(offsetof(ALCdevice, Funcs) == 0x161f8, "Funcs");

struct ALsource; // layout parsial di .cpp (offset teramati saja)

struct ALCcontext {
    std::atomic<ALint> ref;         // +0x00
    std::uint8_t pad0[4];
    ALvoid* Listener;               // +0x08
    UIntMap SourceMap;              // +0x10
    UIntMap EffectSlotMap;          // +0x38
    std::atomic<ALenum> LastError;  // +0x60
    std::atomic<ALint> UpdateSources; // +0x64 (exchange int di Defer)
    ALenum DistanceModel;           // +0x68
    volatile ALboolean SourceDistanceModel; // +0x6c
    std::uint8_t pad2[3];
    ALfloat DopplerFactor;          // +0x70
    ALfloat DopplerVelocity;        // +0x74
    ALfloat SpeedOfSound;           // +0x78
    std::atomic<ALint> DeferUpdates;// +0x7c
    ALsource** ActiveSources;       // +0x80
    ALsizei ActiveSourceCount;      // +0x88
    ALsizei MaxActiveSources;       // +0x8c
    ALeffectslot** ActiveEffectSlots; // +0x90
    ALsizei ActiveEffectSlotCount;  // +0x98
    ALsizei MaxActiveEffectSlots;   // +0x9c
    ALCdevice* Device;              // +0xa0
    const ALchar* ExtensionList;    // +0xa8
    ALCcontext* next;               // +0xb0
};
static_assert(sizeof(ALCcontext) == 0xb8, "ALCcontext");
static_assert(offsetof(ALCcontext, EffectSlotMap) == 0x38, "EffectSlotMap");
static_assert(offsetof(ALCcontext, LastError) == 0x60, "LastError");
static_assert(offsetof(ALCcontext, DopplerFactor) == 0x70, "DopplerFactor");
static_assert(offsetof(ALCcontext, Device) == 0xa0, "Device");

using CRITICAL_SECTION = pthread_mutex_t;

// --- Eksternal (chunk lain; stub hanya di tes) ---
extern "C" ALCcontext* GetContextRef();
extern "C" void ALCcontext_DecRef(ALCcontext* context);
// Thunk entry points/globals are extern "C" in the original and
// defined once in L38; a namespace declaration here mangled to a
// name nothing defines, so gen-slot bound a zero stub (TERAMATI
// wave15al triage).
extern "C" ALenum NewThunkEntry(ALuint* entry);
extern "C" void FreeThunkEntry(ALuint id);
ALeffectState* ReverbCreate();
void EchoDestroy(ALeffectState*);
ALboolean EchoDeviceUpdate(ALeffectState*, ALCdevice*);
void EchoUpdate(ALeffectState*, ALCdevice*, ALeffectslot*);
void EchoProcess(ALeffectState*, ALsizei, const ALfloat*, ALfloat*);
void DedicatedDestroy(ALeffectState*);
ALboolean DedicatedDeviceUpdate(ALeffectState*, ALCdevice*);
void DedicatedUpdate(ALeffectState*, ALCdevice*, ALeffectslot*);
void DedicatedProcess(ALeffectState*, ALsizei, const ALfloat*, ALfloat*);
void ModulatorDestroy(ALeffectState*);
ALboolean ModulatorDeviceUpdate(ALeffectState*, ALCdevice*);
void ModulatorUpdate(ALeffectState*, ALCdevice*, ALeffectslot*);
void ModulatorProcess(ALeffectState*, ALsizei, const ALfloat*, ALfloat*);
void ApplyOffset(ALsource* source);
void SetSourceState(ALsource* source, ALCcontext* context, ALenum state);

// Global teramati. Batch50: asm label ke simbol plain agar
// satu storage dengan L32 revstor/L34 (definisi weak di
// .cpp); deklarasi namespace tanpa label membuat split
// storage al_print vs alc_init.
extern ALboolean TrapALError asm("TrapALError");
extern ALint LogLevel asm("LogLevel");
extern void* LogFile asm("LogFile"); // FILE*
extern ALuint CPUCapFlags asm("CPUCapFlags");
extern ALint RTPrioLevel asm("RTPrioLevel");
extern "C" RWLock ThunkLock;   // 0x8b4600, defined in L38
extern "C" ALuint ThunkArraySize; // +0x14 dari ThunkLock (TERAMATI)
extern "C" std::atomic<ALuint>* ThunkArray; // +0x18 (TERAMATI)

// --- 60 fungsi chunk L35 ---
void alGenAuxiliaryEffectSlots(ALsizei n, ALuint* slots);
ALvoid* al_calloc(std::size_t alignment, std::size_t size);
ALenum InitEffectSlot(ALeffectslot* slot);
void al_free(ALvoid* ptr);
ALenum InsertUIntMapEntry(UIntMap* map, ALuint key, ALvoid* value);
void alDeleteAuxiliaryEffectSlots(ALsizei n, const ALuint* slots);
ALvoid* LookupUIntMapKey(UIntMap* map, ALuint key);
ALvoid* RemoveUIntMapKey(UIntMap* map, ALuint key);
ALboolean alIsAuxiliaryEffectSlot(ALuint slot);
void alAuxiliaryEffectSloti(ALuint slot, ALenum param, ALint value);
ALenum InitializeEffect(ALCdevice* device, ALeffectslot* slot, const ALeffect* effect);
void alAuxiliaryEffectSlotiv(ALuint slot, ALenum param, const ALint* values);
void alAuxiliaryEffectSlotf(ALuint slot, ALenum param, ALfloat value);
void alAuxiliaryEffectSlotfv(ALuint slot, ALenum param, const ALfloat* values);
void alGetAuxiliaryEffectSloti(ALuint slot, ALenum param, ALint* value);
void alGetAuxiliaryEffectSlotiv(ALuint slot, ALenum param, ALint* values);
void alGetAuxiliaryEffectSlotf(ALuint slot, ALenum param, ALfloat* value);
void alGetAuxiliaryEffectSlotfv(ALuint slot, ALenum param, ALfloat* values);
ALeffectState* NoneCreate();
void NoneDestroy(ALeffectState* state);
ALboolean NoneDeviceUpdate(ALeffectState* state, ALCdevice* device);
void NoneUpdate(ALeffectState* state, ALCdevice* device, ALeffectslot* slot);
void NoneProcess(ALeffectState* state, ALsizei samples, const ALfloat* in, ALfloat* out);
void SetMixerFPUMode(int* mode);
void RestoreFPUMode(const int* mode);
void ReleaseALAuxiliaryEffectSlots(ALCcontext* context);
void RWLockInit(RWLock* lock);
void WriteLock(RWLock* lock);
void WriteUnlock(RWLock* lock);
void ReadLock(RWLock* lock);
void al_print(const char* level, const char* func, const char* fmt, ...);
void InitializeCriticalSection(CRITICAL_SECTION* cs);
void EnterCriticalSection(CRITICAL_SECTION* cs);
void LeaveCriticalSection(CRITICAL_SECTION* cs);
void InitUIntMap(UIntMap* map, ALsizei limit);
void DeleteCriticalSection(CRITICAL_SECTION* cs);
void alEnable(ALenum capability);
void alDisable(ALenum capability);
ALboolean alIsEnabled(ALenum capability);
ALboolean alGetBoolean(ALenum param);
ALdouble alGetDouble(ALenum param);
ALfloat alGetFloat(ALenum param);
ALint alGetInteger(ALenum param);
void alGetBooleanv(ALenum param, ALboolean* values);
void alGetDoublev(ALenum param, ALdouble* values);
void alGetFloatv(ALenum param, ALfloat* values);
void alGetIntegerv(ALenum param, ALint* values);
const ALchar* alGetString(ALenum param);
void alDopplerFactor(ALfloat value);
void alDopplerVelocity(ALfloat value);
void alSpeedOfSound(ALfloat value);
void alDistanceModel(ALenum model);
void alDeferUpdatesSOFT();
void alProcessUpdatesSOFT();
void FillCPUCaps();
ALvoid* al_malloc(std::size_t alignment, std::size_t size);
ALuint timeGetTime();
void Sleep(ALuint ms);
void SetRTPriority();
void ResetUIntMap(UIntMap* map);

} // namespace gtasa::lib::openal
