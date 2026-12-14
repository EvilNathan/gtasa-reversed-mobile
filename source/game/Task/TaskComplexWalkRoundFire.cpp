#include "TaskComplexWalkRoundFire.h"

#include <cstddef>
#include <cstdlib>

#include "../Collision/ColPrimitives.h" // CColSphere (reversed)

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Ped field offsets:
// +0x08 position (when no matrix), +0x18 matrix ptr (position
// at matrix+0x30). GoToPoint subtask fields: +0x14 target,
// +0x20 target radius, +0x24 flags byte.

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtGoToPointCtor(void* self, int32 moveState,
                      const CVector& target, float radius,
                      bool a, bool b)
    asm("_ZN20CTaskSimpleGoToPointC1EiRK7CVectorfbb");
bool ExtComputeRouteRoundSphere(const void* ped,
                                const CColSphere& sphere,
                                const CVector& start,
                                const CVector& target,
                                CVector& newTarget,
                                CVector& detourTarget)
    asm("_ZN20CPedGeometryAnalyser23ComputeRouteRoundSphere"
        "ERK4CPedRK10CColSphereRK7CVectorS8_RS6_S9_");
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtLoadData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");

extern uint8 useDataFence asm("UseDataFence");
extern const float goToTargetRadius
    asm("_ZN15CTaskSimpleGoTo16ms_fTargetRadiusE"); // 0x760A10
} // extern "C"

template <typename T>
T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}

const CVector& EntityPos(const void* entity) {
    void* matrix = At<void*>(const_cast<void*>(entity), 0x18);
    const uint8* base = matrix
        ? static_cast<const uint8*>(matrix) + 0x30
        : reinterpret_cast<const uint8*>(entity) + 0x8;
    return *reinterpret_cast<const CVector*>(base);
}

using Self = CTaskComplexWalkRoundFire;

// Uninitialised CVector slot, like the original stack slots
// (the repo CVector would zero-initialise).
union RawVector {
    CVector v;
    RawVector() {}
    ~RawVector() {}
};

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

Self::CTaskComplexWalkRoundFire(int32 moveState,
                                const CVector& firePos,
                                float fireRadius,
                                const CVector& target)
    : m_iMoveState(moveState), m_vFirePos(firePos),
      m_fFireRadius(fireRadius), m_vTarget(target) {
    // m_vStartPos untouched (quirk, see header).
}

Self::~CTaskComplexWalkRoundFire() {}

CTask* Self::Clone() const {
    return new Self(m_iMoveState, m_vFirePos, m_fFireRadius,
                    m_vTarget);
}

int32 Self::GetTaskType() const { return 514; }

CTask* Self::CreateNextSubTask(CPed*) { return nullptr; }

void Self::ComputeDetourTarget(const CPed& ped,
                               CVector& detourTarget) {
    CColSphere sphere;
    sphere.Set(m_fFireRadius, m_vFirePos, 0, 0, 255);
    // The intermediate target is discarded and the bool result
    // ignored (quirk, see header); the union leaves it
    // uninitialised exactly like the original stack slot.
    RawVector newTarget;
    ExtComputeRouteRoundSphere(&ped, sphere, m_vStartPos,
                               m_vTarget, newTarget.v,
                               detourTarget);
}

CTask* Self::CreateFirstSubTask(CPed* ped) {
    m_vStartPos = EntityPos(ped);
    // Uninitialised until the route computation writes it; on
    // failure the GoToPoint is still created with it (quirk).
    RawVector detourTarget;
    ComputeDetourTarget(*ped, detourTarget.v);
    void* task = ExtTaskNew(0x38);
    ExtGoToPointCtor(task, m_iMoveState, detourTarget.v,
                     goToTargetRadius, false, false);
    return static_cast<CTask*>(task);
}

CTask* Self::ControlSubTask(CPed* ped) {
    // m_vStartPos is used as stored, not refreshed (quirk).
    RawVector detour;
    ComputeDetourTarget(*ped, detour.v);
    const CVector& detourTarget = detour.v;
    // m_pSubTask dereferenced unchecked (quirk, TERAMATI).
    void* subTask = m_pSubTask;
    const CVector& subTarget = At<CVector>(subTask, 0x14);
    if (subTarget.x == detourTarget.x &&
        subTarget.y == detourTarget.y &&
        subTarget.z == detourTarget.z &&
        At<float>(subTask, 0x20) == goToTargetRadius)
        return m_pSubTask;
    At<CVector>(subTask, 0x14) = detourTarget;
    At<float>(subTask, 0x20) = goToTargetRadius;
    At<uint8>(subTask, 0x24) =
        static_cast<uint8>((At<uint8>(subTask, 0x24) & 0xD0) |
                           0x20);
    return m_pSubTask;
}

void Self::Serialize() {
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() != 514) {
        ExtClassSerializeError(514, GetTaskType());
        return;
    }
    SaveValue<int32>(m_iMoveState);
    SaveValue<CVector>(m_vFirePos);
    SaveValue<float>(m_fFireRadius);
    SaveValue<CVector>(m_vTarget);
    // m_vStartPos is not saved (TERAMATI).
}

CTask* Self::CreateTask() {
    const int32 moveState = LoadValue<int32>();
    const CVector firePos = LoadValue<CVector>();
    const float fireRadius = LoadValue<float>();
    const CVector target = LoadValue<CVector>();
    return new Self(moveState, firePos, fireRadius, target);
}
