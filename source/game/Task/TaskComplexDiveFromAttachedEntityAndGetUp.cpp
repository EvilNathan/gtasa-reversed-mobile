#include "TaskComplexDiveFromAttachedEntityAndGetUp.h"

#include <cmath>
#include <cstdlib>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Ped field offsets:
// +0x08 m_transform.m_translate, +0x18 m_pMat (matrix up
// vector at +0x10, position at +0x30), +0x150
// m_pAttachToEntity, +0x6C4 m_fCurrentHeading, +0x6C8
// m_fDesiredHeading, +0x95C m_fAttachHeadingLimit (names
// from Peds/Ped.h / Core/Placeable.h / Maths/Matrix.h).
// Attached entity offsets: +0x5A m_info (nType in the low
// 3 bits), +0x68 m_vecMoveSpeed (Core/Entity.h, Ped.h).

namespace {

extern "C" {
void ExtDettachPedFromEntity(void* ped)
    asm("_ZN4CPed20DettachPedFromEntityEv");
float ExtLimitRadianAngle(float angle)
    asm("_ZN8CGeneral16LimitRadianAngleEf");
int32 ExtComputeEntityHitSide(const void* ped, void* entity)
    asm("_ZN20CPedGeometryAnalyser20ComputeEntityHitSideERK4CPedR7CEntity");
void ExtComputeEntityDirs(const void* entity, CVector* dirs)
    asm("_ZN20CPedGeometryAnalyser17ComputeEntityDirsERK7CEntityP7CVector");
void ExtComputeEntityBoundingBoxPlanes(float z, void* entity,
                                       CVector* dirs,
                                       float* planes)
    asm("_ZN20CPedGeometryAnalyser30ComputeEntityBoundingBoxPlanesEfR7CEntityP7CVectorPf");
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");

extern uint8 useDataFence asm("UseDataFence");
} // extern "C"

template <typename T>
T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}
template <typename T>
const T& At(const void* base, std::size_t off) {
    return *reinterpret_cast<const T*>(
        static_cast<const uint8*>(base) + off);
}

// Ped position: matrix position when a matrix is allocated,
// else the simple transform (the original inlines this
// select at both uses in CreateFirstSubTask, TERAMATI).
const float* PedPos(const void* ped) {
    const void* matrix = At<const void*>(ped, 0x18);
    const uint8* base = static_cast<const uint8*>(ped);
    return reinterpret_cast<const float*>(
        matrix ? static_cast<const uint8*>(matrix) + 0x30
               : base + 0x08);
}

using Self = CTaskComplexDiveFromAttachedEntityAndGetUp;

void SaveInt32(int32 value) {
    if (useDataFence)
        ExtAddDataFence();
    void* buf = std::malloc(sizeof(int32));
    *static_cast<int32*>(buf) = value;
    ExtSaveData(buf, static_cast<int32>(sizeof(int32)));
    std::free(buf);
}

} // namespace

CTask* Self::Clone() const {
    // Only the unconscious time carries over (quirk,
    // TERAMATI): vehicle/dive dir/heading flag reset.
    return new Self(m_iUnconsciousTime);
}

int32 Self::GetTaskType() const { return 513; }

CTask* Self::CreateNextSubTask(CPed* ped) {
    // No null check on the subtask, and GetTaskType is
    // asked twice (quirks, TERAMATI): detaching at 902 may
    // change what the second call reports.
    if (m_pSubTask->GetTaskType() == 902) // AchieveHeading
        ExtDettachPedFromEntity(ped);
    switch (m_pSubTask->GetTaskType()) {
    case 202: { // Pause -> GetUp, heading turned by -pi/2
        const float heading =
            ExtLimitRadianAngle(At<float>(ped, 0x6C4)) +
            (-1.5707963705062866f); // const at 0x73AB58
        At<float>(ped, 0x6C4) = heading;
        At<float>(ped, 0x6C8) = heading;
        return CTaskComplexEvasiveDiveAndGetUp::CreateSubTask(
            205);
    }
    case 205: // GetUp -> finished
        return CTaskComplexEvasiveDiveAndGetUp::CreateSubTask(
            1302);
    case 503: // EvasiveDive -> Pause
        return CTaskComplexEvasiveDiveAndGetUp::CreateSubTask(
            202);
    case 902: // AchieveHeading -> EvasiveDive
        return CTaskComplexEvasiveDiveAndGetUp::CreateSubTask(
            503);
    default:
        return nullptr;
    }
}

CTask* Self::CreateFirstSubTask(CPed* ped) {
    if (void* attached = At<void*>(ped, 0x150)) {
        const int32 side = ExtComputeEntityHitSide(ped, attached);
        CVector dirs[4];
        // The attached entity is reloaded for the dirs (and
        // again below), not reused from the check (TERAMATI).
        ExtComputeEntityDirs(At<void*>(ped, 0x150), dirs);
        m_vDiveDir = dirs[side];
        // Sides 0/2 exactly as tested in the original:
        // (side | 2) == 2 (quirk for out-of-range sides).
        if ((side | 2) == 2) {
            void* entity = At<void*>(ped, 0x150);
            if ((At<uint8>(entity, 0x5A) & 7) == 2) {
                const CVector& moveSpeed =
                    At<CVector>(entity, 0x68);
                const float dot = moveSpeed.x * m_vDiveDir.x +
                                  moveSpeed.y * m_vDiveDir.y +
                                  moveSpeed.z * m_vDiveDir.z;
                // Original skips on dot <= 0, so a NaN dot
                // still takes this path (quirk, TERAMATI).
                if (!(dot <= 0.0f)) {
                    CVector planeDirs[4];
                    float planes[4];
                    ExtComputeEntityBoundingBoxPlanes(
                        PedPos(ped)[2], entity, planeDirs,
                        planes);
                    const float* pos = PedPos(ped);
                    const float dist1 =
                        planeDirs[1].x * pos[0] +
                        planeDirs[1].y * pos[1] +
                        planeDirs[1].z * pos[2] + planes[1];
                    const float dist3 =
                        planeDirs[3].x * pos[0] +
                        planeDirs[3].y * pos[1] +
                        planeDirs[3].z * pos[2] + planes[3];
                    // Original branches on |dist1| >= |dist3|
                    // to dir 3, so NaN picks dir 1 (quirk).
                    m_vDiveDir =
                        !(std::fabs(dist1) >= std::fabs(dist3))
                            ? dirs[1]
                            : dirs[3];
                }
            }
        }
    } else {
        // Dive along the ped matrix up vector; m_pMat is
        // dereferenced without a null check (quirk,
        // TERAMATI).
        m_vDiveDir = At<CVector>(At<void*>(ped, 0x18), 0x10);
    }
    if (At<void*>(ped, 0x150))
        At<float>(ped, 0x95C) = 6.2831854820251465f; // 2*pi
    return CTaskComplexEvasiveDiveAndGetUp::CreateSubTask(
        m_bAchieveHeadingFirst ? 902 : 503);
}

CTask* Self::ControlSubTask(CPed* /*ped*/) { return m_pSubTask; }

void Self::Serialize() {
    SaveInt32(GetTaskType());
    if (GetTaskType() != 513) {
        ExtClassSerializeError(513, GetTaskType());
        return;
    }
    SaveInt32(m_iUnconsciousTime);
}
