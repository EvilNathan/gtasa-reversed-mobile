// CTaskSimpleScratchHead — see TaskSimpleScratchHead.h.
// Bodies reimplemented from the arm64 disassembly at
// 0x42505C..0x425188 of the locked target build. Reversed,
// NOT verified on device. All three out-of-line bodies are
// weak symbols in the target (header-inline originals,
// TERAMATI), so they are weak here too; the deleting D0
// comes from the implicit destructor (see header).
//
// Externals reached (TERAMATI from PLT relocations):
// CTask::operator new + CTaskSimpleRunAnim long ctor C2
// (Clone, via the inline ctor), UseDataFence / AddDataFence /
// CGenericGameStorage::_SaveDataToWorkBuffer /
// ClassSerializeError + libc malloc/free (Serialize). The
// implicit dtor reaches CTask::operator delete and, through
// the inlined CTaskSimpleAnim cleanup,
// CAnimBlendAssociation::SetFinishCallback +
// CDefaultAnimCallback::DefaultAnimCB.

#include "TaskSimpleScratchHead.h"

#include <cstdlib>

namespace {

extern "C" {
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");

extern uint8 useDataFence asm("UseDataFence"); // 0xC88608
} // extern "C"

using Self = CTaskSimpleScratchHead;

} // namespace

// 0x425080 (weak): operator new(0x30), RunAnim long ctor
// (0, 135, 4.0f, 421, "ScratchHead", false), vptr store.
// `this` is never read, so nothing is copied (quirk,
// TERAMATI), and the allocation is not null-checked.
__attribute__((weak)) CTask* Self::Clone() const {
    return new Self();
}

// 0x4250D8 (weak): saves only the virtual task type. The
// type is fetched before the fence is written, and the
// re-check against the hard-coded 421 (plus the third
// GetTaskType call feeding ClassSerializeError) is the
// original's (TERAMATI). The malloc result is not
// null-checked before the store (quirk, TERAMATI).
__attribute__((weak)) void Self::Serialize() {
    const int32 type = GetTaskType();
    if (useDataFence)
        ExtAddDataFence();
    void* buf = std::malloc(sizeof(int32));
    *static_cast<int32*>(buf) = type;
    ExtSaveData(buf, static_cast<int32>(sizeof(int32)));
    std::free(buf);
    if (GetTaskType() != 421)
        ExtClassSerializeError(421, GetTaskType());
}

// 0x425180 (weak): w0 = 0; ret — ped never touched, not
// even null-checked (TERAMATI). Return type bool (mangled
// ...EPK4CPed, `b` not `h`).
__attribute__((weak)) bool
Self::IsInterruptable(const CPed* /*ped*/) const {
    return false;
}
