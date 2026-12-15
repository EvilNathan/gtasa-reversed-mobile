#include "TaskComplexExtinguishFireOnFoot.h"

#include <cstdlib>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Raw field offsets:
// entity +0x08 position (when no matrix), +0x18 matrix ptr
// (position at matrix+0x30); CFire +0x04 m_vLocation
// (Core/Fire.h layout via FireManager.h). The ped position
// is reloaded after the FindNearestFire call in both
// CreateFirstSubTask and FindNearestFire (TERAMATI), so it is
// recomputed rather than cached across the call.
//
// Quirks kept: m_pSubTask is dereferenced without a null
// check in CreateNextSubTask; the distance gate is
// squared-distance >= 100.0 in CreateFirstSubTask (a NaN
// distance therefore proceeds to build the go-to task) but
// < 100.0 selects the fire in FindNearestFire (NaN yields
// nullptr); the go-to ctor is passed the fire's own location
// pointer, not &m_vFirePos, even though m_vFirePos was just
// assigned from it; Clone/GetTaskType/Serialize were
// header-inline in the original (weak symbols, TERAMATI via
// nm) and stay weak here, defined out-of-line. Serialize
// saves the type before checking it and calls the virtual
// GetTaskType three times on the error path.

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtGunControlCtor(void* self, void* target,
                       const CVector* targetPos,
                       const CVector* moveTarget,
                       int8 firingTask, int16 burstLength,
                       int32 duration)
    asm("_ZN21CTaskSimpleGunControlC1EP7CEntityPK7CVectorS4_asi");
void ExtGoToCtor(void* self, int32 moveState,
                 const CVector& target, float targetRadius,
                 float slowDownDistance, bool mustOverShootTarget,
                 bool stopExactly)
    asm("_ZN34CTaskComplexGoToPointAndStandStillC1EiRK7CVector"
        "ffbb");
extern float goToSlowDownDistance
    asm("_ZN34CTaskComplexGoToPointAndStandStill"
        "20ms_fSlowDownDistanceE");
void* ExtFindNearestFire(void* fireManager, const CVector& pos,
                         bool ignoreExtinguishing,
                         bool ignoreScript)
    asm("_ZN12CFireManager15FindNearestFireERK7CVectorbb");
extern char gFireManager[] asm("gFireManager");
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");
extern uint8 useDataFence asm("UseDataFence");
} // extern "C"

template <typename T>
const T& At(const void* base, std::size_t off) {
    return *reinterpret_cast<const T*>(
        static_cast<const uint8*>(base) + off);
}

const CVector& EntityPos(const void* entity) {
    void* matrix = At<void*>(entity, 0x18);
    const uint8* base = matrix
        ? static_cast<const uint8*>(matrix) + 0x30
        : reinterpret_cast<const uint8*>(entity) + 0x8;
    return *reinterpret_cast<const CVector*>(base);
}

// (dx*dx + dy*dy) + dz*dz, the original's fmadd/fadd order.
float DistSq(const CVector& pos, const CVector& firePos) {
    const float dx = pos.x - firePos.x;
    const float dy = pos.y - firePos.y;
    const float dz = pos.z - firePos.z;
    return dx * dx + dy * dy + dz * dz;
}

} // namespace

using Self = CTaskComplexExtinguishFireOnFoot;

Self::CTaskComplexExtinguishFireOnFoot(const CVector& firePos)
    : m_vFirePos(firePos) {}

Self::~CTaskComplexExtinguishFireOnFoot() = default;

__attribute__((weak)) CTask* Self::Clone() const {
    return new Self(m_vFirePos);
}

__attribute__((weak)) int32 Self::GetTaskType() const {
    return 110;
}

CTask* Self::CreateNextSubTask(CPed* ped) {
    // No null check on the subtask (quirk, TERAMATI).
    const int32 type = m_pSubTask->GetTaskType();
    if (type == 1020) // CTaskSimpleGunControl: look again
        return CreateFirstSubTask(ped);
    if (type != 903) // CTaskComplexGoToPointAndStandStill
        return nullptr;
    void* task = ExtTaskNew(0x50);
    // Firing task 4 / burst 1 / duration -1; the meaning of
    // firing task 4 is BELUM TERBUKTI here.
    ExtGunControlCtor(task, nullptr, &m_vFirePos, nullptr, 4, 1,
                      -1);
    return static_cast<CTask*>(task);
}

CTask* Self::CreateFirstSubTask(CPed* ped) {
    void* fire = ExtFindNearestFire(gFireManager, EntityPos(ped),
                                    false, true);
    if (!fire)
        return nullptr;
    const CVector& firePos = At<CVector>(fire, 0x4);
    // NaN distance: >= is false, so the task is still built.
    if (DistSq(EntityPos(ped), firePos) >= 100.0f)
        return nullptr;
    m_vFirePos = firePos;
    void* task = ExtTaskNew(0x38);
    ExtGoToCtor(task, 6, firePos, 2.0f, goToSlowDownDistance,
                false, false);
    return static_cast<CTask*>(task);
}

CTask* Self::ControlSubTask(CPed* /*ped*/) {
    return m_pSubTask;
}

CFire* Self::FindNearestFire(CPed* ped) {
    void* fire = ExtFindNearestFire(gFireManager, EntityPos(ped),
                                    false, true);
    if (!fire)
        return nullptr;
    // NaN distance: < is false, so nullptr (TERAMATI csel lt).
    return DistSq(EntityPos(ped), At<CVector>(fire, 0x4)) <
                   100.0f
        ? static_cast<CFire*>(fire)
        : nullptr;
}

__attribute__((weak)) void Self::Serialize() {
    const int32 type = GetTaskType();
    if (useDataFence)
        ExtAddDataFence();
    void* buf = std::malloc(sizeof(int32));
    *static_cast<int32*>(buf) = type;
    ExtSaveData(buf, static_cast<int32>(sizeof(int32)));
    std::free(buf);
    if (GetTaskType() == 110) {
        if (useDataFence)
            ExtAddDataFence();
        void* posBuf = std::malloc(sizeof(CVector));
        *static_cast<CVector*>(posBuf) = m_vFirePos;
        ExtSaveData(posBuf, static_cast<int32>(sizeof(CVector)));
        std::free(posBuf);
    } else {
        ExtClassSerializeError(110, GetTaskType());
    }
}
