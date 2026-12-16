#include "TaskSimpleWaitUntilPedIsInCar.h"

#include <cstddef>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Raw fields reached:
// target+0x538 task-manager holder ptr (INFERENSI
// m_pPedIntelligence; FindActiveTaskByType is called on
// holder+8), target+0x585 flag byte bit 0 (INFERENSI
// bInVehicle), target+0x590 flag byte bit 3 (INFERENSI
// bStuckUnderCar). Bool results from IsPlayer are tested as
// bit 0 only (TERAMATI), hence the uint8 return type below.

namespace {

extern "C" {
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
void ExtSetMoveState(void* ped, int32 moveState)
    asm("_ZN4CPed12SetMoveStateE10eMoveState");
uint8 ExtIsPlayer(const void* ped)
    asm("_ZNK4CPed8IsPlayerEv");
void* ExtFindActiveTaskByType(const void* taskManager,
                              int32 type)
    asm("_ZNK12CTaskManager20FindActiveTaskByTypeEi");
} // extern "C"

template <typename T>
const T& At(const void* base, std::size_t off) {
    return *reinterpret_cast<const T*>(
        static_cast<const uint8*>(base) + off);
}

using Self = CTaskSimpleWaitUntilPedIsInCar;

} // namespace

Self::CTaskSimpleWaitUntilPedIsInCar(CPed* targetPed)
    : m_pTargetPed(targetPed), m_bIsWalkingToDoor(false) {
    if (m_pTargetPed)
        ExtRegisterReference(
            m_pTargetPed,
            reinterpret_cast<void**>(&m_pTargetPed));
}

Self::~CTaskSimpleWaitUntilPedIsInCar() {
    if (m_pTargetPed)
        ExtCleanUpOldReference(
            m_pTargetPed,
            reinterpret_cast<void**>(&m_pTargetPed));
}

CTask* Self::Clone() const {
    // Ctor resets m_bIsWalkingToDoor (quirk, TERAMATI).
    return new Self(m_pTargetPed);
}

int32 Self::GetTaskType() const { return 833; }

bool Self::MakeAbortable(CPed*, int32, const CEvent*) {
    return true; // always, arguments unused (TERAMATI)
}

bool Self::ProcessPed(CPed* ped) {
    ExtSetMoveState(ped, 1); // unconditional (TERAMATI)
    if (!m_pTargetPed)
        return true;
    // Holder dereferenced unchecked; null holder passes
    // address 8 as the task manager (quirk, TERAMATI).
    const void* taskManager =
        static_cast<const uint8*>(At<const void*>(m_pTargetPed,
                                                  0x538)) +
        8;
    if (ExtFindActiveTaskByType(taskManager, 800)) {
        m_bIsWalkingToDoor = true;
        return At<uint8>(m_pTargetPed, 0x585) & 1;
    }
    if (m_bIsWalkingToDoor)
        return true;
    // Holder reloaded for the second lookup (TERAMATI).
    taskManager =
        static_cast<const uint8*>(At<const void*>(m_pTargetPed,
                                                  0x538)) +
        8;
    if (ExtFindActiveTaskByType(taskManager, 807))
        return true;
    if ((ExtIsPlayer(m_pTargetPed) & 1) ||
        !(At<uint8>(m_pTargetPed, 0x590) & 0x8))
        return At<uint8>(m_pTargetPed, 0x585) & 1;
    return true;
}
