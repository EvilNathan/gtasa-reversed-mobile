// Host tests for
// CTaskComplexUseClosestFreeScriptedAttractor
// (source/game/Task/
// TaskComplexUseClosestFreeScriptedAttractor.cpp).
// Recording fakes for every external; stubs for
// already-reversed symbols are weak (attribute in front of
// the definition), the rest are strong and live only here.
// No libc/libm/std::/global new/delete or vtable/typeinfo
// stubs for this class (the inline-constructed subtask
// vtables are weak externs in the .cpp and stay null here,
// so those vtable pointers read as 0x10); the base class
// typeinfo is provided like the other task tests.
// Reversed != verified: these tests pin the behaviour read
// from the disassembly, not device behaviour.
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <vector>

#include "game/Task/TaskComplexUseClosestFreeScriptedAttractor.h"

extern char msEffects[];
extern bool msActivated[];
extern CEffectUserList msUserLists[];
extern uint8 useDataFence;

namespace {
int g_failures = 0;
void Check(bool ok, const char* expr, int line) {
    if (!ok) {
        std::printf("FAIL line %d: %s\n", line, expr);
        ++g_failures;
    }
}
#define CHECK(expr) Check((expr), #expr, __LINE__)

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

using Self = CTaskComplexUseClosestFreeScriptedAttractor;

Raw g_ped, g_matrix, g_manager, g_sub;
std::vector<std::size_t> g_allocSizes;
int g_complexCtorCalls = 0, g_complexDtorCalls = 0;
int g_taskDeleteCalls = 0, g_addEventCalls = 0;
int32 g_addEventType = -1;
void* g_addEventEntity = nullptr;
void* g_addEventEvents = nullptr;
int g_matrixScaleCalls = 0, g_matrixDtorCalls = 0;
float g_matrixScale = 0.0f;
bool g_matrixFieldsZero = false;
int g_managerCalls = 0, g_hasEmptyCalls = 0;
const void* g_hasEmptyManager = nullptr;
const void* g_hasEmptyEntity = reinterpret_cast<const void*>(1);
bool g_emptySlot[64] = {};
int g_fenceCalls = 0, g_saveCalls = 0, g_errorCalls = 0;
int32 g_savedValue = 0, g_savedSize = 0;
int32 g_errorExpected = 0, g_errorActual = 0;

CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }

void SetEffect(int i, float x, float y, float z, bool activated,
               bool emptySlot) {
    Put<float>(msEffects + i * 0x40, 0x0, x);
    Put<float>(msEffects + i * 0x40, 0x4, y);
    Put<float>(msEffects + i * 0x40, 0x8, z);
    msActivated[i] = activated;
    g_emptySlot[i] = emptySlot;
}
void* EffectPtr(int i) {
    return msEffects + i * 0x40;
}

void Reset() {
    g_allocSizes.clear();
    g_complexCtorCalls = g_complexDtorCalls = 0;
    g_taskDeleteCalls = g_addEventCalls = 0;
    g_addEventType = -1;
    g_addEventEntity = g_addEventEvents = nullptr;
    g_matrixScaleCalls = g_matrixDtorCalls = 0;
    g_matrixScale = 0.0f;
    g_matrixFieldsZero = false;
    g_managerCalls = g_hasEmptyCalls = 0;
    g_hasEmptyManager = nullptr;
    g_hasEmptyEntity = reinterpret_cast<const void*>(1);
    g_fenceCalls = g_saveCalls = g_errorCalls = 0;
    g_savedValue = g_savedSize = 0;
    g_errorExpected = g_errorActual = 0;
    useDataFence = 0;
    std::memset(g_emptySlot, 0, sizeof(g_emptySlot));
    std::memset(g_ped.b, 0, sizeof(g_ped.b));
    std::memset(g_matrix.b, 0, sizeof(g_matrix.b));
    std::memset(msEffects, 0, 64 * 0x40);
    std::memset(msActivated, 0, 64);
    std::memset(msUserLists, 0, sizeof(CEffectUserList) * 64);
    // Ped at origin via the fallback position (+0x08),
    // model 99, ped type 5.
    Put<int16>(g_ped.b, 0x32, 99);
    Put<int32>(g_ped.b, 0x720, 5);
}
} // namespace

// --- globals ---------------------------------------------------
char taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");
char gInterestingEvents[0x200] asm("g_InterestingEvents");
uint8 useDataFence asm("UseDataFence") = 0;
char msEffects[64 * 0x40]
    asm("_ZN18CScripted2dEffects10ms_effectsE");
bool msActivated[64] asm("_ZN18CScripted2dEffects12ms_activatedE");
CEffectUserList msUserLists[64]
    asm("_ZN18CScripted2dEffects12ms_userListsE");

// --- weak stubs (already reversed) ------------------------------
__attribute__((weak)) void StubMatrixSetScale(void* matrix,
                                              float scale)
    asm("_ZN7CMatrix8SetScaleEf");
__attribute__((weak)) void StubMatrixSetScale(void* matrix,
                                              float scale) {
    ++g_matrixScaleCalls;
    g_matrixScale = scale;
    g_matrixFieldsZero = Get<void*>(matrix, 0x40) == nullptr &&
                         Get<int32>(matrix, 0x48) == 0;
}
__attribute__((weak)) void StubMatrixDtor(void*)
    asm("_ZN7CMatrixD1Ev");
__attribute__((weak)) void StubMatrixDtor(void*) {
    ++g_matrixDtorCalls;
}
__attribute__((weak)) void* StubManager()
    asm("_Z22GetPedAttractorManagerv");
__attribute__((weak)) void* StubManager() {
    ++g_managerCalls;
    return g_manager.b;
}
__attribute__((weak)) bool StubHasEmptySlot(const void* manager,
                                            const void* effect,
                                            const void* entity)
    asm("_ZNK20CPedAttractorManager12HasEmptySlotEPK9C2dEffectPK7CEntity");
__attribute__((weak)) bool StubHasEmptySlot(const void* manager,
                                            const void* effect,
                                            const void* entity) {
    ++g_hasEmptyCalls;
    g_hasEmptyManager = manager;
    g_hasEmptyEntity = entity;
    const int i = static_cast<int>(
        (static_cast<const char*>(effect) - msEffects) / 0x40);
    return i >= 0 && i < 64 && g_emptySlot[i];
}
__attribute__((weak)) void StubSave(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
__attribute__((weak)) void StubSave(void* data, int32 size) {
    ++g_saveCalls;
    g_savedSize = size;
    g_savedValue = *static_cast<int32*>(data);
}

// --- strong stubs (not reversed yet) ----------------------------
void* StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* StubTaskNew(std::size_t size) {
    g_allocSizes.push_back(size);
    void* p = std::malloc(size);
    std::memset(p, 0xCC, size);
    return p;
}
void StubTaskDelete(void* p) asm("_ZN5CTaskdlEPv");
void StubTaskDelete(void* p) {
    ++g_taskDeleteCalls;
    std::free(p);
}
void StubComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void StubComplexCtor(void* self) {
    ++g_complexCtorCalls;
    Put<void*>(self, 0x8, nullptr);
    Put<void*>(self, 0x10, nullptr);
}
void StubComplexDtor(void*) asm("_ZN12CTaskComplexD2Ev");
void StubComplexDtor(void*) { ++g_complexDtorCalls; }
void StubAddEvent(void* events, int32 type, void* entity)
    asm("_ZN18CInterestingEvents3AddENS_5ETypeEP7CEntity");
void StubAddEvent(void* events, int32 type, void* entity) {
    ++g_addEventCalls;
    g_addEventEvents = events;
    g_addEventType = type;
    g_addEventEntity = entity;
}
void StubFence() asm("_Z12AddDataFencev");
void StubFence() { ++g_fenceCalls; }
void StubSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");
void StubSerializeError(int32 expected, int32 actual) {
    ++g_errorCalls;
    g_errorExpected = expected;
    g_errorActual = actual;
}
// Inherited vtable slots (bodies not reversed yet).
void* StubGetSubTask(const void*)
    asm("_ZNK12CTaskComplex10GetSubTaskEv");
void* StubGetSubTask(const void* self) {
    return Get<void*>(self, 0x10);
}
bool StubIsSimple(const void*) asm("_ZNK12CTaskComplex12IsSimpleTaskEv");
bool StubIsSimple(const void*) { return false; }
void StubSetSubTask(void*, void*)
    asm("_ZN12CTaskComplex10SetSubTaskEP5CTask");
void StubSetSubTask(void*, void*) {}
bool StubMakeAbortable(void*, void*, int32, const void*)
    asm("_ZN12CTaskComplex13MakeAbortableEP4CPediPK6CEvent");
bool StubMakeAbortable(void*, void*, int32, const void*) {
    return false;
}
void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}

namespace {
struct WrongType : Self {
    WrongType() : Self(false) {}
    int32 GetTaskType() const override { return 999; }
};
} // namespace

int main() {
    // Ctor ignores the bool; clone resets the move state.
    Reset();
    {
        Self task(true);
        CHECK(task.m_iMoveState == 4);
        CHECK(task.GetTaskType() == 258);
        Self task2(false);
        CHECK(task2.m_iMoveState == 4);
        task.m_iMoveState = 7;
        CTask* clone = task.Clone();
        CHECK(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x20);
        CHECK(static_cast<Self*>(clone)->m_iMoveState == 4);
        delete clone;
        CHECK(g_taskDeleteCalls == 1);
        CHECK(task.CreateNextSubTask(Ped()) == nullptr);
        task.m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
        CHECK(task.ControlSubTask(Ped()) ==
              reinterpret_cast<CTask*>(g_sub.b));
    }

    // Closest free effect: a closer full effect does not
    // block a farther free one; farther than best is not
    // even probed (no matrix/HasEmptySlot call).
    Reset();
    {
        Self task(false);
        SetEffect(0, 3, 4, 0, true, false);  // distSq 25, full
        SetEffect(1, 10, 0, 0, true, true);  // 100, free
        SetEffect(2, 6, 0, 0, true, true);   // 36, free
        SetEffect(3, 7, 0, 0, true, true);   // 49 >= 36, skipped
        SetEffect(4, 1, 0, 0, false, true);  // not activated
        CHECK(task.ComputeClosestFreeScriptedEffect(*Ped()) ==
              EffectPtr(2));
        CHECK(g_hasEmptyCalls == 3);
        CHECK(g_managerCalls == 3);
        CHECK(g_hasEmptyManager == g_manager.b);
        CHECK(g_hasEmptyEntity == nullptr);
        CHECK(g_matrixScaleCalls == 3 && g_matrixDtorCalls == 3);
        CHECK(g_matrixScale == 1.0f && g_matrixFieldsZero);
    }

    // User-list filter: model match, -2/ped-type match, and
    // rejection; m_bUseList false bypasses the filter.
    Reset();
    {
        Self task(false);
        SetEffect(0, 1, 0, 0, true, true); // closest, rejected
        msUserLists[0].m_bUseList = true;
        msUserLists[0].m_userTypes[0] = 10;
        msUserLists[0].m_userTypesByPedType[0] = 5;
        SetEffect(1, 2, 0, 0, true, true); // -2 + ped type match
        msUserLists[1].m_bUseList = true;
        msUserLists[1].m_userTypes[2] = -2;
        msUserLists[1].m_userTypesByPedType[2] = 5;
        CHECK(task.ComputeClosestFreeScriptedEffect(*Ped()) ==
              EffectPtr(1));
        CHECK(g_hasEmptyCalls == 1); // rejected one not probed

        Reset();
        SetEffect(0, 1, 0, 0, true, true); // model match
        msUserLists[0].m_bUseList = true;
        msUserLists[0].m_userTypes[3] = 99;
        CHECK(task.ComputeClosestFreeScriptedEffect(*Ped()) ==
              EffectPtr(0));

        Reset();
        SetEffect(0, 1, 0, 0, true, true); // filter bypassed
        msUserLists[0].m_bUseList = false;
        msUserLists[0].m_userTypes[0] = 10;
        CHECK(task.ComputeClosestFreeScriptedEffect(*Ped()) ==
              EffectPtr(0));
    }

    // Ped position comes from the matrix when present.
    Reset();
    {
        Self task(false);
        Put<void*>(g_ped.b, 0x18, g_matrix.b);
        Put<float>(g_matrix.b, 0x30, 100.0f);
        SetEffect(0, 0, 0, 0, true, true);
        SetEffect(1, 103, 4, 0, true, true); // distSq 25 from ped
        CHECK(task.ComputeClosestFreeScriptedEffect(*Ped()) ==
              EffectPtr(1));
    }

    // NaN distance passes the >= check (quirk).
    Reset();
    {
        Self task(false);
        const float nan = std::numeric_limits<float>::quiet_NaN();
        SetEffect(0, nan, 0, 0, true, true);
        CHECK(task.ComputeClosestFreeScriptedEffect(*Ped()) ==
              EffectPtr(0));
        CHECK(g_hasEmptyCalls == 1);
    }

    // CreateFirstSubTask: no effect -> nullptr, no event.
    Reset();
    {
        Self task(false);
        CHECK(task.CreateFirstSubTask(Ped()) == nullptr);
        CHECK(g_addEventCalls == 0);
        CHECK(g_allocSizes.empty());
    }

    // CreateFirstSubTask subtask layout per move state;
    // anything other than 6/7 stores 4.
    for (int32 moveState : {4, 6, 7, 99}) {
        Reset();
        Self task(false);
        task.m_iMoveState = moveState;
        SetEffect(5, 3, 4, 0, true, true);
        CTask* sub = task.CreateFirstSubTask(Ped());
        CHECK(sub != nullptr);
        CHECK(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x40);
        CHECK(g_addEventCalls == 1 && g_addEventType == 3);
        CHECK(g_addEventEntity == Ped());
        CHECK(g_addEventEvents == gInterestingEvents);
        CHECK(Get<void*>(sub, 0) ==
              reinterpret_cast<void*>(static_cast<std::size_t>(0x10)));
        CHECK(Get<void*>(sub, 0x18) == EffectPtr(5));
        CHECK(Get<void*>(sub, 0x20) == nullptr);
        CHECK(Get<void*>(sub, 0x28) == nullptr);
        CHECK(Get<void*>(sub, 0x30) == nullptr);
        const int32 stored =
            (moveState == 6 || moveState == 7) ? moveState : 4;
        CHECK(Get<int32>(sub, 0x38) == stored);
        CHECK(Get<bool>(sub, 0x3C) == false);
        std::free(sub);
    }

    // Serialize: saves the task type, fence honoured, error
    // only when the virtual type differs from 258.
    Reset();
    {
        Self task(false);
        task.Serialize();
        CHECK(g_saveCalls == 1 && g_savedSize == 4);
        CHECK(g_savedValue == 258);
        CHECK(g_fenceCalls == 0 && g_errorCalls == 0);
        useDataFence = 1;
        task.Serialize();
        CHECK(g_fenceCalls == 1 && g_saveCalls == 2);
        WrongType wrong;
        wrong.Serialize();
        CHECK(g_savedValue == 999);
        CHECK(g_errorCalls == 1 && g_errorExpected == 258 &&
              g_errorActual == 999);
    }

    if (g_failures == 0)
        std::printf("all tests passed\n");
    return g_failures == 0 ? 0 : 1;
}
