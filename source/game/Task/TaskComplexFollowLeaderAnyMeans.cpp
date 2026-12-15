#include "TaskComplexFollowLeaderAnyMeans.h"

#include <cstddef>
#include <new>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Ped field offsets:
// +0x585 flag byte (bit0 = in vehicle, INFERENSI), +0x708
// vehicle ptr.

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtTaskComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void ExtStandStillCtor(void* self, int32 time, bool a, bool b,
                       float radius)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
// Base-class (C2) ctor, TERAMATI: the timed task is built
// inline on top of it.
void ExtCarDriveCtorC2(void* self, void* vehicle, void* utility,
                       bool flag)
    asm("_ZN19CTaskSimpleCarDriveC2EP8CVehicle"
        "P28CTaskUtilityLineUpPedWithCarb");

void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");

// Weak: resolved from the original binary at integration; host
// tests link with these null instead of stubbing vtables.
extern char vtFollowLeaderInFormation[]
    asm("_ZTV35CTaskComplexFollowLeaderInFormation")
    __attribute__((weak));
extern char vtSeekEntityAnyMeans[]
    asm("_ZTV30CTaskComplexSeekEntityAnyMeans"
        "I32CEntitySeekPosCalculatorXYOffsetE")
    __attribute__((weak));
extern char vtXyOffsetCalculator[]
    asm("_ZTV32CEntitySeekPosCalculatorXYOffset")
    __attribute__((weak));
extern char vtCarDriveTimed[] asm("_ZTV24CTaskSimpleCarDriveTimed")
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

bool InVehicle(const void* ped) {
    return (At<uint8>(ped, 0x585) & 1) != 0;
}

// Inline CTaskComplexFollowLeaderInFormation construction
// (size 0x40, TERAMATI field writes): move state 4 at +0x34,
// max distance -1.0f at +0x38. The pad bytes +0x3C..0x3F are
// left as allocated.
CTask* MakeFollowLeaderInFormation(void* pedGroup, void* leader,
                                   const CVector& offset) {
    void* task = ExtTaskNew(0x40);
    ExtTaskComplexCtor(task);
    At<void*>(task, 0x18) = pedGroup;
    At<void*>(task, 0) = vtFollowLeaderInFormation + 0x10;
    At<void*>(task, 0x20) = leader;
    At<CVector>(task, 0x28) = offset;
    At<int32>(task, 0x34) = 4;
    At<float>(task, 0x38) = -1.0f;
    if (leader)
        ExtRegisterReference(leader, &At<void*>(task, 0x20));
    return static_cast<CTask*>(task);
}

// Inline CTaskComplexSeekEntityAnyMeans<XYOffset> construction
// (TERAMATI field writes): leader at +0x18, int 1000 at +0x20,
// float 8.0 at +0x24, qword 0 at +0x28, halfword 0 at +0x30,
// calculator vtable at +0x38, offset vector at +0x40, int 7 at
// +0x68. Quirk: allocated with operator new(0x50) although
// writes reach +0x6B (its own Clone at 0x664E08 does the same;
// the CTask pool allocator ignoring the size is INFERENSI).
// Bytes +0x32..0x37 and +0x4C..0x67 are left as allocated.
// Field names beyond the leader/offset are BELUM TERBUKTI.
CTask* MakeSeekEntityAnyMeans(void* leader,
                              const CVector& offset) {
    void* task = ExtTaskNew(0x50);
    ExtTaskComplexCtor(task);
    At<void*>(task, 0) = vtSeekEntityAnyMeans + 0x10;
    At<void*>(task, 0x18) = leader;
    At<int32>(task, 0x20) = 1000;
    At<float>(task, 0x24) = 8.0f;
    At<uint64>(task, 0x28) = 0;
    At<uint16>(task, 0x30) = 0;
    At<void*>(task, 0x38) = vtXyOffsetCalculator + 0x10;
    At<uint64>(task, 0x40) = 0;
    At<int32>(task, 0x48) = 0;
    if (leader)
        ExtRegisterReference(leader, &At<void*>(task, 0x18));
    At<CVector>(task, 0x40) = offset;
    At<int32>(task, 0x68) = 7;
    return static_cast<CTask*>(task);
}

// Inline CTaskSimpleCarDriveTimed construction (size 0x88,
// TERAMATI): base C2 ctor with (vehicle, nullptr, false), then
// halfword 0 at +0x80, int 2000 at +0x74, timed vtable, qword
// 0 at +0x78. Bytes +0x82..0x87 are left as allocated. Timed
// member names BELUM TERBUKTI.
CTask* MakeCarDriveTimed(void* vehicle) {
    void* task = ExtTaskNew(0x88);
    ExtCarDriveCtorC2(task, vehicle, nullptr, false);
    At<uint16>(task, 0x80) = 0;
    At<int32>(task, 0x74) = 2000;
    At<void*>(task, 0) = vtCarDriveTimed + 0x10;
    At<uint64>(task, 0x78) = 0;
    return static_cast<CTask*>(task);
}

CTask* MakeStandStill() {
    void* task = ExtTaskNew(0x28);
    ExtStandStillCtor(task, 2000, false, false, 8.0f);
    return static_cast<CTask*>(task);
}

} // namespace

CTaskComplexFollowLeaderAnyMeans::CTaskComplexFollowLeaderAnyMeans(
    CPedGroup* pedGroup, CPed* leader, const CVector& offset)
    : m_pPedGroup(pedGroup), m_pLeader(leader),
      m_vOffset(offset) {
    // m_bUseAnyMeans deliberately not initialised (quirk).
    if (m_pLeader)
        ExtRegisterReference(m_pLeader,
                             reinterpret_cast<void**>(&m_pLeader));
}

CTaskComplexFollowLeaderAnyMeans::
    ~CTaskComplexFollowLeaderAnyMeans() {
    if (m_pLeader)
        ExtCleanUpOldReference(
            m_pLeader, reinterpret_cast<void**>(&m_pLeader));
}

CTask* CTaskComplexFollowLeaderAnyMeans::Clone() const {
    void* mem = ExtTaskNew(0x38);
    // Copies group/leader/offset only; m_bUseAnyMeans is not
    // copied (quirk, TERAMATI).
    return ::new (mem) CTaskComplexFollowLeaderAnyMeans(
        m_pPedGroup, m_pLeader, m_vOffset);
}

int32 CTaskComplexFollowLeaderAnyMeans::GetTaskType() const {
    return 923;
}

CTask* CTaskComplexFollowLeaderAnyMeans::CreateNextSubTask(
    CPed* ped) {
    // m_pSubTask (and m_pLeader / ped below) dereferenced with
    // no null check (TERAMATI).
    switch (m_pSubTask->GetTaskType()) {
    case 203:
    case 719:
        return CreateSubTask(InVehicle(m_pLeader) ? 922 : 913,
                             ped);
    case 913:
        return CreateSubTask(1302, ped);
    case 922:
        return CreateSubTask(InVehicle(ped) ? 719 : 203, ped);
    default:
        return nullptr;
    }
}

CTask* CTaskComplexFollowLeaderAnyMeans::CreateSubTask(
    int32 type, const CPed* ped) const {
    switch (type) {
    case 203:
        return MakeStandStill();
    case 719:
        // The ped's vehicle, dereferenced unchecked (TERAMATI).
        return MakeCarDriveTimed(At<void*>(ped, 0x708));
    case 913:
        return MakeFollowLeaderInFormation(m_pPedGroup, m_pLeader,
                                           m_vOffset);
    case 922:
        return MakeSeekEntityAnyMeans(m_pLeader, m_vOffset);
    default:
        return nullptr;
    }
}

CTask* CTaskComplexFollowLeaderAnyMeans::CreateFirstSubTask(
    CPed* /*ped*/) {
    // Ped ignored entirely (quirk, TERAMATI).
    return MakeFollowLeaderInFormation(m_pPedGroup, m_pLeader,
                                       m_vOffset);
}

CTask* CTaskComplexFollowLeaderAnyMeans::ControlSubTask(
    CPed* /*ped*/) {
    if (!m_pLeader)
        return nullptr;
    CTask* subTask = m_pSubTask;
    if (subTask->GetTaskType() != 913)
        return subTask;
    if (!InVehicle(m_pLeader))
        return subTask;
    return MakeSeekEntityAnyMeans(m_pLeader, m_vOffset);
}
