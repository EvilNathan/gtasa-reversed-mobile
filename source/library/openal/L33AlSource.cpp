// L33_openal alSource.c — lihat header untuk label klaim.
// shortcut yang disengaja (TERAMATI menyimpang, dicatat):
//  - return SetSourceiv jalur buffer/aux/offset dan SetSourcei64v
//    jalur error di original = sisa register; di sini 0 / kode error.
//  - malloc item queue di original tanpa cek NULL; dipertahankan
//    (dereferensi langsung) agar perilaku sama.
//  - ReleaseALSources mengasumsikan entry map non-NULL seperti
//    original (tidak ada cek sebelum queue dibaca).
#include "L33AlSource.h"

#include <cmath>
#include <csignal>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <sched.h>

extern "C" void FreeThunkEntry(unsigned id); // single definition in L38

namespace gtasa_lib_l33 {
namespace {

// ---- atomik (pola ldaxr/stlxr original) ---------------------------
int AtomicExchange(int* p, int v) {
    return __atomic_exchange_n(p, v, __ATOMIC_ACQ_REL);
}
int AtomicAdd(int* p, int v) {
    return __atomic_fetch_add(p, v, __ATOMIC_ACQ_REL);
}
int AtomicSub(int* p, int v) {
    return __atomic_fetch_sub(p, v, __ATOMIC_ACQ_REL);
}
void AtomicStore(int* p, int v) {
    __atomic_store_n(p, v, __ATOMIC_RELEASE);
}
template <typename T>
T* AtomicExchangePtr(T** p, T* v) {
    return __atomic_exchange_n(p, v, __ATOMIC_ACQ_REL);
}

// WriteLock/WriteUnlock ter-inline persis urutan original:
// spin exchange read_entry_lock, read_lock; read_count++;
// reader pertama mengambil write_lock; lepas read_lock+entry.
void WriteLock(RWLock* lock) {
    while (AtomicExchange(&lock->read_entry_lock, 1) == 1)
        sched_yield();
    while (AtomicExchange(&lock->read_lock, 1) == 1)
        sched_yield();
    if (AtomicAdd(&lock->read_count, 1) == 0) {
        while (AtomicExchange(&lock->write_lock, 1) == 1)
            sched_yield();
    }
    AtomicStore(&lock->read_lock, 0);
    AtomicStore(&lock->read_entry_lock, 0);
}
void WriteUnlock(RWLock* lock) {
    if (AtomicSub(&lock->read_count, 1) == 1)
        AtomicStore(&lock->write_lock, 0);
}

// al_seterror ter-inline: trap dulu, lalu CAS LastError 0->err.
ALenum SetError(ALCcontext* context, ALenum err) {
    if (TrapALError)
        raise(5); // SIGTRAP, TERAMATI raise(5)
    int expected = 0;
    __atomic_compare_exchange_n(&context->LastError, &expected, err,
                                false, __ATOMIC_ACQ_REL,
                                __ATOMIC_ACQUIRE);
    return err;
}

void LockDevice(ALCcontext* context) {
    ALCdevice* device = context->Device;
    device->Funcs->Lock(device);
}
void UnlockDevice(ALCcontext* context) {
    ALCdevice* device = context->Device;
    device->Funcs->Unlock(device);
}

// FreeThunkEntry ter-inline di Gen/Delete/Release di original;
// here it delegates to the single extern "C" definition in L38.
// The old local copy operated on extern "C" ThunkLock/ThunkArray
// stubs (zero .comm, no definition anywhere), not the array
// NewThunkEntry allocates from (TERAMATI wave15al triage).
// (calls resolve to the extern "C" L38 definition)

ALsource* LookupSource(ALCcontext* context, ALuint id) {
    return static_cast<ALsource*>(
        LookupUIntMapKey(&context->SourceMap, id));
}
ALbuffer* LookupBuffer(ALCdevice* device, ALuint id) {
    return static_cast<ALbuffer*>(
        LookupUIntMapKey(&device->BufferMap, id));
}

// Tabel format TERAMATI di .rodata.
const ALint kChannelsFromFmt[7] = {1, 2, 2, 4, 6, 7, 8};
const ALint kBytesFromFmt[7] = {1, 0, 2, 0, 0, 0, 4};
const ALint kBytesFromUserFmt[12] = {1, 1, 2, 2, 4, 4, 4, 8, 3, 3, 1, 1};
const ALint kIma4BlockAlign[7] = {36, 72, 72, 144, 216, 252, 288};

ALuint ChannelsFromFmt(ALenum fmt) {
    unsigned idx = static_cast<unsigned>(fmt - 0x1500);
    return idx <= 6 ? static_cast<ALuint>(kChannelsFromFmt[idx]) : 0;
}
ALuint BytesFromFmt(ALenum fmt) {
    unsigned idx = static_cast<unsigned>(fmt - 0x1400);
    return idx <= 6 ? static_cast<ALuint>(kBytesFromFmt[idx]) : 0;
}
ALuint BytesFromUserFmt(ALenum fmt) {
    unsigned idx = static_cast<unsigned>(fmt - 0x1400);
    return idx <= 11 ? static_cast<ALuint>(kBytesFromUserFmt[idx]) : 0;
}
ALint Ima4BlockAlign(ALenum channels) {
    unsigned idx = static_cast<unsigned>(channels - 0x1500);
    return idx <= 6 ? kIma4BlockAlign[idx] : 0;
}

// DeinitSource ter-inline: bebaskan queue + slot send.
void DeinitSource(ALsource* source) {
    while (ALbufferlistitem* item = source->queue) {
        source->queue = item->next;
        if (item->buffer)
            AtomicSub(&item->buffer->ref, 1);
        std::free(item);
    }
    for (auto& send : source->Send) {
        if (send.Slot)
            AtomicSub(&send.Slot->ref, 1);
        send.Slot = nullptr;
    }
}

// al_calloc/al_free ter-inline: malloc+16, align 16, padding 0x55.
ALsource* AllocSourceAligned() {
    char* raw = static_cast<char*>(std::malloc(0x59F0));
    if (!raw)
        return nullptr;
    *raw++ = 0;
    while (reinterpret_cast<uintptr_t>(raw) & 0xF)
        *raw++ = 0x55;
    std::memset(raw, 0, sizeof(ALsource));
    return reinterpret_cast<ALsource*>(raw);
}
void FreeSourceAligned(ALsource* source) {
    std::memset(source, 0, sizeof(ALsource));
    char* p = reinterpret_cast<char*>(source);
    while (*--p == 0x55) {
    }
    std::free(p);
}

// InitSourceParams ter-inline di alGenSources (default TERAMATI).
void InitSourceParams(ALsource* s) {
    s->InnerAngle = 360.0f;
    s->OuterAngle = 360.0f;
    s->Pitch = 1.0f;
    s->Position[0] = s->Position[1] = s->Position[2] = 0.0f;
    s->Orientation[0] = s->Orientation[1] = s->Orientation[2] = 0.0f;
    s->Velocity[0] = s->Velocity[1] = s->Velocity[2] = 0.0f;
    s->RefDistance = 1.0f;
    s->MaxDistance = std::numeric_limits<float>::max();
    s->DistanceModel = 0xD002; // InverseDistanceClamped
    s->RollOffFactor = 1.0f;
    s->Looping = 0;
    s->Gain = 1.0f;
    s->MinGain = 0.0f;
    s->MaxGain = 1.0f;
    s->OuterGain = 0.0f;
    s->OuterGainHF = 1.0f;
    s->DryGainHFAuto = 1;
    s->WetGainAuto = 1;
    s->WetGainHFAuto = 1;
    s->AirAbsorptionFactor = 0.0f;
    s->RoomRolloffFactor = 0.0f;
    s->DopplerFactor = 1.0f;
    s->DirectChannels = 0;
    s->Resampler = DefaultResampler;
    s->state = AL_INITIAL;
    s->new_state = 0;
    s->SourceType = AL_UNDETERMINED;
    s->Offset = -1.0;
    s->DirectGain = 1.0f;
    s->DirectGainHF = 1.0f;
    for (auto& send : s->Send) {
        send.Gain = 1.0f;
        send.GainHF = 1.0f;
    }
    s->NeedsUpdate = 1;
    s->Hrtf[0] = 0; // Hrtf.Moving
    std::memset(s->Hrtf + 4, 0, 4);
}

ALbuffer* FirstQueueBuffer(ALsource* source) {
    for (ALbufferlistitem* item = source->queue; item; item = item->next)
        if (item->buffer)
            return item->buffer;
    return nullptr;
}

void UnexpectedProp(const char* func, ALenum prop) {
    if (LogLevel != 0)
        al_print("(EE)", func, "Unexpected property: 0x%04x\n", prop);
}

// Set param valid per wrapper (bitmask TERAMATI).
bool IsFloatScalarProp(ALenum p) {
    switch (p) {
    case AL_CONE_INNER_ANGLE: case AL_CONE_OUTER_ANGLE: case AL_PITCH:
    case AL_LOOPING: case AL_BUFFER: case AL_GAIN: case AL_MIN_GAIN:
    case AL_MAX_GAIN: case AL_SOURCE_STATE: case AL_BUFFERS_QUEUED:
    case AL_BUFFERS_PROCESSED: case AL_REFERENCE_DISTANCE:
    case AL_ROLLOFF_FACTOR: case AL_CONE_OUTER_GAIN: case AL_MAX_DISTANCE:
    case AL_SEC_OFFSET: case AL_SAMPLE_OFFSET: case AL_BYTE_OFFSET:
    case AL_SOURCE_TYPE: case AL_DIRECT_CHANNELS_SOFT:
    case AL_SOURCE_RELATIVE: case AL_DOPPLER_FACTOR:
    case AL_DISTANCE_MODEL:
        return true;
    default:
        return p >= AL_AIR_ABSORPTION_FACTOR &&
               p <= AL_AUXILIARY_SEND_FILTER_GAINHF_AUTO;
    }
}
bool IsFloatVecProp(ALenum p) { // alSourcefv/alGetSourcedvSOFT mask
    return IsFloatScalarProp(p) || p == AL_POSITION ||
           p == AL_DIRECTION || p == AL_VELOCITY ||
           p == AL_BYTE_OFFSET_LATENCY_SOFT ||
           p == AL_SAMPLE_OFFSET_LATENCY_SOFT_1032;
}
// FloatValsByProp ter-inline (alSourcedvSOFT/alGetSourcefv)
int FloatValsByProp(ALenum p) {
    if (p == AL_POSITION || p == AL_DIRECTION || p == AL_VELOCITY)
        return 3;
    if (p == AL_BYTE_OFFSET_LATENCY_SOFT ||
        p == AL_SAMPLE_OFFSET_LATENCY_SOFT_1032 ||
        p == AL_SEC_OFFSET_LATENCY_SOFT)
        return 2;
    return IsFloatScalarProp(p) ? 1 : 0;
}
bool IsIntScalarProp(ALenum p) {
    switch (p) {
    case AL_CONE_INNER_ANGLE: case AL_CONE_OUTER_ANGLE: case AL_LOOPING:
    case AL_BUFFER: case AL_SOURCE_STATE: case AL_BUFFERS_QUEUED:
    case AL_BUFFERS_PROCESSED: case AL_REFERENCE_DISTANCE:
    case AL_ROLLOFF_FACTOR: case AL_MAX_DISTANCE: case AL_SEC_OFFSET:
    case AL_SAMPLE_OFFSET: case AL_BYTE_OFFSET: case AL_SOURCE_TYPE:
    case AL_DIRECT_CHANNELS_SOFT: case AL_SOURCE_RELATIVE:
    case AL_DOPPLER_FACTOR: case AL_DISTANCE_MODEL:
    case AL_DIRECT_FILTER: case AL_DIRECT_FILTER_GAINHF_AUTO:
    case AL_AUXILIARY_SEND_FILTER_GAIN_AUTO:
    case AL_AUXILIARY_SEND_FILTER_GAINHF_AUTO:
        return true;
    default:
        return false;
    }
}
bool IsIntVecProp(ALenum p) {
    return IsIntScalarProp(p) || p == AL_POSITION ||
           p == AL_DIRECTION || p == AL_VELOCITY ||
           p == AL_BYTE_OFFSET_LATENCY_SOFT ||
           p == AL_SAMPLE_OFFSET_LATENCY_SOFT_1032 ||
           p == AL_AUXILIARY_SEND_FILTER;
}
bool IsVec3Prop(ALenum p) {
    return p == AL_POSITION || p == AL_DIRECTION || p == AL_VELOCITY;
}

} // namespace

extern "C" {
// ---- Gen/Delete/Is -------------------------------------------------
void alGenSources(ALsizei n, ALuint* sources) {
    ALCcontext* context = GetContextRef();
    if (!context)
        return;
    if (n < 0) {
        SetError(context, AL_INVALID_VALUE);
    } else {
        ALsizei i = 0;
        for (; i < n; i++) {
            ALsource* source = AllocSourceAligned();
            if (!source) {
                SetError(context, AL_OUT_OF_MEMORY);
                break;
            }
            InitSourceParams(source);
            ALenum err = NewThunkEntry(&source->id);
            if (err == AL_NO_ERROR)
                err = InsertUIntMapEntry(&context->SourceMap,
                                         source->id, source);
            if (err != AL_NO_ERROR) {
                FreeThunkEntry(source->id);
                FreeSourceAligned(source);
                SetError(context, err);
                break;
            }
            sources[i] = source->id;
        }
        if (i < n && i >= 1)
            alDeleteSources(i, sources);
    }
    ALCcontext_DecRef(context);
}

void alDeleteSources(ALsizei n, const ALuint* sources) {
    ALCcontext* context = GetContextRef();
    if (!context)
        return;
    if (n < 0) {
        SetError(context, AL_INVALID_VALUE);
    } else if (n > 0) {
        bool valid = true;
        for (ALsizei i = 0; i < n; i++)
            if (!LookupSource(context, sources[i])) {
                valid = false;
                break;
            }
        if (!valid) {
            SetError(context, AL_INVALID_NAME);
        } else {
            for (ALsizei i = 0; i < n; i++) {
                ALsource* source = static_cast<ALsource*>(
                    RemoveUIntMapKey(&context->SourceMap, sources[i]));
                if (!source)
                    continue;
                FreeThunkEntry(source->id);
                LockDevice(context);
                for (ALsizei j = 0; j < context->ActiveSourceCount;
                     j++) {
                    if (context->ActiveSources[j] == source) {
                        context->ActiveSourceCount--;
                        context->ActiveSources[j] =
                            context->ActiveSources
                                [context->ActiveSourceCount];
                        break;
                    }
                }
                UnlockDevice(context);
                DeinitSource(source);
                FreeSourceAligned(source);
            }
        }
    }
    ALCcontext_DecRef(context);
}

ALboolean alIsSource(ALuint source) {
    ALCcontext* context = GetContextRef();
    if (!context)
        return 0;
    ALboolean result = LookupSource(context, source) != nullptr;
    ALCcontext_DecRef(context);
    return result;
}

// ---- SetSourcefv ---------------------------------------------------
// CHECKVAL original: NaN lolos cek rentang dua sisi (lt/gt false),
// gagal cek satu sisi (ge false). Dipertahankan persis.
ALenum SetSourcefv(ALsource* source, ALCcontext* context, ALenum prop,
                   const ALfloat* values) {
    auto fail = [&](ALenum err) { return SetError(context, err); };
    auto done = [&]() {
        source->NeedsUpdate = 1;
        return ALenum(AL_NO_ERROR);
    };
    switch (prop) {
    case AL_CONE_INNER_ANGLE:
        if (values[0] < 0.0f || values[0] > 360.0f)
            return fail(AL_INVALID_VALUE);
        source->InnerAngle = values[0];
        return done();
    case AL_CONE_OUTER_ANGLE:
        if (values[0] < 0.0f || values[0] > 360.0f)
            return fail(AL_INVALID_VALUE);
        source->OuterAngle = values[0];
        return done();
    case AL_PITCH:
        if (!(values[0] >= 0.0f))
            return fail(AL_INVALID_VALUE);
        source->Pitch = values[0];
        return done();
    case AL_POSITION:
    case AL_DIRECTION:
    case AL_VELOCITY: {
        for (int i = 0; i < 3; i++)
            if (std::fabs(values[i]) ==
                std::numeric_limits<float>::infinity())
                return fail(AL_INVALID_VALUE);
        LockDevice(context);
        volatile ALfloat* dst = prop == AL_POSITION ? source->Position
                                : prop == AL_DIRECTION
                                    ? source->Orientation
                                    : source->Velocity;
        dst[0] = values[0];
        dst[1] = values[1];
        dst[2] = values[2];
        UnlockDevice(context);
        return done();
    }
    case AL_GAIN:
        if (!(values[0] >= 0.0f))
            return fail(AL_INVALID_VALUE);
        source->Gain = values[0];
        return done();
    case AL_MIN_GAIN:
        if (values[0] < 0.0f || values[0] > 1.0f)
            return fail(AL_INVALID_VALUE);
        source->MinGain = values[0];
        return done();
    case AL_MAX_GAIN:
        if (values[0] < 0.0f || values[0] > 1.0f)
            return fail(AL_INVALID_VALUE);
        source->MaxGain = values[0];
        return done();
    case AL_REFERENCE_DISTANCE:
        if (!(values[0] >= 0.0f))
            return fail(AL_INVALID_VALUE);
        source->RefDistance = values[0];
        return done();
    case AL_ROLLOFF_FACTOR:
        if (!(values[0] >= 0.0f))
            return fail(AL_INVALID_VALUE);
        source->RollOffFactor = values[0];
        return done();
    case AL_CONE_OUTER_GAIN:
        if (values[0] < 0.0f || values[0] > 1.0f)
            return fail(AL_INVALID_VALUE);
        source->OuterGain = values[0];
        return done();
    case AL_MAX_DISTANCE:
        if (!(values[0] >= 0.0f))
            return fail(AL_INVALID_VALUE);
        source->MaxDistance = values[0];
        return done();
    case AL_SEC_OFFSET:
    case AL_SAMPLE_OFFSET:
    case AL_BYTE_OFFSET: {
        if (!(values[0] >= 0.0f))
            return fail(AL_INVALID_VALUE);
        LockDevice(context);
        source->OffsetType = prop;
        source->Offset = values[0];
        bool ok = true;
        if ((source->state == AL_PLAYING ||
             source->state == AL_PAUSED) &&
            !context->DeferUpdates)
            ok = ApplyOffset(source);
        UnlockDevice(context);
        if (!ok)
            return fail(AL_INVALID_VALUE);
        return AL_NO_ERROR; // tanpa NeedsUpdate (TERAMATI)
    }
    case AL_AIR_ABSORPTION_FACTOR:
        if (values[0] < 0.0f || values[0] > 10.0f)
            return fail(AL_INVALID_VALUE);
        source->AirAbsorptionFactor = values[0];
        return done();
    case AL_ROOM_ROLLOFF_FACTOR:
        if (values[0] < 0.0f || values[0] > 10.0f)
            return fail(AL_INVALID_VALUE);
        source->RoomRolloffFactor = values[0];
        return done();
    case AL_CONE_OUTER_GAINHF:
        if (values[0] < 0.0f || values[0] > 1.0f)
            return fail(AL_INVALID_VALUE);
        source->OuterGainHF = values[0];
        return done();
    case AL_DOPPLER_FACTOR:
        if (values[0] < 0.0f || values[0] > 1.0f)
            return fail(AL_INVALID_VALUE);
        source->DopplerFactor = values[0];
        return done();
    case AL_BYTE_OFFSET_LATENCY_SOFT:
    case AL_SAMPLE_OFFSET_LATENCY_SOFT_1032:
    case AL_SEC_OFFSET_LATENCY_SOFT:
        return fail(AL_INVALID_OPERATION);
    case AL_BUFFER:
    case AL_BUFFERS_QUEUED:
    case AL_BUFFERS_PROCESSED: {
        ALint v = static_cast<ALint>(
            static_cast<unsigned int>(values[0])); // fcvtzu
        return SetSourceiv(source, context, prop, &v);
    }
    case AL_LOOPING:
    case AL_SOURCE_STATE:
    case AL_SOURCE_TYPE:
    case AL_DIRECT_CHANNELS_SOFT:
    case AL_SOURCE_RELATIVE:
    case AL_DISTANCE_MODEL:
    case AL_DIRECT_FILTER_GAINHF_AUTO:
    case AL_AUXILIARY_SEND_FILTER_GAIN_AUTO:
    case AL_AUXILIARY_SEND_FILTER_GAINHF_AUTO: {
        ALint v = static_cast<ALint>(values[0]); // fcvtzs
        return SetSourceiv(source, context, prop, &v);
    }
    default:
        UnexpectedProp("SetSourcefv", prop);
        return fail(AL_INVALID_ENUM);
    }
}

// ---- SetSourceiv ---------------------------------------------------
ALenum SetSourceiv(ALsource* source, ALCcontext* context, ALenum prop,
                   const ALint* values) {
    auto fail = [&](ALenum err) { return SetError(context, err); };
    auto done = [&]() {
        source->NeedsUpdate = 1;
        return ALenum(AL_NO_ERROR);
    };
    switch (prop) {
    case AL_CONE_INNER_ANGLE:
    case AL_CONE_OUTER_ANGLE:
    case AL_REFERENCE_DISTANCE:
    case AL_ROLLOFF_FACTOR:
    case AL_MAX_DISTANCE:
    case AL_DOPPLER_FACTOR: {
        ALfloat v = static_cast<ALfloat>(values[0]);
        return SetSourcefv(source, context, prop, &v);
    }
    case AL_POSITION:
    case AL_DIRECTION:
    case AL_VELOCITY: {
        ALfloat v[3] = {static_cast<ALfloat>(values[0]),
                        static_cast<ALfloat>(values[1]),
                        static_cast<ALfloat>(values[2])};
        return SetSourcefv(source, context, prop, v);
    }
    case AL_SOURCE_RELATIVE:
        if (static_cast<unsigned>(values[0]) >= 2)
            return fail(AL_INVALID_VALUE);
        source->HeadRelative = static_cast<ALboolean>(values[0]);
        return done();
    case AL_LOOPING:
        if (static_cast<unsigned>(values[0]) >= 2)
            return fail(AL_INVALID_VALUE);
        source->Looping = static_cast<ALboolean>(values[0]);
        return AL_NO_ERROR; // tanpa NeedsUpdate (TERAMATI)
    case AL_DIRECT_CHANNELS_SOFT:
        if (static_cast<unsigned>(values[0]) >= 2)
            return fail(AL_INVALID_VALUE);
        source->DirectChannels = static_cast<ALboolean>(values[0]);
        return done();
    case AL_DIRECT_FILTER_GAINHF_AUTO:
        if (static_cast<unsigned>(values[0]) >= 2)
            return fail(AL_INVALID_VALUE);
        source->DryGainHFAuto = static_cast<ALboolean>(values[0]);
        return done();
    case AL_AUXILIARY_SEND_FILTER_GAIN_AUTO:
        if (static_cast<unsigned>(values[0]) >= 2)
            return fail(AL_INVALID_VALUE);
        source->WetGainAuto = static_cast<ALboolean>(values[0]);
        return done();
    case AL_AUXILIARY_SEND_FILTER_GAINHF_AUTO:
        if (static_cast<unsigned>(values[0]) >= 2)
            return fail(AL_INVALID_VALUE);
        source->WetGainHFAuto = static_cast<ALboolean>(values[0]);
        return done();
    case AL_DISTANCE_MODEL:
        if (static_cast<unsigned>(values[0] - 0xD001) >= 6)
            return fail(AL_INVALID_VALUE);
        source->DistanceModel = values[0];
        if (context->SourceDistanceModel)
            return done();
        return AL_NO_ERROR;
    case AL_SEC_OFFSET:
    case AL_SAMPLE_OFFSET:
    case AL_BYTE_OFFSET: {
        if (values[0] < 0)
            return fail(AL_INVALID_VALUE);
        LockDevice(context);
        source->OffsetType = prop;
        source->Offset = values[0];
        bool ok = true;
        if ((source->state == AL_PLAYING ||
             source->state == AL_PAUSED) &&
            !context->DeferUpdates)
            ok = ApplyOffset(source);
        UnlockDevice(context);
        if (!ok)
            return fail(AL_INVALID_VALUE);
        return AL_NO_ERROR;
    }
    case AL_BUFFER: {
        ALbuffer* buffer = nullptr;
        if (values[0] != 0) {
            buffer = LookupBuffer(context->Device,
                                  static_cast<ALuint>(values[0]));
            if (!buffer)
                return fail(AL_INVALID_VALUE);
        }
        LockDevice(context);
        if (source->state != AL_STOPPED &&
            source->state != AL_INITIAL) {
            UnlockDevice(context);
            return fail(AL_INVALID_OPERATION);
        }
        source->BuffersInQueue = 0;
        source->BuffersPlayed = 0;
        if (buffer) {
            source->SourceType = AL_STATIC;
            auto* item = static_cast<ALbufferlistitem*>(
                std::malloc(sizeof(ALbufferlistitem)));
            item->buffer = buffer;
            item->next = nullptr;
            item->prev = nullptr;
            AtomicAdd(&buffer->ref, 1);
            ALbufferlistitem* old =
                AtomicExchangePtr(&source->queue, item);
            source->BuffersInQueue = 1;
            WriteLock(&buffer->lock);
            source->NumChannels = ChannelsFromFmt(buffer->FmtChannels);
            source->SampleSize = BytesFromFmt(buffer->FmtType);
            source->Update = buffer->FmtChannels == 0x1500
                                 ? CalcSourceParams
                                 : CalcNonAttnSourceParams;
            source->NeedsUpdate = 1;
            WriteUnlock(&buffer->lock);
            while (old) {
                ALbufferlistitem* next = old->next;
                if (old->buffer)
                    AtomicSub(&old->buffer->ref, 1);
                std::free(old);
                old = next;
            }
        } else {
            source->SourceType = AL_UNDETERMINED;
            ALbufferlistitem* old = AtomicExchangePtr(
                &source->queue, static_cast<ALbufferlistitem*>(nullptr));
            while (old) {
                ALbufferlistitem* next = old->next;
                if (old->buffer)
                    AtomicSub(&old->buffer->ref, 1);
                std::free(old);
                old = next;
            }
        }
        UnlockDevice(context);
        return AL_NO_ERROR;
    }
    case AL_DIRECT_FILTER: {
        ALfilter* filter = nullptr;
        if (values[0] != 0) {
            filter = static_cast<ALfilter*>(LookupUIntMapKey(
                &context->Device->FilterMap,
                static_cast<ALuint>(values[0])));
            if (!filter)
                return fail(AL_INVALID_VALUE);
        }
        LockDevice(context);
        source->DirectGain = filter ? filter->Gain : 1.0f;
        source->DirectGainHF = filter ? filter->GainHF : 1.0f;
        UnlockDevice(context);
        return done();
    }
    case AL_AUXILIARY_SEND_FILTER: {
        LockDevice(context);
        ALeffectslot* slot = nullptr;
        ALfilter* filter = nullptr;
        bool ok = static_cast<unsigned>(values[1]) <
                  static_cast<unsigned>(context->Device->NumAuxSends);
        if (ok && values[0] != 0) {
            slot = static_cast<ALeffectslot*>(LookupUIntMapKey(
                &context->EffectSlotMap,
                static_cast<ALuint>(values[0])));
            ok = slot != nullptr;
        }
        if (ok && values[2] != 0) {
            filter = static_cast<ALfilter*>(LookupUIntMapKey(
                &context->Device->FilterMap,
                static_cast<ALuint>(values[2])));
            ok = filter != nullptr;
        }
        if (!ok) {
            UnlockDevice(context);
            return fail(AL_INVALID_VALUE);
        }
        if (slot)
            AtomicAdd(&slot->ref, 1);
        auto& send = source->Send[values[1]];
        ALeffectslot* old = AtomicExchangePtr(&send.Slot, slot);
        if (old)
            AtomicSub(&old->ref, 1);
        send.Gain = filter ? filter->Gain : 1.0f;
        send.GainHF = filter ? filter->GainHF : 1.0f;
        source->NeedsUpdate = 1;
        UnlockDevice(context);
        return AL_NO_ERROR;
    }
    case AL_SOURCE_STATE:
    case AL_BUFFERS_QUEUED:
    case AL_BUFFERS_PROCESSED:
    case AL_SOURCE_TYPE:
    case AL_BYTE_OFFSET_LATENCY_SOFT:
    case AL_SAMPLE_OFFSET_LATENCY_SOFT_1032:
        return fail(AL_INVALID_OPERATION);
    default:
        UnexpectedProp("SetSourceiv", prop);
        return fail(AL_INVALID_ENUM);
    }
}

// ---- SetSourcei64v -------------------------------------------------
ALenum SetSourcei64v(ALsource* source, ALCcontext* context,
                     ALenum prop, const ALint64* values) {
    auto fail = [&](ALenum err) { return SetError(context, err); };
    auto fitsInt = [](ALint64 v) {
        return v >= std::numeric_limits<ALint>::min() &&
               v <= std::numeric_limits<ALint>::max();
    };
    auto fitsUInt = [](ALint64 v) {
        return static_cast<unsigned long long>(v) >> 32 == 0;
    };
    switch (prop) {
    case AL_CONE_INNER_ANGLE:
    case AL_CONE_OUTER_ANGLE:
    case AL_REFERENCE_DISTANCE:
    case AL_ROLLOFF_FACTOR:
    case AL_MAX_DISTANCE:
    case AL_SEC_OFFSET:
    case AL_DOPPLER_FACTOR: {
        ALfloat v = static_cast<ALfloat>(values[0]);
        return SetSourcefv(source, context, prop, &v);
    }
    case AL_POSITION:
    case AL_DIRECTION:
    case AL_VELOCITY: {
        ALfloat v[3] = {static_cast<ALfloat>(values[0]),
                        static_cast<ALfloat>(values[1]),
                        static_cast<ALfloat>(values[2])};
        return SetSourcefv(source, context, prop, v);
    }
    case AL_LOOPING:
    case AL_SOURCE_STATE:
    case AL_BUFFERS_QUEUED:
    case AL_BUFFERS_PROCESSED:
    case AL_SAMPLE_OFFSET:
    case AL_BYTE_OFFSET:
    case AL_SOURCE_TYPE:
    case AL_DIRECT_CHANNELS_SOFT:
    case AL_SOURCE_RELATIVE:
    case AL_DISTANCE_MODEL:
    case AL_DIRECT_FILTER_GAINHF_AUTO:
    case AL_AUXILIARY_SEND_FILTER_GAIN_AUTO:
    case AL_AUXILIARY_SEND_FILTER_GAINHF_AUTO: {
        if (!fitsInt(values[0]))
            return fail(AL_INVALID_VALUE);
        ALint v = static_cast<ALint>(values[0]);
        return SetSourceiv(source, context, prop, &v);
    }
    case AL_BUFFER:
    case AL_DIRECT_FILTER: {
        if (!fitsUInt(values[0]))
            return fail(AL_INVALID_VALUE);
        ALint v = static_cast<ALint>(values[0]);
        return SetSourceiv(source, context, prop, &v);
    }
    case AL_AUXILIARY_SEND_FILTER: {
        if (!fitsUInt(values[0]) || !fitsUInt(values[1]) ||
            !fitsUInt(values[2]))
            return fail(AL_INVALID_VALUE);
        ALint v[3] = {static_cast<ALint>(values[0]),
                      static_cast<ALint>(values[1]),
                      static_cast<ALint>(values[2])};
        return SetSourceiv(source, context, prop, v);
    }
    case AL_BYTE_OFFSET_LATENCY_SOFT:
    case AL_SAMPLE_OFFSET_LATENCY_SOFT_1032:
    case AL_SAMPLE_OFFSET_LATENCY_SOFT:
        return fail(AL_INVALID_OPERATION);
    default:
        UnexpectedProp("SetSourcei64v", prop);
        return fail(AL_INVALID_ENUM);
    }
}

// ---- GetSourcedv ---------------------------------------------------
// Pemetaan prop->field TERAMATI dari jump table 0x720c88/0x720d54.
ALenum GetSourcedv(ALsource* source, ALCcontext* context, ALenum prop,
                   ALdouble* values) {
    auto viaInt = [&]() {
        ALint v = 0;
        ALenum err = GetSourceiv(source, context, prop, &v);
        if (err == AL_NO_ERROR)
            values[0] = v;
        return err;
    };
    auto scalar = [&](ALfloat v) {
        values[0] = v;
        return ALenum(AL_NO_ERROR);
    };
    auto vec3 = [&](volatile ALfloat* p) {
        LockDevice(context);
        values[0] = p[0];
        values[1] = p[1];
        values[2] = p[2];
        UnlockDevice(context);
        return ALenum(AL_NO_ERROR);
    };
    switch (prop) {
    case AL_CONE_INNER_ANGLE: return scalar(source->InnerAngle);
    case AL_CONE_OUTER_ANGLE: return scalar(source->OuterAngle);
    case AL_PITCH: return scalar(source->Pitch);
    case AL_POSITION: return vec3(source->Position);
    case AL_DIRECTION: return vec3(source->Orientation);
    case AL_VELOCITY: return vec3(source->Velocity);
    case AL_GAIN: return scalar(source->Gain);
    case AL_MIN_GAIN: return scalar(source->MinGain);
    case AL_MAX_GAIN: return scalar(source->MaxGain);
    case AL_REFERENCE_DISTANCE: return scalar(source->RefDistance);
    case AL_ROLLOFF_FACTOR: return scalar(source->RollOffFactor);
    case AL_CONE_OUTER_GAIN: return scalar(source->OuterGain);
    case AL_MAX_DISTANCE: return scalar(source->MaxDistance);
    case AL_AIR_ABSORPTION_FACTOR:
        return scalar(source->AirAbsorptionFactor);
    case AL_ROOM_ROLLOFF_FACTOR:
        return scalar(source->RoomRolloffFactor);
    case AL_CONE_OUTER_GAINHF: return scalar(source->OuterGainHF);
    case AL_DOPPLER_FACTOR: return scalar(source->DopplerFactor);
    case AL_LOOPING: case AL_BUFFER: case AL_SOURCE_STATE:
    case AL_BUFFERS_QUEUED: case AL_BUFFERS_PROCESSED:
    case AL_SOURCE_TYPE: case AL_DIRECT_CHANNELS_SOFT:
    case AL_SOURCE_RELATIVE: case AL_DISTANCE_MODEL:
    case AL_DIRECT_FILTER_GAINHF_AUTO:
    case AL_AUXILIARY_SEND_FILTER_GAIN_AUTO:
    case AL_AUXILIARY_SEND_FILTER_GAINHF_AUTO:
        return viaInt();
    case AL_SEC_OFFSET: case AL_SAMPLE_OFFSET: case AL_BYTE_OFFSET: {
        ALdouble offsets[2];
        LockDevice(context);
        ALCdevice* device = context->Device;
        GetSourceOffsets(source, prop, offsets,
                         static_cast<ALdouble>(device->UpdateSize) /
                             static_cast<ALdouble>(device->Frequency));
        UnlockDevice(context);
        values[0] = offsets[0];
        return AL_NO_ERROR;
    }
    case AL_BYTE_OFFSET_LATENCY_SOFT:
    case AL_SAMPLE_OFFSET_LATENCY_SOFT_1032: {
        LockDevice(context);
        ALCdevice* device = context->Device;
        GetSourceOffsets(source, prop, values,
                         static_cast<ALdouble>(device->UpdateSize) /
                             static_cast<ALdouble>(device->Frequency));
        UnlockDevice(context);
        return AL_NO_ERROR;
    }
    case AL_SEC_OFFSET_LATENCY_SOFT: {
        // TERAMATI: lock; sec dari posisi fixed-point 14-bit;
        // values[1] = GetClockTime()/1e9 selalu ditulis.
        LockDevice(context);
        ALbuffer* buffer = FirstQueueBuffer(source);
        ALdouble sec = 0.0;
        if (buffer && (source->state == AL_PLAYING ||
                       source->state == AL_PAUSED)) {
            unsigned long long pos =
                (static_cast<unsigned long long>(source->position)
                     << 14) |
                source->position_fraction;
            ALuint played = source->BuffersPlayed;
            ALuint i = 1;
            for (ALbufferlistitem* item = source->queue; item && i <= played;
                 item = item->next, i++)
                if (item->buffer)
                    pos += static_cast<unsigned long long>(
                               static_cast<ALint>(item->buffer->SampleLen))
                           << 14;
            sec = static_cast<ALdouble>(pos) * 6.103515625e-05 /
                  static_cast<ALdouble>(buffer->Frequency);
        }
        values[0] = sec;
        values[1] = static_cast<ALdouble>(
                        context->Device->Funcs->GetClockTime(
                            context->Device)) /
                    1000000000.0;
        UnlockDevice(context);
        return AL_NO_ERROR;
    }
    default:
        UnexpectedProp("GetSourcedv", prop);
        return SetError(context, AL_INVALID_ENUM);
    }
}

// ---- GetSourceiv ---------------------------------------------------
ALenum GetSourceiv(ALsource* source, ALCcontext* context, ALenum prop,
                   ALint* values) {
    auto viaDouble = [&](int count) {
        ALdouble v[3];
        ALenum err = GetSourcedv(source, context, prop, v);
        if (err == AL_NO_ERROR)
            for (int i = 0; i < count; i++)
                values[i] = static_cast<ALint>(v[i]); // fcvtzs
        return err;
    };
    auto scalar = [&](ALint v) {
        values[0] = v;
        return ALenum(AL_NO_ERROR);
    };
    switch (prop) {
    case AL_CONE_INNER_ANGLE: case AL_CONE_OUTER_ANGLE:
    case AL_REFERENCE_DISTANCE: case AL_ROLLOFF_FACTOR:
    case AL_MAX_DISTANCE: case AL_SEC_OFFSET: case AL_SAMPLE_OFFSET:
    case AL_BYTE_OFFSET: case AL_DOPPLER_FACTOR:
        return viaDouble(1);
    case AL_POSITION: case AL_DIRECTION: case AL_VELOCITY:
        return viaDouble(3);
    case AL_BYTE_OFFSET_LATENCY_SOFT:
    case AL_SAMPLE_OFFSET_LATENCY_SOFT_1032:
        return viaDouble(2);
    case AL_SOURCE_RELATIVE: return scalar(source->HeadRelative);
    case AL_LOOPING: return scalar(source->Looping);
    case AL_SOURCE_STATE: return scalar(source->state);
    case AL_BUFFERS_QUEUED: return scalar(
        static_cast<ALint>(source->BuffersInQueue));
    case AL_SOURCE_TYPE: return scalar(source->SourceType);
    case AL_DIRECT_CHANNELS_SOFT:
        return scalar(source->DirectChannels);
    case AL_DISTANCE_MODEL: return scalar(source->DistanceModel);
    case AL_DIRECT_FILTER_GAINHF_AUTO:
        return scalar(source->DryGainHFAuto);
    case AL_AUXILIARY_SEND_FILTER_GAIN_AUTO:
        return scalar(source->WetGainAuto);
    case AL_AUXILIARY_SEND_FILTER_GAINHF_AUTO:
        return scalar(source->WetGainHFAuto);
    case AL_BUFFER: {
        LockDevice(context);
        ALbufferlistitem* item = source->queue;
        if (source->SourceType != AL_STATIC &&
            source->BuffersPlayed != 0 && item) {
            // TERAMATI: maju BuffersPlayed item (tanpa cek NULL
            // di tengah; quirk dipertahankan apa adanya).
            for (ALuint i = source->BuffersPlayed; i > 0; i--)
                item = item->next;
        }
        values[0] = (item && item->buffer)
                        ? static_cast<ALint>(item->buffer->id)
                        : 0;
        UnlockDevice(context);
        return AL_NO_ERROR;
    }
    case AL_BUFFERS_PROCESSED: {
        LockDevice(context);
        values[0] = (!source->Looping &&
                     source->SourceType == AL_STREAMING)
                        ? static_cast<ALint>(source->BuffersPlayed)
                        : 0;
        UnlockDevice(context);
        return AL_NO_ERROR;
    }
    default:
        UnexpectedProp("GetSourceiv", prop);
        return SetError(context, AL_INVALID_ENUM);
    }
}

// ---- GetSourcei64v -------------------------------------------------
ALenum GetSourcei64v(ALsource* source, ALCcontext* context,
                     ALenum prop, ALint64* values) {
    auto viaDouble = [&](int count) {
        ALdouble v[3];
        ALenum err = GetSourcedv(source, context, prop, v);
        if (err == AL_NO_ERROR)
            for (int i = 0; i < count; i++)
                values[i] = static_cast<ALint64>(v[i]); // fcvtzs
        return err;
    };
    auto viaInt = [&](int count, bool unsignedExtend) {
        ALint v[3];
        ALenum err = GetSourceiv(source, context, prop, v);
        if (err == AL_NO_ERROR)
            for (int i = 0; i < count; i++)
                values[i] = unsignedExtend
                                ? static_cast<ALint64>(
                                      static_cast<ALuint>(v[i]))
                                : v[i];
        return err;
    };
    switch (prop) {
    case AL_CONE_INNER_ANGLE: case AL_CONE_OUTER_ANGLE:
    case AL_REFERENCE_DISTANCE: case AL_ROLLOFF_FACTOR:
    case AL_MAX_DISTANCE: case AL_SEC_OFFSET: case AL_SAMPLE_OFFSET:
    case AL_BYTE_OFFSET: case AL_DOPPLER_FACTOR:
        return viaDouble(1);
    case AL_POSITION: case AL_DIRECTION: case AL_VELOCITY:
        return viaDouble(3);
    case AL_BYTE_OFFSET_LATENCY_SOFT:
    case AL_SAMPLE_OFFSET_LATENCY_SOFT_1032:
        return viaDouble(2);
    case AL_LOOPING: case AL_SOURCE_STATE: case AL_BUFFERS_QUEUED:
    case AL_BUFFERS_PROCESSED: case AL_SOURCE_TYPE:
    case AL_DIRECT_CHANNELS_SOFT: case AL_SOURCE_RELATIVE:
    case AL_DISTANCE_MODEL: case AL_DIRECT_FILTER_GAINHF_AUTO:
    case AL_AUXILIARY_SEND_FILTER_GAIN_AUTO:
    case AL_AUXILIARY_SEND_FILTER_GAINHF_AUTO:
        return viaInt(1, false);
    case AL_BUFFER: case AL_DIRECT_FILTER:
        return viaInt(1, true);
    case AL_AUXILIARY_SEND_FILTER:
        return viaInt(3, true);
    case AL_SAMPLE_OFFSET_LATENCY_SOFT: { // 0x1200
        LockDevice(context);
        ALint64 offset = 0;
        if (source->state == AL_PLAYING ||
            source->state == AL_PAUSED) {
            unsigned long long pos =
                (static_cast<unsigned long long>(source->position)
                     << 32) |
                (static_cast<unsigned long long>(
                     source->position_fraction)
                 << 18);
            ALuint played = source->BuffersPlayed;
            ALuint i = 1;
            for (ALbufferlistitem* item = source->queue;
                 item && i <= played; item = item->next, i++)
                if (item->buffer)
                    pos += static_cast<unsigned long long>(
                               static_cast<ALuint>(
                                   item->buffer->SampleLen))
                           << 32;
            const unsigned long long kMax =
                0x7fffffffffffffffULL;
            offset = static_cast<ALint64>(pos < kMax ? pos : kMax);
        }
        values[0] = offset;
        values[1] = context->Device->Funcs->GetClockTime(
            context->Device);
        UnlockDevice(context);
        return AL_NO_ERROR;
    }
    default:
        UnexpectedProp("GetSourcei64v", prop);
        return SetError(context, AL_INVALID_ENUM);
    }
}

// ---- wrapper set/get -----------------------------------------------
// Urutan TERAMATI: context -> lookup (0xA001) -> ptr NULL (0xA003)
// -> prop valid (0xA002) -> core Set/GetSource*.
namespace {
struct WrapperCtx {
    ALCcontext* context;
    ALsource* source;
};
static bool BeginWrapper(ALuint id, ALenum prop, bool (*valid)(ALenum),
                  const void* ptr, bool checkPtr, WrapperCtx* out) {
    out->context = GetContextRef();
    if (!out->context)
        return false;
    out->source = LookupSource(out->context, id);
    if (!out->source)
        SetError(out->context, AL_INVALID_NAME);
    else if (checkPtr && !ptr)
        SetError(out->context, AL_INVALID_VALUE);
    else if (!valid(prop))
        SetError(out->context, AL_INVALID_ENUM);
    else
        return true;
    ALCcontext_DecRef(out->context);
    return false;
}
static void EndWrapper(WrapperCtx* w) { ALCcontext_DecRef(w->context); }
static bool ValidFloatScalar(ALenum p) { return IsFloatScalarProp(p); }
static bool ValidFloatVec(ALenum p) { return IsFloatVecProp(p); }
static bool ValidFloatVecD(ALenum p) { return FloatValsByProp(p) != 0; }
static bool ValidIntScalar(ALenum p) { return IsIntScalarProp(p); }
static bool ValidIntVec(ALenum p) { return IsIntVecProp(p); }
static bool ValidVec3(ALenum p) { return IsVec3Prop(p); }
// i64v set/get juga menerima 0x1200 (TERAMATI cmp 0x11ff).
static bool ValidIntVecI64(ALenum p) {
    return IsIntVecProp(p) || p == AL_SAMPLE_OFFSET_LATENCY_SOFT;
}
} // namespace

void alSourcef(ALuint source, ALenum param, ALfloat value) {
    WrapperCtx w;
    if (BeginWrapper(source, param, ValidFloatScalar, nullptr, false,
                     &w)) {
        SetSourcefv(w.source, w.context, param, &value);
        EndWrapper(&w);
    }
}
void alSource3f(ALuint source, ALenum param, ALfloat v1, ALfloat v2,
                ALfloat v3) {
    WrapperCtx w;
    if (BeginWrapper(source, param, ValidVec3, nullptr, false, &w)) {
        ALfloat v[3] = {v1, v2, v3};
        SetSourcefv(w.source, w.context, param, v);
        EndWrapper(&w);
    }
}
void alSourcefv(ALuint source, ALenum param, const ALfloat* values) {
    WrapperCtx w;
    if (BeginWrapper(source, param, ValidFloatVec, values, true,
                     &w)) {
        SetSourcefv(w.source, w.context, param, values);
        EndWrapper(&w);
    }
}
void alSourcedSOFT(ALuint source, ALenum param, ALdouble value) {
    WrapperCtx w;
    if (BeginWrapper(source, param, ValidFloatScalar, nullptr, false,
                     &w)) {
        ALfloat v = static_cast<ALfloat>(value);
        SetSourcefv(w.source, w.context, param, &v);
        EndWrapper(&w);
    }
}
void alSource3dSOFT(ALuint source, ALenum param, ALdouble v1,
                    ALdouble v2, ALdouble v3) {
    WrapperCtx w;
    if (BeginWrapper(source, param, ValidVec3, nullptr, false, &w)) {
        ALfloat v[3] = {static_cast<ALfloat>(v1),
                        static_cast<ALfloat>(v2),
                        static_cast<ALfloat>(v3)};
        SetSourcefv(w.source, w.context, param, v);
        EndWrapper(&w);
    }
}
void alSourcedvSOFT(ALuint source, ALenum param,
                    const ALdouble* values) {
    WrapperCtx w;
    if (BeginWrapper(source, param, ValidFloatVecD, values, true,
                     &w)) {
        int count = FloatValsByProp(param);
        ALfloat v[3];
        for (int i = 0; i < count; i++)
            v[i] = static_cast<ALfloat>(values[i]);
        SetSourcefv(w.source, w.context, param, v);
        EndWrapper(&w);
    }
}
void alSourcei(ALuint source, ALenum param, ALint value) {
    WrapperCtx w;
    if (BeginWrapper(source, param, ValidIntScalar, nullptr, false,
                     &w)) {
        SetSourceiv(w.source, w.context, param, &value);
        EndWrapper(&w);
    }
}
void alSource3i(ALuint source, ALenum param, ALint v1, ALint v2,
                ALint v3) {
    WrapperCtx w;
    if (BeginWrapper(source, param, ValidVec3, nullptr, false, &w)) {
        ALint v[3] = {v1, v2, v3};
        SetSourceiv(w.source, w.context, param, v);
        EndWrapper(&w);
    }
}
void alSourceiv(ALuint source, ALenum param, const ALint* values) {
    WrapperCtx w;
    if (BeginWrapper(source, param, ValidIntVec, values, true, &w)) {
        SetSourceiv(w.source, w.context, param, values);
        EndWrapper(&w);
    }
}
void alSourcei64SOFT(ALuint source, ALenum param, ALint64 value) {
    WrapperCtx w;
    if (BeginWrapper(source, param, ValidIntScalar, nullptr, false,
                     &w)) {
        SetSourcei64v(w.source, w.context, param, &value);
        EndWrapper(&w);
    }
}
void alSource3i64SOFT(ALuint source, ALenum param, ALint64 v1,
                      ALint64 v2, ALint64 v3) {
    WrapperCtx w;
    if (BeginWrapper(source, param, ValidVec3, nullptr, false, &w)) {
        ALint64 v[3] = {v1, v2, v3};
        SetSourcei64v(w.source, w.context, param, v);
        EndWrapper(&w);
    }
}
void alSourcei64vSOFT(ALuint source, ALenum param,
                      const ALint64* values) {
    WrapperCtx w;
    if (BeginWrapper(source, param, ValidIntVecI64, values, true,
                     &w)) {
        SetSourcei64v(w.source, w.context, param, values);
        EndWrapper(&w);
    }
}
void alGetSourcef(ALuint source, ALenum param, ALfloat* value) {
    WrapperCtx w;
    if (BeginWrapper(source, param, ValidFloatScalar, value, true,
                     &w)) {
        ALdouble v;
        if (GetSourcedv(w.source, w.context, param, &v) ==
            AL_NO_ERROR)
            *value = static_cast<ALfloat>(v);
        EndWrapper(&w);
    }
}
void alGetSource3f(ALuint source, ALenum param, ALfloat* v1,
                   ALfloat* v2, ALfloat* v3) {
    WrapperCtx w;
    const void* ptr = (v1 && v2 && v3) ? v1 : nullptr;
    if (BeginWrapper(source, param, ValidVec3, ptr, true, &w)) {
        ALdouble v[3];
        if (GetSourcedv(w.source, w.context, param, v) ==
            AL_NO_ERROR) {
            *v1 = static_cast<ALfloat>(v[0]);
            *v2 = static_cast<ALfloat>(v[1]);
            *v3 = static_cast<ALfloat>(v[2]);
        }
        EndWrapper(&w);
    }
}
void alGetSourcefv(ALuint source, ALenum param, ALfloat* values) {
    WrapperCtx w;
    if (BeginWrapper(source, param, ValidFloatVec, values, true,
                     &w)) {
        ALdouble v[3];
        if (GetSourcedv(w.source, w.context, param, v) ==
            AL_NO_ERROR) {
            int count = FloatValsByProp(param);
            for (int i = 0; i < count; i++)
                values[i] = static_cast<ALfloat>(v[i]);
        }
        EndWrapper(&w);
    }
}
void alGetSourcedSOFT(ALuint source, ALenum param, ALdouble* value) {
    WrapperCtx w;
    if (BeginWrapper(source, param, ValidFloatScalar, value, true,
                     &w)) {
        GetSourcedv(w.source, w.context, param, value);
        EndWrapper(&w);
    }
}
void alGetSource3dSOFT(ALuint source, ALenum param, ALdouble* v1,
                       ALdouble* v2, ALdouble* v3) {
    WrapperCtx w;
    const void* ptr = (v1 && v2 && v3) ? v1 : nullptr;
    if (BeginWrapper(source, param, ValidVec3, ptr, true, &w)) {
        ALdouble v[3];
        if (GetSourcedv(w.source, w.context, param, v) ==
            AL_NO_ERROR) {
            *v1 = v[0];
            *v2 = v[1];
            *v3 = v[2];
        }
        EndWrapper(&w);
    }
}
void alGetSourcedvSOFT(ALuint source, ALenum param,
                       ALdouble* values) {
    WrapperCtx w;
    if (BeginWrapper(source, param, ValidFloatVecD, values, true,
                     &w)) {
        GetSourcedv(w.source, w.context, param, values);
        EndWrapper(&w);
    }
}
void alGetSourcei(ALuint source, ALenum param, ALint* value) {
    WrapperCtx w;
    if (BeginWrapper(source, param, ValidIntScalar, value, true,
                     &w)) {
        GetSourceiv(w.source, w.context, param, value);
        EndWrapper(&w);
    }
}
void alGetSource3i(ALuint source, ALenum param, ALint* v1, ALint* v2,
                   ALint* v3) {
    WrapperCtx w;
    const void* ptr = (v1 && v2 && v3) ? v1 : nullptr;
    if (BeginWrapper(source, param, ValidVec3, ptr, true, &w)) {
        ALint v[3];
        if (GetSourceiv(w.source, w.context, param, v) ==
            AL_NO_ERROR) {
            *v1 = v[0];
            *v2 = v[1];
            *v3 = v[2];
        }
        EndWrapper(&w);
    }
}
void alGetSourceiv(ALuint source, ALenum param, ALint* values) {
    WrapperCtx w;
    if (BeginWrapper(source, param, ValidIntVec, values, true, &w)) {
        GetSourceiv(w.source, w.context, param, values);
        EndWrapper(&w);
    }
}
void alGetSourcei64SOFT(ALuint source, ALenum param,
                        ALint64* value) {
    WrapperCtx w;
    if (BeginWrapper(source, param, ValidIntScalar, value, true,
                     &w)) {
        GetSourcei64v(w.source, w.context, param, value);
        EndWrapper(&w);
    }
}
void alGetSource3i64SOFT(ALuint source, ALenum param, ALint64* v1,
                         ALint64* v2, ALint64* v3) {
    WrapperCtx w;
    const void* ptr = (v1 && v2 && v3) ? v1 : nullptr;
    if (BeginWrapper(source, param, ValidVec3, ptr, true, &w)) {
        ALint64 v[3];
        if (GetSourcei64v(w.source, w.context, param, v) ==
            AL_NO_ERROR) {
            *v1 = v[0];
            *v2 = v[1];
            *v3 = v[2];
        }
        EndWrapper(&w);
    }
}
void alGetSourcei64vSOFT(ALuint source, ALenum param,
                         ALint64* values) {
    WrapperCtx w;
    if (BeginWrapper(source, param, ValidIntVecI64, values, true,
                     &w)) {
        GetSourcei64v(w.source, w.context, param, values);
        EndWrapper(&w);
    }
}

// ---- Play/Pause/Stop/Rewind ----------------------------------------
void SetSourceState(ALsource* source, ALCcontext* context,
                    ALenum state) {
    switch (state) {
    case AL_INITIAL:
        if (source->state != AL_INITIAL) {
            source->state = AL_INITIAL;
            source->position = 0;
            source->position_fraction = 0;
            source->BuffersPlayed = 0;
            source->Hrtf[0] = 0;
            std::memset(source->Hrtf + 4, 0, 4);
        }
        source->Offset = -1.0;
        break;
    case AL_PLAYING: {
        bool hasData = false;
        for (ALbufferlistitem* item = source->queue; item;
             item = item->next)
            if (item->buffer && item->buffer->SampleLen != 0) {
                hasData = true;
                break;
            }
        if (source->state != AL_PLAYING)
            std::memset(source->Hrtf + 0x10, 0, 0x2D00);
        ALenum oldState = source->state;
        source->state = AL_PLAYING;
        if (oldState != AL_PAUSED) {
            source->position = 0;
            source->position_fraction = 0;
            source->BuffersPlayed = 0;
        }
        if (source->Offset >= 0.0)
            ApplyOffset(source);
        if (hasData && context->Device->Connected) {
            for (ALsizei i = 0; i < context->ActiveSourceCount; i++)
                if (context->ActiveSources[i] == source)
                    return;
            context->ActiveSources[context->ActiveSourceCount++] =
                source;
        } else {
            // Jatuh ke logika STOPPED (TERAMATI fallthrough).
            source->state = AL_STOPPED;
            source->BuffersPlayed = source->BuffersInQueue;
            source->Hrtf[0] = 0;
            std::memset(source->Hrtf + 4, 0, 4);
            source->Offset = -1.0;
        }
        break;
    }
    case AL_PAUSED:
        if (source->state == AL_PLAYING) {
            source->state = AL_PAUSED;
            source->Hrtf[0] = 0;
            std::memset(source->Hrtf + 4, 0, 4);
        }
        break;
    case AL_STOPPED:
        if (source->state != AL_INITIAL) {
            source->state = AL_STOPPED;
            source->BuffersPlayed = source->BuffersInQueue;
            source->Hrtf[0] = 0;
            std::memset(source->Hrtf + 4, 0, 4);
        }
        source->Offset = -1.0;
        break;
    default:
        break;
    }
}

namespace {
// Validasi daftar source untuk *v; false = error sudah diset.
static bool ValidateSources(ALCcontext* context, ALsizei n,
                     const ALuint* sources) {
    if (n < 0) {
        SetError(context, AL_INVALID_VALUE);
        return false;
    }
    for (ALsizei i = 0; i < n; i++)
        if (!LookupSource(context, sources[i])) {
            SetError(context, AL_INVALID_NAME);
            return false;
        }
    return true;
}
} // namespace

void alSourcePlayv(ALsizei n, const ALuint* sources) {
    ALCcontext* context = GetContextRef();
    if (!context)
        return;
    if (ValidateSources(context, n, sources)) {
        LockDevice(context);
        bool oom = false;
        while (context->MaxActiveSources -
                   context->ActiveSourceCount <
               n) {
            ALsizei newMax = context->MaxActiveSources * 2;
            if (newMax < 1) { // quirk TERAMATI: Max=0 -> OOM
                oom = true;
                break;
            }
            ALsource** grown = static_cast<ALsource**>(std::realloc(
                context->ActiveSources,
                static_cast<size_t>(newMax) * sizeof(ALsource*)));
            if (!grown) {
                oom = true;
                break;
            }
            context->ActiveSources = grown;
            context->MaxActiveSources = newMax;
        }
        if (oom) {
            UnlockDevice(context);
            SetError(context, AL_OUT_OF_MEMORY);
        } else {
            for (ALsizei i = 0; i < n; i++) {
                ALsource* source = LookupSource(context, sources[i]);
                if (context->DeferUpdates)
                    source->new_state = AL_PLAYING;
                else
                    SetSourceState(source, context, AL_PLAYING);
            }
            UnlockDevice(context);
        }
    }
    ALCcontext_DecRef(context);
}
void alSourcePlay(ALuint source) { alSourcePlayv(1, &source); }

void alSourcePausev(ALsizei n, const ALuint* sources) {
    ALCcontext* context = GetContextRef();
    if (!context)
        return;
    if (ValidateSources(context, n, sources)) {
        LockDevice(context);
        for (ALsizei i = 0; i < n; i++) {
            ALsource* source = LookupSource(context, sources[i]);
            if (context->DeferUpdates)
                source->new_state = AL_PAUSED;
            else if (source->state == AL_PLAYING) {
                source->state = AL_PAUSED;
                source->Hrtf[0] = 0;
                std::memset(source->Hrtf + 4, 0, 4);
            }
        }
        UnlockDevice(context);
    }
    ALCcontext_DecRef(context);
}
void alSourcePause(ALuint source) { alSourcePausev(1, &source); }

void alSourceStopv(ALsizei n, const ALuint* sources) {
    ALCcontext* context = GetContextRef();
    if (!context)
        return;
    if (ValidateSources(context, n, sources)) {
        LockDevice(context);
        for (ALsizei i = 0; i < n; i++) {
            ALsource* source = LookupSource(context, sources[i]);
            source->new_state = 0;
            if (source->state != AL_INITIAL) {
                source->state = AL_STOPPED;
                source->Hrtf[0] = 0;
                std::memset(source->Hrtf + 4, 0, 4);
                source->BuffersPlayed = source->BuffersInQueue;
            }
            source->Offset = -1.0;
        }
        UnlockDevice(context);
    }
    ALCcontext_DecRef(context);
}
void alSourceStop(ALuint source) { alSourceStopv(1, &source); }

void alSourceRewindv(ALsizei n, const ALuint* sources) {
    ALCcontext* context = GetContextRef();
    if (!context)
        return;
    if (ValidateSources(context, n, sources)) {
        LockDevice(context);
        for (ALsizei i = 0; i < n; i++) {
            ALsource* source = LookupSource(context, sources[i]);
            source->new_state = 0;
            if (source->state != AL_INITIAL) {
                source->state = AL_INITIAL;
                source->position = 0;
                source->position_fraction = 0;
                source->BuffersPlayed = 0;
                source->Hrtf[0] = 0;
                std::memset(source->Hrtf + 4, 0, 4);
            }
            source->Offset = -1.0;
        }
        UnlockDevice(context);
    }
    ALCcontext_DecRef(context);
}
void alSourceRewind(ALuint source) { alSourceRewindv(1, &source); }

// ---- Queue/Unqueue -------------------------------------------------
void alSourceQueueBuffers(ALuint source, ALsizei nb,
                          const ALuint* buffers) {
    if (nb == 0)
        return; // TERAMATI: sebelum GetContextRef
    ALCcontext* context = GetContextRef();
    if (!context)
        return;
    if (nb < 0) {
        SetError(context, AL_INVALID_VALUE);
        ALCcontext_DecRef(context);
        return;
    }
    ALsource* src = LookupSource(context, source);
    if (!src) {
        SetError(context, AL_INVALID_NAME);
        ALCcontext_DecRef(context);
        return;
    }
    LockDevice(context);
    if (src->SourceType == AL_STATIC) {
        UnlockDevice(context);
        SetError(context, AL_INVALID_OPERATION);
        ALCcontext_DecRef(context);
        return;
    }
    // Bangun list baru dulu; error = list dibuang, queue utuh.
    ALbuffer* first = FirstQueueBuffer(src);
    ALbufferlistitem* head = nullptr;
    ALbufferlistitem* tail = nullptr;
    ALenum err = AL_NO_ERROR;
    for (ALsizei i = 0; i < nb && err == AL_NO_ERROR; i++) {
        ALbuffer* buffer = nullptr;
        if (buffers[i] != 0) {
            buffer = LookupBuffer(context->Device, buffers[i]);
            if (!buffer) {
                err = AL_INVALID_NAME;
                break;
            }
        }
        auto* item = static_cast<ALbufferlistitem*>(
            std::malloc(sizeof(ALbufferlistitem)));
        item->buffer = buffer;
        item->next = nullptr;
        item->prev = tail;
        if (tail)
            tail->next = item;
        else
            head = item;
        tail = item;
        if (!buffer)
            continue;
        AtomicAdd(&buffer->ref, 1);
        WriteLock(&buffer->lock);
        if (!first) {
            src->NumChannels = ChannelsFromFmt(buffer->FmtChannels);
            src->SampleSize = BytesFromFmt(buffer->FmtType);
            src->Update = buffer->FmtChannels == 0x1500
                              ? CalcSourceParams
                              : CalcNonAttnSourceParams;
            src->NeedsUpdate = 1;
            first = buffer;
        } else if (buffer->Frequency != first->Frequency ||
                   buffer->OriginalChannels !=
                       first->OriginalChannels ||
                   buffer->OriginalType != first->OriginalType) {
            err = AL_INVALID_OPERATION;
        }
        WriteUnlock(&buffer->lock);
    }
    if (err != AL_NO_ERROR) {
        while (head) {
            ALbufferlistitem* next = head->next;
            if (head->buffer)
                AtomicSub(&head->buffer->ref, 1);
            std::free(head);
            head = next;
        }
        UnlockDevice(context);
        SetError(context, err);
        ALCcontext_DecRef(context);
        return;
    }
    src->SourceType = AL_STREAMING;
    if (!src->queue) {
        src->queue = head;
    } else {
        ALbufferlistitem* last = src->queue;
        while (last->next)
            last = last->next;
        last->next = head;
        head->prev = last;
    }
    src->BuffersInQueue += static_cast<ALuint>(nb);
    UnlockDevice(context);
    ALCcontext_DecRef(context);
}

void alSourceUnqueueBuffers(ALuint source, ALsizei nb,
                            ALuint* buffers) {
    if (nb == 0)
        return;
    ALCcontext* context = GetContextRef();
    if (!context)
        return;
    if (nb < 0) {
        SetError(context, AL_INVALID_VALUE);
        ALCcontext_DecRef(context);
        return;
    }
    ALsource* src = LookupSource(context, source);
    if (!src) {
        SetError(context, AL_INVALID_NAME);
        ALCcontext_DecRef(context);
        return;
    }
    LockDevice(context);
    if (src->Looping || src->SourceType != AL_STREAMING ||
        src->BuffersPlayed < static_cast<ALuint>(nb)) {
        UnlockDevice(context);
        SetError(context, AL_INVALID_VALUE);
        ALCcontext_DecRef(context);
        return;
    }
    for (ALsizei i = 0; i < nb; i++) {
        ALbufferlistitem* item = src->queue;
        src->queue = item->next;
        src->BuffersPlayed--;
        src->BuffersInQueue--;
        if (item->buffer) {
            buffers[i] = item->buffer->id;
            AtomicSub(&item->buffer->ref, 1);
        } else {
            buffers[i] = 0;
        }
        std::free(item);
    }
    if (src->queue)
        src->queue->prev = nullptr;
    UnlockDevice(context);
    ALCcontext_DecRef(context);
}

// ---- ApplyOffset ---------------------------------------------------
ALboolean ApplyOffset(ALsource* source) {
    ALbuffer* buffer = FirstQueueBuffer(source);
    if (!buffer || (source->OffsetType != AL_SEC_OFFSET &&
                    source->OffsetType != AL_SAMPLE_OFFSET &&
                    source->OffsetType != AL_BYTE_OFFSET)) {
        source->Offset = -1.0;
        return 0;
    }
    ALint samples;
    if (source->OffsetType == AL_SEC_OFFSET) {
        samples = static_cast<ALint>(source->Offset *
                                     buffer->Frequency);
    } else if (source->OffsetType == AL_SAMPLE_OFFSET) {
        samples = static_cast<ALint>(source->Offset);
    } else if (buffer->OriginalType == 0x140C) { // IMA4
        ALint bytes = static_cast<ALint>(source->Offset);
        samples = static_cast<ALint>(
            static_cast<ALuint>(bytes) /
            static_cast<ALuint>(Ima4BlockAlign(buffer->FmtChannels))) *
            65;
    } else {
        ALint bytes = static_cast<ALint>(source->Offset);
        ALuint frame = ChannelsFromFmt(buffer->OriginalChannels) *
                       BytesFromUserFmt(buffer->OriginalType);
        samples = static_cast<ALint>(static_cast<ALuint>(bytes) /
                                     frame);
    }
    source->Offset = -1.0;
    if (samples == -1)
        return 0;
    ALuint played = 0;
    ALint total = 0;
    for (ALbufferlistitem* item = source->queue; item;
         item = item->next) {
        // Null buffer: SampleLen sisa register di original
        // (BELUM TERBUKTI); di sini 0.
        ALint len = item->buffer ? item->buffer->SampleLen : 0;
        if (len > samples - total) {
            if (samples < total)
                return 0;
            source->BuffersPlayed = played;
            source->position =
                static_cast<ALuint>(samples - total);
            source->position_fraction = 0;
            return 1;
        }
        played++;
        total += len;
    }
    return 0;
}

// ---- ReleaseALSources ----------------------------------------------
void ReleaseALSources(ALCcontext* context) {
    UIntMap* map = &context->SourceMap;
    for (ALint i = 0; i < map->size; i++) {
        ALsource* source =
            static_cast<ALsource*>(map->array[i].value);
        map->array[i].value = nullptr;
        // Original tanpa cek NULL (TERAMATI); pertahankan guard
        // hanya untuk entry kosong hasil Release berulang.
        if (!source)
            continue;
        DeinitSource(source);
        FreeThunkEntry(source->id);
        FreeSourceAligned(source);
    }
}

// ---- GetSourceOffsets ----------------------------------------------
void GetSourceOffsets(ALsource* source, ALenum name,
                      ALdouble* offsets, ALdouble updateLen) {
    ALbuffer* buffer = FirstQueueBuffer(source);
    bool active = buffer && (source->state == AL_PLAYING ||
                             source->state == AL_PAUSED);
    if (!active) {
        offsets[0] = 0.0;
        offsets[1] = 0.0;
        return;
    }
    if (updateLen > 0.015) // konstanta TERAMATI 0x733820
        updateLen = 0.015;
    ALuint pos = source->position;
    ALuint total = 0;
    ALuint idx = 0;
    for (ALbufferlistitem* item = source->queue; item;
         item = item->next, idx++) {
        if (!item->buffer)
            continue;
        if (idx < source->BuffersPlayed)
            pos += static_cast<ALuint>(item->buffer->SampleLen);
        total += static_cast<ALuint>(item->buffer->SampleLen);
    }
    ALuint pos2 = pos;
    if (source->state == AL_PLAYING)
        pos2 = pos + static_cast<ALuint>(updateLen *
                                         buffer->Frequency);
    if (source->Looping) {
        if (total != 0) {
            pos %= total;
            pos2 %= total;
        }
    } else {
        if (pos >= total)
            pos = 0;
        if (pos2 >= total)
            pos2 = 0;
    }
    switch (name) {
    case AL_SEC_OFFSET:
        offsets[0] = static_cast<ALdouble>(pos) / buffer->Frequency;
        offsets[1] = static_cast<ALdouble>(pos2) / buffer->Frequency;
        break;
    case AL_SAMPLE_OFFSET:
    case AL_SAMPLE_OFFSET_LATENCY_SOFT_1032:
        offsets[0] = pos;
        offsets[1] = pos2;
        break;
    case AL_BYTE_OFFSET:
    case AL_BYTE_OFFSET_LATENCY_SOFT:
        if (buffer->OriginalType == 0x140C) { // IMA4
            ALuint align = static_cast<ALuint>(
                Ima4BlockAlign(buffer->FmtChannels));
            offsets[0] = static_cast<ALdouble>(align * (pos / 65));
            // Quirk TERAMATI: +64 sebelum bagi saat PLAYING.
            ALuint p2 = source->state == AL_PLAYING ? pos2 + 64
                                                    : pos2;
            offsets[1] = static_cast<ALdouble>(align * (p2 / 65));
        } else {
            ALuint frame =
                ChannelsFromFmt(buffer->OriginalChannels) *
                BytesFromUserFmt(buffer->OriginalType);
            offsets[0] = static_cast<ALdouble>(frame * pos);
            offsets[1] = static_cast<ALdouble>(frame * pos2);
        }
        break;
    default:
        break; // tanpa tulis (TERAMATI jump table -> ret)
    }
}

} // extern "C"
} // namespace gtasa_lib_l33
