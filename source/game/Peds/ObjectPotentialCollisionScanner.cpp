#include "ObjectPotentialCollisionScanner.h"

#include <cstddef>
#include <cstring>

// CObjectPotentialCollisionScanner body; see
// ObjectPotentialCollisionScanner.h. External dependencies
// are declared with their original mangled names (TERAMATI
// via PLT/GOT relocations of the locked build). Fields are
// reached by raw offset because the canonical headers carry
// stand-ins that cannot be included together here:
//   CPed +0x08 placement position, +0x18 matrix pointer
//   (position at matrix+0x30), +0x538 m_pPedIntelligence,
//   +0x585 bInVehicle byte (CPedFlags bit 8), +0x708
//   m_pMyVehicle (names/offsets from Ped.h).
//   CPedIntelligence +0x08 CTaskManager, +0xC8 CEventGroup.
//   CTaskSimpleGoTo +0x10 m_nMoveState, +0x14 m_vecTarget
//   (TaskSimpleGoTo.h). CEntity +0x28 m_nFlags (bit 0
//   bUsesCollision), +0x32 m_nModelIndex (int16);
//   CObject +0x1A4 m_nObjectFlags (bit 0 bIsPickUp, bit 10
//   bHasBeenShattered). CBaseModelInfo +0x30 m_pColModel;
//   CColModel +0x24 m_sphereBound radius (CSphere at +0x18).
// Bool-returning callees are declared returning uint8 so
// the original's bit-0-only tests (tbnz/tbz, TERAMATI) are
// reproduced exactly; real bool returns only yield 0/1.

// Weak references only: these vtables are never
// defined/stubbed here (address point is +0x10, TERAMATI).
// The original writes them into the stack scanner (ctor /
// dtor inlined) but never reads the vptr back -- the base
// scan is a direct call -- so an unresolved weak reference
// is behaviour-identical.
extern char kVTableObjectScanner[] asm("_ZTV14CObjectScanner")
    __attribute__((weak));
extern char kVTableEntityScanner[] asm("_ZTV14CEntityScanner")
    __attribute__((weak));

// ---- external variables (original mangled names) ----
extern uint32 ext_timeMs asm("_ZN6CTimer22m_snTimeInMillisecondsE");
extern void* ext_modelInfoPtrs[]
    asm("_ZN10CModelInfo16ms_modelInfoPtrsE");

// ---- external functions (original mangled names) ----
struct Vec3 {
    float x, y, z;
};
void* TaskManagerGetSimplestActiveTask(const void* taskManager)
    asm("_ZNK12CTaskManager21GetSimplestActiveTaskEv");
uint8 TaskIsGoToTask(const void* task)
    asm("_ZN5CTask10IsGoToTaskEPKS_");
uint8 PedIsPlayer(const CPed* ped) asm("_ZNK4CPed8IsPlayerEv");
uint8 PedIsAlive(const CPed* ped) asm("_ZNK4CPed7IsAliveEv");
// CEntityScanner::ScanForEntitiesInRange(OBJECT_SCAN, ped),
// called directly, not through the vtable (TERAMATI).
void EntityScannerScan(void* scanner, int32 scanType,
                       const CPed& ped)
    asm("_ZN14CEntityScanner22ScanForEntitiesInRangeEiRK4CPed");
void EntityCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
Vec3 EntityGetBoundCentre(const void* entity)
    asm("_ZNK7CEntity14GetBoundCentreEv");
uint8 GeometryLineOfSightClearPed(const CPed& ped,
                                  const Vec3& target,
                                  void* entity, float& dist)
    asm("_ZN20CPedGeometryAnalyser21GetIsLineOfSightClearERK4CPedRK7CVectorR7CEntityRf");
uint8 GeometryLineOfSightClearVec(const Vec3& start,
                                  const Vec3& end, void* entity)
    asm("_ZN20CPedGeometryAnalyser21GetIsLineOfSightClearERK7CVectorS2_R7CEntity");
// Stack event (size 0x28, EventPotentialWalkIntoObject.h),
// constructed/destroyed exactly as the original calls them.
void EventWalkIntoObjectCtor(void* self, void* object,
                             int32 moveState)
    asm("_ZN29CEventPotentialWalkIntoObjectC1EP7CObjecti");
void EventWalkIntoObjectDtor(void* self)
    asm("_ZN29CEventPotentialWalkIntoObjectD1Ev");
void EventGroupAdd(void* group, void* event, bool persistent)
    asm("_ZN11CEventGroup3AddER6CEventb");

namespace {

template <typename T>
T& FieldAt(const void* base, std::size_t offset) {
    return *reinterpret_cast<T*>(
        reinterpret_cast<uintptr_t>(base) + offset);
}

// CPlaceable::GetPosition inlined (TERAMATI): matrix
// position when a matrix exists, placement otherwise.
const Vec3& PositionOf(const void* entity) {
    const void* matrix = FieldAt<void* const>(entity, 0x18);
    const void* pos = matrix
                          ? static_cast<const uint8*>(matrix) + 0x30
                          : static_cast<const uint8*>(entity) + 0x8;
    return *static_cast<const Vec3*>(pos);
}

// The stack CObjectScanner (0x98) with its ctor/dtor
// inlined as in the original (TERAMATI): memset(this + 8,
// 0, 0x90), timer period 16 at +0xC, vptr written but
// never read; on exit the vptr is reset to the base
// vtable and every entity slot plus m_pClosestEntity
// (+0x90) is CleanUpOldReference'd and nulled. Raw
// storage, not a constructed CObjectScanner, so this TU
// emits no vtable/typeinfo of its own.
struct StackObjectScanner {
    alignas(8) uint8 bytes[0x98];

    StackObjectScanner() {
        std::memset(bytes + 8, 0, 0x90);
        FieldAt<int32>(bytes, 0xC) = 16; // ms_iScanPeriod
        FieldAt<void*>(bytes, 0) = kVTableObjectScanner + 0x10;
    }
    ~StackObjectScanner() {
        FieldAt<void*>(bytes, 0) = kVTableEntityScanner + 0x10;
        for (std::size_t off = 0x10; off <= 0x90; off += 8) {
            void*& slot = FieldAt<void*>(bytes, off);
            if (slot) {
                EntityCleanUpOldReference(slot, &slot);
                slot = nullptr;
            }
        }
    }
    void* Closest() const {
        return FieldAt<void* const>(bytes, 0x90);
    }
};

} // namespace

const float CObjectPotentialCollisionScanner::
    ms_fObjectAvoidDistance = 7.5f; // 0x75D788
const float CObjectPotentialCollisionScanner::
    ms_fMinIntersectionLength = 0.5f; // 0x75D78C
const int32 CObjectPotentialCollisionScanner::ms_iPeriod =
    500; // 0x75D790

// 0x5B7A8C. The statics above are folded into the body by
// the original compiler (period 500, squared avoid
// distance 56.25 at 0x75D6CC, threshold 0.5; TERAMATI).
void CObjectPotentialCollisionScanner::
    ScanForObjectPotentialCollisionEvents(const CPed& ped) {
    // CTaskTimer gate inlined (TERAMATI): start when
    // inactive, un-stop by restarting the start time, then
    // scan only once start + duration <= now (unsigned).
    if (!m_timer.m_bIsActive) {
        m_timer.m_bIsActive = 1;
        m_timer.m_iStartTime = static_cast<int32>(ext_timeMs);
        m_timer.m_iDuration = ms_iPeriod;
    }
    if (m_timer.m_bIsStopped) {
        m_timer.m_bIsStopped = 0;
        m_timer.m_iStartTime = static_cast<int32>(ext_timeMs);
    }
    const uint32 now = ext_timeMs;
    if (static_cast<uint32>(m_timer.m_iStartTime +
                            m_timer.m_iDuration) > now)
        return;
    m_timer.m_iStartTime = static_cast<int32>(now);
    m_timer.m_iDuration = ms_iPeriod;
    m_timer.m_bIsActive = 1;

    void* intelligence = FieldAt<void* const>(&ped, 0x538);
    void* taskManager =
        static_cast<uint8*>(intelligence) + 0x8;

    int32 moveState = 1;
    void* task = TaskManagerGetSimplestActiveTask(taskManager);
    if (task && (TaskIsGoToTask(task) & 1))
        moveState = FieldAt<int32>(task, 0x10);
    const uint8 isPlayer = PedIsPlayer(&ped);
    if (moveState == 1)
        return;
    if (isPlayer & 1)
        return;

    // Fetched and tested a second time (quirk TERAMATI).
    task = TaskManagerGetSimplestActiveTask(taskManager);
    if (!task)
        return;
    if ((TaskIsGoToTask(task) & 1) == 0)
        return;
    const Vec3& target = FieldAt<const Vec3>(task, 0x14);

    StackObjectScanner scanner;
    // Inlined CObjectScanner::ScanForObjectsInRange gate:
    // in-vehicle (vehicle present AND flag set) or dead
    // skips the scan; cleanup still runs.
    if (FieldAt<void* const>(&ped, 0x708) &&
        (FieldAt<uint8>(&ped, 0x585) & 1))
        return;
    if ((PedIsAlive(&ped) & 1) == 0)
        return;
    EntityScannerScan(scanner.bytes, 2 /* OBJECT_SCAN */, ped);

    void* closest = scanner.Closest();
    if (!closest)
        return;
    if (FieldAt<uint16>(closest, 0x1A4) & 0x401)
        return; // bIsPickUp | bHasBeenShattered
    if ((FieldAt<uint8>(closest, 0x28) & 1) == 0)
        return; // !bUsesCollision

    const Vec3& pedPos = PositionOf(&ped);
    const Vec3& objPos = PositionOf(closest);
    const float dx = pedPos.x - objPos.x;
    const float dy = pedPos.y - objPos.y;
    const float dz = pedPos.z - objPos.z;
    if (dx * dx + dy * dy + dz * dz >=
        ms_fObjectAvoidDistance * ms_fObjectAvoidDistance)
        return;

    const Vec3 centre = EntityGetBoundCentre(closest);
    void* modelInfo =
        ext_modelInfoPtrs[FieldAt<int16>(closest, 0x32)];
    void* colModel = FieldAt<void* const>(modelInfo, 0x30);
    const float radius = FieldAt<float>(colModel, 0x24);
    if (pedPos.z - 1.0f > centre.z + radius)
        return;
    if (pedPos.z + 1.0f < centre.z - radius)
        return;

    float intersection = 0.0f;
    const uint8 clear = GeometryLineOfSightClearPed(
        ped, target, closest, intersection);
    if (intersection <= ms_fMinIntersectionLength)
        return;
    if (clear & 1)
        return;

    Vec3 start = pedPos;
    start.z -= 0.75f;
    if (GeometryLineOfSightClearVec(start, target, closest) & 1)
        return;

    alignas(8) uint8 event[0x28];
    EventWalkIntoObjectCtor(event, closest, moveState);
    EventGroupAdd(static_cast<uint8*>(intelligence) + 0xC8,
                  event, false);
    EventWalkIntoObjectDtor(event);
}
