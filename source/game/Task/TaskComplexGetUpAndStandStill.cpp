#include "TaskComplexGetUpAndStandStill.h"

#include <cstdlib>

// See header. All offsets/addresses TERAMATI from the
// arm64 disassembly unless marked otherwise. Inline GetUp
// subtask layout (its ctor inlined here, byte-equal to
// CTaskSimpleGetUp 0x6438AC): size 0x20, m_bHasPedGotUp
// +0x10 = 0 and m_bIsFinished +0x11 = 0 (one int16 store;
// bytes +0x12..0x17 untouched), m_pAnim +0x18 = 0
// (member names/offsets from DWARF TaskJumpFall.h:57-59).

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void ExtStandStillCtor(void* self, int32 time, bool a, bool b,
                       float radius)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");

extern uint8 useDataFence asm("UseDataFence");
// Weak: resolved from the original binary at integration;
// host tests link with this null instead of stubbing the
// vtable.
extern char vtGetUp[] asm("_ZTV16CTaskSimpleGetUp")
    __attribute__((weak));
} // extern "C"

template <typename T>
T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) +
                                 off);
}

using Self = CTaskComplexGetUpAndStandStill;

// Inline CTaskSimpleGetUp().
CTask* MakeGetUp() {
    void* task = ExtTaskNew(0x20);
    ExtTaskSimpleCtor(task);
    At<uint16>(task, 0x10) = 0;
    At<void*>(task, 0x18) = nullptr;
    At<void*>(task, 0) = vtGetUp + 0x10;
    return static_cast<CTask*>(task);
}

// CTaskSimpleStandStill(0, false, false, 8.0f); time 0 is
// TERAMATI at both call sites in this class.
CTask* MakeStandStill() {
    void* task = ExtTaskNew(0x28);
    ExtStandStillCtor(task, 0, false, false, 8.0f);
    return static_cast<CTask*>(task);
}

template <typename T>
void SaveValue(T value) {
    if (useDataFence)
        ExtAddDataFence();
    void* buf = std::malloc(sizeof(T));
    *static_cast<T*>(buf) = value;
    ExtSaveData(buf, static_cast<int32>(sizeof(T)));
    std::free(buf);
}

} // namespace

Self::CTaskComplexGetUpAndStandStill() {}

Self::~CTaskComplexGetUpAndStandStill() {}

CTask* Self::Clone() const { return new Self(); }

int32 Self::GetTaskType() const { return 206; }

CTask* Self::CreateSubTask(int32 type) {
    if (type == 203)
        return MakeStandStill();
    if (type == 205)
        return MakeGetUp();
    return nullptr;
}

CTask* Self::CreateNextSubTask(CPed* /*ped*/) {
    // No null check on the subtask, and m_bHasPedGotUp
    // (+0x10) must be set to continue to stand-still;
    // otherwise the task ends (quirks, TERAMATI).
    if (m_pSubTask->GetTaskType() == 205 &&
        At<uint8>(m_pSubTask, 0x10) != 0)
        return MakeStandStill();
    return nullptr;
}

CTask* Self::CreateFirstSubTask(CPed* /*ped*/) {
    return MakeGetUp();
}

CTask* Self::ControlSubTask(CPed* /*ped*/) {
    return m_pSubTask;
}

void Self::Serialize() {
    // Only the task type is saved (no fields, TERAMATI).
    // GetTaskType is called again for the check and a
    // third time on the error path, as in the original.
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() != 206)
        ExtClassSerializeError(206, GetTaskType());
}
