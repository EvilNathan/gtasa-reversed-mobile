// Host tests for CTaskSimpleWaitUntilPedIsOutCar
// (source/game/Task/TaskSimpleWaitUntilPedIsOutCar.cpp).
// Fake peds are raw buffers: +0x585 flag byte (bit 0 in
// vehicle), +0x6C8 desired-heading float. Stubs for
// already-reversed symbols (CTaskSimpleStandStill
// ctor/dtor/ProcessPed, CEntity reference helpers,
// CGeneral angle helpers, CTask new/delete/StopTimer/
// Serialize) are weak, attribute in front of the
// out-of-line definition; the not-yet-reversed CTaskSimple
// base/vtable entries (weak inert stubs exist in
// tests/collision_stubs.cpp) are strong. No
// libc/libm/std::/global new/delete stubs, and none for
// this class's vtable/typeinfo (the base-class typeinfo
// data is provided like the other task tests). Reversed
// != verified: these tests pin the behaviour read from
// the disassembly, not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>

#include "game/Task/TaskSimpleWaitUntilPedIsOutCar.h"

namespace {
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

using Self = CTaskSimpleWaitUntilPedIsOutCar;

alignas(8) char g_pedRaw[0x700];
alignas(8) char g_targetRaw[0x600];

CPed* MakePed(float heading) {
    std::memset(g_pedRaw, 0, sizeof(g_pedRaw));
    Put<float>(g_pedRaw, 0x6C8, heading);
    return reinterpret_cast<CPed*>(g_pedRaw);
}
CPed* MakeTarget(uint8 flags585) {
    std::memset(g_targetRaw, 0, sizeof(g_targetRaw));
    Put<uint8>(g_targetRaw, 0x585, flags585);
    return reinterpret_cast<CPed*>(g_targetRaw);
}

int g_baseCtorCalls = 0, g_baseDtorCalls = 0;
int g_standStillCtorCalls = 0, g_standStillDtorCalls = 0;
int32 g_standStillDuration = -1;
bool g_standStillForever = true, g_standStillTillStopped = true;
float g_standStillBlend = 0.0f;
int g_standStillCalls = 0;
void* g_standStillPed = nullptr;
bool g_standStillResult = false;
int g_registerCalls = 0, g_cleanupCalls = 0;
void* g_registerEntity = nullptr;
void** g_registerRef = nullptr;
void* g_cleanupEntity = nullptr;
void** g_cleanupRef = nullptr;
int g_taskNewCalls = 0, g_taskDeleteCalls = 0;
std::size_t g_lastAllocSize = 0;
int g_angleCalls = 0, g_limitCalls = 0;
float g_angleArgs[4] = {0, 0, 0, 0};
float g_angleResult = 0.0f, g_limitArg = 0.0f;
float g_limitResult = 0.0f;

void ResetRecords() {
    g_baseCtorCalls = g_baseDtorCalls = 0;
    g_standStillCtorCalls = g_standStillDtorCalls = 0;
    g_standStillDuration = -1;
    g_standStillForever = g_standStillTillStopped = true;
    g_standStillBlend = 0.0f;
    g_standStillCalls = 0;
    g_standStillPed = nullptr;
    g_registerCalls = g_cleanupCalls = 0;
    g_registerEntity = g_cleanupEntity = nullptr;
    g_registerRef = g_cleanupRef = nullptr;
    g_taskNewCalls = g_taskDeleteCalls = 0;
    g_lastAllocSize = 0;
    g_angleCalls = g_limitCalls = 0;
    g_angleResult = g_limitArg = g_limitResult = 0.0f;
}
} // namespace

// Base-class typeinfo data (see header comment).
extern "C" {
char g_taskSimpleTypeInfo[32] asm("_ZTI11CTaskSimple");
} // extern "C"

// --- weak stubs: already reversed in the ledger -----------
extern "C" __attribute__((weak)) void StubStandStillCtor(
    void* self, int32 duration, bool forever, bool tillStopped,
    float blend)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
extern "C" __attribute__((weak)) void StubStandStillCtor(
    void* self, int32 duration, bool forever, bool tillStopped,
    float blend) {
    ++g_standStillCtorCalls;
    g_standStillDuration = duration;
    g_standStillForever = forever;
    g_standStillTillStopped = tillStopped;
    g_standStillBlend = blend;
    Put<void*>(self, 0x8, nullptr); // m_pParent
}
extern "C" __attribute__((weak)) void
StubStandStillDtor(void*)
    asm("_ZN21CTaskSimpleStandStillD1Ev");
extern "C" __attribute__((weak)) void
StubStandStillDtor(void*) {
    ++g_standStillDtorCalls;
}
extern "C" __attribute__((weak)) bool
StubStandStillProcessPed(void*, void* ped)
    asm("_ZN21CTaskSimpleStandStill10ProcessPedEP4CPed");
extern "C" __attribute__((weak)) bool
StubStandStillProcessPed(void*, void* ped) {
    ++g_standStillCalls;
    g_standStillPed = ped;
    return g_standStillResult;
}
extern "C" __attribute__((weak)) void StubRegisterReference(
    void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
extern "C" __attribute__((weak)) void StubRegisterReference(
    void* entity, void** ref) {
    ++g_registerCalls;
    g_registerEntity = entity;
    g_registerRef = ref;
}
extern "C" __attribute__((weak)) void StubCleanUpOldReference(
    void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
extern "C" __attribute__((weak)) void StubCleanUpOldReference(
    void* entity, void** ref) {
    ++g_cleanupCalls;
    g_cleanupEntity = entity;
    g_cleanupRef = ref;
}
extern "C" __attribute__((weak)) float
StubGetRadianAngleBetweenPoints(float x1, float y1, float x2,
                                float y2)
    asm("_ZN8CGeneral27GetRadianAngleBetweenPointsEffff");
extern "C" __attribute__((weak)) float
StubGetRadianAngleBetweenPoints(float x1, float y1, float x2,
                                float y2) {
    ++g_angleCalls;
    g_angleArgs[0] = x1;
    g_angleArgs[1] = y1;
    g_angleArgs[2] = x2;
    g_angleArgs[3] = y2;
    return g_angleResult;
}
extern "C" __attribute__((weak)) float
StubLimitRadianAngle(float angle)
    asm("_ZN8CGeneral16LimitRadianAngleEf");
extern "C" __attribute__((weak)) float
StubLimitRadianAngle(float angle) {
    ++g_limitCalls;
    g_limitArg = angle;
    return g_limitResult;
}
extern "C" __attribute__((weak)) void*
StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
extern "C" __attribute__((weak)) void*
StubTaskNew(std::size_t size) {
    ++g_taskNewCalls;
    g_lastAllocSize = size;
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size); // expose uninitialised fields
    return p;
}
extern "C" __attribute__((weak)) void StubTaskDelete(void* p)
    asm("_ZN5CTaskdlEPv");
extern "C" __attribute__((weak)) void StubTaskDelete(void* p) {
    ++g_taskDeleteCalls;
    std::free(p);
}
extern "C" __attribute__((weak)) void
StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
extern "C" __attribute__((weak)) void
StubStopTimer(void*, const void*) {}
extern "C" __attribute__((weak)) void StubSerialize(void*)
    asm("_ZN5CTask9SerializeEv");
extern "C" __attribute__((weak)) void StubSerialize(void*) {}

// --- strong stubs: CTaskSimple not yet reversed -----------
extern "C" {
void StubTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void StubTaskSimpleCtor(void* self) {
    ++g_baseCtorCalls;
    Put<void*>(self, 0x8, nullptr); // m_pParent
}
void StubTaskSimpleDtor(void*) asm("_ZN11CTaskSimpleD2Ev");
void StubTaskSimpleDtor(void*) { ++g_baseDtorCalls; }
void* StubGetSubTask(const void*)
    asm("_ZNK11CTaskSimple10GetSubTaskEv");
void* StubGetSubTask(const void*) { return nullptr; }
bool StubIsSimple(const void*)
    asm("_ZNK11CTaskSimple12IsSimpleTaskEv");
bool StubIsSimple(const void*) { return true; }
bool StubSetPedPosition(void*, void*)
    asm("_ZN11CTaskSimple14SetPedPositionEP4CPed");
bool StubSetPedPosition(void*, void*) { return false; }
} // extern "C"

int main() {
    ResetRecords();
    CPed* target = MakeTarget(0x01); // in vehicle
    CPed* ped = MakePed(9.0f);
    const CVector dir(1.5f, -2.5f, 3.5f);

    // Ctor: target stored + registered, first-time set,
    // m_vDir copied whole, type 829, abortable always.
    alignas(8) char raw[0x28];
    std::memset(raw, 0xAB, sizeof(raw));
    Self* task = ::new (raw) Self(target, dir);
    assert(g_baseCtorCalls == 1);
    assert(task->m_pParent == nullptr);
    assert(task->m_pTargetPed == target);
    assert(task->m_bFirstTime);
    assert(task->m_vDir.x == 1.5f && task->m_vDir.y == -2.5f &&
           task->m_vDir.z == 3.5f);
    assert(g_registerCalls == 1 &&
           g_registerEntity == target &&
           g_registerRef ==
               reinterpret_cast<void**>(&task->m_pTargetPed));
    assert(task->GetTaskType() == 829);
    assert(task->MakeAbortable(ped, 0, nullptr));
    assert(task->MakeAbortable(nullptr, -1, nullptr));
    assert(task->MakeAbortable(ped, 99, nullptr));

    // First ProcessPed, target in vehicle: temporary
    // StandStill(0, false, false, 8.0f) runs on the ped
    // (its true result is discarded, quirk), heading from
    // m_vDir.x/y only, still unfinished.
    ResetRecords();
    g_standStillResult = true;
    g_angleResult = 7.0f;
    g_limitResult = 1.25f;
    assert(!task->ProcessPed(ped));
    assert(!task->m_bFirstTime);
    assert(g_standStillCtorCalls == 1 &&
           g_standStillDuration == 0 &&
           !g_standStillForever && !g_standStillTillStopped &&
           g_standStillBlend == 8.0f);
    assert(g_standStillCalls == 1 && g_standStillPed == ped);
    assert(g_standStillDtorCalls == 1);
    assert(g_angleCalls == 1 && g_angleArgs[0] == 1.5f &&
           g_angleArgs[1] == -2.5f && g_angleArgs[2] == 0.0f &&
           g_angleArgs[3] == 0.0f);
    assert(g_limitCalls == 1 && g_limitArg == 7.0f);
    assert(Get<float>(g_pedRaw, 0x6C8) == 1.25f);

    // Later calls: no StandStill/heading work (ped not
    // touched, even null); result is purely the target's
    // in-vehicle bit. Other flag bits do not matter.
    ResetRecords();
    assert(!task->ProcessPed(nullptr));
    assert(g_standStillCtorCalls == 0 && g_angleCalls == 0);
    target = MakeTarget(0xFE); // everything but bit 0
    task->m_pTargetPed = target;
    assert(task->ProcessPed(nullptr));
    target = MakeTarget(0x00);
    task->m_pTargetPed = target;
    assert(task->ProcessPed(ped));
    assert(Get<float>(g_pedRaw, 0x6C8) == 1.25f);

    // Clone: 0x28 alloc, ctor re-run — target/m_vDir
    // copied, reference re-registered, m_bFirstTime reset
    // to true (quirk); deleting it cleans up + base dtor
    // + operator delete.
    ResetRecords();
    CTask* clone = task->Clone();
    assert(clone != nullptr && clone != task);
    assert(g_taskNewCalls == 1 && g_lastAllocSize == 0x28);
    assert(g_baseCtorCalls == 1);
    Self* cloneSelf = static_cast<Self*>(clone);
    assert(cloneSelf->m_pTargetPed == target);
    assert(cloneSelf->m_bFirstTime);
    assert(cloneSelf->m_vDir.x == 1.5f &&
           cloneSelf->m_vDir.y == -2.5f &&
           cloneSelf->m_vDir.z == 3.5f);
    assert(g_registerCalls == 1 &&
           g_registerEntity == target &&
           g_registerRef ==
               reinterpret_cast<void**>(
                   &cloneSelf->m_pTargetPed));
    assert(clone->GetTaskType() == 829);
    delete clone;
    assert(g_cleanupCalls == 1 && g_cleanupEntity == target);
    assert(g_baseDtorCalls == 1 && g_taskDeleteCalls == 1);

    // Explicit dtor cleans up the reference once and runs
    // the base dtor.
    ResetRecords();
    task->~Self();
    assert(g_cleanupCalls == 1 && g_cleanupEntity == target &&
           g_cleanupRef ==
               reinterpret_cast<void**>(&task->m_pTargetPed));
    assert(g_baseDtorCalls == 1);

    // Null target: no register/cleanup, ProcessPed true
    // at once without touching the ped or clearing
    // m_bFirstTime (quirk: first-time block unreachable).
    ResetRecords();
    alignas(8) char nullRaw[0x28];
    Self* nullTask = ::new (nullRaw) Self(nullptr, dir);
    assert(g_registerCalls == 0);
    assert(nullTask->m_pTargetPed == nullptr);
    assert(nullTask->ProcessPed(nullptr));
    assert(nullTask->m_bFirstTime);
    assert(g_standStillCtorCalls == 0 && g_angleCalls == 0);
    nullTask->~Self();
    assert(g_cleanupCalls == 0 && g_baseDtorCalls == 1);

    std::printf(
        "test_task_simple_wait_until_ped_is_out_car: OK\n");
    return 0;
}
