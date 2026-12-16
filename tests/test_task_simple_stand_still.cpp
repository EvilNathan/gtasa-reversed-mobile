// Host tests for CTaskSimpleStandStill
// (source/game/Task/TaskSimpleStandStill.cpp). Recording fakes
// for every external; stubs for already-reversed symbols are
// weak (attribute in front of the out-of-line definition),
// base / not-yet-reversed ones with weak inert stubs in
// collision_stubs.cpp are strong. No libc/libm/std:: or
// vtable/typeinfo stubs for this class: malloc/free are real.
// Reversed != verified: these tests pin the behaviour read
// from the disassembly, not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>
#include <vector>

#include "game/Task/TaskSimpleStandStill.h"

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

Raw g_ped, g_clump, g_intel, g_playerData, g_duck, g_assoc;
std::vector<std::size_t> g_allocSizes;
int g_deleteCalls = 0, g_baseCtorCalls = 0, g_baseDtorCalls = 0;
int g_blendCalls = 0, g_blendGroup = -1, g_blendAnim = -1;
void* g_blendClump = nullptr;
float g_blendDelta = 0;
int g_duckCalls = 0;
void* g_duckIntel = nullptr;
bool g_duckArg = true;
void* g_duckResult = nullptr;
int g_controlDuckCalls = 0;
void* g_controlDuckThis = nullptr;
float g_controlDuckX = -1, g_controlDuckY = -1;
int g_moveStateCalls = 0, g_moveState = -1;
int g_assocCalls = 0;
void* g_assocClump = nullptr;
uint32 g_assocAnim = 0;
void* g_assocResult = nullptr;
int g_fenceCalls = 0, g_serializeErrors = 0;
int32 g_errorExpected = 0, g_errorActual = 0;
std::vector<char> g_save;

void ResetFakes() {
    g_allocSizes.clear();
    g_deleteCalls = g_baseCtorCalls = g_baseDtorCalls = 0;
    g_blendCalls = 0;
    g_blendGroup = g_blendAnim = -1;
    g_blendClump = nullptr;
    g_blendDelta = 0;
    g_duckCalls = 0;
    g_duckIntel = nullptr;
    g_duckArg = true;
    g_duckResult = nullptr;
    g_controlDuckCalls = 0;
    g_controlDuckThis = nullptr;
    g_controlDuckX = g_controlDuckY = -1;
    g_moveStateCalls = 0;
    g_moveState = -1;
    g_assocCalls = 0;
    g_assocClump = nullptr;
    g_assocAnim = 0;
    g_assocResult = nullptr;
    g_fenceCalls = g_serializeErrors = 0;
    g_errorExpected = g_errorActual = 0;
    g_save.clear();
    for (Raw* r :
         {&g_ped, &g_clump, &g_intel, &g_playerData, &g_duck,
          &g_assoc})
        std::memset(r->b, 0, sizeof(r->b));
    Put<void*>(g_ped.b, 0x20, g_clump.b);
    Put<void*>(g_ped.b, 0x538, g_intel.b);
    Put<void*>(g_ped.b, 0x540, g_playerData.b);
    Put<int32>(g_ped.b, 0x630, 9); // anim group sentinel
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
using Task = CTaskSimpleStandStill;
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
uint8 useDataFence asm("UseDataFence") = 0;
int32 timeInMilliseconds
    asm("_ZN6CTimer22m_snTimeInMillisecondsE") = 0;
char taskSimpleTypeInfo[32] asm("_ZTI11CTaskSimple");
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void* StubBlend(void* clump, int32 group,
                                      int32 anim, float delta)
    asm("_ZN12CAnimManager14BlendAnimationEP7RpClump12AssocGroupId"
        "11AnimationIdf");
__attribute__((weak)) void* StubBlend(void* clump, int32 group,
                                      int32 anim, float delta) {
    ++g_blendCalls;
    g_blendClump = clump;
    g_blendGroup = group;
    g_blendAnim = anim;
    g_blendDelta = delta;
    return nullptr;
}
__attribute__((weak)) void* StubGetTaskDuck(const void* intel,
                                            bool a)
    asm("_ZNK16CPedIntelligence11GetTaskDuckEb");
__attribute__((weak)) void* StubGetTaskDuck(const void* intel,
                                            bool a) {
    ++g_duckCalls;
    g_duckIntel = const_cast<void*>(intel);
    g_duckArg = a;
    return g_duckResult;
}
__attribute__((weak)) bool StubControlDuckMove(void* self, float x,
                                               float y)
    asm("_ZN15CTaskSimpleDuck15ControlDuckMoveE9CVector2D");
__attribute__((weak)) bool StubControlDuckMove(void* self, float x,
                                               float y) {
    ++g_controlDuckCalls;
    g_controlDuckThis = self;
    g_controlDuckX = x;
    g_controlDuckY = y;
    return true;
}
__attribute__((weak)) void StubSetMoveState(void*, int32 state)
    asm("_ZN4CPed12SetMoveStateE10eMoveState");
__attribute__((weak)) void StubSetMoveState(void*, int32 state) {
    ++g_moveStateCalls;
    g_moveState = state;
}
__attribute__((weak)) void* StubGetAssoc(void* clump, uint32 anim)
    asm("_Z30RpAnimBlendClumpGetAssociationP7RpClumpj");
__attribute__((weak)) void* StubGetAssoc(void* clump, uint32 anim) {
    ++g_assocCalls;
    g_assocClump = clump;
    g_assocAnim = anim;
    return g_assocResult;
}
__attribute__((weak)) void StubSave(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
__attribute__((weak)) void StubSave(void* data, int32 size) {
    const char* p = static_cast<const char*>(data);
    g_save.insert(g_save.end(), p, p + size);
}
__attribute__((weak)) void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
__attribute__((weak)) void StubStopTimer(void*, const void*) {}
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
} // extern "C"

// --- strong stubs (base / not yet reversed) ---------------------
extern "C" {
void StubTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void StubTaskSimpleCtor(void* self) {
    ++g_baseCtorCalls;
    Put<void*>(self, 0x8, nullptr);
}
void StubTaskSimpleDtor(void*) asm("_ZN11CTaskSimpleD2Ev");
void StubTaskSimpleDtor(void*) { ++g_baseDtorCalls; }
void* StubGetSubTask(const void*)
    asm("_ZNK11CTaskSimple10GetSubTaskEv");
void* StubGetSubTask(const void*) { return nullptr; }
bool StubIsSimpleTask(const void*)
    asm("_ZNK11CTaskSimple12IsSimpleTaskEv");
bool StubIsSimpleTask(const void*) { return true; }
bool StubSetPedPosition(void*, void*)
    asm("_ZN11CTaskSimple14SetPedPositionEP4CPed");
bool StubSetPedPosition(void*, void*) { return false; }
void StubAddFence() asm("_Z12AddDataFencev");
void StubAddFence() { ++g_fenceCalls; }
void StubSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");
void StubSerializeError(int32 expected, int32 actual) {
    ++g_serializeErrors;
    g_errorExpected = expected;
    g_errorActual = actual;
}
} // extern "C"

namespace {
// Serialize must dispatch GetTaskType virtually (3 calls) and
// take the ClassSerializeError path for a foreign type.
struct WrongType : Task {
    mutable int typeCalls = 0;
    WrongType() : Task(0, false, false, 8.0f) {}
    int32 GetTaskType() const override {
        ++typeCalls;
        return 999;
    }
};
} // namespace

int main() {
    // Ctor / Clone / GetTaskType / static.
    ResetFakes();
    assert(Task::ms_iStandStillTime == 20000);
    {
        Task* task = new Task(1000, true, false, 2.5f);
        assert(task->GetTaskType() == 203);
        assert(task->m_iDuration == 1000 && task->m_bForever &&
               !task->m_bTillStopped);
        assert(task->m_fIdleBlendDelta == 2.5f);
        assert(task->m_timer.m_iStartTime == 0 &&
               task->m_timer.m_iDuration == 0 &&
               task->m_timer.m_bIsActive == 0 &&
               task->m_timer.m_bIsStopped == 0);
        assert(task->m_pParent == nullptr);
        for (int i : {0x1E, 0x1F, 0x22, 0x23})
            assert(Get<uint8>(task, i) == 0xAB); // untouched pad
        assert(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x28);
        // Clone resets the timer, copies the rest, and keeps
        // out-of-range bool bytes verbatim (u16 copy quirk).
        task->m_timer.m_iStartTime = 42;
        task->m_timer.m_bIsActive = 1;
        Put<uint8>(task, 0x20, 2);
        Put<uint8>(task, 0x21, 3);
        Task* clone = static_cast<Task*>(task->Clone());
        assert(clone->m_iDuration == 1000 &&
               clone->m_fIdleBlendDelta == 2.5f);
        assert(Get<uint8>(clone, 0x20) == 2 &&
               Get<uint8>(clone, 0x21) == 3);
        assert(clone->m_timer.m_iStartTime == 0 &&
               clone->m_timer.m_bIsActive == 0);
        assert(Get<uint8>(clone, 0x22) == 0xAB);
        delete clone;
        delete task;
        assert(g_deleteCalls == 2 && g_baseDtorCalls == 2);
    }

    // MakeAbortable: always true; only priority 0 re-arms the
    // timer (duration -1, m_bIsStopped preserved).
    ResetFakes();
    {
        Task task(1000, false, false, 8.0f);
        task.m_timer.m_bIsStopped = 1;
        timeInMilliseconds = 777;
        for (int32 priority : {1, 2, -1}) {
            assert(task.MakeAbortable(Ped(), priority, nullptr));
            assert(task.m_timer.m_bIsActive == 0 &&
                   task.m_timer.m_iDuration == 0);
        }
        assert(task.MakeAbortable(Ped(), 0, nullptr));
        assert(task.m_timer.m_bIsActive == 1 &&
               task.m_timer.m_iStartTime == 777 &&
               task.m_timer.m_iDuration == -1 &&
               task.m_timer.m_bIsStopped == 1);
        // Stopped branch re-arms start, then start-1 <= now.
        assert(task.ProcessPed(Ped()));
        assert(task.m_timer.m_bIsStopped == 0 &&
               task.m_timer.m_iStartTime == 777);
    }

    // ProcessPed first frame + expiry.
    ResetFakes();
    {
        Task task(1000, false, false, 2.5f);
        Put<int32>(g_playerData.b, 0x20, 77);
        timeInMilliseconds = 5000;
        assert(!task.ProcessPed(Ped()));
        assert(task.m_timer.m_bIsActive == 1 &&
               task.m_timer.m_iStartTime == 5000 &&
               task.m_timer.m_iDuration == 1000);
        assert(g_blendCalls == 1 && g_blendClump == g_clump.b &&
               g_blendGroup == 9 && g_blendAnim == 3 &&
               g_blendDelta == 2.5f);
        assert(g_moveStateCalls == 2 && g_moveState == 1);
        assert(Get<int32>(g_ped.b, 0x6A4) == 1);
        assert(Get<int32>(g_playerData.b, 0x20) == 0);
        timeInMilliseconds = 5999;
        assert(!task.ProcessPed(Ped()));
        assert(g_blendCalls == 1 && g_moveStateCalls == 3);
        timeInMilliseconds = 6000; // start+duration <= now
        assert(task.ProcessPed(Ped()));
    }

    // In-vehicle flag: timer arms, first-frame setup skipped.
    ResetFakes();
    {
        Task task(1000, false, false, 8.0f);
        Put<uint8>(g_ped.b, 0x585, 1);
        Put<int32>(g_playerData.b, 0x20, 77);
        timeInMilliseconds = 100;
        assert(!task.ProcessPed(Ped()));
        assert(task.m_timer.m_bIsActive == 1 &&
               task.m_timer.m_iStartTime == 100);
        assert(g_blendCalls == 0 && g_moveStateCalls == 1);
        assert(Get<int32>(g_ped.b, 0x6A4) == 0);
        assert(Get<int32>(g_playerData.b, 0x20) == 77);
    }

    // Negative duration: timer never arms, never finishes by
    // time; no idle blend either.
    ResetFakes();
    {
        Task task(-1, false, false, 8.0f);
        timeInMilliseconds = 100000;
        assert(!task.ProcessPed(Ped()));
        assert(task.m_timer.m_bIsActive == 0);
        assert(g_blendCalls == 0 && g_moveStateCalls == 1);
    }

    // Forever: past expiry still false.
    ResetFakes();
    {
        Task task(10, true, false, 8.0f);
        timeInMilliseconds = 0;
        assert(!task.ProcessPed(Ped()));
        timeInMilliseconds = 100000;
        assert(!task.ProcessPed(Ped()));
    }

    // Stopped timer re-arms its start time once.
    ResetFakes();
    {
        Task task(100, false, false, 8.0f);
        task.m_timer.m_bIsActive = 1;
        task.m_timer.m_bIsStopped = 1;
        task.m_timer.m_iStartTime = 0;
        task.m_timer.m_iDuration = 100;
        timeInMilliseconds = 10000;
        assert(!task.ProcessPed(Ped()));
        assert(task.m_timer.m_bIsStopped == 0 &&
               task.m_timer.m_iStartTime == 10000);
        timeInMilliseconds = 10100;
        assert(task.ProcessPed(Ped()));
    }

    // Ducking: duck control runs twice on the first frame
    // (test+use each time), no blend; SetMoveState runs once
    // in the first-frame setup, then ducking skips it.
    ResetFakes();
    {
        Task task(1000, false, false, 8.0f);
        Put<uint8>(g_ped.b, 0x587, 4);
        g_duckResult = g_duck.b;
        timeInMilliseconds = 0;
        assert(!task.ProcessPed(Ped()));
        assert(g_duckCalls == 4 && g_duckIntel == g_intel.b &&
               g_duckArg == false);
        assert(g_controlDuckCalls == 2 &&
               g_controlDuckThis == g_duck.b &&
               g_controlDuckX == 0.0f && g_controlDuckY == 0.0f);
        assert(g_blendCalls == 0 && g_moveStateCalls == 1);
        // Later frames: one duck-control pass, no SetMoveState.
        assert(!task.ProcessPed(Ped()));
        assert(g_duckCalls == 6 && g_controlDuckCalls == 3 &&
               g_moveStateCalls == 1);
    }

    // Duck flag set but no duck task: falls back to blend on
    // the first frame and SetMoveState in the common block.
    ResetFakes();
    {
        Task task(1000, false, false, 8.0f);
        Put<uint8>(g_ped.b, 0x587, 4);
        g_duckResult = nullptr;
        timeInMilliseconds = 0;
        assert(!task.ProcessPed(Ped()));
        assert(g_duckCalls == 2 && g_controlDuckCalls == 0);
        // SetMoveState in both the setup and the common block.
        assert(g_blendCalls == 1 && g_moveStateCalls == 2);
    }

    // TillStopped: finishes only when anim 3 blend > 0.99f,
    // regardless of the timer.
    ResetFakes();
    {
        Task task(100000, false, true, 8.0f);
        timeInMilliseconds = 0;
        g_assocResult = nullptr;
        assert(!task.ProcessPed(Ped()));
        assert(g_assocCalls == 1 && g_assocClump == g_clump.b &&
               g_assocAnim == 3);
        g_assocResult = g_assoc.b;
        Put<float>(g_assoc.b, 0x30, 0.99f);
        assert(!task.ProcessPed(Ped()));
        Put<float>(g_assoc.b, 0x30, 0.991f);
        assert(task.ProcessPed(Ped()));
    }

    // Serialize: only the task type is saved (quirk), with
    // and without the data fence.
    for (uint8 fence : {uint8(0), uint8(1)}) {
        ResetFakes();
        Task task(1000, true, true, 2.5f);
        useDataFence = fence;
        task.Serialize();
        assert(g_fenceCalls == (fence ? 1 : 0));
        assert(g_save.size() == 4);
        int32 savedType;
        std::memcpy(&savedType, g_save.data(), 4);
        assert(savedType == 203);
        assert(g_serializeErrors == 0);
        useDataFence = 0;
    }
    // Foreign task type: saved, then error.
    ResetFakes();
    {
        WrongType task;
        useDataFence = 1;
        task.Serialize();
        assert(task.typeCalls == 3); // virtual at every site
        assert(g_save.size() == 4 && g_fenceCalls == 1);
        int32 savedType;
        std::memcpy(&savedType, g_save.data(), 4);
        assert(savedType == 999);
        assert(g_serializeErrors == 1 && g_errorExpected == 203 &&
               g_errorActual == 999);
        useDataFence = 0;
    }

    std::printf("all tests passed\n");
    return 0;
}
