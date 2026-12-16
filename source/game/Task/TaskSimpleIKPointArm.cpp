#include "TaskSimpleIKPointArm.h"

#include "../Core/Entity.h" // CEntity Register/CleanUpOldReference
#include "../Core/Timer.h"  // CTimer::m_snTimeInMilliseconds

// See header. All offsets/addresses/constants TERAMATI from
// the arm64 disassembly (0x5F70E4..0x5F7D8C, GetTaskType
// 0x5FC9FC) unless marked otherwise. Externals are the
// canonical reversed declarations (CTaskSimpleIKChain,
// IKChainManager_c, IKChain_c, CEntity, CTimer), so their
// mangled names match the originals without asm labels:
//   CTaskSimpleIKChain ctor (inlined default ctor in the
//     original; see header conflict note) / dtor
//   IKChainManager_c::AddIKChain, IKChain_c::UpdateEntity/
//     UpdateOffset/UpdateTarget
//   CEntity::RegisterReference/CleanUpOldReference
//   CTask::operator new/delete (Clone / D0)

namespace {
// m_armId (0x6C) lives in the base tail padding and cannot
// be a declared member yet (see header); reach it by DWARF
// offset.
int32& ArmId(CTaskSimpleIKPointArm* task) {
    return *reinterpret_cast<int32*>(
        reinterpret_cast<uint8*>(task) + 0x6C);
}
int32 ArmId(const CTaskSimpleIKPointArm* task) {
    return *reinterpret_cast<const int32*>(
        reinterpret_cast<const uint8*>(task) + 0x6C);
}
} // namespace

CTaskSimpleIKPointArm::CTaskSimpleIKPointArm(
    char* idString, int32 armId, CEntity* pEntity,
    int32 offsetBoneTag, RwV3d offsetPos, float speed,
    int32 blendTime)
    : CTaskSimpleIKChain(idString, armId == 0 ? 0x18 : 0x22,
                         RwV3d{0.05f, 0.0f, 0.0f}, 4, pEntity,
                         offsetBoneTag, offsetPos, speed,
                         999999, blendTime) {
    // The base ctor registers pEntity, sets m_nonNullEntity
    // and m_isBlendingOut = 0, and leaves m_slotID/m_blend/
    // m_endTime/m_targetBlend/m_targetTime unwritten; the
    // original additionally zeroes m_blend here (TERAMATI).
    m_blend = 0.0f;
    ArmId(this) = armId;
}

CTaskSimpleIKPointArm::~CTaskSimpleIKPointArm() = default;

CTask* CTaskSimpleIKPointArm::Clone() const {
    // The original inlines the ctor body; routing through
    // the ctor is equivalent because idString is unused.
    // m_time resets to 999999, m_isBlendingOut to 0, the
    // pivot tag is not copied, and m_nonNullEntity is
    // recomputed from the (possibly dead) entity either way.
    CTaskSimpleIKPointArm* clone = new CTaskSimpleIKPointArm(
        nullptr, ArmId(this), m_pEntity, m_offsetBoneTag,
        m_offsetPos, m_speed, m_blendTime);
    if (m_pIKChain) {
        clone->m_blend = m_blend;
        clone->m_endTime = m_endTime;
        clone->m_targetBlend = m_targetBlend;
        clone->m_targetTime = m_targetTime;
    }
    return clone;
}

int32 CTaskSimpleIKPointArm::GetTaskType() const {
    return 272;
}

bool8 CTaskSimpleIKPointArm::CreateIKChain(CPed* ped) {
    m_pivotBoneTag = 4;
    char name[] = "";
    m_pIKChain = g_ikChainMan.AddIKChain(
        name, ArmId(this) == 0 ? 1 : 2, ped,
        m_effectorBoneTag, m_effectorVec, 4, m_pEntity,
        m_offsetBoneTag, m_offsetPos, m_speed, 3);
    return m_pIKChain != nullptr ? 1 : 0;
}

void CTaskSimpleIKPointArm::UpdatePointArmInfo(
    char* /*idString*/, CEntity* pEntity,
    int32 offsetBoneTag, RwV3d offsetPos, float speed,
    int32 blendTime) {
    // m_armId and m_time are never written here (quirk,
    // TERAMATI).
    if (m_pEntity)
        m_pEntity->CleanUpOldReference(&m_pEntity);
    m_pEntity = pEntity;
    if (m_pEntity) {
        m_pEntity->RegisterReference(&m_pEntity);
        m_nonNullEntity = 1;
    } else {
        m_nonNullEntity = 0;
    }
    m_offsetBoneTag = offsetBoneTag;
    m_offsetPos = offsetPos;
    m_speed = speed;
    m_blendTime = blendTime;
    // The original reads the uint32 global as a signed word
    // (TERAMATI).
    const int32 now =
        static_cast<int32>(CTimer::m_snTimeInMilliseconds);
    m_endTime = now + 999999;
    m_targetBlend = 1.0f;
    m_targetTime = now + blendTime;
    m_isBlendingOut = 0;
    if (m_pIKChain) {
        m_pIKChain->UpdateEntity(m_pEntity);
        m_pIKChain->UpdateOffset(m_offsetBoneTag, m_offsetPos);
        m_pIKChain->UpdateTarget(1);
    }
}

CEntity* CTaskSimpleIKPointArm::GetPointAtEntity() {
    return m_pEntity;
}
