#include "TaskComplexEnterBoatAsDriver.h"

#include <cstdint>
#include <cstdlib>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise.

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
void ExtSetPedInAsDriverCtor(void* self, void* vehicle,
                             void* utility)
    asm("_ZN30CTaskSimpleCarSetPedInAsDriverC1EP8CVehicleP28"
        "CTaskUtilityLineUpPedWithCar");
void ExtGetOnBoatSeatCtor(void* self, void* vehicle)
    asm("_ZN25CTaskComplexGetOnBoatSeatC1EP8CVehicle");
void ExtGoToBoatSteeringWheelCtor(void* self, void* vehicle)
    asm("_ZN33CTaskComplexGoToBoatSteeringWheelC1EP8CVehicle");
int32 ExtGetVehicleRef(void* vehicle)
    asm("_Z18GettPoolVehicleRefP8CVehicle");
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");
extern uint8 useDataFence asm("UseDataFence");
} // extern "C"

using Self = CTaskComplexEnterBoatAsDriver;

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
T FieldAt(const void* base, std::uintptr_t offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const char*>(base) + offset);
}

} // namespace

Self::CTaskComplexEnterBoatAsDriver(CVehicle* vehicle)
    : m_pTargetVehicle(vehicle) {
    if (m_pTargetVehicle)
        ExtRegisterReference(
            m_pTargetVehicle,
            reinterpret_cast<void**>(&m_pTargetVehicle));
}

Self::~CTaskComplexEnterBoatAsDriver() {
    if (m_pTargetVehicle)
        ExtCleanUpOldReference(
            m_pTargetVehicle,
            reinterpret_cast<void**>(&m_pTargetVehicle));
}

CTask* Self::Clone() const {
    return new Self(m_pTargetVehicle);
}

int32 Self::GetTaskType() const { return 715; }

CTask* Self::CreateNextSubTask(CPed*) {
    // Null m_pSubTask is dereferenced (quirk, TERAMATI).
    switch (m_pSubTask->GetTaskType()) {
    case 831:
        return CreateSubTask(812);
    case 830:
        // Subtask byte +0x30 (name BELUM TERBUKTI): non-zero
        // continues to 831, zero finishes (1302 -> nullptr).
        return CreateSubTask(
            FieldAt<uint8>(m_pSubTask, 0x30) ? 831 : 1302);
    case 812:
        return CreateSubTask(1302);
    default:
        return nullptr;
    }
}

CTask* Self::CreateFirstSubTask(CPed* ped) {
    // Ped fields +0x6F8 / +0x6D8 (names BELUM TERBUKTI):
    // either already equal to the target vehicle starts at
    // 830, otherwise 1302 -> nullptr (quirk, TERAMATI). A
    // null vehicle matches null ped fields the same way.
    const bool linked =
        FieldAt<const void*>(ped, 0x6F8) == m_pTargetVehicle ||
        FieldAt<const void*>(ped, 0x6D8) == m_pTargetVehicle;
    return CreateSubTask(linked ? 830 : 1302);
}

CTask* Self::CreateSubTask(int32 type) const {
    void* task;
    switch (type) {
    case 812: // CTaskSimpleCarSetPedInAsDriver(vehicle, nullptr)
        task = ExtTaskNew(0x38);
        ExtSetPedInAsDriverCtor(task, m_pTargetVehicle, nullptr);
        break;
    case 830: // CTaskComplexGoToBoatSteeringWheel(vehicle)
        task = ExtTaskNew(0x38);
        ExtGoToBoatSteeringWheelCtor(task, m_pTargetVehicle);
        break;
    case 831: // CTaskComplexGetOnBoatSeat(vehicle)
        task = ExtTaskNew(0x20);
        ExtGetOnBoatSeatCtor(task, m_pTargetVehicle);
        break;
    default:
        return nullptr;
    }
    return static_cast<CTask*>(task);
}

CTask* Self::ControlSubTask(CPed*) { return m_pSubTask; }

void Self::Serialize() {
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() != 715) {
        ExtClassSerializeError(715, GetTaskType());
        return;
    }
    SaveValue<int32>(m_pTargetVehicle
                         ? ExtGetVehicleRef(m_pTargetVehicle)
                         : -1);
}
