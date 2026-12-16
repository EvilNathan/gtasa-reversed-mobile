// Host tests for CPedAttractorPedPlacer (reversed, NOT verified
// on device). Stubs for already-reversed symbols are weak and
// come first (out-of-line) so real definitions win when linked.
// No libc/std::/new/delete/vtable/typeinfo stubs; raw buffers
// stand in for CEntity/CPed (no vptr asserted).
#include "../source/game/Peds/PedAttractorPedPlacer.h"

#include <cmath>
#include <cstdio>
#include <cstring>

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);  \
            failures++;                                                 \
        }                                                               \
    } while (0)
#define CHECK_F(a, b) CHECK(std::fabs((a) - (b)) < 1e-4f)

// ---- recording state for the weak stubs ----
static int allocateCalls = 0;
static int updateMatrixCalls = 0;
static int setUnityCalls = 0;
static int matrixAssignCalls = 0;
static CMatrix* allocMatrixSlot = nullptr; // handed out by AllocateMatrix
static CVector multiplyInputs[8];
static int multiplyCalls = 0;
static int findZCalls = 0;
static float findZDelta = 0.0f;
static bool findZReturn = true;
static float radianArgs[8][4];
static int radianCalls = 0;
static float radianReturns[8] = {};
static int limitCalls = 0;
static float setRotateZAngles[8];
static int setRotateZCalls = 0;

static void ResetStubs() {
    allocateCalls = updateMatrixCalls = setUnityCalls = 0;
    matrixAssignCalls = multiplyCalls = findZCalls = 0;
    radianCalls = limitCalls = setRotateZCalls = 0;
    allocMatrixSlot = nullptr;
    findZDelta = 0.0f;
    findZReturn = true;
}

// ---- weak stubs for already-reversed symbols ----
extern "C" __attribute__((weak)) void stub_AllocateMatrix(CEntity* self)
    asm("_ZN10CPlaceable14AllocateMatrixEv");
extern "C" __attribute__((weak)) void stub_AllocateMatrix(CEntity* self) {
    allocateCalls++;
    *reinterpret_cast<CMatrix**>(reinterpret_cast<char*>(self) + 0x18) =
        allocMatrixSlot;
}
extern "C" __attribute__((weak)) void stub_UpdateMatrix(
    const CSimpleTransform* self, CMatrix* matrix)
    asm("_ZNK16CSimpleTransform12UpdateMatrixEP7CMatrix");
extern "C" __attribute__((weak)) void stub_UpdateMatrix(
    const CSimpleTransform* self, CMatrix* matrix) {
    updateMatrixCalls++;
    std::memset(static_cast<void*>(matrix), 0, sizeof(CMatrix));
    matrix->xx = matrix->yy = matrix->zz = 1.0f;
    matrix->tx = self->m_translate.x;
    matrix->ty = self->m_translate.y;
    matrix->tz = self->m_translate.z;
}
extern "C" __attribute__((weak)) CMatrix* stub_MatrixAssign(
    CMatrix* self, const CMatrix& other) asm("_ZN7CMatrixaSERKS_");
extern "C" __attribute__((weak)) CMatrix* stub_MatrixAssign(
    CMatrix* self, const CMatrix& other) {
    matrixAssignCalls++;
    std::memcpy(static_cast<void*>(self), &other, sizeof(CMatrix));
    return self;
}
extern "C" __attribute__((weak)) void stub_SetUnity(CMatrix* self)
    asm("_ZN7CMatrix8SetUnityEv");
extern "C" __attribute__((weak)) void stub_SetUnity(CMatrix* self) {
    setUnityCalls++;
    std::memset(static_cast<void*>(self), 0, sizeof(CMatrix));
    self->xx = self->yy = self->zz = 1.0f;
}
extern "C" __attribute__((weak)) void stub_FromMultiply(
    CVector* out, const CMatrix& m, const CVector& v)
    asm("_ZN7CVector12FromMultiplyERK7CMatrixRKS_");
extern "C" __attribute__((weak)) void stub_FromMultiply(
    CVector* out, const CMatrix& m, const CVector& v) {
    *out = CVector(m.xx * v.x + m.xy * v.y + m.xz * v.z + m.tx,
                   m.yx * v.x + m.yy * v.y + m.yz * v.z + m.ty,
                   m.zx * v.x + m.zy * v.y + m.zz * v.z + m.tz);
}
extern "C" __attribute__((weak)) CVector stub_Multiply3x3(
    const CMatrix& m, const CVector& v)
    asm("_Z11Multiply3x3RK7CMatrixRK7CVector");
extern "C" __attribute__((weak)) CVector stub_Multiply3x3(
    const CMatrix& m, const CVector& v) {
    if (multiplyCalls < 8)
        multiplyInputs[multiplyCalls] = v;
    multiplyCalls++;
    return CVector(m.xx * v.x + m.xy * v.y + m.xz * v.z,
                   m.yx * v.x + m.yy * v.y + m.yz * v.z,
                   m.zx * v.x + m.zy * v.y + m.zz * v.z);
}
extern "C" __attribute__((weak)) bool stub_FindZCoorForPed(CVector* pos)
    asm("_ZN13CPedPlacement15FindZCoorForPedEP7CVector");
extern "C" __attribute__((weak)) bool stub_FindZCoorForPed(CVector* pos) {
    findZCalls++;
    pos->z += findZDelta;
    return findZReturn;
}
extern "C" __attribute__((weak)) float stub_RadianAngle(float x1, float y1,
                                                         float x2, float y2)
    asm("_ZN8CGeneral27GetRadianAngleBetweenPointsEffff");
extern "C" __attribute__((weak)) float stub_RadianAngle(float x1, float y1,
                                                         float x2, float y2) {
    if (radianCalls < 8) {
        radianArgs[radianCalls][0] = x1;
        radianArgs[radianCalls][1] = y1;
        radianArgs[radianCalls][2] = x2;
        radianArgs[radianCalls][3] = y2;
    }
    return radianReturns[radianCalls++ < 8 ? radianCalls - 1 : 7];
}
extern "C" __attribute__((weak)) float stub_LimitRadian(float angle)
    asm("_ZN8CGeneral16LimitRadianAngleEf");
extern "C" __attribute__((weak)) float stub_LimitRadian(float angle) {
    limitCalls++;
    return angle + 100.0f; // marker: proves Limit wraps the result
}
extern "C" __attribute__((weak)) void stub_SetRotateZOnly(CMatrix* self,
                                                           float angle)
    asm("_ZN7CMatrix14SetRotateZOnlyEf");
extern "C" __attribute__((weak)) void stub_SetRotateZOnly(CMatrix* self,
                                                           float angle) {
    if (setRotateZCalls < 8)
        setRotateZAngles[setRotateZCalls] = angle;
    setRotateZCalls++;
    self->xx = std::cos(angle); // marker, keeps tx/ty/tz
}
extern "C" __attribute__((weak)) void stub_MatrixDtor(CMatrix*)
    asm("_ZN7CMatrixD1Ev");
extern "C" __attribute__((weak)) void stub_MatrixDtor(CMatrix*) {}

// ---- raw object buffers (offsets TERAMATI, see .cpp) ----
struct RawEntity {
    alignas(16) char bytes[0x60];
    RawEntity() { std::memset(bytes, 0, sizeof(bytes)); }
    CEntity* ptr() { return reinterpret_cast<CEntity*>(bytes); }
    CMatrix*& mat() {
        return *reinterpret_cast<CMatrix**>(bytes + 0x18);
    }
    CVector& translate() {
        return *reinterpret_cast<CVector*>(bytes + 0x8);
    }
};
struct RawPed {
    alignas(16) char bytes[0x6D0];
    RawPed() { std::memset(bytes, 0, sizeof(bytes)); }
    CPed* ptr() { return reinterpret_cast<CPed*>(bytes); }
    CMatrix*& mat() {
        return *reinterpret_cast<CMatrix**>(bytes + 0x18);
    }
    CVector& translate() {
        return *reinterpret_cast<CVector*>(bytes + 0x8);
    }
    float& transformHeading() {
        return *reinterpret_cast<float*>(bytes + 0x14);
    }
    float& currentHeading() {
        return *reinterpret_cast<float*>(bytes + 0x6C4);
    }
    float& desiredHeading() {
        return *reinterpret_cast<float*>(bytes + 0x6C8);
    }
};

static C2dEffect MakeEffect() {
    C2dEffect effect{};
    effect.m_posn = CVector(10.0f, 20.0f, 30.0f);
    effect.attr.q.m_queueDir = CVector(7.0f, 8.0f, 9.0f);
    effect.attr.q.m_useDir = CVector(1.0f, 2.0f, 3.0f);
    effect.attr.q.m_forwardDir = CVector(0.0f, 1.0f, 0.5f);
    return effect;
}

int main() {
    // 1. No entity, ped without matrix: identity transform.
    {
        ResetStubs();
        findZDelta = 2.0f;
        radianReturns[0] = 0.25f;
        radianReturns[1] = 0.5f; // second computation differs
        C2dEffect effect = MakeEffect();
        RawPed ped;
        CPedAttractorPedPlacer::PlacePedAtEffect(effect, nullptr,
                                                 ped.ptr(), 4.0f);
        CHECK(setUnityCalls == 1);
        CHECK(allocateCalls == 0 && matrixAssignCalls == 0);
        // pos = (10,20,30) + forward(0,1,0.5)*4, z += 2 (FindZ)
        CHECK_F(ped.translate().x, 10.0f);
        CHECK_F(ped.translate().y, 24.0f);
        CHECK_F(ped.translate().z, 34.0f);
        CHECK(findZCalls == 1);
        // Transform order: use, forward, queue (queue discarded).
        CHECK(multiplyCalls == 3);
        CHECK_F(multiplyInputs[0].x, 1.0f); // use
        CHECK_F(multiplyInputs[1].y, 1.0f); // forward
        CHECK_F(multiplyInputs[2].x, 7.0f); // queue
        // Heading from use dir x/y vs (0,0), computed twice.
        CHECK(radianCalls == 2 && limitCalls == 2);
        CHECK_F(radianArgs[0][0], 1.0f);
        CHECK_F(radianArgs[0][1], 2.0f);
        CHECK_F(radianArgs[0][2], 0.0f);
        CHECK_F(radianArgs[0][3], 0.0f);
        CHECK_F(radianArgs[1][0], 1.0f);
        // Transform heading keeps the FIRST heading (+100 marker);
        // current/desired end with the SECOND (quirk).
        CHECK_F(ped.transformHeading(), 100.25f);
        CHECK_F(ped.currentHeading(), 100.5f);
        CHECK_F(ped.desiredHeading(), 100.5f);
        CHECK(setRotateZCalls == 0);
    }

    // 2. Entity with matrix, ped with matrix.
    {
        ResetStubs();
        findZReturn = false; // return value ignored
        radianReturns[0] = 1.0f;
        radianReturns[1] = 1.0f;
        C2dEffect effect = MakeEffect();
        // Entity matrix: scale x by 2, translate (100,200,300).
        CMatrix entityMat;
        entityMat.xx = 2.0f;
        entityMat.yy = 1.0f;
        entityMat.zz = 1.0f;
        entityMat.tx = 100.0f;
        entityMat.ty = 200.0f;
        entityMat.tz = 300.0f;
        RawEntity entity;
        entity.mat() = &entityMat;
        CMatrix pedMat;
        pedMat.tx = pedMat.ty = pedMat.tz = -1.0f;
        RawPed ped;
        ped.mat() = &pedMat;
        ped.translate() = CVector(-9.0f, -9.0f, -9.0f);
        CPedAttractorPedPlacer::PlacePedAtEffect(effect, entity.ptr(),
                                                 ped.ptr(), 2.0f);
        CHECK(allocateCalls == 0 && updateMatrixCalls == 0);
        CHECK(matrixAssignCalls == 1 && setUnityCalls == 0);
        // pos = (2*10+100, 20+200, 30+300) + forward'(0,1,0.5)*2
        CHECK_F(pedMat.tx, 120.0f);
        CHECK_F(pedMat.ty, 222.0f);
        CHECK_F(pedMat.tz, 331.0f);
        // Simple transform untouched when a matrix exists.
        CHECK_F(ped.translate().x, -9.0f);
        CHECK_F(ped.transformHeading(), 0.0f);
        // Heading args are the TRANSFORMED use dir (2,2).
        CHECK_F(radianArgs[0][0], 2.0f);
        CHECK_F(radianArgs[0][1], 2.0f);
        // SetRotateZOnly once, with the first heading.
        CHECK(setRotateZCalls == 1);
        CHECK_F(setRotateZAngles[0], 101.0f);
        CHECK_F(ped.currentHeading(), 101.0f);
        CHECK_F(ped.desiredHeading(), 101.0f);
    }

    // 3. Entity without matrix: AllocateMatrix + UpdateMatrix.
    {
        ResetStubs();
        radianReturns[0] = 0.0f;
        radianReturns[1] = 0.0f;
        C2dEffect effect = MakeEffect();
        CMatrix allocated;
        allocMatrixSlot = &allocated;
        RawEntity entity;
        entity.translate() = CVector(1.0f, 2.0f, 3.0f);
        RawPed ped;
        CPedAttractorPedPlacer::PlacePedAtEffect(effect, entity.ptr(),
                                                 ped.ptr(), 0.0f);
        CHECK(allocateCalls == 1 && updateMatrixCalls == 1);
        CHECK(matrixAssignCalls == 1 && setUnityCalls == 0);
        // pos = effect pos + entity translate, dist 0.
        CHECK_F(ped.translate().x, 11.0f);
        CHECK_F(ped.translate().y, 22.0f);
        CHECK_F(ped.translate().z, 33.0f);
    }

    if (failures == 0)
        std::printf("test_ped_attractor_ped_placer: all checks passed\n");
    return failures ? 1 : 0;
}
