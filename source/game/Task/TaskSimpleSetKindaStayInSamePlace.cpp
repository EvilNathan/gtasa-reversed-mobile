#include "TaskSimpleSetKindaStayInSamePlace.h"

#include <cstdlib>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Raw fields reached:
// - CPed: +0x584 m_nPedFlags (CPedFlags, 0x10 bytes; bit 22
//   of the first word is bKindaStayInSamePlace — bit order
//   TERAMATI from DWARF via Peds/Ped.h, and the mask/shift
//   here: clear bit 22, OR raw byte << 22), +0x58C the second
//   qword of the flags, loaded and stored back unchanged.

namespace {

extern "C" {
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");

extern uint8 useDataFence asm("UseDataFence");
} // extern "C"

template <typename T>
T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}

// Fence, malloc copy, save, free; the malloc result is not
// null-checked (quirk, TERAMATI).
template <typename T>
void SaveValue(T value) {
    if (useDataFence)
        ExtAddDataFence();
    void* buf = std::malloc(sizeof(T));
    *static_cast<T*>(buf) = value;
    ExtSaveData(buf, static_cast<int32>(sizeof(T)));
    std::free(buf);
}

using Self = CTaskSimpleSetKindaStayInSamePlace;

} // namespace

Self::CTaskSimpleSetKindaStayInSamePlace(bool kindaStay)
    : m_bKindaStayInSamePlace(kindaStay) {
    // m_pad11 stays untouched (quirk, TERAMATI). The original
    // stores (arg & 1) as a byte; the bool parameter already
    // carries that masking at the ABI level.
}

Self::~CTaskSimpleSetKindaStayInSamePlace() = default;

CTask* Self::Clone() const {
    Self* clone = new Self(false);
    // The original inlines the ctor and copies the raw byte
    // at 0x10 without the ctor's &1 mask (TERAMATI), so a
    // corrupted byte survives cloning unchanged. The byte is
    // copied raw here (instead of passing the bool) so the
    // final state matches without reading an invalid bool.
    *reinterpret_cast<uint8*>(&clone->m_bKindaStayInSamePlace) =
        *reinterpret_cast<const uint8*>(&m_bKindaStayInSamePlace);
    return clone;
}

int32 Self::GetTaskType() const { return 276; }

bool Self::MakeAbortable(CPed* /*ped*/, int32 /*priority*/,
                         const CEvent* /*event*/) {
    return true;
}

bool Self::ProcessPed(CPed* ped) {
    uint64 flags = At<uint64>(ped, 0x584);
    // Loaded and stored back unchanged, before the flags word
    // itself is stored (quirk, TERAMATI; volatile so the
    // write-back is not optimised away).
    volatile uint64& other = At<volatile uint64>(ped, 0x58C);
    uint64 otherValue = other;
    uint8 raw = *reinterpret_cast<const uint8*>(
        &m_bKindaStayInSamePlace);
    other = otherValue;
    // Only bit 22 is cleared; the raw byte is shifted in
    // unmasked, so bits above 22 follow a corrupted byte
    // (quirk, TERAMATI).
    At<uint64>(ped, 0x584) =
        (flags & ~(uint64(1) << 22)) | (uint64(raw) << 22);
    return true;
}

void Self::Serialize() {
    // GetTaskType is called virtually, up to three times
    // (TERAMATI: vtable slot 5 at each site).
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() != 276) {
        ExtClassSerializeError(276, GetTaskType());
        return;
    }
    // Saved straight from the object, no malloc copy.
    if (useDataFence)
        ExtAddDataFence();
    ExtSaveData(&m_bKindaStayInSamePlace, 1);
}
