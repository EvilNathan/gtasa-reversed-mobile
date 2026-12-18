// Host tests for StdKeyHAnim (stdkey_hanim.cpp). No device, no
// game process. The RwStream* externals are unmapped in the
// ledger, so recording fakes with the original mangled names
// stand in for them.
#include <cmath>
#include <cstdio>
#include <cstring>
#include <vector>

#include "../source/game/Animation/StdKeyHAnim.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)
#define CHECK_F(a, b) CHECK(std::fabs((a) - (b)) < 0.001f)

// ---- stream fakes: byte queue in, byte log out -------------------
static std::vector<unsigned char> g_in;
static size_t g_inPos = 0;
static std::vector<unsigned char> g_out;
static int g_failAtCall = -1; // 0-based call index to fail
static int g_calls = 0;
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
static void PushFloat(float v) {
    unsigned char b[4];
    std::memcpy(b, &v, 4);
    g_in.insert(g_in.end(), b, b + 4);
}
static void PushInt(int32 v) {
    unsigned char b[4];
    std::memcpy(b, &v, 4);
    g_in.insert(g_in.end(), b, b + 4);
}

static RpHAnimInterpFrame Interp(RtQuat q, RwV3d t) {
    RpHAnimInterpFrame f{};
    f.q = q;
    f.t = t;
    return f;
}

int main() {
    const float s = 0.70710678f; // sin/cos 45 degrees

    // Apply: identity quat (0,0,0,-1) under this convention,
    // pos copied, flags 3, pads untouched.
    {
        RwMatrixTag m{};
        m.pad1 = m.pad2 = m.pad3 = 0xDEADBEEF;
        auto f = Interp({0, 0, 0, -1}, {1, 2, 3});
        RpHAnimKeyFrameApply(&m, &f);
        CHECK_F(m.right.x, 1); CHECK_F(m.right.y, 0);
        CHECK_F(m.up.y, 1); CHECK_F(m.at.z, 1);
        CHECK_F(m.pos.x, 1); CHECK_F(m.pos.y, 2); CHECK_F(m.pos.z, 3);
        CHECK(m.flags == 3);
        CHECK(m.pad1 == 0xDEADBEEF && m.pad3 == 0xDEADBEEF);
    }
    // Apply: 90-degree rotation about z.
    {
        RwMatrixTag m{};
        auto f = Interp({0, 0, s, -s}, {0, 0, 0});
        RpHAnimKeyFrameApply(&m, &f);
        CHECK_F(m.right.x, 0); CHECK_F(m.right.y, -1);
        CHECK_F(m.up.x, 1); CHECK_F(m.up.y, 0);
        CHECK_F(m.at.z, 1);
    }

    // Blend halfway between identity and z-90: z-45, t lerped.
    {
        auto in1 = Interp({0, 0, 0, -1}, {0, 0, 0});
        auto in2 = Interp({0, 0, s, -s}, {2, 4, 6});
        RpHAnimInterpFrame out{};
        RpHAnimKeyFrameBlend(&out, &in1, &in2, 0.5f);
        CHECK_F(out.q.z, 0.38268343f);  // sin 22.5
        CHECK_F(out.q.w, -0.92387953f); // -cos 22.5
        CHECK_F(out.t.x, 1); CHECK_F(out.t.y, 2); CHECK_F(out.t.z, 3);
    }
    // Blend negative dot: in2 negated in place (quirk).
    {
        auto in1 = Interp({0, 0, 0, -1}, {0, 0, 0});
        auto in2 = Interp({0, 0, -s, s}, {0, 0, 0}); // same rot, flipped
        RpHAnimInterpFrame out{};
        RpHAnimKeyFrameBlend(&out, &in1, &in2, 0.5f);
        CHECK_F(in2.q.z, s); CHECK_F(in2.q.w, -s); // mutated
        CHECK_F(out.q.z, 0.38268343f);
    }
    // Blend near-identical (dot >= 0.999): plain lerp weights.
    {
        auto in1 = Interp({0, 0, 0, -1}, {0, 0, 0});
        auto in2 = Interp({0, 0, 0.01f, -0.99995f}, {0, 0, 0});
        RpHAnimInterpFrame out{};
        RpHAnimKeyFrameBlend(&out, &in1, &in2, 0.25f);
        CHECK_F(out.q.z, 0.0025f);
        CHECK_F(out.q.w, -0.9999875f);
    }

    // Interpolate: alpha from keyframe times.
    {
        RpHAnimKeyFrame k1{}, k2{};
        k1.time = 1.0f; k1.q = {0, 0, 0, -1}; k1.t = {0, 0, 0};
        k2.time = 3.0f; k2.q = {0, 0, s, -s}; k2.t = {4, 0, 0};
        RpHAnimInterpFrame out{};
        RpHAnimKeyFrameInterpolate(&out, &k1, &k2, 2.0f, nullptr);
        CHECK_F(out.q.z, 0.38268343f);
        CHECK_F(out.t.x, 2);
    }

    // Add: Hamilton product, w = a.w*b.w - dot(xyz) (fnmsub
    // @0x256FD4); the stored identity (0,0,0,-1) on the left
    // negates x/y/z and flips w's sign; t summed.
    {
        auto in1 = Interp({0, 0, 0, -1}, {1, 2, 3});
        auto in2 = Interp({0.1f, 0.2f, 0.3f, -0.9f}, {10, 20, 30});
        RpHAnimInterpFrame out{};
        RpHAnimKeyFrameAdd(&out, &in1, &in2);
        CHECK_F(out.q.x, -0.1f); CHECK_F(out.q.y, -0.2f);
        CHECK_F(out.q.z, -0.3f); CHECK_F(out.q.w, 0.9f);
        CHECK_F(out.t.x, 11); CHECK_F(out.t.z, 33);
    }

    // MulRecip: recip(in) * out with in == out rotation gives
    // identity (0,0,0,1); t subtracted. Zero in.q -> zero q
    // (documented deviation from uninitialised registers).
    {
        auto out = Interp({0, 0, s, -s}, {5, 5, 5});
        auto in = Interp({0, 0, s, -s}, {1, 2, 3});
        RpHAnimKeyFrameMulRecip(&out, &in);
        CHECK_F(out.q.x, 0); CHECK_F(out.q.z, 0);
        CHECK_F(out.q.w, 1);
        CHECK_F(out.t.x, 4); CHECK_F(out.t.y, 3); CHECK_F(out.t.z, 2);

        auto out2 = Interp({0, 0, s, -s}, {0, 0, 0});
        auto zero = Interp({0, 0, 0, 0}, {0, 0, 0});
        RpHAnimKeyFrameMulRecip(&out2, &zero);
        CHECK_F(out2.q.x, 0); CHECK_F(out2.q.w, 0);
    }

    // StreamRead: 36-byte records, prevOffset / 36 = index.
    {
        RpHAnimKeyFrame frames[2]{};
        RtAnimAnimation anim{};
        anim.numFrames = 2;
        anim.pFrames = frames;
        g_in.clear(); g_inPos = 0; g_calls = 0; g_failAtCall = -1;
        for (int i = 0; i < 2; ++i) {
            PushFloat(1.0f + i);            // time
            PushFloat(0); PushFloat(0);     // q.x q.y
            PushFloat(0); PushFloat(-1);    // q.z q.w
            PushFloat(7); PushFloat(8); PushFloat(9); // t
            PushInt(i == 0 ? 0 : 36);       // prev -> frame 0 / 1
        }
        CHECK(RpHAnimKeyFrameStreamRead(Stream(), &anim) == &anim);
        CHECK_F(frames[0].time, 1); CHECK_F(frames[1].time, 2);
        CHECK_F(frames[1].q.w, -1); CHECK_F(frames[1].t.z, 9);
        CHECK(frames[0].prevFrame == &frames[0]);
        CHECK(frames[1].prevFrame == &frames[1]);
        CHECK(g_inPos == 72);

        // Failure mid-stream returns null.
        g_inPos = 0; g_calls = 0; g_failAtCall = 1;
        CHECK(RpHAnimKeyFrameStreamRead(Stream(), &anim) == nullptr);
        g_failAtCall = -1;

        // numFrames < 1: no reads, returns animation.
        anim.numFrames = 0;
        g_calls = 0;
        CHECK(RpHAnimKeyFrameStreamRead(Stream(), &anim) == &anim);
        CHECK(g_calls == 0);
    }

    // StreamWrite: 0x20 reals + raw byte-difference prevOffset
    // (0x30 stride, quirk), returns 1; failure returns 0.
    {
        RpHAnimKeyFrame frames[2]{};
        frames[0].time = 1; frames[0].q = {0, 0, 0, -1};
        frames[0].t = {7, 8, 9}; frames[0].prevFrame = &frames[0];
        frames[1].time = 2; frames[1].q = {0, 0, 0, -1};
        frames[1].t = {7, 8, 9}; frames[1].prevFrame = &frames[1];
        RtAnimAnimation anim{};
        anim.numFrames = 2;
        anim.pFrames = frames;
        g_out.clear(); g_calls = 0; g_failAtCall = -1;
        void* r = RpHAnimKeyFrameStreamWrite(&anim, Stream());
        CHECK(r == reinterpret_cast<void*>(static_cast<uintptr_t>(1)));
        CHECK(g_out.size() == 72);
        int32 prev1 = -1;
        std::memcpy(&prev1, g_out.data() + 36 + 32, 4);
        CHECK(prev1 == 0x30); // raw bytes, NOT 36 (quirk)

        g_calls = 0; g_failAtCall = 0;
        CHECK(RpHAnimKeyFrameStreamWrite(&anim, Stream()) == nullptr);
        g_failAtCall = -1;
    }

    // StreamGetSize.
    {
        RtAnimAnimation anim{};
        anim.numFrames = 5;
        CHECK(RpHAnimKeyFrameStreamGetSize(&anim) == 180);
        anim.numFrames = 0;
        CHECK(RpHAnimKeyFrameStreamGetSize(&anim) == 0);
    }

    if (failures == 0)
        std::printf("test_std_key_hanim: all checks passed\n");
    return failures ? 1 : 0;
}
