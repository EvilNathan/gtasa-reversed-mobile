// Host tests for RtQuat (rtquat.cpp). No device, no game
// process. Externals are recording fakes with the original
// mangled names; _rwSqrt is faked with libm sqrtf (the target
// uses a table approximation, so tolerances are loose).
#include <cmath>
#include <cstdio>
#include <cstring>

#include "../source/game/Animation/RtQuat.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)
#define CHECK_F(a, b) CHECK(std::fabs((a) - (b)) < 0.001f)

// ---- fakes --------------------------------------------------------
static int g_errorCalls = 0;
static int32 g_lastErrorCode = 0;
static int32 g_setPluginID = -1;
static int32 g_setErrorCode = 0;

float _rwSqrt(float value) { return std::sqrt(value); }

float RwV3dNormalize(RwV3d* out, const RwV3d* in) {
    const float length =
        std::sqrt(in->x * in->x + in->y * in->y + in->z * in->z);
    const float inv = length > 0.0f ? 1.0f / length : 0.0f;
    out->x = in->x * inv;
    out->y = in->y * inv;
    out->z = in->z * inv;
    return length;
}

int32 _rwerror(int32 code, ...) {
    ++g_errorCalls;
    g_lastErrorCode = code;
    return code + 7; // distinct: must be what RwErrorSet sees
}

struct RwError {
    int32 pluginID;
    int32 errorCode;
};
void RwErrorSet(RwError* error) {
    g_setPluginID = error->pluginID;
    g_setErrorCode = error->errorCode;
}

// ---- helpers ------------------------------------------------------
static RwMatrixTag Matrix(RwV3d right, RwV3d up, RwV3d at) {
    RwMatrixTag m{};
    m.right = right;
    m.up = up;
    m.at = at;
    return m;
}

int main() {
    // ConvertFromMatrix: identity -> (0,0,0,1), returns 1.
    {
        RtQuat q{9, 9, 9, 9};
        RwMatrixTag m = Matrix({1, 0, 0}, {0, 1, 0}, {0, 0, 1});
        CHECK(RtQuatConvertFromMatrix(&q, &m) == 1);
        CHECK_F(q.x, 0.0f);
        CHECK_F(q.y, 0.0f);
        CHECK_F(q.z, 0.0f);
        CHECK_F(q.w, 1.0f);
    }
    // 90 deg about Z (trace = 1 > 0): q = (0,0,sin45,cos45).
    {
        RtQuat q{};
        RwMatrixTag m = Matrix({0, 1, 0}, {-1, 0, 0}, {0, 0, 1});
        CHECK(RtQuatConvertFromMatrix(&q, &m) == 1);
        CHECK_F(q.x, 0.0f);
        CHECK_F(q.y, 0.0f);
        CHECK_F(q.z, 0.70710678f);
        CHECK_F(q.w, 0.70710678f);
    }
    // 180 deg about X (trace -1, X dominant): q = (1,0,0,0).
    {
        RtQuat q{};
        RwMatrixTag m = Matrix({1, 0, 0}, {0, -1, 0}, {0, 0, -1});
        CHECK(RtQuatConvertFromMatrix(&q, &m) == 1);
        CHECK_F(q.x, 1.0f);
        CHECK_F(q.w, 0.0f);
    }
    // 180 deg about Y: q = (0,1,0,0). 180 about Z: (0,0,1,0);
    // the Z case also exercises the max == m22 tie going to Z.
    {
        RtQuat q{};
        RwMatrixTag m = Matrix({-1, 0, 0}, {0, 1, 0}, {0, 0, -1});
        RtQuatConvertFromMatrix(&q, &m);
        CHECK_F(q.y, 1.0f);
        CHECK_F(q.w, 0.0f);
        m = Matrix({-1, 0, 0}, {0, -1, 0}, {0, 0, 1});
        RtQuatConvertFromMatrix(&q, &m);
        CHECK_F(q.z, 1.0f);
        CHECK_F(q.w, 0.0f);
    }
    // Null arguments: return 0, no error report.
    {
        RtQuat q{};
        RwMatrixTag m{};
        g_errorCalls = 0;
        CHECK(RtQuatConvertFromMatrix(nullptr, &m) == 0);
        CHECK(RtQuatConvertFromMatrix(&q, nullptr) == 0);
        CHECK(g_errorCalls == 0);
    }

    // Rotate REPLACE: 90 deg about Z, axis normalised.
    {
        RtQuat q{9, 9, 9, 9};
        RwV3d axis{0, 0, 5};
        CHECK(RtQuatRotate(&q, &axis, 90.0f, rwCOMBINEREPLACE) ==
              &q);
        CHECK_F(q.x, 0.0f);
        CHECK_F(q.y, 0.0f);
        CHECK_F(q.z, 0.70710678f);
        CHECK_F(q.w, 0.70710678f);
    }
    // PRECONCAT (old x temp) vs POSTCONCAT (temp x old):
    // old = 90deg Z, temp = 90deg X.
    // old x temp = ( .5, .5, .5, .5); temp x old = (.5,-.5,.5,.5).
    {
        RwV3d axisX{1, 0, 0};
        RtQuat q{0, 0, 0.70710678f, 0.70710678f};
        RtQuatRotate(&q, &axisX, 90.0f, rwCOMBINEPRECONCAT);
        CHECK_F(q.x, 0.5f);
        CHECK_F(q.y, 0.5f);
        CHECK_F(q.z, 0.5f);
        CHECK_F(q.w, 0.5f);
        q = {0, 0, 0.70710678f, 0.70710678f};
        RtQuatRotate(&q, &axisX, 90.0f, rwCOMBINEPOSTCONCAT);
        CHECK_F(q.x, 0.5f);
        CHECK_F(q.y, -0.5f);
        CHECK_F(q.z, 0.5f);
        CHECK_F(q.w, 0.5f);
    }
    // Rotate errors: null -> 0x80000016, bad combine ->
    // 0x80000003, both return null, quat untouched on combine.
    {
        RtQuat q{1, 2, 3, 4};
        RwV3d axis{1, 0, 0};
        g_errorCalls = 0;
        CHECK(RtQuatRotate(nullptr, &axis, 1.0f,
                           rwCOMBINEREPLACE) == nullptr);
        CHECK(g_lastErrorCode ==
              static_cast<int32>(0x80000016u));
        CHECK(g_setPluginID == 0);
        CHECK(g_setErrorCode ==
              static_cast<int32>(0x80000016u) + 7);
        CHECK(RtQuatRotate(&q, &axis, 1.0f,
                           static_cast<RwOpCombineType>(3)) ==
              nullptr);
        CHECK(g_lastErrorCode ==
              static_cast<int32>(0x80000003u));
        CHECK(q.x == 1.0f && q.w == 4.0f);
        CHECK(g_errorCalls == 2);
    }

    // QueryRotate: 90 deg about Z.
    {
        RtQuat q{0, 0, 0.70710678f, 0.70710678f};
        RwV3d axis{};
        float angle = -1.0f;
        CHECK(RtQuatQueryRotate(&q, &axis, &angle) == &q);
        CHECK_F(axis.x, 0.0f);
        CHECK_F(axis.y, 0.0f);
        CHECK_F(axis.z, 1.0f);
        CHECK_F(angle, 90.0f);
    }
    // w < 0 flips axis and reports the short angle:
    // (0,0,sin135,cos135) is 270 deg about Z -> -Z, 90 deg.
    {
        RtQuat q{0, 0, 0.70710678f, -0.70710678f};
        RwV3d axis{};
        float angle = -1.0f;
        RtQuatQueryRotate(&q, &axis, &angle);
        CHECK_F(axis.z, -1.0f);
        CHECK_F(angle, 90.0f);
    }
    // Identity: zero axis (invSinHalf = 0 quirk), angle 0.
    {
        RtQuat q{0, 0, 0, 1};
        RwV3d axis{9, 9, 9};
        float angle = -1.0f;
        RtQuatQueryRotate(&q, &axis, &angle);
        CHECK_F(axis.x, 0.0f);
        CHECK_F(axis.y, 0.0f);
        CHECK_F(axis.z, 0.0f);
        CHECK_F(angle, 0.0f);
    }
    // QueryRotate null: error + null return.
    {
        RwV3d axis{};
        float angle = 0.0f;
        g_errorCalls = 0;
        CHECK(RtQuatQueryRotate(nullptr, &axis, &angle) ==
              nullptr);
        CHECK(g_lastErrorCode ==
              static_cast<int32>(0x80000016u));
        CHECK(g_errorCalls == 1);
    }

    // TransformVectors: 90 deg about Z maps X->Y, Y->-X, Z->Z.
    {
        RtQuat q{0, 0, 0.70710678f, 0.70710678f};
        RwV3d in[3] = {{1, 0, 0}, {0, 1, 0}, {0, 0, 1}};
        RwV3d out[3] = {};
        CHECK(RtQuatTransformVectors(out, in, 3, &q) == out);
        CHECK_F(out[0].x, 0.0f);
        CHECK_F(out[0].y, 1.0f);
        CHECK_F(out[1].x, -1.0f);
        CHECK_F(out[1].y, 0.0f);
        CHECK_F(out[2].z, 1.0f);
    }
    // Identity quat, count 0 / negative: nothing written.
    {
        RtQuat q{0, 0, 0, 1};
        RwV3d v{1, 2, 3};
        RwV3d out{9, 9, 9};
        RtQuatTransformVectors(&out, &v, 1, &q);
        CHECK_F(out.x, 1.0f);
        CHECK_F(out.y, 2.0f);
        CHECK_F(out.z, 3.0f);
        out = {9, 9, 9};
        RtQuatTransformVectors(&out, &v, 0, &q);
        RtQuatTransformVectors(&out, &v, -2, &q);
        CHECK(out.x == 9.0f && out.z == 9.0f);
    }
    // In-place quirk: out == in re-reads the overwritten
    // input for the coeff term, so the result is NOT the
    // rotated vector. 90deg Z, v=(1,0,0): partial = (0,1,0),
    // coeff = 0, so here it happens to stay (0,1,0); use
    // 180deg Z (q=(0,0,1,0), coeff=-1), v=(1,0,0):
    // partial = (0,0,0), then += -1 * (0,0,0) = (0,0,0),
    // whereas a correct rotation gives (-1,0,0).
    {
        RtQuat q{0, 0, 1, 0};
        RwV3d v{1, 0, 0};
        RtQuatTransformVectors(&v, &v, 1, &q);
        CHECK_F(v.x, 0.0f);
        CHECK_F(v.y, 0.0f);
        CHECK_F(v.z, 0.0f);
    }

    // Modulus: 3-4-0-0 -> 5; identity -> 1.
    {
        RtQuat q{3, 4, 0, 0};
        CHECK_F(RtQuatModulus(&q), 5.0f);
        q = {0, 0, 0, 1};
        CHECK_F(RtQuatModulus(&q), 1.0f);
    }

    if (failures == 0) {
        std::printf("test_rt_quat: all checks passed\n");
        return 0;
    }
    std::printf("test_rt_quat: %d failures\n", failures);
    return 1;
}
