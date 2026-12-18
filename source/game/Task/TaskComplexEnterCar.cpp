#include "TaskComplexEnterCar.h"

#include <cmath>
#include <cstdlib>
#include <cstring>
#include <new>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Raw field offsets:
// ped +0x08 position (when no matrix), +0x18 matrix ptr
// (position at matrix+0x30), +0x28 flag qword (bit 0 cleared
// before entering, set when quitting), +0x65 byte bit 0,
// +0x538 intelligence ptr, +0x540 ptr (int at +0x20 zeroed
// for the player), +0x584/+0x585 flag bytes (0x585 bit 0 =
// in vehicle, INFERENSI), +0x587 byte bit 5, +0x6AC float
// (health, INFERENSI), +0x708 vehicle ptr, +0x720 int
// (pad index); vehicle +0x08 position, +0x18 matrix ptr
// (right/forwards at matrix+0x00/+0x10, position +0x30),
// +0x32 model int16, +0x500 cruise-speed byte, +0x569 byte
// bits 1/2, +0x5A byte, +0x5A0 driver, +0x5A8.. passengers
// (8 slots), +0x5E9 getting-in count, +0x5EC byte, +0x5F8
// ptr, +0x68 move-speed vector (x/y used), +0x734/+0x738
// vehicle-type ints, +0x758 damage manager, +0x771 byte
// bit 0, +0x800 byte bit 3; handling (vehicle +0x4A8)
// +0xCC int bit 9, +0xCD byte bit 1, +0xDE byte; group
// +0x10 membership, +0x60 intelligence; intelligence +0xC8
// event group. Virtual slots called raw: vehicle slot 39
// (0x138, door query, name BELUM TERBUKTI), ped slot 24
// (0xC0, name BELUM TERBUKTI).

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void ExtTaskComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
void* ExtGetColModel(void* entity) asm("_ZN7CEntity11GetColModelEv");
void ExtUtilityCtor(void* self, const CVector& vec, int32 a,
                    int32 b, int32 door)
    asm("_ZN28CTaskUtilityLineUpPedWithCarC1ERK7CVectoriii");
void ExtUtilityDtor(void* self)
    asm("_ZN28CTaskUtilityLineUpPedWithCarD1Ev");
bool ExtIsPlayer(const void* ped) asm("_ZNK4CPed8IsPlayerEv");
bool ExtIsAlive(const void* ped) asm("_ZNK4CPed7IsAliveEv");
void ExtSetMoveState(void* ped, int32 state)
    asm("_ZN4CPed12SetMoveStateE10eMoveState");
void ExtSetRealMoveAnim(void* ped)
    asm("_ZN10CPlayerPed15SetRealMoveAnimEv");
void* ExtGetTaskDuck(const void* intelligence, bool a)
    asm("_ZNK16CPedIntelligence11GetTaskDuckEb");
void ExtAddTaskPrimaryMaybeInGroup(void* intelligence, void* task,
                                   bool a)
    asm("_ZN16CPedIntelligence26AddTaskPrimaryMaybeInGroupEP5CTaskb");
bool ExtIsFriendlyWith(const void* intelligence, const void* ped)
    asm("_ZNK16CPedIntelligence14IsFriendlyWithERK4CPed");
bool ExtIsGroupLeader(void* ped)
    asm("_ZN10CPedGroups13IsGroupLeaderEP4CPed");
void* ExtGetPedsGroup(const void* ped)
    asm("_ZN10CPedGroups12GetPedsGroupEPK4CPed");
bool ExtAreInSameGroup(const void* a, const void* b)
    asm("_ZN10CPedGroups14AreInSameGroupEPK4CPedS2_");
bool ExtIsLeader(const void* membership, const void* ped)
    asm("_ZNK19CPedGroupMembership8IsLeaderEPK4CPed");
void ExtGroupAddEvent(void* intelligence, void* event)
    asm("_ZN21CPedGroupIntelligence8AddEventER6CEvent");
void* ExtEventNew(std::size_t size) asm("_ZN6CEventnwEm");
void ExtEventCtor(void* self) asm("_ZN6CEventC2Ev");
void ExtEventEditableResponseCtor(void* self)
    asm("_ZN22CEventEditableResponseC2Ev");
void ExtEventGroupEventCtor(void* self, void* ped, void* event)
    asm("_ZN16CEventGroupEventC1EP4CPedP6CEvent");
void ExtEventGroupEventDtor(void* self)
    asm("_ZN16CEventGroupEventD1Ev");
void ExtEventCopCarCtor(void* self, void* ped, void* vehicle)
    asm("_ZN23CEventCopCarBeingStolenC1EP4CPedP8CVehicle");
void ExtEventCopCarDtor(void* self)
    asm("_ZN23CEventCopCarBeingStolenD1Ev");
void ExtEventDraggedOutCtor(void* self, const void* vehicle,
                            const void* ped, bool a)
    asm("_ZN19CEventDraggedOutCarC1EPK8CVehiclePK4CPedb");
void ExtEventDraggedOutDtor(void* self)
    asm("_ZN19CEventDraggedOutCarD1Ev");
void* ExtGetEventGlobalGroup() asm("_Z19GetEventGlobalGroupv");
void ExtEventGroupAdd(void* group, void* event, bool a)
    asm("_ZN11CEventGroup3AddER6CEventb");
void ExtClearGettingInFlags(void* vehicle, uint8 flags)
    asm("_ZN8CVehicle19ClearGettingInFlagsEh");
void ExtSetGettingInFlags(void* vehicle, uint8 flags)
    asm("_ZN8CVehicle17SetGettingInFlagsEh");
bool ExtIsLawEnforcementVehicle(const void* vehicle)
    asm("_ZNK8CVehicle23IsLawEnforcementVehicleEv");
bool ExtIsDriver(const void* vehicle, const void* ped)
    asm("_ZNK8CVehicle8IsDriverEPK4CPed");
int32 ExtGetDoorStatus(const void* damage, int32 door)
    asm("_ZNK14CDamageManager13GetDoorStatusEi");
void ExtSetDoorStatus(void* damage, int32 door, uint32 status)
    asm("_ZN14CDamageManager13SetDoorStatusEij");
void* ExtFindPlayerPed(int32 a) asm("_Z13FindPlayerPedi");
void ExtSetLastTargetVehicle(void* playerInfo, void* vehicle)
    asm("_ZN11CPlayerInfo20SetLastTargetVehicleEP8CVehicle");
void* ExtGetPad(int32 a) asm("_ZN4CPad6GetPadEi");
float ExtAimWeaponLeftRight(void* pad, void* ped, bool* a)
    asm("_ZN4CPad18AimWeaponLeftRightEP4CPedPb");
int32 ExtAimWeaponUpDown(void* pad, void* ped, bool* a)
    asm("_ZN4CPad15AimWeaponUpDownEP4CPedPb");
int32 ExtGetAccelerate(void* pad) asm("_ZN4CPad13GetAccelerateEv");
int32 ExtGetBrake(void* pad) asm("_ZN4CPad8GetBrakeEv");
void ExtSetHelpMessage(const char* key, uint16* text, bool a,
                       bool b, bool c, uint32 d)
    asm("_ZN4CHud14SetHelpMessageEPKcPtbbbj");
uint16* ExtTextGet(void* text, const char* key)
    asm("_ZN5CText3GetEPKc");
void ExtLookAt(void* manager, const char* name, void* ped,
               void* entity, int32 a, int32 duration, void* vec,
               uint8 b, float blend, int32 c, int32 d, uint8 e)
    asm("_ZN16IKChainManager_c6LookAtEPcP4CPedP7CEntityiiP5RwV3dh"
        "fiih");

// CCarEnterExit (already reversed in TaskCarUtils.cpp).
int32 ExtComputeDoorFlag(const void* vehicle, int32 door, bool a)
    asm("_ZN13CCarEnterExit15ComputeDoorFlagERK8CVehicleib");
bool ExtCarHasDoorToOpen(const void* vehicle, int32 door)
    asm("_ZN13CCarEnterExit16CarHasDoorToOpenERK8CVehiclei");
bool ExtCarHasOpenableDoor(const void* vehicle, int32 door,
                           const void* ped)
    asm("_ZN13CCarEnterExit18CarHasOpenableDoorERK8CVehicleiRK4CPed");
bool ExtIsVehicleHealthy(const void* vehicle)
    asm("_ZN13CCarEnterExit16IsVehicleHealthyERK8CVehicle");
bool ExtIsPedHealthy(const void* ped)
    asm("_ZN13CCarEnterExit12IsPedHealthyERK4CPed");
bool ExtIsPlayerToQuitCarEnter(const void* ped, const void* vehicle,
                               int32 startTime, const void* task)
    asm("_ZN13CCarEnterExit22IsPlayerToQuitCarEnterERK4CPedRK8CVehicle"
        "iP5CTask");
void* ExtComputeSlowJackedPed(const void* vehicle, int32 door)
    asm("_ZN13CCarEnterExit20ComputeSlowJackedPedERK8CVehiclei");
bool ExtGetNearestCarDoor(const void* ped, const void* vehicle,
                          CVector& pos, int32& door)
    asm("_ZN13CCarEnterExit17GetNearestCarDoorERK4CPedRK8CVehicle"
        "R7CVectorRi");
bool ExtCarHasDoorToClose(const void* vehicle, int32 door)
    asm("_ZN13CCarEnterExit17CarHasDoorToCloseERK8CVehiclei");
bool ExtIsCarDoorInUse(const void* vehicle, int32 a, int32 b)
    asm("_ZN13CCarEnterExit14IsCarDoorInUseERK8CVehicleii");
bool ExtIsCarDoorReady(const void* vehicle, int32 door)
    asm("_ZN13CCarEnterExit14IsCarDoorReadyERK8CVehiclei");
bool ExtCarHasPartiallyOpenDoor(const void* vehicle, int32 door)
    asm("_ZN13CCarEnterExit23CarHasPartiallyOpenDoorERK8CVehiclei");
void ExtMakeUndraggedPassengerPedsLeaveCar(const void* vehicle,
                                           const void* dragged,
                                           const void* entering)
    asm("_ZN13CCarEnterExit34MakeUndraggedPassengerPedsLeaveCar"
        "ERK8CVehiclePK4CPedS5_");
int32 ExtComputePassengerIndexFromCarDoor(const void* vehicle,
                                          int32 door)
    asm("_ZN13CCarEnterExit32ComputePassengerIndexFromCarDoor"
        "ERK8CVehiclei");
int32 ExtComputeTargetDoorToExit(const void* vehicle,
                                 const void* ped)
    asm("_ZN13CCarEnterExit23ComputeTargetDoorToExitERK8CVehicle"
        "RK4CPed");
bool ExtIsCarSlowJackRequired(const void* vehicle, int32 door,
                              const void* ped)
    asm("_ZN13CCarEnterExit21IsCarSlowJackRequiredERK8CVehiclei"
        "RK4CPed");
bool ExtIsCarQuickJackPossible(const void* vehicle, int32 door,
                               const void* ped)
    asm("_ZN13CCarEnterExit22IsCarQuickJackPossibleERK8CVehiclei"
        "RK4CPed");
extern const float msMaxSpeedCanDrag
    asm("_ZN13CCarEnterExit26ms_fMaxSpeed_CanDragPedOutE");
extern const float msMaxSpeedPlayerCanDrag
    asm("_ZN13CCarEnterExit32ms_fMaxSpeed_PlayerCanDragPedOutE");

// Subtask constructors (unmapped in the ledger).
void ExtStandStillCtor(void* self, int32 time, bool a, bool b,
                       float radius)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
void ExtStandStillDtor(void* self)
    asm("_ZN21CTaskSimpleStandStillD1Ev");
bool ExtStandStillProcessPed(void* self, void* ped)
    asm("_ZN21CTaskSimpleStandStill10ProcessPedEP4CPed");
void ExtCarSetPedOutCtor(void* self, void* vehicle, int32 door,
                         bool a)
    asm("_ZN23CTaskSimpleCarSetPedOutC1EP8CVehicleib");
void ExtCarSetPedOutDtor(void* self)
    asm("_ZN23CTaskSimpleCarSetPedOutD1Ev");
bool ExtCarSetPedOutProcessPed(void* self, void* ped)
    asm("_ZN23CTaskSimpleCarSetPedOut10ProcessPedEP4CPed");
void ExtPositionPedOutOfCollision(void* ped, void* vehicle,
                                  int32 door)
    asm("_ZN23CTaskSimpleCarSetPedOut25PositionPedOutOfCollision"
        "EP4CPedP8CVehiclei");
void ExtCloseDoorOutsideCtor(void* self, void* vehicle, int32 door,
                             void* lineUp)
    asm("_ZN34CTaskSimpleCarCloseDoorFromOutsideC1EP8CVehiclei"
        "P28CTaskUtilityLineUpPedWithCar");
void ExtCloseDoorOutsideDtor(void* self)
    asm("_ZN34CTaskSimpleCarCloseDoorFromOutsideD1Ev");
bool ExtCloseDoorOutsideMakeAbortable(void* self, void* ped,
                                      int32 priority,
                                      const void* event)
    asm("_ZN34CTaskSimpleCarCloseDoorFromOutside13MakeAbortable"
        "EP4CPediPK6CEvent");
void ExtGoToCarDoorCtor(void* self, void* vehicle, int32 moveState,
                        bool asDriver, int32 seat, float a, float b,
                        float c, int32 d)
    asm("_ZN36CTaskComplexGoToCarDoorAndStandStillC1EP8CVehicleibi"
        "fffi");
extern const float goToTargetRadius
    asm("_ZN36CTaskComplexGoToCarDoorAndStandStill16ms_fTargetRadiusE");
extern const float goToSlowDownDistance
    asm("_ZN36CTaskComplexGoToCarDoorAndStandStill20ms_fSlowDownDistanceE");
extern const float goToMaxSeekDistance
    asm("_ZN36CTaskComplexGoToCarDoorAndStandStill19ms_fMaxSeekDistanceE");
extern const int32 goToMaxSeekTime
    asm("_ZN36CTaskComplexGoToCarDoorAndStandStill15ms_iMaxSeekTimeE");
void ExtCarAlignCtor(void* self, void* vehicle, const CVector& pos,
                     int32 door, void* lineUp)
    asm("_ZN19CTaskSimpleCarAlignC1EP8CVehicleRK7CVectori"
        "P28CTaskUtilityLineUpPedWithCar");
void ExtOpenDoorOutsideCtor(void* self, void* vehicle, int32 door,
                            void* lineUp, bool a)
    asm("_ZN33CTaskSimpleCarOpenDoorFromOutsideC1EP8CVehiclei"
        "P28CTaskUtilityLineUpPedWithCarb");
void ExtOpenLockedDoorCtor(void* self, void* vehicle, int32 door,
                           void* lineUp)
    asm("_ZN39CTaskSimpleCarOpenLockedDoorFromOutsideC1EP8CVehiclei"
        "P28CTaskUtilityLineUpPedWithCar");
void ExtPickUpBikeCtor(void* self, void* vehicle, int32 door,
                       void* lineUp)
    asm("_ZN21CTaskSimplePickUpBikeC1EP8CVehiclei"
        "P28CTaskUtilityLineUpPedWithCar");
void ExtCloseDoorInsideCtor(void* self, void* vehicle, int32 door,
                            void* lineUp)
    asm("_ZN33CTaskSimpleCarCloseDoorFromInsideC1EP8CVehiclei"
        "P28CTaskUtilityLineUpPedWithCar");
void ExtCarGetInCtor(void* self, void* vehicle, int32 door,
                     void* lineUp)
    asm("_ZN19CTaskSimpleCarGetInC1EP8CVehiclei"
        "P28CTaskUtilityLineUpPedWithCar");
void ExtCarShuffleCtor(void* self, void* vehicle, int32 door,
                       void* lineUp)
    asm("_ZN21CTaskSimpleCarShuffleC1EP8CVehiclei"
        "P28CTaskUtilityLineUpPedWithCar");
void ExtWaitForDoorCtor(void* self, void* vehicle, int32 door,
                        int32 opposite)
    asm("_ZN37CTaskSimpleCarWaitForDoorNotToBeInUseC1EP8CVehicleii");
void ExtSetPedInAsPassengerCtor(void* self, void* vehicle,
                                int32 door, void* lineUp)
    asm("_ZN33CTaskSimpleCarSetPedInAsPassengerC1EP8CVehiclei"
        "P28CTaskUtilityLineUpPedWithCar");
void ExtSetPedInAsDriverCtor(void* self, void* vehicle, void* lineUp)
    asm("_ZN30CTaskSimpleCarSetPedInAsDriverC1EP8CVehicle"
        "P28CTaskUtilityLineUpPedWithCar");
void ExtSlowDragPedOutCtor(void* self, void* vehicle, int32 door,
                           void* lineUp, bool a)
    asm("_ZN28CTaskSimpleCarSlowDragPedOutC1EP8CVehiclei"
        "P28CTaskUtilityLineUpPedWithCarb");
void ExtWaitUntilPedOutCtor(void* self, void* ped, const CVector& vec)
    asm("_ZN31CTaskSimpleWaitUntilPedIsOutCarC1EP4CPedRK7CVector");
void ExtFallAndGetUpCtor(void* self, int32 anim, int32 group,
                         int32 time)
    asm("_ZN24CTaskComplexFallAndGetUpC1E11AnimationId12AssocGroupIdi");
void ExtSlowBeDraggedOutCtor(void* self, void* vehicle, int32 door)
    asm("_ZN41CTaskComplexCarSlowBeDraggedOutAndStandUpC1EP8CVehiclei");
void ExtBikeJackedCtor(void* self, void* vehicle, int32 a, int32 b,
                       void* ped, bool c)
    asm("_ZN21CTaskSimpleBikeJackedC1EP8CVehicleiiP4CPedb");

extern int32 timeInMilliseconds
    asm("_ZN6CTimer22m_snTimeInMillisecondsE");
extern int32 skipState asm("_ZN10CGameLogic9SkipStateE");
extern bool displayedQuitHelp
    asm("_ZN10CPlayerPed39bHasDisplayedPlayerQuitEnterCarHelpTextE");
extern char pads[] asm("Pads");
extern char theText[] asm("TheText");
extern char ikChainMan[] asm("g_ikChainMan");
extern char players[] asm("_ZN6CWorld7PlayersE");
extern uint8 playerInFocus asm("_ZN6CWorld13PlayerInFocusE");
// File-static table in the original (0x75FB28); an extern to
// a _ZL symbol can never bind, so define it locally.
const float movementRates[3] asm("_ZL14MOVEMENT_RATES") = {
    0.1f, 0.2f, 0.2f};
} // extern "C"
} // namespace
// Outside extern "C"/anonymous namespace: returns CVector.
extern CVector ExtGetPositionToOpenCarDoor(const void* vehicle,
                                           int32 door)
    asm("_ZN13CCarEnterExit24GetPositionToOpenCarDoorERK8CVehiclei");
namespace {

// Weak vtable references for the inline-constructed objects,
// so host tests link with these null instead of stubbing
// vtables (pattern from TaskComplexLeaveCar.cpp).
extern "C" {
extern char vtEnterBoat[] asm("_ZTV29CTaskComplexEnterBoatAsDriver")
    __attribute__((weak));
extern char vtLeaveCar[] asm("_ZTV20CTaskComplexLeaveCar")
    __attribute__((weak));
extern char vtLeaveCarAndDie[] asm("_ZTV26CTaskComplexLeaveCarAndDie")
    __attribute__((weak));
extern char vtCarDrive[] asm("_ZTV19CTaskSimpleCarDrive")
    __attribute__((weak));
extern char vtCarDriveTimed[] asm("_ZTV24CTaskSimpleCarDriveTimed")
    __attribute__((weak));
extern char vtSimpleNone[] asm("_ZTV15CTaskSimpleNone")
    __attribute__((weak));
extern char vtLeaderQuit[]
    asm("_ZTV35CEventLeaderQuitEnteringCarAsDriver")
    __attribute__((weak));
extern char vtLeaderEntered[]
    asm("_ZTV30CEventLeaderEnteredCarAsDriver")
    __attribute__((weak));
extern char vtLeaderExited[]
    asm("_ZTV29CEventLeaderExitedCarAsDriver")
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

void SetVTable(void* obj, char* vtable) {
    At<void*>(obj, 0) =
        vtable ? static_cast<void*>(vtable + 0x10) : nullptr;
}

const CVector& EntityPos(const void* entity) {
    void* matrix = At<void*>(entity, 0x18);
    const uint8* base = matrix
        ? static_cast<const uint8*>(matrix) + 0x30
        : reinterpret_cast<const uint8*>(entity) + 0x8;
    return *reinterpret_cast<const CVector*>(base);
}

using Self = CTaskComplexEnterCar;

// Inline CTaskComplexEnterBoatAsDriver(vehicle), size 0x20:
// only the vehicle field at +0x18 is written (TERAMATI).
CTask* MakeEnterBoat(CVehicle* vehicle) {
    void* task = ExtTaskNew(0x20);
    ExtTaskComplexCtor(task);
    SetVTable(task, vtEnterBoat);
    At<CVehicle*>(task, 0x18) = vehicle;
    if (vehicle)
        ExtRegisterReference(vehicle,
                             &At<void*>(task, 0x18));
    return static_cast<CTask*>(task);
}

// Inline CTaskComplexLeaveCar, size 0x50. The two call
// shapes write different field values (TERAMATI): the plain
// leave (door 0) stores halfword 1 at +0x28, blend 4, speed
// 1; the dragged-driver leave stores the exit door, halfword
// 0x100, blend 1, speed 4. dieAnim is 15 in both.
CTask* MakeLeaveCar(CVehicle* vehicle, int32 door, uint16 flags28,
                    float blend, float speed) {
    void* task = ExtTaskNew(0x50);
    ExtTaskComplexCtor(task);
    SetVTable(task, vtLeaveCar);
    At<CVehicle*>(task, 0x18) = vehicle;
    At<int32>(task, 0x20) = door;
    At<int32>(task, 0x24) = 0;
    At<uint16>(task, 0x28) = flags28;
    At<uint8>(task, 0x2A) = 0;
    At<void*>(task, 0x30) = nullptr;
    At<uint16>(task, 0x38) = 0;
    At<int32>(task, 0x3C) = 15;
    At<float>(task, 0x40) = blend;
    At<float>(task, 0x44) = speed;
    At<uint8>(task, 0x48) = 0;
    if (vehicle)
        ExtRegisterReference(vehicle, &At<void*>(task, 0x18));
    return static_cast<CTask*>(task);
}

// Inline CTaskSimpleCarDriveTimed(vehicle), size 0x88, via
// the CTaskSimpleCarDrive field writes then the timed
// vtable (TERAMATI). The flag byte +0x70 keeps its top two
// bits; several fields stay whatever the allocation held.
CTask* MakeCarDriveTimed(CVehicle* vehicle) {
    void* task = ExtTaskNew(0x88);
    ExtTaskSimpleCtor(task);
    SetVTable(task, vtCarDrive);
    At<CVehicle*>(task, 0x10) = vehicle;
    At<void*>(task, 0x18) = nullptr;
    At<uint64>(task, 0x20) = 0;
    At<uint64>(task, 0x28) = 0;
    At<uint16>(task, 0x30) = 0;
    uint8 flags = At<uint8>(task, 0x70);
    flags = static_cast<uint8>((flags & 0xC3) | 0x8);
    At<uint64>(task, 0x66) = 0;
    At<uint64>(task, 0x60) = 0;
    At<uint8>(task, 0x70) = flags;
    if (vehicle) {
        ExtRegisterReference(vehicle, &At<void*>(task, 0x10));
        flags = At<uint8>(task, 0x70);
    }
    At<int32>(task, 0x58) = 0;
    At<uint64>(task, 0x50) = 0;
    At<uint8>(task, 0x70) = static_cast<uint8>(flags & 0xFC);
    At<uint16>(task, 0x80) = 0;
    At<int32>(task, 0x34) = -1;
    At<int32>(task, 0x74) = -1;
    SetVTable(task, vtCarDriveTimed);
    At<void*>(task, 0x78) = nullptr;
    return static_cast<CTask*>(task);
}

// Inline CTaskSimpleNone, size 0x10 (TERAMATI).
CTask* MakeSimpleNone() {
    void* task = ExtTaskNew(0x10);
    ExtTaskSimpleCtor(task);
    SetVTable(task, vtSimpleNone);
    return static_cast<CTask*>(task);
}

CTask* MakeGoToCarDoor(const Self* self) {
    void* task = ExtTaskNew(0x68);
    ExtGoToCarDoorCtor(task, self->m_pTargetVehicle,
                       self->m_iMoveState, self->m_bAsDriver,
                       self->m_iTargetSeat, goToTargetRadius,
                       goToSlowDownDistance, goToMaxSeekDistance,
                       goToMaxSeekTime);
    return static_cast<CTask*>(task);
}

CTask* MakeWaitUntilPedIsOutCar(const Self* self) {
    // Vehicle matrix right vector, negated for door 10/11
    // (door & ~1 == 10). A null matrix is dereferenced
    // (quirk, TERAMATI).
    CVector vec = At<CVector>(
        At<void*>(self->m_pTargetVehicle, 0x18), 0);
    if ((self->m_iTargetDoor & ~1) == 10) {
        vec.x = -vec.x;
        vec.y = -vec.y;
        vec.z = -vec.z;
    }
    void* task = ExtTaskNew(0x28);
    ExtWaitUntilPedOutCtor(task, self->m_pDraggedPed, vec);
    return static_cast<CTask*>(task);
}

using DoorUtilityCtor = void (*)(void*, void*, int32, void*);
CTask* MakeDoorUtilityTask(DoorUtilityCtor ctor, std::size_t size,
                           const Self* self) {
    void* task = ExtTaskNew(size);
    ctor(task, self->m_pTargetVehicle, self->m_iTargetDoor,
         self->m_pTaskUtilityLineUpPedWithCar);
    return static_cast<CTask*>(task);
}

// Group-leader event send shared by several paths: if ped
// leads its group, wrap the heap event in a stack
// CEventGroupEvent and add it to the group intelligence.
// kind: 0 quit (0x10, CEvent base), 1 entered (0x20,
// CEventEditableResponse base + vehicle at +0x18), 2 exited
// (0x18, CEventEditableResponse base). Event object sizes
// TERAMATI from the operator new arguments; the stack
// CEventGroupEvent buffer is the frame bound (exact size
// BELUM TERBUKTI).
void SendLeaderEvent(CPed* ped, int32 kind, CVehicle* vehicle) {
    void* group = ExtGetPedsGroup(ped);
    if (!group)
        return;
    if (!ExtIsLeader(static_cast<uint8*>(group) + 0x10, ped))
        return;
    void* event;
    if (kind == 0) {
        event = ExtEventNew(0x10);
        ExtEventCtor(event);
        SetVTable(event, vtLeaderQuit);
    } else if (kind == 1) {
        event = ExtEventNew(0x20);
        ExtEventEditableResponseCtor(event);
        SetVTable(event, vtLeaderEntered);
        At<CVehicle*>(event, 0x18) = vehicle;
        if (vehicle)
            ExtRegisterReference(vehicle,
                                 &At<void*>(event, 0x18));
    } else {
        event = ExtEventNew(0x18);
        ExtEventEditableResponseCtor(event);
        SetVTable(event, vtLeaderExited);
    }
    alignas(8) char groupEvent[0x20];
    ExtEventGroupEventCtor(groupEvent, ped, event);
    ExtGroupAddEvent(static_cast<uint8*>(group) + 0x60, groupEvent);
    ExtEventGroupEventDtor(groupEvent);
}

// Vehicle 2D speed over the drag limit for this ped kind.
// Sets ped flag bit 0 and returns true when too fast; the
// IsPlayer call pattern matches the original (TERAMATI).
bool VehicleTooFastToDrag(CPed* ped, CVehicle* vehicle) {
    auto speed = [vehicle] {
        float x = At<float>(vehicle, 0x68);
        float y = At<float>(vehicle, 0x6C);
        return std::sqrt(y * y + x * x);
    };
    if (!ExtIsPlayer(ped) && speed() > msMaxSpeedCanDrag)
        goto tooFast;
    if (ExtIsPlayer(ped) && speed() > msMaxSpeedPlayerCanDrag)
        goto tooFast;
    return false;
tooFast:
    At<uint64>(ped, 0x28) |= 1;
    return true;
}

// Door-status bump shared by several paths: status 0 or 2
// becomes status+1 (GetDoorStatus called again for the
// increment, TERAMATI).
void BumpDoorStatus(CVehicle* vehicle, int32 door) {
    void* damage = static_cast<uint8*>(static_cast<void*>(vehicle)) +
                   0x758;
    int32 status = ExtGetDoorStatus(damage, door);
    if (status == 0 || status == 2)
        ExtSetDoorStatus(damage, door,
                         static_cast<uint32>(
                             ExtGetDoorStatus(damage, door) + 1));
}

} // namespace

// 0x5FD7A0
Self::CTaskComplexEnterCar(CVehicle* vehicle, bool asDriver,
                           bool quitAfterOpeningDoor,
                           bool quitAfterDraggingPedOut,
                           bool carryOnAfterFallingOff)
    : m_pTargetVehicle(vehicle),
      m_iTargetDoor(0),
      m_iTargetDoorOppositeToFlag(0),
      m_iTargetSeat(0),
      m_iDraggedPedDownTime(0),
      m_iMoveState(6),
      m_nNumGettingInSet(0),
      m_nCamMovementChoice(0),
      m_pTaskUtilityLineUpPedWithCar(nullptr),
      m_bIsAborting(false),
      m_pDraggedPed(nullptr),
      m_nDoorFlagsSet(0),
      m_fCruiseSpeed(-1.0f) {
    // Bitfield writes preserve the top nibble of the flag
    // byte, as in the original (quirk, TERAMATI).
    m_bAsDriver = asDriver;
    m_bQuitAfterOpeningDoor = quitAfterOpeningDoor;
    m_bQuitAfterDraggingPedOut = quitAfterDraggingPedOut;
    m_bCarryOnAfterFallingOff = carryOnAfterFallingOff;
    if (m_pTargetVehicle)
        ExtRegisterReference(
            m_pTargetVehicle,
            reinterpret_cast<void**>(&m_pTargetVehicle));
}

// 0x5FD860 (D1/D2; D0 0x5FD8E8 is a brk trap in the
// original, the compiler-generated one here is a deviation)
Self::~CTaskComplexEnterCar() {
    if (m_pTargetVehicle)
        ExtCleanUpOldReference(
            m_pTargetVehicle,
            reinterpret_cast<void**>(&m_pTargetVehicle));
    if (m_pTaskUtilityLineUpPedWithCar) {
        ExtUtilityDtor(m_pTaskUtilityLineUpPedWithCar);
        ::operator delete(m_pTaskUtilityLineUpPedWithCar);
    }
    if (m_pTargetVehicle) {
        At<uint8>(m_pTargetVehicle, 0x5E9) -= m_nNumGettingInSet;
        ExtClearGettingInFlags(m_pTargetVehicle, m_nDoorFlagsSet);
    }
}

// 0x5FD8EC
CVector Self::GetTargetPos() {
    if (m_iTargetDoor != 0)
        return m_vTargetDoorPos;
    if (m_pSubTask && m_pSubTask->GetTaskType() == 800)
        return At<CVector>(m_pSubTask, 0x48);
    return CVector(0.0f, 0.0f, 0.0f);
}

// 0x5FDDB4
CVehicle* Self::GetCameraAvoidVehicle() {
    if (!m_pTargetVehicle)
        return nullptr;
    if (!GetSubTask())
        return nullptr;
    switch (GetSubTask()->GetTaskType()) {
    case 203:
    case 704:
    case 715:
    case 719:
    case 801:
    case 802:
    case 803:
    case 804:
    case 805:
    case 807:
    case 808:
    case 811:
    case 812:
    case 816:
    case 817:
    case 820:
        return m_pTargetVehicle;
    default:
        return nullptr;
    }
}

// 0x5FF9E0
int32 Self::ComputeTargetDoorOppositeToFlag() {
    if (!m_bAsDriver)
        return 0;
    return m_iTargetDoor == 8 ? 10 : 0;
}

// 0x5FFA04
void Self::SetVehicleFlags(CPed* /*ped*/) {
    int32 flag = ExtComputeDoorFlag(m_pTargetVehicle,
                                    m_iTargetDoor, true);
    ExtSetGettingInFlags(m_pTargetVehicle,
                         static_cast<uint8>(flag));
    m_nDoorFlagsSet = static_cast<uint8>(flag);
    m_nNumGettingInSet = 1;
    At<uint8>(m_pTargetVehicle, 0x5E9) += 1;
    if (m_iTargetDoorOppositeToFlag != 0) {
        int32 flag2 = ExtComputeDoorFlag(
            m_pTargetVehicle, m_iTargetDoorOppositeToFlag, true);
        if (static_cast<uint8>(flag2) !=
            static_cast<uint8>(flag)) {
            ExtSetGettingInFlags(m_pTargetVehicle,
                                 static_cast<uint8>(flag2));
            m_nDoorFlagsSet = static_cast<uint8>(
                m_nDoorFlagsSet | static_cast<uint8>(flag2));
        }
    }
}

// 0x5FFAA4
void Self::PrepareVehicleForPedEnter(CPed* ped) {
    uint8 cruise = At<uint8>(m_pTargetVehicle, 0x500);
    if (cruise != 0)
        m_fCruiseSpeed = static_cast<float>(cruise);
    if (ExtIsPlayer(ped) &&
        ExtCarHasDoorToOpen(m_pTargetVehicle, m_iTargetDoor) &&
        !ExtCarHasOpenableDoor(m_pTargetVehicle, m_iTargetDoor,
                               ped))
        At<uint8>(m_pTargetVehicle, 0x500) =
            At<uint8>(m_pTargetVehicle, 0x500);
    else
        At<uint8>(m_pTargetVehicle, 0x500) = 0;
}

// 0x5FFB20
void Self::PreparePedForVehicleEnter(CPed* ped) {
    At<uint64>(ped, 0x28) &= ~uint64(1);
    void* intelligence = At<void*>(ped, 0x538);
    if (ExtGetTaskDuck(intelligence, true)) {
        void* duck = ExtGetTaskDuck(intelligence, true);
        // MakeAbortable(ped, 1, nullptr) via vtable slot 7.
        using Fn = bool (*)(void*, void*, int32, const void*);
        void* const* vtable = At<void* const*>(duck, 0);
        reinterpret_cast<Fn>(vtable[7])(duck, ped, 1, nullptr);
    }
}

// 0x5FFB84
void Self::CreateTaskUtilityLineUpPedWithCar(CPed* ped) {
    CVector pos = ExtGetPositionToOpenCarDoor(m_pTargetVehicle,
                                              m_iTargetDoor);
    const CVector& pedPos = EntityPos(ped);
    CVector delta(pos.x - pedPos.x, pos.y - pedPos.y,
                  pos.z - pedPos.z);
    void* utility = ::operator new(0x1C);
    ExtUtilityCtor(utility, delta, 600, 0, m_iTargetDoor);
    m_pTaskUtilityLineUpPedWithCar =
        static_cast<CTaskUtilityLineUpPedWithCar*>(utility);
}

// 0x5FD968. Constants TERAMATI from .rodata: -pi/2, 0.7,
// +/-0.13962634 (8 degrees), pi, +/-2pi, pi/2, -0.17453294
// (-10 degrees). MOVEMENT_RATES is the file-static table at
// 0x75FB28 (0.1/0.2/0.2 for choices 0/1/2).
void Self::GetCameraStickModifier(CPed* ped, float dist, float& a,
                                  float& b, float& c, float& d) {
    if (!m_pTargetVehicle)
        return;
    if (At<int32>(m_pTargetVehicle, 0x738) == 3)
        return;
    void* pad = ExtGetPad(0);
    if (At<int32>(ped, 0x720) == 1)
        pad = ExtGetPad(1);
    bool stickTask = false;
    if (GetSubTask()) {
        // The original re-fetches the subtask and its type
        // for every comparison, 802 twice (quirk, TERAMATI).
        stickTask = GetSubTask()->GetTaskType() == 802 ||
                    GetSubTask()->GetTaskType() == 802 ||
                    GetSubTask()->GetTaskType() == 804 ||
                    GetSubTask()->GetTaskType() == 820 ||
                    GetSubTask()->GetTaskType() == 807 ||
                    GetSubTask()->GetTaskType() == 808;
    }
    if (!stickTask) {
        if (!GetSubTask())
            return;
        if (GetSubTask()->GetTaskType() != 805)
            return;
        ExtGetAccelerate(pad);
        ExtGetBrake(pad);
        return;
    }
    if (std::fabs(ExtAimWeaponLeftRight(pad, ped, nullptr)) >
            20.0f ||
        std::fabs(static_cast<float>(static_cast<int16>(
                      ExtAimWeaponUpDown(pad, ped, nullptr)))) >
            20.0f) {
        m_nCamMovementChoice = 3;
        return;
    }
    if ((ExtGetAccelerate(pad) & 0xFFFF) != 0)
        m_nCamMovementChoice = 2;
    else if ((ExtGetBrake(pad) & 0xFFFF) != 0)
        m_nCamMovementChoice = 1;
    else if (m_nCamMovementChoice == 3)
        return;

    void* matrix = At<void*>(m_pTargetVehicle, 0x18);
    float heading;
    if (matrix)
        heading = std::atan2(-At<float>(matrix, 0x10),
                             At<float>(matrix, 0x14));
    else
        heading = At<float>(m_pTargetVehicle, 0x14);
    const CVector& pedPos = EntityPos(ped);
    const CVector& vehiclePos = EntityPos(m_pTargetVehicle);
    // Dot of (ped - vehicle) with the matrix right vector;
    // a null matrix is dereferenced here (quirk, TERAMATI).
    const CVector& right = At<CVector>(matrix, 0);
    float dot = (pedPos.x - vehiclePos.x) * right.x +
                (pedPos.y - vehiclePos.y) * right.y +
                (pedPos.z - vehiclePos.z) * right.z;
    float angle = std::atan2(dot, dist) * 0.7f;
    float offset = angle > 0.0f ? -0.13962634f : 0.13962634f;
    void* colModel = ExtGetColModel(m_pTargetVehicle);
    if (-At<float>(colModel, 0x4) > dist)
        offset = angle;
    float target = heading - 1.57079637f;
    if (m_nCamMovementChoice == 1)
        target = target + 3.14159274f + offset;
    else
        target = target - offset;
    if (target > b + 3.14159274f)
        target += -6.28318548f;
    else if (target < b + -3.14159274f)
        target += 6.28318548f;
    float delta = target - b;
    if ((dot > 0.0f) == (m_nCamMovementChoice == 1)) {
        if (delta <= -1.57079637f)
            delta = -delta;
    } else if (delta >= 1.57079637f) {
        delta = -delta;
    }
    float rate = movementRates[m_nCamMovementChoice];
    float clamped = delta;
    if (clamped > rate)
        clamped = rate;
    else if (clamped < -rate)
        clamped = -rate;
    d += clamped * rate;
    if (a > -0.17453294f)
        c -= rate * rate;
}

// 0x5FDE48. Stack task sizes TERAMATI from the heap
// allocation sizes for the same classes in CreateSubTask.
bool Self::MakeAbortable(CPed* ped, int32 priority,
                         const CEvent* event) {
    if (!m_pTargetVehicle)
        return true;
    if (priority == 2) {
        m_pSubTask->MakeAbortable(ped, 2, event);
        alignas(8) char standStill[0x28];
        ExtStandStillCtor(standStill, -1, false, false, 8.0f);
        ExtStandStillProcessPed(standStill, ped);
        if (m_iTargetDoor != 0) {
            alignas(8) char setPedOut[0x28];
            ExtCarSetPedOutCtor(setPedOut, m_pTargetVehicle,
                                m_iTargetDoor, false);
            ExtCarSetPedOutProcessPed(setPedOut, ped);
            ExtCarSetPedOutDtor(setPedOut);
            if (m_iTargetDoor != 0 &&
                ExtCarHasDoorToClose(m_pTargetVehicle,
                                     m_iTargetDoor)) {
                alignas(8) char closeDoor[0x38];
                ExtCloseDoorOutsideCtor(closeDoor,
                                        m_pTargetVehicle,
                                        m_iTargetDoor, nullptr);
                ExtCloseDoorOutsideMakeAbortable(closeDoor, ped, 2,
                                                 event);
                ExtCloseDoorOutsideDtor(closeDoor);
            }
        }
        ExtStandStillDtor(standStill);
        return true;
    }
    if (m_pSubTask->GetTaskType() == 800)
        return m_pSubTask->MakeAbortable(ped, priority, event);
    return false;
}

// 0x5FFC18
CTask* Self::ControlSubTask(CPed* ped) {
    CTask* result = m_pSubTask;
    if (ExtIsPlayer(ped) && !m_bQuitAfterDraggingPedOut &&
        m_pTargetVehicle &&
        ExtIsPlayerToQuitCarEnter(ped, m_pTargetVehicle,
                                  m_iEnterCarStartTime,
                                  m_pSubTask)) {
        if ((At<uint8>(this, 0x20) & 7) == 1 &&
            ExtIsGroupLeader(ped) &&
            m_pSubTask->GetTaskType() != 807)
            SendLeaderEvent(ped, 0, nullptr);
        // Quit after dragging out, unless the slow-jacked
        // ped has flag byte +0x587 bit 5, then quit after
        // opening the door instead (TERAMATI).
        bool quitAfterOpening = false;
        if (m_iTargetDoor >= 1) {
            void* jacked = ExtComputeSlowJackedPed(
                m_pTargetVehicle, m_iTargetDoor);
            if (jacked && (At<uint8>(jacked, 0x587) & 0x20))
                quitAfterOpening = true;
        }
        // Only the one bit is set; the other is left as-is.
        if (quitAfterOpening)
            m_bQuitAfterOpeningDoor = true;
        else
            m_bQuitAfterDraggingPedOut = true;
    }
    if (!m_pTargetVehicle ||
        !ExtIsVehicleHealthy(m_pTargetVehicle) ||
        !ExtIsPedHealthy(ped)) {
        m_bIsAborting = true;
        m_pSubTask->MakeAbortable(ped, 0, nullptr);
    } else if (m_bAsDriver || ExtIsPlayer(ped)) {
        int32 type = m_pSubTask->GetTaskType();
        if (type == 200 || type == 715 || type == 800 ||
            type == 810) {
            if (ExtIsPlayer(ped) &&
                ExtIsPlayerToQuitCarEnter(ped, m_pTargetVehicle,
                                          m_iEnterCarStartTime,
                                          m_pSubTask)) {
                if ((At<uint8>(this, 0x20) & 7) == 1 &&
                    ExtIsGroupLeader(ped))
                    SendLeaderEvent(ped, 0, nullptr);
                result = nullptr;
            }
        }
    }
    if (m_pSubTask->GetTaskType() == 800 &&
        At<int32>(m_pSubTask, 0x44) != 0)
        m_vTargetDoorPos = At<CVector>(m_pSubTask, 0x48);
    return result;
}

// 0x5FDF94
CTask* Self::CreateFirstSubTask(CPed* ped) {
    m_iEnterCarStartTime = timeInMilliseconds;
    if (!m_pTargetVehicle ||
        At<void*>(m_pTargetVehicle, 0x5F8) != nullptr ||
        !ExtIsVehicleHealthy(m_pTargetVehicle) ||
        !ExtIsPedHealthy(ped) ||
        (!m_bAsDriver &&
         At<uint8>(m_pTargetVehicle, 0x5EC) == 0) ||
        (At<int32>(m_pTargetVehicle, 0x734) == 6 &&
         (At<uint8>(m_pTargetVehicle, 0x771) & 1)))
        return CreateSubTask(1302, ped);
    if ((At<uint8>(this, 0x20) & 3) == 1 &&
        !m_bQuitAfterDraggingPedOut)
        SendLeaderEvent(ped, 1, m_pTargetVehicle);
    if (At<uint8>(ped, 0x585) & 1) {
        CVehicle* pedVehicle = At<CVehicle*>(ped, 0x708);
        if (pedVehicle == m_pTargetVehicle)
            return MakeCarDriveTimed(m_pTargetVehicle);
        return MakeLeaveCar(pedVehicle, 0, 1, 4.0f, 1.0f);
    }
    if (At<int32>(m_pTargetVehicle, 0x734) == 5)
        return MakeEnterBoat(m_pTargetVehicle);
    CTask* task = MakeGoToCarDoor(this);
    if (task && (At<uint8>(ped, 0x65) & 1) &&
        !(At<uint8>(ped, 0x584) & 1)) {
        int32 model = At<int16>(m_pTargetVehicle, 0x32);
        if (model == 417 || model == 447 || model == 460 ||
            model == 539) {
            if (ExtGetNearestCarDoor(ped, m_pTargetVehicle,
                                     m_vTargetDoorPos,
                                     m_iTargetDoor)) {
                At<int32>(task, 0x44) = m_iTargetDoor;
                At<CVector>(task, 0x48) = m_vTargetDoorPos;
                At<uint8>(task, 0x58) = 1;
            }
        }
    }
    return task;
}

// 0x5FE320
CTask* Self::CreateSubTask(int32 type, CPed* ped) {
    switch (type) {
    case 200:
        return MakeSimpleNone();
    case 203: {
        void* task = ExtTaskNew(0x28);
        ExtStandStillCtor(task, 0, false, false, 8.0f);
        return static_cast<CTask*>(task);
    }
    case 208: {
        void* task = ExtTaskNew(0x28);
        int32 anim = (m_iTargetDoor & ~1) == 10 ? 0x1B : 0x19;
        ExtFallAndGetUpCtor(task, anim, 0, 2000);
        if (ExtFindPlayerPed(-1) == ped)
            ExtSetLastTargetVehicle(
                players + playerInFocus * 0x1D8, m_pTargetVehicle);
        if (ped && !(At<uint8>(ped, 0x585) & 1))
            At<uint64>(ped, 0x28) |= 1;
        if (m_pTargetVehicle) {
            ExtPositionPedOutOfCollision(ped, m_pTargetVehicle,
                                         m_iTargetDoor);
            At<uint8>(m_pTargetVehicle, 0x5E9) -=
                m_nNumGettingInSet;
            uint8 flags = m_nDoorFlagsSet;
            m_nNumGettingInSet = 0;
            ExtClearGettingInFlags(m_pTargetVehicle, flags);
            m_nDoorFlagsSet = 0;
            // Vehicle vtable slot 39 (door query).
            using Fn = bool (*)(void*, int32);
            void* const* vtable = At<void* const*>(m_pTargetVehicle, 0);
            if (!reinterpret_cast<Fn>(vtable[39])(
                    m_pTargetVehicle, m_iTargetDoor) &&
                At<int32>(m_pTargetVehicle, 0x734) == 0)
                BumpDoorStatus(m_pTargetVehicle, m_iTargetDoor);
        }
        return static_cast<CTask*>(task);
    }
    case 704:
        return MakeLeaveCar(At<CVehicle*>(ped, 0x708), 0, 1,
                            4.0f, 1.0f);
    case 715:
        return MakeEnterBoat(m_pTargetVehicle);
    case 719:
        return MakeCarDriveTimed(m_pTargetVehicle);
    case 800:
        return MakeGoToCarDoor(this);
    case 801: {
        void* task = ExtTaskNew(0x40);
        ExtCarAlignCtor(task, m_pTargetVehicle, m_vTargetDoorPos,
                        m_iTargetDoor,
                        m_pTaskUtilityLineUpPedWithCar);
        return static_cast<CTask*>(task);
    }
    case 802: {
        void* task = ExtTaskNew(0x40);
        ExtOpenDoorOutsideCtor(task, m_pTargetVehicle,
                               m_iTargetDoor,
                               m_pTaskUtilityLineUpPedWithCar,
                               m_bQuitAfterOpeningDoor);
        return static_cast<CTask*>(task);
    }
    case 803:
        return MakeDoorUtilityTask(ExtOpenLockedDoorCtor, 0x38,
                                   this);
    case 804:
        return MakeDoorUtilityTask(ExtPickUpBikeCtor, 0x38, this);
    case 805:
        return MakeDoorUtilityTask(ExtCloseDoorInsideCtor, 0x38,
                                   this);
    case 806:
        return MakeDoorUtilityTask(ExtCloseDoorOutsideCtor, 0x38,
                                   this);
    case 807:
        return MakeDoorUtilityTask(ExtCarGetInCtor, 0x48, this);
    case 808:
        return MakeDoorUtilityTask(ExtCarShuffleCtor, 0x38, this);
    case 810: {
        void* task = ExtTaskNew(0x20);
        ExtWaitForDoorCtor(task, m_pTargetVehicle, m_iTargetDoor,
                           m_iTargetDoorOppositeToFlag);
        return static_cast<CTask*>(task);
    }
    case 811:
        return MakeDoorUtilityTask(ExtSetPedInAsPassengerCtor,
                                   0x40, this);
    case 812: {
        void* task = ExtTaskNew(0x38);
        ExtSetPedInAsDriverCtor(task, m_pTargetVehicle,
                                m_pTaskUtilityLineUpPedWithCar);
        return static_cast<CTask*>(task);
    }
    case 816: {
        void* task = ExtTaskNew(0x28);
        ExtCarSetPedOutCtor(task, m_pTargetVehicle, m_iTargetDoor,
                            true);
        return static_cast<CTask*>(task);
    }
    case 820: {
        if (ped && ExtIsPlayer(ped) && !displayedQuitHelp) {
            displayedQuitHelp = true;
            ExtSetHelpMessage("JCK_HLP",
                              ExtTextGet(theText, "JCK_HLP"),
                              false, false, false, 0);
        }
        void* task = ExtTaskNew(0x40);
        ExtSlowDragPedOutCtor(task, m_pTargetVehicle,
                              m_iTargetDoor,
                              m_pTaskUtilityLineUpPedWithCar,
                              m_bQuitAfterDraggingPedOut);
        return static_cast<CTask*>(task);
    }
    case 829:
        return MakeWaitUntilPedIsOutCar(this);
    case 1302: {
        if (!ped)
            return nullptr;
        if (!(At<uint8>(ped, 0x585) & 1) &&
            !(At<uint64>(ped, 0x28) & 1)) {
            At<uint64>(ped, 0x28) |= 1;
            if (m_pTargetVehicle && m_iTargetDoor != 0)
                ExtPositionPedOutOfCollision(ped, m_pTargetVehicle,
                                             m_iTargetDoor);
        }
        if (ExtIsPlayer(ped) && m_pTargetVehicle &&
            ExtIsLawEnforcementVehicle(m_pTargetVehicle) &&
            (At<uint8>(this, 0x20) & 7) == 1 &&
            m_nDoorFlagsSet != 0) {
            alignas(8) char event[0x20];
            ExtEventCopCarCtor(event, ped, m_pTargetVehicle);
            ExtEventGroupAdd(ExtGetEventGlobalGroup(), event,
                             false);
            ExtEventCopCarDtor(event);
        }
        if (!(At<uint8>(ped, 0x585) & 1) &&
            (At<uint8>(this, 0x20) & 7) == 1)
            SendLeaderEvent(ped, 0, nullptr);
        // Restore the cruise speed byte in the two
        // player/passenger shapes the original checks
        // (IsPlayer called again, TERAMATI).
        bool restore = false;
        if (ExtIsPlayer(ped) && !(At<uint8>(ped, 0x585) & 1) &&
            m_pTargetVehicle &&
            At<void*>(m_pTargetVehicle, 0x5A0) != nullptr &&
            !m_bQuitAfterOpeningDoor)
            restore = true;
        else if (!ExtIsPlayer(ped) &&
                 (At<uint8>(ped, 0x585) & 1) && m_pTargetVehicle)
            restore = true;
        if (restore && m_fCruiseSpeed >= 0.0f)
            At<uint8>(m_pTargetVehicle, 0x500) =
                static_cast<uint8>(
                    static_cast<int32>(m_fCruiseSpeed));
        return nullptr;
    }
    default:
        return nullptr;
    }
}

namespace {

// SetVehicleFlags + prepare + line-up utility, then align
// (or the after-align step directly for vehicle types
// 734==9 / 738==2). Inlined at both call sites in the
// original (TERAMATI).
CTask* PrepareAndAlign(Self* self, CPed* ped) {
    self->SetVehicleFlags(ped);
    self->PrepareVehicleForPedEnter(ped);
    self->PreparePedForVehicleEnter(ped);
    self->CreateTaskUtilityLineUpPedWithCar(ped);
    if (At<int32>(self->m_pTargetVehicle, 0x734) == 9 ||
        At<int32>(self->m_pTargetVehicle, 0x738) == 2)
        return self->CreateNextSubTask_AfterSimpleCarAlign(ped);
    void* task = ExtTaskNew(0x40);
    ExtCarAlignCtor(task, self->m_pTargetVehicle,
                    self->m_vTargetDoorPos, self->m_iTargetDoor,
                    self->m_pTaskUtilityLineUpPedWithCar);
    return static_cast<CTask*>(task);
}

CTask* MakeCarGetIn(const Self* self) {
    return MakeDoorUtilityTask(ExtCarGetInCtor, 0x48, self);
}

// Slow-drag sequence shared by CreateNextSubTask and the
// after-align step: 820 for this ped, slow-be-dragged-out
// task + dragged-out event for the dragged ped, leader
// exited event when the dragged ped is the driver.
CTask* SlowDraggedOutSequence(Self* self, CPed* ped) {
    CTask* result = self->CreateSubTask(820, ped);
    void* task = ExtTaskNew(0x28);
    ExtSlowBeDraggedOutCtor(task, self->m_pTargetVehicle,
                            self->m_iTargetDoor);
    ExtAddTaskPrimaryMaybeInGroup(
        At<void*>(self->m_pDraggedPed, 0x538), task, true);
    alignas(8) char event[0x30];
    ExtEventDraggedOutCtor(
        event, self->m_pTargetVehicle, ped,
        At<void*>(self->m_pTargetVehicle, 0x5A0) ==
            static_cast<void*>(self->m_pDraggedPed));
    ExtEventGroupAdd(
        static_cast<uint8*>(At<void*>(self->m_pDraggedPed, 0x538)) +
            0xC8,
        event, true);
    if (At<void*>(self->m_pTargetVehicle, 0x5A0) ==
        static_cast<void*>(self->m_pDraggedPed))
        SendLeaderEvent(self->m_pDraggedPed, 2, nullptr);
    ExtEventDraggedOutDtor(event);
    return result;
}

// Dragged ped is in the same group (or flagged): close the
// door from outside if it is still the occupant of the
// target seat, else get in / finish. Shared by both
// slow-jack paths (TERAMATI).
CTask* SameGroupDragged(Self* self, CPed* ped) {
    CPed* dragged = self->m_pDraggedPed;
    if (!dragged)
        return MakeCarGetIn(self);
    if (self->m_bAsDriver) {
        if (ExtIsDriver(self->m_pTargetVehicle, dragged))
            goto closeOrFinish;
        dragged = self->m_pDraggedPed;
        if (!dragged)
            return MakeCarGetIn(self);
    }
    if (!self->m_bAsDriver) {
        int32 index = ExtComputePassengerIndexFromCarDoor(
            self->m_pTargetVehicle, self->m_iTargetDoor);
        void* occupant = At<void*>(
            self->m_pTargetVehicle,
            0x5A8 + static_cast<std::size_t>(index) * 8);
        if (static_cast<void*>(dragged) != occupant)
            return MakeCarGetIn(self);
    }
closeOrFinish:
    if (ExtCarHasDoorToClose(self->m_pTargetVehicle,
                             self->m_iTargetDoor))
        return MakeDoorUtilityTask(ExtCloseDoorOutsideCtor, 0x38,
                                   self);
    return self->CreateSubTask(1302, ped);
}

// Dragged-out event + leave-car task for the current
// driver. checkHealth selects the 805 shape (alive and
// health > 0 keeps the plain leave task, otherwise
// leave-and-die); without it, alive alone switches to
// leave-and-die (TERAMATI).
void DraggedDriverLeave(Self* self, CPed* ped, bool checkHealth) {
    void* driver = At<void*>(self->m_pTargetVehicle, 0x5A0);
    alignas(8) char event[0x30];
    ExtEventDraggedOutCtor(event, self->m_pTargetVehicle, ped,
                           true);
    ExtEventGroupAdd(
        static_cast<uint8*>(At<void*>(driver, 0x538)) + 0xC8,
        event, true);
    bool alive = ExtIsAlive(driver);
    int32 exitDoor = ExtComputeTargetDoorToExit(
        self->m_pTargetVehicle, driver);
    CTask* leave = MakeLeaveCar(self->m_pTargetVehicle, exitDoor,
                                0x100, 1.0f, 4.0f);
    bool die = checkHealth
        ? !(alive && At<float>(driver, 0x6AC) > 0.0f)
        : alive;
    if (die) {
        At<uint8>(leave, 0x2A) = 1;
        SetVTable(leave, vtLeaveCarAndDie);
    }
    ExtAddTaskPrimaryMaybeInGroup(At<void*>(driver, 0x538), leave,
                                  true);
    ExtEventDraggedOutDtor(event);
}

} // namespace

// 0x5FEAA8
CTask* Self::CreateNextSubTask(CPed* ped) {
    if (m_bIsAborting) {
        switch (m_pSubTask->GetTaskType()) {
        case 811:
        case 812:
            return CreateSubTask(816, ped);
        case 200:
        case 203:
        case 208:
        case 704:
        case 715:
        case 719:
        case 800:
        case 801:
        case 802:
        case 803:
        case 804:
        case 805:
        case 806:
        case 807:
        case 808:
        case 810:
        case 816:
        case 817:
        case 820:
        case 829:
            return CreateSubTask(1302, ped);
        default:
            return nullptr;
        }
    }
    if (!m_pTargetVehicle ||
        !ExtIsVehicleHealthy(m_pTargetVehicle))
        return CreateSubTask(1302, ped);
    switch (m_pSubTask->GetTaskType()) {
    case 200:
    case 203:
    case 715:
    case 719:
    case 806:
    case 811:
    case 812:
    case 829:
        return CreateSubTask(1302, ped);
    case 208: {
        if (ExtFindPlayerPed(-1) == ped)
            ExtSetLastTargetVehicle(
                players + playerInFocus * 0x1D8, nullptr);
        uint8 flags = At<uint8>(this, 0x20);
        CTask* result = CreateSubTask(1302, ped);
        if (flags & 8)
            return CreateFirstSubTask(ped);
        return result;
    }
    case 704:
        if (At<uint8>(ped, 0x585) & 1)
            return CreateSubTask(1302, ped);
        if (m_bAsDriver &&
            At<int32>(m_pTargetVehicle, 0x734) == 5)
            return MakeEnterBoat(m_pTargetVehicle);
        return MakeGoToCarDoor(this);
    case 800: {
        if (At<uint8>(m_pSubTask, 0x59) == 0)
            return CreateSubTask(1302, ped);
        m_iTargetDoor = At<int32>(m_pSubTask, 0x44);
        m_vTargetDoorPos = At<CVector>(m_pSubTask, 0x48);
        m_iTargetDoorOppositeToFlag =
            ComputeTargetDoorOppositeToFlag();
        if (ExtIsCarDoorInUse(m_pTargetVehicle, m_iTargetDoor,
                              m_iTargetDoorOppositeToFlag)) {
            if (ExtIsPlayer(ped)) {
                At<int32>(At<void*>(ped, 0x540), 0x20) = 0;
                ExtSetMoveState(ped, 1);
                ExtSetRealMoveAnim(ped);
            } else {
                ExtSetMoveState(ped, 1);
                // Ped vtable slot 24 (name BELUM TERBUKTI).
                using Fn = void (*)(void*);
                void* const* vtable = At<void* const*>(ped, 0);
                reinterpret_cast<Fn>(vtable[24])(ped);
            }
            return CreateSubTask(810, ped);
        }
        if (!ExtIsCarDoorReady(m_pTargetVehicle, m_iTargetDoor) &&
            !ExtCarHasPartiallyOpenDoor(m_pTargetVehicle,
                                        m_iTargetDoor))
            return CreateSubTask(1302, ped);
        return PrepareAndAlign(this, ped);
    }
    case 801:
        return CreateNextSubTask_AfterSimpleCarAlign(ped);
    case 802:
    case 804: {
        if (VehicleTooFastToDrag(ped, m_pTargetVehicle))
            return CreateSubTask(ExtIsPlayer(ped) ? 1302 : 208,
                                 ped);
        if (m_bQuitAfterOpeningDoor) {
            m_bQuitAfterOpeningDoor = false;
            return CreateSubTask(1302, ped);
        }
        if (m_bQuitAfterDraggingPedOut ||
            ExtIsCarSlowJackRequired(m_pTargetVehicle,
                                     m_iTargetDoor, ped))
            goto slowJack;
        return MakeCarGetIn(this);
    }
    case 803:
        if (m_pTargetVehicle && m_fCruiseSpeed >= 0.0f)
            At<uint8>(m_pTargetVehicle, 0x500) =
                static_cast<uint8>(
                    static_cast<int32>(m_fCruiseSpeed));
        return CreateSubTask(203, ped);
    case 805: {
        if (!m_pTargetVehicle ||
            !ExtIsVehicleHealthy(m_pTargetVehicle) ||
            !ExtIsPedHealthy(ped))
            return CreateSubTask(1302, ped);
        if (!m_bAsDriver)
            return CreateSubTask(811, ped);
        if (m_iTargetDoor != 8)
            return CreateSubTask(812, ped);
        if (At<void*>(m_pTargetVehicle, 0x5A0) != nullptr)
            DraggedDriverLeave(this, ped, true);
        // Shuffle, or set in as driver when handling int
        // +0xCC bit 9 is set (TERAMATI).
        if (At<int32>(At<void*>(m_pTargetVehicle, 0x4A8), 0xCC) &
            0x200)
            return CreateSubTask(812, ped);
        return CreateSubTask(808, ped);
    }
    case 807: {
        ExtMakeUndraggedPassengerPedsLeaveCar(m_pTargetVehicle,
                                              m_pDraggedPed, ped);
        bool padQuit = false;
        if (m_bAsDriver && ExtIsPlayer(ped) &&
            At<int32>(m_pTargetVehicle, 0x734) == 0 &&
            At<int32>(m_pTargetVehicle, 0x738) != 3 &&
            At<int32>(m_pTargetVehicle, 0x738) != 4) {
            if (static_cast<int16>(ExtGetAccelerate(pads)) >
                    0xFE ||
                static_cast<int16>(ExtGetBrake(pads)) >= 0xFF) {
                void* damage =
                    static_cast<uint8*>(
                        static_cast<void*>(m_pTargetVehicle)) +
                    0x758;
                int32 status =
                    ExtGetDoorStatus(damage, m_iTargetDoor);
                if ((status == 0 || status == 2) &&
                    ExtCarHasDoorToClose(m_pTargetVehicle,
                                         m_iTargetDoor))
                    ExtSetDoorStatus(
                        damage, m_iTargetDoor,
                        static_cast<uint32>(
                            ExtGetDoorStatus(damage,
                                             m_iTargetDoor) +
                            1));
            }
            padQuit = true;
        }
        if (!padQuit &&
            ExtCarHasDoorToClose(m_pTargetVehicle, m_iTargetDoor))
            return CreateSubTask(805, ped);
        if (!m_bAsDriver)
            return CreateSubTask(811, ped);
        if (m_iTargetDoor == 8 &&
            At<int32>(m_pTargetVehicle, 0x734) == 0 &&
            !(At<uint8>(At<void*>(m_pTargetVehicle, 0x4A8),
                        0xCD) &
              2) &&
            At<void*>(m_pTargetVehicle, 0x5A0) != nullptr)
            DraggedDriverLeave(this, ped, false);
        else
            return CreateSubTask(812, ped);
        return CreateSubTask(808, ped);
    }
    case 808:
    case 817:
        ExtMakeUndraggedPassengerPedsLeaveCar(m_pTargetVehicle,
                                              m_pDraggedPed, ped);
        return CreateSubTask(812, ped);
    case 810:
        if (!ExtIsCarDoorReady(m_pTargetVehicle, m_iTargetDoor) &&
            !ExtCarHasPartiallyOpenDoor(m_pTargetVehicle,
                                        m_iTargetDoor))
            return nullptr;
        return PrepareAndAlign(this, ped);
    case 820:
        if (!m_bQuitAfterDraggingPedOut)
            return MakeCarGetIn(this);
        m_bQuitAfterDraggingPedOut = false;
        if (!m_pDraggedPed)
            return CreateSubTask(1302, ped);
        return MakeWaitUntilPedIsOutCar(this);
    default:
        return nullptr;
    }

slowJack:
    m_pDraggedPed = static_cast<CPed*>(ExtComputeSlowJackedPed(
        m_pTargetVehicle, m_iTargetDoor));
    if (m_pDraggedPed)
        ExtRegisterReference(
            m_pDraggedPed,
            reinterpret_cast<void**>(&m_pDraggedPed));
    if (!m_bQuitAfterDraggingPedOut) {
        if (!m_pDraggedPed)
            return MakeCarGetIn(this);
        if (ExtAreInSameGroup(m_pDraggedPed, ped) ||
            (At<uint8>(m_pDraggedPed, 0x587) & 0x20))
            return SameGroupDragged(this, ped);
    }
    if (!m_pDraggedPed) {
        if (!m_bQuitAfterDraggingPedOut)
            return MakeCarGetIn(this);
        if (At<int32>(m_pTargetVehicle, 0x734) == 0)
            BumpDoorStatus(m_pTargetVehicle, m_iTargetDoor);
        return CreateSubTask(1302, ped);
    }
    if (ExtIsPlayer(m_pDraggedPed) && skipState == 2) {
        CTask* result = CreateSubTask(1302, ped);
        SendLeaderEvent(m_pDraggedPed, 0, nullptr);
        return result;
    }
    return SlowDraggedOutSequence(this, ped);
}

// 0x5FFEE0
CTask* Self::CreateNextSubTask_AfterSimpleCarAlign(CPed* ped) {
    CTask* result;
    if (VehicleTooFastToDrag(ped, m_pTargetVehicle)) {
        result = CreateSubTask(ExtIsPlayer(ped) ? 1302 : 208, ped);
        goto lookAt;
    }
    if (m_bQuitAfterOpeningDoor) {
        if (!ExtCarHasDoorToOpen(m_pTargetVehicle, m_iTargetDoor)) {
            m_bQuitAfterOpeningDoor = false;
            result = CreateSubTask(1302, ped);
            goto lookAt;
        }
        if (!ExtCarHasOpenableDoor(m_pTargetVehicle, m_iTargetDoor,
                                   ped)) {
            result = CreateSubTask(803, ped);
            goto lookAt;
        }
        result = CreateSubTask(802, ped);
        goto lookAt;
    }
    if (!m_bQuitAfterDraggingPedOut &&
        ExtIsCarQuickJackPossible(m_pTargetVehicle, m_iTargetDoor,
                                  ped)) {
        result = nullptr;
        goto lookAt;
    }
    if (At<int32>(m_pTargetVehicle, 0x734) == 9 ||
        At<int32>(m_pTargetVehicle, 0x738) == 2) {
        // Bike shape.
        if (!ExtIsCarSlowJackRequired(m_pTargetVehicle,
                                      m_iTargetDoor, ped)) {
            if (m_bQuitAfterDraggingPedOut) {
                result = CreateSubTask(1302, ped);
                goto lookAt;
            }
            void* matrix = At<void*>(m_pTargetVehicle, 0x18);
            if ((At<uint8>(m_pTargetVehicle, 0x5A) & 0xF8) ==
                    0x20 &&
                At<int32>(m_pTargetVehicle, 0x734) == 9 &&
                At<float>(matrix, 0x8) > -0.5f &&
                At<float>(matrix, 0x8) < 0.5f &&
                At<float>(matrix, 0x28) > 0.0f) {
                result = MakeCarGetIn(this);
                At<uint8>(m_pTargetVehicle, 0x800) |= 8;
            } else {
                result = CreateSubTask(804, ped);
            }
            goto lookAt;
        }
        m_pDraggedPed = static_cast<CPed*>(ExtComputeSlowJackedPed(
            m_pTargetVehicle, m_iTargetDoor));
        if (m_pDraggedPed)
            ExtRegisterReference(
                m_pDraggedPed,
                reinterpret_cast<void**>(&m_pDraggedPed));
        if (m_pDraggedPed && ExtIsPlayer(m_pDraggedPed) &&
            skipState == 2) {
            result = CreateSubTask(1302, ped);
            SendLeaderEvent(m_pDraggedPed, 0, nullptr);
            return result; // no LookAt pass on this path
        }
        int32 type = (m_bQuitAfterDraggingPedOut ||
                      m_iTargetDoor != 0x12)
            ? 820
            : 807;
        result = CreateSubTask(type, ped);
        int32 jackedArg =
            (m_iTargetDoor == 0x12 &&
             At<void*>(m_pTargetVehicle, 0x5A8) == nullptr)
                ? 11
                : 10;
        // A null dragged ped is dereferenced (quirk).
        void* jacked = ExtTaskNew(0x50);
        ExtBikeJackedCtor(jacked, m_pTargetVehicle, jackedArg,
                          m_iDraggedPedDownTime, ped, true);
        ExtAddTaskPrimaryMaybeInGroup(
            At<void*>(m_pDraggedPed, 0x538), jacked, true);
        if (static_cast<void*>(m_pDraggedPed) ==
                At<void*>(m_pTargetVehicle, 0x5A0) &&
            At<void*>(m_pTargetVehicle, 0x5A8) != nullptr) {
            void* passenger = At<void*>(m_pTargetVehicle, 0x5A8);
            void* jacked2 = ExtTaskNew(0x50);
            ExtBikeJackedCtor(jacked2, m_pTargetVehicle, 11,
                              m_iDraggedPedDownTime + 200, ped,
                              false);
            ExtAddTaskPrimaryMaybeInGroup(
                At<void*>(passenger, 0x538), jacked2, true);
            if (At<void*>(m_pTargetVehicle, 0x5A0) ==
                static_cast<void*>(m_pDraggedPed))
                SendLeaderEvent(m_pDraggedPed, 2, nullptr);
        }
        goto lookAt;
    }
    // Normal car shape.
    if (ExtCarHasDoorToOpen(m_pTargetVehicle, m_iTargetDoor)) {
        if (!ExtCarHasOpenableDoor(m_pTargetVehicle, m_iTargetDoor,
                                   ped)) {
            result = CreateSubTask(803, ped);
            goto lookAt;
        }
        if ((At<uint8>(this, 0x20) & 6) == 0 &&
            At<uint8>(At<void*>(m_pTargetVehicle, 0x4A8), 0xDE) ==
                0x13 &&
            m_iTargetDoor == 10 &&
            At<void*>(m_pTargetVehicle, 0x5A0) == nullptr) {
            result = MakeCarGetIn(this);
            goto lookAt;
        }
        result = CreateSubTask(802, ped);
        goto lookAt;
    }
    if (!ExtIsCarSlowJackRequired(m_pTargetVehicle, m_iTargetDoor,
                                  ped)) {
        result = m_bQuitAfterDraggingPedOut
            ? CreateSubTask(1302, ped)
            : MakeCarGetIn(this);
        goto lookAt;
    }
    m_pDraggedPed = static_cast<CPed*>(ExtComputeSlowJackedPed(
        m_pTargetVehicle, m_iTargetDoor));
    if (m_pDraggedPed)
        ExtRegisterReference(
            m_pDraggedPed,
            reinterpret_cast<void**>(&m_pDraggedPed));
    if (m_pDraggedPed && ExtIsPlayer(m_pDraggedPed) &&
        skipState == 2) {
        result = CreateSubTask(1302, ped);
        SendLeaderEvent(m_pDraggedPed, 0, nullptr);
        goto lookAt;
    }
    if (!m_bQuitAfterDraggingPedOut) {
        if (!m_pDraggedPed) {
            result = MakeCarGetIn(this);
            goto lookAt;
        }
        if (ExtAreInSameGroup(m_pDraggedPed, ped) ||
            (At<uint8>(m_pDraggedPed, 0x587) & 0x20)) {
            result = SameGroupDragged(this, ped);
            goto lookAt;
        }
    }
    if (m_bQuitAfterDraggingPedOut && !m_pDraggedPed) {
        result = CreateSubTask(1302, ped);
        goto lookAt;
    }
    result = SlowDraggedOutSequence(this, ped);

lookAt:
    if (!(At<uint8>(m_pTargetVehicle, 0x569) & 2)) {
        // Occupants look at the entering ped; friendly or
        // same-group occupants get the shorter duration.
        // Constants TERAMATI: 2000+1000r / 6000+2000r with
        // r = (rand() & 0xFFFF) / 65536.
        for (int32 i = 0; i < 9; ++i) {
            void* occupant = At<void*>(
                m_pTargetVehicle,
                i < 8 ? 0x5A8 + static_cast<std::size_t>(i) * 8
                      : 0x5A0);
            if (!occupant)
                continue;
            bool friendly = ExtIsFriendlyWith(
                                At<void*>(ped, 0x538), occupant) ||
                            ExtAreInSameGroup(ped, occupant);
            int32 duration =
                (friendly ? 2000 : 6000) +
                static_cast<int32>(
                    (friendly ? 1000.0f : 2000.0f) *
                    (static_cast<float>(std::rand() & 0xFFFF) *
                     1.52587890625e-05f));
            ExtLookAt(ikChainMan, "TaskEnterCar", ped, occupant,
                      5, duration, nullptr, 0, 0.5f, 0x15E, 3, 0);
        }
    }
    return result;
}
