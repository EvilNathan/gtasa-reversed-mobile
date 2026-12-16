#include "TaskComplexCarDriveMissionKillPed.h"

#include <cstdlib>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. The only foreign
// field touched is the target entity info byte at +0x5A
// (nType in the low 3 bits, as in the Mission sibling);
// the other externals are the pool helpers, the save/load
// work buffer and the data fence.

namespace {

extern "C" {
void* ExtGetPed(int32 ref) asm("_ZN6CPools6GetPedEi");
void* ExtGetVehicle(int32 ref) asm("_ZN6CPools10GetVehicleEi");
void* ExtGetObject(int32 ref) asm("_ZN6CPools9GetObjectEi");
int32 ExtGetPoolVehicleRef(void* vehicle)
    asm("_Z18GettPoolVehicleRefP8CVehicle");
int32 ExtGetPoolPedRef(void* ped) asm("_Z14GettPoolPedRefP4CPed");
int32 ExtGetPoolObjRef(void* object)
    asm("_Z14GettPoolObjRefP7CObject");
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

int32 TargetType(const CEntity* target) {
    return *reinterpret_cast<const uint8*>(
               reinterpret_cast<const char*>(target) + 0x5A) &
           7;
}

using Self = CTaskComplexCarDriveMissionKillPed;

} // namespace

// 0x45A81C (weak in the locked build): operator new(0x48),
// Mission ctor(m_pVehicle, m_pTargetEntity, 54, 3, 40.0f)
// via the inline ctor, vtable store. Only vehicle and
// target are copied; every other field resets (quirk,
// TERAMATI).
__attribute__((weak)) CTask* Self::Clone() const {
    return new Self(m_pVehicle, m_pTargetEntity);
}

// 0x45A874 (weak).
__attribute__((weak)) int32 Self::GetTaskType() const {
    return 729;
}

// 0x45A87C (weak). Saves the virtual task type, re-checks
// it against the hard-coded 729 (the third GetTaskType
// call feeds ClassSerializeError, and that path saves
// nothing more), then the vehicle pool ref — or -1 for a
// null vehicle, without calling GettPoolVehicleRef at all
// (unlike the Mission sibling; quirk, TERAMATI) — then the
// target type (0 for no target, and then nothing more)
// and, only for target types 2/3/4, the target pool ref.
// The type byte is re-read for the switch after the type
// is saved (TERAMATI). Mission, driving style and cruise
// speed are not saved.
__attribute__((weak)) void Self::Serialize() {
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() != 729) {
        ExtClassSerializeError(729, GetTaskType());
        return;
    }
    if (m_pVehicle)
        SaveValue<int32>(ExtGetPoolVehicleRef(m_pVehicle));
    else
        SaveValue<int32>(-1);
    if (!m_pTargetEntity) {
        SaveValue<int32>(0);
        return;
    }
    SaveValue<int32>(TargetType(m_pTargetEntity));
    switch (TargetType(m_pTargetEntity)) {
    case 2:
        SaveValue<int32>(ExtGetPoolVehicleRef(m_pTargetEntity));
        break;
    case 4:
        SaveValue<int32>(ExtGetPoolObjRef(m_pTargetEntity));
        break;
    case 3:
        SaveValue<int32>(ExtGetPoolPedRef(m_pTargetEntity));
        break;
    default:
        break;
    }
}

// 0x58831C (weak). Mirrors Serialize: vehicle ref (-1 = no
// vehicle), target type, target ref only for types 2/3/4
// (-1 = no target; any other type loads no ref and leaves
// the target null), then the fixed ctor arguments (quirk,
// TERAMATI).
__attribute__((weak)) CTask* Self::CreateTask() {
    const int32 vehicleRef = LoadValue<int32>();
    CVehicle* vehicle =
        vehicleRef == -1
            ? nullptr
            : static_cast<CVehicle*>(ExtGetVehicle(vehicleRef));
    const int32 targetType = LoadValue<int32>();
    CEntity* target = nullptr;
    if (targetType == 2 || targetType == 3 || targetType == 4) {
        const int32 targetRef = LoadValue<int32>();
        if (targetRef != -1) {
            if (targetType == 2)
                target = static_cast<CEntity*>(
                    ExtGetVehicle(targetRef));
            else if (targetType == 3)
                target =
                    static_cast<CEntity*>(ExtGetPed(targetRef));
            else
                target = static_cast<CEntity*>(
                    ExtGetObject(targetRef));
        }
    }
    return new Self(vehicle, target);
}
