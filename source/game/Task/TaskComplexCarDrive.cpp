#include "TaskComplexCarDrive.h"

#include <cstdlib>
#include <cstring>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Field offsets reached
// by raw access: ped +0x18 matrix ptr (position at
// matrix+0x30, else ped+0x08), ped +0x585 bit0 in vehicle,
// ped +0x708 vehicle ptr; vehicle +0x4E9/+0x4EA/+0x500 the
// driving-mode/mission/cruise bytes saved by SetUpCar and
// restored by the dtor (names INFERENSI from the m_orig*
// fields), vehicle +0x734 base vehicle type (9 skips the
// upside-down check in CreateFirstSubTask).

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void ExtTaskComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
void ExtCreateCarAndGetInCtor(void* self, const CVector& pos,
                              int32 model)
    asm("_ZN28CTaskSimpleCreateCarAndGetInC1ERK7CVectori");
void* ExtGetWanderTaskByPedType(const void* ped)
    asm("_ZN18CTaskComplexWander22GetWanderTaskByPedTypeERK4CPed");
// Non-static: the original passes a fresh, uninitialised
// 0x30-byte CUpsideDownCarCheck temp on the stack as this
// (TERAMATI); the result is a Bool8 tested as a byte.
uint8 ExtIsCarUpsideDown(void* check, const void* vehicle)
    asm("_ZN19CUpsideDownCarCheck15IsCarUpsideDownEPK8CVehicle");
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
// Weak: resolved from the original binary at integration; host
// tests link with these null instead of stubbing vtables.
extern char vtEnterCar[] asm("_ZTV20CTaskComplexEnterCar")
    __attribute__((weak));
extern char vtEnterCarAsDriver[]
    asm("_ZTV28CTaskComplexEnterCarAsDriver")
    __attribute__((weak));
extern char vtEnterCarAsPassenger[]
    asm("_ZTV31CTaskComplexEnterCarAsPassenger")
    __attribute__((weak));
extern char vtEnterAnyCarAsDriver[]
    asm("_ZTV31CTaskComplexEnterAnyCarAsDriver")
    __attribute__((weak));
extern char vtLeaveAnyCar[] asm("_ZTV23CTaskComplexLeaveAnyCar")
    __attribute__((weak));
extern char vtSimpleCarDrive[] asm("_ZTV19CTaskSimpleCarDrive")
    __attribute__((weak));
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

bool PedInVehicle(const CPed* ped) {
    return (At<uint8>(ped, 0x585) & 1) != 0;
}
CVehicle* PedVehicle(const CPed* ped) {
    return At<CVehicle*>(ped, 0x708);
}
const CVector& PedPos(const CPed* ped) {
    void* matrix = At<void*>(ped, 0x18);
    const uint8* base = matrix
        ? static_cast<const uint8*>(matrix) + 0x30
        : reinterpret_cast<const uint8*>(ped) + 0x8;
    return *reinterpret_cast<const CVector*>(base);
}

// Inline CTaskComplexEnterCar ctor (0x70) followed by the
// AsDriver/AsPassenger vtable swap, exactly as the original
// emits it: the flag byte at 0x20 keeps its high nibble from
// the allocation, and the passenger path stores 0 over
// 0x2C..0x2F after the wider zeroing already cleared it.
CTask* MakeEnterCar(CVehicle* vehicle, bool asDriver) {
    void* task = ExtTaskNew(0x70);
    ExtTaskComplexCtor(task);
    At<void*>(task, 0) = vtEnterCar + 0x10;
    At<CVehicle*>(task, 0x18) = vehicle;
    uint8 flags = At<uint8>(task, 0x20) & 0xF0;
    if (asDriver)
        flags |= 1;
    At<uint8>(task, 0x20) = flags;
    std::memset(static_cast<uint8*>(task) + 0x24, 0, 0x10);
    At<int32>(task, 0x34) = 6;
    At<int16>(task, 0x38) = 0;
    At<void*>(task, 0x48) = nullptr;
    At<uint8>(task, 0x50) = 0;
    At<void*>(task, 0x58) = nullptr;
    At<uint8>(task, 0x60) = 0;
    At<float>(task, 0x64) = -1.0f;
    if (vehicle)
        ExtRegisterReference(vehicle,
                             &At<void*>(task, 0x18));
    if (asDriver) {
        At<void*>(task, 0) = vtEnterCarAsDriver + 0x10;
    } else {
        At<int32>(task, 0x2C) = 0;
        At<void*>(task, 0) = vtEnterCarAsPassenger + 0x10;
    }
    return static_cast<CTask*>(task);
}

// Inline CTaskSimpleCarDrive ctor (vehicle, nullptr utility,
// driveAnyCar false), 0x78. The flag byte at 0x70 is masked
// twice (keep bits 0,1,6,7 and set bit3, then clear bits
// 0,1), so bits 6-7 stay allocation garbage (quirk).
CTask* MakeSimpleCarDrive(CVehicle* vehicle) {
    void* task = ExtTaskNew(0x78);
    ExtTaskSimpleCtor(task);
    At<void*>(task, 0) = vtSimpleCarDrive + 0x10;
    At<CVehicle*>(task, 0x10) = vehicle;
    uint8 flags = (At<uint8>(task, 0x70) & 0xC3) | 0x8;
    At<void*>(task, 0x18) = nullptr;
    std::memset(static_cast<uint8*>(task) + 0x20, 0, 0x10);
    At<int16>(task, 0x30) = 0;
    At<void*>(task, 0x50) = nullptr;
    std::memset(static_cast<uint8*>(task) + 0x60, 0, 0xE);
    At<uint8>(task, 0x70) = flags;
    if (vehicle) {
        ExtRegisterReference(vehicle,
                             &At<void*>(task, 0x10));
        flags = At<uint8>(task, 0x70);
    }
    At<int32>(task, 0x58) = 0;
    At<uint8>(task, 0x70) = flags & 0xFC;
    At<int32>(task, 0x34) = -1;
    At<void*>(task, 0x50) = nullptr;
    return static_cast<CTask*>(task);
}

CTask* MakeLeaveAnyCar() {
    void* task = ExtTaskNew(0x20);
    ExtTaskComplexCtor(task);
    At<void*>(task, 0) = vtLeaveAnyCar + 0x10;
    At<int32>(task, 0x18) = 0;
    At<int16>(task, 0x1C) = 1; // bytes 0x1E..0x1F stay garbage
    return static_cast<CTask*>(task);
}

CTask* MakeEnterAnyCarAsDriver() {
    void* task = ExtTaskNew(0x18);
    ExtTaskComplexCtor(task);
    At<void*>(task, 0) = vtEnterAnyCarAsDriver + 0x10;
    return static_cast<CTask*>(task);
}

CTask* MakeCreateCarAndGetIn(const CPed* ped, int32 model) {
    void* task = ExtTaskNew(0x40);
    ExtCreateCarAndGetInCtor(task, PedPos(ped), model);
    return static_cast<CTask*>(task);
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

CTaskComplexCarDrive::CTaskComplexCarDrive(CVehicle* vehicle,
                                           float cruiseSpeed,
                                           int32 desiredCarModel,
                                           int32 drivingStyle)
    : m_pVehicle(vehicle),
      m_fCruiseSpeed(cruiseSpeed),
      m_iDesiredCarModel(desiredCarModel),
      m_iDrivingStyle(drivingStyle),
      m_bAsDriver(true),
      m_bIsCarSetUp(false) {
    if (m_pVehicle)
        ExtRegisterReference(m_pVehicle,
                             reinterpret_cast<void**>(
                                 &m_pVehicle));
}

CTaskComplexCarDrive::CTaskComplexCarDrive(CVehicle* vehicle)
    : m_pVehicle(vehicle),
      m_fCruiseSpeed(0.0f),
      m_iDesiredCarModel(-1),
      m_iDrivingStyle(0),
      m_bAsDriver(true),
      m_bIsCarSetUp(false) {
    if (m_pVehicle)
        ExtRegisterReference(m_pVehicle,
                             reinterpret_cast<void**>(
                                 &m_pVehicle));
}

CTaskComplexCarDrive::~CTaskComplexCarDrive() {
    if (m_pVehicle) {
        if (m_bIsCarSetUp) {
            At<int8>(m_pVehicle, 0x4E9) = m_origDrivingMode;
            At<int8>(m_pVehicle, 0x4EA) = m_origMission;
            At<uint8>(m_pVehicle, 0x500) = m_origCruiseSpeed;
        }
        // The original reloads m_pVehicle and re-tests it
        // before cleaning up (quirk, no observable change).
        if (m_pVehicle)
            ExtCleanUpOldReference(
                m_pVehicle,
                reinterpret_cast<void**>(&m_pVehicle));
    }
}

CTask* CTaskComplexCarDrive::Clone() const {
    auto* task = new CTaskComplexCarDrive(
        m_pVehicle, m_fCruiseSpeed, m_iDesiredCarModel,
        m_iDrivingStyle);
    task->m_bAsDriver = m_bAsDriver;
    return task;
}

int32 CTaskComplexCarDrive::GetTaskType() const {
    return 725;
}

void CTaskComplexCarDrive::SetUpCar() const {
    // No null check on m_pVehicle in the original.
    auto* self = const_cast<CTaskComplexCarDrive*>(this);
    self->m_origDrivingMode = At<int8>(m_pVehicle, 0x4E9);
    self->m_origMission = At<int8>(m_pVehicle, 0x4EA);
    self->m_bIsCarSetUp = true;
    self->m_origCruiseSpeed = At<uint8>(m_pVehicle, 0x500);
}

CTask* CTaskComplexCarDrive::CreateSubTaskCannotGetInCar(
    CPed*) const {
    return nullptr;
}

CTask* CTaskComplexCarDrive::Drive(CPed*) {
    return m_pSubTask;
}

CTask* CTaskComplexCarDrive::CreateSubTask(int32 type,
                                           CPed* ped) const {
    switch (type) {
    case 700:
        return MakeEnterCar(m_pVehicle, false);
    case 701:
        return MakeEnterCar(m_pVehicle, true);
    case 709:
        SetUpCar();
        return MakeSimpleCarDrive(m_pVehicle);
    case 714:
        return MakeLeaveAnyCar();
    case 717:
        return MakeEnterAnyCarAsDriver();
    case 832:
        return MakeCreateCarAndGetIn(ped, m_iDesiredCarModel);
    case 912:
        return static_cast<CTask*>(
            ExtGetWanderTaskByPedType(ped));
    default:
        return nullptr;
    }
}

CTask* CTaskComplexCarDrive::CreateNextSubTask(CPed* ped) {
    // No null check on m_pSubTask in the original.
    const int32 type = m_pSubTask->GetTaskType();
    switch (type) {
    case 700:
        if (PedInVehicle(ped) && PedVehicle(ped)) {
            SetUpCar();
            return MakeSimpleCarDrive(m_pVehicle);
        }
        return nullptr;
    case 701:
        if (PedInVehicle(ped) && PedVehicle(ped)) {
            SetUpCar();
            return MakeSimpleCarDrive(m_pVehicle);
        }
        return MakeEnterAnyCarAsDriver();
    case 709:
        return CreateFirstSubTask(ped);
    case 714:
        if (!m_pVehicle)
            return m_bAsDriver ? MakeEnterAnyCarAsDriver()
                               : nullptr;
        return MakeEnterCar(m_pVehicle, m_bAsDriver);
    case 717:
        if (PedInVehicle(ped) && PedVehicle(ped)) {
            if (m_pVehicle)
                ExtCleanUpOldReference(
                    m_pVehicle,
                    reinterpret_cast<void**>(&m_pVehicle));
            m_pVehicle = PedVehicle(ped);
            ExtRegisterReference(
                m_pVehicle,
                reinterpret_cast<void**>(&m_pVehicle));
            SetUpCar();
            return MakeSimpleCarDrive(m_pVehicle);
        }
        if (m_iDesiredCarModel < 0)
            return CreateSubTaskCannotGetInCar(ped);
        return MakeCreateCarAndGetIn(ped, m_iDesiredCarModel);
    case 832:
        if (PedVehicle(ped) && PedInVehicle(ped)) {
            // Old reference deliberately not cleaned up.
            m_pVehicle = PedVehicle(ped);
            ExtRegisterReference(
                m_pVehicle,
                reinterpret_cast<void**>(&m_pVehicle));
            SetUpCar();
            return MakeSimpleCarDrive(m_pVehicle);
        }
        return CreateSubTaskCannotGetInCar(ped);
    default:
        return nullptr;
    }
}

CTask* CTaskComplexCarDrive::CreateFirstSubTask(CPed* ped) {
    CVehicle* pedVehicle = PedVehicle(ped);
    if (m_pVehicle) {
        if (pedVehicle && PedInVehicle(ped)) {
            if (pedVehicle == m_pVehicle) {
                SetUpCar();
                return MakeSimpleCarDrive(m_pVehicle);
            }
            return MakeLeaveAnyCar();
        }
        if (At<int32>(m_pVehicle, 0x734) == 9)
            return MakeEnterCar(m_pVehicle, m_bAsDriver);
        alignas(8) uint8 upsideDownCheck[0x30];
        if (ExtIsCarUpsideDown(upsideDownCheck, m_pVehicle)) {
            if (m_bAsDriver)
                return CreateSubTask(717, ped);
            return nullptr;
        }
        return CreateSubTask(m_bAsDriver ? 701 : 700, ped);
    }
    if (pedVehicle && PedInVehicle(ped)) {
        m_pVehicle = pedVehicle;
        ExtRegisterReference(
            m_pVehicle, reinterpret_cast<void**>(&m_pVehicle));
        SetUpCar();
        return MakeSimpleCarDrive(m_pVehicle);
    }
    if (m_bAsDriver)
        return MakeEnterAnyCarAsDriver();
    return nullptr;
}

CTask* CTaskComplexCarDrive::ControlSubTask(CPed* ped) {
    if (PedVehicle(ped) && PedInVehicle(ped)) {
        // No null check on m_pSubTask in the original.
        const int32 type = m_pSubTask->GetTaskType();
        if (type == 918) {
            // The original re-tests ped+0x585 bit0 here,
            // which the outer check already established
            // (quirk, kept as the same read).
            if (PedVehicle(ped) && PedInVehicle(ped)) {
                // Old reference deliberately not cleaned up.
                m_pVehicle = PedVehicle(ped);
                ExtRegisterReference(
                    m_pVehicle,
                    reinterpret_cast<void**>(&m_pVehicle));
                SetUpCar();
                return MakeSimpleCarDrive(m_pVehicle);
            }
        } else if (type == 709) {
            return Drive(ped);
        }
    }
    return m_pSubTask;
}

void CTaskComplexCarDrive::Serialize() {
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() != 725) {
        ExtClassSerializeError(725, GetTaskType());
        return;
    }
    SaveValue<int32>(m_pVehicle
                         ? ExtGetPoolVehicleRef(m_pVehicle)
                         : -1);
    SaveValue<float>(m_fCruiseSpeed);
    SaveValue<int32>(m_iDesiredCarModel);
    SaveValue<int32>(m_iDrivingStyle);
}

CTask* CTaskComplexCarDrive::CreateTask() {
    const int32 ref = LoadValue<int32>();
    CVehicle* vehicle = ref == -1
        ? nullptr
        : static_cast<CVehicle*>(ExtGetVehicle(ref));
    const float cruiseSpeed = LoadValue<float>();
    const int32 desiredCarModel = LoadValue<int32>();
    const int32 drivingStyle = LoadValue<int32>();
    return new CTaskComplexCarDrive(vehicle, cruiseSpeed,
                                    desiredCarModel,
                                    drivingStyle);
}
