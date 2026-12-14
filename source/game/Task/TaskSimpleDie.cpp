// CTaskSimpleDie — see TaskSimpleDie.h. Bodies reimplemented
// from the arm64 disassembly at 0x5EFD40..0x5F01BC and
// 0x5FA7AC..0x5FA868 (Clone/GetTaskType) of the locked target
// build. Reversed, NOT verified on device.
//
// Raw-offset field map for the forward-declared classes
// (TERAMATI from the accesses below; names INFERENSI where the
// owning class is not reversed yet):
//   CPed: +0x20 clump, +0x28 entity flag qword (bit 0 tested),
//     +0x64 flag word (bits 8 and 13 tested), +0x538
//     intelligence* (event group at +0xC8 inside it), +0x584
//     ped flag qword (bit 0 tested), +0x58C second flag qword
//     (bit 37 = death-event pending, set/cleared here), +0x698
//     flag word (bit 3 set every ProcessPed), +0x6AC health,
//     +0x6D8 ground physical* (its +0x64 byte bit 2 tested),
//     +0x92C time of death. Vtable slot 24 is called on the
//     priority-2 abort path (name BELUM TERBUKTI).
//   CAnimBlendAssociation: +0x34 blend delta, +0x3C speed,
//     +0x46 flags (uint16; bit 3 cleared in StartAnim).
//   CEvent: vtable slot 2 returns the event type (10 tested
//     in MakeAbortable). CEventDeath is 0x18 bytes (DWARF).

#include "TaskSimpleDie.h"

#include <cstddef>

namespace {

template <typename T>
T& At(void* p, int32 offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(p) + offset);
}
template <typename T>
const T& At(const void* p, int32 offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const char*>(p) + offset);
}

using AnimCallback = void (*)(CAnimBlendAssociation*, void*);

// --- externals (asm labels, original mangled names) ------------
extern "C" {
void ExtDefaultAnimCB(CAnimBlendAssociation* anim, void* data)
    asm("_ZN20CDefaultAnimCallback13DefaultAnimCBEP21CAnimBlendAssociationPv");
void ExtSetFinishCallback(void* anim, AnimCallback cb, void* data)
    asm("_ZN21CAnimBlendAssociation17SetFinishCallbackEPFvPS_PvES1_");
void* ExtBlendAnimationGroup(void* clump, int32 group, int32 anim,
                             float delta)
    asm("_ZN12CAnimManager14BlendAnimationEP7RpClump12AssocGroupId11AnimationIdf");
void* ExtBlendAnimationHierarchy(void* clump, void* hierarchy,
                                 int32 flags, float delta)
    asm("_ZN12CAnimManager14BlendAnimationEP7RpClumpP19CAnimBlendHierarchyif");
void* ExtGetAnimationBlock(const char* name)
    asm("_ZN12CAnimManager17GetAnimationBlockEPKc");
void* ExtGetAnimation(const char* name, const void* block)
    asm("_ZN12CAnimManager12GetAnimationEPKcPK10CAnimBlock");
void ExtSetPedState(void* ped, int32 state)
    asm("_ZN4CPed11SetPedStateE9ePedState");
void ExtSetMoveState(void* ped, int32 state)
    asm("_ZN4CPed12SetMoveStateE10eMoveState");
void ExtClearAll(void* ped) asm("_ZN4CPed8ClearAllEv");
void ExtStopNonPartialAnims(void* ped)
    asm("_ZN4CPed19StopNonPartialAnimsEv");
bool ExtIsPlayer(const void* ped) asm("_ZNK4CPed8IsPlayerEv");
void ExtEventDeathCtor(void* event, bool flag)
    asm("_ZN11CEventDeathC1Eb");
void ExtEventDeathDtor(void* event) asm("_ZN11CEventDeathD1Ev");
void ExtEventGroupAdd(void* group, void* event, bool flag)
    asm("_ZN11CEventGroup3AddER6CEventb");

extern uint32 timerMs asm("_ZN6CTimer22m_snTimeInMillisecondsE");
} // extern "C"

template <typename Ret, typename... Args>
Ret VCall(const void* obj, std::size_t slot, Args... args) {
    using Fn = Ret (*)(const void*, Args...);
    void* const* vtable = At<void* const*>(obj, 0);
    return reinterpret_cast<Fn>(vtable[slot])(obj, args...);
}

constexpr uint64 kDeathPendingFlag = uint64(1) << 37;

// The 0x2C bitfield byte is only ever read-modify-written in
// the original, so its upper bits survive every write here.
uint8& FlagsByte(CTaskSimpleDie* task) {
    return At<uint8>(task, 0x2C);
}

} // namespace

CTaskSimpleDie::CTaskSimpleDie(AssocGroupId animGroup,
                               AnimationId animID,
                               float blendDelta, float animSpeed)
    : m_animGroup(animGroup), m_animID(animID),
      m_pAnimHierarchy(nullptr), m_flags(0),
      m_fBlendDelta(blendDelta), m_fAnimSpeed(animSpeed),
      m_pAnim(nullptr) {
    FlagsByte(this) &= 0xFC;
}

CTaskSimpleDie::CTaskSimpleDie(const char* animName,
                               const char* blockName, int32 flags,
                               float blendDelta, float animSpeed)
    : m_animGroup(static_cast<AssocGroupId>(0)),
      m_animID(static_cast<AnimationId>(15)),
      m_pAnimHierarchy(nullptr), m_flags(flags),
      m_fBlendDelta(blendDelta), m_fAnimSpeed(animSpeed),
      m_pAnim(nullptr) {
    FlagsByte(this) &= 0xFC;
    m_pAnimHierarchy = static_cast<CAnimBlendHierarchy*>(
        ExtGetAnimation(animName, ExtGetAnimationBlock(blockName)));
}

CTaskSimpleDie::CTaskSimpleDie(CAnimBlendHierarchy* hierarchy,
                               int32 flags, float blendDelta,
                               float animSpeed)
    : m_animGroup(static_cast<AssocGroupId>(0)),
      m_animID(static_cast<AnimationId>(15)),
      m_pAnimHierarchy(hierarchy), m_flags(flags),
      m_fBlendDelta(blendDelta), m_fAnimSpeed(animSpeed),
      m_pAnim(nullptr) {
    FlagsByte(this) &= 0xFC;
}

CTaskSimpleDie::~CTaskSimpleDie() {
    if (m_pAnim)
        ExtSetFinishCallback(m_pAnim, ExtDefaultAnimCB, nullptr);
}

CTask* CTaskSimpleDie::Clone() const {
    if (m_pAnimHierarchy)
        return new CTaskSimpleDie(m_pAnimHierarchy, m_flags,
                                  m_fBlendDelta, m_fAnimSpeed);
    return new CTaskSimpleDie(m_animGroup, m_animID, m_fBlendDelta,
                              m_fAnimSpeed);
}

int32 CTaskSimpleDie::GetTaskType() const { return 212; }

bool CTaskSimpleDie::MakeAbortable(CPed* ped, int32 priority,
                                   const CEvent* event) {
    if (priority == 2) {
        if (m_pAnim)
            At<float>(m_pAnim, 0x34) = -1000.0f;
        ExtSetPedState(ped, 1);
        ExtSetMoveState(ped, 1);
        VCall<void>(ped, 24);
        At<uint64>(ped, 0x58C) &= ~kDeathPendingFlag;
        return true;
    }
    if (event && VCall<int32>(event, 2) == 10) {
        At<uint64>(ped, 0x58C) &= ~kDeathPendingFlag;
        return true;
    }
    return false;
}

bool CTaskSimpleDie::ProcessPed(CPed* ped) {
    At<int32>(ped, 0x698) |= 8;
    if (!m_bIsFinished && m_animID != 191) {
        if (!m_pAnim) {
            StartAnim(ped);
            ExtSetPedState(ped, 54);
        }
        return false;
    }
    At<uint64>(ped, 0x58C) |= kDeathPendingFlag;
    if (m_bSentDeathEvent)
        return false;
    const int32 flags64 = At<int32>(ped, 0x64);
    if (!(flags64 & 0x100) && !(flags64 & 0x2000) &&
        (At<uint64>(ped, 0x28) & 1)) {
        if (!(At<uint64>(ped, 0x584) & 1))
            return false;
        void* ground = At<void*>(ped, 0x6D8);
        if (ground && !ExtIsPlayer(ped) &&
            !(At<uint8>(ground, 0x64) & 4))
            return false;
    }
    alignas(8) char event[0x18];
    ExtEventDeathCtor(event, m_animID == 140);
    ExtEventGroupAdd(
        static_cast<char*>(At<void*>(ped, 0x538)) + 0xC8, event,
        false);
    FlagsByte(this) |= 0x02;
    At<uint64>(ped, 0x58C) &= ~kDeathPendingFlag;
    ExtEventDeathDtor(event);
    return false;
}

void CTaskSimpleDie::StartAnim(CPed* ped) {
    void* clump = At<void*>(ped, 0x20);
    if (m_pAnimHierarchy)
        m_pAnim = static_cast<CAnimBlendAssociation*>(
            ExtBlendAnimationHierarchy(clump, m_pAnimHierarchy,
                                       m_flags, m_fBlendDelta));
    else
        m_pAnim = static_cast<CAnimBlendAssociation*>(
            ExtBlendAnimationGroup(clump, m_animGroup, m_animID,
                                   m_fBlendDelta));
    // No null check on m_pAnim in the original (quirk kept).
    ExtSetFinishCallback(m_pAnim, FinishAnimDieCB, this);
    At<uint16>(m_pAnim, 0x46) &= static_cast<uint16>(~0x8);
    if (m_fAnimSpeed > 0.0f)
        At<float>(m_pAnim, 0x3C) = m_fAnimSpeed;
    ExtClearAll(ped);
    At<float>(ped, 0x6AC) = 0.0f;
    ExtStopNonPartialAnims(ped);
    At<uint32>(ped, 0x92C) = timerMs;
}

void CTaskSimpleDie::FinishAnimDieCB(CAnimBlendAssociation*,
                                     void* data) {
    auto* task = static_cast<CTaskSimpleDie*>(data);
    task->m_pAnim = nullptr;
    FlagsByte(task) |= 0x01;
}
