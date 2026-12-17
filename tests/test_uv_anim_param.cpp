// Host tests for UvAnimParam (param.cpp). No device, no game
// process. RwMatrixUpdate/Translate/Rotate and the pivot
// constants are already reversed/defined elsewhere in this
// repo (Renderer/RwMatrix.cpp, RpUvAnim.cpp), so the fakes
// below are weak recording fakes: the real definitions win
// when linked. No libc/libm/std::/new/delete/vtable/typeinfo
// stubs (atan2f/sinf/cosf are libm, used for real).
#undef NDEBUG
#include "../source/game/Animation/UvAnimParam.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)
#define CHECK_F(a, b) CHECK((a) > (b) - 0.001f && (a) < (b) + 0.001f)

static constexpr float kPi = 3.1415927410125732f;

// ---- weak recording fakes ----------------------------------------
enum RwOpCombineType : int32 {
    rwCOMBINEREPLACE = 0,
    rwCOMBINEPRECONCAT = 1,
    rwCOMBINEPOSTCONCAT = 2,
};

extern "C" {
extern __attribute__((weak)) const RwV3d rpUVAnimPivot = {-0.5f, -0.5f, 0.0f};
extern __attribute__((weak)) const RwV3d rpUVAnimInvPivot = {0.5f, 0.5f, 0.0f};
}

static std::vector<std::string> g_log;
static RwMatrixTag g_atUpdate;
static float g_rotateAngle = 0.0f;
static RwV3d g_rotateAxis = {};
static int g_lastCombine = -1;

__attribute__((weak)) RwMatrixTag* RwMatrixUpdate(RwMatrixTag* m) {
    g_log.push_back("update");
    g_atUpdate = *m;
    return m;
}
__attribute__((weak)) RwMatrixTag* RwMatrixTranslate(
    RwMatrixTag* m, const RwV3d* t, RwOpCombineType combine) {
    g_log.push_back("translate");
    g_lastCombine = combine;
    m->pos.x += t->x;
    m->pos.y += t->y;
    m->pos.z += t->z;
    return m;
}
__attribute__((weak)) RwMatrixTag* RwMatrixRotate(
    RwMatrixTag* m, const RwV3d* axis, float angle,
    RwOpCombineType combine) {
    g_log.push_back("rotate");
    g_lastCombine = combine;
    g_rotateAngle = angle;
    g_rotateAxis = *axis;
    // Real Z rotation (degrees) so DataInitFromMatrix field
    // extraction is exercised end to end.
    const float rad = angle * kPi / 180.0f;
    const float c = cosf(rad), s = sinf(rad);
    RwV3d* rows[4] = {&m->right, &m->up, &m->at, &m->pos};
    for (RwV3d* r : rows) {
        const float x = r->x, y = r->y;
        r->x = x * c - y * s;
        r->y = x * s + y * c;
    }
    return m;
}

static float& At(void* base, int32 offset) {
    return *reinterpret_cast<float*>(static_cast<char*>(base) +
                                     offset);
}

int main() {
    // ---- Apply: anim-layout read quirk + call order -----------
    {
        // Interp frame bytes: floats at 0x0C..0x24 distinct.
        // Apply must read theta=0x0C, s0=0x10, s1=0x14,
        // skew=0x18, x=0x1C, y=0x20 and ignore 0x24.
        alignas(8) char frame[0x28] = {};
        At(frame, 0x0C) = kPi / 2; // theta -> 90 degrees
        At(frame, 0x10) = 2.0f;    // s0
        At(frame, 0x14) = 3.0f;    // s1
        At(frame, 0x18) = 4.0f;    // skew
        At(frame, 0x1C) = 5.0f;    // x
        At(frame, 0x20) = 6.0f;    // y
        At(frame, 0x24) = 7.0f;    // never read
        RwMatrixTag m;
        std::memset(static_cast<void*>(&m), 0xAB, sizeof(m));
        g_log.clear();
        RpUVAnimParamKeyFrameApply(&m, frame);
        CHECK(g_log.size() == 4);
        CHECK(g_log[0] == "update" && g_log[1] == "translate" &&
              g_log[2] == "rotate" && g_log[3] == "translate");
        CHECK_F(g_atUpdate.right.x, 2.0f);
        CHECK_F(g_atUpdate.right.y, 4.0f);
        CHECK_F(g_atUpdate.right.z, 0.0f);
        CHECK_F(g_atUpdate.up.x, 0.0f);
        CHECK_F(g_atUpdate.up.y, 3.0f);
        CHECK_F(g_atUpdate.at.x, 0.0f);
        CHECK_F(g_atUpdate.at.z, 0.0f); // not identity
        CHECK_F(g_atUpdate.pos.x, 5.0f);
        CHECK_F(g_atUpdate.pos.y, 6.0f);
        CHECK_F(g_atUpdate.pos.z, 0.0f);
        CHECK_F(g_rotateAngle, 90.0f);
        CHECK_F(g_rotateAxis.z, 1.0f);
        CHECK(g_lastCombine == 2);
    }

    // ---- Interpolate: anim in, interp out, theta wrap ---------
    {
        RpUVAnimKeyFrame in1{}, in2{};
        in1.time = 1.0f;
        in2.time = 3.0f;
        // theta crosses +pi: 3.0 -> -3.0 wraps by +2pi.
        in1.data.param = {3.0f, 0.0f, 10.0f, 20.0f, 30.0f, 40.0f};
        in2.data.param = {-3.0f, 4.0f, 14.0f, 24.0f, 34.0f, 44.0f};
        RpUVAnimInterpKeyFrame out{};
        RpUVAnimParamKeyFrameInterpolate(&out, &in1, &in2, 2.0f,
                                         nullptr);
        const float delta = -6.0f + 2.0f * kPi;
        CHECK_F(out.data.param.theta, 3.0f + 0.5f * delta);
        CHECK_F(out.data.param.s0, 2.0f);
        CHECK_F(out.data.param.s1, 12.0f);
        CHECK_F(out.data.param.skew, 22.0f);
        CHECK_F(out.data.param.x, 32.0f);
        CHECK_F(out.data.param.y, 42.0f);
        // Exactly -pi delta: no wrap.
        in1.data.param.theta = 0.0f;
        in2.data.param.theta = -kPi;
        RpUVAnimParamKeyFrameInterpolate(&out, &in1, &in2, 3.0f,
                                         nullptr);
        CHECK_F(out.data.param.theta, -kPi);
        // Unclamped alpha.
        RpUVAnimParamKeyFrameInterpolate(&out, &in1, &in2, 5.0f,
                                         nullptr);
        CHECK_F(out.data.param.theta, -2.0f * kPi);
    }

    // ---- Blend: interp frames, wrap the other way -------------
    {
        RpUVAnimInterpKeyFrame in1{}, in2{}, out{};
        // theta -3.0 -> 3.0: delta 6 > pi, wraps by -2pi.
        in1.data.param = {-3.0f, 1.0f, 2.0f, 3.0f, 4.0f, 5.0f};
        in2.data.param = {3.0f, 3.0f, 4.0f, 5.0f, 6.0f, 7.0f};
        RpUVAnimParamKeyFrameBlend(&out, &in1, &in2, 0.25f);
        const float delta = 6.0f - 2.0f * kPi;
        CHECK_F(out.data.param.theta, -3.0f + 0.25f * delta);
        CHECK_F(out.data.param.s0, 1.5f);
        CHECK_F(out.data.param.y, 5.5f);
        // Exactly +pi delta: no wrap.
        in1.data.param.theta = 0.0f;
        in2.data.param.theta = kPi;
        RpUVAnimParamKeyFrameBlend(&out, &in1, &in2, 1.0f);
        CHECK_F(out.data.param.theta, kPi);
    }

    // ---- Add / MulRecip: empty, touch nothing ------------------
    {
        alignas(8) char buf[0x28];
        std::memset(buf, 0x5A, sizeof(buf));
        RpUVAnimParamKeyFrameAdd(buf, buf, buf);
        RpUVAnimParamKeyFrameMulRecip(buf, buf);
        for (char c : buf)
            CHECK(c == 0x5A);
        RpUVAnimParamKeyFrameAdd(nullptr, nullptr, nullptr);
        RpUVAnimParamKeyFrameMulRecip(nullptr, nullptr);
    }

    // ---- DataInitFromMatrix ------------------------------------
    {
        RwMatrixTag m{};
        m.right = {2.0f, 0.0f, 0.0f};
        m.up = {0.0f, 3.0f, 0.0f};
        m.at = {0.0f, 0.0f, 1.0f};
        m.pos = {0.5f, 0.5f, 0.0f};
        RpUVAnimParamKeyFrameData data{};
        g_log.clear();
        auto* ret = RpUVAnimParamKeyFrameDataInitFromMatrix(&data, &m);
        CHECK(ret == &data);
        CHECK(g_log.size() == 3 && g_log[0] == "translate" &&
              g_log[1] == "rotate" && g_log[2] == "translate");
        CHECK_F(data.theta, 0.0f);
        CHECK_F(g_rotateAngle, 0.0f);
        CHECK_F(data.s0, 2.0f);
        CHECK_F(data.s1, 3.0f);
        CHECK_F(data.skew, 0.0f);
        CHECK_F(data.x, 0.5f);
        CHECK_F(data.y, 0.5f);
        // 90-degree rotation: theta = atan2(-up.x, right.x).
        m.right = {0.0f, 2.0f, 0.0f};
        m.up = {-3.0f, 0.0f, 0.0f};
        m.pos = {0.5f, 0.5f, 0.0f};
        RpUVAnimParamKeyFrameDataInitFromMatrix(&data, &m);
        CHECK_F(data.theta, kPi / 2);
        CHECK_F(g_rotateAngle, -90.0f);
        CHECK_F(data.s0, 2.0f);
        CHECK_F(data.s1, 3.0f);
        CHECK_F(data.skew, 0.0f);
        CHECK_F(data.x, 0.5f);
        CHECK_F(data.y, 0.5f);
        CHECK(g_lastCombine == 2);
    }

    if (failures == 0)
        std::printf("test_uv_anim_param: all checks passed\n");
    return failures ? 1 : 0;
}
