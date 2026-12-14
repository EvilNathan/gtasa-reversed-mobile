// Host tests for CTaskComplexAvoidEntity
// (source/game/Task/TaskComplexAvoidEntity.cpp). Recording fakes
// for every external; stubs for already-reversed symbols are
// weak (attribute in front), the rest are strong and live only
// here. No libc/libm/std:: stubs; subtask vtables are weak
// externs in the .cpp and stay null here, so those vtable
// pointers read as 0x10. The base-class typeinfo is provided
// like the other task tests. Reversed != verified: these tests
// pin the behaviour read from the disassembly, not device
// behaviour.
#undef NDEBUG
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>
#include <vector>

#include "game/Task/TaskComplexAvoidEntity.h"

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

Raw g_ped, g_matrix, g_intel, g_entity, g_entityMatrix;
Raw g_sub, g_parent, g_pad, g_modelInfo, g_colModel;
void* g_parentVtable[16];
int g_parentType = 100;
int g_parentTypeCalls = 0;
int32 FakeParentType(const void*) {
    ++g_parentTypeCalls;
    return g_parentType;
}

std::vector<std::size_t> g_allocSizes;
int g_taskSimpleCtorCalls = 0;
int g_registerCalls = 0, g_cleanupCalls = 0;
void* g_registerEntity = nullptr;
void** g_registerRef = nullptr;
bool g_routeResult = true;
int g_routeCalls = 0;
CVector g_routeStart, g_routeTarget, g_routeNew, g_routeDetour;
float g_routeSphereRadius = 0;
CVector g_routeSphereCentre;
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

void SetupEntity(Raw& entity, Raw& matrix, CVector pos,
                 int16 modelIndex = 3) {
    Put<void*>(entity.b, 0x18, matrix.b);
    Put<CVector>(matrix.b, 0x30, pos);
    Put<int16>(entity.b, 0x32, modelIndex);
}
void ResetFakes() {
    g_parentType = 100;
    g_parentTypeCalls = 0;
    g_allocSizes.clear();
    g_taskSimpleCtorCalls = 0;
    g_registerCalls = g_cleanupCalls = 0;
    g_routeResult = true;
    g_routeCalls = 0;
    g_routeNew = CVector(11, 12, 13);
    g_routeDetour = CVector(4, 5, 6);
    g_isLooking = false;
    g_abortLookCalls = 0;
    g_lookAtEntity = nullptr;
    g_lookAtCalls = 0;
    g_onScreen = true;
    g_playerPed = nullptr;
    g_secondaryTask = nullptr;
    for (Raw* r : {&g_ped, &g_matrix, &g_intel, &g_entity,
                   &g_entityMatrix, &g_sub, &g_parent, &g_pad,
                   &g_modelInfo, &g_colModel})
        std::memset(r->b, 0, sizeof(r->b));
    for (void*& slot : g_parentVtable)
        slot = nullptr;
    g_parentVtable[5] = reinterpret_cast<void*>(&FakeParentType);
    Put<void*>(g_parent.b, 0, g_parentVtable);
    Put<void*>(g_ped.b, 0x18, g_matrix.b);
    Put<void*>(g_ped.b, 0x538, g_intel.b);
    Put<CVector>(g_matrix.b, 0x30, CVector(0, 0, 0));
    Put<CVector>(g_matrix.b, 0x10, CVector(0, 1, 0));
    SetupEntity(g_entity, g_entityMatrix, CVector(1, 0, 0));
    Put<void*>(g_modelInfo.b, 0x30, g_colModel.b);
    Put<float>(g_colModel.b, 0x24, 2.0f); // bound radius
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CEntity* Entity() { return reinterpret_cast<CEntity*>(g_entity.b); }
using Task = CTaskComplexAvoidEntity;
Task* MakeTask(CEntity* entity = Entity(),
               CVector target = CVector(10, 0, 0)) {
    return new Task(4, entity, target);
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");
char ikChainMan[64] asm("g_ikChainMan");
float pedIkDiffDot asm("_ZL14g_PedIkDiffDot") = 0.5f;
extern const float objectAvoidDistance
    asm("_ZN32CObjectPotentialCollisionScanner"
        "23ms_fObjectAvoidDistanceE") = 2.0f; // threshold 4r^2=16
extern const int32 stuckCounter
    asm("_ZN16CPedIntelligence27ms_iStaticCounterStuckCountE") = 30;
void* modelInfoPtrs[64] asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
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
void StubSerialize(void*) asm("_ZN5CTask9SerializeEv");
void StubSerialize(void*) {}
void StubTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void StubTaskSimpleCtor(void* self) {
    ++g_taskSimpleCtorCalls;
    Put<void*>(self, 0x8, nullptr);
}
void* StubSecondary(const void*, int32)
    asm("_ZNK12CTaskManager16GetTaskSecondaryEi");
void* StubSecondary(const void*, int32) { return g_secondaryTask; }
} // extern "C"

int main() {
    modelInfoPtrs[3] = g_modelInfo.b;

    // Ctor / dtor / Clone / GetTaskType / statics.
    ResetFakes();
    {
        assert(Near(Task::ms_fEntityAvoidRadius, 0.7f));
        assert(Task::ms_iPeriod == 500);
        Task* task = MakeTask();
        assert(task->GetTaskType() == 939);
        assert(task->GetEntity() == Entity());
        assert(task->m_iMoveState == 4);
        assert(VecNear(task->m_vTarget, 10, 0, 0));
        assert(VecNear(task->m_vDetourTarget, 10, 0, 0));
        assert(task->m_Timer.m_iStartTime == 0);
        assert(task->m_Timer.m_iDuration == 0);
        assert(task->m_Timer.m_bIsActive == 0);
        assert(task->m_Timer.m_bIsStopped == 0);
        assert(!task->m_bDoingIK);
        // Untouched by the ctor (poisoned allocation).
        assert(Get<uint8>(task, 0x60) == 0xAA);
        assert(Get<uint8>(task, 0x24) == 0xAB); // m_vStartPoint
        assert(Get<uint8>(task, 0x48) == 0xAB); // m_vNewTarget
        assert(g_registerCalls == 1 &&
               g_registerEntity == g_entity.b &&
               g_registerRef ==
                   reinterpret_cast<void**>(&task->m_pEntity));
        CTask* clone = task->Clone();
        Task* cloneTask = static_cast<Task*>(clone);
        assert(cloneTask->m_pEntity == Entity());
        assert(cloneTask->m_iMoveState == 4);
        assert(VecNear(cloneTask->m_vTarget, 10, 0, 0));
        assert(VecNear(cloneTask->m_vDetourTarget, 10, 0, 0));
        assert(!cloneTask->m_bDoingIK);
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

    // QuitIK / MakeAbortable / CreateNextSubTask: always finish,
    // subtask never consulted (it is not even set here).
    ResetFakes();
    {
        Task* task = MakeTask();
        task->m_bDoingIK = 1;
        g_isLooking = true;
        assert(task->MakeAbortable(Ped(), 3, nullptr));
        assert(g_abortLookCalls == 1 && g_abortLookTime == 250);
        assert(task->CreateNextSubTask(Ped()) == nullptr);
        assert(g_abortLookCalls == 2);
        g_isLooking = false;
        task->QuitIK(Ped());
        assert(g_abortLookCalls == 2);
        delete task;
    }

    // CreateFirstSubTask: success and route failure. The sphere
    // is the single entity (1,0,0) with bound radius 2, so
    // radius sqrt(4)+0.7; centre z is forced to the ped z.
    ResetFakes();
    {
        Put<CVector>(g_matrix.b, 0x30, CVector(1, 2, 3));
        Task* task = MakeTask();
        CTask* sub = task->CreateFirstSubTask(Ped());
        assert(sub != nullptr);
        assert(VecNear(task->m_vStartPoint, 1, 2, 3));
        assert(VecNear(g_routeStart, 1, 2, 3));
        assert(VecNear(g_routeTarget, 10, 0, 0)); // not flattened
        assert(Near(g_routeSphereRadius, 2.7f));
        assert(VecNear(g_routeSphereCentre, 1, 0, 3));
        assert(VecNear(task->m_vNewTarget, 11, 12, 13));
        assert(VecNear(task->m_vDetourTarget, 4, 5, 6));
        assert(Get<int32>(sub, 0x10) == 4);
        assert(VecNear(Get<CVector>(sub, 0x14), 4, 5, 6));
        assert(Near(Get<float>(sub, 0x20), 0.5f));
        assert(Get<uint8>(sub, 0x24) == 0x80); // 0xAB & 0xC0
        assert(Get<uint8>(sub, 0x25) == 0xA0); // 0xAB & 0xE0
        assert(g_taskSimpleCtorCalls == 1);
        std::free(sub);
        delete task;
    }
    ResetFakes();
    {
        g_routeResult = false;
        Task* task = MakeTask();
        task->m_bDoingIK = 1;
        g_isLooking = true;
        assert(task->CreateFirstSubTask(Ped()) == nullptr);
        assert(g_abortLookCalls == 1);
        delete task;
    }
    // Null entity: no early-out, route still runs (quirk).
    ResetFakes();
    {
        Task* task = MakeTask(nullptr);
        CTask* sub = task->CreateFirstSubTask(Ped());
        assert(sub != nullptr && g_routeCalls == 1);
        assert(std::isnan(g_routeSphereCentre.x));
        assert(Near(g_routeSphereRadius, 0.7f));
        std::free(sub);
        delete task;
    }

    // ComputeDetourTarget overloads / ComputeAvoidSphere.
    ResetFakes();
    {
        Task* task = MakeTask();
        task->m_vStartPoint = CVector(1, 1, 9);
        Put<CVector>(g_matrix.b, 0x30, CVector(0, 0, 7));
        assert(task->ComputeDetourTarget(*Ped()));
        assert(VecNear(g_routeStart, 1, 1, 9)); // not refreshed
        assert(VecNear(g_routeSphereCentre, 1, 0, 7));
        CColSphere sphere;
        sphere.m_vecCentre = CVector(1, 0, 99);
        sphere.m_fRadius = 2;
        assert(task->ComputeDetourTarget(*Ped(), sphere));
        assert(Near(sphere.m_vecCentre.z, 99)); // not mutated
        assert(VecNear(g_routeSphereCentre, 1, 0, 99));
        CColSphere avoid;
        task->ComputeAvoidSphere(*Ped(), avoid);
        assert(VecNear(avoid.m_vecCentre, 1, 0, 7));
        assert(Near(avoid.m_fRadius, 2.7f));
        assert(avoid.m_data.m_lighting == 255);
        delete task;
    }

    // NearbyEntitiesInSphere stub / ComputeSphere.
    ResetFakes();
    {
        Task* task = MakeTask();
        CColSphere sphere;
        CEntity* nearby[16] = {Entity()};
        CEntity* out[16] = {};
        assert(!task->NearbyEntitiesInSphere(*Ped(), sphere, nearby,
                                             out));
        assert(nearby[0] == Entity() && out[0] == nullptr);

        // Two entities (1,0,0) and (3,0,10), bound radius 2:
        // centre (2,0,0) (z forced 0), radius sqrt(1+4)+0.7.
        Raw entity2, matrix2;
        SetupEntity(entity2, matrix2, CVector(3, 0, 10));
        CEntity* entities[16] = {};
        entities[0] = Entity();
        entities[1] = reinterpret_cast<CEntity*>(entity2.b);
        CColSphere computed;
        task->ComputeSphere(computed, entities);
        assert(VecNear(computed.m_vecCentre, 2, 0, 0));
        assert(Near(computed.m_fRadius, std::sqrt(5.0f) + 0.7f));
        assert(computed.m_data.m_lighting == 255);
        // No-matrix entity position at +0x08.
        Raw entity3;
        Put<void*>(entity3.b, 0x18, nullptr);
        Put<CVector>(entity3.b, 0x8, CVector(5, 5, 5));
        Put<int16>(entity3.b, 0x32, 3);
        entities[1] = reinterpret_cast<CEntity*>(entity3.b);
        task->ComputeSphere(computed, entities);
        assert(VecNear(computed.m_vecCentre, 3, 2.5f, 0));
        CEntity* none[16] = {};
        task->ComputeSphere(computed, none);
        assert(std::isnan(computed.m_vecCentre.x)); // quirk
        assert(Near(computed.m_fRadius, 0.7f));
        delete task;
    }

    // SetUpIK gates + success.
    ResetFakes();
    {
        Task* task = MakeTask(); // target (10,0,0), ped at origin
        task->SetUpIK(Ped());
        assert(g_lookAtCalls == 1 && task->m_bDoingIK == 1);
        assert(std::strcmp(g_lookAtName, "TaskAvoidEntity") == 0);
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
        g_lookAtEntity = g_entity.b;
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

    // ControlSubTask: null entity, stuck, within range (3D
    // distance, threshold 16), and out of range.
    ResetFakes();
    {
        Task* task = MakeTask(nullptr);
        task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
        task->m_bDoingIK = 1;
        g_isLooking = true;
        assert(task->ControlSubTask(Ped()) == nullptr);
        assert(g_abortLookCalls == 1);
        assert(g_lookAtCalls == 0); // SetUpIK not reached
        delete task;
    }
    ResetFakes();
    {
        Put<int32>(g_intel.b, 0x414, 31); // stuck
        Task* task = MakeTask();
        task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
        assert(task->ControlSubTask(Ped()) == nullptr);
        delete task;
    }
    ResetFakes();
    {
        // Entity at (1,0,0): dist^2 1 <= 16, keep subtask. The
        // z gap counts: (0,0,4) from origin is exactly 16.
        Task* task = MakeTask();
        task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
        assert(task->ControlSubTask(Ped()) ==
               reinterpret_cast<CTask*>(g_sub.b));
        SetupEntity(g_entity, g_entityMatrix, CVector(0, 0, 4));
        assert(task->ControlSubTask(Ped()) ==
               reinterpret_cast<CTask*>(g_sub.b));
        SetupEntity(g_entity, g_entityMatrix, CVector(0, 0, 4.1f));
        task->m_bDoingIK = 1;
        g_isLooking = true;
        assert(task->ControlSubTask(Ped()) == nullptr);
        assert(g_abortLookCalls == 1);
        delete task;
    }

    std::printf("all tests passed\n");
    return 0;
}
