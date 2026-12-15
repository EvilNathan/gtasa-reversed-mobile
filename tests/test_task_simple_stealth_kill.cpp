// Host tests for CTaskSimpleStealthKill
// (source/game/Task/TaskSimpleStealthKill.cpp). Recording fakes
// for every external; stubs for already-reversed symbols are
// weak (attribute in front of the definition), the unmapped
// base CTaskSimple symbols (weak-inert in collision_stubs.cpp)
// and DefaultAnimCB are strong and live only here. No
// libc/libm/std:: stubs (malloc/free/atan2f are the real ones),
// and no stub for this class's own vtable/typeinfo (only the
// base CTaskSimple typeinfo storage, like the other task
// tests). Reversed != verified: these tests pin the behaviour
// read from the disassembly, not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>
#include <vector>

#include "game/Task/TaskSimpleStealthKill.h"

namespace {
struct Raw {
    alignas(8) char b[0xA00];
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
bool Near(float a, float b) { return std::fabs(a - b) < 1e-5f; }

using Task = CTaskSimpleStealthKill;

Raw g_ped, g_other, g_anim, g_block, g_intel, g_pedMatrix,
    g_otherMatrix;
alignas(8) char g_assocGroups[0x1000];
void* g_clump = reinterpret_cast<void*>(0xC10);
constexpr int32 kGroup = 7;

struct BlendCall {
    void* clump;
    int32 group, anim;
    float blend;
};
struct CallbackCall {
    void* assoc;
    void* callback;
    void* data;
};
std::vector<BlendCall> g_blends;
std::vector<CallbackCall> g_finishCalls, g_deleteCalls;
std::vector<std::size_t> g_allocSizes;
std::vector<int> g_order; // sequence codes for the damage path
int g_taskSimpleCtorCalls = 0, g_taskSimpleDtorCalls = 0;
int g_registerCalls = 0, g_cleanUpCalls = 0;
void* g_registerEntity = nullptr;
void** g_registerRef = nullptr;
void* g_cleanUpEntity = nullptr;
void** g_cleanUpRef = nullptr;
int g_setPedStateCalls = 0;
void* g_setPedStatePed = nullptr;
int32 g_setPedStateArg = -1;
bool g_blendReturnsNull = false;

struct CalcCtorCall {
    void* self;
    const void* inflictor;
    float damage;
    int32 weapon, hitZone;
    bool jumpedOut;
};
std::vector<CalcCtorCall> g_calcCtors;
int g_calcDtors = 0;
struct EventCtorCall {
    void* self;
    void* inflictor;
    uint32 time;
    int32 weapon, hitZone;
    uint8 hitDir;
    bool jumpedOut, witnessed;
};
std::vector<EventCtorCall> g_eventCtors;
int g_eventDtors = 0;
bool g_affects = true;
int g_affectsCalls = 0;
struct ComputeCall {
    void* self;
    void* ped;
    void* response;
    bool speak;
};
std::vector<ComputeCall> g_computes;
struct AddCall {
    void* group;
    void* event;
    bool flag;
    int32 animGroup, animId;
    float blendSpeed, playSpeed;
    uint8 flags2D;
};
std::vector<AddCall> g_adds;

extern "C" {
extern char defaultAnimCB[]
    asm("_ZN20CDefaultAnimCallback13DefaultAnimCBEP21CAnimBlendAssociationPv");
extern float timerTimeStep asm("_ZN6CTimer12ms_fTimeStepE");
extern uint32 timerMilliseconds
    asm("_ZN6CTimer22m_snTimeInMillisecondsE");
extern void* animAssocGroups
    asm("_ZN12CAnimManager19ms_aAnimAssocGroupsE");
extern float stealthKillDamage
    asm("_ZN28CPedDamageResponseCalculator21ms_fStealthKillDamageE");
} // extern "C"

void SetPos(Raw& ped, Raw& matrix, float x, float y, float z,
            bool useMatrix) {
    if (useMatrix) {
        Put<void*>(ped.b, 0x18, matrix.b);
        Put<float>(matrix.b, 0x30, x);
        Put<float>(matrix.b, 0x34, y);
        Put<float>(matrix.b, 0x38, z);
    } else {
        Put<void*>(ped.b, 0x18, nullptr);
        Put<float>(ped.b, 0x8, x);
        Put<float>(ped.b, 0xC, y);
        Put<float>(ped.b, 0x10, z);
    }
}

void ResetFakes() {
    g_blends.clear();
    g_finishCalls.clear();
    g_deleteCalls.clear();
    g_allocSizes.clear();
    g_order.clear();
    g_calcCtors.clear();
    g_eventCtors.clear();
    g_computes.clear();
    g_adds.clear();
    g_taskSimpleCtorCalls = g_taskSimpleDtorCalls = 0;
    g_registerCalls = g_cleanUpCalls = 0;
    g_registerEntity = g_cleanUpEntity = nullptr;
    g_registerRef = g_cleanUpRef = nullptr;
    g_setPedStateCalls = 0;
    g_setPedStatePed = nullptr;
    g_setPedStateArg = -1;
    g_blendReturnsNull = false;
    g_calcDtors = g_eventDtors = g_affectsCalls = 0;
    g_affects = true;
    for (Raw* r : {&g_ped, &g_other, &g_anim, &g_block, &g_intel,
                   &g_pedMatrix, &g_otherMatrix})
        std::memset(r->b, 0, sizeof(r->b));
    std::memset(g_assocGroups, 0, sizeof(g_assocGroups));
    animAssocGroups = g_assocGroups;
    Put<void*>(g_assocGroups, kGroup * 0x20, g_block.b);
    Put<uint8>(g_block.b, 0x10, 1); // anim block loaded
    Put<void*>(g_ped.b, 0x20, g_clump);
    Put<void*>(g_ped.b, 0x538, g_intel.b);
    Put<uint64>(g_ped.b, 0x584, uint64(1) << 8);
    Put<int8>(g_other.b, 0x8DC, 2);          // weapon slot
    Put<int32>(g_other.b, 0x730 + 2 * 0x20, 77); // weapon type
    timerTimeStep = 1.0f;
    timerMilliseconds = 123456;
    stealthKillDamage = 5555.55f;
    SetPos(g_ped, g_pedMatrix, 0.0f, 0.0f, 0.0f, true);
    SetPos(g_other, g_otherMatrix, 0.0f, 3.0f, 0.0f, true);
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CPed* Other() { return reinterpret_cast<CPed*>(g_other.b); }
CAnimBlendAssociation* Anim() {
    return reinterpret_cast<CAnimBlendAssociation*>(g_anim.b);
}
AssocGroupId Group() { return static_cast<AssocGroupId>(kGroup); }
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char taskSimpleTypeInfo[32] asm("_ZTI11CTaskSimple");
float timerTimeStepStorage asm("_ZN6CTimer12ms_fTimeStepE") = 1.0f;
uint32 timerMillisecondsStorage
    asm("_ZN6CTimer22m_snTimeInMillisecondsE") = 0;
void* animAssocGroupsStorage
    asm("_ZN12CAnimManager19ms_aAnimAssocGroupsE") = nullptr;
float stealthKillDamageStorage
    asm("_ZN28CPedDamageResponseCalculator21ms_fStealthKillDamageE") =
        5555.55f;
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
    std::free(p);
}
__attribute__((weak)) void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
__attribute__((weak)) void StubStopTimer(void*, const void*) {}
__attribute__((weak)) void StubSerialize(void*)
    asm("_ZN5CTask9SerializeEv");
__attribute__((weak)) void StubSerialize(void*) {}
__attribute__((weak)) void StubRegisterReference(void* entity,
                                                void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
__attribute__((weak)) void StubRegisterReference(void* entity,
                                                void** ref) {
    ++g_registerCalls;
    g_registerEntity = entity;
    g_registerRef = ref;
}
__attribute__((weak)) void StubCleanUpOldReference(void* entity,
                                                  void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
__attribute__((weak)) void StubCleanUpOldReference(void* entity,
                                                  void** ref) {
    ++g_cleanUpCalls;
    g_cleanUpEntity = entity;
    g_cleanUpRef = ref;
}
__attribute__((weak)) void StubSetDeleteCallback(void* assoc,
                                                void* callback,
                                                void* data)
    asm("_ZN21CAnimBlendAssociation17SetDeleteCallbackEPFvPS_PvES1_");
__attribute__((weak)) void StubSetDeleteCallback(void* assoc,
                                                void* callback,
                                                void* data) {
    g_deleteCalls.push_back({assoc, callback, data});
}
__attribute__((weak)) void StubSetFinishCallback(void* assoc,
                                                void* callback,
                                                void* data)
    asm("_ZN21CAnimBlendAssociation17SetFinishCallbackEPFvPS_PvES1_");
__attribute__((weak)) void StubSetFinishCallback(void* assoc,
                                                void* callback,
                                                void* data) {
    g_finishCalls.push_back({assoc, callback, data});
}
__attribute__((weak)) void StubSetPedState(void* ped, int32 state)
    asm("_ZN4CPed11SetPedStateE9ePedState");
__attribute__((weak)) void StubSetPedState(void* ped,
                                           int32 state) {
    ++g_setPedStateCalls;
    g_setPedStatePed = ped;
    g_setPedStateArg = state;
}
__attribute__((weak)) void* StubBlendAnimation(void* clump,
                                               int32 group,
                                               int32 anim,
                                               float blend)
    asm("_ZN12CAnimManager14BlendAnimationEP7RpClump12AssocGroupId11AnimationIdf");
__attribute__((weak)) void* StubBlendAnimation(void* clump,
                                               int32 group,
                                               int32 anim,
                                               float blend) {
    g_blends.push_back({clump, group, anim, blend});
    if (g_blendReturnsNull)
        return nullptr;
    Put<int16>(g_anim.b, 0x44, static_cast<int16>(anim));
    return g_anim.b;
}
__attribute__((weak)) void StubCalcCtor(void* self,
                                       const void* inflictor,
                                       float damage, int32 weapon,
                                       int32 hitZone, bool jumped)
    asm("_ZN28CPedDamageResponseCalculatorC1EPK7CEntityf11eWeaponType14ePedPieceTypesb");
__attribute__((weak)) void StubCalcCtor(void* self,
                                       const void* inflictor,
                                       float damage, int32 weapon,
                                       int32 hitZone, bool jumped) {
    g_order.push_back(1);
    g_calcCtors.push_back(
        {self, inflictor, damage, weapon, hitZone, jumped});
}
__attribute__((weak)) void StubCalcDtor(void*)
    asm("_ZN28CPedDamageResponseCalculatorD1Ev");
__attribute__((weak)) void StubCalcDtor(void*) {
    g_order.push_back(6);
    ++g_calcDtors;
}
__attribute__((weak)) void StubCompute(void* self, void* ped,
                                      void* response, bool speak)
    asm("_ZN28CPedDamageResponseCalculator21ComputeDamageResponseEP4CPedR18CPedDamageResponseb");
__attribute__((weak)) void StubCompute(void* self, void* ped,
                                      void* response, bool speak) {
    g_order.push_back(3);
    g_computes.push_back({self, ped, response, speak});
}
__attribute__((weak)) void StubEventDamageCtor(
    void* self, void* inflictor, uint32 time, int32 weapon,
    int32 hitZone, uint8 hitDir, bool jumped, bool witnessed)
    asm("_ZN12CEventDamageC1EP7CEntityj11eWeaponType14ePedPieceTypeshbb");
__attribute__((weak)) void StubEventDamageCtor(
    void* self, void* inflictor, uint32 time, int32 weapon,
    int32 hitZone, uint8 hitDir, bool jumped, bool witnessed) {
    g_order.push_back(2);
    std::memset(self, 0, 0x50);
    Put<uint8>(self, 0x2D, 0x10); // preset bit, |= 4 must keep it
    g_eventCtors.push_back({self, inflictor, time, weapon, hitZone,
                            hitDir, jumped, witnessed});
}
__attribute__((weak)) void StubEventDamageDtor(void*)
    asm("_ZN12CEventDamageD1Ev");
__attribute__((weak)) void StubEventDamageDtor(void*) {
    g_order.push_back(5);
    ++g_eventDtors;
}
__attribute__((weak)) bool StubAffectsPed(const void*, void*)
    asm("_ZNK12CEventDamage10AffectsPedEP4CPed");
__attribute__((weak)) bool StubAffectsPed(const void*, void*) {
    ++g_affectsCalls;
    return g_affects;
}
__attribute__((weak)) void StubEventGroupAdd(void* group,
                                            void* event, bool flag)
    asm("_ZN11CEventGroup3AddER6CEventb");
__attribute__((weak)) void StubEventGroupAdd(void* group,
                                            void* event,
                                            bool flag) {
    g_order.push_back(4);
    g_adds.push_back({group, event, flag, Get<int32>(event, 0x30),
                      Get<int32>(event, 0x34),
                      Get<float>(event, 0x38),
                      Get<float>(event, 0x3C),
                      Get<uint8>(event, 0x2D)});
}
} // extern "C"

// --- strong stubs (base not yet reversed / unmapped) ------------
extern "C" {
void StubTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void StubTaskSimpleCtor(void* self) {
    ++g_taskSimpleCtorCalls;
    Put<void*>(self, 0x8, nullptr);
}
void StubTaskSimpleDtor(void*) asm("_ZN11CTaskSimpleD2Ev");
void StubTaskSimpleDtor(void*) { ++g_taskSimpleDtorCalls; }
void* StubGetSubTask(const void*)
    asm("_ZNK11CTaskSimple10GetSubTaskEv");
void* StubGetSubTask(const void*) { return nullptr; }
bool StubIsSimple(const void*)
    asm("_ZNK11CTaskSimple12IsSimpleTaskEv");
bool StubIsSimple(const void*) { return true; }
bool StubSetPedPosition(void*, void*)
    asm("_ZN11CTaskSimple14SetPedPositionEP4CPed");
bool StubSetPedPosition(void*, void*) { return false; }
void StubDefaultAnimCB(void*, void*)
    asm("_ZN20CDefaultAnimCallback13DefaultAnimCBEP21CAnimBlendAssociationPv");
void StubDefaultAnimCB(void*, void*) {}
} // extern "C"

namespace {
int32 g_fakeEventType = 9;
int32 FakeGetEventType(const void*) { return g_fakeEventType; }
} // namespace

int main() {
    // Ctor: fields, reference registration, padding untouched.
    ResetFakes();
    {
        alignas(8) char buf[sizeof(Task)];
        std::memset(buf, 0xAB, sizeof(buf));
        Task* task = ::new (buf) Task(true, Other(), Group());
        assert(Get<void*>(task, 0) != nullptr); // vptr installed
        assert(g_taskSimpleCtorCalls == 1);
        assert(task->m_bAttacker && task->m_pOtherPed == Other());
        assert(task->m_nAnimGroup == Group());
        assert(!task->m_bIsFinished && !task->m_bAnimAdded);
        assert(task->m_pAnim == nullptr);
        assert(task->m_nWaitForAnimCounter == 0);
        assert(Get<uint8>(task, 0x11) == 0xAB); // pad untouched
        assert(Get<uint8>(task, 0x26) == 0xAB);
        assert(Get<uint8>(task, 0x34) == 0xAB);
        assert(g_registerCalls == 1);
        assert(g_registerEntity == g_other.b);
        assert(g_registerRef ==
               reinterpret_cast<void**>(&task->m_pOtherPed));
        assert(task->GetTaskType() == 1027);
        assert(task->GetIsAttacker());
        assert(task->GetOtherPed() == Other());
        assert(task->GetAnimGroup() == Group());
        assert(task->GetCurrentAnim() == nullptr);
        task->~Task();
        assert(g_cleanUpCalls == 1);
        assert(g_cleanUpEntity == g_other.b);
        assert(g_cleanUpRef ==
               reinterpret_cast<void**>(&task->m_pOtherPed));
        assert(g_deleteCalls.empty()); // no anim
        assert(g_taskSimpleDtorCalls == 1);
        // Dtor does not clear m_pOtherPed (quirk).
        assert(task->m_pOtherPed == Other());
    }
    // Ctor with null other ped: no registration.
    ResetFakes();
    {
        Task* task = new Task(false, nullptr, Group());
        assert(g_allocSizes.back() == 0x38);
        assert(g_registerCalls == 0);
        assert(task->ProcessPed(Ped()) == true); // no other ped
        delete task;
        assert(g_cleanUpCalls == 0);
    }

    // Clone copies attacker/other/group only (quirk).
    ResetFakes();
    {
        Task* task = new Task(true, Other(), Group());
        task->m_bIsFinished = true;
        task->m_bAnimAdded = true;
        task->m_pAnim = Anim();
        task->m_nWaitForAnimCounter = 42;
        Task* clone = static_cast<Task*>(task->Clone());
        assert(g_allocSizes.back() == 0x38);
        assert(clone->m_bAttacker && clone->m_pOtherPed == Other());
        assert(clone->m_nAnimGroup == Group());
        assert(!clone->m_bIsFinished && !clone->m_bAnimAdded);
        assert(clone->m_pAnim == nullptr);
        assert(clone->m_nWaitForAnimCounter == 0);
        assert(g_registerCalls == 2); // clone registers too
        delete clone;
        assert(g_deleteCalls.empty());
        delete task;
        // Dtor with anim: delete callback reset to default.
        assert(g_deleteCalls.size() == 1);
        assert(g_deleteCalls[0].assoc == g_anim.b);
        assert(g_deleteCalls[0].callback ==
               static_cast<void*>(defaultAnimCB));
        assert(g_deleteCalls[0].data == nullptr);
        assert(g_finishCalls.empty());
    }

    // MakeAbortable priority 2 and other priorities.
    ResetFakes();
    {
        Task* task = new Task(true, Other(), Group());
        assert(task->MakeAbortable(Ped(), 0, nullptr) == false);
        assert(task->MakeAbortable(Ped(), 3, nullptr) == false);
        assert(!task->m_bIsFinished);
        Put<float>(g_anim.b, 0x34, 1.0f);
        task->m_pAnim = Anim();
        assert(task->MakeAbortable(Ped(), 2, nullptr) == true);
        assert(task->m_bIsFinished && task->m_pAnim == nullptr);
        assert(Get<float>(g_anim.b, 0x34) == -1000.0f);
        assert(g_deleteCalls.size() == 1);
        delete task;
    }
    ResetFakes();
    {
        Task* task = new Task(false, Other(), Group());
        assert(task->MakeAbortable(Ped(), 2, nullptr) == true);
        assert(task->m_bIsFinished);
        assert(g_deleteCalls.empty()); // no anim to reset
        delete task;
    }

    // MakeAbortable priority 1: victim + anim 350 + damage
    // event (type 9) from the other ped only.
    ResetFakes();
    {
        Raw event;
        void* vtable[3] = {nullptr, nullptr,
                            reinterpret_cast<void*>(
                                &FakeGetEventType)};
        Put<void*>(event.b, 0, vtable);
        Put<void*>(event.b, 0x18, g_other.b);
        const CEvent* ev =
            reinterpret_cast<const CEvent*>(event.b);

        Task* attacker = new Task(true, Other(), Group());
        attacker->m_pAnim = Anim();
        Put<int16>(g_anim.b, 0x44, 350);
        assert(attacker->MakeAbortable(Ped(), 1, ev) == false);
        delete attacker;

        Task* victim = new Task(false, Other(), Group());
        assert(victim->MakeAbortable(Ped(), 1, ev) == false);
        victim->m_pAnim = Anim();
        assert(victim->MakeAbortable(Ped(), 1, nullptr) == false);
        Put<int16>(g_anim.b, 0x44, 349);
        assert(victim->MakeAbortable(Ped(), 1, ev) == false);
        Put<int16>(g_anim.b, 0x44, 350);
        g_fakeEventType = 8;
        assert(victim->MakeAbortable(Ped(), 1, ev) == false);
        g_fakeEventType = 9;
        Put<void*>(event.b, 0x18, g_ped.b); // wrong source
        assert(victim->MakeAbortable(Ped(), 1, ev) == false);
        Put<void*>(event.b, 0x18, g_other.b);
        assert(!victim->m_bIsFinished);
        assert(victim->MakeAbortable(Ped(), 1, ev) == true);
        assert(victim->m_bIsFinished && victim->m_pAnim == nullptr);
        // One from the attacker's dtor above, one from abort.
        assert(g_deleteCalls.size() == 2);
        assert(g_deleteCalls[1].callback ==
               static_cast<void*>(defaultAnimCB));
        delete victim;
    }

    // ProcessPed attacker: anim 348, no ped-state change,
    // extracted velocity capped, heading atan2(-dx, dy).
    ResetFakes();
    {
        Task* task = new Task(true, Other(), Group());
        Put<float>(g_ped.b, 0x634, 9.0f);
        Put<float>(g_ped.b, 0x638, 9.0f);
        assert(task->ProcessPed(Ped()) == false);
        assert(g_setPedStateCalls == 0);
        assert(g_blends.size() == 1);
        assert(g_blends[0].clump == g_clump);
        assert(g_blends[0].group == kGroup &&
               g_blends[0].anim == 348);
        assert(g_blends[0].blend == 8.0f);
        assert(task->m_pAnim == Anim() && task->m_bAnimAdded);
        assert(g_finishCalls.size() == 1);
        assert(g_finishCalls[0].assoc == g_anim.b);
        assert(g_finishCalls[0].callback ==
               reinterpret_cast<void*>(
                   &Task::FinishAnimStealthKillCB));
        assert(g_finishCalls[0].data == task);
        // dist = 3 - 1 = 2, capped to 1.0 * 0.05.
        assert(Get<float>(g_ped.b, 0x634) == 0.0f);
        assert(Near(Get<float>(g_ped.b, 0x638), 0.05f));
        assert(Near(Get<float>(g_ped.b, 0x6C8), 0.0f));
        assert((Get<uint32>(g_ped.b, 0x698) & 8) != 0);
        // Already running: no second blend.
        assert(task->ProcessPed(Ped()) == false);
        assert(g_blends.size() == 1);
        delete task;
    }
    // Attacker at exactly 1 unit: velocity untouched; closer
    // than 1: negative excess is kept (min, not clamp).
    ResetFakes();
    {
        SetPos(g_other, g_otherMatrix, 0.0f, 1.0f, 0.0f, true);
        Task* task = new Task(true, Other(), Group());
        Put<float>(g_ped.b, 0x634, 9.0f);
        Put<float>(g_ped.b, 0x638, 9.0f);
        assert(task->ProcessPed(Ped()) == false);
        assert(Get<float>(g_ped.b, 0x634) == 9.0f);
        assert(Get<float>(g_ped.b, 0x638) == 9.0f);
        SetPos(g_other, g_otherMatrix, 0.0f, 0.5f, 0.0f, true);
        assert(task->ProcessPed(Ped()) == false);
        assert(Get<float>(g_ped.b, 0x634) == 0.0f);
        assert(Near(Get<float>(g_ped.b, 0x638), -0.5f));
        delete task;
    }

    // ProcessPed victim: ped state 56, anim 349, heading
    // atan2(dx, -dy); positions without matrices.
    ResetFakes();
    {
        SetPos(g_ped, g_pedMatrix, 1.0f, 1.0f, 0.0f, false);
        SetPos(g_other, g_otherMatrix, 1.0f, 4.0f, 0.0f, false);
        Task* task = new Task(false, Other(), Group());
        assert(task->ProcessPed(Ped()) == false);
        assert(g_setPedStateCalls == 1);
        assert(g_setPedStatePed == g_ped.b);
        assert(g_setPedStateArg == 56);
        assert(g_blends.size() == 1 && g_blends[0].anim == 349);
        assert(Near(Get<float>(g_ped.b, 0x6C8),
                    atan2f(0.0f, -3.0f)));
        // Victim with anim 350 running: no heading update, but
        // the flags bit is still set (quirk).
        Put<int16>(g_anim.b, 0x44, 350);
        Put<uint32>(g_ped.b, 0x698, 0);
        Put<float>(g_ped.b, 0x6C8, 7.0f);
        assert(task->ProcessPed(Ped()) == false);
        assert(Get<float>(g_ped.b, 0x6C8) == 7.0f);
        assert((Get<uint32>(g_ped.b, 0x698) & 8) != 0);
        // Finished task returns true immediately.
        task->m_bIsFinished = true;
        assert(task->ProcessPed(Ped()) == true);
        delete task;
    }

    // ManageAnim while the group is not loaded: wait counter
    // only, finishing at 10001.
    ResetFakes();
    {
        Put<uint8>(g_block.b, 0x10, 0); // not loaded
        timerTimeStep = 50.0f;           // +1000 per call
        Task* task = new Task(true, Other(), Group());
        task->m_nWaitForAnimCounter = 9000;
        task->ManageAnim(Ped());
        assert(task->m_nWaitForAnimCounter == 10000);
        assert(!task->m_bIsFinished);
        assert(g_blends.empty() && !task->m_bAnimAdded);
        task->ManageAnim(Ped());
        assert(task->m_nWaitForAnimCounter == 11000);
        assert(task->m_bIsFinished);
        delete task;
    }
    ResetFakes();
    {
        Put<uint8>(g_block.b, 0x10, 0);
        timerTimeStep = -50.0f; // fcvtzu saturates to 0
        Task* task = new Task(true, Other(), Group());
        task->ManageAnim(Ped());
        assert(task->m_nWaitForAnimCounter == 0);
        assert(!task->m_bIsFinished);
        delete task;
    }
    ResetFakes();
    {
        Put<void*>(g_assocGroups, kGroup * 0x20, nullptr);
        timerTimeStep = 50.0f;
        Task* task = new Task(false, Other(), Group());
        task->m_nWaitForAnimCounter = 9001;
        // ProcessPed with no anim added yet still updates the
        // heading even though ManageAnim added nothing (quirk).
        Put<float>(g_ped.b, 0x6C8, 7.0f);
        assert(task->ProcessPed(Ped()) == false);
        assert(task->m_nWaitForAnimCounter == 10001);
        assert(task->m_bIsFinished);
        assert(Get<float>(g_ped.b, 0x6C8) != 7.0f);
        delete task;
    }
    ResetFakes();
    {
        Put<uint8>(g_block.b, 0x10, 0);
        Task* task = new Task(false, Other(), Group());
        task->m_bAnimAdded = true; // second anim still loading
        Put<float>(g_ped.b, 0x6C8, 7.0f);
        assert(task->ProcessPed(Ped()) == false);
        assert(Get<float>(g_ped.b, 0x6C8) == 7.0f); // just waits
        assert(g_setPedStateCalls == 1);
        delete task;
    }

    // ManageAnim victim second anim: blend 350 plus the
    // stealth-kill damage event posted to the event group.
    ResetFakes();
    {
        Task* task = new Task(false, Other(), Group());
        task->m_bAnimAdded = true;
        task->ManageAnim(Ped());
        assert(g_blends.size() == 1 && g_blends[0].anim == 350);
        assert(g_calcCtors.size() == 1);
        assert(g_calcCtors[0].inflictor == g_other.b);
        assert(Near(g_calcCtors[0].damage, 5555.55f));
        assert(g_calcCtors[0].weapon == 77);
        assert(g_calcCtors[0].hitZone == 3);
        assert(g_calcCtors[0].jumpedOut == false);
        assert(g_eventCtors.size() == 1);
        assert(g_eventCtors[0].inflictor == g_other.b);
        assert(g_eventCtors[0].time == 123456);
        assert(g_eventCtors[0].weapon == 77);
        assert(g_eventCtors[0].hitZone == 3);
        assert(g_eventCtors[0].hitDir == 0);
        assert(g_eventCtors[0].jumpedOut == false);
        assert(g_eventCtors[0].witnessed == true); // ped flag bit 8
        assert(g_affectsCalls == 1);
        assert(g_computes.size() == 1);
        assert(g_computes[0].self == g_calcCtors[0].self);
        assert(g_computes[0].ped == g_ped.b);
        assert(g_computes[0].response ==
               static_cast<char*>(g_eventCtors[0].self) + 0x40);
        assert(g_computes[0].speak == true);
        assert(g_adds.size() == 1);
        assert(g_adds[0].group == g_intel.b + 0xC8);
        assert(g_adds[0].event == g_eventCtors[0].self);
        assert(g_adds[0].flag == false);
        assert(g_adds[0].animGroup == kGroup);
        assert(g_adds[0].animId == 350);
        assert(g_adds[0].blendSpeed == 8.0f);
        assert(g_adds[0].playSpeed == 1.0f);
        assert(g_adds[0].flags2D == (0x10 | 4));
        // calc ctor, event ctor, compute, add, event dtor,
        // calc dtor (TERAMATI order).
        assert((g_order == std::vector<int>{1, 2, 3, 4, 5, 6}));
        assert(g_finishCalls.size() == 1);
        assert(task->m_bAnimAdded && task->m_pAnim == Anim());
        delete task;
    }
    // AffectsPed false: no compute/add, dtors still run; the
    // witnessed flag follows ped flags bit 8.
    ResetFakes();
    {
        Put<uint64>(g_ped.b, 0x584, 0);
        g_affects = false;
        Task* task = new Task(false, Other(), Group());
        task->m_bAnimAdded = true;
        task->ManageAnim(Ped());
        assert(g_eventCtors[0].witnessed == false);
        assert(g_computes.empty() && g_adds.empty());
        assert((g_order == std::vector<int>{1, 2, 5, 6}));
        delete task;
    }

    // Blend returning null: finish callback still registered
    // on the null association, animAdded still set (quirk).
    ResetFakes();
    {
        g_blendReturnsNull = true;
        Task* task = new Task(true, Other(), Group());
        assert(task->ProcessPed(Ped()) == false);
        assert(task->m_pAnim == nullptr && task->m_bAnimAdded);
        assert(g_finishCalls.size() == 1);
        assert(g_finishCalls[0].assoc == nullptr);
        Put<float>(g_ped.b, 0x6C8, 7.0f);
        assert(task->ProcessPed(Ped()) == false);
        assert(Get<float>(g_ped.b, 0x6C8) == 7.0f); // waits now
        delete task;
    }

    // FinishAnimStealthKillCB: (animId | 2) == 350 finishes.
    ResetFakes();
    {
        Task* task = new Task(false, Other(), Group());
        task->m_pAnim = Anim();
        Put<int16>(g_anim.b, 0x44, 349);
        Task::FinishAnimStealthKillCB(Anim(), task);
        assert(!task->m_bIsFinished && task->m_pAnim == nullptr);
        task->m_pAnim = Anim();
        Put<int16>(g_anim.b, 0x44, 348);
        Task::FinishAnimStealthKillCB(Anim(), task);
        assert(task->m_bIsFinished && task->m_pAnim == nullptr);
        task->m_bIsFinished = false;
        task->m_pAnim = Anim();
        Put<int16>(g_anim.b, 0x44, 347);
        Task::FinishAnimStealthKillCB(Anim(), task);
        assert(!task->m_bIsFinished && task->m_pAnim == nullptr);
        task->m_pAnim = Anim();
        Put<int16>(g_anim.b, 0x44, 350);
        Task::FinishAnimStealthKillCB(Anim(), task);
        assert(task->m_bIsFinished && task->m_pAnim == nullptr);
        delete task;
    }

    std::printf("test_task_simple_stealth_kill: all passed\n");
    return 0;
}
