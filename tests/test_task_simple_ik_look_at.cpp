// Host tests for CTaskSimpleIKLookAt
// (source/game/Task/TaskSimpleIKLookAt.cpp). Recording fakes
// for every external; stubs for already-reversed symbols are
// weak (attribute in front, out-of-line), base/not-yet-
// reversed ones with weak inert stubs in collision_stubs.cpp
// are strong. No libc/libm/std::/new/delete/vtable/typeinfo
// stubs (the base typeinfo data symbol is faked weak, as in
// test_task_simple_ik_chain.cpp). Reversed != verified:
// these tests pin the behaviour read from the disassembly,
// not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "game/Task/TaskSimpleIKLookAt.h"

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
template <typename T>
void Put(void* p, int offset, T value) {
    std::memcpy(static_cast<char*>(p) + offset, &value,
                sizeof(T));
}

Raw g_ped, g_entity, g_entity2, g_chain;
std::vector<std::size_t> g_allocSizes;
int g_deleteCalls = 0;
std::vector<std::string> g_events;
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
struct Clamp {
    void* self;
    int32 boneTag, current;
    int x, y, z;
};
std::vector<Clamp> g_clamps;
void* g_updateEntityArg = nullptr;
int32 g_updateOffsetTag = 0;
RwV3d g_updateOffsetPos{};
int g_updateTargetArg = -1;

void ResetFakes() {
    g_allocSizes.clear();
    g_deleteCalls = 0;
    g_events.clear();
    g_registerSelf = g_cleanupSelf = nullptr;
    g_registerRef = g_cleanupRef = nullptr;
    g_adds.clear();
    g_addResult = g_chain.b;
    g_removed.clear();
    g_clamps.clear();
    g_updateEntityArg = nullptr;
    g_updateOffsetTag = 0;
    g_updateOffsetPos = RwV3d{};
    g_updateTargetArg = -1;
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CEntity* Entity() {
    return reinterpret_cast<CEntity*>(g_entity.b);
}
CEntity* Entity2() {
    return reinterpret_cast<CEntity*>(g_entity2.b);
}
IKChain_c* Chain() {
    return reinterpret_cast<IKChain_c*>(g_chain.b);
}
using Task = CTaskSimpleIKLookAt;
Task* NewTask(CEntity* entity, int32 time, int32 blendTime,
              bool8 useTorso, int32 priority) {
    char name[] = "ignored";
    return new Task(name, entity, time, 7, RwV3d{4, 5, 6},
                    useTorso, 0.5f, blendTime, priority);
}
} // namespace

// --- globals (already reversed: weak) ---------------------------
extern "C" {
__attribute__((weak)) char ikChainManGlobal[0xF30]
    asm("g_ikChainMan");
__attribute__((weak)) uint32 timerMsGlobal
    asm("_ZN6CTimer22m_snTimeInMillisecondsE") = 10000;
__attribute__((weak)) char taskSimpleIKChainTypeInfo[32]
    asm("_ZTI18CTaskSimpleIKChain");
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
// The base ctor/dtor fakes mirror the reversed
// CTaskSimpleIKChain bodies field for field (register/
// nonNull/isBlendingOut, untouched slot/blend state;
// remove-chain/cleanup), so the derived behaviour above them
// is what is pinned here.
extern "C" {
__attribute__((weak)) void StubIKChainCtor(
    void* self, char*, int32 effectorTag, RwV3d effectorVec,
    int32 pivotTag, void* entity, int32 offsetTag,
    RwV3d offsetPos, float speed, int32 time, int32 blendTime)
    asm("_ZN18CTaskSimpleIKChainC2EPci5RwV3diP7CEntityiS1_fii");
__attribute__((weak)) void StubIKChainCtor(
    void* self, char*, int32 effectorTag, RwV3d effectorVec,
    int32 pivotTag, void* entity, int32 offsetTag,
    RwV3d offsetPos, float speed, int32 time, int32 blendTime) {
    Put<int32>(self, 0x10, time);
    Put<int32>(self, 0x14, blendTime);
    Put<void*>(self, 0x18, nullptr);
    Put<int16>(self, 0x22, static_cast<int16>(pivotTag));
    Put<int16>(self, 0x24, static_cast<int16>(effectorTag));
    Put<RwV3d>(self, 0x28, effectorVec);
    Put<void*>(self, 0x38, entity);
    Put<int32>(self, 0x40, offsetTag);
    Put<RwV3d>(self, 0x44, offsetPos);
    Put<float>(self, 0x50, speed);
    Put<int32>(self, 0x68, 0);
    if (entity) {
        g_events.push_back("register");
        g_registerSelf = entity;
        g_registerRef = reinterpret_cast<void**>(
            static_cast<char*>(self) + 0x38);
        Put<uint8>(self, 0x54, 1);
    } else {
        Put<uint8>(self, 0x54, 0);
    }
}
__attribute__((weak)) void StubIKChainDtor(void* self)
    asm("_ZN18CTaskSimpleIKChainD2Ev");
__attribute__((weak)) void StubIKChainDtor(void* self) {
    if (void* chain = Get<void*>(self, 0x18)) {
        g_events.push_back("remove");
        g_removed.push_back(chain);
    }
    if (void* entity = Get<void*>(self, 0x38)) {
        g_events.push_back("cleanup");
        g_cleanupSelf = entity;
        g_cleanupRef = reinterpret_cast<void**>(
            static_cast<char*>(self) + 0x38);
    }
}
__attribute__((weak)) bool StubMakeAbortable(void*, void*,
                                             int32, const void*)
    asm("_ZN18CTaskSimpleIKChain13MakeAbortableEP4CPediPK6CEvent");
__attribute__((weak)) bool StubMakeAbortable(void*, void*,
                                             int32, const void*) {
    return false;
}
__attribute__((weak)) bool StubProcessPed(void*, void*)
    asm("_ZN18CTaskSimpleIKChain10ProcessPedEP4CPed");
__attribute__((weak)) bool StubProcessPed(void*, void*) {
    return true;
}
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
__attribute__((weak)) void StubClampLimits(void* self,
                                           int32 boneTag,
                                           uint8 x, uint8 y,
                                           uint8 z, int32 current)
    asm("_ZN9IKChain_c11ClampLimitsEihhhi");
__attribute__((weak)) void StubClampLimits(void* self,
                                           int32 boneTag,
                                           uint8 x, uint8 y,
                                           uint8 z,
                                           int32 current) {
    g_clamps.push_back(Clamp{self, boneTag, current, x, y, z});
}
__attribute__((weak)) void StubUpdateEntity(void*, void* entity)
    asm("_ZN9IKChain_c12UpdateEntityEP7CEntity");
__attribute__((weak)) void StubUpdateEntity(void*,
                                            void* entity) {
    g_events.push_back("updateEntity");
    g_updateEntityArg = entity;
}
__attribute__((weak)) void StubUpdateOffset(void*, int32 boneTag,
                                            RwV3d offsetPos)
    asm("_ZN9IKChain_c12UpdateOffsetEi5RwV3d");
__attribute__((weak)) void StubUpdateOffset(void*, int32 boneTag,
                                            RwV3d offsetPos) {
    g_events.push_back("updateOffset");
    g_updateOffsetTag = boneTag;
    g_updateOffsetPos = offsetPos;
}
__attribute__((weak)) void StubUpdateTarget(void*, uint8 update)
    asm("_ZN9IKChain_c12UpdateTargetEh");
__attribute__((weak)) void StubUpdateTarget(void*, uint8 update) {
    g_events.push_back("updateTarget");
    g_updateTargetArg = update;
}
__attribute__((weak)) void StubRegister(void* self, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
__attribute__((weak)) void StubRegister(void* self, void** ref) {
    g_events.push_back("register");
    g_registerSelf = self;
    g_registerRef = ref;
}
__attribute__((weak)) void StubCleanup(void* self, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
__attribute__((weak)) void StubCleanup(void* self, void** ref) {
    g_events.push_back("cleanup");
    g_cleanupSelf = self;
    g_cleanupRef = ref;
}
} // extern "C"

// --- strong stubs (base / not yet reversed) ---------------------
extern "C" {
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
void StubTaskDelete(void* p) {
    ++g_deleteCalls;
    std::free(p);
}
} // extern "C"

int main() {
    static_assert(sizeof(Task) == 0x70, "size");

    // Ctor: hardcoded effector, blend zeroed, truncations,
    // registration, untouched slot/end/target/padding.
    ResetFakes();
    timerMsGlobal = 10000;
    {
        Task* task = NewTask(Entity(), -1, 1000, 0xAB, 0x1FF);
        assert(task->GetTaskType() == 266);
        assert(task->m_time == -1 && task->m_blendTime == 1000);
        assert(task->m_pIKChain == nullptr);
        assert(task->m_effectorBoneTag == 5);
        assert(task->m_effectorVec.x == 0.0f &&
               task->m_effectorVec.y == 0.05f &&
               task->m_effectorVec.z == 0.0f);
        assert(task->m_pEntity == Entity());
        assert(task->GetLookAtEntity() == Entity());
        assert(task->m_offsetBoneTag == 7);
        CVector offset = task->GetLookAtOffset();
        assert(offset.x == 4 && offset.y == 5 && offset.z == 6);
        assert(task->m_speed == 0.5f);
        assert(task->m_nonNullEntity == 1);
        assert(task->m_blend == 0.0f); // zeroed, unlike base
        assert(task->m_isBlendingOut == 0);
        assert(Get<uint8>(task, 0x6C) == 0xAB);  // m_useTorso
        assert(Get<int8>(task, 0x6D) == -1);     // m_priority
        assert(g_events.size() == 1 &&
               g_events[0] == "register");
        assert(g_registerSelf == g_entity.b &&
               g_registerRef ==
                   reinterpret_cast<void**>(&task->m_pEntity));
        // Untouched quirks stay poisoned.
        assert(Get<uint8>(task, 0x20) == 0xAB); // m_slotID
        assert(Get<uint8>(task, 0x5C) == 0xAB); // m_endTime
        assert(Get<uint8>(task, 0x60) == 0xAB); // m_targetBlend
        assert(Get<uint8>(task, 0x64) == 0xAB); // m_targetTime
        assert(Get<uint8>(task, 0x6E) == 0xAB);
        assert(Get<uint8>(task, 0x6F) == 0xAB);
        assert(g_allocSizes.size() == 1 &&
               g_allocSizes[0] == 0x70);
        delete task; // D0: cleanup + operator delete
        assert(g_events.size() == 2 &&
               g_events[1] == "cleanup");
        assert(g_cleanupSelf == g_entity.b);
        assert(g_removed.empty());
        assert(g_deleteCalls == 1);
    }
    // Ctor with null entity: no registration.
    ResetFakes();
    {
        Task* task = NewTask(nullptr, 5000, 100, 0, 3);
        assert(task->m_nonNullEntity == 0);
        assert(task->GetLookAtEntity() == nullptr);
        assert(g_events.empty());
        delete task;
        assert(g_events.empty());
        assert(g_deleteCalls == 1);
    }

    // CreateIKChain: pivot forced to 4, hardcoded name/slot,
    // sign-extended priority, ClampLimits on success only.
    ResetFakes();
    {
        Task* task = NewTask(Entity(), 5000, 100, 1, -2);
        task->m_pivotBoneTag = 99;
        assert(task->CreateIKChain(Ped()) == 1);
        assert(task->m_pivotBoneTag == 4);
        assert(task->m_pIKChain == Chain());
        assert(g_adds.size() == 1);
        const Add& add = g_adds[0];
        assert(add.self == ikChainManGlobal);
        assert(add.name.empty() && add.slot == 0);
        assert(add.ped == g_ped.b && add.entity == g_entity.b);
        assert(add.effectorTag == 5 && add.pivotTag == 4);
        assert(add.effectorVec.y == 0.05f);
        assert(add.offsetTag == 7 && add.offsetPos.x == 4 &&
               add.offsetPos.z == 6);
        assert(add.speed == 0.5f && add.priority == -2);
        assert(g_clamps.size() == 1);
        assert(g_clamps[0].self == g_chain.b &&
               g_clamps[0].boneTag == 5 &&
               g_clamps[0].x == 0 && g_clamps[0].y == 1 &&
               g_clamps[0].z == 0 && g_clamps[0].current == 1);
        delete task; // chain removed, then cleanup
        assert(g_removed.size() == 1 &&
               g_removed[0] == g_chain.b);
        assert(g_events.size() == 3 &&
               g_events[1] == "remove" &&
               g_events[2] == "cleanup");
    }
    ResetFakes();
    g_addResult = nullptr;
    {
        Task* task = NewTask(nullptr, 5000, 100, 0, 3);
        assert(task->CreateIKChain(Ped()) == 0);
        assert(task->m_pIKChain == nullptr);
        assert(task->m_pivotBoneTag == 4); // stored anyway
        assert(g_clamps.empty());
        delete task;
    }

    // UpdateLookAtInfo without chain: retarget, priority
    // argument ignored, end = now + time even for -1.
    ResetFakes();
    timerMsGlobal = 20000;
    {
        Task* task = NewTask(Entity(), 5000, 100, 1, 3);
        task->m_isBlendingOut = 1;
        g_events.clear();
        char name[] = "ignored";
        task->UpdateLookAtInfo(name, nullptr, Entity2(), -1, 9,
                               RwV3d{1, 2, 3}, 0, 0.25f, 300,
                               127);
        assert(g_events.size() == 2 &&
               g_events[0] == "cleanup" &&
               g_events[1] == "register");
        assert(g_cleanupSelf == g_entity.b &&
               g_registerSelf == g_entity2.b);
        assert(task->m_pEntity == Entity2());
        assert(task->m_nonNullEntity == 1);
        assert(task->m_time == -1 && task->m_blendTime == 300);
        assert(task->m_offsetBoneTag == 9);
        assert(task->m_offsetPos.y == 2);
        assert(task->m_speed == 0.25f);
        assert(Get<uint8>(task, 0x6C) == 0); // useTorso updated
        assert(Get<int8>(task, 0x6D) == 3);  // priority kept
        assert(task->m_endTime == 19999);    // now + (-1)
        assert(task->m_targetBlend == 1.0f);
        assert(task->m_targetTime == 20300);
        assert(task->m_isBlendingOut == 0);
        delete task;
    }
    // Update to null entity with a live chain: forwards
    // UpdateEntity/UpdateOffset/UpdateTarget(1) in order.
    ResetFakes();
    timerMsGlobal = 30000;
    {
        Task* task = NewTask(Entity(), 5000, 100, 0, 3);
        assert(task->CreateIKChain(Ped()) == 1);
        g_events.clear();
        task->UpdateLookAtInfo(nullptr, Ped(), nullptr, 2000,
                               11, RwV3d{7, 8, 9}, 1, 0.75f,
                               400, -5);
        assert(g_events.size() == 4 &&
               g_events[0] == "cleanup" &&
               g_events[1] == "updateEntity" &&
               g_events[2] == "updateOffset" &&
               g_events[3] == "updateTarget");
        assert(g_updateEntityArg == nullptr);
        assert(g_updateOffsetTag == 11 &&
               g_updateOffsetPos.x == 7 &&
               g_updateOffsetPos.z == 9);
        assert(g_updateTargetArg == 1);
        assert(task->m_nonNullEntity == 0);
        assert(task->m_endTime == 32000);
        assert(task->m_targetTime == 30400);
        assert(Get<int8>(task, 0x6D) == 3);
        delete task;
        assert(g_removed.size() == 1);
    }

    // Clone with live chain: blend state + pivot copied,
    // chain not shared, blending-out reset, entity
    // re-registered.
    ResetFakes();
    {
        Task* task = NewTask(Entity(), 5000, 100, 1, -2);
        assert(task->CreateIKChain(Ped()) == 1);
        task->m_blend = 0.7f;
        task->m_endTime = 12345;
        task->m_targetBlend = 0.2f;
        task->m_targetTime = 23456;
        task->m_pivotBoneTag = 7;
        task->m_isBlendingOut = 1;
        g_events.clear();
        g_allocSizes.clear();
        Task* clone =
            static_cast<Task*>(task->Clone());
        assert(clone != task);
        assert(g_allocSizes.size() == 1 &&
               g_allocSizes[0] == 0x70);
        assert(clone->GetTaskType() == 266);
        assert(clone->m_time == 5000 &&
               clone->m_blendTime == 100);
        assert(clone->m_pIKChain == nullptr);
        assert(clone->m_pEntity == Entity());
        assert(clone->m_nonNullEntity == 1);
        assert(clone->m_offsetBoneTag == 7 &&
               clone->m_offsetPos.y == 5);
        assert(clone->m_speed == 0.5f);
        assert(clone->m_blend == 0.7f);
        assert(clone->m_endTime == 12345);
        assert(clone->m_targetBlend == 0.2f);
        assert(clone->m_targetTime == 23456);
        assert(clone->m_pivotBoneTag == 7);
        assert(clone->m_isBlendingOut == 0);
        assert(Get<uint8>(clone, 0x6C) == 1);
        assert(Get<int8>(clone, 0x6D) == -2);
        assert(g_events.size() == 1 &&
               g_events[0] == "register");
        delete clone;
        delete task;
    }
    // Clone without chain: blend reset to 0, end/target
    // stay poisoned, source pivot not copied.
    ResetFakes();
    {
        Task* task = NewTask(nullptr, -1, 100, 0, 3);
        task->m_blend = 0.7f;
        task->m_endTime = 12345;
        task->m_pivotBoneTag = 7;
        Task* clone =
            static_cast<Task*>(task->Clone());
        assert(clone->m_blend == 0.0f);
        assert(Get<uint8>(clone, 0x5C) == 0xAB);
        assert(Get<uint8>(clone, 0x60) == 0xAB);
        assert(Get<uint8>(clone, 0x64) == 0xAB);
        assert(clone->m_pivotBoneTag != 7);
        delete clone;
        delete task;
    }

    std::printf("test_task_simple_ik_look_at: OK\n");
    return 0;
}
