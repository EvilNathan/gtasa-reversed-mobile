#include "TaskComplexFollowLeaderInFormation.h"

#include <cstddef>
#include <cstdlib>
#include <new>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Ped/entity field
// offsets: +0x08 position (when no matrix), +0x18 matrix ptr
// (position at matrix+0x30), +0x32 int16 model index (on the
// vehicle), +0x550 int leader move state (name INFERENSI),
// +0x585 flag byte (bit0 = in vehicle, INFERENSI), +0x6C4
// float heading (INFERENSI), +0x708 vehicle ptr. Vehicle:
// +0x5E8/+0x5EC bytes compared unsigned (passenger counts,
// INFERENSI). Model info: ms_modelInfoPtrs[model] -> +0x30
// ptr -> +0x24 float radius (collision model bound radius,
// INFERENSI). CPedGroup: membership at +0x10. Seek task
// fields +0x28 float (radius, INFERENSI), +0x38 timer start,
// +0x3C timer duration, +0x40 byte timer-active flag
// (INFERENSI from the writes here). Formation offsets are
// 8-byte XY pairs (TERAMATI stride/indexing).

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtTaskComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void ExtTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void ExtStandStillCtor(void* self, int32 time, bool a, bool b,
                       float radius)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
bool ExtStandStillProcessPed(void* self, void* ped)
    asm("_ZN21CTaskSimpleStandStill10ProcessPedEP4CPed");
void ExtStandStillDtor(void* self)
    asm("_ZN21CTaskSimpleStandStillD1Ev");
void ExtEnterCarAsPassengerCtor(void* self, void* vehicle,
                                int32 a, bool b)
    asm("_ZN31CTaskComplexEnterCarAsPassengerC1EP8CVehicleib");
void ExtLeaveCarCtor(void* self, void* vehicle, int32 a, int32 b,
                     bool c, bool d)
    asm("_ZN20CTaskComplexLeaveCarC1EP8CVehicleiibb");
void ExtCarDriveCtor(void* self, void* vehicle, void* utility,
                     bool flag)
    asm("_ZN19CTaskSimpleCarDriveC1EP8CVehicleP28CTaskUtilityLineUpPedWithCarb");
void ExtAchieveHeadingCtor(void* self, float heading, float rate,
                           float tolerance)
    asm("_ZN25CTaskSimpleAchieveHeadingC1Efff");

void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
void ExtVectorNormalise(void* vec) asm("_ZN7CVector9NormaliseEv");
float ExtGetRadianAngleBetweenPoints(float x1, float y1, float x2,
                                     float y2)
    asm("_ZN8CGeneral27GetRadianAngleBetweenPointsEffff");
float ExtLimitRadianAngle(float angle)
    asm("_ZN8CGeneral16LimitRadianAngleEf");

int32 ExtCountMembers(const void* membership)
    asm("_ZNK19CPedGroupMembership12CountMembersEv");
void* ExtGetMember(const void* membership, int32 index)
    asm("_ZNK19CPedGroupMembership9GetMemberEi");
void* ExtGetLeader(const void* membership)
    asm("_ZNK19CPedGroupMembership9GetLeaderEv");
void* ExtGetPedsGroup(const void* ped)
    asm("_ZN10CPedGroups12GetPedsGroupEPK4CPed");

extern float formationOffsets[]
    asm("_ZN35CTaskComplexFollowLeaderInFormation10ms_offsetsE");
extern int32 timeInMilliseconds
    asm("_ZN6CTimer22m_snTimeInMillisecondsE");
extern void* modelInfoPtrs[]
    asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
extern float headingChangeRateFrac
    asm("_ZN25CTaskSimpleAchieveHeading25ms_fHeadingChangeRateFracE");
extern float headingTolerance
    asm("_ZN25CTaskSimpleAchieveHeading20ms_fHeadingToleranceE");
// Weak: resolved from the original binary at integration; host
// tests link with these null instead of stubbing vtables.
extern char vtSeekEntity[]
    asm("_ZTV22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorXYOffsetE")
    __attribute__((weak));
extern char vtXyOffsetCalculator[]
    asm("_ZTV32CEntitySeekPosCalculatorXYOffset")
    __attribute__((weak));
extern char vtPause[] asm("_ZTV16CTaskSimplePause")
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

const CVector& EntityPos(const void* entity) {
    void* matrix = At<void*>(entity, 0x18);
    const uint8* base = matrix
        ? static_cast<const uint8*>(matrix) + 0x30
        : reinterpret_cast<const uint8*>(entity) + 0x8;
    return *reinterpret_cast<const CVector*>(base);
}

float DistSq(const void* a, const void* b) {
    const CVector& pa = EntityPos(a);
    const CVector& pb = EntityPos(b);
    float dx = pa.x - pb.x;
    float dy = pa.y - pb.y;
    float dz = pa.z - pb.z;
    return dx * dx + dy * dy + dz * dz;
}

bool InVehicle(const void* ped) {
    return (At<uint8>(ped, 0x585) & 1) != 0;
}
void* Vehicle(const void* ped) { return At<void*>(ped, 0x708); }

// (rand() & 0xFFFF) * 2^-16, TERAMATI at every call site.
float Rand01() {
    return static_cast<float>(std::rand() & 0xFFFF) *
           (1.0f / 65536.0f);
}

// Inline CTaskComplexSeekEntity<XYOffset> construction
// (size 0x70, TERAMATI field writes): ints 50000/1000 at
// +0x20, floats 1/2/0/2 at +0x28, calculator vtable at +0x50,
// offset vector at +0x58, move state ends at 7, flags byte
// +0x6C low nibble cleared then bit1 set. Other bytes are
// left as allocated.
CTask* MakeSeekEntity(void* leader, const CVector& offset) {
    void* task = ExtTaskNew(0x70);
    ExtTaskComplexCtor(task);
    At<void*>(task, 0) = vtSeekEntity + 0x10;
    At<void*>(task, 0x18) = leader;
    At<int32>(task, 0x20) = 50000;
    At<int32>(task, 0x24) = 1000;
    At<uint16>(task, 0x40) = 0;
    At<uint64>(task, 0x38) = 0;
    At<uint16>(task, 0x4C) = 0;
    At<uint64>(task, 0x44) = 0;
    At<void*>(task, 0x50) = vtXyOffsetCalculator + 0x10;
    At<float>(task, 0x28) = 1.0f;
    At<float>(task, 0x2C) = 2.0f;
    At<float>(task, 0x30) = 0.0f;
    At<float>(task, 0x34) = 2.0f;
    At<uint64>(task, 0x58) = 0;
    At<int32>(task, 0x60) = 0;
    At<uint8>(task, 0x6C) =
        static_cast<uint8>((At<uint8>(task, 0x6C) & 0xF0) | 0x2);
    At<int32>(task, 0x68) = 6;
    if (leader)
        ExtRegisterReference(leader, &At<void*>(task, 0x18));
    At<CVector>(task, 0x58) = offset;
    At<int32>(task, 0x68) = 7;
    return static_cast<CTask*>(task);
}

// Inline CTaskSimplePause (size 0x20, TERAMATI): 2000 at
// +0x1C, +0x18 halfword and +0x10 qword zeroed.
CTask* MakePause() {
    void* task = ExtTaskNew(0x20);
    ExtTaskSimpleCtor(task);
    At<uint16>(task, 0x18) = 0;
    At<uint64>(task, 0x10) = 0;
    At<void*>(task, 0) = vtPause + 0x10;
    At<int32>(task, 0x1C) = 2000;
    return static_cast<CTask*>(task);
}

CTask* MakeStandStill() {
    void* task = ExtTaskNew(0x28);
    ExtStandStillCtor(task, 500, false, false, 8.0f);
    return static_cast<CTask*>(task);
}

CTask* MakeEnterCarAsPassenger(void* vehicle) {
    void* task = ExtTaskNew(0x70);
    ExtEnterCarAsPassengerCtor(task, vehicle, 0, false);
    return static_cast<CTask*>(task);
}

} // namespace

CTaskComplexFollowLeaderInFormation::
    CTaskComplexFollowLeaderInFormation(CPedGroup* pedGroup,
                                        CPed* leader, int32 row,
                                        int32 col,
                                        float maxDistanceToLeader)
    : m_pPedGroup(pedGroup), m_pLeader(leader), m_iMoveState(4),
      m_fMaxDistanceToLeader(maxDistanceToLeader) {
    // Inlined CFollowLeaderOffSets::GetOffSet(row, col)
    // (INFERENSI name, TERAMATI tables 0x760F90/0x760FB0 and
    // the row-0 special cases).
    int32 index = 0;
    if (row == 1) {
        static const int32 kRowFront[3] = {7, 4, 2};
        if (static_cast<uint32>(col + 1) < 3)
            index = kRowFront[col + 1];
    } else if (row == 0) {
        if (col == 1)
            index = 1;
        else if (col == -1)
            index = 6;
    } else if (row == -1) {
        static const int32 kRowRear[3] = {5, 3, 0};
        if (static_cast<uint32>(col + 1) < 3)
            index = kRowRear[col + 1];
    }
    m_vOffset.x = formationOffsets[index * 2];
    m_vOffset.y = formationOffsets[index * 2 + 1];
    m_vOffset.z = 0.0f;
    if (m_pLeader)
        ExtRegisterReference(m_pLeader,
                             reinterpret_cast<void**>(&m_pLeader));
}

CTaskComplexFollowLeaderInFormation::
    CTaskComplexFollowLeaderInFormation(CPedGroup* pedGroup,
                                        CPed* leader,
                                        const CVector& offset,
                                        float maxDistanceToLeader)
    : m_pPedGroup(pedGroup), m_pLeader(leader), m_vOffset(offset),
      m_iMoveState(4),
      m_fMaxDistanceToLeader(maxDistanceToLeader) {
    if (m_pLeader)
        ExtRegisterReference(m_pLeader,
                             reinterpret_cast<void**>(&m_pLeader));
}

CTaskComplexFollowLeaderInFormation::
    ~CTaskComplexFollowLeaderInFormation() {
    if (m_pLeader)
        ExtCleanUpOldReference(
            m_pLeader, reinterpret_cast<void**>(&m_pLeader));
}

CTask* CTaskComplexFollowLeaderInFormation::Clone() const {
    void* mem = ExtTaskNew(0x40);
    return ::new (mem) CTaskComplexFollowLeaderInFormation(
        m_pPedGroup, m_pLeader, m_vOffset, m_fMaxDistanceToLeader);
}

int32 CTaskComplexFollowLeaderInFormation::GetTaskType() const {
    return 913;
}

CTask* CTaskComplexFollowLeaderInFormation::CreateNextSubTask(
    CPed* ped) {
    // Leader move state is read before the subtask type, with
    // no null check on either (TERAMATI).
    int32 leaderMoveState = At<int32>(m_pLeader, 0x550);
    switch (m_pSubTask->GetTaskType()) {
    case 202:
        return MakePause();
    case 203:
    case 704:
    case 709:
        return MakeSeekEntity(m_pLeader, m_vOffset);
    case 700:
        return CreateFirstSubTask(ped);
    case 907:
        if (static_cast<uint32>(leaderMoveState) > 1)
            return MakeSeekEntity(m_pLeader, m_vOffset);
        return MakeStandStill();
    default:
        return nullptr;
    }
}

CTask* CTaskComplexFollowLeaderInFormation::CreateSubTask(
    int32 type, const CPed* ped) {
    switch (type) {
    case 202:
        return MakePause();
    case 203:
        return MakeStandStill();
    case 700:
        return MakeEnterCarAsPassenger(Vehicle(m_pLeader));
    case 704: {
        void* task = ExtTaskNew(0x50);
        ExtLeaveCarCtor(task, Vehicle(ped), 0, 0, true, false);
        return static_cast<CTask*>(task);
    }
    case 709: {
        void* task = ExtTaskNew(0x78);
        ExtCarDriveCtor(task, Vehicle(ped), nullptr, false);
        return static_cast<CTask*>(task);
    }
    case 902: {
        void* membership =
            static_cast<uint8*>(static_cast<void*>(m_pPedGroup)) +
            0x10;
        int32 count = ExtCountMembers(membership);
        int32 index =
            static_cast<int32>(Rand01() * static_cast<float>(count));
        void* other = ExtGetMember(membership, index);
        if (other == ped)
            other = ExtGetLeader(membership);
        float heading;
        if (other &&
            static_cast<int32>(Rand01() * 50.0f) == 20) {
            const CVector& otherPos = EntityPos(other);
            const CVector& pedPos = EntityPos(ped);
            CVector diff{otherPos.x - pedPos.x,
                         otherPos.y - pedPos.y,
                         otherPos.z - pedPos.z};
            ExtVectorNormalise(&diff);
            heading = ExtLimitRadianAngle(
                ExtGetRadianAngleBetweenPoints(diff.x, diff.y, 0.0f,
                                               0.0f));
        } else {
            heading = At<float>(ped, 0x6C4);
        }
        void* task = ExtTaskNew(0x20);
        ExtAchieveHeadingCtor(task, heading, headingChangeRateFrac,
                              headingTolerance);
        return static_cast<CTask*>(task);
    }
    case 907:
        return MakeSeekEntity(m_pLeader, m_vOffset);
    default:
        return nullptr;
    }
}

CTask* CTaskComplexFollowLeaderInFormation::CreateFirstSubTask(
    CPed* ped) {
    if (!InVehicle(ped))
        return CreateSubTask(907, ped);
    void* vehicle = Vehicle(ped);
    if (!vehicle)
        return CreateSubTask(907, ped);
    int32 type = 704;
    if (InVehicle(m_pLeader) && Vehicle(m_pLeader) == vehicle)
        type = 709;
    return CreateSubTask(type, ped);
}

CTask* CTaskComplexFollowLeaderInFormation::ControlSubTask(
    CPed* ped) {
    if (!m_pLeader)
        return nullptr;
    CTask* subTask = m_pSubTask;
    if (subTask->GetTaskType() == 709)
        return subTask;

    void* leaderVehicle = Vehicle(m_pLeader);
    if (InVehicle(m_pLeader) && leaderVehicle) {
        if (subTask->GetTaskType() != 907) {
            if (subTask->GetTaskType() != 203)
                return subTask;
            if (ExtGetPedsGroup(ped))
                return subTask;
            float distSq = DistSq(ped, m_pLeader);
            void* modelInfo = modelInfoPtrs[At<int16>(leaderVehicle,
                                                      0x32)];
            float radius =
                At<float>(At<void*>(modelInfo, 0x30), 0x24);
            if (distSq < radius * radius) {
                if (At<uint8>(leaderVehicle, 0x5E8) <
                        At<uint8>(leaderVehicle, 0x5EC) &&
                    subTask->MakeAbortable(ped, 0, nullptr))
                    return MakeEnterCarAsPassenger(leaderVehicle);
                return subTask;
            }
            if (distSq < m_fMaxDistanceToLeader *
                             m_fMaxDistanceToLeader &&
                subTask->MakeAbortable(ped, 0, nullptr))
                return MakeSeekEntity(m_pLeader, m_vOffset);
            return subTask;
        }
        // Seek subtask: retarget its radius to the leader
        // vehicle's bound radius and restart its timer when it
        // changed (TERAMATI writes at +0x28/+0x38/+0x40).
        void* modelInfo =
            modelInfoPtrs[At<int16>(leaderVehicle, 0x32)];
        float radius = At<float>(At<void*>(modelInfo, 0x30), 0x24);
        if (At<float>(subTask, 0x28) != radius) {
            At<float>(subTask, 0x28) = radius;
            At<uint8>(subTask, 0x40) = 1;
            At<int32>(subTask, 0x38) = timeInMilliseconds;
            At<int32>(subTask, 0x3C) = 0;
        }
        if (m_fMaxDistanceToLeader <= 0.0f)
            return subTask;
        if (DistSq(ped, m_pLeader) <= m_fMaxDistanceToLeader *
                                          m_fMaxDistanceToLeader)
            return subTask;
        if (!subTask->MakeAbortable(ped, 0, nullptr))
            return subTask;
        // A stand-still task is run once on the stack, then a
        // pause is returned; the stack task is destroyed after
        // the pause is constructed (TERAMATI order).
        alignas(8) char standStill[0x28];
        ExtStandStillCtor(standStill, 0, false, false, 8.0f);
        ExtStandStillProcessPed(standStill, ped);
        CTask* pause = MakePause();
        ExtStandStillDtor(standStill);
        return pause;
    }

    if (subTask->GetTaskType() == 700) {
        if (subTask->MakeAbortable(ped, 0, nullptr))
            return CreateFirstSubTask(ped);
        return subTask;
    }
    // GetTaskType is called once per comparison (TERAMATI).
    if (subTask->GetTaskType() == 202 ||
        subTask->GetTaskType() == 203) {
        // No m_fMaxDistanceToLeader > 0 gate here (TERAMATI);
        // a negative value squares the same.
        if (DistSq(ped, m_pLeader) < m_fMaxDistanceToLeader *
                                         m_fMaxDistanceToLeader)
            return MakeSeekEntity(m_pLeader, m_vOffset);
    }
    return subTask;
}
