// L35_openal implementasi. Lihat header untuk sumber/layout.
// Shortcut berkomentar: spinlock atomik ditulis via std::atomic
// (pola ldaxr/stlxr + sched_yield di disassembly); ReadUnlock,
// alSetError, FreeThunkEntry, AddEffectSlotArray di-inline compiler
// asli, di sini helper anonim dengan logika sama (TERAMATI).
#include "L35AlHelpers.h"

#include <cassert>
#include <cerrno>
#include <cfenv>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <limits>
#include <sched.h>
#include <signal.h>
#include <unistd.h>

extern "C" int __android_log_print(int prio, const char* tag, const char* fmt, ...);

namespace gtasa::lib::openal {

// Batch50: storage tunggal dengan chunk lain. Definisi
// namespace lama terpisah dari simbol plain LogFile/LogLevel/
// CPUCapFlags (revstor L32) + TrapALError (L34 extern "C"):
// alc_init/alc_initconfig (L32) menulis plain, al_print (sini)
// membaca namespace yang selalu nullptr -> fputs(NULL) sig6 /
// log file=NULL (batch49 alc batch3 f14, android f5,
// alcCapture batch4 f1). asm label mengikat ke simbol plain
// yang sama; weak agar definisi kuat revstor/L34 menang di
// link penuh, dan tes host L35-saja tetap punya storage.
// LogLevel awal 1 = .data orig (revstor L32 juga 1).
__attribute__((weak)) ALboolean TrapALError asm("TrapALError") = 0;
__attribute__((weak)) ALint LogLevel asm("LogLevel") = 1;
__attribute__((weak)) void* LogFile asm("LogFile") = nullptr;
__attribute__((weak)) ALuint CPUCapFlags asm("CPUCapFlags") = 0;
__attribute__((weak)) ALint RTPrioLevel asm("RTPrioLevel") = 0;
// ThunkLock/ThunkArraySize/ThunkArray: single extern "C"
// definition in L38 (see header); defining namespace copies here
// split the thunk state per chunk.

namespace {

// alSetError (inline TERAMATI): raise(SIGTRAP) bila TrapALError,
// lalu CAS LastError 0 -> err (error pertama menang).
void SetError(ALCcontext* context, ALenum err) {
    if (TrapALError)
        raise(5); // SIGTRAP
    ALenum expected = 0;
    context->LastError.compare_exchange_strong(expected, err);
}

void SpinLock(std::atomic<ALint>& lock) {
    while (lock.exchange(1) == 1)
        sched_yield();
}
void SpinUnlock(std::atomic<ALint>& lock) { lock.store(0); }

// ReadUnlock: tidak di chunk ini, pola teramati inline di Lookup/
// FreeThunkEntry (dec readCount; bila jadi 0 unlock writeLock).
void ReadUnlock(RWLock* lock) {
    if (lock->readCount.fetch_sub(1) == 1)
        SpinUnlock(lock->writeLock);
}

// FreeThunkEntry (inline TERAMATI): nol-kan ThunkArray[id-1] di
// bawah ReadLock ThunkLock, hanya bila id-1 < ThunkArraySize.
// Delegates to the single extern "C" implementation in L38 so
// the entry freed is the one NewThunkEntry allocated.
// (calls resolve to the extern "C" L38 definition)

void DeviceLock(ALCdevice* device) { device->Funcs->Lock(device); }
void DeviceUnlock(ALCdevice* device) { device->Funcs->Unlock(device); }

// AddEffectSlotArray (inline di alGen, assert TERAMATI dari string
// "slot != NULL" alAuxEffectSlot.c:476): di bawah device lock.
ALenum AddEffectSlotArray(ALCcontext* context, ALsizei n, const ALuint* ids) {
    DeviceLock(context->Device);
    if (context->MaxActiveEffectSlots - context->ActiveEffectSlotCount < n) {
        // r19: grow until n fits -- a single doubling overflows
        // ActiveEffectSlots when n > MaxActiveEffectSlots (e.g.
        // gen 4 with cap 2: realloc 4, writes at 2..5).
        ALsizei newcap = context->MaxActiveEffectSlots
                             ? context->MaxActiveEffectSlots
                             : 1;
        while (newcap - context->ActiveEffectSlotCount < n) {
            if (newcap > (1 << 28)) {
                DeviceUnlock(context->Device);
                return 0xa005;
            }
            newcap *= 2;
        }
        if (newcap <= context->MaxActiveEffectSlots) {
            DeviceUnlock(context->Device);
            return 0xa005; // AL_OUT_OF_MEMORY
        }
        auto* array = static_cast<ALeffectslot**>(
            std::realloc(context->ActiveEffectSlots,
                         static_cast<std::size_t>(newcap) * sizeof(ALeffectslot*)));
        if (!array) {
            DeviceUnlock(context->Device);
            return 0xa005;
        }
        context->ActiveEffectSlots = array;
        context->MaxActiveEffectSlots = newcap;
    }
    for (ALsizei i = 0; i < n; ++i) {
        auto* slot = static_cast<ALeffectslot*>(
            LookupUIntMapKey(&context->EffectSlotMap, ids[i]));
        assert(slot != nullptr);
        context->ActiveEffectSlots[context->ActiveEffectSlotCount++] = slot;
    }
    DeviceUnlock(context->Device);
    return 0;
}

} // namespace

// --- helpers.c: alokasi selaras dengan penanda 0 + padding 0x55 ---
ALvoid* al_malloc(std::size_t alignment, std::size_t size) {
    auto* ptr = static_cast<std::uint8_t*>(std::malloc(size + alignment));
    if (!ptr)
        return nullptr;
    *ptr++ = 0;
    while (reinterpret_cast<std::uintptr_t>(ptr) & (alignment - 1))
        *ptr++ = 0x55;
    return ptr;
}

ALvoid* al_calloc(std::size_t alignment, std::size_t size) {
    auto* ptr = static_cast<std::uint8_t*>(std::malloc(size + alignment));
    if (!ptr)
        return nullptr;
    *ptr++ = 0;
    while (reinterpret_cast<std::uintptr_t>(ptr) & (alignment - 1))
        *ptr++ = 0x55;
    std::memset(ptr, 0, size);
    return ptr;
}

void al_free(ALvoid* ptr) {
    if (!ptr)
        return;
    auto* p = static_cast<std::uint8_t*>(ptr);
    // Mundur melewati padding 0x55 sampai byte penanda (TERAMATI).
    while (*--p == 0x55) {
    }
    std::free(p);
}

// --- helpers.c: RWLock ---
void RWLockInit(RWLock* lock) {
    lock->readCount.store(0);
    lock->writeCount.store(0);
    lock->readEntry.store(0);
    lock->readLock.store(0);
    lock->writeLock.store(0);
}

void WriteLock(RWLock* lock) {
    if (lock->writeCount.fetch_add(1) == 0)
        SpinLock(lock->readEntry);
    SpinLock(lock->writeLock);
}

void WriteUnlock(RWLock* lock) {
    SpinUnlock(lock->writeLock);
    if (lock->writeCount.fetch_sub(1) == 1)
        SpinUnlock(lock->readEntry);
}

void ReadLock(RWLock* lock) {
    SpinLock(lock->readLock);
    SpinLock(lock->readEntry);
    if (lock->readCount.fetch_add(1) == 0)
        SpinLock(lock->writeLock);
    SpinUnlock(lock->readEntry);
    SpinUnlock(lock->readLock);
}

// --- helpers.c: UIntMap (array terurut, binary search) ---
void InitUIntMap(UIntMap* map, ALsizei limit) {
    map->array = nullptr;
    map->size = 0;
    map->maxsize = 0;
    map->limit = limit;
    RWLockInit(&map->lock);
}

void ResetUIntMap(UIntMap* map) {
    WriteLock(&map->lock);
    std::free(map->array);
    map->array = nullptr;
    map->size = 0;
    map->maxsize = 0;
    WriteUnlock(&map->lock);
}

namespace {
// lower_bound atas key (pola binary search TERAMATI).
ALsizei LowerBound(UIntMap* map, ALuint key) {
    ALsizei lo = 0, hi = map->size - 1;
    while (hi > lo) {
        ALsizei mid = lo + (hi - lo) / 2;
        if (map->array[mid].key < key)
            lo = mid + 1;
        else
            hi = mid;
    }
    if (lo < map->size && map->array[lo].key < key)
        ++lo;
    return lo;
}
} // namespace

ALenum InsertUIntMapEntry(UIntMap* map, ALuint key, ALvoid* value) {
    WriteLock(&map->lock);
    ALsizei pos = LowerBound(map, key);
    if (pos < map->size && map->array[pos].key == key) {
        map->array[pos].value = value;
        WriteUnlock(&map->lock);
        return 0;
    }
    if (map->size == map->limit) {
        WriteUnlock(&map->lock);
        return 0xa005;
    }
    if (map->size == map->maxsize) {
        ALsizei newcap = map->size ? map->size * 2 : 4;
        if (newcap < map->size) {
            WriteUnlock(&map->lock);
            return 0xa005;
        }
        auto* array = static_cast<UIntMap::Entry*>(
            std::realloc(map->array, static_cast<std::size_t>(newcap) * sizeof(UIntMap::Entry)));
        if (!array) {
            WriteUnlock(&map->lock);
            return 0xa005;
        }
        map->array = array;
        map->maxsize = newcap;
    }
    if (map->size - pos > 0)
        std::memmove(&map->array[pos + 1], &map->array[pos],
                     static_cast<std::size_t>(map->size - pos) * sizeof(UIntMap::Entry));
    ++map->size;
    // Pad entri harus nol seperti orig (triase r5: byte pad rev
    // sisa realloc, 5 fail uintmap entries).
    std::memset(&map->array[pos], 0, sizeof(UIntMap::Entry));
    map->array[pos].key = key;
    map->array[pos].value = value;
    WriteUnlock(&map->lock);
    return 0;
}

ALvoid* LookupUIntMapKey(UIntMap* map, ALuint key) {
    ReadLock(&map->lock);
    ALvoid* value = nullptr;
    ALsizei pos = LowerBound(map, key);
    if (pos < map->size && map->array[pos].key == key)
        value = map->array[pos].value;
    ReadUnlock(&map->lock);
    return value;
}

ALvoid* RemoveUIntMapKey(UIntMap* map, ALuint key) {
    WriteLock(&map->lock);
    ALvoid* value = nullptr;
    ALsizei pos = LowerBound(map, key);
    if (pos < map->size && map->array[pos].key == key) {
        value = map->array[pos].value;
        if (map->size - 1 - pos > 0)
            std::memmove(&map->array[pos], &map->array[pos + 1],
                         static_cast<std::size_t>(map->size - 1 - pos) * sizeof(UIntMap::Entry));
        --map->size;
    }
    WriteUnlock(&map->lock);
    return value;
}

// --- alAuxEffectSlot.c ---
ALeffectState* NoneCreate() {
    auto* state = static_cast<ALeffectState*>(std::calloc(1, sizeof(ALeffectState)));
    if (!state)
        return nullptr;
    state->Destroy = NoneDestroy;
    state->DeviceUpdate = NoneDeviceUpdate;
    state->Update = NoneUpdate;
    state->Process = NoneProcess;
    return state;
}
void NoneDestroy(ALeffectState* state) { std::free(state); }
ALboolean NoneDeviceUpdate(ALeffectState*, ALCdevice*) { return 1; }
void NoneUpdate(ALeffectState*, ALCdevice*, ALeffectslot*) {}
void NoneProcess(ALeffectState*, ALsizei, const ALfloat*, ALfloat*) {}

ALenum InitEffectSlot(ALeffectslot* slot) {
    ALeffectState* state = NoneCreate();
    if (!state) {
        slot->EffectState = nullptr;
        return 0xa005;
    }
    slot->EffectState = state;
    slot->Gain = 1.0f;
    slot->AuxSendAuto = 1;
    slot->NeedsUpdate = 0;
    // WetBuffer+ClickRemoval+PendingClicks: memset 0x200c dari +0x100.
    std::memset(slot->WetBuffer, 0, 0x200c);
    return 0;
}

void alGenAuxiliaryEffectSlots(ALsizei n, ALuint* slots) {
    ALCcontext* context = GetContextRef();
    if (!context)
        return;
    if (n < 0) {
        SetError(context, 0xa003); // AL_INVALID_VALUE
        ALCcontext_DecRef(context);
        return;
    }
    ALsizei i = 0;
    ALenum err = 0;
    for (; i < n; ++i) {
        auto* slot = static_cast<ALeffectslot*>(al_malloc(16, sizeof(ALeffectslot)));
        if (!slot) {
            err = 0xa005;
            break;
        }
        std::memset(static_cast<void*>(slot), 0, sizeof(ALeffectslot));
        err = InitEffectSlot(slot);
        if (err == 0)
            err = NewThunkEntry(&slot->id);
        if (err == 0)
            err = InsertUIntMapEntry(&context->EffectSlotMap, slot->id, slot);
        if (err != 0) {
            FreeThunkEntry(slot->id);
            if (slot->EffectState)
                slot->EffectState->Destroy(slot->EffectState);
            std::memset(static_cast<void*>(slot), 0, sizeof(ALeffectslot));
            al_free(slot);
            break;
        }
        slots[i] = slot->id;
    }
    if (err == 0)
        err = AddEffectSlotArray(context, n, slots);
    if (err != 0) {
        SetError(context, err);
        if (i >= 1)
            alDeleteAuxiliaryEffectSlots(i, slots);
    }
    ALCcontext_DecRef(context);
}

void alDeleteAuxiliaryEffectSlots(ALsizei n, const ALuint* slots) {
    ALCcontext* context = GetContextRef();
    if (!context)
        return;
    if (n < 0) {
        SetError(context, 0xa003);
        ALCcontext_DecRef(context);
        return;
    }
    for (ALsizei i = 0; i < n; ++i) {
        auto* slot = static_cast<ALeffectslot*>(
            LookupUIntMapKey(&context->EffectSlotMap, slots[i]));
        if (!slot) {
            SetError(context, 0xa001); // AL_INVALID_NAME
            ALCcontext_DecRef(context);
            return;
        }
        if (slot->ref.load() != 0) {
            SetError(context, 0xa004); // AL_INVALID_OPERATION
            ALCcontext_DecRef(context);
            return;
        }
    }
    for (ALsizei i = 0; i < n; ++i) {
        auto* slot = static_cast<ALeffectslot*>(
            RemoveUIntMapKey(&context->EffectSlotMap, slots[i]));
        if (!slot)
            continue;
        FreeThunkEntry(slot->id);
        DeviceLock(context->Device);
        for (ALsizei j = 0; j < context->ActiveEffectSlotCount; ++j) {
            if (context->ActiveEffectSlots[j] == slot) {
                context->ActiveEffectSlots[j] =
                    context->ActiveEffectSlots[context->ActiveEffectSlotCount - 1];
                --context->ActiveEffectSlotCount;
                break;
            }
        }
        DeviceUnlock(context->Device);
        slot->EffectState->Destroy(slot->EffectState);
        std::memset(static_cast<void*>(slot), 0, sizeof(ALeffectslot));
        al_free(slot);
    }
    ALCcontext_DecRef(context);
}

void ReleaseALAuxiliaryEffectSlots(ALCcontext* context) {
    for (ALsizei i = 0; i < context->EffectSlotMap.size; ++i) {
        auto* slot = static_cast<ALeffectslot*>(context->EffectSlotMap.array[i].value);
        context->EffectSlotMap.array[i].value = nullptr;
        slot->EffectState->Destroy(slot->EffectState);
        FreeThunkEntry(slot->id);
        std::memset(static_cast<void*>(slot), 0, sizeof(ALeffectslot));
        al_free(slot);
    }
}

ALboolean alIsAuxiliaryEffectSlot(ALuint slot) {
    ALCcontext* context = GetContextRef();
    if (!context)
        return 0;
    ALboolean result =
        LookupUIntMapKey(&context->EffectSlotMap, slot) != nullptr ? 1 : 0;
    ALCcontext_DecRef(context);
    return result;
}

ALenum InitializeEffect(ALCdevice* device, ALeffectslot* slot, const ALeffect* effect) {
    DeviceLock(device);
    const ALenum type = effect ? effect->type : 0;
    ALeffectState* state = nullptr;
    bool copyOnly = false;
    // Pemetaan tipe TERAMATI jump table + vtable:
    // 0 None, 1/0x8000 Reverb, 4 Echo, 9 Modulator,
    // 0x9000/0x9001 Dedicated; tipe lain copy-only (state lama tetap).
    if (type == 0) {
        if (slot->effect.type == 0)
            copyOnly = true;
        else
            state = NoneCreate();
    } else if (type == 1 || type == 0x8000) {
        if (slot->effect.type == 1 || slot->effect.type == 0x8000)
            copyOnly = true;
        else
            state = ReverbCreate();
    } else if (type == 4) {
        if (slot->effect.type == 4) {
            copyOnly = true;
        } else {
            // EchoCreate inline: malloc 0x90, field nol teramati.
            state = static_cast<ALeffectState*>(std::malloc(0x90));
            if (state) {
                std::memset(reinterpret_cast<char*>(state) + 0x20, 0, 0x70);
                state->Destroy = EchoDestroy;
                state->DeviceUpdate = EchoDeviceUpdate;
                state->Update = EchoUpdate;
                state->Process = EchoProcess;
            }
        }
    } else if (type == 9) {
        if (slot->effect.type == 9) {
            copyOnly = true;
        } else {
            // ModulatorCreate inline: malloc 0x58, int di +0x28 = 1.
            state = static_cast<ALeffectState*>(std::malloc(0x58));
            if (state) {
                std::memset(reinterpret_cast<char*>(state) + 0x20, 0, 0x38);
                *reinterpret_cast<ALint*>(reinterpret_cast<char*>(state) + 0x28) = 1;
                state->Destroy = ModulatorDestroy;
                state->DeviceUpdate = ModulatorDeviceUpdate;
                state->Update = ModulatorUpdate;
                state->Process = ModulatorProcess;
            }
        }
    } else if ((type | 1) == 0x9001) {
        if ((slot->effect.type & ~1) == 0x9000) {
            copyOnly = true;
        } else {
            // DedicatedCreate inline: malloc 0x48, field nol.
            state = static_cast<ALeffectState*>(std::malloc(0x48));
            if (state) {
                std::memset(reinterpret_cast<char*>(state) + 0x20, 0, 0x28);
                state->Destroy = DedicatedDestroy;
                state->DeviceUpdate = DedicatedDeviceUpdate;
                state->Update = DedicatedUpdate;
                state->Process = DedicatedProcess;
            }
        }
    } else {
        copyOnly = true;
    }

    if (copyOnly) {
        if (effect)
            std::memcpy(&slot->effect, effect, sizeof(ALeffect));
        else
            std::memset(&slot->effect, 0, sizeof(ALeffect));
        DeviceUnlock(device);
        slot->NeedsUpdate = 1;
        return 0;
    }
    if (!state) {
        DeviceUnlock(device);
        return 0xa005;
    }
    int fpuMode;
    SetMixerFPUMode(&fpuMode);
    if (!state->DeviceUpdate(state, device)) {
        RestoreFPUMode(&fpuMode);
        DeviceUnlock(device);
        state->Destroy(state);
        return 0xa005;
    }
    ALeffectState* old = slot->EffectState;
    slot->EffectState = state;
    if (effect)
        std::memcpy(&slot->effect, effect, sizeof(ALeffect));
    else
        std::memset(&slot->effect, 0, sizeof(ALeffect));
    slot->NeedsUpdate = 0;
    state->Update(state, device, slot);
    DeviceUnlock(device);
    RestoreFPUMode(&fpuMode);
    old->Destroy(old);
    return 0;
}

void alAuxiliaryEffectSloti(ALuint slotId, ALenum param, ALint value) {
    ALCcontext* context = GetContextRef();
    if (!context)
        return;
    auto* slot = static_cast<ALeffectslot*>(
        LookupUIntMapKey(&context->EffectSlotMap, slotId));
    if (!slot) {
        SetError(context, 0xa001);
    } else if (param == 0x0003) { // AL_EFFECTSLOT_AUXILIARY_SEND_AUTO
        if (static_cast<ALuint>(value) >= 2)
            SetError(context, 0xa003);
        else {
            slot->AuxSendAuto = static_cast<ALboolean>(value);
            context->UpdateSources = 1;
        }
    } else if (param == 0x0001) { // AL_EFFECTSLOT_EFFECT
        const ALeffect* effect = nullptr;
        if (value != 0) {
            effect = static_cast<const ALeffect*>(
                LookupUIntMapKey(&context->Device->EffectMap, static_cast<ALuint>(value)));
            if (!effect)
                SetError(context, 0xa003);
        }
        if (value == 0 || effect) {
            ALenum err = InitializeEffect(context->Device, slot, effect);
            if (err != 0)
                SetError(context, err);
            else
                context->UpdateSources = 1;
        }
    } else {
        SetError(context, 0xa002); // AL_INVALID_ENUM
    }
    ALCcontext_DecRef(context);
}

void alAuxiliaryEffectSlotiv(ALuint slotId, ALenum param, const ALint* values) {
    if ((param | 2) == 3) { // param 1 atau 3 (TERAMATI)
        alAuxiliaryEffectSloti(slotId, param, values[0]);
        return;
    }
    ALCcontext* context = GetContextRef();
    if (!context)
        return;
    SetError(context, LookupUIntMapKey(&context->EffectSlotMap, slotId) ? 0xa002 : 0xa001);
    ALCcontext_DecRef(context);
}

void alAuxiliaryEffectSlotf(ALuint slotId, ALenum param, ALfloat value) {
    ALCcontext* context = GetContextRef();
    if (!context)
        return;
    auto* slot = static_cast<ALeffectslot*>(
        LookupUIntMapKey(&context->EffectSlotMap, slotId));
    if (!slot) {
        SetError(context, 0xa001);
    } else if (param != 0x0002) { // AL_EFFECTSLOT_GAIN
        SetError(context, 0xa002);
    } else if (value < 0.0f || value > 1.0f) { // NaN lolos (TERAMATI)
        SetError(context, 0xa003);
    } else {
        slot->Gain = value;
        slot->NeedsUpdate = 1;
    }
    ALCcontext_DecRef(context);
}

void alAuxiliaryEffectSlotfv(ALuint slotId, ALenum param, const ALfloat* values) {
    if (param == 0x0002) {
        alAuxiliaryEffectSlotf(slotId, param, values[0]);
        return;
    }
    ALCcontext* context = GetContextRef();
    if (!context)
        return;
    SetError(context, LookupUIntMapKey(&context->EffectSlotMap, slotId) ? 0xa002 : 0xa001);
    ALCcontext_DecRef(context);
}

void alGetAuxiliaryEffectSloti(ALuint slotId, ALenum param, ALint* value) {
    ALCcontext* context = GetContextRef();
    if (!context)
        return;
    auto* slot = static_cast<ALeffectslot*>(
        LookupUIntMapKey(&context->EffectSlotMap, slotId));
    if (!slot)
        SetError(context, 0xa001);
    else if (param == 0x0003)
        *value = slot->AuxSendAuto;
    else if (param == 0x0001)
        *value = static_cast<ALint>(slot->effect.id);
    else
        SetError(context, 0xa002);
    ALCcontext_DecRef(context);
}

void alGetAuxiliaryEffectSlotiv(ALuint slotId, ALenum param, ALint* values) {
    if ((param | 2) == 3) {
        alGetAuxiliaryEffectSloti(slotId, param, values);
        return;
    }
    ALCcontext* context = GetContextRef();
    if (!context)
        return;
    SetError(context, LookupUIntMapKey(&context->EffectSlotMap, slotId) ? 0xa002 : 0xa001);
    ALCcontext_DecRef(context);
}

void alGetAuxiliaryEffectSlotf(ALuint slotId, ALenum param, ALfloat* value) {
    ALCcontext* context = GetContextRef();
    if (!context)
        return;
    auto* slot = static_cast<ALeffectslot*>(
        LookupUIntMapKey(&context->EffectSlotMap, slotId));
    if (!slot)
        SetError(context, 0xa001);
    else if (param == 0x0002)
        *value = slot->Gain;
    else
        SetError(context, 0xa002);
    ALCcontext_DecRef(context);
}

void alGetAuxiliaryEffectSlotfv(ALuint slotId, ALenum param, ALfloat* values) {
    // Asli tidak delegasi: jalur param==2 dan error terpisah, hasil sama.
    alGetAuxiliaryEffectSlotf(slotId, param, values);
}

// --- helpers.c: FPU mode (fesetround(3) = FE_TOWARDZERO di bionic) ---
void SetMixerFPUMode(int* mode) {
    *mode = fegetround();
    fesetround(3);
}
void RestoreFPUMode(const int* mode) { fesetround(*mode); }

// --- helpers.c: al_print ---
void al_print(const char* level, const char* func, const char* fmt, ...) {
    char buffer[256];
    int len = std::snprintf(buffer, sizeof(buffer), "AL lib: %s %s: ", level, func);
    if (len >= 1 && len <= 0xff) {
        va_list ap;
        va_start(ap, fmt);
        std::vsnprintf(buffer + len, sizeof(buffer) - static_cast<std::size_t>(len), fmt, ap);
        va_end(ap);
    }
    buffer[sizeof(buffer) - 1] = '\0';
    std::fputs(buffer, static_cast<FILE*>(LogFile));
    std::fflush(static_cast<FILE*>(LogFile));
    // Tag "OpenAL_alSource.c" quirk TERAMATI, prio 4 (ANDROID_LOG_INFO).
    __android_log_print(4, "OpenAL_alSource.c", "%s", buffer);
}

// --- helpers.c: critical section = pthread mutex rekursif ---
void InitializeCriticalSection(CRITICAL_SECTION* cs) {
    pthread_mutexattr_t attr;
    int ret = pthread_mutexattr_init(&attr);
    assert(ret == 0);
    ret = pthread_mutexattr_settype(&attr, 1); // PTHREAD_MUTEX_RECURSIVE
    assert(ret == 0);
    ret = pthread_mutex_init(cs, &attr);
    assert(ret == 0);
    pthread_mutexattr_destroy(&attr);
}
void EnterCriticalSection(CRITICAL_SECTION* cs) {
    int ret = pthread_mutex_lock(cs);
    assert(ret == 0);
    (void)ret; // assert mati di NDEBUG
}
void LeaveCriticalSection(CRITICAL_SECTION* cs) {
    int ret = pthread_mutex_unlock(cs);
    assert(ret == 0);
    (void)ret; // assert mati di NDEBUG
}
void DeleteCriticalSection(CRITICAL_SECTION* cs) {
    int ret = pthread_mutex_destroy(cs);
    assert(ret == 0);
    (void)ret; // assert mati di NDEBUG
}

// --- helpers.c: waktu/tidur/prioritas/CPU ---
namespace {
ALint HasClockMonotonic = 0; // global 0x8b4638, nama INFERENSI
} // namespace

ALuint timeGetTime() {
    timespec ts{};
    int ret;
    if (HasClockMonotonic > 0) {
        ret = clock_gettime(CLOCK_MONOTONIC, &ts);
        if (ret != 0)
            ret = clock_gettime(CLOCK_REALTIME, &ts);
    } else if (HasClockMonotonic < 0) {
        ret = clock_gettime(CLOCK_REALTIME, &ts);
    } else {
        HasClockMonotonic = static_cast<ALint>(sysconf(100)); // _SC_MONOTONIC_CLOCK
        if (HasClockMonotonic >= 1) {
            ret = clock_gettime(CLOCK_MONOTONIC, &ts);
            if (ret != 0)
                ret = clock_gettime(CLOCK_REALTIME, &ts);
        } else {
            ret = clock_gettime(CLOCK_REALTIME, &ts);
        }
    }
    assert(ret == 0);
    return static_cast<ALuint>(ts.tv_sec * 1000 + ts.tv_nsec / 1000000);
}

void Sleep(ALuint ms) {
    timespec ts{static_cast<time_t>(ms / 1000),
                static_cast<long>(ms % 1000) * 1000000L};
    timespec remaining{};
    while (nanosleep(&ts, &remaining) == -1 && errno == EINTR)
        ts = remaining;
}

void SetRTPriority() {
    if (RTPrioLevel < 1)
        return;
    sched_param param{};
    param.sched_priority = sched_get_priority_min(2); // SCHED_RR
    if (pthread_setschedparam(pthread_self(), 2, &param) != 0 && LogLevel != 0)
        al_print("(EE)", "SetRTPriority", "Failed to set priority level for thread\n");
}

void FillCPUCaps() {
    if (LogLevel >= 3)
        al_print("(II)", "FillCPUCaps", "Got caps:%s%s%s\n", "", "", " -none-");
    CPUCapFlags = 0;
}

// --- alState.c ---
void alEnable(ALenum capability) {
    ALCcontext* context = GetContextRef();
    if (!context)
        return;
    if (capability == 0x0200) { // AL_SOURCE_DISTANCE_MODEL
        context->SourceDistanceModel = 1;
        context->UpdateSources = 1;
    } else {
        SetError(context, 0xa002);
    }
    ALCcontext_DecRef(context);
}

void alDisable(ALenum capability) {
    ALCcontext* context = GetContextRef();
    if (!context)
        return;
    if (capability == 0x0200) {
        context->SourceDistanceModel = 0;
        context->UpdateSources = 1;
    } else {
        SetError(context, 0xa002);
    }
    ALCcontext_DecRef(context);
}

ALboolean alIsEnabled(ALenum capability) {
    ALCcontext* context = GetContextRef();
    if (!context)
        return 0;
    ALboolean result = 0;
    if (capability == 0x0200)
        result = context->SourceDistanceModel;
    else
        SetError(context, 0xa002);
    ALCcontext_DecRef(context);
    return result;
}

namespace {
// Param state TERAMATI: 0xc000 DopplerFactor, 0xc001 DopplerVelocity,
// 0xc002 DeferUpdates (int), 0xc003 SpeedOfSound, 0xd000 DistanceModel.
bool ValidStateParam(ALenum param) {
    return (static_cast<ALuint>(param - 0xc000) < 4) || param == 0xd000;
}
ALboolean StateBoolean(ALCcontext* c, ALenum param) {
    switch (param) {
    case 0xc000: return c->DopplerFactor != 0.0f ? 1 : 0;
    case 0xc001: return c->DopplerVelocity != 0.0f ? 1 : 0;
    case 0xc002: return static_cast<ALboolean>(c->DeferUpdates.load());
    case 0xc003: return c->SpeedOfSound != 0.0f ? 1 : 0;
    default: return c->DistanceModel == 0xd002 ? 1 : 0; // 0xd000
    }
}
ALdouble StateDouble(ALCcontext* c, ALenum param) {
    switch (param) {
    case 0xc000: return c->DopplerFactor;
    case 0xc001: return c->DopplerVelocity;
    case 0xc002: return c->DeferUpdates.load();
    case 0xc003: return c->SpeedOfSound;
    default: return static_cast<ALuint>(c->DistanceModel); // ucvtf TERAMATI
    }
}
ALfloat StateFloat(ALCcontext* c, ALenum param) {
    switch (param) {
    case 0xc000: return c->DopplerFactor;
    case 0xc001: return c->DopplerVelocity;
    case 0xc002: return static_cast<ALfloat>(c->DeferUpdates.load());
    case 0xc003: return c->SpeedOfSound;
    default: return static_cast<ALfloat>(static_cast<ALuint>(c->DistanceModel));
    }
}
ALint StateInteger(ALCcontext* c, ALenum param) {
    switch (param) {
    case 0xc000: return static_cast<ALint>(c->DopplerFactor); // fcvtzs trunc
    case 0xc001: return static_cast<ALint>(c->DopplerVelocity);
    case 0xc002: return c->DeferUpdates.load();
    case 0xc003: return static_cast<ALint>(c->SpeedOfSound);
    default: return c->DistanceModel;
    }
}
template <typename T, typename F>
void GetStatev(ALenum param, T* values, F getter) {
    if (!values || !ValidStateParam(param)) {
        ALCcontext* context = GetContextRef();
        if (!context)
            return;
        SetError(context, !values ? 0xa003 : 0xa002);
        ALCcontext_DecRef(context);
        return;
    }
    ALCcontext* context = GetContextRef();
    *values = context ? getter(context, param) : T{};
    if (context)
        ALCcontext_DecRef(context);
}
} // namespace

ALboolean alGetBoolean(ALenum param) {
    ALCcontext* context = GetContextRef();
    if (!context)
        return 0;
    ALboolean result = 0;
    if (ValidStateParam(param))
        result = StateBoolean(context, param);
    else
        SetError(context, 0xa002);
    ALCcontext_DecRef(context);
    return result;
}
ALdouble alGetDouble(ALenum param) {
    ALCcontext* context = GetContextRef();
    if (!context)
        return 0.0;
    ALdouble result = 0.0;
    if (ValidStateParam(param))
        result = StateDouble(context, param);
    else
        SetError(context, 0xa002);
    ALCcontext_DecRef(context);
    return result;
}
ALfloat alGetFloat(ALenum param) {
    ALCcontext* context = GetContextRef();
    if (!context)
        return 0.0f;
    ALfloat result = 0.0f;
    if (ValidStateParam(param))
        result = StateFloat(context, param);
    else
        SetError(context, 0xa002);
    ALCcontext_DecRef(context);
    return result;
}
ALint alGetInteger(ALenum param) {
    ALCcontext* context = GetContextRef();
    if (!context)
        return 0;
    ALint result = 0;
    if (ValidStateParam(param))
        result = StateInteger(context, param);
    else
        SetError(context, 0xa002);
    ALCcontext_DecRef(context);
    return result;
}
void alGetBooleanv(ALenum param, ALboolean* values) {
    GetStatev(param, values, [](ALCcontext* c, ALenum p) { return StateBoolean(c, p); });
}
void alGetDoublev(ALenum param, ALdouble* values) {
    GetStatev(param, values, [](ALCcontext* c, ALenum p) { return StateDouble(c, p); });
}
void alGetFloatv(ALenum param, ALfloat* values) {
    GetStatev(param, values, [](ALCcontext* c, ALenum p) { return StateFloat(c, p); });
}
void alGetIntegerv(ALenum param, ALint* values) {
    GetStatev(param, values, [](ALCcontext* c, ALenum p) { return StateInteger(c, p); });
}

const ALchar* alGetString(ALenum param) {
    ALCcontext* context = GetContextRef();
    if (!context)
        return nullptr;
    const ALchar* result = nullptr;
    switch (param) {
    case 0: result = "No Error"; break;
    case 0xa001: result = "Invalid Name"; break;
    case 0xa002: result = "Invalid Enum"; break;
    case 0xa003: result = "Invalid Value"; break;
    case 0xa004: result = "Invalid Operation"; break;
    case 0xa005: result = "Out of Memory"; break;
    case 0xb001: result = "OpenAL Community"; break; // AL_VENDOR quirk
    case 0xb002: result = "1.1 ALSOFT 1.15.1"; break;
    case 0xb003: result = "OpenAL Soft"; break;
    case 0xb004: result = context->ExtensionList; break;
    default: SetError(context, 0xa002); break;
    }
    ALCcontext_DecRef(context);
    return result;
}

namespace {
void SetDoppler(ALfloat value, ALfloat ALCcontext::*field, bool strictlyPositive) {
    ALCcontext* context = GetContextRef();
    if (!context)
        return;
    // NaN lolos kedua cek (TERAMATI fcmp).
    bool bad = strictlyPositive ? (value <= 0.0f) : (value < 0.0f);
    if (bad || std::fabs(value) == std::numeric_limits<ALfloat>::infinity())
        SetError(context, 0xa003);
    else {
        context->*field = value;
        context->UpdateSources = 1;
    }
    ALCcontext_DecRef(context);
}
} // namespace

void alDopplerFactor(ALfloat value) { SetDoppler(value, &ALCcontext::DopplerFactor, false); }
void alDopplerVelocity(ALfloat value) { SetDoppler(value, &ALCcontext::DopplerVelocity, false); }
void alSpeedOfSound(ALfloat value) { SetDoppler(value, &ALCcontext::SpeedOfSound, true); }

void alDistanceModel(ALenum model) {
    ALCcontext* context = GetContextRef();
    if (!context)
        return;
    if (model == 0 || static_cast<ALuint>(model - 0xd001) < 6) {
        context->DistanceModel = model;
        if (!context->SourceDistanceModel)
            context->UpdateSources = 1;
    } else {
        SetError(context, 0xa003);
    }
    ALCcontext_DecRef(context);
}

// ALsource layout parsial dari offset TERAMATI Defer/Process.
struct ALsource {
    std::uint8_t pad0[0x70];
    ALdouble offset;        // +0x70 (INFERENSI nama)
    std::uint8_t pad1[8];
    ALenum state;           // +0x80
    std::atomic<ALenum> pendingState; // +0x84 (INFERENSI nama)
    std::uint8_t pad2[0x59c0 - 0x88];
    std::atomic<ALint> needsUpdate;   // +0x59c0 (INFERENSI nama)
    std::uint8_t pad3[4];
    void (*Update)(ALsource*, ALCcontext*); // +0x59c8
};

void alDeferUpdatesSOFT() {
    ALCcontext* context = GetContextRef();
    if (!context)
        return;
    if (context->DeferUpdates.load() == 0) {
        int fpuMode;
        SetMixerFPUMode(&fpuMode);
        DeviceLock(context->Device);
        context->DeferUpdates.store(1);
        ALboolean ctxUpdate = static_cast<ALboolean>(
            context->UpdateSources.exchange(0));
        for (ALsizei i = 0; i < context->ActiveSourceCount;) {
            ALsource* source = context->ActiveSources[i];
            if (source->state != 0x1012) { // bukan AL_PLAYING: swap-last
                --context->ActiveSourceCount;
                context->ActiveSources[i] =
                    context->ActiveSources[context->ActiveSourceCount];
                continue;
            }
            ALint needs = source->needsUpdate.exchange(0);
            if (needs || ctxUpdate)
                source->Update(source, context);
            ++i;
        }
        for (ALsizei i = 0; i < context->ActiveEffectSlotCount; ++i) {
            ALeffectslot* slot = context->ActiveEffectSlots[i];
            if (slot->NeedsUpdate.exchange(0) != 0)
                slot->EffectState->Update(slot->EffectState, context->Device, slot);
        }
        DeviceUnlock(context->Device);
        RestoreFPUMode(&fpuMode);
    }
    ALCcontext_DecRef(context);
}

void alProcessUpdatesSOFT() {
    ALCcontext* context = GetContextRef();
    if (!context)
        return;
    if (context->DeferUpdates.exchange(0) != 0) {
        DeviceLock(context->Device);
        ReadLock(&context->SourceMap.lock);
        for (ALsizei i = 0; i < context->SourceMap.size; ++i) {
            auto* source = static_cast<ALsource*>(context->SourceMap.array[i].value);
            if ((source->state == 0x1012 || source->state == 0x1013) &&
                source->offset >= 0.0)
                ApplyOffset(source);
            ALenum pending = source->pendingState.exchange(0);
            if (pending != 0)
                SetSourceState(source, context, pending);
        }
        ReadUnlock(&context->SourceMap.lock);
        DeviceUnlock(context->Device);
    }
    ALCcontext_DecRef(context);
}

} // namespace gtasa::lib::openal

// extern "C" entry points other chunks call (L31/L33/L34 declare
// these names unmangled). Without them the rev internal calls
// bound the ORIGINAL libGTASA.so exports at runtime, so the A/B
// compared orig against orig for every map operation (TERAMATI
// wave15al triage). UIntMap layout is identical across chunks
// (array/size/maxsize/limit/lock, 0x28).
extern "C" {
gtasa::lib::openal::ALenum InsertUIntMapEntry(
    gtasa::lib::openal::UIntMap* map, gtasa::lib::openal::ALuint key,
    void* value) {
    return gtasa::lib::openal::InsertUIntMapEntry(map, key, value);
}
void* LookupUIntMapKey(gtasa::lib::openal::UIntMap* map,
                       gtasa::lib::openal::ALuint key) {
    return gtasa::lib::openal::LookupUIntMapKey(map, key);
}
void* RemoveUIntMapKey(gtasa::lib::openal::UIntMap* map,
                       gtasa::lib::openal::ALuint key) {
    return gtasa::lib::openal::RemoveUIntMapKey(map, key);
}
} // extern "C"

// Alias nama polos asli (audit undefined-only arsip rev): impl
// reversed ada di namespace chunk ini, tetapi referensi TU lain
// + adapter mengacu nama polos dynsym asli; tanpa alias simbol
// itu undefined di arsip rev dan mengikat libGTASA.so asli,
// rev_<nama> adapter tidak ada. Badan = impl namespace persis
// (alias, bukan salinan).
extern "C" void InitializeCriticalSection(gtasa::lib::openal::CRITICAL_SECTION*) __attribute__((alias("_ZN5gtasa3lib6openal25InitializeCriticalSectionEP15pthread_mutex_t")));
extern "C" gtasa::lib::openal::ALenum InitializeEffect(gtasa::lib::openal::ALCdevice*, gtasa::lib::openal::ALeffectslot*, const gtasa::lib::openal::ALeffect*) __attribute__((alias("_ZN5gtasa3lib6openal16InitializeEffectEPNS1_9ALCdeviceEPNS1_12ALeffectslotEPKNS1_8ALeffectE")));
extern "C" gtasa::lib::openal::ALenum InitEffectSlot(gtasa::lib::openal::ALeffectslot*) __attribute__((alias("_ZN5gtasa3lib6openal14InitEffectSlotEPNS1_12ALeffectslotE")));
extern "C" void ReleaseALAuxiliaryEffectSlots(gtasa::lib::openal::ALCcontext*) __attribute__((alias("_ZN5gtasa3lib6openal29ReleaseALAuxiliaryEffectSlotsEPNS1_10ALCcontextE")));
extern "C" void alDistanceModel(gtasa::lib::openal::ALenum) __attribute__((alias("_ZN5gtasa3lib6openal15alDistanceModelEi")));
extern "C" void al_print(const char*, const char*, const char*, ...) __attribute__((alias("_ZN5gtasa3lib6openal8al_printEPKcS3_S3_z")));
extern "C" gtasa::lib::openal::ALuint timeGetTime() __attribute__((alias("_ZN5gtasa3lib6openal11timeGetTimeEv")));
