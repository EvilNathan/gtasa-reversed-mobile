// Host tests for CTaskComplexFollowPatrolRoute
// (source/game/Task/TaskComplexFollowPatrolRoute.cpp).
// Recording fakes for every external; stubs for
// already-reversed symbols are weak (attribute in front), the
// rest are strong and live only here. No libc/libm/std::
// stubs. Reversed != verified: these tests pin the behaviour
// read from the disassembly, not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "game/Task/TaskComplexFollowPatrolRoute.h"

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

Raw g_ped, g_matrix, g_sub;
void* g_subVtable[16];
int g_subType = 900;
int g_subAbort = 1;
int g_subAbortCalls = 0;
int g_reverseCalls = 0;
int g_runAnimCalls = 0;
char g_runAnimName[32], g_runAnimGroup[32];
int32 g_runAnimA = 0, g_runAnimC = 0;
float g_runAnimB = 0.0f;
bool g_runAnimBools[4] = {};
std::vector<std::size_t> g_allocSizes;
int g_fence = 0, g_serializeError = 0;
std::vector<uint8> g_saveBytes, g_loadBytes;
std::size_t g_loadPos = 0;

int32 FakeSubType(const void*) { return g_subType; }
int32 FakeSubAbort(const void*, void*, int32, const void*) {
    ++g_subAbortCalls;
    return g_subAbort;
}

void ResetFakes() {
    g_subType = 900;
    g_subAbort = 1;
    g_subAbortCalls = 0;
    g_reverseCalls = 0;
    g_runAnimCalls = 0;
    g_allocSizes.clear();
    g_fence = g_serializeError = 0;
    g_saveBytes.clear();
    g_loadBytes.clear();
    g_loadPos = 0;
    std::memset(g_ped.b, 0, sizeof(g_ped.b));
    std::memset(g_sub.b, 0, sizeof(g_sub.b));
    for (void*& slot : g_subVtable)
        slot = nullptr;
    g_subVtable[5] = reinterpret_cast<void*>(&FakeSubType);
    g_subVtable[7] = reinterpret_cast<void*>(&FakeSubAbort);
    Put<void*>(g_ped.b, 0x18, g_matrix.b);
    Put<CVector>(g_matrix.b, 0x30, CVector(0, 0, 0));
    Put<void*>(g_sub.b, 0, g_subVtable);
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
void SetPedPos(CVector pos) { Put<CVector>(g_matrix.b, 0x30, pos); }
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
uint8 useDataFence asm("UseDataFence") = 0;
char taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) int32 emptyNodeAddress
    asm("EmptyNodeAddress") = 0x12345678;
__attribute__((weak)) void StubNormalise(CVector* v)
    asm("_ZN7CVector9NormaliseEv");
__attribute__((weak)) void StubNormalise(CVector* v) {
    const float mag =
        std::sqrt(v->x * v->x + v->y * v->y + v->z * v->z);
    if (mag > 0.0f) {
        v->x /= mag;
        v->y /= mag;
        v->z /= mag;
    } else {
        v->x = 1.0f;
    }
}
__attribute__((weak)) void StubSave(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
__attribute__((weak)) void StubSave(void* data, int32 size) {
    const uint8* p = static_cast<const uint8*>(data);
    g_saveBytes.insert(g_saveBytes.end(), p, p + size);
}
__attribute__((weak)) void StubLoad(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
__attribute__((weak)) void StubLoad(void* data, int32 size) {
    std::memcpy(data, g_loadBytes.data() + g_loadPos, size);
    g_loadPos += size;
}
} // extern "C"

// --- strong stubs (not reversed yet) ----------------------------
extern "C" {
void* StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* StubTaskNew(std::size_t size) {
    g_allocSizes.push_back(size);
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size); // expose uninitialised reads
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
bool StubIsSimple(const void*) asm("_ZNK12CTaskComplex12IsSimpleTaskEv");
bool StubIsSimple(const void*) { return false; }
void StubSetSubTask(void* self, void* sub)
    asm("_ZN12CTaskComplex10SetSubTaskEP5CTask");
void StubSetSubTask(void* self, void* sub) {
    Put<void*>(self, 0x10, sub);
}
void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
void* StubPatrolNew(std::size_t size) asm("_ZN12CPatrolRoutenwEm");
void* StubPatrolNew(std::size_t size) {
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size);
    return p;
}
void StubPatrolDelete(void* p) asm("_ZN12CPatrolRoutedlEPv");
void StubPatrolDelete(void* p) { std::free(p); }
void StubPatrolReverse(void* self) asm("_ZN12CPatrolRoute7ReverseEv");
void StubPatrolReverse(void* self) {
    ++g_reverseCalls;
    CPatrolRoute* route = static_cast<CPatrolRoute*>(self);
    for (int32 i = 0; i < route->m_iRouteSize - 1 - i; i++) {
        const int32 j = route->m_iRouteSize - 1 - i;
        CVector point = route->m_routePoints[i];
        route->m_routePoints[i] = route->m_routePoints[j];
        route->m_routePoints[j] = point;
        CAnimNameDescriptor anim = route->m_anims[i];
        route->m_anims[i] = route->m_anims[j];
        route->m_anims[j] = anim;
    }
}
void* StubPointNew(std::size_t size) asm("_ZN11CPointRoutenwEm");
void* StubPointNew(std::size_t size) {
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size);
    return p;
}
void* StubNodeNew(std::size_t size) asm("_ZN10CNodeRoutenwEm");
void* StubNodeNew(std::size_t size) {
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size);
    return p;
}
void StubRunAnim(void*, const char* name, const char* group,
                 int32 a, float b, int32 c, bool d, bool e,
                 bool f, bool g)
    asm("_ZN23CTaskSimpleRunNamedAnimC1EPKcS1_ifibbbb");
void StubRunAnim(void*, const char* name, const char* group,
                 int32 a, float b, int32 c, bool d, bool e,
                 bool f, bool g) {
    ++g_runAnimCalls;
    std::strcpy(g_runAnimName, name);
    std::strcpy(g_runAnimGroup, group);
    g_runAnimA = a;
    g_runAnimB = b;
    g_runAnimC = c;
    g_runAnimBools[0] = d;
    g_runAnimBools[1] = e;
    g_runAnimBools[2] = f;
    g_runAnimBools[3] = g;
}
void StubAddFence() asm("_Z12AddDataFencev");
void StubAddFence() { ++g_fence; }
void StubSerializeError(int32, int32)
    asm("_Z19ClassSerializeErrorii");
void StubSerializeError(int32, int32) { ++g_serializeError; }
} // extern "C"

namespace {
using Task = CTaskComplexFollowPatrolRoute;
struct TestTask : Task {
    using Task::CreateSubTask;
    using Task::GetSubTaskType;
    using Task::Task;
};
CPatrolRoute Route() {
    CPatrolRoute route{};
    route.m_iRouteSize = 3;
    route.m_routePoints[0] = CVector(0, 0, 0);
    route.m_routePoints[1] = CVector(10, 0, 0);
    route.m_routePoints[2] = CVector(10, 10, 0);
    std::strcpy(route.m_anims[0].m_animName, "wave");
    std::strcpy(route.m_anims[0].m_animGroupName, "ped");
    return route;
}
TestTask* NewTask(int32 mode = 0, int32 move = 4) {
    CPatrolRoute route = Route();
    return new TestTask(move, route, mode, 2.5f, 5.0f);
}
void FreeTask(Task* task) {
    task->~Task();
    StubTaskDelete(task);
}
void FreeSub(CTask* task) { StubTaskDelete(task); }
} // namespace

int main() {
    ResetFakes();
    assert(Task::ms_fTargetRadius == 0.5f);
    assert(Task::ms_fSlowDownDistance == 5.0f);
    assert(Task::ms_patrolRoute.m_iRouteSize == 0);

    // Ctor / Clone / GetTaskType / SetRoute
    {
        TestTask* task = NewTask(1, 6);
        assert(task->GetTaskType() == 931);
        assert(task->m_iMode == 1 && task->m_iMoveState == 6);
        assert(task->m_fTargetRadius == 2.5f);
        assert(task->m_fSlowDownDistance == 5.0f);
        assert(task->m_pRoute->m_iRouteSize == 3);
        assert(task->m_pRoute->m_routePoints[2].y == 10.0f);
        assert(std::strcmp(task->m_pRoute->m_anims[0].m_animName,
                           "wave") == 0);
        assert(std::strcmp(
                   task->m_pRoute->m_anims[0].m_animGroupName,
                   "ped") == 0);
        assert(task->m_bNewRoute == 1 && task->m_bIsAborting == 0);
        // Other flag bits keep the 0xAB allocation contents.
        assert(Get<uint8>(task, 0x30) == 0xA9);
        assert(task->m_iProgress == 0);
        assert(task->m_iRouteTraversals == 0);
        Task* clone = static_cast<Task*>(task->Clone());
        assert(clone->m_iMode == 1 && clone->m_iMoveState == 6);
        assert(clone->m_pRoute->m_routePoints[1].x == 10.0f);
        assert(std::strcmp(clone->m_pRoute->m_anims[0].m_animName,
                           "wave") == 0);
        FreeTask(clone);

        task->m_iProgress = 2;
        task->m_bNewRoute = 0;
        CPatrolRoute same = Route();
        task->SetRoute(same, 2.5f, 5.0f, false);
        assert(task->m_iProgress == 2); // no-op
        assert(task->m_bNewRoute == 0);
        // Anim difference alone defeats the no-op.
        std::strcpy(same.m_anims[1].m_animName, "idle");
        task->SetRoute(same, 2.5f, 5.0f, false);
        assert(task->m_iProgress == 0 && task->m_bNewRoute == 1);
        assert(std::strcmp(task->m_pRoute->m_anims[1].m_animName,
                           "idle") == 0);
        task->m_iProgress = 1;
        task->SetRoute(same, 2.5f, 5.0f, true);
        assert(task->m_iProgress == 0);
        FreeTask(task);
    }

    // MakeAbortable: ped position, result masking, priority 0
    {
        ResetFakes();
        TestTask* task = NewTask();
        task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
        SetPedPos(CVector(1, 2, 3));
        g_subAbort = 3;
        assert(task->MakeAbortable(Ped(), 1, nullptr));
        assert(task->m_bIsAborting == 1);
        assert(task->m_PedPositionWhenAborted.x == 1.0f);
        assert(task->m_PedPositionWhenAborted.z == 3.0f);
        assert(task->m_pRoute->m_iRouteSize == 3);
        g_subAbort = 2; // masked to false (quirk)
        assert(!task->MakeAbortable(Ped(), 0, nullptr));
        assert(task->m_bIsAborting == 0);
        assert(task->m_pRoute->m_iRouteSize == 0);
        assert(g_subAbortCalls == 2);
        FreeTask(task);
    }

    // GetSubTaskType modes
    {
        ResetFakes();
        TestTask* task = NewTask(0);
        assert(task->GetSubTaskType() == 900);
        task->m_iProgress = 2;
        assert(task->GetSubTaskType() == 903);
        task->m_iProgress = 3;
        assert(task->GetSubTaskType() == 1302); // single
        assert(task->m_iRouteTraversals == 1);
        task->m_iProgress = 5;
        assert(task->GetSubTaskType() == 200);
        task->m_pRoute->m_iRouteSize = 0;
        assert(task->GetSubTaskType() == 1302);
        FreeTask(task);

        task = NewTask(1); // return: reverse once, then finish
        task->m_iProgress = 3;
        assert(task->GetSubTaskType() == 900);
        assert(g_reverseCalls == 1);
        assert(task->m_iProgress == 0);
        assert(task->m_pRoute->m_routePoints[0].y == 10.0f);
        task->m_iProgress = 3;
        assert(task->GetSubTaskType() == 1302);
        assert(g_reverseCalls == 1);
        FreeTask(task);

        task = NewTask(2); // season: reverse every time
        task->m_iProgress = 3;
        assert(task->GetSubTaskType() == 900);
        task->m_iProgress = 3;
        assert(task->GetSubTaskType() == 900);
        assert(g_reverseCalls == 3);
        FreeTask(task);

        task = NewTask(3); // loop: restart, no reverse
        task->m_iProgress = 3;
        assert(task->GetSubTaskType() == 900);
        assert(g_reverseCalls == 3);
        assert(task->m_iProgress == 0);
        task->m_iMode = 9;
        task->m_iProgress = 3;
        assert(task->GetSubTaskType() == 200);
        FreeTask(task);
    }

    // CreateSubTask variants
    {
        ResetFakes();
        TestTask* task = NewTask(0, 6);
        CTask* sub = task->CreateSubTask(200);
        assert(sub != nullptr);
        FreeSub(sub);
        assert(task->CreateSubTask(1302) == nullptr);
        assert(task->CreateSubTask(999) == nullptr);

        sub = task->CreateSubTask(401);
        assert(g_runAnimCalls == 1);
        assert(std::strcmp(g_runAnimName, "wave") == 0);
        assert(std::strcmp(g_runAnimGroup, "ped") == 0);
        assert(g_runAnimA == 88 && g_runAnimB == 4.0f);
        assert(g_runAnimC == -1);
        for (bool b : g_runAnimBools)
            assert(!b);
        FreeSub(sub);

        task->m_iProgress = 1;
        sub = task->CreateSubTask(900);
        assert(Get<int32>(sub, 0x10) == 6);
        assert(Get<CVector>(sub, 0x14).x == 10.0f);
        assert(Get<float>(sub, 0x20) == 2.5f); // member radius
        assert(Get<uint8>(sub, 0x24) == 0x80); // 0xAB & 0xC0
        assert(Get<uint8>(sub, 0x25) == 0xA0); // 0xAB & 0xE0
        FreeSub(sub);

        sub = task->CreateSubTask(903); // single: member slowDown
        assert(Get<int32>(sub, 0x18) == 6);
        assert(Get<CVector>(sub, 0x1C).x == 10.0f);
        assert(Get<float>(sub, 0x28) == 2.5f);
        assert(Get<float>(sub, 0x2C) == 5.0f);
        assert(Get<uint8>(sub, 0x30) == 0xA7); // (0xAB&0xE3)|4
        FreeSub(sub);
        task->m_iMode = 3; // loop: slowDown forced 0
        sub = task->CreateSubTask(903);
        assert(Get<float>(sub, 0x2C) == 0.0f);
        FreeSub(sub);
        task->m_iMode = 1; // return, first traversal: 0
        sub = task->CreateSubTask(903);
        assert(Get<float>(sub, 0x2C) == 0.0f);
        FreeSub(sub);
        task->m_iRouteTraversals = 1; // return later: member
        sub = task->CreateSubTask(903);
        assert(Get<float>(sub, 0x2C) == 5.0f);
        FreeSub(sub);

        // 906: follow-node-route back to current point;
        // progress == size steps back one (quirk).
        task->m_iProgress = 3;
        sub = task->CreateSubTask(906);
        assert(task->m_iProgress == 2);
        assert(Get<CVector>(sub, 0x18).y == 10.0f);
        assert(Get<int32>(sub, 0x24) == 6);
        assert(Get<float>(sub, 0x28) == 0.5f);
        assert(Get<float>(sub, 0x2C) == 3.0f);
        assert(Get<float>(sub, 0x30) == 2.0f);
        assert(Get<int32>(sub, 0x34) == 0x12345678);
        void* nodeRoute = Get<void*>(sub, 0x38);
        void* pointRoute = Get<void*>(sub, 0x40);
        assert(Get<int32>(nodeRoute, 0) == 0);
        assert(Get<uint16>(nodeRoute, 0x4) == 0xFFFF);
        assert(Get<uint16>(nodeRoute, 0x6) == 0xABAB);
        assert(Get<int32>(pointRoute, 0) == 0);
        assert(Get<uint16>(sub, 0x48) == 0xFFFF);
        assert(Get<uint16>(sub, 0x4A) == 0xABAB);
        assert(Get<int32>(sub, 0x4C) == 0);
        assert(Get<int32>(sub, 0x50) == -1);
        assert(Get<uint64>(sub, 0x54) == 0);
        assert(Get<uint16>(sub, 0x5C) == 0);
        assert(Get<uint8>(sub, 0x60) == 0x8A); // (0xAB&0x96)|8
        assert(Get<uint64>(sub, 0x64) == 0);
        assert(Get<uint64>(sub, 0x6C) == 0);
        std::free(nodeRoute);
        std::free(pointRoute);
        FreeSub(sub);
        task->m_pRoute->m_iRouteSize = 0;
        assert(task->CreateSubTask(906) == nullptr);
        FreeTask(task);
    }

    // CreateNextSubTask paths
    {
        ResetFakes();
        TestTask* task = NewTask(0);
        task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
        // 900 done, anim at progress 0 -> 401, no increment.
        g_subType = 900;
        CTask* sub = task->CreateNextSubTask(Ped());
        assert(g_runAnimCalls == 1);
        assert(task->m_iProgress == 0);
        FreeSub(sub);
        // 401 done -> increment, then 900.
        g_subType = 401;
        sub = task->CreateNextSubTask(Ped());
        assert(task->m_iProgress == 1);
        assert(Get<CVector>(sub, 0x14).x == 10.0f);
        FreeSub(sub);
        // 906 done -> re-evaluate without increment.
        g_subType = 906;
        sub = task->CreateNextSubTask(Ped());
        assert(task->m_iProgress == 1);
        assert(Get<CVector>(sub, 0x14).x == 10.0f);
        FreeSub(sub);
        // 200 done -> finished.
        g_subType = 200;
        assert(task->CreateNextSubTask(Ped()) == nullptr);
        // 903 done at last point, no anim -> increment, single
        // mode finishes.
        task->m_iProgress = 2;
        g_subType = 903;
        assert(task->CreateNextSubTask(Ped()) == nullptr);
        assert(task->m_iProgress == 3);
        assert(task->m_iRouteTraversals == 1);
        FreeTask(task);
    }

    // CreateFirstSubTask / ControlSubTask
    {
        ResetFakes();
        TestTask* task = NewTask(0);
        SetPedPos(CVector(5, 1, 0)); // closest segment 0 -> 1
        CTask* sub = task->CreateFirstSubTask(Ped());
        assert(task->m_bNewRoute == 0);
        assert(task->m_iProgress == 1);
        assert(Get<CVector>(sub, 0x14).x == 10.0f); // 900
        FreeSub(sub);
        // No segment qualifies; nearest-point fallback, whose
        // squared-distance compare (quirk) ends on index 2
        // even though index 1 is truly nearest.
        SetPedPos(CVector(20, 0, 0));
        sub = task->CreateFirstSubTask(Ped());
        assert(task->m_iProgress == 2);
        FreeSub(sub);
        // Aborting: 906 back to the chosen point, flag cleared.
        task->m_bIsAborting = 1;
        SetPedPos(CVector(5, 1, 0));
        sub = task->CreateFirstSubTask(Ped());
        assert(task->m_bIsAborting == 0);
        assert(task->m_iProgress == 1);
        assert(Get<CVector>(sub, 0x18).x == 10.0f); // 906 target
        std::free(Get<void*>(sub, 0x38));
        std::free(Get<void*>(sub, 0x40));
        FreeSub(sub);
        // Empty route: 200, progress untouched.
        task->m_pRoute->m_iRouteSize = 0;
        task->m_iProgress = 7;
        task->m_bNewRoute = 1;
        sub = task->CreateFirstSubTask(Ped());
        assert(sub != nullptr);
        assert(task->m_iProgress == 7);
        assert(task->m_bNewRoute == 0);
        FreeSub(sub);

        // Control: idle returns subtask; new route restarts.
        task->m_pRoute->m_iRouteSize = 3;
        task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
        task->m_bNewRoute = 0;
        task->m_bIsAborting = 0;
        assert(task->ControlSubTask(Ped()) == task->m_pSubTask);
        task->m_bNewRoute = 1;
        task->m_iProgress = 2;
        SetPedPos(CVector(5, 1, 0));
        sub = task->ControlSubTask(Ped());
        assert(sub != task->m_pSubTask);
        assert(task->m_iProgress == 1); // reset, then first-sub
        FreeSub(sub);
        FreeTask(task);
    }

    // Serialize / CreateTask round-trip
    {
        ResetFakes();
        TestTask* task = NewTask(2, 6);
        task->Serialize();
        assert(g_serializeError == 0);
        const std::size_t expect =
            4 + 2 + sizeof(CPatrolRoute) + 2 + 4 + 4;
        assert(g_saveBytes.size() == expect);
        int32 type;
        std::memcpy(&type, g_saveBytes.data(), 4);
        assert(type == 931);
        int16 move;
        std::memcpy(&move, g_saveBytes.data() + 4, 2);
        assert(move == 6);
        g_loadBytes.assign(g_saveBytes.begin() + 4,
                           g_saveBytes.end());
        Task* loaded = static_cast<Task*>(Task::CreateTask());
        assert(loaded->m_iMoveState == 6);
        assert(loaded->m_iMode == 2);
        assert(loaded->m_fTargetRadius == 2.5f);
        assert(loaded->m_fSlowDownDistance == 5.0f);
        assert(loaded->m_pRoute->m_iRouteSize == 3);
        assert(std::strcmp(loaded->m_pRoute->m_anims[0].m_animName,
                           "wave") == 0);
        FreeTask(loaded);
        FreeTask(task);
    }

    std::printf("test_task_complex_follow_patrol_route: ok\n");
    return 0;
}
