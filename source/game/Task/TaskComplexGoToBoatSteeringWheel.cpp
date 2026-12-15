#include "TaskComplexGoToBoatSteeringWheel.h"

#include <cmath>
#include <cstdint>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise.

// Outside extern "C": returns CVector by value.
extern CVector ExtMultiply3x3(const void* matrix,
                              const CVector& vec)
    asm("_Z11Multiply3x3RK7CMatrixRK7CVector");

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
void ExtGoToPointCtor(void* self, int32 moveState,
                      const CVector& target, float targetRadius,
                      float slowDownDistance,
                      bool mustOverShootTarget, bool stopExactly)
    asm("_ZN34CTaskComplexGoToPointAndStandStillC1EiRK7CVector"
        "ffbb");
extern const float extTargetRadius
    asm("_ZN34CTaskComplexGoToPointAndStandStill"
        "16ms_fTargetRadiusE"); // 0x760A1C, 0.5
extern const float extSlowDownDistance
    asm("_ZN34CTaskComplexGoToPointAndStandStill"
        "20ms_fSlowDownDistanceE"); // 0x760A20, 2
void ExtStandStillCtor(void* self, int32 time, bool flagA,
                       bool flagB, float value)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
bool ExtIsPlayer(const void* ped) asm("_ZNK4CPed8IsPlayerEv");
bool ExtIsPlayerToQuitCarEnter(const void* ped,
                               const void* vehicle,
                               int32 startTime, void* task)
    asm("_ZN13CCarEnterExit22IsPlayerToQuitCarEnterERK4CPed"
        "RK8CVehicleiP5CTask");
extern void* extModelInfoPtrs[]
    asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
extern uint32 extTimeInMilliseconds
    asm("_ZN6CTimer22m_snTimeInMillisecondsE");
} // extern "C"

using Self = CTaskComplexGoToBoatSteeringWheel;

template <typename T>
T FieldAt(const void* base, std::uintptr_t offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const char*>(base) + offset);
}

template <typename T>
void PutAt(void* base, std::uintptr_t offset, T value) {
    *reinterpret_cast<T*>(static_cast<char*>(base) + offset) =
        value;
}

} // namespace

Self::CTaskComplexGoToBoatSteeringWheel(CVehicle* vehicle)
    : m_pTargetVehicle(vehicle), m_bAchievedPoint(false),
      m_iStartTime(0) {
    if (m_pTargetVehicle)
        ExtRegisterReference(
            m_pTargetVehicle,
            reinterpret_cast<void**>(&m_pTargetVehicle));
}

Self::~CTaskComplexGoToBoatSteeringWheel() {
    if (m_pTargetVehicle)
        ExtCleanUpOldReference(
            m_pTargetVehicle,
            reinterpret_cast<void**>(&m_pTargetVehicle));
}

CTask* Self::Clone() const {
    // Fresh ctor state: target/achieved/start time are not
    // copied (quirk, TERAMATI).
    return new Self(m_pTargetVehicle);
}

int32 Self::GetTaskType() const { return 830; }

CTask* Self::CreateNextSubTask(CPed*) {
    // Null m_pSubTask is dereferenced (quirk, TERAMATI).
    if (m_pSubTask->GetTaskType() == 903)
        m_bAchievedPoint = true;
    return nullptr;
}

CTask* Self::CreateSubTask(int32 type) {
    void* task;
    switch (type) {
    case 903: // CTaskComplexGoToPointAndStandStill
        ComputeTargetPos();
        task = ExtTaskNew(0x38);
        ExtGoToPointCtor(task, 4, m_vTargetPos, extTargetRadius,
                         extSlowDownDistance, false, false);
        break;
    case 203: // CTaskSimpleStandStill
        task = ExtTaskNew(0x28);
        ExtStandStillCtor(task, -1, false, false, 8.0f);
        break;
    default:
        return nullptr;
    }
    return static_cast<CTask*>(task);
}

CTask* Self::CreateFirstSubTask(CPed*) {
    m_iStartTime = static_cast<int32>(extTimeInMilliseconds);
    return CreateSubTask(903);
}

CTask* Self::ControlSubTask(CPed* ped) {
    if (ExtIsPlayer(ped) && m_pTargetVehicle &&
        ExtIsPlayerToQuitCarEnter(ped, m_pTargetVehicle,
                                  m_iStartTime, m_pSubTask))
        return CreateSubTask(203);

    // Null m_pSubTask is dereferenced (quirk, TERAMATI);
    // GetSubTask is called twice on the retarget path.
    CTask* subTask = m_pSubTask;
    if (subTask->GetSubTask() &&
        subTask->GetSubTask()->GetTaskType() != 203) {
        ComputeTargetPos();
        // Subtask target fields +0x1C..+0x24 (TERAMATI).
        const float targetX = FieldAt<float>(subTask, 0x1C);
        const float targetY = FieldAt<float>(subTask, 0x20);
        const float targetZ = FieldAt<float>(subTask, 0x24);
        const float dx = targetX - m_vTargetPos.x;
        const float dy = targetY - m_vTargetPos.y;
        const float dz = targetZ - m_vTargetPos.z;
        // Original: fmadd(dx, dx, dy*dy) then fmadd(dz, dz,
        // ..) compared against 0.04f at 0x74ED24; NaN takes
        // the return branch too (TERAMATI).
        const float distSq =
            std::fmaf(dz, dz, std::fmaf(dx, dx, dy * dy));
        if (!(distSq > 0.04f))
            return m_pSubTask;
        const float slowDownDistance = extSlowDownDistance;
        // Inlined SetTarget no-change check: only the
        // target and slow-down distance are compared, not
        // the target radius (TERAMATI; unreachable after
        // the distance gate unless the fields changed
        // underfoot).
        if (!(targetY == m_vTargetPos.y &&
              targetX == m_vTargetPos.x &&
              targetZ == m_vTargetPos.z &&
              FieldAt<float>(subTask, 0x2C) ==
                  slowDownDistance)) {
            PutAt<float>(subTask, 0x24, m_vTargetPos.z);
            PutAt<float>(subTask, 0x1C, m_vTargetPos.x);
            PutAt<float>(subTask, 0x20, m_vTargetPos.y);
            const uint8 flags = FieldAt<uint8>(subTask, 0x30);
            PutAt<float>(subTask, 0x2C, slowDownDistance);
            PutAt<float>(subTask, 0x28, extTargetRadius);
            PutAt<uint8>(subTask, 0x30,
                         static_cast<uint8>(flags | 4));
        }
    }
    return m_pSubTask;
}

void Self::ComputeTargetPos() {
    // Null vehicle / model info dereferenced (quirk).
    const char* vehicle =
        reinterpret_cast<const char*>(m_pTargetVehicle);
    const int16 modelId = FieldAt<int16>(vehicle, 0x32);
    const char* modelInfo =
        static_cast<const char*>(extModelInfoPtrs[modelId]);
    // Dummy-position table at modelInfo+0x90, entry +0x30
    // unless the int at +0x6C is 5 (TERAMATI offsets, names
    // BELUM TERBUKTI).
    const CVector& dummyPos = *reinterpret_cast<const CVector*>(
        FieldAt<const char*>(modelInfo, 0x90) +
        (FieldAt<int32>(modelInfo, 0x6C) == 5 ? 0 : 0x30));
    const void* matrix = FieldAt<const void*>(vehicle, 0x18);
    const CVector rotated = ExtMultiply3x3(matrix, dummyPos);
    const float* pos = reinterpret_cast<const float*>(
        matrix ? static_cast<const char*>(matrix) + 0x30
               : vehicle + 0x8);
    m_vTargetPos.x = pos[0] + rotated.x;
    m_vTargetPos.y = pos[1] + rotated.y;
    m_vTargetPos.z = pos[2] + rotated.z;
}
