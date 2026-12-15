#include "TaskSimpleIKLookAt.h"

#include "../Core/Entity.h" // CEntity Register/CleanUpOldReference
#include "../Core/Timer.h"  // CTimer::m_snTimeInMilliseconds

// See header. All offsets/addresses/constants TERAMATI from
// the arm64 disassembly (0x5F70E4..0x5F7988, GetTaskType
// 0x5FC9F4) unless marked otherwise. Externals are the
// canonical reversed declarations (CTaskSimpleIKChain,
// IKChainManager_c, IKChain_c, CEntity, CTimer), so their
// mangled names match the originals without asm labels:
//   CTaskSimpleIKChain ctor (inlined default ctor in the
//     original; see header conflict note) / dtor
//   IKChainManager_c::AddIKChain, IKChain_c::ClampLimits/
//     UpdateEntity/UpdateOffset/UpdateTarget
//   CEntity::RegisterReference/CleanUpOldReference
//   CTask::operator new/delete (Clone / D0)

namespace {
// m_useTorso (0x6C) / m_priority (0x6D) live in the base
// tail padding and cannot be declared members yet (see
// header); reach them by DWARF offset.
bool8& UseTorso(CTaskSimpleIKLookAt* task) {
    return *reinterpret_cast<bool8*>(
        reinterpret_cast<uint8*>(task) + 0x6C);
}
bool8 UseTorso(const CTaskSimpleIKLookAt* task) {
    return *reinterpret_cast<const bool8*>(
        reinterpret_cast<const uint8*>(task) + 0x6C);
}
int8& Priority(CTaskSimpleIKLookAt* task) {
    return *reinterpret_cast<int8*>(
        reinterpret_cast<uint8*>(task) + 0x6D);
}
int8 Priority(const CTaskSimpleIKLookAt* task) {
    return *reinterpret_cast<const int8*>(
        reinterpret_cast<const uint8*>(task) + 0x6D);
}
} // namespace

CTaskSimpleIKLookAt::CTaskSimpleIKLookAt(
    char* idString, CEntity* pEntity, int32 time,
    int32 offsetBoneTag, RwV3d offsetPos, bool8 useTorso,
    float speed, int32 blendTime, int32 priority)
    : CTaskSimpleIKChain(idString, 5, RwV3d{0.0f, 0.05f, 0.0f},
                         4, pEntity, offsetBoneTag, offsetPos,
                         speed, time, blendTime) {
    // The base ctor registers pEntity, sets m_nonNullEntity
    // and m_isBlendingOut = 0, and leaves m_slotID/m_blend/
    // m_endTime/m_targetBlend/m_targetTime unwritten; the
    // original additionally zeroes m_blend here (TERAMATI).
    m_blend = 0.0f;
    UseTorso(this) = useTorso;
    Priority(this) = static_cast<int8>(priority);
}

CTaskSimpleIKLookAt::~CTaskSimpleIKLookAt() = default;

CTask* CTaskSimpleIKLookAt::Clone() const {
    // The original inlines the ctor body; routing through
    // the ctor is equivalent because idString is unused and
    // m_useTorso/m_priority are already bool8/int8.
    // m_isBlendingOut resets to 0 and m_nonNullEntity is
    // recomputed from the (possibly dead) entity either way.
    CTaskSimpleIKLookAt* clone = new CTaskSimpleIKLookAt(
        nullptr, m_pEntity, m_time, m_offsetBoneTag,
        m_offsetPos, UseTorso(this), m_speed, m_blendTime,
        Priority(this));
    if (m_pIKChain) {
        clone->m_blend = m_blend;
        clone->m_endTime = m_endTime;
        clone->m_targetBlend = m_targetBlend;
        clone->m_targetTime = m_targetTime;
        clone->m_pivotBoneTag = m_pivotBoneTag;
    }
    return clone;
}

int32 CTaskSimpleIKLookAt::GetTaskType() const { return 266; }

bool8 CTaskSimpleIKLookAt::CreateIKChain(CPed* ped) {
    m_pivotBoneTag = 4;
    char name[] = "";
    m_pIKChain = g_ikChainMan.AddIKChain(
        name, 0, ped, m_effectorBoneTag, m_effectorVec, 4,
        m_pEntity, m_offsetBoneTag, m_offsetPos, m_speed,
        Priority(this));
    if (!m_pIKChain)
        return 0;
    m_pIKChain->ClampLimits(5, 0, 1, 0, 1);
    return 1;
}

void CTaskSimpleIKLookAt::UpdateLookAtInfo(
    char* /*idString*/, CPed* /*ped*/, CEntity* pEntity,
    int32 time, int32 offsetBoneTag, RwV3d offsetPos,
    bool8 useTorso, float speed, int32 blendTime,
    int32 /*priority*/) {
    // priority is never stored (quirk, TERAMATI).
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
    UseTorso(this) = useTorso;
    m_time = time;
    m_blendTime = blendTime;
    // No time == -1 special case here (quirk): m_endTime is
    // now + time either way. The original reads the uint32
    // global as a signed word (TERAMATI).
    const int32 now =
        static_cast<int32>(CTimer::m_snTimeInMilliseconds);
    m_endTime = now + time;
    m_targetBlend = 1.0f;
    m_targetTime = now + blendTime;
    m_isBlendingOut = 0;
    if (m_pIKChain) {
        m_pIKChain->UpdateEntity(m_pEntity);
        m_pIKChain->UpdateOffset(m_offsetBoneTag, m_offsetPos);
        m_pIKChain->UpdateTarget(1);
    }
}

CEntity* CTaskSimpleIKLookAt::GetLookAtEntity() {
    return m_pEntity;
}

CVector CTaskSimpleIKLookAt::GetLookAtOffset() {
    return CVector(m_offsetPos.x, m_offsetPos.y, m_offsetPos.z);
}
