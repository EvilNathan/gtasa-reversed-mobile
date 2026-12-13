// Host tests for CTaskComplexAvoidOtherPedWhileWandering
// (source/game/Task/TaskComplexAvoidOtherPedWhileWandering.cpp).
// Recording fakes for every external; stubs for already-reversed
// symbols are weak (attribute in front), the rest are strong and
// live only here. No libc/libm/std:: stubs (rand/malloc are the
// real ones); subtask vtables are weak externs in the .cpp and
// stay null here, so those vtable pointers read as 0x10. The
// base-class typeinfo is provided like the other task tests.
// Reversed != verified: these tests pin the behaviour read from
// the disassembly, not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>
#include <vector>

#include "game/Task/TaskComplexAvoidOtherPedWhileWandering.h"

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

Raw g_ped, g_matrix, g_intel, g_other, g_otherMatrix, g_otherIntel;
Raw g_sub, g_parent, g_pad, g_gang, g_leader, g_leaderMatrix;
void* g_subVtable[16];
void* g_parentVtable[16];
int g_subType = 900;
bool g_subAbort = true;
int g_subAbortCalls = 0, g_subAbortPriority = -1;
int g_parentType = 100;
int g_parentTypeCalls = 0;
int32 FakeSubType(const void*) { return g_subType; }
bool FakeSubAbort(const void*, void*, int32 priority, const void*) {
    ++g_subAbortCalls;
    g_subAbortPriority = priority;
    return g_subAbort;
}
int32 FakeParentType(const void*) {
    ++g_parentTypeCalls;
    return g_parentType;
}

std::vector<std::size_t> g_allocSizes;
int g_taskSimpleCtorCalls = 0, g_standStillCalls = 0;
int32 g_standStillTime = -1;
float g_standStillRadius = 0;
int g_registerCalls = 0, g_cleanupCalls = 0;
void* g_registerEntity = nullptr;
void** g_registerRef = nullptr;
bool g_routeResult = true;
int g_routeCalls = 0;
CVector g_routeStart, g_routeTarget, g_routeNew, g_routeDetour;
float g_routeSphereRadius = 0;
CVector g_routeSphereCentre;
bool g_sameGroup = false;
int g_sameGroupCalls = 0;
bool g_isLooking = false;
int g_abortLookCalls = 0;
int32 g_abortLookTime = -1;
void* g_lookAtEntity = nullptr;
int g_lookAtCalls = 0;
const char* g_lookAtName = nullptr;
CVector g_lookAtVec;
int32 g_lookAtArgs[4] = {};
float g_lookAtBlend = 0;
bool g_onScreen = true;
void* g_playerPed = nullptr;
void* g_secondaryTask = nullptr;
void* g_simplestTask = nullptr;
bool g_isGoTo = false;
void* g_findTaskResult = nullptr;
int32 g_findTaskType = -1;
CVector g_gangOffset;
void* g_getPedResult = nullptr;
int32 g_getPedRef = 7;
int g_fenceCalls = 0, g_serializeErrors = 0;
std::vector<char> g_save, g_load;
std::size_t g_loadPos = 0;

void SetupPed(Raw& ped, Raw& matrix, Raw& intel, CVector pos,
              CVector forward) {
    Put<void*>(ped.b, 0x18, matrix.b);
    Put<void*>(ped.b, 0x538, intel.b);
    Put<CVector>(matrix.b, 0x30, pos);
    Put<CVector>(matrix.b, 0x10, forward);
}
void ResetFakes() {
    g_subType = 900;
    g_subAbort = true;
    g_subAbortCalls = 0;
    g_parentType = 100;
    g_parentTypeCalls = 0;
    g_allocSizes.clear();
    g_taskSimpleCtorCalls = g_standStillCalls = 0;
    g_registerCalls = g_cleanupCalls = 0;
    g_routeResult = true;
    g_routeCalls = 0;
    g_routeNew = CVector(11, 12, 13);
    g_routeDetour = CVector(4, 5, 6);
    g_sameGroup = false;
    g_sameGroupCalls = 0;
    g_isLooking = false;
    g_abortLookCalls = 0;
    g_lookAtEntity = nullptr;
    g_lookAtCalls = 0;
    g_onScreen = true;
    g_playerPed = nullptr;
    g_secondaryTask = nullptr;
    g_simplestTask = nullptr;
    g_isGoTo = false;
    g_findTaskResult = nullptr;
    g_gangOffset = CVector(1, 2, 3);
    g_getPedResult = nullptr;
    g_getPedRef = 7;
    g_fenceCalls = g_serializeErrors = 0;
    g_save.clear();
    g_load.clear();
    g_loadPos = 0;
    for (Raw* r : {&g_ped, &g_matrix, &g_intel, &g_other,
                   &g_otherMatrix, &g_otherIntel, &g_sub, &g_parent,
                   &g_pad, &g_gang, &g_leader, &g_leaderMatrix})
        std::memset(r->b, 0, sizeof(r->b));
    for (void*& slot : g_subVtable)
        slot = nullptr;
    for (void*& slot : g_parentVtable)
        slot = nullptr;
    g_subVtable[5] = reinterpret_cast<void*>(&FakeSubType);
    g_subVtable[7] = reinterpret_cast<void*>(&FakeSubAbort);
    Put<void*>(g_sub.b, 0, g_subVtable);
    Put<CVector>(g_sub.b, 0x14, CVector(0, 0, 0));
    Put<float>(g_sub.b, 0x20, 0.5f);
    g_parentVtable[5] = reinterpret_cast<void*>(&FakeParentType);
    Put<void*>(g_parent.b, 0, g_parentVtable);
    SetupPed(g_ped, g_matrix, g_intel, CVector(0, 0, 0),
             CVector(0, 1, 0));
    SetupPed(g_other, g_otherMatrix, g_otherIntel, CVector(1, 0, 0),
             CVector(0, 1, 0));
    SetupPed(g_leader, g_leaderMatrix, g_intel, CVector(20, 0, 0),
             CVector(0, 1, 0));
    Put<void*>(g_gang.b, 0x20, g_leader.b);
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CPed* Other() { return reinterpret_cast<CPed*>(g_other.b); }
uint64 PedFlags() { return Get<uint64>(g_ped.b, 0x58C); }
using Task = CTaskComplexAvoidOtherPedWhileWandering;
Task* MakeTask(CPed* other = Other(),
               CVector target = CVector(10, 0, 0)) {
    return new Task(other, target, 4);
}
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
char ikChainMan[64] asm("g_ikChainMan");
float pedIkDiffDot asm("_ZL14g_PedIkDiffDot") = 0.5f;
extern const float pedAvoidDistance
    asm("_ZN29CPedPotentialCollisionScanner20ms_fPedAvoidDistanceE") =
        2.0f; // fMinAvoidDistAndABit = 5
uint8 useDataFence asm("UseDataFence") = 0;
uint32 timeInMilliseconds asm("_ZN6CTimer22m_snTimeInMillisecondsE") =
    10000;
int32 stuckCounter
    asm("_ZN16CPedIntelligence27ms_iStaticCounterStuckCountE") = 30;
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void StubNormalise(void* self)
    asm("_ZN7CVector9NormaliseEv");
__attribute__((weak)) void StubNormalise(void* self) {
    CVector& v = *static_cast<CVector*>(self);
    const float magSq = v.y * v.y + v.x * v.x + v.z * v.z;
    if (magSq <= 0.0f) {
        v.x = 1.0f;
        return;
    }
    const float inv = 1.0f / std::sqrt(magSq);
    v.x *= inv;
    v.y *= inv;
    v.z *= inv;
}
__attribute__((weak)) void StubSphereSet(void* self, float radius,
                                         const CVector& centre,
                                         uint8 a, uint8 b, uint8 c)
    asm("_ZN10CColSphere3SetEfRK7CVectorhhh");
__attribute__((weak)) void StubSphereSet(void* self, float radius,
                                         const CVector& centre,
                                         uint8 a, uint8 b, uint8 c) {
    CColSphere& s = *static_cast<CColSphere*>(self);
    s.m_vecCentre = centre;
    s.m_fRadius = radius;
    s.m_data.m_nSurfaceType = a;
    s.m_data.m_nPieceType = b;
    s.m_data.m_lighting = c;
}
__attribute__((weak)) bool StubIntersect(const void* self,
                                         const CColSphere& other)
    asm("_ZNK10CColSphere15IntersectSphereERKS_");
__attribute__((weak)) bool StubIntersect(const void* self,
                                         const CColSphere& other) {
    const CColSphere& s = *static_cast<const CColSphere*>(self);
    const float dx = s.m_vecCentre.x - other.m_vecCentre.x;
    const float dy = s.m_vecCentre.y - other.m_vecCentre.y;
    const float dz = s.m_vecCentre.z - other.m_vecCentre.z;
    const float r = s.m_fRadius + other.m_fRadius;
    return dx * dx + dy * dy + dz * dz < r * r;
}
__attribute__((weak)) bool StubRoute(const void*, const CColSphere& s,
                                     const CVector& start,
                                     const CVector& target,
                                     CVector& newTarget,
                                     CVector& detour)
    asm("_ZN20CPedGeometryAnalyser23ComputeRouteRoundSphere"
        "ERK4CPedRK10CColSphereRK7CVectorS8_RS6_S9_");
__attribute__((weak)) bool StubRoute(const void*, const CColSphere& s,
                                     const CVector& start,
                                     const CVector& target,
                                     CVector& newTarget,
                                     CVector& detour) {
    ++g_routeCalls;
    g_routeStart = start;
    g_routeTarget = target;
    g_routeSphereRadius = s.m_fRadius;
    g_routeSphereCentre = s.m_vecCentre;
    if (g_routeResult) {
        newTarget = g_routeNew;
        detour = g_routeDetour;
    }
    return g_routeResult;
}
__attribute__((weak)) bool StubIsLooking(void*, void*)
    asm("_ZN16IKChainManager_c9IsLookingEP4CPed");
__attribute__((weak)) bool StubIsLooking(void*, void*) {
    return g_isLooking;
}
__attribute__((weak)) void StubAbortLookAt(void*, void*, int32 time)
    asm("_ZN16IKChainManager_c11AbortLookAtEP4CPedi");
__attribute__((weak)) void StubAbortLookAt(void*, void*, int32 time) {
    ++g_abortLookCalls;
    g_abortLookTime = time;
}
__attribute__((weak)) void* StubGetLookAtEntity(void*, void*)
    asm("_ZN16IKChainManager_c15GetLookAtEntityEP4CPed");
__attribute__((weak)) void* StubGetLookAtEntity(void*, void*) {
    return g_lookAtEntity;
}
__attribute__((weak)) void StubLookAt(void*, const char* name, void*,
                                      void*, int32 a, int32 b,
                                      CVector* vec, uint8,
                                      float blend, int32 e, int32 f,
                                      uint8)
    asm("_ZN16IKChainManager_c6LookAtEPcP4CPedP7CEntityiiP5RwV3dhfiih");
__attribute__((weak)) void StubLookAt(void*, const char* name, void*,
                                      void*, int32 a, int32 b,
                                      CVector* vec, uint8,
                                      float blend, int32 e, int32 f,
                                      uint8) {
    ++g_lookAtCalls;
    g_lookAtName = name;
    g_lookAtVec = *vec;
    g_lookAtArgs[0] = a;
    g_lookAtArgs[1] = b;
    g_lookAtArgs[2] = e;
    g_lookAtArgs[3] = f;
    g_lookAtBlend = blend;
}
__attribute__((weak)) void StubRegister(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
__attribute__((weak)) void StubRegister(void* entity, void** ref) {
    ++g_registerCalls;
    g_registerEntity = entity;
    g_registerRef = ref;
}
__attribute__((weak)) void StubCleanup(void*, void**)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
__attribute__((weak)) void StubCleanup(void*, void**) {
    ++g_cleanupCalls;
}
__attribute__((weak)) bool StubOnScreen(void*)
    asm("_ZN7CEntity13GetIsOnScreenEv");
__attribute__((weak)) bool StubOnScreen(void*) { return g_onScreen; }
__attribute__((weak)) void* StubGetPad(int32)
    asm("_ZN4CPad6GetPadEi");
__attribute__((weak)) void* StubGetPad(int32) { return g_pad.b; }
__attribute__((weak)) void* StubFindPlayerPed(int32)
    asm("_Z13FindPlayerPedi");
__attribute__((weak)) void* StubFindPlayerPed(int32) {
    return g_playerPed;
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
void StubTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void StubTaskSimpleCtor(void* self) {
    ++g_taskSimpleCtorCalls;
    Put<void*>(self, 0x8, nullptr);
}
void StubStandStill(void*, int32 time, bool, bool, float radius)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
void StubStandStill(void*, int32 time, bool, bool, float radius) {
    ++g_standStillCalls;
    g_standStillTime = time;
    g_standStillRadius = radius;
}
bool StubSameGroup(const void*, const void*)
    asm("_ZN10CPedGroups14AreInSameGroupEPK4CPedS2_");
bool StubSameGroup(const void*, const void*) {
    ++g_sameGroupCalls;
    return g_sameGroup;
}
void* StubSecondary(const void*, int32)
    asm("_ZNK12CTaskManager16GetTaskSecondaryEi");
void* StubSecondary(const void*, int32) { return g_secondaryTask; }
void* StubSimplest(const void*)
    asm("_ZNK12CTaskManager21GetSimplestActiveTaskEv");
void* StubSimplest(const void*) { return g_simplestTask; }
void* StubFindTask(const void*, int32 type)
    asm("_ZNK16CPedIntelligence14FindTaskByTypeEi");
void* StubFindTask(const void*, int32 type) {
    g_findTaskType = type;
    return g_findTaskResult;
}
void StubCalcOffset(void*, CVector& offset)
    asm("_ZN24CTaskComplexGangFollower23CalculateOffsetPosition"
        "ER7CVector");
void StubCalcOffset(void*, CVector& offset) { offset = g_gangOffset; }
bool StubIsGoTo(const void*) asm("_ZN5CTask10IsGoToTaskEPKS_");
bool StubIsGoTo(const void*) { return g_isGoTo; }
void* StubGetPed(int32) asm("_ZN6CPools6GetPedEi");
void* StubGetPed(int32) { return g_getPedResult; }
int32 StubGetPedRef(void*) asm("_Z14GettPoolPedRefP4CPed");
int32 StubGetPedRef(void*) { return g_getPedRef; }
void StubFence() asm("_Z12AddDataFencev");
void StubFence() { ++g_fenceCalls; }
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
void StubSerializeError(int32, int32) asm("_Z19ClassSerializeErrorii");
void StubSerializeError(int32, int32) { ++g_serializeErrors; }
} // extern "C"

int main() {
    // Ctor / dtor / Clone / GetTaskType.
    ResetFakes();
    {
        Task* task = MakeTask();
        assert(task->GetTaskType() == 917);
        assert(task->m_pOtherPed == Other());
        assert(VecNear(task->m_vTarget, 10, 0, 0));
        assert(VecNear(task->m_vDetourTarget, 10, 0, 0));
        assert(task->m_iMoveState == 4);
        assert(task->m_Timer.m_bIsActive == 0);
        assert(task->m_DontQuitYetTimer.m_iDuration == 0);
        assert(!task->m_bDoingIK && !task->m_bWantsToQuit &&
               !task->m_bMovingTarget);
        // Untouched by the ctor (poisoned allocation).
        assert(Get<uint8>(task, 0x6C) == 0xA8);
        assert(g_registerCalls == 1 &&
               g_registerEntity == g_other.b &&
               g_registerRef ==
                   reinterpret_cast<void**>(&task->m_pOtherPed));
        task->SetMovingTarget();
        task->SetQuitFlag();
        assert(task->GetOtherPed() == Other());
        CTask* clone = task->Clone();
        Task* cloneTask = static_cast<Task*>(clone);
        assert(cloneTask->m_bMovingTarget == 1);
        assert(cloneTask->m_bWantsToQuit == 0); // not carried over
        assert(VecNear(cloneTask->m_vDetourTarget, 10, 0, 0));
        delete clone;
        delete task;
        assert(g_cleanupCalls == 2);
    }
    ResetFakes();
    {
        Task* task = MakeTask(nullptr);
        assert(g_registerCalls == 0);
        delete task;
        assert(g_cleanupCalls == 0);
    }

    // QuitIK / MakeAbortable / CreateNextSubTask.
    ResetFakes();
    {
        Task* task = MakeTask();
        SetSub(task);
        Put<uint64>(g_ped.b, 0x58C, 0x4000000000ULL);
        task->m_bDoingIK = 1;
        g_isLooking = true;
        assert(task->MakeAbortable(Ped(), 3, nullptr));
        assert(g_subAbortPriority == 3);
        assert(g_abortLookCalls == 1 && g_abortLookTime == 250);
        assert(PedFlags() == 0);
        g_subAbort = false;
        Put<uint64>(g_ped.b, 0x58C, 0x4000000000ULL);
        assert(!task->MakeAbortable(Ped(), 3, nullptr));
        assert(PedFlags() != 0 && g_abortLookCalls == 1);
        // Non-203 next: finish.
        g_subType = 900;
        assert(task->CreateNextSubTask(Ped()) == nullptr);
        assert(PedFlags() == 0 && g_abortLookCalls == 2);
        delete task;
    }

    // CreateFirstSubTask: success, route failure, no other ped.
    ResetFakes();
    {
        Put<CVector>(g_matrix.b, 0x30, CVector(1, 2, 3));
        Task* task = MakeTask();
        CTask* sub = task->CreateFirstSubTask(Ped());
        assert(sub != nullptr);
        assert(VecNear(task->m_vStartPoint, 1, 2, 3));
        assert(VecNear(g_routeStart, 1, 2, 3));
        assert(VecNear(g_routeTarget, 10, 0, 3)); // flattened to ped z
        assert(Near(g_routeSphereRadius, 1.05f));
        assert(VecNear(g_routeSphereCentre, 1, 0, 0));
        assert(VecNear(task->m_vNewTarget, 11, 12, 13));
        assert(VecNear(task->m_vDetourTarget, 4, 5, 6));
        assert(PedFlags() == 0x4000000000ULL);
        assert(Get<int32>(sub, 0x10) == 4);
        assert(VecNear(Get<CVector>(sub, 0x14), 4, 5, 6));
        assert(Near(Get<float>(sub, 0x20), 0.5f));
        assert(Get<uint8>(sub, 0x24) == 0x80); // 0xAB & 0xC0
        assert(Get<uint8>(sub, 0x25) == 0xA0); // 0xAB & 0xE0
        assert(task->m_DontQuitYetTimer.m_bIsActive == 1);
        assert(task->m_DontQuitYetTimer.m_iDuration == 2000);
        assert(task->m_DontQuitYetTimer.m_iStartTime == 10000);
        std::free(sub);
        delete task;
    }
    ResetFakes();
    {
        g_routeResult = false;
        Put<uint64>(g_ped.b, 0x58C, 0x4000000000ULL);
        Task* task = MakeTask();
        task->m_bDoingIK = 1;
        g_isLooking = true;
        assert(task->CreateFirstSubTask(Ped()) == nullptr);
        assert(PedFlags() == 0 && g_abortLookCalls == 1);
        delete task;
    }
    ResetFakes();
    {
        Put<uint64>(g_ped.b, 0x58C, 0x4000000000ULL);
        Task* task = MakeTask(nullptr);
        task->m_bDoingIK = 1;
        g_isLooking = true;
        assert(task->CreateFirstSubTask(Ped()) == nullptr);
        assert(PedFlags() == 0 && g_abortLookCalls == 0); // quirk
        assert(g_routeCalls == 0);
        delete task;
    }
    // CreateNextSubTask after 203 restarts via CreateFirstSubTask.
    ResetFakes();
    {
        Task* task = MakeTask();
        SetSub(task);
        g_subType = 203;
        CTask* sub = task->CreateNextSubTask(Ped());
        assert(sub != nullptr && g_routeCalls == 1);
        std::free(sub);
        delete task;
    }

    // ComputeDetourTarget overloads.
    ResetFakes();
    {
        Task* task = MakeTask();
        task->m_vStartPoint = CVector(1, 1, 9);
        Put<CVector>(g_matrix.b, 0x30, CVector(0, 0, 7));
        assert(task->ComputeDetourTarget(*Ped()));
        assert(VecNear(g_routeStart, 1, 1, 7));
        CColSphere sphere;
        sphere.m_vecCentre = CVector(1, 0, 99);
        sphere.m_fRadius = 2;
        assert(task->ComputeDetourTarget(*Ped(), sphere));
        assert(Near(sphere.m_vecCentre.z, 7)); // mutated (quirk)
        delete task;
    }

    // NearbyPedsInSphere / ComputeSphere.
    ResetFakes();
    {
        Task* task = MakeTask();
        CColSphere sphere;
        sphere.Set(1.05f, CVector(1, 0, 0), 0, 0, 255);
        Raw farPed, farMatrix, farIntel;
        SetupPed(farPed, farMatrix, farIntel, CVector(100, 0, 0),
                 CVector(0, 1, 0));
        CPed* nearby[16] = {};
        CPed* out[16] = {};
        nearby[0] = reinterpret_cast<CPed*>(farPed.b);
        nearby[1] = Other();
        assert(task->NearbyPedsInSphere(*Ped(), sphere, nearby, out));
        assert(nearby[1] == nullptr && out[0] == Other());
        assert(nearby[0] != nullptr);
        // Full out array: candidate stays, returns false.
        for (CPed*& slot : out)
            slot = Other();
        nearby[1] = Other();
        assert(!task->NearbyPedsInSphere(*Ped(), sphere, nearby, out));
        assert(nearby[1] == Other());

        CPed* peds[16] = {};
        peds[0] = Other(); // (1,0,0)
        Raw ped2, matrix2, intel2;
        SetupPed(ped2, matrix2, intel2, CVector(3, 0, 10),
                 CVector(0, 1, 0));
        peds[1] = reinterpret_cast<CPed*>(ped2.b);
        CColSphere computed;
        task->ComputeSphere(computed, peds);
        assert(VecNear(computed.m_vecCentre, 2, 0, 5));
        assert(Near(computed.m_fRadius, 1.0f + 1.05f)); // z ignored
        assert(computed.m_data.m_lighting == 255);
        CPed* none[16] = {};
        task->ComputeSphere(computed, none);
        assert(std::isnan(computed.m_vecCentre.x)); // quirk
        assert(Near(computed.m_fRadius, 1.05f));
        delete task;
    }

    // ComputeAvoidSphere: group filtering + expansion loop.
    ResetFakes();
    {
        // Nearby source: other ped (filtered by identity), a ped
        // 1.5 away (inside expanded sphere), a far ped.
        Raw nearPed, nearMatrix, nearIntel, farPed, farMatrix,
            farIntel;
        SetupPed(nearPed, nearMatrix, nearIntel, CVector(2.5f, 0, 0),
                 CVector(0, 1, 0));
        SetupPed(farPed, farMatrix, farIntel, CVector(100, 0, 0),
                 CVector(0, 1, 0));
        Put<void*>(g_intel.b, 0x228, g_other.b);
        Put<void*>(g_intel.b, 0x230, nearPed.b);
        Put<void*>(g_intel.b, 0x238, farPed.b);
        Task* task = MakeTask();
        CColSphere sphere;
        task->ComputeAvoidSphere(*Ped(), sphere);
        // Centre of {(1,0,0),(2.5,0,0)}, radius 0.75+1.05.
        assert(VecNear(sphere.m_vecCentre, 1.75f, 0, 0));
        assert(Near(sphere.m_fRadius, 1.8f));
        // Same-group filtering removes the near ped too.
        g_sameGroup = true;
        task->ComputeAvoidSphere(*Ped(), sphere);
        assert(VecNear(sphere.m_vecCentre, 1, 0, 0));
        assert(Near(sphere.m_fRadius, 1.05f));
        delete task;
    }

    // SetUpIK gates + success.
    ResetFakes();
    {
        Task* task = MakeTask(); // target (10,0,0), ped at origin
        task->SetUpIK(Ped());
        assert(g_lookAtCalls == 1 && task->m_bDoingIK == 1);
        assert(std::strcmp(g_lookAtName, "TaskAvoidOthPed") == 0);
        assert(VecNear(g_lookAtVec, 12, 0, 0.61f));
        assert(g_lookAtArgs[0] == 5000 && g_lookAtArgs[1] == -1);
        assert(g_lookAtArgs[2] == 500 && g_lookAtArgs[3] == 3);
        assert(Near(g_lookAtBlend, 0.25f));
        task->SetUpIK(Ped()); // already doing IK
        assert(g_lookAtCalls == 1);
        delete task;
    }
    ResetFakes();
    {
        Task* task = MakeTask();
        g_playerPed = g_ped.b; // player with pad field 0: skip
        task->SetUpIK(Ped());
        assert(g_lookAtCalls == 0);
        Put<uint16>(g_pad.b, 0x110, 1);
        g_onScreen = false;
        task->SetUpIK(Ped());
        assert(g_lookAtCalls == 0);
        g_onScreen = true;
        g_lookAtEntity = g_other.b;
        task->SetUpIK(Ped());
        assert(g_lookAtCalls == 0);
        g_lookAtEntity = nullptr;
        g_secondaryTask = g_sub.b;
        task->SetUpIK(Ped());
        assert(g_lookAtCalls == 0);
        g_secondaryTask = nullptr;
        task->m_pParent = reinterpret_cast<CTask*>(g_parent.b);
        g_parentType = 917;
        task->SetUpIK(Ped());
        assert(g_lookAtCalls == 0 && g_parentTypeCalls == 1);
        g_parentType = 939;
        task->SetUpIK(Ped());
        assert(g_lookAtCalls == 0 && g_parentTypeCalls == 3);
        g_parentType = 100;
        task->m_vTarget = CVector(1, 0, 0); // too close (dist^2<=9)
        task->SetUpIK(Ped());
        assert(g_lookAtCalls == 0);
        task->m_vTarget = CVector(0, 10, 0); // facing target: dot 1
        task->SetUpIK(Ped());
        assert(g_lookAtCalls == 0);
        delete task;
    }

    // ControlSubTask: no other ped / wants-to-quit / 203 / stuck.
    ResetFakes();
    {
        Task* task = MakeTask(nullptr);
        SetSub(task);
        Put<uint64>(g_ped.b, 0x58C, 0x4000000000ULL);
        assert(task->ControlSubTask(Ped()) == nullptr);
        assert(PedFlags() == 0);
        delete task;
    }
    ResetFakes();
    {
        Task* task = MakeTask();
        SetSub(task);
        task->SetQuitFlag();
        assert(task->ControlSubTask(Ped()) == nullptr);
        assert(g_subAbortCalls == 1 && g_subAbortPriority == 1);
        g_subAbort = false;
        g_subType = 203;
        assert(task->ControlSubTask(Ped()) ==
               reinterpret_cast<CTask*>(g_sub.b));
        assert(task->m_Timer.m_bIsActive == 1);
        assert(task->m_Timer.m_iDuration == 200);
        delete task;
    }
    ResetFakes();
    {
        Put<int32>(g_intel.b, 0x414, 31); // stuck
        Task* task = MakeTask();
        SetSub(task);
        std::srand(42);
        const int32 expected =
            500 + static_cast<int32>((std::rand() & 0xFFFF) *
                                     (1.0f / 65536.0f) * 2000.0f);
        std::srand(42);
        CTask* sub = task->ControlSubTask(Ped());
        assert(sub != nullptr && g_standStillCalls == 1);
        assert(g_standStillTime == expected);
        assert(Near(g_standStillRadius, 8.0f));
        std::free(sub);
        delete task;
    }

    // ControlSubTask: z-gap and far-away finishes.
    ResetFakes();
    {
        Put<CVector>(g_otherMatrix.b, 0x30, CVector(1, 0, 4));
        Task* task = MakeTask();
        SetSub(task);
        Put<uint64>(g_ped.b, 0x58C, 0x4000000000ULL);
        assert(task->ControlSubTask(Ped()) == nullptr);
        assert(PedFlags() == 0);
        delete task;
    }
    ResetFakes();
    {
        Put<CVector>(g_otherMatrix.b, 0x30, CVector(3, 0, 0));
        Task* task = MakeTask(); // dist^2 9 > fMin 5
        SetSub(task);
        assert(task->ControlSubTask(Ped()) == nullptr);
        delete task;
    }

    // ControlSubTask: period not elapsed returns subtask;
    // elapsed recomputes detour and updates subtask in place.
    ResetFakes();
    {
        Task* task = MakeTask();
        SetSub(task);
        task->m_vStartPoint = CVector(0, 0, 0);
        assert(task->ControlSubTask(Ped()) ==
               reinterpret_cast<CTask*>(g_sub.b));
        assert(g_routeCalls == 0); // timer just started
        timeInMilliseconds = 10201;
        Put<uint8>(g_sub.b, 0x24, 0xFF);
        assert(task->ControlSubTask(Ped()) ==
               reinterpret_cast<CTask*>(g_sub.b));
        assert(g_routeCalls == 1);
        assert(VecNear(Get<CVector>(g_sub.b, 0x14), 4, 5, 6));
        assert(Get<uint8>(g_sub.b, 0x24) == 0xF0); // (0xFF&0xD0)|0x20
        assert(task->m_Timer.m_iStartTime == 10201);
        // Same detour again: no flag rewrite.
        Put<uint8>(g_sub.b, 0x24, 0x00);
        timeInMilliseconds = 10402;
        assert(task->ControlSubTask(Ped()) ==
               reinterpret_cast<CTask*>(g_sub.b));
        assert(Get<uint8>(g_sub.b, 0x24) == 0x00);
        // Route failure finishes.
        g_routeResult = false;
        timeInMilliseconds = 10603;
        Put<uint64>(g_ped.b, 0x58C, 0x4000000000ULL);
        assert(task->ControlSubTask(Ped()) == nullptr);
        assert(PedFlags() == 0);
        delete task;
        timeInMilliseconds = 10000;
    }

    // ControlSubTask: moving target via gang follower.
    ResetFakes();
    {
        Task* task = MakeTask();
        SetSub(task);
        task->m_vStartPoint = CVector(0, 0, 0);
        task->SetMovingTarget();
        g_findTaskResult = g_gang.b;
        task->ControlSubTask(Ped()); // starts timer
        timeInMilliseconds = 10201;
        task->ControlSubTask(Ped());
        assert(g_findTaskType == 1207);
        assert(VecNear(task->m_vTarget, 21, 2, 3));
        delete task;
        timeInMilliseconds = 10000;
    }

    // ControlSubTask: dont-quit-yet velocity/facing finish.
    ResetFakes();
    {
        Put<CVector>(g_otherMatrix.b, 0x30, CVector(1.5f, 0, 0));
        Task* task = MakeTask();
        SetSub(task);
        task->m_DontQuitYetTimer.m_bIsActive = 1;
        task->m_DontQuitYetTimer.m_iStartTime = 0;
        task->m_DontQuitYetTimer.m_iDuration = 2000;
        g_simplestTask = g_sub.b;
        g_isGoTo = true;
        // Both facing +y, other faster: finish.
        Put<float>(g_other.b, 0x6C, 1.0f);
        Put<float>(g_ped.b, 0x6C, 0.5f);
        Put<uint64>(g_ped.b, 0x58C, 0x4000000000ULL);
        assert(task->ControlSubTask(Ped()) == nullptr);
        assert(PedFlags() == 0);
        // Ped faster: keep avoiding (timer just started, so the
        // subtask is returned unchanged).
        Put<float>(g_ped.b, 0x6C, 2.0f);
        assert(task->ControlSubTask(Ped()) ==
               reinterpret_cast<CTask*>(g_sub.b));
        delete task;
    }

    // Serialize / CreateTask round trip.
    ResetFakes();
    {
        Task* task = MakeTask();
        useDataFence = 1;
        task->Serialize();
        assert(g_fenceCalls == 4);
        assert(g_save.size() == 4 + 4 + 4 + 12);
        int32 savedType, savedRef, savedMove;
        CVector savedTarget;
        std::memcpy(&savedType, g_save.data(), 4);
        std::memcpy(&savedRef, g_save.data() + 4, 4);
        std::memcpy(&savedMove, g_save.data() + 8, 4);
        std::memcpy(&savedTarget, g_save.data() + 12, 12);
        assert(savedType == 917 && savedRef == 7 && savedMove == 4);
        assert(VecNear(savedTarget, 10, 0, 0));
        delete task;

        g_load.clear();
        g_loadPos = 0;
        const uint16 fence = 0;
        PushLoad(fence);
        PushLoad<int32>(7);
        PushLoad(fence);
        PushLoad<int32>(6);
        PushLoad(fence);
        PushLoad(CVector(1, 2, 3));
        g_getPedResult = g_other.b;
        CTask* created = Task::CreateTask();
        Task* createdTask = static_cast<Task*>(created);
        assert(createdTask->m_pOtherPed == Other());
        assert(createdTask->m_iMoveState == 6);
        assert(VecNear(createdTask->m_vTarget, 1, 2, 3));
        delete created;
        // Ref -1: null other ped.
        g_load.clear();
        g_loadPos = 0;
        PushLoad(fence);
        PushLoad<int32>(-1);
        PushLoad(fence);
        PushLoad<int32>(4);
        PushLoad(fence);
        PushLoad(CVector(0, 0, 0));
        created = Task::CreateTask();
        assert(static_cast<Task*>(created)->m_pOtherPed == nullptr);
        delete created;
        useDataFence = 0;
    }

    std::printf("all tests passed\n");
    return 0;
}
