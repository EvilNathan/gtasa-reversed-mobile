#include "TaskSimpleCarSetPedOut.h"

#include <cmath>
#include <cstddef>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Raw fields reached:
// ped +0x8 placement position (INFERENSI; used when the
// matrix pointer at +0x18 is null, position then at
// matrix+0x30), +0x14 placement heading (INFERENSI), +0x28
// flag qword (bit 0 set, name BELUM TERBUKTI), +0x64 flag
// int32 (bit 27 set), +0x68 velocity (INFERENSI), +0x538
// intelligence pointer (task manager at +8, INFERENSI),
// +0x548 byte (== 2 picks stand-still, name BELUM
// TERBUKTI), +0x584 flag qword (bit 8 cleared = byte
// +0x585 bit 0, INFERENSI in-vehicle; bit 0 set on the
// boat-probe-failure path), +0x58C flag qword (bit 3 set),
// +0x6C4/+0x6C8 heading floats (INFERENSI current/desired),
// +0x6D8 vehicle reference slot, +0x708 vehicle pointer,
// +0x720 int32 (6 tested, name BELUM TERBUKTI).
// Vehicle: +0x8/+0x18 position/matrix like ped, +0x14
// heading, +0x5A byte (low 3 bits kept, 0x20 set), +0x67
// byte (bit 3 tested), +0x68 velocity, +0x150 pointer
// (sphere hits equal to it are ignored, name BELUM
// TERBUKTI), +0x4A8 handling pointer (byte +0xCD bit 2,
// names INFERENSI), +0x568 flag qword (bit 6 cleared in a
// garage), +0x56B byte (bit 6 = raised-boat probe,
// INFERENSI), +0x5A0 driver pointer, +0x5E9 getting-in
// counter byte (INFERENSI), +0x61A byte (bits 3,4 cleared
// in a garage), +0x684 int32 (5 -> 1), +0x734 int32
// vehicle type (INFERENSI; 5 = boat path, 9 = slow flag
// path), +0x738 int32 (5 tested), +0x800 byte (bit 4 set
// for a slow type-9 vehicle). Matrix vectors at +0x10 and
// +0x20 (INFERENSI up/at). Ped virtual slot 14
// (INFERENSI TestCollision, cf. Objects/Object.h).

namespace {

struct Vec {
    float x, y, z;
};

extern "C" {
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
void ExtUpdateStatLeavingVehicle(void* ped)
    asm("_ZN4CPed24UpdateStatLeavingVehicleEv");
void ExtRemoveCarSitAnim(const void* ped)
    asm("_ZN13CCarEnterExit16RemoveCarSitAnimERK4CPed");
void ExtRestartNonPartialAnims(void* ped)
    asm("_ZN4CPed22RestartNonPartialAnimsEv");
void ExtClearGettingOutFlags(void* vehicle, uint8 flags)
    asm("_ZN8CVehicle20ClearGettingOutFlagsEh");
void ExtRemovePassenger(void* vehicle, void* ped)
    asm("_ZN8CVehicle15RemovePassengerEP4CPed");
void ExtRemoveDriver(void* vehicle, bool keepEngineOn)
    asm("_ZN8CVehicle12RemoveDriverEb");
bool ExtIsLawEnforcementVehicle(const void* vehicle)
    asm("_ZNK8CVehicle23IsLawEnforcementVehicleEv");
void ExtChangeLawEnforcerState(void* vehicle, uint8 state)
    asm("_ZN8CVehicle22ChangeLawEnforcerStateEh");
bool ExtIsPointWithinAnyGarage(Vec& point)
    asm("_ZN8CGarages22IsPointWithinAnyGarageER7CVector");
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
void ExtReplaceWeaponWhenExitingVehicle(void* ped)
    asm("_ZN4CPed31ReplaceWeaponWhenExitingVehicleEv");
void ExtSetPedState(void* ped, int32 state)
    asm("_ZN4CPed11SetPedStateE9ePedState");
void ExtMatrixSetRotateZOnly(void* matrix, float heading)
    asm("_ZN7CMatrix14SetRotateZOnlyEf");
void* ExtTestSphereAgainstWorld(Vec pos, float radius, void* entity,
                                bool a, bool b, bool c, bool d,
                                bool e, bool f)
    asm("_ZN6CWorld22TestSphereAgainstWorldE7CVectorfP7CEntity"
        "bbbbbb");
bool ExtGetIsLineOfSightClear(const Vec& from, const Vec& to,
                              bool a, bool b, bool c, bool d,
                              bool e, bool f, bool g)
    asm("_ZN6CWorld21GetIsLineOfSightClearERK7CVectorS2_bbbbbbb");
void ExtPedPositionOutOfCollision(void* ped, int32 door,
                                  void* vehicle, bool unk)
    asm("_ZN4CPed25PositionPedOutOfCollisionEiP8CVehicleb");
extern void* extPIgnoreEntity asm("_ZN6CWorld13pIgnoreEntityE");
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

// Position reference: matrix+0x30 when a matrix is set,
// else the placement position at +0x8 (TERAMATI).
Vec& PosOf(void* entity) {
    void* matrix = At<void*>(entity, 0x18);
    return At<Vec>(matrix ? matrix : entity, matrix ? 0x30 : 0x8);
}

// Ped vtable slot 14 (INFERENSI TestCollision), arg false.
bool TestCollision(void* ped) {
    using Fn = bool (*)(void*, bool);
    void* const* vtable = At<void* const*>(ped, 0);
    return reinterpret_cast<Fn>(vtable[14])(ped, false);
}

using Self = CTaskSimpleCarSetPedOut;

} // namespace

Self::CTaskSimpleCarSetPedOut(CVehicle* vehicle, int32 door,
                              bool switchOffEngine)
    : m_pTargetVehicle(vehicle), m_iTargetDoor(door),
      m_bSwitchOffEngine(switchOffEngine),
      m_bWarpingOutOfCar(false), m_bFallingOutOfCar(false),
      m_bKnockedOffBike(false), m_nDoorFlagsToClear(0),
      m_nNumGettingInToClear(0) {
    if (m_pTargetVehicle)
        ExtRegisterReference(
            m_pTargetVehicle,
            reinterpret_cast<void**>(&m_pTargetVehicle));
}

Self::~CTaskSimpleCarSetPedOut() {
    if (m_pTargetVehicle)
        ExtCleanUpOldReference(
            m_pTargetVehicle,
            reinterpret_cast<void**>(&m_pTargetVehicle));
}

CTask* Self::Clone() const {
    // Fields are read before the inline ctor runs
    // (TERAMATI load order).
    CVehicle* vehicle = m_pTargetVehicle;
    const int32 door = m_iTargetDoor;
    const bool switchOffEngine = m_bSwitchOffEngine;
    Self* clone = new Self(vehicle, door, switchOffEngine);
    clone->m_bWarpingOutOfCar = m_bWarpingOutOfCar;
    clone->m_bFallingOutOfCar = m_bFallingOutOfCar;
    clone->m_bKnockedOffBike = m_bKnockedOffBike;
    clone->m_nDoorFlagsToClear = m_nDoorFlagsToClear;
    clone->m_nNumGettingInToClear = m_nNumGettingInToClear;
    return clone;
}

int32 Self::GetTaskType() const { return 816; }

bool Self::MakeAbortable(CPed*, int32, const CEvent*) {
    return false;
}

bool Self::ProcessPed(CPed* ped) {
    At<uint64>(ped, 0x28) |= 1;
    At<uint64>(ped, 0x584) &= ~uint64(0x100);
    ExtUpdateStatLeavingVehicle(ped);
    if (!m_bKnockedOffBike)
        PositionPedOutOfCollision(ped, nullptr, m_iTargetDoor);
    ExtRemoveCarSitAnim(ped);
    ExtRestartNonPartialAnims(ped);
    if (!m_bKnockedOffBike && !m_bFallingOutOfCar &&
        At<int32>(m_pTargetVehicle, 0x738) != 5) {
        At<int32>(ped, 0x68) = 0;
        At<uint64>(ped, 0x6C) = 0;
    }
    if (void* pedVehicle = At<void*>(ped, 0x708)) {
        if (m_nDoorFlagsToClear)
            ExtClearGettingOutFlags(m_pTargetVehicle,
                                    m_nDoorFlagsToClear);
        if (m_nNumGettingInToClear)
            At<uint8>(m_pTargetVehicle, 0x5E9) -=
                m_nNumGettingInToClear;
        if (At<void*>(pedVehicle, 0x5A0) != ped) {
            ExtRemovePassenger(pedVehicle, ped);
        } else {
            ExtRemoveDriver(pedVehicle, !m_bSwitchOffEngine);
            void* vehicle = At<void*>(ped, 0x708);
            At<uint8>(vehicle, 0x5A) =
                (At<uint8>(vehicle, 0x5A) & 7) | 0x20;
            if (At<int32>(vehicle, 0x684) == 5)
                At<int32>(vehicle, 0x684) = 1;
            if (At<int32>(ped, 0x720) == 6 &&
                ExtIsLawEnforcementVehicle(vehicle))
                ExtChangeLawEnforcerState(vehicle, 0);
        }
        Vec point = PosOf(ped);
        if (ExtIsPointWithinAnyGarage(point)) {
            void* vehicle = At<void*>(ped, 0x708);
            At<uint8>(vehicle, 0x61A) &= 0xE7;
            At<uint64>(vehicle, 0x568) &= ~uint64(0x40);
        }
    }
    if (!m_bFallingOutOfCar && !m_bKnockedOffBike) {
        void* vehicle = At<void*>(ped, 0x708);
        // !(>=) so a NaN velocity still sets the flag,
        // matching the original fcmp/b.ge (TERAMATI).
        if (vehicle && At<int32>(vehicle, 0x734) == 9 &&
            !(std::fabs(static_cast<double>(
                  At<float>(vehicle, 0x68))) >= 0.1) &&
            !(std::fabs(static_cast<double>(
                  At<float>(vehicle, 0x6C))) >= 0.1))
            At<uint8>(vehicle, 0x800) |= 0x10;
    }
    void* task;
    void* intelligence;
    if (ExtIsPlayer(ped)) {
        intelligence = At<void*>(ped, 0x538);
        task = ExtPlayerOnFootCtor(CTask::operator new(0x48));
    } else {
        intelligence = At<void*>(ped, 0x538);
        if (At<uint8>(ped, 0x548) == 2)
            task = ExtStandStillCtor(CTask::operator new(0x28),
                                     999999, true, false, 8.0f);
        else
            task = ExtGetWanderTaskByPedType(ped);
    }
    ExtSetTask(static_cast<uint8*>(intelligence) + 8, task, 4,
               false);
    ExtReplaceWeaponWhenExitingVehicle(ped);
    At<uint64>(ped, 0x58C) |= 8;
    ExtSetPedState(ped, 1);
    if (m_pTargetVehicle &&
        (At<uint8>(m_pTargetVehicle, 0x67) & 8))
        At<uint32>(ped, 0x64) |= 0x8000000;
    return true;
}

void Self::PositionPedOutOfCollision(CPed* ped, CVehicle* vehicle,
                                     int32 door) {
    if (!vehicle) {
        vehicle = static_cast<CVehicle*>(At<void*>(ped, 0x708));
        if (!vehicle)
            return;
    }
    float heading;
    if (void* matrix = At<void*>(vehicle, 0x18))
        heading = std::atan2(-At<float>(matrix, 0x10),
                             At<float>(matrix, 0x14));
    else
        heading = At<float>(vehicle, 0x14);
    At<float>(ped, 0x6C8) = heading;
    At<float>(ped, 0x6C4) = heading;
    if (void* matrix = At<void*>(ped, 0x18))
        ExtMatrixSetRotateZOnly(matrix, heading);
    else
        At<float>(ped, 0x14) = heading;

    if (At<int32>(vehicle, 0x734) == 5) {
        const void* handling = At<const void*>(vehicle, 0x4A8);
        if (At<uint8>(handling, 0xCD) & 4) {
            // Both matrices dereferenced unchecked
            // (TERAMATI).
            Vec& pos = At<Vec>(At<void*>(ped, 0x18), 0x30);
            const Vec& up = At<Vec>(At<void*>(vehicle, 0x18), 0x20);
            pos.x += up.x * 0.5f;
            pos.y += up.y * 0.5f;
            pos.z += up.z * 0.5f;
        }
        if (!TestCollision(ped))
            goto inheritVelocity;
        if (At<uint8>(vehicle, 0x56B) & 0x40) {
            At<Vec>(At<void*>(ped, 0x18), 0x30).z -= 0.3f;
            if (!TestCollision(ped))
                return;
            At<Vec>(At<void*>(ped, 0x18), 0x30).z += 0.3f;
        } else {
            void* matrix = At<void*>(ped, 0x18);
            Vec& pos = At<Vec>(matrix, 0x30);
            const Vec& up = At<Vec>(matrix, 0x10);
            pos.x -= up.x * 0.3f;
            pos.y -= up.y * 0.3f;
            pos.z -= up.z * 0.3f;
            if (!TestCollision(ped))
                goto inheritVelocity;
            pos.x += up.x * 0.3f;
            pos.y += up.y * 0.3f;
            pos.z += up.z * 0.3f;
        }
        ExtPedPositionOutOfCollision(ped, door, vehicle, true);
        return;
    inheritVelocity:
        At<float>(ped, 0x68) = At<float>(vehicle, 0x68) * 0.9f;
        At<float>(ped, 0x6C) = At<float>(vehicle, 0x6C) * 0.9f;
        At<float>(ped, 0x70) =
            At<float>(vehicle, 0x70) * 0.9f - 0.1f;
        At<uint64>(ped, 0x584) |= 1;
        if (!At<void*>(ped, 0x6D8)) {
            At<void*>(ped, 0x6D8) = vehicle;
            ExtRegisterReference(vehicle,
                                 &At<void*>(ped, 0x6D8));
        }
        return;
    }

    extPIgnoreEntity = vehicle;
    bool blocked = false;
    for (int i = 0; i < 2; ++i) {
        Vec pos = PosOf(ped);
        pos.z += i == 0 ? -0.2f : 0.2f;
        void* hit = ExtTestSphereAgainstWorld(
            pos, 0.4f, vehicle, true, true, false, false, false,
            false);
        if (hit && hit != At<void*>(vehicle, 0x150))
            blocked = true;
    }
    const bool sightClear = ExtGetIsLineOfSightClear(
        PosOf(vehicle), PosOf(ped), true, false, false, true,
        false, false, false);
    if (blocked || !sightClear)
        ExtPedPositionOutOfCollision(ped, door, vehicle, true);
    extPIgnoreEntity = nullptr;
}
