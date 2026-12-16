#include "TaskSimpleRunAnim.h"

#include <cstddef>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Raw field offset:
// CPed +0x20 RpClump*.

namespace {

extern "C" {
void* ExtBlendAnimation(void* clump, int32 animGroup, int32 animID,
                        float blendDelta)
    asm("_ZN12CAnimManager14BlendAnimationEP7RpClump"
        "12AssocGroupId11AnimationIdf");
void* ExtRpAnimBlendClumpGetAssociation(void* clump, uint32 animID)
    asm("_Z30RpAnimBlendClumpGetAssociationP7RpClumpj");
void ExtSetFinishCallback(void* association, void* callback,
                          void* data)
    asm("_ZN21CAnimBlendAssociation17SetFinishCallbackE"
        "PFvPS_PvES1_");
} // extern "C"

template <typename T>
T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}

using Self = CTaskSimpleRunAnim;

} // namespace

Self::CTaskSimpleRunAnim(AssocGroupId animGroup,
                         AnimationId animID, float fBlendDelta,
                         bool bHoldLastFrame)
    : CTaskSimpleAnim(bHoldLastFrame), m_animGroup(animGroup),
      m_animID(animID), m_fBlendDelta(fBlendDelta),
      m_iTaskType(400) {
    // Base ctor cleared bits 0/1 and set bit2 from
    // bHoldLastFrame, preserving flag bits 3..7 from the
    // allocation (TERAMATI mask 0xF8). The pad bytes at
    // 0x19..0x1B and 0x2A..0x2F are untouched (quirk kept).
}

Self::CTaskSimpleRunAnim(AssocGroupId animGroup,
                         AnimationId animID, float fBlendDelta,
                         int32 iTaskType, const char* pTaskName,
                         bool bHoldLastFrame)
    : CTaskSimpleAnim(bHoldLastFrame), m_animGroup(animGroup),
      m_animID(animID), m_fBlendDelta(fBlendDelta),
      m_iTaskType(static_cast<uint16>(iTaskType)) {
    (void)pTaskName; // never read in the original (TERAMATI)
}

CTask* Self::Clone() const {
    // Short ctor: a custom m_iTaskType resets to 400 (quirk).
    return new Self(m_animGroup, m_animID, m_fBlendDelta,
                    m_bHoldLastFrame != 0);
}

int32 Self::GetTaskType() const { return m_iTaskType; }

bool Self::ProcessPed(CPed* ped) {
    if (m_bIsFinished)
        return true;
    if (m_pAnim)
        return m_bIsFinished != 0;
    if (ExtRpAnimBlendClumpGetAssociation(
            At<void*>(ped, 0x20),
            static_cast<uint32>(m_animID)))
        return m_bIsFinished != 0;

    // Inline start (not a StartAnim call, TERAMATI); no null
    // check on the blend result before the callback.
    m_pAnim = static_cast<CAnimBlendAssociation*>(
        ExtBlendAnimation(At<void*>(ped, 0x20), m_animGroup,
                          m_animID, m_fBlendDelta));
    ExtSetFinishCallback(
        m_pAnim,
        reinterpret_cast<void*>(
            &CTaskSimpleAnim::FinishRunAnimCB),
        this);
    // Flag re-read after the callback registration (TERAMATI).
    return m_bIsFinished != 0;
}

void Self::StartAnim(CPed* ped) {
    // No association check and no null check on the blend
    // result before the callback (TERAMATI quirks).
    m_pAnim = static_cast<CAnimBlendAssociation*>(
        ExtBlendAnimation(At<void*>(ped, 0x20), m_animGroup,
                          m_animID, m_fBlendDelta));
    ExtSetFinishCallback(
        m_pAnim,
        reinterpret_cast<void*>(
            &CTaskSimpleAnim::FinishRunAnimCB),
        this);
}
