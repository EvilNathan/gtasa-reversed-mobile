// Host tests for UvAnimLinear (linear.cpp). No device, no game
// process. RwMatrixUpdate is the one external; a recording fake
// with the original mangled name stands in for it (it mirrors
// the real body: clear flag bits 0x20003, return the matrix).
#include <cmath>
#include <cstdio>
#include <cstring>

#include "../source/game/Animation/UvAnimLinear.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)
#define CHECK_F(a, b) CHECK(std::fabs((a) - (b)) < 0.0001f)

static int g_updateCalls = 0;
static RwMatrixTag* g_updateArg = nullptr;
RwMatrixTag* RwMatrixUpdate(RwMatrixTag* matrix) {
    ++g_updateCalls;
    g_updateArg = matrix;
    matrix->flags &= ~0x20003u;
    return matrix;
}

static RpUVAnimInterpKeyFrame Interp(const float uv[6]) {
    RpUVAnimInterpKeyFrame f{};
    std::memcpy(f.data.linear.uv, uv, sizeof(f.data.linear.uv));
    return f;
}
static RpUVAnimKeyFrame Anim(float time, const float uv[6]) {
    RpUVAnimKeyFrame f{};
    f.time = time;
    std::memcpy(f.data.linear.uv, uv, sizeof(f.data.linear.uv));
    return f;
}
static void CheckUv(const float* uv, const float want[6]) {
    for (int i = 0; i < 6; ++i)
        CHECK_F(uv[i], want[i]);
}

int main() {
    // Apply: rows/pos from uv, z components and at zeroed
    // (quirk), pads untouched, RwMatrixUpdate tail-called.
    {
        const float uv[6] = {1, 2, 3, 4, 5, 6};
        auto f = Interp(uv);
        RwMatrixTag m{};
        m.flags = 0xFFFFFFFFu;
        m.pad1 = m.pad2 = m.pad3 = 0xDEADBEEFu;
        m.at = {9, 9, 9};
        RpUVAnimLinearKeyFrameApply(&m, &f);
        CHECK_F(m.right.x, 1); CHECK_F(m.right.y, 2);
        CHECK_F(m.right.z, 0);
        CHECK_F(m.up.x, 3); CHECK_F(m.up.y, 4); CHECK_F(m.up.z, 0);
        CHECK_F(m.at.x, 0); CHECK_F(m.at.y, 0); CHECK_F(m.at.z, 0);
        CHECK_F(m.pos.x, 5); CHECK_F(m.pos.y, 6); CHECK_F(m.pos.z, 0);
        CHECK(m.flags == ~0x20003u); // cleared by the fake update
        CHECK(m.pad1 == 0xDEADBEEFu && m.pad2 == 0xDEADBEEFu &&
              m.pad3 == 0xDEADBEEFu);
        CHECK(g_updateCalls == 1 && g_updateArg == &m);
    }

    // Interpolate: anim frames in, interp frame out, alpha from
    // frame times; keyFrame pointers of out untouched.
    {
        const float a[6] = {0, 10, 20, 30, 40, 50};
        const float b[6] = {10, 20, 30, 40, 50, 60};
        auto in1 = Anim(1.0f, a);
        auto in2 = Anim(3.0f, b);
        RpUVAnimInterpKeyFrame out{};
        out.keyFrame1 = &in1;
        out.keyFrame2 = &in2;
        RpUVAnimLinearKeyFrameInterpolate(&out, &in1, &in2, 2.0f,
                                          nullptr);
        const float want[6] = {5, 15, 25, 35, 45, 55};
        CheckUv(out.data.linear.uv, want);
        CHECK(out.keyFrame1 == &in1 && out.keyFrame2 == &in2);
        // No clamp: time past in2 extrapolates (alpha 1.5).
        RpUVAnimLinearKeyFrameInterpolate(&out, &in1, &in2, 4.0f,
                                          nullptr);
        const float want2[6] = {15, 25, 35, 45, 55, 65};
        CheckUv(out.data.linear.uv, want2);
    }

    // Blend: alpha 0 / 0.25 / 1 over interp frames.
    {
        const float a[6] = {0, 4, 8, 12, 16, 20};
        const float b[6] = {8, 12, 16, 20, 24, 28};
        auto in1 = Interp(a);
        auto in2 = Interp(b);
        RpUVAnimInterpKeyFrame out{};
        RpUVAnimLinearKeyFrameBlend(&out, &in1, &in2, 0.25f);
        const float want[6] = {2, 6, 10, 14, 18, 22};
        CheckUv(out.data.linear.uv, want);
        RpUVAnimLinearKeyFrameBlend(&out, &in1, &in2, 0.0f);
        CheckUv(out.data.linear.uv, a);
        RpUVAnimLinearKeyFrameBlend(&out, &in1, &in2, 1.0f);
        CheckUv(out.data.linear.uv, b);
    }

    // Add: 2x2 multiply (in1 * in2) + translation add.
    {
        const float a[6] = {1, 2, 3, 4, 10, 20};
        const float b[6] = {5, 6, 7, 8, 1, 2};
        auto in1 = Interp(a);
        auto in2 = Interp(b);
        RpUVAnimInterpKeyFrame out{};
        RpUVAnimLinearKeyFrameAdd(&out, &in1, &in2);
        const float want[6] = {19, 22, 43, 50, 11, 22};
        CheckUv(out.data.linear.uv, want);
        // Identity on the right leaves in1 unchanged.
        const float id[6] = {1, 0, 0, 1, 0, 0};
        auto ident = Interp(id);
        RpUVAnimLinearKeyFrameAdd(&out, &in1, &ident);
        CheckUv(out.data.linear.uv, a);
    }

    // MulRecip, both frames at the anim layout: det = 2*1-0*0
    // = 2, recip 0.5. First row is the inverse-multiply row;
    // second row carries the in.uv[2]-twice quirk (here
    // in.uv[2] = 0, so it zeroes instead of keeping out row 2).
    {
        const float o[6] = {4, 6, 8, 10, 7, 9};
        const float i[6] = {2, 0, 0, 1, 3, 4};
        auto out = Anim(0.0f, o);
        auto in = Anim(0.0f, i);
        RpUVAnimLinearKeyFrameMulRecip(&out, &in);
        const float want[6] = {2, 3, 0, 0, 4, 5};
        CheckUv(out.data.linear.uv, want);
    }
    // MulRecip with in.uv[2] != 0 pins the quirk formula:
    // in = [1,2,3,4], det = 4-6 = -2, recip -0.5;
    // o0 = (4*4-8*2)*-0.5 = 0, o1 = (6*4-10*2)*-0.5 = -2,
    // o2 = -(4+8)*3*-0.5 = 18, o3 = -(6+10)*3*-0.5 = 24.
    {
        const float o[6] = {4, 6, 8, 10, 7, 9};
        const float i[6] = {1, 2, 3, 4, 1, 1};
        auto out = Anim(0.0f, o);
        auto in = Anim(0.0f, i);
        RpUVAnimLinearKeyFrameMulRecip(&out, &in);
        const float want[6] = {0, -2, 18, 24, 6, 8};
        CheckUv(out.data.linear.uv, want);
    }
    // MulRecip zero determinant: 2x2 untouched, translation
    // still subtracted.
    {
        const float o[6] = {4, 6, 8, 10, 7, 9};
        const float i[6] = {1, 1, 1, 1, 2, 3}; // det 0
        auto out = Anim(0.0f, o);
        auto in = Anim(0.0f, i);
        RpUVAnimLinearKeyFrameMulRecip(&out, &in);
        const float want[6] = {4, 6, 8, 10, 5, 6};
        CheckUv(out.data.linear.uv, want);
    }
    // MulRecip as the real caller drives it: `in` is an interp
    // frame, read shifted by one float. Interp uv = [2,0,0,1,
    // 3,4] with keyFrame2 = nullptr, so the anim-layout view
    // reads i = [0, 2, 0, 0, 1, 3] (high half of the null
    // pointer, then uv[0..4]); det = 0*0-2*0 = 0, so only the
    // shifted translation subtraction happens.
    {
        const float o[6] = {4, 6, 8, 10, 7, 9};
        const float iuv[6] = {2, 0, 0, 1, 3, 4};
        auto out = Anim(0.0f, o);
        auto in = Interp(iuv); // keyFrame1/2 null
        RpUVAnimLinearKeyFrameMulRecip(&out, &in);
        const float want[6] = {4, 6, 8, 10, 6, 6};
        CheckUv(out.data.linear.uv, want);
    }

    // DataInitFromMatrix: right/up/pos x/y, returns data,
    // other matrix fields ignored.
    {
        RwMatrixTag m{};
        m.right = {1, 2, 99};
        m.up = {3, 4, 99};
        m.at = {99, 99, 99};
        m.pos = {5, 6, 99};
        RpUVAnimLinearKeyFrameData data{};
        auto* ret =
            RpUVAnimLinearKeyFrameDataInitFromMatrix(&data, &m);
        CHECK(ret == &data);
        const float want[6] = {1, 2, 3, 4, 5, 6};
        CheckUv(data.uv, want);
    }

    if (failures == 0)
        std::printf("test_uv_anim_linear: all checks passed\n");
    return failures == 0 ? 0 : 1;
}
