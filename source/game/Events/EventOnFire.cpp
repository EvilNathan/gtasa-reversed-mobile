// CEventOnFire reversed from the locked arm64 libGTASA.so
// (SHA-256 12527bfd...c6af11), disassembly 0x44A2AC..0x44A338,
// 0x5BF2D8 and 0x5BF70C..0x5BF788. Status: reversed, NOT yet
// verified on device. TERAMATI unless marked INFERENSI /
// BELUM TERBUKTI.
//
// Quirks preserved (TERAMATI):
//  - Clone goes through the plain constructor, so the
//    accumulated time and persistence reset instead of being
//    copied. A full event pool makes CEvent::operator new
//    return nullptr and the inlined constructor then writes
//    through it.
//  - AffectsPed gate order: m_pFire null -> false (the event
//    only affects a ped that is already burning), then the
//    flame-proof flag, then the already-reacting task
//    checks; IsAlive is only reached past all of them and
//    its result is tail-returned. ped and its intelligence
//    pointer are dereferenced unchecked, and the task
//    manager pointer is reloaded from the ped for the
//    secondary-task query instead of being cached.
//  - D0 (0x5BF70C) runs the shared empty CEvent destructor
//    body, then the inlined CEvent::operator delete pool
//    free; here the compiler emits the call to that same
//    operator delete. D1/D2 (0x44C380) are a bare ret,
//    shared with CEvent.
//
// CPed stays opaque; fields are reached by DWARF offset
// (CPed +0x900 m_pFire, +0x538 m_pPedIntelligence whose
// +0x08 is the CTaskManager; +0x66 is byte 2 of the
// CPhysicalFlags at +0x64, bit 3 = bNotDamagedByFlames,
// INFERENSI name from Core/Physical.h), functions called
// through asm-labelled externals, and task types through
// the canonical CTask vtable (slot 5 GetTaskType).

#include "EventOnFire.h"

#include "../Task/Task.h" // canonical CTask

#include <cstdint>

namespace ext {

// Asm-labelled externals, original mangled names. All three
// are already reversed elsewhere in this repo (Peds/Ped.cpp,
// Task/TaskManager.cpp). The IsAlive result is declared
// void* so the original bit-0 test is preserved, never
// normalised first.
CTask* CTaskManager__GetActiveTask(const void*)
    asm("_ZNK12CTaskManager13GetActiveTaskEv"); // 0x64E274
CTask* CTaskManager__GetTaskSecondary(const void*, int32)
    asm("_ZNK12CTaskManager16GetTaskSecondaryEi"); // 0x64E6D4
void* CPed__IsAlive(const void*)
    asm("_ZNK4CPed7IsAliveEv"); // 0x59AFC8, tail-called as-is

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

const void* taskManagerOf(const CPed* ped) {
    return field<const char*>(ped, 0x538) + 0x08;
}

} // namespace

CEventOnFire::~CEventOnFire() = default;

// 0x5BF730
int32 CEventOnFire::GetEventType() const { return 58; }

// 0x5BF2D8
int32 CEventOnFire::GetEventPriority() const { return 66; }

// 0x5BF738
int32 CEventOnFire::GetLifeTime() const { return 0; }

// 0x5BF77C — constant 60.0f loaded from .rodata 0x73B970.
float CEventOnFire::GetLocalSoundLevel() const { return 60.0f; }

// 0x5BF740 — plain re-construction, see quirk note above.
CEvent* CEventOnFire::Clone() const {
    return new CEventOnFire();
}

// 0x44A2AC
bool CEventOnFire::AffectsPed(CPed* ped) const {
    if (!field<const void*>(ped, 0x900)) // ped->m_pFire
        return false;
    if (field<uint8>(ped, 0x66) & 0x08) // bNotDamagedByFlames
        return false;
    // 250 = CTaskComplexOnFire (Task/TaskComplexOnFire.cpp).
    CTask* active = ext::CTaskManager__GetActiveTask(
        taskManagerOf(ped));
    if (active && active->GetTaskType() == 250)
        return false;
    // 255 = CTaskSimplePlayerOnFire, secondary slot 4
    // (Task/TaskSimplePlayerOnFire.cpp). The task manager
    // pointer is reloaded here, as in the original.
    CTask* secondary = ext::CTaskManager__GetTaskSecondary(
        taskManagerOf(ped), 4);
    if (secondary && secondary->GetTaskType() == 255)
        return false;
    return bit0(ext::CPed__IsAlive(ped));
}
