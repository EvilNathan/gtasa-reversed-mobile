// Host tests for CTaskSimpleBeKickedOnGround
// (source/game/Task/TaskSimpleBeKickedOnGround.cpp). Recording
// fakes for every external; stubs for already-reversed symbols
// are weak (attribute in front of the out-of-line definition),
// the not-yet-reversed CTaskSimple base (weak inert stubs in
// tests/collision_stubs.cpp) and the remaining externals are
// strong and live only here. No libc/libm/std::/global
// new/delete or vtable/typeinfo stubs for this class; the
// base class typeinfo is provided like the other task tests.
// Reversed != verified: these tests pin the behaviour read
// from the disassembly, not device behaviour.
#undef NDEBUG // asserts carry side effects; suite builds Release
#include <cassert>
#include <climits>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <new>
#include <string>
#include <vector>

#include "game/Task/TaskSimpleBeKickedOnGround.h"

using Task = CTaskSimpleBeKickedOnGround;

namespace {
std::string g_log;
std::vector<bool> g_kickingQueue;
int g_kickingCalls = 0;
int g_firstAssocCalls = 0;
void* g_firstAssocClump = nullptr;
uint32 g_firstAssocMask = 0;
void* g_firstAssocResult = nullptr;
int g_blendCalls = 0;
void* g_blendClump = nullptr;
int32 g_blendGroup = -1;
int32 g_blendId = -1;
float g_blendDelta = 0.0f;
uint16 g_blendPresetFlags = 0;
int g_setTimeCalls = 0;
void* g_setTimeAnim = nullptr;
float g_setTimeValue = -1.0f;
int g_finishCbCalls = 0;
void* g_finishAnim = nullptr;
void* g_finishFn = nullptr;
void* g_finishData = nullptr;
int g_hierarchyCalls = 0;
void* g_hierarchyClump = nullptr;
int g_idIndexCalls = 0;
void* g_idIndexHierarchy = nullptr;
int32 g_idIndexId = 0;
int32 g_idIndexResult = 0;
int g_matrixArrayCalls = 0;
void* g_matrixArrayHierarchy = nullptr;
int g_transformCalls = 0;
void* g_transformOut = nullptr;
const void* g_transformIn = nullptr;
int32 g_transformCount = 0;
const void* g_transformMatrix = nullptr;
float g_transformPoint[3] = {};
int g_baseCtorCalls = 0;
int g_baseDtorCalls = 0;
std::vector<std::size_t> g_allocSizes;
int g_taskDeleteCalls = 0;
void* g_taskDeletePtr = nullptr;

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

Raw g_ped, g_clump, g_clump2, g_boneStruct, g_hierarchy;
Raw g_matrices;
Raw g_anims[32];
int g_animCount = 0;
void* NewAnim(uint16 flags = 0) {
    Raw& anim = g_anims[g_animCount++ % 32];
    std::memset(anim.b, 0, sizeof(anim.b));
    Put<uint16>(anim.b, 0x46, flags);
    Put<float>(anim.b, 0x34, 123.0f); // blend delta sentinel
    return anim.b;
}
void ResetFakes() {
    g_log.clear();
    g_kickingQueue.clear();
    g_kickingCalls = g_firstAssocCalls = g_blendCalls = 0;
    g_setTimeCalls = g_finishCbCalls = g_hierarchyCalls = 0;
    g_idIndexCalls = g_matrixArrayCalls = g_transformCalls = 0;
    g_baseCtorCalls = g_baseDtorCalls = g_taskDeleteCalls = 0;
    g_allocSizes.clear();
    g_firstAssocResult = nullptr;
    g_blendPresetFlags = 0;
    g_idIndexResult = 0;
    std::memset(g_ped.b, 0, sizeof(g_ped.b));
    Put<void*>(g_ped.b, 0x20, g_clump.b);
    Put<void*>(g_ped.b, 0x5A8, g_boneStruct.b);
    Put<int32>(g_boneStruct.b, 0x18, 7);
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char taskSimpleTypeInfo[32] asm("_ZTI11CTaskSimple");
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) bool StubKickingWhenDown()
    asm("_ZN13CLocalisation15KickingWhenDownEv");
__attribute__((weak)) bool StubKickingWhenDown() {
    ++g_kickingCalls;
    g_log += 'K';
    if (g_kickingQueue.empty())
        return true;
    bool result = g_kickingQueue.front();
    g_kickingQueue.erase(g_kickingQueue.begin());
    return result;
}
__attribute__((weak)) void* StubFirstAssoc(void* clump,
                                           uint32 mask)
    asm("_Z35RpAnimBlendClumpGetFirstAssociationP7RpClumpj");
__attribute__((weak)) void* StubFirstAssoc(void* clump,
                                           uint32 mask) {
    ++g_firstAssocCalls;
    g_firstAssocClump = clump;
    g_firstAssocMask = mask;
    g_log += 'A';
    return g_firstAssocResult;
}
__attribute__((weak)) void* StubBlend(void* clump, int32 group,
                                      int32 id, float delta)
    asm("_ZN12CAnimManager14BlendAnimationEP7RpClump"
        "12AssocGroupId11AnimationIdf");
__attribute__((weak)) void* StubBlend(void* clump, int32 group,
                                      int32 id, float delta) {
    ++g_blendCalls;
    g_blendClump = clump;
    g_blendGroup = group;
    g_blendId = id;
    g_blendDelta = delta;
    g_log += 'B';
    return NewAnim(g_blendPresetFlags);
}
__attribute__((weak)) void StubSetCurrentTime(void* anim,
                                              float time)
    asm("_ZN21CAnimBlendAssociation14SetCurrentTimeEf");
__attribute__((weak)) void StubSetCurrentTime(void* anim,
                                              float time) {
    ++g_setTimeCalls;
    g_setTimeAnim = anim;
    g_setTimeValue = time;
    g_log += 'T';
}
__attribute__((weak)) void StubSetFinishCb(void* anim, void* fn,
                                           void* data)
    asm("_ZN21CAnimBlendAssociation17SetFinishCallback"
        "EPFvPS_PvES1_");
__attribute__((weak)) void StubSetFinishCb(void* anim, void* fn,
                                           void* data) {
    ++g_finishCbCalls;
    g_finishAnim = anim;
    g_finishFn = fn;
    g_finishData = data;
    g_log += 'F';
}
__attribute__((weak)) void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
__attribute__((weak)) void StubStopTimer(void*, const void*) {}
__attribute__((weak)) void StubSerialize(void*)
    asm("_ZN5CTask9SerializeEv");
__attribute__((weak)) void StubSerialize(void*) {}
} // extern "C"

// --- strong stubs (not yet reversed / base) ---------------------
extern "C" {
void StubDefaultCb(void*, void*)
    asm("_ZN20CDefaultAnimCallback13DefaultAnimCB"
        "EP21CAnimBlendAssociationPv");
void StubDefaultCb(void*, void*) { g_log += 'D'; }
void* StubGetHierarchy(void* clump)
    asm("_Z29GetAnimHierarchyFromSkinClumpP7RpClump");
void* StubGetHierarchy(void* clump) {
    ++g_hierarchyCalls;
    g_hierarchyClump = clump;
    g_log += 'H';
    return g_hierarchy.b;
}
int32 StubIdGetIndex(void* hierarchy, int32 id)
    asm("_Z17RpHAnimIDGetIndexP16RpHAnimHierarchyi");
int32 StubIdGetIndex(void* hierarchy, int32 id) {
    ++g_idIndexCalls;
    g_idIndexHierarchy = hierarchy;
    g_idIndexId = id;
    g_log += 'I';
    return g_idIndexResult;
}
void* StubGetMatrixArray(void* hierarchy)
    asm("_Z30RpHAnimHierarchyGetMatrixArrayP16RpHAnimHierarchy");
void* StubGetMatrixArray(void* hierarchy) {
    ++g_matrixArrayCalls;
    g_matrixArrayHierarchy = hierarchy;
    g_log += 'M';
    return g_matrices.b;
}
void* StubTransformPoints(void* out, const void* in, int32 count,
                          const void* matrix)
    asm("_Z20RwV3dTransformPointsP5RwV3dPKS_iPK11RwMatrixTag");
void* StubTransformPoints(void* out, const void* in, int32 count,
                          const void* matrix) {
    ++g_transformCalls;
    g_transformOut = out;
    g_transformIn = in;
    g_transformCount = count;
    g_transformMatrix = matrix;
    std::memcpy(g_transformPoint, in, sizeof(g_transformPoint));
    g_log += 'X';
    return out;
}
void* StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* StubTaskNew(std::size_t size) {
    g_allocSizes.push_back(size);
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size); // poison: untouched bytes visible
    return p;
}
void StubTaskDelete(void* p) asm("_ZN5CTaskdlEPv");
void StubTaskDelete(void* p) {
    ++g_taskDeleteCalls;
    g_taskDeletePtr = p;
    std::free(p);
}
void StubTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void StubTaskSimpleCtor(void* self) {
    ++g_baseCtorCalls;
    Put<void*>(self, 0x8, nullptr); // m_pParent
}
void StubTaskSimpleDtor(void*) asm("_ZN11CTaskSimpleD2Ev");
void StubTaskSimpleDtor(void*) { ++g_baseDtorCalls; }
void* StubGetSubTask(const void*)
    asm("_ZNK11CTaskSimple10GetSubTaskEv");
void* StubGetSubTask(const void*) { return nullptr; }
bool StubIsSimple(const void*)
    asm("_ZNK11CTaskSimple12IsSimpleTaskEv");
bool StubIsSimple(const void*) { return true; }
bool StubSetPedPosition(void*, void*)
    asm("_ZN11CTaskSimple14SetPedPositionEP4CPed");
bool StubSetPedPosition(void*, void*) { return false; }
} // extern "C"

int main() {
    // Ctor on poison: finished/anim cleared, pad untouched.
    ResetFakes();
    alignas(8) char buf[sizeof(Task)];
    std::memset(buf, 0xAB, sizeof(buf));
    Task* task = ::new (buf) Task();
    assert(g_baseCtorCalls == 1);
    assert(!task->m_bIsFinished && !task->m_pAnim);
    assert(!task->m_pParent);
    for (int i = 0x11; i < 0x18; ++i)
        assert(Get<uint8>(task, i) == 0xAB);
    assert(task->GetTaskType() == 1007);

    // Clone: fresh task via CTask::operator new(0x20), source
    // finished/anim not copied.
    ResetFakes();
    task->m_bIsFinished = true;
    task->m_pAnim =
        reinterpret_cast<CAnimBlendAssociation*>(NewAnim());
    CTask* clone = task->Clone();
    auto* cloneTask = static_cast<Task*>(clone);
    assert(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x20);
    assert(!cloneTask->m_bIsFinished && !cloneTask->m_pAnim);
    assert(cloneTask->GetTaskType() == 1007);
    delete clone;
    assert(g_taskDeleteCalls == 1);
    assert(g_finishCbCalls == 0); // clone had no anim
    task->m_bIsFinished = false;
    task->m_pAnim = nullptr;

    // FinishAnimBeKickedOnGroundCB: clears anim, sets finished.
    void* anim = NewAnim();
    task->m_pAnim = reinterpret_cast<CAnimBlendAssociation*>(anim);
    Task::FinishAnimBeKickedOnGroundCB(nullptr, task);
    assert(!task->m_pAnim && task->m_bIsFinished);
    task->m_bIsFinished = false;

    // MakeAbortable priority 1..2 with anim: default callback,
    // anim nulled, finished NOT set, delta untouched.
    for (int32 priority : {1, 2}) {
        ResetFakes();
        anim = NewAnim(0x10);
        task->m_pAnim =
            reinterpret_cast<CAnimBlendAssociation*>(anim);
        assert(task->MakeAbortable(Ped(), priority, nullptr));
        assert(!task->m_pAnim && !task->m_bIsFinished);
        assert(g_finishCbCalls == 1 && g_finishAnim == anim);
        assert(g_finishFn ==
               reinterpret_cast<void*>(&StubDefaultCb));
        assert(!g_finishData);
        assert(Get<float>(anim, 0x34) == 123.0f);
        assert(Get<uint16>(anim, 0x46) == 0x10);
    }
    // Priority 1..2 without anim: still true.
    ResetFakes();
    assert(task->MakeAbortable(nullptr, 1, nullptr));
    assert(task->MakeAbortable(nullptr, 2, nullptr));
    assert(g_finishCbCalls == 0 && !task->m_bIsFinished);

    // Other priorities: false, flags bit 2 set, delta -4,
    // anim and callback kept, finished untouched.
    for (int32 priority : {0, 3, -1, INT_MIN, INT_MAX}) {
        ResetFakes();
        anim = NewAnim(0x10);
        task->m_pAnim =
            reinterpret_cast<CAnimBlendAssociation*>(anim);
        assert(!task->MakeAbortable(Ped(), priority, nullptr));
        assert(task->m_pAnim ==
               reinterpret_cast<CAnimBlendAssociation*>(anim));
        assert(!task->m_bIsFinished);
        assert(Get<uint16>(anim, 0x46) == 0x14);
        assert(Get<float>(anim, 0x34) == -4.0f);
        assert(g_finishCbCalls == 0);
    }
    // Other priority without anim: false, nothing else.
    ResetFakes();
    task->m_pAnim = nullptr;
    assert(!task->MakeAbortable(nullptr, 0, nullptr));
    assert(g_finishCbCalls == 0);

    // StartAnim, KickingWhenDown false first: finished, no
    // anim work, asked exactly once.
    ResetFakes();
    g_kickingQueue = {false};
    task->StartAnim(Ped());
    assert(task->m_bIsFinished && !task->m_pAnim);
    assert(g_kickingCalls == 1 && g_blendCalls == 0);
    assert(g_firstAssocCalls == 0 && g_finishCbCalls == 0);
    task->m_bIsFinished = false;

    // StartAnim, no existing 0x800 association: anim 36,
    // group 0, delta 8, time reset, flags bit0 set / bit3
    // cleared, dead transform, finish callback installed.
    ResetFakes();
    g_kickingQueue = {true, true};
    g_firstAssocResult = nullptr;
    g_blendPresetFlags = 0xFFF8;
    g_idIndexResult = 3;
    task->StartAnim(Ped());
    assert(!task->m_bIsFinished && task->m_pAnim);
    assert(g_firstAssocCalls == 1);
    assert(g_firstAssocClump == g_clump.b);
    assert(g_firstAssocMask == 0x800);
    assert(g_blendCalls == 1 && g_blendClump == g_clump.b);
    assert(g_blendGroup == 0 && g_blendId == 36);
    assert(g_blendDelta == 8.0f);
    assert(g_setTimeCalls == 1);
    assert(g_setTimeAnim == task->m_pAnim);
    assert(g_setTimeValue == 0.0f);
    assert(Get<uint16>(task->m_pAnim, 0x46) == 0xFFF1);
    assert(g_hierarchyCalls == 1);
    assert(g_hierarchyClump == g_clump.b);
    assert(g_idIndexCalls == 1);
    assert(g_idIndexHierarchy == g_hierarchy.b);
    assert(g_idIndexId == 7); // *(ped+0x5A8)+0x18
    assert(g_matrixArrayCalls == 1);
    assert(g_matrixArrayHierarchy == g_hierarchy.b);
    assert(g_transformCalls == 1);
    assert(g_transformOut == g_transformIn);
    assert(g_transformCount == 1);
    assert(g_transformMatrix == g_matrices.b + 3 * 64);
    assert(g_transformPoint[0] == 0.0f &&
           g_transformPoint[1] == 0.0f &&
           g_transformPoint[2] == 0.0f);
    assert(g_finishCbCalls == 1);
    assert(g_finishAnim == task->m_pAnim);
    assert(g_finishFn == reinterpret_cast<void*>(
               &Task::FinishAnimBeKickedOnGroundCB));
    assert(g_finishData == task);
    assert(g_log == "KABTKHIMXF");
    task->m_pAnim = nullptr;

    // StartAnim, existing association: anim 39. Second
    // KickingWhenDown false: transform skipped, callback
    // still installed. Clump for hierarchy not read.
    ResetFakes();
    g_kickingQueue = {true, false};
    g_firstAssocResult = NewAnim();
    g_blendPresetFlags = 0x0008;
    task->StartAnim(Ped());
    assert(g_blendId == 39);
    assert(Get<uint16>(task->m_pAnim, 0x46) == 0x0001);
    assert(g_hierarchyCalls == 0 && g_transformCalls == 0);
    assert(g_finishCbCalls == 1 && g_finishData == task);
    assert(g_log == "KABTKF");
    task->m_pAnim = nullptr;

    // Negative bone index: matrix pointer base + index*64.
    ResetFakes();
    g_kickingQueue = {true, true};
    g_idIndexResult = -2;
    Put<void*>(g_ped.b, 0x20, g_clump2.b);
    task->StartAnim(Ped());
    assert(g_blendClump == g_clump2.b);
    assert(g_hierarchyClump == g_clump2.b);
    assert(reinterpret_cast<std::uintptr_t>(g_transformMatrix) ==
           reinterpret_cast<std::uintptr_t>(g_matrices.b) -
               2 * 64);
    task->m_pAnim = nullptr;

    // ProcessPed finished: true, nothing else.
    ResetFakes();
    task->m_bIsFinished = true;
    assert(task->ProcessPed(Ped()));
    assert(g_kickingCalls == 0 && g_blendCalls == 0);
    task->m_bIsFinished = false;

    // ProcessPed with anim: false, no restart.
    ResetFakes();
    task->m_pAnim =
        reinterpret_cast<CAnimBlendAssociation*>(NewAnim());
    assert(!task->ProcessPed(Ped()));
    assert(g_kickingCalls == 0 && g_blendCalls == 0);
    task->m_pAnim = nullptr;

    // ProcessPed without anim: StartAnim, returns false even
    // when StartAnim finishes the task (localisation off).
    ResetFakes();
    g_kickingQueue = {false};
    assert(!task->ProcessPed(Ped()));
    assert(task->m_bIsFinished);
    task->m_bIsFinished = false;
    ResetFakes();
    g_kickingQueue = {true, false};
    assert(!task->ProcessPed(Ped()));
    assert(task->m_pAnim && g_blendCalls == 1);
    task->m_pAnim = nullptr;

    // Dtor with anim: delta -4, default callback, anim NOT
    // nulled, base dtor runs.
    ResetFakes();
    anim = NewAnim();
    task->m_pAnim = reinterpret_cast<CAnimBlendAssociation*>(anim);
    task->~Task();
    assert(Get<float>(anim, 0x34) == -4.0f);
    assert(g_finishCbCalls == 1 && g_finishAnim == anim);
    assert(g_finishFn == reinterpret_cast<void*>(&StubDefaultCb));
    assert(!g_finishData);
    assert(task->m_pAnim ==
           reinterpret_cast<CAnimBlendAssociation*>(anim));
    assert(g_baseDtorCalls == 1);

    // Dtor without anim: no callback.
    ResetFakes();
    alignas(8) char buf2[sizeof(Task)];
    Task* task2 = ::new (buf2) Task();
    task2->~Task();
    assert(g_finishCbCalls == 0 && g_baseDtorCalls == 1);

    std::printf("test_task_simple_be_kicked_on_ground: OK\n");
    return 0;
}
