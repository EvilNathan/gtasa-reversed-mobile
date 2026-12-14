// Host tests for CTaskComplexTrackEntity
// (source/game/Task/TaskComplexTrackEntity.cpp). Recording
// fakes for every external; stubs for already-reversed symbols
// are weak (attribute in front), the rest are strong and live
// only here. No libc/libm/std:: stubs; the GoToPointFine
// vtable is a weak extern in the .cpp and stays null here, so
// that vtable pointer reads as 0x10. The base-class typeinfo
// is provided like the other task tests. Reversed !=
// verified: these tests pin the behaviour read from the
// disassembly, not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "game/Task/TaskComplexTrackEntity.h"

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
bool Near(float a, float b) { return std::fabs(a - b) < 1e-4f; }
bool VecNear(const CVector& v, float x, float y, float z) {
    return Near(v.x, x) && Near(v.y, y) && Near(v.z, z);
}

Raw g_ped, g_pedMatrix, g_entity, g_entityMatrix, g_sub;
void* g_subVtable[16];
int g_subType = 203;
bool g_subAbortable = true;
int g_subAbortCalls = 0;
int32 g_subAbortPriority = -1;
const void* g_subAbortEvent = nullptr;
int32 FakeSubType(const void*) { return g_subType; }
bool FakeSubAbortable(void*, void*, int32 priority,
                      const void* event) {
    ++g_subAbortCalls;
    g_subAbortPriority = priority;
    g_subAbortEvent = event;
    return g_subAbortable;
}

std::vector<std::size_t> g_allocSizes;
int g_registerCalls = 0, g_cleanupCalls = 0;
void* g_registerEntity = nullptr;
int g_goToCalls = 0, g_standStillCalls = 0, g_followCalls = 0;
int32 g_goToMoveState = -1;
CVector g_goToTarget;
float g_goToRadius = 0;
int32 g_standStillArgs[3] = {};
float g_standStillRadius = 0;
int32 g_followMoveState = -1, g_followTime = 0;
CVector g_followTarget;
float g_followFloats[3] = {};
bool g_followBools[2] = {};
int g_allocateMatrixCalls = 0, g_updateMatrixCalls = 0;

void SetupPos(Raw& raw, Raw& matrix, CVector pos) {
    Put<void*>(raw.b, 0x18, matrix.b);
    Put<CVector>(matrix.b, 0x30, pos);
}
CEntity* Entity() {
    return reinterpret_cast<CEntity*>(g_entity.b);
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }

using Task = CTaskComplexTrackEntity;
Task* MakeTask(uint8 moveState = 1, uint8 trackHeading = 0) {
    return new Task(Entity(), CVector(1, 2, 3), moveState, 5000,
                    2.0f, 10.0f, trackHeading);
}
void SetSubTask(Task* task) {
    std::memset(g_sub.b, 0, sizeof(g_sub.b));
    Put<void*>(g_sub.b, 0, g_subVtable);
    task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
}
void ResetFakes() {
    g_allocSizes.clear();
    g_registerCalls = g_cleanupCalls = 0;
    g_registerEntity = nullptr;
    g_goToCalls = g_standStillCalls = g_followCalls = 0;
    g_subAbortCalls = 0;
    g_subAbortable = true;
    g_allocateMatrixCalls = g_updateMatrixCalls = 0;
    std::memset(g_entity.b, 0, sizeof(g_entity.b));
    std::memset(g_entityMatrix.b, 0, sizeof(g_entityMatrix.b));
    std::memset(g_ped.b, 0, sizeof(g_ped.b));
    std::memset(g_pedMatrix.b, 0, sizeof(g_pedMatrix.b));
    SetupPos(g_entity, g_entityMatrix, CVector(10, 20, 5));
    SetupPos(g_ped, g_pedMatrix, CVector(0, 0, 0));
}


// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void StubRegister(void* entity, void**)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
__attribute__((weak)) void StubRegister(void* entity, void**) {
    ++g_registerCalls;
    g_registerEntity = entity;
}
__attribute__((weak)) void StubCleanup(void*, void**)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
__attribute__((weak)) void StubCleanup(void*, void**) {
    ++g_cleanupCalls;
}
__attribute__((weak)) void StubFollowCtor(
    void*, int32 moveState, const CVector& target, float radius,
    float slowDown, float threshold, bool keepAway, int32 time,
    bool useBlending)
    asm("_ZN27CTaskComplexFollowNodeRouteC1EiRK7CVectorfffbib");
__attribute__((weak)) void StubFollowCtor(
    void*, int32 moveState, const CVector& target, float radius,
    float slowDown, float threshold, bool keepAway, int32 time,
    bool useBlending) {
    ++g_followCalls;
    g_followMoveState = moveState;
    g_followTarget = target;
    g_followFloats[0] = radius;
    g_followFloats[1] = slowDown;
    g_followFloats[2] = threshold;
    g_followBools[0] = keepAway;
    g_followBools[1] = useBlending;
    g_followTime = time;
}
__attribute__((weak)) void StubAllocateMatrix(void* entity)
    asm("_ZN10CPlaceable14AllocateMatrixEv");
__attribute__((weak)) void StubAllocateMatrix(void* entity) {
    ++g_allocateMatrixCalls;
    Put<void*>(entity, 0x18, g_entityMatrix.b);
}
__attribute__((weak)) void StubUpdateMatrix(const void*, void*)
    asm("_ZNK16CSimpleTransform12UpdateMatrixEP7CMatrix");
__attribute__((weak)) void StubUpdateMatrix(const void*, void*) {
    ++g_updateMatrixCalls;
}
} // extern "C"

// --- strong stubs (not yet reversed) ----------------------------
extern "C" {
void* StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* StubTaskNew(std::size_t size) {
    g_allocSizes.push_back(size);
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size); // poison: untouched bytes stay visible
    return p;
}
void StubTaskDelete(void* p) asm("_ZN5CTaskdlEPv");
void StubTaskDelete(void* p) { std::free(p); }
void StubTaskComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void StubTaskComplexCtor(void* self) {
    Put<void*>(self, 0, nullptr);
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
void StubStopTimer(void*, const void*) asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
void StubSerialize(void*) asm("_ZN5CTask9SerializeEv");
void StubSerialize(void*) {}
void StubGoToCtor(void*, int32 moveState, const CVector& target,
                  float radius)
    asm("_ZN15CTaskSimpleGoToC2EiRK7CVectorf");
void StubGoToCtor(void*, int32 moveState, const CVector& target,
                  float radius) {
    ++g_goToCalls;
    g_goToMoveState = moveState;
    g_goToTarget = target;
    g_goToRadius = radius;
}
void StubStandStillCtor(void*, int32 time, bool a, bool b,
                        float radius)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
void StubStandStillCtor(void*, int32 time, bool a, bool b,
                        float radius) {
    ++g_standStillCalls;
    g_standStillArgs[0] = time;
    g_standStillArgs[1] = a;
    g_standStillArgs[2] = b;
    g_standStillRadius = radius;
}
} // extern "C"

} // namespace

char taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");
// Data externals (weak where the owning class is reversed).
__attribute__((weak)) int32 timerMs
    asm("_ZN6CTimer22m_snTimeInMillisecondsE") = 1000;
__attribute__((weak)) float timerStep
    asm("_ZN6CTimer12ms_fTimeStepE") = 2.0f;
__attribute__((weak)) float followThreshold
    asm("_ZN27CTaskComplexFollowNodeRoute"
        "35ms_fFollowNodeThresholdHeightChangeE") = 2.0f;
float goToTargetRadius
    asm("_ZN15CTaskSimpleGoTo16ms_fTargetRadiusE") = 0.5f;

int main() {
    for (auto& slot : g_subVtable) slot = nullptr;
    g_subVtable[5] = reinterpret_cast<void*>(&FakeSubType);
    g_subVtable[7] = reinterpret_cast<void*>(&FakeSubAbortable);

    // Ctor / dtor / Clone / type / accessors.
    ResetFakes();
    {
        Task* task = MakeTask();
        assert(task->GetTaskType() == 925);
        assert(task->m_pEntity == Entity());
        assert(VecNear(task->m_vOffsetPos, 1, 2, 3));
        assert(task->m_nMoveState == 1 && task->m_iTime == 5000);
        assert(Near(task->m_fMinDist, 2) &&
               Near(task->m_fMaxDist, 10));
        assert(task->m_bTrackHeading == 0);
        assert(task->m_timer.m_iStartTime == 0 &&
               task->m_timer.m_iDuration == 0 &&
               task->m_timer.m_bIsActive == 0 &&
               task->m_timer.m_bIsStopped == 0);
        assert(Near(task->m_fMoveRatio, -1));
        // Untouched by the ctor (poisoned allocation).
        assert(Get<uint8>(task, 0x50) == 0xAB); // target ratio
        assert(Get<uint8>(task, 0x54) == 0xAB); // target pos
        assert(Get<uint8>(task, 0x60) == 0xAB); // dist sq
        assert(g_registerCalls == 1 &&
               g_registerEntity == g_entity.b);
        task->SetOffsetPos(CVector(4, 5, 6));
        assert(VecNear(task->m_vOffsetPos, 4, 5, 6));
        task->m_fDistToTargetSq = 42.0f;
        assert(Near(task->GetDistToTargetSq(), 42));
        // Clone with inactive timer copies m_iTime and ratio.
        task->m_fMoveRatio = 1.5f;
        Task* clone = static_cast<Task*>(task->Clone());
        assert(clone->m_iTime == 5000);
        assert(Near(clone->m_fMoveRatio, 1.5f));
        assert(clone->m_timer.m_bIsActive == 0);
        delete clone;
        // Clone with active timer passes the remaining time.
        task->m_timer.m_bIsActive = 1;
        task->m_timer.m_iStartTime = 500;
        task->m_timer.m_iDuration = 2000; // ends 2500, now 1000
        clone = static_cast<Task*>(task->Clone());
        assert(clone->m_iTime == 1500);
        delete clone;
        delete task;
        assert(g_cleanupCalls == 3);
    }
    // Null entity: register still called, cleanup skipped.
    ResetFakes();
    {
        Task* task = new Task(nullptr, CVector(0, 0, 0), 0, 0,
                              1, 2, 0);
        assert(g_registerCalls == 1 && !g_registerEntity);
        assert(!task->CreateNextSubTask(Ped()));
        delete task;
        assert(g_cleanupCalls == 0);
    }

    // CreateFirstSubTask ratio seeding + stand still.
    for (auto [state, ratio] :
         {std::pair{1, 0.0f}, {4, 1.0f}, {6, 2.0f}, {9, 3.0f}}) {
        ResetFakes();
        Task* task = MakeTask();
        Put<int32>(g_ped.b, 0x550, state);
        CTask* sub = task->CreateFirstSubTask(Ped());
        assert(Near(task->m_fMoveRatio, ratio));
        assert(sub && g_standStillCalls == 1);
        assert(g_allocSizes.back() == 0x28);
        assert(g_standStillArgs[0] == 50 &&
               g_standStillArgs[1] == 0 &&
               g_standStillArgs[2] == 0 &&
               Near(g_standStillRadius, 8));
        std::free(sub);
        delete task;
    }
    ResetFakes();
    {
        Task* task = MakeTask();
        task->m_fMoveRatio = 0.25f; // already seeded: untouched
        Put<int32>(g_ped.b, 0x550, 6);
        std::free(task->CreateFirstSubTask(Ped()));
        assert(Near(task->m_fMoveRatio, 0.25f));
        delete task;
    }

    // CreateNextSubTask from stand still: fine vs follow route.
    ResetFakes();
    {
        Task* task = MakeTask();
        SetSubTask(task);
        g_subType = 203;
        task->m_vTargetPos = CVector(7, 8, 9);
        task->m_fMoveRatio = 1.25f;
        task->m_fDistToTargetSq = 3.9f; // < minDist^2 = 4
        CTask* sub = task->CreateNextSubTask(Ped());
        assert(g_allocSizes.back() == 0x30 && g_goToCalls == 1);
        assert(g_goToMoveState == 4 &&
               VecNear(g_goToTarget, 7, 8, 9) &&
               Near(g_goToRadius, 0.25f));
        assert(Near(Get<float>(sub, 0x28), 1.25f));
        assert(Get<void*>(sub, 0) ==
               reinterpret_cast<void*>(std::size_t(0x10)));
        std::free(sub);
        task->m_fDistToTargetSq = 4.0f; // not < 4: follow route
        sub = task->CreateNextSubTask(Ped());
        assert(g_allocSizes.back() == 0x78 && g_followCalls == 1);
        assert(g_followMoveState == 6 &&
               VecNear(g_followTarget, 10, 20, 5));
        assert(Near(g_followFloats[0], 0.5f) &&
               Near(g_followFloats[1], 0.2f) &&
               Near(g_followFloats[2], 2.0f));
        assert(!g_followBools[0] && g_followBools[1] &&
               g_followTime == -1);
        std::free(sub);
        g_subType = 926; // finished fine -> stand still again
        sub = task->CreateNextSubTask(Ped());
        assert(g_standStillCalls == 1);
        std::free(sub);
        delete task;
    }

    // MakeAbortable forwards to the subtask.
    ResetFakes();
    {
        Task* task = MakeTask();
        SetSubTask(task);
        assert(task->MakeAbortable(Ped(), 3, nullptr));
        assert(g_subAbortCalls == 1 && g_subAbortPriority == 3);
        delete task;
    }

    // CalcTargetPos: plain offset (z ignored), 2D distance.
    ResetFakes();
    {
        Task* task = MakeTask();
        task->CalcTargetPos(Ped());
        assert(VecNear(task->m_vTargetPos, 11, 22, 5));
        assert(Near(task->m_fDistToTargetSq, 121 + 484));
        delete task;
    }
    // Heading rotation by right/forward, offset z ignored.
    ResetFakes();
    {
        Put<CVector>(g_entityMatrix.b, 0x00, CVector(0, 1, 0));
        Put<CVector>(g_entityMatrix.b, 0x10, CVector(-1, 0, 0.5f));
        Task* task = MakeTask(1, 1);
        task->CalcTargetPos(Ped());
        // pos + right*1 + forward*2 = (10-2, 20+1, 5+1)
        assert(VecNear(task->m_vTargetPos, 8, 21, 6));
        delete task;
    }
    // No matrix + heading: allocate + update, then use it.
    ResetFakes();
    {
        Put<void*>(g_entity.b, 0x18, nullptr);
        Put<CVector>(g_entity.b, 0x8, CVector(10, 20, 5));
        Put<CVector>(g_entityMatrix.b, 0x00, CVector(1, 0, 0));
        Put<CVector>(g_entityMatrix.b, 0x10, CVector(0, 1, 0));
        Put<CVector>(g_entityMatrix.b, 0x30, CVector(10, 20, 5));
        Task* task = MakeTask(1, 1);
        task->CalcTargetPos(Ped());
        assert(g_allocateMatrixCalls == 1 &&
               g_updateMatrixCalls == 1);
        assert(VecNear(task->m_vTargetPos, 11, 22, 5));
        delete task;
    }
    // Vehicle-type entity leads by timeStep * velocity.
    ResetFakes();
    {
        Put<uint8>(g_entity.b, 0x5A, 2);
        Put<CVector>(g_entity.b, 0x68, CVector(1, -1, 0.5f));
        Task* task = MakeTask();
        task->CalcTargetPos(Ped());
        assert(VecNear(task->m_vTargetPos, 13, 20, 6));
        delete task;
    }

    // CalcMoveRatio curve, cap, smoothing.
    ResetFakes();
    {
        Task* task = MakeTask(0); // moveState 0 caps at 2
        task->m_fMoveRatio = 0;
        task->m_fDistToTargetSq = 0.03f;
        task->CalcMoveRatio(Ped());
        assert(Near(task->m_fTargetMoveRatio, 0) &&
               Near(task->m_fMoveRatio, 0));
        task->m_fDistToTargetSq = 0.64f; // sqrt .8 -> ratio .375
        task->CalcMoveRatio(Ped());
        assert(Near(task->m_fTargetMoveRatio,
                    std::sqrt(0.375f) * 3));
        assert(Near(task->m_fMoveRatio, 0.2f)); // rises by 0.2
        task->m_fDistToTargetSq = 100.0f;       // ratio 1, cap 2
        task->CalcMoveRatio(Ped());
        assert(Near(task->m_fTargetMoveRatio, 2.0f));
        assert(Near(task->m_fMoveRatio, 0.4f));
        task->m_nMoveState = 1; // no cap: target 3
        task->CalcMoveRatio(Ped());
        assert(Near(task->m_fTargetMoveRatio, 3.0f));
        task->m_fDistToTargetSq = 4.0f; // ratio .625
        task->m_fMoveRatio = 2.5f;
        task->CalcMoveRatio(Ped());
        // Falls instantly to sqrt(.625)*3.
        assert(Near(task->m_fMoveRatio, std::sqrt(0.625f) * 3));
        delete task;
    }

    // ControlSubTask: no entity / expired timer abort path.
    ResetFakes();
    {
        Task* task = MakeTask();
        SetSubTask(task);
        task->m_pEntity = nullptr;
        assert(!task->ControlSubTask(Ped()));
        assert(g_subAbortPriority == 1 && !g_subAbortEvent);
        g_subAbortable = false;
        assert(task->ControlSubTask(Ped()) == task->m_pSubTask);
        task->m_pEntity = Entity();
        task->m_timer.m_bIsActive = 1;
        task->m_timer.m_iStartTime = 0;
        task->m_timer.m_iDuration = 1000; // ends at now: expired
        g_subAbortable = true;
        assert(!task->ControlSubTask(Ped()));
        delete task;
    }
    // Stopped timer restarts at now and control proceeds.
    ResetFakes();
    {
        Task* task = MakeTask();
        SetSubTask(task);
        g_subType = 203;
        task->m_timer.m_bIsActive = 1;
        task->m_timer.m_bIsStopped = 1;
        task->m_timer.m_iStartTime = 0;
        task->m_timer.m_iDuration = 500;
        assert(task->ControlSubTask(Ped()) == task->m_pSubTask);
        assert(task->m_timer.m_bIsStopped == 0 &&
               task->m_timer.m_iStartTime == 1000);
        assert(VecNear(task->m_vTargetPos, 11, 22, 5));
        delete task;
    }
    // Follow-route subtask (906) distance gates. Ped at origin,
    // target (11,22): distSq 605. Use min/max around it.
    ResetFakes();
    {
        Task* task = MakeTask();
        SetSubTask(task);
        g_subType = 906;
        task->m_fMaxDist = 20.0f; // 605 > 400: finish
        assert(!task->ControlSubTask(Ped()));
        task->m_fMaxDist = 30.0f;
        task->m_fMinDist = 20.0f; // 605 >= 400: keep
        assert(task->ControlSubTask(Ped()) == task->m_pSubTask);
        task->m_fMinDist = 30.0f; // 605 < 900: abort -> next
        g_subAbortable = false;
        assert(task->ControlSubTask(Ped()) == task->m_pSubTask);
        g_subAbortable = true;
        CTask* sub = task->ControlSubTask(Ped());
        assert(g_standStillCalls == 1); // 906 is not 203
        std::free(sub);
        delete task;
    }
    // Fine subtask (926): ratio + field refresh, flags masked.
    ResetFakes();
    {
        Task* task = MakeTask();
        SetSubTask(task);
        g_subType = 926;
        task->m_fMinDist = 30.0f; // inside: no abort attempt
        task->m_fMoveRatio = 0;
        Put<CVector>(g_sub.b, 0x14, CVector(0, 0, 0));
        Put<float>(g_sub.b, 0x20, 0.25f);
        Put<uint8>(g_sub.b, 0x24, 0xFF);
        assert(task->ControlSubTask(Ped()) == task->m_pSubTask);
        assert(g_subAbortCalls == 0);
        assert(VecNear(Get<CVector>(g_sub.b, 0x14), 11, 22, 5));
        assert(Near(Get<float>(g_sub.b, 0x20), 0.5f));
        assert(Get<uint8>(g_sub.b, 0x24) == 0xF0);
        // distSq 605 > 25: target ratio 3 (moveState 1),
        // smoothed 0 -> 0.2, written to the subtask.
        assert(Near(task->m_fTargetMoveRatio, 3.0f));
        assert(Near(Get<float>(g_sub.b, 0x28), 0.2f));
        // Unchanged target/radius: only the ratio is written.
        Put<uint8>(g_sub.b, 0x24, 0xFF);
        assert(task->ControlSubTask(Ped()) == task->m_pSubTask);
        assert(Get<uint8>(g_sub.b, 0x24) == 0xFF);
        assert(Near(Get<float>(g_sub.b, 0x28), 0.4f));
        // Outside minDist and abortable: next subtask.
        task->m_fMinDist = 2.0f;
        CTask* sub = task->ControlSubTask(Ped());
        assert(g_standStillCalls == 1);
        std::free(sub);
        delete task;
    }

    std::printf("test_task_complex_track_entity OK\n");
    return 0;
}
