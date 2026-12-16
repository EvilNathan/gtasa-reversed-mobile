// Host tests for CTaskLeanOnVehicle
// (source/game/Task/TaskLeanOnVehicle.cpp). Fake ped/entity/
// anim are raw buffers; fields reached by the offsets noted
// in the .cpp. Stub strength: already-reversed externals are
// weak (real definitions win when linked); the
// not-yet-reversed CTask/CTaskSimple base is strong (weak
// inert stubs exist in tests/collision_stubs.cpp for parts
// of it). No libc/libm/std::/vtable/typeinfo stubs for this
// class (only the base typeinfo storage its vtable
// references). Reversed != verified: these tests pin the
// behaviour read from the disassembly, not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "game/Task/TaskLeanOnVehicle.h"

namespace {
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

alignas(8) uint8 g_ped[0x200];
alignas(8) uint8 g_entity[0x40];
alignas(8) uint8 g_clump[0x40];
alignas(8) uint8 g_animA[0x60];
alignas(8) uint8 g_animB[0x60];

int g_registerCalls = 0, g_cleanupCalls = 0;
void* g_lastRefEntity = nullptr;
void** g_lastRefSlot = nullptr;
int g_moveStateCalls = 0;
int32 g_lastMoveState = -1;
int g_getAssocCalls = 0;
uint32 g_lastAssocId = 0;
void* g_assocResult = nullptr;
int g_blendCalls = 0;
void* g_blendClump = nullptr;
int32 g_blendGroup = -1, g_blendId = -1;
float g_blendDelta = 0;
void* g_blendResult = nullptr;
int g_deleteCbCalls = 0, g_finishCbCalls = 0;
void* g_deleteCbAnim = nullptr, *g_deleteCbFn = nullptr,
      *g_deleteCbData = reinterpret_cast<void*>(1);
void* g_finishCbAnim = nullptr, *g_finishCbFn = nullptr,
      *g_finishCbData = nullptr;
int g_baseCtorCalls = 0, g_baseDtorCalls = 0;
int g_taskNewCalls = 0, g_taskDeleteCalls = 0;
std::size_t g_lastAllocSize = 0;

void Reset() {
    g_registerCalls = g_cleanupCalls = 0;
    g_lastRefEntity = nullptr;
    g_lastRefSlot = nullptr;
    g_moveStateCalls = 0;
    g_lastMoveState = -1;
    g_getAssocCalls = 0;
    g_lastAssocId = 0;
    g_assocResult = nullptr;
    g_blendCalls = 0;
    g_blendClump = nullptr;
    g_blendGroup = g_blendId = -1;
    g_blendDelta = 0;
    g_blendResult = g_animB;
    g_deleteCbCalls = g_finishCbCalls = 0;
    g_deleteCbAnim = g_deleteCbFn = nullptr;
    g_deleteCbData = reinterpret_cast<void*>(1);
    g_finishCbAnim = g_finishCbFn = g_finishCbData = nullptr;
    std::memset(g_ped, 0, sizeof(g_ped));
    std::memset(g_animA, 0, sizeof(g_animA));
    std::memset(g_animB, 0, sizeof(g_animB));
    Put<void*>(g_ped, 0x20, g_clump);
    Put<void*>(g_ped, 0x180, reinterpret_cast<void*>(0x1234));
}

void SetAnimId(void* anim, int16 id) { Put<int16>(anim, 0x44, id); }
} // namespace

// Base typeinfo storage the vtable references.
char g_simpleTypeInfo[32] asm("_ZTI11CTaskSimple");

// --- weak stubs: already-reversed externals -------------------
extern "C" __attribute__((weak)) void StubRegister(
    void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
extern "C" __attribute__((weak)) void StubRegister(
    void* entity, void** ref) {
    ++g_registerCalls;
    g_lastRefEntity = entity;
    g_lastRefSlot = ref;
}
extern "C" __attribute__((weak)) void StubCleanup(
    void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
extern "C" __attribute__((weak)) void StubCleanup(
    void* entity, void** ref) {
    ++g_cleanupCalls;
    g_lastRefEntity = entity;
    g_lastRefSlot = ref;
}
extern "C" __attribute__((weak)) void StubSetMoveState(
    void*, int32 state) asm("_ZN4CPed12SetMoveStateE10eMoveState");
extern "C" __attribute__((weak)) void StubSetMoveState(
    void*, int32 state) {
    ++g_moveStateCalls;
    g_lastMoveState = state;
}
extern "C" __attribute__((weak)) void* StubGetAssociation(
    void*, uint32 animId)
    asm("_Z30RpAnimBlendClumpGetAssociationP7RpClumpj");
extern "C" __attribute__((weak)) void* StubGetAssociation(
    void*, uint32 animId) {
    ++g_getAssocCalls;
    g_lastAssocId = animId;
    return g_assocResult;
}
extern "C" __attribute__((weak)) void* StubBlendAnimation(
    void* clump, int32 group, int32 animId, float blendDelta)
    asm("_ZN12CAnimManager14BlendAnimationEP7RpClump"
        "12AssocGroupId11AnimationIdf");
extern "C" __attribute__((weak)) void* StubBlendAnimation(
    void* clump, int32 group, int32 animId, float blendDelta) {
    ++g_blendCalls;
    g_blendClump = clump;
    g_blendGroup = group;
    g_blendId = animId;
    g_blendDelta = blendDelta;
    return g_blendResult;
}
extern "C" __attribute__((weak)) void StubSetDeleteCallback(
    void* anim, void* callback, void* data)
    asm("_ZN21CAnimBlendAssociation17SetDeleteCallback"
        "EPFvPS_PvES1_");
extern "C" __attribute__((weak)) void StubSetDeleteCallback(
    void* anim, void* callback, void* data) {
    ++g_deleteCbCalls;
    g_deleteCbAnim = anim;
    g_deleteCbFn = callback;
    g_deleteCbData = data;
}
extern "C" __attribute__((weak)) void StubSetFinishCallback(
    void* anim, void* callback, void* data)
    asm("_ZN21CAnimBlendAssociation17SetFinishCallback"
        "EPFvPS_PvES1_");
extern "C" __attribute__((weak)) void StubSetFinishCallback(
    void* anim, void* callback, void* data) {
    ++g_finishCbCalls;
    g_finishCbAnim = anim;
    g_finishCbFn = callback;
    g_finishCbData = data;
}
extern "C" __attribute__((weak)) void StubDefaultAnimCB(
    void*, void*)
    asm("_ZN20CDefaultAnimCallback13DefaultAnimCB"
        "EP21CAnimBlendAssociationPv");
extern "C" __attribute__((weak)) void StubDefaultAnimCB(void*,
                                                        void*) {}
extern "C" __attribute__((weak)) uint32 g_timeInMilliseconds
    asm("_ZN6CTimer22m_snTimeInMillisecondsE");
__attribute__((weak)) uint32 g_timeInMilliseconds
    asm("_ZN6CTimer22m_snTimeInMillisecondsE") = 0;

// --- strong stubs: not-yet-reversed base ----------------------
extern "C" {
void* StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* StubTaskNew(std::size_t size) {
    ++g_taskNewCalls;
    g_lastAllocSize = size;
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size); // expose uninitialised fields
    return p;
}
void StubTaskDelete(void* p) asm("_ZN5CTaskdlEPv");
void StubTaskDelete(void* p) {
    ++g_taskDeleteCalls;
    std::free(p);
}
void StubSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void StubSimpleCtor(void* self) {
    ++g_baseCtorCalls;
    Put<void*>(self, 0x8, nullptr);
}
void StubSimpleDtor(void*) asm("_ZN11CTaskSimpleD2Ev");
void StubSimpleDtor(void*) { ++g_baseDtorCalls; }
void* StubGetSubTask(const void*)
    asm("_ZNK11CTaskSimple10GetSubTaskEv");
void* StubGetSubTask(const void*) { return nullptr; }
bool StubIsSimple(const void*)
    asm("_ZNK11CTaskSimple12IsSimpleTaskEv");
bool StubIsSimple(const void*) { return true; }
bool StubSetPedPosition(void*, void*)
    asm("_ZN11CTaskSimple14SetPedPositionEP4CPed");
bool StubSetPedPosition(void*, void*) { return true; }
void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
void StubSerialize(void*) asm("_ZN5CTask9SerializeEv");
void StubSerialize(void*) {}
} // extern "C"

int main() {
    auto* ped = reinterpret_cast<CPed*>(g_ped);
    auto* entity = reinterpret_cast<CEntity*>(g_entity);
    auto* animA = reinterpret_cast<CAnimBlendAssociation*>(g_animA);

    // Ctor / type / dtor.
    Reset();
    {
        CTaskLeanOnVehicle task(entity, 5000, true);
        assert(task.m_pEntity == entity);
        assert(task.m_duration == 5000);
        assert(task.m_doInstantly);
        assert(task.m_pAnim == nullptr);
        assert(task.m_prevAnimId == -1);
        assert(task.m_taskTimer.m_iStartTime == 0);
        assert(task.m_taskTimer.m_iDuration == 0);
        assert(task.m_taskTimer.m_bIsActive == 0);
        assert(task.m_taskTimer.m_bIsStopped == 0);
        assert(!task.m_taskFinished && !task.m_taskAborting &&
               !task.m_taskAborted);
        assert(task.GetTaskType() == 1217);
        assert(g_registerCalls == 1);
        assert(g_lastRefEntity == g_entity);
        assert(g_lastRefSlot ==
               reinterpret_cast<void**>(&task.m_pEntity));
        task.m_pAnim = animA;
    } // dtor: cleanup + delete callback, anim not nulled first
    assert(g_cleanupCalls == 1);
    assert(g_deleteCbCalls == 1);
    assert(g_deleteCbAnim == g_animA);
    assert(g_deleteCbFn ==
           reinterpret_cast<void*>(&StubDefaultAnimCB));
    assert(g_deleteCbData == nullptr);
    assert(g_baseDtorCalls == 1);

    // Null entity: no register/cleanup.
    Reset();
    {
        CTaskLeanOnVehicle task(nullptr, -1, false);
        assert(g_registerCalls == 0);
    }
    assert(g_cleanupCalls == 0);
    assert(g_deleteCbCalls == 0);

    // Clone carries only entity/duration/doInstantly.
    Reset();
    {
        CTaskLeanOnVehicle task(entity, 7000, true);
        task.m_pAnim = animA;
        task.m_prevAnimId = 304;
        task.m_taskFinished = true;
        CTask* clone = task.Clone();
        assert(g_lastAllocSize == 0x40);
        auto* c = static_cast<CTaskLeanOnVehicle*>(clone);
        assert(c->m_pEntity == entity);
        assert(c->m_duration == 7000);
        assert(c->m_doInstantly);
        assert(c->m_pAnim == nullptr);
        assert(c->m_prevAnimId == -1);
        assert(!c->m_taskFinished);
        assert(g_registerCalls == 2); // ctor + clone ctor
        const int deletes = g_taskDeleteCalls;
        delete clone;
        assert(g_taskDeleteCalls == deletes + 1);
        task.m_pAnim = nullptr;
    }

    // MakeAbortable: non-2 only flags aborting.
    Reset();
    {
        CTaskLeanOnVehicle task(entity, 5000, false);
        task.m_pAnim = animA;
        assert(!task.MakeAbortable(ped, 1, nullptr));
        assert(task.m_taskAborting);
        assert(!task.m_taskAborted);
        assert(task.m_pAnim == animA);
        assert(g_deleteCbCalls == 0);
        // Priority 2: instant blend-out + aborted + slot clear.
        Put<float>(g_animA, 0x34, 0.25f);
        assert(task.MakeAbortable(ped, 2, nullptr));
        assert(Get<float>(g_animA, 0x34) == -1000.0f);
        assert(g_deleteCbCalls == 1);
        assert(task.m_pAnim == nullptr);
        assert(task.m_taskAborted);
        assert(Get<void*>(g_ped, 0x180) == nullptr);
        // Priority 2 again with no anim still succeeds.
        assert(task.MakeAbortable(ped, 2, nullptr));
        assert(g_deleteCbCalls == 1);
    }

    // FinishAnimCB variants.
    Reset();
    {
        CTaskLeanOnVehicle task(entity, 5000, false);
        task.m_pAnim = animA;
        SetAnimId(g_animA, 304);
        CTaskLeanOnVehicle::FinishAnimCB(animA, &task);
        assert(task.m_prevAnimId == 304);
        assert(!task.m_taskFinished);
        assert(task.m_pAnim == nullptr);

        task.m_pAnim = animA;
        SetAnimId(g_animA, 303);
        Put<float>(g_animA, 0x34, 0.5f);
        CTaskLeanOnVehicle::FinishAnimCB(animA, &task);
        assert(task.m_prevAnimId == 303);
        assert(!task.m_taskFinished); // not aborting
        assert(Get<float>(g_animA, 0x34) == 0.5f);

        task.m_taskAborting = true;
        task.m_pAnim = animA;
        CTaskLeanOnVehicle::FinishAnimCB(animA, &task);
        assert(task.m_taskFinished); // in-anim while aborting
        assert(Get<float>(g_animA, 0x34) == -1000.0f);

        task.m_taskFinished = false;
        task.m_taskAborting = false;
        task.m_pAnim = animA;
        SetAnimId(g_animA, 305);
        Put<float>(g_animA, 0x34, 0.5f);
        CTaskLeanOnVehicle::FinishAnimCB(animA, &task);
        assert(task.m_prevAnimId == 305);
        assert(task.m_taskFinished);
        assert(Get<float>(g_animA, 0x34) == -1000.0f);
        assert(task.m_pAnim == nullptr);
    }

    // ProcessPed: null entity aborts immediately.
    Reset();
    {
        CTaskLeanOnVehicle task(nullptr, 5000, false);
        assert(task.ProcessPed(ped));
        assert(task.m_taskAborted);
        assert(Get<void*>(g_ped, 0x180) == nullptr);
        assert(g_moveStateCalls == 0);
        assert(g_blendCalls == 0);
    }

    // ProcessPed: already aborted.
    Reset();
    {
        CTaskLeanOnVehicle task(entity, 5000, false);
        task.m_taskAborted = true;
        assert(task.ProcessPed(ped));
        assert(Get<void*>(g_ped, 0x180) == nullptr);
        assert(g_moveStateCalls == 0);
    }

    // ProcessPed: fresh, not instant -> in-anim.
    Reset();
    g_timeInMilliseconds = 1000;
    {
        CTaskLeanOnVehicle task(entity, 5000, false);
        assert(!task.ProcessPed(ped));
        assert(Get<void*>(g_ped, 0x180) == g_entity);
        assert(g_moveStateCalls == 1 && g_lastMoveState == 1);
        assert(g_blendCalls == 1);
        assert(g_blendClump == g_clump);
        assert(g_blendGroup == 52 && g_blendId == 303);
        assert(g_blendDelta == 4.0f);
        assert(task.m_pAnim ==
               reinterpret_cast<CAnimBlendAssociation*>(g_animB));
        assert(g_finishCbCalls == 1);
        assert(g_finishCbAnim == g_animB);
        assert(g_finishCbFn ==
               reinterpret_cast<void*>(
                   &CTaskLeanOnVehicle::FinishAnimCB));
        assert(g_finishCbData == &task);
        assert(task.m_taskTimer.m_bIsActive == 0);
        task.m_pAnim = nullptr;
    }

    // ProcessPed: fresh instant -> loop + timer armed.
    Reset();
    g_timeInMilliseconds = 1000;
    {
        CTaskLeanOnVehicle task(entity, 5000, true);
        assert(!task.ProcessPed(ped));
        assert(g_blendId == 304 && g_blendDelta == 1000.0f);
        assert(task.m_taskTimer.m_bIsActive == 1);
        assert(task.m_taskTimer.m_iStartTime == 1000);
        assert(task.m_taskTimer.m_iDuration == 5000);
        task.m_pAnim = nullptr;
    }

    // ProcessPed: instant, negative duration -> no timer.
    Reset();
    {
        CTaskLeanOnVehicle task(entity, -1, true);
        assert(!task.ProcessPed(ped));
        assert(g_blendId == 304);
        assert(task.m_taskTimer.m_bIsActive == 0);
        task.m_pAnim = nullptr;
    }

    // ProcessPed: after in-anim (prev 303) -> loop + timer.
    Reset();
    g_timeInMilliseconds = 2000;
    {
        CTaskLeanOnVehicle task(entity, 3000, false);
        task.m_prevAnimId = 303;
        assert(!task.ProcessPed(ped));
        assert(g_blendId == 304);
        assert(task.m_taskTimer.m_iStartTime == 2000);
        assert(task.m_taskTimer.m_iDuration == 3000);
        task.m_pAnim = nullptr;
    }

    // ProcessPed: prev 304 with no anim -> stuck false (quirk).
    Reset();
    {
        CTaskLeanOnVehicle task(entity, 3000, false);
        task.m_prevAnimId = 304;
        assert(!task.ProcessPed(ped));
        assert(g_blendCalls == 0);
    }

    // ProcessPed: anim running, timer inactive -> false.
    Reset();
    {
        CTaskLeanOnVehicle task(entity, 3000, false);
        task.m_pAnim = animA;
        SetAnimId(g_animA, 304);
        assert(!task.ProcessPed(ped));
        assert(g_blendCalls == 0);
        task.m_pAnim = nullptr;
    }

    // ProcessPed: timer running, not expired -> false;
    // expired -> delete callback + out-anim.
    Reset();
    g_timeInMilliseconds = 1000;
    {
        CTaskLeanOnVehicle task(entity, 5000, true);
        task.m_pAnim = animA;
        SetAnimId(g_animA, 304);
        task.m_taskTimer.m_bIsActive = 1;
        task.m_taskTimer.m_iStartTime = 0;
        task.m_taskTimer.m_iDuration = 5000;
        assert(!task.ProcessPed(ped));
        assert(g_blendCalls == 0);
        g_timeInMilliseconds = 5000; // start+duration == now
        assert(!task.ProcessPed(ped));
        assert(g_deleteCbCalls == 1);
        assert(g_deleteCbAnim == g_animA);
        assert(g_blendId == 305 && g_blendDelta == 1000.0f);
        assert(task.m_pAnim ==
               reinterpret_cast<CAnimBlendAssociation*>(g_animB));
        task.m_pAnim = nullptr;
    }

    // ProcessPed: expired but already on out-anim -> false.
    Reset();
    g_timeInMilliseconds = 9000;
    {
        CTaskLeanOnVehicle task(entity, 5000, true);
        task.m_pAnim = animA;
        SetAnimId(g_animA, 305);
        task.m_taskTimer.m_bIsActive = 1;
        task.m_taskTimer.m_iStartTime = 0;
        task.m_taskTimer.m_iDuration = 5000;
        assert(!task.ProcessPed(ped));
        assert(g_blendCalls == 0);
        assert(g_deleteCbCalls == 0);
        task.m_pAnim = nullptr;
    }

    // ProcessPed: stopped timer resumes from now.
    Reset();
    g_timeInMilliseconds = 7000;
    {
        CTaskLeanOnVehicle task(entity, 5000, true);
        task.m_pAnim = animA;
        SetAnimId(g_animA, 304);
        task.m_taskTimer.m_bIsActive = 1;
        task.m_taskTimer.m_bIsStopped = 1;
        task.m_taskTimer.m_iStartTime = 0;
        task.m_taskTimer.m_iDuration = 5000;
        assert(!task.ProcessPed(ped));
        assert(task.m_taskTimer.m_bIsStopped == 0);
        assert(task.m_taskTimer.m_iStartTime == 7000);
        assert(g_blendCalls == 0);
        task.m_pAnim = nullptr;
    }

    // ProcessPed: finished + out-anim present -> true.
    Reset();
    {
        CTaskLeanOnVehicle task(entity, 5000, false);
        task.m_taskFinished = true;
        g_assocResult = g_animA;
        assert(task.ProcessPed(ped));
        assert(g_getAssocCalls == 1 && g_lastAssocId == 305);
        assert(Get<void*>(g_ped, 0x180) == nullptr);
        assert(g_blendCalls == 0);
    }

    // ProcessPed: finished but out-anim gone -> falls through.
    Reset();
    {
        CTaskLeanOnVehicle task(entity, 5000, false);
        task.m_taskFinished = true;
        g_assocResult = nullptr;
        assert(!task.ProcessPed(ped));
        assert(g_blendId == 303);
        task.m_pAnim = nullptr;
    }

    // ProcessPed: aborting on loop -> out-anim now.
    Reset();
    {
        CTaskLeanOnVehicle task(entity, 5000, false);
        task.m_taskAborting = true;
        task.m_pAnim = animA;
        SetAnimId(g_animA, 304);
        assert(!task.ProcessPed(ped));
        assert(g_deleteCbCalls == 1);
        assert(g_blendId == 305 && g_blendDelta == 1000.0f);
        task.m_pAnim = nullptr;
    }

    // ProcessPed: aborting on in-anim -> blendDelta -0.5.
    Reset();
    {
        CTaskLeanOnVehicle task(entity, 5000, false);
        task.m_taskAborting = true;
        task.m_pAnim = animA;
        SetAnimId(g_animA, 303);
        Put<float>(g_animA, 0x34, 0.5f);
        assert(!task.ProcessPed(ped));
        assert(Get<float>(g_animA, 0x34) == -0.5f);
        assert(g_blendCalls == 0); // timer inactive
        task.m_pAnim = nullptr;
    }

    // ProcessPed: aborting on out-anim -> speed 3.0.
    Reset();
    {
        CTaskLeanOnVehicle task(entity, 5000, false);
        task.m_taskAborting = true;
        task.m_pAnim = animA;
        SetAnimId(g_animA, 305);
        assert(!task.ProcessPed(ped));
        assert(Get<float>(g_animA, 0x3C) == 3.0f);
        assert(g_blendCalls == 0);
        task.m_pAnim = nullptr;
    }

    std::printf("test_task_lean_on_vehicle: OK\n");
    return 0;
}
