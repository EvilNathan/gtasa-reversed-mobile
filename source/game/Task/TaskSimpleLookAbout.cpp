#include "TaskSimpleLookAbout.h"

#include <cstddef>
#include <cstdlib>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise.

namespace {

extern "C" {
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");

extern uint8 useDataFence asm("UseDataFence");
} // extern "C"

using Self = CTaskSimpleLookAbout;

// Same save idiom as CTaskSimpleRunTimedAnim::Serialize
// (fence, malloc, store, save, free — TERAMATI).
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

CTask* Self::Clone() const {
    // The inline ctor inlined again: group/anim/blends/type/
    // hold reset to 0/9/4.0f/-4.0f/422/false, only the
    // duration is carried over (quirk, TERAMATI).
    return new Self(m_iDuration);
}

void Self::Serialize() {
    // GetTaskType() is called virtually three times in the
    // original (save, compare, error argument); kept as-is.
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() == 422)
        SaveValue<int32>(m_iDuration);
    else
        ExtClassSerializeError(422, GetTaskType());
}

bool Self::IsInterruptable(const CPed* /*ped*/) const {
    return false;
}
