// CTaskSimpleSetCharDecisionMaker — see
// TaskSimpleSetCharDecisionMaker.h. Bodies reimplemented from
// the arm64 disassembly at 0x5F8F10 (ProcessPed) and
// 0x5FA000..0x5FA150 (D0/Clone/GetTaskType/MakeAbortable/
// Serialize) of the locked target build. Reversed, NOT
// verified on device.
//
// Raw-offset field map for the forward-declared classes
// (TERAMATI from the accesses below): CPed +0x538 is the
// CPedIntelligence* (CPed::GetPedIntelligence inlined in
// ProcessPed, DWARF TaskBasic.cpp:6306; same offset as
// Peds/Ped.h m_pPedIntelligence).

#include "TaskSimpleSetCharDecisionMaker.h"

#include <cstddef>
#include <cstdlib>

namespace {

template <typename T>
T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}

using Self = CTaskSimpleSetCharDecisionMaker;

// --- externals (asm labels, original mangled names) ------------
extern "C" {
// CPedIntelligence::SetPedDecisionMakerType(int), 0x5BA338,
// reversed (Peds/PedIntelligence.cpp).
void ExtSetPedDecisionMakerType(void* intelligence, int32 type)
    asm("_ZN16CPedIntelligence23SetPedDecisionMakerTypeEi");
// AddDataFence(), 0x575BC0, still unmapped in the ledger.
void ExtAddDataFence() asm("_Z12AddDataFencev");
// CGenericGameStorage::_SaveDataToWorkBuffer(void*, int),
// 0x575490, reversed (Core/GenericGameStorage.cpp).
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
// ClassSerializeError(int, int), 0x575C78, still unmapped.
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");
// UseDataFence, 0xC88608, 1 byte; read as a raw byte here
// (ldrb + cbz in the original, so any nonzero value fences —
// TERAMATI), whatever its declared type elsewhere.
extern uint8 useDataFence asm("UseDataFence");
} // extern "C"

// One saved int32 exactly as the original does it (TERAMATI):
// optional data fence first, then a fresh 4-byte malloc (not
// null-checked), store, save to the work buffer, free.
void SaveInt32(int32 value) {
    if (useDataFence)
        ExtAddDataFence();
    void* buf = std::malloc(sizeof(int32));
    *static_cast<int32*>(buf) = value;
    ExtSaveData(buf, static_cast<int32>(sizeof(int32)));
    std::free(buf);
}

} // namespace

CTask* Self::Clone() const {
    // Original: CTask::operator new(0x18), CTaskSimple ctor,
    // m_iDM stored at 0x10, vptr (TERAMATI). The inline ctor
    // here does exactly that; padding at 0x14..0x17 stays as
    // allocated (quirk, TERAMATI).
    return new Self(m_iDM);
}

int32 Self::GetTaskType() const { return 271; }

bool Self::MakeAbortable(CPed* /*ped*/, int32 /*priority*/,
                         const CEvent* /*event*/) {
    return false;
}

void Self::Serialize() {
    // GetTaskType() is called through the vtable each time
    // (slot 5, TERAMATI): once to save, once to compare, and
    // on mismatch a third time for the error report — the
    // three values can differ for an overriding subclass
    // (quirk kept).
    SaveInt32(GetTaskType());
    if (GetTaskType() != 271) {
        ExtClassSerializeError(271, GetTaskType());
        return;
    }
    SaveInt32(m_iDM);
}

bool Self::ProcessPed(CPed* ped) {
    // No null check on ped or on the intelligence pointer at
    // ped+0x538, and m_iDM is passed verbatim (TERAMATI).
    ExtSetPedDecisionMakerType(At<void*>(ped, 0x538), m_iDM);
    return true;
}
