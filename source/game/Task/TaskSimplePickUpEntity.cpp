// CTaskSimplePickUpEntity — see TaskSimplePickUpEntity.h.
// Bodies reimplemented from the arm64 disassembly at
// 0x65F9F8..0x65FC34 (ctors), 0x6622B4 (D0, implicit) and
// 0x6622D8..0x662480 (Clone/GetTaskType) of the locked target
// build. Reversed, NOT verified on device.
//
// In the original, ctors 1/3 and both Clone paths inline the
// corresponding CTaskSimpleHoldEntity ctor (calling only
// CTaskSimple C2, CEntity::RegisterReference and
// CAnimManager::AddAnimBlockRef directly); ctor 2 calls
// CTaskSimpleHoldEntity ctor 2 outright. Delegating to the
// reversed HoldEntity ctors here writes exactly the same
// fields in the same order (TERAMATI field-by-field against
// the disassembly, including the unwritten m_fHeadingOffset/
// m_nAnimFlags quirks), so no raw-offset access is needed.
// m_fTimeToAttach and the m_vecTargetOffset zeroing are
// assigned in the body, after the base ctor, matching the
// original store order.

#include "TaskSimplePickUpEntity.h"

namespace {
constexpr int32 kTypePickUp = 308;
} // namespace

CTaskSimplePickUpEntity::CTaskSimplePickUpEntity(
    CEntity* entity, const CVector* offset, uint8 boneId,
    uint8 orientateFlags, AnimationId animId,
    AssocGroupId animGroup, float timeToAttach)
    : CTaskSimpleHoldEntity(entity, offset, boneId,
                            orientateFlags, animId, animGroup,
                            false) {
    m_fTimeToAttach = timeToAttach;
    m_vecTargetOffset = CVector(0.0f, 0.0f, 0.0f);
}

CTaskSimplePickUpEntity::CTaskSimplePickUpEntity(
    CEntity* entity, const CVector* offset, uint8 boneId,
    uint8 orientateFlags, const char* animName,
    const char* blockName, int32 animFlags, float timeToAttach)
    : CTaskSimpleHoldEntity(entity, offset, boneId,
                            orientateFlags, animName, blockName,
                            animFlags) {
    m_fTimeToAttach = timeToAttach;
    m_vecTargetOffset = CVector(0.0f, 0.0f, 0.0f);
}

CTaskSimplePickUpEntity::CTaskSimplePickUpEntity(
    CEntity* entity, const CVector* offset, uint8 boneId,
    uint8 orientateFlags, CAnimBlock* animBlock,
    CAnimBlendHierarchy* animHierarchy, int32 animFlags,
    float timeToAttach)
    : CTaskSimpleHoldEntity(entity, offset, boneId,
                            orientateFlags, animBlock,
                            animHierarchy, animFlags) {
    m_fTimeToAttach = timeToAttach;
    m_vecTargetOffset = CVector(0.0f, 0.0f, 0.0f);
}

CTask* CTaskSimplePickUpEntity::Clone() const {
    // Allocation is CTask::operator new(0x68) in the original
    // (TERAMATI); plain new on this class does the same.
    // m_vecTargetOffset is deliberately NOT copied: the ctor
    // zeroes it in the clone (quirk, TERAMATI).
    if (m_pAnimHierarchy)
        return new CTaskSimplePickUpEntity(
            m_pHoldEntity, &m_vecAttachOffset, m_nBoneId,
            m_nOrientateFlags, m_pAnimBlock, m_pAnimHierarchy,
            m_nAnimFlags, m_fTimeToAttach);
    return new CTaskSimplePickUpEntity(
        m_pHoldEntity, &m_vecAttachOffset, m_nBoneId,
        m_nOrientateFlags, m_nAnimId, m_nAnimGroup,
        m_fTimeToAttach);
}

int32 CTaskSimplePickUpEntity::GetTaskType() const {
    return kTypePickUp;
}
