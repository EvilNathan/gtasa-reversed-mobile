// Host tests for CTaskComplexFollowLeaderAnyMeans
// (source/game/Task/TaskComplexFollowLeaderAnyMeans.cpp).
// Recording fakes for every external; stubs for
// already-reversed symbols are weak (attribute in front of
// the definition), the rest are strong (they also have weak
// inert stubs in tests/collision_stubs.cpp) and live only
// here. No libc/libm/std::/global new/delete stubs, and no
// stubs for this class's or the inline subtasks' vtables
// (those are weak externs in the .cpp and stay null here);
// the base class typeinfo is provided like the other task
// tests. Reversed != verified: these tests pin the behaviour
// read from the disassembly, not device behaviour.
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>
#include <vector>

#include "game/Task/TaskComplexFollowLeaderAnyMeans.h"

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

Raw g_ped, g_leader, g_group, g_sub, g_vehicle;
void* g_subVtable[16];
int g_subType = 999;
int32 FakeSubType(const void*) { return g_subType; }

std::vector<std::size_t> g_allocSizes;
int g_registerCalls = 0, g_cleanUpCalls = 0;
void* g_lastRegisterEntity = nullptr;
int g_standStillCalls = 0, g_standStillTime = -1;
bool g_standStillA = true, g_standStillB = true;
float g_standStillRadius = 0;
int g_carDriveCalls = 0;
void* g_driveVehicle = nullptr;
void* g_driveUtility = reinterpret_cast<void*>(1);
bool g_driveFlag = true;

void ResetFakes() {
    g_allocSizes.clear();
    g_registerCalls = g_cleanUpCalls = 0;
    g_lastRegisterEntity = nullptr;
    g_standStillCalls = 0;
    g_standStillTime = -1;
    g_standStillA = g_standStillB = true;
    g_standStillRadius = 0;
    g_carDriveCalls = 0;
    g_driveVehicle = nullptr;
    g_driveUtility = reinterpret_cast<void*>(1);
    g_driveFlag = true;
}

void SetupWorld() {
    g_ped.Clear();
    g_leader.Clear();
    g_group.Clear();
    g_sub.Clear();
    g_vehicle.Clear();
    Put<void*>(g_sub.b, 0, g_subVtable);
    Put<void*>(g_ped.b, 0x708, g_vehicle.b);
}

using Task = CTaskComplexFollowLeaderAnyMeans;
Task* MakeTask(CPed* leader) {
    auto* task = new Task(reinterpret_cast<CPedGroup*>(g_group.b),
                          leader, CVector{1, 2, 3});
    task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
    return task;
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CPed* Leader() { return reinterpret_cast<CPed*>(g_leader.b); }
void SetInVehicle(Raw& ped, bool in) {
    Put<uint8>(ped.b, 0x585, in ? 1 : 0);
}
void FreeRaw(void* p) { std::free(p); }
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void StubRegister(void* entity, void**)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
__attribute__((weak)) void StubRegister(void* entity, void**) {
    ++g_registerCalls;
    g_lastRegisterEntity = entity;
}
__attribute__((weak)) void StubCleanUp(void*, void**)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
__attribute__((weak)) void StubCleanUp(void*, void**) {
    ++g_cleanUpCalls;
}
__attribute__((weak)) void StubCarDriveC2(void*, void* vehicle,
                                          void* utility, bool flag)
    asm("_ZN19CTaskSimpleCarDriveC2EP8CVehicle"
        "P28CTaskUtilityLineUpPedWithCarb");
__attribute__((weak)) void StubCarDriveC2(void*, void* vehicle,
                                          void* utility, bool flag) {
    ++g_carDriveCalls;
    g_driveVehicle = vehicle;
    g_driveUtility = utility;
    g_driveFlag = flag;
}
// The real pool allocator ignores the size (the inline 922
// task is allocated 0x50 but written to +0x68); allocate
// slack here and poison it so untouched bytes are visible.
__attribute__((weak)) void* StubTaskNew(std::size_t size)
    asm("_ZN5CTasknwEm");
__attribute__((weak)) void* StubTaskNew(std::size_t size) {
    g_allocSizes.push_back(size);
    void* p = std::malloc(0x100);
    std::memset(p, 0xAB, 0x100);
    return p;
}
__attribute__((weak)) void StubTaskDelete(void* p)
    asm("_ZN5CTaskdlEPv");
__attribute__((weak)) void StubTaskDelete(void* p) {
    std::free(p);
}
} // extern "C"

// --- strong stubs (not reversed yet) ----------------------------
extern "C" {
void StubTaskComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void StubTaskComplexCtor(void* self) {
    Put<void*>(self, 0x8, nullptr);
    Put<void*>(self, 0x10, nullptr);
}
void StubTaskComplexDtor(void*) asm("_ZN12CTaskComplexD2Ev");
void StubTaskComplexDtor(void*) {}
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
void* StubComplexCreateNext(void*, void*)
    asm("_ZN12CTaskComplex17CreateNextSubTaskEP4CPed");
void* StubComplexCreateNext(void*, void*) { return nullptr; }
void* StubComplexCreateFirst(void*, void*)
    asm("_ZN12CTaskComplex18CreateFirstSubTaskEP4CPed");
void* StubComplexCreateFirst(void*, void*) { return nullptr; }
void* StubComplexControl(void*, void*)
    asm("_ZN12CTaskComplex14ControlSubTaskEP4CPed");
void* StubComplexControl(void*, void*) { return nullptr; }
void StubStopTimer(void*, const void*) asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
void StubSerialize(void*) asm("_ZN5CTask9SerializeEv");
void StubSerialize(void*) {}
void StubStandStill(void*, int32 time, bool a, bool b, float radius)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
void StubStandStill(void*, int32 time, bool a, bool b, float radius) {
    ++g_standStillCalls;
    g_standStillTime = time;
    g_standStillA = a;
    g_standStillB = b;
    g_standStillRadius = radius;
}
} // extern "C"

namespace {

void CheckFormationTask(CTask* task) {
    CHECK(task != nullptr);
    CHECK(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x40);
    CHECK(Get<void*>(task, 0x18) == g_group.b);
    CHECK(Get<void*>(task, 0x20) == g_leader.b);
    CHECK(Get<float>(task, 0x28) == 1.0f);
    CHECK(Get<float>(task, 0x2C) == 2.0f);
    CHECK(Get<float>(task, 0x30) == 3.0f);
    CHECK(Get<int32>(task, 0x34) == 4);
    CHECK(Get<float>(task, 0x38) == -1.0f);
    CHECK(Get<uint8>(task, 0x3C) == 0xAB); // pad untouched
}

void CheckSeekAnyMeansTask(CTask* task) {
    CHECK(task != nullptr);
    // Allocated 0x50, written to +0x68 (quirk).
    CHECK(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x50);
    CHECK(Get<void*>(task, 0x18) == g_leader.b);
    CHECK(Get<int32>(task, 0x20) == 1000);
    CHECK(Get<float>(task, 0x24) == 8.0f);
    CHECK(Get<uint64>(task, 0x28) == 0);
    CHECK(Get<uint16>(task, 0x30) == 0);
    CHECK(Get<uint8>(task, 0x32) == 0xAB); // untouched gap
    CHECK(Get<float>(task, 0x40) == 1.0f);
    CHECK(Get<float>(task, 0x44) == 2.0f);
    CHECK(Get<float>(task, 0x48) == 3.0f);
    CHECK(Get<uint8>(task, 0x4C) == 0xAB); // untouched gap
    CHECK(Get<int32>(task, 0x68) == 7);
}

} // namespace

int main() {
    for (int i = 0; i < 16; ++i)
        g_subVtable[i] = nullptr;
    g_subVtable[5] = reinterpret_cast<void*>(&FakeSubType);

    // Ctor: fields, registration, m_bUseAnyMeans untouched.
    ResetFakes();
    SetupWorld();
    {
        alignas(8) char buf[0x38];
        std::memset(buf, 0xAB, sizeof(buf));
        Task* task = ::new (buf) Task(
            reinterpret_cast<CPedGroup*>(g_group.b), Leader(),
            CVector{1, 2, 3});
        CHECK(task->GetTaskType() == 923);
        CHECK(task->m_pPedGroup ==
              reinterpret_cast<CPedGroup*>(g_group.b));
        CHECK(task->m_pLeader == Leader());
        CHECK(task->m_vOffset.x == 1 && task->m_vOffset.y == 2 &&
              task->m_vOffset.z == 3);
        CHECK(Get<uint8>(buf, 0x34) == 0xAB); // never written
        CHECK(g_registerCalls == 1);
        CHECK(g_lastRegisterEntity == g_leader.b);
        task->~Task();
        CHECK(g_cleanUpCalls == 1);
    }
    {
        Task task(nullptr, nullptr, CVector{5, 6, 7});
        CHECK(task.m_pLeader == nullptr);
        CHECK(g_registerCalls == 1); // null leader: no register
    }
    CHECK(g_cleanUpCalls == 1); // null leader: no clean-up

    // Clone: alloc 0x38, copies group/leader/offset only.
    ResetFakes();
    SetupWorld();
    {
        Task* task = MakeTask(Leader());
        g_allocSizes.clear(); // MakeTask's own allocation
        Put<uint8>(task, 0x34, 1); // m_bUseAnyMeans set externally
        g_registerCalls = 0;
        CTask* clone = task->Clone();
        CHECK(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x38);
        auto* c = static_cast<Task*>(clone);
        CHECK(c->m_pPedGroup == task->m_pPedGroup);
        CHECK(c->m_pLeader == Leader());
        CHECK(c->m_vOffset.x == 1 && c->m_vOffset.z == 3);
        CHECK(Get<uint8>(clone, 0x34) == 0xAB); // not copied
        CHECK(g_registerCalls == 1);
        c->~Task();
        FreeRaw(clone);
        delete task;
    }

    // CreateSubTask: every handled type plus defaults.
    ResetFakes();
    SetupWorld();
    {
        Task* task = MakeTask(Leader());
        ResetFakes();

        CTask* sub = task->CreateSubTask(203, Ped());
        CHECK(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x28);
        CHECK(g_standStillCalls == 1 && g_standStillTime == 2000);
        CHECK(!g_standStillA && !g_standStillB);
        CHECK(g_standStillRadius == 8.0f);
        FreeRaw(sub);

        ResetFakes();
        sub = task->CreateSubTask(719, Ped());
        CHECK(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x88);
        CHECK(g_carDriveCalls == 1);
        CHECK(g_driveVehicle == g_vehicle.b);
        CHECK(g_driveUtility == nullptr && !g_driveFlag);
        CHECK(Get<int32>(sub, 0x74) == 2000);
        CHECK(Get<uint64>(sub, 0x78) == 0);
        CHECK(Get<uint16>(sub, 0x80) == 0);
        CHECK(Get<uint8>(sub, 0x82) == 0xAB); // untouched
        FreeRaw(sub);

        ResetFakes();
        sub = task->CreateSubTask(913, Ped());
        CheckFormationTask(sub);
        CHECK(g_registerCalls == 1);
        FreeRaw(sub);

        ResetFakes();
        sub = task->CreateSubTask(922, Ped());
        CheckSeekAnyMeansTask(sub);
        CHECK(g_registerCalls == 1);
        FreeRaw(sub);

        CHECK(task->CreateSubTask(1302, Ped()) == nullptr);
        CHECK(task->CreateSubTask(0, Ped()) == nullptr);
        CHECK(task->CreateSubTask(-1, Ped()) == nullptr);
        delete task;
    }

    // CreateFirstSubTask: ped ignored (even null), always 913.
    ResetFakes();
    SetupWorld();
    {
        Task* task = MakeTask(Leader());
        ResetFakes();
        CTask* sub = task->CreateFirstSubTask(nullptr);
        CheckFormationTask(sub);
        CHECK(g_registerCalls == 1);
        FreeRaw(sub);
        delete task;
    }

    // CreateNextSubTask transitions.
    ResetFakes();
    SetupWorld();
    {
        Task* task = MakeTask(Leader());

        // 203/719 -> 913 when leader on foot, 922 in vehicle.
        for (int32 cur : {203, 719}) {
            g_subType = cur;
            SetInVehicle(g_leader, false);
            ResetFakes();
            CTask* sub = task->CreateNextSubTask(Ped());
            CheckFormationTask(sub);
            FreeRaw(sub);
            SetInVehicle(g_leader, true);
            ResetFakes();
            sub = task->CreateNextSubTask(Ped());
            CheckSeekAnyMeansTask(sub);
            FreeRaw(sub);
        }
        // 913 -> 1302 -> nullptr.
        g_subType = 913;
        CHECK(task->CreateNextSubTask(Ped()) == nullptr);
        // 922 -> 203 when ped on foot, 719 in vehicle.
        g_subType = 922;
        SetInVehicle(g_ped, false);
        ResetFakes();
        CTask* sub = task->CreateNextSubTask(Ped());
        CHECK(g_standStillCalls == 1 && g_standStillTime == 2000);
        FreeRaw(sub);
        SetInVehicle(g_ped, true);
        ResetFakes();
        sub = task->CreateNextSubTask(Ped());
        CHECK(g_carDriveCalls == 1 &&
              g_driveVehicle == g_vehicle.b);
        FreeRaw(sub);
        // Anything else -> nullptr.
        g_subType = 999;
        CHECK(task->CreateNextSubTask(Ped()) == nullptr);
        delete task;
    }

    // ControlSubTask branches.
    ResetFakes();
    SetupWorld();
    {
        Task* noLeader = MakeTask(nullptr);
        CHECK(noLeader->ControlSubTask(Ped()) == nullptr);
        delete noLeader;

        Task* task = MakeTask(Leader());
        g_subType = 203;
        SetInVehicle(g_leader, true);
        CHECK(task->ControlSubTask(Ped()) ==
              reinterpret_cast<CTask*>(g_sub.b));
        g_subType = 913;
        SetInVehicle(g_leader, false);
        CHECK(task->ControlSubTask(Ped()) ==
              reinterpret_cast<CTask*>(g_sub.b));
        SetInVehicle(g_leader, true);
        ResetFakes();
        CTask* sub = task->ControlSubTask(nullptr); // ped unused
        CheckSeekAnyMeansTask(sub);
        CHECK(g_registerCalls == 1);
        FreeRaw(sub);
        delete task;
    }

    if (g_failures == 0)
        std::printf("all checks passed\n");
    return g_failures == 0 ? 0 : 1;
}
