#include "TaskComplexCarDriveWander.h"

#include <cstdlib>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Vehicle fields reached
// by raw access (names from the canonical Vehicle.h/Entity.h
// layouts at the same offsets): +0x5A CEntityInfo byte
// (nType low 3 bits, nStatus high 5), AutoPilot at +0x4C0
// with LastTimeNotStuck +0x4DC, DrivingMode +0x4E9, Mission
// +0x4EA, ActualSpeed +0x4F8, CruiseSpeed +0x500, and the
// m_nVehicleFlags qword at +0x568 (bit 4 bEngineOn, bit 41
// bEngineBroken).

namespace {

extern "C" {
void ExtJoinCarWithRoadSystem(void* vehicle)
    asm("_ZN8CCarCtrl21JoinCarWithRoadSystemEP8CVehicle");
void* ExtGetWanderTaskByPedType(const void* ped)
    asm("_ZN18CTaskComplexWander22GetWanderTaskByPedTypeERK4CPed");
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
extern bool carIsBeingCreated
    asm("_ZN8CCarCtrl18bCarIsBeingCreatedE");
extern uint32 timerMs
    asm("_ZN6CTimer22m_snTimeInMillisecondsE");
} // extern "C"

template <typename T>
T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}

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

CTaskComplexCarDriveWander::CTaskComplexCarDriveWander(
    CVehicle* vehicle, int32 drivingStyle, float cruiseSpeed)
    : CTaskComplexCarDrive(vehicle, cruiseSpeed, -1,
                           drivingStyle) {}

CTaskComplexCarDriveWander::~CTaskComplexCarDriveWander() =
    default;

CTask* CTaskComplexCarDriveWander::Clone() const {
    // m_bAsDriver/m_iDesiredCarModel/m_orig* are not copied;
    // the ctor resets them (quirk, TERAMATI).
    return new CTaskComplexCarDriveWander(m_pVehicle,
                                          m_iDrivingStyle,
                                          m_fCruiseSpeed);
}

int32 CTaskComplexCarDriveWander::GetTaskType() const {
    return 711;
}

void CTaskComplexCarDriveWander::SetUpCar() const {
    // No null check on m_pVehicle in the original.
    auto* self = const_cast<CTaskComplexCarDriveWander*>(this);
    self->m_origDrivingMode = At<int8>(m_pVehicle, 0x4E9);
    self->m_origMission = At<int8>(m_pVehicle, 0x4EA);
    const uint8 origCruiseSpeed = At<uint8>(m_pVehicle, 0x500);
    self->m_bIsCarSetUp = true;
    self->m_origCruiseSpeed = origCruiseSpeed;
    if (!carIsBeingCreated) {
        ExtJoinCarWithRoadSystem(m_pVehicle);
        // CEntityInfo: keep nType, set nStatus to 3.
        At<uint8>(m_pVehicle, 0x5A) =
            static_cast<uint8>((At<uint8>(m_pVehicle, 0x5A) &
                                0x07) |
                               0x18);
        At<uint8>(m_pVehicle, 0x4EA) = 1; // Mission
        At<uint8>(m_pVehicle, 0x500) = static_cast<uint8>(
            static_cast<int32>(m_fCruiseSpeed)); // CruiseSpeed
        At<float>(m_pVehicle, 0x4F8) = static_cast<float>(
            At<uint8>(m_pVehicle, 0x500)); // ActualSpeed
        At<uint8>(m_pVehicle, 0x4E9) =
            static_cast<uint8>(m_iDrivingStyle); // DrivingMode
    }
    // bEngineOn (bit 4) = !bEngineBroken (bit 41); every
    // other flag bit is preserved.
    uint64& flags = At<uint64>(m_pVehicle, 0x568);
    if (flags & (uint64{1} << 41))
        flags &= ~(uint64{1} << 4);
    else
        flags |= uint64{1} << 4;
    At<uint32>(m_pVehicle, 0x4DC) = timerMs; // LastTimeNotStuck
}

CTask* CTaskComplexCarDriveWander::CreateSubTaskCannotGetInCar(
    CPed* ped) const {
    return static_cast<CTask*>(ExtGetWanderTaskByPedType(ped));
}

void CTaskComplexCarDriveWander::Serialize() {
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() != 711) {
        ExtClassSerializeError(711, GetTaskType());
        return;
    }
    // No null check: GettPoolVehicleRef returns -1 for null.
    SaveValue<int32>(ExtGetPoolVehicleRef(m_pVehicle));
    SaveValue<int32>(m_iDrivingStyle);
    SaveValue<float>(m_fCruiseSpeed);
}

CTask* CTaskComplexCarDriveWander::CreateTask() {
    const int32 ref = LoadValue<int32>();
    CVehicle* vehicle = ref == -1
        ? nullptr
        : static_cast<CVehicle*>(ExtGetVehicle(ref));
    const int32 drivingStyle = LoadValue<int32>();
    // Loaded from the stream and then ignored in the
    // original (quirk, TERAMATI): the cruise speed passed
    // to the ctor is (float)drivingStyle, not this value.
    const int32 ignoredCruiseSpeed = LoadValue<int32>();
    (void)ignoredCruiseSpeed;
    return new CTaskComplexCarDriveWander(
        vehicle, drivingStyle,
        static_cast<float>(drivingStyle));
}
