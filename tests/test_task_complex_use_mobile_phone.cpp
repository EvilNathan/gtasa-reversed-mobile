// Host tests for CTaskComplexUseMobilePhone
// (source/game/Task/TaskComplexUseMobilePhone.cpp). Recording
// fakes for every external; stubs for already-reversed symbols
// are weak (attribute in front), base/unreversed ones are
// strong and live only here. No libc/libm/std:: stubs
// (malloc/free in Serialize are the real ones); the pause and
// stand-still vtables are weak externs in the .cpp and stay
// null here, so those vtable pointers read as 0x10. Reversed
// != verified: these tests pin the behaviour read from the
// disassembly, not device behaviour.
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "game/Task/TaskComplexUseMobilePhone.h"

#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            std::exit(1);                                               \
        }                                                               \
    } while (0)

namespace {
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

Raw g_ped, g_playerData, g_intel, g_clump, g_sub, g_event;
Raw g_assocIn, g_assocOut, g_foundTask;
void* g_subVtable[16];
void* g_eventVtable[8];
int g_subType = 1601, g_eventType = 0;
bool g_subAbort = true;
int g_subAbortCalls = 0, g_subAbortPriority = -1;
const void* g_subAbortEvent = nullptr;
int32 FakeSubType(const void*) { return g_subType; }
bool FakeSubAbort(const void*, void*, int32 priority,
                  const void* event) {
    ++g_subAbortCalls;
    g_subAbortPriority = priority;
    g_subAbortEvent = event;
    return g_subAbort;
}
int32 FakeEventType(const void*) { return g_eventType; }

// Fake own-vtable slots (Stop / CreateNext 202 / Serialize).
void* g_fakeVtable[16];
int g_ownType = 1600;
std::vector<int> g_ownTypeSeq;
int g_ownAbortCalls = 0, g_ownAbortPriority = -1;
const void* g_ownAbortEvent = nullptr;
void* g_ownAbortPed = nullptr;
int32 FakeOwnType(const void*) {
    if (!g_ownTypeSeq.empty()) {
        int t = g_ownTypeSeq.front();
        g_ownTypeSeq.erase(g_ownTypeSeq.begin());
        return t;
    }
    return g_ownType;
}
bool FakeOwnAbort(void*, void* ped, int32 priority,
                  const void* event) {
    ++g_ownAbortCalls;
    g_ownAbortPed = ped;
    g_ownAbortPriority = priority;
    g_ownAbortEvent = event;
    return true;
}
void* g_firstSentinel = nullptr;
int g_ownFirstCalls = 0;
void* FakeOwnFirst(void*, void*) {
    ++g_ownFirstCalls;
    return g_firstSentinel;
}

std::vector<std::size_t> g_allocSizes;
std::vector<std::string> g_log;
int g_baseCtor = 0, g_baseDtor = 0, g_deleteCalls = 0;
int g_simpleCtor = 0, g_simpleDtor = 0;
bool g_isPlayer = false;
std::vector<int> g_removeModel, g_addModel, g_setWeapon;
struct AnimCall {
    int group, anim, taskType;
    float blend;
    std::string name;
    bool flag;
};
std::vector<AnimCall> g_animCalls;
bool g_hasAssocIn = false, g_hasAssocOut = false;
std::vector<int> g_assocIds;
void* g_assocClump = nullptr;
bool g_hasFoundTask = false;
int g_findType = -1;
void* g_zeldaTask = nullptr;
void* g_zeldaPed = nullptr;
bool g_zeldaFlag = false;
int g_zeldaA0 = -1;
struct StandStillSeen {
    void* vtable;
    void* field10;
    uint16 field20;
    float field24;
    uint8 bytes16[8];
    void* ped;
};
StandStillSeen g_standStill;
int g_fenceCalls = 0;
std::vector<int> g_saved;
int g_errorExpected = -1, g_errorActual = -1;

void ResetFakes() {
    g_allocSizes.clear();
    g_log.clear();
    g_animCalls.clear();
    g_removeModel.clear();
    g_addModel.clear();
    g_setWeapon.clear();
    g_assocIds.clear();
    g_saved.clear();
    g_ownTypeSeq.clear();
    g_baseCtor = g_baseDtor = g_deleteCalls = 0;
    g_simpleCtor = g_simpleDtor = 0;
    g_subType = 1601;
    g_eventType = 0;
    g_subAbort = true;
    g_subAbortCalls = 0;
    g_subAbortPriority = -1;
    g_subAbortEvent = nullptr;
    g_ownType = 1600;
    g_ownAbortCalls = 0;
    g_ownAbortPriority = -1;
    g_ownAbortEvent = nullptr;
    g_ownAbortPed = nullptr;
    g_ownFirstCalls = 0;
    g_isPlayer = false;
    g_hasAssocIn = g_hasAssocOut = false;
    g_assocClump = nullptr;
    g_hasFoundTask = false;
    g_findType = -1;
    g_zeldaTask = g_zeldaPed = nullptr;
    g_zeldaFlag = false;
    g_zeldaA0 = -1;
    g_fenceCalls = 0;
    g_errorExpected = g_errorActual = -1;
    std::memset(&g_standStill, 0, sizeof(g_standStill));
    for (Raw* r : {&g_ped, &g_playerData, &g_intel, &g_clump,
                   &g_sub, &g_event, &g_assocIn, &g_assocOut,
                   &g_foundTask})
        std::memset(r->b, 0, sizeof(r->b));
    for (void*& s : g_subVtable)
        s = nullptr;
    g_subVtable[5] = reinterpret_cast<void*>(&FakeSubType);
    g_subVtable[7] = reinterpret_cast<void*>(&FakeSubAbort);
    Put<void*>(g_sub.b, 0, g_subVtable);
    for (void*& s : g_eventVtable)
        s = nullptr;
    g_eventVtable[2] = reinterpret_cast<void*>(&FakeEventType);
    Put<void*>(g_event.b, 0, g_eventVtable);
    Put<void*>(g_ped.b, 0x20, g_clump.b);
    Put<void*>(g_ped.b, 0x538, g_intel.b);
    Put<void*>(g_ped.b, 0x540, g_playerData.b);
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CEvent* Event() { return reinterpret_cast<CEvent*>(g_event.b); }
using Task = CTaskComplexUseMobilePhone;
void SetSub(Task* t) {
    t->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
}
void SetPhoneFlags() {
    Put<uint64>(g_ped.b, 0x584, ~uint64(0));
    Put<uint64>(g_ped.b, 0x58C, ~uint64(0));
}
bool PhoneFlagsCleared() {
    uint64 flags = Get<uint64>(g_ped.b, 0x58C);
    return !(flags & (uint64(1) << 22)) &&
           !(flags & (uint64(1) << 33)) &&
           Get<uint64>(g_ped.b, 0x584) == ~uint64(0);
}
// Copy the real vtable, patch slots, install; returns the
// original vptr to restore before delete.
void* InstallFakeVtable(Task* t) {
    void** orig = Get<void**>(t, 0);
    for (int i = 0; i < 16; ++i)
        g_fakeVtable[i] = i < 13 ? orig[i] : nullptr;
    g_fakeVtable[5] = reinterpret_cast<void*>(&FakeOwnType);
    g_fakeVtable[7] = reinterpret_cast<void*>(&FakeOwnAbort);
    g_fakeVtable[11] = reinterpret_cast<void*>(&FakeOwnFirst);
    Put<void*>(t, 0, g_fakeVtable);
    return orig;
}
void RestoreVtable(Task* t, void* orig) { Put<void*>(t, 0, orig); }
} // namespace

// --- data globals (strong, test-only) ---------------------------
int32 g_timeMs asm("_ZN6CTimer22m_snTimeInMillisecondsE") = 0;
char g_theCamera[64] asm("TheCamera");
uint8 g_useDataFence asm("UseDataFence") = 0;
char g_taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");

// --- weak stubs (already reversed) ------------------------------
__attribute__((weak)) void StubRemoveWeaponModel(void*, int32 model)
    asm("_ZN4CPed17RemoveWeaponModelEi");
__attribute__((weak)) void StubRemoveWeaponModel(void*,
                                                 int32 model) {
    g_removeModel.push_back(model);
    g_log.push_back("removeModel");
}
__attribute__((weak)) void StubSetCurrentWeapon(void*, int32 weapon)
    asm("_ZN4CPed16SetCurrentWeaponE11eWeaponType");
__attribute__((weak)) void StubSetCurrentWeapon(void*,
                                                int32 weapon) {
    g_setWeapon.push_back(weapon);
    g_log.push_back("setWeapon");
}
__attribute__((weak)) void StubAddWeaponModel(void*, int32 model)
    asm("_ZN4CPed14AddWeaponModelEi");
__attribute__((weak)) void StubAddWeaponModel(void*, int32 model) {
    g_addModel.push_back(model);
    g_log.push_back("addModel");
}
__attribute__((weak)) bool StubIsPlayer(const void*)
    asm("_ZNK4CPed8IsPlayerEv");
__attribute__((weak)) bool StubIsPlayer(const void*) {
    return g_isPlayer;
}
__attribute__((weak)) void StubClearWeaponTarget(void*)
    asm("_ZN10CPlayerPed17ClearWeaponTargetEv");
__attribute__((weak)) void StubClearWeaponTarget(void*) {
    g_log.push_back("clearTarget");
}
__attribute__((weak)) void StubClearPlayerWeaponMode(void* camera)
    asm("_ZN7CCamera21ClearPlayerWeaponModeEv");
__attribute__((weak)) void StubClearPlayerWeaponMode(void* camera) {
    CHECK(camera == g_theCamera);
    g_log.push_back("clearCameraMode");
}
__attribute__((weak)) void* StubGetAssociation(void* clump,
                                               uint32 animId)
    asm("_Z30RpAnimBlendClumpGetAssociationP7RpClumpj");
__attribute__((weak)) void* StubGetAssociation(void* clump,
                                               uint32 animId) {
    g_assocClump = clump;
    g_assocIds.push_back(static_cast<int>(animId));
    if (animId == 145)
        return g_hasAssocIn ? static_cast<void*>(g_assocIn.b)
                            : nullptr;
    return g_hasAssocOut ? static_cast<void*>(g_assocOut.b)
                         : nullptr;
}
__attribute__((weak)) void* StubFindTaskByType(const void* intel,
                                               int32 type)
    asm("_ZNK16CPedIntelligence14FindTaskByTypeEi");
__attribute__((weak)) void* StubFindTaskByType(const void* intel,
                                               int32 type) {
    CHECK(intel == g_intel.b);
    g_findType = type;
    return g_hasFoundTask ? static_cast<void*>(g_foundTask.b)
                          : nullptr;
}
__attribute__((weak)) void StubPlayerControlZelda(void* task,
                                                  void* ped,
                                                  bool flag)
    asm("_ZN23CTaskSimplePlayerOnFoot18PlayerControlZelda"
        "EP10CPlayerPedb");
__attribute__((weak)) void StubPlayerControlZelda(void* task,
                                                  void* ped,
                                                  bool flag) {
    g_zeldaTask = task;
    g_zeldaPed = ped;
    g_zeldaFlag = flag;
    g_zeldaA0 = Get<uint8>(g_playerData.b, 0xA0);
}
__attribute__((weak)) void StubSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
__attribute__((weak)) void StubSaveData(void* data, int32 size) {
    CHECK(size == 4);
    int value = *static_cast<int32*>(data);
    g_saved.push_back(value);
    g_log.push_back("save:" + std::to_string(value));
}

// --- strong stubs (base / not yet reversed) ---------------------
void* StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* StubTaskNew(std::size_t size) {
    g_allocSizes.push_back(size);
    void* p = std::malloc(size);
    std::memset(p, 0xAA, size);
    return p;
}
void StubTaskDelete(void* p) asm("_ZN5CTaskdlEPv");
void StubTaskDelete(void* p) {
    ++g_deleteCalls;
    std::free(p);
}
void StubTaskComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void StubTaskComplexCtor(void* self) {
    ++g_baseCtor;
    Put<void*>(self, 0x08, nullptr);
    Put<void*>(self, 0x10, nullptr);
}
void StubTaskComplexDtor(void*) asm("_ZN12CTaskComplexD2Ev");
void StubTaskComplexDtor(void*) { ++g_baseDtor; }
const void* StubGetSubTask(const void*)
    asm("_ZNK12CTaskComplex10GetSubTaskEv");
const void* StubGetSubTask(const void*) { return nullptr; }
bool StubIsSimple(const void*)
    asm("_ZNK12CTaskComplex12IsSimpleTaskEv");
bool StubIsSimple(const void*) { return false; }
void StubSetSubTask(void*, void*)
    asm("_ZN12CTaskComplex10SetSubTaskEP5CTask");
void StubSetSubTask(void*, void*) {}
void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
void StubTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void StubTaskSimpleCtor(void* self) {
    ++g_simpleCtor;
    Put<void*>(self, 0x08, nullptr);
}
void StubTaskSimpleDtor(void*) asm("_ZN11CTaskSimpleD2Ev");
void StubTaskSimpleDtor(void*) { ++g_simpleDtor; }
void StubRunAnim(void* self, int32 group, int32 anim, float blend,
                 int32 taskType, const char* name, bool flag)
    asm("_ZN18CTaskSimpleRunAnimC1E12AssocGroupId11AnimationId"
        "fiPKcb");
void StubRunAnim(void* self, int32 group, int32 anim, float blend,
                 int32 taskType, const char* name, bool flag) {
    (void)self;
    g_animCalls.push_back({group, anim, taskType, blend, name, flag});
}
bool StubStandStillProcessPed(void* task, void* ped)
    asm("_ZN21CTaskSimpleStandStill10ProcessPedEP4CPed");
bool StubStandStillProcessPed(void* task, void* ped) {
    g_standStill.vtable = Get<void*>(task, 0);
    g_standStill.field10 = Get<void*>(task, 0x10);
    g_standStill.field20 = Get<uint16>(task, 0x20);
    g_standStill.field24 = Get<float>(task, 0x24);
    std::memcpy(g_standStill.bytes16,
                static_cast<char*>(task) + 0x16, 8);
    g_standStill.ped = ped;
    g_log.push_back("standStill");
    return true;
}
void StubAddDataFence() asm("_Z12AddDataFencev");
void StubAddDataFence() {
    ++g_fenceCalls;
    g_log.push_back("fence");
}
void StubClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");
void StubClassSerializeError(int32 expected, int32 actual) {
    g_errorExpected = expected;
    g_errorActual = actual;
    g_log.push_back("error");
}

int main() {
    // ctor / dtor / clone / type, padding untouched
    ResetFakes();
    {
        alignas(8) char buf[0x30];
        std::memset(buf, 0xAA, sizeof(buf));
        Task* t = ::new (buf) Task(5000);
        CHECK(g_baseCtor == 1);
        CHECK(t->GetTaskType() == 1600);
        CHECK(t->m_iDuration == 5000);
        CHECK(t->m_timer.m_iStartTime == 0 &&
              t->m_timer.m_iDuration == 0 &&
              t->m_timer.m_bIsActive == 0 &&
              t->m_timer.m_bIsStopped == 0);
        CHECK(!t->m_bIsAborting && !t->m_bQuit);
        CHECK(Get<uint8>(buf, 0x26) == 0xAA &&
              Get<uint8>(buf, 0x2A) == 0xAA &&
              Get<uint8>(buf, 0x2F) == 0xAA);
        CTask* clone = t->Clone();
        CHECK(clone != t);
        CHECK(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x30);
        CHECK(static_cast<Task*>(clone)->m_iDuration == 5000);
        delete clone;
        CHECK(g_deleteCalls == 1);
        t->~Task();
        CHECK(g_baseDtor == 2);
    }

    // RemovePhoneModel
    ResetFakes();
    {
        Task t(100);
        Put<int32>(g_ped.b, 0x8D0, 42);
        Put<uint8>(g_playerData.b, 0xA1, 1);
        t.RemovePhoneModel(Ped());
        CHECK(g_removeModel == std::vector<int>{330});
        CHECK(g_setWeapon == std::vector<int>{42});
        CHECK(Get<int32>(g_ped.b, 0x8D0) == 55);
        CHECK(Get<uint8>(g_playerData.b, 0xA1) == 0);
        Put<void*>(g_ped.b, 0x540, nullptr);
        Put<int32>(g_ped.b, 0x8D0, 7);
        t.RemovePhoneModel(Ped());
        CHECK(g_setWeapon.back() == 7);
        CHECK(Get<int32>(g_ped.b, 0x8D0) == 55);
    }

    // MakeAbortable priority 2
    ResetFakes();
    g_timeMs = 1234;
    {
        Task t(9000);
        SetSub(&t);
        SetPhoneFlags();
        Put<int32>(g_ped.b, 0x8D0, 42);
        g_subAbort = false;
        CHECK(!t.MakeAbortable(Ped(), 2, Event()));
        CHECK(!PhoneFlagsCleared());
        CHECK(g_removeModel.empty());
        g_subAbort = true;
        CHECK(t.MakeAbortable(Ped(), 2, Event()));
        CHECK(g_subAbortPriority == 2 &&
              g_subAbortEvent == Event());
        CHECK(PhoneFlagsCleared());
        CHECK(g_removeModel == std::vector<int>{330});
        CHECK(Get<int32>(g_ped.b, 0x8D0) == 55);
        // stored already 55: no second removal
        SetPhoneFlags();
        CHECK(t.MakeAbortable(Ped(), 2, nullptr));
        CHECK(g_removeModel.size() == 1);
        CHECK(PhoneFlagsCleared());
    }

    // MakeAbortable other priorities
    ResetFakes();
    g_timeMs = 2000;
    {
        Task t(9000);
        SetSub(&t);
        SetPhoneFlags();
        g_subType = 202;
        t.m_bIsAborting = true;
        CHECK(t.MakeAbortable(Ped(), 0, Event()));
        CHECK(PhoneFlagsCleared());
        CHECK(t.m_bIsAborting); // untouched on this path
        CHECK(g_subAbortCalls == 0);

        // event 58 + player: immediate true, flags kept
        ResetFakes();
        SetSub(&t);
        SetPhoneFlags();
        t.m_bIsAborting = false;
        g_subType = 1601;
        g_eventType = 58;
        g_isPlayer = true;
        CHECK(t.MakeAbortable(Ped(), 1, Event()));
        CHECK(!PhoneFlagsCleared());
        CHECK(!t.m_bIsAborting);
        CHECK(t.m_timer.m_bIsActive == 0);

        // event 58 + non-player, subtask 1603: aborting set,
        // timer started (stopped byte kept), result passthrough
        g_isPlayer = false;
        g_subType = 1603;
        g_subAbort = false;
        t.m_timer.m_bIsStopped = 1;
        CHECK(!t.MakeAbortable(Ped(), 1, Event()));
        CHECK(t.m_bIsAborting);
        CHECK(t.m_timer.m_iStartTime == 2000 &&
              t.m_timer.m_iDuration == 9000 &&
              t.m_timer.m_bIsActive == 1 &&
              t.m_timer.m_bIsStopped == 1);
        CHECK(g_subAbortCalls == 1 && g_subAbortPriority == 1);

        // other event, subtask not 1603: false, no sub abort
        ResetFakes();
        SetSub(&t);
        t.m_bIsAborting = false;
        g_subType = 1601;
        g_eventType = 9;
        CHECK(!t.MakeAbortable(Ped(), 0, Event()));
        CHECK(t.m_bIsAborting);
        CHECK(g_subAbortCalls == 0);

        // null event: aborting not set
        t.m_bIsAborting = false;
        CHECK(!t.MakeAbortable(Ped(), 0, nullptr));
        CHECK(!t.m_bIsAborting);
    }

    // Stop: virtual MakeAbortable once
    ResetFakes();
    {
        Task t(100);
        void* orig = InstallFakeVtable(&t);
        t.Stop(Ped());
        CHECK(t.m_bQuit);
        CHECK(g_ownAbortCalls == 1 && g_ownAbortPed == Ped() &&
              g_ownAbortPriority == 0 && g_ownAbortEvent == nullptr);
        t.Stop(Ped());
        CHECK(g_ownAbortCalls == 1);
        RestoreVtable(&t, orig);
    }

    // CreateNextSubTask
    ResetFakes();
    g_timeMs = 3000;
    {
        Task t(7000);
        SetSub(&t);
        g_subType = 1602;
        CTask* next = t.CreateNextSubTask(Ped());
        CHECK(next != nullptr);
        CHECK(t.m_timer.m_iStartTime == 3000 &&
              t.m_timer.m_iDuration == 7000 &&
              t.m_timer.m_bIsActive == 1);
        CHECK(g_animCalls.size() == 1 &&
              g_animCalls[0].group == 0 &&
              g_animCalls[0].anim == 147 &&
              g_animCalls[0].taskType == 1601 &&
              g_animCalls[0].blend == 4.0f &&
              g_animCalls[0].name == "PhoneChat" &&
              !g_animCalls[0].flag);
        std::free(next);

        // negative duration: timer not started
        Task neg(-1);
        SetSub(&neg);
        next = neg.CreateNextSubTask(Ped());
        CHECK(neg.m_timer.m_bIsActive == 0);
        std::free(next);

        g_subType = 1601;
        next = t.CreateNextSubTask(Ped());
        CHECK(g_animCalls.back().anim == 146 &&
              g_animCalls.back().taskType == 1603 &&
              g_animCalls.back().name == "PhoneOut");
        std::free(next);

        // 202, not quitting: virtual CreateFirstSubTask
        g_subType = 202;
        t.m_bIsAborting = true;
        t.m_timer.m_bIsActive = 1;
        g_firstSentinel = reinterpret_cast<void*>(0x1234);
        void* orig = InstallFakeVtable(&t);
        CHECK(t.CreateNextSubTask(Ped()) ==
              reinterpret_cast<CTask*>(g_firstSentinel));
        CHECK(g_ownFirstCalls == 1);
        CHECK(!t.m_bIsAborting && t.m_timer.m_bIsActive == 0);
        RestoreVtable(&t, orig);

        // 202, quitting: nullptr + flags cleared
        SetPhoneFlags();
        t.m_bQuit = true;
        CHECK(t.CreateNextSubTask(Ped()) == nullptr);
        CHECK(PhoneFlagsCleared());
        t.m_bQuit = false;

        // 1603 aborting: inline pause 1000
        g_subType = 1603;
        t.m_bIsAborting = true;
        g_allocSizes.clear();
        next = t.CreateNextSubTask(Ped());
        CHECK(g_allocSizes == std::vector<std::size_t>{0x20});
        CHECK(Get<void*>(next, 0) ==
              reinterpret_cast<void*>(std::uintptr_t(0x10)));
        CHECK(Get<void*>(next, 0x10) == nullptr);
        CHECK(Get<uint16>(next, 0x18) == 0);
        CHECK(Get<uint8>(next, 0x1A) == 0xAA); // untouched
        CHECK(Get<int32>(next, 0x1C) == 1000);
        std::free(next);

        // 1603 not aborting / quitting: nullptr + flags cleared
        t.m_bIsAborting = false;
        SetPhoneFlags();
        CHECK(t.CreateNextSubTask(Ped()) == nullptr);
        CHECK(PhoneFlagsCleared());
        t.m_bIsAborting = true;
        t.m_bQuit = true;
        SetPhoneFlags();
        CHECK(t.CreateNextSubTask(Ped()) == nullptr);
        CHECK(PhoneFlagsCleared());
        t.m_bQuit = false;

        // unknown type: nullptr, flags kept
        g_subType = 999;
        SetPhoneFlags();
        CHECK(t.CreateNextSubTask(Ped()) == nullptr);
        CHECK(!PhoneFlagsCleared());
    }

    // CreateFirstSubTask, player with phone weapon stored
    ResetFakes();
    {
        Task t(100);
        g_isPlayer = true;
        Put<int32>(g_ped.b, 0x8D0, 55);
        Put<int8>(g_ped.b, 0x8DC, 2);
        Put<int32>(g_ped.b, 0x730 + 2 * 0x20, 77);
        CTask* first = t.CreateFirstSubTask(Ped());
        uint64 flags = Get<uint64>(g_ped.b, 0x58C);
        CHECK((flags & (uint64(1) << 22)) &&
              (flags & (uint64(1) << 33)));
        CHECK(Get<int32>(g_ped.b, 0x8D0) == 77);
        CHECK(g_setWeapon == std::vector<int>{0});
        CHECK(Get<uint8>(g_playerData.b, 0xA1) == 1);
        CHECK(g_log.size() == 4 && g_log[0] == "clearTarget" &&
              g_log[1] == "setWeapon" &&
              g_log[2] == "clearCameraMode" &&
              g_log[3] == "standStill");
        CHECK(g_standStill.vtable ==
              reinterpret_cast<void*>(std::uintptr_t(0x10)));
        CHECK(g_standStill.field10 == nullptr &&
              g_standStill.field20 == 0 &&
              g_standStill.field24 == 8.0f &&
              g_standStill.ped == Ped());
        for (uint8 byte : g_standStill.bytes16)
            CHECK(byte == 0);
        CHECK(g_simpleCtor == 1 && g_simpleDtor == 1);
        CHECK(g_animCalls.size() == 1 &&
              g_animCalls[0].anim == 145 &&
              g_animCalls[0].taskType == 1602 &&
              g_animCalls[0].name == "PhoneIn");
        std::free(first);

        // non-player, other weapon, no player data
        ResetFakes();
        Put<void*>(g_ped.b, 0x540, nullptr);
        Put<int32>(g_ped.b, 0x8D0, 42);
        first = t.CreateFirstSubTask(Ped());
        CHECK(g_log == std::vector<std::string>{"standStill"});
        CHECK(g_setWeapon.empty());
        CHECK(Get<int32>(g_ped.b, 0x8D0) == 42);
        std::free(first);
    }

    // ControlSubTask: pause subtask + player-data tail
    ResetFakes();
    {
        Task t(100);
        SetSub(&t);
        g_subType = 202;
        g_hasFoundTask = true;
        Put<float>(g_playerData.b, 0x24, -1.5f);
        CHECK(t.ControlSubTask(Ped()) ==
              reinterpret_cast<CTask*>(g_sub.b));
        CHECK(Get<uint8>(g_playerData.b, 0xA1) == 1);
        CHECK(g_findType == 0);
        CHECK(g_zeldaTask == g_foundTask.b &&
              g_zeldaPed == Ped() && g_zeldaFlag &&
              g_zeldaA0 == 1);
        CHECK(Get<float>(g_playerData.b, 0x24) == 0.0f);
        CHECK(Get<uint8>(g_playerData.b, 0xA0) == 0);
        CHECK(g_assocIds.empty()); // 202 short-circuits

        Put<void*>(g_ped.b, 0x540, nullptr);
        g_findType = -1;
        CHECK(t.ControlSubTask(Ped()) ==
              reinterpret_cast<CTask*>(g_sub.b));
        CHECK(g_findType == -1);
    }

    // ControlSubTask: PhoneIn association timing
    ResetFakes();
    {
        Task t(100);
        SetSub(&t);
        g_subType = 1602;
        g_hasAssocIn = true;
        Put<float>(g_assocIn.b, 0x38, 0.5f);
        t.ControlSubTask(Ped());
        CHECK(g_assocIds == std::vector<int>({145, 146}));
        CHECK(g_assocClump == g_clump.b);
        CHECK(g_addModel.empty());
        Put<float>(g_assocIn.b, 0x38, 0.85f);
        t.ControlSubTask(Ped());
        CHECK(g_addModel == std::vector<int>{330});
    }

    // ControlSubTask: PhoneOut association timing
    ResetFakes();
    {
        Task t(100);
        SetSub(&t);
        g_subType = 1603;
        g_hasAssocOut = true;
        Put<int32>(g_ped.b, 0x8D0, 42);
        Put<float>(g_assocOut.b, 0x38, 1.0f);
        Put<float>(g_assocOut.b, 0x40, 0.1f);
        t.ControlSubTask(Ped());
        CHECK(g_removeModel.empty());
        Put<float>(g_assocOut.b, 0x38, 2.0f); // diff 1.9 >= 1.566
        t.ControlSubTask(Ped());
        CHECK(g_removeModel.empty());
        Put<float>(g_assocOut.b, 0x38, 1.6f); // diff 1.5 < 1.566
        t.ControlSubTask(Ped());
        CHECK(g_removeModel == std::vector<int>{330});
        CHECK(g_setWeapon == std::vector<int>{42});
        CHECK(Get<int32>(g_ped.b, 0x8D0) == 55);
        CHECK(Get<uint8>(g_playerData.b, 0xA1) == 0);
    }

    // ControlSubTask: chat timer expiry
    ResetFakes();
    g_timeMs = 10000;
    {
        Task t(100);
        SetSub(&t);
        g_subType = 1601;
        // inactive timer
        CHECK(t.ControlSubTask(Ped()) ==
              reinterpret_cast<CTask*>(g_sub.b));
        CHECK(g_animCalls.empty());
        // active, not expired
        t.m_timer.m_bIsActive = 1;
        t.m_timer.m_iStartTime = 9000;
        t.m_timer.m_iDuration = 2000;
        CHECK(t.ControlSubTask(Ped()) ==
              reinterpret_cast<CTask*>(g_sub.b));
        // stopped: restart from now
        t.m_timer.m_bIsStopped = 1;
        t.m_timer.m_iStartTime = 0;
        CHECK(t.ControlSubTask(Ped()) ==
              reinterpret_cast<CTask*>(g_sub.b));
        CHECK(t.m_timer.m_bIsStopped == 0 &&
              t.m_timer.m_iStartTime == 10000);
        // expired exactly at end (unsigned <=)
        t.m_timer.m_iStartTime = 8000;
        CTask* result = t.ControlSubTask(Ped());
        CHECK(result != reinterpret_cast<CTask*>(g_sub.b));
        CHECK(g_animCalls.size() == 1 &&
              g_animCalls[0].anim == 146 &&
              g_animCalls[0].taskType == 1603 &&
              g_animCalls[0].name == "PhoneOut");
        std::free(result);
    }

    // Serialize
    ResetFakes();
    g_useDataFence = 1;
    {
        Task t(4321);
        t.Serialize();
        CHECK(g_saved == std::vector<int>({1600, 4321}));
        CHECK(g_log == std::vector<std::string>(
                           {"fence", "save:1600", "fence",
                            "save:4321"}));
        // wrong virtual type: third GetTaskType feeds the error
        ResetFakes();
        g_useDataFence = 0;
        g_ownTypeSeq = {999, 999, 777};
        void* orig = InstallFakeVtable(&t);
        t.Serialize();
        RestoreVtable(&t, orig);
        CHECK(g_saved == std::vector<int>{999});
        CHECK(g_errorExpected == 1600 && g_errorActual == 777);
        CHECK(g_fenceCalls == 0);
    }
    g_useDataFence = 0;

    std::printf("all CTaskComplexUseMobilePhone tests passed\n");
    return 0;
}
