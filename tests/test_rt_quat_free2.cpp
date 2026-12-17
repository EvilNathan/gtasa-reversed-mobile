// Host tests for RtQuatFree2 (rtquat.cpp statics, reversed,
// not device-verified). _rwSqrt is already reversed elsewhere:
// weak recording stub (libm sqrtf; target table approximation
// is looser, hence tolerances). No libc/libm/std:: stubs.
#include <cmath>
#include <cstdio>

#include "../source/game/Animation/RtQuatFree2.h"

static int failures = 0;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,     \
                        #cond);                                    \
            ++failures;                                            \
        }                                                          \
    } while (0)
#define CHECK_F(a, b) CHECK(std::fabs((a) - (b)) < 0.001f)

static int g_sqrtCalls;
static float g_sqrtArg;
__attribute__((weak)) float _rwSqrt(float value) {
    ++g_sqrtCalls;
    g_sqrtArg = value;
    return std::sqrt(value);
}

static RwMatrixTag Matrix(RwV3d right, RwV3d up, RwV3d at) {
    RwMatrixTag m{};
    m.right = right;
    m.up = up;
    m.at = at;
    return m;
}

int main() {
    // 180 deg about X: q=(1,0,0,0), root arg = 1-(-1-1)+1 = 4,
    // returns quat itself (DWARF RtQuat*).
    {
        RtQuat q{9, 9, 9, 9};
        RwMatrixTag m = Matrix({1, 0, 0}, {0, -1, 0}, {0, 0, -1});
        g_sqrtCalls = 0;
        CHECK(QuatFromXDiagDomMatrix(&q, &m) == &q);
        CHECK(g_sqrtCalls == 1);
        CHECK_F(g_sqrtArg, 4.0f);
        CHECK_F(q.x, 1.0f);
        CHECK_F(q.y, 0.0f);
        CHECK_F(q.z, 0.0f);
        CHECK_F(q.w, 0.0f);
    }
    // 180 deg about Y: q=(0,1,0,0).
    {
        RtQuat q{9, 9, 9, 9};
        RwMatrixTag m = Matrix({-1, 0, 0}, {0, 1, 0}, {0, 0, -1});
        CHECK(QuatFromYDiagDomMatrix(&q, &m) == &q);
        CHECK_F(q.x, 0.0f);
        CHECK_F(q.y, 1.0f);
        CHECK_F(q.z, 0.0f);
        CHECK_F(q.w, 0.0f);
    }
    // 180 deg about Z: q=(0,0,1,0).
    {
        RtQuat q{9, 9, 9, 9};
        RwMatrixTag m = Matrix({-1, 0, 0}, {0, -1, 0}, {0, 0, 1});
        CHECK(QuatFromZDiagDomMatrix(&q, &m) == &q);
        CHECK_F(q.x, 0.0f);
        CHECK_F(q.y, 0.0f);
        CHECK_F(q.z, 1.0f);
        CHECK_F(q.w, 0.0f);
    }
    // Generic off-diagonals pin every term/sign. X: root =
    // sqrt(0.6-(0.1+0.2)+1)=sqrt(1.3), scale=0.5/root.
    {
        RtQuat q{};
        RwMatrixTag m = Matrix({0.6f, 0.3f, -0.2f},
                               {0.5f, 0.1f, 0.4f},
                               {0.7f, -0.6f, 0.2f});
        QuatFromXDiagDomMatrix(&q, &m);
        const float root = std::sqrt(1.3f);
        const float s = 0.5f / root;
        CHECK_F(q.x, 0.5f * root);
        CHECK_F(q.w, s * (0.4f - (-0.6f)));
        CHECK_F(q.y, s * (0.3f + 0.5f));
        CHECK_F(q.z, s * (-0.2f + 0.7f));
    }
    // Y: root = sqrt(0.6-(0.2+0.1)+1)=sqrt(1.3).
    {
        RtQuat q{};
        RwMatrixTag m = Matrix({0.1f, 0.5f, -0.6f},
                               {-0.2f, 0.6f, 0.4f},
                               {0.7f, 0.3f, 0.2f});
        QuatFromYDiagDomMatrix(&q, &m);
        const float root = std::sqrt(1.3f);
        const float s = 0.5f / root;
        CHECK_F(q.y, 0.5f * root);
        CHECK_F(q.w, s * (0.7f - (-0.6f)));
        CHECK_F(q.z, s * (0.4f + 0.3f));
        CHECK_F(q.x, s * (-0.2f + 0.5f));
    }
    // Z: root = sqrt(0.6-(0.1+0.2)+1)=sqrt(1.3).
    {
        RtQuat q{};
        RwMatrixTag m = Matrix({0.1f, 0.5f, -0.2f},
                               {-0.6f, 0.2f, 0.3f},
                               {0.7f, 0.4f, 0.6f});
        QuatFromZDiagDomMatrix(&q, &m);
        const float root = std::sqrt(1.3f);
        const float s = 0.5f / root;
        CHECK_F(q.z, 0.5f * root);
        CHECK_F(q.w, s * (0.5f - (-0.6f)));
        CHECK_F(q.x, s * (0.7f + (-0.2f)));
        CHECK_F(q.y, s * (0.4f + 0.3f));
    }
    // Quirk: no dominant-diagonal guard — identity through X
    // gives root sqrt(0)=0, scale inf, NaN components (0*inf).
    {
        RtQuat q{};
        RwMatrixTag m = Matrix({1, 0, 0}, {0, 1, 0}, {0, 0, 1});
        QuatFromXDiagDomMatrix(&q, &m);
        CHECK_F(q.x, 0.0f);
        CHECK(std::isnan(q.w) && std::isnan(q.y) &&
              std::isnan(q.z));
    }

    if (failures == 0)
        std::printf("test_rt_quat_free2: all pass\n");
    return failures ? 1 : 0;
}
