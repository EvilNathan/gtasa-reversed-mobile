#include "TaskComplexClimb.h"

#include <cstdlib>

// See header. The deleting destructor (D0 0x3FDD90) is the
// compiler-emitted one for the implicit dtor: it calls
// CTaskComplexJump D2 and then CTask::operator delete
// (TERAMATI). Clone (0x3FDDB4) is CTask::operator new(0x20)
// plus the inline ctor, i.e. CTaskComplexJump(1) and the
// Climb vtable pointer; `this` is never read.

namespace {

extern "C" {
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");

extern uint8 useDataFence asm("UseDataFence");
} // extern "C"

} // namespace

using Self = CTaskComplexClimb;

CTask* Self::Clone() const {
    // Fresh task, not a copy: m_nForceClimb is reset to 1,
    // m_bUsePlayerLaunchForce to false, subtask dropped
    // (quirk, TERAMATI).
    return new Self();
}

int32 Self::GetTaskType() const { return 267; }

void Self::Serialize() {
    // Only the task type is saved (m_nForceClimb is not,
    // unlike the base); GetTaskType is called virtually up
    // to three times (quirks, TERAMATI 0x3FDE0C).
    const int32 type = GetTaskType();
    if (useDataFence)
        ExtAddDataFence();
    void* buf = std::malloc(sizeof(int32));
    *static_cast<int32*>(buf) = type;
    ExtSaveData(buf, static_cast<int32>(sizeof(int32)));
    std::free(buf);
    if (GetTaskType() != 267)
        ExtClassSerializeError(267, GetTaskType());
}
