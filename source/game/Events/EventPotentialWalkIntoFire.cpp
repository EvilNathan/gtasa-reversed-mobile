// CEventPotentialWalkIntoFire reversed from the locked arm64
// libGTASA.so (SHA-256 12527bfd...c6af11), disassembly
// 0x44B2EC..0x44B464, 0x44C380 and 0x44EA94..0x44EB9C.
// Status: reversed, NOT yet verified on device. TERAMATI
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Quirks preserved (TERAMATI):
//  - The fire radius is not the strength: it is bucketed
//    (< 1.0f -> 1.05f, < 2.0f -> 1.35f, else 1.85f; literals
//    at 0x744840 / 0x744A08 / 0x744A04). A NaN strength fails
//    both fcmp/lt tests and gets 1.85f, as does +inf.
//  - AffectsPed gates, in order: IsAlive (bit 0 only),
//    m_iMoveState == 1 rejects, a null simplest active task
//    rejects (unlike the walk-into-object/ped siblings, no
//    task does NOT mean affected), and IsGoToTask is tested
//    by its low byte only. Only then is the segment from the
//    ped position to the task target (+0x14, INFERENSI:
//    the go-to task's target vector) tested against the fire
//    sphere; the two IntersectEdge output vectors are
//    discarded. Neither ped nor its intelligence pointer is
//    null-checked.
//  - The ped position is matrix+0x30 when the matrix pointer
//    at ped+0x18 is non-null, else ped+0x08 (INFERENSI names:
//    CEntity::m_pMatrix / m_vecPos; offsets TERAMATI).
//  - CloneEditable goes through the plain constructor, so the
//    editable-response fields reset (task 200, facial -1,
//    witnessed-first-hand true, accumulated time 0) and the
//    radius is recomputed from strength instead of copied;
//    a full event pool makes operator new return nullptr and
//    the constructor then writes through it.
//
// CPed/CTask stay opaque; fields are reached by DWARF offset
// and functions called through asm-labelled externals, like
// the other reversed classes. CPed +0x538 is
// m_pPedIntelligence, task manager at intelligence +0x08
// (INFERENSI names, offsets TERAMATI). CColSphere is the
// canonical reversed class (Collision/ColPrimitives.h).

#include "EventPotentialWalkIntoFire.h"

#include "../Collision/ColPrimitives.h" // canonical CColSphere

#include <cstdint>

namespace ext {

// ---- External functions (asm-labelled, original mangled names) ----
// Bool returns are read as uintptr_t: the original tests only
// bit 0 of IsAlive and the low byte of IsGoToTask.
uintptr_t CPed__IsAlive(const void*) asm("_ZNK4CPed7IsAliveEv");
void* CTaskManager__GetSimplestActiveTask(const void*)
    asm("_ZNK12CTaskManager21GetSimplestActiveTaskEv");
uintptr_t CTask__IsGoToTask(const void*)
    asm("_ZN5CTask10IsGoToTaskEPKS_");

} // namespace ext

namespace {

template <typename T>
const T& field(const void* base, int offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const char*>(base) + offset);
}

float fireRadius(float strength) {
    // Order and strict < preserve the NaN -> 1.85f quirk.
    if (strength < 1.0f)
        return 1.05f;
    if (strength < 2.0f)
        return 1.35f;
    return 1.85f;
}

} // namespace

// 0x44B2EC — base fields as inlined there: accumulated time 0,
// not persistent, witnessed first hand, task 200, facial -1
// (all from the CEvent/CEventEditableResponse constructors).
// m_vFirePos is stored at +0x14, in the base's tail padding.
CEventPotentialWalkIntoFire::CEventPotentialWalkIntoFire(
    const CVector& firePos, float strength, int32 moveState)
    : m_vFirePos(firePos), m_fStrength(strength),
      m_fFireRadius(fireRadius(strength)),
      m_iMoveState(moveState) {}

// D1/D2 0x44C380 is the shared empty body; D0 0x44B354
// additionally runs the inlined CEvent::operator delete pool
// free, which the compiler-emitted deleting destructor does
// through the inherited operator delete.
CEventPotentialWalkIntoFire::~CEventPotentialWalkIntoFire() =
    default;

// 0x44EA94
int32 CEventPotentialWalkIntoFire::GetEventType() const {
    return 46;
}

// 0x44EA9C
int32 CEventPotentialWalkIntoFire::GetEventPriority() const {
    return 31;
}

// 0x44EAA4
int32 CEventPotentialWalkIntoFire::GetLifeTime() const {
    return 0;
}

// 0x44EAAC — plain re-construction, see quirk note above.
CEvent* CEventPotentialWalkIntoFire::CloneEditable() const {
    return new CEventPotentialWalkIntoFire(m_vFirePos,
                                           m_fStrength,
                                           m_iMoveState);
}

// 0x44B3A4
bool CEventPotentialWalkIntoFire::AffectsPed(CPed* ped) const {
    if (!(ext::CPed__IsAlive(ped) & 1))
        return false;
    if (m_iMoveState == 1)
        return false;
    // INFERENSI: ped +0x538 = m_pPedIntelligence, task manager
    // at intelligence +0x08. Neither pointer is null-checked
    // (TERAMATI).
    const void* taskManager = field<const char*>(ped, 0x538) + 0x08;
    void* task =
        ext::CTaskManager__GetSimplestActiveTask(taskManager);
    if (!task)
        return false;
    if (!(ext::CTask__IsGoToTask(task) & 0xFF))
        return false;

    CColSphere sphere;
    sphere.Set(m_fFireRadius, m_vFirePos, 0, 0, 0xFF);
    // INFERENSI: ped +0x18 = m_pMatrix (position at +0x30),
    // ped +0x08 = m_vecPos fallback; task +0x14 = go-to target.
    const char* matrix = field<const char*>(ped, 0x18);
    const CVector& pedPos = *reinterpret_cast<const CVector*>(
        matrix ? matrix + 0x30
               : static_cast<const char*>(static_cast<const void*>(ped)) +
                     0x08);
    const CVector& target = field<const CVector>(task, 0x14);
    CVector outNear, outFar; // discarded by the original
    return sphere.IntersectEdge(pedPos, target, outNear, outFar);
}
