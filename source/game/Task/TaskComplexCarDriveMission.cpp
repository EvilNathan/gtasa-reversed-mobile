#include "TaskComplexCarDriveMission.h"

#include <cstdlib>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Vehicle fields reached
// by raw access (names from the canonical Vehicle.h/Entity.h
// layouts at the same offsets, as in the Wander sibling):
// +0x5A CEntityInfo byte (nType low 3 bits, nStatus high 5),
// AutoPilot at +0x4C0 with LastTimeNotStuck +0x4DC,
// DrivingMode +0x4E9, Mission +0x4EA, ActualSpeed +0x4F8,
// CruiseSpeed +0x500, target entity slot +0x550 (name
// INFERENSI from the value stored), and the m_nVehicleFlags
// qword at +0x568 (bit 4 bEngineOn, bit 41 bEngineBroken).

namespace {

extern "C" {
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
void ExtJoinCarWithRoadSystem(void* vehicle)
    asm("_ZN8CCarCtrl21JoinCarWithRoadSystemEP8CVehicle");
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
extern uint32 timerMs
    asm("_ZN6CTimer22m_snTimeInMillisecondsE");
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

CTaskComplexCarDriveMission::CTaskComplexCarDriveMission(
    CVehicle* vehicle, CEntity* targetEntity, int32 mission,
    int32 drivingStyle, float cruiseSpeed)
    : CTaskComplexCarDrive(vehicle, cruiseSpeed, -1,
                           drivingStyle),
      m_pTargetEntity(targetEntity),
      m_iMission(mission) {
    if (m_pTargetEntity)
        ExtRegisterReference(
            m_pTargetEntity,
            reinterpret_cast<void**>(&m_pTargetEntity));
}

CTaskComplexCarDriveMission::~CTaskComplexCarDriveMission() {
    // Target cleanup runs before the CarDrive base dtor
    // restores the saved vehicle bytes (TERAMATI).
    if (m_pTargetEntity)
        ExtCleanUpOldReference(
            m_pTargetEntity,
            reinterpret_cast<void**>(&m_pTargetEntity));
}

CTask* CTaskComplexCarDriveMission::Clone() const {
    // m_bAsDriver/m_iDesiredCarModel/m_orig* are not copied;
    // the ctor resets them (quirk, TERAMATI).
    return new CTaskComplexCarDriveMission(
        m_pVehicle, m_pTargetEntity, m_iMission,
        m_iDrivingStyle, m_fCruiseSpeed);
}

int32 CTaskComplexCarDriveMission::GetTaskType() const {
    return 724;
}

void CTaskComplexCarDriveMission::SetUpCar() const {
    // No null check on m_pVehicle in the original.
    auto* self = const_cast<CTaskComplexCarDriveMission*>(this);
    self->m_origDrivingMode = At<int8>(m_pVehicle, 0x4E9);
    self->m_origMission = At<int8>(m_pVehicle, 0x4EA);
    const uint8 origCruiseSpeed = At<uint8>(m_pVehicle, 0x500);
    self->m_bIsCarSetUp = true;
    self->m_origCruiseSpeed = origCruiseSpeed;
    ExtJoinCarWithRoadSystem(m_pVehicle);
    // CEntityInfo: keep nType, set nStatus to 3.
    At<uint8>(m_pVehicle, 0x5A) =
        static_cast<uint8>((At<uint8>(m_pVehicle, 0x5A) & 0x07) |
                           0x18);
    At<uint8>(m_pVehicle, 0x4EA) =
        static_cast<uint8>(m_iMission); // Mission
    At<uint8>(m_pVehicle, 0x500) = static_cast<uint8>(
        static_cast<int32>(m_fCruiseSpeed)); // CruiseSpeed
    At<float>(m_pVehicle, 0x4F8) = static_cast<float>(
        At<uint8>(m_pVehicle, 0x500)); // ActualSpeed
    At<uint8>(m_pVehicle, 0x4E9) =
        static_cast<uint8>(m_iDrivingStyle); // DrivingMode
    At<CEntity*>(m_pVehicle, 0x550) = m_pTargetEntity;
    At<uint32>(m_pVehicle, 0x4DC) = timerMs; // LastTimeNotStuck
    if (m_pTargetEntity)
        ExtRegisterReference(
            m_pTargetEntity,
            &At<void*>(m_pVehicle, 0x550));
    // bEngineOn (bit 4) = !bEngineBroken (bit 41); every
    // other flag bit is preserved.
    uint64& flags = At<uint64>(m_pVehicle, 0x568);
    if (flags & (uint64{1} << 41))
        flags &= ~(uint64{1} << 4);
    else
        flags |= uint64{1} << 4;
}

void CTaskComplexCarDriveMission::Serialize() {
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() != 724) {
        ExtClassSerializeError(724, GetTaskType());
        return;
    }
    // Called even for a null vehicle (that helper returns -1
    // for null, as noted in the Wander sibling).
    SaveValue<int32>(ExtGetPoolVehicleRef(m_pVehicle));
    if (!m_pTargetEntity) {
        SaveValue<int32>(0);
    } else {
        // CEntityInfo nType, low 3 bits of the byte at +0x5A.
        SaveValue<int32>(At<uint8>(m_pTargetEntity, 0x5A) & 0x07);
        // The original re-reads the type byte for the switch.
        switch (At<uint8>(m_pTargetEntity, 0x5A) & 0x07) {
        case 2: // vehicle
            SaveValue<int32>(
                ExtGetPoolVehicleRef(m_pTargetEntity));
            break;
        case 3: // ped
            SaveValue<int32>(ExtGetPoolPedRef(m_pTargetEntity));
            break;
        case 4: // object
            SaveValue<int32>(ExtGetPoolObjRef(m_pTargetEntity));
            break;
        default:
            // No ref saved for any other type (quirk).
            break;
        }
    }
    SaveValue<int32>(m_iMission);
}

CTask* CTaskComplexCarDriveMission::CreateTask() {
    const int32 vehicleRef = LoadValue<int32>();
    CVehicle* vehicle =
        vehicleRef == -1
            ? nullptr
            : static_cast<CVehicle*>(ExtGetVehicle(vehicleRef));
    const int32 targetType = LoadValue<int32>();
    CEntity* targetEntity = nullptr;
    if (targetType == 2 || targetType == 3 || targetType == 4) {
        const int32 targetRef = LoadValue<int32>();
        if (targetRef != -1) {
            if (targetType == 2)
                targetEntity = static_cast<CEntity*>(
                    ExtGetVehicle(targetRef));
            else if (targetType == 3)
                targetEntity =
                    static_cast<CEntity*>(ExtGetPed(targetRef));
            else
                targetEntity = static_cast<CEntity*>(
                    ExtGetObject(targetRef));
        }
    }
    const int32 mission = LoadValue<int32>();
    // Driving style and cruise speed are not in the stream;
    // a loaded task always uses 0 / 10.0f (quirk, TERAMATI).
    return new CTaskComplexCarDriveMission(vehicle, targetEntity,
                                           mission, 0, 10.0f);
}
