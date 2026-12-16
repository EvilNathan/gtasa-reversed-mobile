// Host tests for CTaskSimpleOnEscalator
// (source/game/Task/TaskSimpleOnEscalator.cpp). Fake peds /
// standing-on entities are raw buffers: ped +0x6C8 desired
// heading, +0x6F8 entity standing on; entity +0x32 model
// index (int16), +0x68/+0x6C move speed x/y. Stubs for
// already-reversed symbols (CTaskSimpleStandStill
// ctor/dtor/ProcessPed, CGeneral angle helpers, CTask
// new/delete/StopTimer, _SaveDataToWorkBuffer) are weak,
// attribute in front of the out-of-line definition; the
// not-yet-reversed CTaskSimple vtable entries (weak inert
// stubs exist in tests/collision_stubs.cpp) and the other
// unmapped externals are strong. No libc/libm/std::/global
// new/delete/vtable/typeinfo stubs for this class (the
// base-class typeinfo data is provided like the other task
// tests); malloc/free are real. Reversed != verified:
// these tests pin the behaviour read from the disassembly,
// not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>
#include <new>

#include "game/Task/TaskSimpleOnEscalator.h"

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

using Self = CTaskSimpleOnEscalator;

alignas(8) char g_pedRaw[0x800];
alignas(8) char g_entityRaw[0x100];

CPed* MakePed(void* standingOn) {
    std::memset(g_pedRaw, 0, sizeof(g_pedRaw));
    Put<void*>(g_pedRaw, 0x6F8, standingOn);
    Put<float>(g_pedRaw, 0x6C8, -99.0f); // heading sentinel
    return reinterpret_cast<CPed*>(g_pedRaw);
}
void* MakeEntity(int16 modelIndex, float vx, float vy) {
    std::memset(g_entityRaw, 0, sizeof(g_entityRaw));
    Put<int16>(g_entityRaw, 0x32, modelIndex);
    Put<float>(g_entityRaw, 0x68, vx);
    Put<float>(g_entityRaw, 0x6C, vy);
    return g_entityRaw;
}

int g_baseCtorCalls = 0, g_baseDtorCalls = 0;
int32 g_baseDuration = -1;
bool g_baseForever = false, g_baseTillStopped = true;
float g_baseBlend = 0.0f;
int g_standStillCalls = 0;
void* g_standStillPed = nullptr;
bool g_standStillResult = false;
int g_angleCalls = 0, g_limitCalls = 0;
float g_angleArgs[4] = {0, 0, 0, 0};
float g_angleResult = 0.0f, g_limitArg = 0.0f,
      g_limitResult = 0.0f;
int g_taskNewCalls = 0, g_taskDeleteCalls = 0;
std::size_t g_lastAllocSize = 0;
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
    g_standStillResult = false;
    g_angleCalls = g_limitCalls = 0;
    g_angleArgs[0] = g_angleArgs[1] = g_angleArgs[2] =
        g_angleArgs[3] = 0.0f;
    g_angleResult = g_limitArg = g_limitResult = 0.0f;
    g_taskNewCalls = g_taskDeleteCalls = 0;
    g_lastAllocSize = 0;
    g_savedLen = g_fenceCalls = g_errorCalls = 0;
    g_errorExpected = g_errorActual = -1;
}
} // namespace

// --- data globals the .cpp reaches by asm label -----------
// MI values are arbitrary distinct sentinels here; in the
// locked build both globals are 0xFFFF in the file image
// and assigned at runtime (INFERENSI).
uint16 MI_ESCALATORSTEP = 1655;
uint16 MI_ESCALATORSTEP8 = 1663;
extern "C" {
uint8 g_useDataFence asm("UseDataFence") = 0;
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
extern "C" __attribute__((weak)) bool StubStandStillMakeAbortable(
    void*, void*, int32, const void*)
    asm("_ZN21CTaskSimpleStandStill13MakeAbortableEP4CPediPK6CEvent");
extern "C" __attribute__((weak)) bool StubStandStillMakeAbortable(
    void*, void*, int32, const void*) {
    return true;
}
extern "C" __attribute__((weak)) float StubGetRadianAngle(
    float x1, float y1, float x2, float y2)
    asm("_ZN8CGeneral27GetRadianAngleBetweenPointsEffff");
extern "C" __attribute__((weak)) float StubGetRadianAngle(
    float x1, float y1, float x2, float y2) {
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
extern "C" __attribute__((weak)) void
StubTaskDelete(void* p) asm("_ZN5CTaskdlEPv");
extern "C" __attribute__((weak)) void StubTaskDelete(void* p) {
    ++g_taskDeleteCalls;
    std::free(p);
}
extern "C" __attribute__((weak)) void
StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
extern "C" __attribute__((weak)) void
StubStopTimer(void*, const void*) {}
extern "C" __attribute__((weak)) void
StubSaveData(void* data, int32 size)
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
    int32 GetTaskType() const override {
        ++typeCalls;
        return 999;
    }
};
} // namespace

int main() {
    // Ctor: base built as (0, true, false, 8.0f); task
    // type 1308; allocation size 0x28; pad bytes untouched.
    ResetRecords();
    {
        Self* task = new Self();
        assert(task->GetTaskType() == 1308);
        assert(g_baseCtorCalls == 1 && g_baseDuration == 0 &&
               g_baseForever && !g_baseTillStopped &&
               g_baseBlend == 8.0f);
        assert(task->m_iDuration == 0 && task->m_bForever &&
               !task->m_bTillStopped &&
               task->m_fIdleBlendDelta == 8.0f);
        assert(task->m_timer.m_iStartTime == 0 &&
               task->m_timer.m_iDuration == 0 &&
               task->m_timer.m_bIsActive == 0 &&
               task->m_timer.m_bIsStopped == 0);
        assert(task->m_pParent == nullptr);
        assert(g_taskNewCalls == 1 && g_lastAllocSize == 0x28);
        for (int i : {0x1E, 0x1F, 0x22, 0x23})
            assert(Get<uint8>(task, i) == 0xAB);
        delete task;
        assert(g_taskDeleteCalls == 1 && g_baseDtorCalls == 1);
    }

    // Clone: ctor re-run, nothing copied from the source.
    ResetRecords();
    {
        Self task;
        task.m_iDuration = 4242;
        task.m_bForever = false;
        task.m_bTillStopped = true;
        task.m_fIdleBlendDelta = 1.5f;
        task.m_timer.m_iStartTime = 777;
        task.m_timer.m_bIsActive = 1;
        Self* clone = static_cast<Self*>(task.Clone());
        assert(clone->GetTaskType() == 1308);
        assert(clone->m_iDuration == 0 && clone->m_bForever &&
               !clone->m_bTillStopped &&
               clone->m_fIdleBlendDelta == 8.0f);
        assert(clone->m_timer.m_iStartTime == 0 &&
               clone->m_timer.m_bIsActive == 0);
        assert(g_lastAllocSize == 0x28);
        for (int i : {0x1E, 0x1F, 0x22, 0x23})
            assert(Get<uint8>(clone, i) == 0xAB);
        delete clone;
    }

    // ProcessPed, not standing on anything: base runs,
    // task finishes, heading untouched, no angle math.
    // The base result is discarded either way (quirk).
    for (bool baseResult : {false, true}) {
        ResetRecords();
        Self task;
        g_standStillResult = baseResult;
        CPed* ped = MakePed(nullptr);
        assert(task.ProcessPed(ped));
        assert(g_standStillCalls == 1 &&
               g_standStillPed == ped);
        assert(g_angleCalls == 0 && g_limitCalls == 0);
        assert(Get<float>(g_pedRaw, 0x6C8) == -99.0f);
    }

    // Standing on a non-escalator model: finishes, heading
    // untouched.
    ResetRecords();
    {
        Self task;
        CPed* ped = MakePed(MakeEntity(1234, 1.0f, 2.0f));
        assert(task.ProcessPed(ped));
        assert(g_standStillCalls == 1);
        assert(g_angleCalls == 0 && g_limitCalls == 0);
        assert(Get<float>(g_pedRaw, 0x6C8) == -99.0f);
    }

    // On either escalator-step model: keeps standing
    // (false) even when the base says finished, heading =
    // Limit(GetRadianAngleBetweenPoints(vx, vy, 0, 0)).
    for (uint16 model : {MI_ESCALATORSTEP, MI_ESCALATORSTEP8}) {
        ResetRecords();
        Self task;
        g_standStillResult = true; // discarded (quirk)
        g_angleResult = 2.25f;
        g_limitResult = -1.5f;
        CPed* ped = MakePed(MakeEntity(
            static_cast<int16>(model), 0.5f, -0.25f));
        assert(!task.ProcessPed(ped));
        assert(g_standStillCalls == 1 &&
               g_standStillPed == ped);
        assert(g_angleCalls == 1 && g_angleArgs[0] == 0.5f &&
               g_angleArgs[1] == -0.25f &&
               g_angleArgs[2] == 0.0f &&
               g_angleArgs[3] == 0.0f);
        assert(g_limitCalls == 1 && g_limitArg == 2.25f);
        assert(Get<float>(g_pedRaw, 0x6C8) == -1.5f);
    }

    // Sign-extension quirk: a model index with bit 15 set
    // (int16 -1) never matches a uint16 global of 0xFFFF.
    ResetRecords();
    {
        Self task;
        MI_ESCALATORSTEP = 0xFFFF;
        CPed* ped = MakePed(MakeEntity(-1, 1.0f, 0.0f));
        assert(task.ProcessPed(ped));
        assert(g_angleCalls == 0);
        MI_ESCALATORSTEP = 1655;
    }

    // Serialize: only the task type is saved (quirk), with
    // and without the data fence.
    for (uint8 fence : {uint8(0), uint8(1)}) {
        ResetRecords();
        Self task;
        g_useDataFence = fence;
        task.Serialize();
        assert(g_fenceCalls == (fence ? 1 : 0));
        assert(g_savedLen == 4);
        int32 savedType;
        std::memcpy(&savedType, g_saved, 4);
        assert(savedType == 1308);
        assert(g_errorCalls == 0);
        g_useDataFence = 0;
    }

    // Foreign task type: saved, then error; GetTaskType is
    // dispatched virtually at all three sites.
    ResetRecords();
    {
        BadTask task;
        g_useDataFence = 1;
        task.Serialize();
        assert(task.typeCalls == 3);
        assert(g_savedLen == 4 && g_fenceCalls == 1);
        int32 savedType;
        std::memcpy(&savedType, g_saved, 4);
        assert(savedType == 999);
        assert(g_errorCalls == 1 && g_errorExpected == 1308 &&
               g_errorActual == 999);
        g_useDataFence = 0;
    }

    std::printf("all tests passed\n");
    return 0;
}
