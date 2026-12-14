#include "TaskComplexAvoidEntity.h"

#include <cmath>
#include <cstddef>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Entity/ped field offsets:
// +0x08 position (when no matrix), +0x18 matrix ptr (position at
// matrix+0x30, forward vector at matrix+0x10), +0x32 model index
// (int16); model-info ptr at +0x30 is the col model, its bound
// sphere radius at col+0x24. Ped: +0x538 intelligence ptr (task
// manager at +0x08, stuck counter int at +0x414). Field names
// for the raw offsets are INFERENSI from the reversed headers
// (Core/Entity.h, ModelInfo/BaseModelInfo.h,
// Collision/ColPrimitives.h).

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
bool ExtGetIsOnScreen(void* entity)
    asm("_ZN7CEntity13GetIsOnScreenEv");
bool ExtComputeRouteRoundSphere(const void* ped,
                                const CColSphere& sphere,
                                const CVector& start,
                                const CVector& target,
                                CVector& newTarget,
                                CVector& detourTarget)
    asm("_ZN20CPedGeometryAnalyser23ComputeRouteRoundSphere"
        "ERK4CPedRK10CColSphereRK7CVectorS8_RS6_S9_");
bool ExtIsLooking(void* ik, void* ped)
    asm("_ZN16IKChainManager_c9IsLookingEP4CPed");
void ExtAbortLookAt(void* ik, void* ped, int32 time)
    asm("_ZN16IKChainManager_c11AbortLookAtEP4CPedi");
void* ExtGetLookAtEntity(void* ik, void* ped)
    asm("_ZN16IKChainManager_c15GetLookAtEntityEP4CPed");
void ExtLookAt(void* ik, const char* name, void* ped, void* entity,
               int32 a, int32 b, CVector* vec, uint8 c, float d,
               int32 e, int32 f, uint8 g)
    asm("_ZN16IKChainManager_c6LookAtEPcP4CPedP7CEntityiiP5RwV3dhfiih");
void* ExtGetPad(int32 pad) asm("_ZN4CPad6GetPadEi");
void* ExtFindPlayerPed(int32 id) asm("_Z13FindPlayerPedi");
void* ExtGetTaskSecondary(const void* taskManager, int32 slot)
    asm("_ZNK12CTaskManager16GetTaskSecondaryEi");

extern char ikChainMan[] asm("g_ikChainMan");
extern float pedIkDiffDot asm("_ZL14g_PedIkDiffDot");
extern const float objectAvoidDistance
    asm("_ZN32CObjectPotentialCollisionScanner"
        "23ms_fObjectAvoidDistanceE");
extern const int32 stuckCounter
    asm("_ZN16CPedIntelligence27ms_iStaticCounterStuckCountE");
extern void* modelInfoPtrs[]
    asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
// Weak: resolved from the original binary at integration; host
// tests link with these null instead of stubbing vtables.
extern char vtGoTo[] asm("_ZTV15CTaskSimpleGoTo")
    __attribute__((weak));
extern char vtGoToPoint[] asm("_ZTV20CTaskSimpleGoToPoint")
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

const CVector& EntityPos(const void* entity) {
    void* matrix = At<void*>(entity, 0x18);
    const uint8* base = matrix
        ? static_cast<const uint8*>(matrix) + 0x30
        : reinterpret_cast<const uint8*>(entity) + 0x8;
    return *reinterpret_cast<const CVector*>(base);
}

using Self = CTaskComplexAvoidEntity;

// Inline CTaskSimpleGoToPoint(moveState, detour, 0.5, false,
// false): GoTo vtable first, then the GoToPoint vtable; the top
// bits of both flag bytes are left untouched (quirk, TERAMATI).
CTask* MakeGoToPoint(const Self* self) {
    void* task = ExtTaskNew(0x38);
    ExtTaskSimpleCtor(task);
    At<void*>(task, 0) = vtGoTo + 0x10;
    At<int32>(task, 0x10) = self->m_iMoveState;
    At<CVector>(task, 0x14) = self->m_vDetourTarget;
    At<float>(task, 0x20) = 0.5f;
    At<uint8>(task, 0x24) &= 0xC0;
    At<void*>(task, 0) = vtGoToPoint + 0x10;
    At<uint8>(task, 0x25) &= 0xE0;
    return static_cast<CTask*>(task);
}

// Route round the sphere from m_vStartPoint to m_vTarget as
// stored (not flattened to the ped's z, unlike the 917 task).
bool ComputeRoute(Self* self, const CPed& ped,
                  const CColSphere& sphere) {
    return ExtComputeRouteRoundSphere(&ped, sphere,
                                      self->m_vStartPoint,
                                      self->m_vTarget,
                                      self->m_vNewTarget,
                                      self->m_vDetourTarget);
}

} // namespace

const float Self::ms_fEntityAvoidRadius = 0.7f;
const int32 Self::ms_iPeriod = 500;

Self::CTaskComplexAvoidEntity(int32 moveState, CEntity* entity,
                              const CVector& target) {
    m_pEntity = entity;
    m_iMoveState = moveState;
    m_vTarget = target;
    m_vDetourTarget = target;
    m_Timer.m_iStartTime = 0;
    m_Timer.m_iDuration = 0;
    m_Timer.m_bIsActive = 0;
    m_Timer.m_bIsStopped = 0;
    m_bDoingIK = 0;
    if (m_pEntity)
        ExtRegisterReference(
            m_pEntity, reinterpret_cast<void**>(&m_pEntity));
}

Self::~CTaskComplexAvoidEntity() {
    if (m_pEntity)
        ExtCleanUpOldReference(
            m_pEntity, reinterpret_cast<void**>(&m_pEntity));
}

CTask* Self::Clone() const {
    return new Self(m_iMoveState, m_pEntity, m_vTarget);
}

int32 Self::GetTaskType() const { return 939; }

void Self::QuitIK(CPed* ped) {
    if (m_bDoingIK && ExtIsLooking(ikChainMan, ped))
        ExtAbortLookAt(ikChainMan, ped, 250);
}

bool Self::MakeAbortable(CPed* ped, int32, const CEvent*) {
    // The subtask is never asked (quirk, TERAMATI).
    QuitIK(ped);
    return true;
}

CTask* Self::CreateNextSubTask(CPed* ped) {
    QuitIK(ped);
    return nullptr;
}

CTask* Self::CreateFirstSubTask(CPed* ped) {
    // No null check on m_pEntity: ComputeSphere then sees an
    // all-null array and the route runs on a NaN-centre sphere
    // (quirk, TERAMATI).
    m_vStartPoint = EntityPos(ped);
    CColSphere sphere;
    ComputeAvoidSphere(*ped, sphere);
    if (!ComputeRoute(this, *ped, sphere)) {
        QuitIK(ped);
        return nullptr;
    }
    return MakeGoToPoint(this);
}

bool Self::ComputeDetourTarget(const CPed& ped) {
    // m_vStartPoint is used as-is, not refreshed from the ped.
    CColSphere sphere;
    ComputeAvoidSphere(ped, sphere);
    return ComputeRoute(this, ped, sphere);
}

bool Self::ComputeDetourTarget(const CPed& ped,
                               const CColSphere& sphere) {
    return ComputeRoute(this, ped, sphere);
}

bool Self::NearbyEntitiesInSphere(const CPed&, const CColSphere&,
                                  CEntity**, CEntity**) {
    return false;
}

void Self::ComputeSphere(CColSphere& sphere, CEntity** entities) {
    CVector centre(0.0f, 0.0f, 0.0f);
    int32 count = 0;
    for (int32 i = 0; i < 16; ++i) {
        if (!entities[i])
            continue;
        const CVector& pos = EntityPos(entities[i]);
        centre.x += pos.x;
        centre.y += pos.y;
        ++count;
    }
    // count 0: 1/0 is inf and 0*inf makes x/y NaN (quirk); the
    // z sum the original accumulates is discarded, centre z = 0.
    const float invCount = 1.0f / static_cast<float>(count);
    centre.x *= invCount;
    centre.y *= invCount;
    float maxDistSqr = 0.0f;
    for (int32 i = 0; i < 16; ++i) {
        if (!entities[i])
            continue;
        const CVector& pos = EntityPos(entities[i]);
        const float dx = pos.x - centre.x;
        const float dy = pos.y - centre.y;
        // Col-model bound radius, dereferenced unchecked.
        void* modelInfo =
            modelInfoPtrs[At<int16>(entities[i], 0x32)];
        const float boundRadius =
            At<float>(At<void*>(modelInfo, 0x30), 0x24);
        const float distSqr =
            dx * dx + dy * dy + boundRadius * boundRadius;
        maxDistSqr = std::fmax(distSqr, maxDistSqr);
    }
    // The binary adds a merged rodata constant 0.7 (0x73B404),
    // the same value as ms_fEntityAvoidRadius (INFERENSI that
    // the source named the static).
    sphere.Set(std::sqrt(maxDistSqr) + ms_fEntityAvoidRadius,
               centre, 0, 0, 255);
}

void Self::ComputeAvoidSphere(const CPed& ped, CColSphere& sphere) {
    CEntity* entities[16] = {};
    entities[0] = m_pEntity;
    ComputeSphere(sphere, entities);
    sphere.m_vecCentre.z = EntityPos(&ped).z;
}

void Self::SetUpIK(CPed* ped) {
    void* pad = ExtGetPad(0);
    if (ExtFindPlayerPed(-1) == ped && At<uint16>(pad, 0x110) == 0)
        return;
    if (!ExtGetIsOnScreen(ped))
        return;
    if (m_bDoingIK)
        return;
    if (ExtGetLookAtEntity(ikChainMan, ped))
        return;
    void* intelligence = At<void*>(ped, 0x538);
    if (ExtGetTaskSecondary(static_cast<uint8*>(intelligence) + 0x8,
                            5))
        return;
    if (m_pParent) {
        if (m_pParent->GetTaskType() == 917)
            return;
        if (m_pParent->GetTaskType() == 939)
            return;
    }
    const CVector& pos = EntityPos(ped);
    CVector dir(m_vTarget.x - pos.x, m_vTarget.y - pos.y,
                m_vTarget.z - pos.z);
    if (dir.x * dir.x + dir.y * dir.y + dir.z * dir.z <= 9.0f)
        return;
    dir.Normalise();
    // Matrix forward vector, dereferenced without a null check.
    const CVector& forward = At<CVector>(At<void*>(ped, 0x18), 0x10);
    const float dot =
        dir.x * forward.x + dir.y * forward.y + dir.z * forward.z;
    if (dot >= pedIkDiffDot)
        return;
    CVector lookPos(m_vTarget.x + dir.x * 2.0f,
                    m_vTarget.y + dir.y * 2.0f,
                    pos.z + dir.z * 2.0f + 0.61f);
    ExtLookAt(ikChainMan, "TaskAvoidEntity", ped, nullptr, 5000, -1,
              &lookPos, 0, 0.25f, 500, 3, 0);
    m_bDoingIK = 1;
}

CTask* Self::ControlSubTask(CPed* ped) {
    if (!m_pEntity) {
        QuitIK(ped);
        return nullptr;
    }
    SetUpIK(ped);
    void* intelligence = At<void*>(ped, 0x538);
    if (At<int32>(intelligence, 0x414) > stuckCounter) {
        QuitIK(ped);
        return nullptr;
    }
    const CVector& pos = EntityPos(ped);
    const CVector& entityPos = EntityPos(m_pEntity);
    const float dx = pos.x - entityPos.x;
    const float dy = pos.y - entityPos.y;
    const float dz = pos.z - entityPos.z;
    const float distSqr = dx * dx + dy * dy + dz * dz;
    const float r = objectAvoidDistance;
    // ((r+r)+(r+r))*r as written in the original (4r^2).
    if (distSqr <= ((r + r) + (r + r)) * r)
        return m_pSubTask;
    QuitIK(ped);
    return nullptr;
}
