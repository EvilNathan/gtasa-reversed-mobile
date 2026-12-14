// Host tests for CTaskComplexEvasiveStep
// (source/game/Task/TaskComplexEvasiveStep.cpp).
// Recording fakes for every external; stubs for
// already-reversed symbols are weak (attribute in front), the
// rest are strong and live only here. No libc/libm/std::
// stubs (malloc/free are the real ones); the inline subtask
// vtable is a weak extern in the .cpp and stays null here, so
// that vtable pointer reads as 0x10. The base-class typeinfo
// is provided like the other task tests. Reversed !=
// verified: these tests pin the behaviour read from the
// disassembly, not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>
#include <vector>

#include "game/Task/TaskComplexEvasiveStep.h"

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

Raw g_ped, g_sub, g_entity;
void* g_subVtable[16];
int g_subType = 902;

int32 FakeSubType(const void*) { return g_subType; }

std::vector<std::size_t> g_allocSizes;
int g_taskSimpleCtorCalls = 0, g_achieveCtorCalls = 0;
float g_achieveArgs[3] = {};
int g_registerCalls = 0, g_cleanUpCalls = 0;
void* g_registerEntity = nullptr;
void** g_registerRef = nullptr;
float g_headingArgs[4] = {};
int g_fenceCalls = 0, g_serializeErrors = 0;
int g_poolRefCalls[3] = {}; // vehicle, ped, object
int g_getCalls[3] = {};
std::vector<char> g_save, g_load;
std::size_t g_loadPos = 0;

void ResetFakes() {
    g_subType = 902;
    g_allocSizes.clear();
    g_taskSimpleCtorCalls = g_achieveCtorCalls = 0;
    g_registerCalls = g_cleanUpCalls = 0;
    g_registerEntity = nullptr;
    g_registerRef = nullptr;
    g_fenceCalls = g_serializeErrors = 0;
    g_poolRefCalls[0] = g_poolRefCalls[1] = g_poolRefCalls[2] = 0;
    g_getCalls[0] = g_getCalls[1] = g_getCalls[2] = 0;
    g_save.clear();
    g_load.clear();
    g_loadPos = 0;
    std::memset(g_ped.b, 0, sizeof(g_ped.b));
    std::memset(g_sub.b, 0, sizeof(g_sub.b));
    std::memset(g_entity.b, 0, sizeof(g_entity.b));
    for (void*& slot : g_subVtable)
        slot = nullptr;
    g_subVtable[5] = reinterpret_cast<void*>(&FakeSubType);
    Put<void*>(g_sub.b, 0, g_subVtable);
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CEntity* Entity() {
    return reinterpret_cast<CEntity*>(g_entity.b);
}
using Task = CTaskComplexEvasiveStep;
void SetSub(Task* task) {
    task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
}
template <typename T>
void PushLoad(T value) {
    const char* p = reinterpret_cast<const char*>(&value);
    g_load.insert(g_load.end(), p, p + sizeof(T));
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");
uint8 useDataFence asm("UseDataFence") = 0;
float headingTolerance
    asm("_ZN25CTaskSimpleAchieveHeading20ms_fHeadingToleranceE") =
        0.2f;
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void StubSave(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
__attribute__((weak)) void StubSave(void* data, int32 size) {
    const char* p = static_cast<const char*>(data);
    g_save.insert(g_save.end(), p, p + size);
}
__attribute__((weak)) void StubLoad(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
__attribute__((weak)) void StubLoad(void* data, int32 size) {
    std::memcpy(data, g_load.data() + g_loadPos, size);
    g_loadPos += size;
}
__attribute__((weak)) float StubRadian(float x1, float y1,
                                       float x2, float y2)
    asm("_ZN8CGeneral27GetRadianAngleBetweenPointsEffff");
__attribute__((weak)) float StubRadian(float x1, float y1,
                                       float x2, float y2) {
    g_headingArgs[0] = x1;
    g_headingArgs[1] = y1;
    g_headingArgs[2] = x2;
    g_headingArgs[3] = y2;
    return 1.25f;
}
__attribute__((weak)) void StubRegister(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
__attribute__((weak)) void StubRegister(void* entity,
                                         void** ref) {
    ++g_registerCalls;
    g_registerEntity = entity;
    g_registerRef = ref;
}
__attribute__((weak)) void StubCleanUp(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
__attribute__((weak)) void StubCleanUp(void*, void**) {
    ++g_cleanUpCalls;
}
__attribute__((weak)) void* StubGetVehicle(int32 ref)
    asm("_ZN6CPools10GetVehicleEi");
__attribute__((weak)) void* StubGetVehicle(int32 ref) {
    ++g_getCalls[0];
    return ref == 42 ? static_cast<void*>(g_entity.b) : nullptr;
}
__attribute__((weak)) void* StubGetPed(int32 ref)
    asm("_ZN6CPools6GetPedEi");
__attribute__((weak)) void* StubGetPed(int32 ref) {
    ++g_getCalls[1];
    return ref == 43 ? static_cast<void*>(g_entity.b) : nullptr;
}
__attribute__((weak)) void* StubGetObject(int32 ref)
    asm("_ZN6CPools9GetObjectEi");
__attribute__((weak)) void* StubGetObject(int32 ref) {
    ++g_getCalls[2];
    return ref == 44 ? static_cast<void*>(g_entity.b) : nullptr;
}
} // extern "C"

// --- strong stubs (not yet reversed) ----------------------------
extern "C" {
void* StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* StubTaskNew(std::size_t size) {
    g_allocSizes.push_back(size);
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size); // poison: untouched bytes visible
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
void* StubGetSubTask(const void* self)
    asm("_ZNK12CTaskComplex10GetSubTaskEv");
void* StubGetSubTask(const void* self) {
    return Get<void*>(self, 0x10);
}
bool StubIsSimple(const void*) asm("_ZNK12CTaskComplex12IsSimpleTaskEv");
bool StubIsSimple(const void*) { return false; }
bool StubMakeAbortable(void*, void*, int32, const void*)
    asm("_ZN12CTaskComplex13MakeAbortableEP4CPediPK6CEvent");
bool StubMakeAbortable(void*, void*, int32, const void*) {
    return false;
}
void StubSetSubTask(void* self, void* sub)
    asm("_ZN12CTaskComplex10SetSubTaskEP5CTask");
void StubSetSubTask(void* self, void* sub) {
    Put<void*>(self, 0x10, sub);
}
void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
void StubTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void StubTaskSimpleCtor(void* self) {
    ++g_taskSimpleCtorCalls;
    Put<void*>(self, 0x8, nullptr);
}
void StubAchieveCtor(void* self, float a, float b, float c)
    asm("_ZN25CTaskSimpleAchieveHeadingC1Efff");
void StubAchieveCtor(void* self, float a, float b, float c) {
    ++g_achieveCtorCalls;
    g_achieveArgs[0] = a;
    g_achieveArgs[1] = b;
    g_achieveArgs[2] = c;
    Put<void*>(self, 0x8, nullptr);
}
int32 StubVehicleRef(void*) asm("_Z18GettPoolVehicleRefP8CVehicle");
int32 StubVehicleRef(void*) {
    ++g_poolRefCalls[0];
    return 42;
}
int32 StubPedRef(void*) asm("_Z14GettPoolPedRefP4CPed");
int32 StubPedRef(void*) {
    ++g_poolRefCalls[1];
    return 43;
}
int32 StubObjRef(void*) asm("_Z14GettPoolObjRefP7CObject");
int32 StubObjRef(void*) {
    ++g_poolRefCalls[2];
    return 44;
}
void StubFence() asm("_Z12AddDataFencev");
void StubFence() { ++g_fenceCalls; }
void StubSerializeError(int32, int32)
    asm("_Z19ClassSerializeErrorii");
void StubSerializeError(int32, int32) { ++g_serializeErrors; }
} // extern "C"

int main() {
    const CVector dir(1.5f, -2.5f, 3.5f);

    // Ctor / Clone / GetTaskType / dtor reference handling.
    ResetFakes();
    {
        Task* task = new Task(Entity(), dir);
        assert(task->GetTaskType() == 502);
        assert(task->m_pTargetEntity == Entity());
        assert(task->m_vMoveDir.x == 1.5f &&
               task->m_vMoveDir.y == -2.5f &&
               task->m_vMoveDir.z == 3.5f);
        assert(task->m_pSubTask == nullptr &&
               task->m_pParent == nullptr);
        // Pad bytes untouched by the ctor (quirk).
        assert(Get<uint8>(task, 0x24) == 0xAB);
        assert(Get<uint8>(task, 0x27) == 0xAB);
        assert(g_registerCalls == 1);
        assert(g_registerEntity == g_entity.b);
        assert(g_registerRef ==
               reinterpret_cast<void**>(&task->m_pTargetEntity));
        assert(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x30);

        Task* clone = static_cast<Task*>(task->Clone());
        assert(clone->m_pTargetEntity == Entity());
        assert(clone->m_vMoveDir.y == -2.5f);
        assert(g_registerCalls == 2);
        delete clone;
        assert(g_cleanUpCalls == 1);
        delete task;
        assert(g_cleanUpCalls == 2);
    }
    ResetFakes();
    {
        Task* task = new Task(nullptr, dir);
        assert(g_registerCalls == 0);
        delete task;
        assert(g_cleanUpCalls == 0);
    }

    // ComputeTargetHeading negates x/y (quirk vs dive).
    ResetFakes();
    {
        Task task(nullptr, dir);
        assert(task.ComputeTargetHeading() == 1.25f);
        assert(g_headingArgs[0] == -1.5f &&
               g_headingArgs[1] == 2.5f &&
               g_headingArgs[2] == 0.0f &&
               g_headingArgs[3] == 0.0f);
    }

    // CreateFirstSubTask (902 direct) + CreateSubTask types.
    ResetFakes();
    {
        Task task(Entity(), dir);
        CTask* sub = task.CreateFirstSubTask(Ped());
        assert(sub != nullptr && g_allocSizes.back() == 0x20);
        assert(g_achieveCtorCalls == 1);
        assert(g_achieveArgs[0] == 1.25f);
        assert(g_achieveArgs[1] == 2.0f);
        assert(g_achieveArgs[2] == 0.2f); // ms_fHeadingTolerance
        assert(g_headingArgs[0] == -1.5f);
        std::free(sub);

        sub = task.CreateSubTask(902);
        assert(sub != nullptr && g_achieveCtorCalls == 2);
        std::free(sub);

        sub = task.CreateSubTask(501); // inline EvasiveStep
        assert(sub != nullptr && g_allocSizes.back() == 0x28);
        assert(Get<void*>(sub, 0) ==
               reinterpret_cast<void*>(std::size_t(0x10)));
        assert(Get<void*>(sub, 0x10) == g_entity.b);
        assert(Get<uint8>(sub, 0x18) == 0);
        assert(Get<uint8>(sub, 0x19) == 0xAB); // untouched
        assert(Get<void*>(sub, 0x20) == nullptr);
        assert(g_taskSimpleCtorCalls == 1);
        assert(g_registerCalls == 2); // ctor + 501 subtask
        assert(g_registerRef ==
               reinterpret_cast<void**>(
                   static_cast<char*>(static_cast<void*>(sub)) +
                   0x10));
        std::free(sub);

        assert(task.CreateSubTask(1302) == nullptr);
        assert(task.CreateSubTask(502) == nullptr);
        assert(task.CreateSubTask(0) == nullptr);
    }
    ResetFakes();
    {
        // 501 without an entity registers nothing.
        Task task(nullptr, dir);
        CTask* sub = task.CreateSubTask(501);
        assert(Get<void*>(sub, 0x10) == nullptr);
        assert(g_registerCalls == 0);
        std::free(sub);
    }

    // CreateNextSubTask chain + ControlSubTask.
    ResetFakes();
    {
        Task task(Entity(), dir);
        assert(task.ControlSubTask(Ped()) == nullptr);
        SetSub(&task);
        assert(task.ControlSubTask(Ped()) ==
               reinterpret_cast<CTask*>(g_sub.b));
        g_subType = 902;
        CTask* sub = task.CreateNextSubTask(Ped()); // -> 501
        assert(sub != nullptr && g_allocSizes.back() == 0x28);
        std::free(sub);
        g_subType = 501;
        assert(task.CreateNextSubTask(Ped()) == nullptr);
        g_subType = 502;
        assert(task.CreateNextSubTask(Ped()) == nullptr);
    }

    // Serialize / CreateTask round trip, every tag.
    for (int tag = 0; tag <= 5; ++tag) {
        ResetFakes();
        const bool hasEntity = tag != 0;
        // Tag byte carries junk in the high bits: only the
        // low 3 bits count.
        Put<uint8>(g_entity.b, 0x5A,
                   static_cast<uint8>(0xF8 | tag));
        Task* task = new Task(hasEntity ? Entity() : nullptr, dir);
        useDataFence = 1;
        task->Serialize();
        const bool hasRef = tag == 2 || tag == 3 || tag == 4;
        assert(g_fenceCalls == (hasRef ? 4 : 3));
        assert(g_save.size() ==
               static_cast<std::size_t>(hasRef ? 24 : 20));
        int32 type, savedTag;
        std::memcpy(&type, g_save.data(), 4);
        std::memcpy(&savedTag, g_save.data() + 4, 4);
        assert(type == 502 && savedTag == tag);
        std::size_t vecOff = 8;
        if (hasRef) {
            int32 ref;
            std::memcpy(&ref, g_save.data() + 8, 4);
            assert(ref == 40 + tag);
            assert(g_poolRefCalls[tag - 2] == 1);
            vecOff = 12;
        }
        float vec[3];
        std::memcpy(vec, g_save.data() + vecOff, 12);
        assert(vec[0] == 1.5f && vec[1] == -2.5f &&
               vec[2] == 3.5f);
        delete task;

        const uint16 fence = 0;
        PushLoad(fence);
        PushLoad<int32>(tag);
        if (hasRef) {
            PushLoad(fence);
            PushLoad<int32>(40 + tag);
        }
        PushLoad(fence);
        PushLoad(dir);
        CTask* created = Task::CreateTask();
        Task* createdTask = static_cast<Task*>(created);
        assert(createdTask->m_pTargetEntity ==
               (hasRef ? Entity() : nullptr));
        if (hasRef)
            assert(g_getCalls[tag - 2] == 1);
        assert(createdTask->m_vMoveDir.z == 3.5f);
        assert(g_loadPos == g_load.size());
        delete created;
        useDataFence = 0;
    }
    ResetFakes();
    {
        // Ref -1 in a known tag: entity stays null, no pool
        // lookup.
        PushLoad<int32>(3);
        PushLoad<int32>(-1);
        PushLoad(dir);
        CTask* created = Task::CreateTask();
        assert(static_cast<Task*>(created)->m_pTargetEntity ==
               nullptr);
        assert(g_getCalls[1] == 0);
        assert(g_registerCalls == 0);
        delete created;
    }

    std::printf("all tests passed\n");
    return 0;
}
