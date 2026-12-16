#include "TaskSimpleRunAnimLoopedMiddle.h"

#include <cstddef>
#include <cstring>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Raw field offsets:
// CPed +0x20 RpClump*. CAnimBlendAssociation +0x28
// m_pAnimBlendHierarchy, +0x38 m_fCurrentTime, +0x40
// m_fTimeStep, +0x46 m_bitsFlag (names from the reversed
// AnimBlendAssociation.h). CAnimBlendHierarchy +0x18
// m_fTotalTime (reversed AnimBlendHierarchy.h).

namespace {

extern "C" {
void* ExtGetAnimationBlock(const char* groupName)
    asm("_ZN12CAnimManager17GetAnimationBlockEPKc");
void* ExtGetAnimation(const char* animName, const void* block)
    asm("_ZN12CAnimManager12GetAnimationEPKcPK10CAnimBlock");
void* ExtBlendAnimationGroup(void* clump, int32 animGroup,
                             int32 animID, float blendDelta)
    asm("_ZN12CAnimManager14BlendAnimationEP7RpClump"
        "12AssocGroupId11AnimationIdf");
void* ExtBlendAnimationHierarchy(void* clump, void* hierarchy,
                                 int32 flags, float blendDelta)
    asm("_ZN12CAnimManager14BlendAnimationEP7RpClump"
        "P19CAnimBlendHierarchyif");
void* ExtRpAnimBlendClumpGetAssociation(void* clump, uint32 animID)
    asm("_Z30RpAnimBlendClumpGetAssociationP7RpClumpj");
void ExtSetFinishCallback(void* association, void* callback,
                          void* data)
    asm("_ZN21CAnimBlendAssociation17SetFinishCallbackE"
        "PFvPS_PvES1_");
void ExtSetCurrentTime(void* association, float time)
    asm("_ZN21CAnimBlendAssociation14SetCurrentTimeEf");

extern uint32 timerMs asm("_ZN6CTimer22m_snTimeInMillisecondsE");
} // extern "C"

template <typename T>
T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}

using Self = CTaskSimpleRunAnimLoopedMiddle;

} // namespace

Self::CTaskSimpleRunAnimLoopedMiddle(AssocGroupId animGroup,
                                     AnimationId animID,
                                     float fBlendDelta,
                                     float loopStartRatio,
                                     float loopEndRatio,
                                     int32 loopTime,
                                     bool bHoldLastFrame)
    : CTaskSimpleAnim(bHoldLastFrame), m_animGroup(animGroup),
      m_animID(animID), m_flags(0), m_pAnimHierarchy(nullptr),
      m_fBlendDelta(fBlendDelta), m_loopStartRatio(loopStartRatio),
      m_loopEndRatio(loopEndRatio), m_loopTime(loopTime),
      m_iTaskType(424) {
    // Base ctor cleared flag bits 0/1 and set bit2 from
    // bHoldLastFrame, preserving bits 3..7 from the allocation
    // (TERAMATI mask 0xF8). Timer start/duration/active/stopped
    // zeroed; its pad bytes, the name buffers and the loop
    // times are untouched (quirks kept).
    m_timer.m_iStartTime = 0;
    m_timer.m_iDuration = 0;
    m_timer.m_bIsActive = 0;
    m_timer.m_bIsStopped = 0;
}

Self::CTaskSimpleRunAnimLoopedMiddle(const char* pAnimName,
                                     const char* pAnimGroupName,
                                     int32 flags, float fBlendDelta,
                                     float loopStartRatio,
                                     float loopEndRatio,
                                     int32 loopTime,
                                     bool bHoldLastFrame)
    : CTaskSimpleAnim(bHoldLastFrame),
      m_animGroup(static_cast<AssocGroupId>(0)),
      m_animID(static_cast<AnimationId>(191)), m_flags(flags),
      m_fBlendDelta(fBlendDelta), m_loopStartRatio(loopStartRatio),
      m_loopEndRatio(loopEndRatio), m_loopTime(loopTime),
      m_iTaskType(424) {
    m_timer.m_iStartTime = 0;
    m_timer.m_iDuration = 0;
    m_timer.m_bIsActive = 0;
    m_timer.m_bIsStopped = 0;
    // Unbounded strcpy into 24/16-byte buffers (quirk kept).
    std::strcpy(m_animName, pAnimName);
    std::strcpy(m_animGroupName, pAnimGroupName);
    // No null check on the block before GetAnimation, unlike
    // CTaskSimpleRunNamedAnim (TERAMATI quirk).
    m_pAnimHierarchy = static_cast<CAnimBlendHierarchy*>(
        ExtGetAnimation(m_animName,
                        ExtGetAnimationBlock(m_animGroupName)));
    // m_loopStartTime/m_loopEndTime deliberately untouched.
}

CTask* Self::Clone() const {
    // Flavour chosen by the hierarchy pointer, not by which
    // ctor built this task (TERAMATI): a named task whose
    // hierarchy failed to resolve clones through the group
    // ctor with the 0/191 sentinel, and vice versa the named
    // clone re-resolves the hierarchy by name.
    if (m_pAnimHierarchy)
        return new Self(m_animName, m_animGroupName, m_flags,
                        m_fBlendDelta, m_loopStartRatio,
                        m_loopEndRatio, m_loopTime,
                        m_bHoldLastFrame != 0);
    return new Self(m_animGroup, m_animID, m_fBlendDelta,
                    m_loopStartRatio, m_loopEndRatio, m_loopTime,
                    m_bHoldLastFrame != 0);
}

int32 Self::GetTaskType() const { return m_iTaskType; }

bool Self::ProcessPed(CPed* ped) {
    if (m_bIsFinished)
        return true;
    // The association query passes (m_animID == 0) as the anim
    // id, not m_animID itself (TERAMATI quirk). Only when
    // m_pAnim is set AND that query finds nothing does the
    // loop-middle logic below run; otherwise the anim is
    // (re)started inline — not via StartAnim, this path also
    // sets the loop times and arms the timer.
    if (m_pAnim &&
        !ExtRpAnimBlendClumpGetAssociation(
            At<void*>(ped, 0x20), m_animID == 0 ? 1u : 0u)) {
        if (m_timer.m_bIsActive) {
            if (m_timer.m_bIsStopped) {
                m_timer.m_bIsStopped = 0;
                m_timer.m_iStartTime = static_cast<int32>(timerMs);
            }
            // Unsigned expiry compare (TERAMATI b.ls): once
            // start+duration <= now the looping stops and the
            // anim is left to finish on its own.
            if (static_cast<uint32>(m_timer.m_iStartTime +
                                    m_timer.m_iDuration) <= timerMs)
                return false;
        }
        // m_pAnim is non-null on every path reaching here in
        // the original; the check only pins the return value.
        if (!m_pAnim)
            return false;
        const float currentTime = At<float>(m_pAnim, 0x38);
        if (!(currentTime > m_loopEndTime))
            return false;
        // Only loop if the end was crossed within the last
        // time step (TERAMATI); a bigger overshoot is left.
        if (currentTime - At<float>(m_pAnim, 0x40) >
            m_loopEndTime)
            return false;
        ExtSetCurrentTime(m_pAnim, m_loopStartTime);
        At<uint16>(m_pAnim, 0x46) |= 1;
        return false;
    }

    // Inline start; no null check on the blend result before
    // the callback or the hierarchy dereference (quirks).
    m_pAnim = static_cast<CAnimBlendAssociation*>(
        m_pAnimHierarchy
            ? ExtBlendAnimationHierarchy(At<void*>(ped, 0x20),
                                         m_pAnimHierarchy,
                                         m_flags, m_fBlendDelta)
            : ExtBlendAnimationGroup(At<void*>(ped, 0x20),
                                     m_animGroup, m_animID,
                                     m_fBlendDelta));
    ExtSetFinishCallback(
        m_pAnim,
        reinterpret_cast<void*>(
            &CTaskSimpleAnim::FinishRunAnimCB),
        this);
    // Total time re-read for each ratio (TERAMATI).
    m_loopStartTime =
        m_loopStartRatio *
        At<float>(At<void*>(m_pAnim, 0x28), 0x18);
    m_loopEndTime =
        m_loopEndRatio *
        At<float>(At<void*>(m_pAnim, 0x28), 0x18);
    m_timer.m_iStartTime = static_cast<int32>(timerMs);
    m_timer.m_iDuration = m_loopTime;
    m_timer.m_bIsActive = 1;
    // m_bIsStopped deliberately untouched (quirk).
    return false;
}

void Self::StartAnim(CPed* ped) {
    // Blend + finish callback only: no loop times, no timer,
    // no null check on the blend result (TERAMATI quirks).
    m_pAnim = static_cast<CAnimBlendAssociation*>(
        m_pAnimHierarchy
            ? ExtBlendAnimationHierarchy(At<void*>(ped, 0x20),
                                         m_pAnimHierarchy,
                                         m_flags, m_fBlendDelta)
            : ExtBlendAnimationGroup(At<void*>(ped, 0x20),
                                     m_animGroup, m_animID,
                                     m_fBlendDelta));
    ExtSetFinishCallback(
        m_pAnim,
        reinterpret_cast<void*>(
            &CTaskSimpleAnim::FinishRunAnimCB),
        this);
}
