// Host tests for CTaskSimpleDieInCar
// (source/game/Task/TaskSimpleDieInCar.cpp). Recording fakes
// for every external; stubs for already-reversed symbols
// (CTaskSimpleDie base, game storage) are weak (attribute in
// front, out-of-line) and mimic the reversed bodies, so the
// assertions also hold if the real bodies win at link time.
// Base symbols with weak-inert entries in
// tests/collision_stubs.cpp are strong here. No
// libc/libm/std::/global new/delete stubs; the base class
// typeinfo is provided like the other task tests. No vptr
// assertions. Reversed != verified: these tests pin the
// behaviour read from the disassembly, not device behaviour.
#undef NDEBUG // asserts carry side effects; suite builds Release
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "game/Task/TaskSimpleDieInCar.h"

namespace {
std::vector<char> g_save;
std::vector<char> g_load;
std::size_t g_loadPos = 0;
int g_fenceCalls = 0;
int g_serializeErrors = 0;
int32 g_lastErrorExpected = -1;
int32 g_lastErrorActual = -1;
int g_dieCtorCalls = 0;
int32 g_lastCtorGroup = -1;
int32 g_lastCtorAnim = -1;
float g_lastCtorBlend = -1.0f;
float g_lastCtorSpeed = -1.0f;
int g_dieDtorCalls = 0;
int g_dieProcessCalls = 0;
bool g_dieProcessResult = true; // proves the discard quirk
int g_dieAbortCalls = 0;
std::vector<std::size_t> g_allocSizes;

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
void PushLoadInt(int32 value) {
    const char* p = reinterpret_cast<const char*>(&value);
    g_load.insert(g_load.end(), p, p + sizeof(value));
}
void PushLoadFence() {
    const uint16 fence = 0xBEEF;
    const char* p = reinterpret_cast<const char*>(&fence);
    g_load.insert(g_load.end(), p, p + sizeof(fence));
}
int32 SavedInt(std::size_t index) {
    int32 value;
    std::memcpy(&value, g_save.data() + index * sizeof(int32),
                sizeof(value));
    return value;
}
constexpr uint64 kPending = uint64(1) << 37;
void Reset() {
    g_save.clear();
    g_load.clear();
    g_loadPos = 0;
    g_fenceCalls = g_serializeErrors = 0;
    g_lastErrorExpected = g_lastErrorActual = -1;
    g_dieCtorCalls = g_dieDtorCalls = 0;
    g_dieProcessCalls = g_dieAbortCalls = 0;
    g_dieProcessResult = true;
    g_allocSizes.clear();
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
uint8 useDataFence asm("UseDataFence") = 0;
char dieTypeInfo[32] asm("_ZTI14CTaskSimpleDie");
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
// CTaskSimpleDie base ctor, mimicking the reversed body.
__attribute__((weak)) void StubDieCtor(void* self, int32 group,
                                       int32 anim, float blend,
                                       float speed)
    asm("_ZN14CTaskSimpleDieC2E12AssocGroupId11AnimationIdff");
__attribute__((weak)) void StubDieCtor(void* self, int32 group,
                                       int32 anim, float blend,
                                       float speed) {
    ++g_dieCtorCalls;
    g_lastCtorGroup = group;
    g_lastCtorAnim = anim;
    g_lastCtorBlend = blend;
    g_lastCtorSpeed = speed;
    Put<void*>(self, 0x8, nullptr); // m_pParent
    Put<int32>(self, 0x10, group);
    Put<int32>(self, 0x14, anim);
    Put<void*>(self, 0x18, nullptr);
    Put<int32>(self, 0x20, 0);
    Put<float>(self, 0x24, blend);
    Put<float>(self, 0x28, speed);
    Put<uint8>(self, 0x2C,
               static_cast<uint8>(Get<uint8>(self, 0x2C) & 0xFC));
    Put<void*>(self, 0x30, nullptr);
}
__attribute__((weak)) void StubDieDtor(void*)
    asm("_ZN14CTaskSimpleDieD2Ev");
__attribute__((weak)) void StubDieDtor(void*) {
    ++g_dieDtorCalls;
}
// Mimics the finished+sent path of the reversed body (sets
// the ped pending bit); returns true so the test can prove
// CTaskSimpleDieInCar::ProcessPed discards the result.
__attribute__((weak)) bool StubDieProcess(void*, void* ped)
    asm("_ZN14CTaskSimpleDie10ProcessPedEP4CPed");
__attribute__((weak)) bool StubDieProcess(void*, void* ped) {
    ++g_dieProcessCalls;
    Put<uint64>(ped, 0x58C, Get<uint64>(ped, 0x58C) | kPending);
    return g_dieProcessResult;
}
// Mimics the reversed body for priority 0 / no event:
// clears the pending bit, refuses.
__attribute__((weak)) bool StubDieAbort(void*, void* ped, int32,
                                        const void*)
    asm("_ZN14CTaskSimpleDie13MakeAbortableEP4CPediPK6CEvent");
__attribute__((weak)) bool StubDieAbort(void*, void* ped, int32,
                                        const void*) {
    ++g_dieAbortCalls;
    Put<uint64>(ped, 0x58C, Get<uint64>(ped, 0x58C) & ~kPending);
    return false;
}
__attribute__((weak)) void StubSave(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
__attribute__((weak)) void StubSave(void* data, int32 size) {
    const char* p = static_cast<const char*>(data);
    g_save.insert(g_save.end(), p, p + size);
}
__attribute__((weak)) void StubLoad(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
__attribute__((weak)) void StubLoad(void* data, int32 size) {
    assert(g_loadPos + static_cast<std::size_t>(size) <=
           g_load.size());
    std::memcpy(data, g_load.data() + g_loadPos, size);
    g_loadPos += static_cast<std::size_t>(size);
}
} // extern "C"

// --- strong stubs (weak-inert in collision_stubs.cpp) -----------
extern "C" {
void* StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* StubTaskNew(std::size_t size) {
    g_allocSizes.push_back(size);
    return std::malloc(size);
}
void StubTaskDelete(void* p) asm("_ZN5CTaskdlEPv");
void StubTaskDelete(void* p) { std::free(p); }
void* StubGetSubTask(const void*)
    asm("_ZNK11CTaskSimple10GetSubTaskEv");
void* StubGetSubTask(const void*) { return nullptr; }
bool StubIsSimpleTask(const void*)
    asm("_ZNK11CTaskSimple12IsSimpleTaskEv");
bool StubIsSimpleTask(const void*) { return true; }
bool StubSetPedPosition(void*, void*)
    asm("_ZN11CTaskSimple14SetPedPositionEP4CPed");
bool StubSetPedPosition(void*, void*) { return false; }
void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
void StubFence() asm("_Z12AddDataFencev");
void StubFence() { ++g_fenceCalls; }
void StubSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");
void StubSerializeError(int32 expected, int32 actual) {
    ++g_serializeErrors;
    g_lastErrorExpected = expected;
    g_lastErrorActual = actual;
}
} // extern "C"

namespace {
// Forces the Serialize type-mismatch path.
class WrongType : public CTaskSimpleDieInCar {
public:
    WrongType()
        : CTaskSimpleDieInCar(static_cast<AssocGroupId>(7),
                              static_cast<AnimationId>(187)) {}
    int32 GetTaskType() const override { return 999; }
};
} // namespace

int main() {
    // Ctor defaults: blend 4.0, speed 0, rest zeroed.
    Reset();
    useDataFence = 0;
    {
        CTaskSimpleDieInCar task(static_cast<AssocGroupId>(0),
                                 static_cast<AnimationId>(188));
        assert(task.GetTaskType() == 214);
        assert(task.IsSimpleTask());
        assert(task.GetSubTask() == nullptr);
        assert(task.m_animGroup == 0);
        assert(task.m_animID == 188);
        assert(task.m_pAnimHierarchy == nullptr);
        assert(task.m_flags == 0);
        assert(task.m_fBlendDelta == 4.0f);
        assert(task.m_fAnimSpeed == 0.0f);
        assert(!task.m_bIsFinished && !task.m_bSentDeathEvent);
        assert(task.m_pAnim == nullptr);
    }

    // Clone carries only group/anim (quirk).
    Reset();
    {
        CTaskSimpleDieInCar task(static_cast<AssocGroupId>(7),
                                 static_cast<AnimationId>(187));
        Raw hier;
        task.m_pAnimHierarchy =
            reinterpret_cast<CAnimBlendHierarchy*>(hier.b);
        task.m_flags = 9;
        task.m_fBlendDelta = 1.5f;
        task.m_fAnimSpeed = 2.5f;
        task.m_bIsFinished = 1;
        task.m_bSentDeathEvent = 1;
        CTask* cloneBase = task.Clone();
        assert(cloneBase != nullptr);
        assert(g_allocSizes.size() == 1 &&
               g_allocSizes[0] == 0x38);
        auto* clone =
            static_cast<CTaskSimpleDieInCar*>(cloneBase);
        assert(clone->GetTaskType() == 214);
        assert(clone->m_animGroup == 7);
        assert(clone->m_animID == 187);
        assert(clone->m_pAnimHierarchy == nullptr);
        assert(clone->m_flags == 0);
        assert(clone->m_fBlendDelta == 4.0f);
        assert(clone->m_fAnimSpeed == 0.0f);
        assert(!clone->m_bIsFinished &&
               !clone->m_bSentDeathEvent);
        assert(clone->m_pAnim == nullptr);
        delete cloneBase; // D0 path
    }

    // ProcessPed delegates and always returns false, even
    // when the base result is true (fake) — the finished+sent
    // state makes the real base set the ped pending bit.
    Reset();
    {
        CTaskSimpleDieInCar task(static_cast<AssocGroupId>(0),
                                 static_cast<AnimationId>(187));
        task.m_bIsFinished = 1;
        task.m_bSentDeathEvent = 1;
        Raw ped;
        const bool result = task.ProcessPed(
            reinterpret_cast<CPed*>(ped.b));
        assert(!result);
        assert((Get<uint64>(ped.b, 0x58C) & kPending) != 0);
        // MakeAbortable is inherited from CTaskSimpleDie.
        const bool abortable = task.MakeAbortable(
            reinterpret_cast<CPed*>(ped.b), 0, nullptr);
        assert(!abortable);
        assert((Get<uint64>(ped.b, 0x58C) & kPending) == 0);
    }

    // Serialize: type, group, anim; fence before each value.
    Reset();
    useDataFence = 1;
    {
        CTaskSimpleDieInCar task(static_cast<AssocGroupId>(7),
                                 static_cast<AnimationId>(187));
        task.Serialize();
        assert(g_save.size() == 3 * sizeof(int32));
        assert(SavedInt(0) == 214);
        assert(SavedInt(1) == 7);
        assert(SavedInt(2) == 187);
        assert(g_fenceCalls == 3);
        assert(g_serializeErrors == 0);
    }
    // Serialize mismatch: only the type is written.
    Reset();
    useDataFence = 0;
    {
        WrongType task;
        task.Serialize();
        assert(g_save.size() == sizeof(int32));
        assert(SavedInt(0) == 999);
        assert(g_serializeErrors == 1);
        assert(g_lastErrorExpected == 214);
        assert(g_lastErrorActual == 999);
    }

    // CreateTask: group first, then anim; fence consumed
    // before each value and the flag restored.
    Reset();
    useDataFence = 1;
    PushLoadFence();
    PushLoadInt(7);
    PushLoadFence();
    PushLoadInt(187);
    {
        CTask* created = CTaskSimpleDieInCar::CreateTask();
        assert(created != nullptr);
        assert(g_loadPos == g_load.size());
        assert(useDataFence == 1);
        auto* task = static_cast<CTaskSimpleDieInCar*>(created);
        assert(task->GetTaskType() == 214);
        assert(task->m_animGroup == 7);
        assert(task->m_animID == 187);
        assert(task->m_fBlendDelta == 4.0f);
        assert(task->m_fAnimSpeed == 0.0f);
        delete created;
    }
    // CreateTask without fence.
    Reset();
    useDataFence = 0;
    PushLoadInt(0);
    PushLoadInt(188);
    {
        CTask* created = CTaskSimpleDieInCar::CreateTask();
        assert(g_loadPos == g_load.size());
        auto* task = static_cast<CTaskSimpleDieInCar*>(created);
        assert(task->m_animGroup == 0);
        assert(task->m_animID == 188);
        delete created;
    }

    std::printf("test_task_simple_die_in_car OK\n");
    return 0;
}
