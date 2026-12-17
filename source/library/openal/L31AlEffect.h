#pragma once
// L31_openal: OpenAL Soft alEffect.c (62 fungsi), chunk library/CRT.
// Sumber kebenaran: disassembly + DWARF libGTASA.so arm64
// SHA-256 ab39a4ce9f3e83ef8a54e7772b42fd86772ab720e30eb4f50ce38fb79a073355
// (AndNSight/C:/Projects/OSWrapper/OAL/Soft/alEffect.c).
// Status: reversed (bukan verified; belum tes perangkat).
//
// TERAMATI: layout ALeffect (0xe0) / ALCcontext (0xb8) / ALCdevice
//   EffectMap@0x90, Funcs@0x161f8 / UIntMap (0x28) dari DWARF;
//   validasi param + error code (0xa001/0xa002/0xa003/0xa005) dari
//   disassembly; param float EAX 1..22 (11/14 pan), int 23;
//   reverb 1..12 + int 13; echo 1..5; modulator 1..3; dedicated 1.
// INFERENSI: nama param (Density, DecayTime, ...) dari urutan field
//   DWARF + upstream OpenAL Soft sebagai referensi logika saja;
//   DisabledEffects[0..4] = {EAXReverb, Reverb, Echo, Modulator,
//   Dedicated}; Funcs+0x58/+0x60 = Lock/Unlock device.
// BELUM TERBUKTI: perilaku di perangkat; isi tabel reverblist
//   (112 entri @0x721784, hanya nama pertama/terakhir dibaca).

#include <cstddef>
#include <cstdint>

#include "core/Types.h"

namespace l31 {

using ALenum = int32;
using ALint = int32;
using ALuint = uint32;
using ALfloat = float;
using ALboolean = uint8;
using ALsizei = int32;

struct ALeffect;
struct ALCcontext;
struct ALCdevice;

using SetParamiFn = void (*)(ALeffect*, ALCcontext*, ALenum, ALint);
using SetParamivFn = void (*)(ALeffect*, ALCcontext*, ALenum, const ALint*);
using SetParamfFn = void (*)(ALeffect*, ALCcontext*, ALenum, ALfloat);
using SetParamfvFn = void (*)(ALeffect*, ALCcontext*, ALenum, const ALfloat*);
using GetParamiFn = void (*)(ALeffect*, ALCcontext*, ALenum, ALint*);
using GetParamivFn = void (*)(ALeffect*, ALCcontext*, ALenum, ALint*);
using GetParamfFn = void (*)(ALeffect*, ALCcontext*, ALenum, ALfloat*);
using GetParamfvFn = void (*)(ALeffect*, ALCcontext*, ALenum, ALfloat*);

// DWARF alEffect.h:24, byte_size 0xe0. Member berurutan (bukan union).
struct ALeffect {
    ALenum type; // 0x00
    struct {     // Reverb @0x04, size 0x6c
        ALfloat Density;            // +0x00
        ALfloat Diffusion;          // +0x04
        ALfloat Gain;               // +0x08
        ALfloat GainHF;             // +0x0c
        ALfloat DecayTime;          // +0x10
        ALfloat DecayHFRatio;       // +0x14
        ALfloat ReflectionsGain;    // +0x18
        ALfloat ReflectionsDelay;   // +0x1c
        ALfloat LateReverbGain;     // +0x20
        ALfloat LateReverbDelay;    // +0x24
        ALfloat AirAbsorptionGainHF;// +0x28
        ALfloat RoomRolloffFactor;  // +0x2c
        ALboolean DecayHFLimit;     // +0x30
        uint8 pad34[3];
        ALfloat GainLF;             // +0x34
        ALfloat DecayLFRatio;       // +0x38
        ALfloat ReflectionsPan[3];  // +0x3c
        ALfloat LateReverbPan[3];   // +0x48
        ALfloat EchoTime;           // +0x54
        ALfloat EchoDepth;          // +0x58
        ALfloat ModulationTime;     // +0x5c
        ALfloat ModulationDepth;    // +0x60
        ALfloat HFReference;        // +0x64
        ALfloat LFReference;        // +0x68
    } Reverb;
    struct { // Echo @0x70, size 0x14
        ALfloat Delay, LRDelay, Damping, Feedback, Spread;
    } Echo;
    struct { // Modulator @0x84, size 0x0c
        ALfloat Frequency, HighPassCutoff;
        ALint Waveform;
    } Modulator;
    struct { // Dedicated @0x90, size 0x04
        ALfloat Gain;
    } Dedicated;
    uint8 pad94[4];               // 0x94
    SetParamiFn SetParami;        // 0x98
    SetParamivFn SetParamiv;      // 0xa0
    SetParamfFn SetParamf;        // 0xa8
    SetParamfvFn SetParamfv;      // 0xb0
    GetParamiFn GetParami;        // 0xb8
    GetParamivFn GetParamiv;      // 0xc0
    GetParamfFn GetParamf;        // 0xc8
    GetParamfvFn GetParamfv;      // 0xd0
    ALuint id;                    // 0xd8
    uint8 padDC[4];
};
VALIDATE_SIZE(ALeffect, 0xe0);
VALIDATE_OFFSET(ALeffect, Reverb, 0x04);
VALIDATE_OFFSET(ALeffect, Echo, 0x70);
VALIDATE_OFFSET(ALeffect, Modulator, 0x84);
VALIDATE_OFFSET(ALeffect, Dedicated, 0x90);
VALIDATE_OFFSET(ALeffect, SetParami, 0x98);
VALIDATE_OFFSET(ALeffect, GetParamfv, 0xd0);
VALIDATE_OFFSET(ALeffect, id, 0xd8);

// DWARF UIntMap byte_size 0x28; entry 0x10 {key, value}.
struct UIntMapEntry {
    ALuint key;
    uint8 pad4[4];
    void* value;
};
struct UIntMap {
    UIntMapEntry* array; // 0x00
    ALsizei size;        // 0x08
    ALsizei maxsize;     // 0x0c
    ALsizei limit;       // 0x10
    uint8 lock[0x14];    // 0x14 RWLock
};
VALIDATE_SIZE(UIntMap, 0x28);
VALIDATE_OFFSET(UIntMap, size, 0x08);

// DWARF ALCcontext_struct byte_size 0xb8; hanya field yang disentuh.
struct ALCcontext {
    uint8 pad00[0x60];
    ALenum LastError; // 0x60
    uint8 pad64[0x3c];
    ALCdevice* Device; // 0xa0
    uint8 padA8[0x10];
};
VALIDATE_SIZE(ALCcontext, 0xb8);
VALIDATE_OFFSET(ALCcontext, LastError, 0x60);
VALIDATE_OFFSET(ALCcontext, Device, 0xa0);

// Backend Funcs: hanya Lock (+0x58) / Unlock (+0x60) yang dipakai
// handler pan EAX (TERAMATI offset; INFERENSI nama).
struct BackendFuncs {
    uint8 pad00[0x58];
    void (*Lock)(ALCdevice*);
    void (*Unlock)(ALCdevice*);
};

// DWARF ALCdevice_struct byte_size 0x16220; hanya field yang disentuh.
struct ALCdevice {
    uint8 pad00[0x90];
    UIntMap EffectMap; // 0x90
    uint8 padB8[0x161f8 - 0xb8];
    const BackendFuncs* Funcs; // 0x161f8
    uint8 pad16200[0x20];
};
VALIDATE_SIZE(ALCdevice, 0x16220);
VALIDATE_OFFSET(ALCdevice, EffectMap, 0x90);
VALIDATE_OFFSET(ALCdevice, Funcs, 0x161f8);

// Tabel preset reverblist @0x721784: entri 0x8c, nama char[0x20]
// lalu field float @+0x20..+0x88 (TERAMATI dari LoadReverbPreset).
struct ReverbPreset {
    char name[0x20];
    ALfloat fields[0x1b]; // +0x20..+0x88
};
VALIDATE_SIZE(ReverbPreset, 0x8c);

} // namespace l31

// --- 62 fungsi chunk (nama C persis mangled) ---
extern "C" {
// alEffect.c inti
void alGenEffects(l31::ALsizei n, l31::ALuint* effects);              // 0x305318
l31::ALenum InitEffect(l31::ALeffect* effect);                        // 0x305678
void alDeleteEffects(l31::ALsizei n, const l31::ALuint* effects);     // 0x3056e4
l31::ALboolean alIsEffect(l31::ALuint effect);                        // 0x305958
void alEffecti(l31::ALuint effect, l31::ALenum param, l31::ALint value); // 0x3059b8
void alEffectiv(l31::ALuint effect, l31::ALenum param, const l31::ALint* values); // 0x305eac
void alEffectf(l31::ALuint effect, l31::ALenum param, l31::ALfloat value); // 0x305f84
void alEffectfv(l31::ALuint effect, l31::ALenum param, const l31::ALfloat* values); // 0x306040
void alGetEffecti(l31::ALuint effect, l31::ALenum param, l31::ALint* value); // 0x3060f0
void alGetEffectiv(l31::ALuint effect, l31::ALenum param, l31::ALint* values); // 0x3061b8
void alGetEffectf(l31::ALuint effect, l31::ALenum param, l31::ALfloat* value); // 0x3062d4
void alGetEffectfv(l31::ALuint effect, l31::ALenum param, l31::ALfloat* values); // 0x306384
void ReleaseALEffects(l31::ALCdevice* device);                        // 0x306434
void LoadReverbPreset(const char* name, l31::ALeffect* effect);       // 0x3065cc
// handler per tipe: (effect, context, param, value[s])
void eaxreverb_SetParami(l31::ALeffect*, l31::ALCcontext*, l31::ALenum, l31::ALint); // 0x316c0c
void eaxreverb_SetParamiv(l31::ALeffect*, l31::ALCcontext*, l31::ALenum, const l31::ALint*); // 0x316cac
void eaxreverb_SetParamf(l31::ALeffect*, l31::ALCcontext*, l31::ALenum, l31::ALfloat); // 0x316d50
void eaxreverb_SetParamfv(l31::ALeffect*, l31::ALCcontext*, l31::ALenum, const l31::ALfloat*); // 0x317454
void eaxreverb_GetParami(l31::ALeffect*, l31::ALCcontext*, l31::ALenum, l31::ALint*); // 0x317608
void eaxreverb_GetParamiv(l31::ALeffect*, l31::ALCcontext*, l31::ALenum, l31::ALint*); // 0x317670
void eaxreverb_GetParamf(l31::ALeffect*, l31::ALCcontext*, l31::ALenum, l31::ALfloat*); // 0x3176d8
void eaxreverb_GetParamfv(l31::ALeffect*, l31::ALCcontext*, l31::ALenum, l31::ALfloat*); // 0x31783c
void reverb_SetParami(l31::ALeffect*, l31::ALCcontext*, l31::ALenum, l31::ALint); // 0x317900
void reverb_SetParamiv(l31::ALeffect*, l31::ALCcontext*, l31::ALenum, const l31::ALint*); // 0x3179a0
void reverb_SetParamf(l31::ALeffect*, l31::ALCcontext*, l31::ALenum, l31::ALfloat); // 0x317a44
void reverb_SetParamfv(l31::ALeffect*, l31::ALCcontext*, l31::ALenum, const l31::ALfloat*); // 0x317e9c
void reverb_GetParami(l31::ALeffect*, l31::ALCcontext*, l31::ALenum, l31::ALint*); // 0x317ea4
void reverb_GetParamiv(l31::ALeffect*, l31::ALCcontext*, l31::ALenum, l31::ALint*); // 0x317f0c
void reverb_GetParamf(l31::ALeffect*, l31::ALCcontext*, l31::ALenum, l31::ALfloat*); // 0x317f74
void reverb_GetParamfv(l31::ALeffect*, l31::ALCcontext*, l31::ALenum, l31::ALfloat*); // 0x318078
void echo_SetParami(l31::ALeffect*, l31::ALCcontext*, l31::ALenum, l31::ALint); // 0x31817c
void echo_SetParamiv(l31::ALeffect*, l31::ALCcontext*, l31::ALenum, const l31::ALint*); // 0x3181d0
void echo_SetParamf(l31::ALeffect*, l31::ALCcontext*, l31::ALenum, l31::ALfloat); // 0x318224
void echo_SetParamfv(l31::ALeffect*, l31::ALCcontext*, l31::ALenum, const l31::ALfloat*); // 0x318438
void echo_GetParami(l31::ALeffect*, l31::ALCcontext*, l31::ALenum, l31::ALint*); // 0x318440
void echo_GetParamiv(l31::ALeffect*, l31::ALCcontext*, l31::ALenum, l31::ALint*); // 0x318494
void echo_GetParamf(l31::ALeffect*, l31::ALCcontext*, l31::ALenum, l31::ALfloat*); // 0x3184e8
void echo_GetParamfv(l31::ALeffect*, l31::ALCcontext*, l31::ALenum, l31::ALfloat*); // 0x318598
void mod_SetParami(l31::ALeffect*, l31::ALCcontext*, l31::ALenum, l31::ALint); // 0x318648
void mod_SetParamiv(l31::ALeffect*, l31::ALCcontext*, l31::ALenum, const l31::ALint*); // 0x318708
void mod_SetParamf(l31::ALeffect*, l31::ALCcontext*, l31::ALenum, l31::ALfloat); // 0x318890
void mod_SetParamfv(l31::ALeffect*, l31::ALCcontext*, l31::ALenum, const l31::ALfloat*); // 0x31899c
void mod_GetParami(l31::ALeffect*, l31::ALCcontext*, l31::ALenum, l31::ALint*); // 0x318aac
void mod_GetParamiv(l31::ALeffect*, l31::ALCcontext*, l31::ALenum, l31::ALint*); // 0x318b3c
void mod_GetParamf(l31::ALeffect*, l31::ALCcontext*, l31::ALenum, l31::ALfloat*); // 0x318bcc
void mod_GetParamfv(l31::ALeffect*, l31::ALCcontext*, l31::ALenum, l31::ALfloat*); // 0x318c48
void ded_SetParami(l31::ALeffect*, l31::ALCcontext*, l31::ALenum, l31::ALint); // 0x318cc4
void ded_SetParamiv(l31::ALeffect*, l31::ALCcontext*, l31::ALenum, const l31::ALint*); // 0x318d18
void ded_SetParamf(l31::ALeffect*, l31::ALCcontext*, l31::ALenum, l31::ALfloat); // 0x318d6c
void ded_SetParamfv(l31::ALeffect*, l31::ALCcontext*, l31::ALenum, const l31::ALfloat*); // 0x318e20
void ded_GetParami(l31::ALeffect*, l31::ALCcontext*, l31::ALenum, l31::ALint*); // 0x318ed8
void ded_GetParamiv(l31::ALeffect*, l31::ALCcontext*, l31::ALenum, l31::ALint*); // 0x318f2c
void ded_GetParamf(l31::ALeffect*, l31::ALCcontext*, l31::ALenum, l31::ALfloat*); // 0x318f80
void ded_GetParamfv(l31::ALeffect*, l31::ALCcontext*, l31::ALenum, l31::ALfloat*); // 0x318fe8
void alEffect_null_SetParami(l31::ALeffect*, l31::ALCcontext*, l31::ALenum, l31::ALint); // 0x319050
void alEffect_null_SetParamiv(l31::ALeffect*, l31::ALCcontext*, l31::ALenum, const l31::ALint*); // 0x3190a4
void alEffect_null_SetParamf(l31::ALeffect*, l31::ALCcontext*, l31::ALenum, l31::ALfloat); // 0x3190f8
void alEffect_null_SetParamfv(l31::ALeffect*, l31::ALCcontext*, l31::ALenum, const l31::ALfloat*); // 0x31914c
void alEffect_null_GetParami(l31::ALeffect*, l31::ALCcontext*, l31::ALenum, l31::ALint*); // 0x3191a0
void alEffect_null_GetParamiv(l31::ALeffect*, l31::ALCcontext*, l31::ALenum, l31::ALint*); // 0x3191f4
void alEffect_null_GetParamf(l31::ALeffect*, l31::ALCcontext*, l31::ALenum, l31::ALfloat*); // 0x319248
void alEffect_null_GetParamfv(l31::ALeffect*, l31::ALCcontext*, l31::ALenum, l31::ALfloat*); // 0x31929c
} // extern "C"
