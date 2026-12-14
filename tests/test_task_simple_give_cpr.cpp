// Host tests for CTaskSimpleGiveCPR
// (source/game/Task/TaskSimpleGiveCPR.cpp). Recording fakes for
// every external; stubs for already-reversed symbols are weak
// (attribute in front of the definition), the rest are strong
// and live only here. No libc/libm/std::/global new/delete or
// vtable/typeinfo stubs for this class; the base class typeinfo
// is provided like the other task tests.
// Reversed != verified: these tests pin the behaviour read
// from the disassembly, not device behaviour.
#undef NDEBUG // asserts carry side effects; suite builds Release
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>
#include <string>
#include <vector>

#include "game/Task/TaskSimpleGiveCPR.h"

namespace {
std::string g_log;
int g_blendCalls = 0;
int32 g_lastBlendGroup = -1;
int32 g_lastBlendId = -1;
float g_lastBlendDelta = 0.0f;
void* g_lastClump = nullptr;
int g_finishCb = 0;
void* g_lastFinishAnim = nullptr;
void* g_lastFinishFn = nullptr;
void* g_lastFinishData = nullptr;
int g_interestingCalls = 0;
void* g_lastInterestingSelf = nullptr;
int32 g_lastInterestingType = -1;
void* g_lastInterestingEntity = nullptr;
int g_revivedCtor = 0;
int g_revivedDtor = 0;
int g_eventAdd = 0;
void* g_lastEventGroup = nullptr;
bool g_lastEventAddFlag = true;
int g_eventTypeCalls = 0;
int32 g_eventType = 0;
int g_fenceCalls = 0;
std::vector<int32> g_saved;
std::vector<int32> g_saveSizes;
std::vector<int32> g_loadQueue;
std::vector<int32> g_loadSizes;
std::vector<int> g_loadFenceSeen;
int g_serializeErrorCalls = 0;
int32 g_lastErrorExpected = -1;
int32 g_lastErrorActual = -1;
int g_getPedCalls = 0;
int32 g_lastGetPedRef = -2;
void* g_getPedResult = nullptr;
int g_getPedRefCalls = 0;
void* g_lastGetPedRefPed = nullptr;
int32 g_getPedRefResult = 0;
int g_taskNewCalls = 0;
std::size_t g_lastTaskNewSize = 0;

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

Raw g_anims[64];
int g_animCount = 0;
void* NewAnim() {
    Raw& anim = g_anims[g_animCount++ % 64];
    std::memset(anim.b, 0, sizeof(anim.b));
    Put<float>(anim.b, 0x34, 0.0f); // blend delta
    return anim.b;
}
Raw g_intelligence;
Raw g_clump;
void MakePed(Raw& ped, float health = 100.0f) {
    std::memset(ped.b, 0, sizeof(ped.b));
    Put<void*>(ped.b, 0x20, g_clump.b);
    Put<void*>(ped.b, 0x538, g_intelligence.b);
    Put<float>(ped.b, 0x6AC, health);
}
void* g_eventVtable[8] = {};
int32 EventType(const void*) {
    ++g_eventTypeCalls;
    return g_eventType;
}
Raw g_event;
const CEvent* MakeEvent(int32 type) {
    std::memset(g_event.b, 0, sizeof(g_event.b));
    g_eventVtable[2] = reinterpret_cast<void*>(&EventType);
    Put<void*>(g_event.b, 0, g_eventVtable);
    g_eventType = type;
    return reinterpret_cast<const CEvent*>(g_event.b);
}
Raw g_accidentRaw;
CAccident* MakeAccident(CPed* injured, uint8 beingDealt = 0,
                        uint8 healed = 0) {
    std::memset(g_accidentRaw.b, 0, sizeof(g_accidentRaw.b));
    Put<CPed*>(g_accidentRaw.b, 0x00, injured);
    Put<uint8>(g_accidentRaw.b, 0x08, beingDealt);
    Put<uint8>(g_accidentRaw.b, 0x09, healed);
    return reinterpret_cast<CAccident*>(g_accidentRaw.b);
}
uint8 AccidentByte(int offset) {
    return Get<uint8>(g_accidentRaw.b, offset);
}
void ResetCounts() {
    g_log.clear();
    g_blendCalls = g_finishCb = g_interestingCalls = 0;
    g_revivedCtor = g_revivedDtor = g_eventAdd = 0;
    g_eventTypeCalls = g_fenceCalls = 0;
    g_saved.clear();
    g_saveSizes.clear();
    g_loadQueue.clear();
    g_loadSizes.clear();
    g_loadFenceSeen.clear();
    g_serializeErrorCalls = g_getPedCalls = g_getPedRefCalls = 0;
    g_taskNewCalls = 0;
}
uint8 FlagsByte(const CTaskSimpleGiveCPR& task) {
    return Get<uint8>(&task, 0x10);
}
void SetFlagsByte(CTaskSimpleGiveCPR& task, uint8 value) {
    Put<uint8>(&task, 0x10, value);
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
uint8 useDataFenceStub asm("UseDataFence") = 0;
char gInterestingEventsStub[64] asm("g_InterestingEvents");
char taskSimpleTypeInfo[32] asm("_ZTI11CTaskSimple");
} // extern "C"

// --- strong stubs (not reversed yet) ----------------------------
extern "C" {
void StubTaskSimpleCtor(void*) asm("_ZN11CTaskSimpleC2Ev");
void StubTaskSimpleCtor(void*) {}
void StubTaskSimpleDtor(void*) asm("_ZN11CTaskSimpleD2Ev");
void StubTaskSimpleDtor(void*) {}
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
void* StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* StubTaskNew(std::size_t size) {
    ++g_taskNewCalls;
    g_lastTaskNewSize = size;
    return std::malloc(size);
}
void StubTaskDelete(void* p) asm("_ZN5CTaskdlEPv");
void StubTaskDelete(void* p) { std::free(p); }
void StubDefaultCb(void*, void*)
    asm("_ZN20CDefaultAnimCallback13DefaultAnimCBEP21CAnimBlendAssociationPv");
void StubDefaultCb(void*, void*) { g_log += 'D'; }
void StubInterestingAdd(void* self, int32 type, void* entity)
    asm("_ZN18CInterestingEvents3AddENS_5ETypeEP7CEntity");
void StubInterestingAdd(void* self, int32 type, void* entity) {
    ++g_interestingCalls;
    g_lastInterestingSelf = self;
    g_lastInterestingType = type;
    g_lastInterestingEntity = entity;
    g_log += 'I';
}
void StubRevivedCtor(void*) asm("_ZN13CEventRevivedC1Ev");
void StubRevivedCtor(void*) {
    ++g_revivedCtor;
    g_log += 'E';
}
void StubRevivedDtor(void*) asm("_ZN13CEventRevivedD1Ev");
void StubRevivedDtor(void*) {
    ++g_revivedDtor;
    g_log += 'e';
}
void StubAddDataFence() asm("_Z12AddDataFencev");
void StubAddDataFence() {
    ++g_fenceCalls;
    g_log += 'f';
}
void StubSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");
void StubSerializeError(int32 expected, int32 actual) {
    ++g_serializeErrorCalls;
    g_lastErrorExpected = expected;
    g_lastErrorActual = actual;
    g_log += 'X';
}
int32 StubGetPedRef(void* ped) asm("_Z14GettPoolPedRefP4CPed");
int32 StubGetPedRef(void* ped) {
    ++g_getPedRefCalls;
    g_lastGetPedRefPed = ped;
    g_log += 'R';
    return g_getPedRefResult;
}
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void StubSetFinishCb(void* anim, void* fn,
                                           void* data)
    asm("_ZN21CAnimBlendAssociation17SetFinishCallbackEPFvPS_PvES1_");
__attribute__((weak)) void StubSetFinishCb(void* anim, void* fn,
                                           void* data) {
    ++g_finishCb;
    g_lastFinishAnim = anim;
    g_lastFinishFn = fn;
    g_lastFinishData = data;
    g_log += 'F';
}
__attribute__((weak)) void* StubBlend(void* clump, int32 group,
                                      int32 id, float delta)
    asm("_ZN12CAnimManager14BlendAnimationEP7RpClump12AssocGroupId11AnimationIdf");
__attribute__((weak)) void* StubBlend(void* clump, int32 group,
                                      int32 id, float delta) {
    ++g_blendCalls;
    g_lastClump = clump;
    g_lastBlendGroup = group;
    g_lastBlendId = id;
    g_lastBlendDelta = delta;
    g_log += 'B';
    return NewAnim();
}
__attribute__((weak)) void StubEventGroupAdd(void* group, void*,
                                             bool flag)
    asm("_ZN11CEventGroup3AddER6CEventb");
__attribute__((weak)) void StubEventGroupAdd(void* group, void*,
                                             bool flag) {
    ++g_eventAdd;
    g_lastEventGroup = group;
    g_lastEventAddFlag = flag;
    g_log += 'G';
}
__attribute__((weak)) void StubSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
__attribute__((weak)) void StubSaveData(void* data, int32 size) {
    g_saveSizes.push_back(size);
    g_saved.push_back(*static_cast<int32*>(data));
    g_log += 'S';
}
__attribute__((weak)) void StubLoadData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
__attribute__((weak)) void StubLoadData(void* data, int32 size) {
    g_loadSizes.push_back(size);
    g_loadFenceSeen.push_back(useDataFenceStub);
    int32 value = g_loadQueue.empty() ? 0 : g_loadQueue.front();
    if (!g_loadQueue.empty())
        g_loadQueue.erase(g_loadQueue.begin());
    std::memcpy(data, &value,
                size < 4 ? static_cast<std::size_t>(size) : 4);
    g_log += 'L';
}
__attribute__((weak)) void* StubGetPed(int32 ref)
    asm("_ZN6CPools6GetPedEi");
__attribute__((weak)) void* StubGetPed(int32 ref) {
    ++g_getPedCalls;
    g_lastGetPedRef = ref;
    g_log += 'P';
    return g_getPedResult;
}
} // extern "C"

namespace {
// Serialize error path needs a GetTaskType that is not 102.
struct WrongTypeTask : CTaskSimpleGiveCPR {
    explicit WrongTypeTask(CAccident* accident)
        : CTaskSimpleGiveCPR(accident) {}
    int32 GetTaskType() const override {
        ++calls;
        return 999;
    }
    mutable int calls = 0;
};
} // namespace

int main() {
    Raw medic, injured;
    MakePed(medic, 80.0f);
    MakePed(injured, 0.0f);
    CPed* medicPed = reinterpret_cast<CPed*>(medic.b);
    CPed* injuredPed = reinterpret_cast<CPed*>(injured.b);

    // Ctor / GetTaskType.
    ResetCounts();
    CAccident* accident = MakeAccident(injuredPed, 1, 0);
    CTaskSimpleGiveCPR task(accident);
    assert(task.m_pAccident == accident);
    assert(!task.m_pAnim);
    assert(task.m_bFirstTime && !task.m_bIsFinished);
    assert(task.GetTaskType() == 102);
    assert(g_log.empty());

    // Ctor on poisoned memory: only bits 0-1 of 0x10 change
    // (0xFF -> 0xFD), health and padding untouched (quirk).
    {
        alignas(8) char buf[sizeof(CTaskSimpleGiveCPR)];
        std::memset(buf, 0xFF, sizeof(buf));
        auto* placed =
            ::new (buf) CTaskSimpleGiveCPR(accident);
        assert(FlagsByte(*placed) == 0xFD);
        assert(Get<uint32>(buf, 0x28) == 0xFFFFFFFFu);
        assert(Get<uint8>(buf, 0x11) == 0xFF);
        assert(Get<uint8>(buf, 0x2C) == 0xFF);
        placed->m_pAnim = nullptr; // poisoned; keep dtor quiet
        placed->~CTaskSimpleGiveCPR();
    }

    // Clone: fresh ctor, same accident, flags/anim not copied.
    SetFlagsByte(task, 0x02);
    task.m_pAnim =
        reinterpret_cast<CAnimBlendAssociation*>(NewAnim());
    task.m_nMedicInitialHealth = 55.0f;
    CTask* clone = task.Clone();
    auto* cloneTask = static_cast<CTaskSimpleGiveCPR*>(clone);
    assert(cloneTask->m_pAccident == accident);
    assert(!cloneTask->m_pAnim);
    assert(cloneTask->m_bFirstTime && !cloneTask->m_bIsFinished);
    assert(cloneTask->GetTaskType() == 102);
    delete clone;
    task.m_pAnim = nullptr;

    // StartAnim: group 46 / anim 260 / delta 4, finish callback
    // is FinishGiveCPRAnimCB with this; overwrites m_pAnim.
    MakePed(medic, 80.0f);
    ResetCounts();
    CTaskSimpleGiveCPR animTask(MakeAccident(injuredPed));
    animTask.StartAnim(medicPed);
    assert(g_log == "BF");
    assert(g_blendCalls == 1 && g_lastClump == g_clump.b);
    assert(g_lastBlendGroup == 46 && g_lastBlendId == 260);
    assert(g_lastBlendDelta == 4.0f);
    assert(animTask.m_pAnim);
    assert(g_lastFinishAnim == animTask.m_pAnim);
    assert(g_lastFinishFn ==
           reinterpret_cast<void*>(
               &CTaskSimpleGiveCPR::FinishGiveCPRAnimCB));
    assert(g_lastFinishData == &animTask);
    void* firstAnim = animTask.m_pAnim;
    animTask.StartAnim(medicPed);
    assert(g_blendCalls == 2 && animTask.m_pAnim != firstAnim);

    // FinishGiveCPRAnimCB: nulls anim, sets finished, upper
    // flag bits survive; anim argument is not dereferenced.
    SetFlagsByte(animTask, 0xA1);
    CTaskSimpleGiveCPR::FinishGiveCPRAnimCB(nullptr, &animTask);
    assert(!animTask.m_pAnim && animTask.m_bIsFinished);
    assert(FlagsByte(animTask) == 0xA3);

    // Dtor resets finish callback to default only with an anim;
    // accident is left alone.
    ResetCounts();
    {
        CTaskSimpleGiveCPR scoped(MakeAccident(injuredPed, 1, 0));
        scoped.m_pAnim =
            reinterpret_cast<CAnimBlendAssociation*>(NewAnim());
    }
    assert(g_finishCb == 1 && g_log == "F");
    assert(g_lastFinishFn ==
           reinterpret_cast<void*>(&StubDefaultCb));
    assert(g_lastFinishData == nullptr);
    assert(AccidentByte(0x08) == 1 && AccidentByte(0x09) == 0);
    ResetCounts();
    {
        CTaskSimpleGiveCPR scoped(MakeAccident(injuredPed));
    }
    assert(g_finishCb == 0 && g_log.empty());

    // ProcessPed first call: stores medic health, clears
    // firstTime, starts anim, returns false. Second call with
    // anim running does nothing.
    MakePed(medic, 73.5f);
    MakePed(injured, 0.0f);
    ResetCounts();
    CTaskSimpleGiveCPR procTask(MakeAccident(injuredPed));
    assert(!procTask.ProcessPed(medicPed));
    assert(g_log == "BF");
    assert(!procTask.m_bFirstTime && !procTask.m_bIsFinished);
    assert(procTask.m_nMedicInitialHealth == 73.5f);
    assert(procTask.m_pAnim);
    ResetCounts();
    MakePed(medic, 10.0f); // health change is not re-stored
    assert(!procTask.ProcessPed(medicPed));
    assert(g_log.empty());
    assert(procTask.m_nMedicInitialHealth == 73.5f);

    // ProcessPed finished: revives and returns true. Order:
    // interesting-events add, event ctor, group add, dtor.
    CTaskSimpleGiveCPR::FinishGiveCPRAnimCB(procTask.m_pAnim,
                                            &procTask);
    ResetCounts();
    assert(procTask.ProcessPed(medicPed));
    assert(g_log == "IEGe");
    assert(AccidentByte(0x09) == 1); // healed
    assert(g_interestingCalls == 1);
    assert(g_lastInterestingSelf == gInterestingEventsStub);
    assert(g_lastInterestingType == 11);
    assert(g_lastInterestingEntity == injuredPed);
    assert(g_eventAdd == 1 && !g_lastEventAddFlag);
    assert(g_lastEventGroup ==
           static_cast<char*>(g_intelligence.b) + 0xC8);

    // FirstTime and finished together: health stored first,
    // then revive, returns true, no anim started.
    MakePed(medic, 66.0f);
    MakePed(injured, 0.0f);
    ResetCounts();
    CTaskSimpleGiveCPR bothTask(MakeAccident(injuredPed));
    SetFlagsByte(bothTask, 0x03);
    assert(bothTask.ProcessPed(medicPed));
    assert(g_log == "IEGe" && g_blendCalls == 0);
    assert(bothTask.m_nMedicInitialHealth == 66.0f);
    assert(!bothTask.m_bFirstTime && bothTask.m_bIsFinished);

    // ReviveDeadPed: ped argument ignored (nullptr fine).
    MakePed(injured, 0.0f);
    ResetCounts();
    CTaskSimpleGiveCPR reviveTask(MakeAccident(injuredPed));
    reviveTask.ReviveDeadPed(nullptr);
    assert(g_log == "IEGe" && AccidentByte(0x09) == 1);

    // No injured ped: nothing happens, healed stays clear.
    ResetCounts();
    CTaskSimpleGiveCPR noInjuredTask(MakeAccident(nullptr));
    noInjuredTask.ReviveDeadPed(medicPed);
    assert(g_log.empty() && AccidentByte(0x09) == 0);
    SetFlagsByte(noInjuredTask, 0x02);
    assert(noInjuredTask.ProcessPed(medicPed)); // still true
    assert(g_log.empty());

    // Injured flag byte 0x585 bit 7: healed is set, then the
    // revive stops before interesting-events / event.
    MakePed(injured, 0.0f);
    Put<uint8>(injured.b, 0x585, 0x80);
    ResetCounts();
    CTaskSimpleGiveCPR gatedTask(MakeAccident(injuredPed));
    gatedTask.ReviveDeadPed(medicPed);
    assert(g_log.empty() && AccidentByte(0x09) == 1);
    assert(g_interestingCalls == 0 && g_revivedCtor == 0);

    // MakeAbortable priority 2: aborts without touching the
    // event; anim callback reset, blend delta -1000, anim
    // nulled, in that order (callback before delta store is
    // only observable via the log/values here).
    MakePed(medic, 80.0f);
    ResetCounts();
    CTaskSimpleGiveCPR abortTask(MakeAccident(injuredPed));
    abortTask.m_pAnim =
        reinterpret_cast<CAnimBlendAssociation*>(NewAnim());
    void* abortAnim = abortTask.m_pAnim;
    assert(abortTask.MakeAbortable(medicPed, 2, nullptr));
    assert(g_log == "F" && g_eventTypeCalls == 0);
    assert(g_lastFinishAnim == abortAnim);
    assert(g_lastFinishFn ==
           reinterpret_cast<void*>(&StubDefaultCb));
    assert(g_lastFinishData == nullptr);
    assert(Get<float>(abortAnim, 0x34) == -1000.0f);
    assert(!abortTask.m_pAnim);
    // Priority 2 with no anim still aborts.
    ResetCounts();
    assert(abortTask.MakeAbortable(medicPed, 2, nullptr));
    assert(g_log.empty());

    // Abort event types, each re-queried until the match:
    // position in {10,52,58,66,64,41,73} = call count.
    const int32 abortTypes[] = {10, 52, 58, 66, 64, 41, 73};
    for (int i = 0; i < 7; ++i) {
        MakePed(medic, 80.0f);
        ResetCounts();
        CTaskSimpleGiveCPR t(MakeAccident(injuredPed));
        t.m_pAnim =
            reinterpret_cast<CAnimBlendAssociation*>(NewAnim());
        void* anim = t.m_pAnim;
        assert(t.MakeAbortable(medicPed, 1,
                               MakeEvent(abortTypes[i])));
        assert(g_eventTypeCalls == i + 1);
        assert(g_log == "F");
        assert(Get<float>(anim, 0x34) == -1000.0f);
        assert(!t.m_pAnim);
    }

    // Other event type, healthy medic: no abort, 8 type calls
    // (7 listed + the type-9 check).
    MakePed(medic, 80.0f);
    ResetCounts();
    CTaskSimpleGiveCPR calmTask(MakeAccident(injuredPed));
    calmTask.m_nMedicInitialHealth = 80.0f;
    assert(!calmTask.MakeAbortable(medicPed, 1, MakeEvent(1)));
    assert(g_eventTypeCalls == 8 && g_log.empty());

    // Type 9: health <= 10 aborts; drop >= 40 from initial
    // aborts; smaller drop does not.
    MakePed(medic, 10.0f);
    ResetCounts();
    assert(calmTask.MakeAbortable(medicPed, 1, MakeEvent(9)));
    MakePed(medic, 40.0f); // 80 - 40 = 40, boundary aborts
    ResetCounts();
    assert(calmTask.MakeAbortable(medicPed, 1, MakeEvent(9)));
    MakePed(medic, 40.5f);
    ResetCounts();
    assert(!calmTask.MakeAbortable(medicPed, 1, MakeEvent(9)));
    assert(g_eventTypeCalls == 8);

    // Health <= 0 aborts for any other event type too.
    MakePed(medic, 0.0f);
    ResetCounts();
    assert(calmTask.MakeAbortable(medicPed, 1, MakeEvent(1)));
    MakePed(medic, -5.0f);
    ResetCounts();
    assert(calmTask.MakeAbortable(medicPed, 0, MakeEvent(1)));

    // NaN health aborts (fcmp + b.le unordered, quirk).
    MakePed(medic, std::nanf(""));
    ResetCounts();
    assert(calmTask.MakeAbortable(medicPed, 1, MakeEvent(1)));
    ResetCounts();
    assert(calmTask.MakeAbortable(medicPed, 1, MakeEvent(9)));

    // Serialize: type then injured ped ref.
    MakePed(injured, 0.0f);
    ResetCounts();
    useDataFenceStub = 0;
    g_getPedRefResult = 4242;
    CTaskSimpleGiveCPR serTask(MakeAccident(injuredPed));
    serTask.Serialize();
    assert(g_log == "SRS");
    assert((g_saved == std::vector<int32>{102, 4242}));
    assert((g_saveSizes == std::vector<int32>{4, 4}));
    assert(g_getPedRefCalls == 1);
    assert(g_lastGetPedRefPed == injuredPed);
    assert(g_fenceCalls == 0);

    // Serialize with no injured ped saves -1, no ref lookup;
    // fence adds before each save when enabled.
    ResetCounts();
    useDataFenceStub = 1;
    CTaskSimpleGiveCPR serNullTask(MakeAccident(nullptr));
    serNullTask.Serialize();
    assert(g_log == "fSfS");
    assert((g_saved == std::vector<int32>{102, -1}));
    assert(g_getPedRefCalls == 0 && g_fenceCalls == 2);
    useDataFenceStub = 0;

    // Serialize wrong type: saves the type, reports the error,
    // saves nothing else; GetTaskType called 3 times.
    ResetCounts();
    WrongTypeTask wrongTask(MakeAccident(injuredPed));
    wrongTask.Serialize();
    assert(g_log == "SX");
    assert((g_saved == std::vector<int32>{999}));
    assert(g_serializeErrorCalls == 1);
    assert(g_lastErrorExpected == 102 && g_lastErrorActual == 999);
    assert(wrongTask.calls == 3);

    // CreateTask with a ped ref: loads ref, resolves ped,
    // allocates task (0x30 via CTask::operator new) and a fresh
    // accident with both bools clear.
    MakePed(injured, 0.0f);
    ResetCounts();
    useDataFenceStub = 0;
    g_loadQueue = {777};
    g_getPedResult = injuredPed;
    CTask* created = CTaskSimpleGiveCPR::CreateTask();
    assert(g_log == "LP");
    assert((g_loadSizes == std::vector<int32>{4}));
    assert(g_getPedCalls == 1 && g_lastGetPedRef == 777);
    assert(g_taskNewCalls == 1 && g_lastTaskNewSize == 0x30);
    auto* createdTask = static_cast<CTaskSimpleGiveCPR*>(created);
    assert(createdTask->GetTaskType() == 102);
    assert(createdTask->m_bFirstTime &&
           !createdTask->m_bIsFinished);
    assert(!createdTask->m_pAnim);
    assert(createdTask->m_pAccident);
    assert(Get<CPed*>(createdTask->m_pAccident, 0x00) ==
           injuredPed);
    assert(Get<uint16>(createdTask->m_pAccident, 0x08) == 0);
    void* createdAccident = createdTask->m_pAccident;
    delete created;
    std::free(createdAccident); // dtor does not delete it

    // CreateTask with ref -1: no ped lookup, injured null.
    // Fence: 2-byte fence load first with UseDataFence cleared
    // during it and restored after.
    ResetCounts();
    useDataFenceStub = 1;
    g_loadQueue = {0x1234, -1};
    created = CTaskSimpleGiveCPR::CreateTask();
    assert(g_log == "LL");
    assert((g_loadSizes == std::vector<int32>{2, 4}));
    assert((g_loadFenceSeen == std::vector<int>{0, 1}));
    assert(useDataFenceStub == 1);
    assert(g_getPedCalls == 0);
    createdTask = static_cast<CTaskSimpleGiveCPR*>(created);
    assert(createdTask->m_pAccident);
    assert(Get<CPed*>(createdTask->m_pAccident, 0x00) == nullptr);
    assert(Get<uint16>(createdTask->m_pAccident, 0x08) == 0);
    createdAccident = createdTask->m_pAccident;
    delete created;
    std::free(createdAccident);
    useDataFenceStub = 0;

    std::printf("test_task_simple_give_cpr OK\n");
    return 0;
}
