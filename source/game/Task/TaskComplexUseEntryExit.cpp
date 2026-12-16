#include "TaskComplexUseEntryExit.h"

#include <cstddef>
#include <cstring>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Ped: area code byte
// +0x4B, entity flags qword +0x28 (bit 0x40000 set during
// the teleport), heading floats +0x6C4/+0x6C8, source
// entry-exit pointer +0x970 (field name BELUM TERBUKTI).
// The teleport itself is the ped vtable slot at byte offset
// 0x78, called as (ped, spawnX, spawnY, spawnZ, 0) — slot
// TERAMATI, exact virtual name BELUM TERBUKTI (same slot
// Control/EntryExit.cpp uses for its warps).

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void ExtTaskComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtWorldRemove(void* entity) asm("_ZN6CWorld6RemoveEP7CEntity");
void ExtWorldAdd(void* entity) asm("_ZN6CWorld3AddEP7CEntity");

// Weak vtable references for the inline-constructed
// subtasks, so host tests link with these null instead of
// stubbing vtables (pattern from the other task classes).
extern char vtGoToPoint[] asm("_ZTV20CTaskSimpleGoToPoint")
    __attribute__((weak));
extern char vtGotoDoorAndOpen[]
    asm("_ZTV27CTaskComplexGotoDoorAndOpen")
    __attribute__((weak));
} // extern "C"

template <typename T>
T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) +
                                 off);
}

// Inline CTaskSimpleGoToPoint ctor (TERAMATI): alloc 0x38,
// CTaskSimple base, move state 6 at +0x10, target at +0x14,
// radius 0.5 at +0x20, then the go-to-point vtable (no
// intermediate go-to vtable, unlike the door task) and flag
// bytes +0x24 &= 0xC0, +0x25 &= 0xE0. The rest of the
// allocation is left untouched.
CTask* MakeGoToPoint(float x, float y, float z) {
    void* task = ExtTaskNew(0x38);
    ExtTaskSimpleCtor(task);
    At<int32>(task, 0x10) = 6;
    At<float>(task, 0x14) = x;
    At<float>(task, 0x18) = y;
    At<float>(task, 0x1C) = z;
    At<float>(task, 0x20) = 0.5f;
    At<void*>(task, 0) = vtGoToPoint + 0x10;
    At<uint8>(task, 0x24) &= 0xC0;
    At<uint8>(task, 0x25) &= 0xE0;
    return static_cast<CTask*>(task);
}

// Inline CTaskComplexGotoDoorAndOpen door ctor (TERAMATI):
// alloc 0x48, CTaskComplex base, vtable, door at +0x18 with
// its reference registered, timer at +0x38 zeroed (start,
// duration, active, stopped), flags byte +0x44 keeps its
// upper nibble and gains bit0. The approach/through
// vectors at +0x20..+0x37 are left untouched.
CTask* MakeGotoDoorAndOpen(void* door) {
    void* task = ExtTaskNew(0x48);
    ExtTaskComplexCtor(task);
    At<void*>(task, 0) = vtGotoDoorAndOpen + 0x10;
    At<void*>(task, 0x18) = door;
    ExtRegisterReference(door,
                         &At<void*>(task, 0x18));
    At<uint64>(task, 0x38) = 0;
    At<uint16>(task, 0x40) = 0;
    At<uint8>(task, 0x44) = (At<uint8>(task, 0x44) & 0xF0) | 0x1;
    return static_cast<CTask*>(task);
}

using Self = CTaskComplexUseEntryExit;

// Shared teleport body: UseEntryExit proper (0x63D4D4) and
// the copy inlined into CreateNextSubTask (0x63D448).
// Area code, spawn point and heading come from the target;
// ped +0x970 receives the source entry-exit (TERAMATI).
void Teleport(Self* self, CPed* ped) {
    CEntryExit* target = self->m_pTargetEntryExit;
    At<uint8>(ped, 0x4B) = target->areacode;
    At<void*>(ped, 0x970) = self->m_pEntryExit;
    void** vtable = At<void**>(ped, 0);
    using Fn = void (*)(void*, float, float, float, int32);
    reinterpret_cast<Fn>(vtable[0x78 / 8])(
        ped, target->spawnx, target->spawny, target->spawnz, 0);
    // spawnrot is degrees; heading = spawnrot * pi / 180
    // (constants at 0x70C190 / 0x70C0DC, TERAMATI).
    const float heading =
        target->spawnrot * 3.1415927f / 180.0f;
    At<float>(ped, 0x6C4) = heading;
    At<float>(ped, 0x6C8) = heading;
    ExtWorldRemove(ped);
    At<uint64>(ped, 0x28) |= 0x40000;
    ExtWorldAdd(ped);
}

} // namespace

bool CTaskComplexUseEntryExit::MakeAbortable(
    CPed* ped, int32 priority, const CEvent* event) {
    if (priority != 2)
        return false;
    return m_pSubTask->MakeAbortable(ped, priority, event);
}

CTask* CTaskComplexUseEntryExit::CreateFirstSubTask(CPed*) {
    // Ped ignored; target is the rect centre at height pz.
    const CRect& rect = m_pEntryExit->rect;
    return MakeGoToPoint((rect.left + rect.right) * 0.5f,
                         (rect.top + rect.bottom) * 0.5f,
                         m_pEntryExit->pz);
}

CTask* CTaskComplexUseEntryExit::CreateNextSubTask(CPed* ped) {
    if (!m_bUsed) {
        m_bUsed = true;
        CEntryExit* link = m_pEntryExit->pLink;
        m_pTargetEntryExit = link ? link : m_pEntryExit;
        // Door search is around the source entry-exit, not
        // the resolved target (TERAMATI).
        if (CEntity* door = CEntryExitManager::FindNearestDoor(
                *m_pEntryExit, 10.0f))
            return MakeGotoDoorAndOpen(door);
    }
    Teleport(this, ped);
    return nullptr;
}

CTask* CTaskComplexUseEntryExit::ControlSubTask(CPed*) {
    return m_pSubTask;
}

void CTaskComplexUseEntryExit::UseEntryExit(CPed* ped) {
    Teleport(this, ped);
}
