#include "TaskSimpleCarSetPedInAsPassenger.h"

#include <cstddef>

#include "TaskSimpleCarDrive.h"
#include "TaskSimpleCarSetPedOut.h"

// See header. All offsets/addresses TERAMATI from the
// arm64 disassembly unless marked otherwise. Raw fields
// reached: ped +0x8 placement position (INFERENSI; used
// when the matrix pointer at +0x18 is null, position then
// at matrix+0x30), +0x28 flag qword (bit 0 cleared, name
// BELUM TERBUKTI), +0x538 intelligence pointer (task
// manager at +8, INFERENSI), +0x540 pointer (byte +0xA9
// set for a player, name BELUM TERBUKTI), +0x584 flag
// qword (bit 8 set, INFERENSI in-vehicle; bit 13 mirrors
// the inverse of vehicle flag bit 9), +0x585 flag byte
// (bit 0 tested, INFERENSI in-vehicle), +0x6C4/+0x6C8
// heading floats (INFERENSI current/desired, 0x6C4 copied
// to 0x6C8), +0x708 vehicle pointer. Vehicle: +0x8/+0x18
// position/matrix like ped, +0x568 flag qword (bit 9 =
// seat-eviction gate / ped bit 13 inverse, bit 17 =
// crime already reported; names BELUM TERBUKTI), +0x59C
// int16 (-1 -> 15000, name BELUM TERBUKTI), +0x5A8
// passenger array (index * 8), +0x5E9 getting-in counter
// byte (INFERENSI). Occupant ped +0x538 intelligence as
// above. Ped virtual slot 24 (INFERENSI SetMoveAnim, cf.
// TaskSimpleAchieveHeading.cpp); parent task slot 5 is
// GetTaskType (TaskAttack.h vtable order).

namespace {

struct Vec {
    float x, y, z;
};

extern "C" {
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
bool ExtIsPlayer(const void* ped) asm("_ZNK4CPed8IsPlayerEv");
void ExtClearAdrenaline(void* ped)
    asm("_ZN10CPlayerPed15ClearAdrenalineEv");
void* ExtFindPlayerPed(int32 index) asm("_Z13FindPlayerPedi");
void ExtReportCrime(int32 type, void* entity, void* ped)
    asm("_ZN6CCrime11ReportCrimeE10eCrimeTypeP7CEntityP4CPed");
int32 ExtComputePassengerIndex(const void* vehicle, int32 door)
    asm("_ZN13CCarEnterExit32ComputePassengerIndexFromCarDoor"
        "ERK8CVehiclei");
void* ExtFindActiveTaskByType(const void* manager, int32 type)
    asm("_ZNK12CTaskManager20FindActiveTaskByTypeEi");
int32 ExtComputeTargetDoorToExit(const void* vehicle,
                                 const void* ped)
    asm("_ZN13CCarEnterExit23ComputeTargetDoorToExitERK8CVehicle"
        "RK4CPed");
void ExtAddPassengerAt(void* vehicle, void* ped, uint8 index)
    asm("_ZN8CVehicle12AddPassengerEP4CPedh");
void ExtAddPassenger(void* vehicle, void* ped)
    asm("_ZN8CVehicle12AddPassengerEP4CPed");
void ExtUpdateStatEnteringVehicle(void* ped)
    asm("_ZN4CPed25UpdateStatEnteringVehicleEv");
void ExtSetMoveState(void* ped, int32 state)
    asm("_ZN4CPed12SetMoveStateE10eMoveState");
void ExtSetPedState(void* ped, int32 state)
    asm("_ZN4CPed11SetPedStateE9ePedState");
void ExtClearGettingInFlags(void* vehicle, uint8 flags)
    asm("_ZN8CVehicle19ClearGettingInFlagsEh");
void ExtRemoveWeaponWhenEnteringVehicle(void* ped, int32 unk)
    asm("_ZN4CPed31RemoveWeaponWhenEnteringVehicleEi");
void ExtRemoveGetInAnims(const void* ped)
    asm("_ZN13CCarEnterExit16RemoveGetInAnimsERK4CPed");
void ExtAddInCarAnim(const void* vehicle, void* ped, bool unk)
    asm("_ZN13CCarEnterExit12AddInCarAnimERK8CVehicleP4CPedb");
void ExtUtilityProcessPed(void* utility, void* ped,
                          void* vehicle, void* anim)
    asm("_ZN28CTaskUtilityLineUpPedWithCar10ProcessPedEP4CPed"
        "P8CVehicleP21CAnimBlendAssociation");
void ExtSetTask(void* manager, void* task, int32 slot, bool unk)
    asm("_ZN12CTaskManager7SetTaskEP5CTaskib");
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

using Self = CTaskSimpleCarSetPedInAsPassenger;

} // namespace

Self::CTaskSimpleCarSetPedInAsPassenger(
    CVehicle* vehicle, int32 door,
    CTaskUtilityLineUpPedWithCar* utility)
    : m_bIsFinished(false), m_pAnim(nullptr),
      m_pTargetVehicle(vehicle), m_iTargetDoor(door),
      m_pUtility(utility), m_bWarpingInToCar(false),
      m_nDoorFlagsToClear(0), m_nNumGettingInToClear(0) {
    if (m_pTargetVehicle)
        ExtRegisterReference(
            m_pTargetVehicle,
            reinterpret_cast<void**>(&m_pTargetVehicle));
}

Self::~CTaskSimpleCarSetPedInAsPassenger() {
    if (m_pTargetVehicle)
        ExtCleanUpOldReference(
            m_pTargetVehicle,
            reinterpret_cast<void**>(&m_pTargetVehicle));
}

CTask* Self::Clone() const {
    // Fields are read before the inline ctor runs
    // (TERAMATI load order); m_bIsFinished/m_pAnim are
    // not copied.
    CVehicle* vehicle = m_pTargetVehicle;
    const int32 door = m_iTargetDoor;
    CTaskUtilityLineUpPedWithCar* utility = m_pUtility;
    Self* clone = new Self(vehicle, door, utility);
    clone->m_bWarpingInToCar = m_bWarpingInToCar;
    clone->m_nDoorFlagsToClear = m_nDoorFlagsToClear;
    clone->m_nNumGettingInToClear = m_nNumGettingInToClear;
    return clone;
}

int32 Self::GetTaskType() const { return 811; }

bool Self::MakeAbortable(CPed*, int32, const CEvent*) {
    return false;
}

bool Self::ProcessPed(CPed* ped) {
    if ((At<uint8>(ped, 0x585) & 1) && m_pParent)
        m_pParent->GetTaskType(); // result discarded (quirk)
    if (void* oldVehicle = At<void*>(ped, 0x708))
        ExtCleanUpOldReference(oldVehicle,
                               &At<void*>(ped, 0x708));
    At<void*>(ped, 0x708) = m_pTargetVehicle;
    // Unconditional, even for a null vehicle (TERAMATI).
    ExtRegisterReference(m_pTargetVehicle,
                         &At<void*>(ped, 0x708));
    At<uint64>(ped, 0x584) |= 0x100;
    At<uint32>(ped, 0x6C8) = At<uint32>(ped, 0x6C4);
    if (ExtIsPlayer(ped)) {
        At<uint8>(At<void*>(ped, 0x540), 0xA9) = 1;
        ExtClearAdrenaline(ped);
    }
    if (ExtIsPlayer(ped) &&
        !(At<uint64>(m_pTargetVehicle, 0x568) & 0x20000)) {
        At<uint64>(m_pTargetVehicle, 0x568) |= 0x20000;
        void* playerPed = ExtFindPlayerPed(-1);
        ExtReportCrime(6, m_pTargetVehicle, playerPed);
    }

    int32 passengerIndex = -1;
    if (!(At<uint8>(m_pTargetVehicle, 0x569) & 2)) {
        passengerIndex =
            ExtComputePassengerIndex(m_pTargetVehicle,
                                     m_iTargetDoor);
        if (passengerIndex != -1) {
            // Occupant slot reloaded at every check, as in
            // the original (TERAMATI).
            auto occupant = [&]() {
                return At<void*>(
                    m_pTargetVehicle,
                    0x5A8 + static_cast<std::size_t>(
                                passengerIndex) *
                                8);
            };
            void* occ = occupant();
            if (occ && occ != ped) {
                bool busy = false;
                static const int32 kBusyTypes[4] = {704, 824,
                                                    705, 826};
                for (int32 type : kBusyTypes) {
                    void* intelligence =
                        At<void*>(occupant(), 0x538);
                    if (ExtFindActiveTaskByType(
                            static_cast<uint8*>(intelligence) + 8,
                            type)) {
                        busy = true;
                        break;
                    }
                }
                if (!busy) {
                    const int32 door = ExtComputeTargetDoorToExit(
                        m_pTargetVehicle, occupant());
                    CTaskSimpleCarSetPedOut setPedOut(
                        m_pTargetVehicle, door, true);
                    setPedOut.SetIsWarpingPedOutOfCar();
                    setPedOut.ProcessPed(
                        static_cast<CPed*>(occupant()));
                }
            }
        }
    }
    if (m_bWarpingInToCar)
        PosOf(ped) = PosOf(m_pTargetVehicle);
    if (passengerIndex != -1)
        ExtAddPassengerAt(m_pTargetVehicle, ped,
                          static_cast<uint8>(passengerIndex));
    else
        ExtAddPassenger(m_pTargetVehicle, ped);
    ExtUpdateStatEnteringVehicle(ped);
    ExtSetMoveState(ped, 0);
    // Ped vtable slot 24 (INFERENSI SetMoveAnim).
    reinterpret_cast<void (*)(void*)>(
        At<void* const*>(ped, 0)[24])(ped);
    At<uint64>(ped, 0x28) &= ~uint64(1);
    if (At<int16>(m_pTargetVehicle, 0x59C) == -1)
        At<int16>(m_pTargetVehicle, 0x59C) = 15000;
    ExtSetPedState(ped, 50);
    if (m_nDoorFlagsToClear)
        ExtClearGettingInFlags(m_pTargetVehicle,
                               m_nDoorFlagsToClear);
    if (m_nNumGettingInToClear)
        At<uint8>(m_pTargetVehicle, 0x5E9) -=
            m_nNumGettingInToClear;
    ExtRemoveWeaponWhenEnteringVehicle(ped, 0);
    if (At<uint64>(m_pTargetVehicle, 0x568) & 0x200)
        At<uint64>(ped, 0x584) &= ~uint64(0x2000);
    else
        At<uint64>(ped, 0x584) |= 0x2000;
    ExtRemoveGetInAnims(ped);
    ExtAddInCarAnim(m_pTargetVehicle, ped, false);
    if (!m_bWarpingInToCar)
        ExtUtilityProcessPed(m_pUtility, ped, m_pTargetVehicle,
                             nullptr);
    void* intelligence = At<void*>(ped, 0x538);
    CTask* drive = new CTaskSimpleCarDrive(m_pTargetVehicle,
                                           m_pUtility, false);
    ExtSetTask(static_cast<uint8*>(intelligence) + 8, drive, 4,
               false);
    return true;
}
