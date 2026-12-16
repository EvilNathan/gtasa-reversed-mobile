// CPedGroupDefaultTaskAllocatorSitInLeaderCar::
// AllocateDefaultTasks 0x5AC62C (472 bytes), from the
// arm64 disassembly of the locked target build. Reversed,
// NOT verified on device. GetType (weak 0x5B42B4, returns
// 4) is inline in the header. This TU is the key-function
// TU, so it emits the vtable plus the weak GetType.
//
// TERAMATI: `this` is never read. leader =
// group->m_membership.m_pMembers[7] (group+0x50); if null,
// return. vehicle = leader->m_pMyVehicle (CPed+0x708,
// name cross-checked Ped.h); if null, return — no pair is
// touched in either case and `group` itself is never
// null-checked. The leader sequence is built first:
// CTaskComplexSequence (CTask::operator new 0x70) +
// AddTask(CTaskComplexEnterCarAsDriver(vehicle), 0x70) +
// AddTask(CTaskSimpleCarDrive(vehicle, nullptr, false),
// 0x78). Only then is the pair filter applied to pair [7]
// (group+0x458 ped / +0x460 task): stored iff pair ped
// non-null and (ped == nullptr || pair ped == ped),
// otherwise the fresh sequence is deleted through vtable
// slot 1 (deleting dtor, with the usual null check).
// Then, for i in 0..6: skipped while i >=
// vehicle->m_nMaxPassengers (uint8 at CVehicle+0x5EC, name
// cross-checked Vehicle.h; signed compare against the
// zero-extended byte) or m_pMembers[i] is null. Otherwise
// door = CCarEnterExit::ComputeTargetDoorToEnterAs
// Passenger(*vehicle, i), a sequence [EnterCarAsPassenger
// (vehicle, door, false), SimpleCarDrive(vehicle, nullptr,
// false)] is built, and the same pair filter on pair [i]
// decides store vs delete.
//
// Quirks kept (TERAMATI): sequences are fully built (and
// the door computed) before the pair filter, so a filtered
// pair still costs an allocation + delete; the passenger
// gate reads m_pMembers[i] but the filter reads pair
// [i].m_pPed — the two need not be the same ped; a stored
// task overwrites the pair slot without deleting the old
// task (caller flushes first); pair bookkeeping fields
// (m_iSlot/m_matchID/m_bUsedTask) are untouched; the
// CTask::operator new result is passed to each ctor
// unchecked (explicit operator new + placement new below,
// as a plain new-expression would add a null check the
// locked build does not have).
//
// CPed/CVehicle are incomplete here (Ped.h/Vehicle.h
// cannot be included together), so their two fields are
// reached by raw offset, as elsewhere in Peds/*.cpp. All
// externals are already reversed in this repo:
// CTask::operator new, CTaskComplexSequence ctor/AddTask,
// the three task ctors, and CCarEnterExit::
// ComputeTargetDoorToEnterAsPassenger. The CarDrive ctor
// is reached through an asm label because
// TaskSimpleCarDrive.h cannot be included with
// TaskComplexFollowNodeRoute.h (both define CTaskTimer;
// integration conflict, dedupe there).
#include "PedGroupDefaultTaskAllocatorSitInLeaderCar.h"

#include "../Task/TaskCarUtils.h" // CCarEnterExit
#include "../Task/TaskComplexEnterCarAsDriver.h"
#include "../Task/TaskComplexEnterCarAsPassenger.h"
#include "../Task/TaskComplexSequence.h"

#include <cstddef>
#include <new>

class CTaskUtilityLineUpPedWithCar;

// CTaskSimpleCarDrive::CTaskSimpleCarDrive(CVehicle*,
// CTaskUtilityLineUpPedWithCar*, bool) 0x6049F4, size 0x78
// (VALIDATE_SIZE in TaskSimpleCarDrive.h).
extern "C" void ExtCarDriveCtor(
    void* self, CVehicle* vehicle,
    CTaskUtilityLineUpPedWithCar* utility, bool driveAnyCar)
    asm("_ZN19CTaskSimpleCarDriveC1EP8CVehicleP28"
        "CTaskUtilityLineUpPedWithCarb");

namespace {

template <typename T>
T& At(void* base, std::size_t offset) {
    return *reinterpret_cast<T*>(
        static_cast<char*>(base) + offset);
}

// CTask::operator new + placement new: ctor runs on the
// result unchecked, matching the locked build.
template <typename T, typename... Args>
T* MakeTask(Args... args) {
    void* mem = CTask::operator new(sizeof(T));
    return ::new (mem) T(args...);
}

CTask* MakeCarDrive(CVehicle* vehicle) {
    void* mem = CTask::operator new(0x78);
    ExtCarDriveCtor(mem, vehicle, nullptr, false);
    return static_cast<CTask*>(mem);
}

} // namespace

void CPedGroupDefaultTaskAllocatorSitInLeaderCar::
    AllocateDefaultTasks(CPedGroup* group, CPed* ped) const {
    CPed* leader = group->m_membership.m_pMembers[7];
    if (!leader)
        return;
    CVehicle* vehicle = At<CVehicle*>(leader, 0x708);
    if (!vehicle)
        return;

    auto& pairs = group->m_intelligence.m_defaultPedTaskPairs;

    // Leader pair [7]: drive sequence.
    CTaskComplexSequence* leaderSeq =
        MakeTask<CTaskComplexSequence>();
    leaderSeq->AddTask(
        MakeTask<CTaskComplexEnterCarAsDriver>(vehicle));
    leaderSeq->AddTask(MakeCarDrive(vehicle));
    CTask* leaderTask = leaderSeq;
    if (pairs[7].m_pPed &&
        (!ped || pairs[7].m_pPed == ped))
        pairs[7].m_pTask = leaderTask;
    else
        delete leaderTask;

    const uint8 maxPassengers = At<uint8>(vehicle, 0x5EC);
    for (int32 i = 0; i < 7; ++i) {
        if (i >= maxPassengers)
            continue;
        if (!group->m_membership.m_pMembers[i])
            continue;
        const int32 door = CCarEnterExit::
            ComputeTargetDoorToEnterAsPassenger(*vehicle, i);
        CTaskComplexSequence* seq =
            MakeTask<CTaskComplexSequence>();
        seq->AddTask(
            MakeTask<CTaskComplexEnterCarAsPassenger>(
                vehicle, door, false));
        seq->AddTask(MakeCarDrive(vehicle));
        CTask* task = seq;
        if (pairs[i].m_pPed &&
            (!ped || pairs[i].m_pPed == ped))
            pairs[i].m_pTask = task;
        else
            delete task;
    }
}
