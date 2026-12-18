// Host tests for L38_openal. Externals stubbed here only.
#include "../source/library/openal/L38AlEffects2.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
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
float ConeScale = 1.0f;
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
void GetLerpedHrtfCoeffs(const MixHrtf *, float, float, float gain,
                         float (*coeffs)[2], unsigned *delays) {
    coeffs[0][0] = 0.5f * gain; coeffs[0][1] = 0.25f * gain;
    delays[0] = delays[1] = 0;
}
int GetMovingHrtfCoeffs(const MixHrtf *, float, float, float gain, float,
                        int, float (*coeffs)[2], unsigned *delays,
                        float (*coeffStep)[2], int *delayStep) {
    coeffs[0][0] = 0.5f * gain; coeffs[0][1] = 0.25f * gain;
    coeffStep[0][0] = coeffStep[0][1] = 0;
    delays[0] = delays[1] = 0; delayStep[0] = delayStep[1] = 0;
    return 7;
}
void Resample_copy32_C(const float *in, unsigned, unsigned, float *out,
                       unsigned samples) {
    memcpy(out, in, (samples + 1) * sizeof(float));
}
void Resample_point32_C(const float *in, unsigned frac, unsigned inc,
                        float *out, unsigned samples) {
    unsigned idx = 0;
    for (unsigned i = 0; i <= samples; ++i) {
        out[i] = in[idx]; unsigned sum = frac + inc;
        idx += sum >> 14; frac = sum & 0x3fff;
    }
}
void Resample_lerp32_C(const float *in, unsigned frac, unsigned inc,
                       float *out, unsigned samples) {
    unsigned idx = 0;
    for (unsigned i = 0; i <= samples; ++i) {
        float mu = (float)frac / 16384.0f;
        out[i] = in[idx] + mu * (in[idx + 1] - in[idx]);
        unsigned sum = frac + inc; idx += sum >> 14; frac = sum & 0x3fff;
    }
}
void Resample_cubic32_C(const float *in, unsigned frac, unsigned inc,
                        float *out, unsigned samples) {
    Resample_lerp32_C(in, frac, inc, out, samples);
}
void MixDirect_C(const MixDirectParams *params, const float *in, unsigned chan,
                 unsigned outPos, unsigned bufferSize, unsigned samples) {
    for (int c = 0; c < 9; ++c) {
        float gain = params->gains[chan][c];
        if (gain < 1e-5f) continue;
        if (outPos == 0) params->clickRemoval[c] -= gain * in[0];
        for (unsigned i = 0; i < samples; ++i)
            params->outBuffer[c][outPos + i] += gain * in[i];
        if (outPos + samples == bufferSize)
            params->pendingClicks[c] += gain * in[samples];
    }
}
void MixSend_C(const MixSendParams *params, const float *in, unsigned outPos,
               unsigned bufferSize, unsigned samples) {
    if (params->gain < 1e-5f) return;
    float *wet = reinterpret_cast<float *>(
        reinterpret_cast<char *>(params->slot) + 0x100);
    float *click = reinterpret_cast<float *>(
        reinterpret_cast<char *>(params->slot) + 0x2100);
    float *pending = reinterpret_cast<float *>(
        reinterpret_cast<char *>(params->slot) + 0x2104);
    if (outPos == 0) *click -= params->gain * in[0];
    for (unsigned i = 0; i < samples; ++i)
        wet[outPos + i] += params->gain * in[i];
    if (outPos + samples == bufferSize) *pending += params->gain * in[samples];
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
    ComputeAngleGains(&dev, 0.0f, 0.0f, 1.0f, gains);
    CHECK(NEAR(gains[0], 0.7071f) && NEAR(gains[1], 0.7071f));
    memset(gains, 0, sizeof(gains));
    ComputeAngleGains(&dev, 3.1415927f, 3.1415927f, 0.5f, gains);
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

    // disconnect (DWARF layout)
    {
        auto ddev = std::make_unique<MixDevice>();
        auto dctx = std::make_unique<MixContext>();
        auto src = std::make_unique<MixSourceState>();
        memset(ddev.get(), 0, sizeof(MixDevice));
        memset(dctx.get(), 0, sizeof(MixContext));
        memset(src.get(), 0, sizeof(MixSourceState));
        ddev->connected = 1;
        src->state = 0x1012; src->buffersInQueue = 3;
        src->positionSamples = 123; src->positionFraction = 5;
        MixSourceState *srcs[] = {src.get()};
        dctx->activeSources = srcs; dctx->activeSourceCount = 1;
        ddev->contextList = dctx.get();
        aluHandleDisconnect(ddev.get());
        CHECK(ddev->connected == 0 && src->state == 0x1014);
        CHECK(src->buffersPlayed == 3 && src->positionSamples == 0);
        CHECK(src->positionFraction == 0 && dctx->activeSourceCount == 0);
    }

    // calc params + mix + aluMixData (DWARF mixer)
    {
        auto mdev = std::make_unique<MixDevice>();
        auto mctx = std::make_unique<MixContext>();
        auto lis = std::make_unique<MixListener>();
        auto msrc = std::make_unique<MixSourceState>();
        memset(mdev.get(), 0, sizeof(MixDevice));
        memset(mctx.get(), 0, sizeof(MixContext));
        memset(lis.get(), 0, sizeof(MixListener));
        memset(msrc.get(), 0, sizeof(MixSourceState));
        mdev->frequency = 48000; mdev->fmtChans = 0x1501;
        mdev->fmtType = 0x1406; mdev->numChan = 2;
        mdev->speaker2Chan[0] = 0; mdev->speaker2Chan[1] = 1;
        mdev->speakerAngle[0] = -1.57079637f;
        mdev->speakerAngle[1] = 1.57079637f;
        mdev->channelOffsets[0] = 0; mdev->channelOffsets[1] = 1;
        for (int i = 2; i < 9; ++i) mdev->channelOffsets[i] = -1;
        MixBackendFuncs funcs{};
        funcs.lock = [](MixDevice *) {};
        funcs.unlock = [](MixDevice *) {};
        mdev->funcs = &funcs;
        lis->gain = 1; lis->metersPerUnit = 1;
        lis->forward[2] = -1; lis->up[1] = 1;
        lis->params.matrix[0] = lis->params.matrix[5] =
            lis->params.matrix[10] = lis->params.matrix[15] = 1;
        mctx->listener = lis.get(); mctx->device = mdev.get();
        mctx->distanceModel = 0xd002; mctx->dopplerFactor = 1;
        mctx->dopplerVelocity = 1; mctx->speedOfSound = 343.3f;
        std::vector<float> data(4800, 0.5f);
        MixBuffer buffer{}; memset(&buffer, 0, sizeof(buffer));
        buffer.data = data.data(); buffer.frequency = 48000;
        buffer.sampleLen = 4800; buffer.fmtChannels = 0x1500;
        buffer.fmtType = 0x1406; buffer.loopEnd = 4800;
        MixBufferItem item{&buffer, nullptr, nullptr};
        msrc->pitch = 1; msrc->gain = 1; msrc->maxGain = 1;
        msrc->innerAngle = 360; msrc->outerAngle = 360;
        msrc->refDistance = 1; msrc->maxDistance = 1e9f;
        msrc->rollOffFactor = 1; msrc->position[2] = -2;
        msrc->orientation[2] = -1; msrc->dopplerFactor = 1;
        msrc->resampler = 1; msrc->sourceType = 0x1028;
        msrc->state = 0x1012; msrc->queue = &item;
        msrc->buffersInQueue = 1; msrc->numChannels = 1;
        msrc->sampleSize = 4; msrc->directGain = 1; msrc->directGainHF = 1;
        CalcSourceParams(msrc.get(), mctx.get());
        CHECK(msrc->params.step == 0x4000);
        CHECK(msrc->params.direct.gains[0][0] > 0.3f &&
              msrc->params.direct.gains[0][0] < 0.4f);
        float calcGain = msrc->params.direct.gains[0][0];
        MixSourceState *msrcs[] = {msrc.get()};
        mctx->activeSources = msrcs; mctx->activeSourceCount = 1;
        mdev->contextList = mctx.get();
        std::vector<float> outbuf(256 * 2, 0);
        aluMixData(mdev.get(), outbuf.data(), 256);
        CHECK(outbuf[0] > 0.1f && NEAR(outbuf[0], outbuf[1]));
        CHECK(msrc->positionSamples == 256);
        CalcNonAttnSourceParams(msrc.get(), mctx.get());
        CHECK(msrc->params.direct.gains[0][0] > calcGain);
        msrc->positionSamples = 4790; msrc->looping = 0;
        MixSource(msrc.get(), mdev.get(), 256);
        CHECK(msrc->state == 0x1014);
    }

    // HRTF direct (both symbols), DirectParams layout
    for (int variant = 0; variant < 2; ++variant) {
        auto voice = std::make_unique<MixDirectParams>();
        auto state = std::make_unique<MixHrtfState>();
        memset(voice.get(), 0, sizeof(MixDirectParams));
        memset(state.get(), 0, sizeof(MixHrtfState));
        static float dry[9][2048];
        static float click[9], pending[9];
        memset(dry, 0, sizeof(dry)); memset(click, 0, sizeof(click));
        memset(pending, 0, sizeof(pending));
        voice->outBuffer = dry;
        voice->clickRemoval = click;
        voice->pendingClicks = pending;
        voice->hrtf.state = state.get();
        voice->hrtf.params.irSize = 4;
        voice->hrtf.params.coeffs[0][0][0] = 0.5f;
        voice->hrtf.params.coeffs[0][0][1] = 0.5f;
        float hin[17] = {1.0f};
        if (variant == 0) MixDirect_Hrtf_C(voice.get(), hin, 0, 0, 16, 16);
        else MixDirect_Hrtf_SUFFIX(voice.get(), hin, 0, 0, 16, 16);
        float p = 0;
        for (float v : dry[0]) p = std::max(p, fabsf(v));
        CHECK(p > 0.0f);
    }

    if (failures == 0) printf("ALL L38 TESTS PASSED\n");
    return failures ? 1 : 0;
}
