// Host tests for UvAnimStdKey (stdkey.cpp). No device, no game
// process. Recording fakes with the original mangled names stand
// in for the stream/custom-data/DataInitFromMatrix externals and
// the two interpolator-info globals.
#include <cmath>
#include <cstdio>
#include <cstring>
#include <vector>

#include "../source/game/Animation/UvAnimStdKey.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)
#define CHECK_F(a, b) CHECK(std::fabs((a) - (b)) < 0.0001f)

// ---- globals + DataInitFromMatrix fakes --------------------------
extern "C" {
RtAnimInterpolatorInfo _rpUVAnimLinearInterpolatorInfo{};
RtAnimInterpolatorInfo _rpUVAnimParamInterpolatorInfo{};
}
static int g_linearCalls = 0, g_paramCalls = 0;
static bool g_linearReturnsNull = false;
RpUVAnimLinearKeyFrameData* RpUVAnimLinearKeyFrameDataInitFromMatrix(
    RpUVAnimLinearKeyFrameData* data, const RwMatrixTag* matrix) {
    ++g_linearCalls;
    data->uv[0] = matrix->right.x;
    data->uv[5] = matrix->pos.y;
    return g_linearReturnsNull ? nullptr : data;
}
RpUVAnimParamKeyFrameData* RpUVAnimParamKeyFrameDataInitFromMatrix(
    RpUVAnimParamKeyFrameData* data, const RwMatrixTag* matrix) {
    ++g_paramCalls;
    data->theta = matrix->right.x;
    data->y = matrix->pos.y;
    return data;
}

// ---- custom-data fakes -------------------------------------------
static _rpUVAnimCustomData g_custom{};
static bool g_customReadFails = false, g_customWriteFails = false;
static const _rpUVAnimCustomData* g_customWriteArg = nullptr;
_rpUVAnimCustomData* _rpUVAnimCustomDataStreamRead(RwStream*) {
    return g_customReadFails ? nullptr : &g_custom;
}
const _rpUVAnimCustomData* _rpUVAnimCustomDataStreamWrite(
    const _rpUVAnimCustomData* customData, RwStream*) {
    g_customWriteArg = customData;
    return g_customWriteFails ? nullptr : customData;
}
int32 _rpUVAnimCustomDataStreamGetSize(const _rpUVAnimCustomData*) {
    return 0x40;
}

// ---- stream fakes: byte queue in, byte log out -------------------
static std::vector<unsigned char> g_in, g_out;
static size_t g_inPos = 0;
static int g_failAtCall = -1, g_calls = 0;
static RwStream* FakeRead(void* data, uint32 length) {
    if (g_calls++ == g_failAtCall || g_inPos + length > g_in.size())
        return nullptr;
    std::memcpy(data, g_in.data() + g_inPos, length);
    g_inPos += length;
    return reinterpret_cast<RwStream*>(static_cast<uintptr_t>(1));
}
static RwStream* FakeWrite(const void* data, uint32 length) {
    if (g_calls++ == g_failAtCall)
        return nullptr;
    const auto* bytes = static_cast<const unsigned char*>(data);
    g_out.insert(g_out.end(), bytes, bytes + length);
    return reinterpret_cast<RwStream*>(static_cast<uintptr_t>(1));
}
RwStream* RwStreamReadReal(RwStream*, float* data, uint32 length) {
    return FakeRead(data, length);
}
RwStream* RwStreamReadInt32(RwStream*, int32* data, uint32 length) {
    return FakeRead(data, length);
}
RwStream* RwStreamWriteReal(RwStream*, const float* data,
                            uint32 length) {
    return FakeWrite(data, length);
}
RwStream* RwStreamWriteInt32(RwStream*, const int32* data,
                             uint32 length) {
    return FakeWrite(data, length);
}
static RwStream* Stream() {
    return reinterpret_cast<RwStream*>(static_cast<uintptr_t>(1));
}
static void PushInt(int32 v) {
    unsigned char b[4];
    std::memcpy(b, &v, 4);
    g_in.insert(g_in.end(), b, b + 4);
}
static void PushFrame(float time, float first, int32 prevIndex) {
    float reals[7] = {time, first, 2, 3, 4, 5, 6};
    const auto* b = reinterpret_cast<const unsigned char*>(reals);
    g_in.insert(g_in.end(), b, b + sizeof(reals));
    PushInt(prevIndex);
}
static void ResetStream() {
    g_in.clear();
    g_out.clear();
    g_inPos = 0;
    g_calls = 0;
    g_failAtCall = -1;
    g_customReadFails = g_customWriteFails = false;
}

int main() {
    _rpUVAnimLinearInterpolatorInfo.typeID = 0x1C0;
    _rpUVAnimParamInterpolatorInfo.typeID = 0x1C1;
    RwMatrixTag matrix{};
    matrix.right = {7, 0, 0};
    matrix.pos = {0, 9, 0};
    RtAnimInterpolatorInfo info{};
    RtAnimAnimation anim{};
    anim.interpInfo = &info;
    RpUVAnimKeyFrame prev{}, frame{};

    // Init linear: prev/time stored, linear init only, returns
    // nullptr (quirk).
    info.typeID = 0x1C0;
    CHECK(RpUVAnimKeyFrameInit(&anim, &frame, &prev, 1.5f,
                               &matrix) == nullptr);
    CHECK(frame.prevFrame == &prev);
    CHECK_F(frame.time, 1.5f);
    CHECK(g_linearCalls == 1 && g_paramCalls == 0);
    CHECK_F(frame.data.linear.uv[0], 7);
    CHECK_F(frame.data.linear.uv[5], 9);

    // Init param.
    info.typeID = 0x1C1;
    CHECK(RpUVAnimKeyFrameInit(&anim, &frame, nullptr, 2.5f,
                               &matrix) == nullptr);
    CHECK(frame.prevFrame == nullptr);
    CHECK_F(frame.time, 2.5f);
    CHECK(g_linearCalls == 1 && g_paramCalls == 1);
    CHECK_F(frame.data.param.theta, 7);
    CHECK_F(frame.data.param.y, 9);

    // Init unknown type: prev/time still stored, no data init.
    info.typeID = 0x1234;
    CHECK(RpUVAnimKeyFrameInit(&anim, &frame, &prev, 3.5f,
                               &matrix) == nullptr);
    CHECK(frame.prevFrame == &prev);
    CHECK_F(frame.time, 3.5f);
    CHECK(g_linearCalls == 1 && g_paramCalls == 1);

    // Init linear returning null falls through to the param
    // check, which does not match a linear typeID.
    info.typeID = 0x1C0;
    g_linearReturnsNull = true;
    CHECK(RpUVAnimKeyFrameInit(&anim, &frame, &prev, 0.0f,
                               &matrix) == nullptr);
    CHECK(g_linearCalls == 2 && g_paramCalls == 1);
    g_linearReturnsNull = false;

    // StreamRead success: header discarded (any value), custom
    // data installed, time/data + prev index per frame, pad24
    // untouched.
    {
        ResetStream();
        PushInt(0x77777777);
        PushFrame(0.5f, 10, 0);
        PushFrame(1.0f, 20, 0);
        RpUVAnimKeyFrame frames[2]{};
        frames[0].pad24 = frames[1].pad24 = 0xDEADBEEFu;
        anim.numFrames = 2;
        anim.pFrames = frames;
        anim.customData = nullptr;
        CHECK(RpUVAnimKeyFrameStreamRead(Stream(), &anim) == &anim);
        CHECK(anim.customData == &g_custom);
        CHECK_F(frames[0].time, 0.5f);
        CHECK_F(frames[0].data.linear.uv[0], 10);
        CHECK_F(frames[0].data.linear.uv[5], 6);
        CHECK(frames[0].prevFrame == &frames[0]); // index 0
        CHECK_F(frames[1].time, 1.0f);
        CHECK_F(frames[1].data.linear.uv[0], 20);
        CHECK(frames[1].prevFrame == &frames[0]);
        CHECK(frames[0].pad24 == 0xDEADBEEFu &&
              frames[1].pad24 == 0xDEADBEEFu);
        CHECK(g_inPos == g_in.size());
    }
    // StreamRead prev index is an index, not a byte offset.
    {
        ResetStream();
        PushInt(0);
        PushFrame(0.0f, 1, 1);
        RpUVAnimKeyFrame frames[2]{};
        anim.numFrames = 1;
        anim.pFrames = frames;
        CHECK(RpUVAnimKeyFrameStreamRead(Stream(), &anim) == &anim);
        CHECK(frames[0].prevFrame == &frames[1]);
    }
    // StreamRead numFrames < 1: header + custom still consumed.
    {
        ResetStream();
        PushInt(42);
        anim.numFrames = 0;
        anim.customData = nullptr;
        CHECK(RpUVAnimKeyFrameStreamRead(Stream(), &anim) == &anim);
        CHECK(anim.customData == &g_custom);
        CHECK(g_inPos == 4);
    }
    // StreamRead failures: header, custom, frame reals, prev
    // index. Custom data stays installed on a frame failure.
    {
        RpUVAnimKeyFrame frames[1]{};
        anim.numFrames = 1;
        anim.pFrames = frames;
        ResetStream();
        PushInt(0);
        PushFrame(0.0f, 1, 0);
        g_failAtCall = 0;
        anim.customData = nullptr;
        CHECK(RpUVAnimKeyFrameStreamRead(Stream(), &anim) ==
              nullptr);
        CHECK(anim.customData == nullptr);

        ResetStream();
        PushInt(0);
        g_customReadFails = true;
        CHECK(RpUVAnimKeyFrameStreamRead(Stream(), &anim) ==
              nullptr);

        ResetStream();
        PushInt(0);
        PushFrame(0.0f, 1, 0);
        g_failAtCall = 1; // frame reals (custom fake is no call)
        anim.customData = nullptr;
        CHECK(RpUVAnimKeyFrameStreamRead(Stream(), &anim) ==
              nullptr);
        CHECK(anim.customData == &g_custom); // quirk

        ResetStream();
        PushInt(0);
        PushFrame(0.0f, 1, 0);
        g_failAtCall = 2; // prev index
        CHECK(RpUVAnimKeyFrameStreamRead(Stream(), &anim) ==
              nullptr);
    }

    // StreamWrite success: zero header, custom block, per frame
    // 28 real bytes + prev index. Null prevFrame goes through
    // the logical-shift multiply (garbage, not negative).
    {
        ResetStream();
        RpUVAnimKeyFrame frames[2]{};
        frames[0].time = 0.5f;
        frames[0].data.linear.uv[0] = 10;
        frames[0].prevFrame = nullptr;
        frames[1].time = 1.0f;
        frames[1].data.linear.uv[0] = 20;
        frames[1].prevFrame = &frames[0];
        anim.numFrames = 2;
        anim.pFrames = frames;
        anim.customData = &g_custom;
        CHECK(RpUVAnimKeyFrameStreamWrite(&anim, Stream()) == 1);
        CHECK(g_customWriteArg == &g_custom);
        CHECK(g_out.size() == 4 + 2 * 32);
        int32 header, prev0, prev1;
        float time0, uv0;
        std::memcpy(&header, g_out.data(), 4);
        std::memcpy(&time0, g_out.data() + 4, 4);
        std::memcpy(&uv0, g_out.data() + 8, 4);
        std::memcpy(&prev0, g_out.data() + 4 + 28, 4);
        std::memcpy(&prev1, g_out.data() + 4 + 32 + 28, 4);
        CHECK(header == 0);
        CHECK_F(time0, 0.5f);
        CHECK_F(uv0, 10);
        const uint64 diff = uint64(0) -
            reinterpret_cast<uintptr_t>(frames);
        CHECK(prev0 == static_cast<int32>(
                           static_cast<uint32>(diff >> 3) *
                           0xCCCCCCCDu));
        CHECK(prev1 == 0);
    }
    // StreamWrite round-trips a prev index of 1.
    {
        ResetStream();
        RpUVAnimKeyFrame frames[2]{};
        frames[0].prevFrame = &frames[1];
        anim.numFrames = 1;
        anim.pFrames = frames;
        CHECK(RpUVAnimKeyFrameStreamWrite(&anim, Stream()) == 1);
        int32 prevIndex;
        std::memcpy(&prevIndex, g_out.data() + 4 + 28, 4);
        CHECK(prevIndex == 1);
    }
    // StreamWrite numFrames < 1 still writes header + custom.
    {
        ResetStream();
        anim.numFrames = 0;
        CHECK(RpUVAnimKeyFrameStreamWrite(&anim, Stream()) == 1);
        CHECK(g_out.size() == 4);
    }
    // StreamWrite failures: header, custom, reals, prev index.
    {
        RpUVAnimKeyFrame frames[1]{};
        anim.numFrames = 1;
        anim.pFrames = frames;
        ResetStream();
        g_failAtCall = 0;
        CHECK(RpUVAnimKeyFrameStreamWrite(&anim, Stream()) == 0);
        ResetStream();
        g_customWriteFails = true;
        CHECK(RpUVAnimKeyFrameStreamWrite(&anim, Stream()) == 0);
        ResetStream();
        g_failAtCall = 1; // frame reals
        CHECK(RpUVAnimKeyFrameStreamWrite(&anim, Stream()) == 0);
        ResetStream();
        g_failAtCall = 2; // prev index
        CHECK(RpUVAnimKeyFrameStreamWrite(&anim, Stream()) == 0);
    }

    // StreamGetSize: custom (0x40) + 32/frame + 4 header.
    anim.customData = &g_custom;
    anim.numFrames = 3;
    CHECK(RpUVAnimKeyFrameStreamGetSize(&anim) == 0x40 + 96 + 4);
    anim.numFrames = 0;
    CHECK(RpUVAnimKeyFrameStreamGetSize(&anim) == 0x40 + 4);
    anim.numFrames = -1;
    CHECK(RpUVAnimKeyFrameStreamGetSize(&anim) == 0x40 - 32 + 4);

    if (failures == 0)
        std::printf("test_uv_anim_std_key: all checks passed\n");
    return failures == 0 ? 0 : 1;
}
