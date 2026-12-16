#include "TaskComplexUseClosestFreeScriptedAttractorSprint.h"

#include <cstdlib>

// See header. Serialize (0x45A750, TERAMATI): saves the
// virtual GetTaskType() as a 4-byte value through a
// malloc'd buffer (AddDataFence first when UseDataFence
// is set), then re-checks the type against 262 and calls
// ClassSerializeError(262, GetTaskType()) on mismatch --
// GetTaskType() is called up to three times.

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

using Self = CTaskComplexUseClosestFreeScriptedAttractorSprint;

// D0 0x45A6DC (weak): base D2, then CTask::operator delete.
__attribute__((weak)) Self::
    ~CTaskComplexUseClosestFreeScriptedAttractorSprint() =
        default;

// 0x45A700 (weak): `this` is never read.
__attribute__((weak)) CTask* Self::Clone() const {
    return new Self;
}

// 0x45A748 (weak).
__attribute__((weak)) int32 Self::GetTaskType() const {
    return 262;
}

// 0x45A750 (weak).
__attribute__((weak)) void Self::Serialize() {
    const int32 type = GetTaskType();
    if (useDataFence)
        ExtAddDataFence();
    void* buf = std::malloc(sizeof(int32));
    *static_cast<int32*>(buf) = type;
    ExtSaveData(buf, static_cast<int32>(sizeof(int32)));
    std::free(buf);
    if (GetTaskType() != 262)
        ExtClassSerializeError(262, GetTaskType());
}
