// Host tests for CTaskComplexUseEffectRunning
// (source/game/Task/TaskComplexUseEffectRunning.cpp).
// Recording fakes for every external; all stubbed symbols
// are already reversed, so every stub is weak (attribute
// in front of the out-of-line definition). No
// libc/libm/std::/global new/delete or vtable/typeinfo
// stubs for this class; the base-class typeinfo storage
// is provided like the other task tests.
// Reversed != verified: these tests pin the behaviour
// read from the disassembly, not device behaviour.
#undef NDEBUG
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "game/Task/TaskComplexUseEffectRunning.h"

using Self = CTaskComplexUseEffectRunning;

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
    alignas(8) char b[0x40];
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

Raw g_effect, g_entity, g_ped, g_attractor, g_sub, g_result;
C2dEffect* Effect() {
    return reinterpret_cast<C2dEffect*>(g_effect.b);
}
CEntity* Entity() {
    return reinterpret_cast<CEntity*>(g_entity.b);
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CPedAttractor* Attractor() {
    return reinterpret_cast<CPedAttractor*>(g_attractor.b);
}
CTask* Result() { return reinterpret_cast<CTask*>(g_result.b); }

std::vector<std::size_t> g_allocSizes;
int g_taskDeleteCalls = 0;
int g_baseCtorCalls = 0, g_baseDtorCalls = 0;
void* g_baseCtorEffect = nullptr;
void* g_baseCtorEntity = nullptr;
// Snapshot of the fields the base dtor would act on.
void* g_baseDtorPed = nullptr;
void* g_baseDtorAttractor = nullptr;
void* g_baseDtorEntity = nullptr;
int g_registerCalls = 0;
void* g_registerEntity = nullptr;
void** g_registerRef = nullptr;
int g_controlCalls = 0;

void Reset() {
    for (Raw* raw :
         {&g_effect, &g_entity, &g_ped, &g_attractor, &g_sub,
          &g_result})
        std::memset(raw->b, 0, sizeof(raw->b));
    g_allocSizes.clear();
    g_taskDeleteCalls = 0;
    g_baseCtorCalls = g_baseDtorCalls = 0;
    g_baseCtorEffect = g_baseCtorEntity = nullptr;
    g_baseDtorPed = g_baseDtorAttractor = nullptr;
    g_baseDtorEntity = nullptr;
    g_registerCalls = 0;
    g_registerEntity = nullptr;
    g_registerRef = nullptr;
    g_controlCalls = 0;
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char baseTypeInfo[32] asm("_ZTI21CTaskComplexUseEffect");
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void* StubTaskNew(std::size_t size)
    asm("_ZN5CTasknwEm");
__attribute__((weak)) void* StubTaskNew(std::size_t size) {
    g_allocSizes.push_back(size);
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size); // poison: untouched bytes visible
    return p;
}
__attribute__((weak)) void StubTaskDelete(void* p)
    asm("_ZN5CTaskdlEPv");
__attribute__((weak)) void StubTaskDelete(void* p) {
    ++g_taskDeleteCalls;
    std::free(p);
}
__attribute__((weak)) void StubRegister(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
__attribute__((weak)) void StubRegister(void* entity, void** ref) {
    ++g_registerCalls;
    g_registerEntity = entity;
    g_registerRef = ref;
}
// Base ctor as reversed: parent/subtask/attractor/ped null,
// move state 4 (this class overwrites it with 6), abort
// false, entity reference registered when non-null.
__attribute__((weak)) void StubBaseCtor(void* self, void* effect,
                                        void* entity)
    asm("_ZN21CTaskComplexUseEffectC2EP9C2dEffectP7CEntity");
__attribute__((weak)) void StubBaseCtor(void* self, void* effect,
                                        void* entity) {
    ++g_baseCtorCalls;
    g_baseCtorEffect = effect;
    g_baseCtorEntity = entity;
    Put<void*>(self, 0x8, nullptr);  // m_pParent
    Put<void*>(self, 0x10, nullptr); // m_pSubTask
    Put<void*>(self, 0x18, effect);
    Put<void*>(self, 0x20, entity);
    Put<void*>(self, 0x28, nullptr); // m_pAttractor
    Put<void*>(self, 0x30, nullptr); // m_pPed
    Put<int32>(self, 0x38, 4);       // m_iMoveState
    Put<bool>(self, 0x3C, false);    // m_bAbort
    if (entity)
        StubRegister(entity,
                     static_cast<void**>(self) + 0x20 / 8);
}
// Base dtor as reversed (its own tests pin the deregister /
// cleanup calls); here only the fields it acts on are
// snapshotted.
__attribute__((weak)) void StubBaseDtor(void* self)
    asm("_ZN21CTaskComplexUseEffectD2Ev");
__attribute__((weak)) void StubBaseDtor(void* self) {
    ++g_baseDtorCalls;
    g_baseDtorAttractor = Get<void*>(self, 0x28);
    g_baseDtorPed = Get<void*>(self, 0x30);
    g_baseDtorEntity = Get<void*>(self, 0x20);
}
// Inherited vtable slots (bodies reversed elsewhere).
__attribute__((weak)) void* StubGetSubTask(const void* self)
    asm("_ZNK12CTaskComplex10GetSubTaskEv");
__attribute__((weak)) void* StubGetSubTask(const void* self) {
    return Get<void*>(self, 0x10);
}
__attribute__((weak)) bool StubIsSimple(const void*)
    asm("_ZNK12CTaskComplex12IsSimpleTaskEv");
__attribute__((weak)) bool StubIsSimple(const void*) {
    return false;
}
__attribute__((weak)) void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
__attribute__((weak)) void StubStopTimer(void*, const void*) {}
__attribute__((weak)) bool StubMakeAbortable(void*, void*, int32,
                                              const void*)
    asm("_ZN21CTaskComplexUseEffect13MakeAbortableEP4CPediPK6"
        "CEvent");
__attribute__((weak)) bool StubMakeAbortable(void*, void*, int32,
                                              const void*) {
    return true;
}
__attribute__((weak)) void StubSerialize(void*)
    asm("_ZN5CTask9SerializeEv");
__attribute__((weak)) void StubSerialize(void*) {}
__attribute__((weak)) void StubSetSubTask(void* self, void* sub)
    asm("_ZN12CTaskComplex10SetSubTaskEP5CTask");
__attribute__((weak)) void StubSetSubTask(void* self, void* sub) {
    Put<void*>(self, 0x10, sub);
}
__attribute__((weak)) void* StubCreateNext(void*, void*)
    asm("_ZN21CTaskComplexUseEffect17CreateNextSubTaskEP4CPed");
__attribute__((weak)) void* StubCreateNext(void*, void*) {
    return nullptr;
}
__attribute__((weak)) void* StubCreateFirst(void*, void*)
    asm("_ZN21CTaskComplexUseEffect18CreateFirstSubTaskEP4CPed");
__attribute__((weak)) void* StubCreateFirst(void*, void*) {
    return Result();
}
__attribute__((weak)) void* StubControl(void*, void*)
    asm("_ZN21CTaskComplexUseEffect14ControlSubTaskEP4CPed");
__attribute__((weak)) void* StubControl(void*, void*) {
    ++g_controlCalls;
    return Result();
}
} // extern "C"

int main() {
    // Ctor: base(effect, entity), then m_iMoveState 4 -> 6.
    Reset();
    {
        Self task(Effect(), Entity());
        CHECK(g_baseCtorCalls == 1);
        CHECK(g_baseCtorEffect == g_effect.b);
        CHECK(g_baseCtorEntity == g_entity.b);
        CHECK(task.m_pParent == nullptr);
        CHECK(task.m_pSubTask == nullptr);
        CHECK(task.m_pEffect == Effect());
        CHECK(task.m_pEntity == Entity());
        CHECK(task.m_pAttractor == nullptr);
        CHECK(task.m_pPed == nullptr);
        CHECK(task.m_iMoveState == 6);
        CHECK(!task.m_bAbort);
        CHECK(g_registerCalls == 1);
        CHECK(g_registerEntity == g_entity.b);
        CHECK(g_registerRef ==
              reinterpret_cast<void**>(&task.m_pEntity));
        CHECK(task.GetTaskType() == 259);
        // Virtual dispatch reaches this class / the base.
        CTask* asTask = &task;
        CHECK(asTask->GetTaskType() == 259);
        CHECK(!asTask->IsSimpleTask());
        CHECK(asTask->GetSubTask() == nullptr);
        CHECK(task.ControlSubTask(Ped()) == Result());
        CHECK(g_controlCalls == 1);
    } // stack dtor: base D2 only, no operator delete
    CHECK(g_baseDtorCalls == 1);
    CHECK(g_baseDtorPed == nullptr);
    CHECK(g_baseDtorAttractor == nullptr);
    CHECK(g_baseDtorEntity == g_entity.b);
    CHECK(g_taskDeleteCalls == 0);

    // Null effect/entity: no registration, still running.
    Reset();
    {
        Self task(nullptr, nullptr);
        CHECK(g_registerCalls == 0);
        CHECK(task.m_pEffect == nullptr);
        CHECK(task.m_pEntity == nullptr);
        CHECK(task.m_iMoveState == 6);
        CHECK(task.GetTaskType() == 259);
    }
    CHECK(g_baseDtorCalls == 1);
    CHECK(g_baseDtorEntity == nullptr);

    // Clone: only effect/entity carry over; the clone
    // always runs (6) even from a mutated source (quirk).
    Reset();
    {
        Self task(Effect(), Entity());
        task.m_iMoveState = 99;
        task.m_bAbort = true;
        task.m_pAttractor = Attractor();
        task.m_pPed = Ped();
        task.m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
        task.m_pParent = reinterpret_cast<CTask*>(g_sub.b);
        CTask* clone = task.Clone();
        CHECK(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x40);
        CHECK(g_baseCtorCalls == 2);
        Self* copy = static_cast<Self*>(clone);
        CHECK(copy->m_pEffect == Effect());
        CHECK(copy->m_pEntity == Entity());
        CHECK(copy->m_pAttractor == nullptr); // dropped
        CHECK(copy->m_pPed == nullptr);
        CHECK(copy->m_pSubTask == nullptr);
        CHECK(copy->m_pParent == nullptr);
        CHECK(copy->m_iMoveState == 6); // reset, not 99
        CHECK(!copy->m_bAbort);
        CHECK(clone->GetTaskType() == 259);
        CHECK(g_registerCalls == 2);
        CHECK(g_registerRef ==
              reinterpret_cast<void**>(&copy->m_pEntity));
        // Deleting the clone: base D2 + operator delete (D0).
        const int dtorsBefore = g_baseDtorCalls;
        delete clone;
        CHECK(g_baseDtorCalls == dtorsBefore + 1);
        CHECK(g_baseDtorPed == nullptr);
        CHECK(g_baseDtorAttractor == nullptr);
        CHECK(g_baseDtorEntity == g_entity.b);
        CHECK(g_taskDeleteCalls == 1);
        // Source untouched by cloning.
        CHECK(task.m_iMoveState == 99);
        CHECK(task.m_pAttractor == Attractor());
        task.m_pSubTask = nullptr; // fake base dtor frees nothing
    }
    // Source dtor sees the ped/attractor it was left with.
    CHECK(g_baseDtorPed == g_ped.b);
    CHECK(g_baseDtorAttractor == g_attractor.b);
    CHECK(g_taskDeleteCalls == 1);

    if (g_failures == 0)
        std::printf("all checks passed\n");
    return g_failures ? 1 : 0;
}
