#include "TaskSimpleTired.h"

#include <cstdlib>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Raw fields reached:
// - CPed: +0x20 clump (RpClump*); vtable slot 24 (+0xC0),
//   called with only `this` (SetMoveAnim, name INFERENSI).
// - CAnimBlendAssociation: +0x34 blend delta float (name
//   INFERENSI).

namespace {

extern "C" {
void ExtSetMoveState(void* ped, int32 state)
    asm("_ZN4CPed12SetMoveStateE10eMoveState");
void* ExtFindPlayerPed(int32 id) asm("_Z13FindPlayerPedi");
int32 ExtGetDefaultPlayerMotionGroup()
    asm("_ZN8CClothes27GetDefaultPlayerMotionGroupEv");
void* ExtBlendAnimation(void* clump, int32 group, int32 anim,
                        float delta)
    asm("_ZN12CAnimManager14BlendAnimationEP7RpClump12AssocGroupId"
        "11AnimationIdf");
void* ExtGetAssociation(void* clump, uint32 anim)
    asm("_Z30RpAnimBlendClumpGetAssociationP7RpClumpj");
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");

extern int32 timerMs asm("_ZN6CTimer22m_snTimeInMillisecondsE");
extern uint8 useDataFence asm("UseDataFence");
} // extern "C"

template <typename T>
T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}

// Ped vtable slot 24, no arguments besides this (TERAMATI).
void PedSlot24(CPed* ped) {
    void** vtable = At<void**>(ped, 0);
    reinterpret_cast<void (*)(void*)>(vtable[24])(ped);
}

template <typename T>
void SaveValue(T value) {
    if (useDataFence)
        ExtAddDataFence();
    void* buf = std::malloc(sizeof(T));
    *static_cast<T*>(buf) = value;
    ExtSaveData(buf, static_cast<int32>(sizeof(T)));
    std::free(buf);
}

using Self = CTaskSimpleTired;

} // namespace

Self::CTaskSimpleTired(int32 duration)
    : m_iDuration(duration), m_pAnim(nullptr) {
    // Timer zeroed; its padding at 0x1E..0x1F stays untouched
    // (quirk, TERAMATI).
    m_timer.m_iStartTime = 0;
    m_timer.m_iDuration = 0;
    m_timer.m_bIsActive = 0;
    m_timer.m_bIsStopped = 0;
}

Self::~CTaskSimpleTired() {}

CTask* Self::Clone() const { return new Self(m_iDuration); }

int32 Self::GetTaskType() const { return 219; }

void Self::StartAnim(CPed* ped) {
    ExtSetMoveState(ped, 1);
    PedSlot24(ped);
    m_timer.m_bIsActive = 1;
    m_timer.m_iStartTime = timerMs;
    m_timer.m_iDuration = m_iDuration;
    // Short-circuit TERAMATI: the motion group is only queried
    // when ped is the player ped.
    const int32 group =
        (ExtFindPlayerPed(-1) == ped &&
         ExtGetDefaultPlayerMotionGroup() == 55)
            ? 76
            : 0;
    m_pAnim = static_cast<CAnimBlendAssociation*>(ExtBlendAnimation(
        At<void*>(ped, 0x20), group, 10, 4.0f));
}

bool Self::MakeAbortable(CPed* ped, int32 /*priority*/,
                         const CEvent* /*event*/) {
    // ped is not dereferenced at all when there is no anim,
    // and m_pAnim is left set either way (quirks, TERAMATI).
    if (m_pAnim &&
        ExtGetAssociation(At<void*>(ped, 0x20), 10) == m_pAnim)
        At<float>(m_pAnim, 0x34) = -4.0f;
    return true;
}

bool Self::ProcessPed(CPed* ped) {
    if (!m_pAnim)
        StartAnim(ped); // inlined in the original

    // CTaskTimer out-of-time check inlined: unsigned compare,
    // a stopped timer restarts from now first (TERAMATI).
    if (!m_timer.m_bIsActive)
        return false;
    const int32 now = timerMs;
    int32 start = m_timer.m_iStartTime;
    if (m_timer.m_bIsStopped) {
        m_timer.m_bIsStopped = 0;
        start = now;
        m_timer.m_iStartTime = start;
    }
    if (static_cast<uint32>(start) +
            static_cast<uint32>(m_timer.m_iDuration) >
        static_cast<uint32>(now))
        return false;
    // Virtual dispatch, result ignored (TERAMATI).
    MakeAbortable(ped, 0, nullptr);
    return true;
}

void Self::Serialize() {
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() != 219) {
        ExtClassSerializeError(219, GetTaskType());
        return;
    }
    SaveValue<int32>(m_iDuration);
}
