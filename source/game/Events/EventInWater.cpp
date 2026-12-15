// CEventInWater reversed from the locked arm64 libGTASA.so
// (SHA-256 12527bfd...c6af11), disassembly 0x44A6DC..0x44A860,
// 0x44C380 and 0x44E544..0x44E604. Status: reversed, NOT yet
// verified on device. TERAMATI unless marked INFERENSI /
// BELUM TERBUKTI.
//
// Quirks preserved (TERAMATI):
//  - Clone goes through the ctor: accumulated time and
//    persistence reset, only m_fBuoyancyFraction carries
//    over. A full event pool makes CEvent::operator new
//    return nullptr and the inlined ctor then writes
//    through it (same pattern as CEventStuckInAir).
//  - AffectsPed calls CPed::IsPlayer() unconditionally,
//    even when there is no active task, and dereferences
//    ped and its intelligence unchecked. A player ped is
//    never suppressed by the in-water task check.
//  - TakesPriorityOver calls other.GetEventType() up to
//    three times (once per type test, never cached); the
//    type-93 test is strict (> 1.0f, so exactly 1.0f and
//    NaN both fall through to the priority compare), and
//    the priority compare itself is >=.
//  - D0 (0x44A6FC) is the inlined CEvent::operator delete
//    pool free with no null/bounds check; here the compiler
//    emits the call to that same operator delete. D1/D2
//    (0x44C380) are a bare ret, shared with CEvent.
//
// CPed stays opaque; its intelligence pointer is reached by
// DWARF offset (CPed +0x538 m_pPedIntelligence, whose +0x08
// is the CTaskManager), functions called through
// asm-labelled externals, and the active task's type through
// the canonical CTask vtable (slot 5 GetTaskType).

#include "EventInWater.h"

#include "../Task/Task.h" // canonical CTask

#include <cstdint>

namespace ext {

// Asm-labelled externals, original mangled names. All three
// are already reversed elsewhere in this repo (Peds/Ped.cpp,
// Task/TaskManager.cpp). Bool results are declared void* so
// the original bit-0 test (tbnz) is preserved, never
// normalised first.
CTask* CTaskManager__GetActiveTask(const void*)
    asm("_ZNK12CTaskManager13GetActiveTaskEv"); // 0x64E274
void* CPed__IsPlayer(const void*)
    asm("_ZNK4CPed8IsPlayerEv"); // 0x595400
void* CPed__IsAlive(const void*)
    asm("_ZNK4CPed7IsAliveEv"); // 0x59AFC8

} // namespace ext

namespace {

template <typename T>
const T& field(const void* base, int offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const char*>(base) + offset);
}

bool bit0(const void* v) {
    return (reinterpret_cast<uintptr_t>(v) & 1) != 0;
}

} // namespace

CEventInWater::CEventInWater(float buoyancyFraction)
    : m_fBuoyancyFraction(buoyancyFraction) {}

CEventInWater::~CEventInWater() = default;

int32 CEventInWater::GetEventType() const {
    return 66;
}

int32 CEventInWater::GetEventPriority() const {
    return 62;
}

int32 CEventInWater::GetLifeTime() const {
    return 0;
}

CEvent* CEventInWater::Clone() const {
    return new CEventInWater(m_fBuoyancyFraction);
}

bool CEventInWater::AffectsPed(CPed* ped) const {
    const void* intelligence = field<const void*>(ped, 0x538);
    CTask* task = ext::CTaskManager__GetActiveTask(
        static_cast<const char*>(intelligence) + 0x08);
    // IsPlayer is consulted even with no active task
    // (quirk TERAMATI); only its bit 0 is tested.
    const bool isPlayer = bit0(ext::CPed__IsPlayer(ped));
    // 268 = CTaskComplexInWater (Task/Task.cpp CreateTask).
    if (task && !isPlayer && task->GetTaskType() == 268)
        return false;
    return bit0(ext::CPed__IsAlive(ped));
}

bool CEventInWater::TakesPriorityOver(const CEvent& other) const {
    // GetEventType is re-asked for every test (quirk
    // TERAMATI): 8 = CEventKnockOffBike, 9 = CEventDamage,
    // 93 = CEventStuckInAir.
    if (other.GetEventType() == 8)
        return true;
    if (other.GetEventType() == 9)
        return true;
    if (other.GetEventType() == 93 && m_fBuoyancyFraction > 1.0f)
        return true;
    return GetEventPriority() >= other.GetEventPriority();
}
