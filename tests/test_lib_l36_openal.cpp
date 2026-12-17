// Host tests for L36_openal (alConfigMob/alListener/alcConfig/
// audiotrack/opensl). Externals are stubbed here only.
// Reversed != verified: these pin disassembly behaviour.
#undef NDEBUG
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <thread>

#include "library/openal/L36AlConfigListener.h"

namespace {
int g_failures = 0;
void Check(bool ok, const char* expr, int line) {
    if (!ok) {
        std::printf("FAIL line %d: %s\n", line, expr);
        ++g_failures;
    }
}
#define CHECK(expr) Check((expr), #expr, __LINE__)

// ---- stub state ----
ALCcontext* g_context = nullptr;
int g_decRefCalls = 0;
int g_lockCalls = 0;
int g_unlockCalls = 0;
int g_mixCalls = 0;
std::atomic<unsigned int> g_mixFrames{0};
int g_printCalls = 0;
int g_slCreateResult = 0;
int g_slRealizeResult = 0;
int g_enqueueCalls = 0;
int g_setPlayState = -1;
int g_registerCallbackCalls = 0;
void (*g_callback)(void*, void*) = nullptr;
void* g_callbackContext = nullptr;

void StubLock(ALCdevice*) { ++g_lockCalls; }
void StubUnlock(ALCdevice*) { ++g_unlockCalls; }

// Fake OpenSL object: vtable of 8 slots covering all used indices.
struct FakeSl {
    void** vtable;
};
int FakeRealize(void*, unsigned int) { return g_slRealizeResult; }
void FakeDestroy(void*) {}
int FakeGetInterface(void*, const void*, void** out);
int FakeCreateOutputMix(void*, void** mix, unsigned int, const void*,
                        const unsigned char*);
int FakeCreateAudioPlayer(void*, void** player, void*, void*, unsigned int,
                          const void*, const unsigned char*);
int FakeEnqueue(void*, const void*, unsigned int) {
    ++g_enqueueCalls;
    return 0;
}
int FakeRegisterCallback(void*, void (*cb)(void*, void*), void* ctx) {
    ++g_registerCallbackCalls;
    g_callback = cb;
    g_callbackContext = ctx;
    return 0;
}
int FakeSetPlayState(void*, unsigned int state) {
    g_setPlayState = static_cast<int>(state);
    return 0;
}
void* g_slVtable[8];
FakeSl g_engineObj, g_engineItf, g_outputMix, g_playerObj, g_bq, g_play;
int FakeGetInterface(void* self, const void* iid, void** out) {
    if (self == &g_engineObj)
        *out = &g_engineItf;
    else if (iid == SL_IID_BUFFERQUEUE)
        *out = &g_bq;
    else
        *out = &g_play;
    return 0;
}
int FakeCreateOutputMix(void*, void** mix, unsigned int, const void*,
                        const unsigned char*) {
    *mix = &g_outputMix;
    return 0;
}
int FakeCreateAudioPlayer(void*, void** player, void*, void*, unsigned int,
                          const void*, const unsigned char*) {
    *player = &g_playerObj;
    return 0;
}

// Fake JNI
void* g_jniVtable[256];
void* g_vmVtable[8];
struct FakeJni {
    void** vtable;
};
FakeJni g_vm, g_envObj;
std::atomic<int> g_jniWriteCalls{0};
int g_jniPlayCalls = 0;
int FakeAttach(void*, void** penv, void*) {
    *penv = &g_envObj;
    return 0;
}
int FakeDetach(void*) { return 0; }
void* FakeFindClass(void*, const char*) {
    static int cls;
    return &cls;
}
void* FakeNewGlobalRef(void*, void* obj) { return obj; }
void FakeDeleteGlobalRef(void*, void*) {}
void* FakeGetMethodID(void*, void*, const char*, const char*) {
    static int m;
    return &m;
}
int FakePushLocalFrame(void*, int) { return 0; }
void* FakePopLocalFrame(void*, void*) { return nullptr; }
int FakeCallStaticInt(void*, void*, void*, int, int, int) { return 8192; }
void* FakeNewObject(void*, void*, void*, int, int, int, int, int, int) {
    static int track;
    return &track;
}
void FakeCallVoid(void*, void*, void* method) {
    if (method == mPlay)
        ++g_jniPlayCalls;
}
void* FakeNewByteArray(void*, int) {
    static int arr;
    return &arr;
}
void* FakeGetElements(void*, void*, unsigned char*) {
    static char buf[65536];
    return buf;
}
void FakeReleaseElements(void*, void*, void*, int) {}
int FakeCallInt(void*, void*, void*, void*, int, int) {
    ++g_jniWriteCalls;
    return 0;
}
}  // namespace

// ---- external stubs ----
int LogLevel = 0;
unsigned char TrapALError = 0;
MobConfigEntry* g_mob_configGlobals = nullptr;
const char* g_ex_configPairs[30][2];
char* alcAllDevicesList = nullptr;
std::size_t alcAllDevicesListSize = 0;
int IsAndroidPaused = 0;
const void* SL_IID_ENGINE = reinterpret_cast<const void*>(0x1001);
const void* SL_IID_BUFFERQUEUE = reinterpret_cast<const void*>(0x1002);
const void* SL_IID_PLAY = reinterpret_cast<const void*>(0x1003);
const void* SL_IID_ANDROIDSIMPLEBUFFERQUEUE =
    reinterpret_cast<const void*>(0x1004);
ApportableOpenALFuncs apportableOpenALFuncs{};

extern "C" {
ALCcontext* GetContextRef() { return g_context; }
void ALCcontext_DecRef(ALCcontext*) { ++g_decRefCalls; }
void al_print(const char*, const char*, const char*, ...) { ++g_printCalls; }
void aluMixData(ALCdevice*, void*, unsigned int frames) {
    ++g_mixCalls;
    g_mixFrames = frames;
}
void* GetJavaVM() { return &g_vm; }
int slCreateEngine(void** engine, unsigned int, const void*, unsigned int,
                   const void*, const unsigned char*) {
    *engine = &g_engineObj;
    return g_slCreateResult;
}
void ALCdevice_LockDefault(ALCdevice*) {}
void ALCdevice_UnlockDefault(ALCdevice*) {}
void ALCdevice_GetLatencyDefault(ALCdevice*) {}
}

int main() {
    // configPairs fixture: pair 0 = {"", NULL} like the original,
    // then root/reverb/wave entries (subset, rest root/x).
    g_ex_configPairs[0][0] = "";
    g_ex_configPairs[0][1] = nullptr;
    for (int i = 1; i < 30; ++i) {
        g_ex_configPairs[i][0] = "root";
        g_ex_configPairs[i][1] = "x";
    }
    g_ex_configPairs[1][1] = "disable_cpu_exts";
    g_ex_configPairs[9][1] = "frequency";
    g_ex_configPairs[27][0] = "reverb";
    g_ex_configPairs[27][1] = "boost";

    // ---- MOB local table ----
    MobConfigEntry mob[4] = {};
    mob[0].key = 1;
    mob[0].value.str = "first";
    mob[1].key = 9;
    mob[1].value.i = -7;
    mob[2].key = 5;
    mob[2].value.f = 2.5f;
    mob[3].key = 0;
    alSetConfigMOB(mob);
    const char* outStr = nullptr;
    CHECK(MOB_Local_ConfigValueStr(1, &outStr) == 1);
    CHECK(std::strcmp(outStr, "first") == 0);
    CHECK(MOB_Local_ConfigValueStr(3, &outStr) == 0);
    int outInt = 0;
    CHECK(MOB_Local_ConfigValueInt(9, &outInt) == 1 && outInt == -7);
    unsigned int outUInt = 0;
    CHECK(MOB_Local_ConfigValueUInt(9, &outUInt) == 1 &&
          outUInt == static_cast<unsigned int>(-7));
    float outFloat = 0;
    CHECK(MOB_Local_ConfigValueFloat(5, &outFloat) == 1 && outFloat == 2.5f);
    void* outPtr = nullptr;
    CHECK(MOB_Local_FindConfigValue(1, &outPtr) == 1 &&
          outPtr == static_cast<const void*>("first"));
    CHECK(MOB_Local_ConfigValueExists(5) == 1);
    CHECK(MOB_Local_ConfigValueExists(4) == 0);
    CHECK(std::strcmp(MOB_Local_GetConfigValue(1, "def"), "first") == 0);
    CHECK(std::strcmp(MOB_Local_GetConfigValue(4, "def"), "def") == 0);
    CHECK(MOB_Local_GetConfigValueBool(9, 0) == 1);
    CHECK(MOB_Local_GetConfigValueBool(4, 1) == 1);
    CHECK(MOB_Local_GetConfigValueBool(4, 0) == 0);
    MOB_ReadALConfig();
    MOB_FreeALConfig();

    CHECK(MOB_ConfigGetEnumByName(nullptr, "disable_cpu_exts") == 2);
    CHECK(MOB_ConfigGetEnumByName("reverb", "boost") == 28);
    CHECK(MOB_ConfigGetEnumByName("root", "nope") == -1);
    // Quirk: KeyStr uses raw index: frequency is pair 9, mob key 9
    // holds int -7 reinterpreted as pointer bits... use key 1 pair:
    // disable_cpu_exts is pair 1 -> mob key 1 = "first".
    CHECK(MOB_ConfigValueStr_KeyStr(nullptr, "disable_cpu_exts", &outStr) ==
          1);
    CHECK(std::strcmp(outStr, "first") == 0);
    CHECK(MOB_ConfigValueStr_KeyStr("root", "nope", &outStr) == 0);

    // ---- alcConfig parsing ----
    ReadALConfig();  // no files expected on host; general block made
    CHECK(cfgCount >= 1);
    CHECK(std::strcmp(cfgBlocks[0].name, "general") == 0);
    const char* cfgText =
        "# comment\n"
        "frequency = 22050\n"
        "hrtf = true # trailing\n"
        "[drivers]\n"
        "opensl = on\n"
        "badline\n"
        "novalue =\n"
        "[DRIVERS] junk\n"
        "opensl = off\n"
        "[reverb]\n"
        "boost = 1.5\n"
        "count = 0x10\n";
    std::FILE* f = tmpfile();
    std::fwrite(cfgText, 1, std::strlen(cfgText), f);
    std::rewind(f);
    LoadConfigFromFile(f);
    std::fclose(f);
    CHECK(ConfigValueInt(nullptr, "FREQUENCY", &outInt) == 1 &&
          outInt == 22050);
    CHECK(GetConfigValueBool(nullptr, "hrtf", 0) == 1);
    CHECK(GetConfigValueBool("drivers", "opensl", 1) == 0);  // overwritten
    CHECK(ConfigValueExists("drivers", "novalue") == 0);     // empty=absent
    CHECK(ConfigValueFloat("reverb", "boost", &outFloat) == 1 &&
          outFloat == 1.5f);
    CHECK(ConfigValueUInt("reverb", "count", &outUInt) == 1 &&
          outUInt == 16);
    CHECK(ConfigValueStr("reverb", "boost", &outStr) == 1);
    CHECK(std::strcmp(GetConfigValue("nope", "x", "def"), "def") == 0);
    CHECK(std::strcmp(GetConfigValue(nullptr, nullptr, "def"), "def") == 0);
    CHECK(GetConfigValueBool("nope", "x", 1) == 1);
    FreeALConfig();
    CHECK(cfgBlocks == nullptr && cfgCount == 0);

    // ---- listener ----
    ALlistener listener{};
    listener.Gain = 0.5f;
    listener.MetersPerUnit = 1.0f;
    ALCdevice device{};
    BackendFuncs funcs{};
    funcs.Lock = StubLock;
    funcs.Unlock = StubUnlock;
    device.Funcs = &funcs;
    ALCcontext context{};
    context.Listener = &listener;
    context.Device = &device;
    g_context = &context;

    alListenerf(0x100a, 0.75f);
    CHECK(listener.Gain == 0.75f && context.UpdateSources == 1);
    context.UpdateSources = 0;
    alListenerf(0x100a, -1.0f);
    CHECK(context.LastError == 0xa003 && listener.Gain == 0.75f);
    context.LastError = 0;
    alListenerf(0x100a, INFINITY);
    CHECK(context.LastError == 0xa003);
    context.LastError = 0;
    alListenerf(0x100a, NAN);  // quirk: NaN accepted
    CHECK(context.LastError == 0 && std::isnan(listener.Gain));
    listener.Gain = 0.5f;
    alListenerf(0x20004, 2.0f);
    CHECK(listener.MetersPerUnit == 2.0f);
    alListenerf(0x9999, 1.0f);
    CHECK(context.LastError == 0xa002);
    // First error sticks.
    alListenerf(0x100a, -1.0f);
    CHECK(context.LastError == 0xa002);
    context.LastError = 0;

    alListener3f(0x1004, 1, 2, 3);
    CHECK(listener.Position[0] == 1 && listener.Position[2] == 3);
    CHECK(g_lockCalls == 1 && g_unlockCalls == 1);
    alListener3f(0x1006, 4, 5, INFINITY);
    CHECK(context.LastError == 0xa003 && listener.Velocity[0] == 0);
    context.LastError = 0;
    alListener3i(0x1006, 7, 8, 9);
    CHECK(listener.Velocity[1] == 8);
    alListeneri(0x100a, 1);
    CHECK(context.LastError == 0xa002);
    context.LastError = 0;

    ALfloat orient[6] = {0, 0, -1, 0, 1, 0};
    alListenerfv(0x100f, orient);
    CHECK(listener.Forward[2] == -1 && listener.Up[1] == 1);
    alListenerfv(0x100a, orient);
    CHECK(listener.Gain == 0);
    alListenerfv(0x100f, nullptr);
    CHECK(context.LastError == 0xa003);
    context.LastError = 0;
    ALint iorient[6] = {1, 0, 0, 0, 0, 1};
    alListeneriv(0x100f, iorient);
    CHECK(listener.Forward[0] == 1 && listener.Up[2] == 1);
    ALint igain[1] = {1};
    alListeneriv(0x100a, igain);  // not accepted via iv
    CHECK(context.LastError == 0xa002);
    context.LastError = 0;

    ALfloat fv = 0;
    listener.Gain = 0.25f;
    alGetListenerf(0x100a, &fv);
    CHECK(fv == 0.25f);
    alGetListenerf(0x100a, nullptr);
    CHECK(context.LastError == 0xa003);
    context.LastError = 0;
    ALfloat x = 0, y = 0, z = 0;
    alGetListener3f(0x1004, &x, &y, &z);
    CHECK(x == 1 && y == 2 && z == 3);
    ALfloat vec[6] = {};
    alGetListenerfv(0x100f, vec);
    CHECK(vec[0] == 1 && vec[5] == 1);
    alGetListenerfv(0x20004, vec);
    CHECK(vec[0] == 2.0f);
    ALint iv = 0;
    alGetListeneri(0x100a, &iv);
    CHECK(context.LastError == 0xa002);
    context.LastError = 0;
    ALint ix = 0, iy = 0, iz = 0;
    listener.Position[0] = 1.9f;
    alGetListener3i(0x1004, &ix, &iy, &iz);
    CHECK(ix == 1 && iy == 2 && iz == 3);
    ALint ivec[6] = {};
    alGetListeneriv(0x100f, ivec);
    CHECK(ivec[0] == 1 && ivec[5] == 1);
    CHECK(g_decRefCalls > 0);

    g_context = nullptr;
    alListenerf(0x100a, 1.0f);  // no context: silent
    g_context = &context;

    // ---- backend registration / probe ----
    BackendFuncs copied{};
    CHECK(alc_audiotrack_init(&copied) == 1);
    CHECK(copied.OpenPlayback == android_open_playback);
    CHECK(copied.OpenCapture == nullptr);
    CHECK(alc_opensl_init(&copied) == 1);
    CHECK(copied.OpenPlayback == opensl_open_playback);
    alc_audiotrack_probe(0);
    alc_opensl_deinit();
    alc_opensl_probe(1);  // capture type: nothing
    CHECK(alcAllDevicesList == nullptr);
    alc_opensl_probe(0);
    CHECK(alcAllDevicesList != nullptr);
    CHECK(std::strcmp(alcAllDevicesList, "OpenSL") == 0);
    CHECK(alcAllDevicesListSize == 7);
    CHECK(alcAllDevicesList[7] == '\0');

    // ---- android reset ----
    ALCdevice adev{};
    adev.FmtChans = DevFmtQuad;
    CHECK(android_reset_playback(&adev) == 1);
    CHECK(adev.FmtChans == DevFmtStereo);
    CHECK(adev.ChannelOffsets[0] == 0 && adev.ChannelOffsets[1] == 1);
    CHECK(adev.ChannelOffsets[2] == static_cast<ALuint>(-1));
    adev.FmtChans = DevFmtMono;
    android_reset_playback(&adev);
    CHECK(adev.FmtChans == DevFmtMono && adev.ChannelOffsets[2] == 0);
    adev.FmtChans = DevFmtX51Side;
    android_reset_playback(&adev);
    CHECK(adev.FmtChans == DevFmtStereo);

    // ---- JNI fakes for audiotrack open/thread/deinit ----
    std::memset(g_jniVtable, 0, sizeof(g_jniVtable));
    g_jniVtable[6] = reinterpret_cast<void*>(FakeFindClass);
    g_jniVtable[19] = reinterpret_cast<void*>(FakePushLocalFrame);
    g_jniVtable[20] = reinterpret_cast<void*>(FakePopLocalFrame);
    g_jniVtable[21] = reinterpret_cast<void*>(FakeNewGlobalRef);
    g_jniVtable[22] = reinterpret_cast<void*>(FakeDeleteGlobalRef);
    g_jniVtable[28] = reinterpret_cast<void*>(FakeNewObject);
    g_jniVtable[33] = reinterpret_cast<void*>(FakeGetMethodID);
    g_jniVtable[79] = reinterpret_cast<void*>(FakeCallInt);
    g_jniVtable[91] = reinterpret_cast<void*>(FakeCallVoid);
    g_jniVtable[113] = reinterpret_cast<void*>(FakeGetMethodID);
    g_jniVtable[129] = reinterpret_cast<void*>(FakeCallStaticInt);
    g_jniVtable[176] = reinterpret_cast<void*>(FakeNewByteArray);
    g_jniVtable[222] = reinterpret_cast<void*>(FakeGetElements);
    g_jniVtable[223] = reinterpret_cast<void*>(FakeReleaseElements);
    g_envObj.vtable = g_jniVtable;
    g_vmVtable[4] = reinterpret_cast<void*>(FakeAttach);
    g_vmVtable[5] = reinterpret_cast<void*>(FakeDetach);
    g_vm.vtable = g_vmVtable;

    ALCdevice aopen{};
    CHECK(android_open_playback(&aopen, "Bogus") == 0xa004);
    CHECK(android_open_playback(&aopen, nullptr) == 0);
    CHECK(std::strcmp(aopen.DeviceName, "Android Default") == 0);
    CHECK(aopen.FmtChans == DevFmtStereo && aopen.FmtType == DevFmtShort);
    aopen.Frequency = 44100;
    aopen.UpdateSize = 1024;
    aopen.NumUpdates = 2;
    CHECK(android_start_playback(&aopen) == 1);
    // Let the thread mix a few buffers, then stop it.
    // (Sleep-poll: a bare busy loop finishes before the
    // mixer thread is scheduled under -O3.)
    for (int i = 0; i < 5000 && g_jniWriteCalls < 3; ++i)
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    android_stop_playback(&aopen);
    CHECK(g_jniWriteCalls >= 1);
    CHECK(g_mixFrames == 8192 / 2 / 4);  // minBuf/NumUpdates/(2ch*2B)
    android_close_playback(&aopen);
    CHECK(aopen.ExtraData == nullptr);
    alc_audiotrack_deinit();
    CHECK(cAudioTrack == nullptr);

    // ---- OpenSL fakes ----
    std::memset(g_slVtable, 0, sizeof(g_slVtable));
    g_slVtable[0] = reinterpret_cast<void*>(FakeRealize);
    g_slVtable[2] = reinterpret_cast<void*>(FakeCreateAudioPlayer);
    g_slVtable[3] = reinterpret_cast<void*>(FakeGetInterface);
    g_slVtable[6] = reinterpret_cast<void*>(FakeDestroy);
    g_slVtable[7] = reinterpret_cast<void*>(FakeCreateOutputMix);
    g_engineObj.vtable = g_slVtable;
    g_engineItf.vtable = g_slVtable;
    g_outputMix.vtable = g_slVtable;
    g_playerObj.vtable = g_slVtable;
    void* bqVtable[8] = {};
    bqVtable[0] = reinterpret_cast<void*>(FakeEnqueue);
    bqVtable[3] = reinterpret_cast<void*>(FakeRegisterCallback);
    g_bq.vtable = bqVtable;
    void* playVtable[8] = {};
    playVtable[0] = reinterpret_cast<void*>(FakeSetPlayState);
    g_play.vtable = playVtable;

    ALCdevice odev{};
    CHECK(opensl_open_playback(&odev, "Bogus") == 0xa004);
    CHECK(opensl_open_playback(&odev, nullptr) == 0);
    CHECK(std::strcmp(odev.DeviceName, "OpenSL") == 0);
    odev.Frequency = 22050;
    odev.UpdateSize = 512;
    odev.NumUpdates = 4;
    CHECK(opensl_reset_playback(&odev) == 1);
    CHECK(odev.Frequency == 44100 && odev.NumUpdates == 2);
    CHECK(odev.UpdateSize == (4 * (512 * 44100 / 22050)) / 2);
    CHECK(odev.FmtChans == DevFmtStereo && odev.FmtType == DevFmtShort);
    CHECK(opensl_start_playback(&odev) == 1);
    CHECK(g_registerCallbackCalls == 1);
    CHECK(g_callback == opensl_callback && g_callbackContext == &odev);
    CHECK(g_enqueueCalls == 2);  // NumUpdates
    CHECK(g_setPlayState == 3);
    int mixBefore = g_mixCalls;
    opensl_callback(&g_bq, &odev);
    CHECK(g_mixCalls == mixBefore + 1);
    CHECK(g_mixFrames == odev.UpdateSize);
    CHECK(g_enqueueCalls == 3);
    opensl_stop_playback(&odev);
    opensl_close_playback(&odev);
    CHECK(odev.ExtraData == nullptr);

    if (g_failures == 0)
        std::printf("all L36 tests passed\n");
    return g_failures ? 1 : 0;
}
