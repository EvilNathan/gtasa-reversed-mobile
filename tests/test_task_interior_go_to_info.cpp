// Host tests for CTaskInteriorGoToInfo
// (source/game/Task/TaskInteriorGoToInfo.cpp). Recording
// fakes for every external; stubs for already-reversed
// symbols are weak (attribute in front of the out-of-line
// definition), base / not-yet-reversed ones with weak inert
// stubs in collision_stubs.cpp are strong. No libc/libm/std::
// stubs and no vtable/typeinfo stub for this class (only the
// base CTaskComplex typeinfo, the pattern of the other task
// tests); vptr is never asserted. Reversed != verified:
// these tests pin the behaviour read from the disassembly,
// not device behaviour.
#undef NDEBUG
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>
#include <vector>

#include "game/Task/TaskInteriorGoToInfo.h"

#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::fprintf(stderr, "CHECK failed %s:%d: %s\n", __FILE__,  \
                         __LINE__, #cond);                              \
            std::abort();                                               \
        }                                                               \
    } while (0)

namespace {
struct Raw {
    alignas(8) char b[0x800];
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

Raw g_ped, g_matrix, g_info, g_interior, g_pedInterior, g_nodes;
std::vector<std::size_t> g_allocSizes;
int g_deleteCalls = 0, g_complexCtorCalls = 0,
    g_complexDtorCalls = 0;
int g_followCalls = 0, g_followMove = -1, g_followTime = 0;
bool g_followKeep = true, g_followBlend = false;
float g_followTarget[3] = {}, g_followRadius = 0,
      g_followSlow = 0, g_followThresh = 0;
void* g_followSelf = nullptr;
int g_goToCalls = 0, g_goToMove = -1;
bool g_goToA = true, g_goToB = true;
float g_goToTarget[3] = {}, g_goToRadius = 0;
void* g_goToSelf = nullptr;
int g_achieveCalls = 0;
float g_achieveArgs[3] = {};
void* g_achieveSelf = nullptr;
int g_getInteriorCalls = 0;
void *g_getInteriorSelf = nullptr, *g_getInteriorPed = nullptr,
     *g_getInteriorResult = nullptr;
int g_radianCalls = 0;
float g_radianArgs[4] = {}, g_radianResult = 0.5f;
int g_limitCalls = 0;
float g_limitArg = 0;
int g_rotateCalls = 0;
void* g_rotateSelf = nullptr;
float g_rotateArg = 0;

// Fake subtask: vtable slot 5 (GetTaskType); the type sequence
// at +0x10/+0x14 lets a test prove the double call.
void* g_fakeVtable[16] = {};
int g_typeCalls = 0;
int32 FakeGetTaskType(const void* self) {
    const int32 type = Get<int32>(self, 0x10 + 4 * g_typeCalls);
    ++g_typeCalls;
    return type;
}
Raw g_fakeSub;
CTask* MakeFake(int32 type1, int32 type2) {
    std::memset(g_fakeSub.b, 0, sizeof(g_fakeSub.b));
    Put<void*>(g_fakeSub.b, 0, g_fakeVtable);
    Put<int32>(g_fakeSub.b, 0x10, type1);
    Put<int32>(g_fakeSub.b, 0x14, type2);
    return reinterpret_cast<CTask*>(g_fakeSub.b);
}

void ResetFakes() {
    g_allocSizes.clear();
    g_deleteCalls = g_complexCtorCalls = g_complexDtorCalls = 0;
    g_followCalls = g_goToCalls = g_achieveCalls = 0;
    g_followSelf = g_goToSelf = g_achieveSelf = nullptr;
    g_getInteriorCalls = 0;
    g_getInteriorSelf = g_getInteriorPed = nullptr;
    g_getInteriorResult = g_interior.b;
    g_radianCalls = g_limitCalls = g_rotateCalls = 0;
    g_radianResult = 0.5f;
    g_typeCalls = 0;
    for (Raw* r : {&g_ped, &g_matrix, &g_info, &g_interior,
                   &g_pedInterior, &g_nodes})
        std::memset(r->b, 0, sizeof(r->b));
    // info->pos (1, 2, 3), info->dir (0.25, -0.5, 9).
    Put<float>(g_info.b, 0x4, 1.0f);
    Put<float>(g_info.b, 0x8, 2.0f);
    Put<float>(g_info.b, 0xC, 3.0f);
    Put<float>(g_info.b, 0x10, 0.25f);
    Put<float>(g_info.b, 0x14, -0.5f);
    Put<float>(g_info.b, 0x18, 9.0f);
    g_fakeVtable[5] = reinterpret_cast<void*>(&FakeGetTaskType);
}
using Task = CTaskInteriorGoToInfo;
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
InteriorInfo_t* Info() {
    return reinterpret_cast<InteriorInfo_t*>(g_info.b);
}
Interior_c* Interior() {
    return reinterpret_cast<Interior_c*>(g_interior.b);
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
// Weak inert in collision_stubs.cpp: strong here.
char interiorMan[64] asm("g_interiorMan");
alignas(16) char thePathsStorage[0x2000] asm("ThePaths");
char taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");
// Already-reversed statics: weak, with the original values.
__attribute__((weak)) float stubSlowDown
    asm("_ZN27CTaskComplexFollowNodeRoute"
        "20ms_fSlowDownDistanceE") = 3.0f;
__attribute__((weak)) float stubThreshold
    asm("_ZN27CTaskComplexFollowNodeRoute"
        "35ms_fFollowNodeThresholdHeightChangeE") = 2.0f;
__attribute__((weak)) float stubHeadingRate
    asm("_ZN25CTaskSimpleAchieveHeading"
        "25ms_fHeadingChangeRateFracE") = 0.5f;
__attribute__((weak)) float stubHeadingTol
    asm("_ZN25CTaskSimpleAchieveHeading"
        "20ms_fHeadingToleranceE") = 0.2f;
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void* StubTaskNew(std::size_t size)
    asm("_ZN5CTasknwEm");
__attribute__((weak)) void* StubTaskNew(std::size_t size) {
    g_allocSizes.push_back(size);
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size); // poison: untouched bytes visible
    return p;
}
__attribute__((weak)) void StubTaskDelete(void* p)
    asm("_ZN5CTaskdlEPv");
__attribute__((weak)) void StubTaskDelete(void* p) {
    ++g_deleteCalls;
    std::free(p);
}
__attribute__((weak)) void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
__attribute__((weak)) void StubStopTimer(void*, const void*) {}
__attribute__((weak)) void StubSerialize(void*)
    asm("_ZN5CTask9SerializeEv");
__attribute__((weak)) void StubSerialize(void*) {}
__attribute__((weak)) void StubFollowCtor(
    void* self, int32 move, const CVector& target, float radius,
    float slow, float thresh, bool keep, int32 time, bool blend)
    asm("_ZN27CTaskComplexFollowNodeRouteC1EiRK7CVectorfffbib");
__attribute__((weak)) void StubFollowCtor(
    void* self, int32 move, const CVector& target, float radius,
    float slow, float thresh, bool keep, int32 time, bool blend) {
    ++g_followCalls;
    g_followSelf = self;
    g_followMove = move;
    g_followTarget[0] = target.x;
    g_followTarget[1] = target.y;
    g_followTarget[2] = target.z;
    g_followRadius = radius;
    g_followSlow = slow;
    g_followThresh = thresh;
    g_followKeep = keep;
    g_followTime = time;
    g_followBlend = blend;
}
__attribute__((weak)) void StubAchieveCtor(void* self, float a,
                                           float b, float c)
    asm("_ZN25CTaskSimpleAchieveHeadingC1Efff");
__attribute__((weak)) void StubAchieveCtor(void* self, float a,
                                           float b, float c) {
    ++g_achieveCalls;
    g_achieveSelf = self;
    g_achieveArgs[0] = a;
    g_achieveArgs[1] = b;
    g_achieveArgs[2] = c;
}
__attribute__((weak)) void* StubGetPedsInterior(void* self,
                                                void* ped)
    asm("_ZN17InteriorManager_c15GetPedsInteriorEP4CPed");
__attribute__((weak)) void* StubGetPedsInterior(void* self,
                                                void* ped) {
    ++g_getInteriorCalls;
    g_getInteriorSelf = self;
    g_getInteriorPed = ped;
    return g_getInteriorResult;
}
__attribute__((weak)) float StubRadian(float a, float b, float c,
                                       float d)
    asm("_ZN8CGeneral27GetRadianAngleBetweenPointsEffff");
__attribute__((weak)) float StubRadian(float a, float b, float c,
                                       float d) {
    ++g_radianCalls;
    g_radianArgs[0] = a;
    g_radianArgs[1] = b;
    g_radianArgs[2] = c;
    g_radianArgs[3] = d;
    return g_radianResult;
}
__attribute__((weak)) float StubLimit(float angle)
    asm("_ZN8CGeneral16LimitRadianAngleEf");
__attribute__((weak)) float StubLimit(float angle) {
    ++g_limitCalls;
    g_limitArg = angle;
    return angle + 100.0f; // distinguishable from the raw angle
}
__attribute__((weak)) void StubSetRotateZOnly(void* self,
                                              float angle)
    asm("_ZN7CMatrix14SetRotateZOnlyEf");
__attribute__((weak)) void StubSetRotateZOnly(void* self,
                                              float angle) {
    ++g_rotateCalls;
    g_rotateSelf = self;
    g_rotateArg = angle;
}
} // extern "C"

// --- strong stubs (base / not yet reversed) ---------------------
extern "C" {
void StubComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void StubComplexCtor(void* self) {
    ++g_complexCtorCalls;
    Put<void*>(self, 0x8, nullptr);  // m_pParent
    Put<void*>(self, 0x10, nullptr); // m_pSubTask
}
void StubComplexDtor(void*) asm("_ZN12CTaskComplexD2Ev");
void StubComplexDtor(void*) { ++g_complexDtorCalls; }
void* StubGetSubTask(const void* self)
    asm("_ZNK12CTaskComplex10GetSubTaskEv");
void* StubGetSubTask(const void* self) {
    return Get<void*>(self, 0x10);
}
bool StubIsSimple(const void*)
    asm("_ZNK12CTaskComplex12IsSimpleTaskEv");
bool StubIsSimple(const void*) { return false; }
void StubSetSubTask(void* self, void* sub)
    asm("_ZN12CTaskComplex10SetSubTaskEP5CTask");
void StubSetSubTask(void* self, void* sub) {
    Put<void*>(self, 0x10, sub);
}
bool StubMakeAbortable(void*, void*, int32, const void*)
    asm("_ZN12CTaskComplex13MakeAbortableEP4CPediPK6CEvent");
bool StubMakeAbortable(void*, void*, int32, const void*) {
    return true;
}
void StubGoToCtor(void* self, int32 move, const CVector& target,
                  float radius, bool a, bool b)
    asm("_ZN20CTaskSimpleGoToPointC1EiRK7CVectorfbb");
void StubGoToCtor(void* self, int32 move, const CVector& target,
                  float radius, bool a, bool b) {
    ++g_goToCalls;
    g_goToSelf = self;
    g_goToMove = move;
    g_goToTarget[0] = target.x;
    g_goToTarget[1] = target.y;
    g_goToTarget[2] = target.z;
    g_goToRadius = radius;
    g_goToA = a;
    g_goToB = b;
}
} // extern "C"

int main() {
    // Ctor / Clone / GetTaskType / untouched padding / dtor.
    ResetFakes();
    {
        Task* task = new Task(Info(), Interior(), 1);
        CHECK(task->GetTaskType() == 1401);
        CHECK(task->m_pInteriorInfo == Info() &&
              task->m_pInterior == Interior() &&
              task->m_doInstantly == 1 &&
              task->m_pSubTask == nullptr);
        for (int i = 0x29; i < 0x30; ++i)
            CHECK(Get<uint8>(task, i) == 0xAB);
        CHECK(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x30);
        Task* clone = static_cast<Task*>(task->Clone());
        CHECK(clone->m_pInteriorInfo == Info() &&
              clone->m_pInterior == Interior() &&
              clone->m_doInstantly == 1 &&
              clone->m_pSubTask == nullptr);
        CHECK(Get<uint8>(clone, 0x29) == 0xAB);
        delete clone;
        CHECK(g_deleteCalls == 1 && g_complexDtorCalls == 1);
        delete task;
        CHECK(g_deleteCalls == 2 && g_complexDtorCalls == 2);
    }

    // ControlSubTask: subtask, or nullptr without info.
    ResetFakes();
    {
        Task task(Info(), Interior(), 0);
        task.m_pSubTask = MakeFake(900, 900);
        CHECK(task.ControlSubTask(Ped()) == task.m_pSubTask);
        Task noInfo(nullptr, Interior(), 0);
        noInfo.m_pSubTask = task.m_pSubTask;
        CHECK(noInfo.ControlSubTask(Ped()) == nullptr);
        CHECK(noInfo.CreateFirstSubTask(Ped()) == nullptr);
        CHECK(noInfo.CreateNextSubTask(Ped()) == nullptr);
        CHECK(g_typeCalls == 0 && g_getInteriorCalls == 0);
    }

    // Instant teleport with a matrix: pos to matrix+0x30,
    // heading to ped+0x6C4/+0x6C8 and SetRotateZOnly, but
    // ped+0x14 untouched (quirk); returns nullptr.
    ResetFakes();
    {
        Put<void*>(g_ped.b, 0x18, g_matrix.b);
        Put<float>(g_ped.b, 0x14, 77.0f);
        Task task(Info(), Interior(), 1);
        CHECK(task.CreateFirstSubTask(Ped()) == nullptr);
        CHECK(Get<float>(g_matrix.b, 0x30) == 1.0f &&
              Get<float>(g_matrix.b, 0x34) == 2.0f &&
              Get<float>(g_matrix.b, 0x38) == 3.0f);
        CHECK(g_radianCalls == 1 && g_radianArgs[0] == 0.25f &&
              g_radianArgs[1] == -0.5f && g_radianArgs[2] == 0.0f &&
              g_radianArgs[3] == 0.0f);
        CHECK(g_limitCalls == 1 && g_limitArg == 0.5f);
        CHECK(Get<float>(g_ped.b, 0x6C4) == 100.5f &&
              Get<float>(g_ped.b, 0x6C8) == 100.5f);
        CHECK(Get<float>(g_ped.b, 0x14) == 77.0f);
        CHECK(g_rotateCalls == 1 && g_rotateSelf == g_matrix.b &&
              g_rotateArg == 100.5f);
        CHECK(g_getInteriorCalls == 0 && g_allocSizes.empty());
    }

    // Instant teleport without a matrix: pos to ped+0x08,
    // heading also to ped+0x14, no SetRotateZOnly.
    ResetFakes();
    {
        Task task(Info(), Interior(), 1);
        CHECK(task.CreateFirstSubTask(Ped()) == nullptr);
        CHECK(Get<float>(g_ped.b, 0x8) == 1.0f &&
              Get<float>(g_ped.b, 0xC) == 2.0f &&
              Get<float>(g_ped.b, 0x10) == 3.0f);
        CHECK(Get<float>(g_ped.b, 0x14) == 100.5f &&
              Get<float>(g_ped.b, 0x6C4) == 100.5f &&
              Get<float>(g_ped.b, 0x6C8) == 100.5f);
        CHECK(g_rotateCalls == 0);
    }

    // Already in m_pInterior: GoToPoint(4, info->pos, 0.2,
    // false, false), alloc 0x38.
    ResetFakes();
    {
        Task task(Info(), Interior(), 0);
        CTask* sub = task.CreateFirstSubTask(Ped());
        CHECK(sub != nullptr && sub == g_goToSelf);
        CHECK(g_getInteriorCalls == 1 &&
              g_getInteriorSelf == interiorMan &&
              g_getInteriorPed == g_ped.b);
        CHECK(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x38);
        CHECK(g_goToCalls == 1 && g_goToMove == 4 &&
              g_goToTarget[0] == 1.0f && g_goToTarget[1] == 2.0f &&
              g_goToTarget[2] == 3.0f && g_goToRadius == 0.2f &&
              !g_goToA && !g_goToB);
        std::free(sub);
    }

    // Other interior: FollowNodeRoute to m_pInterior's door
    // node (region 2, index 3, coors * 0.125), m_startNode
    // copied from the ped's interior (quirk), alloc 0x78.
    ResetFakes();
    {
        g_getInteriorResult = g_pedInterior.b;
        Put<uint32>(g_interior.b, 0x418, (3u << 16) | 2u);
        Put<uint32>(g_pedInterior.b, 0x418, 0x12345678u);
        std::memset(thePathsStorage, 0, sizeof(thePathsStorage));
        Put<void*>(thePathsStorage, 0x1008 + 2 * 8, g_nodes.b);
        Put<int16>(g_nodes.b, 3 * 0x28 + 0x10, 16);
        Put<int16>(g_nodes.b, 3 * 0x28 + 0x12, -8);
        Put<int16>(g_nodes.b, 3 * 0x28 + 0x14, 4);
        Task task(Info(), Interior(), 0);
        CTask* sub = task.CreateFirstSubTask(Ped());
        CHECK(sub != nullptr && sub == g_followSelf);
        CHECK(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x78);
        CHECK(g_followCalls == 1 && g_followMove == 4 &&
              g_followTarget[0] == 2.0f &&
              g_followTarget[1] == -1.0f &&
              g_followTarget[2] == 0.5f &&
              g_followRadius == 0.2f && g_followSlow == 3.0f &&
              g_followThresh == 2.0f && !g_followKeep &&
              g_followTime == -1 && g_followBlend);
        CHECK(Get<uint32>(sub, 0x34) == 0x12345678u);
        std::free(sub);
    }

    // CreateNextSubTask, wrong subtask type: GetTaskType
    // called twice (quirk), nullptr, nothing created.
    ResetFakes();
    {
        Task task(Info(), Interior(), 0);
        task.m_pSubTask = MakeFake(123, 456);
        CHECK(task.CreateNextSubTask(Ped()) == nullptr);
        CHECK(g_typeCalls == 2 && g_allocSizes.empty());
    }

    // Double-call quirk: first type not 906, second 900
    // proceeds; near in xy (z far, ignored) -> AchieveHeading.
    ResetFakes();
    {
        Put<float>(g_ped.b, 0x8, 1.125f);
        Put<float>(g_ped.b, 0xC, 2.0f);
        Put<float>(g_ped.b, 0x10, 999.0f);
        Task task(Info(), Interior(), 0);
        task.m_pSubTask = MakeFake(123, 900);
        CTask* sub = task.CreateNextSubTask(Ped());
        CHECK(g_typeCalls == 2);
        CHECK(sub != nullptr && sub == g_achieveSelf);
        CHECK(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x20);
        CHECK(g_achieveCalls == 1 && g_achieveArgs[0] == 100.5f &&
              g_achieveArgs[1] == 0.5f && g_achieveArgs[2] == 0.2f);
        std::free(sub);
    }

    // 906 subtask: one GetTaskType call; far (matrix pos)
    // -> FollowNodeRoute to info->pos.
    ResetFakes();
    {
        Put<void*>(g_ped.b, 0x18, g_matrix.b);
        Put<float>(g_matrix.b, 0x30, 4.0f);
        Put<float>(g_matrix.b, 0x34, 2.0f);
        Put<float>(g_matrix.b, 0x38, 3.0f);
        Task task(Info(), Interior(), 0);
        task.m_pSubTask = MakeFake(906, 123);
        CTask* sub = task.CreateNextSubTask(Ped());
        CHECK(g_typeCalls == 1);
        CHECK(sub != nullptr && sub == g_followSelf);
        CHECK(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x78);
        CHECK(g_followTarget[0] == 1.0f &&
              g_followTarget[1] == 2.0f &&
              g_followTarget[2] == 3.0f && g_followMove == 4 &&
              g_followRadius == 0.2f && g_followTime == -1 &&
              g_followBlend && !g_followKeep);
        std::free(sub);
    }

    std::printf("test_task_interior_go_to_info OK\n");
    return 0;
}
