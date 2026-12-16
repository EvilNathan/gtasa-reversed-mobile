#include "EventPotentialWalkIntoBuilding.h"

#include <cstdint>

// CEventPotentialWalkIntoBuilding::AffectsPed reversed from the
// locked arm64 libGTASA.so (SHA-256 12527bfd...), disassembly
// 0x44A51C..0x44A5F8 (220 bytes, the class's only ledger
// symbol). Status: reversed, NOT yet verified on device.
//
// Gate order and quirks (TERAMATI):
//  - Player ped (IsPlayer bit 0 only) rejects before IsAlive
//    (also bit 0 only) is consulted.
//  - Ped attached to something (ped+0x150, m_pAttachToEntity
//    INFERENSI name) rejects BEFORE the move-state check,
//    unlike CEventBuildingCollision::AffectsPed.
//  - m_iMoveState is read as uint16 (ldrh) and == 1 rejects;
//    negative states therefore pass.
//  - Then the same current-event check runs TWICE verbatim:
//    if GetCurrentEventType (event handler at intelligence
//    +0x68) == 6 (CEventBuildingCollision's type) and the
//    current event's building (+0x18) is this m_pBuilding,
//    reject. The second copy can only fire if the first call
//    changed the answer (side effect / race); preserved as-is
//    rather than "fixed" to a second type. GetCurrentEvent's
//    result is dereferenced unchecked (no null test).
//  - Finally the active task (task manager at intelligence
//    +0x08): no task means the event affects the ped; a
//    type-601 task (CTaskComplexReactToGunAimedAt, INFERENSI
//    name from its reversed header; GetTaskType is vtable
//    slot 5, INFERENSI name) rejects.
//
// CPed stays opaque; fields are reached by DWARF offset and
// functions called through asm-labelled externals, like the
// other reversed classes. Ped +0x538 is m_pPedIntelligence
// (INFERENSI name from the reversed Ped.h, offset TERAMATI).

namespace ext {

// Bool returns are read as uintptr_t: the original tests only
// bit 0 of IsPlayer/IsAlive (tbnz/tbz).
uintptr_t CPed__IsPlayer(const void*) asm("_ZNK4CPed8IsPlayerEv");
uintptr_t CPed__IsAlive(const void*) asm("_ZNK4CPed7IsAliveEv");
int32 CEventHandler__GetCurrentEventType(const void*)
    asm("_ZNK13CEventHandler19GetCurrentEventTypeEv");
void* CEventHandlerHistory__GetCurrentEvent(const void*)
    asm("_ZNK20CEventHandlerHistory15GetCurrentEventEv");
void* CTaskManager__GetActiveTask(const void*)
    asm("_ZNK12CTaskManager13GetActiveTaskEv");

} // namespace ext

namespace {

template <typename T>
const T& field(const void* base, int offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const char*>(base) + offset);
}

// CTask vtable slot 5 (+0x28) is GetTaskType (INFERENSI name
// from the reversed CTask layout; slot TERAMATI).
int32 taskType(const void* task) {
    using Fn = int32 (*)(const void*);
    void* const* vtable = field<void* const*>(task, 0);
    return reinterpret_cast<Fn>(vtable[5])(task);
}

} // namespace

bool CEventPotentialWalkIntoBuilding::AffectsPed(CPed* ped) const {
    if (ext::CPed__IsPlayer(ped) & 1)
        return false;
    if (!(ext::CPed__IsAlive(ped) & 1))
        return false;
    if (field<const void*>(ped, 0x150)) // m_pAttachToEntity
        return false;
    if (static_cast<uint16>(m_iMoveState) == 1)
        return false;

    // Ped intelligence block at +0x538 (INFERENSI name): event
    // handler at +0x68, handler history at +0x70, task manager
    // at +0x08. The current-event check below is duplicated
    // verbatim in the original (quirk TERAMATI, see header
    // comment); do not merge the two copies.
    const char* intelligence = field<const char*>(ped, 0x538);
    for (int i = 0; i < 2; ++i) {
        if (ext::CEventHandler__GetCurrentEventType(intelligence +
                                                    0x68) != 6)
            continue;
        const void* current =
            ext::CEventHandlerHistory__GetCurrentEvent(intelligence +
                                                       0x70);
        if (field<const void*>(current, 0x18) == m_pBuilding)
            return false;
    }

    void* task = ext::CTaskManager__GetActiveTask(intelligence + 0x08);
    if (!task)
        return true;
    return taskType(task) != 601;
}
