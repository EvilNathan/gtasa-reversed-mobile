#include "TaskComplexLeaveBoat.h"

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
void ExtSetPedOutCtor(void* self, void* vehicle, int32 door,
                      bool sensible)
    asm("_ZN23CTaskSimpleCarSetPedOutC1EP8CVehicleib");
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

using Self = CTaskComplexLeaveBoat;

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

// 816 CTaskSimpleCarSetPedOut(vehicle, 0, true); the stored
// door is ignored here (quirk, TERAMATI). CreateFirstSubTask
// inlines the same construction instead of calling
// CreateSubTask(816) (TERAMATI); sharing the helper is
// observably identical.
CTask* MakeSetPedOut(const Self* self) {
    void* task = ExtTaskNew(0x28);
    ExtSetPedOutCtor(task, self->m_pTargetVehicle, 0, true);
    return static_cast<CTask*>(task);
}

} // namespace

Self::CTaskComplexLeaveBoat(CVehicle* vehicle, int32 targetDoor)
    : m_pTargetVehicle(vehicle), m_iTargetDoor(targetDoor) {
    if (m_pTargetVehicle)
        ExtRegisterReference(
            m_pTargetVehicle,
            reinterpret_cast<void**>(&m_pTargetVehicle));
}

Self::~CTaskComplexLeaveBoat() {
    if (m_pTargetVehicle)
        ExtCleanUpOldReference(
            m_pTargetVehicle,
            reinterpret_cast<void**>(&m_pTargetVehicle));
}

CTask* Self::Clone() const {
    return new Self(m_pTargetVehicle, m_iTargetDoor);
}

int32 Self::GetTaskType() const { return 716; }

CTask* Self::CreateNextSubTask(CPed*) { return nullptr; }

CTask* Self::CreateFirstSubTask(CPed*) {
    return MakeSetPedOut(this);
}

CTask* Self::CreateSubTask(int32 type) const {
    if (type != 816)
        return nullptr;
    return MakeSetPedOut(this);
}

CTask* Self::ControlSubTask(CPed*) { return m_pSubTask; }

void Self::Serialize() {
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() != 716) {
        ExtClassSerializeError(716, GetTaskType());
        return;
    }
    SaveValue<int32>(m_pTargetVehicle
                         ? ExtGetVehicleRef(m_pTargetVehicle)
                         : -1);
    SaveValue<int32>(m_iTargetDoor);
}

CTask* Self::CreateTask() {
    const int32 vehicleRef = LoadValue<int32>();
    void* vehicle =
        vehicleRef == -1 ? nullptr : ExtGetVehicle(vehicleRef);
    const int32 targetDoor = LoadValue<int32>();
    return new Self(static_cast<CVehicle*>(vehicle), targetDoor);
}
