#include "TaskCarUtils.h"

#include <cmath>
#include <cstddef>
#include <cstdint>

#include "../Maths/Maths.h" // CMatrix, Multiply3x3, operator*, Invert

// CCarEnterExit — see header. Bodies from the arm64 disassembly
// 0x617490..0x61B278 of the locked target build. Status:
// reversed, NOT verified on device.
//
// CPed/CVehicle fields are reached by raw offset (their headers
// cannot be included together; see header). Offsets TERAMATI in
// the disassembly, names cross-checked against Peds/Ped.h and
// Vehicles/Vehicle.h: entity transform +0x08, heading +0x14,
// matrix ptr +0x18, clump +0x20, entity flags +0x28, model
// index +0x32, entity info +0x5A, attach entity +0x150;
// vehicle handling ptr +0x4A8 (mFlags +0xCC, fSeatOffsetDist
// +0xD4, AnimGroup +0xDE), vehicle flags +0x568, driver +0x5A0,
// passengers +0x5A8, numGettingIn +0x5E9, gettingInFlags
// +0x5EA, gettingOutFlags +0x5EB, maxPassengers +0x5EC, fire
// +0x5F8, createdBy +0x610, health +0x634, beingTowed +0x640,
// baseVehicleType +0x734, vehicleType +0x738, car nodes
// +0x800 (CAutomobile); ped intelligence +0x538, player data
// +0x540, CharCreatedBy +0x548, moveState +0x550, ped flags
// byte +0x587, motionAnimGroup +0x630, acquaintance +0x63C,
// health +0x6AC, currentHeading +0x6C4, myVehicle +0x708,
// pedType +0x720, stats +0x728.
//
// Externals reached by asm label with the original mangled
// names (classes not reversed yet, or their headers collide
// with the raw-offset approach above — dedupe when
// integrating). Bool8 returns are spelled uint8 where the
// original masks the result with 0xFF.
extern void* ms_modelInfoPtrs[] asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
extern char m_vehicleAnimGroups[]
    asm("_ZN21CVehicleAnimGroupData19m_vehicleAnimGroupsE");
extern uint32 ms_snTimeInMilliseconds
    asm("_ZN6CTimer22m_snTimeInMillisecondsE");
extern char TheCamera[] asm("TheCamera");

// Returns CVector by value, so no C linkage.
CVector VehicleAnimGroup_ComputeAnimDoorOffsets(const void*, int32)
    asm("_ZN17CVehicleAnimGroup22ComputeAnimDoorOffsetsEi");

namespace {

extern "C" {
bool Vehicle_CanPedOpenLocks(const CVehicle*, const CPed*)
    asm("_ZNK8CVehicle15CanPedOpenLocksEPK4CPed");
bool Vehicle_CanBeDriven(const CVehicle*)
    asm("_ZNK8CVehicle11CanBeDrivenEv");
uint8 Vehicle_IsLawEnforcementVehicle(const CVehicle*)
    asm("_ZNK8CVehicle23IsLawEnforcementVehicleEv");
uint8 Vehicle_IsUpsideDown(const CVehicle*)
    asm("_ZNK8CVehicle12IsUpsideDownEv");
uint8 Vehicle_IsOnItsSide(const CVehicle*)
    asm("_ZNK8CVehicle11IsOnItsSideEv");
void Vehicle_ClearGettingInFlags(CVehicle*, uint8)
    asm("_ZN8CVehicle19ClearGettingInFlagsEh");
bool Ped_IsPlayer(const CPed*) asm("_ZNK4CPed8IsPlayerEv");
void Ped_RestartNonPartialAnims(CPed*)
    asm("_ZN4CPed22RestartNonPartialAnimsEv");
void Ped_StopNonPartialAnims(CPed*) asm("_ZN4CPed19StopNonPartialAnimsEv");
bool PedIntelligence_IsFriendlyWith(const void*, const CPed&)
    asm("_ZNK16CPedIntelligence14IsFriendlyWithERK4CPed");
bool PedGroups_AreInSameGroup(const CPed*, const CPed*)
    asm("_ZN10CPedGroups14AreInSameGroupEPK4CPedS2_");
void* PedGroups_GetPedsGroup(const CPed*)
    asm("_ZN10CPedGroups12GetPedsGroupEPK4CPed");
bool PedGroup_IsAnyoneUsingCar(const void*, const CVehicle&)
    asm("_ZNK9CPedGroup16IsAnyoneUsingCarERK8CVehicle");
uint8 UpsideDownCarCheck_IsCarUpsideDown(void*, const CVehicle*)
    asm("_ZN19CUpsideDownCarCheck15IsCarUpsideDownEPK8CVehicle");
bool World_ProcessLineOfSight(const CVector&, const CVector&, void*,
                              void*&, bool, bool, bool, bool, bool,
                              bool, bool, bool)
    asm("_ZN6CWorld18ProcessLineOfSightERK7CVectorS2_R9CColPointRP7CEntitybbbbbbbb");
bool World_GetIsLineOfSightClear(const CVector&, const CVector&, bool,
                                 bool, bool, bool, bool, bool, bool)
    asm("_ZN6CWorld21GetIsLineOfSightClearERK7CVectorS2_bbbbbbb");
void* World_TestSphereAgainstWorld(CVector, float, const CVehicle*, bool,
                                   bool, bool, bool, bool, bool)
    asm("_ZN6CWorld22TestSphereAgainstWorldE7CVectorfP7CEntitybbbbbb");
bool World_ProcessVerticalLine(const CVector&, float, void*, void*&, bool,
                               bool, bool, bool, bool, bool, void*)
    asm("_ZN6CWorld19ProcessVerticalLineERK7CVectorfR9CColPointRP7CEntitybbbbbbP15CStoredCollPoly");
void* Entity_GetColModel(const CVehicle*) asm("_ZN7CEntity11GetColModelEv");
bool Collision_TestLineSphere(const void*, const void*)
    asm("_ZN10CCollision14TestLineSphereERK8CColLineRK10CColSphere");
void Vector_FromMultiply(CVector*, const CMatrix&, const CVector&)
    asm("_ZN7CVector12FromMultiplyERK7CMatrixRKS_");
void Bike_GetCorrectedWorldDoorPosition(const CVehicle*, CVector&,
                                        CVector, CVector)
    asm("_ZN5CBike29GetCorrectedWorldDoorPositionER7CVectorS0_S0_");
void* PlayerPed_GetPadFromPlayer(const CPed*)
    asm("_ZN10CPlayerPed16GetPadFromPlayerEv");
uint8 Pad_MeleeAttackJustDown(void*) asm("_ZN4CPad19MeleeAttackJustDownEv");
int16 Pad_GetPedWalkLeftRight(void*)
    asm("_ZN4CPad19GetPedWalkLeftRightEv");
int16 Pad_GetPedWalkUpDown(void*) asm("_ZN4CPad16GetPedWalkUpDownEv");
float General_GetRadianAngleBetweenPoints(float, float, float, float)
    asm("_ZN8CGeneral27GetRadianAngleBetweenPointsEffff");
void* TaskManager_GetActiveTask(const void*)
    asm("_ZNK12CTaskManager13GetActiveTaskEv");
void TaskManager_SetTask(void*, void*, int32, bool)
    asm("_ZN12CTaskManager7SetTaskEP5CTaskib");
void* Task_operator_new(std::size_t) asm("_ZN5CTasknwEm");
void EventPedEnteredMyVehicle_ctor(void*, const CPed*, const CVehicle*,
                                   int32)
    asm("_ZN25CEventPedEnteredMyVehicleC1EPK4CPedPK8CVehiclei");
void EventPedEnteredMyVehicle_dtor(void*)
    asm("_ZN25CEventPedEnteredMyVehicleD1Ev");
void EventDraggedOutCar_ctor(void*, const CVehicle*, const CPed*, bool)
    asm("_ZN19CEventDraggedOutCarC1EPK8CVehiclePK4CPedb");
void EventDraggedOutCar_dtor(void*) asm("_ZN19CEventDraggedOutCarD1Ev");
void EventGroup_Add(void*, void*, bool) asm("_ZN11CEventGroup3AddER6CEventb");
void* AnimBlendClumpGetFirstAssociation(void*, uint32)
    asm("_Z35RpAnimBlendClumpGetFirstAssociationP7RpClumpj");
void* AnimBlendGetNextAssociation(void*, uint32)
    asm("_Z29RpAnimBlendGetNextAssociationP21CAnimBlendAssociationj");
void* AnimBlendClumpGetAssociation(void*, uint32)
    asm("_Z30RpAnimBlendClumpGetAssociationP7RpClumpj");
void* AnimManager_BlendAnimation(void*, int32, int32, float)
    asm("_ZN12CAnimManager14BlendAnimationEP7RpClump12AssocGroupId11AnimationIdf");
int32 AnimManager_GetAnimationBlockIndex(const char*)
    asm("_ZN12CAnimManager22GetAnimationBlockIndexEPKc");
void AnimManager_AddAnimBlockRef(int32)
    asm("_ZN12CAnimManager15AddAnimBlockRefEi");
void AnimManager_RemoveAnimBlockRef(int32)
    asm("_ZN12CAnimManager18RemoveAnimBlockRefEi");
void* AnimManager_GetAnimAssociation(int32, int32)
    asm("_ZN12CAnimManager18GetAnimAssociationE12AssocGroupId11AnimationId");
void AnimManager_UncompressAnimation(void*)
    asm("_ZN12CAnimManager19UncompressAnimationEP19CAnimBlendHierarchy");
void Streaming_RequestModel(int32, int32)
    asm("_ZN10CStreaming12RequestModelEii");
void Streaming_LoadAllRequestedModels(bool)
    asm("_ZN10CStreaming22LoadAllRequestedModelsEb");
void TaskSetPedInAsDriver_ctor(void*, CVehicle*, void*)
    asm("_ZN30CTaskSimpleCarSetPedInAsDriverC1EP8CVehicleP28CTaskUtilityLineUpPedWithCar");
void TaskSetPedInAsDriver_ProcessPed(void*, CPed*)
    asm("_ZN30CTaskSimpleCarSetPedInAsDriver10ProcessPedEP4CPed");
void TaskSetPedInAsDriver_dtor(void*)
    asm("_ZN30CTaskSimpleCarSetPedInAsDriverD1Ev");
void TaskSetPedInAsPassenger_ctor(void*, CVehicle*, int32, void*)
    asm("_ZN33CTaskSimpleCarSetPedInAsPassengerC1EP8CVehicleiP28CTaskUtilityLineUpPedWithCar");
void TaskSetPedInAsPassenger_ProcessPed(void*, CPed*)
    asm("_ZN33CTaskSimpleCarSetPedInAsPassenger10ProcessPedEP4CPed");
void TaskSetPedInAsPassenger_dtor(void*)
    asm("_ZN33CTaskSimpleCarSetPedInAsPassengerD1Ev");
void TaskComplexCarDrive_ctor(void*, CVehicle*)
    asm("_ZN20CTaskComplexCarDriveC1EP8CVehicle");
void TaskComplexCarDriveWander_ctor(void*, CVehicle*, int32, float)
    asm("_ZN26CTaskComplexCarDriveWanderC1EP8CVehicleif");
uint32 PedType_GetPedFlag(int32) asm("_ZN8CPedType10GetPedFlagEi");
void Acquaintance_SetAsAcquaintance(void*, int32, uint32)
    asm("_ZN13CAcquaintance17SetAsAcquaintanceEij");
} // extern "C"

template <typename T>
T& At(const void* base, std::size_t offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<std::uintptr_t>(base) +
                                 offset);
}

CMatrix* MatrixPtr(const void* entity) {
    return At<CMatrix*>(entity, 0x18);
}

// Position pattern used throughout the original: matrix
// translation when allocated, else the simple transform.
CVector PosOf(const void* entity) {
    if (CMatrix* mat = MatrixPtr(entity))
        return CVector(mat->tx, mat->ty, mat->tz);
    return At<CVector>(entity, 0x8);
}

void* Handling(const CVehicle& vehicle) {
    return At<void*>(&vehicle, 0x4A8);
}
uint32 HandlingFlags(const CVehicle& vehicle) {
    return At<uint32>(Handling(vehicle), 0xCC);
}
int32 BaseVehicleType(const CVehicle& vehicle) {
    return At<int32>(&vehicle, 0x734);
}
// The recurring alternate door/seat mapping condition
// (TERAMATI): baseVehicleType 9, or handling mFlags & 0x200.
bool IsAlternate(const CVehicle& vehicle) {
    return BaseVehicleType(vehicle) == 9 ||
           (HandlingFlags(vehicle) & 0x200) != 0;
}
CPed* Driver(const CVehicle& vehicle) {
    return At<CPed*>(&vehicle, 0x5A0);
}
CPed* Passenger(const CVehicle& vehicle, int32 index) {
    return At<CPed*>(&vehicle, 0x5A8 + index * 8);
}
uint8 GettingInFlags(const CVehicle& vehicle) {
    return At<uint8>(&vehicle, 0x5EA);
}

// Virtual door query through the vtable slot at byte offset
// `slot` (0x120 IsDoorReady, 0x128 IsDoorFullyOpen, 0x130
// IsDoorClosed, 0x138 IsDoorMissing; uint32-door overloads,
// slot order from Vehicles/Vehicle.h).
bool DoorQuery(const CVehicle& vehicle, std::size_t slot, int32 door) {
    using Fn = bool (*)(const CVehicle*, int32);
    void* vtable = At<void*>(&vehicle, 0);
    return At<Fn>(vtable, slot)(&vehicle, door);
}

void* ModelInfoOf(const CVehicle& vehicle) {
    return ms_modelInfoPtrs[At<int16>(&vehicle, 0x32)];
}
// CVehicleModelInfo::m_pStructure (+0x90) positions array;
// front seat is index 4 (index 0 when the model-info vehicle
// type at +0x6C is 5), rear seat index 5 (TERAMATI).
CVector SeatLocal(const CVehicle& vehicle, bool rear) {
    void* structure = At<void*>(ModelInfoOf(vehicle), 0x90);
    if (rear)
        return At<CVector>(structure, 0x3C);
    const int32 type = At<int32>(ModelInfoOf(vehicle), 0x6C);
    return At<CVector>(structure, type == 5 ? 0x0 : 0x30);
}

constexpr float kPi = 3.1415927410125732f;
constexpr float kTwoPi = 6.2831854820251465f;

} // namespace

const float CCarEnterExit::ms_fSmallTurnAmount = 0.01f;
const float CCarEnterExit::ms_fMinSpeedPlayerCanStepOutCar = 0.24f;
const float CCarEnterExit::ms_fMinSpeedPlayerCanJumpOutCar = 0.4f;
const float CCarEnterExit::ms_fMaxSpeed_CanDragPedOut = 0.1f;
const float CCarEnterExit::ms_fMaxSpeed_PlayerCanDragPedOut = 0.2f;
float CCarEnterExit::ms_fPlayerMinQuitTime = 500.0f;
CVector CCarEnterExit::ms_vecPedGetUpAnimOffset;
CVector CCarEnterExit::ms_vecPedQuickDraggedOutCarAnimOffset;
bool CCarEnterExit::ms_bPedOffsetsCalculated = false;
CVector CCarEnterExit::ms_vecPedBedLAnimOffset;
CVector CCarEnterExit::ms_vecPedBedRAnimOffset;
CVector CCarEnterExit::ms_vecPedDeskAnimOffset;
CVector CCarEnterExit::ms_vecPedChairAnimOffset;

// 0x61887C. Tables are .rodata int32[11] indexed by door - 8
// (doors 8..18), values TERAMATI; out of range returns 0.
int32 CCarEnterExit::ComputeDoorFlag(const CVehicle& vehicle, int32 door,
                                     bool checkAlternate) {
    static const int32 kNormal[11] = {4, 8, 1, 2, 0, 0, 0, 0, 0, 0, 1};
    static const int32 kAlternate[11] = {5, 10, 5, 10, 0, 0, 0, 0, 0, 0, 5};
    const int32 index = door - 8;
    if (static_cast<uint32>(index) >= 11)
        return 0;
    return (checkAlternate && IsAlternate(vehicle)) ? kAlternate[index]
                                                     : kNormal[index];
}

// 0x6188D8. The alternate table is the same one ComputeDoorFlag
// uses (shared .rodata at 0x760530, TERAMATI).
int32 CCarEnterExit::ComputeOppositeDoorFlag(const CVehicle& vehicle,
                                             int32 door,
                                             bool checkAlternate) {
    static const int32 kNormal[11] = {1, 2, 4, 8, 0, 0, 0, 0, 0, 0, 4};
    static const int32 kAlternate[11] = {5, 10, 5, 10, 0, 0, 0, 0, 0, 0, 5};
    const int32 index = door - 8;
    if (static_cast<uint32>(index) >= 11)
        return 0;
    return (checkAlternate && IsAlternate(vehicle)) ? kAlternate[index]
                                                     : kNormal[index];
}

// 0x618934.
bool CCarEnterExit::IsDriverDoorFlag(const CVehicle& vehicle, uint8 flag,
                                     bool checkAlternate) {
    if (checkAlternate && IsAlternate(vehicle))
        return flag == 5;
    return flag == 1;
}

// 0x618970. Door flag mapping TERAMATI from the jump tables:
// 8->4, 9->8, 10->1, 11->2, 18->1, anything else 0. A door is
// in use when its flag is in gettingInFlags or gettingOutFlags.
bool CCarEnterExit::IsCarDoorInUse(const CVehicle& vehicle, int32 door1,
                                   int32 door2) {
    const auto flagFor = [](int32 door) -> uint8 {
        switch (door) {
        case 8: return 4;
        case 9: return 8;
        case 10: return 1;
        case 11: return 2;
        case 18: return 1;
        default: return 0;
        }
    };
    const auto inUse = [&vehicle](uint8 flag) {
        return (flag & At<uint8>(&vehicle, 0x5EA)) != 0 ||
               (flag & At<uint8>(&vehicle, 0x5EB)) != 0;
    };
    return inUse(flagFor(door1)) || inUse(flagFor(door2));
}

// 0x618A44.
bool CCarEnterExit::IsCarDoorReady(const CVehicle& vehicle, int32 door) {
    if (DoorQuery(vehicle, 0x120, door))
        return true;
    return DoorQuery(vehicle, 0x128, door);
}

// 0x618A94.
bool CCarEnterExit::CarHasDoorToOpen(const CVehicle& vehicle, int32 door) {
    if (DoorQuery(vehicle, 0x138, door))
        return false;
    return !DoorQuery(vehicle, 0x128, door);
}

// 0x618AE8.
bool CCarEnterExit::CarHasDoorToClose(const CVehicle& vehicle, int32 door) {
    if (DoorQuery(vehicle, 0x138, door))
        return false;
    return !DoorQuery(vehicle, 0x130, door);
}

// 0x618B3C. Quirk TERAMATI: the door argument is overwritten
// by the ped pointer before the call, i.e. ignored.
bool CCarEnterExit::CarHasOpenableDoor(const CVehicle& vehicle, int32 door,
                                       const CPed& ped) {
    (void)door;
    return Vehicle_CanPedOpenLocks(&vehicle, &ped);
}

// 0x618B5C.
bool CCarEnterExit::CarHasPartiallyOpenDoor(const CVehicle& vehicle,
                                            int32 door) {
    if (DoorQuery(vehicle, 0x138, door))
        return false;
    if (DoorQuery(vehicle, 0x128, door))
        return false;
    return !DoorQuery(vehicle, 0x130, door);
}

// 0x618BC8. Entity info status (high 5 bits at +0x5A) != 5.
bool CCarEnterExit::IsVehicleHealthy(const CVehicle& vehicle) {
    return (At<uint8>(&vehicle, 0x5A) & 0xF8) != 0x28;
}

// 0x618BDC.
bool CCarEnterExit::IsPedHealthy(const CPed& ped) {
    return At<float>(&ped, 0x6AC) > 0.0f;
}

// 0x618BEC. Quirk TERAMATI: CanPedOpenLocks is called when the
// door-10 checks pass, but its result is discarded and false is
// always returned.
bool CCarEnterExit::IsCarQuickJackPossible(const CVehicle& vehicle,
                                           int32 door, const CPed& ped) {
    if (door == 10 && BaseVehicleType(vehicle) == 0 &&
        !DoorQuery(vehicle, 0x138, 10) && DoorQuery(vehicle, 0x130, 10)) {
        Vehicle_CanPedOpenLocks(&vehicle, &ped);
    }
    return false;
}

// 0x618C5C. The ped argument is never read (TERAMATI).
bool CCarEnterExit::IsCarSlowJackRequired(const CVehicle& vehicle,
                                          int32 door, const CPed& ped) {
    (void)ped;
    if (IsAlternate(vehicle)) {
        if (static_cast<uint32>(door) > 18)
            return false;
        const uint32 bit = 1u << door;
        if (bit & 0x40500) // doors 8, 10, 18
            return Driver(vehicle) != nullptr;
        if (bit & 0xA00) // doors 9, 11
            return Passenger(vehicle, 0) != nullptr;
        return false;
    }
    const uint8 animGroup = At<uint8>(Handling(vehicle), 0xDE);
    if (animGroup == 15 || animGroup == 16)
        return door == 10 && Driver(vehicle) != nullptr;
    switch (door) {
    case 8: return Passenger(vehicle, 0) != nullptr;
    case 9: return Passenger(vehicle, 2) != nullptr;
    case 10: return Driver(vehicle) != nullptr;
    case 11: return Passenger(vehicle, 1) != nullptr;
    default: return false;
    }
}

// 0x618D20.
CPed* CCarEnterExit::ComputeQuickJackedPed(const CVehicle& vehicle,
                                           int32 door) {
    if (door == 11)
        return Passenger(vehicle, 1);
    if (door == 10)
        return Driver(vehicle);
    return nullptr;
}

// 0x618D48.
CPed* CCarEnterExit::ComputeSlowJackedPed(const CVehicle& vehicle,
                                          int32 door) {
    if (IsAlternate(vehicle)) {
        if (static_cast<uint32>(door) > 18)
            return nullptr;
        const uint32 bit = 1u << door;
        if (bit & 0x40500)
            return Driver(vehicle);
        if (bit & 0xA00)
            return Passenger(vehicle, 0);
        return nullptr;
    }
    switch (door) {
    case 8: return Passenger(vehicle, 0);
    case 9: return Passenger(vehicle, 2);
    case 10: return Driver(vehicle);
    case 11: return Passenger(vehicle, 1);
    default: return nullptr;
    }
}

// 0x6190B4.
int32 CCarEnterExit::ComputeTargetDoorToExit(const CVehicle& vehicle,
                                             const CPed& ped) {
    if (Driver(vehicle) == &ped)
        return 10;
    const uint8 animGroup = At<uint8>(Handling(vehicle), 0xDE);
    if (animGroup == 15 || animGroup == 16)
        return 8;
    if (Passenger(vehicle, 0) == &ped)
        return IsAlternate(vehicle) ? 11 : 8;
    if (Passenger(vehicle, 1) == &ped)
        return 11;
    if (Passenger(vehicle, 2) == &ped)
        return 9;
    return -1;
}

// 0x619140. Vehicle flags byte +0x569 bit 1 (bIsBus in
// Vehicle.h) forces door 8 for every index (TERAMATI).
int32 CCarEnterExit::ComputeTargetDoorToEnterAsPassenger(
    const CVehicle& vehicle, int32 passengerIndex) {
    if (At<uint8>(&vehicle, 0x569) & 0x2)
        return 8;
    switch (passengerIndex) {
    case 0: return IsAlternate(vehicle) ? 11 : 8;
    case 1: return 11;
    case 2: return 9;
    default: return -1;
    }
}

// 0x6191A8.
int32 CCarEnterExit::ComputePassengerIndexFromCarDoor(
    const CVehicle& vehicle, int32 door) {
    if (IsAlternate(vehicle))
        return (door == 9 || door == 11) ? 0 : -1;
    static const int32 kIndex[4] = {0, 2, -1, 1}; // doors 8..11
    const int32 index = door - 8;
    if (static_cast<uint32>(index) >= 4)
        return -1;
    return kIndex[index];
}

// 0x617E20. Anim group stride 0x94 in m_vehicleAnimGroups
// (TERAMATI); ComputeAnimDoorOffsets index 0 = front doors,
// 1 = rear doors, 2 = door 18 / other (INFERENSI names).
CVector CCarEnterExit::GetPositionToOpenCarDoor(const CVehicle& vehicle,
                                                int32 door) {
    const uint8 animGroup = At<uint8>(Handling(vehicle), 0xDE);
    const void* group = m_vehicleAnimGroups + animGroup * 0x94;
    CMatrix* mat = MatrixPtr(&vehicle);

    if (IsAlternate(vehicle)) {
        if (door == 18) {
            const CVector offset =
                VehicleAnimGroup_ComputeAnimDoorOffsets(group, 2);
            const CVector seat = SeatLocal(vehicle, false);
            const CVector local(seat.x - offset.x, seat.y + offset.y,
                                seat.z - offset.z);
            return *mat * local;
        }
        CVector offset = VehicleAnimGroup_ComputeAnimDoorOffsets(group, 0);
        const CVector seat =
            SeatLocal(vehicle, door == 9 || door == 11);
        if (BaseVehicleType(vehicle) == 9) {
            if (door == 8 || door == 9)
                offset.x = -offset.x;
            CVector out;
            Bike_GetCorrectedWorldDoorPosition(&vehicle, out, offset,
                                               seat);
            return out;
        }
        const float seatOffset = At<float>(Handling(vehicle), 0xD4);
        float x;
        if (door == 8 || door == 9) {
            offset.x = -offset.x;
            x = seatOffset + seat.x;
        } else {
            x = seat.x - seatOffset;
        }
        const CVector local(x - offset.x, seat.y - offset.y,
                            seat.z - offset.z);
        return *mat * local;
    }

    float seatOffset = At<float>(Handling(vehicle), 0xD4);
    int32 offsetIndex;
    if (door == 8 || door == 10) {
        offsetIndex = 0;
    } else {
        offsetIndex = (door == 9 || door == 11) ? 1 : 2;
        if (offsetIndex == 1 && animGroup == 101)
            seatOffset = 0.0f;
    }
    CVector offset =
        VehicleAnimGroup_ComputeAnimDoorOffsets(group, offsetIndex);

    CVector seat;
    float localX;
    switch (door) {
    case 8:
        seat = SeatLocal(vehicle, false);
        localX = seat.x + seatOffset + offset.x;
        break;
    case 9:
        seat = SeatLocal(vehicle, true);
        localX = -(seat.x + seatOffset) - offset.x;
        break;
    case 10:
        seat = SeatLocal(vehicle, false);
        localX = -(seat.x + seatOffset) - offset.x;
        break;
    case 11:
        seat = SeatLocal(vehicle, true);
        localX = seat.x + seatOffset + offset.x;
        break;
    default:
        seat = SeatLocal(vehicle, false);
        offset = CVector(0.0f, 0.0f, 0.0f);
        localX = seat.x;
        break;
    }
    CVector local(localX, seat.y - offset.y, seat.z - offset.z);

    const int32 vehicleType = At<int32>(&vehicle, 0x738);
    if (vehicleType == 1 || vehicleType == 4 ||
        (HandlingFlags(vehicle) & 0x8) != 0) {
        // Virtual GetHeightAboveRoad, vtable slot +0x1B0.
        using Fn = float (*)(const CVehicle*);
        void* vtable = At<void*>(&vehicle, 0);
        const float height = At<Fn>(vtable, 0x1B0)(&vehicle);
        local.z = 0.949999988079071f - height;
    }

    CVector result = PosOf(&vehicle);
    const CVector rotated = Multiply3x3(*mat, local);
    result.x += rotated.x;
    result.y += rotated.y;
    result.z += rotated.z;
    // Quirk TERAMATI: the original also transforms the seat
    // position (with localX in seat.x) and discards the result.
    seat.x = localX;
    (void)Multiply3x3(*mat, seat);
    return result;
}

// 0x6179D4.
bool CCarEnterExit::IsRoomForPedToLeaveCar(const CVehicle& vehicle,
                                           int32 door, CVector* offset) {
    CVector seat;
    if (IsAlternate(vehicle)) {
        seat = SeatLocal(vehicle, door == 9 || door == 11);
        if (door == 10 || door == 11)
            seat.x = -seat.x;
    } else {
        switch (door) {
        case 8: seat = SeatLocal(vehicle, false); break;
        case 9: seat = SeatLocal(vehicle, true); break;
        case 10:
            seat = SeatLocal(vehicle, false);
            seat.x = -seat.x;
            break;
        case 11:
            seat = SeatLocal(vehicle, true);
            seat.x = -seat.x;
            break;
        default: return false;
        }
    }
    CMatrix* mat = MatrixPtr(&vehicle);
    CVector seatWorld = *mat * seat;
    CVector doorPos = GetPositionToOpenCarDoor(vehicle, door);
    if (offset) {
        CVector local = *offset;
        if (door == 8 || door == 9)
            local.x = -local.x;
        const CVector rotated = Multiply3x3(*mat, local);
        doorPos.x += rotated.x;
        doorPos.y += rotated.y;
        doorPos.z += rotated.z;
    }
    if (mat->zz < 0.0f) {
        doorPos.z += 0.5f;
        seatWorld.z += 0.5f;
    }

    CVector end;
    if (BaseVehicleType(vehicle) == 9) {
        end = doorPos;
        end.z = doorPos.z + 0.20000000298023224f;
        doorPos.z = end.z + 0.3499999940395355f;
    } else {
        const float dx = doorPos.x - seatWorld.x;
        const float dy = doorPos.y - seatWorld.y;
        const float dist = std::sqrt(dx * dx + dy * dy);
        const float scale = (dist + 0.3499999940395355f) / dist;
        end = CVector(seatWorld.x + dx * scale, seatWorld.y + dy * scale,
                      doorPos.z);
    }
    if (!World_GetIsLineOfSightClear(seatWorld, end, true, false, false,
                                     true, false, false, false))
        return false;

    void* hit = World_TestSphereAgainstWorld(
        doorPos, 0.3499999940395355f, &vehicle,
        BaseVehicleType(vehicle) != 6, true, false, true, false, false);
    if (hit) {
        const bool special =
            At<uint16>(hit, 0x32) == 0x260 &&
            At<uint16>(&vehicle, 0x32) == 0x241;
        if (!special && hit != At<void*>(&vehicle, 0x150))
            return false;
    }

    // CColPoint is only read at +0x08 (point z); the original
    // zeroes the first 0x10 bytes before the call (TERAMATI).
    alignas(8) char colPoint[0x40] = {};
    void* hitEntity = nullptr;
    const bool verticalHit = World_ProcessVerticalLine(
        doorPos, 1000.0f, colPoint, hitEntity, true, false, false, true,
        false, false, nullptr);
    float colZ = At<float>(colPoint, 0x8);
    if (verticalHit && colZ > doorPos.z &&
        colZ < doorPos.z + 0.6000000238418579f)
        return false;

    const int32 model = At<int16>(&vehicle, 0x32);
    if (BaseVehicleType(vehicle) == 5 || model == 417 || model == 447 ||
        model == 460 || model == 0x21B) {
        // Quirk TERAMATI: colZ is compared against itself, so
        // this is true for every non-NaN colZ.
        return colZ == 0.0f || colZ >= colZ - 1.0f;
    }
    alignas(8) char colPoint2[0x40] = {};
    void* hitEntity2 = nullptr;
    if (!World_ProcessVerticalLine(doorPos, -1000.0f, colPoint2,
                                   hitEntity2, true, false, false, true,
                                   false, false, nullptr))
        return false;
    colZ = At<float>(colPoint2, 0x8);
    return colZ == 0.0f || colZ >= colZ - 1.0f;
}

// 0x618704.
bool CCarEnterExit::IsPathToDoorBlockedByVehicleCollisionModel(
    const CPed& ped, CVehicle& vehicle, const CVector& doorPos) {
    if (At<uint16>(&vehicle, 0x32) == 0x241)
        return false;
    void* colModel = Entity_GetColModel(&vehicle);
    void* colData = At<void*>(colModel, 0x30);
    CMatrix inverse;
    Invert(*MatrixPtr(&vehicle), inverse);
    CVector pedLocal, doorLocal;
    Vector_FromMultiply(&pedLocal, inverse, PosOf(&ped));
    Vector_FromMultiply(&doorLocal, inverse, doorPos);
    // Line end z is the ped's local z, not the door's (TERAMATI).
    const CVector line[2] = {pedLocal,
                             CVector(doorLocal.x, doorLocal.y, pedLocal.z)};
    const int16 numSpheres = At<int16>(colData, 0x0);
    const char* spheres = At<const char*>(colData, 0x8);
    int32 i = 0;
    for (; i < numSpheres; i++) {
        // Only centre + radius (0x10 bytes) are copied into the
        // stack CColSphere in the original (TERAMATI).
        alignas(8) char sphere[0x14] = {};
        const char* src = spheres + i * 0x14;
        for (int32 j = 0; j < 0x10; j++)
            sphere[j] = src[j];
        if (Collision_TestLineSphere(line, sphere))
            break;
    }
    return i != numSpheres;
}

namespace {

// Shared tail of IsVehicleStealable / IsClearToDriveAway
// (TERAMATI, inlined in both): line of sight from a point
// 1.5 + half the collision-box y extent ahead of the vehicle
// (along the matrix up column) back to the vehicle position.
bool FrontLineClear(const CVehicle& vehicle) {
    void* modelInfo = ModelInfoOf(vehicle);
    void* colModel = At<void*>(modelInfo, 0x30);
    const float boxMinY = At<float>(colModel, 0x4);
    const float boxMaxY = At<float>(colModel, 0x10);
    CMatrix* mat = MatrixPtr(&vehicle);
    // The original reads the up column through mat even when
    // mat is null and only the position falls back to the
    // transform (quirk TERAMATI); keep the same dereference.
    const float dist = 1.5f + (boxMaxY - boxMinY) * 0.5f;
    const CVector pos = PosOf(&vehicle);
    const CVector front(pos.x + mat->xy * dist, pos.y + mat->yy * dist,
                        pos.z + mat->zy * dist);
    alignas(8) char colPoint[0x40] = {};
    void* hitEntity = nullptr;
    const bool hit = World_ProcessLineOfSight(
        front, pos, colPoint, hitEntity, true, true, false, false, false,
        true, true, false);
    return hitEntity == &vehicle || !hit;
}

} // namespace

// 0x618E04.
bool CCarEnterExit::IsVehicleStealable(const CVehicle& vehicle,
                                       const CPed& ped) {
    const int32 vehicleType = At<int32>(&vehicle, 0x738);
    if (vehicleType == 3 || vehicleType == 4)
        return false;
    const int32 baseType = BaseVehicleType(vehicle);
    if (baseType != 9 && baseType != 0)
        return false;
    const uint8 createdBy = At<uint8>(&vehicle, 0x610);
    if ((createdBy | 0x2) != 0x3 &&
        At<CVehicle*>(&ped, 0x708) != &vehicle)
        return false;
    // Stack CUpsideDownCarCheck (size 0x30, DWARF) with no ctor
    // call in the original (TERAMATI).
    alignas(8) char upsideDownCheck[0x30] = {};
    if (UpsideDownCarCheck_IsCarUpsideDown(upsideDownCheck, &vehicle) != 0)
        return false;
    if (!Vehicle_CanBeDriven(&vehicle))
        return false;
    if (Vehicle_IsLawEnforcementVehicle(&vehicle) != 0)
        return false;
    if (CPed* driver = Driver(vehicle)) {
        if (At<uint8>(driver, 0x548) == 2)
            return false;
        if (Ped_IsPlayer(driver))
            return false;
        void* intelligence = At<void*>(&ped, 0x538);
        if (PedIntelligence_IsFriendlyWith(intelligence, *driver))
            return false;
        if (PedGroups_AreInSameGroup(&ped, driver))
            return false;
    }
    if (void* group = PedGroups_GetPedsGroup(&ped)) {
        if (PedGroup_IsAnyoneUsingCar(group, vehicle))
            return false;
    }
    if (At<void*>(&vehicle, 0x5F8) != nullptr)
        return false;
    if (At<float>(&vehicle, 0x634) <= 600.0f)
        return false;
    if (Vehicle_IsUpsideDown(&vehicle) != 0)
        return false;
    if (Vehicle_IsOnItsSide(&vehicle) != 0)
        return false;
    return FrontLineClear(vehicle);
}

// 0x618FE0.
bool CCarEnterExit::IsClearToDriveAway(const CVehicle& vehicle) {
    return FrontLineClear(vehicle);
}

// 0x617490. Candidate distances start at 999 (TERAMATI
// sentinel); selection is default door 8, then door 11 if
// strictly nearer, then door 9 if strictly nearer than the
// current best — even if the winning candidate was never
// evaluated, in which case outPos holds stale registers in the
// original (quirk; here it holds the ped position) and
// outDoor is still written.
bool CCarEnterExit::GetNearestCarPassengerDoor(const CPed& ped,
                                               const CVehicle& vehicle,
                                               CVector& outPos,
                                               int32& outDoor, bool a,
                                               bool b, bool c) {
    const CVector pedPos = PosOf(&ped);
    const uint8 animGroup = At<uint8>(Handling(vehicle), 0xDE);

    if (animGroup == 15 || animGroup == 16) {
        if (b && (GettingInFlags(vehicle) & 0x4))
            return false;
        if (c && !IsRoomForPedToLeaveCar(vehicle, 8, nullptr))
            return false;
        outPos = GetPositionToOpenCarDoor(vehicle, 8);
        outDoor = 8;
        return true;
    }

    struct Candidate {
        CVector pos;
        float dx = 999.0f;
        float dy = 999.0f;
    };
    Candidate cand8{pedPos}, cand11{pedPos}, cand9{pedPos};
    bool found = false;
    const auto evaluate = [&](Candidate& cand, int32 door, uint8 flag) {
        if (b && (GettingInFlags(vehicle) & flag))
            return;
        if (c && !IsRoomForPedToLeaveCar(vehicle, door, nullptr))
            return;
        cand.pos = GetPositionToOpenCarDoor(vehicle, door);
        cand.dx = cand.pos.x - pedPos.x;
        cand.dy = cand.pos.y - pedPos.y;
        found = true;
    };

    if (IsAlternate(vehicle)) {
        if (!(a && Passenger(vehicle, 0))) {
            evaluate(cand11, 11, 0x2);
            evaluate(cand9, 9, 0x8);
        }
    } else {
        if (!(a && Passenger(vehicle, 0)))
            evaluate(cand8, 8, 0x4);
    }

    void* modelInfo = ModelInfoOf(vehicle);
    if (At<int8>(modelInfo, 0x7C) >= 3) {
        const bool gated = (HandlingFlags(vehicle) & 0x8000) != 0;
        const auto nodePresent = [&vehicle](int32 node) {
            return BaseVehicleType(vehicle) == 0 &&
                   At<void*>(&vehicle, 0x800 + node * 8) != nullptr;
        };
        if (!gated || nodePresent(11)) {
            if (!(a && Passenger(vehicle, 1)))
                evaluate(cand11, 11, 0x2);
        }
        if (!gated || nodePresent(9)) {
            if (!(a && Passenger(vehicle, 2)))
                evaluate(cand9, 9, 0x8);
        }
    }

    outPos = cand8.pos;
    outDoor = 8;
    float bestDx = cand8.dx, bestDy = cand8.dy;
    if (cand11.dx * cand11.dx + cand11.dy * cand11.dy <
        bestDx * bestDx + bestDy * bestDy) {
        outPos = cand11.pos;
        outDoor = 11;
        bestDx = cand11.dx;
        bestDy = cand11.dy;
    }
    if (cand9.dx * cand9.dx + cand9.dy * cand9.dy <
        bestDx * bestDx + bestDy * bestDy) {
        outPos = cand9.pos;
        outDoor = 9;
    }
    return found;
}

// 0x6181EC.
bool CCarEnterExit::GetNearestCarDoor(const CPed& ped,
                                      const CVehicle& vehicle,
                                      CVector& outPos, int32& outDoor) {
    const CVector pos10 = GetPositionToOpenCarDoor(vehicle, 10);
    const CVector pos8 = GetPositionToOpenCarDoor(vehicle, 8);
    const CVector* offset10 = nullptr;
    const CVector* offset8 = nullptr;

    const int32 baseType = BaseVehicleType(vehicle);
    const int32 vehicleType = At<int32>(&vehicle, 0x738);
    if ((baseType == 9 && vehicleType != 10) ||
        (baseType != 9 && vehicleType == 2)) {
        bool tryDoor18 = false;
        void* intelligence = At<void*>(&ped, 0x538);
        void* task = TaskManager_GetActiveTask(
            static_cast<char*>(intelligence) + 0x8);
        using TaskTypeFn = int32 (*)(void*);
        const int32 taskType =
            At<TaskTypeFn>(At<void*>(task, 0), 0x28)(task);
        CMatrix* mat = MatrixPtr(&vehicle);
        if (taskType != 700 &&
            std::fabs(mat->zx) < 0.10000000149011612f) {
            const CVector pedPos = PosOf(&ped);
            const CVector vehPos = PosOf(&vehicle);
            const float angle = std::atan2(-(pedPos.x - vehPos.x),
                                           pedPos.y - vehPos.y);
            const float heading =
                mat ? std::atan2(-mat->xy, mat->yy)
                    : At<float>(&vehicle, 0x14);
            float diff = angle - heading;
            if (diff > kPi)
                diff -= kTwoPi;
            else if (diff < -kPi)
                diff += kTwoPi;
            if (std::fabs(diff) < 0.5235987901687622f) {
                if (Ped_IsPlayer(&ped)) {
                    void* playerData = At<void*>(&ped, 0x540);
                    tryDoor18 =
                        (At<float>(playerData, 0x20) > 1.5f &&
                         outDoor == 0) ||
                        outDoor == 18;
                } else if (At<int32>(&ped, 0x720) == 6 ||
                           At<int32>(&ped, 0x550) != 6) {
                    tryDoor18 = outDoor == 18;
                } else {
                    void* stats = At<void*>(&ped, 0x728);
                    tryDoor18 = outDoor == 18 ||
                                (At<int8>(stats, 0x25) > 0x41 &&
                                 outDoor == 0);
                }
            }
        }
        if (tryDoor18 && IsRoomForPedToLeaveCar(vehicle, 18, nullptr)) {
            outDoor = 18;
            outPos = GetPositionToOpenCarDoor(vehicle, 18);
            return true;
        }
    } else {
        const bool noOffset = (At<uint8>(&vehicle, 0x569) & 0xA) != 0;
        if (!noOffset && Passenger(vehicle, 0))
            offset8 = &ms_vecPedQuickDraggedOutCarAnimOffset;
        if (!noOffset && Driver(vehicle))
            offset10 = &ms_vecPedQuickDraggedOutCarAnimOffset;
    }

    const CVector pedPos = PosOf(&ped);
    float dx10 = pos10.x - pedPos.x, dy10 = pos10.y - pedPos.y;
    float dx8 = pos8.x - pedPos.x, dy8 = pos8.y - pedPos.y;
    if (At<void*>(&vehicle, 0x640) != nullptr) {
        // Being towed: the nearer door's distance is poisoned
        // when its path is blocked (TERAMATI).
        if (dx10 * dx10 + dy10 * dy10 < dx8 * dx8 + dy8 * dy8) {
            if (IsPathToDoorBlockedByVehicleCollisionModel(
                    ped, const_cast<CVehicle&>(vehicle), pos10))
                dx10 = dy10 = 999.9000244140625f;
        } else {
            if (IsPathToDoorBlockedByVehicleCollisionModel(
                    ped, const_cast<CVehicle&>(vehicle), pos8))
                dx8 = dy8 = 999.9000244140625f;
        }
    }

    const auto succeed = [&](int32 door, const CVector& pos) {
        outDoor = door;
        outPos = pos;
        return true;
    };

    if ((HandlingFlags(vehicle) & 0x8000) != 0 && baseType == 0) {
        const bool node10 = At<void*>(&vehicle, 0x850) != nullptr;
        const bool node8 = At<void*>(&vehicle, 0x840) != nullptr;
        if (!node10) {
            if (!node8)
                return false;
            // Offset is offset10 here in the original (quirk).
            if (IsRoomForPedToLeaveCar(vehicle, 8,
                                       const_cast<CVector*>(offset10)))
                return succeed(8, pos8);
            return false;
        }
        if (!node8) {
            if (IsRoomForPedToLeaveCar(vehicle, 10,
                                       const_cast<CVector*>(offset10)))
                return succeed(10, pos10);
            return false;
        }
    }

    if (outDoor != 0 &&
        IsRoomForPedToLeaveCar(vehicle, outDoor,
                               const_cast<CVector*>(offset10))) {
        if (outDoor == 8)
            return succeed(8, pos8);
        if (outDoor == 10)
            return succeed(10, pos10);
        return false;
    }

    if (CPed* driver = Driver(vehicle)) {
        if (PedGroups_AreInSameGroup(driver, &ped))
            return false;
        if (At<uint8>(driver, 0x587) & 0x20)
            return false;
    }

    const bool bus = (At<uint8>(&vehicle, 0x569) & 0x2) != 0;
    if (bus || dx10 * dx10 + dy10 * dy10 < dx8 * dx8 + dy8 * dy8) {
        if (IsRoomForPedToLeaveCar(vehicle, 10,
                                   const_cast<CVector*>(offset10)))
            return succeed(10, pos10);
        if (IsRoomForPedToLeaveCar(vehicle, 8,
                                   const_cast<CVector*>(offset8)))
            return succeed(8, pos8);
        return false;
    }

    if (!IsRoomForPedToLeaveCar(vehicle, 8,
                                const_cast<CVector*>(offset8))) {
        if (IsRoomForPedToLeaveCar(vehicle, 10,
                                   const_cast<CVector*>(offset10)))
            return succeed(10, pos10);
        return false;
    }
    if (CPed* passenger = Passenger(vehicle, 0)) {
        if (!IsAlternate(vehicle) &&
            (PedGroups_AreInSameGroup(passenger, &ped) ||
             (At<uint8>(passenger, 0x587) & 0x20) != 0 ||
             At<uint8>(&vehicle, 0x610) == 2)) {
            if (IsRoomForPedToLeaveCar(vehicle, 10,
                                       const_cast<CVector*>(offset10)))
                return succeed(10, pos10);
        }
    }
    if ((GettingInFlags(vehicle) & 0x4) != 0 &&
        IsRoomForPedToLeaveCar(vehicle, 10,
                               const_cast<CVector*>(offset10)))
        return succeed(10, pos10);
    return succeed(8, pos8);
}

// 0x6191F8.
bool CCarEnterExit::IsPlayerToQuitCarEnter(const CPed& ped,
                                           const CVehicle& vehicle,
                                           int32 startTime, CTask* task) {
    void* pad = PlayerPed_GetPadFromPlayer(&ped);
    float heading = At<float>(&ped, 0x6C4);
    bool meleeQuits = false;
    if (task) {
        using TaskTypeFn = int32 (*)(void*);
        const int32 taskType =
            At<TaskTypeFn>(At<void*>(task, 0), 0x28)(task);
        const bool computeHeading =
            taskType == 203 || taskType == 208 || taskType == 704 ||
            taskType == 801 || taskType == 802 || taskType == 803 ||
            taskType == 804 || taskType == 805 || taskType == 807 ||
            taskType == 808 || taskType == 812 || taskType == 816 ||
            taskType == 817 || taskType == 820 || taskType == 829;
        meleeQuits = taskType == 704 || taskType == 802 ||
                     taskType == 803 || taskType == 804 ||
                     taskType == 817 || taskType == 820;
        if (computeHeading) {
            CMatrix* mat = MatrixPtr(&vehicle);
            const CVector pedPos = PosOf(&ped);
            const CVector vehPos = PosOf(&vehicle);
            const float dot = (pedPos.y - vehPos.y) * mat->yx +
                              (pedPos.x - vehPos.x) * mat->xx +
                              (pedPos.z - vehPos.z) * mat->zx;
            const float vehHeading =
                mat ? std::atan2(-mat->xy, mat->yy)
                    : At<float>(&vehicle, 0x14);
            heading = (dot > 0.0f ? 1.5707963705062866f
                                  : -1.5707963705062866f) +
                      vehHeading;
            if (mat->zz < 0.0f) {
                heading += kPi;
                if (heading > kPi)
                    heading -= kTwoPi;
            }
            if (heading > kPi)
                heading -= kTwoPi;
            else if (heading < -kPi)
                heading += kTwoPi;
        }
    }
    if (At<void*>(&vehicle, 0x5F8) != nullptr)
        return true;
    if (At<uint16>(pad, 0x110) != 0)
        return false;
    if (meleeQuits) {
        if (Pad_MeleeAttackJustDown(pad) != 0)
            return true;
    } else {
        const uint32 elapsed =
            ms_snTimeInMilliseconds - static_cast<uint32>(startTime);
        if (ms_fPlayerMinQuitTime >= static_cast<float>(elapsed))
            return false;
    }
    const float leftRight =
        static_cast<float>(Pad_GetPedWalkLeftRight(pad));
    const float upDown = static_cast<float>(Pad_GetPedWalkUpDown(pad));
    float angle = General_GetRadianAngleBetweenPoints(0.0f, 0.0f,
                                                      -leftRight, upDown);
    angle -= At<float>(TheCamera, 0x154);
    if (angle > heading + kPi)
        angle -= kTwoPi;
    else if (angle < heading - kPi)
        angle += kTwoPi;
    const float magnitude =
        std::sqrt(upDown * upDown + leftRight * leftRight) * 0.0078125f;
    if (magnitude <= 0.75f)
        return false;
    return std::fabs(angle - heading) > 0.7853981852531433f;
}

// 0x6194C4.
void CCarEnterExit::MakeUndraggedPassengerPedsLeaveCar(
    const CVehicle& vehicle, const CPed* draggedPed,
    const CPed* enteringPed) {
    for (int32 i = 0; i < At<uint8>(&vehicle, 0x5EC); i++) {
        CPed* passenger = Passenger(vehicle, i);
        if (!passenger || passenger == draggedPed)
            continue;
        if (At<uint8>(passenger, 0x58A) & 0x80)
            continue;
        const int32 door = ComputeTargetDoorToExit(vehicle, *passenger);
        alignas(8) char event[0x30];
        EventPedEnteredMyVehicle_ctor(event, enteringPed, &vehicle, door);
        void* intelligence = At<void*>(passenger, 0x538);
        EventGroup_Add(static_cast<char*>(intelligence) + 0xC8, event,
                       false);
        EventPedEnteredMyVehicle_dtor(event);
    }
}

// 0x6195F4.
void CCarEnterExit::MakeUndraggedDriverPedLeaveCar(const CVehicle& vehicle,
                                                   const CPed& ped) {
    CPed* driver = Driver(vehicle);
    alignas(8) char event[0x30];
    EventDraggedOutCar_ctor(event, &vehicle, &ped, true);
    void* intelligence = At<void*>(driver, 0x538);
    EventGroup_Add(static_cast<char*>(intelligence) + 0xC8, event, false);
    EventDraggedOutCar_dtor(event);
}

namespace {

// Shared association-kill loop (TERAMATI in RemoveCarSitAnim,
// RemoveGetInAnims and QuitEnteringCar): blend delta -1000,
// flag bit 2 set.
void KillAssociations(const CPed& ped, uint32 mask) {
    void* assoc = AnimBlendClumpGetFirstAssociation(At<void*>(&ped, 0x20),
                                                    mask);
    while (assoc) {
        At<float>(assoc, 0x34) = -1000.0f;
        At<uint16>(assoc, 0x46) =
            static_cast<uint16>(At<uint16>(assoc, 0x46) | 0x4);
        assoc = AnimBlendGetNextAssociation(assoc, mask);
    }
}

} // namespace

// 0x619650.
void CCarEnterExit::RemoveCarSitAnim(const CPed& ped) {
    KillAssociations(ped, 0x1000);
    AnimManager_BlendAnimation(At<void*>(&ped, 0x20),
                               At<int32>(&ped, 0x630), 3, 1000.0f);
    Ped_StopNonPartialAnims(const_cast<CPed*>(&ped));
}

// 0x6196B0.
void CCarEnterExit::RemoveGetInAnims(const CPed& ped) {
    KillAssociations(ped, 0x10);
}

// 0x6196F8. Virtual GetRideAnimData is called twice on the
// ride-data path in the original (TERAMATI).
void CCarEnterExit::AddInCarAnim(const CVehicle& vehicle, CPed* ped,
                                 bool a) {
    using RideFn = void* (*)(const CVehicle*);
    void* vtable = At<void*>(&vehicle, 0);
    void* rideData = At<RideFn>(vtable, 0x180)(&vehicle);
    void* clump = At<void*>(ped, 0x20);
    if (rideData) {
        void* rideData2 = At<RideFn>(vtable, 0x180)(&vehicle);
        AnimManager_BlendAnimation(clump, At<int32>(rideData2, 0), 0xC2,
                                   1000.0f);
    } else {
        const bool lowVehicle = (At<uint8>(&vehicle, 0x569) & 0x8) != 0;
        int32 anim;
        if (a) {
            if (BaseVehicleType(vehicle) == 5)
                anim = (HandlingFlags(vehicle) & 0x400) != 0 ? 0x3C : 0x51;
            else
                anim = lowVehicle ? 0x3D : 0x3C;
        } else {
            anim = lowVehicle ? 0x41 : 0x40;
        }
        AnimManager_BlendAnimation(clump, 0, anim, 1000.0f);
    }
    Ped_StopNonPartialAnims(ped);
}

// 0x6197F4.
void CCarEnterExit::SetAnimOffsetForEnterOrExitVehicle() {
    if (ms_bPedOffsetsCalculated)
        return;
    const int32 houseBlock =
        AnimManager_GetAnimationBlockIndex("int_house");
    const int32 officeBlock =
        AnimManager_GetAnimationBlockIndex("int_office");
    Streaming_RequestModel(officeBlock + 0x63E7, 8);
    Streaming_RequestModel(houseBlock + 0x63E7, 8);
    Streaming_LoadAllRequestedModels(false);
    AnimManager_AddAnimBlockRef(officeBlock);
    AnimManager_AddAnimBlockRef(houseBlock);

    // First sequence of the association's hierarchy; keyframe
    // translation at +0x14, stride 0x20 when sequence flag bit 1
    // is set, else 0x14 (TERAMATI).
    const auto sequenceOf = [](int32 group, int32 anim, void*& sequence) {
        void* assoc = AnimManager_GetAnimAssociation(group, anim);
        void* hierarchy = At<void*>(assoc, 0x18);
        sequence = At<void*>(hierarchy, 0x8);
        AnimManager_UncompressAnimation(hierarchy);
    };
    const auto keyframeTranslation = [](void* sequence,
                                        int32 index) -> CVector {
        const uint16 bits = At<uint16>(sequence, 0x4);
        const char* frames = At<const char*>(sequence, 0x8);
        const std::size_t stride = (bits & 0x2) ? 0x20 : 0x14;
        return At<CVector>(frames + index * stride, 0x14);
    };

    void* sequence;
    sequenceOf(0, 0x70, sequence);
    if (At<int16>(sequence, 0x6) >= 1)
        ms_vecPedGetUpAnimOffset = keyframeTranslation(sequence, 0);

    ms_vecPedQuickDraggedOutCarAnimOffset =
        CVector(-1.8417969942092896f, -0.3261719048023224f,
                -0.012695309706032276f);

    const auto offsetFromLast = [&](int32 group, int32 anim,
                                    CVector& out) {
        void* seq;
        sequenceOf(group, anim, seq);
        const int32 last = At<int16>(seq, 0x6) - 1;
        if (last < 0)
            return;
        const CVector lastPos = keyframeTranslation(seq, last);
        const CVector firstPos = keyframeTranslation(seq, 0);
        out = CVector(lastPos.x - firstPos.x, lastPos.y - firstPos.y,
                      lastPos.z - firstPos.z);
    };
    offsetFromLast(0x54, 0x151, ms_vecPedBedLAnimOffset);
    offsetFromLast(0x54, 0x154, ms_vecPedBedRAnimOffset);
    offsetFromLast(0x55, 0x148, ms_vecPedDeskAnimOffset);
    offsetFromLast(0x54, 0x157, ms_vecPedChairAnimOffset);

    AnimManager_RemoveAnimBlockRef(houseBlock);
    AnimManager_RemoveAnimBlockRef(officeBlock);
    ms_bPedOffsetsCalculated = true;
}

// 0x61AEC0.
void CCarEnterExit::QuitEnteringCar(CPed* ped, CVehicle* vehicle,
                                    int32 door, bool a) {
    KillAssociations(*ped, 0x10);
    Ped_RestartNonPartialAnims(ped);
    if (!AnimBlendClumpGetAssociation(At<void*>(ped, 0x20), 3)) {
        AnimManager_BlendAnimation(At<void*>(ped, 0x20),
                                   At<int32>(ped, 0x630), 3, 1000.0f);
    }
    if (a) {
        At<uint64>(vehicle, 0x568) &= ~uint64{0x80000};
    }
    uint8& numGettingIn = At<uint8>(vehicle, 0x5E9);
    if (numGettingIn != 0)
        numGettingIn = static_cast<uint8>(numGettingIn - 1);

    if (IsAlternate(*vehicle)) {
        if (door == 9 || door == 11)
            Vehicle_ClearGettingInFlags(vehicle, 10);
        else if (door == 8 || door == 10)
            Vehicle_ClearGettingInFlags(vehicle, 5);
        // Quirk TERAMATI: low byte of the first car-node
        // pointer has bit 3 cleared on every alternate path.
        At<uint8>(vehicle, 0x800) =
            static_cast<uint8>(At<uint8>(vehicle, 0x800) & 0xF7);
    } else {
        switch (door) {
        case 8: Vehicle_ClearGettingInFlags(vehicle, 4); break;
        case 9: Vehicle_ClearGettingInFlags(vehicle, 8); break;
        case 10:
            Vehicle_ClearGettingInFlags(
                vehicle, At<uint8>(vehicle, 0x5EC) == 0 ? 3 : 1);
            break;
        case 11:
            Vehicle_ClearGettingInFlags(
                vehicle, At<uint8>(vehicle, 0x5EC) == 0 ? 3 : 2);
            break;
        default: break;
        }
    }
    At<uint64>(ped, 0x28) |= 0x1;
}

// 0x61B044. Always returns true (TERAMATI). Stack task object
// sizes are BELUM TERBUKTI; the buffers cover every byte the
// original touches (+0x30 driver / +0x38 passenger).
bool CCarEnterExit::SetPedInCarDirect(CPed* ped, CVehicle* vehicle,
                                      int32 door, bool asDriver) {
    if (asDriver) {
        alignas(8) char task[0x60];
        TaskSetPedInAsDriver_ctor(task, vehicle, nullptr);
        At<uint8>(task, 0x30) = 1;
        TaskSetPedInAsDriver_ProcessPed(task, ped);
        void* wander = Task_operator_new(0x38);
        TaskComplexCarDriveWander_ctor(
            wander, vehicle, At<int8>(vehicle, 0x4E9),
            static_cast<float>(At<uint8>(vehicle, 0x500)));
        At<uint8>(wander, 0x2C) = 1;
        void* intelligence = At<void*>(ped, 0x538);
        TaskManager_SetTask(static_cast<char*>(intelligence) + 0x8, wander,
                            3, false);
        TaskSetPedInAsDriver_dtor(task);
        return true;
    }

    const int32 passengerIndex =
        ComputePassengerIndexFromCarDoor(*vehicle, door);
    alignas(8) char task[0x60];
    TaskSetPedInAsPassenger_ctor(task, vehicle, passengerIndex, nullptr);
    At<uint8>(task, 0x38) = 1;
    TaskSetPedInAsPassenger_ProcessPed(task, ped);

    if (BaseVehicleType(*vehicle) == 9) {
        void* drive = Task_operator_new(0x38);
        TaskComplexCarDrive_ctor(drive, vehicle);
        At<uint8>(drive, 0x2C) = 0;
        void* intelligence = At<void*>(ped, 0x538);
        TaskManager_SetTask(static_cast<char*>(intelligence) + 0x8, drive,
                            3, false);
    }

    const auto acquaint = [](CPed* self, const CPed* other) {
        Acquaintance_SetAsAcquaintance(
            static_cast<char*>(static_cast<void*>(self)) + 0x63C, 0,
            PedType_GetPedFlag(At<int32>(other, 0x720)));
    };
    if (CPed* driver = Driver(*vehicle)) {
        if (At<uint8>(ped, 0x548) != 2)
            acquaint(ped, driver);
        driver = Driver(*vehicle);
        if (driver && At<uint8>(driver, 0x548) != 2)
            acquaint(driver, ped);
    }
    for (int32 i = 0; i < passengerIndex; i++) {
        CPed* other = Passenger(*vehicle, i);
        if (!other)
            continue;
        if (At<uint8>(ped, 0x548) != 2)
            acquaint(ped, other);
        if (At<uint8>(other, 0x548) != 2)
            acquaint(other, ped);
    }
    TaskSetPedInAsPassenger_dtor(task);
    return true;
}
