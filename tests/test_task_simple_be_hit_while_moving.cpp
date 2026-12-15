// Host tests for CTaskSimpleBeHitWhileMoving
// (source/game/Task/TaskSimpleBeHitWhileMoving.cpp). Recording
// fakes for every external; stubs for already-reversed symbols
// are weak (attribute in front of the out-of-line definition),
// base / not-yet-reversed ones with weak inert stubs in
// collision_stubs.cpp are strong. No libc/libm/std:: or
// vtable/typeinfo stubs for this class: rand/srand are real,
// and seeds are searched at runtime for the rand patterns each
// scenario needs. Reversed != verified: these tests pin the
// behaviour read from the disassembly, not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>
#include <vector>

#include "game/Task/TaskSimpleBeHitWhileMoving.h"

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

Raw g_ped, g_clump, g_anim, g_blended, g_hier, g_event;
std::vector<std::size_t> g_allocSizes;
int g_deleteCalls = 0, g_baseCtorCalls = 0, g_baseDtorCalls = 0;
bool g_isPlayer = true;
int g_isPlayerCalls = 0, g_clearLookCalls = 0, g_clearAimCalls = 0;
int g_getAssocCalls = 0;
void* g_getAssocClump = nullptr;
uint32 g_getAssocId = 0;
void* g_getAssocResult = nullptr;
int g_blendCalls = 0, g_blendGroup = -1, g_blendAnim = -1;
void* g_blendClump = nullptr;
float g_blendDelta = 0;
void* g_blendResult = nullptr;
int g_setTimeCalls = 0;
void* g_setTimeAnim = nullptr;
float g_setTimeValue = -1;
int g_finishCbCalls = 0;
void* g_finishCbAnim = nullptr, *g_finishCbFn = nullptr,
      *g_finishCbData = nullptr;
bool g_finishCbFlipsFinished = false;

void ResetFakes() {
    g_allocSizes.clear();
    g_deleteCalls = g_baseCtorCalls = g_baseDtorCalls = 0;
    g_isPlayer = true;
    g_isPlayerCalls = g_clearLookCalls = g_clearAimCalls = 0;
    g_getAssocCalls = 0;
    g_getAssocClump = nullptr;
    g_getAssocId = 0;
    g_getAssocResult = g_anim.b;
    g_blendCalls = 0;
    g_blendGroup = g_blendAnim = -1;
    g_blendClump = nullptr;
    g_blendDelta = 0;
    g_blendResult = g_blended.b;
    g_setTimeCalls = 0;
    g_setTimeAnim = nullptr;
    g_setTimeValue = -1;
    g_finishCbCalls = 0;
    g_finishCbAnim = g_finishCbFn = g_finishCbData = nullptr;
    g_finishCbFlipsFinished = false;
    for (Raw* r :
         {&g_ped, &g_clump, &g_anim, &g_blended, &g_hier, &g_event})
        std::memset(r->b, 0, sizeof(r->b));
    Put<void*>(g_ped.b, 0x20, g_clump.b); // clump sentinel
    Put<float>(g_anim.b, 0x34, 3.5f);    // blend delta sentinel
    Put<void*>(g_anim.b, 0x28, g_hier.b);
    Put<float>(g_hier.b, 0x18, 0.25f);   // hierarchy time
    Put<float>(g_blended.b, 0x34, 1.0f);
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
const CEvent* Event() {
    return reinterpret_cast<const CEvent*>(g_event.b);
}
using Task = CTaskSimpleBeHitWhileMoving;
CAnimBlendAssociation* Anim() {
    return reinterpret_cast<CAnimBlendAssociation*>(g_anim.b);
}
CAnimBlendAssociation* Blended() {
    return reinterpret_cast<CAnimBlendAssociation*>(g_blended.b);
}

// Finds a seed whose first rand() values satisfy pred, then
// re-seeds so the code under test sees that exact sequence.
// Returns the predicted sequence (size n).
template <typename Pred>
std::vector<int> SeedFor(int n, Pred pred) {
    for (unsigned seed = 1;; ++seed) {
        std::srand(seed);
        std::vector<int> seq;
        for (int i = 0; i < n; ++i)
            seq.push_back(std::rand());
        if (pred(seq)) {
            std::srand(seed);
            return seq;
        }
    }
}
} // namespace

// --- globals (already reversed: weak) ---------------------------
extern "C" {
__attribute__((weak)) uint32 timerMs
    asm("_ZN6CTimer22m_snTimeInMillisecondsE") = 0;
__attribute__((weak)) uint32 frameCounter
    asm("_ZN6CTimer14m_FrameCounterE") = 0;
char taskSimpleTypeInfo[32] asm("_ZTI11CTaskSimple");
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) bool StubIsPlayer(const void*)
    asm("_ZNK4CPed8IsPlayerEv");
__attribute__((weak)) bool StubIsPlayer(const void*) {
    ++g_isPlayerCalls;
    return g_isPlayer;
}
__attribute__((weak)) void StubClearLook(void*)
    asm("_ZN4CPed13ClearLookFlagEv");
__attribute__((weak)) void StubClearLook(void*) {
    ++g_clearLookCalls;
}
__attribute__((weak)) void StubClearAim(void*)
    asm("_ZN4CPed12ClearAimFlagEv");
__attribute__((weak)) void StubClearAim(void*) {
    ++g_clearAimCalls;
}
__attribute__((weak)) void* StubGetAssoc(void* clump, uint32 id)
    asm("_Z30RpAnimBlendClumpGetAssociationP7RpClumpj");
__attribute__((weak)) void* StubGetAssoc(void* clump, uint32 id) {
    ++g_getAssocCalls;
    g_getAssocClump = clump;
    g_getAssocId = id;
    return g_getAssocResult;
}
__attribute__((weak)) void* StubBlend(void* clump, int32 group,
                                      int32 anim, float delta)
    asm("_ZN12CAnimManager14BlendAnimationEP7RpClump12AssocGroupId"
        "11AnimationIdf");
__attribute__((weak)) void* StubBlend(void* clump, int32 group,
                                      int32 anim, float delta) {
    ++g_blendCalls;
    g_blendClump = clump;
    g_blendGroup = group;
    g_blendAnim = anim;
    g_blendDelta = delta;
    return g_blendResult;
}
__attribute__((weak)) void StubSetTime(void* anim, float time)
    asm("_ZN21CAnimBlendAssociation14SetCurrentTimeEf");
__attribute__((weak)) void StubSetTime(void* anim, float time) {
    ++g_setTimeCalls;
    g_setTimeAnim = anim;
    g_setTimeValue = time;
}
__attribute__((weak)) void StubSetFinishCb(void* anim, void* fn,
                                            void* data)
    asm("_ZN21CAnimBlendAssociation17SetFinishCallbackEPFvPS_PvES1_");
__attribute__((weak)) void StubSetFinishCb(void* anim, void* fn,
                                            void* data) {
    ++g_finishCbCalls;
    g_finishCbAnim = anim;
    g_finishCbFn = fn;
    g_finishCbData = data;
    if (g_finishCbFlipsFinished && data)
        Put<uint8>(data, 0x10, 1); // m_bIsFinished, synchronously
}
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
__attribute__((weak)) void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
__attribute__((weak)) void StubStopTimer(void*, const void*) {}
__attribute__((weak)) void StubSerialize(void*)
    asm("_ZN5CTask9SerializeEv");
__attribute__((weak)) void StubSerialize(void*) {}
} // extern "C"

// --- strong stubs (base / not yet reversed) ---------------------
extern "C" {
void StubDefaultCb(void*, void*)
    asm("_ZN20CDefaultAnimCallback13DefaultAnimCBEP21"
        "CAnimBlendAssociationPv");
void StubDefaultCb(void*, void*) {}
void StubTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void StubTaskSimpleCtor(void* self) {
    ++g_baseCtorCalls;
    Put<void*>(self, 0x8, nullptr);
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
} // extern "C"

int main() {
    // Ctor / Clone / GetTaskType.
    ResetFakes();
    {
        Task* task = new Task(3, 2);
        assert(task->GetTaskType() == 1009);
        assert(!task->m_bIsFinished && task->m_nHitLevel == 3 &&
               task->m_nDirn == 2 && task->m_pAnim == nullptr &&
               task->m_pParent == nullptr);
        for (int i = 0x11; i < 0x14; ++i)
            assert(Get<uint8>(task, i) == 0xAB); // untouched pad
        for (int i = 0x1C; i < 0x20; ++i)
            assert(Get<uint8>(task, i) == 0xAB);
        assert(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x28);
        // Clone copies level+dirn only.
        task->m_bIsFinished = true;
        task->m_pAnim = Anim();
        Task* clone = static_cast<Task*>(task->Clone());
        assert(clone->m_nHitLevel == 3 && clone->m_nDirn == 2);
        assert(!clone->m_bIsFinished && clone->m_pAnim == nullptr);
        assert(Get<uint8>(clone, 0x11) == 0xAB);
        delete clone;
        assert(g_deleteCalls == 1);
        task->m_pAnim = nullptr;
        delete task;
        assert(g_deleteCalls == 2 && g_finishCbCalls == 0);
    }

    // FinishAnimBeHitWhileMovingCB ignores its anim argument.
    ResetFakes();
    {
        Task task(1, 1);
        task.m_pAnim = Anim();
        Task::FinishAnimBeHitWhileMovingCB(nullptr, &task);
        assert(task.m_pAnim == nullptr && task.m_bIsFinished);
    }

    // MakeAbortable priority 1..2: default callback, anim
    // nulled, true — but m_bIsFinished NOT set (quirk).
    for (int32 priority : {1, 2}) {
        ResetFakes();
        Task task(1, 1);
        task.m_pAnim = Anim();
        assert(task.MakeAbortable(nullptr, priority, Event()));
        assert(task.m_pAnim == nullptr && !task.m_bIsFinished);
        assert(Get<float>(g_anim.b, 0x34) == 3.5f); // no fade
        assert(g_finishCbCalls == 1 &&
               g_finishCbAnim == g_anim.b &&
               g_finishCbFn ==
                   reinterpret_cast<void*>(&StubDefaultCb) &&
               g_finishCbData == nullptr);
    }
    ResetFakes();
    {
        Task task(1, 1);
        assert(task.MakeAbortable(Ped(), 1, nullptr));
        assert(!task.m_bIsFinished && g_finishCbCalls == 0);
    }
    // Other priorities: flag bit2 + fade only, false.
    for (int32 priority : {-1, 0, 3, 100}) {
        ResetFakes();
        Task task(1, 1);
        task.m_pAnim = Anim();
        Put<uint16>(g_anim.b, 0x46, 0x10);
        assert(!task.MakeAbortable(Ped(), priority, Event()));
        assert(Get<uint16>(g_anim.b, 0x46) == 0x14);
        assert(Get<float>(g_anim.b, 0x34) == -4.0f);
        assert(task.m_pAnim == Anim() && !task.m_bIsFinished);
        assert(g_finishCbCalls == 0);
        task.m_pAnim = nullptr;
        assert(!task.MakeAbortable(nullptr, priority, nullptr));
    }

    // Dtor: live anim faded + default callback, m_pAnim not
    // nulled (quirk); no anim, no callback.
    ResetFakes();
    {
        alignas(Task) char buf[sizeof(Task)];
        Task* task = ::new (buf) Task(1, 1);
        task->m_pAnim = Anim();
        task->~Task();
        assert(Get<float>(g_anim.b, 0x34) == -4.0f);
        assert(g_finishCbCalls == 1 &&
               g_finishCbFn ==
                   reinterpret_cast<void*>(&StubDefaultCb) &&
               g_finishCbData == nullptr);
        assert(task->m_pAnim == Anim());
        assert(g_baseDtorCalls == 1);
    }
    ResetFakes();
    {
        Task task(1, 1);
    }
    assert(g_finishCbCalls == 0 && g_baseDtorCalls == 1);

    // StartAnim normal path (player, hit level not 2/4):
    // direction 1..4 -> 0x1D..0x20, else 0x1C. Existing assoc
    // with delta >= 0 is reused, time reset, flags |= 1|8.
    for (auto [dirn, animId] :
         {std::pair{1, 0x1D}, {2, 0x1E}, {3, 0x1F}, {4, 0x20},
          {0, 0x1C}, {5, 0x1C}, {-1, 0x1C}}) {
        ResetFakes();
        Task task(1, dirn);
        task.StartAnim(Ped());
        assert(g_isPlayerCalls == 1);
        assert(g_getAssocCalls == 1 &&
               g_getAssocClump == g_clump.b &&
               g_getAssocId == static_cast<uint32>(animId));
        assert(g_blendCalls == 0 && task.m_pAnim == Anim());
        assert(g_setTimeCalls == 1 && g_setTimeAnim == g_anim.b &&
               g_setTimeValue == 0.0f);
        assert(Get<uint16>(g_anim.b, 0x46) == 9);
        assert(g_finishCbCalls == 1 &&
               g_finishCbAnim == g_anim.b &&
               g_finishCbFn ==
                   reinterpret_cast<void*>(
                       &Task::FinishAnimBeHitWhileMovingCB) &&
               g_finishCbData == &task);
        task.m_pAnim = nullptr;
    }
    // Existing assoc fading out (delta < 0): blend instead.
    ResetFakes();
    {
        Put<float>(g_anim.b, 0x34, -1.0f);
        Task task(1, 1);
        task.StartAnim(Ped());
        assert(g_blendCalls == 1 && g_blendGroup == 0 &&
               g_blendAnim == 0x1D && g_blendDelta == 8.0f &&
               g_blendClump == g_clump.b);
        assert(task.m_pAnim == Blended());
        assert(g_setTimeAnim == g_blended.b);
        assert(Get<uint16>(g_blended.b, 0x46) == 9);
        assert(Get<uint16>(g_anim.b, 0x46) == 0);
        task.m_pAnim = nullptr;
    }
    // No existing assoc: blend.
    ResetFakes();
    {
        g_getAssocResult = nullptr;
        Task task(3, 4);
        task.StartAnim(Ped());
        assert(g_blendCalls == 1 && g_blendAnim == 0x20);
        assert(task.m_pAnim == Blended());
        task.m_pAnim = nullptr;
    }

    // Normal path, non-player: rand odd starts the anim.
    ResetFakes();
    {
        g_isPlayer = false;
        SeedFor(1, [](const std::vector<int>& s) { return s[0] & 1; });
        Task task(1, 2);
        task.StartAnim(Ped());
        assert(g_getAssocId == 0x1E && task.m_pAnim == Anim());
        task.m_pAnim = nullptr;
    }
    // Non-player, rand even: one extra rand consumed, no anim
    // started, tail callback installed on the stale m_pAnim.
    ResetFakes();
    {
        g_isPlayer = false;
        auto seq = SeedFor(3, [](const std::vector<int>& s) {
            return !(s[0] & 1);
        });
        Task task(1, 2);
        task.m_pAnim = Anim(); // stale
        task.StartAnim(Ped());
        assert(g_getAssocCalls == 0 && g_blendCalls == 0 &&
               g_setTimeCalls == 0);
        assert(task.m_pAnim == Anim());
        assert(g_finishCbCalls == 1 &&
               g_finishCbAnim == g_anim.b &&
               g_finishCbData == &task);
        assert(std::rand() == seq[2]); // exactly 2 consumed
        task.m_pAnim = nullptr;
    }

    // Hit level 2/4, player, rand&7 != 0: falls into the
    // normal path (IsPlayer asked again).
    ResetFakes();
    {
        SeedFor(1, [](const std::vector<int>& s) {
            return (s[0] & 7) != 0;
        });
        Task task(4, 1);
        task.StartAnim(Ped());
        assert(g_isPlayerCalls == 2);
        assert(g_getAssocId == 0x1D && task.m_pAnim == Anim());
        task.m_pAnim = nullptr;
    }
    // Hit level 2, non-player, rand even then rand&7 != 0:
    // normal path, third rand decides (odd: start).
    ResetFakes();
    {
        g_isPlayer = false;
        SeedFor(3, [](const std::vector<int>& s) {
            return !(s[0] & 1) && (s[1] & 7) != 0 && (s[2] & 1);
        });
        Task task(2, 3);
        task.StartAnim(Ped());
        assert(g_isPlayerCalls == 2);
        assert(g_getAssocId == 0x1F && task.m_pAnim == Anim());
        task.m_pAnim = nullptr;
    }

    // Special gated path (hit 4, player, rand&7 == 0, dirn 1
    // -> 0x19), existing assoc, anim id 0x6E: deadline =
    // now + hier*1000 - current*1000 + 100; m_pAnim untouched.
    ResetFakes();
    {
        timerMs = 10000;
        Put<int16>(g_anim.b, 0x44, 0x6E);
        Put<float>(g_anim.b, 0x38, 0.1f);  // current time
        Put<float>(g_anim.b, 0x30, 9.0f);  // overwritten with 0
        SeedFor(1, [](const std::vector<int>& s) {
            return (s[0] & 7) == 0;
        });
        Task task(4, 1);
        task.m_pAnim = Blended(); // stale sentinel
        task.StartAnim(Ped());
        assert(g_clearLookCalls == 1 && g_clearAimCalls == 1);
        assert(g_getAssocId == 0x19 && g_blendCalls == 0);
        assert(g_setTimeAnim == g_anim.b && g_setTimeValue == 0.0f);
        assert(Get<float>(g_anim.b, 0x30) == 0.0f);
        assert(Get<float>(g_anim.b, 0x34) == 8.0f);
        assert(Get<uint16>(g_anim.b, 0x46) == 1);
        // 10000 + 250 - 100 + 100 (float rounding of 0.1f*1000
        // is exact enough at this magnitude: 100.00000149 ->
        // truncates the same).
        assert(Get<uint32>(g_ped.b, 0x920) == 10249 ||
               Get<uint32>(g_ped.b, 0x920) == 10250);
        assert(task.m_pAnim == Blended()); // quirk: not stored
        assert(g_finishCbAnim == g_blended.b);
        task.m_pAnim = nullptr;
    }
    // Same, anim id 0x6F also subtracts; other ids add 500.
    for (auto [assocId, expected] :
         {std::pair{0x6F, 10350u}, {0x10, 10750u}}) {
        ResetFakes();
        timerMs = 10000;
        Put<int16>(g_anim.b, 0x44, static_cast<int16>(assocId));
        Put<float>(g_anim.b, 0x38, 0.0f);
        SeedFor(1, [](const std::vector<int>& s) {
            return (s[0] & 7) == 0;
        });
        Task task(4, 3); // dirn 3 -> 0x1B
        task.StartAnim(Ped());
        assert(g_getAssocId == 0x1B);
        assert(Get<uint32>(g_ped.b, 0x920) == expected);
        assert(task.m_pAnim == nullptr);
        assert(g_finishCbAnim == nullptr); // tail on nullptr
    }
    // Special gated, non-player (hit 2, first rand odd):
    // deadline = now + hier*1000 + 500 + jitter.
    ResetFakes();
    {
        g_isPlayer = false;
        timerMs = 20000;
        frameCounter = 1234;
        Put<uint16>(g_ped.b, 0x30, 7);
        SeedFor(1, [](const std::vector<int>& s) { return s[0] & 1; });
        Task task(2, 1);
        task.StartAnim(Ped());
        assert(g_getAssocId == 0x19);
        assert(Get<uint32>(g_ped.b, 0x920) ==
               20000 + 250 + 500 + (1234 + 7) % 1000);
        assert(task.m_pAnim == nullptr);
    }
    // Special gated, no assoc: blend fallback, integer
    // deadline, IsPlayer result discarded (extra call).
    ResetFakes();
    {
        timerMs = 30000;
        frameCounter = 999;
        Put<uint16>(g_ped.b, 0x30, 2);
        g_getAssocResult = nullptr;
        SeedFor(1, [](const std::vector<int>& s) {
            return (s[0] & 7) == 0;
        });
        Task task(4, 1);
        task.StartAnim(Ped());
        assert(g_blendCalls == 1 && g_blendAnim == 0x19 &&
               g_blendDelta == 8.0f);
        assert(task.m_pAnim == Blended());
        assert(g_isPlayerCalls == 2); // gate + discarded call
        assert(Get<uint32>(g_ped.b, 0x920) ==
               30000 + (999 + 2) % 1000 + 1000);
        assert(g_setTimeCalls == 0);
        task.m_pAnim = nullptr;
    }
    // Special gated but ped+0x150 set: nothing but tail cb.
    ResetFakes();
    {
        Put<void*>(g_ped.b, 0x150, g_clump.b);
        SeedFor(1, [](const std::vector<int>& s) {
            return (s[0] & 7) == 0;
        });
        Task task(4, 1);
        task.StartAnim(Ped());
        assert(g_clearLookCalls == 0 && g_clearAimCalls == 0);
        assert(g_getAssocCalls == 0 && g_blendCalls == 0);
        assert(g_finishCbCalls == 1 && g_finishCbAnim == nullptr);
    }
    // Special dirn 2: rand odd -> common path anim 0x22,
    // rand even -> gated anim 0x1A.
    ResetFakes();
    {
        SeedFor(2, [](const std::vector<int>& s) {
            return (s[0] & 7) == 0 && (s[1] & 1);
        });
        Task task(4, 2);
        task.StartAnim(Ped());
        assert(g_getAssocId == 0x22 && task.m_pAnim == Anim());
        assert(g_clearLookCalls == 0);
        assert(Get<uint16>(g_anim.b, 0x46) == 9);
        task.m_pAnim = nullptr;
    }
    ResetFakes();
    {
        timerMs = 5000;
        SeedFor(2, [](const std::vector<int>& s) {
            return (s[0] & 7) == 0 && !(s[1] & 1);
        });
        Task task(4, 2);
        task.StartAnim(Ped());
        assert(g_getAssocId == 0x1A && g_clearLookCalls == 1);
        assert(task.m_pAnim == nullptr); // gated assoc not stored
    }
    // Special dirn other, hit 2 -> gated 0x14, no extra rand.
    ResetFakes();
    {
        auto seq = SeedFor(2, [](const std::vector<int>& s) {
            return (s[0] & 7) == 0;
        });
        Task task(2, 9);
        task.StartAnim(Ped());
        assert(g_getAssocId == 0x14 && g_clearLookCalls == 1);
        assert(std::rand() == seq[1]); // exactly 1 consumed
    }
    // Special dirn other, hit 4: rand odd -> 0x25 common;
    // even+odd -> 0x20 common; even+even -> 0x13 gated.
    ResetFakes();
    {
        SeedFor(2, [](const std::vector<int>& s) {
            return (s[0] & 7) == 0 && (s[1] & 1);
        });
        Task task(4, 9);
        task.StartAnim(Ped());
        assert(g_getAssocId == 0x25 && task.m_pAnim == Anim());
        task.m_pAnim = nullptr;
    }
    ResetFakes();
    {
        SeedFor(3, [](const std::vector<int>& s) {
            return (s[0] & 7) == 0 && !(s[1] & 1) && (s[2] & 1);
        });
        Task task(4, 9);
        task.StartAnim(Ped());
        assert(g_getAssocId == 0x20 && task.m_pAnim == Anim());
        task.m_pAnim = nullptr;
    }
    ResetFakes();
    {
        SeedFor(3, [](const std::vector<int>& s) {
            return (s[0] & 7) == 0 && !(s[1] & 1) && !(s[2] & 1);
        });
        Task task(4, 9);
        task.StartAnim(Ped());
        assert(g_getAssocId == 0x13 && g_clearLookCalls == 1);
        assert(task.m_pAnim == nullptr);
    }

    // ProcessPed: finished -> true; anim -> false; otherwise
    // StartAnim then plain false even if the finish callback
    // flips m_bIsFinished synchronously (quirk).
    ResetFakes();
    {
        Task task(1, 1);
        task.m_bIsFinished = true;
        assert(task.ProcessPed(Ped()));
        assert(g_getAssocCalls == 0);
    }
    ResetFakes();
    {
        Task task(1, 1);
        task.m_pAnim = Anim();
        assert(!task.ProcessPed(Ped()));
        assert(g_getAssocCalls == 0);
        task.m_pAnim = nullptr;
    }
    ResetFakes();
    {
        g_finishCbFlipsFinished = true;
        Task task(1, 1);
        assert(!task.ProcessPed(Ped())); // plain false
        assert(task.m_bIsFinished && task.m_pAnim == Anim());
        task.m_pAnim = nullptr;
    }

    std::printf("all tests passed\n");
    return 0;
}
