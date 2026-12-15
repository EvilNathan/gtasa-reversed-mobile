// Host tests for CPedIK (reversed, NOT verified on device).
// Stubs for already-reversed symbols (CGeneral, CPed::
// GetWeaponSkill, CEntity::UpdateRwFrame, CTaskManager::
// GetActiveTask, CMatrix) are weak so real definitions win when
// linked; RenderWare wrappers, CWeaponInfo, operator*(CMatrix,
// CMatrix) and ClumpOffset are not reversed yet, strong here.
// No libc/std::/global new/delete/vtable/typeinfo stubs.
#include "../source/game/Peds/PedIK.h"

#include "../source/game/Animation/RpAnimBlend.h" // RtQuat, RwFrame
#include "../source/game/Core/General.h"          // CGeneral
#include "../source/game/Maths/Matrix.h"          // CMatrix

#include <cmath>
#include <cstdio>
#include <cstring>
#include <vector>

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);  \
            failures++;                                                 \
        }                                                               \
    } while (0)
static bool Near(float a, float b) { return std::fabs(a - b) < 1e-5f; }
static const float kPi = 3.1415927f;

// ---- controllable stub state ----
struct QuatRotateCall {
    RtQuat* quat;
    RwV3d axis;
    float angle;
    int32 combine;
};
static std::vector<QuatRotateCall> quatCalls;
static int matrixCreateCalls = 0;
static int matrixDestroyCalls = 0;
static int transformCalls = 0;
static int updateRwFrameCalls = 0;
static int getActiveTaskCalls = 0;
static void* activeTask = nullptr;
static int32 activeTaskType = 0;
static float radianResults[4] = {0, 0, 0, 0};
static float radianArgs[4][4] = {};
static int radianCalls = 0;
static int32 lastWeaponType = -1;
static int8 lastWeaponSkill = -1;
static int8 weaponSkill = 2;
static std::vector<float> rotateXAngles;
static std::vector<float> rotateYAngles;
static int updateRWCalls = 0;
static void* hierarchyPtr = nullptr;
static RwMatrixTag* matrixArrayPtr = nullptr;

// ---- weak stubs: already-reversed symbols ----
__attribute__((weak)) float CGeneral::LimitRadianAngle(float angle) {
    while (angle > kPi)
        angle -= 2.0f * kPi;
    while (angle < -kPi)
        angle += 2.0f * kPi;
    return angle;
}
__attribute__((weak)) float CGeneral::GetRadianAngleBetweenPoints(
    float x1, float y1, float x2, float y2) {
    radianArgs[radianCalls][0] = x1;
    radianArgs[radianCalls][1] = y1;
    radianArgs[radianCalls][2] = x2;
    radianArgs[radianCalls][3] = y2;
    return radianResults[radianCalls++];
}
extern "C" __attribute__((weak)) int8 stub_GetWeaponSkill(void*)
    asm("_ZN4CPed14GetWeaponSkillEv");
extern "C" __attribute__((weak)) int8 stub_GetWeaponSkill(void*) {
    return weaponSkill;
}
extern "C" __attribute__((weak)) void stub_UpdateRwFrame(void*)
    asm("_ZN7CEntity13UpdateRwFrameEv");
extern "C" __attribute__((weak)) void stub_UpdateRwFrame(void*) {
    updateRwFrameCalls++;
}
extern "C" __attribute__((weak)) void* stub_GetActiveTask(const void*)
    asm("_ZNK12CTaskManager13GetActiveTaskEv");
extern "C" __attribute__((weak)) void* stub_GetActiveTask(
    const void*) {
    getActiveTaskCalls++;
    return activeTask;
}

// CMatrix weak stubs: faithful enough for the slope paths
// (operator= keeps m_pRwMat and pushes to it, as in Matrix.cpp).
__attribute__((weak)) CMatrix::CMatrix(RwMatrixTag* matrix, bool owner)
    : m_pRwMat(matrix), m_owner(owner ? 1u : 0u) {
    if (matrix)
        std::memcpy(&xx, matrix, 0x40);
}
__attribute__((weak)) CMatrix::~CMatrix() = default;
__attribute__((weak)) CMatrix& CMatrix::operator=(
    const CMatrix& other) {
    std::memcpy(&xx, &other.xx, 0x40);
    if (m_pRwMat)
        std::memcpy(m_pRwMat, &xx, 0x40);
    return *this;
}
__attribute__((weak)) void CMatrix::SetTranslate(float x, float y,
                                                 float z) {
    xx = yy = zz = 1.0f;
    yx = zx = xy = zy = xz = yz = 0.0f;
    pad1 = pad2 = pad3 = pad4 = 0.0f;
    tx = x;
    ty = y;
    tz = z;
}
__attribute__((weak)) void CMatrix::RotateX(float angle) {
    rotateXAngles.push_back(angle);
    const float c = std::cos(angle), s = std::sin(angle);
    const float pairs[4][2] = {{yx, zx}, {yy, zy}, {yz, zz}, {ty, tz}};
    float out[4][2];
    for (int i = 0; i < 4; i++) {
        out[i][0] = s * pairs[i][1] - c * pairs[i][0];
        out[i][1] = s * pairs[i][0] + c * pairs[i][1];
    }
    yx = out[0][0]; zx = out[0][1];
    yy = out[1][0]; zy = out[1][1];
    yz = out[2][0]; zz = out[2][1];
    ty = out[3][0]; tz = out[3][1];
}
__attribute__((weak)) void CMatrix::RotateY(float angle) {
    rotateYAngles.push_back(angle);
    const float c = std::cos(angle), s = std::sin(angle);
    const float pairs[4][2] = {{xx, zx}, {xy, zy}, {xz, zz}, {tx, tz}};
    float out[4][2];
    for (int i = 0; i < 4; i++) {
        out[i][0] = s * pairs[i][1] + c * pairs[i][0];
        out[i][1] = s * pairs[i][0] - c * pairs[i][1];
    }
    xx = out[0][0]; zx = out[0][1];
    xy = out[1][0]; zy = out[1][1];
    xz = out[2][0]; zz = out[2][1];
    tx = out[3][0]; tz = out[3][1];
}
__attribute__((weak)) void CMatrix::UpdateRW() const {
    updateRWCalls++;
    if (m_pRwMat)
        std::memcpy(m_pRwMat, &xx, 0x40);
}

// ---- strong stubs: not yet reversed ----
extern "C" int32 ClumpOffset asm("ClumpOffset");
extern "C" int32 ClumpOffset asm("ClumpOffset");
int32 ClumpOffset = 0x40;

extern "C" RwMatrixTag* stub_RwMatrixTransform(RwMatrixTag*,
                                               const RwMatrixTag*,
                                               int32)
    asm("_Z17RwMatrixTransformP11RwMatrixTagPKS_15RwOpCombineType");
extern "C" RwMatrixTag* stub_RwMatrixTransform(
    RwMatrixTag* out, const RwMatrixTag* matrix, int32 combine) {
    transformCalls++;
    CHECK(combine == 2);
    out->pos.x += matrix->pos.x;
    out->pos.y += matrix->pos.y;
    out->pos.z += matrix->pos.z;
    return out;
}
extern "C" RwMatrixTag* stub_RwMatrixCreate()
    asm("_Z14RwMatrixCreatev");
extern "C" RwMatrixTag* stub_RwMatrixCreate() {
    matrixCreateCalls++;
    return new RwMatrixTag{};
}
extern "C" int32 stub_RwMatrixDestroy(RwMatrixTag*)
    asm("_Z15RwMatrixDestroyP11RwMatrixTag");
extern "C" int32 stub_RwMatrixDestroy(RwMatrixTag* matrix) {
    matrixDestroyCalls++;
    delete matrix;
    return 1;
}
extern "C" RtQuat* stub_RtQuatRotate(RtQuat*, const RwV3d*, float,
                                     int32)
    asm("_Z12RtQuatRotateP6RtQuatPK5RwV3df15RwOpCombineType");
extern "C" RtQuat* stub_RtQuatRotate(RtQuat* quat, const RwV3d* axis,
                                     float angle, int32 combine) {
    quatCalls.push_back({quat, *axis, angle, combine});
    return quat;
}
extern "C" void* stub_GetAnimHierarchy(void*)
    asm("_Z29GetAnimHierarchyFromSkinClumpP7RpClump");
extern "C" void* stub_GetAnimHierarchy(void*) { return hierarchyPtr; }
extern "C" int32 stub_RpHAnimIDGetIndex(void*, int32)
    asm("_Z17RpHAnimIDGetIndexP16RpHAnimHierarchyi");
extern "C" int32 stub_RpHAnimIDGetIndex(void*, int32 id) { return id; }
extern "C" RwMatrixTag* stub_GetMatrixArray(void*)
    asm("_Z30RpHAnimHierarchyGetMatrixArrayP16RpHAnimHierarchy");
extern "C" RwMatrixTag* stub_GetMatrixArray(void*) {
    return matrixArrayPtr;
}

// CWeaponInfo: aim offsets table + GetWeaponInfo.
struct AimOffsets {
    float fAimFromX, fAimFromZ, fDuckAimX, fDuckAimZ;
    uint16 pad[4];
};
extern "C" AimOffsets stub_ms_aWeaponAimOffsets[]
    asm("_ZN11CWeaponInfo20ms_aWeaponAimOffsetsE");
AimOffsets stub_ms_aWeaponAimOffsets[2] = {
    {9.0f, 9.0f, 9.0f, 9.0f, {}},
    {0.5f, 0.25f, 0.125f, 0.0625f, {}},
};
static uint8 weaponInfoBuf[0x70] = {};
extern "C" void* stub_GetWeaponInfo(int32, int8)
    asm("_ZN11CWeaponInfo13GetWeaponInfoE11eWeaponTypea");
extern "C" void* stub_GetWeaponInfo(int32 weaponType, int8 skill) {
    lastWeaponType = weaponType;
    lastWeaponSkill = skill;
    *reinterpret_cast<int16*>(weaponInfoBuf + 0x6C) = 1;
    return weaponInfoBuf;
}

// operator*(CMatrix, CMatrix): proper composition a after b.
extern "C" CMatrix stub_CMatrixMultiply(const CMatrix&, const CMatrix&)
    asm("_ZmlRK7CMatrixS1_");
extern "C" CMatrix stub_CMatrixMultiply(const CMatrix& a,
                                        const CMatrix& b) {
    CMatrix r;
    const float A[3][3] = {{a.xx, a.xy, a.xz},
                           {a.yx, a.yy, a.yz},
                           {a.zx, a.zy, a.zz}};
    const float B[3][3] = {{b.xx, b.xy, b.xz},
                           {b.yx, b.yy, b.yz},
                           {b.zx, b.zy, b.zz}};
    float R[3][3];
    for (int i = 0; i < 3; i++)
        for (int j = 0; j < 3; j++)
            R[i][j] = A[i][0] * B[0][j] + A[i][1] * B[1][j] +
                      A[i][2] * B[2][j];
    r.xx = R[0][0]; r.xy = R[0][1]; r.xz = R[0][2];
    r.yx = R[1][0]; r.yy = R[1][1]; r.yz = R[1][2];
    r.zx = R[2][0]; r.zy = R[2][1]; r.zz = R[2][2];
    r.tx = A[0][0] * b.tx + A[0][1] * b.ty + A[0][2] * b.tz + a.tx;
    r.ty = A[1][0] * b.tx + A[1][1] * b.ty + A[1][2] * b.tz + a.ty;
    r.tz = A[2][0] * b.tx + A[2][1] * b.ty + A[2][2] * b.tz + a.tz;
    return r;
}

// ---- fake ped / clump scaffolding ----
struct FakeWorld {
    std::vector<uint8> pedBuf = std::vector<uint8>(0x988, 0);
    std::vector<uint8> clumpBuf = std::vector<uint8>(0x60, 0);
    std::vector<uint8> clumpDataBuf = std::vector<uint8>(0x40, 0);
    std::vector<uint8> intelligenceBuf = std::vector<uint8>(0x100, 0);
    RwFrame clumpFrame{};
    RwMatrixTag pedMatrix{};
    AnimBlendFrameData frames[64]{};
    RpHAnimBlendInterpFrame interp[64]{};
    AnimBlendFrameData pedFrames[19]{};
    RpHAnimBlendInterpFrame pedInterp[19]{};
    RwMatrixTag matrices[64]{};
    int hierarchyDummy = 0;

    template <typename T>
    T& PedAt(int32 off) {
        return *reinterpret_cast<T*>(pedBuf.data() + off);
    }
    CPed* Ped() { return reinterpret_cast<CPed*>(pedBuf.data()); }

    FakeWorld() {
        for (int i = 0; i < 64; i++) {
            frames[i].pStdKeyFrame = &interp[i];
            frames[i].boneTag = i;
            matrices[i].right = {1, 0, 0};
            matrices[i].up = {0, 1, 0};
            matrices[i].at = {0, 0, 1};
        }
        for (int i = 0; i < 19; i++) {
            pedFrames[i].pStdKeyFrame = &pedInterp[i];
            pedFrames[i].boneTag = i;
            reinterpret_cast<AnimBlendFrameData**>(pedBuf.data() +
                                                   0x598)[i] =
                &pedFrames[i];
        }
        pedFrames[4].boneTag = 7;
        clumpFrame.modelling.right = {1, 0, 0};
        clumpFrame.modelling.up = {0, 1, 0};
        clumpFrame.modelling.at = {0, 0, 1};
        *reinterpret_cast<RwFrame**>(clumpBuf.data() + 8) = &clumpFrame;
        *reinterpret_cast<void**>(clumpBuf.data() + ClumpOffset) =
            clumpDataBuf.data();
        *reinterpret_cast<AnimBlendFrameData**>(clumpDataBuf.data() +
                                               0x20) = frames;
        pedMatrix.right = {1, 0, 0};
        pedMatrix.up = {0, 1, 0};
        pedMatrix.at = {0, 0, 1};
        PedAt<RwMatrixTag*>(0x18) = &pedMatrix;
        PedAt<void*>(0x20) = clumpBuf.data();
        PedAt<void*>(0x538) = intelligenceBuf.data();
        hierarchyPtr = &hierarchyDummy;
        matrixArrayPtr = matrices;
    }
};

static void ResetCalls() {
    quatCalls.clear();
    rotateXAngles.clear();
    rotateYAngles.clear();
    matrixCreateCalls = matrixDestroyCalls = transformCalls = 0;
    updateRwFrameCalls = getActiveTaskCalls = updateRWCalls = 0;
    radianCalls = 0;
    activeTask = nullptr;
}

int main() {
    // Ctor + statics.
    {
        FakeWorld w;
        alignas(8) uint8 buf[0x28];
        std::memset(buf, 0xAB, sizeof(buf));
        CPedIK* ik = new (buf) CPedIK(w.Ped());
        CHECK(ik->m_pPed == w.Ped());
        CHECK(ik->m_torsoOrien.yaw == 0 && ik->m_torsoOrien.pitch == 0);
        CHECK(ik->m_fSlopePitch == 0 && ik->m_fSlopePitchLimitMult == 0);
        CHECK(ik->m_fSlopeRoll == 0 && ik->m_fBodyRoll == 0);
        CHECK(ik->m_flags == 0);
        CHECK(buf[0x24] == 0xAB && buf[0x27] == 0xAB); // tail untouched
        CHECK(Near(CPedIK::ms_headInfo.maxYaw, 1.5707964f));
        CHECK(Near(CPedIK::ms_headInfo.yawD, 0.2617994f));
        CHECK(Near(CPedIK::ms_torsoInfo.minPitch, -0.9599311f));
        CHECK(Near(CPedIK::ms_upperArmInfo.minYaw, -2.0943952f));
        CHECK(Near(CPedIK::ms_lowerArmInfo.minYaw, 0.0f));
        CHECK(CPedIK::XaxisIK.x == 1 && CPedIK::YaxisIK.y == 1 &&
              CPedIK::ZaxisIK.z == 1);
        ik->SetFlag(4);
        CHECK(ik->IsFlagSet(4));
        ik->ClearFlag(4);
        CHECK(!ik->IsFlagSet(4));
        ik->SetSlopeAngle(0.3f);
        CHECK(Near(ik->GetSlopeAngle(), 0.3f));
    }

    // GetWorldMatrix walks parents.
    {
        ResetCalls();
        RwFrame child{}, parent{}, grand{};
        child.modelling.pos = {1, 2, 3};
        parent.modelling.pos = {10, 0, 0};
        grand.modelling.pos = {0, 20, 0};
        *reinterpret_cast<RwFrame**>(&child) = nullptr;
        *reinterpret_cast<RwFrame**>(reinterpret_cast<uint8*>(&child) +
                                     8) = &parent;
        *reinterpret_cast<RwFrame**>(
            reinterpret_cast<uint8*>(&parent) + 8) = &grand;
        *reinterpret_cast<RwFrame**>(
            reinterpret_cast<uint8*>(&grand) + 8) = nullptr;
        RwMatrixTag out{};
        CHECK(CPedIK::GetWorldMatrix(&child, &out) == &out);
        CHECK(transformCalls == 2);
        CHECK(out.pos.x == 11 && out.pos.y == 22 && out.pos.z == 3);
    }

    // ExtractYawAndPitchWorld.
    {
        FakeWorld w;
        CPedIK ik(w.Ped());
        RwMatrixTag m{};
        m.up = {0, 1, 0};
        m.right = {0, 0, 1};
        float yaw = 9, pitch = 9;
        ik.ExtractYawAndPitchWorld(&m, yaw, pitch);
        CHECK(Near(yaw, 0) && Near(pitch, 0));
        m.up = {1, 0, 1}; // yaw=-acos(0), pitch negated by up.z>0
        m.right = {0, 0, 0};
        ik.ExtractYawAndPitchWorld(&m, yaw, pitch);
        CHECK(Near(yaw, -kPi / 2) && Near(pitch, -kPi / 2));
        m.up = {-1, 2, -1}; // clamp up.y to 1; no negation
        ik.ExtractYawAndPitchWorld(&m, yaw, pitch);
        CHECK(Near(yaw, 0) && Near(pitch, kPi / 2));
    }

    // MoveLimb stepped.
    {
        FakeWorld w;
        CPedIK ik(w.Ped());
        LimbMovementInfo info = CPedIK::ms_torsoInfo;
        LimbOrientation limb{0, 0};
        CHECK(ik.MoveLimb(limb, 0.01f, 0.01f, info) == REACHED_TARGET);
        CHECK(Near(limb.yaw, 0.01f) && Near(limb.pitch, 0.01f));
        limb = {0, 0};
        CHECK(ik.MoveLimb(limb, 1.0f, -1.0f, info) ==
              HAVENT_REACHED_TARGET);
        CHECK(Near(limb.yaw, info.yawD));
        CHECK(Near(limb.pitch, -info.pitchD));
        // Yaw clamp CANT overwritten by pitch step (quirk).
        limb = {0.85f, 0};
        CHECK(ik.MoveLimb(limb, 2.0f, 1.0f, info) ==
              HAVENT_REACHED_TARGET);
        CHECK(Near(limb.yaw, info.maxYaw));
        // Pitch clamp then reports CANT.
        limb = {0, 1.0f};
        CHECK(ik.MoveLimb(limb, 0.0f, 2.0f, info) ==
              CANT_REACH_TARGET);
        CHECK(Near(limb.pitch, info.maxPitch));
        // Equality quirks with zero steps.
        LimbMovementInfo zero = info;
        zero.yawD = 0;
        zero.pitchD = 0;
        limb = {0.2f, 0.2f};
        CHECK(ik.MoveLimb(limb, 0.2f, 0.2f, zero) ==
              HAVENT_REACHED_TARGET);
        CHECK(Near(limb.yaw, 0.2f) && Near(limb.pitch, 0.2f));
    }

    // MoveLimb scaled.
    {
        FakeWorld w;
        CPedIK ik(w.Ped());
        LimbMovementInfo info = CPedIK::ms_torsoInfo;
        LimbOrientation limb{9, 9};
        CHECK(ik.MoveLimb(limb, 0.5f, 0.25f, info, 1.0f) ==
              REACHED_TARGET);
        CHECK(Near(limb.yaw, 0.5f) && Near(limb.pitch, 0.25f));
        CHECK(ik.MoveLimb(limb, 0.5f, 0.25f, info, 0.9f) ==
              HAVENT_REACHED_TARGET);
        CHECK(ik.MoveLimb(limb, 2.0f, 0.0f, info, 1.0f) ==
              CANT_REACH_TARGET);
        CHECK(Near(limb.yaw, info.maxYaw));
    }

    // PointGunInDirection scaled + reached flag + axis (flag=false).
    {
        FakeWorld w;
        ResetCalls();
        CPedIK ik(w.Ped());
        ik.m_flags = 0xFF;
        w.PedAt<float>(0x6C4) = 0.0f;
        w.matrices[2].at = {0, -1, 0}; // atan2(1,0)=pi/2 headingDiff
        bool ok = ik.PointGunInDirection(0.5f, 0.25f, false, 1.0f);
        CHECK(ok);
        CHECK((ik.m_flags & 3) == 3); // bit1 set, bit0 reached
        CHECK(Near(ik.m_torsoOrien.yaw, 0.5f));
        CHECK(matrixCreateCalls == 1 && matrixDestroyCalls == 1);
        CHECK(quatCalls.size() == 2);
        CHECK(quatCalls[0].quat == &w.pedInterp[1].q);
        CHECK(Near(quatCalls[0].axis.x, 0));
        CHECK(Near(quatCalls[0].axis.y, -std::sin(0.5f)));
        CHECK(Near(quatCalls[0].axis.z, std::cos(kPi / 2)));
        CHECK(Near(quatCalls[0].angle, 0.25f * 180.0f / kPi));
        CHECK(quatCalls[0].combine == 2);
        CHECK(Near(quatCalls[1].axis.x, 1));
        CHECK(Near(quatCalls[1].angle, 0.5f * 180.0f / kPi));
        CHECK((w.PedAt<uint64>(0x584) & 0x400000000000ULL) != 0);
    }

    // PointGunInDirection stepped (scale<0), cant, flag=true axis.
    {
        FakeWorld w;
        ResetCalls();
        CPedIK ik(w.Ped());
        ik.m_torsoOrien = {0.85f, 0};
        w.matrices[2].at = {-1, 0, 0}; // atan2(0,1)=0
        bool ok = ik.PointGunInDirection(2.0f, 0.0f, true, -1.0f);
        CHECK(!ok); // yaw clamp cant, pitch already there
        CHECK((ik.m_flags & 3) == 2);
        CHECK(Near(ik.m_torsoOrien.yaw, CPedIK::ms_torsoInfo.maxYaw));
        CHECK(quatCalls.size() == 2);
        CHECK(Near(quatCalls[0].axis.y, std::cos(0.0f)));
        CHECK(Near(quatCalls[0].axis.z, std::sin(2.0f)));
    }

    // PointGunAtPosition aim offsets, standing and ducking.
    {
        FakeWorld w;
        ResetCalls();
        CPedIK ik(w.Ped());
        w.PedAt<int8>(0x8DC) = 3;
        w.PedAt<int32>(0x730 + 3 * 0x20) = 22;
        radianResults[0] = 0.5f;
        radianResults[1] = 0.25f;
        bool ok = ik.PointGunAtPosition(CVector{10, 0, 0}, 1.0f);
        CHECK(ok);
        CHECK(lastWeaponType == 22 && lastWeaponSkill == 2);
        // gun = pos + right*0.5 + at*0.25 = (0.5, 0, 0.25)
        CHECK(Near(radianArgs[0][0], 10) && Near(radianArgs[0][2], 0.5f));
        CHECK(Near(radianArgs[1][1], 9.5f));
        CHECK(Near(radianArgs[1][2], 0.25f));
        CHECK(Near(ik.m_torsoOrien.yaw, 0.5f));

        ResetCalls();
        w.PedAt<uint32>(0x584) |= 0x4000000u; // bIsDucking
        radianResults[0] = 0.0f;
        radianResults[1] = 0.0f;
        ik.PointGunAtPosition(CVector{10, 0, 0}, 1.0f);
        // duck pair (0.125, 0.0625)
        CHECK(Near(radianArgs[0][2], 0.125f));
        CHECK(Near(radianArgs[1][2], 0.0625f));
    }

    // RotateTorso.
    {
        FakeWorld w;
        ResetCalls();
        CPedIK ik(w.Ped());
        LimbOrientation limb{0.5f, -0.25f};
        ik.RotateTorso(&w.pedFrames[3], limb, false);
        CHECK(quatCalls.size() == 2);
        CHECK(quatCalls[0].combine == 0);
        CHECK(Near(quatCalls[0].axis.x, 1));
        CHECK(Near(quatCalls[1].axis.z, 1));
        CHECK(quatCalls[1].combine == 1);
        CHECK(Near(quatCalls[1].angle, -0.25f * 180.0f / kPi));
        ResetCalls();
        ik.RotateTorso(&w.pedFrames[3], limb, true);
        CHECK(quatCalls[0].combine == 1);
    }

    // RotateTorsoForArm dead zone / outside / cap.
    {
        FakeWorld w;
        ResetCalls();
        CPedIK ik(w.Ped());
        // Target straight ahead (+y): angle 0, dead zone.
        ik.RotateTorsoForArm(CVector{0, 10, 0});
        CHECK(quatCalls.empty());
        // Target at angle 1.2 rad: rel-0.785=0.415, halved.
        float a = 1.2f;
        CVector pos{-std::sin(a) * 10, std::cos(a) * 10, 0};
        ik.RotateTorsoForArm(pos);
        CHECK(quatCalls.size() == 2);
        CHECK(quatCalls[0].quat == &w.pedInterp[5].q);
        CHECK(quatCalls[1].quat == &w.pedInterp[1].q);
        CHECK(Near(quatCalls[0].angle,
                   (a - 0.7853982f) * 0.5f * 180.0f / kPi));
        // Far left: capped at -0.34906587.
        ResetCalls();
        ik.RotateTorsoForArm(CVector{10, -1, 0});
        CHECK(quatCalls.size() == 2);
        CHECK(Near(quatCalls[0].angle,
                   -0.34906587f * 0.5f * 180.0f / kPi));
        CHECK((w.PedAt<uint64>(0x584) & 0x400000000000ULL) == 0);
    }

    // PitchForSlope: everything small -> zeroed, bit3 cleared.
    {
        FakeWorld w;
        ResetCalls();
        CPedIK ik(w.Ped());
        ik.m_fSlopePitch = 0.005f;
        ik.m_fSlopeRoll = -0.005f;
        ik.m_flags = 0xFF;
        ik.PitchForSlope();
        CHECK(ik.m_fSlopePitch == 0 && ik.m_fSlopeRoll == 0);
        CHECK((ik.m_flags & 8) == 0);
        CHECK(quatCalls.empty());
        CHECK(updateRwFrameCalls == 0);
    }

    // PitchForSlope alive general path.
    {
        FakeWorld w;
        ResetCalls();
        CPedIK ik(w.Ped());
        ik.m_fSlopePitch = 0.04f;
        ik.m_fSlopeRoll = 0.0f;
        w.matrices[0x33].up.z = 0.5f;
        w.matrices[0x29].up.z = 0.5f;
        ik.PitchForSlope();
        CHECK(Near(ik.m_fSlopePitchLimitMult, 0.1f));
        CHECK(Near(ik.m_fSlopePitch, 0.04f));
        CHECK(getActiveTaskCalls == 1); // null task: queried once
        CHECK(quatCalls.size() == 7);   // torso + 3 + 3 legs
        CHECK(quatCalls[0].quat == &w.interp[2].q);
        CHECK(Near(quatCalls[0].angle,
                   0.04f * -180.0f / kPi * 0.75f));
        CHECK(quatCalls[0].combine == 1);
        float asinHalf = std::asin(0.5f);
        CHECK(Near(quatCalls[1].angle, asinHalf * 30.0f * 0.04f));
        CHECK(quatCalls[1].combine == 2);
        CHECK(updateRWCalls == 1 && updateRwFrameCalls == 1);
        CHECK(rotateXAngles.size() == 1);
        CHECK(Near(rotateXAngles[0], -0.02f));
        // Modelling pos pushed along ped up by sin(pitch)*0.75,
        // tz gets 0.3/cos(0)-0.3 on top.
        CHECK(Near(w.clumpFrame.modelling.pos.y,
                   std::sin(0.04f) * 0.75f));
        CHECK(Near(w.clumpFrame.modelling.pos.z, 0.0f));
    }

    // PitchForSlope special task 0x403.
    {
        FakeWorld w;
        ResetCalls();
        CPedIK ik(w.Ped());
        ik.m_fSlopePitch = 0.04f;
        static int32 (*vtable[8])(void*) = {};
        vtable[5] = [](void*) -> int32 { return activeTaskType; };
        activeTaskType = 0x403;
        void* taskObj = vtable;
        activeTask = &taskObj;
        ik.PitchForSlope();
        CHECK(getActiveTaskCalls == 2); // double query quirk
        CHECK(quatCalls.size() == 1);
        CHECK(Near(quatCalls[0].angle, 0.04f * 180.0f / kPi));
        CHECK(updateRwFrameCalls == 0);
    }

    // PitchForSlope dead path + roll leg section.
    {
        FakeWorld w;
        ResetCalls();
        CPedIK ik(w.Ped());
        w.PedAt<int32>(0x54C) = 55; // PED_DEAD
        ik.m_fSlopePitch = 0.2f;
        ik.m_fSlopeRoll = 0.1f;
        ik.m_fBodyRoll = 2.0f;
        w.matrices[0x2B].at = {1, 0, 0};
        w.matrices[0x35].at = {1, 0, 0};
        ik.PitchForSlope();
        CHECK(Near(ik.m_fSlopePitch, 0.2f)); // no limit clamp
        CHECK(Near(ik.m_fBodyRoll, 0.5235988f));
        CHECK(rotateXAngles.size() == 1 &&
              Near(rotateXAngles[0], -0.2f));
        CHECK(rotateYAngles.size() == 1 &&
              Near(rotateYAngles[0], 0.1f));
        CHECK(updateRWCalls == 1 && updateRwFrameCalls == 1);
        CHECK(quatCalls.size() == 2); // roll bones 0x2B, 0x35
        CHECK(quatCalls[0].quat == &w.interp[0x2B].q);
        CHECK(quatCalls[1].quat == &w.interp[0x35].q);
        CHECK(Near(quatCalls[0].angle, 0.1f * 180.0f / kPi));
        CHECK(Near(quatCalls[0].axis.y, 1.0f)); // cos(0)
        CHECK(Near(quatCalls[0].axis.z, 0.0f));
    }

    // PitchForSlope slope roll clamp + walk limit add.
    {
        FakeWorld w;
        ResetCalls();
        CPedIK ik(w.Ped());
        w.PedAt<int32>(0x550) = 4; // PEDMOVE_WALK
        ik.m_fSlopePitch = 0.04f;
        ik.m_fSlopeRoll = 2.0f;
        ik.PitchForSlope();
        CHECK(Near(ik.m_fSlopePitchLimitMult, 0.085f));
        CHECK(Near(ik.m_fSlopeRoll, 0.7853982f));
    }

    if (failures == 0)
        std::printf("test_ped_ik: all checks passed\n");
    return failures ? 1 : 0;
}
