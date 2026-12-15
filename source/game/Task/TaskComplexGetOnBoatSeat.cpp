#include "TaskComplexGetOnBoatSeat.h"

#include <cstddef>
#include <cstdint>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise.

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
void ExtRunAnimCtor(void* self, int32 group, int32 anim,
                    float blend, bool flag)
    asm("_ZN18CTaskSimpleRunAnimC1E12AssocGroupId11"
        "AnimationIdfb");
} // extern "C"

using Self = CTaskComplexGetOnBoatSeat;

template <typename T>
T FieldAt(const void* base, std::uintptr_t offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const char*>(base) + offset);
}

} // namespace

Self::CTaskComplexGetOnBoatSeat(CVehicle* vehicle)
    : m_pTargetVehicle(vehicle) {
    if (m_pTargetVehicle)
        ExtRegisterReference(
            m_pTargetVehicle,
            reinterpret_cast<void**>(&m_pTargetVehicle));
}

Self::~CTaskComplexGetOnBoatSeat() {
    if (m_pTargetVehicle)
        ExtCleanUpOldReference(
            m_pTargetVehicle,
            reinterpret_cast<void**>(&m_pTargetVehicle));
}

CTask* Self::Clone() const {
    return new Self(m_pTargetVehicle);
}

int32 Self::GetTaskType() const { return 831; }

bool Self::MakeAbortable(CPed* ped, int32 priority,
                         const CEvent* event) {
    // Only priority exactly 2 is forwarded; any other
    // priority returns false without touching m_pSubTask.
    // A null m_pSubTask is dereferenced on the forwarded
    // path (quirks, TERAMATI).
    if (priority != 2)
        return false;
    return m_pSubTask->MakeAbortable(ped, priority, event);
}

CTask* Self::CreateNextSubTask(CPed*) {
    // Always finished; the ped argument is unused
    // (TERAMATI).
    return nullptr;
}

CTask* Self::CreateFirstSubTask(CPed*) {
    // The ped argument is unused. Handling pointer at
    // vehicle+0x4A8, flags int at handling+0xCC (names
    // cross-checked against Vehicles/Vehicle.h and
    // Vehicles/HandlingDataMgr.h; bit 10's semantic name
    // is BELUM TERBUKTI). The flags are read before the
    // allocation, and neither pointer is null-checked
    // (quirks, TERAMATI). Anim 60/81 are ANIM_STD_CAR_SIT /
    // ANIM_STD_BOAT_DRIVE (names INFERENSI from
    // Animation/AnimManager.h).
    const void* handling =
        FieldAt<const void*>(m_pTargetVehicle, 0x4A8);
    const uint32 flags = FieldAt<uint32>(handling, 0xCC);
    void* task = ExtTaskNew(0x30);
    ExtRunAnimCtor(task, 0, (flags & 0x400) ? 60 : 81, 1.0f,
                   false);
    return static_cast<CTask*>(task);
}

CTask* Self::ControlSubTask(CPed*) { return m_pSubTask; }
