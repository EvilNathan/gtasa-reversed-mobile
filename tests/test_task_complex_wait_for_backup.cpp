// Host tests for CTaskComplexWaitForBackup
// (source/game/Task/TaskComplexWaitForBackup.cpp). Fake peds
// are raw buffers with the fields the .cpp reads by offset
// (position +0x08, matrix +0x18, flag +0x585, heading +0x6C8,
// vehicle +0x708, weapon slots +0x730, slot +0x8DC); fake
// subtasks carry a hand-built vtable (GetTaskType slot 5).
// Already-reversed externals are stubbed weak (the real
// definition wins when linked); unmapped/wrapper-known ones
// and the CTaskComplex/CTaskSimple bases (weak inert stubs
// exist in tests/collision_stubs.cpp) are stubbed strong.
// No libc/libm/std:: stubs (rand is the real one, seeded).
// Reversed != verified: these tests pin the behaviour read
// from the disassembly, not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>

#include "game/Task/TaskComplexWaitForBackup.h"

namespace {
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

using Self = CTaskComplexWaitForBackup;

// Fake ped: alive byte +0x100, pool ref +0x108 (test-only).
alignas(8) char g_pedRaw[3][0x900];
alignas(8) char g_matrixRaw[0x40];
alignas(8) char g_vehicleRaw[0x40];
CPed* MakePed(int index, float x, float y) {
    void* p = g_pedRaw[index];
    std::memset(p, 0, 0x900);
    Put<float>(p, 0x08, x);
    Put<float>(p, 0x0C, y);
    Put<uint8>(p, 0x100, 1); // alive
    return static_cast<CPed*>(p);
}
void SetVehicle(CPed* ped, bool flag) {
    Put<void*>(ped, 0x708, g_vehicleRaw);
    Put<uint8>(ped, 0x585, flag ? 1 : 0);
}

// Fake subtask: vtable 0x00, type 0x10.
void* g_fakeVtable[16];
int32 FakeType(const void* self) { return Get<int32>(self, 0x10); }
CTask* MakeSubTask(int32 type) {
    void* p = std::malloc(0x20);
    std::memset(p, 0, 0x20);
    Put<void*>(p, 0, g_fakeVtable);
    Put<int32>(p, 0x10, type);
    return static_cast<CTask*>(p);
}

// Recorded stub activity.
int g_registerCalls = 0, g_cleanupCalls = 0;
void* g_registerEntity[4];
void** g_registerRef[4];
void* g_cleanupEntity[4];
bool g_registerNullsRef = false;
int g_baseCtorCalls = 0, g_baseDtorCalls = 0;
int g_simpleCtorCalls = 0;
int g_taskNewCalls = 0, g_taskDeleteCalls = 0;
std::size_t g_lastAllocSize = 0;
int g_leaveCarCalls = 0;
void* g_leaveCarVehicle = nullptr;
int32 g_leaveCarDoor = -1, g_leaveCarDelay = -1;
bool g_leaveCarSensible = false, g_leaveCarForce = true;
int g_headingCalls = 0;
float g_headingArgs[3] = {0, 0, 0};
int g_gunCalls = 0;
void* g_gunEntity = nullptr;
const void* g_gunVec1 = nullptr;
const void* g_gunVec2 = nullptr;
int32 g_gunFlag = -1, g_gunTime = -1, g_gunBurst = -1;
float g_radianArgs[4] = {0, 0, 0, 0};
int g_weaponInfoCalls = 0;
int32 g_weaponInfoType = -1, g_weaponInfoSkill = -1;
int32 g_weaponInfoResult = 1;
alignas(8) char g_weaponInfoRaw[0x40];
int g_getPedCalls = 0;
CPed* g_pedByIndex[8] = {};
uint8 g_saved[256];
int g_savedLen = 0, g_fenceCalls = 0, g_errorCalls = 0;
int32 g_errorExpected = -1, g_errorActual = -1;
uint8 g_loadBuf[256];
int g_loadLen = 0, g_loadPos = 0;
void QueueLoadInt(int32 v) {
    std::memcpy(g_loadBuf + g_loadLen, &v, 4);
    g_loadLen += 4;
}
void QueueLoadFloat(float v) {
    std::memcpy(g_loadBuf + g_loadLen, &v, 4);
    g_loadLen += 4;
}
void QueueLoadFence() {
    const uint16 fence = 0xBEEF;
    std::memcpy(g_loadBuf + g_loadLen, &fence, 2);
    g_loadLen += 2;
}

void ResetRecords() {
    g_registerCalls = g_cleanupCalls = 0;
    g_registerNullsRef = false;
    g_baseCtorCalls = g_baseDtorCalls = 0;
    g_simpleCtorCalls = 0;
    g_taskNewCalls = g_taskDeleteCalls = 0;
    g_lastAllocSize = 0;
    g_leaveCarCalls = 0;
    g_headingCalls = 0;
    g_gunCalls = 0;
    g_weaponInfoCalls = 0;
    g_weaponInfoResult = 1;
    g_getPedCalls = 0;
    g_savedLen = g_fenceCalls = g_errorCalls = 0;
    g_loadLen = g_loadPos = 0;
}
} // namespace

// --- data globals the .cpp reaches by asm label (strong) -------
extern "C" {
int32 g_timeMs asm("_ZN6CTimer22m_snTimeInMillisecondsE") = 0;
uint8 g_useDataFence asm("UseDataFence") = 0;
float g_headingRate asm("_ZN25CTaskSimpleAchieveHeading"
                        "25ms_fHeadingChangeRateFracE") = 0.5f;
float g_headingTolerance asm("_ZN25CTaskSimpleAchieveHeading"
                             "20ms_fHeadingToleranceE") = 0.2f;
char g_taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");
} // extern "C"

// --- weak stubs: already reversed in the ledger ----------------
extern "C" __attribute__((weak)) void StubRegister(void* entity,
                                                   void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
extern "C" __attribute__((weak)) void StubRegister(void* entity,
                                                   void** ref) {
    g_registerEntity[g_registerCalls] = entity;
    g_registerRef[g_registerCalls] = ref;
    ++g_registerCalls;
    if (g_registerNullsRef)
        *ref = nullptr;
}
extern "C" __attribute__((weak)) void StubCleanUp(void* entity,
                                                  void**)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
extern "C" __attribute__((weak)) void StubCleanUp(void* entity,
                                                  void**) {
    g_cleanupEntity[g_cleanupCalls++] = entity;
}
extern "C" __attribute__((weak)) bool StubIsAlive(const void* ped)
    asm("_ZNK4CPed7IsAliveEv");
extern "C" __attribute__((weak)) bool StubIsAlive(const void* ped) {
    return Get<uint8>(ped, 0x100) != 0;
}
extern "C" __attribute__((weak)) float
StubGetRadian(float x1, float y1, float x2, float y2)
    asm("_ZN8CGeneral27GetRadianAngleBetweenPointsEffff");
extern "C" __attribute__((weak)) float
StubGetRadian(float x1, float y1, float x2, float y2) {
    g_radianArgs[0] = x1;
    g_radianArgs[1] = y1;
    g_radianArgs[2] = x2;
    g_radianArgs[3] = y2;
    return x1 * 100.0f + y1;
}
extern "C" __attribute__((weak)) float StubLimitRadian(float angle)
    asm("_ZN8CGeneral16LimitRadianAngleEf");
extern "C" __attribute__((weak)) float StubLimitRadian(float angle) {
    return angle + 0.5f;
}
extern "C" __attribute__((weak)) void
StubLeaveCarCtor(void* self, void* vehicle, int32 door,
                 int32 delay, bool sensible, bool force)
    asm("_ZN20CTaskComplexLeaveCarC1EP8CVehicleiibb");
extern "C" __attribute__((weak)) void
StubLeaveCarCtor(void* self, void* vehicle, int32 door,
                 int32 delay, bool sensible, bool force) {
    ++g_leaveCarCalls;
    g_leaveCarVehicle = vehicle;
    g_leaveCarDoor = door;
    g_leaveCarDelay = delay;
    g_leaveCarSensible = sensible;
    g_leaveCarForce = force;
    Put<void*>(self, 0, g_fakeVtable);
    Put<int32>(self, 0x10, 704);
}
extern "C" __attribute__((weak)) void* StubGetPed(int32 index)
    asm("_ZN6CPools6GetPedEi");
extern "C" __attribute__((weak)) void* StubGetPed(int32 index) {
    ++g_getPedCalls;
    return g_pedByIndex[index];
}
extern "C" __attribute__((weak)) void StubSaveData(void* data,
                                                   int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
extern "C" __attribute__((weak)) void StubSaveData(void* data,
                                                   int32 size) {
    std::memcpy(g_saved + g_savedLen, data, size);
    g_savedLen += size;
}
extern "C" __attribute__((weak)) void StubLoadData(void* data,
                                                   int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
extern "C" __attribute__((weak)) void StubLoadData(void* data,
                                                   int32 size) {
    std::memcpy(data, g_loadBuf + g_loadPos, size);
    g_loadPos += size;
}

// --- strong stubs (unmapped / wrapper-known / bases) -----------
extern "C" {
void* StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* StubTaskNew(std::size_t size) {
    ++g_taskNewCalls;
    g_lastAllocSize = size;
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size); // expose uninitialised fields
    return p;
}
void StubTaskDelete(void* p) asm("_ZN5CTaskdlEPv");
void StubTaskDelete(void* p) {
    ++g_taskDeleteCalls;
    std::free(p);
}
void StubComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void StubComplexCtor(void* self) {
    ++g_baseCtorCalls;
    Put<void*>(self, 0x8, nullptr);  // m_pParent
    Put<void*>(self, 0x10, nullptr); // m_pSubTask
}
void StubComplexDtor(void*) asm("_ZN12CTaskComplexD2Ev");
void StubComplexDtor(void*) { ++g_baseDtorCalls; }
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
bool StubMakeAbortable(void*, void*, int32, const void*)
    asm("_ZN12CTaskComplex13MakeAbortableEP4CPediPK6CEvent");
bool StubMakeAbortable(void*, void*, int32, const void*) {
    return true;
}
void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
void StubSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void StubSimpleCtor(void* self) {
    ++g_simpleCtorCalls;
    Put<void*>(self, 0x8, nullptr);
}
void StubHeadingCtor(void* self, float heading, float rate,
                     float tolerance)
    asm("_ZN25CTaskSimpleAchieveHeadingC1Efff");
void StubHeadingCtor(void* self, float heading, float rate,
                     float tolerance) {
    ++g_headingCalls;
    g_headingArgs[0] = heading;
    g_headingArgs[1] = rate;
    g_headingArgs[2] = tolerance;
    Put<void*>(self, 0, g_fakeVtable);
    Put<int32>(self, 0x10, 902);
}
void StubGunCtor(void* self, void* entity, const void* vec1,
                 const void* vec2, int8 flag, int16 time,
                 int32 burst)
    asm("_ZN21CTaskSimpleGunControlC1EP7CEntityPK7CVectorS4_asi");
void StubGunCtor(void* self, void* entity, const void* vec1,
                 const void* vec2, int8 flag, int16 time,
                 int32 burst) {
    ++g_gunCalls;
    g_gunEntity = entity;
    g_gunVec1 = vec1;
    g_gunVec2 = vec2;
    g_gunFlag = flag;
    g_gunTime = time;
    g_gunBurst = burst;
    Put<void*>(self, 0, g_fakeVtable);
    Put<int32>(self, 0x10, 1020);
}
void* StubGetWeaponInfo(int32 type, int8 skill)
    asm("_ZN11CWeaponInfo13GetWeaponInfoE11eWeaponTypea");
void* StubGetWeaponInfo(int32 type, int8 skill) {
    ++g_weaponInfoCalls;
    g_weaponInfoType = type;
    g_weaponInfoSkill = skill;
    Put<int32>(g_weaponInfoRaw, 0, g_weaponInfoResult);
    return g_weaponInfoRaw;
}
int32 StubGettPoolPedRef(void* ped) asm("_Z14GettPoolPedRefP4CPed");
int32 StubGettPoolPedRef(void* ped) {
    return Get<int32>(ped, 0x108);
}
void StubAddDataFence() asm("_Z12AddDataFencev");
void StubAddDataFence() { ++g_fenceCalls; }
void StubClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");
void StubClassSerializeError(int32 expected, int32 actual) {
    ++g_errorCalls;
    g_errorExpected = expected;
    g_errorActual = actual;
}
} // extern "C"

namespace {
// Serialize error path needs a lying GetTaskType.
class BadTask : public Self {
public:
    using Self::Self;
    int32 GetTaskType() const override { return 999; }
};

int32 PauseDurationOf(CTask* task) {
    assert(task != nullptr);
    assert(Get<void*>(task, 0x10) == nullptr);
    assert(Get<uint16>(task, 0x18) == 0);
    assert(Get<uint8>(task, 0x1A) == 0xAB); // untouched (quirk)
    return Get<int32>(task, 0x1C);
}
} // namespace

int main() {
    for (void*& slot : g_fakeVtable)
        slot = nullptr;
    g_fakeVtable[5] = reinterpret_cast<void*>(&FakeType);
    g_useDataFence = 0;
    ResetRecords();

    CPed* ped = MakePed(0, 10.0f, 20.0f);
    CPed* aggressor = MakePed(1, 13.0f, 24.0f);
    CPed* backup = MakePed(2, 11.0f, 20.0f);

    // Ctor: fields, zeroed timer, untouched padding, both
    // references registered aggressor-first.
    alignas(8) char raw[0x40];
    std::memset(raw, 0xAB, sizeof(raw));
    Self* task = ::new (raw) Self(aggressor, backup, 5.0f);
    assert(g_baseCtorCalls == 1);
    assert(task->m_fWaitDistance == 5.0f);
    assert(task->m_pAggressorPed == aggressor);
    assert(task->m_pBackupPed == backup);
    assert(task->m_timer.m_iStartTime == 0);
    assert(task->m_timer.m_iDuration == 0);
    assert(task->m_timer.m_bIsActive == 0);
    assert(task->m_timer.m_bIsStopped == 0);
    assert(Get<uint8>(raw, 0x1C) == 0xAB);
    assert(Get<uint8>(raw, 0x3A) == 0xAB);
    assert(Get<uint8>(raw, 0x3C) == 0xAB);
    assert(g_registerCalls == 2);
    assert(g_registerEntity[0] == aggressor);
    assert(g_registerRef[0] ==
           reinterpret_cast<void**>(&task->m_pAggressorPed));
    assert(g_registerEntity[1] == backup);
    assert(g_registerRef[1] ==
           reinterpret_cast<void**>(&task->m_pBackupPed));
    assert(task->GetTaskType() == 602);
    assert(Self::ms_iTimer == 20000);
    assert(task->ControlSubTask(ped) == nullptr);

    // CreateFirst on foot: timer starts, pause duration 0,
    // m_bIsStopped not cleared (quirk).
    g_timeMs = 100000;
    task->m_timer.m_bIsStopped = 1;
    CTask* sub = task->CreateFirstSubTask(ped);
    assert(g_lastAllocSize == 0x20 && g_simpleCtorCalls == 1);
    assert(PauseDurationOf(sub) == 0);
    std::free(sub);
    assert(task->m_timer.m_bIsActive == 1);
    assert(task->m_timer.m_bIsStopped == 1); // quirk
    assert(task->m_timer.m_iStartTime == 100000);
    assert(task->m_timer.m_iDuration == 20000);
    task->m_timer.m_bIsStopped = 0;

    // In a car with the flag bit: random 1000..1999 pause
    // (exact rand sequence), via CreateFirst and CreateSubTask.
    SetVehicle(ped, true);
    std::srand(123);
    const int32 expectedPause =
        1000 + static_cast<int32>(
                   static_cast<float>(std::rand() & 0xFFFF) *
                   1.52587890625e-05f * 1000.0f);
    std::srand(123);
    sub = task->CreateFirstSubTask(ped);
    assert(PauseDurationOf(sub) == expectedPause);
    std::free(sub);
    std::srand(123);
    sub = task->CreateSubTask(202, ped);
    assert(PauseDurationOf(sub) == expectedPause);
    std::free(sub);
    // Vehicle without flag, and flag without vehicle: 0.
    SetVehicle(ped, false);
    sub = task->CreateSubTask(202, ped);
    assert(PauseDurationOf(sub) == 0);
    std::free(sub);
    Put<void*>(ped, 0x708, nullptr);
    Put<uint8>(ped, 0x585, 1);
    sub = task->CreateSubTask(202, ped);
    assert(PauseDurationOf(sub) == 0);
    std::free(sub);

    // CreateSubTask 704: leave car (vehicle, 0, 0, true,
    // false) even with no vehicle/flag.
    ResetRecords();
    sub = task->CreateSubTask(704, ped);
    assert(g_lastAllocSize == 0x50 && g_leaveCarCalls == 1);
    assert(g_leaveCarVehicle == nullptr);
    assert(g_leaveCarDoor == 0 && g_leaveCarDelay == 0);
    assert(g_leaveCarSensible && !g_leaveCarForce);
    std::free(sub);
    SetVehicle(ped, false);
    sub = task->CreateSubTask(704, ped);
    assert(g_leaveCarVehicle == g_vehicleRaw);
    std::free(sub);
    Put<void*>(ped, 0x708, nullptr);

    // CreateSubTask 902: heading towards the aggressor
    // (matrix position when present), stored on the ped.
    std::memset(g_matrixRaw, 0, sizeof(g_matrixRaw));
    Put<float>(g_matrixRaw, 0x30, 13.0f);
    Put<float>(g_matrixRaw, 0x34, 24.0f);
    Put<void*>(aggressor, 0x18, g_matrixRaw);
    ResetRecords();
    sub = task->CreateSubTask(902, ped);
    assert(g_lastAllocSize == 0x20 && g_headingCalls == 1);
    assert(g_radianArgs[0] == 3.0f && g_radianArgs[1] == 4.0f);
    assert(g_radianArgs[2] == 0.0f && g_radianArgs[3] == 0.0f);
    assert(g_headingArgs[0] == 304.5f); // stub angle + limit
    assert(g_headingArgs[1] == 0.5f && g_headingArgs[2] == 0.2f);
    assert(Get<float>(ped, 0x6C8) == 304.5f);
    std::free(sub);
    Put<void*>(aggressor, 0x18, nullptr);

    // CreateSubTask 1020 + unknown types.
    sub = task->CreateSubTask(1020, ped);
    assert(g_lastAllocSize == 0x50 && g_gunCalls == 1);
    assert(g_gunEntity == aggressor);
    assert(g_gunVec1 == nullptr && g_gunVec2 == nullptr);
    assert(g_gunFlag == 1 && g_gunTime == 100);
    assert(g_gunBurst == 2000);
    std::free(sub);
    assert(task->CreateSubTask(1302, ped) == nullptr);
    assert(task->CreateSubTask(999, ped) == nullptr);

    // CreateNext after 202: in car+flag -> leave car,
    // otherwise -> achieve heading. After 704 -> heading.
    ResetRecords();
    task->m_pSubTask = MakeSubTask(202);
    SetVehicle(ped, true);
    sub = task->CreateNextSubTask(ped);
    assert(g_leaveCarCalls == 1 && g_headingCalls == 0);
    std::free(sub);
    Put<void*>(ped, 0x708, nullptr);
    sub = task->CreateNextSubTask(ped);
    assert(g_headingCalls == 1);
    std::free(sub);
    std::free(task->m_pSubTask);
    task->m_pSubTask = MakeSubTask(704);
    sub = task->CreateNextSubTask(ped);
    assert(g_headingCalls == 2);
    std::free(sub);
    std::free(task->m_pSubTask);

    // CreateNext after 902: gun control only when the weapon
    // info int is 1; weapon type comes from the current slot.
    task->m_pSubTask = MakeSubTask(902);
    Put<int8>(ped, 0x8DC, 2);
    Put<int32>(ped, 0x730 + 2 * 32, 31);
    ResetRecords();
    g_weaponInfoResult = 2;
    assert(task->CreateNextSubTask(ped) == nullptr);
    assert(g_weaponInfoCalls == 1 && g_gunCalls == 0);
    assert(g_weaponInfoType == 31 && g_weaponInfoSkill == 1);
    g_weaponInfoResult = 1;
    sub = task->CreateNextSubTask(ped);
    assert(sub != nullptr && g_gunCalls == 1);
    std::free(sub);
    std::free(task->m_pSubTask);

    // CreateNext after 1020: backup null/dead -> nullptr.
    task->m_pSubTask = MakeSubTask(1020);
    task->m_timer.m_bIsActive = 0;
    CPed* savedBackup = task->m_pBackupPed;
    task->m_pBackupPed = nullptr;
    assert(task->CreateNextSubTask(ped) == nullptr);
    task->m_pBackupPed = savedBackup;
    Put<uint8>(backup, 0x100, 0);
    assert(task->CreateNextSubTask(ped) == nullptr);
    Put<uint8>(backup, 0x100, 1);

    // Inactive timer skips expiry; backup within 5 (dist 1)
    // -> 1302 -> nullptr, far (dist 10) -> 902 heading,
    // exactly at the distance -> 902 (strict <).
    ResetRecords();
    Put<float>(backup, 0x08, 11.0f);
    assert(task->CreateNextSubTask(ped) == nullptr);
    assert(g_headingCalls == 0);
    Put<float>(backup, 0x08, 20.0f);
    sub = task->CreateNextSubTask(ped);
    assert(sub != nullptr && g_headingCalls == 1);
    std::free(sub);
    Put<float>(backup, 0x08, 15.0f);
    sub = task->CreateNextSubTask(ped);
    assert(sub != nullptr && g_headingCalls == 2);
    std::free(sub);

    // Active running timer: not expired -> distance path,
    // start+duration == now -> expired nullptr.
    Put<float>(backup, 0x08, 20.0f);
    task->m_timer.m_bIsActive = 1;
    task->m_timer.m_bIsStopped = 0;
    task->m_timer.m_iStartTime = 100000;
    task->m_timer.m_iDuration = 20000;
    g_timeMs = 119999;
    sub = task->CreateNextSubTask(ped);
    assert(sub != nullptr);
    std::free(sub);
    g_timeMs = 120000;
    assert(task->CreateNextSubTask(ped) == nullptr);
    // Unsigned wrap: start near 2^32, sum wraps past now.
    task->m_timer.m_iStartTime = -16; // 0xFFFFFFF0
    task->m_timer.m_iDuration = 0x20;
    g_timeMs = 0x05;
    sub = task->CreateNextSubTask(ped);
    assert(sub != nullptr);
    std::free(sub);
    g_timeMs = 0x10;
    assert(task->CreateNextSubTask(ped) == nullptr);

    // Active stopped timer restarts (start=now, stopped
    // cleared) instead of expiring; duration 0 then expires
    // at once with the restart already applied (quirk).
    task->m_timer.m_bIsStopped = 1;
    task->m_timer.m_iStartTime = 0;
    task->m_timer.m_iDuration = 20000;
    g_timeMs = 500000;
    sub = task->CreateNextSubTask(ped);
    assert(sub != nullptr);
    std::free(sub);
    assert(task->m_timer.m_bIsStopped == 0);
    assert(task->m_timer.m_iStartTime == 500000);
    task->m_timer.m_bIsStopped = 1;
    task->m_timer.m_iDuration = 0;
    assert(task->CreateNextSubTask(ped) == nullptr);
    assert(task->m_timer.m_bIsStopped == 0);
    assert(task->m_timer.m_iStartTime == 500000);

    // Unknown subtask type -> nullptr.
    std::free(task->m_pSubTask);
    task->m_pSubTask = MakeSubTask(999);
    assert(task->CreateNextSubTask(ped) == nullptr);
    std::free(task->m_pSubTask);
    task->m_pSubTask = nullptr;

    // Clone: fields copied, timer reset, references
    // registered again; delete cleans up + operator delete.
    task->m_timer.m_bIsActive = 1;
    ResetRecords();
    CTask* cloneRaw = task->Clone();
    assert(g_lastAllocSize == 0x40 && g_registerCalls == 2);
    auto* clone = static_cast<Self*>(cloneRaw);
    assert(clone->m_pAggressorPed == aggressor);
    assert(clone->m_pBackupPed == backup);
    assert(clone->m_fWaitDistance == 5.0f);
    assert(clone->m_timer.m_bIsActive == 0);
    assert(clone->m_timer.m_iDuration == 0);
    delete clone;
    assert(g_cleanupCalls == 2 && g_taskDeleteCalls == 1);
    assert(g_cleanupEntity[0] == aggressor);
    assert(g_cleanupEntity[1] == backup);

    // Serialize: type, aggressor ref, backup ref, wait
    // distance (no timer), one fence per value.
    Put<int32>(aggressor, 0x108, 77);
    Put<int32>(backup, 0x108, 88);
    ResetRecords();
    g_useDataFence = 1;
    task->Serialize();
    assert(g_savedLen == 16 && g_fenceCalls == 4);
    assert(Get<int32>(g_saved, 0) == 602);
    assert(Get<int32>(g_saved, 4) == 77);
    assert(Get<int32>(g_saved, 8) == 88);
    assert(Get<float>(g_saved, 12) == 5.0f);
    assert(g_errorCalls == 0);
    g_useDataFence = 0;

    // Serialize with null peds writes -1 refs; a lying
    // GetTaskType writes only the type and errors.
    {
        Self nulls(nullptr, nullptr, 1.5f);
        ResetRecords();
        nulls.Serialize();
        assert(g_savedLen == 16);
        assert(Get<int32>(g_saved, 4) == -1);
        assert(Get<int32>(g_saved, 8) == -1);
        assert(Get<float>(g_saved, 12) == 1.5f);
    }
    {
        BadTask bad(aggressor, backup, 5.0f);
        ResetRecords();
        bad.Serialize();
        assert(g_savedLen == 4);
        assert(Get<int32>(g_saved, 0) == 999);
        assert(g_errorCalls == 1);
        assert(g_errorExpected == 602 && g_errorActual == 999);
    }

    // CreateTask: aggressor index, backup index, wait
    // distance (fence before each); -1 -> nullptr without a
    // pool lookup.
    g_pedByIndex[3] = aggressor;
    g_pedByIndex[4] = backup;
    ResetRecords();
    g_useDataFence = 1;
    QueueLoadFence();
    QueueLoadInt(3);
    QueueLoadFence();
    QueueLoadInt(4);
    QueueLoadFence();
    QueueLoadFloat(7.25f);
    CTask* madeRaw = Self::CreateTask();
    auto* made = static_cast<Self*>(madeRaw);
    assert(g_lastAllocSize == 0x40 && g_getPedCalls == 2);
    assert(made->m_pAggressorPed == aggressor);
    assert(made->m_pBackupPed == backup);
    assert(made->m_fWaitDistance == 7.25f);
    assert(made->m_timer.m_bIsActive == 0);
    assert(g_registerCalls == 2);
    assert(g_loadPos == g_loadLen);
    delete made;
    ResetRecords();
    QueueLoadFence();
    QueueLoadInt(-1);
    QueueLoadFence();
    QueueLoadInt(-1);
    QueueLoadFence();
    QueueLoadFloat(0.0f);
    made = static_cast<Self*>(Self::CreateTask());
    assert(g_getPedCalls == 0 && g_registerCalls == 0);
    assert(made->m_pAggressorPed == nullptr);
    assert(made->m_pBackupPed == nullptr);
    delete made;
    g_useDataFence = 0;

    // RegisterReference nulling the aggressor ref does not
    // stop the backup registration (member reload, TERAMATI);
    // with both refs nulled the dtor cleans up nothing.
    ResetRecords();
    g_registerNullsRef = true;
    {
        Self nulled(aggressor, backup, 5.0f);
        assert(g_registerCalls == 2);
        assert(g_registerEntity[1] == backup);
        assert(nulled.m_pAggressorPed == nullptr);
        assert(nulled.m_pBackupPed == nullptr);
    }
    assert(g_cleanupCalls == 0); // both refs were nulled

    // Dtor of the main task: cleanup aggressor then backup,
    // then the base dtor.
    ResetRecords();
    task->~Self();
    assert(g_cleanupCalls == 2);
    assert(g_cleanupEntity[0] == aggressor);
    assert(g_cleanupEntity[1] == backup);
    assert(g_baseDtorCalls == 1);

    std::printf("test_task_complex_wait_for_backup OK\n");
    return 0;
}
