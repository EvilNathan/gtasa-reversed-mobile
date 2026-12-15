// Host tests for CTaskComplexDrivePointRoute
// (source/game/Task/TaskComplexDrivePointRoute.cpp).
// Recording fakes for every external; stubs for
// already-reversed symbols are weak (attribute in front of
// the out-of-line definition), the rest are strong and live
// only here. No libc/libm/std:: stubs and no stub for this
// class's own vtable/typeinfo; the foreign base-class
// typeinfo (_ZTI12CTaskComplex) is provided like the other
// task tests. Reversed != verified: these tests pin the
// behaviour read from the disassembly, not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "game/Task/TaskComplexDrivePointRoute.h"

namespace {
template <typename T>
T Get(const void* p, int offset) {
    T value;
    std::memcpy(&value, static_cast<const char*>(p) + offset,
                sizeof(T));
    return value;
}
template <typename T>
void Put(void* p, int offset, T value) {
    std::memcpy(static_cast<char*>(p) + offset, &value, sizeof(T));
}

alignas(8) char g_vehicle[64];
std::vector<std::size_t> g_taskAllocs, g_pointAllocs;
int g_pointDeletes = 0, g_registerCalls = 0;
void* g_registerEntity = nullptr;
void** g_registerRef = nullptr;
int g_getVehicleCalls = 0;
int32 g_getVehicleRef = -99;
void* g_getVehicleResult = nullptr;
int g_poolRefCalls = 0;
int32 g_poolRef = 4242;
int g_fenceCalls = 0, g_serializeErrors = 0;
int32 g_errorExpected = -99, g_errorActual = -99;
std::vector<char> g_save, g_load;
std::size_t g_loadPos = 0;

void ResetFakes() {
    g_taskAllocs.clear();
    g_pointAllocs.clear();
    g_pointDeletes = g_registerCalls = 0;
    g_registerEntity = nullptr;
    g_registerRef = nullptr;
    g_getVehicleCalls = 0;
    g_getVehicleRef = -99;
    g_getVehicleResult = g_vehicle;
    g_poolRefCalls = 0;
    g_fenceCalls = g_serializeErrors = 0;
    g_errorExpected = g_errorActual = -99;
    g_save.clear();
    g_load.clear();
    g_loadPos = 0;
}
CVehicle* Vehicle() {
    return reinterpret_cast<CVehicle*>(g_vehicle);
}
CPointRoute MakeRoute(int32 size) {
    CPointRoute route;
    route.m_iRouteSize = size;
    for (int i = 0; i < 8; ++i)
        route.m_routePoints[i] =
            CVector(i * 10.0f + 1, i * 10.0f + 2, i * 10.0f + 3);
    return route;
}
using Task = CTaskComplexDrivePointRoute;
Task* NewTask(CVehicle* vehicle, const CPointRoute& route) {
    return new Task(vehicle, route, 12.5f, 2, 411, 4.5f, 3);
}
template <typename T>
void AppendLoad(T value, bool fence) {
    if (fence) {
        const uint16 f = 0xBEEF;
        const char* p = reinterpret_cast<const char*>(&f);
        g_load.insert(g_load.end(), p, p + 2);
    }
    const char* p = reinterpret_cast<const char*>(&value);
    g_load.insert(g_load.end(), p, p + sizeof(T));
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");
uint8 useDataFence asm("UseDataFence") = 0;
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void StubRegister(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
__attribute__((weak)) void StubRegister(void* entity, void** ref) {
    ++g_registerCalls;
    g_registerEntity = entity;
    g_registerRef = ref;
}
__attribute__((weak)) void* StubGetVehicle(int32 ref)
    asm("_ZN6CPools10GetVehicleEi");
__attribute__((weak)) void* StubGetVehicle(int32 ref) {
    ++g_getVehicleCalls;
    g_getVehicleRef = ref;
    return g_getVehicleResult;
}
__attribute__((weak)) void StubSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
__attribute__((weak)) void StubSaveData(void* data, int32 size) {
    const char* p = static_cast<const char*>(data);
    g_save.insert(g_save.end(), p, p + size);
}
__attribute__((weak)) void StubLoadData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
__attribute__((weak)) void StubLoadData(void* data, int32 size) {
    std::memcpy(data, g_load.data() + g_loadPos, size);
    g_loadPos += size;
}
} // extern "C"

// --- strong stubs (not reversed yet) ----------------------------
extern "C" {
void* StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* StubTaskNew(std::size_t size) {
    g_taskAllocs.push_back(size);
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size); // expose uninitialised reads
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
    return false;
}
void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
void* StubPointNew(std::size_t size) asm("_ZN11CPointRoutenwEm");
void* StubPointNew(std::size_t size) {
    g_pointAllocs.push_back(size);
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size);
    return p;
}
void StubPointDelete(void* p) asm("_ZN11CPointRoutedlEPv");
void StubPointDelete(void* p) {
    ++g_pointDeletes;
    std::free(p);
}
int32 StubGetPoolVehicleRef(void*)
    asm("_Z18GettPoolVehicleRefP8CVehicle");
int32 StubGetPoolVehicleRef(void*) {
    ++g_poolRefCalls;
    return g_poolRef;
}
void StubAddDataFence() asm("_Z12AddDataFencev");
void StubAddDataFence() { ++g_fenceCalls; }
void StubClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");
void StubClassSerializeError(int32 expected, int32 actual) {
    ++g_serializeErrors;
    g_errorExpected = expected;
    g_errorActual = actual;
}
} // extern "C"

namespace {
struct WrongType : Task {
    WrongType() : Task(nullptr, MakeRoute(0), 0, 0, 0, 0, 0) {}
    int32 GetTaskType() const override { return 999; }
};
} // namespace

int main() {
    // Ctor: fields, deep route copy, no vehicle registration.
    ResetFakes();
    {
        CPointRoute route = MakeRoute(3);
        Task task(Vehicle(), route, 12.5f, 2, 411, 4.5f, 3);
        assert(task.m_pVehicle == Vehicle());
        assert(task.m_pRoute != &route);
        assert(task.m_pRoute->m_iRouteSize == 3);
        assert(task.m_pRoute->m_routePoints[2].x == 21 &&
               task.m_pRoute->m_routePoints[2].z == 23);
        route.m_routePoints[2].x = -1; // copy is independent
        assert(task.m_pRoute->m_routePoints[2].x == 21);
        assert(task.m_fCruiseSpeed == 12.5f);
        assert(task.m_iMode == 2);
        assert(task.m_iDesiredCarModel == 411);
        assert(task.m_fTargetRadius == 4.5f);
        assert(task.m_iDrivingStyle == 3);
        assert(task.m_iProgress == 0);
        assert(task.GetTaskType() == 721);
        assert(g_registerCalls == 0); // quirk
        assert(g_pointAllocs.size() == 1 &&
               g_pointAllocs[0] == 0x64);
    }
    assert(g_pointDeletes == 1); // dtor deletes the route

    // Empty / negative route size copies no points; null
    // vehicle is fine.
    ResetFakes();
    {
        Task task(nullptr, MakeRoute(0), 0, 0, -1, 0, 0);
        assert(task.m_pRoute->m_iRouteSize == 0);
        Task neg(nullptr, MakeRoute(-2), 0, 0, -1, 0, 0);
        assert(neg.m_pRoute->m_iRouteSize == -2);
    }
    assert(g_pointDeletes == 2);

    // Dtor with a null route deletes nothing.
    ResetFakes();
    {
        Task task(Vehicle(), MakeRoute(1), 0, 0, 0, 0, 0);
        StubPointDelete(task.m_pRoute);
        task.m_pRoute = nullptr;
    }
    assert(g_pointDeletes == 1);

    // CreateFirstSubTask: inline DriveToPoint at progress 0.
    ResetFakes();
    {
        Task* task = NewTask(Vehicle(), MakeRoute(3));
        assert(g_taskAllocs.back() == 0x40);
        CTask* sub = task->CreateFirstSubTask(nullptr);
        assert(sub != nullptr);
        assert(g_taskAllocs.back() == 0x50);
        // Weak foreign vtable is null on host: vptr = 0 + 0x10.
        assert(Get<void*>(sub, 0) ==
               reinterpret_cast<void*>(static_cast<uintptr_t>(0x10)));
        assert(Get<void*>(sub, 0x18) == g_vehicle);
        assert(Get<float>(sub, 0x20) == 12.5f);
        assert(Get<int32>(sub, 0x24) == 411);
        assert(Get<int32>(sub, 0x28) == 3);
        assert(Get<uint8>(sub, 0x2C) == 1); // asDriver
        assert(Get<uint8>(sub, 0x2D) == 0xAB); // orig* untouched
        assert(Get<uint8>(sub, 0x30) == 0); // isCarSetUp
        assert(Get<CVector>(sub, 0x34).x == 1 &&
               Get<CVector>(sub, 0x34).z == 3);
        assert(Get<int32>(sub, 0x40) == 2);
        assert(Get<float>(sub, 0x44) == 4.5f);
        assert(Get<uint8>(sub, 0x48) == 0); // achievedTarget
        assert(g_registerCalls == 1);
        assert(g_registerEntity == g_vehicle);
        assert(g_registerRef ==
               reinterpret_cast<void**>(
                   static_cast<char*>(static_cast<void*>(sub)) +
                   0x18));
        assert(task->m_iProgress == 0); // first does not advance
        std::free(sub);
        delete task;
    }
    assert(g_pointDeletes == 1);

    // CreateFirst uses the current progress (quirk); null
    // vehicle skips RegisterReference.
    ResetFakes();
    {
        Task* task = NewTask(nullptr, MakeRoute(3));
        task->m_iProgress = 2;
        CTask* sub = task->CreateFirstSubTask(nullptr);
        assert(Get<CVector>(sub, 0x34).x == 21);
        assert(Get<void*>(sub, 0x18) == nullptr);
        assert(g_registerCalls == 0);
        std::free(sub);
        delete task;
    }

    // CreateNext advances; exact end returns nullptr; past
    // the end builds again (quirk). Control returns subtask.
    ResetFakes();
    {
        Task* task = NewTask(Vehicle(), MakeRoute(3));
        CTask* sub = task->CreateNextSubTask(nullptr);
        assert(task->m_iProgress == 1);
        assert(Get<CVector>(sub, 0x34).x == 11);
        std::free(sub);
        sub = task->CreateNextSubTask(nullptr);
        assert(task->m_iProgress == 2);
        assert(Get<CVector>(sub, 0x34).x == 21);
        task->m_pSubTask = sub;
        assert(task->ControlSubTask(nullptr) == sub);
        assert(task->CreateNextSubTask(nullptr) == nullptr);
        assert(task->m_iProgress == 3);
        // Whatever sits past the copied points is read as-is.
        task->m_pRoute->m_routePoints[4] = CVector(41, 42, 43);
        CTask* past = task->CreateNextSubTask(nullptr);
        assert(past != nullptr); // 4 != 3: keeps going
        assert(task->m_iProgress == 4);
        assert(Get<CVector>(past, 0x34).x == 41);
        std::free(past);
        std::free(sub);
        delete task;
    }

    // Clone: fields copied, progress reset, route deep-copied.
    ResetFakes();
    {
        Task* task = NewTask(Vehicle(), MakeRoute(2));
        task->m_iProgress = 1;
        CTask* clone = task->Clone();
        assert(g_taskAllocs.back() == 0x40);
        auto* c = static_cast<Task*>(clone);
        assert(c->m_pVehicle == Vehicle());
        assert(c->m_pRoute != task->m_pRoute);
        assert(c->m_pRoute->m_iRouteSize == 2);
        assert(c->m_pRoute->m_routePoints[1].y == 12);
        assert(c->m_fCruiseSpeed == 12.5f && c->m_iMode == 2 &&
               c->m_iDesiredCarModel == 411 &&
               c->m_fTargetRadius == 4.5f &&
               c->m_iDrivingStyle == 3);
        assert(c->m_iProgress == 0); // quirk
        assert(g_registerCalls == 0);
        delete clone;
        delete task;
    }
    assert(g_pointDeletes == 2);

    // Serialize: exact byte stream, progress not saved.
    ResetFakes();
    useDataFence = 1;
    {
        Task* task = NewTask(Vehicle(), MakeRoute(3));
        task->m_iProgress = 2;
        task->Serialize();
        assert(g_poolRefCalls == 1);
        assert(g_fenceCalls == 8);
        std::vector<char> expected;
        auto append = [&expected](const void* p, std::size_t n) {
            const char* c = static_cast<const char*>(p);
            expected.insert(expected.end(), c, c + n);
        };
        const int32 type = 721, ref = 4242, mode = 2, model = 411,
                    style = 3;
        const float cruise = 12.5f, radius = 4.5f;
        append(&type, 4);
        append(&ref, 4);
        append(task->m_pRoute, 0x64);
        append(&cruise, 4);
        append(&mode, 4);
        append(&model, 4);
        append(&radius, 4);
        append(&style, 4);
        assert(g_save == expected);
        delete task;
    }
    useDataFence = 0;

    // Serialize with null vehicle: -1, no pool-ref call.
    ResetFakes();
    {
        Task* task = NewTask(nullptr, MakeRoute(1));
        task->Serialize();
        assert(g_poolRefCalls == 0);
        assert(Get<int32>(g_save.data(), 0) == 721);
        assert(Get<int32>(g_save.data(), 4) == -1);
        assert(g_save.size() == 4 + 4 + 0x64 + 20);
        delete task;
    }

    // Serialize type mismatch: error, only the type saved.
    ResetFakes();
    {
        WrongType task;
        task.Serialize();
        assert(g_serializeErrors == 1);
        assert(g_errorExpected == 721 && g_errorActual == 999);
        assert(g_save.size() == 4);
        assert(Get<int32>(g_save.data(), 0) == 999);
    }

    // CreateTask: full load stream with data fences.
    ResetFakes();
    useDataFence = 1;
    {
        AppendLoad<int32>(77, true);
        AppendLoad<CPointRoute>(MakeRoute(2), true);
        AppendLoad<float>(9.5f, true);
        AppendLoad<int32>(1, true);
        AppendLoad<int32>(500, true);
        AppendLoad<float>(2.5f, true);
        AppendLoad<int32>(4, true);
        CTask* created = Task::CreateTask();
        assert(g_getVehicleCalls == 1 && g_getVehicleRef == 77);
        assert(g_loadPos == g_load.size());
        auto* task = static_cast<Task*>(created);
        assert(task->m_pVehicle == Vehicle());
        assert(task->m_pRoute->m_iRouteSize == 2);
        assert(task->m_pRoute->m_routePoints[1].z == 13);
        assert(task->m_fCruiseSpeed == 9.5f &&
               task->m_iMode == 1 &&
               task->m_iDesiredCarModel == 500 &&
               task->m_fTargetRadius == 2.5f &&
               task->m_iDrivingStyle == 4 &&
               task->m_iProgress == 0);
        assert(g_registerCalls == 0);
        delete created;
    }
    useDataFence = 0;

    // CreateTask with ref -1: no GetVehicle, null vehicle.
    ResetFakes();
    {
        AppendLoad<int32>(-1, false);
        AppendLoad<CPointRoute>(MakeRoute(1), false);
        AppendLoad<float>(1.0f, false);
        AppendLoad<int32>(0, false);
        AppendLoad<int32>(-1, false);
        AppendLoad<float>(1.0f, false);
        AppendLoad<int32>(0, false);
        CTask* created = Task::CreateTask();
        assert(g_getVehicleCalls == 0);
        assert(static_cast<Task*>(created)->m_pVehicle == nullptr);
        delete created;
    }

    std::printf("test_task_complex_drive_point_route: OK\n");
    return 0;
}
