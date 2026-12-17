#include "PedIK.h"

#include "../Animation/RpAnimBlend.h" // RtQuat, RwFrame, RpClump,
                                      // AnimBlendFrameData
#include "../Core/General.h"          // CGeneral
#include "../Maths/Matrix.h"          // CMatrix

#include <cmath>

// Reimplemented from the arm64 disassembly of the locked target:
// CPedIK 0x5B4324..0x5B53E4 (11 ledger rows, 10 unique
// addresses). Status: reversed, NOT verified on device.
// External calls/globals, all via PLT/GOT in the original, with
// the original mangled names as asm labels:
//   RwMatrixTransform, RwMatrixCreate, RtQuatRotate,
//   RpHAnimIDGetIndex, RpHAnimHierarchyGetMatrixArray
//     (RenderWare, wrapper-known)
//   GetAnimHierarchyFromSkinClump @ 0x6F54CC (unmapped)
//   CPed::GetWeaponSkill @ 0x597464 (reversed, Ped.cpp)
//   CWeaponInfo::GetWeaponInfo + ms_aWeaponAimOffsets
//     (wrapper-known / data; layout from DWARF WeaponInfo.h)
//   CGeneral::GetRadianAngleBetweenPoints / LimitRadianAngle
//     (reversed, General.cpp; declared in Core/General.h)
//   CMatrix ctor/dtor/operator=/SetTranslate/RotateX/RotateY/
//     UpdateRW (reversed, Matrix.cpp; declared in Maths/Matrix.h)
//   operator*(CMatrix, CMatrix) @ 0x5382B0 (unmapped ledger row;
//     no declaration in Matrix.h, hence the asm label below)
//   CEntity::UpdateRwFrame @ 0x4CBAEC (reversed, Entity.cpp)
//   CTaskManager::GetActiveTask @ 0x64E274 (reversed) plus the
//     active task's vtable slot 5 (GetTaskType, INFERENSI name)
//   ClumpOffset (int32 global @ 0xBA962C)
// CPed fields are reached by DWARF offset (see the constants
// below) so this file does not need Ped.h, whose minimal CPedIK
// copy would collide with PedIK.h.
extern "C" {
RwMatrixTag* RwMatrixTransform(RwMatrixTag* out,
                               const RwMatrixTag* matrix,
                               int32 combine)
    asm("_Z17RwMatrixTransformP11RwMatrixTagPKS_15RwOpCombineType");
RwMatrixTag* RwMatrixCreate() asm("_Z14RwMatrixCreatev");
RtQuat* RtQuatRotate(RtQuat* quat, const RwV3d* axis, float angle,
                     int32 combine)
    asm("_Z12RtQuatRotateP6RtQuatPK5RwV3df15RwOpCombineType");
void* GetAnimHierarchyFromSkinClump(void* clump)
    asm("_Z29GetAnimHierarchyFromSkinClumpP7RpClump");
int32 RpHAnimIDGetIndex(void* hierarchy, int32 id)
    asm("_Z17RpHAnimIDGetIndexP16RpHAnimHierarchyi");
RwMatrixTag* RpHAnimHierarchyGetMatrixArray(void* hierarchy)
    asm("_Z30RpHAnimHierarchyGetMatrixArrayP16RpHAnimHierarchy");
int8 CPed_GetWeaponSkill(void* ped)
    asm("_ZN4CPed14GetWeaponSkillEv");
void* CWeaponInfo_GetWeaponInfo(int32 weaponType, int8 skill)
    asm("_ZN11CWeaponInfo13GetWeaponInfoE11eWeaponTypea");
void CEntity_UpdateRwFrame(void* entity)
    asm("_ZN7CEntity13UpdateRwFrameEv");
void* CTaskManager_GetActiveTask(const void* taskManager)
    asm("_ZNK12CTaskManager13GetActiveTaskEv");
extern int32 ClumpOffset asm("ClumpOffset");
}

// operator*(CMatrix const&, CMatrix const&) @ 0x5382B0.
CMatrix CMatrixMultiply(const CMatrix& a, const CMatrix& b)
    asm("_ZmlRK7CMatrixS1_");

// tAnimAimOffsets layout (DWARF WeaponInfo.h:217, size 0x18);
// only the four aim floats are read here. Local layout type:
// the canonical struct lives in Weapons/Weapon.cpp, not a header.
struct WeaponAimOffsetsLayout {
    float fAimFromX; // 0x00
    float fAimFromZ; // 0x04
    float fDuckAimX; // 0x08
    float fDuckAimZ; // 0x0C
    uint16 pad[4];   // 0x10 reload samples, unread here
};
VALIDATE_SIZE(WeaponAimOffsetsLayout, 0x18);
extern WeaponAimOffsetsLayout ms_aWeaponAimOffsets[]
    asm("_ZN11CWeaponInfo20ms_aWeaponAimOffsetsE");

namespace {

// CPed field offsets (DWARF, via Peds/Ped.h layouts).
constexpr int32 kPedPos = 0x8;          // CPlaceable m_vecPosn
constexpr int32 kPedMatrix = 0x18;      // CPlaceable m_matrix
constexpr int32 kPedClump = 0x20;       // CEntity m_pRwObject
constexpr int32 kPedState = 0x54C;      // m_nPedState
constexpr int32 kPedMoveState = 0x550;  // m_eMoveState
constexpr int32 kPedIntelligence = 0x538;
constexpr int32 kPedFlags = 0x584;      // m_nPedFlags
constexpr int32 kPedFrames = 0x598;     // m_aPedFrames[19]
constexpr int32 kPedHeading = 0x6C4;    // m_fCurrentHeading
constexpr int32 kPedWeapons = 0x730;    // m_WeaponSlots[13]
constexpr int32 kPedCurrentWeapon = 0x8DC; // int8 slot index

template <typename T>
T& At(void* p, int32 offset) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(p) + offset);
}

AnimBlendFrameData* PedFrame(CPed* ped, int32 index) {
    return reinterpret_cast<AnimBlendFrameData**>(
        static_cast<uint8*>(static_cast<void*>(ped)) +
        kPedFrames)[index];
}

// The keyframe quat a frame's AnimBlendFrameData points at
// (pStdKeyFrame union member; RtQuat is its first field).
RtQuat* FrameQuat(AnimBlendFrameData* frame) {
    return &frame->pStdKeyFrame->q;
}

// CAnimBlendClumpData::m_pFrameData (frames array at +0x20,
// TERAMATI usage; the clump data pointer itself lives at
// (char*)clump + ClumpOffset).
AnimBlendFrameData* ClumpFrames(void* clump) {
    void* clumpData = At<void*>(clump, ClumpOffset);
    return At<AnimBlendFrameData*>(clumpData, 0x20);
}

RtQuat* BoneQuat(void* hierarchy, AnimBlendFrameData* frames,
                 int32 boneId) {
    int32 index = RpHAnimIDGetIndex(hierarchy, boneId);
    return FrameQuat(&frames[index]);
}

// CPedFlags bUpdateMatricesRequired: word +0x4 bit 14, set by
// the original as a 64-bit OR at +0x584 (TERAMATI).
void SetUpdateMatricesRequired(CPed* ped) {
    At<uint64>(ped, kPedFlags) |= 0x400000000000ULL;
}

RwMatrixTag* ClumpModelling(void* clump) {
    if (!clump)
        return nullptr;
    return &At<RwFrame*>(clump, 0x8)->modelling;
}

// ExtractYawAndPitchWorld's clamp (TERAMATI 0x5B43C4):
// fcmp v, -1 / b.lt keeps -1, and b.lt is also taken for a
// NaN v (unordered), so NaN clamps to -1, not through acos.
float ClampUnit(float v) {
    if (!(v >= -1.0f))
        return -1.0f;
    if (v > 1.0f)
        return 1.0f;
    return v;
}

constexpr float kPi = 3.1415927f;

} // namespace

// Static data, values TERAMATI from .data (degrees converted to
// radians in the original source, INFERENSI).
LimbMovementInfo CPedIK::ms_headInfo = {1.5707964f, -1.5707964f,
                                        0.2617994f, 0.7853982f,
                                        -0.7853982f, 0.13962634f};
LimbMovementInfo CPedIK::ms_headRestoreInfo = {
    1.5707964f, -1.5707964f, 0.17453293f,
    0.7853982f, -0.7853982f, 0.08726647f};
LimbMovementInfo CPedIK::ms_torsoInfo = {0.87266463f, -0.87266463f,
                                         0.05235988f, 1.0471976f,
                                         -0.9599311f, 0.08726647f};
LimbMovementInfo CPedIK::ms_upperArmInfo = {
    0.08726647f, -2.0943952f, 0.34906587f,
    1.2217306f,  -1.2217306f, 0.34906587f};
LimbMovementInfo CPedIK::ms_lowerArmInfo = {
    1.0471976f, 0.0f,        0.2617994f,
    1.5707964f, -1.5707964f, 0.17453293f};
RwV3d CPedIK::XaxisIK = {1.0f, 0.0f, 0.0f};
RwV3d CPedIK::YaxisIK = {0.0f, 1.0f, 0.0f};
RwV3d CPedIK::ZaxisIK = {0.0f, 0.0f, 1.0f};

CPedIK::CPedIK(CPed* ped) {
    m_pPed = ped;
    m_torsoOrien.yaw = 0.0f;
    m_torsoOrien.pitch = 0.0f;
    m_fSlopePitch = 0.0f;
    m_fSlopePitchLimitMult = 0.0f;
    m_fSlopeRoll = 0.0f;
    m_fBodyRoll = 0.0f;
    m_flags = 0;
}

RwMatrixTag* CPedIK::GetWorldMatrix(RwFrame* frame,
                                    RwMatrixTag* out) {
    *out = frame->modelling;
    RwFrame* parent = At<RwFrame*>(frame, 0x8); // object.parent
    while (parent) {
        RwMatrixTransform(out, &parent->modelling, 2);
        parent = At<RwFrame*>(parent, 0x8);
    }
    return out;
}

void CPedIK::ExtractYawAndPitchWorld(RwMatrixTag* matrix,
                                     float& yaw, float& pitch) {
    yaw = std::acos(ClampUnit(matrix->up.y));
    if (matrix->up.x > 0.0f)
        yaw = -yaw;
    pitch = std::acos(ClampUnit(matrix->right.z));
    if (matrix->up.z > 0.0f)
        pitch = -pitch;
}

MoveLimbResult CPedIK::MoveLimb(LimbOrientation& limb, float yaw,
                                float pitch,
                                LimbMovementInfo& info) {
    // Branch structure transcribed (0x5B4464): the fcmp/b.ge
    // and fcmp/b.lt tests are taken/not-taken for unordered
    // operands in ways plain < comparisons do not reproduce
    // (e.g. a NaN scale in the overload below clamps to the
    // min limit with CANT_REACH_TARGET).
    MoveLimbResult result;
    float newYaw;
    if (!(std::fabs(limb.yaw - yaw) >= info.yawD)) {
        result = REACHED_TARGET;
        newYaw = yaw;
    } else if (!(limb.yaw >= yaw)) {
        newYaw = limb.yaw + info.yawD;
        result = HAVENT_REACHED_TARGET;
    } else if (limb.yaw > yaw) {
        newYaw = limb.yaw - info.yawD;
        result = HAVENT_REACHED_TARGET;
    } else {
        // Exact equality (only reachable with yawD <= 0 or NaN):
        // yaw is left unstored, result HAVENT (TERAMATI quirk).
        result = HAVENT_REACHED_TARGET;
        newYaw = limb.yaw;
        goto clampYaw;
    }
    limb.yaw = newYaw;
clampYaw:
    if (newYaw > info.maxYaw) {
        result = CANT_REACH_TARGET;
        limb.yaw = info.maxYaw;
    } else if (!(newYaw >= info.minYaw)) {
        result = CANT_REACH_TARGET;
        limb.yaw = info.minYaw;
    }

    float newPitch;
    if (!(std::fabs(limb.pitch - pitch) >= info.pitchD)) {
        newPitch = pitch;
    } else if (!(limb.pitch >= pitch)) {
        newPitch = limb.pitch + info.pitchD;
        result = HAVENT_REACHED_TARGET;
    } else if (limb.pitch > pitch) {
        newPitch = limb.pitch - info.pitchD;
        result = HAVENT_REACHED_TARGET;
    } else {
        // Exact pitch equality: nothing stored, the yaw result
        // stands (asymmetric with yaw, TERAMATI quirk).
        newPitch = limb.pitch;
        goto clampPitch;
    }
    limb.pitch = newPitch;
clampPitch:
    if (newPitch > info.maxPitch) {
        result = CANT_REACH_TARGET;
        limb.pitch = info.maxPitch;
    } else if (!(newPitch >= info.minPitch)) {
        result = CANT_REACH_TARGET;
        limb.pitch = info.minPitch;
    }
    return result;
}

MoveLimbResult CPedIK::MoveLimb(LimbOrientation& limb, float yaw,
                                float pitch,
                                LimbMovementInfo& info,
                                float scale) {
    limb.yaw = yaw * scale;
    limb.pitch = pitch * scale;
    MoveLimbResult result = HAVENT_REACHED_TARGET;
    // fcmp/b.gt max, then fcmp/b.ge min (0x5B4540): a NaN
    // scaled angle (NaN scale/yaw/pitch) fails both and
    // clamps to the min limit with CANT_REACH_TARGET.
    if (limb.yaw > info.maxYaw) {
        result = CANT_REACH_TARGET;
        limb.yaw = info.maxYaw;
    } else if (!(limb.yaw >= info.minYaw)) {
        result = CANT_REACH_TARGET;
        limb.yaw = info.minYaw;
    }
    if (limb.pitch > info.maxPitch) {
        result = CANT_REACH_TARGET;
        limb.pitch = info.maxPitch;
    } else if (!(limb.pitch >= info.minPitch)) {
        result = CANT_REACH_TARGET;
        limb.pitch = info.minPitch;
    }
    if (result != CANT_REACH_TARGET && scale > 0.9f)
        result = REACHED_TARGET;
    return result;
}

bool CPedIK::PointGunAtPosition(const CVector& pos, float scale) {
    CPed* ped = m_pPed;
    int8 skill = CPed_GetWeaponSkill(ped);
    int32 weaponType =
        At<int32>(ped, kPedWeapons +
                           At<int8>(ped, kPedCurrentWeapon) * 0x20);
    void* weaponInfo = CWeaponInfo_GetWeaponInfo(weaponType, skill);
    const WeaponAimOffsetsLayout& aim =
        ms_aWeaponAimOffsets[At<int16>(weaponInfo, 0x6C)];

    RwMatrixTag* matrix = At<RwMatrixTag*>(ped, kPedMatrix);
    // Position falls back to the placeable posn when there is no
    // matrix, but right/at are dereferenced regardless
    // (TERAMATI quirk: a null matrix still crashes).
    RwV3d* pedPos = matrix ? &matrix->pos : &At<RwV3d>(ped, kPedPos);
    bool ducking = (At<uint32>(ped, kPedFlags) & 0x4000000u) != 0;
    float aimX = ducking ? aim.fDuckAimX : aim.fAimFromX;
    float aimZ = ducking ? aim.fDuckAimZ : aim.fAimFromZ;

    CVector gun;
    gun.x = pedPos->x + matrix->right.x * aimX;
    gun.y = pedPos->y + matrix->right.y * aimX;
    gun.z = aimX * matrix->right.z + pedPos->z;
    gun.x += matrix->at.x * aimZ;
    gun.y += matrix->at.y * aimZ;
    gun.z = aimZ * matrix->at.z + gun.z;

    float yaw = CGeneral::GetRadianAngleBetweenPoints(
        pos.x, pos.y, gun.x, gun.y);
    float dx = gun.x - pos.x;
    float dy = gun.y - pos.y;
    float dist = std::sqrt(dx * dx + dy * dy);
    float pitch = CGeneral::GetRadianAngleBetweenPoints(
        pos.z, dist, gun.z, 0.0f);
    return PointGunInDirection(yaw, pitch, false, scale);
}

bool CPedIK::PointGunInDirection(float yaw, float pitch, bool flag,
                                 float scale) {
    CPed* ped = m_pPed;
    float yawRel = CGeneral::LimitRadianAngle(
        yaw - At<float>(ped, kPedHeading));
    m_flags = (m_flags & ~3u) | 2u;

    void* clump = At<void*>(ped, kPedClump);
    void* hierarchy = GetAnimHierarchyFromSkinClump(clump);
    int32 index =
        RpHAnimIDGetIndex(hierarchy, PedFrame(ped, 4)->boneTag);
    // Quirk (TERAMATI): this matrix is created, filled with the
    // bone matrix, and destroyed without ever being read.
    RwMatrixTag* matrix = RwMatrixCreate();
    *matrix = RpHAnimHierarchyGetMatrixArray(hierarchy)[index];
    RwMatrixDestroy(matrix);

    MoveLimbResult result;
    if (scale < 0.0f)
        result = MoveLimb(m_torsoOrien, yawRel, pitch, ms_torsoInfo);
    else
        result =
            MoveLimb(m_torsoOrien, yawRel, pitch, ms_torsoInfo, scale);
    bool canMove;
    if (result == CANT_REACH_TARGET) {
        canMove = false;
    } else {
        if (result == REACHED_TARGET)
            m_flags |= 1u;
        canMove = true;
    }

    RwMatrixTag* matrices = RpHAnimHierarchyGetMatrixArray(
        GetAnimHierarchyFromSkinClump(clump));
    float headingDiff = CGeneral::LimitRadianAngle(
        std::atan2(-matrices[2].at.y, -matrices[2].at.x) -
        At<float>(ped, kPedHeading));

    RwV3d axis;
    axis.x = 0.0f;
    if (flag) {
        axis.y = std::cos(headingDiff);
        axis.z = std::sin(yawRel);
    } else {
        axis.y = -std::sin(yawRel);
        axis.z = std::cos(headingDiff);
    }
    RtQuat* quat = FrameQuat(PedFrame(ped, 1));
    RtQuatRotate(quat, &axis, m_torsoOrien.pitch * 180.0f / kPi, 2);
    RtQuatRotate(quat, &XaxisIK, m_torsoOrien.yaw * 180.0f / kPi, 2);
    SetUpdateMatricesRequired(ped);
    return canMove;
}

void CPedIK::RotateTorso(AnimBlendFrameData* frame,
                         LimbOrientation& limb, bool flag) {
    RtQuat* quat = FrameQuat(frame);
    RtQuatRotate(quat, &XaxisIK, limb.yaw * 180.0f / kPi,
                 flag ? 1 : 0);
    RtQuatRotate(quat, &ZaxisIK, limb.pitch * 180.0f / kPi, 1);
    SetUpdateMatricesRequired(m_pPed);
}

void CPedIK::RotateTorsoForArm(const CVector& pos) {
    CPed* ped = m_pPed;
    RwMatrixTag* matrix = At<RwMatrixTag*>(ped, kPedMatrix);
    RwV3d* pedPos = matrix ? &matrix->pos : &At<RwV3d>(ped, kPedPos);
    float angle = std::atan2(-(pos.x - pedPos->x), pos.y - pedPos->y);
    float heading = At<float>(ped, kPedHeading);
    if (angle > heading + kPi)
        angle += -6.2831855f;
    else if (angle < heading + -kPi)
        angle += 6.2831855f;
    float rel = angle - heading;

    // Asymmetric dead zone and step-back (TERAMATI): inside
    // [-1.0471976, 0.7853982] nothing rotates; outside, the
    // excess over the nearer threshold is halved, capped at
    // the threshold itself. NaN falls through to a NaN rotate.
    float rotateBy;
    if (rel > 0.7853982f) {
        rel += -0.7853982f;
        if (rel > 0.7853982f) {
            rotateBy = 0.7853982f;
        } else {
            if (rel == 0.0f)
                return;
            rotateBy = rel;
        }
    } else if (rel >= -1.0471976f) {
        return;
    } else {
        rel += 1.0471976f;
        if (rel < -0.34906587f) {
            rotateBy = -0.34906587f;
        } else {
            if (rel == 0.0f)
                return;
            rotateBy = rel;
        }
    }
    float angleDeg = rotateBy * 0.5f * 180.0f / kPi;
    RtQuatRotate(FrameQuat(PedFrame(ped, 5)), &XaxisIK, angleDeg, 2);
    RtQuatRotate(FrameQuat(PedFrame(ped, 1)), &XaxisIK, angleDeg, 2);
}

void CPedIK::PitchForSlope() {
    CPed* ped = m_pPed;
    void* clump = At<void*>(ped, kPedClump);
    AnimBlendFrameData* frames = ClumpFrames(clump);
    void* hierarchy = GetAnimHierarchyFromSkinClump(clump);

    int32 state = At<int32>(ped, kPedState);
    bool dyingOrDead = (state & ~1) == 54; // PED_DIE / PED_DEAD
    // bFallenDown (flags word +0x8 bit 20), TERAMATI bit.
    bool deadOrFallen =
        dyingOrDead ||
        ((At<uint8>(ped, kPedFlags + 0xA) >> 4) & 1) != 0;

    float slopePitch = m_fSlopePitch;
    bool pitchInside =
        slopePitch <= 0.01f && slopePitch >= -0.01f;
    if (!pitchInside && !dyingOrDead) {
        float add =
            At<int32>(ped, kPedMoveState) == 4 ? 0.085f : 0.1f;
        float mult = m_fSlopePitchLimitMult * 0.9f + add;
        m_fSlopePitchLimitMult = mult;
        if (slopePitch > mult * 0.5235988f) {
            slopePitch = 0.5235988f * mult;
            m_fSlopePitch = slopePitch;
        } else if (slopePitch < mult * -0.6108653f) {
            slopePitch = -0.6108653f * mult;
            m_fSlopePitch = slopePitch;
        }
        pitchInside = slopePitch <= 0.01f && slopePitch >= -0.01f;
    }

    float slopeRoll = m_fSlopeRoll;
    if (!(slopeRoll <= 0.01f && slopeRoll >= -0.01f) &&
        !dyingOrDead) {
        if (slopeRoll > 0.7853982f)
            m_fSlopeRoll = 0.7853982f;
        else if (slopeRoll < -0.7853982f)
            m_fSlopeRoll = -0.7853982f;
    }

    float bodyRoll = m_fBodyRoll;
    if (!(bodyRoll <= 0.01f && bodyRoll >= -0.01f)) {
        if (bodyRoll > 0.5235988f)
            m_fBodyRoll = 0.5235988f;
        else if (bodyRoll < -0.5235988f)
            m_fBodyRoll = -0.5235988f;
    }

    if (deadOrFallen) {
        CMatrix matrix(ClumpModelling(clump), false);
        CMatrix rotate;
        rotate.SetTranslate(0.0f, 0.0f, 1.0f);
        rotate.RotateX(-m_fSlopePitch);
        rotate.RotateY(m_fSlopeRoll);
        {
            CMatrix tmp = CMatrixMultiply(matrix, rotate);
            matrix = tmp;
        }
        matrix.tx += 0.0f; // quirk: adds literal zero (TERAMATI)
        matrix.ty += 0.0f;
        matrix.tz += -1.0f;
        matrix.UpdateRW();
        CEntity_UpdateRwFrame(ped);
    } else if (pitchInside) {
        m_fSlopePitch = 0.0f;
    } else {
        RtQuat* torsoQuat = BoneQuat(hierarchy, frames, 2);
        void* taskManager =
            static_cast<uint8*>(At<void*>(ped, kPedIntelligence)) + 8;
        void* task = CTaskManager_GetActiveTask(taskManager);
        bool specialTask = false;
        if (task) {
            // The original queries the active task twice
            // (TERAMATI quirk), then calls vtable slot 5.
            task = CTaskManager_GetActiveTask(taskManager);
            using GetTaskTypeFn = int32 (*)(void*);
            auto* vtable = *reinterpret_cast<GetTaskTypeFn**>(task);
            specialTask = vtable[5](task) == 0x403;
        }
        if (specialTask) {
            RtQuatRotate(torsoQuat, &ZaxisIK,
                         m_fSlopePitch * 180.0f / kPi, 1);
            SetUpdateMatricesRequired(ped);
        } else {
            RtQuatRotate(torsoQuat, &ZaxisIK,
                         m_fSlopePitch * -180.0f / kPi * 0.75f, 1);
            SetUpdateMatricesRequired(ped);

            // Leg bones 0x33..0x35 and 0x29..0x2B (TERAMATI
            // ids): the first bone's matrix up.z, asin'd
            // without clamping (quirk), drives all three.
            auto legGroup = [&](int32 baseId) {
                RwMatrixTag* matrices =
                    RpHAnimHierarchyGetMatrixArray(hierarchy);
                int32 index = RpHAnimIDGetIndex(hierarchy, baseId);
                float a = std::asin(matrices[index].up.z);
                RtQuatRotate(BoneQuat(hierarchy, frames, baseId),
                             &ZaxisIK, a * 30.0f * m_fSlopePitch, 2);
                RtQuatRotate(
                    BoneQuat(hierarchy, frames, baseId + 1),
                    &ZaxisIK,
                    std::fmax(-a * m_fSlopePitch, 0.0f) * -30.0f, 2);
                RtQuatRotate(
                    BoneQuat(hierarchy, frames, baseId + 2),
                    &ZaxisIK,
                    std::fmax(a, 0.0f) * -30.0f * m_fSlopePitch, 2);
            };
            legGroup(0x33);
            legGroup(0x29);

            CMatrix matrix(ClumpModelling(clump), false);
            CMatrix rotate;
            rotate.SetTranslate(0.0f, 0.0f, 0.0f);
            rotate.RotateX(m_fSlopePitch * -0.5f);
            {
                CMatrix tmp = CMatrixMultiply(matrix, rotate);
                matrix = tmp;
            }
            float scaled = std::sin(m_fSlopePitch) * 0.75f;
            RwMatrixTag* pedMatrix = At<RwMatrixTag*>(ped, kPedMatrix);
            float newX = scaled * pedMatrix->up.x + matrix.tx;
            float newY = scaled * pedMatrix->up.y + matrix.ty;
            float newZ = scaled * pedMatrix->up.z + matrix.tz;
            float cosRoll = std::cos(m_fSlopeRoll);
            matrix.tx = newX + 0.0f; // literal-zero adds, TERAMATI
            matrix.ty = newY + 0.0f;
            matrix.tz = 0.3f / cosRoll + -0.3f + newZ;
            matrix.UpdateRW();
            CEntity_UpdateRwFrame(ped);
        }
    }

    // Slope roll on leg bones 0x2B and 0x35, in both the dead/
    // fallen and the alive paths (TERAMATI flow).
    if (m_fSlopeRoll <= 0.01f && m_fSlopeRoll >= -0.01f) {
        m_fSlopeRoll = 0.0f;
    } else {
        RwV3d axis;
        axis.x = 0.0f; // set once; the second bone reuses it
        const int32 boneIds[2] = {0x2B, 0x35};
        for (int32 boneId : boneIds) {
            int32 index = RpHAnimIDGetIndex(hierarchy, boneId);
            RtQuat* quat = FrameQuat(&frames[index]);
            RwMatrixTag* matrices =
                RpHAnimHierarchyGetMatrixArray(hierarchy);
            float rel = CGeneral::LimitRadianAngle(
                std::atan2(matrices[index].at.y,
                           matrices[index].at.x) -
                At<float>(ped, kPedHeading));
            axis.y = std::cos(rel);
            axis.z = std::sin(rel);
            RtQuatRotate(quat, &axis, m_fSlopeRoll * 180.0f / kPi, 1);
        }
        SetUpdateMatricesRequired(ped);
    }

    m_flags &= ~8u;
}
