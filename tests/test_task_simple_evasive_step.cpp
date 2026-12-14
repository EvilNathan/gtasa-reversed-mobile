// Host tests for CTaskSimpleEvasiveStep
// (source/game/Task/TaskSimpleEvasiveStep.cpp).
// Recording fakes for every external; stubs for
// already-reversed symbols are weak (attribute in front), the
// rest are strong and live only here (base CTask/CTaskSimple
// included: their weak inert stubs in collision_stubs.cpp
// must not win). No libc/libm/std:: stubs (malloc/free are
// the real ones). Reversed != verified: these tests pin the
// behaviour read from the disassembly, not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "game/Task/TaskSimpleEvasiveStep.h"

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

Raw g_ped, g_entity, g_anim, g_otherAnim, g_clump;
int g_registerCalls = 0, g_cleanUpCalls = 0;
void* g_registerEntity = nullptr;
void** g_registerRef = nullptr;
int g_blendCalls = 0;
void* g_blendClump = nullptr;
int32 g_blendGroup = -1, g_blendAnim = -1;
float g_blendAmount = 0.0f;
int g_sayCalls = 0;
uint16 g_sayId = 0;
uint32 g_sayArg = 0;
float g_sayVolume = 0.0f;
int g_setCbCalls = 0;
void* g_setCbAnim = nullptr;
void* g_setCbFn = nullptr;
void* g_setCbData = nullptr;
int g_fenceCalls = 0, g_serializeErrors = 0;
int g_poolRefCalls[3] = {}; // vehicle, ped, object
int g_getCalls[3] = {};
std::vector<std::size_t> g_allocSizes;
std::vector<char> g_save, g_load;
std::size_t g_loadPos = 0;

void ResetFakes() {
    g_registerCalls = g_cleanUpCalls = 0;
    g_registerEntity = nullptr;
    g_registerRef = nullptr;
    g_blendCalls = 0;
    g_blendClump = nullptr;
    g_blendGroup = g_blendAnim = -1;
    g_blendAmount = 0.0f;
    g_sayCalls = 0;
    g_sayId = 0;
    g_sayArg = 0;
    g_sayVolume = 0.0f;
    g_setCbCalls = 0;
    g_setCbAnim = g_setCbFn = g_setCbData = nullptr;
    g_fenceCalls = g_serializeErrors = 0;
    g_poolRefCalls[0] = g_poolRefCalls[1] = g_poolRefCalls[2] = 0;
    g_getCalls[0] = g_getCalls[1] = g_getCalls[2] = 0;
    g_allocSizes.clear();
    g_save.clear();
    g_load.clear();
    g_loadPos = 0;
    for (Raw* r : {&g_ped, &g_entity, &g_anim, &g_otherAnim})
        std::memset(r->b, 0, sizeof(r->b));
    Put<void*>(g_ped.b, 0x20, g_clump.b);
    Put<uint16>(g_anim.b, 0x46, 0xFFFF);
    Put<float>(g_anim.b, 0x34, 0.5f);
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CEntity* Entity() {
    return reinterpret_cast<CEntity*>(g_entity.b);
}
using Task = CTaskSimpleEvasiveStep;
template <typename T>
void PushLoad(T value) {
    const char* p = reinterpret_cast<const char*>(&value);
    g_load.insert(g_load.end(), p, p + sizeof(T));
}
int32 SavedInt(std::size_t index) {
    int32 v;
    std::memcpy(&v, g_save.data() + index * 4, 4);
    return v;
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char taskSimpleTypeInfo[32] asm("_ZTI11CTaskSimple");
uint8 useDataFence asm("UseDataFence") = 0;
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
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
__attribute__((weak)) void StubSetCb(void* anim,
                                     void (*cb)(void*, void*),
                                     void* data)
    asm("_ZN21CAnimBlendAssociation17SetFinishCallbackEPFvPS_"
        "PvES1_");
__attribute__((weak)) void StubSetCb(void* anim,
                                     void (*cb)(void*, void*),
                                     void* data) {
    ++g_setCbCalls;
    g_setCbAnim = anim;
    g_setCbFn = reinterpret_cast<void*>(cb);
    g_setCbData = data;
}
__attribute__((weak)) void* StubBlend(void* clump, int32 group,
                                      int32 anim, float blend)
    asm("_ZN12CAnimManager14BlendAnimationEP7RpClump12Assoc"
        "GroupId11AnimationIdf");
__attribute__((weak)) void* StubBlend(void* clump, int32 group,
                                      int32 anim, float blend) {
    ++g_blendCalls;
    g_blendClump = clump;
    g_blendGroup = group;
    g_blendAnim = anim;
    g_blendAmount = blend;
    return g_anim.b;
}
__attribute__((weak)) void StubSay(void*, uint16 id, uint32 arg,
                                   float volume, uint8, uint8,
                                   uint8)
    asm("_ZN4CPed3SayEtjfhhh");
__attribute__((weak)) void StubSay(void*, uint16 id, uint32 arg,
                                   float volume, uint8, uint8,
                                   uint8) {
    ++g_sayCalls;
    g_sayId = id;
    g_sayArg = arg;
    g_sayVolume = volume;
}
__attribute__((weak)) void* StubGetVehicle(int32)
    asm("_ZN6CPools10GetVehicleEi");
__attribute__((weak)) void* StubGetVehicle(int32) {
    ++g_getCalls[0];
    return g_entity.b;
}
__attribute__((weak)) void* StubGetPed(int32)
    asm("_ZN6CPools6GetPedEi");
__attribute__((weak)) void* StubGetPed(int32) {
    ++g_getCalls[1];
    return g_entity.b;
}
__attribute__((weak)) void* StubGetObject(int32)
    asm("_ZN6CPools9GetObjectEi");
__attribute__((weak)) void* StubGetObject(int32) {
    ++g_getCalls[2];
    return g_entity.b;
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
void StubTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void StubTaskSimpleCtor(void* self) {
    Put<void*>(self, 0x8, nullptr);
}
void StubTaskSimpleDtor(void*) asm("_ZN11CTaskSimpleD2Ev");
void StubTaskSimpleDtor(void*) {}
void* StubGetSubTask(const void*)
    asm("_ZNK11CTaskSimple10GetSubTaskEv");
void* StubGetSubTask(const void*) { return nullptr; }
bool StubIsSimple(const void*)
    asm("_ZNK11CTaskSimple12IsSimpleTaskEv");
bool StubIsSimple(const void*) { return true; }
bool StubSetPedPosition(void*, void*)
    asm("_ZN11CTaskSimple14SetPedPositionEP4CPed");
bool StubSetPedPosition(void*, void*) { return false; }
void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
void StubDefaultCb(void*, void*)
    asm("_ZN20CDefaultAnimCallback13DefaultAnimCBEP21CAnim"
        "BlendAssociationPv");
void StubDefaultCb(void*, void*) {}
void StubSave(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void StubSave(void* data, int32 size) {
    const char* p = static_cast<const char*>(data);
    g_save.insert(g_save.end(), p, p + size);
}
void StubLoad(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
void StubLoad(void* data, int32 size) {
    std::memcpy(data, g_load.data() + g_loadPos, size);
    g_loadPos += size;
}
void StubFence() asm("_Z12AddDataFencev");
void StubFence() { ++g_fenceCalls; }
void StubSerializeError(int32, int32)
    asm("_Z19ClassSerializeErrorii");
void StubSerializeError(int32, int32) { ++g_serializeErrors; }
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
} // extern "C"

int main() {
    // Ctor / Clone / GetTaskType / dtor reference handling.
    ResetFakes();
    {
        Task* task = new Task(Entity());
        assert(task->GetTaskType() == 501);
        assert(task->m_pTargetEntity == Entity());
        assert(!task->m_bIsFinished && task->m_pAnim == nullptr);
        assert(task->m_pParent == nullptr);
        // Pad bytes untouched by the ctor (quirk).
        assert(Get<uint8>(task, 0x19) == 0xAB);
        assert(Get<uint8>(task, 0x1F) == 0xAB);
        assert(g_registerCalls == 1);
        assert(g_registerEntity == g_entity.b);
        assert(g_registerRef ==
               reinterpret_cast<void**>(&task->m_pTargetEntity));
        assert(g_allocSizes.size() == 1 &&
               g_allocSizes[0] == 0x28);

        task->m_bIsFinished = true;
        Task* clone = static_cast<Task*>(task->Clone());
        assert(clone->m_pTargetEntity == Entity());
        assert(!clone->m_bIsFinished &&
               clone->m_pAnim == nullptr);
        assert(g_registerCalls == 2);
        delete clone;
        assert(g_cleanUpCalls == 1 && g_setCbCalls == 0);
        delete task;
        assert(g_cleanUpCalls == 2);
    }
    // Null entity: no register/cleanup.
    ResetFakes();
    {
        Task* task = new Task(nullptr);
        assert(g_registerCalls == 0);
        assert(task->ProcessPed(Ped())); // no target: finished
        delete task;
        assert(g_cleanUpCalls == 0);
    }
    // ProcessPed: vehicle target Says, then blends anim.
    ResetFakes();
    Put<uint8>(g_entity.b, 0x5A, 2 | 0x40); // tag 2 + high bits
    {
        Task* task = new Task(Entity());
        assert(!task->ProcessPed(Ped()));
        assert(g_sayCalls == 1 && g_sayId == 0x4A &&
               g_sayArg == 0 && g_sayVolume == 1.0f);
        assert(g_blendCalls == 1 && g_blendClump == g_clump.b &&
               g_blendGroup == 0 && g_blendAnim == 0x7E &&
               g_blendAmount == 8.0f);
        assert(task->m_pAnim ==
               reinterpret_cast<CAnimBlendAssociation*>(g_anim.b));
        assert(Get<uint16>(g_anim.b, 0x46) == 0xFFFB);
        assert(g_setCbCalls == 1 && g_setCbAnim == g_anim.b &&
               g_setCbData == task &&
               g_setCbFn == reinterpret_cast<void*>(
                                &Task::FinishAnimEvasiveStepCB));
        // Anim running: ProcessPed waits, no second blend.
        assert(!task->ProcessPed(Ped()));
        assert(g_blendCalls == 1 && g_sayCalls == 1);
        // Finish CB ignores its assoc argument (quirk).
        Put<uint16>(g_otherAnim.b, 0x46, 0);
        Task::FinishAnimEvasiveStepCB(
            reinterpret_cast<CAnimBlendAssociation*>(
                g_otherAnim.b),
            task);
        assert(Get<uint16>(g_anim.b, 0x46) == 0xFFFF);
        assert(Get<uint16>(g_otherAnim.b, 0x46) == 0);
        assert(Get<float>(g_anim.b, 0x34) == -4.0f);
        assert(task->m_bIsFinished && task->m_pAnim == nullptr);
        assert(task->ProcessPed(Ped()));
        delete task;
        assert(g_setCbCalls == 1); // anim already null in dtor
    }
    // Non-vehicle target: no Say. Negative blendDelta kept.
    ResetFakes();
    Put<uint8>(g_entity.b, 0x5A, 3);
    Put<float>(g_anim.b, 0x34, -1.5f);
    {
        Task task(Entity());
        assert(!task.ProcessPed(Ped()));
        assert(g_sayCalls == 0 && g_blendCalls == 1);
        Task::FinishAnimEvasiveStepCB(nullptr, &task);
        assert(Get<float>(g_anim.b, 0x34) == -1.5f);
        assert(task.m_bIsFinished);
    }
    // StartAnim direct + dtor swaps in DefaultAnimCB.
    ResetFakes();
    {
        Task* task = new Task(Entity());
        task->StartAnim(Ped());
        assert(g_blendCalls == 1 && task->m_pAnim != nullptr);
        const int before = g_setCbCalls;
        delete task;
        assert(g_setCbCalls == before + 1);
        assert(g_setCbAnim == g_anim.b &&
               g_setCbData == nullptr &&
               g_setCbFn ==
                   reinterpret_cast<void*>(&StubDefaultCb));
        assert(g_cleanUpCalls == 1);
    }
    // MakeAbortable: only priority 1/2.
    ResetFakes();
    {
        Task task(Entity());
        task.StartAnim(Ped());
        assert(!task.MakeAbortable(Ped(), 0, nullptr));
        assert(!task.MakeAbortable(Ped(), 3, nullptr));
        assert(task.m_pAnim != nullptr);
        assert(task.MakeAbortable(Ped(), 1, nullptr));
        assert(Get<float>(g_anim.b, 0x34) == -4.0f);
        assert(task.m_pAnim == nullptr);
        assert(g_setCbFn ==
               reinterpret_cast<void*>(&StubDefaultCb));
        // No anim: still abortable at priority 2.
        assert(task.MakeAbortable(Ped(), 2, nullptr));
    }
    // Serialize: null / vehicle / ped / object / other tag.
    ResetFakes();
    {
        Task task(nullptr);
        task.Serialize();
        assert(g_save.size() == 8 && SavedInt(0) == 501 &&
               SavedInt(1) == 0);
    }
    for (int tag = 2; tag <= 4; ++tag) {
        ResetFakes();
        Put<uint8>(g_entity.b, 0x5A, static_cast<uint8>(tag));
        Task task(Entity());
        task.Serialize();
        assert(g_save.size() == 12 && SavedInt(0) == 501 &&
               SavedInt(1) == tag && SavedInt(2) == 40 + tag);
        assert(g_poolRefCalls[tag - 2] == 1);
    }
    ResetFakes();
    Put<uint8>(g_entity.b, 0x5A, 5); // other tag: no ref (quirk)
    {
        Task task(Entity());
        task.Serialize();
        assert(g_save.size() == 8 && SavedInt(1) == 5);
        assert(g_poolRefCalls[0] + g_poolRefCalls[1] +
                   g_poolRefCalls[2] ==
               0);
    }
    assert(g_serializeErrors == 0);
    // CreateTask: tags 2/3/4 consume ref, -1 and other tags
    // leave entity null and consume nothing extra.
    for (int tag = 2; tag <= 4; ++tag) {
        ResetFakes();
        PushLoad<int32>(tag);
        PushLoad<int32>(40 + tag);
        CTask* task = Task::CreateTask();
        assert(static_cast<Task*>(task)->m_pTargetEntity ==
               Entity());
        assert(g_getCalls[tag - 2] == 1);
        assert(g_loadPos == g_load.size());
        delete task;
    }
    ResetFakes();
    PushLoad<int32>(3);
    PushLoad<int32>(-1);
    {
        CTask* task = Task::CreateTask();
        assert(static_cast<Task*>(task)->m_pTargetEntity ==
               nullptr);
        assert(g_getCalls[1] == 0 && g_registerCalls == 0);
        delete task;
    }
    ResetFakes();
    PushLoad<int32>(0);
    {
        CTask* task = Task::CreateTask();
        assert(static_cast<Task*>(task)->m_pTargetEntity ==
               nullptr);
        assert(g_loadPos == 4);
        delete task;
    }
    // Data fence: save adds fence per value; load consumes
    // the 2-byte fence before each value.
    ResetFakes();
    useDataFence = 1;
    {
        Task task(nullptr);
        task.Serialize();
        assert(g_fenceCalls == 2);
    }
    PushLoad<uint16>(0x1234);
    PushLoad<int32>(0);
    {
        CTask* task = Task::CreateTask();
        assert(static_cast<Task*>(task)->m_pTargetEntity ==
               nullptr);
        delete task;
    }
    useDataFence = 0;

    std::printf("test_task_simple_evasive_step OK\n");
    return 0;
}
