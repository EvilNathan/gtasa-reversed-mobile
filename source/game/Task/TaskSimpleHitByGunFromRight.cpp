// CTaskSimpleHitByGunFromRight — see
// TaskSimpleHitByGunFromRight.h. Bodies reimplemented from
// the arm64 disassembly at 0x58C4F8..0x58C6A4
// (D0/Clone/Serialize/IsInterruptable) of the locked
// target build. Reversed, NOT verified on device. All
// three out-of-line bodies are weak in the target (inline
// in TaskAnims.h, TERAMATI), hence the weak attribute
// here; the deleting D0 comes from the implicit
// destructor (CTaskSimpleAnim D2 + CTask::operator delete,
// TERAMATI).

#include "TaskSimpleHitByGunFromRight.h"

#include <cstdlib>

namespace {

extern "C" {
// Inlined into Serialize in the target TU (TERAMATI); the
// out-of-line bodies at 0x575BC0/0x575C78 are the same
// sequences, so calling them is behaviour-identical.
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");
extern uint8 useDataFence asm("UseDataFence"); // 0xC88608
} // extern "C"

using Self = CTaskSimpleHitByGunFromRight;

} // namespace

__attribute__((weak)) CTask* Self::Clone() const {
    // Original: CTask::operator new(0x30), RunAnim long ctor
    // (0, 31, 4.0f, 410, "HitByGunFromRight", false), vptr
    // store — exactly a default-constructed copy. `this` is
    // never read (quirk, TERAMATI) and the allocation is
    // not null-checked (quirk, TERAMATI).
    return new Self();
}

__attribute__((weak)) void Self::Serialize() {
    // Saves only the virtual task type (malloc'd 4-byte
    // buffer, not null-checked, TERAMATI); the re-check
    // against the hard-coded 410 — and the third
    // GetTaskType call feeding ClassSerializeError — is
    // the original's (TERAMATI).
    const int32 type = GetTaskType();
    if (useDataFence)
        ExtAddDataFence();
    void* buf = std::malloc(sizeof(int32));
    *static_cast<int32*>(buf) = type;
    ExtSaveData(buf, static_cast<int32>(sizeof(int32)));
    std::free(buf);
    if (GetTaskType() != 410)
        ExtClassSerializeError(410, GetTaskType());
}

__attribute__((weak)) bool
Self::IsInterruptable(const CPed* /*ped*/) const {
    // w0 = 0; ret — ped ignored (TERAMATI).
    return false;
}
