// Host tests for CHandShaker (Core/HandShaker.cpp). Standalone
// main; build with HandShaker.cpp only -- the reversed externals
// (CMatrix::SetRotate/~CMatrix, CTimer::ms_fTimeStepNonClipped)
// get weak stubs below so real definitions win when linked into
// gtarev. rand() is seeded and replayed to predict exact draws.
#undef NDEBUG
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "../source/game/Core/HandShaker.h"
#include "../source/game/Core/Timer.h"

#define WEAK __attribute__((weak))
static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

// --- Weak stubs for reversed externals (real ones win if linked) ---
static float stub_rotate[3] = {0.0f, 0.0f, 0.0f};
static int stub_rotate_count = 0;
WEAK void CMatrix::SetRotate(float x, float y, float z) {
    stub_rotate[0] = x;
    stub_rotate[1] = y;
    stub_rotate[2] = z;
    ++stub_rotate_count;
}
WEAK CMatrix::~CMatrix() {}
WEAK float CTimer::ms_fTimeStepNonClipped = 0.0f;

static float Rand01() {
    return static_cast<float>(std::rand()) * 0x1p-31f;
}
static float Draw(float amp) { return std::fmaf(amp, Rand01(), 0.0f); }
static bool Near(float a, float b) { return std::fabs(a - b) < 1e-6f; }

// Replay of Process for the fixture below (timestep 1.0): returns
// true when the impulse gate fires for this seed. Caller seeds
// rand() before calling; consumes the same draws Process does.
static bool ReplayProcess(const CHandShaker& in, float vel[3],
                          float angle[3]) {
    const float span = in.m_fFactorMax - in.m_fFactorMin;
    float factor[3];
    for (int i = 0; i < 3; ++i) {
        factor[i] = std::fmaf(span,
                              std::fabs(in.m_aAngle[i] / in.m_aLimit[i]),
                              in.m_fFactorMin);
        const bool outward =
            (in.m_aAngle[i] > 0.0f && in.m_aVelocity[i] > 0.0f) ||
            ((in.m_aAngle[i] < 0.0f || std::isnan(in.m_aAngle[i])) &&
             !(in.m_aVelocity[i] >= 0.0f));
        if (outward)
            factor[i] *= in.m_aScale[i];
        vel[i] = in.m_aVelocity[i];
    }
    for (int i = 0; i < 3; ++i) {
        const float kick = factor[i] * Draw(in.m_aRandAmp[i]);
        vel[i] += in.m_aAngle[i] > 0.0f ? -kick : kick;
    }
    const float stepFactor = 20.0f / 33.333332f; // timestep 1.0
    const int32 impulseN = static_cast<int32>(
        stepFactor * static_cast<float>(in.m_nImpulseInterval));
    const float gate = static_cast<float>(std::rand() & 0xFFFF) *
                       0x1p-16f * static_cast<float>(impulseN - 1);
    const bool fired = static_cast<int32>(gate) == 1;
    if (fired) {
        for (int i = 0; i < 3; ++i)
            vel[i] += std::fmaf(
                -(in.m_fImpulseAmp + in.m_fImpulseAmp), Rand01(),
                in.m_fImpulseAmp);
    }
    for (int i = 0; i < 3; ++i) {
        float a = std::fmaf(stepFactor, vel[i], in.m_aAngle[i]);
        if (a > in.m_aLimit[i])
            a = in.m_aLimit[i];
        else if (!(a >= -in.m_aLimit[i]))
            a = -in.m_aLimit[i];
        angle[i] = a;
    }
    return fired;
}

static CHandShaker Fixture() {
    CHandShaker s;
    s.m_aAngle[0] = 0.01f;  s.m_aAngle[1] = -0.01f; s.m_aAngle[2] = 0.0f;
    s.m_aLimit[0] = 0.02f;  s.m_aLimit[1] = 0.02f;  s.m_aLimit[2] = 0.01f;
    s.m_aRandAmp[0] = 0.0002f; s.m_aRandAmp[1] = 0.0002f;
    s.m_aRandAmp[2] = 0.0001f;
    s.m_aVelocity[0] = 0.001f; s.m_aVelocity[1] = -0.001f;
    s.m_aVelocity[2] = 0.001f;
    s.m_aScale[0] = 1.3f;   s.m_aScale[1] = 1.3f;   s.m_aScale[2] = 1.4f;
    s.m_fField3C = 7.0f;
    s.m_fFactorMin = 0.3f;  s.m_fFactorMax = 1.0f;
    s.m_nImpulseInterval = 20;
    s.m_fImpulseAmp = 0.001f;
    return s;
}

int main() {
    // SetDefaults: exact field values, velocity replay, and the
    // untouched +0x3C / matrix.
    {
        CHandShaker s = Fixture();
        s.m_matrix.xx = 12345.0f;
        std::srand(42);
        const float expectVel[3] = {Draw(0.0002f), Draw(0.0002f),
                                    Draw(0.0001f)};
        std::srand(42);
        s.SetDefaults();
        CHECK(s.m_aAngle[0] == 0.0f && s.m_aAngle[1] == 0.0f &&
              s.m_aAngle[2] == 0.0f);
        CHECK(s.m_aLimit[0] == 0.02f && s.m_aLimit[1] == 0.02f &&
              s.m_aLimit[2] == 0.01f);
        CHECK(s.m_aRandAmp[0] == 0.0002f && s.m_aRandAmp[1] == 0.0002f &&
              s.m_aRandAmp[2] == 0.0001f);
        CHECK(s.m_aScale[0] == 1.3f && s.m_aScale[1] == 1.3f &&
              s.m_aScale[2] == 1.4f);
        CHECK(s.m_fFactorMin == 0.3f && s.m_fFactorMax == 1.0f);
        CHECK(s.m_nImpulseInterval == 20 && s.m_fImpulseAmp == 0.001f);
        for (int i = 0; i < 3; ++i)
            CHECK(s.m_aVelocity[i] == expectVel[i]);
        CHECK(s.m_fField3C == 7.0f);
        CHECK(s.m_matrix.xx == 12345.0f);
    }

    // Reset: angles zeroed, velocities redrawn from current amps,
    // everything else left alone.
    {
        CHandShaker s = Fixture();
        std::srand(7);
        const float expectVel[3] = {Draw(0.0002f), Draw(0.0002f),
                                    Draw(0.0001f)};
        std::srand(7);
        s.Reset();
        CHECK(s.m_aAngle[0] == 0.0f && s.m_aAngle[1] == 0.0f &&
              s.m_aAngle[2] == 0.0f);
        for (int i = 0; i < 3; ++i)
            CHECK(s.m_aVelocity[i] == expectVel[i]);
        CHECK(s.m_aLimit[0] == 0.02f && s.m_nImpulseInterval == 20);
    }

    // Process: exact replay, both impulse outcomes. Seeds are
    // searched so the test does not depend on one libc's sequence.
    CTimer::ms_fTimeStepNonClipped = 1.0f;
    for (int wantFired = 0; wantFired <= 1; ++wantFired) {
        bool covered = false;
        for (unsigned seed = 1; seed < 10000 && !covered; ++seed) {
            const CHandShaker in = Fixture();
            float expectVel[3], expectAngle[3];
            std::srand(seed);
            if (ReplayProcess(in, expectVel, expectAngle) !=
                (wantFired != 0))
                continue;
            covered = true;
            CHandShaker s = Fixture();
            stub_rotate_count = 0;
            std::srand(seed);
            s.Process(2.0f);
            for (int i = 0; i < 3; ++i) {
                CHECK(s.m_aVelocity[i] == expectVel[i]);
                CHECK(s.m_aAngle[i] == expectAngle[i]);
            }
            // SetRotate(angle * arg): recorded by the weak stub, or
            // visible in the matrix when the real one is linked
            // (zz = cos(x) * cos(y) there).
            if (stub_rotate_count > 0) {
                for (int i = 0; i < 3; ++i)
                    CHECK(stub_rotate[i] == expectAngle[i] * 2.0f);
            } else {
                CHECK(Near(s.m_matrix.zz,
                           std::cos(expectAngle[0] * 2.0f) *
                               std::cos(expectAngle[1] * 2.0f)));
            }
        }
        CHECK(covered);
    }

    // Clamping, incl. NaN angle -> -limit. Zero amps/interval keep
    // velocities exact; timestep 50 gives stepFactor ~30.
    {
        CHandShaker s = Fixture();
        s.m_aRandAmp[0] = s.m_aRandAmp[1] = s.m_aRandAmp[2] = 0.0f;
        s.m_nImpulseInterval = 0;
        s.m_fImpulseAmp = 0.0f;
        s.m_aAngle[0] = 0.0f;   s.m_aVelocity[0] = 1.0f;
        s.m_aAngle[1] = 0.0f;   s.m_aVelocity[1] = -1.0f;
        s.m_aAngle[2] = NAN;    s.m_aVelocity[2] = 0.0f;
        CTimer::ms_fTimeStepNonClipped = 50.0f;
        std::srand(1);
        s.Process(1.0f);
        CHECK(s.m_aAngle[0] == 0.02f);
        CHECK(s.m_aAngle[1] == -0.02f);
        CHECK(s.m_aAngle[2] == -0.01f);
    }

    // Step factor quantisation: zero / negative / NaN timestep all
    // give stepFactor 0, so angles survive integration unchanged.
    const float steps[3] = {0.0f, -3.0f, NAN};
    for (float step : steps) {
        CHandShaker s = Fixture();
        s.m_aRandAmp[0] = s.m_aRandAmp[1] = s.m_aRandAmp[2] = 0.0f;
        s.m_nImpulseInterval = 0;
        CTimer::ms_fTimeStepNonClipped = step;
        std::srand(3);
        s.Process(1.0f);
        CHECK(s.m_aAngle[0] == 0.01f && s.m_aAngle[1] == -0.01f &&
              s.m_aAngle[2] == 0.0f);
    }

    if (failures == 0)
        std::printf("test_hand_shaker: all checks passed\n");
    return failures == 0 ? 0 : 1;
}
