#include "TaskComplexLeaveCarAndDie.h"

#include <cstdlib>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. No raw field offsets
// are needed here: every field is inherited from
// CTaskComplexLeaveCar.

namespace {

extern "C" {
// bool is `b` in the mangling (TERAMATI), not uint8 `h`;
// the ePedState argument is passed as its int32 value.
void ExtSetPedState(void* ped, int32 state)
    asm("_ZN4CPed11SetPedStateE9ePedState");
void* ExtGetVehicle(int32 ref) asm("_ZN6CPools10GetVehicleEi");
int32 ExtGetVehicleRef(void* vehicle)
    asm("_Z18GettPoolVehicleRefP8CVehicle");
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtLoadData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");
extern uint8 useDataFence asm("UseDataFence");
} // extern "C"

using Self = CTaskComplexLeaveCarAndDie;

template <typename T>
void SaveValue(T value) {
    if (useDataFence)
        ExtAddDataFence();
    void* buf = std::malloc(sizeof(T));
    *static_cast<T*>(buf) = value;
    ExtSaveData(buf, static_cast<int32>(sizeof(T)));
    std::free(buf);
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

} // namespace

// 0x609894 (weak in the locked build): operator new(0x50),
// the inline ctor with sensible false / force true /
// m_bDie true. Only vehicle, door and delay are copied
// (quirk, TERAMATI).
__attribute__((weak)) CTask* Self::Clone() const {
    return new Self(m_pTargetVehicle, m_iTargetDoor, m_iDelayTime);
}

// 0x609940 (weak).
__attribute__((weak)) int32 Self::GetTaskType() const {
    return 705;
}

// 0x603D58: ped state 54 first (name of state 54 is
// BELUM TERBUKTI), then the base CreateFirstSubTask,
// tail-called in the original.
CTask* Self::CreateFirstSubTask(CPed* ped) {
    ExtSetPedState(ped, 54);
    return CTaskComplexLeaveCar::CreateFirstSubTask(ped);
}

// 0x609948 (weak). GetTaskType is virtual and called twice
// on the match path, three times on the mismatch path
// (quirk, TERAMATI). No bool bytes are saved.
__attribute__((weak)) void Self::Serialize() {
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() != 705) {
        ExtClassSerializeError(705, GetTaskType());
        return;
    }
    SaveValue<int32>(m_pTargetVehicle
                         ? ExtGetVehicleRef(m_pTargetVehicle)
                         : -1);
    SaveValue<int32>(m_iTargetDoor);
    SaveValue<int32>(m_iDelayTime);
}

// 0x587154 (weak). Load order ref, door, delay matches
// Serialize — no door/delay swap, unlike the base class
// (quirk, TERAMATI).
__attribute__((weak)) CTask* Self::CreateTask() {
    const int32 vehicleRef = LoadValue<int32>();
    void* vehicle =
        vehicleRef == -1 ? nullptr : ExtGetVehicle(vehicleRef);
    const int32 targetDoor = LoadValue<int32>();
    const int32 delayTime = LoadValue<int32>();
    return new Self(static_cast<CVehicle*>(vehicle), targetDoor,
                    delayTime);
}
