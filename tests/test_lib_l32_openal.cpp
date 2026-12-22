// Tes host L32_openal — stub eksternal di sini saja.
#include "../source/library/openal/L32Alc.h"
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>

extern "C" {
// LogLevel/LogFile/CPUCapFlags/ConeScale/ZScale/DefaultResampler/
// EmulateEAXReverb/ReverbBoost/DisabledEffects/g_mob_configGlobals
// dan tabel enumeration/alcFunctions kini didefinisikan di
// L32Alc.cpp sendiri (revstor + tabel alc). Stub duplikat di sini
// membuat link CMake gagal multiple-definition, dan dengan
// --allow-multiple-definition jadi split-global: -O3 di L32Alc
// mengasumsikan isi tabel definisinya sendiri
// (alcFunctions[0]="alcCreateContext") padahal yang terikat stub
// tes, sehingga alcGetProcAddress/alcGetEnumValue gagal.
// Jangan stub ulang simbol-simbol itu.
unsigned char TrapALError = 0;
int RTPrioLevel = 0;
// Batch66: LoadedHrtfs kini didefinisikan L32Alc.cpp
// sendiri; stub duplikat di sini multiple-definition.
// ThunkInit/ThunkExit milik L38; target CMake tes ini hanya
// test+L32Alc.cpp, jadi stub di sini dengan semantik orig
// ThunkInit 0x2f95cc (disasm ab39a4ce): nolkan ThunkLock 0x14,
// ThunkArraySize=1, ThunkArray=calloc(1,4). Tanpa stub, alc_init
// memanggil simbol tak ter-resolve yang diabaikan linker
// (--unresolved-symbols=ignore-in-object-files) -> lompat ke
// alamat 0, segfault di alc_init.
unsigned char ThunkLock[0x14] = {};
unsigned int ThunkArraySize = 0;
void *ThunkArray = nullptr;
void ThunkInit() {
    memset(ThunkLock, 0, sizeof(ThunkLock));
    ThunkArraySize = 1;
    ThunkArray = calloc(1, sizeof(int));
}
void ThunkExit() {
    free(ThunkArray);
    ThunkArray = nullptr;
    ThunkArraySize = 0;
}
static int slIidPlay = 0;
const void *SL_IID_PLAY = &slIidPlay;
void al_print(const char *, const char *, const char *, ...) {}
static int hrtfObj = 0;
const Hrtf *GetHrtf(ALCdevice *) { return (const Hrtf *)&hrtfObj; }
void ReleaseALSources(ALCcontext *) {}
void ReleaseALAuxiliaryEffectSlots(ALCcontext *) {}
void ReleaseALBuffers(ALCdevice *) {}
void ReleaseALEffects(ALCdevice *) {}
void ReleaseALFilters(ALCdevice *) {}
static int initEffectCalls = 0, initSlotCalls = 0, initializeCalls = 0, loadPresetCalls = 0;
static ALenum initSlotRet = 0, initializeRet = 0;
static void fakeStateDestroy(void *s) { free(s); }
ALenum InitEffect(void *effect) { initEffectCalls++; *(ALenum *)effect = 0; return 0; }
ALenum InitEffectSlot(ALeffectslot *slot) {
    initSlotCalls++;
    if (initSlotRet) { *(void **)((char *)slot + 0xf0) = nullptr; return initSlotRet; }
    void *state = calloc(1, 0x20);
    *(void **)state = (void *)fakeStateDestroy;
    *(void **)((char *)slot + 0xf0) = state;
    return 0;
}
ALenum InitializeEffect(ALCdevice *, ALeffectslot *, const void *) { initializeCalls++; return initializeRet; }
void LoadReverbPreset(const char *, void *) { loadPresetCalls++; }
const char *GetConfigValue(const char *, const char *, const char *def) { return def; }
void aluInitPanning(ALCdevice *) {}
static int mixCalls = 0;
void aluMixData(ALCdevice *, ALvoid *buffer, ALsizei samples) {
    mixCalls++;
    memset(buffer, 0, samples);
}
// Tabel alcFunctions L32 menunjuk alGenBuffers (milik L34). Tanpa
// stub ini, link melawan libgtarev.a menarik L34 dan cascade-nya
// sampai global ctor game (CMenuManager -> Fx_c::SetFxQuality
// menulis [null+0xa4]) yang segfault sebelum main. Stub cukup:
// tes ini tidak memanggil alGenBuffers.
void alGenBuffers(int, unsigned int *) {}
}

// backend palsu
static int startPlaybackCalls = 0, resetCalls = 0, captureAvail = 4;
// Open* return ALCenum (0 sukses), TERAMATI disasm ab39a4ce
// alcOpenDevice 0x2fd860.
static ALCenum fakeOpen(ALCdevice *dev, const ALCchar *) {
    dev->DeviceName = strdup("Fake Device");
    return ALC_NO_ERROR;
}
static int closeCalls = 0;
static void fakeClose(ALCdevice *) { closeCalls++; }
static ALCboolean fakeReset(ALCdevice *dev) { resetCalls++; return null_reset_playback(dev); }
static void fakeStart(ALCdevice *) { startPlaybackCalls++; }
static void fakeStartCapture(ALCdevice *) {}
static void fakeStopCapture(ALCdevice *) {}
static ALCenum fakeCaptureSamples(ALCdevice *, ALCvoid *buf, ALCuint n) { memset(buf, 0x5a, n); return 0; }
static ALCuint fakeAvail(ALCdevice *) { return captureAvail; }
static void fakeStop(ALCdevice *) {}
// Urutan BackendFuncs DWARF: Open/Close/Reset/Start/StopPlayback,
// Open/Close/Start/StopCapture, CaptureSamples, AvailableSamples,
// Lock, Unlock, GetLatency.
static BackendFuncs fakeFuncs = {fakeOpen, fakeClose, fakeReset, fakeStart, fakeStop,
                                 fakeOpen, fakeClose, fakeStartCapture, fakeStopCapture,
                                 fakeCaptureSamples, fakeAvail, ALCdevice_LockDefault,
                                 ALCdevice_UnlockDefault, ALCdevice_GetLatencyDefault};
static ALCboolean fakeProbe(int) {
    AppendAllDevicesList("Fake Device");
    AppendCaptureDeviceList("Fake Capture");
    return ALC_TRUE;
}
static Backend fakeBackend = {"fake", &fakeFuncs, nullptr, fakeProbe};
extern "C" {
extern Backend *BackendList[8];
extern Backend *PlaybackBackend;
extern Backend *CaptureBackend;
extern Backend *BackendLoopback;
}

int main() {
    BackendList[0] = &fakeBackend;
    BackendList[1] = nullptr;
    PlaybackBackend = &fakeBackend;
    CaptureBackend = &fakeBackend;
    BackendLoopback = &fakeBackend;
    alc_init();
    // format helpers
    assert(strcmp(DevFmtTypeString(DevFmtFloat), "Float") == 0);
    assert(strcmp(DevFmtTypeString((DevFmtType)0x9999), "(unknown type)") == 0);
    assert(strcmp(DevFmtChannelsString(DevFmtX51Side), "5.1 Side") == 0);
    assert(strcmp(DevFmtChannelsString(DevFmtRear), "(unknown channels)") == 0);
    assert(BytesFromDevFmt(DevFmtShort) == 2 && BytesFromDevFmt((DevFmtType)1) == 0);
    assert(ChannelsFromDevFmt(DevFmtX71) == 8 && ChannelsFromDevFmt(DevFmtRear) == 0);

    // channel order
    ALCdevice *dev = alcOpenDevice(nullptr);
    assert(dev && strcmp(dev->DeviceName, "Fake Device") == 0);
    // DefaultEffect.type==0: asli melewati default slot sama sekali
    assert(dev->DefaultSlot == nullptr && initSlotCalls == 0 && initializeCalls == 0);
    *(ALenum *)DefaultEffect = 1;
    ALCdevice *dev2 = alcOpenDevice(nullptr);
    assert(dev2 && dev2->DefaultSlot ==
           (ALeffectslot *)((char *)dev2 + sizeof(ALCdevice)));
    assert(initSlotCalls == 1 && initializeCalls == 1);
    assert(alcCloseDevice(dev2) == ALC_TRUE); // DecRef: Destroy state
    // Batch37: DecRef ref->0 memanggil ClosePlayback backend
    // (orig 0x2f9f18); rev lama melewatkannya.
    assert(closeCalls == 1);
    initializeRet = 0xa005;
    ALCdevice *dev3 = alcOpenDevice(nullptr);
    assert(dev3 && dev3->DefaultSlot == nullptr); // gagal effect: device tetap buka
    assert(alcCloseDevice(dev3) == ALC_TRUE);
    initializeRet = 0; initSlotRet = 0xa005;
    ALCdevice *dev4 = alcOpenDevice(nullptr);
    assert(dev4 && dev4->DefaultSlot == nullptr && initializeCalls == 2);
    assert(alcCloseDevice(dev4) == ALC_TRUE);
    initSlotRet = 0; *(ALenum *)DefaultEffect = 0;
    assert(alcGetDeviceReferenceCount(dev) == 1);
    dev->FmtChans = DevFmtX51;
    for (int i = 0; i < 9; i++) dev->ChannelOffsets[i] = (ALuint)-1;
    SetDefaultChannelOrder(dev);
    assert(dev->ChannelOffsets[FrontCenter] == 4 && dev->ChannelOffsets[LFE] == 5);
    assert(dev->ChannelOffsets[BackLeft] == 2);
    for (int i = 0; i < 9; i++) dev->ChannelOffsets[i] = (ALuint)-1;
    SetDefaultWFXChannelOrder(dev);
    assert(dev->ChannelOffsets[FrontCenter] == 2 && dev->ChannelOffsets[BackLeft] == 4);
    dev->FmtChans = DevFmtStereo;
    // Batch37: kedua SetDefault*ChannelOrder preset SEMUA 9
    // offset ke -1 dulu (orig 0x2f9bf0/0x2f9cf0), bukan hanya
    // slot yang diisi formatnya.
    for (int i = 0; i < 9; i++) dev->ChannelOffsets[i] = 0xDEAD0000u + i;
    SetDefaultWFXChannelOrder(dev);
    assert(dev->ChannelOffsets[FrontLeft] == 0 &&
           dev->ChannelOffsets[FrontRight] == 1);
    for (int i = 2; i < 9; i++)
        assert(dev->ChannelOffsets[i] == (ALuint)-1);
    dev->FmtChans = (DevFmtChannels)0x9999;
    for (int i = 0; i < 9; i++) dev->ChannelOffsets[i] = 0xDEAD0000u + i;
    SetDefaultChannelOrder(dev);
    for (int i = 0; i < 9; i++)
        assert(dev->ChannelOffsets[i] == (ALuint)-1);
    dev->FmtChans = DevFmtStereo;

    // HRTF MOB
    assert(alcDeviceEnableHrtfMOB(dev, ALC_TRUE) == ALC_TRUE);
    assert(dev->Hrtf && dev->ex.EnableHrtf == 1);
    assert(AudioSetHRTF(dev, ALC_FALSE) == ALC_TRUE && dev->ex.EnableHrtf == 0);

    // context lifecycle
    ALCint attrs[] = {ALC_FREQUENCY, 48000, ALC_STEREO_SOURCES, 4, 0};
    ALCcontext *ctx = alcCreateContext(dev, attrs);
    assert(ctx && dev->Frequency == 48000 && dev->NumStereoSources == 4);
    assert(startPlaybackCalls >= 1);
    assert(alcGetContextsDevice(ctx) == dev);
    assert(alcMakeContextCurrent(ctx) == ALC_TRUE);
    assert(alcGetCurrentContext() == ctx && alcGetThreadContext() == nullptr);
    assert(GetContextRef() == ctx);
    ALCcontext_DecRef(ctx); // ref GetContextRef
    assert(alcSetThreadContext(ctx) == ALC_TRUE);
    assert(alcGetThreadContext() == ctx);
    alcSuspendContext(ctx);
    alcProcessContext(ctx);
    alcDestroyContext(ctx);
    assert(alcGetCurrentContext() == nullptr);

    // queries
    ALCint vals[16] = {};
    alcGetIntegerv(dev, ALC_MAJOR_VERSION, 1, vals); assert(vals[0] == 1);
    alcGetIntegerv(dev, ALC_ATTRIBUTES_SIZE, 1, vals); assert(vals[0] == 13);
    alcGetIntegerv(dev, ALC_ALL_ATTRIBUTES, 13, vals);
    assert(vals[0] == ALC_FREQUENCY && vals[12] == 0);
    alcGetIntegerv(nullptr, ALC_FREQUENCY, 1, vals);
    assert(alcGetError(nullptr) == ALC_INVALID_DEVICE);
    assert(strcmp(alcGetString(nullptr, ALC_DEVICE_SPECIFIER), "OpenAL Soft") == 0);
    assert(strstr(alcGetString(dev, ALC_EXTENSIONS), "ALC_EXT_EFX") != nullptr);
    assert(alcIsExtensionPresent(dev, "ALC_EXT_EFX") == ALC_TRUE);
    assert(alcIsExtensionPresent(dev, "ALC_EXT_EF") == ALC_FALSE);
    assert(alcGetProcAddress(dev, "alcGetString") != nullptr);
    assert(alcGetEnumValue(dev, "ALC_FREQUENCY") == 0x1007);
    assert(alcGetError(dev) == ALC_NO_ERROR);

    // loopback
    ALCdevice *lb = alcLoopbackOpenDeviceSOFT(nullptr);
    assert(lb && lb->Type == Loopback);
    assert(alcIsRenderFormatSupportedSOFT(lb, 44100, DevFmtStereo, DevFmtShort) == ALC_TRUE);
    assert(alcIsRenderFormatSupportedSOFT(lb, 100, DevFmtStereo, DevFmtShort) == ALC_FALSE);
    ALCint lbAttrs[] = {ALC_FREQUENCY, 44100, ALC_FORMAT_CHANNELS_SOFT, DevFmtStereo,
                        ALC_FORMAT_TYPE_SOFT, DevFmtShort, 0};
    ALCcontext *lbCtx = alcCreateContext(lb, lbAttrs);
    assert(lbCtx);
    char buf[64];
    alcRenderSamplesSOFT(lb, buf, sizeof(buf));
    assert(mixCalls == 1);
    alcDestroyContext(lbCtx);
    assert(alcCloseDevice(lb) == ALC_TRUE);

    // capture
    ALCdevice *cap = alcCaptureOpenDevice(nullptr, 44100, 0x1101, 4096);
    assert(cap && cap->Type == Capture && cap->FmtChans == DevFmtMono);
    alcCaptureStart(cap);
    assert(cap->Flags & 0x80000000u);
    alcGetIntegerv(cap, ALC_CAPTURE_SAMPLES, 1, vals); assert(vals[0] == 4);
    memset(buf, 0, sizeof(buf));
    // Batch42 (disasm 0x2FF574): avail<samples -> ALC_INVALID_VALUE
    // tanpa CaptureSamples, BUKAN clamp ke AvailableSamples=4.
    alcCaptureSamples(cap, buf, 16);
    assert(buf[0] == 0 && buf[4] == 0);
    assert(alcGetError(cap) == ALC_INVALID_VALUE);
    alcCaptureSamples(cap, buf, 4); // pas avail: sukses
    assert((unsigned char)buf[0] == 0x5a && (unsigned char)buf[3] == 0x5a &&
           buf[4] == 0);
    assert(alcGetError(cap) == ALC_NO_ERROR);
    alcCaptureStop(cap);
    assert(!(cap->Flags & 0x80000000u));
    assert(alcCaptureCloseDevice(cap) == ALC_TRUE);

    assert(alcCloseDevice(dev) == ALC_TRUE);
    assert(alcCloseDevice(dev) == ALC_FALSE); // sudah tidak di list
    alcGetError(nullptr);
    alc_cleanup();
    printf("test_lib_l32_openal OK\n");
    return 0;
}
