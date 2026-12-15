#include "TaskComplexWaitForBus.h"

#include <cstddef>
#include <cstdlib>

// See header. All offsets/addresses/constants TERAMATI
// from the arm64 disassembly unless marked otherwise. Raw
// field offsets used here:
// - CTaskSimpleWaitForBus +0x10 m_pBus (DWARF TaskBasic.h
//   :2020, CVehicle*).
// - CPed +0x28 CEntity flags (whole 64 bits loaded/stored;
//   bit11 bRemoveFromWorld, name from Core/Entity.h),
//   +0x540 m_pPlayerData, +0x584 m_nPedFlags (whole 64
//   bits; bit29 bDontDragMeOutCar, name from Peds/Ped.h).
// - CPlayerPedData +0x9C m_busFaresCollected (uint32;
//   name/offset from Core/PlayerInfo.h).
// Subtask, bus and player-data pointers are dereferenced
// without null checks, as in the original.

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void ExtEnterCarAsPassengerCtor(void* self, void* vehicle,
                                int32 door, bool flag)
    asm("_ZN31CTaskComplexEnterCarAsPassengerC1EP8CVehicleib");
void* ExtFindPlayerPed(int32 player) asm("_Z13FindPlayerPedi");
bool ExtVehicleIsPassenger(const void* vehicle,
                           const void* ped)
    asm("_ZNK8CVehicle11IsPassengerEPK4CPed");
bool ExtVehicleIsDriver(const void* vehicle, const void* ped)
    asm("_ZNK8CVehicle8IsDriverEPK4CPed");
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");

extern uint8 useDataFence asm("UseDataFence");
// Weak: resolved from the original binary at integration;
// host tests link with this null instead of stubbing it.
extern char vtSimpleWaitForBus[]
    asm("_ZTV21CTaskSimpleWaitForBus") __attribute__((weak));
} // extern "C"

template <typename T>
T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) +
                                 off);
}

using Self = CTaskComplexWaitForBus;

} // namespace

Self::CTaskComplexWaitForBus() : m_pBus(nullptr) {}

Self::~CTaskComplexWaitForBus() = default;

CTask* Self::Clone() const {
    // Inlined ctor in the original: m_pBus is reset, not
    // copied (quirk, TERAMATI).
    return new Self();
}

int32 Self::GetTaskType() const { return 237; }

CTask* Self::CreateFirstSubTask(CPed*) {
    // Inline CTaskSimpleWaitForBus construction (TERAMATI
    // stores: qword +0x10 = 0, then the vtable pointer).
    void* task = ExtTaskNew(0x18);
    ExtTaskSimpleCtor(task);
    At<void*>(task, 0x10) = nullptr;
    At<void*>(task, 0) = vtSimpleWaitForBus + 0x10;
    return static_cast<CTask*>(task);
}

CTask* Self::CreateNextSubTask(CPed* ped) {
    // No null check on m_pSubTask (quirk, TERAMATI).
    const int32 subTaskType = m_pSubTask->GetTaskType();
    if (subTaskType == 700) {
        // CTaskComplexEnterCarAsPassenger finished: the ped
        // stays in the bus and is removed from the world.
        // Both flag words are 64-bit read/modify/write, and
        // this happens before FindPlayerPed (quirk order).
        At<uint64>(ped, 0x584) |= 0x20000000u;
        At<uint64>(ped, 0x28) |= 0x800u;
        void* player = ExtFindPlayerPed(-1);
        if (!player)
            return nullptr;
        // Short-circuit: IsDriver only runs when the player
        // is not a passenger. m_pBus may be null here.
        if (!ExtVehicleIsPassenger(m_pBus, player) &&
            !ExtVehicleIsDriver(m_pBus, player))
            return nullptr;
        At<uint32>(At<void*>(player, 0x540), 0x9C) += 5;
        return nullptr;
    }
    if (subTaskType == 238) {
        // CTaskSimpleWaitForBus finished: adopt its bus
        // (stored before the allocation, order TERAMATI)
        // and board it as a passenger.
        m_pBus = At<CVehicle*>(m_pSubTask, 0x10);
        void* task = ExtTaskNew(0x70);
        ExtEnterCarAsPassengerCtor(task, m_pBus, 0, false);
        return static_cast<CTask*>(task);
    }
    return nullptr;
}

CTask* Self::ControlSubTask(CPed*) { return m_pSubTask; }

void Self::Serialize() {
    // Only the task type is saved; m_pBus is not (quirk).
    // GetTaskType is called again for the check, and a
    // third time on the error path (TERAMATI).
    const int32 taskType = GetTaskType();
    if (useDataFence)
        ExtAddDataFence();
    void* buf = std::malloc(sizeof(int32));
    *static_cast<int32*>(buf) = taskType;
    ExtSaveData(buf, static_cast<int32>(sizeof(int32)));
    std::free(buf);
    if (GetTaskType() != 237)
        ExtClassSerializeError(237, GetTaskType());
}
