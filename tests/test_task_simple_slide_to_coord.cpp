// Host tests for CTaskSimpleSlideToCoord
// (source/game/Task/TaskSimpleSlideToCoord.cpp). Recording
// fakes for every external; stubs for already-reversed
// symbols are weak (attribute in front of the definition),
// base/not-yet-reversed ones are strong and live only here.
// No libc/libm/std:: stubs and no stub for this class's own
// vtable/typeinfo; the base CTaskSimpleAnim vtable and
// CTaskSimpleRunNamedAnim typeinfo storage is provided like
// the other task tests. Reversed != verified: these tests
// pin the behaviour read from the disassembly, not device
// behaviour.
#undef NDEBUG
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "game/Task/TaskSimpleSlideToCoord.h"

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

using Task = CTaskSimpleSlideToCoord;

Raw g_ped, g_matrix, g_intelligence, g_primaryTask, g_anim;
void* g_primaryVtable[16] = {};
bool g_isPlayer = false;
bool g_animFinished = true;
bool g_abortResult = true;

std::vector<std::size_t> g_allocSizes;
int g_deleteCalls = 0;
struct RunNamedCtorCall {
    const char* animName;
    const char* animGroupName;
    int32 flags;
    float blendDelta;
    int32 time;
    bool dontInterrupt;
    bool runInSequence;
    bool offsetAtEnd;
    bool holdLastFrame;
};
std::vector<RunNamedCtorCall> g_runNamedCtors;
int g_runNamedProcessCalls = 0;
struct AbortCall {
    void* self;
    void* ped;
    int32 priority;
    const void* event;
};
std::vector<AbortCall> g_abortCalls;
struct StandStillCtorCall {
    int32 time;
    bool a;
    bool b;
    float radius;
};
std::vector<StandStillCtorCall> g_standStillCtors;
int g_standStillProcessCalls = 0;
int g_standStillDtorCalls = 0;
std::vector<AbortCall> g_primaryAbortCalls;
struct FinishCall {
    void* assoc;
    void* callback;
    void* data;
};
std::vector<FinishCall> g_finishCalls;
int g_limitCalls = 0;

extern "C" {
extern uint32 timerMs asm("_ZN6CTimer22m_snTimeInMillisecondsE");
extern int32 standStillTime
    asm("_ZN21CTaskSimpleStandStill18ms_iStandStillTimeE");
} // extern "C"

bool PrimaryMakeAbortable(void* self, void* ped, int32 priority,
                          const void* event) {
    g_primaryAbortCalls.push_back({self, ped, priority, event});
    return true;
}

void ResetFakes() {
    std::memset(g_ped.b, 0, sizeof(g_ped.b));
    std::memset(g_matrix.b, 0, sizeof(g_matrix.b));
    std::memset(g_intelligence.b, 0, sizeof(g_intelligence.b));
    std::memset(g_primaryTask.b, 0, sizeof(g_primaryTask.b));
    std::memset(g_anim.b, 0, sizeof(g_anim.b));
    // Identity matrix: right (1,0,0), forward (0,1,0), pos 0.
    Put<float>(g_matrix.b, 0x00, 1.0f);
    Put<float>(g_matrix.b, 0x14, 1.0f);
    Put<void*>(g_ped.b, 0x18, g_matrix.b);
    Put<void*>(g_ped.b, 0x538, g_intelligence.b);
    Put<void*>(g_intelligence.b, 0x28, g_primaryTask.b);
    for (auto& slot : g_primaryVtable)
        slot = nullptr;
    g_primaryVtable[7] =
        reinterpret_cast<void*>(&PrimaryMakeAbortable);
    Put<void*>(g_primaryTask.b, 0, g_primaryVtable);
    g_isPlayer = false;
    g_animFinished = true;
    g_abortResult = true;
    g_allocSizes.clear();
    g_deleteCalls = 0;
    g_runNamedCtors.clear();
    g_runNamedProcessCalls = 0;
    g_abortCalls.clear();
    g_standStillCtors.clear();
    g_standStillProcessCalls = 0;
    g_standStillDtorCalls = 0;
    g_primaryAbortCalls.clear();
    g_finishCalls.clear();
    g_limitCalls = 0;
    timerMs = 10000;
    standStillTime = 777;
}

CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
uint8 Flags(Task* task) { return Get<uint8>(task, 0x88); }
int32 EndTime(Task* task) { return Get<int32>(task, 0x8C); }
bool Near(float a, float b) { return std::fabs(a - b) < 1e-6f; }
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char runNamedAnimTypeInfo[32]
    asm("_ZTI23CTaskSimpleRunNamedAnim");
char taskSimpleAnimVtable[128] asm("_ZTV15CTaskSimpleAnim");
uint32 timerMsStorage asm("_ZN6CTimer22m_snTimeInMillisecondsE");
int32 standStillTimeStorage
    asm("_ZN21CTaskSimpleStandStill18ms_iStandStillTimeE");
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
__attribute__((weak)) void StubRunNamedCtor(
    void* self, const char* animName, const char* animGroupName,
    int32 flags, float blendDelta, int32 time, bool dontInterrupt,
    bool runInSequence, bool offsetAtEnd, bool holdLastFrame)
    asm("_ZN23CTaskSimpleRunNamedAnimC2EPKcS1_ifibbbb");
__attribute__((weak)) void StubRunNamedCtor(
    void* self, const char* animName, const char* animGroupName,
    int32 flags, float blendDelta, int32 time, bool dontInterrupt,
    bool runInSequence, bool offsetAtEnd, bool holdLastFrame) {
    g_runNamedCtors.push_back({animName, animGroupName, flags,
                               blendDelta, time, dontInterrupt,
                               runInSequence, offsetAtEnd,
                               holdLastFrame});
    // Mimic the reversed base ctor's observable stores.
    Put<void*>(self, 0x08, nullptr); // m_pParent
    Put<void*>(self, 0x10, nullptr); // m_pAnim
    uint8 byte = Get<uint8>(self, 0x18);
    byte = static_cast<uint8>(byte & 0x88); // bits 3/7 survive
    if (dontInterrupt)
        byte = static_cast<uint8>(byte | 0x02);
    if (holdLastFrame)
        byte = static_cast<uint8>(byte | 0x04);
    if (runInSequence)
        byte = static_cast<uint8>(byte | 0x10);
    if (offsetAtEnd)
        byte = static_cast<uint8>(byte | 0x20);
    Put<uint8>(self, 0x18, byte);
    std::strcpy(static_cast<char*>(self) + 0x19, animName);
    std::strcpy(static_cast<char*>(self) + 0x31, animGroupName);
    Put<float>(self, 0x44, blendDelta);
    Put<void*>(self, 0x48, nullptr); // m_pAnimHierarchy
    Put<int32>(self, 0x50, time);
    Put<uint64>(self, 0x54, 0);      // m_timer start/duration
    Put<uint16>(self, 0x5C, 0);      // m_timer active/stopped
    Put<CVector>(self, 0x60, CVector(0.0f, 0.0f, 0.0f));
    Put<int32>(self, 0x6C, flags);
}
__attribute__((weak)) bool StubRunNamedProcess(void*, void*)
    asm("_ZN23CTaskSimpleRunNamedAnim10ProcessPedEP4CPed");
__attribute__((weak)) bool StubRunNamedProcess(void*, void*) {
    ++g_runNamedProcessCalls;
    return g_animFinished;
}
__attribute__((weak)) void StubRunNamedSerialize(void*)
    asm("_ZN23CTaskSimpleRunNamedAnim9SerializeEv");
__attribute__((weak)) void StubRunNamedSerialize(void*) {}
__attribute__((weak)) void StubSetFinishCallback(void* assoc,
                                                 void* callback,
                                                 void* data)
    asm("_ZN21CAnimBlendAssociation17SetFinishCallbackEPFvPS_PvES1_");
__attribute__((weak)) void StubSetFinishCallback(void* assoc,
                                                 void* callback,
                                                 void* data) {
    g_finishCalls.push_back({assoc, callback, data});
}
__attribute__((weak)) bool StubIsPlayer(const void*)
    asm("_ZNK4CPed8IsPlayerEv");
__attribute__((weak)) bool StubIsPlayer(const void*) {
    return g_isPlayer;
}
__attribute__((weak)) float StubLimitRadianAngle(float angle)
    asm("_ZN8CGeneral16LimitRadianAngleEf");
__attribute__((weak)) float StubLimitRadianAngle(float angle) {
    ++g_limitCalls;
    return angle;
}
} // extern "C"

// --- strong stubs (base / not yet reversed) ---------------------
extern "C" {
void StubTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void StubTaskSimpleCtor(void* self) {
    Put<void*>(self, 0x08, nullptr);
}
void StubTaskSimpleDtor(void*) asm("_ZN11CTaskSimpleD2Ev");
void StubTaskSimpleDtor(void*) {}
void* StubGetSubTask(const void*)
    asm("_ZNK11CTaskSimple10GetSubTaskEv");
void* StubGetSubTask(const void*) { return nullptr; }
bool StubIsSimple(const void*)
    asm("_ZNK11CTaskSimple12IsSimpleTaskEv");
bool StubIsSimple(const void*) { return true; }
bool StubSetPedPosition(void*, void*)
    asm("_ZN11CTaskSimple14SetPedPositionEP4CPed");
bool StubSetPedPosition(void*, void*) { return false; }
bool StubAnimMakeAbortable(void* self, void* ped, int32 priority,
                           const void* event)
    asm("_ZN15CTaskSimpleAnim13MakeAbortableEP4CPediPK6CEvent");
bool StubAnimMakeAbortable(void* self, void* ped, int32 priority,
                           const void* event) {
    g_abortCalls.push_back({self, ped, priority, event});
    return g_abortResult;
}
void StubDefaultAnimCB(void*, void*)
    asm("_ZN20CDefaultAnimCallback13DefaultAnimCBEP21CAnimBlendAssociationPv");
void StubDefaultAnimCB(void*, void*) {}
void StubStandStillCtor(void*, int32 time, bool a, bool b,
                        float radius)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
void StubStandStillCtor(void*, int32 time, bool a, bool b,
                        float radius) {
    g_standStillCtors.push_back({time, a, b, radius});
}
bool StubStandStillProcess(void*, void*)
    asm("_ZN21CTaskSimpleStandStill10ProcessPedEP4CPed");
bool StubStandStillProcess(void*, void*) {
    ++g_standStillProcessCalls;
    return false;
}
void StubStandStillDtor(void*)
    asm("_ZN21CTaskSimpleStandStillD1Ev");
void StubStandStillDtor(void*) { ++g_standStillDtorCalls; }
} // extern "C"

int main() {
    // No-anim ctor: poisoned allocation, flags (0xAB & 0xFC)|1,
    // m_nEndTime untouched, timer zeroed, base flag bits 0..2
    // cleared with bits 3..7 preserved.
    ResetFakes();
    Task* task = new Task(CVector(2.0f, 3.0f, 4.0f), 1.25f, 0.5f);
    assert(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x90);
    assert(Get<CVector>(task, 0x74).x == 2.0f &&
           Get<CVector>(task, 0x74).y == 3.0f &&
           Get<CVector>(task, 0x74).z == 4.0f);
    assert(Get<float>(task, 0x80) == 1.25f);
    assert(Get<float>(task, 0x84) == 0.5f);
    assert(Flags(task) == 0xA9);
    assert(EndTime(task) == static_cast<int32>(0xABABABAB));
    assert(Get<uint8>(task, 0x18) == 0xA8);
    assert(Get<void*>(task, 0x10) == nullptr);
    assert(task->m_timer.m_iStartTime == 0 &&
           task->m_timer.m_iDuration == 0 &&
           task->m_timer.m_bIsActive == 0 &&
           task->m_timer.m_bIsStopped == 0);
    assert(task->GetTaskType() == 934);
    assert(g_runNamedCtors.empty());

    // MakeAbortable without anim: true, no delegation.
    assert(task->MakeAbortable(Ped(), 3, nullptr));
    assert(g_abortCalls.empty());

    // ProcessPed far, first call: stand-still stack task,
    // heading stored, bit0 cleared, deadline now+2000, slide
    // components speed*delta projected on right/forward. The
    // poisoned end time would never arm/expire, so set the
    // -1 the original relies on the allocation providing.
    Put<int32>(task, 0x8C, -1);
    assert(!task->ProcessPed(Ped()));
    assert(g_standStillCtors.size() == 1 &&
           g_standStillCtors[0].time == 777 &&
           !g_standStillCtors[0].a && !g_standStillCtors[0].b &&
           g_standStillCtors[0].radius == 8.0f);
    assert(g_standStillProcessCalls == 1 &&
           g_standStillDtorCalls == 1);
    assert(g_primaryAbortCalls.empty()); // not a player
    assert(Get<float>(g_ped.b, 0x6C8) == 1.25f);
    assert(Flags(task) == 0xA8);
    assert(EndTime(task) == 12000);
    assert(Near(Get<float>(g_ped.b, 0x634), 1.0f));
    assert(Near(Get<float>(g_ped.b, 0x638), 1.5f));
    assert(g_runNamedProcessCalls == 0);

    // Second call: no stand-still again; expiry is unsigned
    // m_nEndTime < now.
    timerMs = 12000;
    assert(!task->ProcessPed(Ped()));
    assert(g_standStillCtors.size() == 1);
    timerMs = 12001;
    assert(task->ProcessPed(Ped()));

    // Clone without anim: fields copied, end time poison again.
    Task* clone = static_cast<Task*>(task->Clone());
    assert(clone != task);
    assert(Get<CVector>(clone, 0x74).y == 3.0f);
    assert(Get<float>(clone, 0x80) == 1.25f &&
           Get<float>(clone, 0x84) == 0.5f);
    assert(Flags(clone) == 0xA9);
    assert(EndTime(clone) == static_cast<int32>(0xABABABAB));
    delete clone;
    delete task;
    assert(g_deleteCalls == 2);

    // Anim ctor: base args forced, flags |3, end time -1.
    ResetFakes();
    task = new Task(CVector(0.0f, 0.0f, 0.0f), 0.5f, 0.25f,
                    "WALK", "PED", 0x123, 2.5f, true, 5000);
    assert(g_runNamedCtors.size() == 1 &&
           std::strcmp(g_runNamedCtors[0].animName, "WALK") == 0 &&
           std::strcmp(g_runNamedCtors[0].animGroupName, "PED") ==
               0 &&
           g_runNamedCtors[0].flags == 0x123 &&
           g_runNamedCtors[0].blendDelta == 2.5f &&
           g_runNamedCtors[0].time == 5000 &&
           !g_runNamedCtors[0].dontInterrupt &&
           g_runNamedCtors[0].runInSequence &&
           !g_runNamedCtors[0].offsetAtEnd &&
           !g_runNamedCtors[0].holdLastFrame);
    assert(Flags(task) == 0xAB);
    assert(EndTime(task) == -1);
    assert(std::strcmp(task->m_animName, "WALK") == 0);
    assert(task->m_flags == 0x123 && task->m_iTime == 5000);

    // MakeAbortable with anim delegates and returns its result.
    g_abortResult = false;
    assert(!task->MakeAbortable(Ped(), 7, nullptr));
    assert(g_abortCalls.size() == 1 &&
           g_abortCalls[0].self == task &&
           g_abortCalls[0].ped == Ped() &&
           g_abortCalls[0].priority == 7 &&
           g_abortCalls[0].event == nullptr);

    // Anim not finished: deadline stays -1, close target does
    // not finish the task.
    g_animFinished = false;
    Put<float>(g_ped.b, 0x6C4, 0.5f);
    assert(!task->ProcessPed(Ped()));
    assert(g_runNamedProcessCalls == 1);
    assert(EndTime(task) == -1);
    assert(Near(Get<float>(g_ped.b, 0x634), 0.0f) &&
           Near(Get<float>(g_ped.b, 0x638), 0.0f));

    // Anim finished + close + heading aligned: deadline armed
    // now+500 and the task finishes.
    g_animFinished = true;
    assert(task->ProcessPed(Ped()));
    assert(EndTime(task) == 10500);
    assert(g_limitCalls >= 1);

    // Clone with anim: only runInSequence survives the base
    // bools; names/flags/blend/time copied, end time -1.
    Put<uint8>(task, 0x18,
               static_cast<uint8>(Get<uint8>(task, 0x18) | 0x26));
    clone = static_cast<Task*>(task->Clone());
    assert(g_runNamedCtors.size() == 2 &&
           !g_runNamedCtors[1].dontInterrupt &&
           g_runNamedCtors[1].runInSequence &&
           !g_runNamedCtors[1].offsetAtEnd &&
           !g_runNamedCtors[1].holdLastFrame &&
           g_runNamedCtors[1].flags == 0x123 &&
           g_runNamedCtors[1].time == 5000);
    assert(Flags(clone) == 0xAB && EndTime(clone) == -1);
    delete clone;
    delete task;

    // Player first ProcessPed: primary task MakeAbortable
    // (ped, 2, nullptr) via vtable slot 7.
    ResetFakes();
    g_isPlayer = true;
    task = new Task(CVector(2.0f, 0.0f, 0.0f), 1.0f, 1.0f);
    assert(!task->ProcessPed(Ped()));
    assert(g_primaryAbortCalls.size() == 1 &&
           g_primaryAbortCalls[0].self == g_primaryTask.b &&
           g_primaryAbortCalls[0].ped == Ped() &&
           g_primaryAbortCalls[0].priority == 2 &&
           g_primaryAbortCalls[0].event == nullptr);
    delete task;

    // Non-identity projection includes dz: right (1,0,2),
    // forward (0,1,3), delta (2,3,4), speed 0.5.
    ResetFakes();
    Put<float>(g_matrix.b, 0x08, 2.0f); // right.z
    Put<float>(g_matrix.b, 0x18, 3.0f); // forward.z
    task = new Task(CVector(2.0f, 3.0f, 4.0f), 0.0f, 0.5f);
    Put<int32>(task, 0x8C, -1);
    assert(!task->ProcessPed(Ped()));
    assert(Near(Get<float>(g_ped.b, 0x634), 5.0f));
    assert(Near(Get<float>(g_ped.b, 0x638), 7.5f));
    delete task;

    // Close but heading not aligned: not finished. No matrix:
    // position falls back to ped+0x08.
    ResetFakes();
    Put<void*>(g_ped.b, 0x18, nullptr);
    Put<CVector>(g_ped.b, 0x08, CVector(1.0f, 1.0f, 1.0f));
    Put<float>(g_ped.b, 0x6C4, 2.0f);
    task = new Task(CVector(1.0f, 1.0f, 9.0f), 0.0f, 1.0f);
    Put<int32>(task, 0x8C, -1);
    assert(!task->ProcessPed(Ped())); // |2.0 - 0.0| >= 0.1
    Put<float>(g_ped.b, 0x6C4, 0.05f);
    assert(task->ProcessPed(Ped()));
    delete task;

    // Destructor cleans up a live anim association (inherited
    // CTaskSimpleAnim body).
    ResetFakes();
    task = new Task(CVector(0.0f, 0.0f, 0.0f), 0.0f, 1.0f);
    Put<void*>(task, 0x10, g_anim.b);
    Put<float>(g_anim.b, 0x30, 1.0f);
    Put<float>(g_anim.b, 0x34, 0.5f);
    delete task;
    assert(g_finishCalls.size() == 1 &&
           g_finishCalls[0].assoc == g_anim.b &&
           g_finishCalls[0].data == nullptr);
    assert((Get<uint16>(g_anim.b, 0x46) & 4) != 0);
    assert(Get<float>(g_anim.b, 0x34) == -1.0f);

    std::printf("test_task_simple_slide_to_coord: OK\n");
    return 0;
}
