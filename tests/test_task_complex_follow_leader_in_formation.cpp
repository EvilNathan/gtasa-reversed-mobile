// Host tests for CTaskComplexFollowLeaderInFormation
// (source/game/Task/TaskComplexFollowLeaderInFormation.cpp).
// Recording fakes for every external; stubs for
// already-reversed symbols are weak (attribute in front of
// the definition), the rest are strong (they also have weak
// inert stubs in tests/collision_stubs.cpp) and live only
// here. No libc/libm/std::/global new/delete or vtable stubs
// (the inline-constructed vtables are weak externs in the
// .cpp and stay null here, so those vtable pointers read as
// 0x10); the base class typeinfo is provided like the other
// task tests. Reversed != verified: these tests pin the
// behaviour read from the disassembly, not device behaviour.
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <string>
#include <vector>

#include "game/Task/TaskComplexFollowLeaderInFormation.h"

namespace {
int g_failures = 0;
void Check(bool ok, const char* expr, int line) {
    if (!ok) {
        std::printf("FAIL line %d: %s\n", line, expr);
        ++g_failures;
    }
}
#define CHECK(expr) Check((expr), #expr, __LINE__)

struct Raw {
    alignas(8) char b[0x1000];
    Raw() { std::memset(b, 0, sizeof(b)); }
    void Clear() { std::memset(b, 0, sizeof(b)); }
};
template <typename T>
void Put(void* p, int offset, T value) {
    std::memcpy(static_cast<char*>(p) + offset, &value, sizeof(T));
}
template <typename T>
T Get(const void* p, int offset) {
    T value;
    std::memcpy(&value, static_cast<const char*>(p) + offset,
                sizeof(T));
    return value;
}

Raw g_ped, g_leader, g_group, g_sub, g_vehicle, g_leaderVehicle,
    g_member, g_modelInfo, g_colModel;
void* g_subVtable[16];
int g_subType = 999;
bool g_subAbort = true;
int g_subTypeCalls = 0;
int32 FakeSubType(const void*) {
    ++g_subTypeCalls;
    return g_subType;
}
bool FakeSubAbort(const void*, void*, int32 priority,
                  const void* event) {
    CHECK(priority == 0 && event == nullptr);
    return g_subAbort;
}

std::vector<std::size_t> g_allocSizes;
std::string g_events;
int g_registerCalls = 0, g_cleanUpCalls = 0;
int g_standStillCalls = 0, g_standStillTime = -1;
int g_processPedCalls = 0, g_standStillDtorCalls = 0;
int g_enterCarCalls = 0, g_leaveCarCalls = 0, g_carDriveCalls = 0;
void* g_enterVehicle = nullptr;
void* g_leaveVehicle = nullptr;
bool g_leaveFlagC = false;
void* g_driveVehicle = nullptr;
int g_headingCalls = 0;
float g_headingArg = 0, g_headingRate = 0, g_headingTol = 0;
int g_memberCount = 2;
void* g_members[8] = {};
void* g_leaderMember = nullptr;
void* g_pedsGroup = nullptr;
int g_normaliseCalls = 0;

void ResetFakes() {
    g_allocSizes.clear();
    g_events.clear();
    g_registerCalls = g_cleanUpCalls = 0;
    g_standStillCalls = g_processPedCalls = 0;
    g_standStillDtorCalls = 0;
    g_standStillTime = -1;
    g_enterCarCalls = g_leaveCarCalls = g_carDriveCalls = 0;
    g_enterVehicle = g_leaveVehicle = g_driveVehicle = nullptr;
    g_leaveFlagC = false;
    g_headingCalls = 0;
    g_headingArg = g_headingRate = g_headingTol = 0;
    g_memberCount = 2;
    for (void*& m : g_members)
        m = nullptr;
    g_leaderMember = nullptr;
    g_pedsGroup = nullptr;
    g_normaliseCalls = 0;
    g_subType = 999;
    g_subAbort = true;
    g_subTypeCalls = 0;
}

void SetPos(Raw& e, float x, float y, float z) {
    Put<void*>(e.b, 0x18, nullptr);
    Put<float>(e.b, 0x8, x);
    Put<float>(e.b, 0xC, y);
    Put<float>(e.b, 0x10, z);
}

void SetupWorld() {
    g_ped.Clear();
    g_leader.Clear();
    g_group.Clear();
    g_sub.Clear();
    g_vehicle.Clear();
    g_leaderVehicle.Clear();
    g_member.Clear();
    Put<void*>(g_sub.b, 0, g_subVtable);
    SetPos(g_ped, 0, 0, 0);
    SetPos(g_leader, 10, 0, 0);
    SetPos(g_member, 3, 4, 0);
    Put<float>(g_ped.b, 0x6C4, 1.25f); // heading
    Put<int16>(g_leaderVehicle.b, 0x32, 3); // model index
}

using Task = CTaskComplexFollowLeaderInFormation;
Task* MakeTask(float maxDist = 20.0f) {
    auto* task = new Task(reinterpret_cast<CPedGroup*>(g_group.b),
                          reinterpret_cast<CPed*>(g_leader.b),
                          CVector{1, 2, 3}, maxDist);
    task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
    return task;
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
void FreeTask(CTask* task) { std::free(task); }

void SeedFor(const std::function<bool(const float*)>& pred, int n) {
    for (unsigned seed = 1; seed < 2000000; ++seed) {
        std::srand(seed);
        float values[4];
        for (int i = 0; i < n; ++i)
            values[i] =
                static_cast<float>(std::rand() & 0xFFFF) / 65536.0f;
        if (pred(values)) {
            std::srand(seed);
            return;
        }
    }
    CHECK(false); // no seed found
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");
float formationOffsets[64]
    asm("_ZN35CTaskComplexFollowLeaderInFormation10ms_offsetsE");
float headingChangeRateFrac
    asm("_ZN25CTaskSimpleAchieveHeading25ms_fHeadingChangeRateFracE") =
        0.5f;
float headingTolerance
    asm("_ZN25CTaskSimpleAchieveHeading20ms_fHeadingToleranceE") =
        0.2f;
// Weak: the real definitions live in gtarev (Timer/ModelInfo)
// and win at integration; standalone they provide the storage.
__attribute__((weak)) int32 timeInMilliseconds
    asm("_ZN6CTimer22m_snTimeInMillisecondsE") = 123456;
__attribute__((weak)) void* modelInfoPtrs[16]
    asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void StubRegister(void*, void**)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
__attribute__((weak)) void StubRegister(void*, void**) {
    ++g_registerCalls;
}
__attribute__((weak)) void StubCleanUp(void*, void**)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
__attribute__((weak)) void StubCleanUp(void*, void**) {
    ++g_cleanUpCalls;
}
__attribute__((weak)) void StubLeaveCar(void*, void* vehicle, int32,
                                        int32, bool c, bool)
    asm("_ZN20CTaskComplexLeaveCarC1EP8CVehicleiibb");
__attribute__((weak)) void StubLeaveCar(void*, void* vehicle, int32,
                                        int32, bool c, bool) {
    ++g_leaveCarCalls;
    g_leaveVehicle = vehicle;
    g_leaveFlagC = c;
}
__attribute__((weak)) void StubCarDrive(void*, void* vehicle, void*,
                                        bool)
    asm("_ZN19CTaskSimpleCarDriveC1EP8CVehicleP28CTaskUtilityLineUpPedWithCarb");
__attribute__((weak)) void StubCarDrive(void*, void* vehicle, void*,
                                        bool) {
    ++g_carDriveCalls;
    g_driveVehicle = vehicle;
}
__attribute__((weak)) void StubAchieveHeading(void*, float heading,
                                              float rate, float tol)
    asm("_ZN25CTaskSimpleAchieveHeadingC1Efff");
__attribute__((weak)) void StubAchieveHeading(void*, float heading,
                                              float rate, float tol) {
    ++g_headingCalls;
    g_headingArg = heading;
    g_headingRate = rate;
    g_headingTol = tol;
}
__attribute__((weak)) void StubNormalise(void*)
    asm("_ZN7CVector9NormaliseEv");
__attribute__((weak)) void StubNormalise(void*) {
    ++g_normaliseCalls;
}
__attribute__((weak)) float StubRadianAngle(float x1, float y1, float,
                                            float)
    asm("_ZN8CGeneral27GetRadianAngleBetweenPointsEffff");
__attribute__((weak)) float StubRadianAngle(float x1, float y1, float,
                                            float) {
    return x1 + y1;
}
__attribute__((weak)) float StubLimitAngle(float angle)
    asm("_ZN8CGeneral16LimitRadianAngleEf");
__attribute__((weak)) float StubLimitAngle(float angle) {
    return angle + 100.0f;
}
__attribute__((weak)) int32 StubCountMembers(const void*)
    asm("_ZNK19CPedGroupMembership12CountMembersEv");
__attribute__((weak)) int32 StubCountMembers(const void*) {
    return g_memberCount;
}
__attribute__((weak)) void* StubGetMember(const void*, int32 index)
    asm("_ZNK19CPedGroupMembership9GetMemberEi");
__attribute__((weak)) void* StubGetMember(const void*, int32 index) {
    return (index >= 0 && index < 8) ? g_members[index] : nullptr;
}
__attribute__((weak)) void* StubGetLeader(const void*)
    asm("_ZNK19CPedGroupMembership9GetLeaderEv");
__attribute__((weak)) void* StubGetLeader(const void*) {
    return g_leaderMember;
}
__attribute__((weak)) void* StubGetPedsGroup(const void*)
    asm("_ZN10CPedGroups12GetPedsGroupEPK4CPed");
__attribute__((weak)) void* StubGetPedsGroup(const void*) {
    return g_pedsGroup;
}
} // extern "C"

// --- strong stubs (not reversed yet) ----------------------------
extern "C" {
void* StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* StubTaskNew(std::size_t size) {
    g_allocSizes.push_back(size);
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size);
    return p;
}
void StubTaskDelete(void* p) asm("_ZN5CTaskdlEPv");
void StubTaskDelete(void* p) { std::free(p); }
void StubTaskComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void StubTaskComplexCtor(void* self) {
    Put<void*>(self, 0x8, nullptr);
    Put<void*>(self, 0x10, nullptr);
}
void StubTaskComplexDtor(void*) asm("_ZN12CTaskComplexD2Ev");
void StubTaskComplexDtor(void*) {}
void StubTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void StubTaskSimpleCtor(void* self) {
    Put<void*>(self, 0x8, nullptr);
}
void* StubGetSubTask(const void* self)
    asm("_ZNK12CTaskComplex10GetSubTaskEv");
void* StubGetSubTask(const void* self) {
    return Get<void*>(self, 0x10);
}
bool StubIsSimple(const void*) asm("_ZNK12CTaskComplex12IsSimpleTaskEv");
bool StubIsSimple(const void*) { return false; }
void StubSetSubTask(void* self, void* sub)
    asm("_ZN12CTaskComplex10SetSubTaskEP5CTask");
void StubSetSubTask(void* self, void* sub) {
    Put<void*>(self, 0x10, sub);
}
bool StubComplexMakeAbortable(void*, void*, int32, const void*)
    asm("_ZN12CTaskComplex13MakeAbortableEP4CPediPK6CEvent");
bool StubComplexMakeAbortable(void*, void*, int32, const void*) {
    return true;
}
void StubStopTimer(void*, const void*) asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
void StubSerialize(void*) asm("_ZN5CTask9SerializeEv");
void StubSerialize(void*) {}
void StubStandStill(void*, int32 time, bool, bool, float radius)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
void StubStandStill(void*, int32 time, bool, bool, float radius) {
    ++g_standStillCalls;
    g_standStillTime = time;
    CHECK(radius == 8.0f);
    g_events += 'S';
}
bool StubStandStillProcess(void*, void* ped)
    asm("_ZN21CTaskSimpleStandStill10ProcessPedEP4CPed");
bool StubStandStillProcess(void*, void* ped) {
    ++g_processPedCalls;
    CHECK(ped == g_ped.b);
    g_events += 'P';
    return true;
}
void StubStandStillDtor(void*) asm("_ZN21CTaskSimpleStandStillD1Ev");
void StubStandStillDtor(void*) {
    ++g_standStillDtorCalls;
    g_events += 'D';
}
void StubEnterCar(void*, void* vehicle, int32, bool)
    asm("_ZN31CTaskComplexEnterCarAsPassengerC1EP8CVehicleib");
void StubEnterCar(void*, void* vehicle, int32, bool) {
    ++g_enterCarCalls;
    g_enterVehicle = vehicle;
}
} // extern "C"

int main() {
    for (int i = 0; i < 16; ++i)
        g_subVtable[i] = nullptr;
    g_subVtable[5] = reinterpret_cast<void*>(&FakeSubType);
    g_subVtable[7] = reinterpret_cast<void*>(&FakeSubAbort);
    for (int i = 0; i < 64; ++i)
        formationOffsets[i] = static_cast<float>(i);
    g_modelInfo.Clear();
    g_colModel.Clear();
    Put<void*>(g_modelInfo.b, 0x30, g_colModel.b);
    Put<float>(g_colModel.b, 0x24, 2.0f); // bound radius
    modelInfoPtrs[3] = g_modelInfo.b;

    // Formation ctor mapping (offset index -> x = index * 2).
    ResetFakes();
    SetupWorld();
    const struct {
        int32 row, col, index;
    } kMap[] = {{1, -1, 7}, {1, 0, 4},  {1, 1, 2},  {-1, -1, 5},
                {-1, 0, 3}, {-1, 1, 0}, {0, -1, 6}, {0, 1, 1},
                {0, 0, 0},  {2, 0, 0},  {1, 5, 0},  {-1, -7, 0}};
    for (const auto& c : kMap) {
        Task task(reinterpret_cast<CPedGroup*>(g_group.b),
                  reinterpret_cast<CPed*>(g_leader.b), c.row, c.col,
                  -1.0f);
        CHECK(task.GetTaskType() == 913);
        CHECK(task.m_vOffset.x == c.index * 2.0f);
        CHECK(task.m_vOffset.y == c.index * 2.0f + 1.0f);
        CHECK(task.m_vOffset.z == 0.0f);
        CHECK(task.m_iMoveState == 4);
        CHECK(task.m_fMaxDistanceToLeader == -1.0f);
    }
    CHECK(g_registerCalls == 12);
    CHECK(g_cleanUpCalls == 12);
    {
        Task task(nullptr, nullptr, CVector{5, 6, 7}, 9.0f);
        CHECK(task.m_vOffset.x == 5 && task.m_vOffset.z == 7);
        CHECK(g_registerCalls == 12); // null leader: no register
    }
    CHECK(g_cleanUpCalls == 12);

    // Clone resets move state, copies the rest.
    ResetFakes();
    SetupWorld();
    {
        auto* task = MakeTask(7.5f);
        task->m_iMoveState = 99;
        auto* clone = static_cast<Task*>(task->Clone());
        CHECK(g_allocSizes.back() == 0x40);
        CHECK(clone->m_iMoveState == 4);
        CHECK(clone->m_vOffset.y == 2 && clone->m_vOffset.z == 3);
        CHECK(clone->m_fMaxDistanceToLeader == 7.5f);
        CHECK(clone->m_pLeader == task->m_pLeader);
        delete clone;
        delete task;
    }

    // CreateNextSubTask dispatch.
    ResetFakes();
    SetupWorld();
    {
        auto* task = MakeTask();
        g_subType = 202;
        CTask* next = task->CreateNextSubTask(Ped());
        CHECK(g_allocSizes.back() == 0x20);
        CHECK(Get<int32>(next, 0x1C) == 2000);
        CHECK(Get<uint16>(next, 0x18) == 0);
        FreeTask(next);
        for (int type : {203, 704, 709}) {
            g_subType = type;
            next = task->CreateNextSubTask(Ped());
            CHECK(g_allocSizes.back() == 0x70);
            CHECK(Get<void*>(next, 0x18) == g_leader.b);
            CHECK(Get<int32>(next, 0x20) == 50000);
            CHECK(Get<int32>(next, 0x24) == 1000);
            CHECK(Get<float>(next, 0x28) == 1.0f);
            CHECK(Get<float>(next, 0x2C) == 2.0f);
            CHECK(Get<float>(next, 0x30) == 0.0f);
            CHECK(Get<float>(next, 0x34) == 2.0f);
            CHECK(Get<int32>(next, 0x68) == 7);
            // Allocation garbage 0xAB: high nibble kept.
            CHECK(Get<uint8>(next, 0x6C) == 0xA2);
            CHECK(Get<float>(next, 0x58) == 1.0f);
            CHECK(Get<float>(next, 0x60) == 3.0f);
            FreeTask(next);
        }
        g_subType = 907;
        Put<int32>(g_leader.b, 0x550, 1);
        next = task->CreateNextSubTask(Ped());
        CHECK(g_allocSizes.back() == 0x28);
        CHECK(g_standStillTime == 500);
        FreeTask(next);
        Put<int32>(g_leader.b, 0x550, 2);
        next = task->CreateNextSubTask(Ped());
        CHECK(g_allocSizes.back() == 0x70); // seek
        FreeTask(next);
        Put<int32>(g_leader.b, 0x550, -1);
        next = task->CreateNextSubTask(Ped());
        CHECK(g_allocSizes.back() == 0x70); // unsigned > 1
        FreeTask(next);
        g_subType = 999;
        CHECK(task->CreateNextSubTask(Ped()) == nullptr);
        // 700 re-runs CreateFirstSubTask (ped on foot -> seek).
        g_subType = 700;
        next = task->CreateNextSubTask(Ped());
        CHECK(g_allocSizes.back() == 0x70);
        FreeTask(next);
        delete task;
    }

    // CreateSubTask dispatch.
    ResetFakes();
    SetupWorld();
    {
        auto* task = MakeTask();
        Put<void*>(g_leader.b, 0x708, g_leaderVehicle.b);
        Put<void*>(g_ped.b, 0x708, g_vehicle.b);
        CTask* sub = task->CreateSubTask(700, Ped());
        CHECK(g_allocSizes.back() == 0x70);
        CHECK(g_enterVehicle == g_leaderVehicle.b);
        FreeTask(sub);
        sub = task->CreateSubTask(704, Ped());
        CHECK(g_allocSizes.back() == 0x50);
        CHECK(g_leaveVehicle == g_vehicle.b && g_leaveFlagC);
        FreeTask(sub);
        sub = task->CreateSubTask(709, Ped());
        CHECK(g_allocSizes.back() == 0x78);
        CHECK(g_driveVehicle == g_vehicle.b);
        FreeTask(sub);
        sub = task->CreateSubTask(203, Ped());
        CHECK(g_allocSizes.back() == 0x28 && g_standStillTime == 500);
        FreeTask(sub);
        CHECK(task->CreateSubTask(1234, Ped()) == nullptr);

        // 902: random other ped, roll hits 20 -> face them.
        g_members[0] = g_member.b;
        g_members[1] = g_member.b;
        SeedFor([](const float* v) {
            int roll = static_cast<int>(v[1] * 50.0f);
            return roll == 20;
        }, 2);
        sub = task->CreateSubTask(902, Ped());
        CHECK(g_allocSizes.back() == 0x20);
        CHECK(g_normaliseCalls == 1);
        CHECK(g_headingArg == 107.0f); // (3+4) + 100 limit stub
        CHECK(g_headingRate == 0.5f && g_headingTol == 0.2f);
        FreeTask(sub);
        // 902: roll misses -> keep ped heading.
        SeedFor([](const float* v) {
            return static_cast<int>(v[1] * 50.0f) != 20;
        }, 2);
        sub = task->CreateSubTask(902, Ped());
        CHECK(g_headingArg == 1.25f);
        FreeTask(sub);
        // 902: picked self -> leader member; null -> heading.
        g_members[0] = g_members[1] = g_ped.b;
        g_leaderMember = nullptr;
        SeedFor([](const float*) { return true; }, 1);
        sub = task->CreateSubTask(902, Ped());
        CHECK(g_headingArg == 1.25f);
        FreeTask(sub);
        delete task;
    }

    // CreateFirstSubTask branches.
    ResetFakes();
    SetupWorld();
    {
        auto* task = MakeTask();
        CTask* sub = task->CreateFirstSubTask(Ped()); // on foot
        CHECK(g_allocSizes.back() == 0x70 && g_enterCarCalls == 0);
        FreeTask(sub);
        Put<uint8>(g_ped.b, 0x585, 1); // in vehicle, no vehicle ptr
        sub = task->CreateFirstSubTask(Ped());
        CHECK(g_allocSizes.back() == 0x70 && g_leaveCarCalls == 0);
        FreeTask(sub);
        Put<void*>(g_ped.b, 0x708, g_vehicle.b);
        sub = task->CreateFirstSubTask(Ped()); // leader on foot
        CHECK(g_allocSizes.back() == 0x50 && g_leaveCarCalls == 1);
        FreeTask(sub);
        Put<uint8>(g_leader.b, 0x585, 1);
        Put<void*>(g_leader.b, 0x708, g_leaderVehicle.b);
        sub = task->CreateFirstSubTask(Ped()); // different vehicle
        CHECK(g_allocSizes.back() == 0x50 && g_leaveCarCalls == 2);
        FreeTask(sub);
        Put<void*>(g_leader.b, 0x708, g_vehicle.b);
        sub = task->CreateFirstSubTask(Ped()); // same vehicle
        CHECK(g_allocSizes.back() == 0x78 && g_carDriveCalls == 1);
        FreeTask(sub);
        delete task;
    }

    // ControlSubTask: null leader / driving subtask.
    ResetFakes();
    SetupWorld();
    {
        Task task(nullptr, nullptr, CVector{0, 0, 0}, 5.0f);
        CHECK(task.ControlSubTask(Ped()) == nullptr);
    }
    {
        auto* task = MakeTask();
        g_subType = 709;
        CHECK(task->ControlSubTask(Ped()) ==
              reinterpret_cast<CTask*>(g_sub.b));
        delete task;
    }

    // ControlSubTask: leader on foot.
    ResetFakes();
    SetupWorld();
    {
        auto* task = MakeTask(20.0f); // leader 10 away, inside
        g_subType = 202;
        CTask* sub = task->ControlSubTask(Ped());
        CHECK(g_allocSizes.back() == 0x70); // seek
        FreeTask(sub);
        g_subType = 203;
        sub = task->ControlSubTask(Ped());
        CHECK(g_allocSizes.back() == 0x70);
        FreeTask(sub);
        g_subType = 999;
        CHECK(task->ControlSubTask(Ped()) ==
              reinterpret_cast<CTask*>(g_sub.b));
        task->m_fMaxDistanceToLeader = 5.0f; // outside
        g_subType = 202;
        CHECK(task->ControlSubTask(Ped()) ==
              reinterpret_cast<CTask*>(g_sub.b));
        task->m_fMaxDistanceToLeader = -20.0f; // squares same
        sub = task->ControlSubTask(Ped());
        CHECK(g_allocSizes.back() == 0x70);
        FreeTask(sub);
        // 700: abort ok -> CreateFirst (seek); abort fail -> keep.
        g_subType = 700;
        g_subAbort = true;
        sub = task->ControlSubTask(Ped());
        CHECK(g_allocSizes.back() == 0x70);
        FreeTask(sub);
        g_subAbort = false;
        CHECK(task->ControlSubTask(Ped()) ==
              reinterpret_cast<CTask*>(g_sub.b));
        delete task;
    }

    // ControlSubTask: leader in vehicle, seek subtask.
    ResetFakes();
    SetupWorld();
    {
        auto* task = MakeTask(20.0f);
        Put<uint8>(g_leader.b, 0x585, 1);
        Put<void*>(g_leader.b, 0x708, g_leaderVehicle.b);
        g_subType = 907;
        Put<float>(g_sub.b, 0x28, 9.0f);
        CHECK(task->ControlSubTask(Ped()) ==
              reinterpret_cast<CTask*>(g_sub.b));
        CHECK(Get<float>(g_sub.b, 0x28) == 2.0f); // bound radius
        CHECK(Get<uint8>(g_sub.b, 0x40) == 1);
        CHECK(Get<int32>(g_sub.b, 0x38) == 123456);
        CHECK(Get<int32>(g_sub.b, 0x3C) == 0);
        // Too far now: stand still once on stack, return pause.
        task->m_fMaxDistanceToLeader = 5.0f;
        CTask* sub = task->ControlSubTask(Ped());
        CHECK(g_allocSizes.back() == 0x20);
        CHECK(Get<int32>(sub, 0x1C) == 2000);
        CHECK(g_standStillTime == 0 && g_processPedCalls == 1);
        CHECK(g_standStillDtorCalls == 1);
        CHECK(g_events == "SPD");
        FreeTask(sub);
        // Abort refused -> keep seek.
        g_subAbort = false;
        CHECK(task->ControlSubTask(Ped()) ==
              reinterpret_cast<CTask*>(g_sub.b));
        // Max distance <= 0 gate.
        g_subAbort = true;
        task->m_fMaxDistanceToLeader = -1.0f;
        CHECK(task->ControlSubTask(Ped()) ==
              reinterpret_cast<CTask*>(g_sub.b));
        delete task;
    }

    // ControlSubTask: leader in vehicle, stand-still subtask.
    ResetFakes();
    SetupWorld();
    {
        auto* task = MakeTask(20.0f);
        Put<uint8>(g_leader.b, 0x585, 1);
        Put<void*>(g_leader.b, 0x708, g_leaderVehicle.b);
        g_subType = 203;
        // Inside bound radius (dist 10 > 2: outside) -> seek.
        CTask* sub = task->ControlSubTask(Ped());
        CHECK(g_allocSizes.back() == 0x70);
        FreeTask(sub);
        // Close to leader, seats free -> enter as passenger.
        SetPos(g_ped, 9, 0, 0);
        Put<uint8>(g_leaderVehicle.b, 0x5E8, 1);
        Put<uint8>(g_leaderVehicle.b, 0x5EC, 3);
        sub = task->ControlSubTask(Ped());
        CHECK(g_enterCarCalls == 1);
        CHECK(g_enterVehicle == g_leaderVehicle.b);
        FreeTask(sub);
        // Full -> keep.
        Put<uint8>(g_leaderVehicle.b, 0x5E8, 3);
        CHECK(task->ControlSubTask(Ped()) ==
              reinterpret_cast<CTask*>(g_sub.b));
        // In a group -> keep.
        Put<uint8>(g_leaderVehicle.b, 0x5E8, 1);
        g_pedsGroup = g_group.b;
        CHECK(task->ControlSubTask(Ped()) ==
              reinterpret_cast<CTask*>(g_sub.b));
        g_pedsGroup = nullptr;
        // Abort refused -> keep.
        g_subAbort = false;
        CHECK(task->ControlSubTask(Ped()) ==
              reinterpret_cast<CTask*>(g_sub.b));
        // Other subtask type -> keep.
        g_subAbort = true;
        g_subType = 999;
        CHECK(task->ControlSubTask(Ped()) ==
              reinterpret_cast<CTask*>(g_sub.b));
        delete task;
    }

    if (g_failures == 0)
        std::printf("all checks passed\n");
    return g_failures ? 1 : 0;
}
