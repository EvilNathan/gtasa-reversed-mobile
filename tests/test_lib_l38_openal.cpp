// Host tests for L38_openal. Externals stubbed here only.
#include "../source/library/openal/L38AlEffects2.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
using namespace l38;

static int failures = 0;
#define CHECK(cond) do { if (!(cond)) { \
    printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); ++failures; } } while (0)
#define NEAR(a, b) (fabsf((a) - (b)) < 1e-4f)

// ---- stubs ----
static L38Context *gCtx = nullptr;
extern "C" {
bool TrapALError = false;
int LogLevel = 0;
float ZScale = 1.0f;
L38Context *GetContextRef() {
    if (gCtx) gCtx->refCount.fetch_add(1);
    return gCtx;
}
void ALCcontext_DecRef(L38Context *c) { if (c) c->refCount.fetch_sub(1); }
void InitializeCriticalSection(void *m) {
    pthread_mutex_init(static_cast<pthread_mutex_t *>(m), nullptr);
}
void al_print(const char *, const char *, const char *, ...) {}
static const char *gLayout = nullptr;
const char *L38ConfigLayoutValue(const char *) { return gLayout; }
void GetLerpedHrtfCoeffs(L38Device *, float, float, float, float *cl,
                         float *cr, int *dl, int *dr) {
    cl[0] = 0.5f; cr[0] = 0.25f; *dl = 0; *dr = 0;
}
void GetMovingHrtfCoeffs(L38Device *, float, float, float, float *cl,
                         float *cr, int *dl, int *dr) {
    cl[0] = 0.5f; cr[0] = 0.25f; *dl = 0; *dr = 0;
}
} // extern "C"

int main() {
    // error / extension / proc / enum
    L38Context ctx; ctx.extensionString = "AL_EXT_float32 ALC_EXT_EFX";
    gCtx = &ctx;
    alSetError(&ctx, 0xa001);
    alSetError(&ctx, 0xa002); // first wins
    CHECK(alGetError() == 0xa001);
    CHECK(alGetError() == 0);
    CHECK(alIsExtensionPresent("al_ext_float32") == 1);
    CHECK(alIsExtensionPresent("AL_EXT_float") == 0);
    CHECK(alIsExtensionPresent(nullptr) == 0);
    CHECK(alGetError() == 0xa003);
    gCtx = nullptr;
    CHECK(alGetError() == 0xa004);
    CHECK(alIsExtensionPresent("x") == 0);
    CHECK(alGetProcAddress("alGetError") != nullptr);
    CHECK(alGetProcAddress("nope") == nullptr);
    CHECK(alGetProcAddress(nullptr) == nullptr);
    CHECK(alGetEnumValue("ALC_TRUE") == 1);
    CHECK(alGetEnumValue("nope") == 0); // sentinel quirk
    CHECK(alGetEnumValue(nullptr) == 0);

    // thunk
    ThunkInit();
    unsigned id1 = 0, id2 = 0, id3 = 0;
    CHECK(NewThunkEntry(&id1) == 0 && id1 == 1);
    CHECK(NewThunkEntry(&id2) == 0 && id2 == 2); // grows
    FreeThunkEntry(id1);
    CHECK(NewThunkEntry(&id3) == 0 && id3 == 1); // reused
    FreeThunkEntry(9999); // out of range ignored
    ThunkExit();

    // ring buffer wrap + clamp
    L38RingBuffer *ring = CreateRingBuffer(sizeof(int), 4);
    CHECK(ring != nullptr);
    int in1[] = {1, 2, 3, 4, 5};
    WriteRingBuffer(ring, in1, 5); // clamped to 4
    CHECK(RingBufferSize(ring) == 4);
    int out4[4] = {};
    ReadRingBuffer(ring, out4, 3);
    CHECK(out4[0] == 1 && out4[2] == 3);
    int in2[] = {6, 7};
    WriteRingBuffer(ring, in2, 2); // wraps
    int out3[3] = {};
    ReadRingBuffer(ring, out3, 3);
    CHECK(out3[0] == 4 && out3[1] == 6 && out3[2] == 7);
    DestroyRingBuffer(ring);
    DestroyRingBuffer(nullptr);

    // thread
    L38Thread *t = StartThread([](void *a) {
        return (int)(intptr_t)a + 1;
    }, (void *)(intptr_t)41);
    CHECK(t != nullptr);
    CHECK(StopThread(t) == 42);
    CHECK(StarterFunc != nullptr);

    // panning init + angle gains
    L38Device dev; dev.fmtChannels = 0x1501; dev.frequency = 48000;
    aluInitPanning(&dev);
    CHECK(dev.numChan == 2 && dev.chanMap[0] == 0 && dev.chanMap[1] == 1);
    float gains[9] = {};
    ComputeAngleGains(&dev, gains, 0.0f, 0.0f, 1.0f);
    CHECK(NEAR(gains[0], 0.7071f) && NEAR(gains[1], 0.7071f));
    memset(gains, 0, sizeof(gains));
    ComputeAngleGains(&dev, gains, 3.1415927f, 3.1415927f, 0.5f);
    CHECK(NEAR(gains[0], 0.5f) && NEAR(gains[1], 0.5f)); // elevation>=pi
    L38Device mono; mono.fmtChannels = 0x1500;
    aluInitPanning(&mono);
    CHECK(mono.numChan == 1 && mono.chanMap[0] == 2);
    L38Device quad; quad.fmtChannels = 0x1503;
    gLayout = "fl=-10,fr=10,bl=-170,br=170";
    aluInitPanning(&quad);
    gLayout = nullptr;
    CHECK(quad.numChan == 4);
    CHECK(quad.chanAngles[0] < quad.chanAngles[3]); // sorted

    // echo
    L38EffectState *echo = EchoCreate();
    CHECK(echo && echo->process == EchoProcess);
    CHECK(EchoDeviceUpdate(echo, &dev) == 1);
    CHECK(echo->echo.size == 32768); // pow2 > 48000*(.207+.404)
    L38EffectProps props; props.echoDelay = 0.001f; props.echoLrDelay = 0;
    props.echoDamping = 0.5f; props.echoFeedback = 0.5f; props.echoPan = 0;
    props.gain = 1.0f;
    EchoUpdate(echo, &dev, &props);
    std::vector<float> ein(256, 0), eout(9 * 2048, 0);
    ein[0] = 1.0f;
    EchoProcess(echo, 256, ein.data(), eout.data());
    float peak = 0;
    for (float v : eout) peak = std::max(peak, fabsf(v));
    CHECK(peak > 0.0f);
    EchoProcess(echo, 0, ein.data(), eout.data()); // no-op
    EchoDestroy(echo);
    EchoDestroy(nullptr);

    // modulator
    L38EffectState *mod = ModulatorCreate();
    CHECK(ModulatorDeviceUpdate(mod, &dev) == 1);
    L38EffectProps mp; mp.modRate = 10; mp.modHighpass = 100;
    mp.modWaveform = 2; mp.gain = 1.0f;
    ModulatorUpdate(mod, &dev, &mp);
    CHECK(mod->mod.waveform == 2 && mod->mod.step > 1);
    mp.modWaveform = 7; ModulatorUpdate(mod, &dev, &mp);
    CHECK(mod->mod.waveform == 2); // >2 keeps old (quirk)
    std::vector<float> min(64, 1.0f), mout(9 * 2048, 0);
    ModulatorProcess(mod, 64, min.data(), mout.data());
    CHECK(mout[0] != 0.0f || mout[2048] != 0.0f);
    ModulatorDestroy(mod);

    // dedicated overwrite semantics
    L38EffectState *ded = DedicatedCreate();
    CHECK(DedicatedDeviceUpdate(ded, &dev) == 1);
    L38EffectProps dp; dp.type = 0x9000; dp.dedicatedGain = 2; dp.gain = 0.5f;
    DedicatedUpdate(ded, &dev, &dp);
    CHECK(NEAR(ded->ded.gains[3], 1.0f));
    std::vector<float> din(4, 0.25f), dout(9 * 2048, 9.0f);
    DedicatedProcess(ded, 4, din.data(), dout.data());
    CHECK(NEAR(dout[3 * 2048], 0.25f));
    CHECK(NEAR(dout[0], 0.0f)); // overwritten, not accumulated
    DedicatedDestroy(ded);

    // disconnect
    L38Device ddev; L38Context dctx; L38Source src;
    src.state = 0x1012; src.position = 123; src.fracOffset = 5;
    L38Source *srcs[] = {&src};
    dctx.sources = srcs; dctx.numSources = 1; ddev.contexts = &dctx;
    aluHandleDisconnect(&ddev);
    CHECK(ddev.connected == 0 && src.state == 0x1014);
    CHECK(src.positionSaved == 123 && src.fracOffset == 0);
    CHECK(dctx.numSources == 0);

    // calc params + mix + aluMixData
    L38Device mdev; mdev.fmtChannels = 0x1501; mdev.frequency = 48000;
    aluInitPanning(&mdev);
    std::vector<float> bufs[9];
    for (int ch = 0; ch < 9; ++ch) {
        bufs[ch].assign(2048, 0);
        mdev.mixBuffers[ch] = bufs[ch].data();
    }
    mdev.outChannels = 2;
    L38Context mctx; mctx.device = &mdev; mctx.distanceModel = 2;
    L38Source msrc; msrc.context = &mctx; msrc.state = 0x1012;
    msrc.pos[2] = -2.0f; // 2m ahead, inverse clamped -> gain 0.5
    std::vector<float> data(4800, 0.5f);
    msrc.data = data.data(); msrc.dataLength = (int)data.size();
    L38Source voice;
    CalcSourceParams(&voice, &msrc);
    CHECK(voice.directGains[0] > 0.3f && voice.directGains[0] < 0.4f);
    msrc.directGains[0] = voice.directGains[0];
    msrc.directGains[1] = voice.directGains[1];
    L38Source *msrcs[] = {&msrc};
    mctx.sources = msrcs; mctx.numSources = 1;
    mdev.contexts = &mctx;
    std::vector<float> outbuf(256 * 2, 0);
    aluMixData(&mdev, outbuf.data(), 256);
    CHECK(outbuf[0] > 0.1f && NEAR(outbuf[0], outbuf[1]));
    CHECK(msrc.position == 256);
    // non-attenuated: no distance falloff
    L38Source voice2;
    CalcNonAttnSourceParams(&voice2, &msrc);
    CHECK(voice2.directGains[0] > voice.directGains[0]);
    // MixSource stops at end
    msrc.position = 4790; msrc.looping = false;
    MixSource(&msrc, &mdev, 256);
    CHECK(msrc.state == 0x1014);

    // HRTF direct (both symbols)
    for (int variant = 0; variant < 2; ++variant) {
        L38HrtfVoice hv{}; L38HrtfDevice hd{};
        memset(&hv, 0, sizeof(hv)); memset(&hd, 0, sizeof(hd));
        std::vector<float> outL(2048, 0), outR(2048, 0), tail(2, 0);
        auto setPtr = [&](size_t off, void *p) {
            memcpy(hv.raw + off, &p, sizeof(p));
        };
        setPtr(0x00, outL.data()); setPtr(0x08, outR.data());
        setPtr(0x10, tail.data()); setPtr(0x2890, &hd);
        unsigned ir = 4;
        memcpy(hv.raw + 0x2880, &ir, 4);
        memcpy(hd.raw + 0x04, &ir, 4);
        float coeff = 0.5f;
        memcpy(hv.raw + 0x30, &coeff, 4); // chan0 tap0 L
        memcpy(hv.raw + 0x34, &coeff, 4); // chan0 tap0 R
        float hin[16] = {1.0f};
        if (variant == 0) MixDirect_Hrtf_C(&hv, hin, 0, 0, 16, 16);
        else MixDirect_Hrtf_SUFFIX(&hv, hin, 0, 0, 16, 16);
        float p = 0;
        for (float v : outL) p = std::max(p, fabsf(v));
        CHECK(p > 0.0f);
    }

    if (failures == 0) printf("ALL L38 TESTS PASSED\n");
    return failures ? 1 : 0;
}
