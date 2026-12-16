// Host tests for CTaskSimpleWaitUntilAreaCodesMatch
// (source/game/Task/TaskSimpleWaitUntilAreaCodesMatch.cpp).
// Fake peds are raw buffers: +0x4B area code, +0x585 flag
// byte (bit 0 in vehicle). Stubs for already-reversed
// symbols (CTaskSimpleStandStill ctor/dtor/ProcessPed,
// CEntity reference helpers, CTask new/delete/StopTimer,
// _SaveDataToWorkBuffer) are weak, attribute in front of
// the out-of-line definition; the not-yet-reversed
// CTaskSimple vtable entries (weak inert stubs exist in
// tests/collision_stubs.cpp) and the other unmapped
// externals are strong. No libc/libm/std::/global
// new/delete/vtable/typeinfo stubs for this class (the
// base-class typeinfo data is provided like the other
// task tests). Reversed != verified: these tests pin the
// behaviour read from the disassembly, not device
// behaviour.
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>

#include "game/Task/TaskSimpleWaitUntilAreaCodesMatch.h"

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

using Self = CTaskSimpleWaitUntilAreaCodesMatch;

alignas(8) char g_pedRaw[0x600];
alignas(8) char g_targetRaw[0x600];

CPed* MakePed(uint8 areaCode, uint8 flags585) {
    std::memset(g_pedRaw, 0, sizeof(g_pedRaw));
    Put<uint8>(g_pedRaw, 0x4B, areaCode);
    Put<uint8>(g_pedRaw, 0x585, flags585);
    return reinterpret_cast<CPed*>(g_pedRaw);
}
CPed* MakeTarget(uint8 areaCode) {
    std::memset(g_targetRaw, 0, sizeof(g_targetRaw));
    Put<uint8>(g_targetRaw, 0x4B, areaCode);
    return reinterpret_cast<CPed*>(g_targetRaw);
}

int g_baseCtorCalls = 0, g_baseDtorCalls = 0;
int32 g_baseDuration = -1;
bool g_baseForever = false, g_baseTillStopped = true;
float g_baseBlend = 0.0f;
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
int g_poolRefCalls = 0;
void* g_poolRefPed = nullptr;
uint8 g_saved[64];
int g_savedLen = 0, g_fenceCalls = 0, g_errorCalls = 0;
int32 g_errorExpected = -1, g_errorActual = -1;

void ResetRecords() {
    g_baseCtorCalls = g_baseDtorCalls = 0;
    g_baseDuration = -1;
    g_baseForever = false;
    g_baseTillStopped = true;
    g_baseBlend = 0.0f;
    g_standStillCalls = 0;
    g_standStillPed = nullptr;
    g_registerCalls = g_cleanupCalls = 0;
    g_registerEntity = g_cleanupEntity = nullptr;
    g_registerRef = g_cleanupRef = nullptr;
    g_taskNewCalls = g_taskDeleteCalls = 0;
    g_lastAllocSize = 0;
    g_poolRefCalls = 0;
    g_poolRefPed = nullptr;
    g_savedLen = g_fenceCalls = g_errorCalls = 0;
    g_errorExpected = g_errorActual = -1;
}
} // namespace

// --- data globals the .cpp reaches by asm label -----------
extern "C" {
uint8 g_useDataFence asm("UseDataFence") = 0;
__attribute__((weak)) int32 g_exitEnterState
    asm("_ZN17CEntryExitManager17ms_exitEnterStateE") = 0;
char g_standStillTypeInfo[32]
    asm("_ZTI21CTaskSimpleStandStill");
} // extern "C"

// --- weak stubs: already reversed in the ledger -----------
extern "C" __attribute__((weak)) void StubStandStillCtor(
    void* self, int32 duration, bool forever, bool tillStopped,
    float blend)
    asm("_ZN21CTaskSimpleStandStillC2Eibbf");
extern "C" __attribute__((weak)) void StubStandStillCtor(
    void* self, int32 duration, bool forever, bool tillStopped,
    float blend) {
    ++g_baseCtorCalls;
    g_baseDuration = duration;
    g_baseForever = forever;
    g_baseTillStopped = tillStopped;
    g_baseBlend = blend;
    // Mirror the real base ctor's field writes.
    Put<void*>(self, 0x8, nullptr); // m_pParent
    Put<int32>(self, 0x10, duration);
    Put<int32>(self, 0x14, 0); // timer start
    Put<int32>(self, 0x18, 0); // timer duration
    Put<uint8>(self, 0x1C, 0); // timer active
    Put<uint8>(self, 0x1D, 0); // timer stopped
    Put<uint8>(self, 0x20, forever ? 1 : 0);
    Put<uint8>(self, 0x21, tillStopped ? 1 : 0);
    Put<float>(self, 0x24, blend);
}
extern "C" __attribute__((weak)) void
StubStandStillDtor(void*)
    asm("_ZN21CTaskSimpleStandStillD2Ev");
extern "C" __attribute__((weak)) void
StubStandStillDtor(void*) {
    ++g_baseDtorCalls;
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
extern "C" __attribute__((weak)) void StubSaveData(void* data,
                                                   int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
extern "C" __attribute__((weak)) void StubSaveData(void* data,
                                                   int32 size) {
    std::memcpy(g_saved + g_savedLen, data, size);
    g_savedLen += size;
}

// --- strong stubs (unmapped / base vtable entries) --------
extern "C" {
void* StubGetSubTask(const void*)
    asm("_ZNK11CTaskSimple10GetSubTaskEv");
void* StubGetSubTask(const void*) { return nullptr; }
bool StubIsSimple(const void*)
    asm("_ZNK11CTaskSimple12IsSimpleTaskEv");
bool StubIsSimple(const void*) { return true; }
bool StubSetPedPosition(void*, void*)
    asm("_ZN11CTaskSimple14SetPedPositionEP4CPed");
bool StubSetPedPosition(void*, void*) { return false; }
int32 StubGettPoolPedRef(void* ped)
    asm("_Z14GettPoolPedRefP4CPed");
int32 StubGettPoolPedRef(void* ped) {
    ++g_poolRefCalls;
    g_poolRefPed = ped;
    return 42;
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
    mutable int typeCalls = 0;
    explicit BadTask(CPed* target) : Self(target) {}
    int32 GetTaskType() const override {
        ++typeCalls;
        return 999;
    }
};
} // namespace

int main() {
    g_useDataFence = 0;
    g_exitEnterState = 0;
    ResetRecords();
    CPed* target = MakeTarget(7);
    CPed* ped = MakePed(7, 0);

    // Ctor with target: base (1000, true, false, 8.0f),
    // reference registered on &m_pTargetPed, type 1307.
    alignas(8) char raw[0x30];
    std::memset(raw, 0xAB, sizeof(raw));
    Self* task = ::new (raw) Self(target);
    assert(g_baseCtorCalls == 1);
    assert(g_baseDuration == 1000 && g_baseForever &&
           !g_baseTillStopped && g_baseBlend == 8.0f);
    assert(task->m_iDuration == 1000 && task->m_bForever &&
           !task->m_bTillStopped &&
           task->m_fIdleBlendDelta == 8.0f);
    assert(task->m_timer.m_iStartTime == 0 &&
           task->m_timer.m_iDuration == 0 &&
           task->m_timer.m_bIsActive == 0 &&
           task->m_timer.m_bIsStopped == 0);
    assert(task->m_pTargetPed == target);
    assert(g_registerCalls == 1 &&
           g_registerEntity == target &&
           g_registerRef ==
               reinterpret_cast<void**>(&task->m_pTargetPed));
    assert(task->GetTaskType() == 1307);

    // MakeAbortable: only priority exactly 2 (quirk).
    assert(!task->MakeAbortable(ped, 0, nullptr));
    assert(!task->MakeAbortable(ped, 1, nullptr));
    assert(task->MakeAbortable(ped, 2, nullptr));
    assert(!task->MakeAbortable(ped, 3, nullptr));
    assert(!task->MakeAbortable(nullptr, -2, nullptr));

    // Matching area codes, state 0: finished, base
    // ProcessPed not reached.
    ResetRecords();
    assert(task->ProcessPed(ped));
    assert(g_standStillCalls == 0);

    // Differing codes on foot: delegates to StandStill
    // and returns its result either way.
    ped = MakePed(3, 0);
    g_standStillResult = false;
    assert(!task->ProcessPed(ped));
    assert(g_standStillCalls == 1 && g_standStillPed == ped);
    g_standStillResult = true;
    assert(task->ProcessPed(ped));
    assert(g_standStillCalls == 2);

    // Differing codes in a vehicle: false outright, no
    // delegation. Other flag bits do not matter.
    ped = MakePed(3, 0x01);
    assert(!task->ProcessPed(ped));
    assert(g_standStillCalls == 2);
    ped = MakePed(3, 0xFE); // everything but bit 0
    g_standStillResult = true;
    assert(task->ProcessPed(ped));
    assert(g_standStillCalls == 3);

    // Nonzero exit/enter state skips the area test:
    // matching codes no longer finish (quirk).
    ped = MakePed(7, 0);
    g_exitEnterState = 2;
    g_standStillResult = false;
    assert(!task->ProcessPed(ped));
    assert(g_standStillCalls == 4);
    ped = MakePed(7, 0x01);
    assert(!task->ProcessPed(ped));
    assert(g_standStillCalls == 4);
    g_exitEnterState = 0;
    ped = MakePed(7, 0x01); // match wins even in vehicle
    assert(task->ProcessPed(ped));
    assert(g_standStillCalls == 4);

    // Clone: 0x30 alloc, target copied and re-registered,
    // base fields reset instead of copied (quirk);
    // deleting it cleans up + base dtor + operator delete.
    task->m_iDuration = 555;
    task->m_bForever = false;
    ResetRecords();
    CTask* clone = task->Clone();
    assert(clone != nullptr && clone != task);
    assert(g_taskNewCalls == 1 && g_lastAllocSize == 0x30);
    assert(g_baseCtorCalls == 1 && g_baseDuration == 1000 &&
           g_baseForever && !g_baseTillStopped &&
           g_baseBlend == 8.0f);
    Self* cloneSelf = static_cast<Self*>(clone);
    assert(cloneSelf->m_pTargetPed == target);
    assert(cloneSelf->m_iDuration == 1000 &&
           cloneSelf->m_bForever);
    assert(g_registerCalls == 1 &&
           g_registerEntity == target &&
           g_registerRef ==
               reinterpret_cast<void**>(
                   &cloneSelf->m_pTargetPed));
    assert(clone->GetTaskType() == 1307);
    delete clone;
    assert(g_cleanupCalls == 1 && g_cleanupEntity == target);
    assert(g_baseDtorCalls == 1 && g_taskDeleteCalls == 1);

    // Serialize with target: type then pool ref, fence
    // honoured before each save.
    ResetRecords();
    task->Serialize();
    assert(g_fenceCalls == 0 && g_errorCalls == 0);
    assert(g_savedLen == 8);
    assert(Get<int32>(g_saved, 0) == 1307);
    assert(Get<int32>(g_saved, 4) == 42);
    assert(g_poolRefCalls == 1 && g_poolRefPed == target);
    ResetRecords();
    g_useDataFence = 1;
    task->Serialize();
    assert(g_fenceCalls == 2 && g_savedLen == 8);
    assert(Get<int32>(g_saved, 0) == 1307);
    assert(Get<int32>(g_saved, 4) == 42);
    g_useDataFence = 0;

    // Serialize with a lying GetTaskType: the wrong type
    // is saved, then ClassSerializeError(1307, 999) after a
    // third GetTaskType call; no pool ref is saved.
    ResetRecords();
    alignas(8) char badRaw[sizeof(BadTask)];
    BadTask* bad = ::new (badRaw) BadTask(target);
    bad->Serialize();
    assert(g_savedLen == 4);
    assert(Get<int32>(g_saved, 0) == 999);
    assert(g_poolRefCalls == 0);
    assert(g_errorCalls == 1);
    assert(g_errorExpected == 1307 && g_errorActual == 999);
    assert(bad->typeCalls == 3);
    bad->~BadTask();
    assert(g_cleanupCalls == 1);

    // Explicit dtor cleans up the reference once and runs
    // the base dtor.
    ResetRecords();
    task->~Self();
    assert(g_cleanupCalls == 1 && g_cleanupEntity == target &&
           g_cleanupRef ==
               reinterpret_cast<void**>(&task->m_pTargetPed));
    assert(g_baseDtorCalls == 1);

    // Null target: no register/cleanup, ProcessPed true
    // without touching the ped, Serialize saves -1.
    ResetRecords();
    alignas(8) char nullRaw[0x30];
    Self* nullTask = ::new (nullRaw) Self(nullptr);
    assert(g_registerCalls == 0);
    assert(nullTask->m_pTargetPed == nullptr);
    assert(nullTask->ProcessPed(nullptr));
    assert(g_standStillCalls == 0);
    nullTask->Serialize();
    assert(g_savedLen == 8);
    assert(Get<int32>(g_saved, 0) == 1307);
    assert(Get<int32>(g_saved, 4) == -1);
    assert(g_poolRefCalls == 0);
    nullTask->~Self();
    assert(g_cleanupCalls == 0 && g_baseDtorCalls == 1);

    std::printf(
        "test_task_simple_wait_until_area_codes_match: OK\n");
    return 0;
}
