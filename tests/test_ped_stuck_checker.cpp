// Host tests for CPedStuckChecker (reversed, NOT verified on
// device). Every external it calls is already reversed
// elsewhere, so all stubs here are weak: the real definitions
// win when linked into the full suite. No
// libc/libm/std::/new/delete/vtable/typeinfo stubs; the fake
// task vtable is a plain function-pointer table (slot 5,
// GetTaskType), never asserted as a vptr.
#undef NDEBUG
#include "../source/game/Peds/PedStuckChecker.h"
#include "../source/game/Core/Timer.h" // CTimer statics (weak data)

#include <cmath>
#include <cstdio>
#include <cstring>
#include <new>

static int failures = 0;
#define CHECK(cond) do { if (!(cond)) { \
    std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); \
    failures++; } } while (0)
#define CHECK_F(a, b) CHECK(std::fabs((a) - (b)) < 1e-4f)

template <typename T>
static T& at(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}

// ---- weak stubs for reversed externals ----
#define WSTUB(ret, name, mangled, args) \
    extern "C" __attribute__((weak)) ret name args __asm__(mangled); \
    extern "C" __attribute__((weak)) ret name args

static const void* g_playerPtr = nullptr;
static int isPlayerCalls = 0;
WSTUB(bool, stub_IsPlayer, "_ZNK4CPed8IsPlayerEv",
      (const void* ped)) {
    isPlayerCalls++;
    return ped == g_playerPtr;
}
static float g_force[3];
static int forceCalls = 0;
struct Vec3 { float x, y, z; }; // CVector by value
WSTUB(void, stub_ApplyMoveForce,
      "_ZN9CPhysical14ApplyMoveForceE7CVector",
      (void*, Vec3 force)) {
    forceCalls++;
    g_force[0] = force.x; g_force[1] = force.y; g_force[2] = force.z;
}
static void* g_task = nullptr;
static int taskCalls = 0;
WSTUB(void*, stub_SimplestTask,
      "_ZNK12CTaskManager21GetSimplestActiveTaskEv",
      (const void*)) {
    taskCalls++;
    return g_task;
}
WSTUB(void, stub_Normalise, "_ZN7CVector9NormaliseEv", (void* v)) {
    float* f = static_cast<float*>(v);
    float mag = std::sqrt(f[0] * f[0] + f[1] * f[1] + f[2] * f[2]);
    if (mag > 0.0f) { f[0] /= mag; f[1] /= mag; f[2] /= mag; }
    else f[0] = 1.0f; // original zero quirk
}
struct Probe { bool result; float col[3]; };
static Probe g_probes[4];
static int probeCalls = 0;
static float g_probePos[4][3], g_probeDist[4];
static int g_probeBools[4][6];
WSTUB(bool, stub_ProcessVerticalLine,
      "_ZN6CWorld19ProcessVerticalLineERK7CVectorfR9CColPointRP7CEntitybbbbbbP15CStoredCollPoly",
      (const void* pos, float distZ, void* colPoint, void** entity,
       bool b1, bool b2, bool b3, bool b4, bool b5, bool b6,
       void*)) {
    int i = probeCalls++;
    const float* p = static_cast<const float*>(pos);
    g_probePos[i][0] = p[0]; g_probePos[i][1] = p[1];
    g_probePos[i][2] = p[2];
    g_probeDist[i] = distZ;
    g_probeBools[i][0] = b1; g_probeBools[i][1] = b2;
    g_probeBools[i][2] = b3; g_probeBools[i][3] = b4;
    g_probeBools[i][4] = b5; g_probeBools[i][5] = b6;
    float* col = static_cast<float*>(colPoint);
    col[0] = g_probes[i].col[0]; col[1] = g_probes[i].col[1];
    col[2] = g_probes[i].col[2];
    *entity = nullptr;
    return g_probes[i].result;
}
static bool g_los[4];
static int losCalls = 0;
static float g_losEnd[4][3];
WSTUB(bool, stub_LineOfSight,
      "_ZN6CWorld21GetIsLineOfSightClearERK7CVectorS2_bbbbbbb",
      (const void*, const void* end, bool, bool, bool, bool, bool,
       bool, bool)) {
    const float* e = static_cast<const float*>(end);
    int i = losCalls++;
    g_losEnd[i][0] = e[0]; g_losEnd[i][1] = e[1]; g_losEnd[i][2] = e[2];
    return g_los[i];
}
static float g_angle = 1.5f, g_limited = 1.2f;
static float g_angleArgs[4];
WSTUB(float, stub_GetRadian,
      "_ZN8CGeneral27GetRadianAngleBetweenPointsEffff",
      (float x1, float y1, float x2, float y2)) {
    g_angleArgs[0] = x1; g_angleArgs[1] = y1;
    g_angleArgs[2] = x2; g_angleArgs[3] = y2;
    return g_angle;
}
WSTUB(float, stub_LimitRadian, "_ZN8CGeneral16LimitRadianAngleEf",
      (float)) { return g_limited; }
static float g_rotateArgs[3], g_rotateT[3];
static int rotateCalls = 0;
WSTUB(void, stub_SetRotate, "_ZN7CMatrix9SetRotateEfff",
      (void* mat, float x, float y, float z)) {
    rotateCalls++;
    g_rotateArgs[0] = x; g_rotateArgs[1] = y; g_rotateArgs[2] = z;
    float* f = static_cast<float*>(mat);
    f[12] = g_rotateT[0]; f[13] = g_rotateT[1]; f[14] = g_rotateT[2];
}
static void* g_waterEvent = nullptr;
static int getEventCalls = 0;
static void* g_pedForFlag = nullptr;
WSTUB(void*, stub_GetEventOfType,
      "_ZNK11CEventGroup14GetEventOfTypeEi", (const void*, int type)) {
    getEventCalls++;
    CHECK(type == 66);
    if (g_pedForFlag) at<uint64>(g_pedForFlag, 0x584) |= 1;
    return g_waterEvent;
}
static int addCalls = 0;
static bool g_addPersistent = true;
WSTUB(void*, stub_EventGroupAdd, "_ZN11CEventGroup3AddER6CEventb",
      (void*, void*, bool persistent)) {
    addCalls++;
    g_addPersistent = persistent;
    return nullptr;
}
static int eventCtorCalls = 0, eventDtorCalls = 0;
static void* g_eventPed = nullptr;
WSTUB(void, stub_EventStuckCtor, "_ZN16CEventStuckInAirC1EP4CPed",
      (void*, void* ped)) {
    eventCtorCalls++;
    g_eventPed = ped;
}
WSTUB(void, stub_EventStuckDtor, "_ZN16CEventStuckInAirD1Ev",
      (void*)) { eventDtorCalls++; }

// CTimer statics: weak data so the real definitions win.
__attribute__((weak)) float CTimer::ms_fTimeStep = 1.0f;
__attribute__((weak)) uint32 CTimer::m_FrameCounter = 0;

// ---- fixtures ----
static uint8 pedBuf[0x700], intelBuf[0x440], groupBuf[0x98];
static uint8 otherPedBuf[0x700], collBuf[0x60], damageBuf[0x60];
static uint8 matrixBuf[0x50], waterBuf[0x18];
static CPedStuckChecker checker;

struct FakeTask { void** vtable; uint8 pad[8]; };
static int32 g_taskType = -1;
static int32 fakeGetTaskType(FakeTask*) { return g_taskType; }
static void* fakeVtable[8] = {};
static FakeTask fakeTask;

static CPed* ped() { return reinterpret_cast<CPed*>(pedBuf); }
static CEventGroup* group() {
    return reinterpret_cast<CEventGroup*>(groupBuf);
}
static void setPos(float x, float y, float z) {
    at<float>(pedBuf, 0x8) = x;
    at<float>(pedBuf, 0xC) = y;
    at<float>(pedBuf, 0x10) = z;
}
static void reset() {
    std::memset(pedBuf, 0, sizeof(pedBuf));
    std::memset(intelBuf, 0, sizeof(intelBuf));
    std::memset(otherPedBuf, 0, sizeof(otherPedBuf));
    std::memset(collBuf, 0, sizeof(collBuf));
    std::memset(damageBuf, 0, sizeof(damageBuf));
    std::memset(matrixBuf, 0, sizeof(matrixBuf));
    std::memset(waterBuf, 0, sizeof(waterBuf));
    at<uint8>(pedBuf, 0x28) = 0x11; // bUsesCollision | bIsStuck
    setPos(10.0f, 20.0f, 30.0f);
    at<void*>(pedBuf, 0x538) = intelBuf;
    at<void*>(intelBuf, 0) = pedBuf; // intelligence->m_pPed
    g_playerPtr = pedBuf;
    g_task = nullptr;
    g_taskType = -1;
    fakeVtable[5] = reinterpret_cast<void*>(&fakeGetTaskType);
    fakeTask.vtable = fakeVtable;
    CTimer::ms_fTimeStep = 1.0f;
    CTimer::m_FrameCounter = 0;
    checker.m_vecPreviousPos = CVector(10.0f, 20.0f, 30.0f);
    checker.m_nStuckCounter = 0;
    checker.m_nStuck = 0;
    probeCalls = losCalls = forceCalls = addCalls = 0;
    eventCtorCalls = eventDtorCalls = getEventCalls = 0;
    taskCalls = isPlayerCalls = rotateCalls = 0;
    g_waterEvent = nullptr;
    g_pedForFlag = nullptr;
    g_angle = 1.5f; g_limited = 1.2f;
    g_rotateT[0] = g_rotateT[1] = g_rotateT[2] = 0.0f;
    for (auto& p : g_probes) { p.result = false; p.col[0] = p.col[1] = p.col[2] = 0.0f; }
    for (auto& l : g_los) l = false;
}
static bool run() { return checker.TestPedStuck(ped(), group()); }

int main() {
    // Ctor: counter/stuck zeroed, previous pos untouched.
    {
        uint8 buf[0x10];
        std::memset(buf, 0xAB, sizeof(buf));
        CPedStuckChecker* c = new (buf) CPedStuckChecker();
        CHECK(c->m_nStuckCounter == 0 && c->m_nStuck == 0);
        CHECK(buf[0] == 0xAB && buf[11] == 0xAB);
    }

    // Early gates clear counter+stuck and return false.
    reset(); at<uint8>(pedBuf, 0x28) = 0x10; // no collision
    checker.m_nStuckCounter = 5; checker.m_nStuck = 2;
    CHECK(!run() && checker.m_nStuckCounter == 0 &&
          checker.m_nStuck == 0);
    reset(); at<void*>(pedBuf, 0x150) = collBuf; // attached
    checker.m_nStuck = 1; CHECK(!run() && checker.m_nStuck == 0);
    reset(); at<int32>(pedBuf, 0x54C) = 55; // dead
    CHECK(!run());
    reset(); at<uint64>(pedBuf, 0x584) = 2; // was standing
    CHECK(!run());
    reset(); g_playerPtr = nullptr; // non-player, no damage
    CHECK(!run());
    reset(); at<uint8>(pedBuf, 0x28) = 0x01; // player, not stuck
    CHECK(!run());

    // Damage bypasses the player/stuck gate; counter reset
    // samples the position and (no records) returns false.
    reset(); g_playerPtr = nullptr;
    at<uint8>(pedBuf, 0x28) = 0x01;
    at<void*>(pedBuf, 0x128) = damageBuf;
    at<float>(pedBuf, 0x124) = 1.0f;
    checker.m_vecPreviousPos = CVector(0, 0, 0);
    CHECK(!run());
    CHECK(checker.m_nStuckCounter == 1 && checker.m_nStuck == 0);
    CHECK_F(checker.m_vecPreviousPos.x, 10.0f);
    CHECK_F(checker.m_vecPreviousPos.z, 30.0f);

    // Task gates: swim and climb always, jetpack only when
    // intelligence->m_pPed is the player (quirk).
    reset(); g_task = &fakeTask; g_taskType = 1304;
    checker.m_nStuck = 2;
    CHECK(!run() && checker.m_nStuck == 0 && taskCalls == 1);
    reset(); g_task = &fakeTask; g_taskType = 254;
    CHECK(!run() && taskCalls == 3); // re-fetched per gate
    reset(); g_task = &fakeTask; g_taskType = 1303;
    CHECK(!run()); // intel ped is player
    reset(); g_task = &fakeTask; g_taskType = 1303;
    at<void*>(intelBuf, 0) = otherPedBuf; // intel ped not player
    CHECK(!run() && checker.m_nStuckCounter == 1); // passed gates

    // Counter increments, previous pos NOT refreshed (quirk);
    // large movement is not stuck.
    reset(); checker.m_nStuckCounter = 10;
    checker.m_vecPreviousPos = CVector(0, 0, 30);
    CHECK(!run() && checker.m_nStuckCounter == 11);
    CHECK_F(checker.m_vecPreviousPos.x, 0.0f);

    // Counter >10000 resets sampling.
    reset(); checker.m_nStuckCounter = 10001; checker.m_nStuck = 2;
    checker.m_vecPreviousPos = CVector(0, 0, 0);
    CHECK(!run() && checker.m_nStuckCounter == 1 &&
          checker.m_nStuck == 0);
    CHECK_F(checker.m_vecPreviousPos.y, 20.0f);

    // Small movement past the fuse: stuck=1, event queued.
    reset(); checker.m_nStuckCounter = 20;
    checker.m_vecPreviousPos = CVector(10.0f, 20.0f, 30.0f);
    CHECK(run());
    CHECK(checker.m_nStuck == 1 && checker.m_nStuckCounter == 21);
    CHECK(addCalls == 1 && !g_addPersistent);
    CHECK(eventCtorCalls == 1 && eventDtorCalls == 1 &&
          g_eventPed == pedBuf);
    CHECK(getEventCalls == 1);

    // In-water event with buoyancy > 1 suppresses; the
    // standing bit is cleared (set here by the stub, as the
    // gate itself requires it clear) and stuck stays set.
    reset(); checker.m_nStuckCounter = 20;
    g_waterEvent = waterBuf;
    at<float>(waterBuf, 0x10) = 2.0f;
    g_pedForFlag = pedBuf;
    CHECK(!run());
    CHECK(getEventCalls == 2 && addCalls == 0);
    CHECK(checker.m_nStuck == 1);
    CHECK((at<uint64>(pedBuf, 0x584) & 1) == 0);
    // Buoyancy <= 1 does not suppress.
    reset(); checker.m_nStuckCounter = 20;
    g_waterEvent = waterBuf;
    at<float>(waterBuf, 0x10) = 1.0f;
    CHECK(run() && addCalls == 1 && getEventCalls == 2);

    // >=2 collision records + tiny vertical movement: stuck
    // even with large horizontal movement; large dz is not.
    reset(); checker.m_nStuckCounter = 30;
    checker.m_vecPreviousPos = CVector(0, 20.0f, 29.99f);
    at<uint8>(pedBuf, 0xE9) = 2;
    CHECK(run() && checker.m_nStuck == 1);
    reset(); checker.m_nStuckCounter = 30;
    checker.m_vecPreviousPos = CVector(0, 20.0f, 20.0f);
    at<uint8>(pedBuf, 0xE9) = 2;
    CHECK(!run() && checker.m_nStuck == 0 && addCalls == 0);

    // One non-building record: not stuck.
    reset(); checker.m_nStuckCounter = 30;
    checker.m_vecPreviousPos = CVector(0, 20.0f, 29.99f);
    at<uint8>(pedBuf, 0xE9) = 1;
    at<void*>(pedBuf, 0xF0) = collBuf;
    at<uint8>(collBuf, 0x5A) = 2; // vehicle, not building
    CHECK(!run() && probeCalls == 0);

    // Building record, both probes fail: sentinels 5001/5002,
    // force only (no reposition/heading), stuck=2.
    // delta=(1,0,0.01) so side=(-0,1,1)/sqrt2.
    reset(); checker.m_nStuckCounter = 30;
    checker.m_vecPreviousPos = CVector(9.0f, 20.0f, 29.99f);
    at<uint8>(pedBuf, 0xE9) = 1;
    at<void*>(pedBuf, 0xF0) = collBuf;
    at<uint8>(collBuf, 0x5A) = 1;
    at<float>(pedBuf, 0x6C4) = 0.7f;
    CHECK(run() && checker.m_nStuck == 2);
    CHECK(probeCalls == 2 && losCalls == 0);
    CHECK_F(g_probeDist[0], -20.0f);
    CHECK(g_probeBools[0][0] == 1 && g_probeBools[0][1] == 0);
    CHECK_F(g_force[0], 0.0f);
    // 5001 < 5002, so the side vector is negated (quirk).
    CHECK_F(g_force[1], -4.0f / std::sqrt(2.0f));
    CHECK_F(g_force[2], 1.0f);
    CHECK_F(at<float>(pedBuf, 0x8), 10.0f); // pos unchanged
    CHECK_F(at<float>(pedBuf, 0x6C4), 0.7f); // heading unchanged
    CHECK(rotateCalls == 0);

    // Building: side ground higher than back ground
    // (choice 1): snap to side column +1, force, drift,
    // heading into the simple transform.
    reset(); checker.m_nStuckCounter = 30;
    checker.m_vecPreviousPos = CVector(9.0f, 20.0f, 29.99f);
    at<uint8>(pedBuf, 0xE9) = 1;
    at<void*>(pedBuf, 0xF0) = collBuf;
    at<uint8>(collBuf, 0x5A) = 1;
    g_probes[0] = {true, {111.0f, 222.0f, 40.0f}};
    g_probes[1] = {true, {333.0f, 444.0f, 35.0f}};
    g_los[0] = g_los[1] = true;
    CHECK(run() && checker.m_nStuck == 2);
    CHECK_F(at<float>(pedBuf, 0x8), 111.0f);
    CHECK_F(at<float>(pedBuf, 0xC),
            222.0f + 0.25f / std::sqrt(2.0f));
    CHECK_F(at<float>(pedBuf, 0x10),
            41.0f + 0.25f / std::sqrt(2.0f));
    CHECK_F(g_angleArgs[0], 0.0f);
    CHECK_F(g_angleArgs[1], 1.0f / std::sqrt(2.0f));
    CHECK_F(at<float>(pedBuf, 0x14), 1.2f); // transform heading
    CHECK_F(at<float>(pedBuf, 0x6C4), 0.0f);
    CHECK_F(at<float>(pedBuf, 0x6C8), 0.0f);

    // Building: side ground too low, back ground usable
    // (choice 2): snap to back column, side negated.
    reset(); checker.m_nStuckCounter = 30;
    checker.m_vecPreviousPos = CVector(9.0f, 20.0f, 29.99f);
    at<uint8>(pedBuf, 0xE9) = 1;
    at<void*>(pedBuf, 0xF0) = collBuf;
    at<uint8>(collBuf, 0x5A) = 1;
    g_probes[0] = {true, {111.0f, 222.0f, 20.0f}};
    g_probes[1] = {true, {333.0f, 444.0f, 35.0f}};
    g_los[0] = g_los[1] = true;
    CHECK(run() && checker.m_nStuck == 2);
    CHECK_F(at<float>(pedBuf, 0x8), 333.0f);
    CHECK_F(at<float>(pedBuf, 0xC),
            444.0f - 0.25f / std::sqrt(2.0f));
    CHECK_F(g_force[1], -4.0f / std::sqrt(2.0f));

    // Building with matrix: SetRotate(0,0,heading), saved
    // position added back onto the rotated translation.
    reset(); checker.m_nStuckCounter = 30;
    checker.m_vecPreviousPos = CVector(9.0f, 20.0f, 29.99f);
    at<uint8>(pedBuf, 0xE9) = 1;
    at<void*>(pedBuf, 0xF0) = collBuf;
    at<uint8>(collBuf, 0x5A) = 1;
    at<void*>(pedBuf, 0x18) = matrixBuf;
    at<float>(matrixBuf, 0x30) = 10.0f;
    at<float>(matrixBuf, 0x34) = 20.0f;
    at<float>(matrixBuf, 0x38) = 30.0f;
    g_probes[0] = {true, {111.0f, 222.0f, 40.0f}};
    g_probes[1] = {true, {333.0f, 444.0f, 35.0f}};
    g_los[0] = g_los[1] = true;
    g_rotateT[0] = 1.0f; g_rotateT[1] = 2.0f; g_rotateT[2] = 3.0f;
    CHECK(run());
    CHECK(rotateCalls == 1);
    CHECK_F(g_rotateArgs[2], 1.2f);
    CHECK_F(at<float>(matrixBuf, 0x30), 111.0f + 1.0f);
    CHECK_F(at<float>(matrixBuf, 0x38),
            41.0f + 0.25f / std::sqrt(2.0f) + 3.0f);

    // Stuck candidate on the eighth frame: ground snap
    // instead of the event; head-stuck bit cleared, standing
    // set, counter/stuck cleared.
    reset(); checker.m_nStuckCounter = 20;
    at<uint16>(pedBuf, 0x30) = 5; // (5+0+3)&7 == 0
    at<uint64>(pedBuf, 0x584) = uint64(1) << 53;
    g_probes[0] = {true, {0.0f, 0.0f, 25.0f}};
    CHECK(!run());
    CHECK(probeCalls == 1);
    CHECK_F(g_probePos[0][2], 31.0f);
    CHECK_F(g_probeDist[0], 29.0f);
    CHECK(g_probeBools[0][0] == 1 && g_probeBools[0][1] == 1 &&
          g_probeBools[0][2] == 0 && g_probeBools[0][3] == 1);
    CHECK_F(at<float>(pedBuf, 0x10), 26.0f);
    CHECK(checker.m_nStuckCounter == 0 && checker.m_nStuck == 0);
    CHECK(at<uint64>(pedBuf, 0x584) == 1); // standing only
    CHECK(addCalls == 0);

    // Head stuck with ground at/above feet: no snap, head
    // bit kept, standing set, cleared.
    reset(); checker.m_nStuckCounter = 20;
    at<uint16>(pedBuf, 0x30) = 5;
    at<uint64>(pedBuf, 0x584) = uint64(1) << 53;
    g_probes[0] = {true, {0.0f, 0.0f, 30.0f}};
    CHECK(!run());
    CHECK_F(at<float>(pedBuf, 0x10), 30.0f);
    CHECK(at<uint64>(pedBuf, 0x584) == ((uint64(1) << 53) | 1));

    // Damage from a ped above suppresses the snap.
    reset(); checker.m_nStuckCounter = 20;
    at<uint16>(pedBuf, 0x30) = 5;
    at<void*>(pedBuf, 0x128) = damageBuf;
    at<float>(pedBuf, 0x124) = 1.0f;
    at<uint8>(damageBuf, 0x5A) = 3;
    at<float>(pedBuf, 0x138) = 0.4f; // damage normal z
    g_probes[0] = {true, {0.0f, 0.0f, 25.0f}};
    CHECK(!run());
    CHECK_F(at<float>(pedBuf, 0x10), 30.0f);
    CHECK(at<uint64>(pedBuf, 0x584) == 1);

    // Failed ground probe falls into the event check with a
    // stale m_nStuck (quirk): event still queued.
    reset(); checker.m_nStuckCounter = 20; checker.m_nStuck = 2;
    at<uint16>(pedBuf, 0x30) = 5;
    g_probes[0] = {false, {0.0f, 0.0f, 0.0f}};
    CHECK(run() && addCalls == 1 && checker.m_nStuck == 2);

    if (failures == 0)
        std::printf("test_ped_stuck_checker: all checks passed\n");
    return failures ? 1 : 0;
}
