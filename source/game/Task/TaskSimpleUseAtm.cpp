#include "TaskSimpleUseAtm.h"

#include <cstddef>
#include <cstdlib>

// See header. All offsets/addresses/constants TERAMATI
// from the arm64 disassembly unless marked otherwise.

namespace {

extern "C" {
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");

extern uint8 useDataFence asm("UseDataFence");
} // extern "C"

// Fence, malloc copy, save, free; the malloc result is
// not null-checked (quirk, TERAMATI).
template <typename T>
void SaveValue(T value) {
    if (useDataFence)
        ExtAddDataFence();
    void* buf = std::malloc(sizeof(T));
    *static_cast<T*>(buf) = value;
    ExtSaveData(buf, static_cast<int32>(sizeof(T)));
    std::free(buf);
}

using Self = CTaskSimpleUseAtm;

} // namespace

CTask* Self::Clone() const {
    // Ctor re-run in the original (inlined there: base
    // reset to group 0, anim 151, blend 4.0f, type 420,
    // hold false, m_pAnim/m_pParent null, flag bits 3..7
    // and pad bytes untouched); nothing is copied from
    // the source object (quirk, TERAMATI).
    return new Self();
}

void Self::Serialize() {
    // GetTaskType is called virtually, up to three times
    // (TERAMATI: vtable slot 5 at each site). No fields
    // are saved (quirk).
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() != 420)
        ExtClassSerializeError(420, GetTaskType());
}

bool Self::IsInterruptable(const CPed*) const {
    return false;
}
