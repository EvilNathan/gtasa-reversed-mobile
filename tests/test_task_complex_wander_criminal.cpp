// Host tests for CTaskComplexWanderCriminal
// (source/game/Task/TaskComplexWanderCriminal.cpp). Recording
// fakes for every external; stubs for already-reversed symbols
// are weak (attribute in front of the out-of-line definition),
// the not-yet-reversed CTaskComplex base slots are strong
// fakes (they override the weak inert stubs in
// collision_stubs.cpp). No libc/libm/std:: or vtable/typeinfo
// stubs for this class (base typeinfo is weak); rand/srand are
// the real libc ones, reseeded to predict each draw.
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

#include "game/Task/TaskComplexWanderCriminal.h"

#define CHECK(x)                                                     \
    do {                                                             \
        if (!(x)) {                                                  \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #x);  \
            std::exit(1);                                            \
        }                                                            \
    } while (0)

namespace {
struct Raw {
    alignas(8) char b[0x1000];
    Raw() { std::memset(b, 0, sizeof(b)); }
};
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

Raw g_ped, g_matrix, g_intel, g_taskBuf;
Raw g_veh[4], g_vehMatrix[4];
int g_wanderCtorCalls = 0, g_wanderDtorCalls = 0;
std::size_t g_allocSize = 0;
int g_allocCount = 0, g_freeCount = 0;
void* g_stealable[4];
int g_stealableCount = 0;
int g_stealableCalls = 0;
void* g_lastStealableVeh = nullptr;
const void* g_lastStealablePed = nullptr;
char g_eventLog[64];
void* g_eventVehicle = nullptr;
void* g_addGroup = nullptr;
void* g_addEvent = nullptr;
bool g_addFlag = true;

extern "C" {
extern uint32 timerNow asm("_ZN6CTimer22m_snTimeInMillisecondsE");
__attribute__((weak)) uint32 timerNow
    asm("_ZN6CTimer22m_snTimeInMillisecondsE") = 0;
__attribute__((weak)) char wanderTypeInfo[32]
    asm("_ZTI18CTaskComplexWander");
__attribute__((weak)) float wanderTargetRadius
    asm("_ZN18CTaskComplexWander16ms_fTargetRadiusE") = 0.5f;
} // extern "C"

void Reset() {
    for (Raw* r : {&g_ped, &g_matrix, &g_intel, &g_taskBuf})
        std::memset(r->b, 0, sizeof(r->b));
    for (int i = 0; i < 4; ++i) {
        std::memset(g_veh[i].b, 0, sizeof(g_veh[i].b));
        std::memset(g_vehMatrix[i].b, 0,
                    sizeof(g_vehMatrix[i].b));
    }
    timerNow = 1000;
    g_wanderCtorCalls = g_wanderDtorCalls = 0;
    g_allocSize = 0;
    g_allocCount = g_freeCount = 0;
    g_stealableCount = g_stealableCalls = 0;
    g_lastStealableVeh = nullptr;
    g_lastStealablePed = nullptr;
    g_eventLog[0] = '\0';
    g_eventVehicle = g_addGroup = g_addEvent = nullptr;
    g_addFlag = true;
    // Ped at origin via matrix, intelligence wired up.
    Put<void*>(g_ped.b, 0x18, g_matrix.b);
    Put<CVector>(g_matrix.b, 0x30, CVector(0, 0, 0));
    Put<void*>(g_ped.b, 0x538, g_intel.b);
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CTaskComplexWanderCriminalTail&
Tail(CTaskComplexWanderCriminal* task) {
    return *reinterpret_cast<CTaskComplexWanderCriminalTail*>(
        task);
}
// Nearby vehicle slot i (intelligence+0x190) at (x,y,z) via
// its matrix; stealable registers it with the fake.
void SetVehicle(int slot, int veh, float x, float y, float z,
                bool stealable) {
    Put<void*>(g_veh[veh].b, 0x18, g_vehMatrix[veh].b);
    Put<CVector>(g_vehMatrix[veh].b, 0x30, CVector(x, y, z));
    Put<void*>(g_intel.b, 0x190 + slot * 8, g_veh[veh].b);
    if (stealable)
        g_stealable[g_stealableCount++] = g_veh[veh].b;
}
void LogEvent(char c) {
    std::size_t n = std::strlen(g_eventLog);
    g_eventLog[n] = c;
    g_eventLog[n + 1] = '\0';
}
// Seed whose first rand() draw passes/fails the 0.2 gate.
unsigned SeedForGate(bool pass) {
    for (unsigned seed = 1; seed < 100000; ++seed) {
        std::srand(seed);
        float frac = static_cast<float>(std::rand()) *
                     4.656612873077393e-10f;
        if ((frac < 0.2f) == pass)
            return seed;
    }
    CHECK(false);
    return 0;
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
    Put<void*>(self, 0x10, nullptr);
    Put<int32>(self, 0x18, moveState);
    Put<uint8>(self, 0x1C, dir);
    Put<float>(self, 0x20, radius);
    Put<uint16>(self, 0x24, 0xFFFF);
    Put<uint16>(self, 0x28, 0xFFFF);
    Put<int32>(self, 0x2C, 0);
    Put<uint8>(self, 0x30, sensibly ? 1 : 0);
}
__attribute__((weak)) void StubWanderDtor(void*)
    asm("_ZN18CTaskComplexWanderD2Ev");
__attribute__((weak)) void StubWanderDtor(void*) {
    ++g_wanderDtorCalls;
}
__attribute__((weak)) int32 StubWanderTaskType(const void*)
    asm("_ZNK18CTaskComplexWander11GetTaskTypeEv");
__attribute__((weak)) int32 StubWanderTaskType(const void*) {
    return 912;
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
__attribute__((weak)) bool StubIsVehicleStealable(const void* veh,
                                                  const void* ped)
    asm("_ZN13CCarEnterExit18IsVehicleStealableERK8CVehicleRK4CPed");
__attribute__((weak)) bool StubIsVehicleStealable(const void* veh,
                                                  const void* ped) {
    ++g_stealableCalls;
    g_lastStealableVeh = const_cast<void*>(veh);
    g_lastStealablePed = ped;
    for (int i = 0; i < g_stealableCount; ++i)
        if (g_stealable[i] == veh)
            return true;
    return false;
}
__attribute__((weak)) void StubEventCtor(void*, void* vehicle)
    asm("_ZN20CEventVehicleToStealC1EP8CVehicle");
__attribute__((weak)) void StubEventCtor(void*, void* vehicle) {
    LogEvent('C');
    g_eventVehicle = vehicle;
}
__attribute__((weak)) void StubEventDtor(void*)
    asm("_ZN20CEventVehicleToStealD1Ev");
__attribute__((weak)) void StubEventDtor(void*) { LogEvent('D'); }
__attribute__((weak)) void StubEventGroupAdd(void* group,
                                             void* event, bool flag)
    asm("_ZN11CEventGroup3AddER6CEventb");
__attribute__((weak)) void StubEventGroupAdd(void* group,
                                             void* event,
                                             bool flag) {
    LogEvent('A');
    g_addGroup = group;
    g_addEvent = event;
    g_addFlag = flag;
}
} // extern "C"

// --- strong fakes (base not yet reversed) -----------------------
extern "C" {
void FakeSetSubTask(void*, void*)
    asm("_ZN12CTaskComplex10SetSubTaskEP5CTask");
void FakeSetSubTask(void*, void*) {}
bool FakeComplexAbort(void*, void*, int32, const void*)
    asm("_ZN12CTaskComplex13MakeAbortableEP4CPediPK6CEvent");
bool FakeComplexAbort(void*, void*, int32, const void*) {
    return false;
}
void* FakeGetSubTask(const void*)
    asm("_ZNK12CTaskComplex10GetSubTaskEv");
void* FakeGetSubTask(const void*) { return nullptr; }
bool FakeIsSimple(const void*)
    asm("_ZNK12CTaskComplex12IsSimpleTaskEv");
bool FakeIsSimple(const void*) { return false; }
} // extern "C"

int main() {
    CHECK(CTaskComplexWanderCriminal::ms_iScanPeriod == 50);
    CHECK(CTaskComplexWanderCriminal::ms_iStealCarScanFreeTime ==
          30000);

    // Ctor: base fields, timer/scan time zeroed, pad bytes
    // untouched (quirk).
    Reset();
    std::memset(g_taskBuf.b, 0xAA, 0x48);
    {
        auto* task = ::new (g_taskBuf.b)
            CTaskComplexWanderCriminal(4, 3, true);
        CHECK(g_wanderCtorCalls == 1);
        CHECK(task->m_iMoveState == 4 && task->m_iDir == 3);
        CHECK(task->m_targetRadius == 0.5f);
        CHECK(task->m_bWanderSensibly == 1);
        CHECK(Tail(task).m_timer.m_iStartTime == 0);
        CHECK(Tail(task).m_timer.m_iDuration == 0);
        CHECK(Tail(task).m_timer.m_bIsActive == 0);
        CHECK(Tail(task).m_timer.m_bIsStopped == 0);
        CHECK(Tail(task).m_iMinNextStealCarScanTime == 0);
        CHECK(Get<uint8>(task, 0x3E) == 0xAA);
        CHECK(Get<uint8>(task, 0x3F) == 0xAA);
        CHECK(Get<uint8>(task, 0x44) == 0xAA);
        CHECK(Get<uint8>(task, 0x47) == 0xAA);
        CHECK(task->GetWanderType() == 3);
        task->~CTaskComplexWanderCriminal();
        CHECK(g_wanderDtorCalls == 1);
    }

    // Clone: move/dir/sensibly copied, nodes/timer/scan time
    // fresh (quirks).
    Reset();
    {
        auto* task = ::new (g_taskBuf.b)
            CTaskComplexWanderCriminal(6, 7, false);
        task->m_NextNode = CNodeAddress(1, 2);
        Tail(task).m_timer.m_bIsActive = 1;
        Tail(task).m_iMinNextStealCarScanTime = 99999;
        CTask* clone = task->Clone();
        CHECK(g_allocCount == 1 && g_allocSize == 0x48);
        auto* c =
            static_cast<CTaskComplexWanderCriminal*>(clone);
        CHECK(c->m_iMoveState == 6 && c->m_iDir == 7);
        CHECK(c->m_bWanderSensibly == 0);
        CHECK(c->m_targetRadius == 0.5f);
        CHECK(c->m_NextNode.Region == 0xFFFF);
        CHECK(Tail(c).m_timer.m_bIsActive == 0);
        CHECK(Tail(c).m_iMinNextStealCarScanTime == 0);
        CHECK(c->GetWanderType() == 3);
        delete clone;
        CHECK(g_freeCount == 1 && g_wanderDtorCalls == 1);
        task->~CTaskComplexWanderCriminal();
    }

    // First ScanForStuff: timer armed for the scan period,
    // scan time = now + random delay under the free time, no
    // look yet. Stopped flag on an inactive timer is resumed
    // by the out-of-time check (quirk).
    Reset();
    {
        auto* task = ::new (g_taskBuf.b)
            CTaskComplexWanderCriminal(4, 0, true);
        Tail(task).m_timer.m_bIsStopped = 1;
        SetVehicle(0, 0, 1, 0, 0, true);
        std::srand(42);
        int32 delay = static_cast<int32>(
            static_cast<float>(std::rand() & 0xFFFF) *
            1.52587890625e-05f * 30000.0f);
        std::srand(42);
        task->ScanForStuff(Ped());
        CHECK(Tail(task).m_timer.m_bIsActive == 1);
        CHECK(Tail(task).m_timer.m_bIsStopped == 0);
        CHECK(Tail(task).m_timer.m_iStartTime == 1000);
        CHECK(Tail(task).m_timer.m_iDuration == 50);
        CHECK(Tail(task).m_iMinNextStealCarScanTime ==
              1000 + delay);
        CHECK(delay >= 0 && delay < 30000);
        CHECK(g_stealableCalls == 0);
        task->~CTaskComplexWanderCriminal();
    }

    // ScanForStuff cadence: before expiry nothing; at expiry
    // the timer restarts and the look runs only once the scan
    // time is reached (unsigned compare).
    Reset();
    {
        auto* task = ::new (g_taskBuf.b)
            CTaskComplexWanderCriminal(4, 0, true);
        SetVehicle(0, 0, 1, 0, 0, true);
        Tail(task).m_timer.m_bIsActive = 1;
        Tail(task).m_timer.m_iStartTime = 1000;
        Tail(task).m_timer.m_iDuration = 50;
        Tail(task).m_iMinNextStealCarScanTime = 5000;
        timerNow = 1049;
        task->ScanForStuff(Ped());
        CHECK(Tail(task).m_timer.m_iStartTime == 1000);
        CHECK(g_stealableCalls == 0);
        timerNow = 1050; // expiry, scan time not reached
        task->ScanForStuff(Ped());
        CHECK(Tail(task).m_timer.m_iStartTime == 1050);
        CHECK(Tail(task).m_timer.m_iDuration == 50);
        CHECK(g_stealableCalls == 0);
        // Negative scan time is far future unsigned: no look.
        Tail(task).m_iMinNextStealCarScanTime = -1;
        timerNow = 1100;
        task->ScanForStuff(Ped());
        CHECK(g_stealableCalls == 0);
        // Scan time reached exactly: look runs, free time
        // re-armed from now.
        Tail(task).m_iMinNextStealCarScanTime = 1150;
        timerNow = 1150;
        std::srand(SeedForGate(true));
        task->ScanForStuff(Ped());
        CHECK(g_stealableCalls == 1);
        CHECK(Tail(task).m_timer.m_iStartTime == 1150);
        CHECK(Tail(task).m_iMinNextStealCarScanTime ==
              1150 + 30000);
        CHECK(std::strcmp(g_eventLog, "CAD") == 0);
        CHECK(g_eventVehicle == g_veh[0].b);
        task->~CTaskComplexWanderCriminal();
    }

    // LookForCarsToSteal: nearest stealable wins, nearer
    // non-stealable and empty slots skipped, event added to
    // intelligence+0xC8 with flag false, ctor/add/dtor order.
    Reset();
    {
        auto* task = ::new (g_taskBuf.b)
            CTaskComplexWanderCriminal(4, 0, true);
        SetVehicle(0, 0, 10, 0, 0, true);  // distSq 100
        SetVehicle(2, 1, 1, 0, 0, false);  // nearer, skipped
        SetVehicle(5, 2, 3, 4, 0, true);   // distSq 25, wins
        SetVehicle(15, 3, 0, 0, 6, true);  // distSq 36
        timerNow = 2000;
        std::srand(SeedForGate(true));
        task->LookForCarsToSteal(Ped());
        CHECK(g_stealableCalls == 4);
        CHECK(g_lastStealablePed == Ped());
        CHECK(std::strcmp(g_eventLog, "CAD") == 0);
        CHECK(g_eventVehicle == g_veh[2].b);
        CHECK(g_addGroup == g_intel.b + 0xC8);
        CHECK(g_addEvent != nullptr);
        CHECK(g_addFlag == false);
        CHECK(Tail(task).m_iMinNextStealCarScanTime == 32000);
        task->~CTaskComplexWanderCriminal();
    }

    // Equal squared distance: the earlier slot keeps the win
    // (strict <, quirk). No-matrix positions on both sides.
    Reset();
    {
        auto* task = ::new (g_taskBuf.b)
            CTaskComplexWanderCriminal(4, 0, true);
        Put<void*>(g_ped.b, 0x18, nullptr);
        Put<CVector>(g_ped.b, 0x08, CVector(0, 0, 0));
        SetVehicle(0, 0, 5, 0, 0, true);
        SetVehicle(1, 1, -5, 0, 0, true);
        Put<void*>(g_veh[1].b, 0x18, nullptr);
        Put<CVector>(g_veh[1].b, 0x08, CVector(-5, 0, 0));
        std::srand(SeedForGate(true));
        task->LookForCarsToSteal(Ped());
        CHECK(g_eventVehicle == g_veh[0].b);
        task->~CTaskComplexWanderCriminal();
    }

    // Probability gate suppresses the event but the free time
    // was already armed (quirk).
    Reset();
    {
        auto* task = ::new (g_taskBuf.b)
            CTaskComplexWanderCriminal(4, 0, true);
        SetVehicle(0, 0, 1, 0, 0, true);
        timerNow = 7000;
        std::srand(SeedForGate(false));
        task->LookForCarsToSteal(Ped());
        CHECK(g_eventLog[0] == '\0');
        CHECK(Tail(task).m_iMinNextStealCarScanTime == 37000);
        task->~CTaskComplexWanderCriminal();
    }

    // No stealable car: scan time untouched and rand() not
    // drawn.
    Reset();
    {
        auto* task = ::new (g_taskBuf.b)
            CTaskComplexWanderCriminal(4, 0, true);
        SetVehicle(3, 0, 1, 0, 0, false);
        Tail(task).m_iMinNextStealCarScanTime = 12345;
        std::srand(99);
        int expected = std::rand();
        std::srand(99);
        task->LookForCarsToSteal(Ped());
        CHECK(std::rand() == expected);
        CHECK(g_eventLog[0] == '\0');
        CHECK(Tail(task).m_iMinNextStealCarScanTime == 12345);
        task->~CTaskComplexWanderCriminal();
    }

    // Unsigned timer expiry across the 2^32 wrap.
    Reset();
    {
        auto* task = ::new (g_taskBuf.b)
            CTaskComplexWanderCriminal(4, 0, true);
        SetVehicle(0, 0, 1, 0, 0, true);
        Tail(task).m_timer.m_bIsActive = 1;
        Tail(task).m_timer.m_iStartTime =
            static_cast<int32>(0xFFFFFFF0u);
        Tail(task).m_timer.m_iDuration = 50; // expiry 34
        Tail(task).m_iMinNextStealCarScanTime = 0;
        timerNow = 33;
        task->ScanForStuff(Ped());
        CHECK(g_stealableCalls == 0);
        timerNow = 34;
        std::srand(SeedForGate(true));
        task->ScanForStuff(Ped());
        CHECK(g_stealableCalls == 1);
        CHECK(Tail(task).m_iMinNextStealCarScanTime == 30034);
        task->~CTaskComplexWanderCriminal();
    }

    std::printf("test_task_complex_wander_criminal OK\n");
    return 0;
}
