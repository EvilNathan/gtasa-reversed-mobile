// CTaskSimplePutDownEntity — see TaskSimplePutDownEntity.h.
// Bodies reimplemented from the arm64 disassembly at
// 0x65FC34..0x65FEC0 (ctors), 0x662480 (D0, implicit) and
// 0x6624A4..0x662644 (Clone/GetTaskType) of the locked target
// build. Reversed, NOT verified on device.
//
// In the original, ctors 1/3, the default ctor and both Clone
// paths inline the corresponding CTaskSimpleHoldEntity ctor
// (calling only CTaskSimple C2, CEntity::RegisterReference and
// CAnimManager::AddAnimBlockRef directly); ctor 2 calls
// CTaskSimpleHoldEntity ctor 2 outright. Delegating to the
// reversed HoldEntity ctors here writes exactly the same
// fields in the same order (TERAMATI field-by-field against
// the disassembly, including the unwritten m_fHeadingOffset/
// m_nAnimFlags quirks), so no raw-offset access is needed.
// m_fTimeToDrop is assigned in the body, after the base ctor,
// matching the original store order.

#include "TaskSimplePutDownEntity.h"

namespace {
constexpr int32 kAnimNone = 0xBF;
constexpr int32 kTypePutDown = 309;
} // namespace

CTaskSimplePutDownEntity::CTaskSimplePutDownEntity(
    CEntity* entity, const CVector* offset, uint8 boneId,
    uint8 orientateFlags, AnimationId animId,
    AssocGroupId animGroup, float timeToDrop)
    : CTaskSimpleHoldEntity(entity, offset, boneId,
                            orientateFlags, animId, animGroup,
                            false) {
    m_fTimeToDrop = timeToDrop;
}

CTaskSimplePutDownEntity::CTaskSimplePutDownEntity(
    CEntity* entity, const CVector* offset, uint8 boneId,
    uint8 orientateFlags, const char* animName,
    const char* blockName, int32 animFlags, float timeToDrop)
    : CTaskSimpleHoldEntity(entity, offset, boneId,
                            orientateFlags, animName, blockName,
                            animFlags) {
    m_fTimeToDrop = timeToDrop;
}

CTaskSimplePutDownEntity::CTaskSimplePutDownEntity(
    CEntity* entity, const CVector* offset, uint8 boneId,
    uint8 orientateFlags, CAnimBlock* animBlock,
    CAnimBlendHierarchy* animHierarchy, int32 animFlags,
    float timeToDrop)
    : CTaskSimpleHoldEntity(entity, offset, boneId,
                            orientateFlags, animBlock,
                            animHierarchy, animFlags) {
    m_fTimeToDrop = timeToDrop;
}

// Original writes the fields inline after CTaskSimple C2
// (entity nullptr, offset zero, bone 6, orientate 1, animId
// 0xBF, group 0, block/hierarchy/anim nullptr, finished false,
// first-time true, dont-drop false, time 0.6f; heading/flags
// unwritten). HoldEntity ctor 1 with these arguments writes
// exactly that set (no RegisterReference: entity is nullptr),
// so delegate to it.
CTaskSimplePutDownEntity::CTaskSimplePutDownEntity()
    : CTaskSimpleHoldEntity(
          nullptr, nullptr, 6, 1,
          static_cast<AnimationId>(kAnimNone),
          static_cast<AssocGroupId>(0), false) {
    m_fTimeToDrop = 0.6f;
}

CTask* CTaskSimplePutDownEntity::Clone() const {
    // Allocation is CTask::operator new(0x60) in the original
    // (TERAMATI); plain new on this class does the same.
    if (m_pAnimHierarchy)
        return new CTaskSimplePutDownEntity(
            m_pHoldEntity, &m_vecAttachOffset, m_nBoneId,
            m_nOrientateFlags, m_pAnimBlock, m_pAnimHierarchy,
            m_nAnimFlags, m_fTimeToDrop);
    return new CTaskSimplePutDownEntity(
        m_pHoldEntity, &m_vecAttachOffset, m_nBoneId,
        m_nOrientateFlags, m_nAnimId, m_nAnimGroup,
        m_fTimeToDrop);
}

int32 CTaskSimplePutDownEntity::GetTaskType() const {
    return kTypePutDown;
}
