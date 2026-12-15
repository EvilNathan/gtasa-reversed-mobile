#include "EventHitByWaterCannon.h"

#include <cstdint>

// CEventHitByWaterCannon reversed from the locked arm64
// libGTASA.so (SHA-256 12527bfd...c6af11), disassembly
// 0x44A5F8..0x44A6DC, 0x44C380 and 0x44E460..0x44E544.
// Status: reversed, NOT yet verified on device. TERAMATI
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Quirks preserved (TERAMATI):
//  - Clone goes through the ctor: accumulated time and
//    persistence reset, only m_vPos/m_vVel carry over. A full
//    event pool makes CEvent::operator new return nullptr and
//    the inlined ctor then writes through it (same pattern as
//    the sibling direct CEvent subclasses).
//  - AffectsPed never reads m_vPos/m_vVel and has no player
//    check: a player ped is affected exactly like any other
//    alive ped whose active task is not type 208.
//  - AffectsPed dereferences the ped (via IsAlive) and its
//    intelligence pointer unchecked: a null intelligence
//    reaches GetActiveTask as receiver 0x8.
//  - IsAlive's result is tested by bit 0 only (tbz w0, #0);
//    the task type is a full int compare against 208.
//  - D1/D2 fold into CEvent's empty destructor (0x44C380);
//    D0 (0x44A634) is the inlined CEvent::operator delete pool
//    free with no null/bounds check, which the compiler-emitted
//    deleting destructor does through the inherited operator
//    delete.
//
// CPed stays opaque; fields are reached by offset and functions
// called through asm-labelled externals, like the other
// reversed classes. CPed +0x538 is m_pPedIntelligence and its
// +0x08 the task manager (INFERENSI names, offsets TERAMATI;
// cf. Events/EventAttractor.cpp).

namespace ext {

// Asm-labelled externals, original mangled names. Both are
// already reversed elsewhere in this repo (Peds/Ped.cpp,
// Task/TaskManager.cpp).
void* CPed__IsAlive(void*) asm("_ZNK4CPed7IsAliveEv"); // 0x59AFC8
void* CTaskManager__GetActiveTask(const void*)
    asm("_ZNK12CTaskManager13GetActiveTaskEv"); // 0x64E274

} // namespace ext

namespace {

template <typename T>
const T& field(const void* base, int offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const char*>(base) + offset);
}

bool bit0(void* p) {
    return (reinterpret_cast<uintptr_t>(p) & 1) != 0;
}

} // namespace

// 0x44A5F8 — base fields (accumulated time 0, not persistent)
// come from the inlined CEvent ctor.
CEventHitByWaterCannon::CEventHitByWaterCannon(const CVector& pos,
                                               const CVector& vel)
    : m_vPos(pos), m_vVel(vel) {}

CEventHitByWaterCannon::~CEventHitByWaterCannon() = default;

// 0x44E460
int32 CEventHitByWaterCannon::GetEventType() const { return 64; }

// 0x44E468
int32 CEventHitByWaterCannon::GetEventPriority() const {
    return 64;
}

// 0x44E470
int32 CEventHitByWaterCannon::GetLifeTime() const { return 0; }

// 0x44E478 — plain re-construction, see quirk note above.
CEvent* CEventHitByWaterCannon::Clone() const {
    return new CEventHitByWaterCannon(m_vPos, m_vVel);
}

// 0x44E538 — 55.0f TERAMATI from .rodata 0x744844.
float CEventHitByWaterCannon::GetLocalSoundLevel() const {
    return 55.0f;
}

// 0x44A684
bool CEventHitByWaterCannon::AffectsPed(CPed* ped) const {
    if (!bit0(ext::CPed__IsAlive(ped)))
        return false;
    const void* intelligence = field<const void*>(ped, 0x538);
    const void* task = ext::CTaskManager__GetActiveTask(
        static_cast<const char*>(intelligence) + 0x08);
    if (!task)
        return true;
    // Virtual slot 5 of the task (INFERENSI GetTaskType).
    using GetTaskTypeFn = int32 (*)(const void*);
    const GetTaskTypeFn getTaskType =
        field<GetTaskTypeFn>(field<const void*>(task, 0), 0x28);
    return getTaskType(task) != 208;
}
