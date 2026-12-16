// Host tests for CTaskComplexUseEffectSprinting
// (source/game/Task/TaskComplexUseEffectSprinting.cpp).
// Recording fakes for every external; stubs for
// already-reversed symbols are weak (attribute in front of
// the out-of-line definition), the unmapped
// GetPedAttractorManager (weak inert in
// tests/collision_stubs.cpp) is strong and lives only
// here. No libc/libm/std:: stubs and no stub for this
// class's own vtable/typeinfo; the base-class typeinfo
// storage is provided like the other task tests. The base
// ctor/dtor stubs mimic the reversed
// CTaskComplexUseEffect behaviour (move state 4,
// reference registration, deregister/cleanup guards) so
// the derived quirk chain is pinned. Reversed !=
// verified: these tests pin the behaviour read from the
// disassembly, not device behaviour.
#undef NDEBUG
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "game/Task/TaskComplexUseEffectSprinting.h"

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

Raw g_effect, g_entity, g_ped, g_attractor, g_manager, g_sub,
    g_result;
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
std::string g_order;
int g_baseCtorCalls = 0, g_baseDtorCalls = 0;
void* g_baseCtorEffect = nullptr;
void* g_baseCtorEntity = nullptr;
int g_taskDeleteCalls = 0;
int g_registerCalls = 0, g_cleanupCalls = 0;
void* g_registerEntity = nullptr;
void** g_registerRef = nullptr;
void* g_cleanupEntity = nullptr;
void** g_cleanupRef = nullptr;
int g_managerCalls = 0, g_deregisterCalls = 0;
void* g_deregisterManager = nullptr;
void* g_deregisterPed = nullptr;
void* g_deregisterAttractor = nullptr;
int g_makeAbortableCalls = 0, g_createNextCalls = 0;
int g_createFirstCalls = 0, g_controlCalls = 0;
int g_setSubTaskCalls = 0, g_stopTimerCalls = 0;
int g_serializeCalls = 0;

void Reset() {
    g_allocSizes.clear();
    g_order.clear();
    g_baseCtorCalls = g_baseDtorCalls = 0;
    g_baseCtorEffect = g_baseCtorEntity = nullptr;
    g_taskDeleteCalls = 0;
    g_registerCalls = g_cleanupCalls = 0;
    g_registerEntity = g_cleanupEntity = nullptr;
    g_registerRef = g_cleanupRef = nullptr;
    g_managerCalls = g_deregisterCalls = 0;
    g_deregisterManager = g_deregisterPed = nullptr;
    g_deregisterAttractor = nullptr;
    g_makeAbortableCalls = g_createNextCalls = 0;
    g_createFirstCalls = g_controlCalls = 0;
    g_setSubTaskCalls = g_stopTimerCalls = 0;
    g_serializeCalls = 0;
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
    g_order += 'D';
    std::free(p);
}
__attribute__((weak)) void StubRegister(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
__attribute__((weak)) void StubRegister(void* entity,
                                        void** ref) {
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
    g_order += 'C';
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
    g_order += 'R';
    return true;
}
// Base ctor as reversed: parent/subtask null, effect/entity
// stored, attractor/ped null, move state 4, abort false,
// reference registered on a non-null entity. Pad 0x3D..0x3F
// untouched (not asserted: the host compiler may zero it).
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
    Put<void*>(self, 0x28, nullptr);
    Put<void*>(self, 0x30, nullptr);
    Put<int32>(self, 0x38, 4);
    Put<uint8>(self, 0x3C, 0);
    if (entity)
        StubRegister(entity,
                     reinterpret_cast<void**>(
                         static_cast<char*>(self) + 0x20));
}
// Base dtor as reversed: deregister only with ped+attractor,
// cleanup only with entity.
__attribute__((weak)) void StubBaseDtor(void* self)
    asm("_ZN21CTaskComplexUseEffectD2Ev");
__attribute__((weak)) void StubBaseDtor(void* self) {
    ++g_baseDtorCalls;
    void* ped = Get<void*>(self, 0x30);
    void* attractor = Get<void*>(self, 0x28);
    if (ped && attractor) {
        extern void* StubManager() asm("_Z22GetPedAttractorManagerv");
        StubDeRegister(StubManager(), ped, attractor);
    }
    void* entity = Get<void*>(self, 0x20);
    if (entity)
        StubCleanup(entity,
                    reinterpret_cast<void**>(
                        static_cast<char*>(self) + 0x20));
}
// Inherited vtable slots (bodies reversed elsewhere).
__attribute__((weak)) bool StubMakeAbortable(void*, void*, int32,
                                              const void*)
    asm("_ZN21CTaskComplexUseEffect13MakeAbortableEP4CPediPK6"
        "CEvent");
__attribute__((weak)) bool StubMakeAbortable(void*, void*, int32,
                                              const void*) {
    ++g_makeAbortableCalls;
    return true;
}
__attribute__((weak)) void* StubCreateNext(void*, void*)
    asm("_ZN21CTaskComplexUseEffect17CreateNextSubTaskEP4CPed");
__attribute__((weak)) void* StubCreateNext(void*, void*) {
    ++g_createNextCalls;
    return g_result.b;
}
__attribute__((weak)) void* StubCreateFirst(void*, void*)
    asm("_ZN21CTaskComplexUseEffect18CreateFirstSubTaskEP4CPed");
__attribute__((weak)) void* StubCreateFirst(void*, void*) {
    ++g_createFirstCalls;
    return g_result.b;
}
__attribute__((weak)) void* StubControl(void*, void*)
    asm("_ZN21CTaskComplexUseEffect14ControlSubTaskEP4CPed");
__attribute__((weak)) void* StubControl(void*, void*) {
    ++g_controlCalls;
    return g_result.b;
}
__attribute__((weak)) void* StubGetSubTask(const void*)
    asm("_ZNK12CTaskComplex10GetSubTaskEv");
__attribute__((weak)) void* StubGetSubTask(const void* self) {
    return Get<void*>(self, 0x10);
}
__attribute__((weak)) bool StubIsSimple(const void*)
    asm("_ZNK12CTaskComplex12IsSimpleTaskEv");
__attribute__((weak)) bool StubIsSimple(const void*) {
    return false;
}
__attribute__((weak)) void StubSetSubTask(void*, void*)
    asm("_ZN12CTaskComplex10SetSubTaskEP5CTask");
__attribute__((weak)) void StubSetSubTask(void*, void*) {
    ++g_setSubTaskCalls;
}
__attribute__((weak)) void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
__attribute__((weak)) void StubStopTimer(void*, const void*) {
    ++g_stopTimerCalls;
}
__attribute__((weak)) void StubSerialize(void*)
    asm("_ZN5CTask9SerializeEv");
__attribute__((weak)) void StubSerialize(void*) {
    ++g_serializeCalls;
}
} // extern "C"

// --- strong stubs (not reversed yet) ----------------------------
extern "C" {
void* StubManager() asm("_Z22GetPedAttractorManagerv");
void* StubManager() {
    ++g_managerCalls;
    g_order += 'M';
    return g_manager.b;
}
} // extern "C"

using Self = CTaskComplexUseEffectSprinting;

int main() {
    // Ctor: base(effect, entity) then m_iMoveState 4 -> 7.
    Reset();
    {
        alignas(8) char raw[0x40];
        std::memset(raw, 0xAB, sizeof(raw));
        Self* task = ::new (raw) Self(Effect(), Entity());
        CHECK(g_baseCtorCalls == 1);
        CHECK(g_baseCtorEffect == g_effect.b);
        CHECK(g_baseCtorEntity == g_entity.b);
        CHECK(task->m_pParent == nullptr);
        CHECK(task->m_pSubTask == nullptr);
        CHECK(task->m_pEffect == Effect());
        CHECK(task->m_pEntity == Entity());
        CHECK(task->m_pAttractor == nullptr);
        CHECK(task->m_pPed == nullptr);
        CHECK(task->m_iMoveState == 7);
        CHECK(task->m_bAbort == false);
        CHECK(g_registerCalls == 1);
        CHECK(g_registerEntity == g_entity.b);
        CHECK(g_registerRef ==
              reinterpret_cast<void**>(raw + 0x20));
        CHECK(task->GetTaskType() == 260);
        CTask* asTask = task;
        CHECK(asTask->GetTaskType() == 260);
        // Inherited slots dispatch to the base bodies.
        CHECK(task->GetSubTask() == nullptr);
        CHECK(task->IsSimpleTask() == false);
        CHECK(task->MakeAbortable(Ped(), 1, nullptr) == true);
        CHECK(task->CreateNextSubTask(Ped()) == Result());
        CHECK(task->CreateFirstSubTask(Ped()) == Result());
        CHECK(task->ControlSubTask(Ped()) == Result());
        task->SetSubTask(Result());
        task->StopTimer(nullptr);
        task->Serialize();
        CHECK(g_makeAbortableCalls == 1 &&
              g_createNextCalls == 1 && g_createFirstCalls == 1 &&
              g_controlCalls == 1 && g_setSubTaskCalls == 1 &&
              g_stopTimerCalls == 1 && g_serializeCalls == 1);
        task->~Self();
        CHECK(g_baseDtorCalls == 1 && g_taskDeleteCalls == 0);
        CHECK(g_managerCalls == 0 && g_deregisterCalls == 0);
        CHECK(g_cleanupCalls == 1);
        CHECK(g_cleanupEntity == g_entity.b);
        CHECK(g_cleanupRef ==
              reinterpret_cast<void**>(raw + 0x20));
    }

    // Null entity: no reference registration, no cleanup.
    Reset();
    {
        Self task(Effect(), nullptr);
        CHECK(task.m_iMoveState == 7);
        CHECK(g_registerCalls == 0);
        task.m_pPed = Ped();
        task.m_pAttractor = Attractor();
    } // stack dtor
    CHECK(g_baseDtorCalls == 1 && g_taskDeleteCalls == 0);
    CHECK(g_managerCalls == 1 && g_deregisterCalls == 1);
    CHECK(g_deregisterManager == g_manager.b);
    CHECK(g_deregisterPed == g_ped.b);
    CHECK(g_deregisterAttractor == g_attractor.b);
    CHECK(g_cleanupCalls == 0);
    CHECK(g_order == "MR");

    // Deregister guards: ped without attractor, attractor
    // without ped -- neither deregisters (quirk chain).
    Reset();
    {
        Self task(nullptr, Entity());
        task.m_pPed = Ped();
    }
    {
        Self task(nullptr, nullptr);
        task.m_pAttractor = Attractor();
    }
    CHECK(g_baseDtorCalls == 2);
    CHECK(g_managerCalls == 0 && g_deregisterCalls == 0);
    CHECK(g_cleanupCalls == 1); // only the entity task

    // Clone: only effect/entity carry over; a mutated source
    // still clones to a fresh sprinting task (quirk).
    Reset();
    {
        Self task(Effect(), Entity());
        task.m_pSubTask = Result();
        task.m_pAttractor = Attractor();
        task.m_pPed = Ped();
        task.m_iMoveState = 99;
        task.m_bAbort = true;
        Reset();
        CTask* cloneBase = task.Clone();
        CHECK(g_allocSizes.size() == 1 &&
              g_allocSizes[0] == 0x40);
        CHECK(g_baseCtorCalls == 1);
        CHECK(g_baseCtorEffect == g_effect.b);
        CHECK(g_baseCtorEntity == g_entity.b);
        Self* clone = static_cast<Self*>(cloneBase);
        CHECK(clone->m_pParent == nullptr);
        CHECK(clone->m_pSubTask == nullptr);
        CHECK(clone->m_pEffect == Effect());
        CHECK(clone->m_pEntity == Entity());
        CHECK(clone->m_pAttractor == nullptr);
        CHECK(clone->m_pPed == nullptr);
        CHECK(clone->m_iMoveState == 7);
        CHECK(clone->m_bAbort == false);
        CHECK(cloneBase->GetTaskType() == 260);
        CHECK(g_registerCalls == 1 &&
              g_registerEntity == g_entity.b);
        CHECK(g_registerRef ==
              reinterpret_cast<void**>(
                  reinterpret_cast<char*>(clone) + 0x20));
        // Source untouched by Clone.
        CHECK(task.m_iMoveState == 99 && task.m_bAbort == true);
        CHECK(task.m_pPed == Ped());
        // Deleting the clone: base dtor (cleanup only, no
        // deregister) then CTask::operator delete, once each.
        delete cloneBase;
        CHECK(g_baseDtorCalls == 1 && g_taskDeleteCalls == 1);
        CHECK(g_managerCalls == 0 && g_deregisterCalls == 0);
        CHECK(g_cleanupCalls == 1 &&
              g_cleanupEntity == g_entity.b);
        CHECK(g_order == "CD");
        // Keep the source dtor quiet for the counts above by
        // clearing its pointers before scope exit.
        task.m_pPed = nullptr;
        task.m_pAttractor = nullptr;
        task.m_pEntity = nullptr;
    }

    // Clone of a null effect/entity task; D0 with ped,
    // attractor and entity runs manager -> deregister ->
    // cleanup -> delete in that order.
    Reset();
    {
        Self task(nullptr, nullptr);
        CTask* clone = task.Clone();
        CHECK(g_allocSizes.size() == 1 &&
              g_allocSizes[0] == 0x40);
        CHECK(static_cast<Self*>(clone)->m_iMoveState == 7);
        CHECK(g_registerCalls == 0);
        Self* sprinting = static_cast<Self*>(clone);
        sprinting->m_pEntity = Entity();
        sprinting->m_pPed = Ped();
        sprinting->m_pAttractor = Attractor();
        void** entityRef = reinterpret_cast<void**>(
            reinterpret_cast<char*>(clone) + 0x20);
        delete clone;
        CHECK(g_baseDtorCalls == 1 && g_taskDeleteCalls == 1);
        CHECK(g_order == "MRCD");
        CHECK(g_deregisterManager == g_manager.b);
        CHECK(g_deregisterPed == g_ped.b);
        CHECK(g_deregisterAttractor == g_attractor.b);
        CHECK(g_cleanupCalls == 1 &&
              g_cleanupEntity == g_entity.b);
        CHECK(g_cleanupRef == entityRef);
    }

    if (g_failures == 0)
        std::printf("all checks passed\n");
    return g_failures == 0 ? 0 : 1;
}
