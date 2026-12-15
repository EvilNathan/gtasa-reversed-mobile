// Host tests for CTaskComplexInWater
// (source/game/Task/TaskComplexInWater.cpp). Recording fakes
// for every external; stubs for already-reversed symbols are
// weak (attribute in front, out-of-line), the rest are strong
// and live only here. No libc/libm/std:: stubs (malloc/free
// are the real ones); the inline die subtask vtable is a weak
// extern in the .cpp and stays null here. Reversed !=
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

#include "game/Task/TaskComplexInWater.h"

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

Raw g_ped, g_sub, g_matrix, g_climbEnt, g_group, g_leader,
    g_intelligence, g_goTo;
void* g_subVtable[16];
int g_subType = 1304;
int g_subTypeCalls = 0;
int32 FakeSubType(const void*) {
    ++g_subTypeCalls;
    return g_subType;
}

std::vector<std::size_t> g_allocSizes;
int g_taskComplexCtorCalls = 0, g_taskComplexDtorCalls = 0;
int g_swimCtorCalls = 0;
const void* g_swimTargetPos = nullptr;
void* g_swimTargetPed = nullptr;
float g_swimTarget[3] = {};
int g_climbCtorCalls = 0;
void* g_climbEntArg = nullptr;
const void* g_climbPosArg = nullptr;
float g_climbHeading = 0;
uint8 g_climbSurface = 0;
int8 g_climbHeight = 0;
bool g_climbForce = true;
int g_runAnimCtorCalls = 0;
int32 g_runAnimGroup = -1, g_runAnimId = -1;
float g_runAnimBlend = 0;
bool g_runAnimFlag = true;
bool g_isPlayer = false;
int g_isPlayerCalls = 0;
bool g_isSunbather = false;
int g_isSunbatherCalls = 0;
int32 g_sunbatherModel = 0;
void* g_groupResult = nullptr;
int g_getGroupCalls = 0;
void* g_leaderResult = nullptr;
int g_getLeaderCalls = 0;
const void* g_membershipArg = nullptr;
void* g_findResult = nullptr;
int g_findCalls = 0;
const void* g_findIntelligence = nullptr;
int32 g_findType = 0;
int g_fenceCalls = 0, g_serializeErrors = 0;
int32 g_errorExpected = 0, g_errorActual = 0;
std::vector<char> g_save;

void ResetFakes() {
    g_subType = 1304;
    g_subTypeCalls = 0;
    g_allocSizes.clear();
    g_taskComplexCtorCalls = g_taskComplexDtorCalls = 0;
    g_swimCtorCalls = 0;
    g_swimTargetPos = nullptr;
    g_swimTargetPed = nullptr;
    g_swimTarget[0] = g_swimTarget[1] = g_swimTarget[2] = 0;
    g_climbCtorCalls = 0;
    g_climbEntArg = nullptr;
    g_climbPosArg = nullptr;
    g_climbHeading = 0;
    g_climbSurface = 0;
    g_climbHeight = 0;
    g_climbForce = true;
    g_runAnimCtorCalls = 0;
    g_runAnimGroup = g_runAnimId = -1;
    g_runAnimBlend = 0;
    g_runAnimFlag = true;
    g_isPlayer = false;
    g_isPlayerCalls = 0;
    g_isSunbather = false;
    g_isSunbatherCalls = 0;
    g_sunbatherModel = 0;
    g_groupResult = nullptr;
    g_getGroupCalls = 0;
    g_leaderResult = nullptr;
    g_getLeaderCalls = 0;
    g_membershipArg = nullptr;
    g_findResult = nullptr;
    g_findCalls = 0;
    g_findIntelligence = nullptr;
    g_findType = 0;
    g_fenceCalls = g_serializeErrors = 0;
    g_errorExpected = g_errorActual = 0;
    g_save.clear();
    for (Raw* raw : {&g_ped, &g_sub, &g_matrix, &g_climbEnt,
                     &g_group, &g_leader, &g_intelligence, &g_goTo})
        std::memset(raw->b, 0, sizeof(raw->b));
    for (void*& slot : g_subVtable)
        slot = nullptr;
    g_subVtable[5] = reinterpret_cast<void*>(&FakeSubType);
    Put<void*>(g_sub.b, 0, g_subVtable);
    Put<void*>(g_sub.b, 0x48, g_climbEnt.b); // m_pClimbEnt
    Put<float>(g_sub.b, 0x50, 10.0f);        // m_vecEdge
    Put<float>(g_sub.b, 0x54, 20.0f);
    Put<float>(g_sub.b, 0x58, 5.0f);
    Put<float>(g_sub.b, 0x5C, 1.25f); // m_fEdgeHeading
    Put<uint8>(g_sub.b, 0x60, 7);     // m_nEdgeSurfaceType
    Put<void*>(g_ped.b, 0x18, g_matrix.b);
    Put<float>(g_matrix.b, 0x38, 3.0f); // matrix pos z
    Put<float>(g_ped.b, 0x10, 99.0f);   // simple pos z (unused)
    Put<int16>(g_ped.b, 0x32, -5);      // model index
    Put<void*>(g_ped.b, 0x538, g_intelligence.b);
    Put<float>(g_goTo.b, 0x14, 1.0f);
    Put<float>(g_goTo.b, 0x18, 2.0f);
    Put<float>(g_goTo.b, 0x1C, 3.0f);
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
using Task = CTaskComplexInWater;
Task* MakeTask() {
    Task* task = new Task();
    task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
    return task;
}
void CheckSwimNullNull() {
    assert(g_swimCtorCalls == 1);
    assert(g_swimTargetPos == nullptr);
    assert(g_swimTargetPed == nullptr);
    assert(g_allocSizes.back() == 0x80);
}
void CheckRunAnim() {
    assert(g_runAnimCtorCalls == 1);
    assert(g_runAnimGroup == 0 && g_runAnimId == 14);
    assert(g_runAnimBlend == 8.0f && g_runAnimFlag == false);
    assert(g_allocSizes.back() == 0x30);
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");
uint8 useDataFence asm("UseDataFence") = 0;
// Distinct from the real 1.4f: proves the global is read.
__attribute__((weak)) float minForStretchGrab
    asm("_ZN16CTaskSimpleClimb21ms_fMinForStretchGrabE") = 2.5f;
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
__attribute__((weak)) void StubTaskDelete(void* p) { std::free(p); }
__attribute__((weak)) void StubSwimCtor(void*, const void* targetPos,
                                        void* targetPed)
    asm("_ZN15CTaskSimpleSwimC1EPK7CVectorP4CPed");
__attribute__((weak)) void StubSwimCtor(void*, const void* targetPos,
                                        void* targetPed) {
    ++g_swimCtorCalls;
    g_swimTargetPos = targetPos;
    g_swimTargetPed = targetPed;
    if (targetPos)
        std::memcpy(g_swimTarget, targetPos, sizeof(g_swimTarget));
}
__attribute__((weak)) void StubClimbCtor(void*, void* climbEnt,
                                         const void* handholdPos,
                                         float handholdHeading,
                                         uint8 surfaceType,
                                         int8 heightForAnim,
                                         bool forceClimb)
    asm("_ZN16CTaskSimpleClimbC1EP7CEntityRK7CVectorfhab");
__attribute__((weak)) void StubClimbCtor(void*, void* climbEnt,
                                         const void* handholdPos,
                                         float handholdHeading,
                                         uint8 surfaceType,
                                         int8 heightForAnim,
                                         bool forceClimb) {
    ++g_climbCtorCalls;
    g_climbEntArg = climbEnt;
    g_climbPosArg = handholdPos;
    g_climbHeading = handholdHeading;
    g_climbSurface = surfaceType;
    g_climbHeight = heightForAnim;
    g_climbForce = forceClimb;
}
__attribute__((weak)) bool StubIsPlayer(const void* ped)
    asm("_ZNK4CPed8IsPlayerEv");
__attribute__((weak)) bool StubIsPlayer(const void* ped) {
    ++g_isPlayerCalls;
    assert(ped == g_ped.b);
    return g_isPlayer;
}
__attribute__((weak)) bool StubIsSunbather(int32 model)
    asm("_ZN11CPopulation11IsSunbatherEi");
__attribute__((weak)) bool StubIsSunbather(int32 model) {
    ++g_isSunbatherCalls;
    g_sunbatherModel = model;
    return g_isSunbather;
}
__attribute__((weak)) void* StubGetPedsGroup(const void* ped)
    asm("_ZN10CPedGroups12GetPedsGroupEPK4CPed");
__attribute__((weak)) void* StubGetPedsGroup(const void* ped) {
    ++g_getGroupCalls;
    assert(ped == g_ped.b);
    return g_groupResult;
}
__attribute__((weak)) void* StubGetLeader(const void* membership)
    asm("_ZNK19CPedGroupMembership9GetLeaderEv");
__attribute__((weak)) void* StubGetLeader(const void* membership) {
    ++g_getLeaderCalls;
    g_membershipArg = membership;
    return g_leaderResult;
}
__attribute__((weak)) void* StubFindTaskByType(const void* intelligence,
                                               int32 type)
    asm("_ZNK16CPedIntelligence14FindTaskByTypeEi");
__attribute__((weak)) void* StubFindTaskByType(
    const void* intelligence, int32 type) {
    ++g_findCalls;
    g_findIntelligence = intelligence;
    g_findType = type;
    return g_findResult;
}
__attribute__((weak)) void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
__attribute__((weak)) void StubStopTimer(void*, const void*) {}
__attribute__((weak)) void StubSave(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
__attribute__((weak)) void StubSave(void* data, int32 size) {
    const char* p = static_cast<const char*>(data);
    g_save.insert(g_save.end(), p, p + size);
}
} // extern "C"

// --- strong stubs (not yet reversed / base) ---------------------
extern "C" {
void StubTaskComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void StubTaskComplexCtor(void* self) {
    ++g_taskComplexCtorCalls;
    Put<void*>(self, 0x8, nullptr);
    Put<void*>(self, 0x10, nullptr);
}
void StubTaskComplexDtor(void*) asm("_ZN12CTaskComplexD2Ev");
void StubTaskComplexDtor(void*) { ++g_taskComplexDtorCalls; }
void* StubGetSubTask(const void* self)
    asm("_ZNK12CTaskComplex10GetSubTaskEv");
void* StubGetSubTask(const void* self) {
    return Get<void*>(self, 0x10);
}
bool StubIsSimple(const void*) asm("_ZNK12CTaskComplex12IsSimpleTaskEv");
bool StubIsSimple(const void*) { return false; }
bool StubMakeAbortable(void*, void*, int32, const void*)
    asm("_ZN12CTaskComplex13MakeAbortableEP4CPediPK6CEvent");
bool StubMakeAbortable(void*, void*, int32, const void*) {
    return false;
}
void StubSetSubTask(void* self, void* sub)
    asm("_ZN12CTaskComplex10SetSubTaskEP5CTask");
void StubSetSubTask(void* self, void* sub) {
    Put<void*>(self, 0x10, sub);
}
void StubRunAnimCtor(void*, int32 animGroup, int32 animId,
                     float blendDelta, bool flag)
    asm("_ZN18CTaskSimpleRunAnimC1E12AssocGroupId11AnimationIdfb");
void StubRunAnimCtor(void*, int32 animGroup, int32 animId,
                     float blendDelta, bool flag) {
    ++g_runAnimCtorCalls;
    g_runAnimGroup = animGroup;
    g_runAnimId = animId;
    g_runAnimBlend = blendDelta;
    g_runAnimFlag = flag;
}
void StubFence() asm("_Z12AddDataFencev");
void StubFence() { ++g_fenceCalls; }
void StubSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");
void StubSerializeError(int32 expected, int32 actual) {
    ++g_serializeErrors;
    g_errorExpected = expected;
    g_errorActual = actual;
}
} // extern "C"

int main() {
    // Ctor / Clone / GetTaskType / ControlSubTask / dtor.
    ResetFakes();
    {
        Task* task = MakeTask();
        assert(task->GetTaskType() == 268);
        assert(task->m_pParent == nullptr);
        assert(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x18);
        assert(task->ControlSubTask(Ped()) ==
               reinterpret_cast<CTask*>(g_sub.b));
        assert(task->ControlSubTask(nullptr) ==
               reinterpret_cast<CTask*>(g_sub.b));
        CTask* clone = task->Clone();
        assert(clone != nullptr && clone != task);
        assert(clone->GetTaskType() == 268);
        assert(g_allocSizes.size() == 2 && g_allocSizes[1] == 0x18);
        delete clone;
        delete task;
        assert(g_taskComplexDtorCalls == 2);
    }

    // CreateNextSubTask: non-swim subtask ends the task.
    ResetFakes();
    {
        Task* task = MakeTask();
        g_subType = 203;
        Put<uint64>(g_ped.b, 0x584, 0x100);
        assert(task->CreateNextSubTask(Ped()) == nullptr);
        assert(g_subTypeCalls == 1);
        assert(Get<uint64>(g_ped.b, 0x584) == 0x100);
        assert(g_climbCtorCalls == 0);
        delete task;
    }

    // CreateNextSubTask: swim without climb entity ends it,
    // flag untouched.
    ResetFakes();
    {
        Task* task = MakeTask();
        Put<void*>(g_sub.b, 0x48, nullptr);
        assert(task->CreateNextSubTask(Ped()) == nullptr);
        assert(Get<uint64>(g_ped.b, 0x584) == 0);
        assert(g_climbCtorCalls == 0);
        delete task;
    }

    // CreateNextSubTask: edge 2.0 above ped z (< 2.5 stub
    // threshold) -> heightForAnim 3, flag bit9 set.
    ResetFakes();
    {
        Task* task = MakeTask();
        Put<uint64>(g_ped.b, 0x584, 0x100);
        CTask* climb = task->CreateNextSubTask(Ped());
        assert(climb != nullptr);
        assert(g_allocSizes.back() == 0x48);
        assert(g_climbCtorCalls == 1);
        assert(g_climbEntArg == g_climbEnt.b);
        assert(g_climbPosArg == g_sub.b + 0x50);
        assert(g_climbHeading == 1.25f);
        assert(g_climbSurface == 7);
        assert(g_climbHeight == 3);
        assert(g_climbForce == false);
        assert(Get<uint64>(g_ped.b, 0x584) == 0x300);
        std::free(climb);
        delete task;
    }

    // Height diff at/above threshold -> 1; NaN -> 3 (quirk).
    // No matrix: ped simple position z is used.
    ResetFakes();
    {
        Task* task = MakeTask();
        Put<void*>(g_ped.b, 0x18, nullptr);
        Put<float>(g_ped.b, 0x10, 2.5f); // diff = 5.0-2.5 = 2.5
        CTask* climb = task->CreateNextSubTask(Ped());
        assert(g_climbHeight == 1);
        std::free(climb);
        Put<float>(g_sub.b, 0x58, 4.0f); // diff 1.5 < 2.5
        climb = task->CreateNextSubTask(Ped());
        assert(g_climbHeight == 3);
        std::free(climb);
        Put<float>(g_sub.b, 0x58, NAN);
        climb = task->CreateNextSubTask(Ped());
        assert(g_climbHeight == 3);
        std::free(climb);
        delete task;
    }

    // CreateFirstSubTask: player swims, sunbather not asked.
    ResetFakes();
    {
        Task* task = MakeTask();
        g_isPlayer = true;
        CTask* swim = task->CreateFirstSubTask(Ped());
        assert(swim != nullptr);
        CheckSwimNullNull();
        assert(g_isSunbatherCalls == 0);
        std::free(swim);
        delete task;
    }

    // Sunbather model (int16 sign preserved) swims.
    ResetFakes();
    {
        Task* task = MakeTask();
        g_isSunbather = true;
        CTask* swim = task->CreateFirstSubTask(Ped());
        assert(swim != nullptr);
        CheckSwimNullNull();
        assert(g_sunbatherModel == -5);
        assert(g_getGroupCalls == 0);
        std::free(swim);
        delete task;
    }

    // Drowns-in-water flag: inline die task.
    ResetFakes();
    {
        Task* task = MakeTask();
        Put<uint8>(g_ped.b, 0x58A, 0x10);
        CTask* die = task->CreateFirstSubTask(Ped());
        assert(die != nullptr);
        assert(g_allocSizes.back() == 0x38);
        assert(Get<int32>(die, 0x18) == 53);
        assert(Get<int32>(die, 0x1C) == 0);
        assert(Get<int32>(die, 0x20) == 140);
        assert(Get<float>(die, 0x24) == 4.0f);
        assert(Get<float>(die, 0x28) == 0.0f);
        assert(Get<uint8>(die, 0x2C) == 0xA8); // upper bits kept
        assert(Get<int32>(die, 0x30) == 0);
        assert(Get<uint8>(die, 0x34) == 0xAB); // untouched
        assert(g_getGroupCalls == 0);
        std::free(die);
        delete task;
    }

    // Group leader with player data: swim towards leader,
    // GetLeader called three times on group+0x10.
    ResetFakes();
    {
        Task* task = MakeTask();
        g_groupResult = g_group.b;
        g_leaderResult = g_leader.b;
        Put<void*>(g_leader.b, 0x540, g_ped.b); // player data
        CTask* swim = task->CreateFirstSubTask(Ped());
        assert(swim != nullptr);
        assert(g_swimCtorCalls == 1);
        assert(g_swimTargetPos == nullptr);
        assert(g_swimTargetPed == g_leader.b);
        assert(g_allocSizes.back() == 0x80);
        assert(g_getLeaderCalls == 3);
        assert(g_membershipArg == g_group.b + 0x10);
        std::free(swim);
        delete task;
    }

    // No group, CharCreatedBy != 2: run-anim fallback.
    ResetFakes();
    {
        Task* task = MakeTask();
        Put<uint8>(g_ped.b, 0x548, 1);
        CTask* run = task->CreateFirstSubTask(Ped());
        assert(run != nullptr);
        CheckRunAnim();
        assert(g_findCalls == 0);
        std::free(run);
        delete task;
    }

    // Leader without player data (2 GetLeader calls),
    // CharCreatedBy == 2 but no type-900 task: fallback.
    ResetFakes();
    {
        Task* task = MakeTask();
        g_groupResult = g_group.b;
        g_leaderResult = g_leader.b; // +0x540 stays null
        Put<uint8>(g_ped.b, 0x548, 2);
        CTask* run = task->CreateFirstSubTask(Ped());
        assert(run != nullptr);
        CheckRunAnim();
        assert(g_getLeaderCalls == 2);
        assert(g_findCalls == 1);
        assert(g_findIntelligence == g_intelligence.b);
        assert(g_findType == 900);
        std::free(run);
        delete task;
    }

    // No leader (1 GetLeader call), CharCreatedBy == 2,
    // type-900 task present: swim to its +0x14 vector,
    // looked up twice.
    ResetFakes();
    {
        Task* task = MakeTask();
        g_groupResult = g_group.b;
        g_leaderResult = nullptr;
        Put<uint8>(g_ped.b, 0x548, 2);
        g_findResult = g_goTo.b;
        CTask* swim = task->CreateFirstSubTask(Ped());
        assert(swim != nullptr);
        assert(g_swimCtorCalls == 1);
        assert(g_swimTargetPos != nullptr);
        assert(g_swimTargetPed == nullptr);
        assert(g_swimTarget[0] == 1.0f && g_swimTarget[1] == 2.0f &&
               g_swimTarget[2] == 3.0f);
        assert(g_allocSizes.back() == 0x80);
        assert(g_getLeaderCalls == 1);
        assert(g_findCalls == 2);
        std::free(swim);
        delete task;
    }

    // Serialize: type saved, fence honoured, no error.
    ResetFakes();
    {
        Task* task = MakeTask();
        useDataFence = 0;
        task->Serialize();
        assert(g_fenceCalls == 0);
        assert(g_save.size() == 4);
        int32 saved = 0;
        std::memcpy(&saved, g_save.data(), 4);
        assert(saved == 268);
        assert(g_serializeErrors == 0);
        useDataFence = 1;
        task->Serialize();
        assert(g_fenceCalls == 1);
        assert(g_save.size() == 8);
        useDataFence = 0;
        delete task;
    }

    // Serialize with an overridden GetTaskType: saved value
    // is the override, then ClassSerializeError(268, actual).
    ResetFakes();
    {
        struct OddTask : Task {
            int32 GetTaskType() const override { return 999; }
        };
        OddTask* task = new OddTask();
        task->Serialize();
        int32 saved = 0;
        std::memcpy(&saved, g_save.data(), 4);
        assert(saved == 999);
        assert(g_serializeErrors == 1);
        assert(g_errorExpected == 268 && g_errorActual == 999);
        delete task;
    }

    std::printf("test_task_complex_in_water: OK\n");
    return 0;
}
