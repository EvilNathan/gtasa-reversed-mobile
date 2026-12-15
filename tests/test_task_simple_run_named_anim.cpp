// Host tests for CTaskSimpleRunNamedAnim
// (source/game/Task/TaskSimpleRunNamedAnim.cpp). Recording fakes
// for every external; stubs for already-reversed symbols are
// weak (attribute in front of the definition), base/not-yet-
// reversed ones are strong and live only here. No libc/libm/std::
// stubs (malloc/free/strcpy/sqrt are the real ones) and no stub
// for this class's own vtable/typeinfo; the base class
// CTaskSimpleAnim vtable/typeinfo storage is provided like the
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

#include "game/Task/TaskSimpleRunNamedAnim.h"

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

using Task = CTaskSimpleRunNamedAnim;

Raw g_ped, g_matrix, g_owner, g_anim, g_found, g_hierarchy,
    g_block, g_node;
void* g_blockResult = nullptr;
void* g_hierarchyResult = nullptr;
void* g_foundResult = nullptr;
CVector g_bonePos, g_delta, g_translation;
bool g_abortClearsAnim = false;

std::vector<std::size_t> g_taskAllocSizes;
struct BlendCall {
    void* clump;
    void* hierarchy;
    int32 flags;
    float blend;
};
std::vector<BlendCall> g_blends;
struct CallbackCall {
    void* assoc;
    void* callback;
    void* data;
};
std::vector<CallbackCall> g_finishCalls, g_deleteCalls;
std::vector<const char*> g_blockQueries;
struct GetAnimCall {
    const char* name;
    const void* block;
};
std::vector<GetAnimCall> g_getAnims;
std::vector<void*> g_updateHAnim, g_removeInvalid, g_reorganise;
std::vector<bool> g_removeInvalidFlags;
struct AssocQuery {
    void* clump;
    bool flag;
    void* hierarchy;
};
std::vector<AssocQuery> g_assocQueries;
struct BoneQuery {
    void* ped;
    uint32 bone;
    bool flag;
};
std::vector<BoneQuery> g_boneQueries;
struct MultiplyCall {
    const void* matrix;
    CVector vec;
};
std::vector<MultiplyCall> g_multiplies;
std::vector<void*> g_getNodes;
std::vector<float> g_translationTimes;
int g_fenceCalls = 0, g_serializeErrors = 0;
int32 g_serializeErrorArgs[2] = {};
std::vector<char> g_save, g_load;
std::size_t g_loadPos = 0;
void* g_abortArgs[3] = {};
int32 g_abortPriority = -1;
int g_abortCalls = 0;

extern "C" {
extern uint8 useDataFence asm("UseDataFence");
extern uint32 timerMs asm("_ZN6CTimer22m_snTimeInMillisecondsE");
extern char defaultAnimCB[]
    asm("_ZN20CDefaultAnimCallback13DefaultAnimCBEP21CAnimBlendAssociationPv");
} // extern "C"

void ResetFakes() {
    g_taskAllocSizes.clear();
    g_blends.clear();
    g_finishCalls.clear();
    g_deleteCalls.clear();
    g_blockQueries.clear();
    g_getAnims.clear();
    g_updateHAnim.clear();
    g_removeInvalid.clear();
    g_removeInvalidFlags.clear();
    g_reorganise.clear();
    g_assocQueries.clear();
    g_boneQueries.clear();
    g_multiplies.clear();
    g_getNodes.clear();
    g_translationTimes.clear();
    g_fenceCalls = 0;
    g_serializeErrors = 0;
    g_save.clear();
    g_load.clear();
    g_loadPos = 0;
    g_abortCalls = 0;
    g_abortPriority = -1;
    g_abortClearsAnim = false;
    g_bonePos = CVector(0.0f, 0.0f, 0.0f);
    g_delta = CVector(0.0f, 0.0f, 0.0f);
    g_translation = CVector(0.0f, 0.0f, 0.0f);
    for (Raw* raw : {&g_ped, &g_matrix, &g_owner, &g_anim,
                     &g_found, &g_hierarchy, &g_block, &g_node})
        std::memset(raw->b, 0, sizeof(raw->b));
    Put<void*>(g_ped.b, 0x18, g_matrix.b);          // matrix
    Put<void*>(g_ped.b, 0x20, g_ped.b + 0x800);     // clump
    Put<void*>(g_ped.b, 0x538, g_owner.b);          // event owner
    Put<void*>(g_hierarchy.b, 0x8, g_hierarchy.b + 0x100);
    Put<uint8>(g_block.b, 0x10, 1);                 // m_loaded
    Put<int16>(g_anim.b, 0x44, 777);                // anim id
    g_blockResult = g_block.b;
    g_hierarchyResult = g_hierarchy.b;
    g_foundResult = nullptr;
    useDataFence = 0;
    timerMs = 100000;
}

CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
Task* MakeTask(int32 flags = 0x10, float blend = 4.0f,
               int32 time = -1, bool dontInterrupt = false,
               bool runInSequence = false, bool offsetAtEnd = false,
               bool hold = false) {
    return new Task("WALK", "PED", flags, blend, time,
                    dontInterrupt, runInSequence, offsetAtEnd, hold);
}
uint8 Flags(Task* task) { return Get<uint8>(task, 0x18); }
void SetFlags(Task* task, uint8 flags) {
    Put<uint8>(task, 0x18, flags);
}
void* AnimOf(Task* task) { return Get<void*>(task, 0x10); }
void SetAnim(Task* task, void* anim) { Put<void*>(task, 0x10, anim); }
template <typename T>
void PushLoad(T value) {
    const char* p = reinterpret_cast<const char*>(&value);
    g_load.insert(g_load.end(), p, p + sizeof(T));
}
void PushLoadRaw(const void* data, std::size_t size) {
    const char* p = static_cast<const char*>(data);
    g_load.insert(g_load.end(), p, p + size);
}
void PushFence() { PushLoad<uint16>(0xBEEF); }
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char taskSimpleAnimTypeInfo[32] asm("_ZTI15CTaskSimpleAnim");
char taskSimpleAnimVtable[128] asm("_ZTV15CTaskSimpleAnim");
uint8 useDataFenceStorage asm("UseDataFence");
uint32 timerMsStorage asm("_ZN6CTimer22m_snTimeInMillisecondsE");
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void* StubGetAnimationBlock(const char* name)
    asm("_ZN12CAnimManager17GetAnimationBlockEPKc");
__attribute__((weak)) void* StubGetAnimationBlock(const char* name) {
    g_blockQueries.push_back(name);
    return g_blockResult;
}
__attribute__((weak)) void* StubGetAnimation(const char* name,
                                             const void* block)
    asm("_ZN12CAnimManager12GetAnimationEPKcPK10CAnimBlock");
__attribute__((weak)) void* StubGetAnimation(const char* name,
                                             const void* block) {
    g_getAnims.push_back({name, block});
    return g_hierarchyResult;
}
__attribute__((weak)) void* StubBlendAnimation(void* clump,
                                               void* hierarchy,
                                               int32 flags,
                                               float blend)
    asm("_ZN12CAnimManager14BlendAnimationEP7RpClump"
        "P19CAnimBlendHierarchyif");
__attribute__((weak)) void* StubBlendAnimation(void* clump,
                                               void* hierarchy,
                                               int32 flags,
                                               float blend) {
    g_blends.push_back({clump, hierarchy, flags, blend});
    return g_anim.b;
}
__attribute__((weak)) void StubSetFinishCallback(void* assoc,
                                                 void* callback,
                                                 void* data)
    asm("_ZN21CAnimBlendAssociation17SetFinishCallbackEPFvPS_PvES1_");
__attribute__((weak)) void StubSetFinishCallback(void* assoc,
                                                 void* callback,
                                                 void* data) {
    g_finishCalls.push_back({assoc, callback, data});
}
__attribute__((weak)) void StubSetDeleteCallback(void* assoc,
                                                 void* callback,
                                                 void* data)
    asm("_ZN21CAnimBlendAssociation17SetDeleteCallbackEPFvPS_PvES1_");
__attribute__((weak)) void StubSetDeleteCallback(void* assoc,
                                                 void* callback,
                                                 void* data) {
    g_deleteCalls.push_back({assoc, callback, data});
}
__attribute__((weak)) void* StubGetNode(void* assoc, int32 index)
    asm("_ZN21CAnimBlendAssociation7GetNodeEi");
__attribute__((weak)) void* StubGetNode(void* assoc, int32 index) {
    (void)index;
    g_getNodes.push_back(assoc);
    return g_node.b;
}
__attribute__((weak)) void StubGetCurrentTranslation(void* node,
                                                     CVector& out,
                                                     float time)
    asm("_ZN14CAnimBlendNode21GetCurrentTranslationER7CVectorf");
__attribute__((weak)) void StubGetCurrentTranslation(void* node,
                                                     CVector& out,
                                                     float time) {
    (void)node;
    g_translationTimes.push_back(time);
    out = g_translation;
}
__attribute__((weak)) void StubUpdateRpHAnim(void* ped)
    asm("_ZN7CEntity13UpdateRpHAnimEv");
__attribute__((weak)) void StubUpdateRpHAnim(void* ped) {
    g_updateHAnim.push_back(ped);
}
__attribute__((weak)) void StubGetBonePosition(void* ped,
                                               CVector& out,
                                               uint32 bone, bool flag)
    asm("_ZN4CPed15GetBonePositionER5RwV3djb");
__attribute__((weak)) void StubGetBonePosition(void* ped,
                                               CVector& out,
                                               uint32 bone, bool flag) {
    g_boneQueries.push_back({ped, bone, flag});
    out = g_bonePos;
}
__attribute__((weak)) void StubRemoveInvalidEvents(void* group,
                                                   bool flag)
    asm("_ZN11CEventGroup19RemoveInvalidEventsEb");
__attribute__((weak)) void StubRemoveInvalidEvents(void* group,
                                                   bool flag) {
    g_removeInvalid.push_back(group);
    g_removeInvalidFlags.push_back(flag);
}
__attribute__((weak)) void StubReorganise(void* group)
    asm("_ZN11CEventGroup10ReorganiseEv");
__attribute__((weak)) void StubReorganise(void* group) {
    g_reorganise.push_back(group);
}
__attribute__((weak)) void* StubGetAssociation(void* clump, bool flag,
                                               void* hierarchy)
    asm("_Z30RpAnimBlendClumpGetAssociationP7RpClumpb"
        "P19CAnimBlendHierarchy");
__attribute__((weak)) void* StubGetAssociation(void* clump, bool flag,
                                               void* hierarchy) {
    g_assocQueries.push_back({clump, flag, hierarchy});
    return g_foundResult;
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
    std::memcpy(data, g_load.data() + g_loadPos, size);
    g_loadPos += size;
}
} // extern "C"

// Outside extern "C": returns CVector by value.
__attribute__((weak)) CVector StubMultiply3x3(const void* matrix,
                                              const CVector& vec)
    asm("_Z11Multiply3x3RK7CMatrixRK7CVector");
__attribute__((weak)) CVector StubMultiply3x3(const void* matrix,
                                              const CVector& vec) {
    g_multiplies.push_back({matrix, vec});
    return g_delta;
}

// --- strong stubs (base / not yet reversed) ---------------------
extern "C" {
void* StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* StubTaskNew(std::size_t size) {
    g_taskAllocSizes.push_back(size);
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
void* StubGetSubTask(const void*) asm("_ZNK11CTaskSimple10GetSubTaskEv");
void* StubGetSubTask(const void*) { return nullptr; }
bool StubIsSimple(const void*) asm("_ZNK11CTaskSimple12IsSimpleTaskEv");
bool StubIsSimple(const void*) { return true; }
bool StubSetPedPosition(void*, void*)
    asm("_ZN11CTaskSimple14SetPedPositionEP4CPed");
bool StubSetPedPosition(void*, void*) { return false; }
void StubStopTimer(void*, const void*) asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
bool StubAnimMakeAbortable(void* self, void* ped, int32 priority,
                           const void* event)
    asm("_ZN15CTaskSimpleAnim13MakeAbortableEP4CPediPK6CEvent");
bool StubAnimMakeAbortable(void* self, void* ped, int32 priority,
                           const void* event) {
    ++g_abortCalls;
    g_abortArgs[0] = self;
    g_abortArgs[1] = ped;
    g_abortArgs[2] = const_cast<void*>(event);
    g_abortPriority = priority;
    if (g_abortClearsAnim)
        Put<void*>(self, 0x10, nullptr);
    return true;
}
void StubFinishRunAnimCB(void*, void*)
    asm("_ZN15CTaskSimpleAnim15FinishRunAnimCBEP21CAnimBlendAssociationPv");
void StubFinishRunAnimCB(void*, void*) {}
void StubDefaultAnimCB(void*, void*)
    asm("_ZN20CDefaultAnimCallback13DefaultAnimCBEP21CAnimBlendAssociationPv");
void StubDefaultAnimCB(void*, void*) {}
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
struct BadTask : Task {
    BadTask() : Task("WALK", "PED", 0, 1.0f, -1, false, false,
                     false, false) {}
    int32 GetTaskType() const override { return 999; }
};
} // namespace

int main() {
    // Ctor: poisoned allocation, flag bits 3/7 survive (0xAB),
    // bit1=dontInterrupt, bit4=runInSequence, bit5=offsetAtEnd,
    // bit2=holdLastFrame, bits 0/6 cleared.
    ResetFakes();
    Task* task = MakeTask(0x123, 2.5f, 5000, true, false, true,
                          false);
    assert(g_taskAllocSizes.size() == 1 &&
           g_taskAllocSizes[0] == 0x78);
    assert(Flags(task) == 0xAA); // 1010 1010
    assert(std::strcmp(task->m_animName, "WALK") == 0);
    assert(std::strcmp(task->m_animGroupName, "PED") == 0);
    assert(task->m_flags == 0x123);
    assert(task->m_fBlendDelta == 2.5f);
    assert(task->m_iTime == 5000);
    assert(task->m_timer.m_iStartTime == 0 &&
           task->m_timer.m_iDuration == 0 &&
           task->m_timer.m_bIsActive == 0 &&
           task->m_timer.m_bIsStopped == 0);
    assert(task->m_offsetAtEnd.x == 0.0f &&
           task->m_offsetAtEnd.y == 0.0f &&
           task->m_offsetAtEnd.z == 0.0f);
    assert(AnimOf(task) == nullptr);
    assert(task->m_pAnimHierarchy ==
           reinterpret_cast<CAnimBlendHierarchy*>(g_hierarchy.b));
    assert(g_blockQueries.size() == 1 &&
           std::strcmp(g_blockQueries[0], "PED") == 0);
    assert(g_getAnims.size() == 1 &&
           std::strcmp(g_getAnims[0].name, "WALK") == 0 &&
           g_getAnims[0].block == g_block.b);
    // m_animID uninitialised: poison survives (quirk).
    assert(Get<uint16>(task, 0x70) == 0xABAB);
    assert(task->GetTaskType() == 401);
    assert(task->GetIsDontInterrupt());
    assert(task->GetBlendDelta() == 2.5f);

    // Clone carries names/flags/blend/time and the four bools.
    Task* clone = static_cast<Task*>(task->Clone());
    assert(clone != task);
    assert(Flags(clone) == 0xAA);
    assert(std::strcmp(clone->m_animName, "WALK") == 0);
    assert(clone->m_flags == 0x123 && clone->m_iTime == 5000 &&
           clone->m_fBlendDelta == 2.5f);
    delete clone;
    delete task;

    // Ctor with missing block: hierarchy null, no GetAnimation.
    ResetFakes();
    g_blockResult = nullptr;
    task = MakeTask();
    assert(task->m_pAnimHierarchy == nullptr);
    assert(g_getAnims.empty());
    // ProcessPed finishes at once without a hierarchy.
    assert(task->ProcessPed(Ped()));
    delete task;

    // StartAnim: timer armed, m_bIsStopped untouched, flags bit2
    // set, delete-callback when no sequence/offset/flag8.
    ResetFakes();
    task = MakeTask(0x10, 4.0f, 3000);
    task->m_timer.m_bIsStopped = 1;
    task->StartAnim(Ped());
    assert(task->m_timer.m_bIsActive == 1);
    assert(task->m_timer.m_iStartTime == 100000);
    assert(task->m_timer.m_iDuration == 3000);
    assert(task->m_timer.m_bIsStopped == 1); // quirk
    assert(task->m_flags == 0x14);
    assert(g_blends.size() == 1);
    assert(g_blends[0].clump == g_ped.b + 0x800);
    assert(g_blends[0].hierarchy == g_hierarchy.b);
    assert(g_blends[0].flags == 0x14 && g_blends[0].blend == 4.0f);
    assert(AnimOf(task) == g_anim.b);
    assert(task->m_animID == 777);
    assert(g_finishCalls.empty() && g_deleteCalls.size() == 1);
    assert(g_deleteCalls[0].assoc == g_anim.b);
    assert(g_deleteCalls[0].callback ==
           reinterpret_cast<void*>(&CTaskSimpleAnim::FinishRunAnimCB));
    assert(g_deleteCalls[0].data == task);
    delete task;

    // StartAnim callback selection: offsetAtEnd -> move-ped CB;
    // runInSequence -> finish CB; flags&8 -> finish CB and bit2
    // of m_flags NOT set. Negative time leaves the timer alone.
    ResetFakes();
    task = MakeTask(0x10, 4.0f, -1, false, false, true, false);
    task->StartAnim(Ped());
    assert(task->m_timer.m_bIsActive == 0);
    assert(g_finishCalls.size() == 1);
    assert(g_finishCalls[0].callback ==
           reinterpret_cast<void*>(&Task::FinishRunAnimMovePedCB));
    delete task;

    ResetFakes();
    task = MakeTask(0x10, 4.0f, -1, false, true, false, false);
    task->StartAnim(Ped());
    assert(g_finishCalls.size() == 1 && g_deleteCalls.empty());
    assert(g_finishCalls[0].callback ==
           reinterpret_cast<void*>(&CTaskSimpleAnim::FinishRunAnimCB));
    delete task;

    ResetFakes();
    task = MakeTask(0x18, 4.0f, -1);
    task->StartAnim(Ped());
    assert(task->m_flags == 0x18); // bit2 not ORed in
    assert(g_finishCalls.size() == 1 && g_deleteCalls.empty());
    delete task;

    // FinishRunAnimMovePedCB: translation captured, offset flag
    // set, assoc flag 0x2000 set; delete-callback re-armed when
    // neither finish condition holds.
    ResetFakes();
    task = MakeTask();
    SetAnim(task, g_anim.b);
    g_translation = CVector(1.0f, 2.0f, 3.0f);
    Task::FinishRunAnimMovePedCB(
        reinterpret_cast<CAnimBlendAssociation*>(g_anim.b), task);
    assert(g_getNodes.size() == 1 && g_getNodes[0] == g_anim.b);
    assert(g_translationTimes.size() == 1 &&
           g_translationTimes[0] == 0.0f);
    assert(task->m_offsetAtEnd.x == 1.0f &&
           task->m_offsetAtEnd.y == 2.0f &&
           task->m_offsetAtEnd.z == 3.0f);
    assert(Flags(task) & 0x40);
    assert(Get<uint16>(g_anim.b, 0x46) == 0x2000);
    assert(!(Flags(task) & 0x1));
    assert(g_deleteCalls.size() == 1 &&
           g_deleteCalls[0].data == task);
    // Finish when assoc flag bit3 was set.
    Put<uint16>(g_anim.b, 0x46, 0x8);
    Task::FinishRunAnimMovePedCB(
        reinterpret_cast<CAnimBlendAssociation*>(g_anim.b), task);
    assert(Flags(task) & 0x1);
    assert(AnimOf(task) == nullptr);
    assert(Get<uint16>(g_anim.b, 0x46) == 0x2008);
    delete task;

    // Finish also when assoc+0x48 == 2.
    ResetFakes();
    task = MakeTask();
    SetAnim(task, g_anim.b);
    Put<int32>(g_anim.b, 0x48, 2);
    Task::FinishRunAnimMovePedCB(
        reinterpret_cast<CAnimBlendAssociation*>(g_anim.b), task);
    assert(Flags(task) & 0x1 && AnimOf(task) == nullptr);
    assert(g_deleteCalls.empty());
    delete task;

    // OffsetPedPosition: matrix position += rotated offset,
    // ped flags bit 0x800000 set, offset flag cleared.
    ResetFakes();
    task = MakeTask();
    task->m_offsetAtEnd = CVector(0.5f, 0.25f, -1.0f);
    SetFlags(task, Flags(task) | 0x40);
    Put<CVector>(g_matrix.b, 0x30, CVector(10.0f, 20.0f, 30.0f));
    g_delta = CVector(1.0f, -2.0f, 0.5f);
    task->OffsetPedPosition(Ped());
    assert(g_updateHAnim.size() == 1 && g_updateHAnim[0] == g_ped.b);
    assert(Get<uint64>(g_ped.b, 0x28) == 0x800000);
    assert(g_multiplies.size() == 1 &&
           g_multiplies[0].matrix == g_matrix.b &&
           g_multiplies[0].vec.x == 0.5f);
    CVector pos = Get<CVector>(g_matrix.b, 0x30);
    assert(pos.x == 11.0f && pos.y == 18.0f && pos.z == 30.5f);
    assert(!(Flags(task) & 0x40));
    delete task;

    // ProcessPed applies a pending offset first (bit6), then
    // with m_pAnim set returns m_bIsFinished.
    ResetFakes();
    task = MakeTask();
    SetAnim(task, g_anim.b);
    SetFlags(task, Flags(task) | 0x40);
    Put<CVector>(g_matrix.b, 0x30, CVector(0.0f, 0.0f, 0.0f));
    g_delta = CVector(3.0f, 0.0f, 0.0f);
    assert(!task->ProcessPed(Ped()));
    assert(Get<CVector>(g_matrix.b, 0x30).x == 3.0f);
    assert(g_blends.empty());
    delete task;

    // Finished + offsetAtEnd: immediate true, no assoc query.
    ResetFakes();
    task = MakeTask(0x10, 4.0f, -1, false, false, true, false);
    SetFlags(task, Flags(task) | 0x1);
    assert(task->ProcessPed(Ped()));
    assert(g_assocQueries.empty() && g_boneQueries.empty());
    delete task;

    // Finished, no association: bone queried (3, false), true.
    ResetFakes();
    task = MakeTask(0x10, 200.0f);
    SetFlags(task, Flags(task) | 0x1);
    g_foundResult = nullptr;
    assert(task->ProcessPed(Ped()));
    assert(g_assocQueries.size() == 1 &&
           g_assocQueries[0].clump == g_ped.b + 0x800 &&
           g_assocQueries[0].flag &&
           g_assocQueries[0].hierarchy == g_hierarchy.b);
    assert(g_boneQueries.size() == 1 && g_boneQueries[0].bone == 3 &&
           !g_boneQueries[0].flag);
    delete task;

    // Finished, blend <= 100: no blend-out even far away.
    ResetFakes();
    task = MakeTask(0x10, 100.0f);
    SetFlags(task, Flags(task) | 0x1);
    g_foundResult = g_found.b;
    Put<CVector>(g_matrix.b, 0x30, CVector(10.0f, 0.0f, 0.0f));
    assert(task->ProcessPed(Ped()));
    assert(Get<uint16>(g_found.b, 0x46) == 0);
    delete task;

    // Finished, blend > 100 but within 1.0 of the bone: no-op.
    ResetFakes();
    task = MakeTask(0x10, 200.0f);
    SetFlags(task, Flags(task) | 0x1);
    g_foundResult = g_found.b;
    Put<CVector>(g_matrix.b, 0x30, CVector(0.5f, 0.0f, 0.0f));
    assert(task->ProcessPed(Ped()));
    assert(Get<uint16>(g_found.b, 0x46) == 0);
    delete task;

    // Finished, blend > 100 and far: blend-out forced.
    ResetFakes();
    task = MakeTask(0x10, 200.0f);
    SetFlags(task, Flags(task) | 0x1);
    g_foundResult = g_found.b;
    Put<CVector>(g_matrix.b, 0x30, CVector(10.0f, 0.0f, 0.0f));
    assert(task->ProcessPed(Ped()));
    assert(Get<uint16>(g_found.b, 0x46) == 4);
    assert(Get<float>(g_found.b, 0x34) == -200.0f);
    delete task;

    // Hierarchy without sequences: immediate true.
    ResetFakes();
    task = MakeTask();
    Put<void*>(g_hierarchy.b, 0x8, nullptr);
    assert(task->ProcessPed(Ped()));
    delete task;

    // DontInterrupt with (flags & 0xA) != 8 prunes the ped event
    // group; with == 8 it does not.
    ResetFakes();
    task = MakeTask(0x10, 4.0f, -1, true);
    SetAnim(task, g_anim.b);
    assert(!task->ProcessPed(Ped()));
    assert(g_removeInvalid.size() == 1 &&
           g_removeInvalid[0] == g_owner.b + 0xC8 &&
           g_removeInvalidFlags[0]);
    assert(g_reorganise.size() == 1 &&
           g_reorganise[0] == g_owner.b + 0xC8);
    delete task;

    ResetFakes();
    task = MakeTask(0x18, 4.0f, -1, true); // 0x18 & 0xA == 8
    SetAnim(task, g_anim.b);
    assert(!task->ProcessPed(Ped()));
    assert(g_removeInvalid.empty() && g_reorganise.empty());
    delete task;

    // No anim yet, association with +0x58 set: true, no start.
    ResetFakes();
    task = MakeTask();
    g_foundResult = g_found.b;
    Put<void*>(g_found.b, 0x58, g_found.b + 0x100);
    assert(task->ProcessPed(Ped()));
    assert(g_blends.empty());
    delete task;

    // No anim, no association: StartAnim runs.
    ResetFakes();
    task = MakeTask();
    g_foundResult = nullptr;
    assert(!task->ProcessPed(Ped()));
    assert(g_blends.size() == 1 && AnimOf(task) == g_anim.b);
    delete task;

    // Timer active, not expired: falls through to anim check.
    ResetFakes();
    task = MakeTask(0x10, 4.0f, 5000);
    SetAnim(task, g_anim.b);
    task->m_timer.m_bIsActive = 1;
    task->m_timer.m_iStartTime = 99000;
    task->m_timer.m_iDuration = 5000;
    assert(!task->ProcessPed(Ped()));
    assert(!(Flags(task) & 0x1));
    delete task;

    // Timer stopped: start reset to now, stopped cleared.
    ResetFakes();
    task = MakeTask(0x10, 4.0f, 5000);
    SetAnim(task, g_anim.b);
    task->m_timer.m_bIsActive = 1;
    task->m_timer.m_bIsStopped = 1;
    task->m_timer.m_iStartTime = 1;
    task->m_timer.m_iDuration = 5000;
    assert(!task->ProcessPed(Ped()));
    assert(task->m_timer.m_bIsStopped == 0);
    assert(task->m_timer.m_iStartTime == 100000);
    delete task;

    // Timer expired, !(flags & 8): anim detached with the
    // default callback, finished set, true.
    ResetFakes();
    task = MakeTask(0x10, 4.0f, 5000);
    SetAnim(task, g_anim.b);
    task->m_timer.m_bIsActive = 1;
    task->m_timer.m_iStartTime = 90000;
    task->m_timer.m_iDuration = 5000;
    assert(task->ProcessPed(Ped()));
    assert(Flags(task) & 0x1);
    assert(AnimOf(task) == nullptr);
    assert(g_finishCalls.size() == 1 &&
           g_finishCalls[0].assoc == g_anim.b &&
           g_finishCalls[0].callback ==
               static_cast<void*>(defaultAnimCB) &&
           g_finishCalls[0].data == nullptr);
    delete task;

    // Timer expired, flags & 8: virtual MakeAbortable(ped, 0,
    // nullptr); result ignored, anim check still runs.
    ResetFakes();
    task = MakeTask(0x18, 4.0f, 5000);
    SetAnim(task, g_anim.b);
    task->m_timer.m_bIsActive = 1;
    task->m_timer.m_iStartTime = 90000;
    task->m_timer.m_iDuration = 5000;
    assert(!task->ProcessPed(Ped()));
    assert(g_abortCalls == 1 && g_abortArgs[0] == task &&
           g_abortArgs[1] == g_ped.b && g_abortArgs[2] == nullptr &&
           g_abortPriority == 0);
    assert(g_blends.empty());
    delete task;

    // Same, but MakeAbortable cleared the anim: StartAnim runs
    // again in the same call (quirk).
    ResetFakes();
    task = MakeTask(0x18, 4.0f, 5000);
    SetAnim(task, g_anim.b);
    task->m_timer.m_bIsActive = 1;
    task->m_timer.m_iStartTime = 90000;
    task->m_timer.m_iDuration = 5000;
    g_abortClearsAnim = true;
    g_foundResult = nullptr;
    assert(!task->ProcessPed(Ped()));
    assert(g_abortCalls == 1 && g_blends.size() == 1);
    delete task;

    // Serialize layout: type, anim[24], group[16], flags, blend,
    // time; one data fence per save when enabled.
    ResetFakes();
    task = MakeTask(0x123, 2.5f, 5000);
    useDataFence = 1;
    task->Serialize();
    assert(g_fenceCalls == 6);
    assert(g_save.size() == 4 + 24 + 16 + 4 + 4 + 4);
    assert(Get<int32>(g_save.data(), 0) == 401);
    assert(std::memcmp(g_save.data() + 4, task->m_animName, 24) ==
           0);
    assert(std::memcmp(g_save.data() + 28, task->m_animGroupName,
                       16) == 0);
    assert(Get<int32>(g_save.data(), 44) == 0x123);
    assert(Get<float>(g_save.data(), 48) == 2.5f);
    assert(Get<int32>(g_save.data(), 52) == 5000);
    delete task;

    // Serialize with a foreign task type: error, only type saved.
    ResetFakes();
    BadTask* bad = new BadTask();
    bad->Serialize();
    assert(g_serializeErrors == 1);
    assert(g_serializeErrorArgs[0] == 401 &&
           g_serializeErrorArgs[1] == 999);
    assert(g_save.size() == 4 && Get<int32>(g_save.data(), 0) == 999);
    delete bad;

    // CreateTask round trip: loaded time discarded (-1), bools
    // all false, fences consumed per load.
    ResetFakes();
    {
        char anim[24] = {};
        char group[16] = {};
        std::strcpy(anim, "RUN");
        std::strcpy(group, "PED");
        useDataFence = 1;
        PushFence();
        PushLoadRaw(anim, 24);
        PushFence();
        PushLoadRaw(group, 16);
        PushFence();
        PushLoad<int32>(0x55);
        PushFence();
        PushLoad<float>(7.5f);
        PushFence();
        PushLoad<int32>(9999);
    }
    Task* created = static_cast<Task*>(Task::CreateTask());
    assert(created != nullptr);
    assert(g_loadPos == g_load.size());
    assert(std::strcmp(created->m_animName, "RUN") == 0);
    assert(std::strcmp(created->m_animGroupName, "PED") == 0);
    assert(created->m_flags == 0x55);
    assert(created->m_fBlendDelta == 7.5f);
    assert(created->m_iTime == -1); // quirk
    assert(Flags(created) == 0x88); // poison bits 3/7 only
    delete created;

    // CreateTask with missing / unloaded block: nullptr.
    ResetFakes();
    g_blockResult = nullptr;
    {
        char anim[24] = {};
        char group[16] = {};
        PushLoadRaw(anim, 24);
        PushLoadRaw(group, 16);
        PushLoad<int32>(0);
        PushLoad<float>(1.0f);
        PushLoad<int32>(0);
    }
    assert(Task::CreateTask() == nullptr);

    ResetFakes();
    Put<uint8>(g_block.b, 0x10, 0); // not loaded
    {
        char anim[24] = {};
        char group[16] = {};
        PushLoadRaw(anim, 24);
        PushLoadRaw(group, 16);
        PushLoad<int32>(0);
        PushLoad<float>(1.0f);
        PushLoad<int32>(0);
    }
    assert(Task::CreateTask() == nullptr);

    // Destructor (implicit, base cleanup): finish callback reset
    // to default, assoc flag bit2 set, blend-out forced to -1
    // when not holding the last frame.
    ResetFakes();
    task = MakeTask(0x10, 4.0f, -1, false, false, false, false);
    SetAnim(task, g_anim.b);
    Put<float>(g_anim.b, 0x30, 1.0f);
    Put<float>(g_anim.b, 0x34, 0.5f);
    delete task;
    assert(g_finishCalls.size() == 1 &&
           g_finishCalls[0].callback ==
               static_cast<void*>(defaultAnimCB) &&
           g_finishCalls[0].data == nullptr);
    assert(Get<uint16>(g_anim.b, 0x46) & 4);
    assert(Get<float>(g_anim.b, 0x34) == -1.0f);

    std::printf("test_task_simple_run_named_anim OK\n");
    return 0;
}
