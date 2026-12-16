#include "TaskSimpleCarSetPedSlowDraggedOut.h"

#include <cmath>
#include <cstddef>

// See header. All offsets/addresses TERAMATI from the
// arm64 disassembly unless marked otherwise. Raw fields
// reached: ped +0x8 placement position (INFERENSI; used
// when the matrix pointer at +0x18 is null, position then
// at matrix+0x30), +0x28 flag qword (bit 0 set), +0x68
// velocity (INFERENSI, 12 bytes zeroed), +0x538
// intelligence pointer (task manager at +8, INFERENSI),
// +0x548 byte (== 2 picks stand-still, name BELUM
// TERBUKTI), +0x584 flag qword (bit 8 cleared), +0x58C
// flag qword (bit 3 set), +0x6A4 int32 (= 1, name BELUM
// TERBUKTI), +0x6C4/+0x6C8 heading floats (INFERENSI),
// +0x708 vehicle pointer (INFERENSI), +0x720 int32 (6
// tested, name BELUM TERBUKTI). Vehicle: +0x14 heading
// float, +0x18 matrix pointer, matrix vector at +0x10
// (INFERENSI), +0x4A8 handling pointer (anim-group byte
// at +0xDE, names INFERENSI), +0x5A0 driver pointer,
// +0x5A8 passenger pointers, +0x5EC passenger count byte
// (INFERENSI), +0x684 int32 (INFERENSI m_eDoorLockState,
// 5 -> 1). Ped virtual slot 24 (INFERENSI SetMoveAnim).

namespace {

struct Vec {
    float x, y, z;
};

extern "C" {
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
int32 ExtComputeDoorFlag(const void* vehicle, int32 door,
                         bool checkAlternate)
    asm("_ZN13CCarEnterExit15ComputeDoorFlagERK8CVehicleib");
void ExtRemovePassenger(void* vehicle, void* ped)
    asm("_ZN8CVehicle15RemovePassengerEP4CPed");
void ExtRemoveDriver(void* vehicle, bool arg)
    asm("_ZN8CVehicle12RemoveDriverEb");
bool ExtIsLawEnforcementVehicle(const void* vehicle)
    asm("_ZNK8CVehicle23IsLawEnforcementVehicleEv");
void ExtChangeLawEnforcerState(void* vehicle, uint8 state)
    asm("_ZN8CVehicle22ChangeLawEnforcerStateEh");
bool ExtIsPlayer(const void* ped) asm("_ZNK4CPed8IsPlayerEv");
void* ExtPlayerOnFootCtor(void* mem)
    asm("_ZN23CTaskSimplePlayerOnFootC1Ev");
void* ExtStandStillCtor(void* mem, int32 duration, bool forever,
                        bool tillStopped, float idleBlendDelta)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
void* ExtGetWanderTaskByPedType(const void* ped)
    asm("_ZN18CTaskComplexWander22GetWanderTaskByPedTypeERK4CPed");
void ExtSetTask(void* manager, void* task, int32 slot, bool unk)
    asm("_ZN12CTaskManager7SetTaskEP5CTaskib");
void ExtRestartNonPartialAnims(void* ped)
    asm("_ZN4CPed22RestartNonPartialAnimsEv");
void ExtUpdateStatLeavingVehicle(void* ped)
    asm("_ZN4CPed24UpdateStatLeavingVehicleEv");
void ExtReplaceWeaponWhenExitingVehicle(void* ped)
    asm("_ZN4CPed31ReplaceWeaponWhenExitingVehicleEv");
Vec ExtComputeAnimDoorOffsets(const void* group, int32 index)
    asm("_ZN17CVehicleAnimGroup22ComputeAnimDoorOffsetsEi");
Vec ExtMultiply3x3(const void* matrix, const Vec& vec)
    asm("_Z11Multiply3x3RK7CMatrixRK7CVector");
void ExtFindZCoorForPed(Vec* pos)
    asm("_ZN13CPedPlacement15FindZCoorForPedEP7CVector");
void ExtCalculateNewOrientation(void* ped)
    asm("_ZN4CPed23CalculateNewOrientationEv");
bool ExtIsRoomForPedToLeaveCar(const void* vehicle, int32 door,
                               Vec* offset)
    asm("_ZN13CCarEnterExit22IsRoomForPedToLeaveCarERK8CVehiclei"
        "P7CVector");
void ExtPedPositionOutOfCollision(void* ped, int32 door,
                                  void* vehicle, bool unk)
    asm("_ZN4CPed25PositionPedOutOfCollisionEiP8CVehicleb");
void ExtSetPedState(void* ped, int32 state)
    asm("_ZN4CPed11SetPedStateE9ePedState");
extern Vec extMsVecPedGetUpAnimOffset
    asm("_ZN13CCarEnterExit24ms_vecPedGetUpAnimOffsetE");
extern char vehicleAnimGroups[]
    asm("_ZN21CVehicleAnimGroupData19m_vehicleAnimGroupsE");
} // extern "C"

template <typename T>
T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}

// Position reference: matrix+0x30 when a matrix is set,
// else the placement position at +0x8 (TERAMATI).
Vec& PosOf(void* entity) {
    void* matrix = At<void*>(entity, 0x18);
    return At<Vec>(matrix ? matrix : entity, matrix ? 0x30 : 0x8);
}

using Self = CTaskSimpleCarSetPedSlowDraggedOut;

} // namespace

Self::CTaskSimpleCarSetPedSlowDraggedOut(CVehicle* vehicle,
                                         int32 door)
    : m_pTargetVehicle(vehicle), m_iTargetDoor(door) {
    if (m_pTargetVehicle)
        ExtRegisterReference(
            m_pTargetVehicle,
            reinterpret_cast<void**>(&m_pTargetVehicle));
}

Self::~CTaskSimpleCarSetPedSlowDraggedOut() {
    if (m_pTargetVehicle)
        ExtCleanUpOldReference(
            m_pTargetVehicle,
            reinterpret_cast<void**>(&m_pTargetVehicle));
}

bool Self::ProcessPed(CPed* ped) {
    // Ped's vehicle checked before m_pTargetVehicle
    // (TERAMATI); either null -> true, nothing touched.
    if (!At<void*>(ped, 0x708))
        return true;
    if (!m_pTargetVehicle)
        return true;
    // Result discarded (TERAMATI).
    ExtComputeDoorFlag(m_pTargetVehicle, m_iTargetDoor, true);
    if (At<void*>(m_pTargetVehicle, 0x5A0) == ped) {
        ExtRemoveDriver(m_pTargetVehicle, true);
        if (At<int32>(m_pTargetVehicle, 0x684) == 5)
            At<int32>(m_pTargetVehicle, 0x684) = 1;
        if (At<int32>(ped, 0x720) == 6 &&
            ExtIsLawEnforcementVehicle(m_pTargetVehicle))
            ExtChangeLawEnforcerState(m_pTargetVehicle, 0);
    } else if (At<uint8>(m_pTargetVehicle, 0x5EC)) {
        // Full scan, no break; count re-read each
        // iteration (TERAMATI).
        for (int32 i = 0;; ++i) {
            if (At<void*>(m_pTargetVehicle,
                          0x5A8 + static_cast<std::size_t>(i) * 8) ==
                ped)
                ExtRemovePassenger(m_pTargetVehicle, ped);
            if (i + 1 >= At<uint8>(m_pTargetVehicle, 0x5EC))
                break;
        }
    }

    At<uint64>(ped, 0x584) &= ~uint64(0x100);
    void* intelligence = At<void*>(ped, 0x538);
    void* task;
    if (ExtIsPlayer(ped)) {
        task = ExtPlayerOnFootCtor(CTask::operator new(0x48));
    } else if (At<uint8>(ped, 0x548) == 2) {
        task = ExtStandStillCtor(CTask::operator new(0x28), 999999,
                                 true, false, 8.0f);
    } else {
        task = ExtGetWanderTaskByPedType(ped);
    }
    ExtSetTask(static_cast<uint8*>(intelligence) + 8, task, 4,
               false);
    ExtRestartNonPartialAnims(ped);
    At<uint64>(ped, 0x28) |= 1;
    ExtUpdateStatLeavingVehicle(ped);
    ExtReplaceWeaponWhenExitingVehicle(ped);

    void* handling = At<void*>(m_pTargetVehicle, 0x4A8);
    const void* group =
        vehicleAnimGroups + At<uint8>(handling, 0xDE) * 0x94;
    Vec offset = ExtComputeAnimDoorOffsets(
        group, (m_iTargetDoor & ~1) == 8 ? 6 : 5);
    offset.x -= extMsVecPedGetUpAnimOffset.x;
    offset.y -= extMsVecPedGetUpAnimOffset.y;
    offset.z = 0.0f; // returned z discarded (TERAMATI)
    // Ped matrix pointer passed unchecked (TERAMATI).
    const Vec rotated =
        ExtMultiply3x3(At<void*>(ped, 0x18), offset);
    Vec pos = PosOf(ped);
    pos.x += rotated.x;
    pos.y += rotated.y;
    pos.z += rotated.z;
    ExtFindZCoorForPed(&pos);
    At<uint64>(ped, 0x68) = 0;
    At<uint32>(ped, 0x70) = 0;
    PosOf(ped) = pos;

    float heading;
    if (void* matrix = At<void*>(m_pTargetVehicle, 0x18))
        heading = std::atan2(-At<float>(matrix, 0x10),
                             At<float>(matrix, 0x14));
    else
        heading = At<float>(m_pTargetVehicle, 0x14);
    At<float>(ped, 0x6C8) = heading;
    At<float>(ped, 0x6C4) = heading;
    ExtCalculateNewOrientation(ped);
    if (!ExtIsRoomForPedToLeaveCar(m_pTargetVehicle, m_iTargetDoor,
                                   &offset))
        ExtPedPositionOutOfCollision(ped, m_iTargetDoor,
                                     m_pTargetVehicle, true);

    At<uint64>(ped, 0x58C) |= 8;
    ExtSetPedState(ped, 1);
    At<int32>(ped, 0x6A4) = 1; // after SetPedState (TERAMATI)
    // Ped vtable slot 24 (INFERENSI SetMoveAnim), no args.
    using Fn = void (*)(void*);
    void* const* vtable = At<void* const*>(ped, 0);
    reinterpret_cast<Fn>(vtable[24])(ped);
    return true;
}
