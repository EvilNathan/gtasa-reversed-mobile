// Host tests for CTaskComplexWalkRoundBuildingAttempt
// (source/game/Task/TaskComplexWalkRoundBuildingAttempt.cpp).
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

#include "game/Task/TaskComplexWalkRoundBuildingAttempt.h"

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

Raw g_ped, g_matrix, g_intel, g_sub, g_entity, g_entityMatrix;
void* g_subVtable[16];
int g_subType = 900;
bool g_subAbort = true;
int g_subAbortCalls = 0;
int g_subAbortPriority = -1;
int32 FakeSubType(const void*) { return g_subType; }
bool FakeSubAbort(const void*, void*, int32 priority, const void*) {
    ++g_subAbortCalls;
    g_subAbortPriority = priority;
    return g_subAbort;
}

std::vector<std::size_t> g_allocSizes;
int g_routeNews = 0, g_routeDeletes = 0;
int g_runAnimCalls = 0, g_runTimedCalls = 0, g_standStillCalls = 0;
int32 g_runAnimGroup = -1, g_runAnimAnim = -1, g_runAnimType = -1;
const char* g_runAnimName = nullptr;
float g_runAnimBlend = 0;
int32 g_timedAnim = -1, g_timedTime = -1, g_timedType = -1;
float g_timedBlend = 0, g_timedSpeed = 0;
const char* g_timedName = nullptr;
int32 g_standStillTime = -1;
float g_standStillRadius = 0;
int g_headingCalls = 0;
float g_heading = 0, g_headingA = 0, g_headingB = 0;
int g_goToCalls = 0;
int32 g_goToMoveState = -1;
CVector g_goToTarget;
float g_goToRadius = 0;
int g_followCalls = 0;
int32 g_followMoveState = -1, g_followArg = -1;
const void* g_followRoute = nullptr;
float g_followRadius = 0, g_followRadius2 = 0;
bool g_followFlags[3] = {};
int g_registerCalls = 0, g_cleanupCalls = 0;
void* g_registerEntity = nullptr;
void** g_registerRef = nullptr;
int g_allocMatrixCalls = 0, g_updateMatrixCalls = 0;
std::vector<int> g_losQueue;
std::size_t g_losIndex = 0;
std::vector<CVector> g_losStarts, g_losEnds;
bool g_processHit = false;
CVector g_hitPos;
int g_processCalls = 0;
void* g_getPedResult = nullptr;
int32 g_getPedRef = -1;
int g_fenceCalls = 0;
std::vector<char> g_save, g_load;
std::size_t g_loadPos = 0;
int g_serializeErrors = 0;

void ResetFakes() {
    g_subType = 900;
    g_subAbort = true;
    g_subAbortCalls = 0;
    g_subAbortPriority = -1;
    g_allocSizes.clear();
    g_routeNews = g_routeDeletes = 0;
    g_runAnimCalls = g_runTimedCalls = g_standStillCalls = 0;
    g_headingCalls = g_goToCalls = g_followCalls = 0;
    g_registerCalls = g_cleanupCalls = 0;
    g_allocMatrixCalls = g_updateMatrixCalls = 0;
    g_losQueue.clear();
    g_losIndex = 0;
    g_losStarts.clear();
    g_losEnds.clear();
    g_processHit = false;
    g_processCalls = 0;
    g_getPedResult = nullptr;
    g_fenceCalls = 0;
    g_save.clear();
    g_load.clear();
    g_loadPos = 0;
    g_serializeErrors = 0;
    for (Raw* r : {&g_ped, &g_matrix, &g_intel, &g_sub, &g_entity,
                   &g_entityMatrix})
        std::memset(r->b, 0, sizeof(r->b));
    for (void*& slot : g_subVtable)
        slot = nullptr;
    g_subVtable[5] = reinterpret_cast<void*>(&FakeSubType);
    g_subVtable[7] = reinterpret_cast<void*>(&FakeSubAbort);
    Put<void*>(g_sub.b, 0, g_subVtable);
    Put<void*>(g_ped.b, 0x18, g_matrix.b);
    Put<void*>(g_ped.b, 0x538, g_intel.b);
    Put<CVector>(g_matrix.b, 0x30, CVector(0, 0, 0));
    Put<CVector>(g_matrix.b, 0, CVector(1, 0, 0)); // right vector
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CEntity* Entity() { return reinterpret_cast<CEntity*>(g_entity.b); }
uint64 PedFlags() { return Get<uint64>(g_ped.b, 0x58C); }
void SetPedFlag() {
    Put<uint64>(g_ped.b, 0x58C, PedFlags() | 0x4000000000ULL);
}
using Task = CTaskComplexWalkRoundBuildingAttempt;
Task* MakeTask(int32 moveState = 4, bool headOn = false) {
    return new Task(moveState, CVector(10, 0, 0), CVector(1, 2, 3),
                    CVector(0, 2, 9), headOn);
}
void SetIdentityEntityMatrix(float tx, float ty, float tz) {
    Put<float>(g_entityMatrix.b, 0x00, 1);
    Put<float>(g_entityMatrix.b, 0x14, 1);
    Put<float>(g_entityMatrix.b, 0x28, 1);
    Put<CVector>(g_entityMatrix.b, 0x30, CVector(tx, ty, tz));
    Put<void*>(g_entity.b, 0x18, g_entityMatrix.b);
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");
uint8 useDataFence asm("UseDataFence") = 0;
extern const float goToRadius asm("_ZN15CTaskSimpleGoTo16ms_fTargetRadiusE") =
    0.25f;
extern const float followRadius
    asm("_ZN28CTaskComplexFollowPointRoute16ms_fTargetRadiusE") =
        0.75f;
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
__attribute__((weak)) float StubNormaliseAndMag(void* self)
    asm("_ZN7CVector15NormaliseAndMagEv");
__attribute__((weak)) float StubNormaliseAndMag(void* self) {
    CVector& v = *static_cast<CVector*>(self);
    const float magSq = v.y * v.y + v.x * v.x + v.z * v.z;
    if (magSq <= 0.0f) {
        v.x = 1.0f;
        return 1.0f;
    }
    const float inv = 1.0f / std::sqrt(magSq);
    v.x *= inv;
    v.y *= inv;
    v.z *= inv;
    return 1.0f / inv;
}
__attribute__((weak)) void StubFromMultiply(void* self,
                                            const void* matrix,
                                            const CVector& v)
    asm("_ZN7CVector12FromMultiplyERK7CMatrixRKS_");
__attribute__((weak)) void StubFromMultiply(void* self,
                                            const void* matrix,
                                            const CVector& v) {
    CVector& out = *static_cast<CVector*>(self);
    const float* m = static_cast<const float*>(matrix);
    out.x = m[12] + m[0] * v.x + m[1] * v.y + m[2] * v.z;
    out.y = m[13] + m[4] * v.x + m[5] * v.y + m[6] * v.z;
    out.z = m[14] + m[8] * v.x + m[9] * v.y + m[10] * v.z;
}
__attribute__((weak)) float StubRadian(float x1, float y1, float,
                                       float)
    asm("_ZN8CGeneral27GetRadianAngleBetweenPointsEffff");
__attribute__((weak)) float StubRadian(float x1, float y1, float,
                                       float) {
    return x1 * 10 + y1;
}
__attribute__((weak)) float StubLimit(float angle)
    asm("_ZN8CGeneral16LimitRadianAngleEf");
__attribute__((weak)) float StubLimit(float angle) {
    return angle + 1000;
}
__attribute__((weak)) void StubRegister(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
__attribute__((weak)) void StubRegister(void* entity, void** ref) {
    ++g_registerCalls;
    g_registerEntity = entity;
    g_registerRef = ref;
}
__attribute__((weak)) void StubCleanup(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
__attribute__((weak)) void StubCleanup(void*, void**) {
    ++g_cleanupCalls;
}
__attribute__((weak)) void StubAllocateMatrix(void* entity)
    asm("_ZN10CPlaceable14AllocateMatrixEv");
__attribute__((weak)) void StubAllocateMatrix(void* entity) {
    ++g_allocMatrixCalls;
    Put<void*>(entity, 0x18, g_entityMatrix.b);
}
__attribute__((weak)) void StubUpdateMatrix(const void*, void*)
    asm("_ZNK16CSimpleTransform12UpdateMatrixEP7CMatrix");
__attribute__((weak)) void StubUpdateMatrix(const void*, void*) {
    ++g_updateMatrixCalls;
}
__attribute__((weak)) bool StubLosClear(const CVector& start,
                                        const CVector& end, bool a,
                                        bool, bool, bool, bool, bool,
                                        bool)
    asm("_ZN6CWorld21GetIsLineOfSightClearERK7CVectorS2_bbbbbbb");
__attribute__((weak)) bool StubLosClear(const CVector& start,
                                        const CVector& end, bool a,
                                        bool, bool, bool, bool, bool,
                                        bool) {
    assert(a);
    g_losStarts.push_back(start);
    g_losEnds.push_back(end);
    if (g_losIndex < g_losQueue.size())
        return g_losQueue[g_losIndex++] != 0;
    return true;
}
__attribute__((weak)) bool StubProcessLos(const CVector&,
                                          const CVector&,
                                          void* colPoint, void**,
                                          bool a, bool, bool, bool,
                                          bool, bool, bool, bool)
    asm("_ZN6CWorld18ProcessLineOfSightERK7CVectorS2_R9CColPoint"
        "RP7CEntitybbbbbbbb");
__attribute__((weak)) bool StubProcessLos(const CVector&,
                                          const CVector&,
                                          void* colPoint, void**,
                                          bool a, bool, bool, bool,
                                          bool, bool, bool, bool) {
    assert(a);
    ++g_processCalls;
    if (g_processHit)
        *static_cast<CVector*>(colPoint) = g_hitPos;
    return g_processHit;
}
} // extern "C"
__attribute__((weak)) CVector StubCross(const CVector& a,
                                        const CVector& b)
    asm("_Z12CrossProductRK7CVectorS1_");
__attribute__((weak)) CVector StubCross(const CVector& a,
                                        const CVector& b) {
    return CVector(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z,
                   a.x * b.y - a.y * b.x);
}

// --- strong stubs (not reversed yet) ----------------------------
extern "C" {
void* StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* StubTaskNew(std::size_t size) {
    g_allocSizes.push_back(size);
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size); // expose uninitialised fields
    return p;
}
void StubTaskDelete(void* p) asm("_ZN5CTaskdlEPv");
void StubTaskDelete(void* p) { std::free(p); }
void* StubRouteNew(std::size_t size) asm("_ZN11CPointRoutenwEm");
void* StubRouteNew(std::size_t size) {
    ++g_routeNews;
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size);
    return p;
}
void StubRouteDelete(void* p) asm("_ZN11CPointRoutedlEPv");
void StubRouteDelete(void* p) {
    ++g_routeDeletes;
    std::free(p);
}
void StubComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void StubComplexCtor(void* self) {
    Put<void*>(self, 0x8, nullptr);
    Put<void*>(self, 0x10, nullptr);
}
void StubComplexDtor(void*) asm("_ZN12CTaskComplexD2Ev");
void StubComplexDtor(void*) {}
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
void StubRunAnim(void*, int32 group, int32 anim, float blend,
                 int32 type, const char* name, bool)
    asm("_ZN18CTaskSimpleRunAnimC2E12AssocGroupId11AnimationIdfiPKcb");
void StubRunAnim(void*, int32 group, int32 anim, float blend,
                 int32 type, const char* name, bool) {
    ++g_runAnimCalls;
    g_runAnimGroup = group;
    g_runAnimAnim = anim;
    g_runAnimBlend = blend;
    g_runAnimType = type;
    g_runAnimName = name;
}
void StubRunTimed(void*, int32, int32 anim, float blend, float speed,
                  int32 time, int32 type, const char* name, bool)
    asm("_ZN23CTaskSimpleRunTimedAnimC2E12AssocGroupId11AnimationId"
        "ffiiPKcb");
void StubRunTimed(void*, int32, int32 anim, float blend, float speed,
                  int32 time, int32 type, const char* name, bool) {
    ++g_runTimedCalls;
    g_timedAnim = anim;
    g_timedBlend = blend;
    g_timedSpeed = speed;
    g_timedTime = time;
    g_timedType = type;
    g_timedName = name;
}
void StubStandStill(void*, int32 time, bool, bool, float radius)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
void StubStandStill(void*, int32 time, bool, bool, float radius) {
    ++g_standStillCalls;
    g_standStillTime = time;
    g_standStillRadius = radius;
}
void StubHeading(void*, float heading, float a, float b)
    asm("_ZN25CTaskSimpleAchieveHeadingC1Efff");
void StubHeading(void*, float heading, float a, float b) {
    ++g_headingCalls;
    g_heading = heading;
    g_headingA = a;
    g_headingB = b;
}
void StubGoTo(void*, int32 moveState, const CVector& target,
              float radius, bool, bool)
    asm("_ZN20CTaskSimpleGoToPointC1EiRK7CVectorfbb");
void StubGoTo(void*, int32 moveState, const CVector& target,
              float radius, bool, bool) {
    ++g_goToCalls;
    g_goToMoveState = moveState;
    g_goToTarget = target;
    g_goToRadius = radius;
}
void StubFollow(void*, int32 moveState, const void* route, int32 arg,
                float radius, float radius2, bool a, bool b, bool c)
    asm("_ZN28CTaskComplexFollowPointRouteC1EiRK11CPointRouteiffbbb");
void StubFollow(void*, int32 moveState, const void* route, int32 arg,
                float radius, float radius2, bool a, bool b, bool c) {
    ++g_followCalls;
    g_followMoveState = moveState;
    g_followRoute = route;
    g_followArg = arg;
    g_followRadius = radius;
    g_followRadius2 = radius2;
    g_followFlags[0] = a;
    g_followFlags[1] = b;
    g_followFlags[2] = c;
}
void* StubGetPed(int32 ref) asm("_ZN6CPools6GetPedEi");
void* StubGetPed(int32 ref) {
    g_getPedRef = ref;
    return g_getPedResult;
}
int32 StubGetPedRef(void*) asm("_Z14GettPoolPedRefP4CPed");
int32 StubGetPedRef(void*) { return 4242; }
void StubAddFence() asm("_Z12AddDataFencev");
void StubAddFence() {
    ++g_fenceCalls;
    g_save.push_back(0x34);
    g_save.push_back(0x12);
}
void StubSave(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void StubSave(void* data, int32 size) {
    const char* p = static_cast<const char*>(data);
    g_save.insert(g_save.end(), p, p + size);
}
void StubLoad(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
void StubLoad(void* data, int32 size) {
    assert(g_loadPos + size <= g_load.size());
    std::memcpy(data, g_load.data() + g_loadPos, size);
    g_loadPos += size;
}
void StubSerializeError(int32, int32) asm("_Z19ClassSerializeErrorii");
void StubSerializeError(int32, int32) { ++g_serializeErrors; }
} // extern "C"

namespace {

void TestCtorCloneDtor() {
    ResetFakes();
    alignas(8) char buf[sizeof(Task)];
    std::memset(buf, 0xFF, sizeof(buf));
    Task* task = ::new (buf) Task(4, CVector(10, 0, 0),
                                CVector(1, 2, 3), CVector(0, 2, 9),
                                true);
    assert(task->GetTaskType() == 509);
    assert(VecNear(task->m_vTarget, 10, 0, 0));
    assert(VecNear(task->m_vPos, 1, 2, 3));
    assert(VecNear(task->m_vNormal, 0, 1, 0)); // z forced to 0
    assert(task->m_TargetEntity == nullptr);
    assert(task->m_iMoveState == 4);
    assert(task->m_iAttempts == 0);
    assert(task->m_bIsHeadOnCollision == 1);
    assert(task->m_bTrackingEntity == 0);
    assert(Get<uint8>(buf, 0x65) == 0xC1); // top bits untouched
    assert(Get<uint8>(buf, 0x58) == 0xFF); // offset untouched
    assert(task->m_pRoute->m_iRouteSize == 0);
    assert(task->m_pCrapRoute->m_iRouteSize == 0);
    assert(g_routeNews == 2);
    task->m_iAttempts = 7;
    CTask* clone = task->Clone();
    Task* cloned = static_cast<Task*>(clone);
    assert(cloned->m_iAttempts == 0);
    assert(cloned->m_bIsHeadOnCollision == 1);
    assert(VecNear(cloned->m_vNormal, 0, 1, 0));
    assert(cloned->m_pRoute != task->m_pRoute);
    delete cloned;
    task->~Task();
    assert(g_routeDeletes == 4);

    // Tracking ctor: offset stored, target untouched, registered.
    ResetFakes();
    std::memset(buf, 0xFF, sizeof(buf));
    task = ::new (buf) Task(6, Entity(), CVector(1, 1, 1),
                          CVector(2, 2, 2), CVector(3, 0, 9), false);
    assert(VecNear(task->m_OffsetVector, 1, 1, 1));
    assert(Get<uint8>(buf, 0x28) == 0xFF); // target untouched
    assert(VecNear(task->m_vNormal, 1, 0, 0));
    assert(task->m_bTrackingEntity == 1);
    assert(g_registerCalls == 1);
    assert(g_registerEntity == g_entity.b);
    assert(g_registerRef ==
           reinterpret_cast<void**>(&task->m_TargetEntity));
    task->~Task();
    assert(g_cleanupCalls == 1);
    assert(Task::ms_iMaxAttempts == 20);
    assert(Task::ms_SmallMovedEpsSqr == 4.0f);
    assert(Task::ms_LargeMovedEpsSqr == 16.0f);
}

void TestAbortAndFirst() {
    ResetFakes();
    Task* task = MakeTask(4);
    task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
    SetPedFlag();
    bool ok = task->MakeAbortable(Ped(), 3, nullptr);
    assert(ok && g_subAbortPriority == 3);
    assert((PedFlags() & 0x4000000000ULL) == 0);
    SetPedFlag();
    g_subAbort = false;
    ok = task->MakeAbortable(Ped(), 3, nullptr);
    assert(!ok && (PedFlags() & 0x4000000000ULL) != 0);
    delete task;

    for (int32 moveState : {1, 2, 3, 4, 6, 7, 0, 5, 8}) {
        ResetFakes();
        task = MakeTask(moveState);
        CTask* sub = task->CreateFirstSubTask(Ped());
        if (moveState >= 1 && moveState <= 4) {
            assert(sub && g_runAnimType == 421);
            assert(std::strcmp(g_runAnimName, "ScratchHead") == 0);
            assert(Get<void*>(sub, 0) ==
                   reinterpret_cast<void*>(0x10)); // weak vtable
            assert((PedFlags() & 0x4000000000ULL) != 0);
        } else if (moveState == 6 || moveState == 7) {
            assert(sub && g_runAnimType == 411);
            assert(g_runAnimAnim == 38);
        } else {
            assert(sub == nullptr);
            assert((PedFlags() & 0x4000000000ULL) == 0);
        }
        std::free(sub);
        delete task;
    }

    // Tracking: target from entity matrix * offset.
    ResetFakes();
    SetIdentityEntityMatrix(100, 200, 300);
    task = new Task(4, Entity(), CVector(1, 2, 3), CVector(0, 0, 0),
                    CVector(1, 0, 0), false);
    CTask* sub = task->CreateFirstSubTask(Ped());
    assert(sub && VecNear(task->m_vTarget, 101, 202, 303));
    assert(g_allocMatrixCalls == 0);
    std::free(sub);
    delete task;

    // No matrix: allocate + update first.
    ResetFakes();
    SetIdentityEntityMatrix(100, 200, 300);
    Put<void*>(g_entity.b, 0x18, nullptr);
    task = new Task(4, Entity(), CVector(1, 2, 3), CVector(0, 0, 0),
                    CVector(1, 0, 0), false);
    sub = task->CreateFirstSubTask(Ped());
    assert(sub && g_allocMatrixCalls == 1);
    assert(g_updateMatrixCalls == 1);
    assert(VecNear(task->m_vTarget, 101, 202, 303));
    std::free(sub);
    delete task;

    // Tracking a null entity.
    ResetFakes();
    task = new Task(4, nullptr, CVector(1, 2, 3), CVector(0, 0, 0),
                    CVector(1, 0, 0), false);
    SetPedFlag();
    sub = task->CreateFirstSubTask(Ped());
    assert(sub == nullptr);
    assert((PedFlags() & 0x4000000000ULL) == 0);
    delete task;
}

void TestCreateSubTasks() {
    ResetFakes();
    Task* task = MakeTask(4);
    task->m_pRoute->m_iRouteSize = 1;
    task->m_pRoute->m_routePoints[0] = CVector(3, 4, 0);
    CTask* sub = task->CreateSubTask(203, Ped());
    assert(sub && g_standStillTime == 1000);
    assert(g_standStillRadius == 8.0f);
    std::free(sub);
    sub = task->CreateSubTask(411, Ped());
    assert(sub && g_runAnimType == 411);
    std::free(sub);
    sub = task->CreateSubTask(421, Ped());
    assert(sub && g_runAnimType == 421 && g_runAnimAnim == 135);
    std::free(sub);
    sub = task->CreateSubTask(422, Ped());
    assert(sub && g_timedType == 422 && g_timedAnim == 9);
    assert(g_timedBlend == 4.0f && g_timedSpeed == -4.0f);
    assert(g_timedTime == 1000);
    assert(std::strcmp(g_timedName, "LookAbout") == 0);
    std::free(sub);
    sub = task->CreateSubTask(900, Ped());
    assert(sub && g_goToMoveState == 4 && g_goToRadius == 0.25f);
    assert(VecNear(g_goToTarget, 10, 0, 0));
    std::free(sub);
    sub = task->CreateSubTask(902, Ped()); // heading
    assert(sub && g_headingCalls == 1);
    // dir (0.6,0.8) -> radian fake 6.8, limit fake +1000.
    assert(Near(g_heading, 1006.8f));
    assert(g_headingA == 1.0f && g_headingB == 0.1f);
    std::free(sub);
    sub = task->CreateSubTask(905, Ped()); // follow route
    assert(sub && g_followCalls == 1 && g_followMoveState == 4);
    assert(g_followRoute == task->m_pRoute && g_followArg == 0);
    assert(g_followRadius == 0.75f && g_followRadius2 == 0.75f);
    assert(!g_followFlags[0] && !g_followFlags[1] && g_followFlags[2]);
    std::free(sub);
    assert(task->CreateSubTask(1234, Ped()) == nullptr);

    // CreateNextSubTask switch (902/905 swapped vs CreateSubTask).
    task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
    g_subType = 905;
    SetPedFlag();
    assert(task->CreateNextSubTask(Ped()) == nullptr);
    assert((PedFlags() & 0x4000000000ULL) != 0); // flag kept
    g_subType = 203;
    assert(task->CreateNextSubTask(Ped()) == nullptr);
    assert((PedFlags() & 0x4000000000ULL) == 0);
    g_subType = 902;
    sub = task->CreateNextSubTask(Ped());
    assert(sub && g_followCalls == 2);
    std::free(sub);
    g_subType = 421;
    sub = task->CreateNextSubTask(Ped()); // route incomplete
    assert(sub && g_runTimedCalls == 2);
    std::free(sub);
    task->m_bRouteComplete = 1;
    sub = task->CreateNextSubTask(Ped());
    assert(sub && g_headingCalls == 2);
    std::free(sub);
    task->m_bGivingUp = 1;
    SetPedFlag();
    assert(task->CreateNextSubTask(Ped()) == nullptr);
    assert((PedFlags() & 0x4000000000ULL) == 0);
    delete task;
}

void TestMoveDir() {
    ResetFakes();
    Task* task = MakeTask(4); // target (10,0,0), normal (0,1,0)
    CVector dir;
    task->ComputeMoveDir(*Ped(), dir);
    assert(VecNear(dir, 1, 0, 0));
    task->m_vTarget = CVector(0, 10, 0); // parallel to normal
    task->ComputeMoveDir(*Ped(), dir);
    assert(VecNear(dir, 1, 0, 0)); // matrix right vector
    CVector v(1, 2, 3);
    task->AddNormalToMoveDir(v);
    assert(VecNear(v, 1, 2.35f, 3));
    delete task;
}

void TestComputeRoute() {
    // Direct line to target clear: one point, done.
    ResetFakes();
    std::srand(1);
    Task* task = MakeTask(4);
    g_losQueue = {1, 1};
    task->ComputeRoute(*Ped());
    assert(task->m_iAttempts == 1);
    assert(task->m_pRoute->m_iRouteSize == 1);
    assert(task->m_bRouteComplete == 1);
    assert(g_losStarts.size() == 2);
    assert(Near(g_losStarts[0].z, -0.5f)); // ped z - 0.5
    delete task;

    // Around the corner: end/end2 points, crap route filled.
    ResetFakes();
    std::srand(1);
    task = MakeTask(4);
    g_losQueue = {1, 0, 1, 1, 1};
    task->ComputeRoute(*Ped());
    assert(task->m_pRoute->m_iRouteSize == 2);
    assert(task->m_pCrapRoute->m_iRouteSize == 2);
    assert(task->m_bCrapRouteComplete == 1);
    assert(task->m_bRouteComplete == 1);
    // end2 = end - 2*normal, normal (0,1,0).
    const CVector& p0 = task->m_pRoute->m_routePoints[0];
    const CVector& p1 = task->m_pRoute->m_routePoints[1];
    assert(Near(p1.x, p0.x) && Near(p1.y, p0.y - 2));
    delete task;

    // Head-on: success via end2 still tries the other direction.
    ResetFakes();
    std::srand(1);
    task = MakeTask(4, true);
    g_losQueue = {1, 0, 1, 1, 1, 1, 1};
    task->ComputeRoute(*Ped());
    assert(task->m_pRoute->m_iRouteSize == 3);
    assert(g_losStarts.size() == 7);
    delete task;

    // Blocked on the first attempt: attempts jump to max.
    ResetFakes();
    std::srand(1);
    task = MakeTask(4);
    g_losQueue = {0};
    task->ComputeRoute(*Ped());
    assert(task->m_pRoute->m_iRouteSize == 0);
    assert(task->m_iAttempts == 20);
    assert(task->m_bRouteComplete == 0);
    delete task;

    ResetFakes();
    std::srand(1);
    task = MakeTask(4, true);
    g_losQueue = {0, 0};
    task->ComputeRoute(*Ped());
    assert(task->m_iAttempts == 20);
    assert(g_losStarts.size() == 2);
    delete task;

    // Attempts exhausted: crap route computed and copied.
    ResetFakes();
    std::srand(1);
    task = MakeTask(4);
    task->m_iAttempts = 19;
    task->ComputeRoute(*Ped());
    assert(task->m_iAttempts == 20);
    assert(g_processCalls == 1);
    assert(task->m_pCrapRoute->m_iRouteSize == 1);
    assert(task->m_pRoute->m_iRouteSize == 1);
    assert(task->m_bRouteComplete == 1);
    delete task;

    // Crap route already complete: plain copy, no recompute.
    ResetFakes();
    task = MakeTask(4);
    task->m_iAttempts = 25;
    task->m_bCrapRouteComplete = 1;
    task->m_pCrapRoute->m_iRouteSize = 2;
    task->m_pCrapRoute->m_routePoints[0] = CVector(1, 1, 1);
    task->m_pCrapRoute->m_routePoints[1] = CVector(2, 2, 2);
    task->ComputeRoute(*Ped());
    assert(g_processCalls == 0);
    assert(task->m_pRoute->m_iRouteSize == 2);
    assert(VecNear(task->m_pRoute->m_routePoints[1], 2, 2, 2));
    delete task;
}

void TestComputeCrapRoute() {
    // No hit: point = ped + cross*b + normal*a, z - 0.5.
    ResetFakes();
    Task* task = MakeTask(4); // normal (0,1,0), cross = (1,0,0)
    std::srand(7);
    const float a = std::rand() * (1.0f / 2147483648.0f) + 1.0f;
    const float b =
        std::rand() * (1.0f / 2147483648.0f) * 2.0f - 1.0f;
    std::srand(7);
    task->ComputeCrapRoute(*Ped());
    assert(task->m_pCrapRoute->m_iRouteSize == 1);
    assert(task->m_bCrapRouteComplete == 1);
    assert(VecNear(task->m_pCrapRoute->m_routePoints[0], b, a, -0.5f));
    delete task;

    // Hit far away: point pulled back 0.35 from the hit.
    ResetFakes();
    task = MakeTask(4);
    g_processHit = true;
    g_hitPos = CVector(0, 2, -0.5f);
    std::srand(7);
    task->ComputeCrapRoute(*Ped());
    assert(task->m_pCrapRoute->m_iRouteSize == 1);
    assert(VecNear(task->m_pCrapRoute->m_routePoints[0], 0, 1.65f,
                   -0.5f));
    delete task;

    // Hit too close: nothing added, stays incomplete.
    ResetFakes();
    task = MakeTask(4);
    g_processHit = true;
    g_hitPos = CVector(0, 0.2f, -0.5f);
    std::srand(7);
    task->ComputeCrapRoute(*Ped());
    assert(task->m_pCrapRoute->m_iRouteSize == 0);
    assert(task->m_bCrapRouteComplete == 0);
    delete task;
}

void TestControl() {
    ResetFakes();
    Task* task = MakeTask(4);
    task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
    task->m_bGivingUp = 1;
    assert(task->ControlSubTask(Ped()) == task->m_pSubTask);
    delete task;

    // Route incomplete: ComputeRoute runs, subtask returned.
    ResetFakes();
    std::srand(1);
    task = MakeTask(4);
    task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
    g_subType = 900;
    g_losQueue = {1, 1};
    CTask* sub = task->ControlSubTask(Ped());
    assert(sub == task->m_pSubTask);
    assert(task->m_bRouteComplete == 1);
    delete task;

    // Route complete, task not set, abort ok, empty route.
    ResetFakes();
    task = MakeTask(4);
    task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
    task->m_bRouteComplete = 1;
    sub = task->ControlSubTask(Ped());
    assert(sub && g_runAnimType == 411);
    assert(task->m_bRouteTaskHasBeenSet == 1);
    assert(task->m_bGivingUp == 1);
    std::free(sub);
    delete task;

    // Same with points: follow route.
    ResetFakes();
    task = MakeTask(4);
    task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
    task->m_bRouteComplete = 1;
    task->m_pRoute->m_iRouteSize = 1;
    sub = task->ControlSubTask(Ped());
    assert(sub && g_followCalls == 1);
    assert(task->m_bGivingUp == 0);
    std::free(sub);
    delete task;

    // Stuck on the follow task: hit wall and give up.
    ResetFakes();
    task = MakeTask(4);
    task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
    task->m_bRouteComplete = 1;
    task->m_bRouteTaskHasBeenSet = 1;
    g_subType = 905;
    Put<int32>(g_intel.b, 0x414, 31); // > stuckCounter (30)
    sub = task->ControlSubTask(Ped());
    assert(sub && g_runAnimType == 411);
    assert(task->m_bGivingUp == 1);
    std::free(sub);
    delete task;

    ResetFakes();
    task = MakeTask(4);
    task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
    task->m_bRouteComplete = 1;
    task->m_bRouteTaskHasBeenSet = 1;
    g_subType = 905;
    Put<int32>(g_intel.b, 0x414, 30);
    sub = task->ControlSubTask(Ped());
    assert(sub == task->m_pSubTask);
    delete task;

    // Tracking: entity moved too far / gone.
    ResetFakes();
    SetIdentityEntityMatrix(100, 0, 0);
    task = new Task(4, Entity(), CVector(0, 0, 0), CVector(0, 0, 0),
                    CVector(1, 0, 0), false);
    task->m_vTarget = CVector(0, 0, 0);
    task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
    sub = task->ControlSubTask(Ped());
    assert(sub && g_standStillCalls == 1);
    assert(task->m_bGivingUp == 1);
    assert(VecNear(task->m_vTarget, 0, 0, 0)); // not updated
    std::free(sub);
    delete task;

    ResetFakes();
    task = new Task(4, nullptr, CVector(0, 0, 0), CVector(0, 0, 0),
                    CVector(1, 0, 0), false);
    sub = task->ControlSubTask(Ped());
    assert(sub && g_standStillCalls == 1 && task->m_bGivingUp == 1);
    std::free(sub);
    delete task;
}

void TestSerializeRoundTrip() {
    ResetFakes();
    Task* task = MakeTask(6, true);
    task->m_OffsetVector = CVector(7, 8, 9);
    task->Serialize();
    assert(g_serializeErrors == 0);
    // 4 type + 4 ref + 1 move + 4*12 vectors + 1 head-on.
    assert(g_save.size() == 4 + 4 + 1 + 48 + 1);
    // CreateTask does not consume the task type (caller does).
    g_load.assign(g_save.begin() + 4, g_save.end());
    g_save.clear();
    CTask* created = Task::CreateTask();
    Task* round = static_cast<Task*>(created);
    assert(round->m_iMoveState == 6);
    assert(round->m_bIsHeadOnCollision == 1);
    assert(round->m_bTrackingEntity == 0);
    assert(VecNear(round->m_vTarget, 10, 0, 0));
    assert(VecNear(round->m_vPos, 1, 2, 3));
    assert(VecNear(round->m_vNormal, 0, 1, 0));
    delete round;
    delete task;

    // Tracking a ped entity: ref round-trips through GetPed.
    ResetFakes();
    Put<uint8>(g_entity.b, 0x5A, 3);
    task = new Task(4, Entity(), CVector(1, 2, 3), CVector(4, 5, 6),
                    CVector(1, 0, 0), false);
    task->m_vTarget = CVector(9, 9, 9);
    task->Serialize();
    g_load.assign(g_save.begin() + 4, g_save.end());
    g_save.clear();
    g_getPedResult = g_entity.b;
    created = Task::CreateTask();
    round = static_cast<Task*>(created);
    assert(g_getPedRef == 4242);
    assert(round->m_bTrackingEntity == 1);
    assert(round->m_TargetEntity == Entity());
    assert(VecNear(round->m_OffsetVector, 1, 2, 3));
    assert(VecNear(round->m_vPos, 4, 5, 6));
    delete round;
    delete task;

    // Non-ped entity serialises as ref -1.
    ResetFakes();
    Put<uint8>(g_entity.b, 0x5A, 1);
    task = new Task(4, Entity(), CVector(1, 2, 3), CVector(4, 5, 6),
                    CVector(1, 0, 0), false);
    task->Serialize();
    int32 ref = -99;
    std::memcpy(&ref, g_save.data() + 4, 4);
    assert(ref == -1);
    delete task;

    // With data fences.
    ResetFakes();
    useDataFence = 1;
    task = MakeTask(4);
    task->Serialize();
    assert(g_fenceCalls == 8);
    g_load.assign(g_save.begin() + 6, g_save.end()); // fence+type
    g_save.clear();
    created = Task::CreateTask();
    assert(created && g_loadPos == g_load.size());
    delete static_cast<Task*>(created);
    delete task;
    useDataFence = 0;
}

} // namespace

int main() {
    TestCtorCloneDtor();
    TestAbortAndFirst();
    TestCreateSubTasks();
    TestMoveDir();
    TestComputeRoute();
    TestComputeCrapRoute();
    TestControl();
    TestSerializeRoundTrip();
    std::printf("test_task_complex_walk_round_building_attempt: "
                "all passed\n");
    return 0;
}
