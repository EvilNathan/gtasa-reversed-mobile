// Host tests for CTaskSimpleIKChain
// (source/game/Task/TaskSimpleIKChain.cpp). Recording fakes
// for every external; stubs for already-reversed symbols are
// weak (attribute in front), base/not-yet-reversed ones are
// strong (they have weak inert stubs in collision_stubs.cpp).
// No libc/libm/std:: stubs. Reversed != verified: these tests
// pin the behaviour read from the disassembly, not device
// behaviour.
#undef NDEBUG
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "game/Task/TaskSimpleIKChain.h"

namespace {
struct Raw {
    alignas(8) char b[0x100];
    Raw() { std::memset(b, 0, sizeof(b)); }
};
template <typename T>
T Get(const void* p, int offset) {
    T value;
    std::memcpy(&value, static_cast<const char*>(p) + offset,
                sizeof(T));
    return value;
}

Raw g_ped, g_entity, g_chain;
std::vector<std::size_t> g_allocSizes;
int g_registerCalls = 0, g_cleanupCalls = 0;
void *g_registerSelf = nullptr, **g_registerRef = nullptr;
void *g_cleanupSelf = nullptr, **g_cleanupRef = nullptr;
struct Add {
    std::string name;
    void *self, *ped, *entity;
    int32 slot, effectorTag, pivotTag, offsetTag, priority;
    RwV3d effectorVec, offsetPos;
    float speed;
};
std::vector<Add> g_adds;
void* g_addResult = nullptr;
std::vector<void*> g_removed;
std::vector<float> g_setBlends;
std::vector<int> g_updateTargets;

void ResetFakes() {
    g_allocSizes.clear();
    g_registerCalls = g_cleanupCalls = 0;
    g_registerSelf = g_cleanupSelf = nullptr;
    g_registerRef = g_cleanupRef = nullptr;
    g_adds.clear();
    g_addResult = g_chain.b;
    g_removed.clear();
    g_setBlends.clear();
    g_updateTargets.clear();
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CEntity* Entity() {
    return reinterpret_cast<CEntity*>(g_entity.b);
}
IKChain_c* Chain() {
    return reinterpret_cast<IKChain_c*>(g_chain.b);
}
using Task = CTaskSimpleIKChain;
Task* NewTask(CEntity* entity, int32 time, int32 blendTime) {
    char name[] = "ignored";
    return new Task(name, 0x10005, RwV3d{1, 2, 3}, -3, entity,
                    7, RwV3d{4, 5, 6}, 0.5f, time, blendTime);
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char ikChainManGlobal[0xF30] asm("g_ikChainMan");
uint32 timerMsGlobal asm("_ZN6CTimer22m_snTimeInMillisecondsE") =
    10000;
float timerStepGlobal asm("_ZN6CTimer12ms_fTimeStepE") = 1.0f;
char taskSimpleTypeInfo[32] asm("_ZTI11CTaskSimple");
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void* StubAddIKChain(
    void* self, char* name, int32 slot, void* ped,
    int32 effectorTag, RwV3d effectorVec, int32 pivotTag,
    void* entity, int32 offsetTag, RwV3d offsetPos, float speed,
    int32 priority)
    asm("_ZN16IKChainManager_c10AddIKChainEPciP4CPedi5RwV3di"
        "P7CEntityiS3_fi");
__attribute__((weak)) void* StubAddIKChain(
    void* self, char* name, int32 slot, void* ped,
    int32 effectorTag, RwV3d effectorVec, int32 pivotTag,
    void* entity, int32 offsetTag, RwV3d offsetPos, float speed,
    int32 priority) {
    g_adds.push_back(Add{name, self, ped, entity, slot,
                         effectorTag, pivotTag, offsetTag,
                         priority, effectorVec, offsetPos, speed});
    return g_addResult;
}
__attribute__((weak)) void StubRemoveIKChain(void*, void* chain)
    asm("_ZN16IKChainManager_c13RemoveIKChainEP9IKChain_c");
__attribute__((weak)) void StubRemoveIKChain(void*, void* chain) {
    g_removed.push_back(chain);
}
__attribute__((weak)) void StubSetBlend(void*, float blend)
    asm("_ZN9IKChain_c8SetBlendEf");
__attribute__((weak)) void StubSetBlend(void*, float blend) {
    g_setBlends.push_back(blend);
}
__attribute__((weak)) void StubUpdateTarget(void*, uint8 update)
    asm("_ZN9IKChain_c12UpdateTargetEh");
__attribute__((weak)) void StubUpdateTarget(void*, uint8 update) {
    g_updateTargets.push_back(update);
}
__attribute__((weak)) void StubRegister(void* self, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
__attribute__((weak)) void StubRegister(void* self, void** ref) {
    ++g_registerCalls;
    g_registerSelf = self;
    g_registerRef = ref;
}
__attribute__((weak)) void StubCleanup(void* self, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
__attribute__((weak)) void StubCleanup(void* self, void** ref) {
    ++g_cleanupCalls;
    g_cleanupSelf = self;
    g_cleanupRef = ref;
}
} // extern "C"

// --- strong stubs (base / not yet reversed) ---------------------
extern "C" {
void StubTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void StubTaskSimpleCtor(void* self) {
    void* null = nullptr;
    std::memcpy(static_cast<char*>(self) + 0x8, &null,
                sizeof(null));
}
void StubTaskSimpleDtor(void*) asm("_ZN11CTaskSimpleD2Ev");
void StubTaskSimpleDtor(void*) {}
void* StubGetSubTask(const void*)
    asm("_ZNK11CTaskSimple10GetSubTaskEv");
void* StubGetSubTask(const void*) { return nullptr; }
bool StubIsSimpleTask(const void*)
    asm("_ZNK11CTaskSimple12IsSimpleTaskEv");
bool StubIsSimpleTask(const void*) { return true; }
bool StubSetPedPosition(void*, void*)
    asm("_ZN11CTaskSimple14SetPedPositionEP4CPed");
bool StubSetPedPosition(void*, void*) { return false; }
void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
void StubSerialize(void*) asm("_ZN5CTask9SerializeEv");
void StubSerialize(void*) {}
void* StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* StubTaskNew(std::size_t size) {
    g_allocSizes.push_back(size);
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size); // poison: untouched bytes visible
    return p;
}
void StubTaskDelete(void* p) asm("_ZN5CTaskdlEPv");
void StubTaskDelete(void* p) { std::free(p); }
} // extern "C"

int main() {
    // Ctor / GetTaskType / GetIKChain, entity registered.
    ResetFakes();
    timerMsGlobal = 10000;
    {
        Task* task = NewTask(Entity(), -1, 1000);
        assert(task->GetTaskType() == 264);
        assert(task->GetIKChain() == nullptr);
        assert(task->m_time == -1 && task->m_blendTime == 1000);
        assert(task->m_effectorBoneTag == 5); // int16 truncation
        assert(task->m_pivotBoneTag == -3);
        assert(task->m_effectorVec.x == 1 &&
               task->m_effectorVec.z == 3);
        assert(task->m_pEntity == Entity());
        assert(task->m_offsetBoneTag == 7);
        assert(task->m_offsetPos.y == 5);
        assert(task->m_speed == 0.5f);
        assert(task->m_nonNullEntity == 1);
        assert(task->m_isBlendingOut == 0);
        assert(g_registerCalls == 1 &&
               g_registerSelf == g_entity.b &&
               g_registerRef ==
                   reinterpret_cast<void**>(&task->m_pEntity));
        // Untouched quirks: slotID + blend state stay poisoned.
        assert(Get<uint8>(task, 0x20) == 0xAB);
        assert(Get<uint8>(task, 0x58) == 0xAB);
        assert(Get<uint8>(task, 0x5C) == 0xAB);
        assert(Get<uint8>(task, 0x60) == 0xAB);
        assert(Get<uint8>(task, 0x64) == 0xAB);
        assert(g_allocSizes.size() == 1 &&
               g_allocSizes[0] == 0x70);
        delete task; // no chain: cleanup only
        assert(g_removed.empty());
        assert(g_cleanupCalls == 1 &&
               g_cleanupSelf == g_entity.b);
    }
    // Ctor with null entity: no registration.
    ResetFakes();
    {
        Task* task = NewTask(nullptr, 5000, 100);
        assert(task->m_nonNullEntity == 0);
        assert(g_registerCalls == 0);
        delete task;
        assert(g_cleanupCalls == 0);
    }

    // BlendOut: -1 time rewritten, second call is a no-op.
    ResetFakes();
    {
        Task* task = NewTask(nullptr, -1, 1000);
        timerMsGlobal = 20000;
        task->BlendOut(300);
        assert(task->m_time == 0);
        assert(task->m_isBlendingOut == 1);
        assert(task->m_endTime == 20300);
        timerMsGlobal = 21000;
        task->BlendOut(9999);
        assert(task->m_endTime == 20300);
        delete task;
    }
    ResetFakes();
    {
        Task* task = NewTask(nullptr, 5000, 1000);
        timerMsGlobal = 20000;
        task->BlendOut(300);
        assert(task->m_time == 5000); // only -1 is rewritten
        assert(task->m_endTime == 20300);
        delete task;
    }

    // MakeAbortable: priority 2 true + untouched, else
    // BlendOut(250) + false.
    ResetFakes();
    {
        Task* task = NewTask(nullptr, -1, 1000);
        timerMsGlobal = 30000;
        assert(task->MakeAbortable(Ped(), 2, nullptr));
        assert(task->m_isBlendingOut == 0 && task->m_time == -1);
        assert(!task->MakeAbortable(Ped(), 1, nullptr));
        assert(task->m_isBlendingOut == 1 && task->m_time == 0);
        assert(task->m_endTime == 30250);
        timerMsGlobal = 31000;
        assert(!task->MakeAbortable(Ped(), 0, nullptr));
        assert(task->m_endTime == 30250); // already blending out
        delete task;
    }

    // CreateIKChain: hardcoded name/slot/priority, forwarded
    // fields, bool8 result.
    ResetFakes();
    {
        Task* task = NewTask(Entity(), 5000, 1000);
        assert(task->CreateIKChain(Ped()) == 1);
        assert(task->GetIKChain() == Chain());
        assert(g_adds.size() == 1);
        const Add& add = g_adds[0];
        assert(add.name.empty() && add.slot == 3 &&
               add.priority == 3);
        assert(add.self == ikChainManGlobal &&
               add.ped == g_ped.b && add.entity == g_entity.b);
        assert(add.effectorTag == 5 && add.pivotTag == -3 &&
               add.offsetTag == 7);
        assert(add.effectorVec.y == 2 && add.offsetPos.z == 6);
        assert(add.speed == 0.5f);
        g_addResult = nullptr;
        assert(task->CreateIKChain(Ped()) == 0);
        assert(task->GetIKChain() == nullptr);
        delete task;
    }

    // ProcessPed creates the chain and arms the blend.
    ResetFakes();
    {
        Task* task = NewTask(Entity(), 5000, 1000);
        task->m_blend = 0.25f;
        timerMsGlobal = 10000;
        assert(!task->ProcessPed(Ped()));
        assert(task->m_endTime == 15000);
        assert(task->m_targetBlend == 1.0f);
        assert(task->m_targetTime == 11000);
        assert(g_setBlends.size() == 1 &&
               g_setBlends[0] == 0.25f);
        delete task; // chain + entity: both released
        assert(g_removed.size() == 1 &&
               g_removed[0] == g_chain.b);
        assert(g_cleanupCalls == 1);
    }
    // Infinite time: endTime stays -1.
    ResetFakes();
    {
        Task* task = NewTask(nullptr, -1, 1000);
        task->m_blend = 0.0f;
        timerMsGlobal = 10000;
        assert(!task->ProcessPed(Ped()));
        assert(task->m_endTime == -1);
        assert(task->m_targetTime == 11000);
        delete task;
    }
    // Creation failure / dead entity before creation: finished.
    ResetFakes();
    {
        Task* task = NewTask(nullptr, 5000, 1000);
        g_addResult = nullptr;
        assert(task->ProcessPed(Ped()));
        assert(g_setBlends.empty());
        delete task;
    }
    ResetFakes();
    {
        Task* task = NewTask(Entity(), 5000, 1000);
        task->m_pEntity = nullptr; // reference died
        assert(task->ProcessPed(Ped()));
        assert(g_adds.empty());
        delete task;
    }

    // ProcessPed with live chain: interpolation.
    // stepMs = (int)(1.0/50*1000) = 20;
    // ratio = 20 / (11000 - 10520) = 20/480.
    ResetFakes();
    {
        Task* task = NewTask(nullptr, 5000, 1000);
        task->m_pIKChain = Chain();
        task->m_blend = 0.25f;
        task->m_endTime = 15000;
        task->m_targetBlend = 1.0f;
        task->m_targetTime = 11000;
        timerMsGlobal = 10500;
        timerStepGlobal = 1.0f;
        assert(!task->ProcessPed(Ped()));
        const float ratio = 20.0f / 480.0f;
        const float expected =
            std::fma(ratio, 1.0f - 0.25f, 0.25f);
        assert(task->m_blend == expected);
        assert(g_setBlends.size() == 1 &&
               g_setBlends[0] == expected);
        task->m_pIKChain = nullptr;
        delete task;
    }
    // Target time passed: snap to target blend.
    ResetFakes();
    {
        Task* task = NewTask(nullptr, 5000, 1000);
        task->m_pIKChain = Chain();
        task->m_blend = 0.25f;
        task->m_endTime = 15000;
        task->m_targetBlend = 1.0f;
        task->m_targetTime = 11000;
        timerMsGlobal = 11001;
        assert(!task->ProcessPed(Ped()));
        assert(task->m_blend == 1.0f);
        task->m_pIKChain = nullptr;
        delete task;
    }
    // Blend-out window: target flips to 0 at end-blendTime.
    ResetFakes();
    {
        Task* task = NewTask(nullptr, 5000, 1000);
        task->m_pIKChain = Chain();
        task->m_blend = 1.0f;
        task->m_endTime = 15000;
        task->m_targetBlend = 1.0f;
        task->m_targetTime = 11000;
        timerMsGlobal = 14000; // == endTime - blendTime
        timerStepGlobal = 1.0f;
        assert(!task->ProcessPed(Ped()));
        assert(task->m_targetBlend == 0.0f);
        assert(task->m_targetTime == 15000);
        const float ratio = 20.0f / (15000.0f - 14020.0f);
        assert(task->m_blend ==
               std::fma(ratio, 0.0f - 1.0f, 1.0f));
        task->m_pIKChain = nullptr;
        delete task;
    }
    // Expired (now > endTime): chain removed, finished.
    // now == endTime is not expired; infinite never expires.
    ResetFakes();
    {
        Task* task = NewTask(nullptr, 5000, 1000);
        task->m_pIKChain = Chain();
        task->m_blend = 0.0f;
        task->m_endTime = 15000;
        task->m_targetBlend = 0.0f;
        task->m_targetTime = 15000;
        timerMsGlobal = 15000;
        assert(!task->ProcessPed(Ped()));
        assert(g_removed.empty());
        timerMsGlobal = 15001;
        assert(task->ProcessPed(Ped()));
        assert(g_removed.size() == 1 &&
               g_removed[0] == g_chain.b);
        assert(task->m_pIKChain == nullptr);
        delete task;
    }
    ResetFakes();
    {
        Task* task = NewTask(nullptr, -1, 1000);
        task->m_pIKChain = Chain();
        task->m_blend = 1.0f;
        task->m_endTime = -1;
        task->m_targetBlend = 1.0f;
        task->m_targetTime = 11000;
        timerMsGlobal = 999999;
        assert(!task->ProcessPed(Ped()));
        assert(g_removed.empty());
        task->m_pIKChain = nullptr;
        delete task;
    }
    // Signed time compare: now wraps negative.
    ResetFakes();
    {
        Task* task = NewTask(nullptr, 5000, 1000);
        task->m_pIKChain = Chain();
        task->m_endTime = -20;
        timerMsGlobal = 0xFFFFFFF0u; // int32 -16 > -20
        assert(task->ProcessPed(Ped()));
        assert(g_removed.size() == 1);
        delete task;
    }

    // Entity dies with a live chain: UpdateTarget(0) +
    // BlendOut(250), then the blend-out window applies.
    ResetFakes();
    {
        Task* task = NewTask(Entity(), -1, 1000);
        task->m_pIKChain = Chain();
        task->m_pEntity = nullptr; // reference died
        task->m_blend = 1.0f;
        task->m_targetBlend = 1.0f;
        task->m_targetTime = 11000;
        timerMsGlobal = 10000;
        timerStepGlobal = 1.0f;
        assert(!task->ProcessPed(Ped()));
        assert(g_updateTargets.size() == 1 &&
               g_updateTargets[0] == 0);
        assert(task->m_nonNullEntity == 0);
        assert(task->m_time == 0); // BlendOut rewrote -1
        assert(task->m_isBlendingOut == 1);
        assert(task->m_endTime == 10250);
        assert(task->m_targetBlend == 0.0f);
        assert(task->m_targetTime == 10250);
        task->m_pIKChain = nullptr;
        delete task;
    }
    // Already blending out: no second BlendOut.
    ResetFakes();
    {
        Task* task = NewTask(Entity(), 5000, 1000);
        task->m_pIKChain = Chain();
        task->m_pEntity = nullptr;
        task->m_isBlendingOut = 1;
        task->m_blend = 1.0f;
        task->m_endTime = 20000;
        task->m_targetBlend = 0.0f;
        task->m_targetTime = 20000;
        timerMsGlobal = 10000;
        assert(!task->ProcessPed(Ped()));
        assert(g_updateTargets.size() == 1);
        assert(task->m_endTime == 20000);
        task->m_pIKChain = nullptr;
        delete task;
    }

    // Clone with live chain copies the blend state, resets
    // blending-out, re-registers the entity, chain not shared.
    ResetFakes();
    {
        Task* task = NewTask(Entity(), 5000, 1000);
        task->m_pIKChain = Chain();
        task->m_blend = 0.75f;
        task->m_endTime = 15000;
        task->m_targetBlend = 1.0f;
        task->m_targetTime = 11000;
        task->m_isBlendingOut = 1;
        Task* clone = static_cast<Task*>(task->Clone());
        assert(clone->m_time == 5000 &&
               clone->m_blendTime == 1000);
        assert(clone->m_pIKChain == nullptr);
        assert(clone->m_blend == 0.75f);
        assert(clone->m_endTime == 15000);
        assert(clone->m_targetBlend == 1.0f);
        assert(clone->m_targetTime == 11000);
        assert(clone->m_isBlendingOut == 0);
        assert(clone->m_nonNullEntity == 1);
        assert(g_registerCalls == 2); // ctor + clone
        delete clone;
        task->m_pIKChain = nullptr;
        delete task;
    }
    // Clone without a chain leaves blend state poisoned.
    ResetFakes();
    {
        Task* task = NewTask(nullptr, 5000, 1000);
        Task* clone = static_cast<Task*>(task->Clone());
        assert(Get<uint8>(clone, 0x58) == 0xAB);
        assert(Get<uint8>(clone, 0x64) == 0xAB);
        delete clone;
        delete task;
    }

    std::printf("all tests passed\n");
    return 0;
}
