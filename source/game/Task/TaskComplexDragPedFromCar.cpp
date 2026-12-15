#include "TaskComplexDragPedFromCar.h"

#include <cstdlib>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Raw field offsets:
// target ped +0x585 flag byte (bit 0 = in vehicle,
// INFERENSI, same byte the base EnterCar code reads),
// +0x708 vehicle ptr; vehicle +0x4A8 handling ptr (byte
// +0xCD bit 1), +0x5A0 driver ptr, +0x734/+0x738
// vehicle-type ints (9 / 2 take seat 0 directly).

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
bool ExtIsPassenger(const void* vehicle, const void* ped)
    asm("_ZNK8CVehicle11IsPassengerEPK4CPed");
bool ExtIsDriver(const void* vehicle, const void* ped)
    asm("_ZNK8CVehicle8IsDriverEPK4CPed");
int32 ExtComputeTargetDoorToExit(const CVehicle& vehicle,
                                 const CPed& ped)
    asm("_ZN13CCarEnterExit23ComputeTargetDoorToExit"
        "ERK8CVehicleRK4CPed");
void* ExtGetPed(int32 ref) asm("_ZN6CPools6GetPedEi");
int32 ExtGetPedRef(void* ped) asm("_Z14GettPoolPedRefP4CPed");
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtLoadData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");

extern uint8 useDataFence asm("UseDataFence");
// Weak: resolved from the original binary at integration;
// host tests link with this null instead of stubbing vtables.
extern char vtNone[] asm("_ZTV15CTaskSimpleNone")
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

// Inline CTaskSimpleNone, size 0x10 (TERAMATI).
CTask* MakeNone() {
    void* task = ExtTaskNew(0x10);
    ExtTaskSimpleCtor(task);
    At<void*>(task, 0) = vtNone + 0x10;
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

using Self = CTaskComplexDragPedFromCar;

} // namespace

Self::CTaskComplexDragPedFromCar(CPed* targetPed,
                                 int32 draggedPedDownTime)
    : CTaskComplexEnterCar(nullptr, false, false, true, false) {
    m_pTargetPed = targetPed;
    if (m_pTargetPed)
        ExtRegisterReference(
            m_pTargetPed, reinterpret_cast<void**>(&m_pTargetPed));
    m_iDraggedPedDownTime = draggedPedDownTime;
}

Self::~CTaskComplexDragPedFromCar() {
    if (m_pTargetPed)
        ExtCleanUpOldReference(
            m_pTargetPed, reinterpret_cast<void**>(&m_pTargetPed));
}

CTask* Self::Clone() const {
    return new Self(m_pTargetPed, m_iDraggedPedDownTime);
}

int32 Self::GetTaskType() const { return 703; }

CTask* Self::CreateFirstSubTask(CPed* ped) {
    CPed* target = m_pTargetPed;
    if (!target)
        return MakeNone();
    CVehicle* vehicle = At<CVehicle*>(target, 0x708);
    if (!vehicle)
        return MakeNone();
    if (!(At<uint8>(target, 0x585) & 1))
        return MakeNone();
    if (!ExtIsPassenger(vehicle, target) &&
        !ExtIsDriver(vehicle, target))
        return MakeNone();

    if (m_pTargetVehicle)
        ExtCleanUpOldReference(
            m_pTargetVehicle,
            reinterpret_cast<void**>(&m_pTargetVehicle));
    m_pTargetVehicle = At<CVehicle*>(m_pTargetPed, 0x708);
    ExtRegisterReference(
        m_pTargetVehicle,
        reinterpret_cast<void**>(&m_pTargetVehicle));

    // asDriver := target is the driver; quitAfterOpeningDoor
    // cleared, quitAfterDraggingPedOut set, carryOn and the
    // top nibble preserved (TERAMATI bit arithmetic).
    uint8 flags = At<uint8>(this, 0x20);
    flags = At<void*>(m_pTargetVehicle, 0x5A0) ==
                    static_cast<void*>(m_pTargetPed)
        ? static_cast<uint8>(flags | 1)
        : static_cast<uint8>(flags & 0xF8);
    At<uint8>(this, 0x20) =
        static_cast<uint8>((flags & 0xF9) | 4);

    // m_pTargetVehicle is dereferenced above before this
    // null check, so the check only guards the seat pick
    // (quirk, TERAMATI).
    if (m_pTargetVehicle) {
        if (At<uint8>(At<void*>(m_pTargetVehicle, 0x4A8), 0xCD) &
            2) {
            m_iTargetSeat = 0;
        } else {
            CVehicle* targetVehicle =
                At<CVehicle*>(m_pTargetPed, 0x708);
            if (At<int32>(targetVehicle, 0x734) == 9 ||
                At<int32>(targetVehicle, 0x738) == 2)
                m_iTargetSeat = 0;
            else
                m_iTargetSeat = ExtComputeTargetDoorToExit(
                    *m_pTargetVehicle, *m_pTargetPed);
        }
    }
    return CTaskComplexEnterCar::CreateFirstSubTask(ped);
}

CTask* Self::ControlSubTask(CPed* ped) {
    if (m_nNumGettingInSet == 0 && m_pTargetPed &&
        !(At<uint8>(m_pTargetPed, 0x585) & 1) &&
        m_pSubTask->MakeAbortable(ped, 1, nullptr))
        return MakeNone();
    return CTaskComplexEnterCar::ControlSubTask(ped);
}

void Self::Serialize() {
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() != 703) {
        ExtClassSerializeError(703, GetTaskType());
        return;
    }
    SaveValue<int32>(m_pTargetPed ? ExtGetPedRef(m_pTargetPed)
                                  : -1);
    SaveValue<int32>(m_iDraggedPedDownTime);
}

CTask* Self::CreateTask() {
    const int32 pedRef = LoadValue<int32>();
    void* ped = pedRef == -1 ? nullptr : ExtGetPed(pedRef);
    const int32 draggedPedDownTime = LoadValue<int32>();
    return new Self(static_cast<CPed*>(ped), draggedPedDownTime);
}
