// Host tests for
// CTaskComplexGoToPointAndStandStillAndAchieveHeading
// (source/game/Task/
// TaskComplexGoToPointAndStandStillAndAchieveHeading.cpp).
// Recording fakes for every external; stubs for
// already-reversed symbols are weak (attribute in front),
// the rest are strong and live only here (several also
// have weak inert stubs in tests/collision_stubs.cpp that
// these strong definitions must supersede). No
// libc/libm/std:: stubs and no vtable/typeinfo stub for
// this class; the base-class typeinfo is provided like
// the other task tests. Reversed != verified: these
// tests pin the behaviour read from the disassembly, not
// device behaviour.
#undef NDEBUG
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>
#include <vector>

#include "game/Task/TaskComplexGoToPointAndStandStillAndAchieveHeading.h"

namespace {
using Task =
    CTaskComplexGoToPointAndStandStillAndAchieveHeading;

struct Raw {
    alignas(8) char b[0x100];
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
bool Near(float a, float b) { return std::fabs(a - b) < 1e-4f; }

Raw g_ped, g_sub;
void* g_subVtable[16];
int g_subType = 900;
int32 FakeSubType(const void*) { return g_subType; }

std::vector<std::size_t> g_allocSizes;
int g_taskDeletes = 0, g_simpleCtorCalls = 0;
int g_standStillCalls = 0, g_standStillTime = -1;
bool g_standStillFlags[2] = {};
float g_standStillRadius = 0;
int g_fenceCalls = 0, g_serializeErrors = 0;
std::vector<uint8> g_save, g_load;
std::size_t g_loadPos = 0;

CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CTask* Sub() { return reinterpret_cast<CTask*>(g_sub.b); }

void ResetFakes() {
    std::memset(g_ped.b, 0, sizeof(g_ped.b));
    std::memset(g_sub.b, 0, sizeof(g_sub.b));
    for (auto& slot : g_subVtable)
        slot = nullptr;
    g_subVtable[5] = reinterpret_cast<void*>(&FakeSubType);
    Put<void*>(g_sub.b, 0, g_subVtable);
    g_subType = 900;
    g_allocSizes.clear();
    g_taskDeletes = 0;
    g_simpleCtorCalls = 0;
    g_standStillCalls = 0;
    g_fenceCalls = 0;
    g_serializeErrors = 0;
    g_save.clear();
    g_load.clear();
    g_loadPos = 0;
}
} // namespace

// Base-class typeinfo, like the other task tests.
char taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");
extern uint8 useDataFenceStub asm("UseDataFence");
uint8 useDataFenceStub = 0;

// CreateTask default statics: strong definitions with
// sentinel values (real values 0.5f/0.5f/0.2f) so the
// test proves CreateTask reads the statics, not literals.
// No reversed TU defines them yet; collision_stubs.cpp
// only has weak inert stubs.
extern "C" {
float goToTargetRadiusStub
    asm("_ZN15CTaskSimpleGoTo16ms_fTargetRadiusE") = 11.0f;
float headingRateStub
    asm("_ZN25CTaskSimpleAchieveHeading25ms_fHeadingChangeRateFracE") =
        22.0f;
float headingToleranceStub
    asm("_ZN25CTaskSimpleAchieveHeading20ms_fHeadingToleranceE") =
        33.0f;
} // extern "C"

// --- weak stubs (already reversed) -------------------------
extern "C" {
__attribute__((weak)) void StubSave(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
__attribute__((weak)) void StubSave(void* data, int32 size) {
    const uint8* p = static_cast<const uint8*>(data);
    g_save.insert(g_save.end(), p, p + size);
}
__attribute__((weak)) void StubLoad(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
__attribute__((weak)) void StubLoad(void* data, int32 size) {
    std::memcpy(data, g_load.data() + g_loadPos,
                static_cast<std::size_t>(size));
    g_loadPos += static_cast<std::size_t>(size);
}
} // extern "C"

// --- strong stubs (not yet reversed) -----------------------
extern "C" {
void* StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* StubTaskNew(std::size_t size) {
    g_allocSizes.push_back(size);
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size);
    return p;
}
void StubTaskDelete(void* p) asm("_ZN5CTaskdlEPv");
void StubTaskDelete(void* p) {
    ++g_taskDeletes;
    std::free(p);
}
void StubSimpleCtor(void*) asm("_ZN11CTaskSimpleC2Ev");
void StubSimpleCtor(void*) { ++g_simpleCtorCalls; }
void StubStandStill(void*, int32 time, bool a, bool b,
                    float radius)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
void StubStandStill(void*, int32 time, bool a, bool b,
                    float radius) {
    ++g_standStillCalls;
    g_standStillTime = time;
    g_standStillFlags[0] = a;
    g_standStillFlags[1] = b;
    g_standStillRadius = radius;
}
void StubAddFence() asm("_Z12AddDataFencev");
void StubAddFence() {
    ++g_fenceCalls;
    g_save.push_back(0x34);
    g_save.push_back(0x12);
}
void StubSerializeError(int32, int32)
    asm("_Z19ClassSerializeErrorii");
void StubSerializeError(int32, int32) { ++g_serializeErrors; }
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
bool StubIsSimple(const void*)
    asm("_ZNK12CTaskComplex12IsSimpleTaskEv");
bool StubIsSimple(const void*) { return false; }
void StubSetSubTask(void* self, void* sub)
    asm("_ZN12CTaskComplex10SetSubTaskEP5CTask");
void StubSetSubTask(void* self, void* sub) {
    Put<void*>(self, 0x10, sub);
}
bool StubComplexAbort(void*, void*, int32, const void*)
    asm("_ZN12CTaskComplex13MakeAbortableEP4CPediPK6CEvent");
bool StubComplexAbort(void*, void*, int32, const void*) {
    return true;
}
void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
} // extern "C"

namespace {

void TestCtorCloneDtor() {
    ResetFakes();
    alignas(8) char buf[sizeof(Task)];
    std::memset(buf, 0xFF, sizeof(buf));
    Task* task = ::new (buf) Task(4, CVector(1, 2, 3), 1.5f,
                                  0.5f, 0.25f, 0.125f);
    assert(task->GetTaskType() == 904);
    assert(task->m_iMoveState == 4);
    assert(Near(task->m_vTarget.x, 1));
    assert(Near(task->m_vTarget.z, 3));
    assert(Near(task->m_fTargetRadius, 0.5f));
    assert(Near(task->m_fDesiredHeading, 1.5f));
    assert(Near(task->m_fHeadingChangeRateFrac, 0.25f));
    assert(Near(task->m_fHeadingTolerance, 0.125f));
    assert(task->m_bNewTarget);
    // Untouched flag bits/pad keep the allocation bytes.
    assert(Get<uint8>(buf, 0x38) == 0xFF);
    assert(Get<uint8>(buf, 0x39) == 0xFF);

    // SetMoveState is a plain store; SetTargetAndHeading
    // with force stores everything and re-arms newTarget.
    task->SetMoveState(7);
    assert(task->m_iMoveState == 7);
    task->m_bNewTarget = false;
    task->SetTargetAndHeading(CVector(9, 8, 7), 2.0f, 3.0f,
                              0.5f, 0.2f, true);
    assert(task->m_bNewTarget);
    assert(Near(task->m_vTarget.x, 9));
    assert(Near(task->m_fDesiredHeading, 3.0f));

    Task* cloned = static_cast<Task*>(task->Clone());
    assert(g_allocSizes.back() == 0x40);
    assert(cloned->m_iMoveState == 7);
    assert(Near(cloned->m_vTarget.y, 8));
    assert(Near(cloned->m_fTargetRadius, 2.0f));
    assert(Near(cloned->m_fDesiredHeading, 3.0f));
    assert(Near(cloned->m_fHeadingChangeRateFrac, 0.5f));
    assert(Near(cloned->m_fHeadingTolerance, 0.2f));
    // Clone goes through the ctor: newTarget always set.
    assert(cloned->m_bNewTarget);
    delete cloned;
    assert(g_taskDeletes == 1);
    task->~Task();
}

void TestCreateSubTask() {
    ResetFakes();
    Task task(4, CVector(10, 20, 30), 1.5f, 0.5f, 0.25f,
              0.125f);

    // 900 go to point, inline-constructed; flag bytes keep
    // the 0xAB allocation bits outside the written masks.
    CTask* go = task.CreateSubTask(900);
    assert(g_allocSizes.back() == 0x38);
    assert(g_simpleCtorCalls == 1);
    assert(Get<int32>(go, 0x10) == 4);
    assert(Near(Get<CVector>(go, 0x14).x, 10));
    assert(Near(Get<CVector>(go, 0x14).z, 30));
    assert(Near(Get<float>(go, 0x20), 0.5f));
    assert(Get<uint8>(go, 0x24) == (0xAB & 0xC0));
    assert(Get<uint8>(go, 0x25) == (0xAB & 0xE0));
    std::free(go);

    // 203 stand still: time 0, both flags false, radius 8.
    CTask* stand = task.CreateSubTask(203);
    assert(g_allocSizes.back() == 0x28);
    assert(g_standStillCalls == 1);
    assert(g_standStillTime == 0);
    assert(!g_standStillFlags[0] && !g_standStillFlags[1]);
    assert(Near(g_standStillRadius, 8.0f));
    std::free(stand);

    // 902 achieve heading, inline-constructed; only bit 0
    // of the flag byte is cleared.
    CTask* heading = task.CreateSubTask(902);
    assert(g_allocSizes.back() == 0x20);
    assert(g_simpleCtorCalls == 2);
    assert(Near(Get<float>(heading, 0x10), 1.5f));
    assert(Near(Get<float>(heading, 0x14), 0.25f));
    assert(Near(Get<float>(heading, 0x18), 0.125f));
    assert(Get<uint8>(heading, 0x1C) == (0xAB & 0xFE));
    std::free(heading);

    assert(task.CreateSubTask(1302) == nullptr);
    assert(task.CreateSubTask(999) == nullptr);
}

void TestFirstNextControl() {
    ResetFakes();
    Task task(4, CVector(10, 0, 0), 1.5f, 0.5f, 0.25f,
              0.125f);
    // First subtask is always 900 (ped ignored, even null
    // would do); newTarget cleared.
    CTask* first = task.CreateFirstSubTask(Ped());
    assert(!task.m_bNewTarget);
    assert(g_allocSizes.back() == 0x38);
    assert(Get<int32>(first, 0x10) == 4);
    std::free(first);

    task.m_pSubTask = Sub();
    // After 900: 203. After 203: 902. After 902: 1302 ->
    // nullptr. Unknown: nullptr.
    g_subType = 900;
    CTask* next = task.CreateNextSubTask(Ped());
    assert(g_standStillCalls == 1);
    std::free(next);
    g_subType = 203;
    next = task.CreateNextSubTask(Ped());
    assert(g_allocSizes.back() == 0x20);
    assert(Near(Get<float>(next, 0x10), 1.5f));
    std::free(next);
    g_subType = 902;
    assert(task.CreateNextSubTask(Ped()) == nullptr);
    g_subType = 555;
    assert(task.CreateNextSubTask(Ped()) == nullptr);

    // Control without newTarget: a 900 subtask gets its
    // move state rewritten from m_iMoveState; other types
    // are left alone. The subtask is returned either way.
    task.m_bNewTarget = false;
    task.SetMoveState(6);
    g_subType = 900;
    Put<int32>(g_sub.b, 0x10, 4);
    assert(task.ControlSubTask(Ped()) == Sub());
    assert(Get<int32>(g_sub.b, 0x10) == 6);
    g_subType = 203;
    Put<int32>(g_sub.b, 0x10, 4);
    assert(task.ControlSubTask(Ped()) == Sub());
    assert(Get<int32>(g_sub.b, 0x10) == 4);

    // Control with newTarget: virtual CreateFirstSubTask,
    // no abort of the old subtask; newTarget cleared.
    task.m_bNewTarget = true;
    CTask* controlled = task.ControlSubTask(Ped());
    assert(controlled != Sub());
    assert(!task.m_bNewTarget);
    assert(g_allocSizes.back() == 0x38);
    assert(Get<int32>(controlled, 0x10) == 6);
    std::free(controlled);
}

void TestSerializeCreateTask() {
    ResetFakes();
    useDataFenceStub = 0;
    Task task(4, CVector(1, 2, 3), 1.5f, 0.5f, 0.25f,
              0.125f);
    task.Serialize();
    // type + moveState + target + desiredHeading only;
    // radius/rate/tolerance are dropped (quirk).
    assert(g_save.size() == 4 + 4 + 12 + 4);
    assert(Get<int32>(g_save.data(), 0) == 904);
    assert(Get<int32>(g_save.data(), 4) == 4);
    assert(Near(Get<CVector>(g_save.data(), 8).z, 3));
    assert(Near(Get<float>(g_save.data(), 20), 1.5f));
    assert(g_serializeErrors == 0);

    // CreateTask restores radius/rate/tolerance from the
    // default statics (sentinels here), not the saved
    // values.
    g_load = g_save;
    g_loadPos = 4; // type already consumed by the caller
    Task* loaded = static_cast<Task*>(Task::CreateTask());
    assert(g_allocSizes.back() == 0x40);
    assert(loaded->m_iMoveState == 4);
    assert(Near(loaded->m_vTarget.y, 2));
    assert(Near(loaded->m_fDesiredHeading, 1.5f));
    assert(Near(loaded->m_fTargetRadius, 11.0f));
    assert(Near(loaded->m_fHeadingChangeRateFrac, 22.0f));
    assert(Near(loaded->m_fHeadingTolerance, 33.0f));
    assert(loaded->m_bNewTarget);
    delete loaded;

    // With the data fence on, every saved value is
    // preceded by a fence and every loaded value consumes
    // one.
    ResetFakes();
    useDataFenceStub = 1;
    task.Serialize();
    assert(g_fenceCalls == 4);
    assert(g_save.size() == 4 * 2 + 24);
    g_load = g_save;
    g_loadPos = 2 + 4; // fence + type consumed by caller
    loaded = static_cast<Task*>(Task::CreateTask());
    assert(loaded->m_iMoveState == 4);
    assert(Near(loaded->m_fDesiredHeading, 1.5f));
    assert(g_loadPos == g_load.size());
    delete loaded;
    useDataFenceStub = 0;
}

} // namespace

int main() {
    TestCtorCloneDtor();
    TestCreateSubTask();
    TestFirstNextControl();
    TestSerializeCreateTask();
    std::printf("all tests passed\n");
    return 0;
}
