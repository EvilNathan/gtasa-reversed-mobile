// CTaskSimpleHailTaxiAndPause — see
// TaskSimpleHailTaxiAndPause.h. Bodies reimplemented
// from the arm64 disassembly at 0x58B710..0x58B944 of
// the locked target build. Reversed, NOT verified on
// device.
//
// Externals reached via asm labels with the original
// mangled names (TERAMATI from the PLT relocations):
// CTask::operator new (Clone's 0x40 allocation),
// CTaskSimpleRunTimedAnim long ctor C2 (the inline
// ctor), AddDataFence/UseDataFence,
// CGenericGameStorage::_SaveDataToWorkBuffer and
// ClassSerializeError (Serialize; both AddDataFence and
// ClassSerializeError are inlined in the original body
// — calling the out-of-line bodies is behaviourally
// identical, TERAMATI from their disassembly), and
// malloc/free (the 4-byte save buffers). The deleting
// D0 comes from the implicit destructor
// (CTaskSimpleAnim D2 cleanup, then CTask::operator
// delete), like CTaskSimpleRunTimedAnim.

#include "TaskSimpleHailTaxiAndPause.h"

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

// One fenced int32 save through a malloc'd buffer,
// exactly as inlined twice in the original (TERAMATI):
// fence first when UseDataFence is set, buffer not
// null-checked.
void SaveValue(int32 value) {
    if (useDataFence)
        ExtAddDataFence();
    void* buf = std::malloc(sizeof(int32));
    *static_cast<int32*>(buf) = value;
    ExtSaveData(buf, static_cast<int32>(sizeof(int32)));
    std::free(buf);
}

} // namespace

using Self = CTaskSimpleHailTaxiAndPause;

CTask* Self::Clone() const {
    // Original: CTask::operator new(0x40), inline ctor
    // with m_iDuration as the only carried-over field,
    // vptr store — exactly a fresh task with the same
    // duration. m_pParent/m_pAnim/timer/hold/task type
    // all reset (quirks, TERAMATI), allocation not
    // null-checked.
    return new Self(m_iDuration);
}

void Self::Serialize() {
    // GetTaskType() is called virtually three times in
    // the original (TERAMATI); keep all three calls.
    SaveValue(GetTaskType());
    if (GetTaskType() != 279) {
        ExtClassSerializeError(279, GetTaskType());
        return;
    }
    SaveValue(m_iDuration);
}

bool Self::IsInterruptable(const CPed* /*ped*/) const {
    // w0 = 0; ret — ped never touched (TERAMATI).
    return false;
}
