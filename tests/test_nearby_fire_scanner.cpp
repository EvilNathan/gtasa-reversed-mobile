// Host tests for CNearbyFireScanner (reversed, NOT verified
// on device). Stubs for already-reversed symbols are weak
// (front, out-of-line) so real definitions win when linked.
// No libc/libm/std::/new/delete/vtable/typeinfo stubs: the
// fake task carries a test-local function table (its value is
// never asserted) and stack events are identified by a tag
// byte the ctor stubs plant.
#undef NDEBUG
#include "../source/game/Peds/NearbyFireScanner.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <limits>
#include <string>
#include <vector>

#include "../source/game/Core/FireManager.h" // CFire, CFireManager

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);  \
            failures++;                                                 \
        }                                                               \
    } while (0)

// ---- controllable stub state ----
static std::vector<std::string> calls;
static std::vector<void*> simplestQueue;
static std::vector<bool> isGoToQueue;
static void* stubActiveTask = nullptr;
static CFire* stubFire = nullptr;
static CVector lastFindPos;
static bool lastFindA = true, lastFindB = true;
struct EventRec {
    std::string kind;
    CVector pos;
    float strength;
    int32 moveState;
};
static std::vector<EventRec> constructed;
static std::vector<std::string> added;
static std::vector<void*> addedGroups;
static std::vector<bool> addedPriority;
static std::vector<std::string> destructed;

// ---- weak stubs (reversed symbols, out-of-line) ----
uint32 stubTimeMs asm("_ZN6CTimer22m_snTimeInMillisecondsE")
    __attribute__((weak));
alignas(8) char stubFireManager[sizeof(CFireManager)]
    asm("gFireManager") __attribute__((weak));

static void* PopPtr(std::vector<void*>& q) {
    if (q.empty())
        return nullptr;
    void* v = q.front();
    q.erase(q.begin());
    return v;
}

__attribute__((weak)) void* StubGetSimplest(const void* self)
    asm("_ZNK12CTaskManager21GetSimplestActiveTaskEv");
__attribute__((weak)) void* StubGetSimplest(const void* self) {
    calls.push_back("simplest");
    (void)self;
    return PopPtr(simplestQueue);
}
__attribute__((weak)) void* StubGetActive(const void* self)
    asm("_ZNK12CTaskManager13GetActiveTaskEv");
__attribute__((weak)) void* StubGetActive(const void* self) {
    calls.push_back("active");
    (void)self;
    return stubActiveTask;
}
__attribute__((weak)) bool StubIsGoTo(const void* task)
    asm("_ZN5CTask10IsGoToTaskEPKS_");
__attribute__((weak)) bool StubIsGoTo(const void* task) {
    calls.push_back("goto");
    (void)task;
    if (isGoToQueue.empty())
        return false;
    bool v = isGoToQueue.front();
    isGoToQueue.erase(isGoToQueue.begin());
    return v;
}
__attribute__((weak)) CFire* StubFindNearestFire(
    void* self, const CVector& pos, bool a, bool b)
    asm("_ZN12CFireManager15FindNearestFireERK7CVectorbb");
__attribute__((weak)) CFire* StubFindNearestFire(
    void* self, const CVector& pos, bool a, bool b) {
    calls.push_back("find");
    CHECK(self == static_cast<void*>(stubFireManager));
    lastFindPos = pos;
    lastFindA = a;
    lastFindB = b;
    return stubFire;
}
__attribute__((weak)) bool StubEventGroupAdd(void* group,
                                              void* event,
                                              bool priority)
    asm("_ZN11CEventGroup3AddER6CEventb");
__attribute__((weak)) bool StubEventGroupAdd(void* group,
                                              void* event,
                                              bool priority) {
    calls.push_back("add");
    added.push_back(static_cast<char*>(event)[0] == 'N'
                        ? "nearby"
                        : "potential");
    addedGroups.push_back(group);
    addedPriority.push_back(priority);
    return true;
}
__attribute__((weak)) void StubFireNearbyCtor(void* self,
                                               const CVector& pos)
    asm("_ZN16CEventFireNearbyC1ERK7CVector");
__attribute__((weak)) void StubFireNearbyCtor(void* self,
                                               const CVector& pos) {
    calls.push_back("ctor-nearby");
    static_cast<char*>(self)[0] = 'N';
    constructed.push_back({"nearby", pos, 0.0f, 0});
}
__attribute__((weak)) void StubFireNearbyDtor(void* self)
    asm("_ZN16CEventFireNearbyD1Ev");
__attribute__((weak)) void StubFireNearbyDtor(void* self) {
    calls.push_back("dtor-nearby");
    CHECK(static_cast<char*>(self)[0] == 'N');
    destructed.push_back("nearby");
}
__attribute__((weak)) void StubPotentialCtor(void* self,
                                              const CVector& pos,
                                              float strength,
                                              int32 moveState)
    asm("_ZN27CEventPotentialWalkIntoFireC1ERK7CVectorfi");
__attribute__((weak)) void StubPotentialCtor(void* self,
                                              const CVector& pos,
                                              float strength,
                                              int32 moveState) {
    calls.push_back("ctor-potential");
    static_cast<char*>(self)[0] = 'P';
    constructed.push_back({"potential", pos, strength, moveState});
}
__attribute__((weak)) void StubPotentialDtor(void* self)
    asm("_ZN27CEventPotentialWalkIntoFireD1Ev");
__attribute__((weak)) void StubPotentialDtor(void* self) {
    calls.push_back("dtor-potential");
    CHECK(static_cast<char*>(self)[0] == 'P');
    destructed.push_back("potential");
}

// ---- fake ped / task ----
alignas(8) static char pedBuf[0x600];
alignas(8) static char intelBuf[0x100];
alignas(8) static char matrixBuf[0x40];

template <typename T>
static T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + off);
}

struct FakeTask {
    void** vptr;     // 0x00
    void* parent;    // 0x08
    int32 moveState; // 0x10
    int32 type;      // 0x14
};
static void* fakeTaskTable[6];
static int32 FakeGetTaskType(const void* self) {
    calls.push_back("type");
    return static_cast<const FakeTask*>(self)->type;
}
static void InitTask(FakeTask& t, int32 type, int32 moveState) {
    std::memset(&t, 0, sizeof(t));
    fakeTaskTable[5] = reinterpret_cast<void*>(&FakeGetTaskType);
    t.vptr = fakeTaskTable;
    t.type = type;
    t.moveState = moveState;
}

static CNearbyFireScanner scanner;
static CFire fire;
static FakeTask simplestTask, activeTask;

static void Reset() {
    calls.clear();
    simplestQueue.clear();
    isGoToQueue.clear();
    constructed.clear();
    added.clear();
    addedGroups.clear();
    addedPriority.clear();
    destructed.clear();
    stubActiveTask = nullptr;
    stubFire = nullptr;
    stubTimeMs = 1000;
    std::memset(pedBuf, 0, sizeof(pedBuf));
    std::memset(intelBuf, 0, sizeof(intelBuf));
    std::memset(matrixBuf, 0, sizeof(matrixBuf));
    At<void*>(pedBuf, 0x538) = intelBuf;
    // Expired timer: active, start 0, duration 0.
    scanner.m_timer.m_iStartTime = 0;
    scanner.m_timer.m_iDuration = 0;
    scanner.m_timer.m_bIsActive = 1;
    scanner.m_timer.m_bIsStopped = 0;
    std::memset(static_cast<void*>(&fire), 0, sizeof(fire));
    fire.m_Strength = 2.5f;
    InitTask(simplestTask, 900, 7);
    InitTask(activeTask, 900, 3);
}

static const CPed& Ped() {
    return *reinterpret_cast<const CPed*>(pedBuf);
}
static void SetFire(float x, float y, float z) {
    fire.m_vLocation = CVector(x, y, z);
    stubFire = &fire;
}
static void QueueGoTo() {
    simplestQueue = {&simplestTask, &simplestTask};
    isGoToQueue = {true, true};
    stubActiveTask = &activeTask;
}
static bool Saw(const char* s) {
    for (const std::string& c : calls)
        if (c == s)
            return true;
    return false;
}
static int Count(const char* s) {
    int n = 0;
    for (const std::string& c : calls)
        if (c == s)
            n++;
    return n;
}

int main() {
    // Ctor zeroes the timer fields; GetTimer.
    {
        alignas(8) char buf[sizeof(CNearbyFireScanner)];
        std::memset(buf, 0xAB, sizeof(buf));
        CNearbyFireScanner* s = new (buf) CNearbyFireScanner();
        CHECK(s->m_timer.m_iStartTime == 0);
        CHECK(s->m_timer.m_iDuration == 0);
        CHECK(s->m_timer.m_bIsActive == 0);
        CHECK(s->m_timer.m_bIsStopped == 0);
        CHECK(s->GetTimer() == &s->m_timer);
        s->~CNearbyFireScanner();
    }

    // Timer gate: not yet expired -> nothing runs.
    Reset();
    scanner.m_timer.m_iStartTime = 1000;
    scanner.m_timer.m_iDuration = 100;
    stubTimeMs = 1050;
    scanner.ScanForNearbyFires(Ped());
    CHECK(calls.empty());
    CHECK(scanner.m_timer.m_iStartTime == 1000);

    // Expiry equality proceeds and restarts with 100 ms.
    Reset();
    scanner.m_timer.m_iStartTime = 1000;
    scanner.m_timer.m_iDuration = 100;
    stubTimeMs = 1100;
    scanner.ScanForNearbyFires(Ped());
    CHECK(Saw("find"));
    CHECK(scanner.m_timer.m_iStartTime == 1100);
    CHECK(scanner.m_timer.m_iDuration == 100);
    CHECK(scanner.m_timer.m_bIsActive == 1);

    // Inactive + stopped: starts fresh, proceeds immediately
    // despite the stale duration.
    Reset();
    scanner.m_timer.m_bIsActive = 0;
    scanner.m_timer.m_bIsStopped = 1;
    scanner.m_timer.m_iDuration = 99999;
    stubTimeMs = 5000;
    scanner.ScanForNearbyFires(Ped());
    CHECK(Saw("find"));
    CHECK(scanner.m_timer.m_bIsStopped == 0);
    CHECK(scanner.m_timer.m_iStartTime == 5000);
    CHECK(scanner.m_timer.m_iDuration == 100);

    // Active + stopped: resumes with old duration, still gated.
    Reset();
    scanner.m_timer.m_bIsStopped = 1;
    scanner.m_timer.m_iDuration = 100;
    stubTimeMs = 5000;
    scanner.ScanForNearbyFires(Ped());
    CHECK(calls.empty());
    CHECK(scanner.m_timer.m_iStartTime == 5000);
    CHECK(scanner.m_timer.m_bIsStopped == 0);
    stubTimeMs = 5100;
    scanner.ScanForNearbyFires(Ped());
    CHECK(Saw("find"));

    // Close fire + go-to: both events, in order, with the
    // sampled move state and fire strength.
    Reset();
    SetFire(3.0f, 0.0f, 1.0f);
    QueueGoTo();
    scanner.ScanForNearbyFires(Ped());
    CHECK(added.size() == 2);
    CHECK(added[0] == "nearby" && added[1] == "potential");
    CHECK(addedGroups[0] == intelBuf + 0xC8);
    CHECK(addedGroups[1] == intelBuf + 0xC8);
    CHECK(!addedPriority[0] && !addedPriority[1]);
    CHECK(constructed[0].pos.x == 3.0f);
    CHECK(constructed[1].strength == 2.5f);
    CHECK(constructed[1].moveState == 7);
    CHECK(destructed.size() == 2);
    CHECK(!lastFindA && !lastFindB);

    // Mid-range fire: nearby only.
    Reset();
    SetFire(10.0f, 0.0f, 0.0f);
    QueueGoTo();
    scanner.ScanForNearbyFires(Ped());
    CHECK(added.size() == 1 && added[0] == "nearby");

    // Far fire: no events, second phase still runs.
    Reset();
    SetFire(30.0f, 0.0f, 0.0f);
    QueueGoTo();
    scanner.ScanForNearbyFires(Ped());
    CHECK(added.empty());
    CHECK(Saw("type") && Count("simplest") == 2 &&
          Count("goto") == 2);

    // No fire: no events, but the potential phase still calls
    // GetTaskType/GetSimplest/IsGoTo (quirk).
    Reset();
    QueueGoTo();
    scanner.ScanForNearbyFires(Ped());
    CHECK(added.empty());
    CHECK(Saw("type") && Count("simplest") == 2 &&
          Count("goto") == 2);

    // Active task WalkRoundFire (514): nearby only, and the
    // second simplest-task sample never happens.
    Reset();
    SetFire(1.0f, 0.0f, 0.0f);
    QueueGoTo();
    activeTask.type = 514;
    scanner.ScanForNearbyFires(Ped());
    CHECK(added.size() == 1 && added[0] == "nearby");
    CHECK(Count("simplest") == 1);

    // No active task: nearby only, no type check.
    Reset();
    SetFire(1.0f, 0.0f, 0.0f);
    simplestQueue = {&simplestTask};
    isGoToQueue = {true};
    scanner.ScanForNearbyFires(Ped());
    CHECK(added.size() == 1 && added[0] == "nearby");
    CHECK(!Saw("type"));

    // Second simplest null: potential blocked.
    Reset();
    SetFire(1.0f, 0.0f, 0.0f);
    simplestQueue = {&simplestTask, nullptr};
    isGoToQueue = {true};
    stubActiveTask = &activeTask;
    scanner.ScanForNearbyFires(Ped());
    CHECK(added.size() == 1 && added[0] == "nearby");

    // Move state defaults to 1 when the first sample is not a
    // go-to task, even if the second sample is.
    Reset();
    SetFire(1.0f, 0.0f, 0.0f);
    simplestQueue = {&simplestTask, &simplestTask};
    isGoToQueue = {false, true};
    stubActiveTask = &activeTask;
    scanner.ScanForNearbyFires(Ped());
    CHECK(added.size() == 2);
    CHECK(constructed[1].moveState == 1);

    // Boundaries: |dz| == 2 blocks both; dist == 20 blocks
    // nearby; dist == 4 blocks potential only.
    Reset();
    SetFire(1.0f, 0.0f, 2.0f);
    QueueGoTo();
    scanner.ScanForNearbyFires(Ped());
    CHECK(added.empty());
    Reset();
    SetFire(20.0f, 0.0f, 0.0f);
    QueueGoTo();
    scanner.ScanForNearbyFires(Ped());
    CHECK(added.empty());
    Reset();
    SetFire(4.0f, 0.0f, 0.0f);
    QueueGoTo();
    scanner.ScanForNearbyFires(Ped());
    CHECK(added.size() == 1 && added[0] == "nearby");

    // Matrix position wins over ped+0x08.
    Reset();
    At<void*>(pedBuf, 0x18) = matrixBuf;
    At<CVector>(matrixBuf, 0x30) = CVector(100.0f, 0.0f, 0.0f);
    At<CVector>(pedBuf, 0x8) = CVector(0.0f, 0.0f, 0.0f);
    SetFire(101.0f, 0.0f, 0.0f);
    QueueGoTo();
    scanner.ScanForNearbyFires(Ped());
    CHECK(lastFindPos.x == 100.0f);
    CHECK(added.size() == 2);

    // NaN dz queues both events (b.ge quirk).
    Reset();
    SetFire(1.0f, 0.0f,
            std::numeric_limits<float>::quiet_NaN());
    QueueGoTo();
    scanner.ScanForNearbyFires(Ped());
    CHECK(added.size() == 2);

    if (failures == 0)
        std::printf("test_nearby_fire_scanner: all checks passed\n");
    return failures ? 1 : 0;
}
