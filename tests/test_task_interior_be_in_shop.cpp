// Host tests for CTaskInteriorBeInShop
// (source/game/Task/TaskInteriorBeInShop.cpp). Recording fakes
// for every external; stubs for already-reversed symbols are
// weak (attribute in front of the out-of-line definition),
// base / not-yet-reversed ones with weak inert stubs in
// collision_stubs.cpp are strong. No libc/libm/std:: stubs and
// no vtable/typeinfo stub for this class (only the base
// CTaskComplexWander typeinfo, the pattern of the other task
// tests); the inline event's weak vtable reference resolves
// to null here, so its vptr is never asserted. rand/srand are
// the real libc ones, seeded per case.
// Reversed != verified: these tests pin the behaviour read
// from the disassembly, not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>
#include <new>

#include "game/Task/TaskInteriorBeInShop.h"

#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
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

Raw g_ped, g_matrix, g_intel, g_group, g_interior, g_info,
    g_info2, g_taskBuf;
int g_wanderCtorCalls = 0, g_wanderDtorCalls = 0;
int32 g_ctorMove = -1;
uint8 g_ctorDir = 0xFF;
bool g_ctorSensibly = false;
float g_ctorRadius = 0.0f;
std::size_t g_allocSize = 0;
int g_allocCount = 0, g_freeCount = 0;
// Scripted FindClosestInteriorInfo result.
uint8 g_findRet = 1;
void* g_findInfo = nullptr;
void* g_findInterior = nullptr;
int g_findCalls = 0;
void* g_findGroup = nullptr;
int32 g_findType = 0;
CVector g_findPos(0, 0, 0);
float g_findDist = 0.0f;
// Recorded LookAt call.
int g_lookCalls = 0;
void* g_lookManager = nullptr;
const char* g_lookName = nullptr;
void* g_lookPed = nullptr;
void* g_lookEntity = nullptr;
int32 g_lookA = 0, g_lookB = 0, g_lookE = 0, g_lookF = 0;
void* g_lookPos = nullptr;
uint8 g_lookC = 0, g_lookG = 0;
float g_lookD = 0.0f;
// Recorded event construction/addition.
int g_eventCtorCalls = 0, g_eventDtorCalls = 0, g_addCalls = 0;
void* g_addGroup = nullptr;
bool g_addPersistent = true;
alignas(8) char g_eventCopy[0x28];

extern "C" {
__attribute__((weak)) char wanderTypeInfo[32]
    asm("_ZTI18CTaskComplexWander");
__attribute__((weak)) char ikChainManStub[16] asm("g_ikChainMan");
} // extern "C"

void Reset() {
    for (Raw* r : {&g_ped, &g_matrix, &g_intel, &g_group,
                   &g_interior, &g_info, &g_info2, &g_taskBuf})
        std::memset(r->b, 0, sizeof(r->b));
    std::memset(g_eventCopy, 0, sizeof(g_eventCopy));
    g_wanderCtorCalls = g_wanderDtorCalls = 0;
    g_ctorMove = -1;
    g_ctorDir = 0xFF;
    g_ctorSensibly = false;
    g_ctorRadius = 0.0f;
    g_allocSize = 0;
    g_allocCount = g_freeCount = 0;
    g_findRet = 1;
    g_findInfo = g_info.b;
    g_findInterior = g_interior.b;
    g_findCalls = 0;
    g_findGroup = nullptr;
    g_findType = 0;
    g_findPos = CVector(0, 0, 0);
    g_findDist = 0.0f;
    g_lookCalls = 0;
    g_lookManager = g_lookPed = g_lookEntity = g_lookPos = nullptr;
    g_lookName = nullptr;
    g_eventCtorCalls = g_eventDtorCalls = g_addCalls = 0;
    g_addGroup = nullptr;
    g_addPersistent = true;
    Put<void*>(g_ped.b, 0x18, g_matrix.b);
    Put<CVector>(g_matrix.b, 0x30, CVector(1.5f, -2.5f, 3.5f));
    Put<CVector>(g_ped.b, 0x8, CVector(9.0f, 8.0f, 7.0f));
    Put<void*>(g_ped.b, 0x538, g_intel.b);
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
InteriorGroup_c* Group() {
    return reinterpret_cast<InteriorGroup_c*>(g_group.b);
}
CTaskInteriorBeInShop* MakeTask() {
    std::srand(12345);
    auto* task = ::new (g_taskBuf.b) CTaskInteriorBeInShop(Group());
    g_wanderCtorCalls = 0;
    return task;
}
// First percent roll for a seed, computed the original way.
int PercentOf(int seed) {
    std::srand(seed);
    return static_cast<int32>(
        static_cast<float>(std::rand() & 0xFFFF) *
        1.52587890625e-05f * 100.0f);
}
int SeedForPercent(bool atLeast, int threshold) {
    for (int seed = 1; seed < 100000; ++seed) {
        const int roll = PercentOf(seed);
        if (atLeast ? roll >= threshold : roll < threshold)
            return seed;
    }
    CHECK(false);
    return 0;
}
void CheckEventPosted() {
    CHECK(g_addCalls == 1);
    CHECK(g_addGroup == g_intel.b + 0xC8);
    CHECK(g_addPersistent == false);
    CHECK(g_eventCtorCalls == 1 && g_eventDtorCalls == 1);
    CHECK(Get<void*>(g_eventCopy, 0x10) == g_interior.b);
    CHECK(Get<void*>(g_eventCopy, 0x18) == g_info.b);
    CHECK(Get<int32>(g_eventCopy, 0x20) == 0);
    CHECK(Get<uint8>(g_eventCopy, 0x24) == 0);
    // Pad bytes untouched by the inline construction (the fake
    // CEvent ctor filled the buffer with 0xAA).
    CHECK(Get<uint8>(g_eventCopy, 0x25) == 0xAA);
    CHECK(Get<uint8>(g_eventCopy, 0x27) == 0xAA);
}
} // namespace

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void StubWanderCtor(void* self,
                                          int32 moveState,
                                          uint8 dir, bool sensibly,
                                          float radius)
    asm("_ZN18CTaskComplexWanderC2Eihbf");
__attribute__((weak)) void StubWanderCtor(void* self,
                                          int32 moveState,
                                          uint8 dir, bool sensibly,
                                          float radius) {
    ++g_wanderCtorCalls;
    g_ctorMove = moveState;
    g_ctorDir = dir;
    g_ctorSensibly = sensibly;
    g_ctorRadius = radius;
    Put<void*>(self, 0x10, nullptr);
    Put<int32>(self, 0x18, moveState);
    Put<uint8>(self, 0x1C, dir);
    Put<float>(self, 0x20, radius);
    Put<uint8>(self, 0x30, sensibly ? 1 : 0);
}
__attribute__((weak)) void StubWanderDtor(void*)
    asm("_ZN18CTaskComplexWanderD2Ev");
__attribute__((weak)) void StubWanderDtor(void*) {
    ++g_wanderDtorCalls;
}
__attribute__((weak)) void* StubWanderNext(void*, void*)
    asm("_ZN18CTaskComplexWander17CreateNextSubTaskEP4CPed");
__attribute__((weak)) void* StubWanderNext(void*, void*) {
    return nullptr;
}
__attribute__((weak)) void* StubWanderFirst(void*, void*)
    asm("_ZN18CTaskComplexWander18CreateFirstSubTaskEP4CPed");
__attribute__((weak)) void* StubWanderFirst(void*, void*) {
    return nullptr;
}
__attribute__((weak)) void* StubWanderControl(void*, void*)
    asm("_ZN18CTaskComplexWander14ControlSubTaskEP4CPed");
__attribute__((weak)) void* StubWanderControl(void*, void*) {
    return nullptr;
}
__attribute__((weak)) void StubUpdateDir(void*, const void*)
    asm("_ZN18CTaskComplexWander9UpdateDirEPK4CPed");
__attribute__((weak)) void StubUpdateDir(void*, const void*) {}
__attribute__((weak)) void StubUpdatePath(void*, const void*,
                                         uint8, void*, void*,
                                         uint8&)
    asm("_ZN18CTaskComplexWander15UpdatePathNodesEPK4CPedhR12CNodeAddressS4_Rh");
__attribute__((weak)) void StubUpdatePath(void*, const void*,
                                         uint8, void*, void*,
                                         uint8&) {}
__attribute__((weak)) void* StubTaskNew(std::size_t size)
    asm("_ZN5CTasknwEm");
__attribute__((weak)) void* StubTaskNew(std::size_t size) {
    g_allocSize = size;
    ++g_allocCount;
    return std::malloc(size);
}
__attribute__((weak)) void StubTaskDelete(void* p)
    asm("_ZN5CTaskdlEPv");
__attribute__((weak)) void StubTaskDelete(void* p) {
    ++g_freeCount;
    std::free(p);
}
__attribute__((weak)) void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
__attribute__((weak)) void StubStopTimer(void*, const void*) {}
__attribute__((weak)) void StubSerialize(void*)
    asm("_ZN5CTask9SerializeEv");
__attribute__((weak)) void StubSerialize(void*) {}
__attribute__((weak)) void StubLookAt(void* manager,
                                      const char* name, void* ped,
                                      void* entity, int32 a,
                                      int32 b, void* pos, uint8 c,
                                      float d, int32 e, int32 f,
                                      uint8 g)
    asm("_ZN16IKChainManager_c6LookAtEPcP4CPedP7CEntityiiP5RwV3d"
        "hfiih");
__attribute__((weak)) void StubLookAt(void* manager,
                                      const char* name, void* ped,
                                      void* entity, int32 a,
                                      int32 b, void* pos, uint8 c,
                                      float d, int32 e, int32 f,
                                      uint8 g) {
    ++g_lookCalls;
    g_lookManager = manager;
    g_lookName = name;
    g_lookPed = ped;
    g_lookEntity = entity;
    g_lookA = a;
    g_lookB = b;
    g_lookPos = pos;
    g_lookC = c;
    g_lookD = d;
    g_lookE = e;
    g_lookF = f;
    g_lookG = g;
}
__attribute__((weak)) void StubEventCtor(void* self)
    asm("_ZN6CEventC2Ev");
__attribute__((weak)) void StubEventCtor(void* self) {
    ++g_eventCtorCalls;
    std::memset(self, 0xAA, 0x28);
}
__attribute__((weak)) void StubEventDtor(void*)
    asm("_ZN6CEventD2Ev");
__attribute__((weak)) void StubEventDtor(void*) {
    ++g_eventDtorCalls;
}
__attribute__((weak)) void* StubEventGroupAdd(void* group,
                                              void* event,
                                              bool persistent)
    asm("_ZN11CEventGroup3AddER6CEventb");
__attribute__((weak)) void* StubEventGroupAdd(void* group,
                                              void* event,
                                              bool persistent) {
    ++g_addCalls;
    g_addGroup = group;
    g_addPersistent = persistent;
    std::memcpy(g_eventCopy, event, sizeof(g_eventCopy));
    return nullptr;
}
} // extern "C"

__attribute__((weak)) uint8 StubFindClosest(void* group,
                                            int32 type,
                                            CVector pos,
                                            float maxDist,
                                            InteriorInfo_t** info,
                                            Interior_c** interior,
                                            float* dist)
    asm("_ZN15InteriorGroup_c23FindClosestInteriorInfoEi7CVectorf"
        "PP14InteriorInfo_tPP10Interior_cPf");
__attribute__((weak)) uint8 StubFindClosest(void* group,
                                            int32 type,
                                            CVector pos,
                                            float maxDist,
                                            InteriorInfo_t** info,
                                            Interior_c** interior,
                                            float* dist) {
    ++g_findCalls;
    g_findGroup = group;
    g_findType = type;
    g_findPos = pos;
    g_findDist = maxDist;
    *info = reinterpret_cast<InteriorInfo_t*>(g_findInfo);
    *interior = reinterpret_cast<Interior_c*>(g_findInterior);
    *dist = 1.25f;
    return g_findRet;
}

// --- strong fakes (base not yet reversed) -----------------------
extern "C" {
void* FakeGetSubTask(const void*)
    asm("_ZNK12CTaskComplex10GetSubTaskEv");
void* FakeGetSubTask(const void*) { return nullptr; }
bool FakeIsSimpleTask(const void*)
    asm("_ZNK12CTaskComplex12IsSimpleTaskEv");
bool FakeIsSimpleTask(const void*) { return false; }
bool FakeMakeAbortable(void*, void*, int32, const void*)
    asm("_ZN12CTaskComplex13MakeAbortableEP4CPediPK6CEvent");
bool FakeMakeAbortable(void*, void*, int32, const void*) {
    return false;
}
void FakeSetSubTask(void*, void*)
    asm("_ZN12CTaskComplex10SetSubTaskEP5CTask");
void FakeSetSubTask(void*, void*) {}
} // extern "C"

int main() {
    // Ctor: wander base (4, random dir 0..7, true, 0.2),
    // group stored, curr info null, scanning on.
    Reset();
    std::srand(777);
    const uint8 expectedDir = static_cast<uint8>(static_cast<int32>(
        static_cast<float>(std::rand() & 0xFFFF) *
        1.52587890625e-05f * 8.0f));
    std::srand(777);
    auto* task = ::new (g_taskBuf.b) CTaskInteriorBeInShop(Group());
    CHECK(g_wanderCtorCalls == 1);
    CHECK(g_ctorMove == 4);
    CHECK(g_ctorDir == expectedDir);
    CHECK(g_ctorDir < 8);
    CHECK(g_ctorSensibly == true);
    CHECK(g_ctorRadius == 0.2f);
    CHECK(task->m_pInteriorGroup == Group());
    CHECK(task->m_currInteriorInfo == nullptr);
    CHECK(task->m_scanForStuff == 1);
    CHECK(task->GetTaskType() == 1404);
    CHECK(task->GetWanderType() == 5);
    task->~CTaskInteriorBeInShop();
    CHECK(g_wanderDtorCalls == 1);

    // Clone: 0x50 allocation, only the group copied; curr
    // info and scan flag reset even when set/cleared.
    Reset();
    task = MakeTask();
    task->m_currInteriorInfo =
        reinterpret_cast<InteriorInfo_t*>(g_info.b);
    task->m_scanForStuff = 0;
    auto* clone =
        static_cast<CTaskInteriorBeInShop*>(task->Clone());
    CHECK(g_allocCount == 1 && g_allocSize == 0x50);
    CHECK(g_wanderCtorCalls == 1);
    CHECK(clone->m_pInteriorGroup == Group());
    CHECK(clone->m_currInteriorInfo == nullptr);
    CHECK(clone->m_scanForStuff == 1);
    delete clone;
    CHECK(g_freeCount == 1);
    task->~CTaskInteriorBeInShop();

    // Scan off: no search at all.
    Reset();
    task = MakeTask();
    task->m_scanForStuff = 0;
    task->ScanForStuff(Ped());
    CHECK(g_findCalls == 0);
    task->~CTaskInteriorBeInShop();

    // Search fails: curr info untouched, nothing posted.
    Reset();
    task = MakeTask();
    task->m_currInteriorInfo =
        reinterpret_cast<InteriorInfo_t*>(g_info2.b);
    g_findRet = 0;
    task->ScanForStuff(Ped());
    CHECK(g_findCalls == 1);
    CHECK(g_findGroup == g_group.b);
    CHECK(g_findType == -1);
    CHECK(g_findDist == 2.0f);
    CHECK(g_findPos.x == 1.5f && g_findPos.y == -2.5f &&
          g_findPos.z == 3.5f); // matrix position
    CHECK(task->m_currInteriorInfo ==
          reinterpret_cast<InteriorInfo_t*>(g_info2.b));
    CHECK(g_addCalls == 0 && g_lookCalls == 0);
    task->~CTaskInteriorBeInShop();

    // No matrix: ped position at +0x08 is used. Same info as
    // current: no roll, no event/look, curr unchanged.
    Reset();
    task = MakeTask();
    Put<void*>(g_ped.b, 0x18, nullptr);
    Put<uint8>(g_info.b, 0x0, 8);
    task->m_currInteriorInfo =
        reinterpret_cast<InteriorInfo_t*>(g_info.b);
    task->ScanForStuff(Ped());
    CHECK(g_findPos.x == 9.0f && g_findPos.y == 8.0f &&
          g_findPos.z == 7.0f);
    CHECK(g_addCalls == 0 && g_lookCalls == 0);
    CHECK(task->m_scanForStuff == 1);
    task->~CTaskInteriorBeInShop();

    // Other type: only curr info updates.
    Reset();
    task = MakeTask();
    Put<uint8>(g_info.b, 0x0, 3);
    task->ScanForStuff(Ped());
    CHECK(task->m_currInteriorInfo ==
          reinterpret_cast<InteriorInfo_t*>(g_info.b));
    CHECK(g_addCalls == 0 && g_lookCalls == 0);
    CHECK(task->m_scanForStuff == 1);
    task->~CTaskInteriorBeInShop();

    // Type 8, roll < 51: IK LookAt with the original values.
    Reset();
    task = MakeTask();
    Put<uint8>(g_info.b, 0x0, 8);
    std::srand(SeedForPercent(false, 51));
    task->ScanForStuff(Ped());
    CHECK(g_lookCalls == 1);
    CHECK(g_lookManager == ikChainManStub);
    CHECK(std::strcmp(g_lookName, "TaskBeInShop") == 0);
    CHECK(g_lookPed == g_ped.b);
    CHECK(g_lookEntity == nullptr);
    CHECK(g_lookA == 3000 && g_lookB == -1);
    CHECK(g_lookPos == g_info.b + 0x4);
    CHECK(g_lookC == 1 && g_lookD == 0.25f);
    CHECK(g_lookE == 500 && g_lookF == 3 && g_lookG == 0);
    CHECK(g_addCalls == 0);
    CHECK(task->m_scanForStuff == 1);
    CHECK(task->m_currInteriorInfo ==
          reinterpret_cast<InteriorInfo_t*>(g_info.b));
    task->~CTaskInteriorBeInShop();

    // Type 8, roll >= 51: event posted, scanning stays on.
    Reset();
    task = MakeTask();
    Put<uint8>(g_info.b, 0x0, 8);
    std::srand(SeedForPercent(true, 51));
    task->ScanForStuff(Ped());
    CHECK(g_lookCalls == 0);
    CheckEventPosted();
    CHECK(task->m_scanForStuff == 1);
    CHECK(task->m_currInteriorInfo ==
          reinterpret_cast<InteriorInfo_t*>(g_info.b));
    task->~CTaskInteriorBeInShop();

    // Type 9, roll < 81: nothing but the curr update.
    Reset();
    task = MakeTask();
    Put<uint8>(g_info.b, 0x0, 9);
    std::srand(SeedForPercent(false, 81));
    task->ScanForStuff(Ped());
    CHECK(g_addCalls == 0 && g_lookCalls == 0);
    CHECK(task->m_scanForStuff == 1);
    CHECK(task->m_currInteriorInfo ==
          reinterpret_cast<InteriorInfo_t*>(g_info.b));
    task->~CTaskInteriorBeInShop();

    // Type 9, roll >= 81: event posted, scanning switched off.
    Reset();
    task = MakeTask();
    Put<uint8>(g_info.b, 0x0, 9);
    std::srand(SeedForPercent(true, 81));
    task->ScanForStuff(Ped());
    CHECK(g_lookCalls == 0);
    CheckEventPosted();
    CHECK(task->m_scanForStuff == 0);
    CHECK(task->m_currInteriorInfo ==
          reinterpret_cast<InteriorInfo_t*>(g_info.b));
    task->~CTaskInteriorBeInShop();

    std::printf("test_task_interior_be_in_shop: OK\n");
    return 0;
}
