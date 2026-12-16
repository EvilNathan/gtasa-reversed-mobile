// CTaskSimpleTogglePedThreatScanner — see
// TaskSimpleTogglePedThreatScanner.h. Bodies
// reimplemented from the arm64 disassembly at 0x58B1FC
// (CreateTask), 0x5F6A80 (ProcessPed) and
// 0x5F9D80..0x5F9EF8 (D0/Clone/GetTaskType/
// MakeAbortable/Serialize) of the locked target build.
// Reversed, NOT verified on device.
//
// Raw-offset field map for the forward-declared classes
// (TERAMATI from the accesses below; names INFERENSI):
//   CPed: +0x538 intelligence pointer. Intelligence:
//     +0x3E4 uint16 + +0x3E6 uint8, the acquaintance
//     scanner activation bools (INFERENSI, see header).

#include "TaskSimpleTogglePedThreatScanner.h"

#include <cstddef>
#include <cstdlib>
#include <cstring>

namespace {

template <typename T>
T& At(void* p, int32 offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(p) +
                                 offset);
}

// --- externals (asm labels, original mangled names) ------
extern "C" {
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtLoadData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");

extern uint8 useDataFence asm("UseDataFence");
} // extern "C"

// The value is copied through a malloc'd buffer
// (TERAMATI, same shape as the other TaskBasic
// Serialize bodies).
template <typename T>
void SaveValue(T value) {
    if (useDataFence)
        ExtAddDataFence();
    void* buf = std::malloc(sizeof(T));
    *static_cast<T*>(buf) = value;
    ExtSaveData(buf, static_cast<int32>(sizeof(T)));
    std::free(buf);
}

// The bool members are saved in place, no malloc copy
// (TERAMATI: SaveData(this + 0x10/0x11/0x12, 1)).
void SaveMember(bool& member) {
    if (useDataFence)
        ExtAddDataFence();
    ExtSaveData(&member, 1);
}

template <typename T>
T LoadValue() {
    if (useDataFence) {
        const uint8 use = useDataFence;
        uint16 fence;
        useDataFence = 0;
        ExtLoadData(&fence, 2);
        useDataFence = use;
    }
    T value;
    ExtLoadData(&value, static_cast<int32>(sizeof(T)));
    return value;
}

using Self = CTaskSimpleTogglePedThreatScanner;

} // namespace

CTask* Self::Clone() const {
    // Original reads 0x10..0x11 as one uint16 and 0x12 as
    // a byte before constructing (TERAMATI); the tail
    // padding 0x13..0x17 is not copied.
    return new Self(m_bActivatedEverywhere,
                    m_bActivatedInVehicle,
                    m_bActivatedDuringScriptCommands);
}

int32 Self::GetTaskType() const { return 1301; }

bool Self::MakeAbortable(CPed*, int32, const CEvent*) {
    // Always false, even at abort priorities (TERAMATI
    // quirk); nothing is dereferenced.
    return false;
}

void Self::Serialize() {
    // Virtual GetTaskType() is called for the saved id,
    // again for the check, and a third time on the error
    // path (TERAMATI).
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() != 1301) {
        ExtClassSerializeError(1301, GetTaskType());
        return;
    }
    SaveMember(m_bActivatedEverywhere);
    SaveMember(m_bActivatedInVehicle);
    SaveMember(m_bActivatedDuringScriptCommands);
}

bool Self::ProcessPed(CPed* ped) {
    // No null check on ped or the intelligence pointer
    // (TERAMATI quirk). The first two bools are stored
    // as one uint16, the third as a byte (TERAMATI).
    void* intelligence = At<void*>(ped, 0x538);
    uint16 firstTwo;
    std::memcpy(&firstTwo, &m_bActivatedEverywhere, 2);
    At<uint16>(intelligence, 0x3E4) = firstTwo;
    At<uint8>(intelligence, 0x3E6) =
        static_cast<uint8>(m_bActivatedDuringScriptCommands);
    return true;
}

CTask* Self::CreateTask() {
    // All three bools are loaded (in member order) before
    // the allocation (TERAMATI).
    const bool activatedEverywhere = LoadValue<bool>();
    const bool activatedInVehicle = LoadValue<bool>();
    const bool activatedDuringScriptCommands =
        LoadValue<bool>();
    return new Self(activatedEverywhere, activatedInVehicle,
                    activatedDuringScriptCommands);
}
