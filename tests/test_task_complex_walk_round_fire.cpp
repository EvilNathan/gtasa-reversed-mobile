// Host tests for CTaskComplexWalkRoundFire
// (source/game/Task/TaskComplexWalkRoundFire.cpp).
// Recording fakes for every external; stubs for already-reversed
// symbols are weak (attribute in front), the rest are strong
// (several also have weak inert stubs in
// tests/collision_stubs.cpp, which these must supersede) and
// live only here. No libc/libm/std:: stubs (malloc/free are
// the real ones). The base-class typeinfo is provided like the
// other task tests. Reversed != verified: these tests pin the
// behaviour read from the disassembly, not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>
#include <vector>

#include "game/Collision/ColPrimitives.h"
#include "game/Task/TaskComplexWalkRoundFire.h"

namespace {
struct Raw {
    alignas(8) char b[0x1000];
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
bool Near(float a, float b) { return std::fabs(a - b) < 1e-4f; }
bool VecNear(const CVector& v, float x, float y, float z) {
    return Near(v.x, x) && Near(v.y, y) && Near(v.z, z);
}

Raw g_ped, g_pedMatrix, g_sub;
std::vector<std::size_t> g_allocSizes;
int g_complexCtors = 0, g_complexDtors = 0;
int g_sphereSets = 0;
float g_sphereRadius = 0;
CVector g_sphereCentre;
uint8 g_sphereBytes[3] = {};
int g_routeCalls = 0;
const void* g_routePed = nullptr;
CVector g_routeStart, g_routeTarget, g_routeDetour(7, 8, 9);
bool g_routeResult = true, g_routeWrites = true;
int g_goToCalls = 0;
int32 g_goToMoveState = -1;
CVector g_goToTarget;
float g_goToRadius = 0;
bool g_goToFlags[2] = {};
int g_fenceCalls = 0;
std::vector<char> g_save, g_load;
std::size_t g_loadPos = 0;
int g_serializeErrors = 0;

void ResetFakes() {
    g_allocSizes.clear();
    g_complexCtors = g_complexDtors = 0;
    g_sphereSets = 0;
    g_routeCalls = 0;
    g_routePed = nullptr;
    g_routeDetour = CVector(7, 8, 9);
    g_routeResult = true;
    g_routeWrites = true;
    g_goToCalls = 0;
    g_fenceCalls = 0;
    g_save.clear();
    g_load.clear();
    g_loadPos = 0;
    g_serializeErrors = 0;
    for (Raw* r : {&g_ped, &g_pedMatrix, &g_sub})
        std::memset(r->b, 0, sizeof(r->b));
    Put<void*>(g_ped.b, 0x18, g_pedMatrix.b);
    Put<CVector>(g_pedMatrix.b, 0x30, CVector(1, 2, 3));
    Put<CVector>(g_ped.b, 0x8, CVector(4, 5, 6));
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
using Task = CTaskComplexWalkRoundFire;
Task* MakeTask() {
    return new Task(4, CVector(10, 0, 1), 2.5f,
                    CVector(20, 0, 1));
}
template <typename T>
void PushLoad(T value) {
    const char* p = reinterpret_cast<const char*>(&value);
    g_load.insert(g_load.end(), p, p + sizeof(T));
}
template <typename T>
T SavedAt(std::size_t offset) {
    T value;
    std::memcpy(&value, g_save.data() + offset, sizeof(T));
    return value;
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");
uint8 useDataFence asm("UseDataFence") = 0;
// Distinct from the original 0.5 to prove the global is read.
extern const float goToTargetRadius
    asm("_ZN15CTaskSimpleGoTo16ms_fTargetRadiusE") = 0.75f;
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void StubSphereSet(void* self, float radius,
                                         const CVector& centre,
                                         uint8 a, uint8 b, uint8 c)
    asm("_ZN10CColSphere3SetEfRK7CVectorhhh");
__attribute__((weak)) void StubSphereSet(void* self, float radius,
                                         const CVector& centre,
                                         uint8 a, uint8 b, uint8 c) {
    ++g_sphereSets;
    g_sphereRadius = radius;
    g_sphereCentre = centre;
    g_sphereBytes[0] = a;
    g_sphereBytes[1] = b;
    g_sphereBytes[2] = c;
    // Mirror the real Set so the sphere passed on is complete.
    Put<CVector>(self, 0, centre);
    Put<float>(self, 0xC, radius);
    Put<uint8>(self, 0x10, a);
    Put<uint8>(self, 0x11, b);
    Put<uint8>(self, 0x12, c);
}
__attribute__((weak)) bool StubRoute(const void* ped,
                                     const CColSphere& sphere,
                                     const CVector& start,
                                     const CVector& target,
                                     CVector& newTarget,
                                     CVector& detourTarget)
    asm("_ZN20CPedGeometryAnalyser23ComputeRouteRoundSphere"
        "ERK4CPedRK10CColSphereRK7CVectorS8_RS6_S9_");
__attribute__((weak)) bool StubRoute(const void* ped,
                                     const CColSphere& sphere,
                                     const CVector& start,
                                     const CVector& target,
                                     CVector& newTarget,
                                     CVector& detourTarget) {
    ++g_routeCalls;
    g_routePed = ped;
    assert(VecNear(sphere.m_vecCentre, g_sphereCentre.x,
                   g_sphereCentre.y, g_sphereCentre.z));
    assert(Near(sphere.m_fRadius, g_sphereRadius));
    g_routeStart = start;
    g_routeTarget = target;
    newTarget = CVector(-1, -1, -1);
    if (g_routeWrites)
        detourTarget = g_routeDetour;
    return g_routeResult;
}
__attribute__((weak)) void StubSave(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
__attribute__((weak)) void StubSave(void* data, int32 size) {
    const char* p = static_cast<const char*>(data);
    g_save.insert(g_save.end(), p, p + size);
}
__attribute__((weak)) void StubLoad(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
__attribute__((weak)) void StubLoad(void* data, int32 size) {
    assert(g_loadPos + static_cast<std::size_t>(size) <=
           g_load.size());
    std::memcpy(data, g_load.data() + g_loadPos, size);
    g_loadPos += static_cast<std::size_t>(size);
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
void StubComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void StubComplexCtor(void* self) {
    ++g_complexCtors;
    Put<void*>(self, 0x8, nullptr);
    Put<void*>(self, 0x10, nullptr);
}
void StubComplexDtor(void*) asm("_ZN12CTaskComplexD2Ev");
void StubComplexDtor(void*) { ++g_complexDtors; }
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
bool StubMakeAbortable(void*, void*, int32, const void*)
    asm("_ZN12CTaskComplex13MakeAbortableEP4CPediPK6CEvent");
bool StubMakeAbortable(void*, void*, int32, const void*) {
    return true;
}
void StubStopTimer(void*, const void*) asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
void StubGoToPoint(void*, int32 moveState, const CVector& target,
                   float radius, bool a, bool b)
    asm("_ZN20CTaskSimpleGoToPointC1EiRK7CVectorfbb");
void StubGoToPoint(void*, int32 moveState, const CVector& target,
                   float radius, bool a, bool b) {
    ++g_goToCalls;
    g_goToMoveState = moveState;
    g_goToTarget = target;
    g_goToRadius = radius;
    g_goToFlags[0] = a;
    g_goToFlags[1] = b;
}
void StubAddFence() asm("_Z12AddDataFencev");
void StubAddFence() {
    ++g_fenceCalls;
    g_save.push_back(0x34);
    g_save.push_back(0x12);
}
void StubSerializeError(int32, int32) asm("_Z19ClassSerializeErrorii");
void StubSerializeError(int32, int32) { ++g_serializeErrors; }
} // extern "C"

namespace {

void TestCtorCloneDtor() {
    ResetFakes();
    assert(Near(Task::ms_fFireRadius, 3.0f));
    alignas(8) char buf[sizeof(Task)];
    std::memset(buf, 0xFF, sizeof(buf));
    Task* task = ::new (buf) Task(4, CVector(10, 0, 1), 2.5f,
                                  CVector(20, 0, 1));
    assert(g_complexCtors == 1);
    assert(task->GetTaskType() == 514);
    assert(task->m_iMoveState == 4);
    assert(VecNear(task->m_vFirePos, 10, 0, 1));
    assert(Near(task->m_fFireRadius, 2.5f));
    assert(VecNear(task->m_vTarget, 20, 0, 1));
    assert(Get<uint8>(buf, 0x38) == 0xFF); // start pos untouched
    assert(task->CreateNextSubTask(Ped()) == nullptr);

    task->m_vStartPos = CVector(1, 2, 3);
    Task* cloned = static_cast<Task*>(task->Clone());
    assert(g_allocSizes.back() == 0x48);
    assert(cloned->m_iMoveState == 4);
    assert(VecNear(cloned->m_vFirePos, 10, 0, 1));
    assert(Near(cloned->m_fFireRadius, 2.5f));
    assert(VecNear(cloned->m_vTarget, 20, 0, 1));
    // Start pos not copied: allocation was filled with 0xAB.
    assert(Get<uint8>(cloned, 0x38) == 0xAB);
    delete cloned;
    assert(g_complexDtors == 1);
    task->~Task();
    assert(g_complexDtors == 2);
}

void TestComputeDetourTarget() {
    ResetFakes();
    Task* task = MakeTask();
    task->m_vStartPos = CVector(1, 2, 3);
    CVector detour(0, 0, 0);
    task->ComputeDetourTarget(*Ped(), detour);
    assert(g_sphereSets == 1);
    assert(Near(g_sphereRadius, 2.5f));
    assert(VecNear(g_sphereCentre, 10, 0, 1));
    assert(g_sphereBytes[0] == 0 && g_sphereBytes[1] == 0 &&
           g_sphereBytes[2] == 255);
    assert(g_routeCalls == 1);
    assert(g_routePed == g_ped.b);
    assert(VecNear(g_routeStart, 1, 2, 3)); // stored start pos
    assert(VecNear(g_routeTarget, 20, 0, 1));
    assert(VecNear(detour, 7, 8, 9));

    // Route failure is ignored; an unwritten detour stays as-is.
    g_routeResult = false;
    g_routeWrites = false;
    detour = CVector(5, 5, 5);
    task->ComputeDetourTarget(*Ped(), detour);
    assert(VecNear(detour, 5, 5, 5));
    delete task;
}

void TestCreateFirstSubTask() {
    ResetFakes();
    Task* task = MakeTask();
    task->m_vStartPos = CVector(9, 9, 9);
    CTask* sub = task->CreateFirstSubTask(Ped());
    assert(sub != nullptr);
    assert(VecNear(task->m_vStartPos, 1, 2, 3)); // matrix pos
    assert(VecNear(g_routeStart, 1, 2, 3));
    assert(g_allocSizes.back() == 0x38);
    assert(g_goToCalls == 1);
    assert(g_goToMoveState == 4);
    assert(VecNear(g_goToTarget, 7, 8, 9));
    assert(Near(g_goToRadius, 0.75f)); // the global, not 0.5
    assert(!g_goToFlags[0] && !g_goToFlags[1]);
    std::free(sub);

    // Matrix-less ped: position at +0x8. Route failure still
    // creates the GoToPoint (quirk).
    Put<void*>(g_ped.b, 0x18, nullptr);
    g_routeResult = false;
    sub = task->CreateFirstSubTask(Ped());
    assert(sub != nullptr);
    assert(VecNear(task->m_vStartPos, 4, 5, 6));
    assert(g_goToCalls == 2);
    std::free(sub);
    delete task;
}

void TestControlSubTask() {
    ResetFakes();
    Task* task = MakeTask();
    task->m_vStartPos = CVector(1, 2, 3);
    task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
    Put<CVector>(g_sub.b, 0x14, CVector(7, 8, 9));
    Put<float>(g_sub.b, 0x20, 0.75f);
    Put<uint8>(g_sub.b, 0x24, 0xFF);

    // Ped moved, but the stored start pos is used (quirk) and
    // an identical detour leaves the subtask untouched.
    Put<CVector>(g_pedMatrix.b, 0x30, CVector(50, 50, 50));
    assert(task->ControlSubTask(Ped()) ==
           reinterpret_cast<CTask*>(g_sub.b));
    assert(VecNear(g_routeStart, 1, 2, 3));
    assert(Get<uint8>(g_sub.b, 0x24) == 0xFF);

    // New detour: target/radius rewritten, flags masked.
    g_routeDetour = CVector(11, 12, 13);
    assert(task->ControlSubTask(Ped()) ==
           reinterpret_cast<CTask*>(g_sub.b));
    assert(VecNear(Get<CVector>(g_sub.b, 0x14), 11, 12, 13));
    assert(Near(Get<float>(g_sub.b, 0x20), 0.75f));
    assert(Get<uint8>(g_sub.b, 0x24) ==
           static_cast<uint8>((0xFF & 0xD0) | 0x20));

    // Radius-only mismatch also rewrites (and re-masks flags).
    Put<float>(g_sub.b, 0x20, 0.5f);
    Put<uint8>(g_sub.b, 0x24, 0x0F);
    task->ControlSubTask(Ped());
    assert(Near(Get<float>(g_sub.b, 0x20), 0.75f));
    assert(Get<uint8>(g_sub.b, 0x24) == 0x20);

    // NaN detour component never compares equal: rewrites.
    g_routeDetour = CVector(std::nanf(""), 12, 13);
    Put<uint8>(g_sub.b, 0x24, 0x0F);
    task->ControlSubTask(Ped());
    assert(std::isnan(Get<CVector>(g_sub.b, 0x14).x));
    assert(Get<uint8>(g_sub.b, 0x24) == 0x20);

    task->m_pSubTask = nullptr;
    delete task;
}

void TestSerializeCreateTask() {
    ResetFakes();
    Task* task = MakeTask();
    task->m_vStartPos = CVector(1, 2, 3);
    useDataFence = 0;
    task->Serialize();
    assert(g_fenceCalls == 0);
    assert(g_serializeErrors == 0);
    assert(g_save.size() == 4 + 4 + 12 + 4 + 12);
    assert(SavedAt<int32>(0) == 514);
    assert(SavedAt<int32>(4) == 4);
    assert(VecNear(SavedAt<CVector>(8), 10, 0, 1));
    assert(Near(SavedAt<float>(20), 2.5f));
    assert(VecNear(SavedAt<CVector>(24), 20, 0, 1));
    delete task;

    // With the fence on, every value is preceded by a fence.
    ResetFakes();
    task = MakeTask();
    useDataFence = 1;
    task->Serialize();
    assert(g_fenceCalls == 5);
    assert(g_save.size() == 5 * 2 + 36);
    assert(SavedAt<uint16>(0) == 0x1234);
    assert(SavedAt<int32>(2) == 514);
    delete task;

    // CreateTask loads moveState/firePos/radius/target, in
    // that order, fence-aware; start pos stays uninitialised.
    ResetFakes();
    PushLoad<uint16>(0x1234);
    PushLoad<int32>(6);
    PushLoad<uint16>(0x1234);
    PushLoad<CVector>(CVector(1, 1, 1));
    PushLoad<uint16>(0x1234);
    PushLoad<float>(3.5f);
    PushLoad<uint16>(0x1234);
    PushLoad<CVector>(CVector(2, 2, 2));
    useDataFence = 1;
    Task* created = static_cast<Task*>(Task::CreateTask());
    assert(useDataFence == 1); // restored after each load
    assert(g_loadPos == g_load.size());
    assert(created->m_iMoveState == 6);
    assert(VecNear(created->m_vFirePos, 1, 1, 1));
    assert(Near(created->m_fFireRadius, 3.5f));
    assert(VecNear(created->m_vTarget, 2, 2, 2));
    assert(Get<uint8>(created, 0x38) == 0xAB);
    delete created;
    useDataFence = 0;
}

} // namespace

int main() {
    TestCtorCloneDtor();
    TestComputeDetourTarget();
    TestCreateFirstSubTask();
    TestControlSubTask();
    TestSerializeCreateTask();
    std::printf("test_task_complex_walk_round_fire: OK\n");
    return 0;
}
