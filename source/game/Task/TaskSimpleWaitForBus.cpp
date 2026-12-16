#include "TaskSimpleWaitForBus.h"

#include <cstddef>
#include <cstdlib>

// See header. All offsets/addresses/constants TERAMATI
// from the arm64 disassembly unless marked otherwise. Raw
// field offsets used here:
// - CPed +0x538 m_pPedIntelligence; the vehicle scanner
//   sits at intelligence +0x180 (CVehicleScanner, size
//   0x98) and its sensed-vehicle array at scanner +0x10,
//   i.e. intelligence +0x190, 15 entries. The original
//   indexes it as intelligence[50..64] qwords (TERAMATI:
//   start index 0x32, 15 iterations).
// - CVehicle +0x68 m_vecMoveSpeed (3 floats, CPhysical),
//   +0x569 vehicle-flags byte 1 (bit1 bIsBus), +0x5E8
//   m_nNumPassengers, +0x5EC m_nMaxPassengers (names from
//   Vehicles/Vehicle.h).
// Ped/intelligence pointers are dereferenced without null
// checks, as in the original.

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
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) +
                                 off);
}

using Self = CTaskSimpleWaitForBus;

} // namespace

const float Self::ms_fBoardBusThresholdSpeed = 0.005f;

Self::CTaskSimpleWaitForBus() : m_pBus(nullptr) {}

Self::~CTaskSimpleWaitForBus() = default;

CTask* Self::Clone() const {
    // Inlined ctor in the original: m_pBus is reset, not
    // copied (quirk, TERAMATI).
    return new Self();
}

int32 Self::GetTaskType() const { return 238; }

bool Self::MakeAbortable(CPed*, int32, const CEvent*) {
    return true;
}

bool Self::ProcessPed(CPed* ped) {
    void* intelligence = At<void*>(ped, 0x538);
    for (int32 i = 0; i < 15; ++i) {
        void* vehicle =
            At<void*>(intelligence, 0x190 + i * sizeof(void*));
        if (!vehicle)
            continue;
        if (!(At<uint8>(vehicle, 0x569) & 0x2)) // bIsBus
            continue;
        // Squared speed, fmadd order TERAMATI: y*y, then
        // x*x, then z*z. Compared against the squared
        // threshold (folded constant in the original);
        // >= keeps waiting, so NaN passes (quirk).
        const float vx = At<float>(vehicle, 0x68);
        const float vy = At<float>(vehicle, 0x6C);
        const float vz = At<float>(vehicle, 0x70);
        float speedSq = vy * vy;
        speedSq = vx * vx + speedSq;
        speedSq = vz * vz + speedSq;
        if (speedSq >= ms_fBoardBusThresholdSpeed *
                           ms_fBoardBusThresholdSpeed)
            continue;
        // Quirk: maxPassengers-1 > numPassengers, so one
        // free seat is not enough.
        if (static_cast<int32>(At<uint8>(vehicle, 0x5EC)) - 1 >
            static_cast<int32>(At<uint8>(vehicle, 0x5E8))) {
            m_pBus = static_cast<CVehicle*>(vehicle);
            return true;
        }
    }
    // No bus found: m_pBus keeps its stale value (quirk).
    return false;
}

void Self::Serialize() {
    // Only the task type is saved; m_pBus is not (quirk).
    // GetTaskType is called again for the check, and a
    // third time on the error path (TERAMATI).
    const int32 taskType = GetTaskType();
    if (useDataFence)
        ExtAddDataFence();
    void* buf = std::malloc(sizeof(int32));
    *static_cast<int32*>(buf) = taskType;
    ExtSaveData(buf, static_cast<int32>(sizeof(int32)));
    std::free(buf);
    if (GetTaskType() != 238)
        ExtClassSerializeError(238, GetTaskType());
}
