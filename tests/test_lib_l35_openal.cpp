// Tes L35_openal (60 fungsi). Stub eksternal hanya di tes ini.
// Link: g++ -std=c++17 -Wall tests/test_lib_l35_openal.cpp
//       source/library/openal/L35AlHelpers.cpp -pthread
#undef NDEBUG
#include "../source/library/openal/L35AlHelpers.h"

#include <cassert>
#include <cstdarg>
#include <cfenv>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <string>

namespace o = gtasa::lib::openal;

// --- stub eksternal ---
static o::ALCcontext* g_context = nullptr;
static int g_decRef = 0;
static o::ALuint g_nextThunk = 1;
static int g_applyOffset = 0;
static int g_setSourceState = 0;
static std::string g_logTag;
static std::string g_logMsg;

// Thunk globals: single extern "C" definition lives in L38 in
// the original; this TU stubs them here (same pattern as L33).
extern "C" {
o::RWLock ThunkLock;
o::ALuint ThunkArraySize = 0;
std::atomic<o::ALuint>* ThunkArray = nullptr;
} // extern "C"

namespace gtasa::lib::openal {
ALCcontext* GetContextRef() { return g_context; }
void ALCcontext_DecRef(ALCcontext*) { ++g_decRef; }
ALenum NewThunkEntry(ALuint* entry) {
    *entry = g_nextThunk++;
    if (*entry > ThunkArraySize) {
        ThunkArray = static_cast<std::atomic<ALuint>*>(
            std::realloc(ThunkArray, *entry * sizeof(std::atomic<ALuint>)));
        for (ALuint i = ThunkArraySize; i < *entry; ++i)
            new (&ThunkArray[i]) std::atomic<ALuint>(0);
        ThunkArraySize = *entry;
    }
    ThunkArray[*entry - 1].store(1);
    return 0;
}
void FreeThunkEntry(ALuint id) {
    // Mirrors the single L38 definition (0x2ec6f8).
    if (id - 1 < ThunkArraySize)
        ThunkArray[id - 1].store(0);
}
ALeffectState* ReverbCreate() {
    auto* s = static_cast<ALeffectState*>(std::calloc(1, 0x40));
    s->Destroy = [](ALeffectState* st) { std::free(st); };
    s->DeviceUpdate = [](ALeffectState*, ALCdevice*) -> ALboolean { return 1; };
    s->Update = [](ALeffectState*, ALCdevice*, ALeffectslot*) {};
    s->Process = [](ALeffectState*, ALsizei, const ALfloat*, ALfloat*) {};
    return s;
}
void EchoDestroy(ALeffectState* s) { std::free(s); }
ALboolean EchoDeviceUpdate(ALeffectState*, ALCdevice*) { return 1; }
void EchoUpdate(ALeffectState*, ALCdevice*, ALeffectslot*) {}
void EchoProcess(ALeffectState*, ALsizei, const ALfloat*, ALfloat*) {}
void DedicatedDestroy(ALeffectState* s) { std::free(s); }
ALboolean DedicatedDeviceUpdate(ALeffectState*, ALCdevice*) { return 1; }
void DedicatedUpdate(ALeffectState*, ALCdevice*, ALeffectslot*) {}
void DedicatedProcess(ALeffectState*, ALsizei, const ALfloat*, ALfloat*) {}
void ModulatorDestroy(ALeffectState* s) { std::free(s); }
ALboolean ModulatorDeviceUpdate(ALeffectState*, ALCdevice*) { return 1; }
void ModulatorUpdate(ALeffectState*, ALCdevice*, ALeffectslot*) {}
void ModulatorProcess(ALeffectState*, ALsizei, const ALfloat*, ALfloat*) {}
void ApplyOffset(ALsource*) { ++g_applyOffset; }
void SetSourceState(ALsource*, ALCcontext*, ALenum) { ++g_setSourceState; }
} // namespace gtasa::lib::openal

extern "C" int __android_log_print(int, const char* tag, const char* fmt, ...) {
    g_logTag = tag;
    char buf[512];
    va_list ap;
    va_start(ap, fmt);
    std::vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    g_logMsg = buf;
    return 0;
}

static void LockStub(o::ALCdevice*) {}
static void UnlockStub(o::ALCdevice*) {}

int main() {
    // al_malloc/al_calloc/al_free: selaras + padding
    void* p = o::al_malloc(16, 100);
    assert(p && (reinterpret_cast<std::uintptr_t>(p) & 15) == 0);
    std::memset(p, 0x55, 100); // data 0x55 tidak boleh dimakan al_free mundur dari awal
    o::al_free(p);
    auto* q = static_cast<unsigned char*>(o::al_calloc(32, 64));
    assert(q && (reinterpret_cast<std::uintptr_t>(q) & 31) == 0);
    for (int i = 0; i < 64; ++i) assert(q[i] == 0);
    o::al_free(q);
    o::al_free(nullptr);

    // RWLock + UIntMap
    o::UIntMap map;
    o::InitUIntMap(&map, 3);
    int a = 1, b = 2, c = 3, d = 4;
    assert(o::InsertUIntMapEntry(&map, 20, &b) == 0);
    assert(o::InsertUIntMapEntry(&map, 10, &a) == 0);
    assert(o::InsertUIntMapEntry(&map, 30, &c) == 0);
    assert(o::InsertUIntMapEntry(&map, 40, &d) == 0xa005); // limit
    assert(o::InsertUIntMapEntry(&map, 20, &d) == 0);      // ganti nilai
    assert(o::LookupUIntMapKey(&map, 20) == &d);
    assert(o::LookupUIntMapKey(&map, 99) == nullptr);
    assert(o::RemoveUIntMapKey(&map, 10) == &a);
    assert(o::RemoveUIntMapKey(&map, 10) == nullptr);
    assert(map.size == 2 && map.array[0].key == 20);
    o::RWLock lock;
    o::RWLockInit(&lock);
    o::WriteLock(&lock);
    o::WriteUnlock(&lock);
    o::ReadLock(&lock);
    assert(lock.readCount.load() == 1);
    // ReadUnlock bukan chunk ini; lepas manual sesuai pola inline-nya.
    lock.readCount.store(0);
    lock.writeLock.store(0);
    o::ResetUIntMap(&map);
    assert(map.size == 0 && map.array == nullptr && map.limit == 3);

    // Konteks/device palsu
    auto* device = static_cast<o::ALCdevice*>(std::calloc(1, sizeof(o::ALCdevice)));
    o::BackendFuncs funcs{};
    funcs.Lock = LockStub;
    funcs.Unlock = UnlockStub;
    device->Funcs = &funcs;
    o::InitUIntMap(&device->EffectMap, 16);
    auto* ctx = static_cast<o::ALCcontext*>(std::calloc(1, sizeof(o::ALCcontext)));
    new (&ctx->LastError) std::atomic<o::ALenum>(0);
    new (&ctx->DeferUpdates) std::atomic<o::ALint>(0);
    new (&ctx->UpdateSources) std::atomic<o::ALint>(0);
    o::InitUIntMap(&ctx->SourceMap, 16);
    o::InitUIntMap(&ctx->EffectSlotMap, 16);
    ctx->Device = device;
    ctx->ExtensionList = "AL_EXT_test";
    ctx->DopplerFactor = 1.0f;
    ctx->DopplerVelocity = 1.0f;
    ctx->SpeedOfSound = 343.3f;
    ctx->DistanceModel = 0xd002;
    g_context = ctx;
    o::RWLockInit(&o::ThunkLock);

    // Gen/Delete/Is slot
    o::ALuint slots[2] = {0, 0};
    o::alGenAuxiliaryEffectSlots(2, slots);
    assert(slots[0] != 0 && slots[1] != 0 && slots[0] != slots[1]);
    assert(ctx->ActiveEffectSlotCount == 2);
    assert(o::alIsAuxiliaryEffectSlot(slots[0]) == 1);
    assert(o::alIsAuxiliaryEffectSlot(9999) == 0);
    o::alGenAuxiliaryEffectSlots(-1, slots);
    assert(ctx->LastError.load() == 0xa003);
    ctx->LastError.store(0);

    // Param slot
    o::alAuxiliaryEffectSlotf(slots[0], 2, 0.5f);
    float gain = 0;
    o::alGetAuxiliaryEffectSlotf(slots[0], 2, &gain);
    assert(gain == 0.5f);
    o::alAuxiliaryEffectSlotf(slots[0], 2, 1.5f);
    assert(ctx->LastError.load() == 0xa003);
    ctx->LastError.store(0);
    float gv = 0.25f;
    o::alAuxiliaryEffectSlotfv(slots[0], 2, &gv);
    o::alGetAuxiliaryEffectSlotfv(slots[0], 2, &gain);
    assert(gain == 0.25f);
    o::alAuxiliaryEffectSloti(slots[0], 3, 0);
    o::ALint iv = -1;
    o::alGetAuxiliaryEffectSloti(slots[0], 3, &iv);
    assert(iv == 0);
    o::ALint ivv = 1;
    o::alAuxiliaryEffectSlotiv(slots[0], 3, &ivv);
    o::alGetAuxiliaryEffectSlotiv(slots[0], 3, &iv);
    assert(iv == 1);
    o::alAuxiliaryEffectSloti(slots[0], 99, 0);
    assert(ctx->LastError.load() == 0xa002);
    ctx->LastError.store(0);
    o::alAuxiliaryEffectSloti(9999, 3, 0);
    assert(ctx->LastError.load() == 0xa001);
    ctx->LastError.store(0);

    // Efek: pasang reverb (type 1) lalu lepas (0)
    o::ALeffect effect{};
    effect.type = 1;
    effect.id = 77;
    assert(o::InsertUIntMapEntry(&device->EffectMap, 77, &effect) == 0);
    o::alAuxiliaryEffectSloti(slots[0], 1, 77);
    assert(ctx->LastError.load() == 0);
    o::alGetAuxiliaryEffectSloti(slots[0], 1, &iv);
    assert(iv == 77);
    o::alAuxiliaryEffectSloti(slots[0], 1, 0);
    o::alGetAuxiliaryEffectSloti(slots[0], 1, &iv);
    assert(iv == 0);
    // InitializeEffect langsung: echo(4), modulator(9), dedicated(0x9000), copy-only(2)
    auto* slot0 = static_cast<o::ALeffectslot*>(
        o::LookupUIntMapKey(&ctx->EffectSlotMap, slots[0]));
    for (o::ALenum t : {4, 9, 0x9000, 2, 0}) {
        o::ALeffect e{};
        e.type = t;
        assert(o::InitializeEffect(device, slot0, &e) == 0);
        assert(slot0->effect.type == t);
    }
    // InitEffectSlot + None*
    o::ALeffectslot raw{};
    assert(o::InitEffectSlot(&raw) == 0);
    assert(raw.Gain == 1.0f && raw.AuxSendAuto == 1 && raw.EffectState);
    assert(o::NoneDeviceUpdate(raw.EffectState, device) == 1);
    o::NoneUpdate(raw.EffectState, device, &raw);
    float buf[4] = {};
    o::NoneProcess(raw.EffectState, 4, buf, buf);
    o::NoneDestroy(raw.EffectState);
    o::ALeffectState* none = o::NoneCreate();
    assert(none && none->Destroy == o::NoneDestroy);
    o::NoneDestroy(none);

    // Hapus slot; ref != 0 ditolak
    slot0->ref.store(1);
    o::alDeleteAuxiliaryEffectSlots(1, &slots[0]);
    assert(ctx->LastError.load() == 0xa004);
    ctx->LastError.store(0);
    slot0->ref.store(0);
    o::alDeleteAuxiliaryEffectSlots(2, slots);
    assert(ctx->ActiveEffectSlotCount == 0);
    assert(o::alIsAuxiliaryEffectSlot(slots[0]) == 0);
    assert(o::ThunkArray[slots[0] - 1].load() == 0);

    // Release diuji di akhir main: itu jalur teardown konteks dan
    // aslinya tidak membersihkan ActiveEffectSlots (batch27), jadi
    // ctx tidak boleh dipakai lagi sesudahnya. CHECK State/Defer di
    // bawah menguji ctx yang masih hidup, bukan perilaku
    // sesudah-release.

    // State
    o::alEnable(0x200);
    assert(o::alIsEnabled(0x200) == 1);
    o::alDisable(0x200);
    assert(o::alIsEnabled(0x200) == 0);
    o::alEnable(0x123);
    assert(ctx->LastError.load() == 0xa002);
    ctx->LastError.store(0);
    o::alDopplerFactor(2.0f);
    assert(o::alGetFloat(0xc000) == 2.0f);
    assert(o::alGetInteger(0xc000) == 2);
    assert(o::alGetBoolean(0xc000) == 1);
    o::alDopplerFactor(-1.0f);
    assert(ctx->LastError.load() == 0xa003);
    ctx->LastError.store(0);
    o::alDopplerVelocity(0.5f);
    assert(o::alGetDouble(0xc001) == 0.5);
    o::alSpeedOfSound(0.0f);
    assert(ctx->LastError.load() == 0xa003);
    ctx->LastError.store(0);
    o::alSpeedOfSound(100.0f);
    assert(o::alGetFloat(0xc003) == 100.0f);
    // NaN lolos (quirk)
    o::alDopplerFactor(std::numeric_limits<float>::quiet_NaN());
    assert(ctx->LastError.load() == 0);
    o::alDopplerFactor(1.0f);
    o::alDistanceModel(0xd003);
    assert(o::alGetInteger(0xd000) == 0xd003);
    assert(o::alGetBoolean(0xd000) == 0);
    o::alDistanceModel(0);
    assert(o::alGetInteger(0xd000) == 0);
    o::alDistanceModel(0xd002);
    assert(o::alGetBoolean(0xd000) == 1);
    o::alDistanceModel(0x9999);
    assert(ctx->LastError.load() == 0xa003);
    ctx->LastError.store(0);
    o::ALboolean bv = 0;
    o::alGetBooleanv(0xc000, &bv);
    assert(bv == 1);
    double dv = 0;
    o::alGetDoublev(0xc003, &dv);
    assert(dv == 100.0);
    float fv = 0;
    o::alGetFloatv(0xc001, &fv);
    assert(fv == 0.5f);
    o::ALint iv2 = 0;
    o::alGetIntegerv(0xd000, &iv2);
    assert(iv2 == 0xd002);
    o::alGetIntegerv(0xc000, nullptr);
    assert(ctx->LastError.load() == 0xa003);
    ctx->LastError.store(0);
    assert(std::strcmp(o::alGetString(0), "No Error") == 0);
    assert(std::strcmp(o::alGetString(0xa001), "Invalid Name") == 0);
    assert(std::strcmp(o::alGetString(0xb001), "OpenAL Community") == 0);
    assert(std::strcmp(o::alGetString(0xb002), "1.1 ALSOFT 1.15.1") == 0);
    assert(std::strcmp(o::alGetString(0xb003), "OpenAL Soft") == 0);
    assert(std::strcmp(o::alGetString(0xb004), "AL_EXT_test") == 0);
    assert(o::alGetString(0x7777) == nullptr);
    assert(ctx->LastError.load() == 0xa002);
    ctx->LastError.store(0);

    // Defer/Process tanpa source/slot aktif
    o::alDeferUpdatesSOFT();
    assert(ctx->DeferUpdates.load() == 1);
    assert(o::alGetInteger(0xc002) == 1);
    o::alDeferUpdatesSOFT(); // sudah defer: no-op
    o::alProcessUpdatesSOFT();
    assert(ctx->DeferUpdates.load() == 0);
    o::alProcessUpdatesSOFT(); // tidak defer: no-op
    assert(g_applyOffset == 0 && g_setSourceState == 0);

    // Tanpa konteks
    g_context = nullptr;
    assert(o::alGetFloat(0xc000) == 0.0f);
    assert(o::alIsEnabled(0x200) == 0);
    assert(o::alGetString(0xb001) == nullptr);
    o::alEnable(0x200);
    o::alDopplerFactor(1.0f);
    float fv2 = 9.0f;
    o::alGetFloatv(0xc000, &fv2);
    assert(fv2 == 0.0f);
    g_context = ctx;

    // FPU mode
    int mode = -1;
    o::SetMixerFPUMode(&mode);
    // fesetround(3) nilai bionic TERAMATI; di host glibc bisa ditolak.
    o::RestoreFPUMode(&mode);
    assert(fegetround() == mode);

    // al_print + FillCPUCaps + SetRTPriority
    o::LogFile = std::tmpfile();
    assert(o::LogFile);
    o::al_print("(II)", "TestFunc", "halo %d\n", 42);
    assert(g_logTag == "OpenAL_alSource.c");
    assert(g_logMsg == "AL lib: (II) TestFunc: halo 42\n");
    o::LogLevel = 3;
    o::CPUCapFlags = 0xdead;
    o::FillCPUCaps();
    assert(o::CPUCapFlags == 0);
    assert(g_logMsg.find("Got caps: -none-") != std::string::npos);
    o::LogLevel = 0;
    o::RTPrioLevel = 0;
    o::SetRTPriority(); // no-op

    // Critical section rekursif
    o::CRITICAL_SECTION cs;
    o::InitializeCriticalSection(&cs);
    o::EnterCriticalSection(&cs);
    o::EnterCriticalSection(&cs);
    o::LeaveCriticalSection(&cs);
    o::LeaveCriticalSection(&cs);
    o::DeleteCriticalSection(&cs);

    // Waktu
    o::ALuint t0 = o::timeGetTime();
    o::Sleep(5);
    o::ALuint t1 = o::timeGetTime();
    assert(t1 >= t0);
    o::Sleep(0);

    // Release (teardown): sesudah ini ctx tidak dipakai lagi.
    o::alGenAuxiliaryEffectSlots(1, slots);
    assert(ctx->ActiveEffectSlotCount == 1);
    o::ReleaseALAuxiliaryEffectSlots(ctx);
    assert(ctx->EffectSlotMap.array[0].value == nullptr);
    o::ResetUIntMap(&ctx->EffectSlotMap);

    std::printf("L35 OK decRef=%d\n", g_decRef);
    return 0;
}
