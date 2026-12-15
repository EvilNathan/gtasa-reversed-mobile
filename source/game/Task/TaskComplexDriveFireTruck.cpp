#include "TaskComplexDriveFireTruck.h"

#include <cstddef>

#include "../Core/Vector.h" // CVector (fire location pointer)

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Raw fields reached in
// other classes: ped +0x585 byte bit0 bInVehicle (CPedFlags
// word 0 bit 8), +0x708 m_pMyVehicle; vehicle position via
// matrix pointer +0x18 (position at matrix+0x30) or
// entity+0x08 without a matrix; CFire +0x00 flags byte (bit3
// m_bBeingExtinguished), +0x04 m_vLocation (Core/Fire.h
// layout via FireManager.h).
//
// Quirks kept (TERAMATI): the ctor reloads m_pColleague
// after RegisterReference(m_pVehicle) before registering
// the colleague, so a vehicle registration that clears the
// colleague member skips the second registration; Clone
// does not copy m_pNearestFire (the inlined ctor resets it
// to nullptr); m_pSubTask is dereferenced without a null
// check in CreateNextSubTask/ControlSubTask, and
// ControlSubTask calls GetTaskType a second time on the
// non-710 path; ControlSubTask's 710 path dereferences
// m_pNearestFire without a null check; CreateSubTask(710)
// passes &m_pNearestFire->m_vLocation (fire+0x04, i.e.
// 0x04 when the fire is nullptr) without a null check;
// CreateFirstSubTask overwrites m_pNearestFire even when
// the search finds nothing, and ControlSubTask's 711 path
// leaves m_pNearestFire stale and re-searches inside the
// virtual CreateFirstSubTask; Clone/GetTaskType were
// header-inline in the original (weak symbols, TERAMATI
// via nm) and stay weak here, defined out-of-line.

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
void ExtSimpleCarDriveCtor(void* self, void* vehicle,
                           void* utility, bool driveAnyCar)
    asm("_ZN19CTaskSimpleCarDriveC1EP8CVehicle"
        "P28CTaskUtilityLineUpPedWithCarb");
void ExtDriveToPointCtor(void* self, void* vehicle,
                         const CVector& target,
                         float cruiseSpeed, int32 mode,
                         int32 desiredCarModel,
                         float targetRadius, int32 drivingStyle)
    asm("_ZN24CTaskComplexDriveToPointC1EP8CVehicleRK7CVector"
        "fiifi");
void ExtCarDriveWanderCtor(void* self, void* vehicle,
                           int32 drivingStyle, float cruiseSpeed)
    asm("_ZN26CTaskComplexCarDriveWanderC1EP8CVehicleif");
void* ExtFindNearestFire(void* fireManager, const CVector& pos,
                         bool ignoreExtinguishing,
                         bool ignoreScript)
    asm("_ZN12CFireManager15FindNearestFireERK7CVectorbb");
extern char gFireManager[] asm("gFireManager");
// Weak: resolved from the original binary at integration;
// host tests link with this null instead of stubbing a
// vtable (the inline-constructed 109 task then carries
// vptr 0x10 there, which tests must not assert on).
extern char vtUseWaterCannon[]
    asm("_ZTV26CTaskComplexUseWaterCannon")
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

bool PedInVehicle(const CPed* ped) {
    return (At<uint8>(ped, 0x585) & 0x1) != 0 &&
           At<void*>(ped, 0x708) != nullptr;
}

// Inline CTaskComplexUseWaterCannon(m_pNearestFire) exactly
// as the original builds it: allocation 0x20, CTaskComplex
// base ctor, vtable store, fire pointer at +0x18.
CTask* MakeUseWaterCannon(const void* fire) {
    void* task = ExtTaskNew(0x20);
    ExtComplexCtor(task);
    At<const void*>(task, 0x18) = fire;
    At<void*>(task, 0) = vtUseWaterCannon + 0x10;
    return static_cast<CTask*>(task);
}

CTask* MakeCarDriveWander(void* vehicle) {
    void* task = ExtTaskNew(0x38);
    ExtCarDriveWanderCtor(task, vehicle, 0, 10.0f);
    return static_cast<CTask*>(task);
}

} // namespace

using Self = CTaskComplexDriveFireTruck;

Self::CTaskComplexDriveFireTruck(CVehicle* vehicle,
                                 CPed* colleague,
                                 const bool isDriver)
    : m_pVehicle(vehicle), m_bIsDriver(isDriver),
      m_pColleague(colleague), m_pNearestFire(nullptr) {
    if (m_pVehicle)
        ExtRegisterReference(
            m_pVehicle,
            reinterpret_cast<void**>(&m_pVehicle));
    // Reloaded after the vehicle registration (quirk).
    if (m_pColleague)
        ExtRegisterReference(
            m_pColleague,
            reinterpret_cast<void**>(&m_pColleague));
}

Self::~CTaskComplexDriveFireTruck() {
    if (m_pVehicle)
        ExtCleanUpOldReference(
            m_pVehicle,
            reinterpret_cast<void**>(&m_pVehicle));
    if (m_pColleague)
        ExtCleanUpOldReference(
            m_pColleague,
            reinterpret_cast<void**>(&m_pColleague));
}

__attribute__((weak)) CTask* Self::Clone() const {
    // m_pNearestFire is not copied (quirk, TERAMATI).
    return new Self(m_pVehicle, m_pColleague, m_bIsDriver);
}

__attribute__((weak)) int32 Self::GetTaskType() const {
    return 107;
}

CTask* Self::CreateNextSubTask(CPed* ped) {
    // No null check on the subtask (quirk, TERAMATI).
    const int32 type = m_pSubTask->GetTaskType();
    if (type == 109) { // CTaskComplexUseWaterCannon done
        if (At<uint8>(ped, 0x585) & 0x1)
            return CreateFirstSubTask(ped); // virtual
        return nullptr;
    }
    if (type != 710) // CTaskComplexDriveToPoint
        return nullptr;
    if (!(At<uint8>(ped, 0x585) & 0x1))
        return nullptr;
    return MakeUseWaterCannon(m_pNearestFire);
}

CTask* Self::CreateSubTask(const int32 type, CPed* /*ped*/)
    const {
    switch (type) {
    case 109: // CTaskComplexUseWaterCannon
        return MakeUseWaterCannon(m_pNearestFire);
    case 709: { // CTaskSimpleCarDrive
        void* task = ExtTaskNew(0x78);
        ExtSimpleCarDriveCtor(task, m_pVehicle, nullptr, false);
        return static_cast<CTask*>(task);
    }
    case 710: { // CTaskComplexDriveToPoint
        void* task = ExtTaskNew(0x50);
        // &fire->m_vLocation with no null check: 0x04 when
        // m_pNearestFire is nullptr (quirk, TERAMATI).
        const CVector& target = At<CVector>(m_pNearestFire, 0x4);
        ExtDriveToPointCtor(task, m_pVehicle, target, 30.0f, 0,
                            -1, 25.0f, 2);
        return static_cast<CTask*>(task);
    }
    case 711: // CTaskComplexCarDriveWander
        return MakeCarDriveWander(m_pVehicle);
    default:
        return nullptr;
    }
}

CTask* Self::CreateFirstSubTask(CPed* ped) {
    if (!PedInVehicle(ped))
        return CreateSubTask(1302, ped); // finished: nullptr
    if (!m_bIsDriver)
        return CreateSubTask(709, ped);
    m_pNearestFire = static_cast<CFire*>(ExtFindNearestFire(
        gFireManager, EntityPos(m_pVehicle), true, true));
    return CreateSubTask(m_pNearestFire ? 710 : 711, ped);
}

CTask* Self::ControlSubTask(CPed* ped) {
    if (!PedInVehicle(ped))
        return CreateFirstSubTask(ped); // virtual
    // No null check on the subtask (quirk, TERAMATI).
    if (m_pSubTask->GetTaskType() == 710) {
        if (!m_bIsDriver)
            return m_pSubTask;
        // m_bBeingExtinguished, no null check (quirk).
        if (!(At<uint8>(m_pNearestFire, 0) & 0x8))
            return m_pSubTask;
        void* fire = ExtFindNearestFire(
            gFireManager, EntityPos(m_pVehicle), true, true);
        if (!fire)
            return MakeCarDriveWander(m_pVehicle);
        if (fire == m_pNearestFire)
            return m_pSubTask;
        m_pNearestFire = static_cast<CFire*>(fire);
        // Retarget the 710 subtask in place: m_vTarget at
        // +0x34 (DriveToPoint layout, TERAMATI).
        At<CVector>(m_pSubTask, 0x34) = At<CVector>(fire, 0x4);
        return m_pSubTask;
    }
    // Second GetTaskType call on this path (quirk).
    if (m_pSubTask->GetTaskType() != 711)
        return m_pSubTask;
    if (!m_bIsDriver)
        return m_pSubTask;
    void* fire = ExtFindNearestFire(
        gFireManager, EntityPos(m_pVehicle), true, true);
    if (!fire)
        return m_pSubTask;
    // m_pNearestFire stays stale; CreateFirstSubTask
    // searches again (quirk, TERAMATI).
    return CreateFirstSubTask(ped); // virtual
}
