// CTaskComplexUseClosestFreeScriptedAttractorRun -- see
// header. Bodies reimplemented from the arm64 disassembly
// at 0x45A5C0..0x45A6DC of the locked target build.
// Reversed, NOT verified on device.
//
// Externals reached (TERAMATI from PLT relocations):
// parent C2/D2 and CTask::operator new/delete via the
// class declarations, plus the Serialize helpers below
// via asm labels with the original mangled names.

#include "TaskComplexUseClosestFreeScriptedAttractorRun.h"

#include <cstdlib>

namespace {

extern "C" {
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");

extern uint8 useDataFence asm("UseDataFence");
} // extern "C"

using Self = CTaskComplexUseClosestFreeScriptedAttractorRun;

} // namespace

// D0 0x45A5C0 (weak): parent D2, then tail-jump to
// CTask::operator delete (TERAMATI). The target has no own
// D1/D2 (vtable slot 0 is the parent D2); this defaulted
// definition also emits them -- see the header's conflict
// note.
__attribute__((weak))
Self::~CTaskComplexUseClosestFreeScriptedAttractorRun() =
    default;

// 0x45A5E4 (weak): operator new(0x20), parent C2(false),
// m_iMoveState = 6, vptr store -- exactly a
// default-constructed copy. `this` is never read, so the
// subtask and current move state are not copied (quirk,
// TERAMATI), and the allocation is not null-checked
// (quirk, TERAMATI).
__attribute__((weak)) CTask* Self::Clone() const {
    return new Self();
}

// 0x45A62C (weak).
__attribute__((weak)) int32 Self::GetTaskType() const {
    return 261;
}

// 0x45A634 (weak): save the virtual task type as int32
// (malloc'd 4-byte buffer, fence honoured), then re-check
// it against 261; the error path calls GetTaskType() a
// third time for the actual value (TERAMATI).
__attribute__((weak)) void Self::Serialize() {
    const int32 type = GetTaskType();
    if (useDataFence)
        ExtAddDataFence();
    void* buf = std::malloc(sizeof(int32));
    *static_cast<int32*>(buf) = type;
    ExtSaveData(buf, static_cast<int32>(sizeof(int32)));
    std::free(buf);
    if (GetTaskType() != 261)
        ExtClassSerializeError(261, GetTaskType());
}
