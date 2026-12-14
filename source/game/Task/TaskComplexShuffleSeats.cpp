#include "TaskComplexShuffleSeats.h"

#include <cstdlib>
#include <new>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Raw field offsets:
// ped +0x18 matrix ptr (position at matrix+0x30, else ped
// +0x08), +0x28 flag qword (bit 0 set when finishing),
// +0x585 byte (bit 0 = in vehicle, INFERENSI), +0x708 vehicle
// ptr; vehicle +0x5A0 driver, +0x5A8/+0x5B0/+0x5B8 passengers
// (passenger array indexed from +0x5A8 by the computed index,
// unchecked — quirk kept).

namespace {

struct Vec3 {
    float x, y, z;
};

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
void ExtRemovePassenger(void* vehicle, void* ped)
    asm("_ZN8CVehicle15RemovePassengerEP4CPed");
void ExtRemoveDriver(void* vehicle, bool b)
    asm("_ZN8CVehicle12RemoveDriverEb");
int32 ExtComputeTargetDoorToExit(const void* vehicle,
                                 const void* ped)
    asm("_ZN13CCarEnterExit23ComputeTargetDoorToExitERK8CVehicleRK4CPed");
int32 ExtComputePassengerIndex(const void* vehicle, int32 door)
    asm("_ZN13CCarEnterExit32ComputePassengerIndexFromCarDoorERK8CVehiclei");
bool ExtIsVehicleHealthy(const void* vehicle)
    asm("_ZN13CCarEnterExit16IsVehicleHealthyERK8CVehicle");
bool ExtIsPedHealthy(const void* ped)
    asm("_ZN13CCarEnterExit12IsPedHealthyERK4CPed");
Vec3 ExtGetPositionToOpenCarDoor(const void* vehicle, int32 door)
    asm("_ZN13CCarEnterExit24GetPositionToOpenCarDoorERK8CVehiclei");
int32 ExtGetVehicleRef(void* vehicle)
    asm("_Z18GettPoolVehicleRefP8CVehicle");
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");
extern uint8 useDataFence asm("UseDataFence");

// Subtask/utility constructors (unmapped in the ledger).
void ExtCarShuffleCtor(void* self, void* vehicle, int32 door,
                       void* lineUp)
    asm("_ZN21CTaskSimpleCarShuffleC1EP8CVehiclei"
        "P28CTaskUtilityLineUpPedWithCar");
void ExtSetPedInAsDriverCtor(void* self, void* vehicle,
                             void* lineUp)
    asm("_ZN30CTaskSimpleCarSetPedInAsDriverC1EP8CVehicle"
        "P28CTaskUtilityLineUpPedWithCar");
void ExtSetPedInAsPassengerCtor(void* self, void* vehicle,
                                int32 door, void* lineUp)
    asm("_ZN33CTaskSimpleCarSetPedInAsPassengerC1EP8CVehiclei"
        "P28CTaskUtilityLineUpPedWithCar");
void ExtSetPedOutCtor(void* self, void* vehicle, int32 door,
                      bool sensible)
    asm("_ZN23CTaskSimpleCarSetPedOutC1EP8CVehicleib");
void ExtLineUpCtor(void* self, const void* vec, int32 a, int32 b,
                   int32 door)
    asm("_ZN28CTaskUtilityLineUpPedWithCarC1ERK7CVectoriii");
void ExtLineUpDtor(void* self)
    asm("_ZN28CTaskUtilityLineUpPedWithCarD1Ev");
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

using Self = CTaskComplexShuffleSeats;

template <typename T>
void SaveValue(T value) {
    if (useDataFence)
        ExtAddDataFence();
    void* buf = std::malloc(sizeof(T));
    *static_cast<T*>(buf) = value;
    ExtSaveData(buf, static_cast<int32>(sizeof(T)));
    std::free(buf);
}

CTask* MakeCarShuffle(const Self* self) {
    void* task = ExtTaskNew(0x38);
    ExtCarShuffleCtor(task, self->m_pTargetVehicle,
                      self->m_iStartDoor,
                      self->m_pTaskUtilityLineUpPedWithCar);
    return static_cast<CTask*>(task);
}
CTask* MakeSetPedInAsDriver(const Self* self) {
    void* task = ExtTaskNew(0x38);
    ExtSetPedInAsDriverCtor(task, self->m_pTargetVehicle,
                            self->m_pTaskUtilityLineUpPedWithCar);
    return static_cast<CTask*>(task);
}
CTask* MakeSetPedInAsPassenger(const Self* self) {
    void* task = ExtTaskNew(0x40);
    ExtSetPedInAsPassengerCtor(task, self->m_pTargetVehicle,
                               self->m_iDestinationDoor,
                               self->m_pTaskUtilityLineUpPedWithCar);
    return static_cast<CTask*>(task);
}
// Door is computed from the ped's current vehicle, but the
// vehicle handed to the ctor is reloaded from the ped after
// the allocation (TERAMATI). Ped is dereferenced unchecked.
CTask* MakeSetPedOut(CPed* ped) {
    const int32 door =
        ExtComputeTargetDoorToExit(At<void*>(ped, 0x708), ped);
    void* task = ExtTaskNew(0x28);
    ExtSetPedOutCtor(task, At<void*>(ped, 0x708), door, true);
    return static_cast<CTask*>(task);
}
// Shared tail of the finished paths: unless the ped is null
// or already flagged in-vehicle (byte +0x585 bit 0,
// INFERENSI), set bit 0 of the flag qword at +0x28.
CTask* FinishPed(CPed* ped) {
    if (ped && !(At<uint8>(ped, 0x585) & 0x1))
        At<uint64>(ped, 0x28) |= 0x1;
    return nullptr;
}

} // namespace

Self::CTaskComplexShuffleSeats(CVehicle* vehicle)
    : m_pTargetVehicle(vehicle),
      m_pTaskUtilityLineUpPedWithCar(nullptr),
      m_bIsAborting(false) {
    // m_iStartDoor/m_iDestinationDoor/m_vTargetDoorPos are
    // deliberately left uninitialised (quirk, TERAMATI).
    if (m_pTargetVehicle)
        ExtRegisterReference(
            m_pTargetVehicle,
            reinterpret_cast<void**>(&m_pTargetVehicle));
}

Self::~CTaskComplexShuffleSeats() {
    if (m_pTargetVehicle)
        ExtCleanUpOldReference(
            m_pTargetVehicle,
            reinterpret_cast<void**>(&m_pTargetVehicle));
    if (m_pTaskUtilityLineUpPedWithCar) {
        ExtLineUpDtor(m_pTaskUtilityLineUpPedWithCar);
        ::operator delete(m_pTaskUtilityLineUpPedWithCar);
    }
}

CTask* Self::Clone() const {
    return new Self(m_pTargetVehicle);
}

int32 Self::GetTaskType() const {
    return 720;
}

bool Self::MakeAbortable(CPed* ped, int32 priority,
                         const CEvent* event) {
    if (priority != 2)
        return false;
    return m_pSubTask->MakeAbortable(ped, priority, event);
}

CTask* Self::CreateSubTask(int32 type, CPed* ped) {
    switch (type) {
    case 808:
        return MakeCarShuffle(this);
    case 811:
        if (At<void*>(m_pTargetVehicle, 0x5A0) == ped)
            ExtRemoveDriver(m_pTargetVehicle, true);
        else
            ExtRemovePassenger(m_pTargetVehicle, ped);
        return MakeSetPedInAsPassenger(this);
    case 812:
        ExtRemovePassenger(m_pTargetVehicle, ped);
        return MakeSetPedInAsDriver(this);
    case 816:
        return MakeSetPedOut(ped);
    case 1302:
        return FinishPed(ped);
    default: // 809, 810, 813, 814, 815 and everything else
        return nullptr;
    }
}

CTask* Self::CreateNextSubTask(CPed* ped) {
    // The aborting byte is read before GetTaskType() is
    // called (TERAMATI).
    const bool aborting = m_bIsAborting;
    const int32 type = m_pSubTask->GetTaskType();
    if (aborting) {
        switch (type) {
        case 808:
        case 811:
        case 812:
            return MakeSetPedOut(ped);
        case 816:
        case 200:
            return FinishPed(ped);
        default:
            return nullptr;
        }
    }
    switch (type) {
    case 808: {
        // Destination is the opposite door; a start door
        // outside 8..11 keeps the (possibly uninitialised)
        // destination as-is (quirk, TERAMATI).
        static const int32 kOpposite[4] = {10, 11, 8, 9};
        if (static_cast<uint32>(m_iStartDoor - 8) < 4)
            m_iDestinationDoor = kOpposite[m_iStartDoor - 8];
        if (m_iDestinationDoor == 10) {
            if (At<void*>(m_pTargetVehicle, 0x5A0))
                return FinishPed(ped);
            ExtRemovePassenger(m_pTargetVehicle, ped);
            return MakeSetPedInAsDriver(this);
        }
        const int32 index = ExtComputePassengerIndex(
            m_pTargetVehicle, m_iDestinationDoor);
        void* passenger = At<void*>(
            static_cast<uint8*>(static_cast<void*>(m_pTargetVehicle)) +
                index * 8,
            0x5A8);
        return CreateSubTask(passenger ? 1302 : 811, ped);
    }
    case 811:
    case 812:
    case 816:
    case 200:
        return FinishPed(ped);
    default:
        return nullptr;
    }
}

CTask* Self::CreateFirstSubTask(CPed* ped) {
    if (!m_pTargetVehicle ||
        !ExtIsVehicleHealthy(m_pTargetVehicle) ||
        !ExtIsPedHealthy(ped))
        return nullptr;
    CreateTaskUtilityLineUpPedWithCar(ped);
    return MakeCarShuffle(this);
}

void Self::CreateTaskUtilityLineUpPedWithCar(CPed* ped) {
    // Seat the ped occupies decides the start door; a ped in
    // none of the first three seats gets 11 unchecked.
    int32 startDoor;
    if (At<void*>(m_pTargetVehicle, 0x5A0) == ped)
        startDoor = 10;
    else if (At<void*>(m_pTargetVehicle, 0x5A8) == ped)
        startDoor = 8;
    else
        startDoor =
            At<void*>(m_pTargetVehicle, 0x5B0) == ped ? 9 : 11;
    m_iStartDoor = startDoor;
    const Vec3 doorPos =
        ExtGetPositionToOpenCarDoor(m_pTargetVehicle, startDoor);
    const void* matrix = At<void*>(ped, 0x18);
    const uint8* pedPos = matrix
        ? static_cast<const uint8*>(matrix) + 0x30
        : static_cast<const uint8*>(static_cast<const void*>(ped)) +
              0x8;
    const Vec3 offset{doorPos.x - At<float>(pedPos, 0x0),
                      doorPos.y - At<float>(pedPos, 0x4),
                      doorPos.z - At<float>(pedPos, 0x8)};
    void* lineUp = ::operator new(0x1C);
    ExtLineUpCtor(lineUp, &offset, 600, 0, m_iStartDoor);
    // Any previous utility is leaked (quirk, TERAMATI).
    m_pTaskUtilityLineUpPedWithCar =
        static_cast<CTaskUtilityLineUpPedWithCar*>(lineUp);
}

CTask* Self::ControlSubTask(CPed* ped) {
    // Result deliberately discarded (quirk, TERAMATI).
    (void)m_pSubTask->GetTaskType();
    if (m_pTargetVehicle &&
        ExtIsVehicleHealthy(m_pTargetVehicle) &&
        ExtIsPedHealthy(ped))
        return m_pSubTask;
    m_bIsAborting = true;
    m_pSubTask->MakeAbortable(ped, 0, nullptr);
    return m_pSubTask;
}

void Self::Serialize() {
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() != 720) {
        ExtClassSerializeError(720, GetTaskType());
        return;
    }
    SaveValue<int32>(m_pTargetVehicle
                         ? ExtGetVehicleRef(m_pTargetVehicle)
                         : -1);
}
