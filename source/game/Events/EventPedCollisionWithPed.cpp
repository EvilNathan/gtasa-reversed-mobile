#include "EventPedCollisionWithPed.h"

#include <cstdint>

// CEventPedCollisionWithPed reversed from the locked arm64
// libGTASA.so (SHA-256 12527bfd...), disassembly
// 0x4430B8..0x443424 and 0x44C95C..0x44CA78. Status:
// reversed, NOT yet verified on device.
//
// Quirks preserved (TERAMATI):
//  - Ctor/dtor null-check m_pOtherPed before
//    RegisterReference/CleanUpOldReference; both move states
//    truncate to int16.
//  - Clone goes through the parameter ctor, resetting the
//    CEvent base fields; a full event pool constructs on
//    nullptr (operator new noexcept, unchecked).
//  - TakesPriorityOver returns true for any temporary other
//    event, else priority >= (equal priority still takes
//    priority); IsTemporaryEvent is tested by bit 0 only.
//  - AffectsPed gate order: IsAlive (bit 0), ped+0x150 null,
//    m_pOtherPed non-null, in-vehicle flag bit 0 clear on
//    BOTH peds, other ped's intelligence static counter not
//    past ms_iStaticCounterStuckCount, not threatened by the
//    other ped (bit 0), then — only when m_iPedMoveState
//    <= 3 — the other ped must be in a group AND its leader
//    (IsLeader bit 0). m_iOtherPedMoveState, m_iPieceType,
//    m_fImpulseMagnitude and m_vPos are never read.
//  - Facing test is a full 3D dot of m_vNormal (not flattened
//    or normalised) with the ped matrix forward row; dot
//    > -0.5 rejects, so a NaN dot passes (fcmp gt is false
//    when unordered).
//  - Partner check tries task types 1202 then 1203 (no 1215
//    here, unlike CEventPotentialWalkIntoPed) on both peds;
//    only when both sides have one AND their GetTaskType()
//    values are equal is the event suppressed.
//  - GetActiveTask is called up to three times (null check,
//    GetTaskType()==917 check, +0x18 field compare) instead
//    of reusing the pointer.
//  - Task type 1000 targeting the other ped suppresses the
//    event only when task type 1019 is also active; without
//    1019 the event still affects the ped.
//
// CPed/CTask stay opaque; fields are reached by DWARF offset
// and functions called through asm-labelled externals, like
// the other reversed classes. CPed +0x538 is
// m_pPedIntelligence; CPedIntelligence +0x08 is its task
// manager and +0x414 its m_iStaticCounter (INFERENSI names
// from the reversed PedIntelligence header, offsets
// TERAMATI). ped+0x150 non-null meaning in/on a vehicle and
// +0x585 bit 0 the in-vehicle flag are INFERENSI (same
// reading as EventPotentialGetRunOver). Task type names:
// 1202 partner-deal and 1019 fighting control are INFERENSI
// from already-reversed headers, 1000 is
// CTaskComplexKillPedOnFoot (INFERENSI); 1203 and 917 are
// BELUM TERBUKTI.

namespace ext {

// ---- External functions (asm-labelled, original mangled names) ----
void* CEntity__RegisterReference(void*, void*)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void* CEntity__CleanUpOldReference(void*, void*)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
// Bool returns are read as uintptr_t: the original tests only
// bit 0 (IsAlive, IsTemporaryEvent, IsThreatenedBy, IsLeader).
uintptr_t CPed__IsAlive(const void*) asm("_ZNK4CPed7IsAliveEv");
uintptr_t CEventHandler__IsTemporaryEvent(const CEvent&)
    asm("_ZN13CEventHandler16IsTemporaryEventERK6CEvent");
uintptr_t CPedIntelligence__IsThreatenedBy(const void*,
                                           const void*)
    asm("_ZNK16CPedIntelligence14IsThreatenedByERK4CPed");
void* CPedGroups__GetPedsGroup(const void*)
    asm("_ZN10CPedGroups12GetPedsGroupEPK4CPed");
uintptr_t CPedGroupMembership__IsLeader(const void*, const void*)
    asm("_ZNK19CPedGroupMembership8IsLeaderEPK4CPed");
void* CTaskManager__FindActiveTaskByType(const void*, int32)
    asm("_ZNK12CTaskManager20FindActiveTaskByTypeEi");
void* CTaskManager__GetActiveTask(const void*)
    asm("_ZNK12CTaskManager13GetActiveTaskEv");

// ---- External data ----
extern const int32 CPedIntelligence__ms_iStaticCounterStuckCount
    asm("_ZN16CPedIntelligence27ms_iStaticCounterStuckCountE");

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

const char* taskManager(const void* ped) {
    return intelligence(ped) + 0x08;
}

// First active partner task, types tried in the original's
// order 1202, 1203 (TERAMATI).
void* partnerTask(const void* ped) {
    const int32 kTypes[] = {1202, 1203};
    for (int32 type : kTypes) {
        void* task = ext::CTaskManager__FindActiveTaskByType(
            taskManager(ped), type);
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

const float CEventPedCollisionWithPed::ms_fPedBrushKnockdown =
    1.5f;

CEventPedCollisionWithPed::CEventPedCollisionWithPed(
    uint16 pieceType, float impulseMagnitude,
    const CPed* otherPed, const CVector& normal,
    const CVector& pos, int32 pedMoveState,
    int32 otherPedMoveState)
    : m_iPieceType(pieceType),
      m_fImpulseMagnitude(impulseMagnitude),
      m_pOtherPed(const_cast<CPed*>(otherPed)), m_vNormal(normal),
      m_vPos(pos),
      m_iPedMoveState(static_cast<int16>(pedMoveState)),
      m_iOtherPedMoveState(static_cast<int16>(otherPedMoveState)) {
    if (m_pOtherPed)
        ext::CEntity__RegisterReference(m_pOtherPed, &m_pOtherPed);
}

CEventPedCollisionWithPed::~CEventPedCollisionWithPed() {
    if (m_pOtherPed)
        ext::CEntity__CleanUpOldReference(m_pOtherPed,
                                          &m_pOtherPed);
}

int32 CEventPedCollisionWithPed::GetEventType() const {
    return 2;
}

int32 CEventPedCollisionWithPed::GetEventPriority() const {
    return 60;
}

int32 CEventPedCollisionWithPed::GetLifeTime() const {
    return 0;
}

CEvent* CEventPedCollisionWithPed::Clone() const {
    return new CEventPedCollisionWithPed(
        m_iPieceType, m_fImpulseMagnitude, m_pOtherPed, m_vNormal,
        m_vPos, m_iPedMoveState, m_iOtherPedMoveState);
}

bool CEventPedCollisionWithPed::TakesPriorityOver(
    const CEvent& other) const {
    if (ext::CEventHandler__IsTemporaryEvent(other) & 1)
        return true;
    int32 priority = GetEventPriority(); // evaluated first
    return priority >= other.GetEventPriority();
}

bool CEventPedCollisionWithPed::AffectsPed(CPed* ped) const {
    if (!(ext::CPed__IsAlive(ped) & 1))
        return false;
    if (field<const void*>(ped, 0x150))
        return false;
    if (!m_pOtherPed)
        return false;
    if (field<uint8>(ped, 0x585) & 1)
        return false;
    if (field<uint8>(m_pOtherPed, 0x585) & 1)
        return false;
    if (field<int32>(intelligence(m_pOtherPed), 0x414) >
        ext::CPedIntelligence__ms_iStaticCounterStuckCount)
        return false;
    if (ext::CPedIntelligence__IsThreatenedBy(intelligence(ped),
                                              m_pOtherPed) &
        1)
        return false;

    if (m_iPedMoveState <= 3) {
        void* group = ext::CPedGroups__GetPedsGroup(m_pOtherPed);
        if (!group)
            return false;
        // Membership object sits at group+0x10 (TERAMATI).
        if (!(ext::CPedGroupMembership__IsLeader(
                  static_cast<const char*>(group) + 0x10,
                  m_pOtherPed) &
              1))
            return false;
    }

    // Ped matrix pointer at +0x18, forward row at +0x10
    // (INFERENSI names); both dereferences unchecked. Full 3D
    // dot against the raw normal; NaN passes (quirk TERAMATI).
    const float* fwd = reinterpret_cast<const float*>(
        field<const char*>(ped, 0x18) + 0x10);
    float dot = m_vNormal.x * fwd[0] + m_vNormal.y * fwd[1] +
                m_vNormal.z * fwd[2];
    if (dot > -0.5f)
        return false;

    void* task = partnerTask(ped);
    if (task) {
        void* otherTask = partnerTask(m_pOtherPed);
        if (otherTask && taskType(task) == taskType(otherTask))
            return false;
    }

    // GetActiveTask called again for each use (quirk TERAMATI).
    // Task type 917 (name BELUM TERBUKTI): its +0x18 field is
    // compared against m_pOtherPed (INFERENSI: a ped pointer).
    if (ext::CTaskManager__GetActiveTask(taskManager(ped)) &&
        taskType(ext::CTaskManager__GetActiveTask(
            taskManager(ped))) == 917 &&
        field<const void*>(
            ext::CTaskManager__GetActiveTask(taskManager(ped)),
            0x18) == m_pOtherPed)
        return false;

    // Task type 1000 (INFERENSI CTaskComplexKillPedOnFoot):
    // its +0x20 field compared against m_pOtherPed
    // (INFERENSI: target ped). Suppression also needs task
    // type 1019 (INFERENSI fighting control) active.
    void* task1000 = ext::CTaskManager__FindActiveTaskByType(
        taskManager(ped), 1000);
    if (task1000 &&
        field<const void*>(task1000, 0x20) == m_pOtherPed &&
        ext::CTaskManager__FindActiveTaskByType(taskManager(ped),
                                                1019))
        return false;

    return true;
}
