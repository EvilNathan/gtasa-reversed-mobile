// Host tests for CTaskComplexEvasiveCower
// (source/game/Task/TaskComplexEvasiveCower.cpp).
// Recording fakes for every external; stubs for
// already-reversed symbols are weak (attribute in front of
// the out-of-line definition), the rest are strong and live
// only here. No libc/libm/std:: stubs (malloc/free are the
// real ones); the inline Cower subtask vtable is a weak
// extern in the .cpp and stays null here, so that vtable
// pointer reads as 0x10. The base-class typeinfo is provided
// like the other task tests (noted per instructions).
// Reversed != verified: these tests pin the behaviour read
// from the disassembly, not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "game/Task/TaskComplexEvasiveCower.h"

namespace {
struct Raw {
    alignas(8) char b[0x100];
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

Raw g_entity, g_pedEnt, g_objEnt, g_sub;
void* g_subVtable[16];
int g_subType = 902;

int32 FakeSubType(const void*) { return g_subType; }

std::vector<std::size_t> g_allocSizes;
int g_achieveCtorCalls = 0, g_runAnimCtorCalls = 0;
float g_achieveArgs[3] = {};
int32 g_runAnimGroup = -1, g_runAnimId = -1, g_runAnimType = -1;
float g_runAnimBlend = 0;
std::string g_runAnimName;
bool g_runAnimFlag = true;
int g_registerCalls = 0, g_cleanUpCalls = 0;
void* g_registerEntity = nullptr;
void** g_registerRef = nullptr;
float g_headingArgs[4] = {};
int g_fenceCalls = 0, g_serializeErrors = 0;
int32 g_serializeErrorArgs[2] = {};
int g_poolRefCalls[3] = {}; // vehicle, ped, object
int g_poolGetCalls[3] = {};
std::vector<char> g_save, g_load;
std::size_t g_loadPos = 0;

void ResetFakes() {
    g_subType = 902;
    g_allocSizes.clear();
    g_achieveCtorCalls = g_runAnimCtorCalls = 0;
    g_registerCalls = g_cleanUpCalls = 0;
    g_registerEntity = nullptr;
    g_registerRef = nullptr;
    g_fenceCalls = g_serializeErrors = 0;
    g_poolRefCalls[0] = g_poolRefCalls[1] = g_poolRefCalls[2] = 0;
    g_poolGetCalls[0] = g_poolGetCalls[1] = g_poolGetCalls[2] = 0;
    g_save.clear();
    g_load.clear();
    g_loadPos = 0;
    std::memset(g_entity.b, 0, sizeof(g_entity.b));
    std::memset(g_sub.b, 0, sizeof(g_sub.b));
    for (void*& slot : g_subVtable)
        slot = nullptr;
    g_subVtable[5] = reinterpret_cast<void*>(&FakeSubType);
    Put<void*>(g_sub.b, 0, g_subVtable);
}
CEntity* Entity() {
    return reinterpret_cast<CEntity*>(g_entity.b);
}
using Task = CTaskComplexEvasiveCower;
void SetTag(uint8 tag) { Put<uint8>(g_entity.b, 0x5A, tag); }
template <typename T>
void PushLoad(T value) {
    const char* p = reinterpret_cast<const char*>(&value);
    g_load.insert(g_load.end(), p, p + sizeof(T));
}
int32 SavedInt(std::size_t off) {
    int32 v;
    std::memcpy(&v, g_save.data() + off, 4);
    return v;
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
    ++g_poolGetCalls[0];
    return ref == 42 ? static_cast<void*>(g_entity.b) : nullptr;
}
__attribute__((weak)) void* StubGetPed(int32 ref)
    asm("_ZN6CPools6GetPedEi");
__attribute__((weak)) void* StubGetPed(int32 ref) {
    ++g_poolGetCalls[1];
    return ref == 43 ? static_cast<void*>(g_pedEnt.b) : nullptr;
}
__attribute__((weak)) void* StubGetObject(int32 ref)
    asm("_ZN6CPools9GetObjectEi");
__attribute__((weak)) void* StubGetObject(int32 ref) {
    ++g_poolGetCalls[2];
    return ref == 44 ? static_cast<void*>(g_objEnt.b) : nullptr;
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
bool StubMakeAbortable(void*, void*, int32, const void*)
    asm("_ZN12CTaskComplex13MakeAbortableEP4CPediPK6CEvent");
bool StubMakeAbortable(void*, void*, int32, const void*) {
    return false;
}
void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
void StubAchieveCtor(void* self, float a, float b, float c)
    asm("_ZN25CTaskSimpleAchieveHeadingC1Efff");
void StubAchieveCtor(void* self, float a, float b, float c) {
    ++g_achieveCtorCalls;
    g_achieveArgs[0] = a;
    g_achieveArgs[1] = b;
    g_achieveArgs[2] = c;
    Put<void*>(self, 0x8, nullptr);
}
void StubRunAnimCtor(void* self, int32 group, int32 anim,
                     float blend, int32 type, const char* name,
                     bool flag)
    asm("_ZN18CTaskSimpleRunAnimC2E12AssocGroupId11AnimationIdfiPKcb");
void StubRunAnimCtor(void* self, int32 group, int32 anim,
                     float blend, int32 type, const char* name,
                     bool flag) {
    ++g_runAnimCtorCalls;
    g_runAnimGroup = group;
    g_runAnimId = anim;
    g_runAnimBlend = blend;
    g_runAnimType = type;
    g_runAnimName = name;
    g_runAnimFlag = flag;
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
void StubSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");
void StubSerializeError(int32 expected, int32 actual) {
    ++g_serializeErrors;
    g_serializeErrorArgs[0] = expected;
    g_serializeErrorArgs[1] = actual;
}
} // extern "C"

namespace {
// Forces the Serialize type-mismatch path.
struct WrongTypeTask : Task {
    WrongTypeTask() : Task(nullptr, CVector(0, 0, 0)) {}
    int32 GetTaskType() const override { return 999; }
};
} // namespace

int main() {
    const CVector dir(1.5f, -2.5f, 3.5f);

    // Ctor / Clone / GetTaskType / dtor reference handling.
    ResetFakes();
    {
        Task* task = new Task(Entity(), dir);
        assert(task->GetTaskType() == 512);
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
               reinterpret_cast<void**>(
                   &task->m_pTargetEntity));
        assert(g_allocSizes.size() == 1 &&
               g_allocSizes[0] == 0x30);

        Task* clone = static_cast<Task*>(task->Clone());
        assert(clone->m_pTargetEntity == Entity());
        assert(clone->m_vMoveDir.y == -2.5f);
        assert(g_registerCalls == 2);
        assert(g_allocSizes.back() == 0x30);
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

    // ComputeTargetHeading negates x/y (away from move dir).
    ResetFakes();
    {
        Task task(nullptr, dir);
        assert(task.ComputeTargetHeading() == 1.25f);
        assert(g_headingArgs[0] == -1.5f &&
               g_headingArgs[1] == 2.5f &&
               g_headingArgs[2] == 0.0f &&
               g_headingArgs[3] == 0.0f);
    }

    // CreateSubTask / CreateFirstSubTask.
    ResetFakes();
    {
        Task task(Entity(), dir);
        CTask* sub = task.CreateFirstSubTask(nullptr); // 902
        assert(sub != nullptr && g_allocSizes.back() == 0x20);
        assert(g_achieveCtorCalls == 1);
        assert(g_achieveArgs[0] == 1.25f);
        assert(g_achieveArgs[1] == 2.0f);
        assert(g_achieveArgs[2] == 0.2f);
        assert(g_headingArgs[0] == -1.5f &&
               g_headingArgs[1] == 2.5f);
        std::free(sub);

        sub = task.CreateSubTask(902);
        assert(sub != nullptr && g_allocSizes.back() == 0x20);
        assert(g_achieveCtorCalls == 2);
        std::free(sub);

        sub = task.CreateSubTask(412); // inline Cower
        assert(sub != nullptr && g_allocSizes.back() == 0x30);
        assert(g_runAnimCtorCalls == 1);
        assert(g_runAnimGroup == 0 && g_runAnimId == 143);
        assert(g_runAnimBlend == 4.0f && g_runAnimType == 412);
        assert(g_runAnimName == "Cower" && !g_runAnimFlag);
        // Weak vtable is null here: pointer reads as +0x10.
        assert(Get<void*>(sub, 0) ==
               reinterpret_cast<void*>(std::size_t(0x10)));
        std::free(sub);

        assert(task.CreateSubTask(1302) == nullptr);
        assert(task.CreateSubTask(512) == nullptr);
        assert(task.CreateSubTask(0) == nullptr);
        assert(task.CreateSubTask(-1) == nullptr);
    }

    // CreateNextSubTask chain + ControlSubTask.
    ResetFakes();
    {
        Task task(nullptr, dir);
        assert(task.ControlSubTask(nullptr) == nullptr);
        task.m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
        assert(task.ControlSubTask(nullptr) ==
               reinterpret_cast<CTask*>(g_sub.b));

        g_subType = 902; // -> Cower
        CTask* sub = task.CreateNextSubTask(nullptr);
        assert(sub != nullptr && g_allocSizes.back() == 0x30);
        assert(g_runAnimCtorCalls == 1);
        std::free(sub);
        g_subType = 412; // -> finished
        assert(task.CreateNextSubTask(nullptr) == nullptr);
        g_subType = 512;
        assert(task.CreateNextSubTask(nullptr) == nullptr);
    }

    // Serialize: null entity saves type 0, no ref (quirk).
    ResetFakes();
    {
        Task task(nullptr, dir);
        useDataFence = 1;
        task.Serialize();
        useDataFence = 0;
        assert(g_fenceCalls == 3);
        assert(g_save.size() == 4 + 4 + 12);
        assert(SavedInt(0) == 512 && SavedInt(4) == 0);
        float vec[3];
        std::memcpy(vec, g_save.data() + 8, 12);
        assert(vec[0] == 1.5f && vec[1] == -2.5f &&
               vec[2] == 3.5f);
    }

    // Serialize: vehicle/ped/object tags (high bits masked).
    const struct {
        uint8 tag;
        int32 savedType;
        int32 ref;
        int pool;
    } cases[] = {{0xFA, 2, 42, 0}, {3, 3, 43, 1}, {4, 4, 44, 2}};
    for (const auto& c : cases) {
        ResetFakes();
        SetTag(c.tag);
        Task task(Entity(), dir);
        task.Serialize();
        assert(g_save.size() == 4 + 4 + 4 + 12);
        assert(SavedInt(0) == 512);
        assert(SavedInt(4) == c.savedType);
        assert(SavedInt(8) == c.ref);
        assert(g_poolRefCalls[c.pool] == 1);
        assert(g_poolRefCalls[0] + g_poolRefCalls[1] +
                   g_poolRefCalls[2] ==
               1);
    }

    // Serialize: unknown/non-null type 0 saves no ref (quirk).
    for (uint8 tag : {uint8(0), uint8(1), uint8(7)}) {
        ResetFakes();
        SetTag(tag);
        Task task(Entity(), dir);
        task.Serialize();
        assert(g_save.size() == 4 + 4 + 12);
        assert(SavedInt(4) == tag);
        assert(g_poolRefCalls[0] + g_poolRefCalls[1] +
                   g_poolRefCalls[2] ==
               0);
    }

    // Serialize: type mismatch saves the type, then errors.
    ResetFakes();
    {
        WrongTypeTask task;
        task.Serialize();
        assert(g_save.size() == 4 && SavedInt(0) == 999);
        assert(g_serializeErrors == 1);
        assert(g_serializeErrorArgs[0] == 512 &&
               g_serializeErrorArgs[1] == 999);
    }

    // CreateTask: each pool type, with data fences.
    const struct {
        int32 type;
        int32 ref;
        void* entity;
        int pool;
    } loadCases[] = {{2, 42, g_entity.b, 0},
                     {3, 43, g_pedEnt.b, 1},
                     {4, 44, g_objEnt.b, 2}};
    for (const auto& c : loadCases) {
        ResetFakes();
        const uint16 fence = 0;
        PushLoad(fence);
        PushLoad<int32>(c.type);
        PushLoad(fence);
        PushLoad<int32>(c.ref);
        PushLoad(fence);
        PushLoad(dir);
        useDataFence = 1;
        CTask* created = Task::CreateTask();
        useDataFence = 0;
        Task* t = static_cast<Task*>(created);
        assert(static_cast<void*>(t->m_pTargetEntity) ==
               c.entity);
        assert(t->m_vMoveDir.z == 3.5f);
        assert(g_poolGetCalls[c.pool] == 1);
        assert(g_registerCalls == 1);
        assert(g_allocSizes.back() == 0x30);
        delete created;
        assert(g_cleanUpCalls == 1);
    }

    // CreateTask: ref -1 and ref-less types give null entity.
    for (int32 type : {2, 3, 4}) {
        ResetFakes();
        PushLoad<int32>(type);
        PushLoad<int32>(-1);
        PushLoad(dir);
        CTask* created = Task::CreateTask();
        assert(static_cast<Task*>(created)->m_pTargetEntity ==
               nullptr);
        assert(g_poolGetCalls[0] + g_poolGetCalls[1] +
                   g_poolGetCalls[2] ==
               0);
        assert(g_registerCalls == 0);
        delete created;
    }
    for (int32 type : {0, 1, 7, -5}) {
        ResetFakes();
        PushLoad<int32>(type);
        PushLoad(dir); // no ref in between
        CTask* created = Task::CreateTask();
        Task* t = static_cast<Task*>(created);
        assert(t->m_pTargetEntity == nullptr);
        assert(t->m_vMoveDir.x == 1.5f);
        assert(g_loadPos == g_load.size());
        delete created;
    }

    std::printf("all tests passed\n");
    return 0;
}
