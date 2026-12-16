// Host tests for CTaskSimpleCreateCarAndGetIn
// (source/game/Task/TaskSimpleCreateCarAndGetIn.cpp).
// Recording fakes for every external; stubs for
// already-reversed symbols are weak (attribute in front of
// the out-of-line definition), base / not-yet-reversed ones
// with weak inert stubs in collision_stubs.cpp are strong.
// No libc/libm/std:: or vtable/typeinfo stubs for this
// class; the base-class typeinfo is provided like the other
// task tests. Reversed != verified: these tests pin the
// behaviour read from the disassembly, not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>
#include <vector>

#include "game/Task/TaskSimpleCreateCarAndGetIn.h"

namespace {
struct Raw {
    alignas(8) char b[0x4000];
    Raw() { std::memset(b, 0, sizeof(b)); }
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

Raw g_ped, g_matrix, g_modelInfo, g_colModel, g_poolStorage;
uint8 g_poolFlags[16];
void* g_pool[4];
std::vector<int> g_events; // call order codes, see fakes
std::vector<std::size_t> g_allocSizes;
int g_deleteCalls = 0, g_baseCtorCalls = 0, g_baseDtorCalls = 0;
bool g_found = true;
CVector g_nodePos{10.0f, 20.0f, 30.0f};
CNodeAddress g_node{3, 7};
int g_findCalls = 0;
void* g_findSelf = nullptr;
CVector g_findPos{};
uint8 g_findType = 99;
float g_findRadius = 0;
bool g_findBools[5] = {};
CNodeAddress g_coorsNode{0, 0};
std::vector<bool> g_visibleResults;
struct SphereCall {
    void* camera;
    CVector centre;
    float radius;
};
std::vector<SphereCall> g_sphereCalls;
bool g_clearResult = true;
int g_clearCalls = 0;
CVector g_clearPos{};
float g_clearRadius = 0;
int32 g_clearMax = 0;
void* g_clearEntities = reinterpret_cast<void*>(1);
uint8 g_clearFlags[3] = {};
int g_standCtorCalls = 0, g_standProcessCalls = 0,
    g_standDtorCalls = 0;
int32 g_standDuration = -1;
bool g_standForever = true, g_standTillStopped = true;
float g_standDelta = 0;
void* g_standPed = nullptr;
int g_requestCalls = 0;
int32 g_requestModel = -1, g_requestFlags = -1;
int g_createCalls = 0;
int32 g_createModel = -1;
CVector g_createPos{};
uint8 g_createFlag = 99;
void* g_createResult = nullptr;
int g_setPedCtorCalls = 0, g_setPedProcessCalls = 0,
    g_setPedDtorCalls = 0;
void* g_setPedVehicle = nullptr;
void* g_setPedUtility = reinterpret_cast<void*>(1);
void* g_setPedPed = nullptr;
uint8 g_setPedByte30 = 99;
int g_cleanupCalls = 0;
void* g_cleanupVehicle = nullptr;
int g_removeCalls = 0;
void* g_removeSelf = nullptr;
int32 g_removeId = -1;
uint8 g_removeType = 99;

using Task = CTaskSimpleCreateCarAndGetIn;
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CVehicle* VehicleAt(int index) {
    return reinterpret_cast<CVehicle*>(g_poolStorage.b +
                                       index * 0xC68);
}
} // namespace

// --- globals (weak: already reversed) ---------------------------
extern "C" {
__attribute__((weak)) char thePathsStorage[0x100] asm("ThePaths");
__attribute__((weak)) char theCameraStorage[0x100] asm("TheCamera");
__attribute__((weak)) uint8 streamingInfoStorage[0x14 * 600]
    asm("_ZN10CStreaming16ms_aInfoForModelE");
__attribute__((weak)) void* modelInfoPtrsStorage[600]
    asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
__attribute__((weak)) uint32 timeStorage
    asm("_ZN6CTimer22m_snTimeInMillisecondsE") = 0;
__attribute__((weak)) void* vehiclePoolStorage
    asm("_ZN6CPools15ms_pVehiclePoolE") = nullptr;
__attribute__((weak)) char missionCleanUpStorage[0x100]
    asm("_ZN11CTheScripts14MissionCleanUpE");
char taskSimpleTypeInfo[32] asm("_ZTI11CTaskSimple");
} // extern "C"

namespace {
void ResetFakes() {
    g_events.clear();
    g_allocSizes.clear();
    g_sphereCalls.clear();
    g_visibleResults.clear();
    g_deleteCalls = g_baseCtorCalls = g_baseDtorCalls = 0;
    g_found = true;
    g_nodePos = {10.0f, 20.0f, 30.0f};
    g_node = {3, 7};
    g_findCalls = 0;
    g_findSelf = nullptr;
    g_clearResult = true;
    g_clearCalls = 0;
    g_standCtorCalls = g_standProcessCalls = g_standDtorCalls = 0;
    g_requestCalls = 0;
    g_createCalls = 0;
    g_createResult = VehicleAt(2);
    g_setPedCtorCalls = g_setPedProcessCalls = g_setPedDtorCalls = 0;
    g_setPedUtility = reinterpret_cast<void*>(1);
    g_setPedByte30 = 99;
    g_cleanupCalls = 0;
    g_removeCalls = 0;
    timeStorage = 0;
    for (Raw* r :
         {&g_ped, &g_matrix, &g_modelInfo, &g_colModel,
          &g_poolStorage})
        std::memset(r->b, 0, sizeof(r->b));
    std::memset(g_poolFlags, 0, sizeof(g_poolFlags));
    std::memset(streamingInfoStorage, 0,
                sizeof(streamingInfoStorage));
    std::memset(modelInfoPtrsStorage, 0,
                sizeof(modelInfoPtrsStorage));
    g_pool[0] = g_poolStorage.b;
    g_pool[1] = g_poolFlags;
    g_pool[2] = nullptr;
    g_pool[3] = nullptr;
    vehiclePoolStorage = g_pool;
    // Ped: matrix at +0x18 (pos +0x30), model index 7.
    Put<void*>(g_ped.b, 0x18, g_matrix.b);
    Put<CVector>(g_matrix.b, 0x30, {1.0f, 2.0f, 3.0f});
    Put<CVector>(g_ped.b, 0x8, {4.0f, 5.0f, 6.0f});
    Put<int16>(g_ped.b, 0x32, 7);
    modelInfoPtrsStorage[7] = g_modelInfo.b;
    Put<void*>(g_modelInfo.b, 0x30, g_colModel.b);
    Put<float>(g_colModel.b, 0x24, 1.5f);
}
void SetStatus(int32 model, uint8 status) {
    streamingInfoStorage[model * 0x14 + 0x10] = status;
}
} // namespace

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) CNodeAddress StubFindNode(
    void* self, CVector pos, uint8 type, float radius, bool a,
    bool b, bool c, bool d, bool e)
    asm("_ZN9CPathFind22FindNodeClosestToCoorsE7CVectorhfbbbbb");
__attribute__((weak)) CNodeAddress StubFindNode(
    void* self, CVector pos, uint8 type, float radius, bool a,
    bool b, bool c, bool d, bool e) {
    ++g_findCalls;
    g_findSelf = self;
    g_findPos = pos;
    g_findType = type;
    g_findRadius = radius;
    g_findBools[0] = a;
    g_findBools[1] = b;
    g_findBools[2] = c;
    g_findBools[3] = d;
    g_findBools[4] = e;
    return g_node;
}
__attribute__((weak)) CVector StubNodeCoors(void*, CNodeAddress node,
                                            bool* found)
    asm("_ZN9CPathFind22FindNodeCoorsForScriptE12CNodeAddressPb");
__attribute__((weak)) CVector StubNodeCoors(void*, CNodeAddress node,
                                            bool* found) {
    g_coorsNode = node;
    *found = g_found;
    return g_nodePos;
}
__attribute__((weak)) void StubStandStillCtor(void*, int32 duration,
                                              bool forever,
                                              bool tillStopped,
                                              float delta)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
__attribute__((weak)) void StubStandStillCtor(void*, int32 duration,
                                              bool forever,
                                              bool tillStopped,
                                              float delta) {
    ++g_standCtorCalls;
    g_events.push_back(1);
    g_standDuration = duration;
    g_standForever = forever;
    g_standTillStopped = tillStopped;
    g_standDelta = delta;
}
__attribute__((weak)) bool StubStandStillProcess(void*, void* ped)
    asm("_ZN21CTaskSimpleStandStill10ProcessPedEP4CPed");
__attribute__((weak)) bool StubStandStillProcess(void*, void* ped) {
    ++g_standProcessCalls;
    g_events.push_back(2);
    g_standPed = ped;
    return false;
}
__attribute__((weak)) void StubStandStillDtor(void*)
    asm("_ZN21CTaskSimpleStandStillD1Ev");
__attribute__((weak)) void StubStandStillDtor(void*) {
    ++g_standDtorCalls;
    g_events.push_back(3);
}
__attribute__((weak)) void* StubCreateCar(int32 model, CVector pos,
                                          uint8 flag)
    asm("_ZN8CCarCtrl18CreateCarForScriptEi7CVectorh");
__attribute__((weak)) void* StubCreateCar(int32 model, CVector pos,
                                          uint8 flag) {
    ++g_createCalls;
    g_events.push_back(4);
    g_createModel = model;
    g_createPos = pos;
    g_createFlag = flag;
    return g_createResult;
}
__attribute__((weak)) void StubRequestModel(int32 model, int32 flags)
    asm("_ZN10CStreaming12RequestModelEii");
__attribute__((weak)) void StubRequestModel(int32 model, int32 flags) {
    ++g_requestCalls;
    g_events.push_back(5);
    g_requestModel = model;
    g_requestFlags = flags;
}
__attribute__((weak)) bool StubIsSphereVisible(void* camera,
                                               const CVector& centre,
                                               float radius)
    asm("_ZN7CCamera15IsSphereVisibleERK7CVectorf");
__attribute__((weak)) bool StubIsSphereVisible(void* camera,
                                               const CVector& centre,
                                               float radius) {
    g_sphereCalls.push_back({camera, centre, radius});
    if (g_visibleResults.empty())
        return false;
    bool r = g_visibleResults.front();
    g_visibleResults.erase(g_visibleResults.begin());
    return r;
}
__attribute__((weak)) void StubCleanUpThisVehicle(void* vehicle)
    asm("_ZN11CTheScripts18CleanUpThisVehicleEP8CVehicle");
__attribute__((weak)) void StubCleanUpThisVehicle(void* vehicle) {
    ++g_cleanupCalls;
    g_events.push_back(6);
    g_cleanupVehicle = vehicle;
}
__attribute__((weak)) void StubRemoveEntity(void* self, int32 id,
                                           uint8 type)
    asm("_ZN15CMissionCleanup20RemoveEntityFromListEih");
__attribute__((weak)) void StubRemoveEntity(void* self, int32 id,
                                           uint8 type) {
    ++g_removeCalls;
    g_events.push_back(7);
    g_removeSelf = self;
    g_removeId = id;
    g_removeType = type;
}
__attribute__((weak)) void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
__attribute__((weak)) void StubStopTimer(void*, const void*) {}
__attribute__((weak)) void StubSerialize(void*)
    asm("_ZN5CTask9SerializeEv");
__attribute__((weak)) void StubSerialize(void*) {}
__attribute__((weak)) void* StubTaskNew(std::size_t size)
    asm("_ZN5CTasknwEm");
__attribute__((weak)) void* StubTaskNew(std::size_t size) {
    g_allocSizes.push_back(size);
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size); // poison: untouched bytes visible
    return p;
}
__attribute__((weak)) void StubTaskDelete(void* p)
    asm("_ZN5CTaskdlEPv");
__attribute__((weak)) void StubTaskDelete(void* p) {
    ++g_deleteCalls;
    std::free(p);
}
} // extern "C"

// --- strong stubs (base / not yet reversed) ---------------------
extern "C" {
void StubTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void StubTaskSimpleCtor(void* self) {
    ++g_baseCtorCalls;
    Put<void*>(self, 0x8, nullptr);
}
void StubTaskSimpleDtor(void*) asm("_ZN11CTaskSimpleD2Ev");
void StubTaskSimpleDtor(void*) { ++g_baseDtorCalls; }
void* StubGetSubTask(const void*)
    asm("_ZNK11CTaskSimple10GetSubTaskEv");
void* StubGetSubTask(const void*) { return nullptr; }
bool StubIsSimpleTask(const void*)
    asm("_ZNK11CTaskSimple12IsSimpleTaskEv");
bool StubIsSimpleTask(const void*) { return true; }
bool StubSetPedPosition(void*, void*)
    asm("_ZN11CTaskSimple14SetPedPositionEP4CPed");
bool StubSetPedPosition(void*, void*) { return false; }
void StubSetPedInCtor(void*, void* vehicle, void* utility)
    asm("_ZN30CTaskSimpleCarSetPedInAsDriverC1EP8CVehicle"
        "P28CTaskUtilityLineUpPedWithCar");
void StubSetPedInCtor(void*, void* vehicle, void* utility) {
    ++g_setPedCtorCalls;
    g_events.push_back(8);
    g_setPedVehicle = vehicle;
    g_setPedUtility = utility;
}
bool StubSetPedInProcess(void* self, void* ped)
    asm("_ZN30CTaskSimpleCarSetPedInAsDriver10ProcessPedEP4CPed");
bool StubSetPedInProcess(void* self, void* ped) {
    ++g_setPedProcessCalls;
    g_events.push_back(9);
    g_setPedPed = ped;
    g_setPedByte30 = Get<uint8>(self, 0x30);
    return true;
}
void StubSetPedInDtor(void*)
    asm("_ZN30CTaskSimpleCarSetPedInAsDriverD1Ev");
void StubSetPedInDtor(void*) {
    ++g_setPedDtorCalls;
    g_events.push_back(10);
}
bool StubIsPositionClear(const CVector& pos, float radius,
                         int32 maxEntities, void** entities,
                         uint8 a, uint8 b, uint8 c)
    asm("_ZN13CPedPlacement21IsPositionClearForPedERK7CVectorfi"
        "PP7CEntityhhh");
bool StubIsPositionClear(const CVector& pos, float radius,
                         int32 maxEntities, void** entities,
                         uint8 a, uint8 b, uint8 c) {
    ++g_clearCalls;
    g_clearPos = pos;
    g_clearRadius = radius;
    g_clearMax = maxEntities;
    g_clearEntities = entities;
    g_clearFlags[0] = a;
    g_clearFlags[1] = b;
    g_clearFlags[2] = c;
    return g_clearResult;
}
} // extern "C"

int main() {
    // Ctor / Clone / GetTaskType / MakeAbortable.
    ResetFakes();
    {
        Task* task = new Task(CVector{1.0f, 2.0f, 3.0f}, 411);
        assert(task->GetTaskType() == 832);
        assert(task->m_vPedPos.x == 1.0f &&
               task->m_vPedPos.y == 2.0f &&
               task->m_vPedPos.z == 3.0f);
        assert(task->m_iDesiredCarModel == 411);
        assert(task->m_pVehicle == nullptr);
        assert(task->m_pParent == nullptr);
        assert(task->m_timer.m_iStartTime == 0 &&
               task->m_timer.m_iDuration == 0 &&
               task->m_timer.m_bIsActive == 0 &&
               task->m_timer.m_bIsStopped == 0);
        for (int i = 0x28; i < 0x34; ++i) // m_vPos untouched
            assert(Get<uint8>(task, i) == 0xAB);
        assert(Get<uint8>(task, 0x3E) == 0xAB &&
               Get<uint8>(task, 0x3F) == 0xAB);
        assert(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x40);
        for (int32 priority : {0, 1, -1})
            assert(task->MakeAbortable(Ped(), priority, nullptr));
        // Clone copies only the ctor arguments.
        task->m_pVehicle = VehicleAt(1);
        task->m_vPos = {9.0f, 9.0f, 9.0f};
        task->m_timer.m_bIsActive = 1;
        task->m_timer.m_iStartTime = 42;
        Task* clone = static_cast<Task*>(task->Clone());
        assert(clone->m_iDesiredCarModel == 411 &&
               clone->m_vPedPos.x == 1.0f);
        assert(clone->m_pVehicle == nullptr);
        assert(clone->m_timer.m_bIsActive == 0 &&
               clone->m_timer.m_iStartTime == 0);
        for (int i = 0x28; i < 0x34; ++i)
            assert(Get<uint8>(clone, i) == 0xAB);
        assert(g_allocSizes.size() == 2 && g_allocSizes[1] == 0x40);
        delete clone;
        task->m_pVehicle = nullptr; // avoid cleanup on delete
        delete task;
        assert(g_deleteCalls == 2 && g_baseDtorCalls == 2);
        assert(g_cleanupCalls == 0);
    }

    // Dtor with a vehicle: cleanup + remove handle, pointer
    // left dangling (quirk).
    ResetFakes();
    {
        Task* task = new Task(CVector{}, 411);
        task->m_pVehicle = VehicleAt(2);
        g_poolFlags[2] = 0x5A;
        task->~Task();
        assert(g_cleanupCalls == 1 &&
               g_cleanupVehicle == VehicleAt(2));
        assert(g_removeCalls == 1 &&
               g_removeSelf == missionCleanUpStorage &&
               g_removeId == ((2 << 8) | 0x5A) &&
               g_removeType == 1);
        assert(task->m_pVehicle == VehicleAt(2));
        assert(g_baseDtorCalls == 1);
        CTask::operator delete(task);
    }

    // ProcessPed, node not found: timer arms for 2000 ms,
    // then expiry finishes; stopped re-arms the start.
    ResetFakes();
    {
        Task task(CVector{1.0f, 2.0f, 3.0f}, 411);
        g_found = false;
        timeStorage = 5000;
        assert(!task.ProcessPed(Ped()));
        assert(g_findCalls == 1 && g_findSelf == thePathsStorage);
        assert(g_findPos.x == 1.0f && g_findType == 0 &&
               g_findRadius == 999999.875f);
        assert(g_findBools[0] && g_findBools[1] &&
               !g_findBools[2] && !g_findBools[3] &&
               !g_findBools[4]);
        assert(g_coorsNode.Region == 3 && g_coorsNode.Index == 7);
        assert(task.m_timer.m_bIsActive == 1 &&
               task.m_timer.m_iStartTime == 5000 &&
               task.m_timer.m_iDuration == 2000);
        timeStorage = 6999;
        assert(!task.ProcessPed(Ped()));
        assert(task.m_timer.m_iStartTime == 5000); // not re-armed
        timeStorage = 7000; // start+duration <= now
        assert(task.ProcessPed(Ped()));
        // Stopped: start re-armed, duration preserved.
        task.m_timer.m_bIsStopped = 1;
        timeStorage = 9000;
        assert(!task.ProcessPed(Ped()));
        assert(task.m_timer.m_bIsStopped == 0 &&
               task.m_timer.m_iStartTime == 9000 &&
               task.m_timer.m_iDuration == 2000);
        // Inactive + stopped: arms, then clears stopped.
        task.m_timer.m_bIsActive = 0;
        task.m_timer.m_bIsStopped = 1;
        timeStorage = 20000;
        assert(!task.ProcessPed(Ped()));
        assert(task.m_timer.m_bIsActive == 1 &&
               task.m_timer.m_bIsStopped == 0 &&
               task.m_timer.m_iStartTime == 20000 &&
               task.m_timer.m_iDuration == 2000);
        // Unsigned expiry across wraparound.
        task.m_timer.m_iStartTime = -16;
        task.m_timer.m_iDuration = 0x20;
        timeStorage = 0x05;
        assert(!task.ProcessPed(Ped()));
        timeStorage = 0x10;
        assert(task.ProcessPed(Ped()));
        assert(g_standCtorCalls == 0 && g_createCalls == 0);
    }

    // Found, spawn position visible: finish, no stand-still.
    ResetFakes();
    {
        Task task(CVector{}, 411);
        task.m_timer.m_bIsActive = 1;
        g_visibleResults = {true};
        assert(task.ProcessPed(Ped()));
        assert(task.m_timer.m_bIsActive == 0);
        assert(task.m_vPos.x == 10.0f && task.m_vPos.y == 20.0f &&
               task.m_vPos.z == 30.0f);
        assert(g_sphereCalls.size() == 1 &&
               g_sphereCalls[0].camera == theCameraStorage &&
               g_sphereCalls[0].centre.x == 10.0f &&
               g_sphereCalls[0].radius == 3.0f);
        assert(g_standCtorCalls == 0 && g_clearCalls == 0);
    }

    // Found, ped visible (matrix position, col radius): finish.
    ResetFakes();
    {
        Task task(CVector{}, 411);
        g_visibleResults = {false, true};
        assert(task.ProcessPed(Ped()));
        assert(g_sphereCalls.size() == 2 &&
               g_sphereCalls[1].centre.x == 1.0f &&
               g_sphereCalls[1].centre.y == 2.0f &&
               g_sphereCalls[1].centre.z == 3.0f &&
               g_sphereCalls[1].radius == 1.5f);
        assert(g_clearCalls == 0 && g_standCtorCalls == 0);
    }

    // Found, ped position not clear (no matrix: ped+0x8).
    ResetFakes();
    {
        Task task(CVector{}, 411);
        Put<void*>(g_ped.b, 0x18, nullptr);
        g_visibleResults = {false, false};
        g_clearResult = false;
        assert(task.ProcessPed(Ped()));
        assert(g_sphereCalls[1].centre.x == 4.0f);
        assert(g_clearCalls == 1 && g_clearPos.x == 4.0f &&
               g_clearPos.y == 5.0f && g_clearRadius == 3.0f &&
               g_clearMax == -1 && g_clearEntities == nullptr &&
               g_clearFlags[0] == 1 && g_clearFlags[1] == 1 &&
               g_clearFlags[2] == 1);
        assert(g_standCtorCalls == 0 && g_createCalls == 0);
    }

    // Clear but model not loaded: stand still + request.
    ResetFakes();
    {
        Task task(CVector{}, 411);
        SetStatus(411, 2);
        assert(!task.ProcessPed(Ped()));
        assert(g_standCtorCalls == 1 && g_standDuration == 0 &&
               !g_standForever && !g_standTillStopped &&
               g_standDelta == 8.0f);
        assert(g_standProcessCalls == 1 && g_standPed == Ped());
        assert(g_requestCalls == 1 && g_requestModel == 411 &&
               g_requestFlags == 12);
        assert(g_createCalls == 0 && task.m_pVehicle == nullptr);
        assert(g_standDtorCalls == 1);
        assert((g_events == std::vector<int>{1, 2, 5, 3}));
    }

    // Loaded: create + set ped in; flags set keeps the task
    // unfinished, flags clear cleans up and finishes. The
    // second call skips visibility/clear/create.
    ResetFakes();
    {
        Task task(CVector{}, 411);
        SetStatus(411, 1);
        Put<uint32>(VehicleAt(2), 0x28, 0x40004);
        assert(!task.ProcessPed(Ped()));
        assert(g_createCalls == 1 && g_createModel == 411 &&
               g_createPos.x == 10.0f && g_createFlag == 1);
        assert(task.m_pVehicle == VehicleAt(2));
        assert(g_setPedCtorCalls == 1 &&
               g_setPedVehicle == VehicleAt(2) &&
               g_setPedUtility == nullptr);
        assert(g_setPedProcessCalls == 1 &&
               g_setPedPed == Ped() && g_setPedByte30 == 1);
        assert(g_setPedDtorCalls == 1);
        assert(g_cleanupCalls == 0);
        assert((g_events == std::vector<int>{1, 2, 4, 8, 9, 10, 3}));
        // Existing vehicle, flags now clear.
        ResetFakes();
        SetStatus(411, 1);
        task.m_pVehicle = VehicleAt(2);
        g_poolFlags[2] = 0x11;
        g_visibleResults = {true, true}; // must not be consulted
        assert(task.ProcessPed(Ped()));
        assert(g_sphereCalls.empty() && g_clearCalls == 0 &&
               g_createCalls == 0);
        assert(g_cleanupCalls == 1 &&
               g_cleanupVehicle == VehicleAt(2));
        assert(g_removeCalls == 1 &&
               g_removeId == ((2 << 8) | 0x11) &&
               g_removeType == 1);
        assert(task.m_pVehicle == nullptr);
        assert((g_events == std::vector<int>{1, 2, 6, 7, 3}));
    }

    // Existing vehicle but model unloaded again: request,
    // vehicle kept.
    ResetFakes();
    {
        Task task(CVector{}, 411);
        task.m_pVehicle = VehicleAt(1);
        SetStatus(411, 0);
        assert(!task.ProcessPed(Ped()));
        assert(g_requestCalls == 1 && g_createCalls == 0 &&
               g_cleanupCalls == 0);
        assert(task.m_pVehicle == VehicleAt(1));
        task.m_pVehicle = nullptr;
    }

    std::puts("test_task_simple_create_car_and_get_in OK");
    return 0;
}
