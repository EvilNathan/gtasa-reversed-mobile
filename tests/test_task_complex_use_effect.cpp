// Host tests for CTaskComplexUseEffect
// (source/game/Task/TaskComplexUseEffect.cpp). Recording
// fakes for every external; stubs for already-reversed
// symbols are weak (attribute in front of the out-of-line
// definition), the not-yet-reversed base (weak inert
// stubs in tests/collision_stubs.cpp) and the unmapped
// manager/index/wanted helpers are strong and live only
// here. No libc/libm/std:: stubs and no stub for this
// class's own vtable/typeinfo (the inline CTaskSimpleNone
// vtable is a weak extern in the .cpp); the base class
// typeinfo storage is provided like the other task tests.
// Reversed != verified: these tests pin the behaviour
// read from the disassembly, not device behaviour.
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <vector>

#include "game/Task/TaskComplexUseEffect.h"

using Self = CTaskComplexUseEffect;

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
    alignas(8) char b[0x800];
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

Raw g_ped, g_oldPed, g_pedMatrix, g_entity, g_effect;
Raw g_attractor, g_otherAttractor, g_manager, g_wanted;
Raw g_event, g_eventEntity, g_eventMatrix, g_sub, g_result;
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CEntity* Entity() {
    return reinterpret_cast<CEntity*>(g_entity.b);
}
C2dEffect* Effect() {
    return reinterpret_cast<C2dEffect*>(g_effect.b);
}
CPedAttractor* Attractor() {
    return reinterpret_cast<CPedAttractor*>(g_attractor.b);
}
CTask* Result() { return reinterpret_cast<CTask*>(g_result.b); }

std::vector<std::size_t> g_allocSizes;
int g_complexCtorCalls = 0, g_complexDtorCalls = 0;
int g_simpleCtorCalls = 0, g_taskDeleteCalls = 0;
int g_registerCalls = 0, g_cleanupCalls = 0;
void* g_registerEntity = nullptr;
void** g_registerRef = nullptr;
void* g_cleanupEntity = nullptr;
void** g_cleanupRef = nullptr;
int g_managerCalls = 0, g_deregisterCalls = 0;
void* g_deregisterManager = nullptr;
void* g_deregisterPed = nullptr;
void* g_deregisterAttractor = nullptr;
int g_relevantCalls = 0;
const void* g_relevantArgs[4] = {};
const void* g_relevantResult = nullptr;
int g_registerPedCalls = 0;
void* g_registerPedArgs[4] = {};
int32 g_registerPedMoveState = -1;
void* g_registerPedResult = nullptr;
int g_getTaskCalls = 0;
const void* g_getTaskAttractor = nullptr;
void* g_getTaskPed = nullptr;
int g_indexCalls = 0;
const void* g_indexEffect = nullptr;
int32 g_indexResult = 0;
int g_wantedCalls = 0;
int32 g_wantedArg = 0;
int g_canCopCalls = 0;
const void* g_canCopWanted = nullptr;
void* g_canCopPed = nullptr;
int32 g_canCopResult = 1;

int g_subAbortCalls = 0;
void* g_subAbortPed = nullptr;
int32 g_subAbortPriority = -1;
const void* g_subAbortEvent = nullptr;
int32 g_subAbortResult = 1;
int g_subTypeCalls = 0;
int32 g_subType = 915;
int g_eventTypeCalls = 0;
int32 g_eventType = 2;

int32 FakeSubAbort(void*, void* ped, int32 priority,
                   const void* event) {
    ++g_subAbortCalls;
    g_subAbortPed = ped;
    g_subAbortPriority = priority;
    g_subAbortEvent = event;
    return g_subAbortResult;
}
int32 FakeSubType(const void*) {
    ++g_subTypeCalls;
    return g_subType;
}
int32 FakeEventType(const void*) {
    ++g_eventTypeCalls;
    return g_eventType;
}
void* g_subVtable[13] = {};
void* g_eventVtable[3] = {};

void Reset() {
    for (Raw* raw : {&g_ped, &g_oldPed, &g_pedMatrix, &g_entity,
                     &g_effect, &g_attractor, &g_otherAttractor,
                     &g_manager, &g_wanted, &g_event,
                     &g_eventEntity, &g_eventMatrix, &g_sub,
                     &g_result})
        std::memset(raw->b, 0, sizeof(raw->b));
    std::memset(g_subVtable, 0, sizeof(g_subVtable));
    g_subVtable[5] = reinterpret_cast<void*>(&FakeSubType);
    g_subVtable[7] = reinterpret_cast<void*>(&FakeSubAbort);
    Put<void*>(g_sub.b, 0, g_subVtable);
    std::memset(g_eventVtable, 0, sizeof(g_eventVtable));
    g_eventVtable[2] = reinterpret_cast<void*>(&FakeEventType);
    Put<void*>(g_event.b, 0, g_eventVtable);
    Put<void*>(g_event.b, 0x18, g_eventEntity.b);
    Put<int32>(g_ped.b, 0x720, 5); // not a cop
    Put<int32>(g_eventEntity.b, 0x550, 1);
    g_allocSizes.clear();
    g_complexCtorCalls = g_complexDtorCalls = 0;
    g_simpleCtorCalls = g_taskDeleteCalls = 0;
    g_registerCalls = g_cleanupCalls = 0;
    g_registerEntity = g_cleanupEntity = nullptr;
    g_registerRef = g_cleanupRef = nullptr;
    g_managerCalls = g_deregisterCalls = 0;
    g_deregisterManager = g_deregisterPed = nullptr;
    g_deregisterAttractor = nullptr;
    g_relevantCalls = 0;
    g_relevantResult = g_attractor.b;
    g_registerPedCalls = 0;
    g_registerPedMoveState = -1;
    g_registerPedResult = g_attractor.b;
    g_getTaskCalls = 0;
    g_getTaskAttractor = nullptr;
    g_getTaskPed = nullptr;
    g_indexCalls = 0;
    g_indexEffect = nullptr;
    g_indexResult = 0;
    g_wantedCalls = 0;
    g_wantedArg = 0;
    g_canCopCalls = 0;
    g_canCopWanted = nullptr;
    g_canCopPed = nullptr;
    g_canCopResult = 1;
    g_subAbortCalls = 0;
    g_subAbortPed = nullptr;
    g_subAbortPriority = -1;
    g_subAbortEvent = nullptr;
    g_subAbortResult = 1;
    g_subTypeCalls = 0;
    g_subType = 915;
    g_eventTypeCalls = 0;
    g_eventType = 2;
}

struct OverrideFirst : Self {
    int calls = 0;
    OverrideFirst() : Self(Effect(), Entity()) {}
    CTask* CreateFirstSubTask(CPed*) override {
        ++calls;
        return Result();
    }
};
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");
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
__attribute__((weak)) void StubCleanup(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
__attribute__((weak)) void StubCleanup(void* entity, void** ref) {
    ++g_cleanupCalls;
    g_cleanupEntity = entity;
    g_cleanupRef = ref;
}
__attribute__((weak)) bool StubDeRegister(void* manager, void* ped,
                                          void* attractor)
    asm("_ZN20CPedAttractorManager13DeRegisterPedEP4CPedP13"
        "CPedAttractor");
__attribute__((weak)) bool StubDeRegister(void* manager, void* ped,
                                          void* attractor) {
    ++g_deregisterCalls;
    g_deregisterManager = manager;
    g_deregisterPed = ped;
    g_deregisterAttractor = attractor;
    return true;
}
__attribute__((weak)) const void* StubRelevant(
    const void* manager, const void* ped, const void* effect,
    const void* entity)
    asm("_ZNK20CPedAttractorManager20GetRelevantAttractorEPK4"
        "CPedPK9C2dEffectPK7CEntity");
__attribute__((weak)) const void* StubRelevant(
    const void* manager, const void* ped, const void* effect,
    const void* entity) {
    ++g_relevantCalls;
    g_relevantArgs[0] = manager;
    g_relevantArgs[1] = ped;
    g_relevantArgs[2] = effect;
    g_relevantArgs[3] = entity;
    return g_relevantResult;
}
__attribute__((weak)) void* StubRegisterPed(void* manager,
                                            void* ped,
                                            void* effect,
                                            void* entity,
                                            int32 moveState)
    asm("_ZN20CPedAttractorManager24RegisterPedWithAttractorEP4"
        "CPedP9C2dEffectP7CEntityi");
__attribute__((weak)) void* StubRegisterPed(void* manager,
                                            void* ped,
                                            void* effect,
                                            void* entity,
                                            int32 moveState) {
    ++g_registerPedCalls;
    g_registerPedArgs[0] = manager;
    g_registerPedArgs[1] = ped;
    g_registerPedArgs[2] = effect;
    g_registerPedArgs[3] = entity;
    g_registerPedMoveState = moveState;
    return g_registerPedResult;
}
__attribute__((weak)) void* StubGetTask(const void* attractor,
                                        void* ped)
    asm("_ZNK13CPedAttractor13GetTaskForPedEP4CPed");
__attribute__((weak)) void* StubGetTask(const void* attractor,
                                        void* ped) {
    ++g_getTaskCalls;
    g_getTaskAttractor = attractor;
    g_getTaskPed = ped;
    return g_result.b;
}
__attribute__((weak)) int32 StubCanCop(const void* wanted,
                                       void* ped)
    asm("_ZNK7CWanted17CanCopJoinPursuitEP7CCopPed");
__attribute__((weak)) int32 StubCanCop(const void* wanted,
                                       void* ped) {
    ++g_canCopCalls;
    g_canCopWanted = wanted;
    g_canCopPed = ped;
    return g_canCopResult;
}
// Inherited vtable slots (already reversed).
__attribute__((weak)) void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
__attribute__((weak)) void StubStopTimer(void*, const void*) {}
__attribute__((weak)) void StubSerialize(void*)
    asm("_ZN5CTask9SerializeEv");
__attribute__((weak)) void StubSerialize(void*) {}
} // extern "C"

// --- strong stubs (base / not yet reversed) ---------------------
extern "C" {
void* StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* StubTaskNew(std::size_t size) {
    g_allocSizes.push_back(size);
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size); // poison: untouched bytes visible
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
void StubSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void StubSimpleCtor(void* self) {
    ++g_simpleCtorCalls;
    Put<void*>(self, 0x8, nullptr);
}
void* StubGetSubTask(const void*)
    asm("_ZNK12CTaskComplex10GetSubTaskEv");
void* StubGetSubTask(const void* self) {
    return Get<void*>(self, 0x10);
}
bool StubIsSimple(const void*)
    asm("_ZNK12CTaskComplex12IsSimpleTaskEv");
bool StubIsSimple(const void*) { return false; }
void StubSetSubTask(void*, void*)
    asm("_ZN12CTaskComplex10SetSubTaskEP5CTask");
void StubSetSubTask(void*, void*) {}
void* StubManager() asm("_Z22GetPedAttractorManagerv");
void* StubManager() {
    ++g_managerCalls;
    return g_manager.b;
}
int32 StubGetIndex(const void* effect)
    asm("_ZN18CScripted2dEffects8GetIndexEPK9C2dEffect");
int32 StubGetIndex(const void* effect) {
    ++g_indexCalls;
    g_indexEffect = effect;
    return g_indexResult;
}
void* StubFindWanted(int32 player) asm("_Z16FindPlayerWantedi");
void* StubFindWanted(int32 player) {
    ++g_wantedCalls;
    g_wantedArg = player;
    return g_wanted.b;
}
} // extern "C"

int main() {
    // Ctor / GetTaskType / Clone / dtor.
    Reset();
    {
        Self task(Effect(), Entity());
        CHECK(g_complexCtorCalls == 1);
        CHECK(task.m_pEffect == Effect());
        CHECK(task.m_pEntity == Entity());
        CHECK(task.m_pAttractor == nullptr);
        CHECK(task.m_pPed == nullptr);
        CHECK(task.m_iMoveState == 4);
        CHECK(!task.m_bAbort);
        CHECK(g_registerCalls == 1);
        CHECK(g_registerEntity == g_entity.b);
        CHECK(g_registerRef ==
              reinterpret_cast<void**>(&task.m_pEntity));
        CHECK(task.GetTaskType() == 233);

        task.m_iMoveState = 7;
        task.m_bAbort = true;
        task.m_pAttractor = Attractor();
        task.m_pPed = Ped();
        CTask* clone = task.Clone();
        CHECK(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x40);
        Self* copy = static_cast<Self*>(clone);
        CHECK(copy->m_pEffect == Effect());
        CHECK(copy->m_pEntity == Entity());
        CHECK(copy->m_pAttractor == nullptr); // dropped
        CHECK(copy->m_pPed == nullptr);
        CHECK(copy->m_iMoveState == 4); // reset
        CHECK(!copy->m_bAbort);
        CHECK(g_registerCalls == 2);
        delete clone; // no ped: no deregister, entity cleanup
        CHECK(g_taskDeleteCalls == 1);
        CHECK(g_deregisterCalls == 0);
        CHECK(g_cleanupCalls == 1);
        CHECK(g_cleanupEntity == g_entity.b);
    } // task dtor: ped + attractor -> deregister, then cleanup
    CHECK(g_deregisterCalls == 1);
    CHECK(g_deregisterManager == g_manager.b);
    CHECK(g_deregisterPed == g_ped.b);
    CHECK(g_deregisterAttractor == g_attractor.b);
    CHECK(g_cleanupCalls == 2);
    CHECK(g_complexDtorCalls == 2);

    // Null entity: no register/cleanup. Dtor deregisters
    // only when both ped and attractor are set.
    Reset();
    {
        Self task(nullptr, nullptr);
        CHECK(g_registerCalls == 0);
        task.m_pPed = Ped(); // attractor null
    }
    CHECK(g_managerCalls == 0 && g_deregisterCalls == 0);
    CHECK(g_cleanupCalls == 0);
    Reset();
    {
        Self task(Effect(), nullptr);
        task.m_pAttractor = Attractor(); // ped null
    }
    CHECK(g_managerCalls == 0 && g_deregisterCalls == 0);

    // MakeAbortable: subtask refusal (bit 0 only) keeps
    // everything; success deregisters unconditionally and
    // clears attractor/ped without cleanup.
    Reset();
    {
        Self task(Effect(), Entity());
        task.m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
        task.m_pAttractor = Attractor();
        task.m_pPed = Ped();
        g_subAbortResult = 0;
        CHECK(!task.MakeAbortable(
            Ped(), 9, reinterpret_cast<const CEvent*>(g_event.b)));
        CHECK(g_subAbortPed == g_ped.b);
        CHECK(g_subAbortPriority == 9);
        CHECK(g_subAbortEvent == g_event.b);
        CHECK(g_deregisterCalls == 0);
        CHECK(task.m_pAttractor == Attractor());
        g_subAbortResult = 2; // bit 0 clear: refusal
        CHECK(!task.MakeAbortable(Ped(), 9, nullptr));
        CHECK(g_deregisterCalls == 0);
        g_subAbortResult = 3; // bit 0 set: success
        CHECK(task.MakeAbortable(Ped(), 9, nullptr));
        CHECK(g_deregisterCalls == 1);
        CHECK(g_deregisterPed == g_ped.b);
        CHECK(g_deregisterAttractor == g_attractor.b);
        CHECK(task.m_pAttractor == nullptr);
        CHECK(task.m_pPed == nullptr);
        CHECK(g_cleanupCalls == 0); // ped ref not cleaned up
        CHECK(!task.m_bAbort);
        // Null attractor still deregisters.
        CHECK(task.MakeAbortable(Ped(), 9, nullptr));
        CHECK(g_deregisterCalls == 2);
        CHECK(g_deregisterAttractor == nullptr);
    }

    // MakeAbortable m_bAbort path: subtask type 915, event
    // type 2/3, ped and event entity within 1.5 (2D) of
    // the subtask target, entity move state 1.
    auto abortCase = [](int32 subType, int32 eventType,
                        float pedX, float entX, int32 move) {
        Reset();
        Self task(Effect(), Entity());
        task.m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
        g_subType = subType;
        g_eventType = eventType;
        Put<float>(g_ped.b, 0x8, pedX);
        Put<float>(g_eventEntity.b, 0x8, entX);
        Put<int32>(g_eventEntity.b, 0x550, move);
        bool ok = task.MakeAbortable(
            Ped(), 1, reinterpret_cast<const CEvent*>(g_event.b));
        return ok && task.m_bAbort;
    };
    CHECK(abortCase(915, 2, 0, 0, 1));
    CHECK(abortCase(915, 3, 1, -1, 1));
    CHECK(!abortCase(914, 2, 0, 0, 1));
    CHECK(!abortCase(915, 4, 0, 0, 1));
    CHECK(!abortCase(915, 1, 0, 0, 1));
    CHECK(!abortCase(915, 2, 10, 0, 1));  // ped far
    CHECK(!abortCase(915, 2, 0, 10, 1));  // entity far
    CHECK(!abortCase(915, 2, 1.5f, 0, 1)); // exactly 2.25: far
    CHECK(!abortCase(915, 2, 0, 0, 2));   // move state != 1
    // Event type is not even read for other subtask types.
    Reset();
    {
        Self task(Effect(), Entity());
        task.m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
        g_subType = 100;
        CHECK(task.MakeAbortable(
            Ped(), 1, reinterpret_cast<const CEvent*>(g_event.b)));
        CHECK(g_eventTypeCalls == 0);
        // Null event entity: no abort flag.
        g_subType = 915;
        Put<void*>(g_event.b, 0x18, nullptr);
        CHECK(task.MakeAbortable(
            Ped(), 1, reinterpret_cast<const CEvent*>(g_event.b)));
        CHECK(!task.m_bAbort);
    }
    // Matrix positions win over the fallback; NaN distance
    // falls through the >= check (quirk).
    Reset();
    {
        Self task(Effect(), Entity());
        task.m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
        Put<void*>(g_ped.b, 0x18, g_pedMatrix.b);
        Put<float>(g_ped.b, 0x8, 100.0f); // fallback ignored
        Put<float>(g_pedMatrix.b, 0x30, 0.5f);
        Put<void*>(g_eventEntity.b, 0x18, g_eventMatrix.b);
        Put<float>(g_eventEntity.b, 0x8, 100.0f);
        Put<float>(g_eventMatrix.b, 0x34, 0.5f);
        CHECK(task.MakeAbortable(
            Ped(), 1, reinterpret_cast<const CEvent*>(g_event.b)));
        CHECK(task.m_bAbort);
    }
    Reset();
    {
        Self task(Effect(), Entity());
        task.m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
        Put<float>(g_ped.b, 0x8,
                   std::numeric_limits<float>::quiet_NaN());
        CHECK(task.MakeAbortable(
            Ped(), 1, reinterpret_cast<const CEvent*>(g_event.b)));
        CHECK(task.m_bAbort);
    }

    // CreateNextSubTask.
    Reset();
    {
        Self task(Effect(), Entity());
        CHECK(task.CreateNextSubTask(Ped()) == nullptr);
        CHECK(g_managerCalls == 0);
        task.m_pAttractor = Attractor();
        g_relevantResult = g_otherAttractor.b;
        CHECK(task.CreateNextSubTask(Ped()) == nullptr);
        CHECK(g_relevantCalls == 1);
        CHECK(g_relevantArgs[0] == g_manager.b);
        CHECK(g_relevantArgs[1] == g_ped.b);
        CHECK(g_relevantArgs[2] == g_effect.b);
        CHECK(g_relevantArgs[3] == g_entity.b);
        CHECK(g_getTaskCalls == 0);
        g_relevantResult = g_attractor.b;
        CHECK(task.CreateNextSubTask(Ped()) == Result());
        CHECK(g_getTaskAttractor == g_attractor.b);
        CHECK(g_getTaskPed == g_ped.b);
        CHECK(task.m_pAttractor == Attractor()); // kept
    }

    // CreateFirstSubTask: m_bAbort yields CTaskSimpleNone
    // every time, clearing the attractor, no deregister.
    Reset();
    {
        Self task(Effect(), Entity());
        task.m_bAbort = true;
        task.m_pAttractor = Attractor();
        task.m_pPed = reinterpret_cast<CPed*>(g_oldPed.b);
        CTask* none = task.CreateFirstSubTask(Ped());
        CHECK(g_cleanupCalls == 1);
        CHECK(g_cleanupEntity == g_oldPed.b);
        CHECK(g_cleanupRef ==
              reinterpret_cast<void**>(&task.m_pPed));
        CHECK(task.m_pPed == Ped());
        CHECK(g_registerEntity == g_ped.b);
        CHECK(g_registerRef ==
              reinterpret_cast<void**>(&task.m_pPed));
        CHECK(task.m_pAttractor == nullptr);
        CHECK(task.m_bAbort); // stays set
        CHECK(g_registerPedCalls == 0);
        CHECK(g_deregisterCalls == 0);
        CHECK(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x10);
        CHECK(g_simpleCtorCalls == 1);
        CHECK(Get<void*>(none, 0x8) == nullptr);
        std::free(none);
        CTask* none2 = task.CreateFirstSubTask(Ped());
        CHECK(g_simpleCtorCalls == 2);
        std::free(none2);
    }

    // CreateFirstSubTask: entity set skips the scripted
    // index; register + GetTaskForPed.
    Reset();
    {
        Self task(Effect(), Entity());
        task.m_iMoveState = 6;
        CHECK(task.CreateFirstSubTask(Ped()) == Result());
        CHECK(g_indexCalls == 0);
        CHECK(g_registerPedCalls == 1);
        CHECK(g_registerPedArgs[0] == g_manager.b);
        CHECK(g_registerPedArgs[1] == g_ped.b);
        CHECK(g_registerPedArgs[2] == g_effect.b);
        CHECK(g_registerPedArgs[3] == g_entity.b);
        CHECK(g_registerPedMoveState == 6);
        CHECK(task.m_pAttractor == Attractor());
        CHECK(g_getTaskAttractor == g_attractor.b);
    }
    // No entity: scripted index gates registration.
    Reset();
    {
        Self task(Effect(), nullptr);
        g_indexResult = -1;
        CTask* none = task.CreateFirstSubTask(Ped());
        CHECK(g_indexCalls == 1);
        CHECK(g_indexEffect == g_effect.b);
        CHECK(g_registerPedCalls == 0);
        CHECK(g_simpleCtorCalls == 1);
        std::free(none);
        g_indexResult = 0;
        CHECK(task.CreateFirstSubTask(Ped()) == Result());
        CHECK(g_registerPedArgs[3] == nullptr);
    }
    // Registration failure yields CTaskSimpleNone; a null
    // ped is stored without registering.
    Reset();
    {
        Self task(Effect(), Entity());
        g_registerPedResult = nullptr;
        CTask* none = task.CreateFirstSubTask(nullptr);
        CHECK(task.m_pPed == nullptr);
        CHECK(g_registerCalls == 1); // ctor entity only
        CHECK(task.m_pAttractor == nullptr);
        CHECK(g_simpleCtorCalls == 1);
        std::free(none);
    }

    // ControlSubTask: attractor path for non-cops.
    Reset();
    {
        Self task(Effect(), Entity());
        task.m_pAttractor = Attractor();
        CHECK(task.ControlSubTask(Ped()) == Result());
        CHECK(g_wantedCalls == 0);
        CHECK(g_getTaskAttractor == g_attractor.b);
    }
    // Cop path gates: wanted int, CanCopJoinPursuit
    // (bit 0), subtask abort; success deregisters and
    // returns nullptr without clearing pointers.
    Reset();
    {
        Self task(Effect(), Entity());
        task.m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
        task.m_pAttractor = Attractor();
        task.m_pPed = Ped();
        Put<int32>(g_ped.b, 0x720, 6);
        Put<int32>(g_wanted.b, 0x2C, 0);
        CHECK(task.ControlSubTask(Ped()) == Result());
        CHECK(g_wantedCalls == 1 && g_wantedArg == -1);
        CHECK(g_canCopCalls == 0);
        Put<int32>(g_wanted.b, 0x2C, 3);
        g_canCopResult = 2; // bit 0 clear
        CHECK(task.ControlSubTask(Ped()) == Result());
        CHECK(g_wantedCalls == 3); // twice more
        CHECK(g_canCopWanted == g_wanted.b);
        CHECK(g_canCopPed == g_ped.b);
        CHECK(g_subAbortCalls == 0);
        g_canCopResult = 1;
        g_subAbortResult = 0;
        CHECK(task.ControlSubTask(Ped()) == Result());
        CHECK(g_subAbortPriority == 1);
        CHECK(g_subAbortEvent == nullptr);
        CHECK(g_deregisterCalls == 0);
        g_subAbortResult = 1;
        CHECK(task.ControlSubTask(Ped()) == nullptr);
        CHECK(g_deregisterCalls == 1);
        CHECK(g_deregisterPed == g_ped.b);
        CHECK(g_deregisterAttractor == g_attractor.b);
        CHECK(task.m_pAttractor == Attractor()); // not cleared
        CHECK(task.m_pPed == Ped());
    }
    // No attractor: virtual CreateFirstSubTask dispatch.
    Reset();
    {
        OverrideFirst task;
        CHECK(task.ControlSubTask(Ped()) == Result());
        CHECK(task.calls == 1);
        Put<int32>(g_ped.b, 0x720, 6); // cop, wanted int 0
        CHECK(task.ControlSubTask(Ped()) == Result());
        CHECK(task.calls == 2);
    }

    if (g_failures == 0)
        std::printf("all checks passed\n");
    return g_failures ? 1 : 0;
}
