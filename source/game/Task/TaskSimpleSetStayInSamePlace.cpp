#include "TaskSimpleSetStayInSamePlace.h"

#include <cstdlib>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Raw fields reached:
// - CPed: +0x584 CPedFlags qword 0 (bit 21 = bStayInSamePlace,
//   name/order from Ped.h DWARF), +0x58C flags qword 1 (loaded
//   and stored back unchanged — quirk, TERAMATI).
// Externals (TERAMATI via PLT/GOT relocations): CTaskSimple
// ctor/dtor and CTask operator new/delete come through the
// base class; the Serialize helpers are reached by asm label.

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
template <typename T>
const T& At(const void* base, std::size_t off) {
    return *reinterpret_cast<const T*>(
        static_cast<const uint8*>(base) + off);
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

using Self = CTaskSimpleSetStayInSamePlace;

} // namespace

Self::CTaskSimpleSetStayInSamePlace(const bool stayInSamePlace)
    : m_bStayInSamePlace(stayInSamePlace) {
    // m_pad11 stays untouched (quirk, TERAMATI).
}

Self::~CTaskSimpleSetStayInSamePlace() = default;

CTask* Self::Clone() const {
    // The original inlines the ctor and copies the raw byte at
    // 0x10 without &1 masking (quirk, TERAMATI), so overwrite
    // the constructed bool with the raw source byte.
    Self* clone = new Self(false);
    At<uint8>(clone, 0x10) = At<uint8>(this, 0x10);
    return clone;
}

int32 Self::GetTaskType() const { return 204; }

bool Self::MakeAbortable(CPed* /*ped*/, int32 /*priority*/,
                         const CEvent* /*event*/) {
    return true;
}

bool Self::ProcessPed(CPed* ped) {
    // Raw byte shifted into bit 21, unmasked (quirk, TERAMATI:
    // a byte >1 also sets higher flag bits). The qword at
    // +0x58C is stored back unchanged, before the +0x584 store,
    // matching the original instruction order. No ped null
    // check (quirk).
    const uint64 flags0 = At<uint64>(ped, 0x584);
    const uint64 flags1 = At<uint64>(ped, 0x58C);
    const uint8 stay = At<uint8>(this, 0x10);
    At<uint64>(ped, 0x58C) = flags1;
    At<uint64>(ped, 0x584) =
        (flags0 & ~(uint64(1) << 21)) | (uint64(stay) << 21);
    return true;
}

void Self::Serialize() {
    // GetTaskType is called virtually, up to three times
    // (TERAMATI: vtable slot 5 at each site).
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() != 204) {
        ExtClassSerializeError(204, GetTaskType());
        return;
    }
    // Saved straight from the object, no malloc copy.
    if (useDataFence)
        ExtAddDataFence();
    ExtSaveData(&m_bStayInSamePlace, 1);
}
