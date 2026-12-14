// Host tests for CTaskComplexEvasiveDiveAndGetUp
// (source/game/Task/TaskComplexEvasiveDiveAndGetUp.cpp).
// Recording fakes for every external; stubs for
// already-reversed symbols are weak (attribute in front), the
// rest are strong and live only here. No libc/libm/std::
// stubs (malloc/free are the real ones); inline subtask
// vtables are weak externs in the .cpp and stay null here, so
// those vtable pointers read as 0x10. The base-class typeinfo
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

#include "game/Task/TaskComplexEvasiveDiveAndGetUp.h"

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

Raw g_ped, g_sub, g_vehicle, g_assoc;
void* g_subVtable[16];
int g_subType = 503;
bool g_subAbort = true;
int g_subAbortCalls = 0, g_subAbortPriority = -1;

int32 FakeSubType(const void*) { return g_subType; }
bool FakeSubAbort(const void*, void*, int32 priority,
                  const void*) {
    ++g_subAbortCalls;
    g_subAbortPriority = priority;
    return g_subAbort;
}

std::vector<std::size_t> g_allocSizes;
int g_taskSimpleCtorCalls = 0, g_getUpCtorCalls = 0;
int g_achieveCtorCalls = 0;
float g_achieveArgs[3] = {};
int g_registerCalls = 0, g_cleanUpCalls = 0;
void* g_registerEntity = nullptr;
void** g_registerRef = nullptr;
int g_assocCalls = 0;
uint32 g_assocAnim = 0;
void* g_assocClump = nullptr;
bool g_assocFound = true;
float g_headingArgs[4] = {};
int g_fenceCalls = 0, g_serializeErrors = 0;
int32 g_serializeErrorArgs[2] = {};
std::vector<char> g_save, g_load;
std::size_t g_loadPos = 0;

void ResetFakes() {
    g_subType = 503;
    g_subAbort = true;
    g_subAbortCalls = 0;
    g_subAbortPriority = -1;
    g_allocSizes.clear();
    g_taskSimpleCtorCalls = g_getUpCtorCalls = 0;
    g_achieveCtorCalls = 0;
    g_registerCalls = g_cleanUpCalls = 0;
    g_registerEntity = nullptr;
    g_registerRef = nullptr;
    g_assocCalls = 0;
    g_assocAnim = 0;
    g_assocClump = nullptr;
    g_assocFound = true;
    g_fenceCalls = g_serializeErrors = 0;
    g_save.clear();
    g_load.clear();
    g_loadPos = 0;
    std::memset(g_ped.b, 0, sizeof(g_ped.b));
    std::memset(g_sub.b, 0, sizeof(g_sub.b));
    std::memset(g_assoc.b, 0, sizeof(g_assoc.b));
    for (void*& slot : g_subVtable)
        slot = nullptr;
    g_subVtable[5] = reinterpret_cast<void*>(&FakeSubType);
    g_subVtable[7] = reinterpret_cast<void*>(&FakeSubAbort);
    Put<void*>(g_sub.b, 0, g_subVtable);
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CVehicle* Vehicle() {
    return reinterpret_cast<CVehicle*>(g_vehicle.b);
}
using Task = CTaskComplexEvasiveDiveAndGetUp;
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
__attribute__((weak)) float StubLimit(float angle)
    asm("_ZN8CGeneral16LimitRadianAngleEf");
__attribute__((weak)) float StubLimit(float angle) {
    return angle + 10.0f; // visible in the result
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
    return ref == 42 ? static_cast<void*>(g_vehicle.b) : nullptr;
}
__attribute__((weak)) void* StubAssoc(void* clump, uint32 anim)
    asm("_Z30RpAnimBlendClumpGetAssociationP7RpClumpj");
__attribute__((weak)) void* StubAssoc(void* clump, uint32 anim) {
    ++g_assocCalls;
    g_assocClump = clump;
    g_assocAnim = anim;
    return g_assocFound ? static_cast<void*>(g_assoc.b) : nullptr;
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
void StubGetUpCtor(void* self) asm("_ZN16CTaskSimpleGetUpC1Ev");
void StubGetUpCtor(void* self) {
    ++g_getUpCtorCalls;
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
int32 StubPoolRef(void* vehicle) asm("_Z18GettPoolVehicleRefP8CVehicle");
int32 StubPoolRef(void* vehicle) {
    return vehicle == g_vehicle.b ? 42 : -7;
}
void StubFence() asm("_Z12AddDataFencev");
void StubFence() { ++g_fenceCalls; }
void StubSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");
void StubSerializeError(int32 expected, int32 actual) {
    ++g_serializeErrors;
    g_serializeErrorArgs[0] = expected;
    g_serializeErrorArgs[1] = actual;
}
} // extern "C"

int main() {
    const CVector dir(1.5f, -2.5f, 3.5f);

    // Ctor / Clone / GetTaskType / dtor reference handling.
    ResetFakes();
    {
        Task* task = new Task(Vehicle(), 900, dir, true);
        assert(task->GetTaskType() == 504);
        assert(task->m_pTargetVehicle == Vehicle());
        assert(task->m_iUnconsciousTime == 900);
        assert(task->m_vDiveDir.x == 1.5f &&
               task->m_vDiveDir.y == -2.5f &&
               task->m_vDiveDir.z == 3.5f);
        assert(task->m_bAchieveHeadingFirst);
        assert(task->m_pSubTask == nullptr &&
               task->m_pParent == nullptr);
        // Pad bytes untouched by the ctor (quirk).
        assert(Get<uint8>(task, 0x31) == 0xAB);
        assert(Get<uint8>(task, 0x37) == 0xAB);
        assert(g_registerCalls == 1);
        assert(g_registerEntity == g_vehicle.b);
        assert(g_registerRef ==
               reinterpret_cast<void**>(&task->m_pTargetVehicle));
        assert(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x38);

        Task* clone = static_cast<Task*>(task->Clone());
        assert(clone->m_pTargetVehicle == Vehicle());
        assert(clone->m_iUnconsciousTime == 900);
        assert(clone->m_vDiveDir.y == -2.5f);
        assert(clone->m_bAchieveHeadingFirst);
        assert(g_registerCalls == 2);
        delete clone;
        assert(g_cleanUpCalls == 1);
        delete task;
        assert(g_cleanUpCalls == 2);
    }
    ResetFakes();
    {
        Task* task = new Task(nullptr, 0, dir, false);
        assert(g_registerCalls == 0);
        assert(!task->m_bAchieveHeadingFirst);
        delete task;
        assert(g_cleanUpCalls == 0);
    }

    // ComputeTargetHeading.
    ResetFakes();
    {
        Task task(nullptr, 0, dir, false);
        assert(task.ComputeTargetHeading() == 1.25f);
        assert(g_headingArgs[0] == 1.5f &&
               g_headingArgs[1] == -2.5f &&
               g_headingArgs[2] == 0.0f &&
               g_headingArgs[3] == 0.0f);
    }

    // CreateSubTask for every type + CreateFirstSubTask.
    ResetFakes();
    {
        Task task(Vehicle(), 900, dir, false);
        CTask* sub = task.CreateFirstSubTask(Ped()); // 503 dive
        assert(sub != nullptr && g_allocSizes.back() == 0x28);
        assert(Get<void*>(sub, 0) ==
               reinterpret_cast<void*>(std::size_t(0x10)));
        assert(Get<void*>(sub, 0x10) == g_vehicle.b);
        assert(Get<uint8>(sub, 0x18) == 0);
        assert(Get<uint8>(sub, 0x19) == 0xAB); // untouched
        assert(Get<void*>(sub, 0x20) == nullptr);
        assert(g_taskSimpleCtorCalls == 1);
        assert(g_registerCalls == 2); // ctor + dive subtask
        assert(g_registerRef ==
               reinterpret_cast<void**>(
                   static_cast<char*>(static_cast<void*>(sub)) +
                   0x10));
        std::free(sub);

        sub = task.CreateSubTask(202); // Pause
        assert(sub != nullptr && g_allocSizes.back() == 0x20);
        assert(Get<void*>(sub, 0) ==
               reinterpret_cast<void*>(std::size_t(0x10)));
        assert(Get<void*>(sub, 0x10) == nullptr);
        assert(Get<uint16>(sub, 0x18) == 0);
        assert(Get<uint8>(sub, 0x1A) == 0xAB); // untouched
        assert(Get<int32>(sub, 0x1C) == 900);
        std::free(sub);

        sub = task.CreateSubTask(205); // GetUp, real ctor
        assert(sub != nullptr && g_allocSizes.back() == 0x20);
        assert(g_getUpCtorCalls == 1);
        std::free(sub);

        sub = task.CreateSubTask(902); // AchieveHeading
        assert(sub != nullptr && g_allocSizes.back() == 0x20);
        assert(g_achieveCtorCalls == 1);
        assert(g_achieveArgs[0] == 1.25f); // ComputeTargetHeading
        assert(g_achieveArgs[1] == 2.0f);
        assert(g_achieveArgs[2] == 0.2f); // ms_fHeadingTolerance
        std::free(sub);

        assert(task.CreateSubTask(1302) == nullptr);
        assert(task.CreateSubTask(504) == nullptr);
        assert(task.CreateSubTask(0) == nullptr);
    }
    ResetFakes();
    {
        Task task(nullptr, 0, dir, true);
        CTask* sub = task.CreateFirstSubTask(Ped()); // 902 first
        assert(sub != nullptr && g_achieveCtorCalls == 1);
        std::free(sub);
        // Dive without a vehicle registers nothing.
        sub = task.CreateSubTask(503);
        assert(Get<void*>(sub, 0x10) == nullptr);
        assert(g_registerCalls == 0);
        std::free(sub);
    }

    // CreateNextSubTask chain + ControlSubTask.
    ResetFakes();
    {
        Task task(Vehicle(), 900, dir, false);
        assert(task.ControlSubTask(Ped()) == nullptr);
        SetSub(&task);
        assert(task.ControlSubTask(Ped()) ==
               reinterpret_cast<CTask*>(g_sub.b));

        g_subType = 902;
        CTask* sub = task.CreateNextSubTask(Ped()); // -> dive
        assert(sub != nullptr && g_allocSizes.back() == 0x28);
        std::free(sub);
        g_subType = 503;
        sub = task.CreateNextSubTask(Ped()); // -> Pause
        assert(sub != nullptr && Get<int32>(sub, 0x1C) == 900);
        std::free(sub);
        // Pause -> GetUp turns the ped heading by -pi/2 after
        // LimitRadianAngle (fake adds 10) and writes both
        // heading fields.
        Put<float>(g_ped.b, 0x6C4, 0.5f);
        Put<float>(g_ped.b, 0x6C8, -99.0f);
        g_subType = 202;
        sub = task.CreateNextSubTask(Ped());
        assert(sub != nullptr && g_getUpCtorCalls == 1);
        const float expected = 0.5f + 10.0f - 1.5707963705062866f;
        assert(Get<float>(g_ped.b, 0x6C4) == expected);
        assert(Get<float>(g_ped.b, 0x6C8) == expected);
        std::free(sub);
        g_subType = 205;
        assert(task.CreateNextSubTask(Ped()) == nullptr);
        g_subType = 504;
        assert(task.CreateNextSubTask(Ped()) == nullptr);
    }

    // MakeAbortable.
    ResetFakes();
    {
        Task task(nullptr, 0, dir, false);
        SetSub(&task);
        Put<void*>(g_ped.b, 0x20, g_vehicle.b); // clump stand-in
        Put<float>(g_assoc.b, 0x34, 3.0f);
        // Priority 2 + aborted: anim 127 assoc forced -1000.
        g_subAbort = true;
        assert(task.MakeAbortable(Ped(), 2, nullptr));
        assert(g_subAbortCalls == 1 && g_subAbortPriority == 2);
        assert(g_assocCalls == 1 && g_assocAnim == 127);
        assert(g_assocClump == g_vehicle.b);
        assert(Get<float>(g_assoc.b, 0x34) == -1000.0f);
        // Priority 2 but not aborted: no assoc touch.
        g_subAbort = false;
        Put<float>(g_assoc.b, 0x34, 3.0f);
        assert(!task.MakeAbortable(Ped(), 2, nullptr));
        assert(g_assocCalls == 1);
        assert(Get<float>(g_assoc.b, 0x34) == 3.0f);
        // Other priorities: result passes through untouched.
        g_subAbort = true;
        assert(task.MakeAbortable(Ped(), 1, nullptr));
        assert(task.MakeAbortable(Ped(), 0, nullptr));
        assert(g_assocCalls == 1);
        // Missing assoc is fine.
        g_assocFound = false;
        assert(task.MakeAbortable(Ped(), 2, nullptr));
        assert(g_assocCalls == 2);
    }

    // Serialize / CreateTask round trip.
    ResetFakes();
    {
        Task* task = new Task(Vehicle(), 900, dir, true);
        useDataFence = 1;
        task->Serialize();
        assert(g_fenceCalls == 5);
        assert(g_save.size() == 4 + 4 + 4 + 12 + 1);
        int32 type, ref, unconscious;
        float vec[3];
        std::memcpy(&type, g_save.data(), 4);
        std::memcpy(&ref, g_save.data() + 4, 4);
        std::memcpy(&unconscious, g_save.data() + 8, 4);
        std::memcpy(vec, g_save.data() + 12, 12);
        assert(type == 504 && ref == 42 && unconscious == 900);
        assert(vec[0] == 1.5f && vec[1] == -2.5f &&
               vec[2] == 3.5f);
        assert(static_cast<uint8>(g_save[24]) == 1);
        delete task;

        const uint16 fence = 0;
        PushLoad(fence);
        PushLoad<int32>(42);
        PushLoad(fence);
        PushLoad<int32>(777);
        PushLoad(fence);
        PushLoad(dir);
        PushLoad(fence);
        PushLoad<uint8>(1);
        CTask* created = Task::CreateTask();
        Task* createdTask = static_cast<Task*>(created);
        assert(createdTask->m_pTargetVehicle == Vehicle());
        assert(createdTask->m_iUnconsciousTime == 777);
        assert(createdTask->m_vDiveDir.z == 3.5f);
        assert(createdTask->m_bAchieveHeadingFirst);
        assert(g_registerCalls == 2); // serialize task + created
        delete created;
        useDataFence = 0;
    }
    ResetFakes();
    {
        // No vehicle: ref -1 both ways.
        Task* task = new Task(nullptr, 5, dir, false);
        task->Serialize();
        int32 ref;
        std::memcpy(&ref, g_save.data() + 4, 4);
        assert(ref == -1);
        assert(static_cast<uint8>(g_save[24]) == 0);
        delete task;
        PushLoad<int32>(-1);
        PushLoad<int32>(5);
        PushLoad(dir);
        PushLoad<uint8>(0);
        CTask* created = Task::CreateTask();
        assert(static_cast<Task*>(created)->m_pTargetVehicle ==
               nullptr);
        delete created;
    }

    std::printf("all tests passed\n");
    return 0;
}
