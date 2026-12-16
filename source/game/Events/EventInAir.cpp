// CEventInAir reversed from the locked arm64 libGTASA.so
// (SHA-256 12527bfd...c6af11), disassembly 0x449D28..0x449E68
// and 0x44E1D8..0x44E28C. Status: reversed, NOT yet verified
// on device. TERAMATI unless marked INFERENSI / BELUM
// TERBUKTI.
//
// Quirks preserved (TERAMATI):
//  - Clone goes through the ctor: accumulated time and
//    persistence reset (there is nothing else to carry). A
//    full event pool makes CEvent::operator new return
//    nullptr and the inlined ctor then writes through it
//    (same pattern as CEventInWater).
//  - AffectsPed asks the active task's GetTaskType() again
//    for every type test (up to three calls, never cached),
//    then reloads ped->m_pPedIntelligence before asking for
//    the simplest active task.
//  - AffectsPed dereferences ped and its intelligence
//    unchecked; IsInAir and IsAlive results are tested by
//    bit 0 only (the original tail-calls IsAlive and passes
//    its raw word through; a bool caller observes bit 0).
//  - D0 (0x449E18) is the inlined CEvent::operator delete
//    pool free with no null/bounds check; here the compiler
//    emits the call to that same operator delete. D1/D2
//    (0x44C380) are a bare ret, shared with CEvent.
//
// CPed stays opaque; fields are reached by DWARF offset:
// CPed +0x538 m_pPedIntelligence (whose +0x08 is the
// CTaskManager), +0x128 m_pDamageEntity, +0x28 m_nFlags
// (bit 0 bUsesCollision), +0x150 m_pAttachToEntity. Names
// from Core/Entity.h / Peds/Ped.h, offsets TERAMATI.
// Functions are called through asm-labelled externals and
// the tasks' types through the canonical CTask vtable
// (slot 5 GetTaskType).

#include "EventInAir.h"

#include "../Task/Task.h" // canonical CTask

#include <cstdint>

namespace ext {

// Asm-labelled externals, original mangled names. All four
// are already reversed elsewhere in this repo
// (Task/TaskManager.cpp, Peds/PedGeometryAnalyser.cpp,
// Peds/Ped.cpp). Bool results are declared void* so the
// original bit-0 test (tbz) is preserved, never normalised
// first.
CTask* CTaskManager__GetActiveTask(const void*)
    asm("_ZNK12CTaskManager13GetActiveTaskEv"); // 0x64E274
CTask* CTaskManager__GetSimplestActiveTask(const void*)
    asm("_ZNK12CTaskManager21GetSimplestActiveTaskEv"); // 0x64E2A4
void* CPedGeometryAnalyser__IsInAir(const void*)
    asm("_ZN20CPedGeometryAnalyser7IsInAirERK4CPed"); // 0x5AA3E0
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

const void* taskManager(const void* ped) {
    return static_cast<const char*>(
               field<const void*>(ped, 0x538)) +
           0x08;
}

} // namespace

CEventInAir::CEventInAir() = default;

CEventInAir::~CEventInAir() = default;

int32 CEventInAir::GetEventType() const {
    return 33;
}

int32 CEventInAir::GetEventPriority() const {
    return 61;
}

int32 CEventInAir::GetLifeTime() const {
    return 0;
}

CEvent* CEventInAir::Clone() const {
    return new CEventInAir();
}

bool CEventInAir::AffectsPed(CPed* ped) const {
    CTask* task = ext::CTaskManager__GetActiveTask(taskManager(ped));
    if (task) {
        // GetTaskType is re-asked for every test (quirk
        // TERAMATI): 108 = CTaskComplexUseSwatRope, 513 =
        // CTaskComplexDiveFromAttachedEntityAndGetUp, 240 =
        // CTaskComplexInAirAndLand (names INFERENSI).
        if (task->GetTaskType() == 108)
            return false;
        if (task->GetTaskType() == 513)
            return false;
        if (task->GetTaskType() == 240)
            return false;
    }
    // m_pPedIntelligence is reloaded here (quirk TERAMATI).
    CTask* simplest =
        ext::CTaskManager__GetSimplestActiveTask(taskManager(ped));
    // 207 = CTaskComplexGetUpAndStandStill (INFERENSI name).
    if (simplest && simplest->GetTaskType() == 207)
        return false;
    if (field<const void*>(ped, 0x128)) // m_pDamageEntity
        return false;
    if (!(field<uint8>(ped, 0x28) & 1)) // bUsesCollision
        return false;
    if (field<const void*>(ped, 0x150)) // m_pAttachToEntity
        return false;
    if (!bit0(ext::CPedGeometryAnalyser__IsInAir(ped)))
        return false;
    return bit0(ext::CPed__IsAlive(ped));
}
