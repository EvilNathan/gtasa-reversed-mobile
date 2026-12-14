// Host tests for CTaskSimpleChoking
// (source/game/Task/TaskSimpleChoking.cpp). Recording fakes
// for every external; stubs for already-reversed symbols are
// weak (attribute in front of the definition), the rest are
// strong and live only here. No libc/libm/std::/global
// new/delete or vtable/typeinfo stubs for this class; the
// base class typeinfo is provided like the other task tests.
// rand() is the real libc one, seeded per case so the exact
// duration/speed formulas are pinned.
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

#include "game/Task/TaskSimpleChoking.h"

namespace {
std::string g_log;
int g_registerCalls = 0;
void* g_lastRegisterEntity = nullptr;
void** g_lastRegisterRef = nullptr;
int g_cleanupCalls = 0;
void* g_lastCleanupEntity = nullptr;
void** g_lastCleanupRef = nullptr;
bool g_isPlayer = false;
int g_sayCalls = 0;
void* g_lastSayPed = nullptr;
uint16 g_lastSayEvent = 0;
uint32 g_lastSayArg = 0;
float g_lastSayVolume = 0.0f;
int g_blendCalls = 0;
void* g_lastClump = nullptr;
int32 g_lastBlendGroup = -1;
int32 g_lastBlendId = -1;
float g_lastBlendDelta = 0.0f;
int g_finishCb = 0;
void* g_lastFinishAnim = nullptr;
void* g_lastFinishFn = nullptr;
void* g_lastFinishData = nullptr;
int g_eventPriorityCalls = 0;
int32 g_eventPriority = 0;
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
void* NewAnim(int32 id = 21) {
    Raw& anim = g_anims[g_animCount++ % 64];
    std::memset(anim.b, 0, sizeof(anim.b));
    Put<uint16>(anim.b, 0x44, static_cast<uint16>(id));
    return anim.b;
}
Raw g_clump;
Raw g_pedMatrix;
Raw g_attackerMatrix;
void MakePed(Raw& ped, Raw& matrix, float x, float y, float z,
             float fx = 1.0f, float fy = 0.0f, float fz = 0.0f) {
    std::memset(ped.b, 0, sizeof(ped.b));
    std::memset(matrix.b, 0, sizeof(matrix.b));
    Put<void*>(ped.b, 0x18, matrix.b);
    Put<void*>(ped.b, 0x20, g_clump.b);
    Put<float>(matrix.b, 0x10, fx);
    Put<float>(matrix.b, 0x14, fy);
    Put<float>(matrix.b, 0x18, fz);
    Put<float>(matrix.b, 0x30, x);
    Put<float>(matrix.b, 0x34, y);
    Put<float>(matrix.b, 0x38, z);
    Put<float>(ped.b, 0x6C8, -123.0f); // desired heading
}
void* g_eventVtable[8] = {};
int32 EventPriority(const void*) {
    ++g_eventPriorityCalls;
    return g_eventPriority;
}
Raw g_event;
const CEvent* MakeEvent(int32 priority) {
    std::memset(g_event.b, 0, sizeof(g_event.b));
    g_eventVtable[3] = reinterpret_cast<void*>(&EventPriority);
    Put<void*>(g_event.b, 0, g_eventVtable);
    g_eventPriority = priority;
    return reinterpret_cast<const CEvent*>(g_event.b);
}
void ResetCounts() {
    g_log.clear();
    g_registerCalls = g_cleanupCalls = g_sayCalls = 0;
    g_blendCalls = g_finishCb = g_eventPriorityCalls = 0;
    g_fenceCalls = g_serializeErrorCalls = 0;
    g_getPedCalls = g_getPedRefCalls = g_taskNewCalls = 0;
    g_saved.clear();
    g_saveSizes.clear();
    g_loadQueue.clear();
    g_loadSizes.clear();
    g_loadFenceSeen.clear();
    // g_isPlayer deliberately not reset: callers set it.
}
// Expected values from the real rand() sequence at a seed;
// callers re-seed with the same seed before the code under
// test so it draws the identical sequence.
uint32 ExpectedDuration(int drawsToSkip, float scale,
                        uint32 base) {
    uint32 result = 0;
    for (int i = 0; i <= drawsToSkip; ++i) {
        float value = static_cast<float>(std::rand() & 0xFFFF);
        value = value * 1.52587890625e-05f;
        value = value * scale;
        result = static_cast<uint32>(static_cast<int32>(value)) +
                 base;
    }
    return result;
}
float ExpectedSpeed(int drawsToSkip, float base, float span) {
    float result = 0.0f;
    for (int i = 0; i <= drawsToSkip; ++i)
        result = base + span * (static_cast<float>(std::rand()) *
                                4.656612873077393e-10f);
    return result;
}
bool Near(float a, float b) { return std::fabs(a - b) < 1e-5f; }
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
uint8 useDataFenceStub asm("UseDataFence") = 0;
__attribute__((weak)) uint32 timerMsStub
    asm("_ZN6CTimer22m_snTimeInMillisecondsE") = 0;
__attribute__((weak)) float timerStepStub
    asm("_ZN6CTimer12ms_fTimeStepE") = 0.0f;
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
__attribute__((weak)) void StubRegister(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
__attribute__((weak)) void StubRegister(void* entity, void** ref) {
    ++g_registerCalls;
    g_lastRegisterEntity = entity;
    g_lastRegisterRef = ref;
    g_log += 'r';
}
__attribute__((weak)) void StubCleanup(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
__attribute__((weak)) void StubCleanup(void* entity, void** ref) {
    ++g_cleanupCalls;
    g_lastCleanupEntity = entity;
    g_lastCleanupRef = ref;
    g_log += 'c';
}
__attribute__((weak)) bool StubIsPlayer(const void*)
    asm("_ZNK4CPed8IsPlayerEv");
__attribute__((weak)) bool StubIsPlayer(const void*) {
    return g_isPlayer;
}
__attribute__((weak)) int16 StubSay(void* ped, uint16 event,
                                    uint32 arg, float volume,
                                    uint8, uint8, uint8)
    asm("_ZN4CPed3SayEtjfhhh");
__attribute__((weak)) int16 StubSay(void* ped, uint16 event,
                                    uint32 arg, float volume,
                                    uint8, uint8, uint8) {
    ++g_sayCalls;
    g_lastSayPed = ped;
    g_lastSayEvent = event;
    g_lastSayArg = arg;
    g_lastSayVolume = volume;
    g_log += 'y';
    return 0;
}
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
    return NewAnim(id);
}
__attribute__((weak)) void StubSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
__attribute__((weak)) void StubSaveData(void* data, int32 size) {
    g_saveSizes.push_back(size);
    int32 value = 0;
    std::memcpy(&value, data,
                size < 4 ? static_cast<std::size_t>(size) : 4);
    g_saved.push_back(value);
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
// Serialize error path needs a GetTaskType that is not 263.
struct WrongTypeTask : CTaskSimpleChoking {
    WrongTypeTask() : CTaskSimpleChoking(nullptr, 0) {}
    int32 GetTaskType() const override {
        ++calls;
        return 999;
    }
    mutable int calls = 0;
};
} // namespace

int main() {
    Raw pedRaw, attackerRaw, otherRaw;
    MakePed(pedRaw, g_pedMatrix, 10.0f, 0.0f, 0.0f);
    MakePed(attackerRaw, g_attackerMatrix, 1.0f, 5.0f, 0.0f);
    CPed* ped = reinterpret_cast<CPed*>(pedRaw.b);
    CPed* attacker = reinterpret_cast<CPed*>(attackerRaw.b);
    CPed* other = reinterpret_cast<CPed*>(otherRaw.b);
    timerMsStub = 50000;
    timerStepStub = 0.0f;
    useDataFenceStub = 0;

    // Ctor: registers attacker, random 1000..1999, start time.
    ResetCounts();
    std::srand(123);
    const uint32 expectedCtor = ExpectedDuration(0, 1000.0f, 1000);
    std::srand(123);
    CTaskSimpleChoking task(attacker, 1);
    assert(task.m_pAttacker == attacker);
    assert(!task.m_pAnim);
    assert(task.m_nTimeRemaining == expectedCtor);
    assert(task.m_nTimeRemaining >= 1000 &&
           task.m_nTimeRemaining < 2000);
    assert(task.m_nTimeStarted == 50000);
    assert(task.m_bIsTeargas == 1 && !task.m_bIsFinished);
    assert(task.GetTaskType() == 263);
    assert(g_registerCalls == 1);
    assert(g_lastRegisterEntity == attackerRaw.b);
    assert(g_lastRegisterRef ==
           reinterpret_cast<void**>(&task.m_pAttacker));

    // Ctor with null attacker: no registration.
    ResetCounts();
    {
        CTaskSimpleChoking nullTask(nullptr, 0);
        assert(!nullTask.m_pAttacker && g_registerCalls == 0);
    }
    assert(g_cleanupCalls == 0);

    // Clone: fresh ctor with same attacker/teargas only.
    ResetCounts();
    task.m_pAnim =
        reinterpret_cast<CAnimBlendAssociation*>(NewAnim());
    task.m_bIsFinished = true;
    std::srand(7);
    const uint32 expectedClone = ExpectedDuration(0, 1000.0f, 1000);
    std::srand(7);
    CTask* clone = task.Clone();
    auto* cloneTask = static_cast<CTaskSimpleChoking*>(clone);
    assert(cloneTask->m_pAttacker == attacker);
    assert(cloneTask->m_bIsTeargas == 1);
    assert(!cloneTask->m_pAnim && !cloneTask->m_bIsFinished);
    assert(cloneTask->m_nTimeRemaining == expectedClone);
    assert(g_taskNewCalls == 1 && g_lastTaskNewSize == 0x30);
    delete clone;
    assert(g_cleanupCalls == 1); // clone dtor cleans attacker
    task.m_pAnim = nullptr;
    task.m_bIsFinished = false;

    // DeleteAnimChokeCB: clears anim, sets finished.
    void* anim = NewAnim();
    task.m_pAnim = reinterpret_cast<CAnimBlendAssociation*>(anim);
    CTaskSimpleChoking::DeleteAnimChokeCB(nullptr, &task);
    assert(!task.m_pAnim && task.m_bIsFinished);
    task.m_bIsFinished = false;

    // MakeAbortable priority 1..2, event priority < 57: refuse.
    ResetCounts();
    anim = NewAnim();
    task.m_pAnim = reinterpret_cast<CAnimBlendAssociation*>(anim);
    assert(!task.MakeAbortable(ped, 1, MakeEvent(56)));
    assert(!task.MakeAbortable(ped, 2, MakeEvent(0)));
    assert(g_eventPriorityCalls == 2);
    assert(task.m_pAnim && !task.m_bIsFinished);
    assert(Get<float>(anim, 0x34) == 0.0f && g_finishCb == 0);

    // Priority 2, event priority 57: abort, finished set, flag
    // bit NOT set, blend delta -4, default callback.
    ResetCounts();
    assert(task.MakeAbortable(ped, 2, MakeEvent(57)));
    assert(!task.m_pAnim && task.m_bIsFinished);
    assert(Get<float>(anim, 0x34) == -4.0f);
    assert((Get<uint16>(anim, 0x46) & 4) == 0);
    assert(g_finishCb == 1 && g_lastFinishAnim == anim);
    assert(g_lastFinishFn ==
           reinterpret_cast<void*>(&StubDefaultCb));
    assert(!g_lastFinishData);

    // Priority 1, no event, no anim: abort + finished.
    task.m_bIsFinished = false;
    assert(task.MakeAbortable(ped, 1, nullptr));
    assert(task.m_bIsFinished);

    // Priority outside 1..2: abort, flag bit set, finished NOT
    // set (quirk), event never queried.
    for (int32 priority : {0, 3, -1}) {
        ResetCounts();
        anim = NewAnim();
        task.m_pAnim =
            reinterpret_cast<CAnimBlendAssociation*>(anim);
        task.m_bIsFinished = false;
        assert(task.MakeAbortable(ped, priority, MakeEvent(0)));
        assert(!task.m_pAnim && !task.m_bIsFinished);
        assert(Get<float>(anim, 0x34) == -4.0f);
        assert((Get<uint16>(anim, 0x46) & 4) != 0);
        assert(g_eventPriorityCalls == 0);
    }

    // ProcessPed finished: true, nothing else.
    ResetCounts();
    task.m_bIsFinished = true;
    assert(task.ProcessPed(ped));
    assert(g_sayCalls == 0 && g_blendCalls == 0);
    task.m_bIsFinished = false;

    // ProcessPed starts anim 21, decrements by step/50*1000,
    // faces attacker via the quirky dot, says 340.
    // ped (10,0,0) fwd (1,0,0), attacker (1,5,0): dx=-9, dy=5,
    // dot = -9 + 10 + 0 = 1 > 0 (true dot would be -9).
    ResetCounts();
    task.m_bIsTeargas = 0;
    task.m_pAnim = nullptr;
    task.m_nTimeRemaining = 100;
    timerStepStub = 1.0f; // decrement 20
    std::srand(99);
    const float expectedSpeed = ExpectedSpeed(0, 0.75f, 0.25f);
    std::srand(99);
    assert(!task.ProcessPed(ped));
    assert(task.m_nTimeRemaining == 80);
    assert(g_blendCalls == 1 && g_lastBlendGroup == 0);
    assert(g_lastBlendId == 21 && g_lastBlendDelta == 4.0f);
    assert(g_lastClump == g_clump.b);
    assert(task.m_pAnim);
    assert(Near(Get<float>(task.m_pAnim, 0x3C), expectedSpeed));
    assert(g_finishCb == 1);
    assert(g_lastFinishFn == reinterpret_cast<void*>(
               &CTaskSimpleChoking::DeleteAnimChokeCB));
    assert(g_lastFinishData == &task);
    assert(Near(Get<float>(pedRaw.b, 0x6C8),
                std::atan2(9.0f, 5.0f)));
    assert(g_sayCalls == 1 && g_lastSayPed == pedRaw.b);
    assert(g_lastSayEvent == 0x154 && g_lastSayArg == 0);
    assert(g_lastSayVolume == 1.0f);

    // Facing skipped: teargas, player, dot == 0, no attacker.
    // (Anim present + time left, so only Say runs.)
    task.m_nTimeRemaining = 500;
    timerStepStub = 0.0f;
    auto headingUnchanged = [&]() {
        Put<float>(pedRaw.b, 0x6C8, -123.0f);
        ResetCounts();
        assert(!task.ProcessPed(ped));
        assert(Get<float>(pedRaw.b, 0x6C8) == -123.0f);
        assert(g_sayCalls == 1 && g_blendCalls == 0);
    };
    task.m_bIsTeargas = 1;
    headingUnchanged();
    task.m_bIsTeargas = 0;
    g_isPlayer = true;
    headingUnchanged();
    g_isPlayer = false;
    Put<float>(g_attackerMatrix.b, 0x30, 0.0f); // dx=-10, dot=0
    headingUnchanged();
    Put<float>(g_attackerMatrix.b, 0x30, 1.0f);
    CPed* savedAttacker = task.m_pAttacker;
    task.m_pAttacker = nullptr;
    headingUnchanged();
    task.m_pAttacker = savedAttacker;

    // Attacker matrix null: position falls back to entity+8.
    Put<void*>(attackerRaw.b, 0x18, nullptr);
    Put<float>(attackerRaw.b, 8, 1.0f);
    Put<float>(attackerRaw.b, 12, 5.0f);
    Put<float>(attackerRaw.b, 16, 0.0f);
    Put<float>(pedRaw.b, 0x6C8, -123.0f);
    ResetCounts();
    assert(!task.ProcessPed(ped));
    assert(Near(Get<float>(pedRaw.b, 0x6C8),
                std::atan2(9.0f, 5.0f)));
    Put<void*>(attackerRaw.b, 0x18, g_attackerMatrix.b);

    // Timer expiry on anim 21, elapsed < random candidate:
    // swap to anim 10, remaining = elapsed.
    ResetCounts();
    anim = NewAnim(21);
    task.m_pAnim = reinterpret_cast<CAnimBlendAssociation*>(anim);
    task.m_nTimeRemaining = 10;
    task.m_nTimeStarted = timerMsStub - 5000;
    timerStepStub = 1.0f; // decrement 20, clamps to 0
    std::srand(5);
    assert(!task.ProcessPed(ped));
    assert(g_blendCalls == 1 && g_lastBlendId == 10);
    assert(task.m_nTimeRemaining == 5000);
    assert(g_finishCb == 2); // default on old, delete-cb on new
    assert(g_lastFinishData == &task);
    assert(Get<float>(anim, 0x34) == 0.0f); // untouched here

    // Elapsed >= first candidate: remaining = second draw.
    ResetCounts();
    task.m_pAnim =
        reinterpret_cast<CAnimBlendAssociation*>(NewAnim(21));
    task.m_nTimeRemaining = 0;
    task.m_nTimeStarted = timerMsStub - 20000;
    timerStepStub = 0.0f;
    std::srand(5);
    const uint32 expectedSecond =
        ExpectedDuration(1, 4000.0f, 8000);
    std::srand(5);
    assert(!task.ProcessPed(ped));
    assert(task.m_nTimeRemaining == expectedSecond);
    assert(task.m_nTimeRemaining >= 8000 &&
           task.m_nTimeRemaining < 12000);

    // Expiry on anim != 21: delta/flags only, anim kept.
    ResetCounts();
    anim = NewAnim(10);
    task.m_pAnim = reinterpret_cast<CAnimBlendAssociation*>(anim);
    task.m_nTimeRemaining = 0;
    assert(!task.ProcessPed(ped));
    assert(task.m_pAnim ==
           reinterpret_cast<CAnimBlendAssociation*>(anim));
    assert(Get<float>(anim, 0x34) == -4.0f);
    assert((Get<uint16>(anim, 0x46) & 4) != 0);
    assert(g_blendCalls == 0 && g_finishCb == 0);
    assert(g_sayCalls == 1);

    // UpdateChoke same attacker, anim 21: no retarget, no
    // blend, started unchanged, remaining reset, finished
    // cleared.
    ResetCounts();
    task.m_pAnim =
        reinterpret_cast<CAnimBlendAssociation*>(NewAnim(21));
    task.m_bIsFinished = true;
    task.m_nTimeStarted = 4242;
    task.m_nTimeRemaining = 777;
    std::srand(11);
    const uint32 expectedUpdate =
        ExpectedDuration(0, 1000.0f, 1000);
    std::srand(11);
    task.UpdateChoke(ped, attacker, 1);
    assert(g_registerCalls == 0 && g_cleanupCalls == 0);
    assert(g_blendCalls == 0);
    assert(!task.m_bIsFinished && task.m_bIsTeargas == 1);
    assert(task.m_nTimeStarted == 4242);
    assert(task.m_nTimeRemaining == expectedUpdate);

    // UpdateChoke new attacker, anim != 21: cleanup+register,
    // blend 21 with 0.8/0.3 speed, started = now - old
    // remaining, then remaining reset (speed draw first).
    ResetCounts();
    anim = NewAnim(10);
    task.m_pAnim = reinterpret_cast<CAnimBlendAssociation*>(anim);
    task.m_nTimeRemaining = 300;
    std::srand(13);
    const float expectedUpdateSpeed =
        ExpectedSpeed(0, 0.8f, 0.3f);
    const uint32 expectedUpdateRemaining =
        ExpectedDuration(0, 1000.0f, 1000); // second draw
    std::srand(13);
    task.UpdateChoke(ped, other, 0);
    assert(g_cleanupCalls == 1 &&
           g_lastCleanupEntity == attackerRaw.b);
    assert(g_registerCalls == 1 &&
           g_lastRegisterEntity == otherRaw.b);
    assert(task.m_pAttacker == other && task.m_bIsTeargas == 0);
    assert(g_blendCalls == 1 && g_lastBlendId == 21);
    assert(Near(Get<float>(task.m_pAnim, 0x3C),
                expectedUpdateSpeed));
    assert(task.m_nTimeStarted == timerMsStub - 300);
    assert(task.m_nTimeRemaining == expectedUpdateRemaining);

    // UpdateChoke to null attacker, no anim: cleanup only,
    // started unchanged.
    ResetCounts();
    task.m_pAnim = nullptr;
    task.m_nTimeStarted = 999;
    task.UpdateChoke(ped, nullptr, 1);
    assert(g_cleanupCalls == 1 && g_registerCalls == 0);
    assert(!task.m_pAttacker && task.m_bIsTeargas == 1);
    assert(task.m_nTimeStarted == 999);

    // Serialize with attacker + fence: type, ped ref, teargas.
    ResetCounts();
    task.m_pAttacker = attacker;
    task.m_bIsTeargas = 1;
    g_getPedRefResult = 77;
    useDataFenceStub = 1;
    task.Serialize();
    assert(g_saved == std::vector<int32>({263, 77, 1}));
    assert(g_saveSizes == std::vector<int32>({4, 4, 1}));
    assert(g_fenceCalls == 3);
    assert(g_getPedRefCalls == 1 &&
           g_lastGetPedRefPed == attackerRaw.b);
    useDataFenceStub = 0;

    // Serialize null attacker, no fence: ref -1.
    ResetCounts();
    task.m_pAttacker = nullptr;
    task.m_bIsTeargas = 0;
    task.Serialize();
    assert(g_saved == std::vector<int32>({263, -1, 0}));
    assert(g_fenceCalls == 0 && g_getPedRefCalls == 0);

    // Serialize wrong type: saves type, then error, stops.
    ResetCounts();
    {
        WrongTypeTask wrong;
        wrong.Serialize();
        assert(wrong.calls == 3);
    }
    assert(g_saved == std::vector<int32>({999}));
    assert(g_serializeErrorCalls == 1);
    assert(g_lastErrorExpected == 263 &&
           g_lastErrorActual == 999);

    // CreateTask with fence: loads ref + teargas, GetPed,
    // registers attacker.
    ResetCounts();
    useDataFenceStub = 1;
    g_loadQueue = {0, 7, 0, 1};
    g_getPedResult = attackerRaw.b;
    CTask* created = CTaskSimpleChoking::CreateTask();
    auto* createdTask =
        static_cast<CTaskSimpleChoking*>(created);
    assert(createdTask->m_pAttacker == attacker);
    assert(createdTask->m_bIsTeargas == 1);
    assert(g_loadSizes == std::vector<int32>({2, 4, 2, 1}));
    assert(g_loadFenceSeen == std::vector<int>({0, 1, 0, 1}));
    assert(g_getPedCalls == 1 && g_lastGetPedRef == 7);
    assert(g_registerCalls == 1);
    assert(g_taskNewCalls == 1 && g_lastTaskNewSize == 0x30);
    delete created;
    useDataFenceStub = 0;

    // CreateTask ref -1: no GetPed, null attacker.
    ResetCounts();
    g_loadQueue = {-1, 0};
    created = CTaskSimpleChoking::CreateTask();
    createdTask = static_cast<CTaskSimpleChoking*>(created);
    assert(!createdTask->m_pAttacker);
    assert(createdTask->m_bIsTeargas == 0);
    assert(g_getPedCalls == 0 && g_registerCalls == 0);
    assert(g_loadSizes == std::vector<int32>({4, 1}));
    delete created;

    // Dtor: anim delta -4 + default callback, attacker cleanup.
    ResetCounts();
    {
        CTaskSimpleChoking dying(attacker, 0);
        anim = NewAnim();
        dying.m_pAnim =
            reinterpret_cast<CAnimBlendAssociation*>(anim);
        ResetCounts();
    }
    assert(Get<float>(anim, 0x34) == -4.0f);
    assert(g_finishCb == 1 && g_lastFinishAnim == anim);
    assert(g_lastFinishFn ==
           reinterpret_cast<void*>(&StubDefaultCb));
    assert(g_cleanupCalls == 1 &&
           g_lastCleanupEntity == attackerRaw.b);

    std::printf("test_task_simple_choking: OK\n");
    return 0;
}
