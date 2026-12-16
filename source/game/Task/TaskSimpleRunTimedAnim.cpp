#include "TaskSimpleRunTimedAnim.h"

#include <cstddef>
#include <cstdlib>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Raw field offsets:
// CPed +0x20 RpClump*.

namespace {

extern "C" {
void* ExtBlendAnimation(void* clump, int32 animGroup, int32 animID,
                        float blendDelta)
    asm("_ZN12CAnimManager14BlendAnimationEP7RpClump"
        "12AssocGroupId11AnimationIdf");
void* ExtRpAnimBlendClumpGetAssociation(void* clump, uint32 animID)
    asm("_Z30RpAnimBlendClumpGetAssociationP7RpClumpj");
void ExtSetDeleteCallback(void* association, void* callback,
                          void* data)
    asm("_ZN21CAnimBlendAssociation17SetDeleteCallbackE"
        "PFvPS_PvES1_");

void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");

extern uint8 useDataFence asm("UseDataFence");
extern uint32 timerMs asm("_ZN6CTimer22m_snTimeInMillisecondsE");
} // extern "C"

template <typename T>
T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}

using Self = CTaskSimpleRunTimedAnim;

template <typename T>
void SaveValue(T value) {
    if (useDataFence)
        ExtAddDataFence();
    void* buf = std::malloc(sizeof(T));
    *static_cast<T*>(buf) = value;
    ExtSaveData(buf, static_cast<int32>(sizeof(T)));
    std::free(buf);
}

} // namespace

Self::CTaskSimpleRunTimedAnim(AssocGroupId animGroup,
                              AnimationId animID, float fBlendDelta,
                              float fBlendOutDelta, int32 iDuration,
                              bool bHoldLastFrame)
    : CTaskSimpleAnim(bHoldLastFrame), m_animGroup(animGroup),
      m_animID(animID), m_fBlendDelta(fBlendDelta),
      m_fBlendOutDelta(fBlendOutDelta), m_iDuration(iDuration),
      m_iTaskType(402) {
    // Base ctor cleared bits 0/1 and set bit2 from bHoldLastFrame,
    // preserving flag bits 3..7 from the allocation (TERAMATI
    // mask 0xF8). Timer zeroed; its pad bytes at 0x3A and the
    // tail pad at 0x3E are untouched (quirk kept).
    m_timer.m_iStartTime = 0;
    m_timer.m_iDuration = 0;
    m_timer.m_bIsActive = 0;
    m_timer.m_bIsStopped = 0;
}

Self::CTaskSimpleRunTimedAnim(AssocGroupId animGroup,
                              AnimationId animID, float fBlendDelta,
                              float fBlendOutDelta, int32 iDuration,
                              int32 iTaskType, const char* taskName,
                              bool bHoldLastFrame)
    : CTaskSimpleAnim(bHoldLastFrame), m_animGroup(animGroup),
      m_animID(animID), m_fBlendDelta(fBlendDelta),
      m_fBlendOutDelta(fBlendOutDelta), m_iDuration(iDuration),
      m_iTaskType(static_cast<uint16>(iTaskType)) {
    (void)taskName; // never read in the original (TERAMATI)
    m_timer.m_iStartTime = 0;
    m_timer.m_iDuration = 0;
    m_timer.m_bIsActive = 0;
    m_timer.m_bIsStopped = 0;
}

CTask* Self::Clone() const {
    // Short ctor: a custom m_iTaskType resets to 402 (quirk).
    return new Self(m_animGroup, m_animID, m_fBlendDelta,
                    m_fBlendOutDelta, m_iDuration,
                    m_bHoldLastFrame != 0);
}

int32 Self::GetTaskType() const { return m_iTaskType; }

bool Self::ProcessPed(CPed* ped) {
    if (m_bIsFinished)
        return true;

    if (m_timer.m_bIsActive) {
        if (m_timer.m_bIsStopped) {
            m_timer.m_bIsStopped = 0;
            m_timer.m_iStartTime = static_cast<int32>(timerMs);
        }
        // Unsigned expiry compare (TERAMATI b.hi): expired when
        // start+duration <= now, wrapping included.
        if (static_cast<uint32>(m_timer.m_iStartTime +
                                m_timer.m_iDuration) <= timerMs) {
            // Virtual MakeAbortable (slot 7); its result is
            // ignored and control falls through to the anim check
            // below, which may start the anim again (quirk).
            MakeAbortable(ped, 0, nullptr);
        }
    }

    if (m_pAnim)
        return m_bIsFinished != 0;
    if (ExtRpAnimBlendClumpGetAssociation(At<void*>(ped, 0x20),
                                          static_cast<uint32>(
                                              m_animID)))
        return m_bIsFinished != 0;

    // Inline start (not StartAnim): this path arms the timer.
    // m_bIsStopped is deliberately untouched here (quirk), so an
    // inactive-but-stopped timer starts stopped.
    m_timer.m_bIsActive = 1;
    m_timer.m_iStartTime = static_cast<int32>(timerMs);
    m_timer.m_iDuration = m_iDuration;
    m_pAnim = static_cast<CAnimBlendAssociation*>(ExtBlendAnimation(
        At<void*>(ped, 0x20), m_animGroup, m_animID, m_fBlendDelta));
    ExtSetDeleteCallback(
        m_pAnim,
        reinterpret_cast<void*>(&CTaskSimpleAnim::FinishRunAnimCB),
        this);
    return m_bIsFinished != 0;
}

void Self::StartAnim(CPed* ped) {
    // No timer arming and no null check on the blend result
    // before the callback (TERAMATI quirks, unlike ProcessPed's
    // inline start which arms the timer).
    m_pAnim = static_cast<CAnimBlendAssociation*>(ExtBlendAnimation(
        At<void*>(ped, 0x20), m_animGroup, m_animID, m_fBlendDelta));
    ExtSetDeleteCallback(
        m_pAnim,
        reinterpret_cast<void*>(&CTaskSimpleAnim::FinishRunAnimCB),
        this);
}

void Self::Serialize() {
    SaveValue<int32>(GetTaskType());
    // GetTaskType() returns m_iTaskType, so this only fires for a
    // subclass overriding it (TERAMATI compare against the raw
    // uint16 member). Duration/hold/task type are not saved
    // beyond the type word above.
    if (GetTaskType() != m_iTaskType) {
        ExtClassSerializeError(m_iTaskType, GetTaskType());
        return;
    }
    SaveValue<int32>(m_animGroup);
    SaveValue<int32>(m_animID);
    SaveValue<float>(m_fBlendDelta);
    SaveValue<float>(m_fBlendOutDelta);
}
