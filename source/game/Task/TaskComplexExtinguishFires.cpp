#include "TaskComplexExtinguishFires.h"

#include <cstdlib>

#include "../Core/FireManager.h" // CFire, CFireManager
#include "TaskComplexGoToPointAndStandStill.h" // 903 layout/ctor

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Raw ped offsets:
// +0x08 position (when no matrix), +0x18 matrix ptr
// (position at matrix+0x30), +0x8DC int8 current weapon
// slot, weapon slots at +0x730 with stride 0x20 and the
// weapon type int32 at slot+0x00 (layout cross-checked
// against Peds/Ped.h). CFire +0x04 m_vLocation comes from
// Core/FireManager.h. The ped position is reloaded after
// every FindNearestFire call (TERAMATI), so it is
// recomputed rather than cached across the call; the
// range static is likewise read only after the search.
//
// Quirks kept: m_pSubTask is dereferenced without a null
// check in CreateNextSubTask/ControlSubTask, and
// ControlSubTask calls GetTaskType a second time on the
// non-1020 path; the distance gate differs per site —
// GetNearestFire (and its inlined copies in CreateNext /
// Control-1020) rejects only distSq > range*range, so a
// NaN distance keeps the fire, while CreateFirstSubTask
// and Control-903 proceed only on distSq <= range*range,
// so NaN yields nullptr there; after 203/1020,
// CFire::Extinguish is called on the nearest fire whenever
// it equals m_pFire, including when both are nullptr, and
// CreateFirstSubTask is then tail-called virtually either
// way; the 903 branch of CreateNextSubTask builds gun
// control aimed at fire+0x04 even when the fire is nullptr
// (both-null equality); Clone does not copy m_pFire;
// Serialize saves only the task type, before checking it,
// and calls the virtual GetTaskType three times on the
// error path. Clone/GetTaskType/Serialize were
// header-inline in the original (weak symbols, TERAMATI
// via nm) and stay weak here, defined out-of-line.

extern CFireManager gFireManager __asm__("gFireManager");

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtGunControlCtor(void* self, void* target,
                       const CVector* targetPos,
                       const CVector* moveTarget,
                       int8 firingTask, int16 burstLength,
                       int32 duration)
    asm("_ZN21CTaskSimpleGunControlC1EP7CEntityPK7CVectorS4_asi");
void ExtStandStillCtor(void* self, int32 time, bool flagA,
                       bool flagB, float floatArg)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
void ExtFireExtinguish(void* fire) asm("_ZN5CFire10ExtinguishEv");
extern float nearbyFireRange
    asm("_ZN18CNearbyFireScanner19ms_fNearbyFireRangeE");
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

// gFireManager search (both ignore flags false) plus the
// squared distance to the fire; nullptr when no fire.
// Parameter names of FindNearestFire are INFERENSI (see
// Core/FireManager.h).
CFire* SearchFire(CPed* ped, float& distSq) {
    CFire* fire =
        gFireManager.FindNearestFire(EntityPos(ped), false, false);
    if (!fire)
        return nullptr;
    const CVector firePos = fire->m_vLocation;
    distSq = DistSq(EntityPos(ped), firePos);
    return fire;
}

int32 CurrentWeaponType(const CPed* ped) {
    const int8 slot = At<int8>(ped, 0x8DC);
    return At<int32>(ped, 0x730 + slot * 0x20);
}

} // namespace

using Self = CTaskComplexExtinguishFires;

Self::CTaskComplexExtinguishFires() : m_pFire(nullptr) {}

Self::~CTaskComplexExtinguishFires() = default;

__attribute__((weak)) CTask* Self::Clone() const {
    // m_pFire is not copied (quirk, TERAMATI).
    return new Self();
}

__attribute__((weak)) int32 Self::GetTaskType() const {
    return 604;
}

CFire* Self::GetNearestFire(CPed* ped) const {
    float distSq;
    CFire* fire = SearchFire(ped, distSq);
    if (!fire)
        return nullptr;
    // NaN distance: > is false, so the fire is kept.
    return distSq > nearbyFireRange * nearbyFireRange ? nullptr
                                                       : fire;
}

CTask* Self::CreateNextSubTask(CPed* ped) {
    // No null check on the subtask (quirk, TERAMATI).
    const int32 type = m_pSubTask->GetTaskType();
    if (type == 203 || type == 1020) {
        // Stand still / gun control finished: extinguish
        // the tracked fire if it is still the nearest
        // (Extinguish(nullptr) when both are null), then
        // look for the next fire either way.
        CFire* fire = GetNearestFire(ped);
        if (fire == m_pFire) {
            ExtFireExtinguish(fire);
            m_pFire = nullptr;
        }
        return CreateFirstSubTask(ped);
    }
    if (type != 903) // CTaskComplexGoToPointAndStandStill
        return nullptr;
    CFire* fire = GetNearestFire(ped);
    if (fire != m_pFire)
        return CreateFirstSubTask(ped);
    if (CurrentWeaponType(ped) == 42) { // extinguisher
        void* task = ExtTaskNew(0x50);
        // Target pos is fire+0x04 even when fire is nullptr
        // (both-null equality, quirk); firing task 5 /
        // burst 1 / duration -1, meaning of 5 BELUM
        // TERBUKTI here.
        ExtGunControlCtor(
            task, nullptr,
            reinterpret_cast<const CVector*>(
                reinterpret_cast<const uint8*>(fire) + 0x4),
            nullptr, 5, 1, -1);
        return static_cast<CTask*>(task);
    }
    void* task = ExtTaskNew(0x28);
    // Parameter names are BELUM TERBUKTI; the values
    // 2000/false/false/8.0 are TERAMATI.
    ExtStandStillCtor(task, 2000, false, false, 8.0f);
    return static_cast<CTask*>(task);
}

CTask* Self::CreateFirstSubTask(CPed* ped) {
    float distSq;
    CFire* fire = SearchFire(ped, distSq);
    // NaN distance: <= is false, so no task (quirk); the
    // tracked fire is cleared on every failure path.
    if (!fire || !(distSq <= nearbyFireRange * nearbyFireRange)) {
        m_pFire = nullptr;
        return nullptr;
    }
    m_pFire = fire;
    return new CTaskComplexGoToPointAndStandStill(
        6, fire->m_vLocation, 1.5f,
        CTaskComplexGoToPointAndStandStill::ms_fSlowDownDistance,
        false, false);
}

CTask* Self::ControlSubTask(CPed* ped) {
    // No null check on the subtask (quirk, TERAMATI).
    if (m_pSubTask->GetTaskType() == 1020) {
        if (GetNearestFire(ped) == m_pFire)
            return m_pSubTask;
        if (!m_pSubTask->MakeAbortable(ped, 1, nullptr))
            return m_pSubTask;
        return CreateFirstSubTask(ped);
    }
    // Second GetTaskType call on this path (quirk).
    if (m_pSubTask->GetTaskType() != 903)
        return m_pSubTask;
    float distSq;
    CFire* fire = SearchFire(ped, distSq);
    // No fire / out of range / NaN ends the task here,
    // unlike the 1020 path above (TERAMATI).
    if (!fire || !(distSq <= nearbyFireRange * nearbyFireRange))
        return nullptr;
    if (fire == m_pFire)
        return m_pSubTask;
    m_pFire = fire;
    // Retarget the 903 subtask in place: exact float
    // compares (NaN target/slow therefore updates), radius
    // is not compared but is rewritten to 1.5, and only
    // the new-target bit is set (other flag bits kept).
    auto* goTo =
        static_cast<CTaskComplexGoToPointAndStandStill*>(m_pSubTask);
    const CVector& firePos = fire->m_vLocation;
    const float slowDown =
        CTaskComplexGoToPointAndStandStill::ms_fSlowDownDistance;
    if (goTo->m_vTarget.x != firePos.x ||
        goTo->m_vTarget.y != firePos.y ||
        goTo->m_vTarget.z != firePos.z ||
        goTo->m_fSlowDownDistance != slowDown) {
        goTo->m_vTarget = firePos;
        goTo->m_fTargetRadius = 1.5f;
        goTo->m_fSlowDownDistance = slowDown;
        goTo->m_bNewTarget = true;
    }
    return m_pSubTask;
}

__attribute__((weak)) void Self::Serialize() {
    const int32 type = GetTaskType();
    if (useDataFence)
        ExtAddDataFence();
    void* buf = std::malloc(sizeof(int32));
    *static_cast<int32*>(buf) = type;
    ExtSaveData(buf, static_cast<int32>(sizeof(int32)));
    std::free(buf);
    if (GetTaskType() != 604)
        ExtClassSerializeError(604, GetTaskType());
}
