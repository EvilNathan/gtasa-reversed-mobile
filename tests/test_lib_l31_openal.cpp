// Tes host L31_openal (alEffect.c). Stub eksternal hanya di sini.
// Reversed != verified: pin perilaku disassembly, bukan perangkat.
#undef NDEBUG
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "library/openal/L31AlEffect.h"

using namespace l31;

namespace {
int g_failures = 0;
void Check(bool ok, const char* expr, int line) {
    if (!ok) {
        std::printf("FAIL line %d: %s\n", line, expr);
        ++g_failures;
    }
}
#define CHECK(expr) Check((expr), #expr, __LINE__)

// --- stub state ---
ALCdevice* g_device = nullptr;
ALCcontext* g_context = nullptr;
bool g_hasContext = true;
ALuint g_nextId = 1;
int g_decRef = 0, g_freeThunk = 0, g_lock = 0, g_unlock = 0;
ALenum g_newThunkErr = 0, g_insertErr = 0;
char g_lastLog[128] = {};

void LockStub(ALCdevice*) { ++g_lock; }
void UnlockStub(ALCdevice*) { ++g_unlock; }
BackendFuncs g_funcs{};

void ResetWorld() {
    std::free(g_device);
    std::free(g_context);
    g_device = static_cast<ALCdevice*>(std::calloc(1, sizeof(ALCdevice)));
    g_context = static_cast<ALCcontext*>(std::calloc(1, sizeof(ALCcontext)));
    std::memset(&g_funcs, 0, sizeof(g_funcs));
    g_funcs.Lock = LockStub;
    g_funcs.Unlock = UnlockStub;
    g_device->Funcs = &g_funcs;
    g_context->Device = g_device;
    g_hasContext = true;
    g_nextId = 1;
    g_decRef = g_freeThunk = g_lock = g_unlock = 0;
    g_newThunkErr = g_insertErr = 0;
}
ALenum LastError() { return g_context->LastError; }
void ClearError() { g_context->LastError = 0; }
} // namespace

extern "C" {
uint8 TrapALError = 0;
uint8 DisabledEffects[5] = {};
int32 LogLevel = 0;
// shortcut: tabel preset stub 112 entri, upgrade: data asli reverblist.
extern const ReverbPreset reverblist[112] = {
    {"GENERIC", {0.5f, 0.6f, 0.7f, 0.8f, 0.9f, 2.0f, 0.5f, 0.4f, 0.1f,
                 0.02f, 1.0f, 2.0f, 3.0f, 1.5f, 0.03f, 4.0f, 5.0f, 6.0f,
                 0.1f, 0.2f, 0.3f, 0.4f, 0.99f, 5000.0f, 250.0f, 0.0f,
                 0.0f}},
};
ALCcontext* GetContextRef() { return g_hasContext ? g_context : nullptr; }
void ALCcontext_DecRef(ALCcontext*) { ++g_decRef; }
ALenum NewThunkEntry(ALuint* id) {
    if (g_newThunkErr)
        return g_newThunkErr;
    *id = g_nextId++;
    return 0;
}
void FreeThunkEntry(ALuint*) { ++g_freeThunk; }
ALenum InsertUIntMapEntry(UIntMap* map, ALuint key, void* value) {
    if (g_insertErr)
        return g_insertErr;
    map->array = static_cast<UIntMapEntry*>(std::realloc(
        map->array, sizeof(UIntMapEntry) * (map->size + 1)));
    map->array[map->size].key = key;
    map->array[map->size].value = value;
    ++map->size;
    return 0;
}
void* LookupUIntMapKey(UIntMap* map, ALuint key) {
    for (ALsizei i = 0; i < map->size; ++i)
        if (map->array[i].key == key)
            return map->array[i].value;
    return nullptr;
}
void* RemoveUIntMapKey(UIntMap* map, ALuint key) {
    for (ALsizei i = 0; i < map->size; ++i) {
        if (map->array[i].key == key) {
            void* v = map->array[i].value;
            map->array[i] = map->array[--map->size];
            return v;
        }
    }
    return nullptr;
}
void al_print(const char*, const char*, const char* fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    std::vsnprintf(g_lastLog, sizeof(g_lastLog), fmt, ap);
    va_end(ap);
}
} // extern "C"

int main() {
    ResetWorld();

    // Tanpa konteks: semua diam, alIsEffect false.
    g_hasContext = false;
    ALuint ids[4] = {};
    alGenEffects(2, ids);
    CHECK(ids[0] == 0 && alIsEffect(1) == 0);
    alDeleteEffects(1, ids);
    alEffecti(1, 0x8001, 1);
    g_hasContext = true;

    // Gen + IsEffect (termasuk quirk id 0 = true).
    alGenEffects(-1, ids);
    CHECK(LastError() == 0xa003);
    ClearError();
    alGenEffects(3, ids);
    CHECK(ids[0] == 1 && ids[1] == 2 && ids[2] == 3);
    CHECK(alIsEffect(ids[0]) == 1 && alIsEffect(0) == 1 &&
          alIsEffect(99) == 0);
    ALint type = -1;
    alGetEffecti(ids[0], 0x8001, &type);
    CHECK(type == 0);

    // Tipe tidak dikenal / chorus: invalid value, type tetap.
    alEffecti(ids[0], 0x8001, 2);
    CHECK(LastError() == 0xa003);
    ClearError();

    // Reverb: default + param.
    alEffecti(ids[0], 0x8001, 1);
    alGetEffecti(ids[0], 0x8001, &type);
    CHECK(type == 1 && LastError() == 0);
    ALfloat f = 0;
    alGetEffectf(ids[0], 3, &f); // Gain
    CHECK(f == 0.32f);
    alEffectf(ids[0], 3, 0.5f);
    alGetEffectf(ids[0], 3, &f);
    CHECK(f == 0.5f);
    alEffectf(ids[0], 3, 1.5f); // di luar range
    CHECK(LastError() == 0xa003);
    ClearError();
    alEffectf(ids[0], 99, 0.5f); // param asing
    CHECK(LastError() == 0xa002);
    ClearError();
    // Error pertama menang (CAS).
    g_context->LastError = 0xa001;
    alEffectf(ids[0], 99, 0.5f);
    CHECK(LastError() == 0xa001);
    ClearError();
    // NaN ditolak range (fcmp+b.lt: unordered ambil error).
    alEffectf(ids[0], 3, NAN);
    CHECK(LastError() == 0xa003);
    ClearError();
    alGetEffectf(ids[0], 3, &f);
    CHECK(f == 0.5f); // nilai lama bertahan
    alEffecti(ids[0], 13, 0); // DecayHFLimit
    ALint iv = -1;
    alGetEffecti(ids[0], 13, &iv);
    CHECK(iv == 0);
    alEffecti(ids[0], 13, 2);
    CHECK(LastError() == 0xa003);
    ClearError();

    // EAX: pan + lock, inf ditolak, RoomRolloff bertahan (quirk).
    alEffectf(ids[0], 12, 2.0f); // reverb RoomRolloffFactor
    alEffecti(ids[0], 0x8001, 0x8000);
    alGetEffectf(ids[0], 22, &f);
    CHECK(f == 2.0f);
    ALfloat pan[3] = {1.0f, 2.0f, 3.0f};
    alEffectfv(ids[0], 11, pan);
    CHECK(g_lock == 1 && g_unlock == 1);
    ALfloat panOut[3] = {};
    alGetEffectfv(ids[0], 11, panOut);
    CHECK(panOut[0] == 1.0f && panOut[2] == 3.0f);
    pan[1] = INFINITY;
    alEffectfv(ids[0], 11, pan);
    CHECK(LastError() == 0xa003);
    ClearError();
    alGetEffectf(ids[0], 11, &f); // pan lewat GetParamf: invalid enum
    CHECK(LastError() == 0xa002);
    ClearError();
    alEffectf(ids[0], 20, 5000.0f); // HFReference
    CHECK(LastError() == 0);
    alEffectf(ids[0], 20, 999.0f);
    CHECK(LastError() == 0xa003);
    ClearError();

    // Echo / modulator / dedicated.
    alEffecti(ids[1], 0x8001, 4);
    alGetEffectf(ids[1], 5, &f); // Spread
    CHECK(f == -1.0f);
    alEffectf(ids[1], 1, 0.208f);
    CHECK(LastError() == 0xa003);
    ClearError();
    alEffecti(ids[1], 1, 1); // echo tanpa param int
    CHECK(LastError() == 0xa002);
    ClearError();

    alEffecti(ids[1], 0x8001, 9);
    alGetEffectf(ids[1], 1, &f);
    CHECK(f == 440.0f);
    alEffecti(ids[1], 1, 8001); // int -> float, di luar range
    CHECK(LastError() == 0xa003);
    ClearError();
    ALint wv[1] = {2};
    alEffectiv(ids[1], 3, wv);
    alGetEffecti(ids[1], 3, &iv);
    CHECK(iv == 2);
    wv[0] = -1;
    alEffectiv(ids[1], 1, wv); // unsigned > 8000
    CHECK(LastError() == 0xa003);
    ClearError();
    alGetEffecti(ids[1], 1, &iv); // truncasi float
    CHECK(iv == 440);

    alEffecti(ids[1], 0x8001, 0x9000);
    alGetEffectf(ids[1], 1, &f);
    CHECK(f == 1.0f);
    alEffectf(ids[1], 1, INFINITY);
    CHECK(LastError() == 0xa003);
    ClearError();
    alEffectf(ids[1], 1, 123.5f); // gain dedicated tanpa batas atas
    CHECK(LastError() == 0);

    // DisabledEffects: tipe ditolak.
    DisabledEffects[1] = 1;
    alEffecti(ids[2], 0x8001, 1);
    CHECK(LastError() == 0xa003);
    ClearError();
    DisabledEffects[1] = 0;

    // alEffectiv TYPE + alGetEffectiv TYPE.
    ALint tv[1] = {1};
    alEffectiv(ids[2], 0x8001, tv);
    tv[0] = 0;
    alGetEffectiv(ids[2], 0x8001, tv);
    CHECK(tv[0] == 1);

    // Delete: validasi dulu (satu id jelek = tidak ada yang terhapus).
    ALuint bad[2] = {ids[0], 99};
    alDeleteEffects(2, bad);
    CHECK(LastError() == 0xa001 && alIsEffect(ids[0]) == 1);
    ClearError();
    ALuint del[3] = {ids[0], 0, ids[0]}; // 0 + duplikat aman
    alDeleteEffects(3, del);
    CHECK(alIsEffect(ids[0]) == 0 && LastError() == 0);
    alDeleteEffects(-2, del);
    CHECK(LastError() == 0xa003);
    ClearError();

    // Gen gagal di tengah: yang sudah jadi ikut dihapus.
    ResetWorld();
    g_insertErr = 0xa005;
    alGenEffects(1, ids);
    CHECK(LastError() == 0xa005 && g_freeThunk == 1);
    ResetWorld();
    g_newThunkErr = 0; // sukses sebagian lalu gagal: id kedua
    alGenEffects(1, ids);
    CHECK(alIsEffect(ids[0]) == 1);
    g_insertErr = 0xa005;
    ALuint ids2[2] = {};
    // ids2[0] sukses tidak mungkin (insertErr aktif) -> langsung gagal.
    alGenEffects(2, ids2);
    CHECK(LastError() == 0xa005);

    // ReleaseALEffects mengosongkan map.
    ResetWorld();
    alGenEffects(2, ids);
    ReleaseALEffects(g_device);
    CHECK(g_device->EffectMap.array[0].value == nullptr &&
          g_device->EffectMap.array[1].value == nullptr);
    CHECK(g_freeThunk == 2);
    g_device->EffectMap.size = 0;

    // LoadReverbPreset: NONE, GENERIC, tidak ketemu, disabled semua.
    ALeffect eff{};
    eff.type = 7;
    LoadReverbPreset("none", &eff);
    CHECK(eff.type == 0);
    LoadReverbPreset("generic", &eff);
    CHECK(eff.type == 0x8000 && eff.Reverb.Density == 1.0f &&
          eff.Reverb.ReflectionsPan[2] == 0.0f &&
          eff.Reverb.HFReference == 5000.0f);
    LogLevel = 3;
    LoadReverbPreset("GENERIC", &eff);
    CHECK(std::strstr(g_lastLog, "Loading reverb") != nullptr);
    LoadReverbPreset("TIDAKADA", &eff);
    CHECK(std::strstr(g_lastLog, "not found") != nullptr);
    LogLevel = 0;
    DisabledEffects[0] = DisabledEffects[1] = 1;
    LoadReverbPreset("GENERIC", &eff);
    CHECK(eff.type == 0 && eff.Reverb.Density == 1.0f); // quirk salin
    DisabledEffects[0] = DisabledEffects[1] = 0;

    // Null handler langsung.
    ALeffect nullEff{};
    InitEffect(&nullEff);
    CHECK(nullEff.type == 0 && nullEff.SetParami == alEffect_null_SetParami);
    alEffect_null_SetParamf(&nullEff, g_context, 1, 1.0f);
    CHECK(LastError() == 0xa002);

    if (g_failures == 0)
        std::printf("test_lib_l31_openal: OK\n");
    return g_failures ? 1 : 0;
}
