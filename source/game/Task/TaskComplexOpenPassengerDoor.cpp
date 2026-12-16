#include "TaskComplexOpenPassengerDoor.h"

#include <cstdlib>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise.

namespace {

extern "C" {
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

using Self = CTaskComplexOpenPassengerDoor;

} // namespace

Self::CTaskComplexOpenPassengerDoor(CVehicle* vehicle,
                                    int32 targetSeat)
    : CTaskComplexEnterCar(vehicle, false, true, false,
                           false) {
    m_iTargetSeat = targetSeat;
}

Self::~CTaskComplexOpenPassengerDoor() {}

CTask* Self::Clone() const {
    Self* task = new Self(m_pTargetVehicle, m_iTargetSeat);
    // Move state survives the clone; the rest resets to ctor
    // defaults (quirk, TERAMATI).
    task->m_iMoveState = m_iMoveState;
    return task;
}

int32 Self::GetTaskType() const { return 728; }

void Self::Serialize() {
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() != 728) {
        ExtClassSerializeError(728, GetTaskType());
        return;
    }
    SaveValue<int32>(m_pTargetVehicle
                         ? ExtGetVehicleRef(m_pTargetVehicle)
                         : -1);
    SaveValue<int32>(m_iTargetSeat);
}

CTask* Self::CreateTask() {
    const int32 vehicleRef = LoadValue<int32>();
    void* vehicle =
        vehicleRef == -1 ? nullptr : ExtGetVehicle(vehicleRef);
    const int32 targetSeat = LoadValue<int32>();
    return new Self(static_cast<CVehicle*>(vehicle), targetSeat);
}
