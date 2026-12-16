#include "TaskSimpleDoHandSignal.h"

#include <cstddef>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. CPed: intelligence
// pointer at +0x538, task manager at intelligence+0x8 (field
// names INFERENSI from the CTaskManager calls). The created
// CTaskComplexPlayHandSignalAnim is 0x28 bytes, anim -1,
// blend 4.0f, installed in secondary slot 4.

namespace {

extern "C" {
// bool in the original; only bit 0 is tested (tbz), so the
// raw byte is kept here (quirk, TERAMATI).
uint8 ExtGetIsOnScreen(void* entity)
    asm("_ZN7CEntity13GetIsOnScreenEv");
void* ExtGetTaskSecondary(const void* taskManager, int32 slot)
    asm("_ZNK12CTaskManager16GetTaskSecondaryEi");
void ExtSetTaskSecondary(void* taskManager, void* task,
                         int32 slot)
    asm("_ZN12CTaskManager16SetTaskSecondaryEP5CTaski");
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtPlayHandSignalCtor(void* self, int32 animId, float blend)
    asm("_ZN30CTaskComplexPlayHandSignalAnimC1E11AnimationIdf");
} // extern "C"

template <typename T>
T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}

void* TaskManagerOf(CPed* ped) {
    return static_cast<uint8*>(At<void*>(ped, 0x538)) + 8;
}

} // namespace

CTaskSimpleDoHandSignal::CTaskSimpleDoHandSignal()
    : m_initialised(0) {}

CTaskSimpleDoHandSignal::~CTaskSimpleDoHandSignal() {}

CTask* CTaskSimpleDoHandSignal::Clone() const {
    CTaskSimpleDoHandSignal* clone = new CTaskSimpleDoHandSignal();
    clone->m_initialised = m_initialised;
    return clone;
}

int32 CTaskSimpleDoHandSignal::GetTaskType() const {
    return 1214;
}

bool CTaskSimpleDoHandSignal::MakeAbortable(CPed*, int32,
                                            const CEvent*) {
    return true;
}

bool CTaskSimpleDoHandSignal::ProcessPed(CPed* ped) {
    // No null check on ped or its intelligence pointer, here
    // or below (quirk, TERAMATI).
    if ((ExtGetIsOnScreen(ped) & 1) == 0)
        return true;

    CTask* secondary = static_cast<CTask*>(
        ExtGetTaskSecondary(TaskManagerOf(ped), 4));

    if (m_initialised)
        return !secondary || secondary->GetTaskType() != 426;

    if (secondary) {
        if (secondary->GetTaskType() == 426)
            return true;
        // Result ignored; retried every ProcessPed until the
        // slot clears or turns 426 (TERAMATI).
        secondary->MakeAbortable(ped, 1, nullptr);
        return false;
    }

    // The intelligence pointer is reloaded for the install
    // (TERAMATI); no null check on the allocation before the
    // ctor (quirk). m_initialised is set only after the
    // install returns.
    void* task = ExtTaskNew(0x28);
    ExtPlayHandSignalCtor(task, -1, 4.0f);
    ExtSetTaskSecondary(TaskManagerOf(ped), task, 4);
    m_initialised = 1;
    return false;
}
