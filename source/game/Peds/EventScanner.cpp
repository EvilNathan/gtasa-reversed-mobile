#include "EventScanner.h"

#include <cstddef>
#include <cstdlib> // std::rand (libc, not stubbed)

// CEventScanner bodies; see EventScanner.h. External
// dependencies are declared with their original mangled names
// (TERAMATI via direct calls / PLT / GOT relocations of the
// locked build). CPed / CPedIntelligence fields are reached by
// raw offset because Ped.h carries a stand-in
// CPedIntelligence and cannot be included here:
//   ped +0x538 m_pPedIntelligence, +0x584 m_nPedFlags (bit0
//   bIsStanding, bit8 bInVehicle, bit9 bIsInTheAir; names
//   INFERENSI from Ped.h flag order), +0x6AC m_nHealth,
//   +0x6F8 m_pEntityStandingOn, +0x708 m_pMyVehicle,
//   +0x900 m_pFire.
//   intelligence +0x08 CTaskManager, +0x70 event-handler
//   history (CEventHandler +0x08), +0xC8 CEventGroup,
//   +0x228 ped-scanner entity array (16 CEntity*), +0x2A8
//   ped-scanner closest ped (name INFERENSI), +0x2B0
//   CMentalState.
// Other raw offsets: CEntity +0x32 m_nModelIndex (int16),
// +0x4B m_areaCode; CFire +0x18 m_pEntityStartedFire;
// CVehicle +0x734 m_baseVehicleType; task +0x20 (a ped
// pointer, exact member BELUM TERBUKTI).

// Weak references only: these vtables are never
// defined/stubbed here (address point is +0x10, TERAMATI).
extern char kVTableEventOnFire[] asm("_ZTV12CEventOnFire")
    __attribute__((weak));
extern char kVTableEventEscalator[] asm("_ZTV15CEventEscalator")
    __attribute__((weak));

// ---- external variables (original mangled names) ----
extern uint32 ext_timeMs asm("_ZN6CTimer22m_snTimeInMillisecondsE");
// CPedAcquaintanceScanner::ms_iAcquaintanceScanPeriod
// (0x88C258, initial value 28 in .data, TERAMATI).
extern int32 ext_acquaintanceScanPeriod
    asm("_ZN23CPedAcquaintanceScanner26ms_iAcquaintanceScanPeriodE");
extern uint16 ext_miEscalatorStep asm("MI_ESCALATORSTEP");
extern uint16 ext_miEscalatorStep8 asm("MI_ESCALATORSTEP8");

// ---- external functions (original mangled names) ----
// Unreversed sub-scanners / mental state. Note the quirks
// TERAMATI in the original calls: the vehicle scan's entity
// array/count registers are never set by either caller (the
// callee never reads them in this build), and the ped
// potential-collision scan's `this` is left holding
// &m_vehicleCollisionScanner (that callee never reads `this`).
// nullptr/0 are passed for the former (INFERENSI, behaviour
// identical against the locked callee); the latter register
// value is reproduced exactly.
void VehicleCollisionScan(void* self, const CPed& ped,
                          void** entities, int32 count)
    asm("_ZN33CVehiclePotentialCollisionScanner38ScanForVehiclePotentialCollisionEventsERK4CPedPP7CEntityi");
void PedCollisionScan(const void* self, const CPed& ped,
                      CPed* closestPed)
    asm("_ZNK29CPedPotentialCollisionScanner34ScanForPedPotentialCollisionEventsERK4CPedPS0_");
void ObjectCollisionScan(void* self, const CPed& ped)
    asm("_ZN32CObjectPotentialCollisionScanner37ScanForObjectPotentialCollisionEventsERK4CPed");
bool AcquaintanceIsScanPermitted(const void* self, const CPed& ped)
    asm("_ZNK23CPedAcquaintanceScanner15IsScanPermittedERK4CPed");
void AcquaintanceFindClosest(void* self, CPed& ped, int32 type,
                             void** entities, int32 count,
                             CPed*& outPed, int32& outType)
    asm("_ZN23CPedAcquaintanceScanner23FindClosestAcquaintanceER4CPediPP7CEntityiRPS0_Ri");
void SexyPedScan(void* self, const CPed& ped, void** entities,
                 int32 count)
    asm("_ZN15CSexyPedScanner20ScanForSexyPedEventsERK4CPedPP7CEntityi");
void NearbyFireScan(void* self, const CPed& ped)
    asm("_ZN18CNearbyFireScanner18ScanForNearbyFiresERK4CPed");
void MentalStateProcess(void* self, const CPed& ped)
    asm("_ZN12CMentalState7ProcessERK4CPed");

// Already-reversed dependencies.
bool PedGeometryIsInAir(const CPed& ped)
    asm("_ZN20CPedGeometryAnalyser7IsInAirERK4CPed");
bool PedIsPlayer(const CPed* ped) asm("_ZNK4CPed8IsPlayerEv");
bool PedIsAlive(const CPed* ped) asm("_ZNK4CPed7IsAliveEv");
CPed* FindPlayerPed(int32 player) asm("_Z13FindPlayerPedi");
bool EventGroupAdd(void* group, void* event, bool priority)
    asm("_ZN11CEventGroup3AddER6CEventb");
bool EventGroupHasEventOfType(const void* group, const void* event)
    asm("_ZNK11CEventGroup14HasEventOfTypeEPK6CEvent");
void* HistoryGetCurrentEvent(const void* history)
    asm("_ZNK20CEventHandlerHistory15GetCurrentEventEv");
void* TaskManagerGetSimplestActiveTask(const void* taskManager)
    asm("_ZNK12CTaskManager21GetSimplestActiveTaskEv");
void* TaskManagerFindTaskByType(const void* taskManager, int32 slot,
                                int32 type)
    asm("_ZNK12CTaskManager14FindTaskByTypeEii");
// CWeapon::GenerateDamageEvent(CPed*, CEntity*, eWeaponType,
// int, ePedPieceTypes, int), static.
void GenerateDamageEvent(CPed* ped, void* entity, int32 weaponType,
                         int32 damage, int32 pieceType, int32 arg)
    asm("_ZN7CWeapon19GenerateDamageEventEP4CPedP7CEntity11eWeaponTypei14ePedPieceTypesi");

// Stack-event ctor/dtor pairs, exactly as called originally
// (C1/D1 for the derived events, base C2/D2 for the inlined
// CEventOnFire / CEventEscalator constructions).
void EventInAirCtor(void* self) asm("_ZN11CEventInAirC1Ev");
void EventInAirDtor(void* self) asm("_ZN11CEventInAirD1Ev");
void EventBaseCtor(void* self) asm("_ZN6CEventC2Ev");
void EventBaseDtor(void* self) asm("_ZN6CEventD2Ev");
void EventAreaCodesCtor(void* self, CPed* ped)
    asm("_ZN15CEventAreaCodesC1EP4CPed");
void EventAreaCodesDtor(void* self) asm("_ZN15CEventAreaCodesD1Ev");
void EventPedEnteredMyVehicleCtor(void* self, const CPed* ped,
                                  const void* vehicle, int32 door)
    asm("_ZN25CEventPedEnteredMyVehicleC1EPK4CPedPK8CVehiclei");
void EventPedEnteredMyVehicleDtor(void* self)
    asm("_ZN25CEventPedEnteredMyVehicleD1Ev");
// CEventDamage(CEntity*, uint32, eWeaponType, ePedPieceTypes,
// uint8, bool, bool); bool args mangle as b (TERAMATI).
void EventDamageCtor(void* self, void* inflictor, uint32 damageTime,
                     int32 weaponType, int32 pieceType,
                     uint8 pedHitDir, bool jumpedOutOfMovingCar,
                     bool witnessedInVehicle)
    asm("_ZN12CEventDamageC1EP7CEntityj11eWeaponType14ePedPieceTypeshbb");
void EventDamageDtor(void* self) asm("_ZN12CEventDamageD1Ev");

namespace {

template <typename T>
T& FieldAt(const void* base, std::size_t offset) {
    return *reinterpret_cast<T*>(
        reinterpret_cast<uintptr_t>(base) + offset);
}

// CTaskTimer zeroing as inlined in the original ctor: start,
// duration and the active/stopped bytes only; the timer tail
// padding is untouched (quirk TERAMATI).
void ZeroTimer(CTaskTimer& timer) {
    timer.m_iStartTime = 0;
    timer.m_iDuration = 0;
    timer.m_bIsActive = 0;
    timer.m_bIsStopped = 0;
}

void* IntelligenceOf(const CPed& ped) {
    return FieldAt<void*>(&ped, 0x538);
}

} // namespace

uint32 CEventScanner::m_sDeadPedWalkingTimer = 0;

// 0x5BBE5C. The attractor member's own ctor performs its
// inlined writes (activated, timer zeroed, Clear); the other
// sub-scanners are zeroed field by field. m_startTime is
// staggered by up to 3000 ms: the time is read before rand()
// (TERAMATI order), and only the low 16 bits of rand() count.
CEventScanner::CEventScanner() {
    ZeroTimer(m_vehicleCollisionScanner.m_timer);
    ZeroTimer(m_objectCollisionScanner.m_timer);
    ZeroTimer(m_acquaintanceScanner.m_timer);
    m_acquaintanceScanner.m_bActivatedEverywhere = true;
    m_acquaintanceScanner.m_bActivatedInVehicle = false;
    m_acquaintanceScanner.m_bActivatedDuringScriptCommands = false;
    ZeroTimer(m_sexyPedScanner.m_timer);
    ZeroTimer(m_fireScanner.m_timer);
    const int32 timeMs = static_cast<int32>(ext_timeMs);
    m_startTime =
        timeMs +
        static_cast<int32>(
            static_cast<float>(std::rand() & 0xFFFF) *
            1.52587890625e-05f * 3000.0f);
}

// 0x5BBF58, a bare ret in the original (the attractor member
// destructor is likewise empty).
CEventScanner::~CEventScanner() = default;

// 0x5BC4B8. Only the attractor scanner is cleared (quirk).
void CEventScanner::Clear() { m_attractorScanner.Clear(); }

// 0x5BBF5C.
void CEventScanner::ScanForEventsNow(const CPed& ped, const int arg) {
    if (arg != 0)
        return;
    CTaskTimer& timer = m_vehicleCollisionScanner.m_timer;
    if (timer.m_bIsActive) {
        // Restart with duration -1; m_bIsStopped is not
        // cleared (quirk TERAMATI).
        timer.m_bIsActive = 1;
        timer.m_iStartTime = static_cast<int32>(ext_timeMs);
        timer.m_iDuration = -1;
    }
    VehicleCollisionScan(&m_vehicleCollisionScanner, ped, nullptr, 0);
}

// 0x5BBF94.
void CEventScanner::ScanForEvents(CPed& ped) {
    if (ext_timeMs <= static_cast<uint32>(m_startTime))
        return;
    void* intelligence = IntelligenceOf(ped);
    void** entities =
        reinterpret_cast<void**>(static_cast<char*>(intelligence) +
                                 0x228);

    VehicleCollisionScan(&m_vehicleCollisionScanner, ped, nullptr, 0);
    PedCollisionScan(&m_vehicleCollisionScanner, ped,
                     FieldAt<CPed*>(intelligence, 0x2A8));
    ObjectCollisionScan(&m_objectCollisionScanner, ped);

    // Acquaintance scan, timer gate inlined (TERAMATI): an
    // inactive timer is armed for one period; a stopped timer
    // resumes from now and its stopped byte is cleared before
    // the out-of-time test, so it can fire in the same call.
    {
        CTaskTimer& timer = m_acquaintanceScanner.m_timer;
        if (!timer.m_bIsActive) {
            timer.m_iStartTime = static_cast<int32>(ext_timeMs);
            timer.m_bIsActive = 1;
            timer.m_iDuration = ext_acquaintanceScanPeriod;
        }
        int32 startTime;
        if (timer.m_bIsStopped) {
            timer.m_bIsStopped = 0;
            startTime = static_cast<int32>(ext_timeMs);
            timer.m_iStartTime = startTime;
        } else {
            startTime = timer.m_iStartTime;
        }
        if (static_cast<uint32>(startTime + timer.m_iDuration) <=
            ext_timeMs) {
            timer.m_iStartTime = static_cast<int32>(ext_timeMs);
            timer.m_bIsActive = 1;
            timer.m_iDuration = ext_acquaintanceScanPeriod;
            if (AcquaintanceIsScanPermitted(&m_acquaintanceScanner,
                                            ped)) {
                CPed* outPed = nullptr;
                int32 outType = -1;
                AcquaintanceFindClosest(&m_acquaintanceScanner, ped,
                                        -1, entities, 16, outPed,
                                        outType);
            }
        }
    }

    m_attractorScanner.ScanForAttractorsInRange(ped);
    NearbyFireScan(&m_fireScanner, ped);
    MentalStateProcess(static_cast<char*>(intelligence) + 0x2B0, ped);

    // One stack slot reused for every event below, as in the
    // original (largest is CEventDamage, 0x50).
    alignas(8) char event[0x50];
    void* eventGroup = static_cast<char*>(intelligence) + 0xC8;
    const uint64 pedFlags = FieldAt<uint64>(&ped, 0x584);

    if (!(pedFlags & 0x1)) { // !bIsStanding
        if ((pedFlags & 0x200) || PedGeometryIsInAir(ped)) {
            // bIsInTheAir already set, or newly in the air.
            EventInAirCtor(event);
            EventGroupAdd(eventGroup, event, false);
            EventInAirDtor(event);
            if (!FieldAt<void*>(&ped, 0x900))
                goto sexyPedScan;
            goto onFire;
        }
    }
    // Standing, or not in the air: clear bIsInTheAir unless
    // the current event is type 33 (INFERENSI: in-air event).
    // GetCurrentEvent is called twice when it returns non-null
    // (quirk TERAMATI); the second result is dereferenced
    // unchecked.
    if (FieldAt<uint64>(&ped, 0x584) & 0x200) {
        const void* history =
            static_cast<char*>(intelligence) + 0x70;
        if (HistoryGetCurrentEvent(history)) {
            void* current = HistoryGetCurrentEvent(history);
            using GetEventTypeFn = int32 (*)(const void*);
            auto getEventType = reinterpret_cast<GetEventTypeFn>(
                (*reinterpret_cast<void***>(current))[2]);
            if (getEventType(current) != 33)
                FieldAt<uint64>(&ped, 0x584) &= ~uint64(0x200);
        } else {
            FieldAt<uint64>(&ped, 0x584) &= ~uint64(0x200);
        }
    }
    if (!FieldAt<void*>(&ped, 0x900))
        goto sexyPedScan;

onFire:
    // CEventOnFire construction inlined: base ctor, then the
    // vtable pointer is overwritten (TERAMATI).
    EventBaseCtor(event);
    *reinterpret_cast<void**>(event) = kVTableEventOnFire + 0x10;
    if (!PedIsPlayer(&ped)) {
        void* task = TaskManagerGetSimplestActiveTask(
            static_cast<char*>(intelligence) + 0x8);
        if (task) {
            // CTask::MakeAbortable(ped, 1, event), vtable
            // slot 7 (TERAMATI offset +0x38).
            using MakeAbortableFn = bool (*)(void*, CPed*, int32,
                                             const void*);
            auto makeAbortable = reinterpret_cast<MakeAbortableFn>(
                (*reinterpret_cast<void***>(task))[7]);
            if (!makeAbortable(task, &ped, 1, event)) {
                void* fire = FieldAt<void*>(&ped, 0x900);
                GenerateDamageEvent(
                    &ped, FieldAt<void*>(fire, 0x18), 37, 5, 3, 0);
                EventBaseDtor(event);
                goto sexyPedScan;
            }
        }
    }
    EventGroupAdd(eventGroup, event, false);
    EventBaseDtor(event);

sexyPedScan:
    SexyPedScan(&m_sexyPedScanner, ped, entities, 16);

    // Area codes: first task found in slot order 4, 3, 1, 2
    // for type 1000 (quirk TERAMATI); if that task's ped is
    // standing on an entity in a different area than this
    // ped's standing entity, queue CEventAreaCodes.
    intelligence = IntelligenceOf(ped);
    {
        const void* taskManager =
            static_cast<char*>(intelligence) + 0x8;
        void* task = TaskManagerFindTaskByType(taskManager, 4, 1000);
        if (!task)
            task = TaskManagerFindTaskByType(taskManager, 3, 1000);
        if (!task)
            task = TaskManagerFindTaskByType(taskManager, 1, 1000);
        if (!task)
            task = TaskManagerFindTaskByType(taskManager, 2, 1000);
        if (task) {
            void* taskPed = FieldAt<void*>(task, 0x20);
            if (taskPed) {
                void* taskStanding = FieldAt<void*>(taskPed, 0x6F8);
                void* standing = FieldAt<void*>(&ped, 0x6F8);
                if (taskStanding && standing &&
                    FieldAt<uint8>(taskStanding, 0x4B) !=
                        FieldAt<uint8>(standing, 0x4B)) {
                    EventAreaCodesCtor(event, &ped);
                    EventGroupAdd(
                        static_cast<char*>(IntelligenceOf(ped)) + 0xC8,
                        event, false);
                    EventAreaCodesDtor(event);
                }
            }
        }
    }

    // Escalator: standing on an escalator-step model.
    {
        void* standing = FieldAt<void*>(&ped, 0x6F8);
        if (standing) {
            const int16 modelIndex = FieldAt<int16>(standing, 0x32);
            if (modelIndex == static_cast<int16>(ext_miEscalatorStep) ||
                modelIndex ==
                    static_cast<int16>(ext_miEscalatorStep8)) {
                EventBaseCtor(event);
                *reinterpret_cast<void**>(event) =
                    kVTableEventEscalator + 0x10;
                EventGroupAdd(
                    static_cast<char*>(IntelligenceOf(ped)) + 0xC8,
                    event, false);
                EventBaseDtor(event);
            }
        }
    }

    // Player entered this ped's vehicle (base vehicle type 5).
    if (FieldAt<uint8>(&ped, 0x585) & 0x1) { // bInVehicle
        void* vehicle = FieldAt<void*>(&ped, 0x708);
        if (vehicle && FieldAt<int32>(vehicle, 0x734) == 5 &&
            !PedIsPlayer(&ped)) {
            CPed* player = FindPlayerPed(-1);
            // Player's +0x6F8 compared against the vehicle
            // (TERAMATI offset; member name INFERENSI).
            if (FieldAt<void*>(player, 0x6F8) == vehicle) {
                // FindPlayerPed is called again for the event
                // argument (quirk TERAMATI).
                EventPedEnteredMyVehicleCtor(event, FindPlayerPed(-1),
                                             vehicle, 10);
                // m_iTaskType overwritten after construction
                // (quirk TERAMATI).
                FieldAt<int16>(event, 0xE) = 706;
                EventGroupAdd(
                    static_cast<char*>(IntelligenceOf(ped)) + 0xC8,
                    event, false);
                EventPedEnteredMyVehicleDtor(event);
            }
        }
    }

    // Dead ped still walking: health exhausted but IsAlive,
    // throttled by the shared static timer (2000 ms).
    if (FieldAt<float>(&ped, 0x6AC) > 0.0f)
        return;
    if (!PedIsAlive(&ped))
        return;
    if (ext_timeMs <= m_sDeadPedWalkingTimer)
        return;
    EventDamageCtor(event, nullptr, 0, 55, 3, 0, false, false);
    if (!EventGroupHasEventOfType(
            static_cast<char*>(IntelligenceOf(ped)) + 0xC8, event)) {
        GenerateDamageEvent(&ped, nullptr, 54, 10, 3, 0);
        m_sDeadPedWalkingTimer = ext_timeMs + 2000;
    }
    EventDamageDtor(event);
}
