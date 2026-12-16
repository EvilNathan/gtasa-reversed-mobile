#include "TaskAllocatorKillOnFoot.h"

#include <cstddef>
#include <cstdlib> // rand (libc, as in the original)

#include "../Peds/PedGroupIntelligence.h" // intel layout + task setters
#include "Formation.h"                    // CPedList/CPointList/CFormation
#include "TaskComplexKillPedGroupOnFoot.h"
#include "TaskComplexKillPedOnFoot.h"
#include "TaskComplexLeaveCar.h"
#include "TaskComplexSequence.h"

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Ped fields by raw offset:
// matrix +0x18 (position matrix+0x30, else ped+0x08), ped flags
// byte +0x585 bit 0 (bInVehicle, INFERENSI name from the
// CPedFlags bit order), m_pMyVehicle +0x708 (INFERENSI name),
// weapon array +0x730 stride 0x20, current-slot int8 +0x8DC.
// Group membership sits at group+0x10 (group = intel+0x00).
//
// Externals reached by asm label with the original mangled
// names (TERAMATI from PLT/GOT relocations) where no canonical
// header is included; the rest go through their headers.

extern "C" {
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
void* ExtGetLeader(const void* membership)
    asm("_ZNK19CPedGroupMembership9GetLeaderEv");
bool ExtPedIsPlayer(const void* ped) asm("_ZNK4CPed8IsPlayerEv");
bool ExtIsTypeMelee(const void* weapon)
    asm("_ZNK7CWeapon11IsTypeMeleeEv");
// The original calls the C2/D2 forms for the stack
// CTaskSimple (turned into a CTaskSimpleNone by the vtable
// overwrite) and the C2 form for the heap
// CTaskSimpleRunTimedAnim (turned into CTaskSimpleLookAbout).
void ExtTaskSimpleC2(void* self) asm("_ZN11CTaskSimpleC2Ev");
void ExtTaskSimpleD2(void* self) asm("_ZN11CTaskSimpleD2Ev");
void ExtRunTimedAnimC2(void* self, int32 animGroup, int32 animID,
                       float blendDelta, float blendOutDelta,
                       int32 duration, int32 taskType,
                       const char* taskName, bool holdLastFrame)
    asm("_ZN23CTaskSimpleRunTimedAnimC2E12AssocGroupId11AnimationId"
        "ffiiPKcb");
// Weak: resolved from the original binary at integration; host
// tests link with these null instead of stubbing the vtables.
__attribute__((weak)) extern char vtSimpleNone[]
    asm("_ZTV15CTaskSimpleNone");
__attribute__((weak)) extern char vtSimpleLookAbout[]
    asm("_ZTV20CTaskSimpleLookAbout");
} // extern "C"

namespace {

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
    *reinterpret_cast<void**>(obj) = vtable + 0x10;
}

// Inlined TaskIsFighting (standalone body 0x668DAC, not a
// ledger row of this class): types 0x3FC..0x405 selected by
// mask 0x35D, plus 0x44D and 0x5DE.
bool TaskIsFighting(int32 type) {
    const uint32 rel = static_cast<uint32>(type - 0x3FC);
    if (rel <= 9 && ((1u << rel) & 0x35Du) != 0)
        return true;
    return type == 0x44D || type == 0x5DE;
}

bool PedIsFighting(CPedGroupIntelligence* intel, CPed* ped) {
    CTask* task = intel->GetTask(ped, intel->m_pedTaskPairs);
    return task != nullptr && TaskIsFighting(task->GetTaskType());
}

CVector PedPosition(const void* ped) {
    const void* matrix = At<void* const>(ped, 0x18);
    const uint8* base =
        static_cast<const uint8*>(matrix != nullptr ? matrix : ped);
    const float* pos = reinterpret_cast<const float*>(
        base + (matrix != nullptr ? 0x30 : 0x08));
    return CVector(pos[0], pos[1], pos[2]);
}

const void* CurrentWeapon(const void* ped) {
    const int8 slot = At<const int8>(ped, 0x8DC);
    return static_cast<const uint8*>(ped) + 0x730 + slot * 0x20;
}

using Self = CTaskAllocatorKillOnFoot;

// Shared sequence body of both loops. Order TERAMATI: leave
// car first (only when flagged in-vehicle with a vehicle),
// then the kill task (group form when a group target id is
// set, else single-target with the given competence), then —
// gun loop single-target branch only — the look-about subtask
// with a rand() duration of 1000..1999 ms (float ops and
// constants TERAMATI: (rand & 0xFFFF) / 65536 * 1000,
// truncated, + 1000; anim 9, task type 422, "LookAbout").
void BuildSequence(Self* self, CPed* ped, int32 competence,
                   bool withLookAbout, CTaskComplexSequence& sequence) {
    if ((At<const uint8>(ped, 0x585) & 1) != 0 &&
        At<void* const>(ped, 0x708) != nullptr) {
        sequence.AddTask(new CTaskComplexLeaveCar(
            At<CVehicle* const>(ped, 0x708), 0, 0, true, false));
    }
    if (self->m_GroupTargetID != -1) {
        sequence.AddTask(new CTaskComplexKillPedGroupOnFoot(
            self->m_GroupTargetID, self->m_pTarget));
        return;
    }
    sequence.AddTask(new CTaskComplexKillPedOnFoot(
        self->m_pTarget, -1, 0, 0, 0, competence));
    if (!withLookAbout)
        return;
    const int32 duration =
        static_cast<int32>(static_cast<float>(rand() & 0xFFFF) *
                           1.52587890625e-05f * 1000.0f) +
        1000;
    void* lookAbout = CTask::operator new(0x40);
    ExtRunTimedAnimC2(lookAbout, 0, 9, 4.0f, -4.0f, duration, 422,
                      "LookAbout", false);
    SetVTable(lookAbout, vtSimpleLookAbout);
    sequence.AddTask(static_cast<CTask*>(lookAbout));
}

} // namespace

// 0x668CD4 (C1/C2)
Self::CTaskAllocatorKillOnFoot(CPed* pTarget, int32 groupTargetID)
    : m_pTarget(pTarget), m_GroupTargetID(groupTargetID) {
    if (m_pTarget != nullptr)
        ExtRegisterReference(
            m_pTarget, reinterpret_cast<void**>(&m_pTarget));
}

// 0x668D04 (D1/D2; D0 0x668D2C adds the pool operator delete,
// inlined in the original). m_pTarget is not nulled.
Self::~CTaskAllocatorKillOnFoot() {
    if (m_pTarget != nullptr)
        ExtCleanUpOldReference(
            m_pTarget, reinterpret_cast<void**>(&m_pTarget));
}

// 0x66AEF0
int32 Self::GetType() const { return 4; }

// 0x668DEC
void Self::AllocateTasks(CPedGroupIntelligence* intel) {
    CPedList gunPeds;
    gunPeds.Empty();
    CPedList peds;
    peds.Empty();
    // Emptied and never used again (dead local, quirk TERAMATI).
    CPointList points;
    points.Empty();

    void* membership =
        static_cast<uint8*>(static_cast<void*>(intel->m_pPedGroup)) +
        0x10;
    peds.BuildListFromGroup_NoLeader(
        static_cast<CPedGroupMembership*>(membership));
    // GetLeader called twice, second result unchecked (quirk).
    if (ExtGetLeader(membership) != nullptr &&
        ExtPedIsPlayer(ExtGetLeader(membership)))
        peds.RemovePedsThatDontListenToPlayer();

    if (m_pTarget != nullptr &&
        !ExtIsTypeMelee(CurrentWeapon(m_pTarget))) {
        // Moves gun peds out of peds into gunPeds.
        gunPeds.ExtractPedsWithGuns(peds);
        // Target position read twice (quirk TERAMATI).
        CFormation::FindCoverPoints(PedPosition(m_pTarget), 30.0f);
        CFormation::DistributeDestinations_CoverPoints(
            &gunPeds, PedPosition(m_pTarget));
        for (int32 i = 0; i < gunPeds.m_nMembers; ++i) {
            CPed* ped = gunPeds.m_aMembers[i];
            if (PedIsFighting(intel, ped))
                continue;
            CTaskComplexSequence sequence;
            BuildSequence(this, ped, 2, true, sequence);
            alignas(8) uint8 noneTask[0x10];
            ExtTaskSimpleC2(noneTask);
            SetVTable(noneTask, vtSimpleNone);
            intel->SetEventResponseTask(
                ped, true, sequence, false,
                *reinterpret_cast<const CTask*>(noneTask), -1);
            ExtTaskSimpleD2(noneTask);
        }
    }

    // Runs even with a null/melee target (quirk TERAMATI).
    for (int32 i = 0; i < peds.m_nMembers; ++i) {
        CPed* ped = peds.m_aMembers[i];
        if (PedIsFighting(intel, ped))
            continue;
        CTaskComplexSequence sequence;
        BuildSequence(this, ped, 1, false, sequence);
        intel->SetTask(ped, sequence, intel->m_pedTaskPairs, -1,
                       false);
    }
}
