#include "TaskComplexCarDriveMissionFleeScene.h"

#include <cstdlib>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. This class touches no
// foreign fields itself; the only externals are the pool-ref
// helpers, the save/load work buffer and the data fence.

namespace {

extern "C" {
void* ExtGetVehicle(int32 ref) asm("_ZN6CPools10GetVehicleEi");
int32 ExtGetPoolVehicleRef(void* vehicle)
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

using Self = CTaskComplexCarDriveMissionFleeScene;

} // namespace

// 0x45A450 (weak in the locked build): operator new(0x48),
// Mission ctor(m_pVehicle, nullptr, 1, 2, 40.0f) via the
// inline ctor, vtable store. Only the vehicle is copied;
// every other field resets (quirk, TERAMATI).
__attribute__((weak)) CTask* Self::Clone() const {
    return new Self(m_pVehicle);
}

// 0x45A4A8 (weak).
__attribute__((weak)) int32 Self::GetTaskType() const {
    return 726;
}

// 0x45A4B0 (weak). Saves the virtual task type, re-checks it
// against the hard-coded 726 (the third GetTaskType call
// feeds ClassSerializeError, and that path saves nothing
// more), then saves the vehicle pool ref — or -1 for a null
// vehicle, without calling GettPoolVehicleRef at all
// (unlike the Mission sibling; quirk, TERAMATI). Target,
// mission, driving style and cruise speed are not saved.
__attribute__((weak)) void Self::Serialize() {
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() != 726) {
        ExtClassSerializeError(726, GetTaskType());
        return;
    }
    if (m_pVehicle)
        SaveValue<int32>(ExtGetPoolVehicleRef(m_pVehicle));
    else
        SaveValue<int32>(-1);
}

// 0x5881B4 (weak). Mirrors Serialize: one vehicle ref, -1 =
// no vehicle, then the fixed ctor arguments (quirk,
// TERAMATI).
__attribute__((weak)) CTask* Self::CreateTask() {
    const int32 vehicleRef = LoadValue<int32>();
    CVehicle* vehicle =
        vehicleRef == -1
            ? nullptr
            : static_cast<CVehicle*>(ExtGetVehicle(vehicleRef));
    return new Self(vehicle);
}
