// L31_openal: implementasi 62 fungsi alEffect.c. Lihat header untuk
// label TERAMATI/INFERENSI/BELUM TERBUKTI dan alamat tiap fungsi.
#include "library/openal/L31AlEffect.h"

#include <cmath>
#include <csignal>
#include <cstdlib>
#include <cstring>
#include <strings.h>

// --- callee eksternal (alamat di libGTASA.so) ---
extern "C" {
l31::ALCcontext* GetContextRef();                       // 0x2ebe80
void ALCcontext_DecRef(l31::ALCcontext*);               // 0x2ecb98
l31::ALenum NewThunkEntry(l31::ALuint* id);             // 0x2ec114
// shortcut: aslinya ter-inline (spinlock ThunkLock + ThunkArray[id-1]=0);
 // panggil extern-nya, upgrade: inline persis bila chunk thunk digabung.
void FreeThunkEntry(l31::ALuint* id);                   // 0x2ec6f8
l31::ALenum InsertUIntMapEntry(l31::UIntMap*, l31::ALuint, void*); // 0x2ec45c
void* LookupUIntMapKey(l31::UIntMap*, l31::ALuint);     // 0x2ece94
void* RemoveUIntMapKey(l31::UIntMap*, l31::ALuint);     // 0x2ed044
void al_print(const char* level, const char* func, const char* fmt, ...); // 0x2f9044
extern uint8 TrapALError;                               // 0x8b45fd
extern uint8 DisabledEffects[5];                        // 0xd3de80
extern int32 LogLevel;                                  // 0x85d958
extern const l31::ReverbPreset reverblist[112];         // 0x721784
}

namespace {
using namespace l31;

constexpr ALenum kInvalidName = 0xa001;
constexpr ALenum kInvalidEnum = 0xa002;
constexpr ALenum kInvalidValue = 0xa003;
constexpr ALenum kOutOfMemory = 0xa005;
constexpr ALenum kEffectTypeParam = 0x8001;

// alSetError ter-inline di semua pemanggil (TERAMATI): trap opsional,
// lalu CAS LastError 0 -> code (error pertama menang).
void SetError(ALCcontext* context, ALenum code) {
    if (TrapALError)
        raise(5); // SIGTRAP
    ALenum expected = 0;
    __atomic_compare_exchange_n(&context->LastError, &expected, code, false,
                                __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST);
}

ALeffect* LookupEffect(ALCcontext* context, ALuint id) {
    return static_cast<ALeffect*>(
        LookupUIntMapKey(&context->Device->EffectMap, id));
}

struct Handlers {
    SetParamiFn seti;
    SetParamivFn setiv;
    SetParamfFn setf;
    SetParamfvFn setfv;
    GetParamiFn geti;
    GetParamivFn getiv;
    GetParamfFn getf;
    GetParamfvFn getfv;
};
void ApplyHandlers(ALeffect* e, const Handlers& h) {
    e->SetParami = h.seti;   e->SetParamiv = h.setiv;
    e->SetParamf = h.setf;   e->SetParamfv = h.setfv;
    e->GetParami = h.geti;   e->GetParamiv = h.getiv;
    e->GetParamf = h.getf;   e->GetParamfv = h.getfv;
}
const Handlers kNullHandlers{alEffect_null_SetParami, alEffect_null_SetParamiv,
    alEffect_null_SetParamf, alEffect_null_SetParamfv, alEffect_null_GetParami,
    alEffect_null_GetParamiv, alEffect_null_GetParamf, alEffect_null_GetParamfv};
const Handlers kEaxHandlers{eaxreverb_SetParami, eaxreverb_SetParamiv,
    eaxreverb_SetParamf, eaxreverb_SetParamfv, eaxreverb_GetParami,
    eaxreverb_GetParamiv, eaxreverb_GetParamf, eaxreverb_GetParamfv};
const Handlers kReverbHandlers{reverb_SetParami, reverb_SetParamiv,
    reverb_SetParamf, reverb_SetParamfv, reverb_GetParami,
    reverb_GetParamiv, reverb_GetParamf, reverb_GetParamfv};
const Handlers kEchoHandlers{echo_SetParami, echo_SetParamiv, echo_SetParamf,
    echo_SetParamfv, echo_GetParami, echo_GetParamiv, echo_GetParamf,
    echo_GetParamfv};
const Handlers kModHandlers{mod_SetParami, mod_SetParamiv, mod_SetParamf,
    mod_SetParamfv, mod_GetParami, mod_GetParamiv, mod_GetParamf,
    mod_GetParamfv};
const Handlers kDedHandlers{ded_SetParami, ded_SetParamiv, ded_SetParamf,
    ded_SetParamfv, ded_GetParami, ded_GetParamiv, ded_GetParamf,
    ded_GetParamfv};

// Default bersama reverb/EAX (konstanta .rodata 0x733950.. TERAMATI).
void SetReverbDefaults(ALeffect* e) {
    e->Reverb.Density = 1.0f;
    e->Reverb.Diffusion = 1.0f;
    e->Reverb.Gain = 0.32f;
    e->Reverb.GainHF = 0.89f;
    e->Reverb.DecayTime = 1.49f;
    e->Reverb.DecayHFRatio = 0.83f;
    e->Reverb.ReflectionsGain = 0.05f;
    e->Reverb.ReflectionsDelay = 0.007f;
    e->Reverb.LateReverbGain = 1.26f;
    e->Reverb.LateReverbDelay = 0.011f;
    e->Reverb.AirAbsorptionGainHF = 0.994f;
    e->Reverb.RoomRolloffFactor = 0.0f;
    e->Reverb.DecayHFLimit = 1;
}
void SetEaxDefaults(ALeffect* e, bool clearRolloff) {
    SetReverbDefaults(e);
    if (!clearRolloff) {
        // Quirk TERAMATI alEffecti: RoomRolloffFactor tidak ditulis di
        // jalur EAX (nilai lama bertahan); LoadReverbPreset menulis 0.
        // SetReverbDefaults menulisnya, jadi pulihkan di pemanggil.
    }
    e->Reverb.GainLF = 1.0f;
    e->Reverb.DecayLFRatio = 1.0f;
    e->Reverb.ReflectionsPan[0] = e->Reverb.ReflectionsPan[1] =
        e->Reverb.ReflectionsPan[2] = 0.0f;
    e->Reverb.LateReverbPan[0] = e->Reverb.LateReverbPan[1] =
        e->Reverb.LateReverbPan[2] = 0.0f;
    e->Reverb.EchoTime = 0.25f;
    e->Reverb.EchoDepth = 0.0f;
    e->Reverb.ModulationTime = 0.25f;
    e->Reverb.ModulationDepth = 0.0f;
    e->Reverb.HFReference = 5000.0f;
    e->Reverb.LFReference = 250.0f;
}

// Tabel param float: {param, offset di ALeffect, min, max}.
// Cek range asli `v < min || v > max` -> NaN lolos dan tersimpan.
struct FloatField {
    ALenum param;
    uint32 offset;
    ALfloat lo, hi;
};
float* FieldPtr(ALeffect* e, uint32 offset) {
    return reinterpret_cast<float*>(reinterpret_cast<char*>(e) + offset);
}
const FloatField* FindField(const FloatField* t, size_t n, ALenum param) {
    for (size_t i = 0; i < n; ++i)
        if (t[i].param == param)
            return &t[i];
    return nullptr;
}
void SetFloatFields(ALeffect* e, ALCcontext* ctx, ALenum param, ALfloat v,
                    const FloatField* t, size_t n) {
    const FloatField* f = FindField(t, n, param);
    if (!f) {
        SetError(ctx, kInvalidEnum);
        return;
    }
    // !(v >= lo) also rejects NaN: original fcmp+b.lt takes the
    // error branch for unordered (TERAMATI reverb_SetParamf).
    if (!(v >= f->lo) || v > f->hi) {
        SetError(ctx, kInvalidValue);
        return;
    }
    *FieldPtr(e, f->offset) = v;
}
void GetFloatFields(ALeffect* e, ALCcontext* ctx, ALenum param, ALfloat* out,
                    const FloatField* t, size_t n) {
    const FloatField* f = FindField(t, n, param);
    if (!f) {
        SetError(ctx, kInvalidEnum);
        return;
    }
    *out = *FieldPtr(e, f->offset);
}

const FloatField kEaxFields[] = {
    {1, 0x04, 0.0f, 1.0f},   {2, 0x08, 0.0f, 1.0f},
    {3, 0x0c, 0.0f, 1.0f},   {4, 0x10, 0.0f, 1.0f},
    {5, 0x38, 0.0f, 1.0f},   {6, 0x14, 0.1f, 20.0f},
    {7, 0x18, 0.1f, 2.0f},   {8, 0x3c, 0.1f, 2.0f},
    {9, 0x1c, 0.0f, 3.16f},  {10, 0x20, 0.0f, 0.3f},
    {12, 0x24, 0.0f, 10.0f}, {13, 0x28, 0.0f, 0.1f},
    {15, 0x58, 0.075f, 0.25f}, {16, 0x5c, 0.0f, 1.0f},
    {17, 0x60, 0.04f, 4.0f}, {18, 0x64, 0.0f, 1.0f},
    {19, 0x2c, 0.892f, 1.0f}, {20, 0x68, 1000.0f, 20000.0f},
    {21, 0x6c, 20.0f, 1000.0f}, {22, 0x30, 0.0f, 10.0f},
};
const FloatField kReverbFields[] = {
    {1, 0x04, 0.0f, 1.0f},  {2, 0x08, 0.0f, 1.0f},
    {3, 0x0c, 0.0f, 1.0f},  {4, 0x10, 0.0f, 1.0f},
    {5, 0x14, 0.1f, 20.0f}, {6, 0x18, 0.1f, 2.0f},
    {7, 0x1c, 0.0f, 3.16f}, {8, 0x20, 0.0f, 0.3f},
    {9, 0x24, 0.0f, 10.0f}, {10, 0x28, 0.0f, 0.1f},
    {11, 0x2c, 0.892f, 1.0f}, {12, 0x30, 0.0f, 10.0f},
};
const FloatField kEchoFields[] = {
    {1, 0x70, 0.0f, 0.207f}, {2, 0x74, 0.0f, 0.404f},
    {3, 0x78, 0.0f, 0.99f},  {4, 0x7c, 0.0f, 1.0f},
    {5, 0x80, -1.0f, 1.0f},
};

void SetDecayHFLimit(ALeffect* e, ALCcontext* ctx, ALenum param,
                     ALenum want, ALint value) {
    if (param != want) {
        SetError(ctx, kInvalidEnum);
        return;
    }
    if (static_cast<ALuint>(value) > 1) {
        SetError(ctx, kInvalidValue);
        return;
    }
    e->Reverb.DecayHFLimit = static_cast<ALboolean>(value);
}
void GetDecayHFLimit(ALeffect* e, ALCcontext* ctx, ALenum param,
                     ALenum want, ALint* out) {
    if (param != want) {
        SetError(ctx, kInvalidEnum);
        return;
    }
    *out = e->Reverb.DecayHFLimit;
}
void InvalidEnum(ALCcontext* ctx) { SetError(ctx, kInvalidEnum); }

// Pan EAX (param 11/14): tolak komponen inf (NaN lolos), salin di
// bawah Lock device.
bool PanHasInf(const ALfloat* v) {
    return std::fabs(v[0]) == INFINITY || std::fabs(v[1]) == INFINITY ||
           std::fabs(v[2]) == INFINITY;
}
} // namespace

extern "C" {

ALenum InitEffect(ALeffect* effect) {
    ApplyHandlers(effect, kNullHandlers);
    effect->type = 0;
    return 0;
}

void alGenEffects(ALsizei n, ALuint* effects) {
    ALCcontext* context = GetContextRef();
    if (!context)
        return;
    if (n < 0) {
        SetError(context, kInvalidValue);
        ALCcontext_DecRef(context);
        return;
    }
    for (ALsizei i = 0; i < n; ++i) {
        ALeffect* effect =
            static_cast<ALeffect*>(std::calloc(1, sizeof(ALeffect)));
        if (!effect) {
            SetError(context, kOutOfMemory);
            if (i >= 1)
                alDeleteEffects(i, effects);
            break;
        }
        InitEffect(effect); // ter-inline di asli; type=0 dari calloc
        ALenum err = NewThunkEntry(&effect->id);
        if (!err)
            err = InsertUIntMapEntry(&context->Device->EffectMap,
                                     effect->id, effect);
        if (err) {
            FreeThunkEntry(&effect->id);
            std::free(effect);
            SetError(context, err);
            if (i >= 1)
                alDeleteEffects(i, effects);
            break;
        }
        effects[i] = effect->id;
    }
    ALCcontext_DecRef(context);
}

void alDeleteEffects(ALsizei n, const ALuint* effects) {
    ALCcontext* context = GetContextRef();
    if (!context)
        return;
    if (n < 0) {
        SetError(context, kInvalidValue);
        ALCcontext_DecRef(context);
        return;
    }
    // Pass 1: validasi semua (id 0 dilewati); gagal = tidak ada yang
    // dihapus.
    for (ALsizei i = 0; i < n; ++i) {
        if (effects[i] && !LookupEffect(context, effects[i])) {
            SetError(context, kInvalidName);
            ALCcontext_DecRef(context);
            return;
        }
    }
    for (ALsizei i = 0; i < n; ++i) {
        ALeffect* effect = static_cast<ALeffect*>(RemoveUIntMapKey(
            &context->Device->EffectMap, effects[i]));
        if (!effect)
            continue; // id 0 / duplikat
        FreeThunkEntry(&effect->id);
        std::free(effect);
    }
    ALCcontext_DecRef(context);
}

ALboolean alIsEffect(ALuint effect) {
    ALCcontext* context = GetContextRef();
    if (!context)
        return 0;
    // Quirk TERAMATI: id 0 -> AL_TRUE.
    ALboolean ret = (!effect || LookupEffect(context, effect)) ? 1 : 0;
    ALCcontext_DecRef(context);
    return ret;
}

void alEffecti(ALuint id, ALenum param, ALint value) {
    ALCcontext* context = GetContextRef();
    if (!context)
        return;
    ALeffect* effect = LookupEffect(context, id);
    if (!effect) {
        SetError(context, kInvalidName);
        ALCcontext_DecRef(context);
        return;
    }
    if (param != kEffectTypeParam) {
        effect->SetParami(effect, context, param, value);
        ALCcontext_DecRef(context);
        return;
    }
    // Tipe yang dikenal + tidak disabled; selain itu AL_INVALID_VALUE
    // dan effect tidak berubah.
    const Handlers* handlers = nullptr;
    switch (value) {
    case 0: // AL_EFFECT_NULL
        handlers = &kNullHandlers;
        break;
    case 1: // AL_EFFECT_REVERB
        if (!DisabledEffects[1]) {
            SetReverbDefaults(effect);
            handlers = &kReverbHandlers;
        }
        break;
    case 4: // AL_EFFECT_ECHO
        if (!DisabledEffects[2]) {
            effect->Echo.Delay = 0.1f;
            effect->Echo.LRDelay = 0.1f;
            effect->Echo.Damping = 0.5f;
            effect->Echo.Feedback = 0.5f;
            effect->Echo.Spread = -1.0f;
            handlers = &kEchoHandlers;
        }
        break;
    case 9: // AL_EFFECT_RING_MODULATOR
        if (!DisabledEffects[3]) {
            effect->Modulator.Frequency = 440.0f;
            effect->Modulator.HighPassCutoff = 800.0f;
            effect->Modulator.Waveform = 0;
            handlers = &kModHandlers;
        }
        break;
    case 0x8000: // AL_EFFECT_EAXREVERB
        if (!DisabledEffects[0]) {
            ALfloat rolloff = effect->Reverb.RoomRolloffFactor;
            SetEaxDefaults(effect, false);
            effect->Reverb.RoomRolloffFactor = rolloff; // quirk, lihat atas
            handlers = &kEaxHandlers;
        }
        break;
    case 0x9000: // AL_EFFECT_DEDICATED_DIALOGUE
    case 0x9001: // AL_EFFECT_DEDICATED_LOW_FREQUENCY_EFFECT
        if (!DisabledEffects[4]) {
            effect->Dedicated.Gain = 1.0f;
            handlers = &kDedHandlers;
        }
        break;
    default:
        break;
    }
    if (!handlers) {
        SetError(context, kInvalidValue);
        ALCcontext_DecRef(context);
        return;
    }
    ApplyHandlers(effect, *handlers);
    effect->type = value;
    ALCcontext_DecRef(context);
}

void alEffectiv(ALuint id, ALenum param, const ALint* values) {
    if (param == kEffectTypeParam) {
        alEffecti(id, kEffectTypeParam, values[0]); // tanpa cek konteks dulu
        return;
    }
    ALCcontext* context = GetContextRef();
    if (!context)
        return;
    ALeffect* effect = LookupEffect(context, id);
    if (!effect)
        SetError(context, kInvalidName);
    else
        effect->SetParamiv(effect, context, param, values);
    ALCcontext_DecRef(context);
}

void alEffectf(ALuint id, ALenum param, ALfloat value) {
    ALCcontext* context = GetContextRef();
    if (!context)
        return;
    ALeffect* effect = LookupEffect(context, id);
    if (!effect)
        SetError(context, kInvalidName);
    else
        effect->SetParamf(effect, context, param, value);
    ALCcontext_DecRef(context);
}

void alEffectfv(ALuint id, ALenum param, const ALfloat* values) {
    ALCcontext* context = GetContextRef();
    if (!context)
        return;
    ALeffect* effect = LookupEffect(context, id);
    if (!effect)
        SetError(context, kInvalidName);
    else
        effect->SetParamfv(effect, context, param, values);
    ALCcontext_DecRef(context);
}

void alGetEffecti(ALuint id, ALenum param, ALint* value) {
    ALCcontext* context = GetContextRef();
    if (!context)
        return;
    ALeffect* effect = LookupEffect(context, id);
    if (!effect)
        SetError(context, kInvalidName);
    else if (param == kEffectTypeParam)
        *value = effect->type;
    else
        effect->GetParami(effect, context, param, value);
    ALCcontext_DecRef(context);
}

void alGetEffectiv(ALuint id, ALenum param, ALint* values) {
    ALCcontext* context = GetContextRef();
    if (!context)
        return;
    ALeffect* effect = LookupEffect(context, id);
    if (!effect)
        SetError(context, kInvalidName);
    else if (param == kEffectTypeParam)
        values[0] = effect->type;
    else
        effect->GetParamiv(effect, context, param, values);
    ALCcontext_DecRef(context);
}

void alGetEffectf(ALuint id, ALenum param, ALfloat* value) {
    ALCcontext* context = GetContextRef();
    if (!context)
        return;
    ALeffect* effect = LookupEffect(context, id);
    if (!effect)
        SetError(context, kInvalidName);
    else
        effect->GetParamf(effect, context, param, value);
    ALCcontext_DecRef(context);
}

void alGetEffectfv(ALuint id, ALenum param, ALfloat* values) {
    ALCcontext* context = GetContextRef();
    if (!context)
        return;
    ALeffect* effect = LookupEffect(context, id);
    if (!effect)
        SetError(context, kInvalidName);
    else
        effect->GetParamfv(effect, context, param, values);
    ALCcontext_DecRef(context);
}

void ReleaseALEffects(ALCdevice* device) {
    // size dibaca ulang tiap iterasi (TERAMATI).
    for (ALsizei i = 0; i < device->EffectMap.size; ++i) {
        ALeffect* effect =
            static_cast<ALeffect*>(device->EffectMap.array[i].value);
        device->EffectMap.array[i].value = nullptr;
        FreeThunkEntry(&effect->id);
        std::free(effect);
    }
}

void LoadReverbPreset(const char* name, ALeffect* effect) {
    if (strcasecmp(name, "NONE") == 0) {
        InitEffect(effect);
        if (LogLevel >= 3)
            al_print("(II)", "LoadReverbPreset", "Loading reverb '%s'\n",
                     "NONE");
        return;
    }
    if (!DisabledEffects[0]) {
        SetEaxDefaults(effect, true);
        ApplyHandlers(effect, kEaxHandlers);
        effect->type = 0x8000;
    } else if (!DisabledEffects[1]) {
        SetReverbDefaults(effect);
        ApplyHandlers(effect, kReverbHandlers);
        effect->type = 1;
    } else {
        // Quirk TERAMATI: handler null + type 0, tapi field preset
        // tetap disalin di bawah bila nama ketemu.
        ApplyHandlers(effect, kNullHandlers);
        effect->type = 0;
    }
    for (int i = 0; i < 112; ++i) {
        if (strcasecmp(name, reverblist[i].name) != 0)
            continue;
        if (LogLevel >= 3)
            al_print("(II)", "LoadReverbPreset", "Loading reverb '%s'\n",
                     reverblist[i].name);
        const ALfloat* p = reverblist[i].fields; // preset +0x20..
        effect->Reverb.Density = p[0];
        effect->Reverb.Diffusion = p[1];
        effect->Reverb.Gain = p[2];
        effect->Reverb.GainHF = p[3];
        effect->Reverb.GainLF = p[4];
        effect->Reverb.DecayTime = p[5];
        effect->Reverb.DecayHFRatio = p[6];
        effect->Reverb.DecayLFRatio = p[7];
        effect->Reverb.ReflectionsGain = p[8];
        effect->Reverb.ReflectionsDelay = p[9];
        effect->Reverb.ReflectionsPan[0] = p[10];
        effect->Reverb.ReflectionsPan[1] = p[11];
        effect->Reverb.ReflectionsPan[2] = p[12];
        effect->Reverb.LateReverbGain = p[13];
        effect->Reverb.LateReverbDelay = p[14];
        effect->Reverb.LateReverbPan[0] = p[15];
        effect->Reverb.LateReverbPan[1] = p[16];
        effect->Reverb.LateReverbPan[2] = p[17];
        effect->Reverb.EchoTime = p[18];
        effect->Reverb.EchoDepth = p[19];
        effect->Reverb.ModulationTime = p[20];
        effect->Reverb.ModulationDepth = p[21];
        effect->Reverb.AirAbsorptionGainHF = p[22];
        effect->Reverb.HFReference = p[23];
        effect->Reverb.LFReference = p[24];
        effect->Reverb.RoomRolloffFactor = p[25];
        ALuint limitBits;
        std::memcpy(&limitBits, &p[26], sizeof(limitBits));
        effect->Reverb.DecayHFLimit =
            static_cast<ALboolean>(limitBits & 0xff); // strb dari word
        return;
    }
    if (LogLevel >= 2)
        al_print("(WW)", "LoadReverbPreset",
                 "Reverb preset '%s' not found\n", name);
}

// --- EAX reverb ---
void eaxreverb_SetParami(ALeffect* e, ALCcontext* c, ALenum p, ALint v) {
    SetDecayHFLimit(e, c, p, 23, v);
}
void eaxreverb_SetParamiv(ALeffect* e, ALCcontext* c, ALenum p,
                          const ALint* v) {
    // Asli membaca v[0] hanya bila param cocok.
    if (p != 23)
        InvalidEnum(c);
    else
        SetDecayHFLimit(e, c, p, 23, v[0]);
}
void eaxreverb_SetParamf(ALeffect* e, ALCcontext* c, ALenum p, ALfloat v) {
    SetFloatFields(e, c, p, v, kEaxFields,
                   sizeof(kEaxFields) / sizeof(kEaxFields[0]));
}
void eaxreverb_SetParamfv(ALeffect* e, ALCcontext* c, ALenum p,
                          const ALfloat* v) {
    if (p != 11 && p != 14) {
        eaxreverb_SetParamf(e, c, p, v[0]);
        return;
    }
    if (PanHasInf(v)) {
        SetError(c, kInvalidValue);
        return;
    }
    ALfloat* pan = (p == 11) ? e->Reverb.ReflectionsPan
                             : e->Reverb.LateReverbPan;
    c->Device->Funcs->Lock(c->Device);
    pan[0] = v[0];
    pan[1] = v[1];
    pan[2] = v[2];
    c->Device->Funcs->Unlock(c->Device);
}
void eaxreverb_GetParami(ALeffect* e, ALCcontext* c, ALenum p, ALint* out) {
    GetDecayHFLimit(e, c, p, 23, out);
}
void eaxreverb_GetParamiv(ALeffect* e, ALCcontext* c, ALenum p, ALint* out) {
    GetDecayHFLimit(e, c, p, 23, out);
}
void eaxreverb_GetParamf(ALeffect* e, ALCcontext* c, ALenum p, ALfloat* out) {
    GetFloatFields(e, c, p, out, kEaxFields,
                   sizeof(kEaxFields) / sizeof(kEaxFields[0]));
}
void eaxreverb_GetParamfv(ALeffect* e, ALCcontext* c, ALenum p, ALfloat* out) {
    if (p != 11 && p != 14) {
        eaxreverb_GetParamf(e, c, p, out);
        return;
    }
    const ALfloat* pan = (p == 11) ? e->Reverb.ReflectionsPan
                                   : e->Reverb.LateReverbPan;
    c->Device->Funcs->Lock(c->Device);
    out[0] = pan[0];
    out[1] = pan[1];
    out[2] = pan[2];
    c->Device->Funcs->Unlock(c->Device);
}

// --- Reverb ---
void reverb_SetParami(ALeffect* e, ALCcontext* c, ALenum p, ALint v) {
    SetDecayHFLimit(e, c, p, 13, v);
}
void reverb_SetParamiv(ALeffect* e, ALCcontext* c, ALenum p, const ALint* v) {
    if (p != 13)
        InvalidEnum(c);
    else
        SetDecayHFLimit(e, c, p, 13, v[0]);
}
void reverb_SetParamf(ALeffect* e, ALCcontext* c, ALenum p, ALfloat v) {
    SetFloatFields(e, c, p, v, kReverbFields,
                   sizeof(kReverbFields) / sizeof(kReverbFields[0]));
}
void reverb_SetParamfv(ALeffect* e, ALCcontext* c, ALenum p,
                       const ALfloat* v) {
    reverb_SetParamf(e, c, p, v[0]); // tail-jump asli
}
void reverb_GetParami(ALeffect* e, ALCcontext* c, ALenum p, ALint* out) {
    GetDecayHFLimit(e, c, p, 13, out);
}
void reverb_GetParamiv(ALeffect* e, ALCcontext* c, ALenum p, ALint* out) {
    GetDecayHFLimit(e, c, p, 13, out);
}
void reverb_GetParamf(ALeffect* e, ALCcontext* c, ALenum p, ALfloat* out) {
    GetFloatFields(e, c, p, out, kReverbFields,
                   sizeof(kReverbFields) / sizeof(kReverbFields[0]));
}
void reverb_GetParamfv(ALeffect* e, ALCcontext* c, ALenum p, ALfloat* out) {
    GetFloatFields(e, c, p, out, kReverbFields,
                   sizeof(kReverbFields) / sizeof(kReverbFields[0]));
}

// --- Echo (tanpa param int) ---
void echo_SetParami(ALeffect*, ALCcontext* c, ALenum, ALint) { InvalidEnum(c); }
void echo_SetParamiv(ALeffect*, ALCcontext* c, ALenum, const ALint*) {
    InvalidEnum(c);
}
void echo_SetParamf(ALeffect* e, ALCcontext* c, ALenum p, ALfloat v) {
    SetFloatFields(e, c, p, v, kEchoFields,
                   sizeof(kEchoFields) / sizeof(kEchoFields[0]));
}
void echo_SetParamfv(ALeffect* e, ALCcontext* c, ALenum p, const ALfloat* v) {
    echo_SetParamf(e, c, p, v[0]);
}
void echo_GetParami(ALeffect*, ALCcontext* c, ALenum, ALint*) { InvalidEnum(c); }
void echo_GetParamiv(ALeffect*, ALCcontext* c, ALenum, ALint*) {
    InvalidEnum(c);
}
void echo_GetParamf(ALeffect* e, ALCcontext* c, ALenum p, ALfloat* out) {
    GetFloatFields(e, c, p, out, kEchoFields,
                   sizeof(kEchoFields) / sizeof(kEchoFields[0]));
}
void echo_GetParamfv(ALeffect* e, ALCcontext* c, ALenum p, ALfloat* out) {
    GetFloatFields(e, c, p, out, kEchoFields,
                   sizeof(kEchoFields) / sizeof(kEchoFields[0]));
}

// --- Ring modulator ---
void mod_SetParami(ALeffect* e, ALCcontext* c, ALenum p, ALint v) {
    if (p == 1 || p == 2) {
        mod_SetParamf(e, c, p, static_cast<ALfloat>(v));
        return;
    }
    if (p != 3) {
        InvalidEnum(c);
        return;
    }
    if (static_cast<ALuint>(v) > 2) {
        SetError(c, kInvalidValue);
        return;
    }
    e->Modulator.Waveform = v;
}
void mod_SetParamiv(ALeffect* e, ALCcontext* c, ALenum p, const ALint* v) {
    ALint value = v[0]; // dibaca sebelum cek param (TERAMATI)
    if (p == 1 || p == 2) {
        ALuint limit = (p == 1) ? 8000 : 24000;
        if (static_cast<ALuint>(value) > limit) {
            SetError(c, kInvalidValue);
            return;
        }
        if (p == 1)
            e->Modulator.Frequency = static_cast<ALfloat>(value);
        else
            e->Modulator.HighPassCutoff = static_cast<ALfloat>(value);
        return;
    }
    if (p != 3) {
        InvalidEnum(c);
        return;
    }
    if (static_cast<ALuint>(value) > 2) {
        SetError(c, kInvalidValue);
        return;
    }
    e->Modulator.Waveform = value;
}
void mod_SetParamf(ALeffect* e, ALCcontext* c, ALenum p, ALfloat v) {
    if (p == 1) {
        if (v < 0.0f || v > 8000.0f)
            SetError(c, kInvalidValue);
        else
            e->Modulator.Frequency = v;
    } else if (p == 2) {
        if (v < 0.0f || v > 24000.0f)
            SetError(c, kInvalidValue);
        else
            e->Modulator.HighPassCutoff = v;
    } else {
        InvalidEnum(c);
    }
}
void mod_SetParamfv(ALeffect* e, ALCcontext* c, ALenum p, const ALfloat* v) {
    mod_SetParamf(e, c, p, v[0]); // v[0] dibaca sebelum cek param
}
void mod_GetParami(ALeffect* e, ALCcontext* c, ALenum p, ALint* out) {
    if (p == 3)
        *out = e->Modulator.Waveform;
    else if (p == 1)
        *out = static_cast<ALint>(e->Modulator.Frequency);
    else if (p == 2)
        *out = static_cast<ALint>(e->Modulator.HighPassCutoff);
    else
        InvalidEnum(c);
}
void mod_GetParamiv(ALeffect* e, ALCcontext* c, ALenum p, ALint* out) {
    mod_GetParami(e, c, p, out);
}
void mod_GetParamf(ALeffect* e, ALCcontext* c, ALenum p, ALfloat* out) {
    if (p == 1)
        *out = e->Modulator.Frequency;
    else if (p == 2)
        *out = e->Modulator.HighPassCutoff;
    else
        InvalidEnum(c);
}
void mod_GetParamfv(ALeffect* e, ALCcontext* c, ALenum p, ALfloat* out) {
    mod_GetParamf(e, c, p, out);
}

// --- Dedicated (gain saja; tanpa param int) ---
void ded_SetParami(ALeffect*, ALCcontext* c, ALenum, ALint) { InvalidEnum(c); }
void ded_SetParamiv(ALeffect*, ALCcontext* c, ALenum, const ALint*) {
    InvalidEnum(c);
}
void ded_SetParamf(ALeffect* e, ALCcontext* c, ALenum p, ALfloat v) {
    if (p != 1) {
        InvalidEnum(c);
        return;
    }
    if (v < 0.0f || std::fabs(v) == INFINITY) {
        SetError(c, kInvalidValue);
        return;
    }
    e->Dedicated.Gain = v;
}
void ded_SetParamfv(ALeffect* e, ALCcontext* c, ALenum p, const ALfloat* v) {
    if (p != 1) { // v[0] hanya dibaca bila param cocok (TERAMATI)
        InvalidEnum(c);
        return;
    }
    ded_SetParamf(e, c, p, v[0]);
}
void ded_GetParami(ALeffect*, ALCcontext* c, ALenum, ALint*) { InvalidEnum(c); }
void ded_GetParamiv(ALeffect*, ALCcontext* c, ALenum, ALint*) {
    InvalidEnum(c);
}
void ded_GetParamf(ALeffect* e, ALCcontext* c, ALenum p, ALfloat* out) {
    if (p != 1)
        InvalidEnum(c);
    else
        *out = e->Dedicated.Gain;
}
void ded_GetParamfv(ALeffect* e, ALCcontext* c, ALenum p, ALfloat* out) {
    ded_GetParamf(e, c, p, out);
}

// --- Null effect: semua param AL_INVALID_ENUM ---
void alEffect_null_SetParami(ALeffect*, ALCcontext* c, ALenum, ALint) {
    InvalidEnum(c);
}
void alEffect_null_SetParamiv(ALeffect*, ALCcontext* c, ALenum, const ALint*) {
    InvalidEnum(c);
}
void alEffect_null_SetParamf(ALeffect*, ALCcontext* c, ALenum, ALfloat) {
    InvalidEnum(c);
}
void alEffect_null_SetParamfv(ALeffect*, ALCcontext* c, ALenum,
                              const ALfloat*) {
    InvalidEnum(c);
}
void alEffect_null_GetParami(ALeffect*, ALCcontext* c, ALenum, ALint*) {
    InvalidEnum(c);
}
void alEffect_null_GetParamiv(ALeffect*, ALCcontext* c, ALenum, ALint*) {
    InvalidEnum(c);
}
void alEffect_null_GetParamf(ALeffect*, ALCcontext* c, ALenum, ALfloat*) {
    InvalidEnum(c);
}
void alEffect_null_GetParamfv(ALeffect*, ALCcontext* c, ALenum, ALfloat*) {
    InvalidEnum(c);
}

} // extern "C"
