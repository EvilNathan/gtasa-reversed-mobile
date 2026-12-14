#include "EventPotentialWalkIntoPed.h"

#include <cstdint>

// CEventPotentialWalkIntoPed reversed from the locked arm64
// libGTASA.so (SHA-256 12527bfd...), disassembly
// 0x446E5C..0x44712C and 0x44D3B8..0x44D4C0. Status:
// reversed, NOT yet verified on device.
//
// Quirks preserved (TERAMATI):
//  - Ctor calls CEntity::RegisterReference unconditionally
//    (tail call, no null check on the ped); the destructor
//    does null-check before CleanUpOldReference.
//  - AffectsPed never reads m_vTarget and never checks
//    IsPlayer; only IsAlive (bit 0 of the return value), a
//    non-null m_pOtherPed and m_iMoveState != 1 gate it.
//  - AffectsPed partner/couple check: the first active task
//    of types 1202, 1215, 1203 (in that order) is looked up
//    on both peds; only when both sides have one AND their
//    GetTaskType() values are equal is the event suppressed.
//    One-sided partner tasks do not suppress it. 1202 is a
//    partner-deal task and 1215 is CTaskComplexBeInCouple
//    (INFERENSI names from already-reversed headers); the
//    name of 1203 is BELUM TERBUKTI.
//  - TakesPriorityOver returns true for any temporary other
//    event, else priority >= (equal priority still takes
//    priority); IsTemporaryEvent is tested by bit 0 only.
//  - CloneEditable goes through the parameter ctor, resetting
//    the CEvent/CEventEditableResponse base fields (the base
//    Clone() then copies the editable fields back over); a
//    full event pool makes the original construct on nullptr
//    (operator new is noexcept and unchecked).
//
// CPed/CTask stay opaque; fields are reached by DWARF offset
// and functions called through asm-labelled externals, like
// the other reversed classes. CPed +0x538 is
// m_pPedIntelligence; CPedIntelligence +0x08 is its task
// manager (INFERENSI names, offsets TERAMATI).

namespace ext {

// ---- External functions (asm-labelled, original mangled names) ----
void* CEntity__RegisterReference(void*, void*)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void* CEntity__CleanUpOldReference(void*, void*)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
// Bool returns are read as uintptr_t: the original tests only
// bit 0 (IsAlive, IsTemporaryEvent) or the low byte
// (IsGoToTask), not the full register.
uintptr_t CPed__IsAlive(const void*) asm("_ZNK4CPed7IsAliveEv");
void* CTaskManager__FindActiveTaskByType(const void*, int32)
    asm("_ZNK12CTaskManager20FindActiveTaskByTypeEi");
void* CPedIntelligence__FindTaskByType(const void*, int32)
    asm("_ZNK16CPedIntelligence14FindTaskByTypeEi");
void* CTaskManager__GetSimplestActiveTask(const void*)
    asm("_ZNK12CTaskManager21GetSimplestActiveTaskEv");
uintptr_t CTask__IsGoToTask(const void*)
    asm("_ZN5CTask10IsGoToTaskEPKS_");
uintptr_t CEventHandler__IsTemporaryEvent(const CEvent&)
    asm("_ZN13CEventHandler16IsTemporaryEventERK6CEvent");

} // namespace ext

namespace {

template <typename T>
const T& field(const void* base, int offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const char*>(base) + offset);
}

const char* intelligence(const void* ped) {
    return field<const char*>(ped, 0x538);
}

// First active partner/couple task, types tried in the
// original's order 1202, 1215, 1203 (TERAMATI).
void* partnerTask(const void* ped) {
    const int32 kTypes[] = {1202, 1215, 1203};
    for (int32 type : kTypes) {
        void* task = ext::CTaskManager__FindActiveTaskByType(
            intelligence(ped) + 0x08, type);
        if (task)
            return task;
    }
    return nullptr;
}

// CTask vtable slot 5 (+0x28) is GetTaskType (INFERENSI name
// from the reversed CTask layout; slot TERAMATI).
int32 taskType(const void* task) {
    using Fn = int32 (*)(const void*);
    void* const* vtable = field<void* const*>(task, 0);
    return reinterpret_cast<Fn>(vtable[5])(task);
}

} // namespace

CEventPotentialWalkIntoPed::CEventPotentialWalkIntoPed(
    CPed* ped, const CVector& target, int32 moveState)
    : m_vTarget(target), m_pOtherPed(ped),
      m_iMoveState(moveState) {
    // No null check in the original (quirk TERAMATI).
    ext::CEntity__RegisterReference(m_pOtherPed, &m_pOtherPed);
}

CEventPotentialWalkIntoPed::~CEventPotentialWalkIntoPed() {
    if (m_pOtherPed)
        ext::CEntity__CleanUpOldReference(m_pOtherPed,
                                          &m_pOtherPed);
}

int32 CEventPotentialWalkIntoPed::GetEventType() const {
    return 13;
}

int32 CEventPotentialWalkIntoPed::GetEventPriority() const {
    return 28;
}

int32 CEventPotentialWalkIntoPed::GetLifeTime() const {
    return 0;
}

CEvent* CEventPotentialWalkIntoPed::CloneEditable() const {
    return new CEventPotentialWalkIntoPed(m_pOtherPed, m_vTarget,
                                          m_iMoveState);
}

CEntity* CEventPotentialWalkIntoPed::GetSourceEntity() const {
    return reinterpret_cast<CEntity*>(m_pOtherPed);
}

bool CEventPotentialWalkIntoPed::TakesPriorityOver(
    const CEvent& other) const {
    if (ext::CEventHandler__IsTemporaryEvent(other) & 1)
        return true;
    int32 priority = GetEventPriority(); // evaluated first
    return priority >= other.GetEventPriority();
}

bool CEventPotentialWalkIntoPed::AffectsPed(CPed* ped) const {
    if (!(ext::CPed__IsAlive(ped) & 1))
        return false;
    if (!m_pOtherPed)
        return false;
    if (m_iMoveState == 1)
        return false;

    void* task = partnerTask(ped);
    if (task) {
        void* otherTask = partnerTask(m_pOtherPed);
        if (otherTask && taskType(task) == taskType(otherTask))
            return false;
    }

    // Task type 936 (name BELUM TERBUKTI): its +0x18 field is
    // compared against m_pOtherPed (INFERENSI: a ped pointer).
    void* task936 = ext::CTaskManager__FindActiveTaskByType(
        intelligence(ped) + 0x08, 936);
    if (task936 && field<const void*>(task936, 0x18) == m_pOtherPed)
        return false;

    // Task type 1000 is CTaskComplexKillPedOnFoot (INFERENSI
    // name from its reversed header); its +0x20 field is
    // compared against m_pOtherPed (INFERENSI: target ped).
    // Note FindTaskByType is called on the intelligence
    // itself, not its task manager (TERAMATI).
    void* task1000 =
        ext::CPedIntelligence__FindTaskByType(intelligence(ped),
                                              1000);
    if (task1000 &&
        field<const void*>(task1000, 0x20) == m_pOtherPed)
        return false;

    void* simplest = ext::CTaskManager__GetSimplestActiveTask(
        intelligence(ped) + 0x08);
    if (!simplest)
        return false;
    return (ext::CTask__IsGoToTask(simplest) & 0xFF) != 0;
}
