// Host tests for CTaskComplexWander
// (source/game/Task/TaskComplexWander.cpp). Recording fakes for
// every external; stubs for already-reversed symbols are weak
// (attribute in front), the rest are strong and live only here.
// No libc/libm/std::/global new/delete or vtable stubs (the
// subclass/subtask vtables are weak externs in the .cpp and stay
// null here, so those vtable pointers read as 0x10); the base
// class typeinfo is provided like the other task tests.
// Reversed != verified: these tests pin the behaviour read from
// the disassembly, not device behaviour.
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "game/Task/TaskComplexWander.h"

namespace {
struct Raw {
    alignas(8) char b[0x1000];
    Raw() { std::memset(b, 0, sizeof(b)); }
};
template <typename T>
void Put(void* p, int offset, T value) {
    std::memcpy(static_cast<char*>(p) + offset, &value,
                sizeof(T));
}
template <typename T>
T Get(const void* p, int offset) {
    T value;
    std::memcpy(&value, static_cast<const char*>(p) + offset,
                sizeof(T));
    return value;
}

Raw g_ped, g_matrix, g_intel, g_sub, g_entity, g_modelInfo,
    g_colModel, g_nodes;
void* g_subVtable[16];
int g_subType = 900;
bool g_subAbort = true;
int g_subAbortCalls = 0;
int g_subAbortPriority = -1;
int32 FakeSubType(const void*) { return g_subType; }
bool FakeSubAbort(const void*, void*, int32 priority,
                  const void*) {
    ++g_subAbortCalls;
    g_subAbortPriority = priority;
    return g_subAbort;
}

CVector g_target(10, 20, 5);
int g_takeWidthCalls = 0;
CNodeAddress g_takeWidthNode;
uint16 g_takeWidthArg = 0;
bool g_traffic = false, g_crosses = false;
int g_findNextCalls = 0;
uint8 g_findNextType = 0, g_findNextDir = 0;
CVector g_findNextPos;
CNodeAddress g_findNextSet{7, 8};
uint8 g_findNextDirOut = 0;
int g_sayCalls = 0;
uint16 g_sayPhrase = 0;
float g_sayVolume = 0;
int g_carDriveCalls = 0;
void* g_closestPed = nullptr;
void* g_closestVehicle = nullptr;
int g_closestPedCalls = 0;
bool g_closestPedOnce = false;

std::vector<std::size_t> g_allocSizes;
int g_runAnimCalls = 0, g_runAnimShortCalls = 0;
int32 g_runAnimGroup = -1, g_runAnimAnim = -1;
int32 g_runAnimType = -1;
const char* g_runAnimName = nullptr;
int g_sequenceCalls = 0;
std::vector<void*> g_sequenceTasks;
int g_standStillCalls = 0;
int32 g_standStillTime = -1;
int g_leaveCarCalls = 0;
void* g_leaveCarVehicle = nullptr;
int g_observeCalls = 0, g_crossRoadCalls = 0;
int32 g_headingTime = -1;
float g_heading = 0;

void ResetFakes() {
    g_subType = 900;
    g_subAbort = true;
    g_subAbortCalls = 0;
    g_subAbortPriority = -1;
    g_target = CVector(10, 20, 5);
    g_takeWidthCalls = 0;
    g_traffic = g_crosses = false;
    g_findNextCalls = 0;
    g_findNextSet = CNodeAddress(7, 8);
    g_sayCalls = 0;
    g_carDriveCalls = 0;
    g_closestPed = g_closestVehicle = nullptr;
    g_closestPedCalls = 0;
    g_closestPedOnce = false;
    g_allocSizes.clear();
    g_runAnimCalls = g_runAnimShortCalls = 0;
    g_sequenceCalls = 0;
    g_sequenceTasks.clear();
    g_standStillCalls = 0;
    g_leaveCarCalls = 0;
    g_observeCalls = g_crossRoadCalls = 0;
    std::memset(g_ped.b, 0, sizeof(g_ped.b));
    std::memset(g_matrix.b, 0, sizeof(g_matrix.b));
    std::memset(g_intel.b, 0, sizeof(g_intel.b));
    std::memset(g_sub.b, 0, sizeof(g_sub.b));
    std::memset(g_entity.b, 0, sizeof(g_entity.b));
    std::memset(g_nodes.b, 0, sizeof(g_nodes.b));
    for (void*& slot : g_subVtable)
        slot = nullptr;
    g_subVtable[5] = reinterpret_cast<void*>(&FakeSubType);
    g_subVtable[7] = reinterpret_cast<void*>(&FakeSubAbort);
    Put<void*>(g_sub.b, 0, g_subVtable);
    Put<void*>(g_ped.b, 0x18, g_matrix.b);
    Put<CVector>(g_matrix.b, 0x30, CVector(1, 2, 3));
    Put<void*>(g_ped.b, 0x538, g_intel.b);
    Put<void*>(g_ped.b, 0x708, g_entity.b); // vehicle ptr
    Put<int32>(g_ped.b, 0x630, 42);         // anim group
    Put<uint16>(g_ped.b, 0x30, 9);
    // Entity: model 3, position at +0x8, radius 1.
    Put<int16>(g_entity.b, 0x32, 3);
    Put<CVector>(g_entity.b, 0x8, CVector(0, 0, 0));
    Put<void*>(g_modelInfo.b, 0x30, g_colModel.b);
    Put<float>(g_colModel.b, 0x24, 1.0f);
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
void SetPedPos(CVector pos) {
    Put<CVector>(g_matrix.b, 0x30, pos);
}
void FreeRaw(void* p) { std::free(p); }
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");
int32 frameCounter asm("_ZN6CTimer14m_FrameCounterE") = 0;
int32 stuckCounter
    asm("_ZN16CPedIntelligence27ms_iStaticCounterStuckCountE") = 0;
void* modelInfoPtrs[64] asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
} // extern "C"
CPathFind ThePaths;

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) CVector StubTakeWidth(void*, CNodeAddress node,
                                            uint16 arg)
    asm("_ZN9CPathFind32TakeWidthIntoAccountForWanderingE12CNodeAddresst");
__attribute__((weak)) CVector StubTakeWidth(void*, CNodeAddress node,
                                            uint16 arg) {
    ++g_takeWidthCalls;
    g_takeWidthNode = node;
    g_takeWidthArg = arg;
    return g_target;
}
__attribute__((weak)) void StubFindNext(void*, uint8 type,
                                        CVector pos,
                                        CNodeAddress* from,
                                        CNodeAddress* to, uint8 dir,
                                        uint8* dirOut)
    asm("_ZN9CPathFind21FindNextNodeWanderingEh7CVectorP12CNodeAddressS2_hPh");
__attribute__((weak)) void StubFindNext(void*, uint8 type,
                                        CVector pos,
                                        CNodeAddress* from,
                                        CNodeAddress* to, uint8 dir,
                                        uint8* dirOut) {
    ++g_findNextCalls;
    g_findNextType = type;
    g_findNextPos = pos;
    g_findNextDir = dir;
    (void)from;
    *to = g_findNextSet;
    *dirOut = g_findNextDirOut;
}
__attribute__((weak)) bool StubTraffic(void*, CNodeAddress,
                                       CNodeAddress)
    asm("_ZN9CPathFind22TestForPedTrafficLightE12CNodeAddressS0_");
__attribute__((weak)) bool StubTraffic(void*, CNodeAddress,
                                       CNodeAddress) {
    return g_traffic;
}
__attribute__((weak)) bool StubCrosses(void*, CNodeAddress,
                                       CNodeAddress)
    asm("_ZN9CPathFind15TestCrossesRoadE12CNodeAddressS0_");
__attribute__((weak)) bool StubCrosses(void*, CNodeAddress,
                                       CNodeAddress) {
    return g_crosses;
}
__attribute__((weak)) float StubRadian(float x1, float y1, float,
                                       float)
    asm("_ZN8CGeneral27GetRadianAngleBetweenPointsEffff");
__attribute__((weak)) float StubRadian(float x1, float y1, float,
                                       float) {
    return x1 * 10 + y1;
}
__attribute__((weak)) float StubLimit(float angle)
    asm("_ZN8CGeneral16LimitRadianAngleEf");
__attribute__((weak)) float StubLimit(float angle) {
    return angle + 1000;
}
__attribute__((weak)) void StubSay(void*, uint16 phrase, uint32,
                                   float volume, uint8, uint8, uint8)
    asm("_ZN4CPed3SayEtjfhhh");
__attribute__((weak)) void StubSay(void*, uint16 phrase, uint32,
                                   float volume, uint8, uint8,
                                   uint8) {
    ++g_sayCalls;
    g_sayPhrase = phrase;
    g_sayVolume = volume;
}
__attribute__((weak)) void StubCarDrive(void*, void*, void*, bool)
    asm("_ZN19CTaskSimpleCarDriveC2EP8CVehicleP28CTaskUtilityLineUpPedWithCarb");
__attribute__((weak)) void StubCarDrive(void*, void*, void*, bool) {
    ++g_carDriveCalls;
}
} // extern "C"

// --- strong stubs (not reversed yet) ----------------------------
extern "C" {
void* StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* StubTaskNew(std::size_t size) {
    g_allocSizes.push_back(size);
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size); // expose uninitialised fields
    return p;
}
void StubTaskDelete(void* p) asm("_ZN5CTaskdlEPv");
void StubTaskDelete(void* p) { std::free(p); }
void StubTaskSimpleCtor(void*) asm("_ZN11CTaskSimpleC2Ev");
void StubTaskSimpleCtor(void*) {}
void StubTaskComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void StubTaskComplexCtor(void* self) {
    Put<void*>(self, 0x8, nullptr);
    Put<void*>(self, 0x10, nullptr);
}
void StubTaskComplexDtor(void*) asm("_ZN12CTaskComplexD2Ev");
void StubTaskComplexDtor(void*) {}
void* StubGetSubTask(const void*)
    asm("_ZNK12CTaskComplex10GetSubTaskEv");
void* StubGetSubTask(const void* self) {
    return Get<void*>(self, 0x10);
}
bool StubIsSimple(const void*)
    asm("_ZNK12CTaskComplex12IsSimpleTaskEv");
bool StubIsSimple(const void*) { return false; }
void StubSetSubTask(void* self, void* sub)
    asm("_ZN12CTaskComplex10SetSubTaskEP5CTask");
void StubSetSubTask(void* self, void* sub) {
    Put<void*>(self, 0x10, sub);
}
bool StubMakeAbortable(void*, void*, int32, const void*)
    asm("_ZN12CTaskComplex13MakeAbortableEP4CPediPK6CEvent");
bool StubMakeAbortable(void*, void*, int32, const void*) {
    return true;
}
void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
void StubSerialize(void*) asm("_ZN5CTask9SerializeEv");
void StubSerialize(void*) {}
void StubRunAnim(void*, int32 group, int32 anim, float, int32 type,
                 const char* name, bool)
    asm("_ZN18CTaskSimpleRunAnimC2E12AssocGroupId11AnimationIdfiPKcb");
void StubRunAnim(void*, int32 group, int32 anim, float, int32 type,
                 const char* name, bool) {
    ++g_runAnimCalls;
    g_runAnimGroup = group;
    g_runAnimAnim = anim;
    g_runAnimType = type;
    g_runAnimName = name;
}
void StubRunAnimShort(void*, int32 group, int32 anim, float, bool)
    asm("_ZN18CTaskSimpleRunAnimC1E12AssocGroupId11AnimationIdfb");
void StubRunAnimShort(void*, int32 group, int32 anim, float, bool) {
    ++g_runAnimShortCalls;
    g_runAnimGroup = group;
    g_runAnimAnim = anim;
}
void StubSequenceCtor(void*) asm("_ZN20CTaskComplexSequenceC1Ev");
void StubSequenceCtor(void*) { ++g_sequenceCalls; }
void StubSequenceAdd(void*, void* task)
    asm("_ZN20CTaskComplexSequence7AddTaskEP5CTask");
void StubSequenceAdd(void*, void* task) {
    g_sequenceTasks.push_back(task);
}
void StubStandStill(void*, int32 time, bool, bool, float)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
void StubStandStill(void*, int32 time, bool, bool, float) {
    ++g_standStillCalls;
    g_standStillTime = time;
}
void StubLeaveCar(void*, void* vehicle, int32, int32, bool, bool)
    asm("_ZN20CTaskComplexLeaveCarC1EP8CVehicleiibb");
void StubLeaveCar(void*, void* vehicle, int32, int32, bool, bool) {
    ++g_leaveCarCalls;
    g_leaveCarVehicle = vehicle;
}
void StubObserve(void*, int32 time, float heading)
    asm("_ZN49CTaskComplexObserveTrafficLightsAndAchieveHeadingC1Eif");
void StubObserve(void*, int32 time, float heading) {
    ++g_observeCalls;
    g_headingTime = time;
    g_heading = heading;
}
void StubCrossRoad(void*, int32 time, float heading)
    asm("_ZN42CTaskComplexCrossRoadLookAndAchieveHeadingC1Eif");
void StubCrossRoad(void*, int32 time, float heading) {
    ++g_crossRoadCalls;
    g_headingTime = time;
    g_heading = heading;
}
void* StubClosestPed(const void*)
    asm("_ZNK11CPedScanner20GetClosestPedInRangeEv");
void* StubClosestPed(const void*) {
    ++g_closestPedCalls;
    if (g_closestPedOnce && g_closestPedCalls > 1)
        return nullptr;
    return g_closestPed;
}
void* StubClosestVehicle(const void*)
    asm("_ZNK15CVehicleScanner24GetClosestVehicleInRangeEv");
void* StubClosestVehicle(const void*) { return g_closestVehicle; }
} // extern "C"

namespace {
struct TestWander : CTaskComplexWander {
    int scanStuffCalls = 0;
    int updateDirCalls = 0;
    int updatePathCalls = 0;
    int createFirstCalls = 0;
    bool fakeUpdateDir = true;
    bool fakeUpdatePath = true;
    bool fakeCreateFirst = false;
    CTask* firstSentinel = nullptr;
    // Fake UpdatePathNodes behaviour:
    CNodeAddress setLast{1, 1};
    CNodeAddress setNext{2, 2};
    uint8 setDirOut = 0;
    bool dirOutFromArg = true;

    TestWander(int32 move = 4, uint8 dir = 1, bool sensibly = true,
               float radius = 0.5f)
        : CTaskComplexWander(move, dir, sensibly, radius) {}
    CTask* Clone() const override { return nullptr; }
    int32 GetWanderType() const override { return 0; }
    void ScanForStuff(CPed*) override { ++scanStuffCalls; }
    void UpdateDir(const CPed* ped) override {
        if (fakeUpdateDir) {
            ++updateDirCalls;
            return;
        }
        CTaskComplexWander::UpdateDir(ped);
    }
    void UpdatePathNodes(const CPed* ped, uint8 dir,
                         CNodeAddress& last, CNodeAddress& next,
                         uint8& dirOut) override {
        if (!fakeUpdatePath) {
            CTaskComplexWander::UpdatePathNodes(ped, dir, last,
                                                next, dirOut);
            return;
        }
        ++updatePathCalls;
        last = setLast;
        next = setNext;
        dirOut = dirOutFromArg ? dir : setDirOut;
    }
    CTask* CreateFirstSubTask(CPed* ped) override {
        if (fakeCreateFirst) {
            ++createFirstCalls;
            return firstSentinel;
        }
        return CTaskComplexWander::CreateFirstSubTask(ped);
    }
};
void SetSub(TestWander& task, int type) {
    g_subType = type;
    task.m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
}
} // namespace

int main() {
    modelInfoPtrs[3] = g_modelInfo.b;
    ResetFakes();
    std::memset(&ThePaths, 0, sizeof(ThePaths));
    assert(CTaskComplexWander::ms_fTargetRadius == 0.5f);
    assert(CTaskComplexWander::ms_iTrafficLightWaitTime == 2000);
    assert(CTaskComplexWander::ms_iCrossRoadLookTime == 2000);
    assert(CTaskComplexWander::ms_fBlockedNodeDistance == 3.0f);

    // Ctor / GetTaskType / SetDir / ContinueFrom / ValidNodes
    {
        ResetFakes();
        TestWander task(6, 3, true, 2.5f);
        assert(task.GetTaskType() == 912);
        assert(task.m_iMoveState == 6 && task.m_iDir == 3);
        assert(task.m_targetRadius == 2.5f);
        assert(task.m_LastNode.Region == 0xFFFF);
        assert(task.m_NextNode.Region == 0xFFFF);
        assert(task.m_lastUpdateDirFrameCount == 0);
        assert(task.m_bWanderSensibly == 1 && !task.m_bNewDir &&
               !task.m_bNewNodes && !task.m_bAllNodesBlocked);
        assert(!task.ValidNodes());
        task.m_LastNode = CNodeAddress(1, 1);
        task.m_NextNode = CNodeAddress(1, 1);
        assert(!task.ValidNodes());
        task.m_NextNode = CNodeAddress(1, 2);
        assert(task.ValidNodes());

        task.SetDir(3);
        assert(!task.m_bNewDir);
        task.SetDir(256 + 3); // quirk: full-int compare
        assert(task.m_bNewDir && task.m_iDir == 3);
        task.m_bNewDir = 0;
        task.SetDir(7);
        assert(task.m_bNewDir && task.m_iDir == 7);

        TestWander other(4, 5, true);
        other.m_LastNode = CNodeAddress(1, 1);
        other.m_NextNode = CNodeAddress(1, 2);
        task.ContinueFrom(other); // same nodes: no-op
        assert(!task.m_bNewNodes && task.m_iDir == 7);
        other.m_NextNode = CNodeAddress(2, 2);
        task.ContinueFrom(other);
        assert(task.m_bNewNodes && task.m_iDir == 5);
        assert(task.m_NextNode == CNodeAddress(2, 2));
    }

    // GetWanderTaskByPedType: subclass sizes, dir from rand(),
    // untouched gaps keep the 0xAB allocation fill.
    {
        struct Case {
            int32 type;
            std::size_t size;
        };
        for (Case c : {Case{6, 0x70}, Case{18, 0x38},
                       Case{20, 0x48}, Case{22, 0x48},
                       Case{0, 0x48}, Case{8, 0x48},
                       Case{-1, 0x48}}) {
            ResetFakes();
            std::srand(1234);
            const int32 expectDir = static_cast<int32>(
                static_cast<float>(std::rand() & 0xFFFF) *
                1.52587890625e-05f * 8.0f);
            std::srand(1234);
            CTaskComplexWander* task =
                CTaskComplexWander::GetWanderTaskByPedType(c.type);
            assert(g_allocSizes.size() == 1 &&
                   g_allocSizes[0] == c.size);
            assert(task->m_iMoveState == 4);
            assert(task->m_iDir == expectDir);
            assert(task->m_targetRadius == 0.5f);
            assert(task->m_LastNode.Region == 0xFFFF);
            assert(task->m_LastNode.Index == 0xABAB); // quirk
            assert(task->m_lastUpdateDirFrameCount == 0);
            assert(Get<uint8>(task, 0x30) == 0xA1);
            // Weak vtable unresolved on host: null + 0x10.
            assert(Get<void*>(task, 0) ==
                   reinterpret_cast<void*>(0x10));
            if (c.type == 20 || c.type == 0) {
                assert(Get<uint8>(task, 0x34) == 0);
                assert(Get<uint8>(task, 0x3E) == 0xAB); // gap
                assert(Get<uint8>(task, 0x44) == 0xAB); // gap
            }
            if (c.type == 22) {
                assert(Get<uint8>(task, 0x3E) == 0xAB);
                assert(Get<uint8>(task, 0x47) == 0);
            }
            if (c.type == 6) {
                assert(Get<uint8>(task, 0x38) == 0);
                assert(Get<uint8>(task, 0x4A) == 0xAB); // gap
                assert(Get<uint8>(task, 0x54) == 0xAB); // gap
                assert(Get<uint8>(task, 0x6A) == 0xAB); // gap
            }
            FreeRaw(task);
        }
        // Ped overload reads the type at ped+0x720.
        ResetFakes();
        Put<int32>(g_ped.b, 0x720, 6);
        CTaskComplexWander* task =
            CTaskComplexWander::GetWanderTaskByPedType(*Ped());
        assert(g_allocSizes[0] == 0x70);
        FreeRaw(task);
    }

    // ComputeTargetPos / ComputeTargetHeading
    {
        ResetFakes();
        TestWander task;
        task.m_NextNode = CNodeAddress(4, 5);
        CVector target;
        task.ComputeTargetPos(Ped(), target, CNodeAddress(4, 5));
        assert(target.x == 10 && target.y == 20 && target.z == 6);
        assert(g_takeWidthArg == 9);
        // dx=9, dy=18 -> 9*10+18+1000
        assert(task.ComputeTargetHeading(Ped()) == 1108.0f);
    }

    // CreateSubTask: every type + default
    {
        ResetFakes();
        TestWander task(6, 1, true, 2.5f);
        task.m_NextNode = CNodeAddress(4, 5);
        CTask* sub = task.CreateSubTask(Ped(), 225);
        assert(g_observeCalls == 1 && g_headingTime == 2000);
        assert(g_heading == 1108.0f && g_allocSizes[0] == 0x20);
        FreeRaw(sub);
        sub = task.CreateSubTask(Ped(), 227);
        assert(g_crossRoadCalls == 1 && g_headingTime == 2000);
        FreeRaw(sub);
        sub = task.CreateSubTask(Ped(), 421);
        assert(g_runAnimCalls == 1 && g_runAnimGroup == 0 &&
               g_runAnimAnim == 135 && g_runAnimType == 421);
        assert(std::strcmp(g_runAnimName, "ScratchHead") == 0);
        FreeRaw(sub);
        sub = task.CreateSubTask(Ped(), 704);
        assert(g_leaveCarCalls == 1 &&
               g_leaveCarVehicle == g_entity.b);
        FreeRaw(sub);
        sub = task.CreateSubTask(Ped(), 719);
        assert(g_carDriveCalls == 1);
        assert(Get<int32>(sub, 0x74) == 2000);
        assert(Get<void*>(sub, 0x78) == nullptr);
        assert(Get<uint16>(sub, 0x80) == 0);
        assert(Get<uint8>(sub, 0x82) == 0xAB); // quirk gap
        FreeRaw(sub);
        sub = task.CreateSubTask(Ped(), 900);
        assert(Get<int32>(sub, 0x10) == 6);
        assert(Get<CVector>(sub, 0x14).z == 6);
        assert(Get<float>(sub, 0x20) == 2.5f);
        assert(Get<uint8>(sub, 0x24) == 0x80);
        assert(Get<uint8>(sub, 0x25) == 0xA0);
        FreeRaw(sub);
        assert(task.CreateSubTask(Ped(), 123) == nullptr);
    }

    // CreateFirstSubTask
    {
        ResetFakes();
        TestWander task;
        Put<uint8>(g_ped.b, 0x585, 1); // in vehicle
        CTask* sub = task.CreateFirstSubTask(Ped());
        assert(g_leaveCarCalls == 1 && task.updateDirCalls == 0);
        FreeRaw(sub);
        Put<uint8>(g_ped.b, 0x585, 0);
        sub = task.CreateFirstSubTask(Ped());
        assert(task.updateDirCalls == 1 &&
               task.updatePathCalls == 1);
        assert(task.m_LastNode == CNodeAddress(1, 1));
        assert(task.m_NextNode == CNodeAddress(2, 2));
        assert(Get<int32>(sub, 0x10) == 4); // go to point
        FreeRaw(sub);
    }

    // CreateNextSubTask
    {
        ResetFakes();
        TestWander task;
        task.fakeCreateFirst = true;
        task.firstSentinel = reinterpret_cast<CTask*>(g_sub.b);
        SetSub(task, 225);
        CTask* sub = task.CreateNextSubTask(Ped());
        assert(Get<CVector>(sub, 0x14).x == 10); // go to point
        FreeRaw(sub);

        SetSub(task, 421);
        task.m_iDir = 255;
        sub = task.CreateNextSubTask(Ped());
        assert(task.m_iDir == 0 && !task.m_bNewDir); // wrap
        FreeRaw(sub);
        task.setNext = CNodeAddress(0xFFFF, 2);
        sub = task.CreateNextSubTask(Ped());
        assert(g_runAnimCalls == 1); // invalid nodes: scratch
        FreeRaw(sub);
        task.setNext = CNodeAddress(2, 2);

        SetSub(task, 704);
        Put<uint8>(g_ped.b, 0x585, 1);
        sub = task.CreateNextSubTask(Ped());
        assert(g_carDriveCalls == 1);
        FreeRaw(sub);
        Put<uint8>(g_ped.b, 0x585, 0);
        assert(task.CreateNextSubTask(Ped()) == task.firstSentinel);
        SetSub(task, 719);
        assert(task.CreateNextSubTask(Ped()) == task.firstSentinel);
        SetSub(task, 123);
        assert(task.CreateNextSubTask(Ped()) == nullptr);

        // 900 + all nodes blocked: clear flag, scratch head.
        SetSub(task, 900);
        task.m_bAllNodesBlocked = 1;
        sub = task.CreateNextSubTask(Ped());
        assert(!task.m_bAllNodesBlocked && g_runAnimCalls == 2);
        FreeRaw(sub);

        // 900 + last == next: 4-task sequence.
        task.setLast = task.setNext = CNodeAddress(3, 3);
        sub = task.CreateNextSubTask(Ped());
        assert(g_sequenceCalls == 1 &&
               g_sequenceTasks.size() == 4);
        assert(g_standStillCalls == 1 && g_standStillTime == 500);
        // (group 42 / anim 4 records are overwritten by the
        // scratch-head RunAnim that follows in the sequence)
        assert(g_runAnimShortCalls == 1);
        for (void* t : g_sequenceTasks)
            FreeRaw(t);
        FreeRaw(sub);
        task.setLast = CNodeAddress(1, 1);
        task.setNext = CNodeAddress(2, 2);

        // 900 + traffic light / crosses road / plain go to.
        g_traffic = true;
        sub = task.CreateNextSubTask(Ped());
        assert(g_observeCalls == 1);
        FreeRaw(sub);
        g_traffic = false;
        g_crosses = true;
        sub = task.CreateNextSubTask(Ped());
        assert(g_crossRoadCalls == 1);
        FreeRaw(sub);
        g_crosses = false;
        task.m_bWanderSensibly = 0;
        g_traffic = true;
        sub = task.CreateNextSubTask(Ped());
        assert(g_observeCalls == 1); // sensibly off: go to point
        assert(Get<CVector>(sub, 0x14).x == 10);
        FreeRaw(sub);
        task.m_bWanderSensibly = 1;
        g_traffic = false;
        task.setNext = CNodeAddress(0xFFFF, 2);
        sub = task.CreateNextSubTask(Ped());
        assert(g_runAnimCalls == 4); // invalid: scratch via 421
        FreeRaw(sub);
    }

    // ControlSubTask
    {
        ResetFakes();
        TestWander task;
        task.fakeCreateFirst = true;
        task.firstSentinel = reinterpret_cast<CTask*>(g_entity.b);
        SetSub(task, 704);
        assert(task.ControlSubTask(Ped()) == task.m_pSubTask);
        SetSub(task, 719);
        assert(task.ControlSubTask(Ped()) == task.m_pSubTask);
        assert(task.scanStuffCalls == 0);

        // NewDir + go-to-point: reset nodes, first subtask.
        SetSub(task, 900);
        task.m_bNewDir = 1;
        task.m_LastNode = CNodeAddress(1, 1);
        task.m_NextNode = CNodeAddress(2, 2);
        assert(task.ControlSubTask(Ped()) == task.firstSentinel);
        assert(!task.m_bNewDir);
        assert(task.m_LastNode.Region == 0xFFFF &&
               task.m_LastNode.Index == 1);
        assert(task.m_NextNode.Region == 0xFFFF);

        // NewNodes + go-to-point: retarget, radius forced 0.5.
        task.m_bNewNodes = 1;
        task.m_NextNode = CNodeAddress(2, 2);
        Put<CVector>(g_sub.b, 0x14, CVector(0, 0, 0));
        Put<float>(g_sub.b, 0x20, 9.0f);
        Put<uint8>(g_sub.b, 0x24, 0xAB);
        Put<int32>(g_intel.b, 0x414, 0);
        stuckCounter = 10;
        assert(task.ControlSubTask(Ped()) == task.m_pSubTask);
        assert(!task.m_bNewNodes && task.scanStuffCalls == 0);
        assert(Get<CVector>(g_sub.b, 0x14).z == 6);
        assert(Get<float>(g_sub.b, 0x20) == 0.5f);
        assert(Get<uint8>(g_sub.b, 0x24) == 0xA0);
        assert(Get<int32>(g_sub.b, 0x10) == 4); // move state
        assert(g_sayCalls == 1 && g_sayPhrase == 45 &&
               g_sayVolume == 0.1f);

        // NewNodes with identical target: flag byte untouched.
        task.m_bNewNodes = 1;
        Put<uint8>(g_sub.b, 0x24, 0xAB);
        task.ControlSubTask(Ped());
        assert(Get<uint8>(g_sub.b, 0x24) == 0xAB);

        // Plain path: scan stuff, move state > 4 stays silent,
        // stuck counter exceeded + abortable -> scratch head.
        task.m_iMoveState = 6;
        task.m_NextNode.Region = 0xFFFF; // blocked scan exits
        Put<int32>(g_intel.b, 0x414, 11);
        CTask* sub = task.ControlSubTask(Ped());
        assert(task.scanStuffCalls == 1 && g_sayCalls == 2);
        assert(g_subAbortCalls == 1 && g_subAbortPriority == 1);
        assert(g_runAnimCalls == 1);
        FreeRaw(sub);
        g_subAbort = false;
        assert(task.ControlSubTask(Ped()) == task.m_pSubTask);
    }

    // ScanForBlockedNode overloads + ScanForBlockedNodes
    {
        ResetFakes();
        TestWander task;
        SetPedPos(CVector(0, 0, 0));
        assert(modelInfoPtrs[3] == g_modelInfo.b);
        assert(Get<void*>(g_modelInfo.b, 0x30) == g_colModel.b);
        assert(Get<int16>(g_entity.b, 0x32) == 3);
        // Entity at origin, radius 1: strict < (1+1)^2.
        assert(task.ScanForBlockedNode(
            CVector(1, 0, 0),
            reinterpret_cast<CEntity*>(g_entity.b)));
        assert(!task.ScanForBlockedNode(
            CVector(2, 0, 0),
            reinterpret_cast<CEntity*>(g_entity.b)));
        assert(!task.ScanForBlockedNode(CVector(0, 0, 0),
                                        nullptr));
        // Node overload: target 10,20 is beyond 3 of the ped.
        assert(!task.ScanForBlockedNode(Ped(),
                                        CNodeAddress(1, 1)));
        assert(g_closestPedCalls == 0);
        g_target = CVector(1, 0, 0);
        g_closestPed = g_entity.b;
        assert(task.ScanForBlockedNode(Ped(), CNodeAddress(1, 1)));
        g_closestPed = nullptr;
        g_closestVehicle = g_entity.b;
        assert(task.ScanForBlockedNode(Ped(), CNodeAddress(1, 1)));
        g_closestVehicle = nullptr;
        assert(!task.ScanForBlockedNode(Ped(),
                                        CNodeAddress(1, 1)));

        // Blocked next node, probe still blocked: flag set,
        // members untouched by the probe.
        SetSub(task, 900);
        task.m_LastNode = CNodeAddress(1, 1);
        task.m_NextNode = CNodeAddress(2, 2);
        g_closestPed = g_entity.b;
        task.setLast = CNodeAddress(2, 2);
        task.setNext = CNodeAddress(9, 9);
        task.ScanForBlockedNodes(Ped());
        assert(task.m_bAllNodesBlocked);
        assert(g_subAbortCalls == 1 && g_subAbortPriority == 0);
        assert(task.m_NextNode == CNodeAddress(2, 2));

        // Probe unblocked and next != last: flag stays clear.
        // The closest ped is reported only for the first scan.
        task.m_bAllNodesBlocked = 0;
        g_closestPedOnce = true;
        g_closestPedCalls = 0;
        task.setNext = CNodeAddress(9, 9);
        task.ScanForBlockedNodes(Ped());
        assert(!task.m_bAllNodesBlocked);
        // Probe unblocked but next == last: flag set.
        g_closestPedCalls = 0;
        task.setNext = CNodeAddress(1, 1); // == m_LastNode
        task.ScanForBlockedNodes(Ped());
        assert(task.m_bAllNodesBlocked);
    }

    // UpdateDir (real body, fake UpdatePathNodes)
    {
        ResetFakes();
        std::memset(&ThePaths, 0, sizeof(ThePaths));
        TestWander task(4, 1, true);
        task.fakeUpdateDir = false;
        task.m_NextNode = CNodeAddress(2, 3);
        // No nodes for the region yet.
        frameCounter = 95;
        task.UpdateDir(Ped());
        assert(task.updatePathCalls == 0);
        ThePaths.pNodes[2] =
            reinterpret_cast<CPathNode*>(g_nodes.b);
        Put<uint16>(g_nodes.b + 3 * 0x28, 0x20, 2); // links < 3
        task.UpdateDir(Ped());
        assert(task.updatePathCalls == 0);
        Put<uint16>(g_nodes.b + 3 * 0x28, 0x20, 0x13);
        Put<uint16>(g_ped.b, 0x30, 0);
        // seed 95*3=285, roll 85 -> delta 2, dir 1 -> 3.
        task.UpdateDir(Ped());
        assert(task.updatePathCalls == 1 && task.m_iDir == 3);
        assert(task.m_lastUpdateDirFrameCount == 95);
        assert(!task.m_bNewDir);
        // Same frame: no-op.
        task.UpdateDir(Ped());
        assert(task.updatePathCalls == 1);
        // roll 0 (frame 100): frame recorded, dir unchanged.
        frameCounter = 100;
        task.UpdateDir(Ped());
        assert(task.m_lastUpdateDirFrameCount == 100 &&
               task.m_iDir == 3 && task.updatePathCalls == 1);
        // roll 95 (frame 65): delta 6, dir 3 -> 1, but the
        // reported dirOut is 4 away: rejected.
        frameCounter = 65;
        task.dirOutFromArg = false;
        task.setDirOut = 7; // |7-3| = 4 -> reject
        task.UpdateDir(Ped());
        assert(task.m_iDir == 3);
        task.setDirOut = 6; // |6-3| = 3 -> accept
        frameCounter = 66;  // seed 198, roll 98 -> delta 6
        task.UpdateDir(Ped());
        assert(task.m_iDir == 1);
        // Not sensibly: frame not recorded.
        task.m_bWanderSensibly = 0;
        frameCounter = 95;
        task.UpdateDir(Ped());
        assert(task.m_lastUpdateDirFrameCount == 66);
    }

    // UpdatePathNodes (real body)
    {
        ResetFakes();
        TestWander task;
        task.fakeUpdatePath = false;
        CNodeAddress last(1, 1), next(2, 2);
        uint8 dirOut = 0;
        g_findNextSet = CNodeAddress(7, 8);
        g_findNextDirOut = 5;
        task.UpdatePathNodes(Ped(), 6, last, next, dirOut);
        assert(last == CNodeAddress(2, 2));
        assert(next == CNodeAddress(7, 8) && dirOut == 5);
        assert(g_findNextCalls == 1 && g_findNextType == 1 &&
               g_findNextDir == 6);
        assert(g_findNextPos.x == 1 && g_findNextPos.z == 3);
    }

    std::printf("test_task_complex_wander OK\n");
    return 0;
}
