// Host tests for CEntitySeekPosCalculatorRadiusAngleOffset
// (source/game/Task/EntitySeekPosCalculatorRadiusAngleOffset.cpp).
// Link with EntitySeekPosCalculator.cpp (the reversed base,
// for its vtable/typeinfo) — no other production TU. The
// reversed externals CGeneral::GetRadianAngleBetweenPoints,
// CGeneral::LimitRadianAngle and
// CPedGeometryAnalyser::ComputeClearTarget are not linked
// here; the weak stubs below record their arguments (and the
// clear-target stub writes a shifted copy to the out vector),
// proving the computed point reaches the caller only through
// that callee and that LimitRadianAngle runs twice. No vptr
// asserts. Reversed != verified: these tests pin the
// behaviour read from the disassembly, not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <limits>

#include "game/Core/Entity.h"
#include "game/Core/General.h"
#include "game/Peds/PedGeometryAnalyser.h"
#include "game/Task/EntitySeekPosCalculatorRadiusAngleOffset.h"

#define CHECK(x) assert(x)

namespace {

int g_getCalls = 0;
float g_getArgs[4] = {0.0f, 0.0f, 0.0f, 0.0f};
float g_getReturn = 0.0f;

int g_limitCalls = 0;
float g_limitArgs[4] = {0.0f, 0.0f, 0.0f, 0.0f};
float g_limitShift = 0.0f; // added to the argument per call

int g_clearCalls = 0;
const CPed* g_clearPed = nullptr;
CVector g_clearTarget;

void ResetStubs() {
    g_getCalls = 0;
    g_getReturn = 0.0f;
    g_limitCalls = 0;
    g_limitShift = 0.0f;
    g_clearCalls = 0;
    g_clearPed = nullptr;
    g_clearTarget = CVector(0.0f, 0.0f, 0.0f);
}

} // namespace

// Weak stubs for the reversed externals (see header note).
__attribute__((weak)) float
CGeneral::GetRadianAngleBetweenPoints(float x1, float y1,
                                      float x2, float y2) {
    g_getCalls++;
    g_getArgs[0] = x1;
    g_getArgs[1] = y1;
    g_getArgs[2] = x2;
    g_getArgs[3] = y2;
    return g_getReturn;
}

__attribute__((weak)) float CGeneral::LimitRadianAngle(float angle) {
    if (g_limitCalls < 4)
        g_limitArgs[g_limitCalls] = angle;
    g_limitCalls++;
    return angle + g_limitShift;
}

__attribute__((weak)) void CPedGeometryAnalyser::ComputeClearTarget(
    const CPed& ped, const CVector& target, CVector& clearTarget) {
    g_clearCalls++;
    g_clearPed = &ped;
    g_clearTarget = target;
    clearTarget = CVector(target.x + 100.0f, target.y + 200.0f,
                          target.z + 300.0f);
}

namespace {

// CPed is only forward-declared for our purposes and the
// function never reads it (TERAMATI: it is forwarded to
// ComputeClearTarget), so poisoned storage is enough.
alignas(16) unsigned char g_pedStorage[256];
const CPed& FakePed() {
    return reinterpret_cast<const CPed&>(g_pedStorage);
}

// Fake CEntity storage: only the fields the function reads are
// populated — m_transform (translate at +0x08, heading at
// +0x14) and m_pMat at +0x18 (canonical CPlaceable layout,
// pinned by VALIDATE_OFFSET in Placeable.h). The matrix is
// poisoned except xy/yy at +0x10/+0x14 and the translation at
// +0x30, so any extra field read would show up in the result.
alignas(16) unsigned char g_entityStorage[sizeof(CEntity)];
alignas(16) unsigned char g_matrixStorage[0x50];

static_assert(offsetof(CPlaceable, m_transform) == 0x8, "");
static_assert(offsetof(CPlaceable, m_pMat) == 0x18, "");

const CEntity& FakeEntity(const CVector& transformPos,
                          float heading,
                          const float* matrixForwardXY,
                          const CVector* matrixPos) {
    std::memset(g_entityStorage, 0xA5, sizeof(g_entityStorage));
    std::memcpy(g_entityStorage + 0x8, &transformPos,
                sizeof(CVector));
    std::memcpy(g_entityStorage + 0x14, &heading, sizeof(float));
    void* mat = nullptr;
    if (matrixPos) {
        std::memset(g_matrixStorage, 0x5A, sizeof(g_matrixStorage));
        std::memcpy(g_matrixStorage + 0x10, matrixForwardXY,
                    2 * sizeof(float));
        std::memcpy(g_matrixStorage + 0x30, matrixPos,
                    sizeof(CVector));
        mat = g_matrixStorage;
    }
    std::memcpy(g_entityStorage + 0x18, &mat, sizeof(mat));
    return reinterpret_cast<const CEntity&>(g_entityStorage);
}

void CheckVec(const CVector& v, float x, float y, float z) {
    CHECK(v.x == x && v.y == y && v.z == z);
}

// Expected target for a known final angle, mirroring the
// fused arithmetic of the original (fmsub/fmadd/fmadd).
CVector ExpectedTarget(const CVector& pos, float radius,
                       float finalAngle) {
    return CVector(std::fma(-std::sin(finalAngle), radius, pos.x),
                   std::fma(std::cos(finalAngle), radius, pos.y),
                   std::fma(radius, 0.0f, pos.z));
}

} // namespace

int main() {
    // Layout (also pinned by VALIDATE_SIZE/OFFSET in header),
    // and the default ctor zeroes both floats (TERAMATI from
    // the inlined construction in Clone).
    CHECK(sizeof(CEntitySeekPosCalculatorRadiusAngleOffset) ==
          0x10);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
    CHECK(offsetof(CEntitySeekPosCalculatorRadiusAngleOffset,
                   m_fRadius) == 0x8);
    CHECK(offsetof(CEntitySeekPosCalculatorRadiusAngleOffset,
                   m_fAngle) == 0xC);
#pragma GCC diagnostic pop
    {
        CEntitySeekPosCalculatorRadiusAngleOffset fresh;
        CHECK(fresh.m_fRadius == 0.0f && fresh.m_fAngle == 0.0f);
    }

    std::memset(g_pedStorage, 0x3C, sizeof(g_pedStorage));

    CEntitySeekPosCalculatorRadiusAngleOffset calc;
    calc.m_fRadius = 2.0f;
    calc.m_fAngle = 0.0f;

    // No matrix, heading 0: forward passed to
    // GetRadianAngleBetweenPoints is (-sin 0, cos 0) = (-0, 1)
    // against the origin; with the stubbed angle 0 the target
    // is exactly radius ahead in +Y, delivered via
    // ComputeClearTarget (stub adds 100/200/300).
    {
        ResetStubs();
        CVector out(-1.0f, -2.0f, -3.0f);
        calc.ComputeEntitySeekPos(
            FakePed(),
            FakeEntity(CVector(10.0f, 20.0f, 30.0f), 0.0f,
                       nullptr, nullptr),
            out);
        CHECK(g_getCalls == 1);
        CHECK(g_getArgs[0] == 0.0f && std::signbit(g_getArgs[0]));
        CHECK(g_getArgs[1] == 1.0f);
        CHECK(g_getArgs[2] == 0.0f && g_getArgs[3] == 0.0f);
        CHECK(g_limitCalls == 2);
        CHECK(g_limitArgs[0] == 0.0f && g_limitArgs[1] == 0.0f);
        CHECK(g_clearCalls == 1);
        CHECK(g_clearPed == &FakePed());
        CheckVec(g_clearTarget, 10.0f, 22.0f, 30.0f);
        CheckVec(out, 110.0f, 222.0f, 330.0f);
    }

    // Heading branch forwards (-sin h, cos h), and m_fAngle is
    // added between the two LimitRadianAngle calls.
    {
        ResetStubs();
        g_getReturn = 0.5f;
        calc.m_fRadius = 4.0f;
        calc.m_fAngle = 0.25f;
        const float heading = 1.0f;
        CVector out(0.0f, 0.0f, 0.0f);
        calc.ComputeEntitySeekPos(
            FakePed(),
            FakeEntity(CVector(1.0f, -2.0f, 3.0f), heading,
                       nullptr, nullptr),
            out);
        CHECK(g_getArgs[0] == -std::sin(heading));
        CHECK(g_getArgs[1] == std::cos(heading));
        CHECK(g_limitCalls == 2);
        CHECK(g_limitArgs[0] == 0.5f);
        CHECK(g_limitArgs[1] == 0.75f);
        const CVector want =
            ExpectedTarget(CVector(1.0f, -2.0f, 3.0f), 4.0f, 0.75f);
        CheckVec(g_clearTarget, want.x, want.y, want.z);
    }

    // Matrix allocated: forward is the matrix xy/yy column and
    // the position its translation; the simple-transform
    // heading/position (poisoned values here) are ignored.
    {
        ResetStubs();
        g_getReturn = -0.5f;
        calc.m_fRadius = 3.0f;
        calc.m_fAngle = 0.125f;
        const float forward[2] = {-1.0f, 0.0f};
        const CVector matrixPos(-5.0f, 0.5f, 7.0f);
        CVector out(0.0f, 0.0f, 0.0f);
        calc.ComputeEntitySeekPos(
            FakePed(),
            FakeEntity(CVector(1000.0f, 2000.0f, 3000.0f), 1.0f,
                       forward, &matrixPos),
            out);
        CHECK(g_getArgs[0] == -1.0f && g_getArgs[1] == 0.0f);
        CHECK(g_getArgs[2] == 0.0f && g_getArgs[3] == 0.0f);
        const CVector want =
            ExpectedTarget(matrixPos, 3.0f, -0.375f);
        CheckVec(g_clearTarget, want.x, want.y, want.z);
        CheckVec(out, want.x + 100.0f, want.y + 200.0f,
                 want.z + 300.0f);
    }

    // Quirk: LimitRadianAngle really runs twice — with a
    // shifting stub the second call sees the first call's
    // output plus m_fAngle, and the final angle includes both
    // shifts.
    {
        ResetStubs();
        g_getReturn = 1.0f;
        g_limitShift = 0.25f;
        calc.m_fRadius = 2.0f;
        calc.m_fAngle = 2.0f;
        CVector out(0.0f, 0.0f, 0.0f);
        calc.ComputeEntitySeekPos(
            FakePed(),
            FakeEntity(CVector(0.0f, 0.0f, 0.0f), 0.0f, nullptr,
                       nullptr),
            out);
        CHECK(g_limitCalls == 2);
        CHECK(g_limitArgs[0] == 1.0f);
        CHECK(g_limitArgs[1] == 3.25f);
        const CVector want =
            ExpectedTarget(CVector(0.0f, 0.0f, 0.0f), 2.0f, 3.5f);
        CheckVec(g_clearTarget, want.x, want.y, want.z);
    }

    // Quirk: temp.z is fmadd(radius, 0, pos.z), so an infinite
    // or NaN radius poisons z (and x, via -sin(0)*radius)
    // instead of leaving the planar seek at pos.z.
    for (float badRadius :
         {std::numeric_limits<float>::infinity(),
          std::numeric_limits<float>::quiet_NaN()}) {
        ResetStubs();
        calc.m_fRadius = badRadius;
        calc.m_fAngle = 0.0f;
        CVector out(0.0f, 0.0f, 0.0f);
        calc.ComputeEntitySeekPos(
            FakePed(),
            FakeEntity(CVector(10.0f, 20.0f, 30.0f), 0.0f,
                       nullptr, nullptr),
            out);
        CHECK(std::isnan(g_clearTarget.x));
        CHECK(std::isnan(g_clearTarget.z));
    }

    // Zero radius/angle (the default-constructed state) seeks
    // exactly the entity position at angle 0.
    {
        ResetStubs();
        CEntitySeekPosCalculatorRadiusAngleOffset zero;
        CVector out(0.0f, 0.0f, 0.0f);
        zero.ComputeEntitySeekPos(
            FakePed(),
            FakeEntity(CVector(-3.0f, 4.0f, 5.0f), 0.0f, nullptr,
                       nullptr),
            out);
        CheckVec(g_clearTarget, -3.0f, 4.0f, 5.0f);
    }

    // Virtual dispatch through the base reaches the override
    // (single vtable slot), not the base no-op.
    {
        ResetStubs();
        calc.m_fRadius = 2.0f;
        calc.m_fAngle = 0.0f;
        const CEntitySeekPosCalculator& baseRef = calc;
        CVector out(0.0f, 0.0f, 0.0f);
        baseRef.ComputeEntitySeekPos(
            FakePed(),
            FakeEntity(CVector(1.0f, 2.0f, 3.0f), 0.0f, nullptr,
                       nullptr),
            out);
        CHECK(g_clearCalls == 1);
        CheckVec(g_clearTarget, 1.0f, 4.0f, 3.0f);
        CheckVec(out, 101.0f, 204.0f, 303.0f);
    }

    std::printf(
        "test_entity_seek_pos_calculator_radius_angle_offset: "
        "OK\n");
    return 0;
}
