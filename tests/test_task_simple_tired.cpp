// Host tests for CTaskSimpleTired
// (source/game/Task/TaskSimpleTired.cpp). Recording fakes for
// every external; stubs for already-reversed symbols are weak
// (attribute in front, out-of-line), base/not-yet-reversed
// ones with weak inert stubs in collision_stubs.cpp are
// strong. No libc/libm/std:: or global new/delete stubs:
// malloc/free are real. The base class typeinfo storage is
// provided like the other task tests (CTaskSimple has no
// reversed key function yet); this class's own vtable/typeinfo
// come from the compiler. Reversed != verified: these tests
// pin the behaviour read from the disassembly, not device
// behaviour.
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "game/Task/TaskSimpleTired.h"

namespace {
struct Raw {
    alignas(8) char b[0x100];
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

Raw g_ped, g_otherPed, g_clump, g_anim, g_otherAnim;
void* g_pedVtable[32] = {};
std::vector<std::string> g_calls;
std::vector<std::size_t> g_allocSizes;
int g_deleteCalls = 0, g_baseCtorCalls = 0, g_baseDtorCalls = 0;
int g_moveState = -1, g_setMoveAnimCalls = 0;
void* g_playerResult = nullptr;
int g_findPlayerId = 0, g_motionGroup = 0;
int g_blendGroup = -1, g_blendAnim = -1;
void* g_blendClump = nullptr;
float g_blendDelta = 0;
void* g_blendResult = nullptr;
void* g_assocClump = nullptr;
uint32 g_assocAnim = 0;
void* g_assocResult = nullptr;
int g_fenceCalls = 0;
std::vector<char> g_save;
int g_serializeErrorExpected = -1, g_serializeErrorActual = -1;
// Snapshot of the task timer taken inside BlendAnimation, to
// pin that StartAnim arms the timer before blending.
const CTaskSimpleTired* g_snapshotTask = nullptr;
int32 g_snapStart = -1, g_snapDuration = -1;
int g_snapActive = -1;

void FakeSetMoveAnim(void* ped) {
    assert(ped == g_ped.b);
    ++g_setMoveAnimCalls;
    g_calls.push_back("setmoveanim");
}

void ResetFakes() {
    for (Raw* r : {&g_ped, &g_otherPed, &g_clump, &g_anim,
                   &g_otherAnim})
        std::memset(r->b, 0, sizeof(r->b));
    std::memset(g_pedVtable, 0, sizeof(g_pedVtable));
    g_pedVtable[24] = reinterpret_cast<void*>(&FakeSetMoveAnim);
    Put<void*>(g_ped.b, 0, g_pedVtable);
    Put<void*>(g_ped.b, 0x20, g_clump.b);
    g_calls.clear();
    g_allocSizes.clear();
    g_deleteCalls = g_baseCtorCalls = g_baseDtorCalls = 0;
    g_moveState = -1;
    g_setMoveAnimCalls = 0;
    g_playerResult = g_otherPed.b; // ped is not the player
    g_findPlayerId = 0;
    g_motionGroup = 0;
    g_blendGroup = g_blendAnim = -1;
    g_blendClump = nullptr;
    g_blendDelta = 0;
    g_blendResult = g_anim.b;
    g_assocClump = nullptr;
    g_assocAnim = 0;
    g_assocResult = g_anim.b;
    g_fenceCalls = 0;
    g_save.clear();
    g_serializeErrorExpected = g_serializeErrorActual = -1;
    g_snapshotTask = nullptr;
    g_snapStart = g_snapDuration = g_snapActive = -1;
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
using Task = CTaskSimpleTired;
CAnimBlendAssociation* Anim() {
    return reinterpret_cast<CAnimBlendAssociation*>(g_anim.b);
}
int CountCall(const char* name) {
    int n = 0;
    for (const auto& c : g_calls)
        if (c == name)
            ++n;
    return n;
}

// Derived probes: pin the virtual dispatch in ProcessPed
// (MakeAbortable) and Serialize (GetTaskType).
struct AbortProbe : Task {
    int calls = 0;
    CPed* seenPed = nullptr;
    int32 seenPriority = -1;
    const CEvent* seenEvent = nullptr;
    explicit AbortProbe(int32 duration) : Task(duration) {}
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override {
        ++calls;
        seenPed = ped;
        seenPriority = priority;
        seenEvent = event;
        return false; // ProcessPed must ignore this
    }
};
struct TypeProbe : Task {
    mutable int calls = 0;
    int32 type = 219;
    explicit TypeProbe(int32 duration) : Task(duration) {}
    int32 GetTaskType() const override {
        ++calls;
        return type;
    }
};
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
int32 timerMsGlobal asm("_ZN6CTimer22m_snTimeInMillisecondsE") =
    100000;
uint8 useDataFence asm("UseDataFence") = 0;
char taskSimpleTypeInfo[32] asm("_ZTI11CTaskSimple");
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void StubSetMoveState(void*, int32 state)
    asm("_ZN4CPed12SetMoveStateE10eMoveState");
__attribute__((weak)) void StubSetMoveState(void* ped,
                                            int32 state) {
    assert(ped == g_ped.b);
    g_moveState = state;
    g_calls.push_back("setmovestate");
}
__attribute__((weak)) int32 StubMotionGroup()
    asm("_ZN8CClothes27GetDefaultPlayerMotionGroupEv");
__attribute__((weak)) int32 StubMotionGroup() {
    g_calls.push_back("motiongroup");
    return g_motionGroup;
}
__attribute__((weak)) void* StubBlend(void* clump, int32 group,
                                      int32 anim, float delta)
    asm("_ZN12CAnimManager14BlendAnimationEP7RpClump12AssocGroupId"
        "11AnimationIdf");
__attribute__((weak)) void* StubBlend(void* clump, int32 group,
                                      int32 anim, float delta) {
    g_calls.push_back("blend");
    g_blendClump = clump;
    g_blendGroup = group;
    g_blendAnim = anim;
    g_blendDelta = delta;
    if (g_snapshotTask) {
        g_snapStart = g_snapshotTask->m_timer.m_iStartTime;
        g_snapDuration = g_snapshotTask->m_timer.m_iDuration;
        g_snapActive = g_snapshotTask->m_timer.m_bIsActive;
    }
    return g_blendResult;
}
__attribute__((weak)) void* StubGetAssoc(void* clump, uint32 anim)
    asm("_Z30RpAnimBlendClumpGetAssociationP7RpClumpj");
__attribute__((weak)) void* StubGetAssoc(void* clump, uint32 anim) {
    g_calls.push_back("getassoc");
    g_assocClump = clump;
    g_assocAnim = anim;
    return g_assocResult;
}
__attribute__((weak)) void StubSave(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
__attribute__((weak)) void StubSave(void* data, int32 size) {
    const char* p = static_cast<const char*>(data);
    g_save.insert(g_save.end(), p, p + size);
}
__attribute__((weak)) void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
__attribute__((weak)) void StubStopTimer(void*, const void*) {}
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
    ++g_deleteCalls;
    std::free(p);
}
} // extern "C"

// --- strong stubs (base / not yet reversed) ---------------------
extern "C" {
void StubTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void StubTaskSimpleCtor(void* self) {
    ++g_baseCtorCalls;
    Put<void*>(self, 0x8, nullptr); // m_pParent
}
void StubTaskSimpleDtor(void*) asm("_ZN11CTaskSimpleD2Ev");
void StubTaskSimpleDtor(void*) { ++g_baseDtorCalls; }
void* StubGetSubTask(const void*)
    asm("_ZNK11CTaskSimple10GetSubTaskEv");
void* StubGetSubTask(const void*) { return nullptr; }
bool StubIsSimpleTask(const void*)
    asm("_ZNK11CTaskSimple12IsSimpleTaskEv");
bool StubIsSimpleTask(const void*) { return true; }
bool StubSetPedPosition(void*, void*)
    asm("_ZN11CTaskSimple14SetPedPositionEP4CPed");
bool StubSetPedPosition(void*, void*) { return false; }
void* StubFindPlayerPed(int32 id) asm("_Z13FindPlayerPedi");
void* StubFindPlayerPed(int32 id) {
    g_calls.push_back("findplayer");
    g_findPlayerId = id;
    return g_playerResult;
}
void StubAddFence() asm("_Z12AddDataFencev");
void StubAddFence() { ++g_fenceCalls; }
void StubSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");
void StubSerializeError(int32 expected, int32 actual) {
    g_serializeErrorExpected = expected;
    g_serializeErrorActual = actual;
}
} // extern "C"

int main() {
    // Ctor / Clone / GetTaskType / dtor.
    ResetFakes();
    {
        Task* task = new Task(5000);
        assert(Get<void*>(task, 0) != nullptr); // vptr set
        assert(task->GetTaskType() == 219);
        assert(task->m_iDuration == 5000);
        assert(task->m_pAnim == nullptr);
        assert(task->m_timer.m_iStartTime == 0 &&
               task->m_timer.m_iDuration == 0 &&
               task->m_timer.m_bIsActive == 0 &&
               task->m_timer.m_bIsStopped == 0);
        // Timer padding untouched (quirk).
        assert(Get<uint8>(task, 0x1E) == 0xAB);
        assert(Get<uint8>(task, 0x1F) == 0xAB);
        assert(task->m_pParent == nullptr);
        assert(g_baseCtorCalls == 1);
        assert(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x28);
        Task* clone = static_cast<Task*>(task->Clone());
        assert(clone != task && clone->m_iDuration == 5000 &&
               clone->m_pAnim == nullptr &&
               clone->m_timer.m_bIsActive == 0);
        assert(Get<uint8>(clone, 0x1E) == 0xAB);
        assert(g_allocSizes.size() == 2 && g_allocSizes[1] == 0x28);
        delete clone;
        delete task;
        assert(g_deleteCalls == 2 && g_baseDtorCalls == 2);
    }

    // StartAnim: not the player -> group 0, motion group not
    // even queried (short-circuit); call order and timer-first
    // arming pinned.
    ResetFakes();
    {
        Task task(5000);
        timerMsGlobal = 9000;
        g_snapshotTask = &task;
        task.StartAnim(Ped());
        assert(g_calls == std::vector<std::string>(
                              {"setmovestate", "setmoveanim",
                               "findplayer", "blend"}));
        assert(g_moveState == 1 && g_setMoveAnimCalls == 1);
        assert(g_findPlayerId == -1);
        assert(g_blendClump == g_clump.b && g_blendGroup == 0 &&
               g_blendAnim == 10 && g_blendDelta == 4.0f);
        assert(task.m_pAnim == Anim());
        assert(g_snapStart == 9000 && g_snapDuration == 5000 &&
               g_snapActive == 1);
        assert(task.m_timer.m_iStartTime == 9000 &&
               task.m_timer.m_iDuration == 5000 &&
               task.m_timer.m_bIsActive == 1 &&
               task.m_timer.m_bIsStopped == 0);
    }
    // Player with fat motion group 55 -> group 76; any other
    // group -> 0.
    for (int32 motion : {55, 54, 56, 0}) {
        ResetFakes();
        Task task(5000);
        g_playerResult = g_ped.b;
        g_motionGroup = motion;
        task.StartAnim(Ped());
        assert(CountCall("motiongroup") == 1);
        assert(g_blendGroup == (motion == 55 ? 76 : 0));
        assert(g_blendAnim == 10 && g_blendDelta == 4.0f);
    }
    // Blend failure: anim stays null, timer still armed.
    ResetFakes();
    {
        Task task(5000);
        g_blendResult = nullptr;
        timerMsGlobal = 7000;
        task.StartAnim(Ped());
        assert(task.m_pAnim == nullptr);
        assert(task.m_timer.m_bIsActive == 1 &&
               task.m_timer.m_iStartTime == 7000);
    }

    // MakeAbortable: always true, priority/event ignored.
    ResetFakes();
    {
        Task task(5000);
        // No anim: ped not even dereferenced.
        assert(task.MakeAbortable(nullptr, 2, nullptr));
        assert(CountCall("getassoc") == 0);
        task.m_pAnim = Anim();
        Put<float>(g_anim.b, 0x34, 4.0f);
        for (int32 priority : {0, 1, 2, 3, -1}) {
            assert(task.MakeAbortable(Ped(), priority, nullptr));
            assert(Get<float>(g_anim.b, 0x34) == -4.0f);
            assert(task.m_pAnim == Anim()); // never cleared
            Put<float>(g_anim.b, 0x34, 4.0f);
        }
        assert(g_assocClump == g_clump.b && g_assocAnim == 10);
        // Current association is a different anim / none: the
        // blend delta is left alone.
        void* assocs[] = {g_otherAnim.b, nullptr};
        for (void* assoc : assocs) {
            g_assocResult = assoc;
            Put<float>(g_anim.b, 0x34, 4.0f);
            assert(task.MakeAbortable(Ped(), 0, nullptr));
            assert(Get<float>(g_anim.b, 0x34) == 4.0f);
            assert(task.m_pAnim == Anim());
        }
    }

    // ProcessPed timer paths (anim already running).
    ResetFakes();
    {
        Task task(5000);
        task.m_pAnim = Anim();
        Put<float>(g_anim.b, 0x34, 4.0f);
        timerMsGlobal = 100000;
        assert(!task.ProcessPed(Ped())); // timer inactive
        assert(g_calls.empty());
        task.m_timer.m_bIsActive = 1;
        task.m_timer.m_iStartTime = 100000;
        task.m_timer.m_iDuration = 5000;
        assert(!task.ProcessPed(Ped())); // not expired
        timerMsGlobal = 104999;
        assert(!task.ProcessPed(Ped()));
        assert(CountCall("getassoc") == 0);
        timerMsGlobal = 105000; // start+duration <= now: expired
        assert(task.ProcessPed(Ped()));
        // Expiry went through MakeAbortable(ped, 0, nullptr):
        // matching association got blend delta -4, anim kept.
        assert(CountCall("getassoc") == 1);
        assert(Get<float>(g_anim.b, 0x34) == -4.0f);
        assert(task.m_pAnim == Anim());
        // Stopped timer restarts from now, clears stopped.
        task.m_timer.m_bIsStopped = 1;
        task.m_timer.m_iStartTime = 0;
        timerMsGlobal = 200000;
        assert(!task.ProcessPed(Ped()));
        assert(task.m_timer.m_bIsStopped == 0 &&
               task.m_timer.m_iStartTime == 200000);
        // Unsigned compare: start+duration wraps to 0 <= now.
        task.m_timer.m_iStartTime = -5000;
        task.m_timer.m_iDuration = 5000;
        timerMsGlobal = 1000;
        assert(task.ProcessPed(Ped()));
        // ...but 0x7FFFFFFF+5000 is huge unsigned: not expired.
        task.m_timer.m_iStartTime = 0x7FFFFFFF;
        assert(!task.ProcessPed(Ped()));
        // Negative duration expires at once.
        task.m_timer.m_iStartTime = 1000;
        task.m_timer.m_iDuration = -1;
        assert(task.ProcessPed(Ped()));
    }

    // Expiry dispatch is virtual and its result is ignored.
    ResetFakes();
    {
        AbortProbe task(5000);
        task.m_pAnim = Anim();
        task.m_timer.m_bIsActive = 1;
        task.m_timer.m_iStartTime = 0;
        task.m_timer.m_iDuration = 0;
        timerMsGlobal = 1000;
        assert(task.ProcessPed(Ped())); // true despite false
        assert(task.calls == 1 && task.seenPed == Ped() &&
               task.seenPriority == 0 && task.seenEvent == nullptr);
        assert(CountCall("getassoc") == 0); // override ran instead
    }

    // ProcessPed with no anim starts it, then still checks the
    // timer in the same call.
    ResetFakes();
    {
        Task task(5000);
        timerMsGlobal = 50000;
        assert(!task.ProcessPed(Ped()));
        assert(CountCall("blend") == 1 && task.m_pAnim == Anim());
        assert(task.m_timer.m_iStartTime == 50000 &&
               task.m_timer.m_iDuration == 5000);
    }
    // Duration 0: starts and expires in the same call.
    ResetFakes();
    {
        Task task(0);
        timerMsGlobal = 50000;
        Put<float>(g_anim.b, 0x34, 4.0f);
        assert(task.ProcessPed(Ped()));
        assert(CountCall("blend") == 1);
        assert(CountCall("getassoc") == 1);
        assert(Get<float>(g_anim.b, 0x34) == -4.0f);
    }
    // Blend failure + duration 0: still expires, MakeAbortable
    // sees no anim and touches nothing.
    ResetFakes();
    {
        Task task(0);
        g_blendResult = nullptr;
        timerMsGlobal = 50000;
        assert(task.ProcessPed(Ped()));
        assert(task.m_pAnim == nullptr);
        assert(CountCall("getassoc") == 0);
    }
    // Stopped flag preset before the first ProcessPed: the
    // anim starts, then the stopped timer restarts from now.
    ResetFakes();
    {
        Task task(5000);
        task.m_timer.m_bIsStopped = 1;
        timerMsGlobal = 60000;
        assert(!task.ProcessPed(Ped()));
        assert(task.m_timer.m_bIsStopped == 0 &&
               task.m_timer.m_iStartTime == 60000);
    }

    // Serialize: type id then duration, fence before each.
    for (uint8 fence : {uint8(0), uint8(1)}) {
        ResetFakes();
        Task task(5000);
        useDataFence = fence;
        task.Serialize();
        assert(g_fenceCalls == (fence ? 2 : 0));
        assert(g_save.size() == 8);
        int32 savedType, savedDuration;
        std::memcpy(&savedType, g_save.data(), 4);
        std::memcpy(&savedDuration, g_save.data() + 4, 4);
        assert(savedType == 219 && savedDuration == 5000);
        assert(g_serializeErrorExpected == -1);
        useDataFence = 0;
    }
    // Wrong type id (via override): only the id is saved, then
    // ClassSerializeError(219, actual); GetTaskType is called
    // three times on this path, twice on the success path.
    ResetFakes();
    {
        TypeProbe task(5000);
        task.Serialize();
        assert(task.calls == 2 && g_save.size() == 8);
        ResetFakes();
        TypeProbe bad(5000);
        bad.type = 999;
        bad.Serialize();
        assert(bad.calls == 3);
        assert(g_save.size() == 4);
        int32 savedType;
        std::memcpy(&savedType, g_save.data(), 4);
        assert(savedType == 999);
        assert(g_serializeErrorExpected == 219 &&
               g_serializeErrorActual == 999);
    }

    std::printf("all tests passed\n");
    return 0;
}
