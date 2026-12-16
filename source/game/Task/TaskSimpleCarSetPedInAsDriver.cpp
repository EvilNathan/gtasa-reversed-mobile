#include "TaskSimpleCarSetPedInAsDriver.h"

#include <cstddef>

#include "TaskSimpleCarSetPedOut.h"

// See header. All offsets/addresses TERAMATI from the
// arm64 disassembly unless marked otherwise. Raw fields
// reached: ped +0x8 placement position / +0x18 matrix
// (position at matrix+0x30, INFERENSI), +0x28 flag qword
// (bit 0 cleared, name BELUM TERBUKTI), +0x538
// intelligence pointer (task manager at +8, INFERENSI),
// +0x540 pointer (byte +0xA9 set for a player, name
// BELUM TERBUKTI), +0x548 byte (2 tested, name
// BELUM TERBUKTI), +0x584 flag qword (bit 8 set = byte
// +0x585 bit 0, INFERENSI in-vehicle; bit 13 = byte
// +0x585 bit 5), +0x6C4/+0x6C8 heading floats
// (INFERENSI current/desired), +0x708 vehicle pointer.
// Vehicle: +0x8/+0x18 position/matrix like ped, +0x32
// uint16 (0x1AF tested, INFERENSI model index), +0x5A
// byte (low 3 bits kept), +0x568 flag qword (bit 4,
// bit 17, bit 41; names BELUM TERBUKTI), +0x569 byte
// (bit 1), +0x59C int16 (-1 -> 15000, name
// BELUM TERBUKTI), +0x5A0 driver pointer, +0x5E9
// getting-in counter byte (INFERENSI), +0x738 int32
// (6 tested, name BELUM TERBUKTI). Ped virtual slot 24
// (byte offset 0xC0, no args, name BELUM TERBUKTI).
// Group: +0x10 membership (INFERENSI), +0x60 group
// intelligence (INFERENSI), +0x68 pointer (must be null,
// name BELUM TERBUKTI).

namespace {

struct Vec {
    float x, y, z;
};

extern "C" {
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
void* ExtFindActiveTaskByType(const void* manager, int32 type)
    asm("_ZNK12CTaskManager20FindActiveTaskByTypeEi");
int32 ExtComputeTargetDoorToExit(const void* vehicle,
                                 const void* ped)
    asm("_ZN13CCarEnterExit23ComputeTargetDoorToExitERK8CVehicle"
        "RK4CPed");
void* ExtGetPedsGroup(const void* ped)
    asm("_ZN10CPedGroups12GetPedsGroupEPK4CPed");
bool ExtIsLeader(const void* membership, const void* ped)
    asm("_ZNK19CPedGroupMembership8IsLeaderEPK4CPed");
void* ExtEventNew(std::size_t size) asm("_ZN6CEventnwEm");
void* ExtEditableResponseCtor(void* mem)
    asm("_ZN22CEventEditableResponseC2Ev");
void* ExtGroupEventCtor(void* mem, void* ped, void* event)
    asm("_ZN16CEventGroupEventC1EP4CPedP6CEvent");
void ExtGroupIntelligenceAddEvent(void* intelligence, void* event)
    asm("_ZN21CPedGroupIntelligence8AddEventER6CEvent");
void ExtGroupEventDtor(void* mem)
    asm("_ZN16CEventGroupEventD1Ev");
void ExtSetDriver(void* vehicle, void* ped)
    asm("_ZN8CVehicle9SetDriverEP4CPed");
bool ExtIsPlayer(const void* ped) asm("_ZNK4CPed8IsPlayerEv");
void ExtClearAdrenaline(void* ped)
    asm("_ZN10CPlayerPed15ClearAdrenalineEv");
void* ExtFindPlayerPed(int32 index) asm("_Z13FindPlayerPedi");
void ExtReportCrime(int32 type, void* entity, void* ped)
    asm("_ZN6CCrime11ReportCrimeE10eCrimeTypeP7CEntityP4CPed");
void ExtUpdateStatEnteringVehicle(void* ped)
    asm("_ZN4CPed25UpdateStatEnteringVehicleEv");
void ExtSetMoveState(void* ped, int32 state)
    asm("_ZN4CPed12SetMoveStateE10eMoveState");
void ExtSetPedState(void* ped, int32 state)
    asm("_ZN4CPed11SetPedStateE9ePedState");
void ExtClearGettingInFlags(void* vehicle, uint8 flags)
    asm("_ZN8CVehicle19ClearGettingInFlagsEh");
void ExtRemoveGetInAnims(const void* ped)
    asm("_ZN13CCarEnterExit16RemoveGetInAnimsERK4CPed");
void ExtAddInCarAnim(const void* vehicle, void* ped, bool unk)
    asm("_ZN13CCarEnterExit12AddInCarAnimERK8CVehicleP4CPedb");
void ExtRemoveWeaponWhenEnteringVehicle(void* ped, int32 unk)
    asm("_ZN4CPed31RemoveWeaponWhenEnteringVehicleEi");
void* ExtCarDriveCtor(void* mem, void* vehicle, void* utility,
                      bool unk)
    asm("_ZN19CTaskSimpleCarDriveC1EP8CVehicleP28"
        "CTaskUtilityLineUpPedWithCarb");
void ExtSetTask(void* manager, void* task, int32 slot, bool unk)
    asm("_ZN12CTaskManager7SetTaskEP5CTaskib");
bool ExtIsLawEnforcementVehicle(const void* vehicle)
    asm("_ZNK8CVehicle23IsLawEnforcementVehicleEv");
void* ExtCopCarBeingStolenCtor(void* mem, void* ped,
                               void* vehicle)
    asm("_ZN23CEventCopCarBeingStolenC1EP4CPedP8CVehicle");
void* ExtGetEventGlobalGroup() asm("_Z19GetEventGlobalGroupv");
void ExtEventGroupAdd(void* group, void* event, bool unk)
    asm("_ZN11CEventGroup3AddER6CEventb");
void ExtCopCarBeingStolenDtor(void* mem)
    asm("_ZN23CEventCopCarBeingStolenD1Ev");
// Inline CEventLeaderEnteredCarAsDriver ctor (TERAMATI):
// CEventEditableResponse base, this vtable, vehicle at
// +0x18 registered. Size 0x20 (allocation TERAMATI).
extern char extLeaderEnteredCarVtable[]
    asm("_ZTV30CEventLeaderEnteredCarAsDriver");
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

using Self = CTaskSimpleCarSetPedInAsDriver;

} // namespace

Self::CTaskSimpleCarSetPedInAsDriver(
    CVehicle* vehicle, CTaskUtilityLineUpPedWithCar* utility)
    : m_bIsFinished(false), m_pAnim(nullptr),
      m_pTargetVehicle(vehicle), m_pUtility(utility),
      m_bWarpingInToCar(false), m_nDoorFlagsToClear(0),
      m_nNumGettingInToClear(0) {
    if (m_pTargetVehicle)
        ExtRegisterReference(
            m_pTargetVehicle,
            reinterpret_cast<void**>(&m_pTargetVehicle));
}

Self::~CTaskSimpleCarSetPedInAsDriver() {
    if (m_pTargetVehicle)
        ExtCleanUpOldReference(
            m_pTargetVehicle,
            reinterpret_cast<void**>(&m_pTargetVehicle));
}

CTask* Self::Clone() const {
    // Only 0x30..0x32 survive the clone (TERAMATI);
    // m_bIsFinished/m_pAnim restart zeroed.
    Self* clone = new Self(m_pTargetVehicle, m_pUtility);
    clone->m_bWarpingInToCar = m_bWarpingInToCar;
    clone->m_nDoorFlagsToClear = m_nDoorFlagsToClear;
    clone->m_nNumGettingInToClear = m_nNumGettingInToClear;
    return clone;
}

int32 Self::GetTaskType() const { return 812; }

bool Self::MakeAbortable(CPed*, int32, const CEvent*) {
    return false;
}

bool Self::ProcessPed(CPed* ped) {
    // Take over the ped's vehicle slot; the register call
    // is unchecked even for a null vehicle (TERAMATI).
    void** pedVehicle = &At<void*>(ped, 0x708);
    if (*pedVehicle)
        ExtCleanUpOldReference(*pedVehicle, pedVehicle);
    *pedVehicle = m_pTargetVehicle;
    ExtRegisterReference(m_pTargetVehicle, pedVehicle);

    // Warp out a different current driver, unless one of
    // these task types is active on them (TERAMATI order
    // and short-circuit; type names BELUM TERBUKTI).
    void* driver = At<void*>(m_pTargetVehicle, 0x5A0);
    if (driver != ped && driver) {
        void* manager =
            static_cast<uint8*>(At<void*>(driver, 0x538)) + 8;
        if (!ExtFindActiveTaskByType(manager, 704) &&
            !ExtFindActiveTaskByType(manager, 824) &&
            !ExtFindActiveTaskByType(manager, 705) &&
            !ExtFindActiveTaskByType(manager, 826)) {
            const int32 door = ExtComputeTargetDoorToExit(
                m_pTargetVehicle, driver);
            CTaskSimpleCarSetPedOut out(m_pTargetVehicle, door,
                                        true);
            out.SetIsWarpingPedOutOfCar();
            out.ProcessPed(static_cast<CPed*>(driver));
        }
    }

    At<float>(ped, 0x6C8) = At<float>(ped, 0x6C4);
    if (m_bWarpingInToCar)
        PosOf(ped) = PosOf(m_pTargetVehicle);

    // Leader entering as driver: notify the ped group.
    if (void* group = ExtGetPedsGroup(ped)) {
        if (ExtIsLeader(static_cast<uint8*>(group) + 0x10, ped) &&
            !At<void*>(group, 0x68)) {
            void* event = ExtEventNew(0x20);
            ExtEditableResponseCtor(event);
            At<void*>(event, 0) = extLeaderEnteredCarVtable + 0x10;
            At<void*>(event, 0x18) = m_pTargetVehicle;
            if (m_pTargetVehicle)
                ExtRegisterReference(m_pTargetVehicle,
                                     &At<void*>(event, 0x18));
            alignas(8) char groupEvent[0x20];
            ExtGroupEventCtor(groupEvent, ped, event);
            ExtGroupIntelligenceAddEvent(
                static_cast<uint8*>(group) + 0x60, groupEvent);
            ExtGroupEventDtor(groupEvent);
        }
    }

    ExtSetDriver(m_pTargetVehicle, ped);
    At<uint64>(ped, 0x584) |= 0x100;
    if (ExtIsPlayer(ped)) {
        At<uint8>(At<void*>(ped, 0x540), 0xA9) = 1;
        ExtClearAdrenaline(ped);
    }
    if (ExtIsPlayer(ped) &&
        !(At<uint64>(m_pTargetVehicle, 0x568) &
          uint64(0x20000))) {
        At<uint64>(m_pTargetVehicle, 0x568) |= 0x20000;
        ExtReportCrime(6, m_pTargetVehicle, ExtFindPlayerPed(-1));
    }
    ExtUpdateStatEnteringVehicle(ped);
    ExtSetMoveState(ped, 0);
    // Ped vtable slot 24, no args (name BELUM TERBUKTI).
    reinterpret_cast<void (*)(void*)>(
        At<void* const*>(ped, 0)[24])(ped);
    At<uint64>(ped, 0x28) &= ~uint64(1);
    if (At<int16>(m_pTargetVehicle, 0x59C) == -1)
        At<int16>(m_pTargetVehicle, 0x59C) = 15000;
    // Bit 4 ends up the inverse of bit 41 (TERAMATI).
    uint64& vehicleFlags = At<uint64>(m_pTargetVehicle, 0x568);
    if (vehicleFlags & uint64(0x20000000000))
        vehicleFlags &= ~uint64(0x10);
    else
        vehicleFlags |= 0x10;
    ExtSetPedState(ped, 50);

    uint8& vehicleByte = At<uint8>(m_pTargetVehicle, 0x5A);
    if (ExtIsPlayer(ped)) {
        vehicleByte &= 7;
    } else if (!((vehicleByte & 0xF8) == 0x10 &&
                 At<uint8>(ped, 0x548) != 2)) {
        // Skipped entirely in the excluded case above:
        // the byte keeps its old value (quirk, TERAMATI).
        vehicleByte = static_cast<uint8>(
            (vehicleByte & 7) |
            (At<int32>(m_pTargetVehicle, 0x738) == 6 ? 0x38
                                                     : 0x18));
    }
    if (m_nDoorFlagsToClear)
        ExtClearGettingInFlags(m_pTargetVehicle,
                               m_nDoorFlagsToClear);
    if (m_nNumGettingInToClear)
        At<uint8>(m_pTargetVehicle, 0x5E9) =
            static_cast<uint8>(At<uint8>(m_pTargetVehicle, 0x5E9) -
                               m_nNumGettingInToClear);
    ExtRemoveGetInAnims(ped);
    ExtAddInCarAnim(m_pTargetVehicle, ped, true);
    ExtRemoveWeaponWhenEnteringVehicle(ped, 0);

    // Bit 13 set unless byte +0x569 bit 1 is set on a
    // vehicle whose uint16 +0x32 is not 0x1AF (TERAMATI).
    if ((At<uint8>(m_pTargetVehicle, 0x569) & 2) &&
        At<uint16>(m_pTargetVehicle, 0x32) != 0x1AF)
        At<uint64>(ped, 0x584) &= ~uint64(0x2000);
    else
        At<uint64>(ped, 0x584) |= 0x2000;

    // Warping read before the allocation (TERAMATI); the
    // utility is nulled for a warping ped.
    const bool warping = m_bWarpingInToCar;
    void* task = ExtCarDriveCtor(
        CTask::operator new(0x78), m_pTargetVehicle,
        warping ? nullptr : m_pUtility, false);
    ExtSetTask(static_cast<uint8*>(At<void*>(ped, 0x538)) + 8,
               task, 4, false);

    // The only null-vehicle check in the function.
    if (ExtIsPlayer(ped) && m_pTargetVehicle &&
        ExtIsLawEnforcementVehicle(m_pTargetVehicle)) {
        alignas(8) char event[0x20];
        ExtCopCarBeingStolenCtor(event, ped, m_pTargetVehicle);
        ExtEventGroupAdd(ExtGetEventGlobalGroup(), event, false);
        ExtCopCarBeingStolenDtor(event);
    }
    return true;
}
