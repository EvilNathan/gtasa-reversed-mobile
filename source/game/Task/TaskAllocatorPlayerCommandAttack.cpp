#include "TaskAllocatorPlayerCommandAttack.h"

#include <cstddef>

#include "../Core/Timer.h" // CTimer::m_snTimeInMilliseconds
#include "../Peds/PedGroupIntelligence.h" // intel layout + SetTask
#include "Formation.h"                    // CPedList/CFormation
#include "TaskAllocatorKillOnFoot.h"
#include "TaskComplexKillPedOnFoot.h"
#include "TaskComplexLeaveCar.h"
#include "TaskComplexSequence.h"
#include "TaskSimpleStandStill.h"

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Ped fields by raw
// offset: flags byte +0x585 bit 0 (bInVehicle, INFERENSI name
// from the CPedFlags bit order), m_pMyVehicle +0x708
// (INFERENSI name). Group membership sits at group+0x10
// (group = intel+0x00).
//
// Externals reached by asm label with the original mangled
// names (TERAMATI from PLT/GOT relocations) where no canonical
// header is included; the rest go through their headers.

extern "C" {
void* ExtFindPlayerPed(int32 player) asm("_Z13FindPlayerPedi");
void* ExtGetLeader(const void* membership)
    asm("_ZNK19CPedGroupMembership9GetLeaderEv");
bool ExtPedIsPlayer(const void* ped) asm("_ZNK4CPed8IsPlayerEv");
} // extern "C"

namespace {

template <typename T>
const T& At(const void* base, std::size_t off) {
    return *reinterpret_cast<const T*>(
        static_cast<const uint8*>(base) + off);
}

using Self = CTaskAllocatorPlayerCommandAttack;

// (Re)arm the 3000 ms timer; m_bIsStopped is left as-is
// (quirk TERAMATI — ProcessGroup's stopped branch in the
// base clears it earlier).
void ArmTimer(Self* self) {
    self->m_NextUpdateTimer.m_iStartTime =
        static_cast<int32>(CTimer::m_snTimeInMilliseconds);
    self->m_NextUpdateTimer.m_iDuration = 3000;
    self->m_NextUpdateTimer.m_bIsActive = 1;
}

} // namespace

// 0x669744 (C1/C2). FindPlayerPed(-1) is evaluated before the
// base ctor runs (TERAMATI: it is the first call).
Self::CTaskAllocatorPlayerCommandAttack(CPed* pAttacked,
                                        int32 GroupID,
                                        int32 PedTypeToAttack)
    : CTaskAllocatorAttack(
          pAttacked, GroupID,
          static_cast<CPed*>(ExtFindPlayerPed(-1))),
      m_PedTypeToAttack(PedTypeToAttack) {}

// 0x6697E0
void Self::AllocateTasks(CPedGroupIntelligence* intel) {
    CPedList peds;
    peds.Empty(); // even on the negative path (quirk TERAMATI)

    if (m_PedTypeToAttack < 0) {
        // Null target: return with the timer untouched.
        if (m_pTarget == nullptr)
            return;
        ArmTimer(this);
        CTaskAllocatorKillOnFoot killOnFoot(m_pTarget,
                                            m_GroupTargetID);
        killOnFoot.AllocateTasks(intel);
        return;
    }

    ArmTimer(this);
    void* membership =
        static_cast<uint8*>(static_cast<void*>(intel->m_pPedGroup)) +
        0x10;
    peds.BuildListFromGroup_NoLeader(
        static_cast<CPedGroupMembership*>(membership));
    // GetLeader called twice, second result unchecked (quirk).
    if (ExtGetLeader(membership) != nullptr &&
        ExtPedIsPlayer(ExtGetLeader(membership)))
        peds.RemovePedsThatDontListenToPlayer();
    peds.RemovePedsAttackingPedType(m_PedTypeToAttack);
    CFormation::m_DestinationPeds.BuildListOfPedsOfPedType(
        m_PedTypeToAttack);
    CFormation::DistributeDestinations_PedsToAttack(&peds);

    for (int32 i = 0; i < peds.m_nMembers; ++i) {
        CPed* ped = peds.m_aMembers[i];
        CTaskComplexSequence sequence;
        if ((At<const uint8>(ped, 0x585) & 1) != 0 &&
            At<void* const>(ped, 0x708) != nullptr) {
            sequence.AddTask(new CTaskComplexLeaveCar(
                At<CVehicle* const>(ped, 0x708), 0, 0, true,
                false));
        }
        // Uninitialised in the original: ReturnTargetPedForPed
        // only writes it on a match (quirk TERAMATI).
        CPed* targetPed;
        CFormation::ReturnTargetPedForPed(ped, &targetPed);
        sequence.AddTask(new CTaskComplexKillPedOnFoot(
            targetPed, -1, 0, 0, 0, 2));
        sequence.AddTask(
            new CTaskSimpleStandStill(999999, true, false, 8.0f));
        intel->SetTask(ped, sequence, intel->m_pedTaskPairs, -1,
                       false);
    }
}

// 0x669A34. The base ProcessGroup is called non-virtually and
// its return value ignored (quirk TERAMATI); IsFinished is
// the virtual slot 4.
CTaskAllocator* Self::ProcessGroup(CPedGroupIntelligence* intel) {
    CTaskAllocatorAttack::ProcessGroup(intel);
    return IsFinished(intel) ? nullptr : this;
}
