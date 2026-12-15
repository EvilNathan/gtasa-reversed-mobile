#include "EventPotentialWalkIntoVehicle.h"

#include <cstdint>

// CEventPotentialWalkIntoVehicle reversed from the locked arm64
// libGTASA.so (SHA-256 12527bfd...), disassembly
// 0x446964..0x446C34 and 0x44D1D0..0x44D2C0. Status: reversed,
// NOT yet verified on device.
//
// Quirks preserved (TERAMATI):
//  - TakesPriorityOver always returns true; the other event is
//    never inspected.
//  - AffectsPed looks up the type-701 task and the simplest
//    active task, and calls CPed::IsPlayer, before any gate:
//    all three happen even for a dead ped. Only bit 0 of
//    IsPlayer/IsAlive and the low byte of IsGoToTask are read.
//  - A player ped with no type-701 task is rejected early
//    unless its simplest task is a go-to task; a non-player
//    ped skips that check entirely.
//  - With a type-508 task (CTaskComplexWalkRoundCar, INFERENSI
//    name from its reversed header) the event never affects
//    the ped; instead, when the task's vehicle is the threat
//    vehicle's towing/towed partner, the task is retargeted
//    onto the threat vehicle via SetNewVehicle, keeping the
//    direction bits (bits 2..5 of task+0x19, sign-extended).
//    That branch dereferences m_pThreatVehicle with no null
//    check once the task vehicle differs from it.
//  - Without a type-508 task, vehicle types -1, 7 and 8 are
//    rejected through the original (1 << (type + 1)) & 0x301
//    mask test, reproduced with unsigned arithmetic.
//  - The simplest active task's vtable slot 5 (GetTaskType,
//    INFERENSI name) is called with no null check on the task.
//    Type 900 (simple go-to point, INFERENSI) supplies the
//    target vector at task+0x14; a type-701 task (enter car
//    as driver, INFERENSI) overrides it with GetTargetPos(),
//    except that entering the threat vehicle itself when its
//    type is 4 is rejected. With neither, the event affects
//    the ped outright.
//  - Otherwise the closest surface point of the threat vehicle
//    to the ped is computed (return value ignored) and the
//    event affects the ped iff that point and the target point
//    hit different sides of the vehicle.
//  - CloneEditable goes through the parameter ctor, resetting
//    the CEvent/CEventEditableResponse base fields (the base
//    Clone() then copies the editable fields back over); a
//    full event pool makes the original construct on nullptr
//    (operator new is noexcept and unchecked).
//
// CPed/CVehicle/CTask stay opaque; fields are reached by DWARF
// offset and functions called through asm-labelled externals,
// like the other reversed classes. CPed +0x538 is
// m_pPedIntelligence (its +0x08 the task manager), +0x150 is
// CPhysical::m_pAttachToEntity and byte +0x585 bit 0 is
// CPedFlags::bInVehicle; CVehicle +0x638/+0x640 are
// m_pTowingVehicle/m_pVehicleBeingTowed and +0x738 is
// m_vehicleType (INFERENSI names from the reversed Ped.h /
// Vehicle.h, offsets TERAMATI).

namespace ext {

// ---- External functions (asm-labelled, original mangled names) ----
void* CEntity__RegisterReference(void*, void*)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void* CEntity__CleanUpOldReference(void*, void*)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
// Bool returns are read as uintptr_t: the original tests only
// bit 0 (IsPlayer, IsAlive) or the low byte (IsGoToTask).
uintptr_t CPed__IsPlayer(const void*) asm("_ZNK4CPed8IsPlayerEv");
uintptr_t CPed__IsAlive(const void*) asm("_ZNK4CPed7IsAliveEv");
void* CTaskManager__FindActiveTaskByType(const void*, int32)
    asm("_ZNK12CTaskManager20FindActiveTaskByTypeEi");
void* CTaskManager__GetSimplestActiveTask(const void*)
    asm("_ZNK12CTaskManager21GetSimplestActiveTaskEv");
uintptr_t CTask__IsGoToTask(const void*)
    asm("_ZN5CTask10IsGoToTaskEPKS_");
void CTaskComplexWalkRoundCar__SetNewVehicle(void*, void*, int32)
    asm("_ZN24CTaskComplexWalkRoundCar13SetNewVehicleEP8CVehiclei");

struct RawVector {
    float x, y, z;
};
// CTaskComplexEnterCar::GetTargetPos() returns a CVector by
// value (three floats in s0..s2, TERAMATI).
RawVector CTaskComplexEnterCar__GetTargetPos(void*)
    asm("_ZN20CTaskComplexEnterCar12GetTargetPosEv");
// Return value ignored by the original (TERAMATI).
void CPedGeometryAnalyser__ComputeClosestSurfacePoint(
    const void*, void*, RawVector&)
    asm("_ZN20CPedGeometryAnalyser26ComputeClosestSurfacePointERK4CPedR7CEntityR7CVector");
int32 CPedGeometryAnalyser__ComputeEntityHitSide(const RawVector&,
                                                 void*)
    asm("_ZN20CPedGeometryAnalyser20ComputeEntityHitSideERK7CVectorR7CEntity");

} // namespace ext

namespace {

template <typename T>
const T& field(const void* base, int offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const char*>(base) + offset);
}

const char* taskManager(const void* ped) {
    return field<const char*>(ped, 0x538) + 0x08;
}

// CTask vtable slot 5 (+0x28) is GetTaskType (INFERENSI name
// from the reversed CTask layout; slot TERAMATI). No null
// check in the original (quirk TERAMATI).
int32 taskType(const void* task) {
    using Fn = int32 (*)(const void*);
    void* const* vtable = field<void* const*>(task, 0);
    return reinterpret_cast<Fn>(vtable[5])(task);
}

} // namespace

CEventPotentialWalkIntoVehicle::CEventPotentialWalkIntoVehicle(
    CVehicle* vehicle, int32 moveState)
    : m_pThreatVehicle(vehicle), m_iMoveState(moveState) {
    if (m_pThreatVehicle)
        ext::CEntity__RegisterReference(m_pThreatVehicle,
                                        &m_pThreatVehicle);
}

CEventPotentialWalkIntoVehicle::~CEventPotentialWalkIntoVehicle() {
    if (m_pThreatVehicle)
        ext::CEntity__CleanUpOldReference(m_pThreatVehicle,
                                          &m_pThreatVehicle);
}

int32 CEventPotentialWalkIntoVehicle::GetEventType() const {
    return 56;
}

int32 CEventPotentialWalkIntoVehicle::GetEventPriority() const {
    return 29;
}

int32 CEventPotentialWalkIntoVehicle::GetLifeTime() const {
    return 0;
}

CEvent* CEventPotentialWalkIntoVehicle::CloneEditable() const {
    return new CEventPotentialWalkIntoVehicle(m_pThreatVehicle,
                                              m_iMoveState);
}

bool CEventPotentialWalkIntoVehicle::TakesPriorityOver(
    const CEvent&) const {
    return true;
}

bool CEventPotentialWalkIntoVehicle::AffectsPed(CPed* ped) const {
    // All three lookups happen before any gate (quirk TERAMATI).
    void* enterCarTask = ext::CTaskManager__FindActiveTaskByType(
        taskManager(ped), 701);
    void* simplest =
        ext::CTaskManager__GetSimplestActiveTask(taskManager(ped));
    uintptr_t isPlayer = ext::CPed__IsPlayer(ped);

    if (!enterCarTask && (isPlayer & 1) &&
        !(ext::CTask__IsGoToTask(simplest) & 0xFF))
        return false;
    if (!(ext::CPed__IsAlive(ped) & 1))
        return false;
    if (field<uint8>(ped, 0x585) & 1) // bInVehicle
        return false;
    if (m_iMoveState == 1)
        return false;

    void* walkRoundTask = ext::CTaskManager__FindActiveTaskByType(
        taskManager(ped), 508);
    if (walkRoundTask) {
        // The task's vehicle (+0x28) vs the threat vehicle and
        // its towing partners; m_pThreatVehicle is dereferenced
        // unchecked here (quirk TERAMATI).
        const void* taskVehicle =
            field<const void*>(walkRoundTask, 0x28);
        if (taskVehicle == m_pThreatVehicle)
            return false;
        const void* towed =
            field<const void*>(m_pThreatVehicle, 0x640);
        if (!towed || towed != taskVehicle) {
            const void* towing =
                field<const void*>(m_pThreatVehicle, 0x638);
            if (!towing || towing != taskVehicle)
                return false;
        }
        // Direction bits 2..5 of task+0x19, sign-extended from
        // bit 5 (the original's sbfx, TERAMATI).
        int32 direction = (field<uint8>(walkRoundTask, 0x19) >> 2) &
                          0xF;
        if (direction & 0x8)
            direction -= 0x10;
        ext::CTaskComplexWalkRoundCar__SetNewVehicle(
            walkRoundTask, m_pThreatVehicle, direction);
        return false;
    }

    if (field<const void*>(ped, 0x150)) // m_pAttachToEntity
        return false;
    if (!m_pThreatVehicle)
        return false;
    // Vehicle types -1, 7, 8 rejected via the original mask.
    uint32 shifted =
        static_cast<uint32>(field<int32>(m_pThreatVehicle, 0x738)) +
        1;
    if (shifted <= 9 && ((1u << shifted) & 0x301u))
        return false;

    ext::RawVector target{};
    bool haveTarget = false;
    if (taskType(simplest) == 900) {
        target = field<ext::RawVector>(simplest, 0x14);
        haveTarget = true;
    }
    if (enterCarTask) {
        // The enter-car task's target vehicle is at +0x18
        // (INFERENSI name m_pTargetVehicle, offset TERAMATI).
        if (field<const void*>(enterCarTask, 0x18) ==
                m_pThreatVehicle &&
            field<int32>(m_pThreatVehicle, 0x738) == 4)
            return false;
        target = ext::CTaskComplexEnterCar__GetTargetPos(
            enterCarTask);
        haveTarget = true;
    }
    if (!haveTarget)
        return true;

    ext::RawVector closest{};
    ext::CPedGeometryAnalyser__ComputeClosestSurfacePoint(
        ped, m_pThreatVehicle, closest);
    int32 closestSide =
        ext::CPedGeometryAnalyser__ComputeEntityHitSide(
            closest, m_pThreatVehicle);
    int32 targetSide =
        ext::CPedGeometryAnalyser__ComputeEntityHitSide(
            target, m_pThreatVehicle);
    return closestSide != targetSide;
}
