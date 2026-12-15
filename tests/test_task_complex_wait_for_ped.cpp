// Host tests for CTaskComplexWaitForPed
// (source/game/Task/TaskComplexWaitForPed.cpp). Recording
// fakes for every external; stubs for already-reversed
// symbols are weak (attribute in front of the definition),
// the not-yet-reversed ones are strong and live only here.
// No libc/libm/std::/global new/delete or vtable stubs for
// this class; the base typeinfo is provided like the other
// task tests. Reversed != verified: these tests pin the
// behaviour read from the disassembly, not the device.
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "game/Task/TaskComplexWaitForPed.h"

namespace {
int g_failures = 0;
void Check(bool ok, const char* expr, int line) {
    if (!ok) {
        std::printf("FAIL line %d: %s\n", line, expr);
        ++g_failures;
    }
}
#define CHECK(expr) Check((expr), #expr, __LINE__)
#define CHECK_F(a, b) \
    Check(std::fabs((a) - (b)) < 1e-5f, #a, __LINE__)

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
void SetPos(Raw& e, Raw& matrix, float x, float y, float z) {
    Put<void*>(e.b, 0x18, matrix.b);
    Put<float>(matrix.b, 0x30, x);
    Put<float>(matrix.b, 0x34, y);
    Put<float>(matrix.b, 0x38, z);
}

Raw g_ped, g_partner, g_pedIntel, g_partnerIntel, g_pedMatrix,
    g_partnerMatrix, g_sub, g_walk;
std::vector<std::size_t> g_allocSizes;
int g_registerCalls = 0, g_cleanupCalls = 0;
void* g_registerEntity = nullptr;
void** g_registerRef = nullptr;
int g_standStillCalls = 0;
int32 g_standStillTime = -1;
bool g_standStillA = true, g_standStillB = true;
float g_standStillRadius = 0;
bool g_alive = true;
void* g_walkTask = nullptr;
int32 g_findType = -1;
const void* g_findIntel = nullptr;
int g_eventCtorCalls = 0, g_eventDtorCalls = 0, g_addCalls = 0;
void* g_eventDeadPed = nullptr;
bool g_eventDrowned = true;
int32 g_eventTime = -1;
int16 g_addTaskType = -1;
void* g_addGroup = nullptr;
bool g_addFlag = true;
int g_matrixVecCalls = 0;
float g_angleArgs[4] = {0, 0, 0, 0};
float g_angleResult = 1.25f, g_limitResult = 2.5f;

void Reset() {
    for (Raw* r : {&g_ped, &g_partner, &g_pedIntel,
                   &g_partnerIntel, &g_pedMatrix, &g_partnerMatrix,
                   &g_sub, &g_walk}) {
        std::memset(r->b, 0, sizeof(r->b));
    }
    Put<void*>(g_ped.b, 0x538, g_pedIntel.b);
    Put<void*>(g_partner.b, 0x538, g_partnerIntel.b);
    SetPos(g_ped, g_pedMatrix, 0.0f, 0.0f, 0.0f);
    SetPos(g_partner, g_partnerMatrix, 10.0f, 0.0f, 0.0f);
    g_allocSizes.clear();
    g_registerCalls = g_cleanupCalls = 0;
    g_registerEntity = nullptr;
    g_registerRef = nullptr;
    g_standStillCalls = 0;
    g_standStillTime = -1;
    g_standStillA = g_standStillB = true;
    g_standStillRadius = 0;
    g_alive = true;
    g_walkTask = nullptr;
    g_findType = -1;
    g_findIntel = nullptr;
    g_eventCtorCalls = g_eventDtorCalls = g_addCalls = 0;
    g_eventDeadPed = nullptr;
    g_eventDrowned = true;
    g_eventTime = -1;
    g_addTaskType = -1;
    g_addGroup = nullptr;
    g_addFlag = true;
    g_matrixVecCalls = 0;
    g_angleArgs[0] = g_angleArgs[1] = g_angleArgs[2] =
        g_angleArgs[3] = 0;
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");
int32 timerMsFake asm("_ZN6CTimer22m_snTimeInMillisecondsE") = 0;
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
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
__attribute__((weak)) void StubEventCtor(void* self, void* deadPed,
                                         bool drowned, int32 time)
    asm("_ZN13CEventDeadPedC1EP4CPedbi");
__attribute__((weak)) void StubEventCtor(void* self, void* deadPed,
                                         bool drowned, int32 time) {
    ++g_eventCtorCalls;
    g_eventDeadPed = deadPed;
    g_eventDrowned = drowned;
    g_eventTime = time;
    Put<int16>(self, 0xE, 200);
}
__attribute__((weak)) void StubEventDtor(void*)
    asm("_ZN13CEventDeadPedD1Ev");
__attribute__((weak)) void StubEventDtor(void*) {
    ++g_eventDtorCalls;
}
struct Vec3Fake {
    float x, y, z;
};
__attribute__((weak)) Vec3Fake StubMatrixVec(const void* matrix,
                                             const Vec3Fake* vec)
    asm("_ZmlRK7CMatrixRK7CVector");
__attribute__((weak)) Vec3Fake StubMatrixVec(const void* matrix,
                                             const Vec3Fake* vec) {
    ++g_matrixVecCalls;
    // Identity rotation + matrix position (test matrix has
    // zeroes in the rotation rows, so add position only).
    return {vec->x + Get<float>(matrix, 0x30),
            vec->y + Get<float>(matrix, 0x34),
            vec->z + Get<float>(matrix, 0x38)};
}
__attribute__((weak)) float StubAngle(float x1, float y1, float x2,
                                      float y2)
    asm("_ZN8CGeneral27GetRadianAngleBetweenPointsEffff");
__attribute__((weak)) float StubAngle(float x1, float y1, float x2,
                                      float y2) {
    g_angleArgs[0] = x1;
    g_angleArgs[1] = y1;
    g_angleArgs[2] = x2;
    g_angleArgs[3] = y2;
    return g_angleResult;
}
__attribute__((weak)) float StubLimit(float)
    asm("_ZN8CGeneral16LimitRadianAngleEf");
__attribute__((weak)) float StubLimit(float) {
    return g_limitResult;
}
} // extern "C"

// --- strong stubs (not reversed yet) ----------------------------
extern "C" {
void* StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* StubTaskNew(std::size_t size) {
    g_allocSizes.push_back(size);
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size);
    return p;
}
void StubTaskDelete(void* p) asm("_ZN5CTaskdlEPv");
void StubTaskDelete(void* p) { std::free(p); }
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
void StubSerialize(void*) asm("_ZN5CTask9SerializeEv");
void StubSerialize(void*) {}
void StubStandStill(void*, int32 time, bool a, bool b, float radius)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
void StubStandStill(void*, int32 time, bool a, bool b, float radius) {
    ++g_standStillCalls;
    g_standStillTime = time;
    g_standStillA = a;
    g_standStillB = b;
    g_standStillRadius = radius;
}
uint8 StubIsAlive(const void*) asm("_ZNK4CPed7IsAliveEv");
uint8 StubIsAlive(const void*) { return g_alive ? 1 : 0; }
void* StubFindTask(const void* intel, int32 type)
    asm("_ZNK16CPedIntelligence14FindTaskByTypeEi");
void* StubFindTask(const void* intel, int32 type) {
    g_findIntel = intel;
    g_findType = type;
    return g_walkTask;
}
void StubEventGroupAdd(void* group, const void* event, bool flag)
    asm("_ZN11CEventGroup3AddER6CEventb");
void StubEventGroupAdd(void* group, const void* event, bool flag) {
    ++g_addCalls;
    g_addGroup = group;
    g_addFlag = flag;
    g_addTaskType = Get<int16>(event, 0xE);
}
} // extern "C"

int main() {
    // ctor / dtor / type / abortable / next
    Reset();
    timerMsFake = 1000;
    {
        CTaskComplexWaitForPed task(
            reinterpret_cast<CPed*>(g_partner.b), 0.75f, 20000, 1);
        CHECK(task.m_pPed ==
              reinterpret_cast<CPed*>(g_partner.b));
        CHECK_F(task.m_fRadius, 0.75f);
        CHECK(task.m_iTime == 20000);
        CHECK(task.m_bFacePed == 1);
        CHECK(task.m_timer.m_iStartTime == 0);
        CHECK(task.m_timer.m_iDuration == 0);
        CHECK(task.m_timer.m_bIsActive == 0);
        CHECK(task.m_timer.m_bIsStopped == 0);
        CHECK(g_registerCalls == 1);
        CHECK(g_registerEntity == g_partner.b);
        CHECK(g_registerRef ==
              reinterpret_cast<void**>(&task.m_pPed));
        CHECK(task.GetTaskType() == 1213);
        CHECK(task.MakeAbortable(
            reinterpret_cast<CPed*>(g_ped.b), 0, nullptr));
        CHECK(task.CreateNextSubTask(
                  reinterpret_cast<CPed*>(g_ped.b)) == nullptr);
    }
    CHECK(g_cleanupCalls == 1);
    Reset();
    {
        CTaskComplexWaitForPed task(nullptr, 3.0f, 500, 0);
        CHECK(g_registerCalls == 1); // unconditional (quirk)
        CHECK(g_registerEntity == nullptr);
        // Null partner: no subtask, timer not started.
        CHECK(task.CreateFirstSubTask(
                  reinterpret_cast<CPed*>(g_ped.b)) == nullptr);
        CHECK(task.m_timer.m_bIsActive == 0);
        CHECK(g_standStillCalls == 0);
        CHECK(task.ControlSubTask(
                  reinterpret_cast<CPed*>(g_ped.b)) == nullptr);
    }
    CHECK(g_cleanupCalls == 0); // null partner: no cleanup

    // Clone: timer resets, fields copied
    Reset();
    {
        CTaskComplexWaitForPed task(
            reinterpret_cast<CPed*>(g_partner.b), 7.5f, 1234, 1);
        task.m_timer.m_iStartTime = 99;
        task.m_timer.m_bIsActive = 1;
        g_registerCalls = 0;
        CTask* clone = task.Clone();
        CHECK(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x40);
        auto* c = static_cast<CTaskComplexWaitForPed*>(clone);
        CHECK(c->m_pPed == reinterpret_cast<CPed*>(g_partner.b));
        CHECK_F(c->m_fRadius, 7.5f);
        CHECK(c->m_iTime == 1234);
        CHECK(c->m_bFacePed == 1);
        CHECK(c->m_timer.m_iStartTime == 0);
        CHECK(c->m_timer.m_bIsActive == 0);
        CHECK(g_registerCalls == 1);
        delete c;
        CHECK(g_cleanupCalls == 1);
    }

    // CreateFirstSubTask: timer + stand-still subtask
    Reset();
    timerMsFake = 5000;
    {
        CTaskComplexWaitForPed task(
            reinterpret_cast<CPed*>(g_partner.b), 0.75f, 20000, 0);
        task.m_timer.m_bIsStopped = 1; // not cleared (quirk)
        CTask* sub = task.CreateFirstSubTask(
            reinterpret_cast<CPed*>(g_ped.b));
        CHECK(sub != nullptr);
        CHECK(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x28);
        CHECK(g_standStillCalls == 1);
        CHECK(g_standStillTime == 999999);
        CHECK(!g_standStillA && !g_standStillB);
        CHECK_F(g_standStillRadius, 8.0f);
        CHECK(task.m_timer.m_bIsActive == 1);
        CHECK(task.m_timer.m_bIsStopped == 1);
        CHECK(task.m_timer.m_iStartTime == 5000);
        CHECK(task.m_timer.m_iDuration == 20000);
        CHECK(task.m_iCounter == 0);
        std::free(sub);
    }

    // Control: far partner keeps subtask, faces once,
    // counter increments and wraps >9 to 1
    Reset();
    timerMsFake = 5000;
    {
        CTaskComplexWaitForPed task(
            reinterpret_cast<CPed*>(g_partner.b), 0.75f, 20000, 1);
        task.m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
        task.CreateFirstSubTask(reinterpret_cast<CPed*>(g_ped.b));
        CTask* r = task.ControlSubTask(
            reinterpret_cast<CPed*>(g_ped.b));
        CHECK(r == reinterpret_cast<CTask*>(g_sub.b));
        CHECK(g_findIntel == g_partnerIntel.b);
        CHECK(g_findType == 1208);
        CHECK_F(g_angleArgs[0], 10.0f);
        CHECK_F(g_angleArgs[1], 0.0f);
        CHECK_F(g_angleArgs[2], 0.0f);
        CHECK_F(g_angleArgs[3], 0.0f);
        CHECK_F(Get<float>(g_ped.b, 0x6C8), 2.5f);
        CHECK(task.m_iCounter == 1);
        // Second far control: heading not refreshed (quirk).
        Put<float>(g_ped.b, 0x6C8, 0.0f);
        g_angleArgs[0] = -1.0f;
        task.ControlSubTask(reinterpret_cast<CPed*>(g_ped.b));
        CHECK_F(g_angleArgs[0], -1.0f);
        CHECK_F(Get<float>(g_ped.b, 0x6C8), 0.0f);
        CHECK(task.m_iCounter == 2);
        task.m_iCounter = 9;
        task.ControlSubTask(reinterpret_cast<CPed*>(g_ped.b));
        CHECK(task.m_iCounter == 10);
        task.ControlSubTask(reinterpret_cast<CPed*>(g_ped.b));
        CHECK(task.m_iCounter == 1); // wrap, never 0
    }

    // Control: close partner ends task; boundary dist ==
    // radius keeps waiting; NaN ends it
    Reset();
    timerMsFake = 5000;
    {
        CTaskComplexWaitForPed task(
            reinterpret_cast<CPed*>(g_partner.b), 2.0f, 20000, 0);
        task.m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
        task.m_iCounter = 0;
        SetPos(g_partner, g_partnerMatrix, 1.0f, 0.0f, 0.0f);
        CHECK(task.ControlSubTask(
                  reinterpret_cast<CPed*>(g_ped.b)) == nullptr);
        SetPos(g_partner, g_partnerMatrix, 2.0f, 0.0f, 0.0f);
        CHECK(task.ControlSubTask(
                  reinterpret_cast<CPed*>(g_ped.b)) ==
              reinterpret_cast<CTask*>(g_sub.b));
        SetPos(g_partner, g_partnerMatrix,
               std::nanf(""), 0.0f, 0.0f);
        CHECK(task.ControlSubTask(
                  reinterpret_cast<CPed*>(g_ped.b)) == nullptr);
    }

    // Control: timer expiry (unsigned), stopped restart,
    // inactive timer never expires
    Reset();
    {
        CTaskComplexWaitForPed task(
            reinterpret_cast<CPed*>(g_partner.b), 0.75f, 20000, 0);
        task.m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
        task.m_iCounter = 0;
        timerMsFake = 5000;
        task.CreateFirstSubTask(reinterpret_cast<CPed*>(g_ped.b));
        timerMsFake = 24999;
        CHECK(task.ControlSubTask(
                  reinterpret_cast<CPed*>(g_ped.b)) ==
              reinterpret_cast<CTask*>(g_sub.b));
        timerMsFake = 25000; // start+duration <= now
        CHECK(task.ControlSubTask(
                  reinterpret_cast<CPed*>(g_ped.b)) == nullptr);
        // Stopped: restart at now, then not expired.
        task.m_timer.m_bIsStopped = 1;
        timerMsFake = 90000;
        CHECK(task.ControlSubTask(
                  reinterpret_cast<CPed*>(g_ped.b)) ==
              reinterpret_cast<CTask*>(g_sub.b));
        CHECK(task.m_timer.m_bIsStopped == 0);
        CHECK(task.m_timer.m_iStartTime == 90000);
        // Inactive: no expiry however late.
        task.m_timer.m_bIsActive = 0;
        timerMsFake = 2000000000;
        CHECK(task.ControlSubTask(
                  reinterpret_cast<CPed*>(g_ped.b)) ==
              reinterpret_cast<CTask*>(g_sub.b));
    }

    // Control: dead partner posts CEventDeadPed (600)
    Reset();
    timerMsFake = 7777;
    g_alive = false;
    {
        CTaskComplexWaitForPed task(
            reinterpret_cast<CPed*>(g_partner.b), 0.75f, 20000, 0);
        task.m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
        CHECK(task.ControlSubTask(
                  reinterpret_cast<CPed*>(g_ped.b)) == nullptr);
        CHECK(g_eventCtorCalls == 1);
        CHECK(g_eventDeadPed == g_partner.b);
        CHECK(!g_eventDrowned);
        CHECK(g_eventTime == 7777);
        CHECK(g_addCalls == 1);
        CHECK(g_addGroup == g_pedIntel.b + 0xC8);
        CHECK(!g_addFlag);
        CHECK(g_addTaskType == 600);
        CHECK(g_eventDtorCalls == 1);
    }

    // Control: walk-alongside partner measures to
    // pedMatrix * m_Offset instead of ped position
    Reset();
    timerMsFake = 5000;
    {
        CTaskComplexWaitForPed task(
            reinterpret_cast<CPed*>(g_partner.b), 2.0f, 20000, 0);
        task.m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
        task.m_iCounter = 0;
        // Offset (9,0,0): target (9,0,0), partner (10,0,0),
        // dist 1 < radius 2 -> ends, though ped is 10 away.
        Put<float>(g_walk.b, 0x24, 9.0f);
        Put<float>(g_walk.b, 0x28, 0.0f);
        Put<float>(g_walk.b, 0x2C, 0.0f);
        g_walkTask = g_walk.b;
        CHECK(task.ControlSubTask(
                  reinterpret_cast<CPed*>(g_ped.b)) == nullptr);
        CHECK(g_matrixVecCalls == 1);
        // Offset (0,0,0): target = ped pos, dist 10 -> waits.
        Put<float>(g_walk.b, 0x24, 0.0f);
        CHECK(task.ControlSubTask(
                  reinterpret_cast<CPed*>(g_ped.b)) ==
              reinterpret_cast<CTask*>(g_sub.b));
    }

    if (g_failures == 0) {
        std::printf("all tests passed\n");
        return 0;
    }
    std::printf("%d failures\n", g_failures);
    return 1;
}
