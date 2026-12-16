// Host tests for CTaskComplexGoToPointShooting
// (source/game/Task/TaskComplexGoToPointShooting.cpp).
// Recording fakes for every external; stubs for
// already-reversed symbols (the Aiming base, CTask
// new/delete/StopTimer, storage and pool getters) are weak
// (attribute in front of the out-of-line definition), the
// not-yet-reversed CTaskComplex base slots and the
// fence/error/pool-ref helpers are strong fakes (they
// override the weak inert stubs in collision_stubs.cpp).
// No libc/libm/std:: stubs and no vtable/typeinfo stub for
// this class; the base typeinfo is weak. The Aiming ctor
// stub mirrors the reversed Aiming stores so the
// delegation, Clone and CreateTask can be checked end to
// end. Reversed != verified: these tests pin the behaviour
// read from the disassembly, not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>
#include <utility>
#include <vector>

#include "game/Task/TaskComplexGoToPointShooting.h"

#define CHECK(x)                                             \
    do {                                                     \
        if (!(x)) {                                          \
            std::printf("FAIL %s:%d %s\n", __FILE__,         \
                        __LINE__, #x);                       \
            std::exit(1);                                    \
        }                                                    \
    } while (0)

namespace {
using Task = CTaskComplexGoToPointShooting;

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
bool Near(float a, float b) { return std::fabs(a - b) < 1e-4f; }

Raw g_entity, g_poolPed, g_poolVehicle, g_poolObject, g_sub;
std::vector<std::size_t> g_allocSizes;
int g_taskDeletes = 0;
int g_aimingCtorCalls = 0, g_aimingDtorCalls = 0;
int32 g_ctorMoveState = -1;
CVector g_ctorMovePos, g_ctorAimPos;
const void* g_ctorEntity = nullptr;
float g_ctorRadius = -1, g_ctorSlow = -1;
int g_nextCalls = 0, g_firstCalls = 0, g_controlCalls = 0;
int g_fenceCalls = 0, g_serializeErrors = 0;
int32 g_errorExpected = -1, g_errorActual = -1;
std::vector<uint8> g_save, g_load;
std::size_t g_loadPos = 0;
int g_getPedCalls = 0, g_getVehicleCalls = 0;
int g_getObjectCalls = 0;
int32 g_lastPoolRef = -1;

CEntity* Entity() {
    return reinterpret_cast<CEntity*>(g_entity.b);
}

void ResetFakes() {
    for (Raw* r : {&g_entity, &g_poolPed, &g_poolVehicle,
                   &g_poolObject, &g_sub})
        std::memset(r->b, 0, sizeof(r->b));
    g_allocSizes.clear();
    g_taskDeletes = 0;
    g_aimingCtorCalls = g_aimingDtorCalls = 0;
    g_nextCalls = g_firstCalls = g_controlCalls = 0;
    g_fenceCalls = 0;
    g_serializeErrors = 0;
    g_save.clear();
    g_load.clear();
    g_loadPos = 0;
    g_getPedCalls = g_getVehicleCalls = g_getObjectCalls = 0;
}

Task* MakeTask() {
    return new Task(4, CVector(10, 20, 30), Entity(),
                    CVector(1, 2, 3), 2.5f, 6.0f);
}

template <typename T>
void AppendLoad(T value, bool fence = false) {
    if (fence) {
        g_load.push_back(0x34);
        g_load.push_back(0x12);
    }
    const uint8* p = reinterpret_cast<const uint8*>(&value);
    g_load.insert(g_load.end(), p, p + sizeof(T));
}
template <typename T>
T ReadSave(std::size_t pos) {
    T value;
    std::memcpy(&value, g_save.data() + pos, sizeof(T));
    return value;
}

struct Derived924 : Task {
    Derived924()
        : Task(4, CVector(10, 20, 30), Entity(),
               CVector(1, 2, 3), 2.5f, 6.0f) {}
    int32 GetTaskType() const override { return 924; }
};
} // namespace

extern uint8 useDataFenceStub asm("UseDataFence");
uint8 useDataFenceStub = 0;

// --- weak stubs (already reversed) -------------------------
extern "C" {
__attribute__((weak)) char aimingTypeInfo[32]
    asm("_ZTI27CTaskComplexGoToPointAiming");
__attribute__((weak)) void StubAimingCtor(
    void* self, int32 moveState, const CVector* movePos,
    void* aimEntity, CVector aimPos, float radius, float slow)
    asm("_ZN27CTaskComplexGoToPointAimingC2EiRK7CVectorP7CEnt"
        "ityS0_ff");
__attribute__((weak)) void StubAimingCtor(
    void* self, int32 moveState, const CVector* movePos,
    void* aimEntity, CVector aimPos, float radius,
    float slow) {
    ++g_aimingCtorCalls;
    g_ctorMoveState = moveState;
    g_ctorMovePos = *movePos;
    g_ctorEntity = aimEntity;
    g_ctorAimPos = aimPos;
    g_ctorRadius = radius;
    g_ctorSlow = slow;
    // Mirrors the reversed Aiming stores (incl. only bit0
    // of the flag byte being set).
    Put<void*>(self, 0x10, nullptr);
    Put<int32>(self, 0x18, moveState);
    Put<void*>(self, 0x20, aimEntity);
    Put<CVector>(self, 0x28, aimPos);
    Put<CVector>(self, 0x34, *movePos);
    Put<float>(self, 0x40, radius);
    Put<float>(self, 0x44, slow);
    Put<uint8>(self, 0x48,
               uint8(Get<uint8>(self, 0x48) | 0x01));
}
__attribute__((weak)) void StubAimingDtor(void*)
    asm("_ZN27CTaskComplexGoToPointAimingD2Ev");
__attribute__((weak)) void StubAimingDtor(void*) {
    ++g_aimingDtorCalls;
}
__attribute__((weak)) void* StubAimingNext(void*, void*)
    asm("_ZN27CTaskComplexGoToPointAiming17CreateNextSubTaskE"
        "P4CPed");
__attribute__((weak)) void* StubAimingNext(void*, void*) {
    ++g_nextCalls;
    return g_sub.b;
}
__attribute__((weak)) void* StubAimingFirst(void*, void*)
    asm("_ZN27CTaskComplexGoToPointAiming18CreateFirstSubTask"
        "EP4CPed");
__attribute__((weak)) void* StubAimingFirst(void*, void*) {
    ++g_firstCalls;
    return g_sub.b;
}
__attribute__((weak)) void* StubAimingControl(void*, void*)
    asm("_ZN27CTaskComplexGoToPointAiming14ControlSubTaskEP4C"
        "Ped");
__attribute__((weak)) void* StubAimingControl(void*, void*) {
    ++g_controlCalls;
    return g_sub.b;
}
__attribute__((weak)) void* StubTaskNew(std::size_t size)
    asm("_ZN5CTasknwEm");
__attribute__((weak)) void* StubTaskNew(std::size_t size) {
    g_allocSizes.push_back(size);
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size);
    return p;
}
__attribute__((weak)) void StubTaskDelete(void* p)
    asm("_ZN5CTaskdlEPv");
__attribute__((weak)) void StubTaskDelete(void* p) {
    ++g_taskDeletes;
    std::free(p);
}
__attribute__((weak)) void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
__attribute__((weak)) void StubStopTimer(void*, const void*) {}
__attribute__((weak)) void StubSave(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
__attribute__((weak)) void StubSave(void* data, int32 size) {
    const uint8* p = static_cast<const uint8*>(data);
    g_save.insert(g_save.end(), p, p + size);
}
__attribute__((weak)) void StubLoad(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
__attribute__((weak)) void StubLoad(void* data, int32 size) {
    std::memcpy(data, g_load.data() + g_loadPos,
                static_cast<std::size_t>(size));
    g_loadPos += static_cast<std::size_t>(size);
}
__attribute__((weak)) void* StubGetPed(int32 ref)
    asm("_ZN6CPools6GetPedEi");
__attribute__((weak)) void* StubGetPed(int32 ref) {
    ++g_getPedCalls;
    g_lastPoolRef = ref;
    return g_poolPed.b;
}
__attribute__((weak)) void* StubGetVehicle(int32 ref)
    asm("_ZN6CPools10GetVehicleEi");
__attribute__((weak)) void* StubGetVehicle(int32 ref) {
    ++g_getVehicleCalls;
    g_lastPoolRef = ref;
    return g_poolVehicle.b;
}
__attribute__((weak)) void* StubGetObject(int32 ref)
    asm("_ZN6CPools9GetObjectEi");
__attribute__((weak)) void* StubGetObject(int32 ref) {
    ++g_getObjectCalls;
    g_lastPoolRef = ref;
    return g_poolObject.b;
}
} // extern "C"

// --- strong stubs (not yet reversed / wrapper-known) -------
extern "C" {
void* StubGetSubTask(const void* self)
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
bool StubComplexAbort(void*, void*, int32, const void*)
    asm("_ZN12CTaskComplex13MakeAbortableEP4CPediPK6CEvent");
bool StubComplexAbort(void*, void*, int32, const void*) {
    return true;
}
void StubAddFence() asm("_Z12AddDataFencev");
void StubAddFence() {
    ++g_fenceCalls;
    g_save.push_back(0x34);
    g_save.push_back(0x12);
}
void StubSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");
void StubSerializeError(int32 expected, int32 actual) {
    ++g_serializeErrors;
    g_errorExpected = expected;
    g_errorActual = actual;
}
int32 StubGettPoolPedRef(void*) asm("_Z14GettPoolPedRefP4CPed");
int32 StubGettPoolPedRef(void*) { return 111; }
int32 StubGettPoolVehicleRef(void*)
    asm("_Z18GettPoolVehicleRefP8CVehicle");
int32 StubGettPoolVehicleRef(void*) { return 222; }
int32 StubGettPoolObjRef(void*) asm("_Z14GettPoolObjRefP7CObject");
int32 StubGettPoolObjRef(void*) { return 333; }
} // extern "C"

namespace {

void TestCtorCloneDtor() {
    ResetFakes();
    Task* task = MakeTask();
    CHECK(g_allocSizes.back() == 0x50);
    CHECK(g_aimingCtorCalls == 1);
    CHECK(g_ctorMoveState == 4);
    CHECK(Near(g_ctorMovePos.y, 20));
    CHECK(g_ctorEntity == g_entity.b);
    CHECK(Near(g_ctorAimPos.z, 3));
    CHECK(Near(g_ctorRadius, 2.5f));
    CHECK(Near(g_ctorSlow, 6.0f));
    // 901, not the Aiming 924.
    CHECK(task->GetTaskType() == 901);
    CHECK(task->m_iMoveState == 4);
    CHECK(task->m_pAimEntity == Entity());
    CHECK(Near(task->m_vecAimPos.z, 3));
    CHECK(Near(task->m_vecMovePos.y, 20));
    CHECK(Near(task->m_fMoveTargetRadius, 2.5f));
    CHECK(Near(task->m_fSlowDownDistance, 6.0f));
    CHECK(task->m_bNewTarget);
    // Untouched flag bits/pad keep the allocation bytes.
    CHECK(Get<uint8>(task, 0x48) == 0xAB);
    CHECK(Get<uint8>(task, 0x49) == 0xAB);

    // Inherited Aiming subtask slots dispatch to the base.
    CHECK(task->CreateNextSubTask(nullptr) ==
          reinterpret_cast<CTask*>(g_sub.b));
    CHECK(task->CreateFirstSubTask(nullptr) ==
          reinterpret_cast<CTask*>(g_sub.b));
    CHECK(task->ControlSubTask(nullptr) ==
          reinterpret_cast<CTask*>(g_sub.b));
    CHECK(g_nextCalls == 1 && g_firstCalls == 1 &&
          g_controlCalls == 1);

    Task* cloned = static_cast<Task*>(task->Clone());
    CHECK(g_allocSizes.back() == 0x50);
    CHECK(cloned->GetTaskType() == 901);
    CHECK(cloned->m_iMoveState == 4);
    CHECK(cloned->m_pAimEntity == Entity());
    CHECK(Near(cloned->m_vecMovePos.y, 20));
    CHECK(Near(cloned->m_vecAimPos.z, 3));
    CHECK(Near(cloned->m_fMoveTargetRadius, 2.5f));
    CHECK(Near(cloned->m_fSlowDownDistance, 6.0f));
    delete cloned;
    CHECK(g_aimingDtorCalls == 1);
    CHECK(g_taskDeletes == 1);
    delete task;
    CHECK(g_aimingDtorCalls == 2);
    CHECK(g_taskDeletes == 2);

    // Null aim entity passes straight through.
    ResetFakes();
    task = new Task(7, CVector(1, 2, 3), nullptr,
                    CVector(0, 0, 0), 0.5f, 4.0f);
    CHECK(g_ctorEntity == nullptr);
    CHECK(task->m_pAimEntity == nullptr);
    delete task;
}

void TestSerialize() {
    // Entity type 2 (vehicle): type, move state, move pos,
    // entity type + pool ref, aim pos, radius, slow-down.
    ResetFakes();
    Task* task = MakeTask();
    Put<uint8>(g_entity.b, 0x5A, 0xFA); // & 7 == 2
    task->Serialize();
    CHECK(g_save.size() == 4 + 4 + 12 + 4 + 4 + 12 + 4 + 4);
    CHECK(ReadSave<int32>(0) == 901);
    CHECK(ReadSave<int32>(4) == 4);
    CHECK(Near(ReadSave<CVector>(8).y, 20));  // move pos
    CHECK(ReadSave<int32>(20) == 2);
    CHECK(ReadSave<int32>(24) == 222);
    CHECK(Near(ReadSave<CVector>(28).z, 3));  // aim pos
    CHECK(Near(ReadSave<float>(40), 2.5f));   // radius
    CHECK(Near(ReadSave<float>(44), 6.0f));   // slow-down
    delete task;

    // Types 3/4 save their refs; type 5 saves none.
    for (auto [type, ref] :
         {std::pair{3, 111}, std::pair{4, 333}}) {
        ResetFakes();
        task = MakeTask();
        Put<uint8>(g_entity.b, 0x5A, uint8(type));
        task->Serialize();
        CHECK(ReadSave<int32>(20) == type);
        CHECK(ReadSave<int32>(24) == ref);
        delete task;
    }
    ResetFakes();
    task = MakeTask();
    Put<uint8>(g_entity.b, 0x5A, 5);
    task->Serialize();
    CHECK(g_save.size() == 4 + 4 + 12 + 4 + 12 + 4 + 4);
    CHECK(ReadSave<int32>(20) == 5);
    CHECK(Near(ReadSave<CVector>(24).z, 3));
    CHECK(Near(ReadSave<float>(36), 2.5f));
    delete task;

    // Null entity: type 0. With data fence: a fence
    // before every value (7 values).
    ResetFakes();
    task = new Task(7, CVector(10, 20, 30), nullptr,
                    CVector(1, 2, 3), 2.5f, 6.0f);
    useDataFenceStub = 1;
    task->Serialize();
    useDataFenceStub = 0;
    CHECK(g_fenceCalls == 7);
    CHECK(g_save.size() ==
          7 * 2 + 4 + 4 + 12 + 4 + 12 + 4 + 4);
    CHECK(ReadSave<int32>(2) == 901);
    CHECK(ReadSave<int32>(8) == 7);
    CHECK(ReadSave<int32>(28) == 0);
    delete task;

    // Wrong task type: only the type is saved, then error.
    ResetFakes();
    Derived924 derived;
    derived.Serialize();
    CHECK(g_save.size() == 4);
    CHECK(ReadSave<int32>(0) == 924);
    CHECK(g_serializeErrors == 1);
    CHECK(g_errorExpected == 901 && g_errorActual == 924);
}

void TestCreateTask() {
    // Stream: move state, move pos, entity type + ref,
    // aim pos, radius, slow-down (not the Aiming statics).
    ResetFakes();
    AppendLoad<int32>(7);
    AppendLoad<CVector>(CVector(10, 20, 30));
    AppendLoad<int32>(3);
    AppendLoad<int32>(55);
    AppendLoad<CVector>(CVector(1, 2, 3));
    AppendLoad<float>(1.25f);
    AppendLoad<float>(9.5f);
    Task* created = static_cast<Task*>(Task::CreateTask());
    CHECK(g_allocSizes.back() == 0x50);
    CHECK(g_getPedCalls == 1 && g_lastPoolRef == 55);
    CHECK(created->GetTaskType() == 901);
    CHECK(created->m_iMoveState == 7);
    CHECK(created->m_pAimEntity ==
          reinterpret_cast<CEntity*>(g_poolPed.b));
    CHECK(Near(created->m_vecMovePos.y, 20));
    CHECK(Near(created->m_vecAimPos.z, 3));
    CHECK(Near(created->m_fMoveTargetRadius, 1.25f));
    CHECK(Near(created->m_fSlowDownDistance, 9.5f));
    CHECK(g_loadPos == g_load.size());
    delete created;

    // Vehicle/object refs resolve through their pools.
    for (auto [type, pool] :
         {std::pair{2, g_poolVehicle.b},
          std::pair{4, g_poolObject.b}}) {
        ResetFakes();
        AppendLoad<int32>(7);
        AppendLoad<CVector>(CVector(10, 20, 30));
        AppendLoad<int32>(type);
        AppendLoad<int32>(66);
        AppendLoad<CVector>(CVector(1, 2, 3));
        AppendLoad<float>(1.25f);
        AppendLoad<float>(9.5f);
        created = static_cast<Task*>(Task::CreateTask());
        CHECK(created->m_pAimEntity ==
              reinterpret_cast<CEntity*>(pool));
        CHECK(g_loadPos == g_load.size());
        delete created;
    }
    CHECK(g_getObjectCalls == 1);

    // Ref -1 and unknown type: null entity; unknown type
    // consumes no ref.
    ResetFakes();
    AppendLoad<int32>(7);
    AppendLoad<CVector>(CVector(10, 20, 30));
    AppendLoad<int32>(2);
    AppendLoad<int32>(-1);
    AppendLoad<CVector>(CVector(1, 2, 3));
    AppendLoad<float>(1.25f);
    AppendLoad<float>(9.5f);
    created = static_cast<Task*>(Task::CreateTask());
    CHECK(created->m_pAimEntity == nullptr);
    CHECK(g_getVehicleCalls == 0);
    delete created;

    ResetFakes();
    AppendLoad<int32>(7);
    AppendLoad<CVector>(CVector(10, 20, 30));
    AppendLoad<int32>(9);
    AppendLoad<CVector>(CVector(1, 2, 3));
    AppendLoad<float>(1.25f);
    AppendLoad<float>(9.5f);
    created = static_cast<Task*>(Task::CreateTask());
    CHECK(created->m_pAimEntity == nullptr);
    CHECK(g_loadPos == g_load.size());
    delete created;

    // With data fence: a fence before every value, and
    // UseDataFence is restored afterwards.
    ResetFakes();
    AppendLoad<int32>(7, true);
    AppendLoad<CVector>(CVector(10, 20, 30), true);
    AppendLoad<int32>(4, true);
    AppendLoad<int32>(66, true);
    AppendLoad<CVector>(CVector(1, 2, 3), true);
    AppendLoad<float>(1.25f, true);
    AppendLoad<float>(9.5f, true);
    useDataFenceStub = 1;
    created = static_cast<Task*>(Task::CreateTask());
    CHECK(useDataFenceStub == 1);
    useDataFenceStub = 0;
    CHECK(g_getObjectCalls == 1 && g_lastPoolRef == 66);
    CHECK(created->m_pAimEntity ==
          reinterpret_cast<CEntity*>(g_poolObject.b));
    CHECK(g_loadPos == g_load.size());
    delete created;
}

} // namespace

int main() {
    TestCtorCloneDtor();
    TestSerialize();
    TestCreateTask();
    std::printf(
        "test_task_complex_go_to_point_shooting: OK\n");
    return 0;
}
