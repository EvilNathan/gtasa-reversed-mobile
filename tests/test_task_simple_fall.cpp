// Host tests for CTaskSimpleFall
// (source/game/Task/TaskSimpleFall.cpp). Recording fakes for
// every external; stubs for already-reversed symbols are weak
// (attribute in front of the out-of-line definition), base /
// not-yet-reversed ones with weak inert stubs in
// collision_stubs.cpp are strong. No libc/libm/std:: or
// vtable/typeinfo stubs for this class. Reversed != verified:
// these tests pin the behaviour read from the disassembly,
// not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>
#include <vector>

#include "game/Task/TaskSimpleFall.h"

namespace {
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

Raw g_ped, g_clump, g_animA, g_animB, g_animC, g_pad, g_hierarchy;
void* g_assoc[512] = {};
void* g_firstAssoc = nullptr;
uint32 g_firstFlags = 0;
int g_getAssocCalls = 0, g_firstCalls = 0, g_blendCalls = 0;
int32 g_blendGroup = -1, g_blendAnim = -1;
void* g_blendClump = nullptr, *g_blendResult = nullptr;
float g_blendDelta = 0;
int g_finishCbCalls = 0, g_setTimeCalls = 0;
void* g_finishCbAnim = nullptr, *g_finishCbFn = nullptr,
      *g_finishCbData = nullptr;
void* g_setTimeAnim = nullptr;
float g_setTimeValue = -1;
bool g_isPlayer = false;
int g_isPlayerCalls = 0, g_padCalls = 0;
void* g_padResult = nullptr;
std::vector<std::size_t> g_allocSizes;
int g_deleteCalls = 0, g_baseCtorCalls = 0, g_baseDtorCalls = 0;

void ResetFakes() {
    for (Raw* r : {&g_ped, &g_clump, &g_animA, &g_animB, &g_animC,
                   &g_pad, &g_hierarchy})
        std::memset(r->b, 0, sizeof(r->b));
    std::memset(g_assoc, 0, sizeof(g_assoc));
    g_firstAssoc = nullptr;
    g_firstFlags = 0;
    g_getAssocCalls = g_firstCalls = g_blendCalls = 0;
    g_blendGroup = g_blendAnim = -1;
    g_blendClump = nullptr;
    g_blendResult = g_animC.b;
    g_blendDelta = 0;
    g_finishCbCalls = g_setTimeCalls = 0;
    g_finishCbAnim = g_finishCbFn = g_finishCbData = nullptr;
    g_setTimeAnim = nullptr;
    g_setTimeValue = -1;
    g_isPlayer = false;
    g_isPlayerCalls = g_padCalls = 0;
    g_padResult = g_pad.b;
    g_allocSizes.clear();
    g_deleteCalls = g_baseCtorCalls = g_baseDtorCalls = 0;
    Put<void*>(g_ped.b, 0x20, g_clump.b); // clump sentinel
    Put<void*>(g_animA.b, 0x28, g_hierarchy.b);
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
using Task = CTaskSimpleFall;
CAnimBlendAssociation* AnimA() {
    return reinterpret_cast<CAnimBlendAssociation*>(g_animA.b);
}
Task MakeTask(int32 anim = 0x7C, int32 group = 3,
              uint32 pause = 1000) {
    return Task(static_cast<AnimationId>(anim),
                static_cast<AssocGroupId>(group), pause);
}

// Event fake: vtable slot 2 / slot 3 (dtor takes 0/1).
struct FakeEvent {
    int32 type2 = 0, type3 = 0;
    mutable int calls2 = 0, calls3 = 0;
    virtual ~FakeEvent() = default;
    virtual int32 Slot2() const {
        ++calls2;
        return type2;
    }
    virtual int32 Slot3() const {
        ++calls3;
        return type3;
    }
};
const CEvent* AsEvent(const FakeEvent& e) {
    return reinterpret_cast<const CEvent*>(&e);
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
float timeStep asm("_ZN6CTimer12ms_fTimeStepE") = 1.0f;
char taskSimpleTypeInfo[32] asm("_ZTI11CTaskSimple");
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void* StubGetAssoc(void* clump, uint32 anim)
    asm("_Z30RpAnimBlendClumpGetAssociationP7RpClumpj");
__attribute__((weak)) void* StubGetAssoc(void* clump, uint32 anim) {
    ++g_getAssocCalls;
    assert(clump == g_clump.b);
    return anim < 512 ? g_assoc[anim] : nullptr;
}
__attribute__((weak)) void* StubGetFirst(void* clump, uint32 flags)
    asm("_Z35RpAnimBlendClumpGetFirstAssociationP7RpClumpj");
__attribute__((weak)) void* StubGetFirst(void* clump, uint32 flags) {
    ++g_firstCalls;
    assert(clump == g_clump.b);
    g_firstFlags = flags;
    return g_firstAssoc;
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
__attribute__((weak)) void StubSetFinishCb(void* anim, void* fn,
                                            void* data)
    asm("_ZN21CAnimBlendAssociation17SetFinishCallbackEPFvPS_PvES1_");
__attribute__((weak)) void StubSetFinishCb(void* anim, void* fn,
                                            void* data) {
    ++g_finishCbCalls;
    g_finishCbAnim = anim;
    g_finishCbFn = fn;
    g_finishCbData = data;
}
__attribute__((weak)) void StubSetTime(void* anim, float time)
    asm("_ZN21CAnimBlendAssociation14SetCurrentTimeEf");
__attribute__((weak)) void StubSetTime(void* anim, float time) {
    ++g_setTimeCalls;
    g_setTimeAnim = anim;
    g_setTimeValue = time;
}
__attribute__((weak)) bool StubIsPlayer(const void*)
    asm("_ZNK4CPed8IsPlayerEv");
__attribute__((weak)) bool StubIsPlayer(const void*) {
    ++g_isPlayerCalls;
    return g_isPlayer;
}
__attribute__((weak)) void* StubGetPad(void*)
    asm("_ZN10CPlayerPed16GetPadFromPlayerEv");
__attribute__((weak)) void* StubGetPad(void*) {
    ++g_padCalls;
    return g_padResult;
}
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
void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
void StubSerialize(void*) asm("_ZN5CTask9SerializeEv");
void StubSerialize(void*) {}
void* StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* StubTaskNew(std::size_t size) {
    g_allocSizes.push_back(size);
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size); // poison: untouched bytes visible
    return p;
}
void StubTaskDelete(void* p) asm("_ZN5CTaskdlEPv");
void StubTaskDelete(void* p) {
    ++g_deleteCalls;
    std::free(p);
}
} // extern "C"

int main() {
    // Ctor / Clone / GetTaskType / statics.
    ResetFakes();
    assert(Task::ms_fFallingLoopStart == 0.0f);
    assert(Task::ms_fFallingLoopEnd == 0.667f);
    {
        Task* task = new Task(static_cast<AnimationId>(0x7C),
                              static_cast<AssocGroupId>(3), 1234);
        assert(task->GetTaskType() == 207);
        assert(!task->m_bIsFinished && task->m_animID == 0x7C &&
               task->m_animGroup == 3 && task->m_pAnim == nullptr);
        assert(task->m_nPauseLength == 1234 &&
               task->m_nPauseCountdown == 1234);
        assert(task->m_pParent == nullptr);
        for (int i : {0x11, 0x12, 0x13, 0x1C, 0x1D, 0x1E, 0x1F})
            assert(Get<uint8>(task, i) == 0xAB); // untouched pad
        assert(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x30);
        task->m_bIsFinished = true;
        task->m_nPauseCountdown = 5;
        task->m_pAnim = AnimA();
        Task* clone = static_cast<Task*>(task->Clone());
        assert(clone->m_animID == 0x7C && clone->m_animGroup == 3);
        assert(!clone->m_bIsFinished && clone->m_pAnim == nullptr);
        assert(clone->m_nPauseLength == 1234 &&
               clone->m_nPauseCountdown == 1234); // reset by ctor
        delete clone;
        assert(g_deleteCalls == 1);
        task->m_pAnim = nullptr;
        delete task;
        assert(g_deleteCalls == 2 && g_finishCbCalls == 0);
    }

    // Dtor: live anim gets default callback, not nulled.
    ResetFakes();
    {
        alignas(Task) char buf[sizeof(Task)];
        Task* task = ::new (buf) Task(static_cast<AnimationId>(0x7C),
                                      static_cast<AssocGroupId>(3),
                                      1000);
        task->m_pAnim = AnimA();
        task->~Task();
        assert(g_finishCbCalls == 1 && g_finishCbAnim == g_animA.b &&
               g_finishCbFn ==
                   reinterpret_cast<void*>(&StubDefaultCb) &&
               g_finishCbData == nullptr);
        assert(task->m_pAnim == AnimA());
        assert(g_baseDtorCalls == 1);
    }

    // FinishAnimFallCB ignores anim, unchecked data.
    ResetFakes();
    {
        Task task = MakeTask();
        task.m_pAnim = AnimA();
        Task::FinishAnimFallCB(nullptr, &task);
        assert(task.m_pAnim == nullptr && task.m_bIsFinished);
        task.m_pAnim = nullptr;
    }

    // StartAnim gate + 0xBF reuse paths.
    ResetFakes();
    {
        Task task = MakeTask(0xBF);
        Put<void*>(g_ped.b, 0x150, g_clump.b);
        assert(!task.StartAnim(Ped()));
        assert(g_getAssocCalls == 0 && task.m_pAnim == nullptr);
        Put<void*>(g_ped.b, 0x150, nullptr);
        assert(task.StartAnim(Ped())); // neither 0x69 nor 0x6A
        assert(task.m_pAnim == nullptr && g_finishCbCalls == 0);
        g_assoc[0x6A] = g_animB.b;
        assert(task.StartAnim(Ped()));
        assert(task.m_pAnim ==
               reinterpret_cast<CAnimBlendAssociation*>(g_animB.b));
        assert(g_finishCbCalls == 1 && g_finishCbData == &task &&
               g_finishCbFn == reinterpret_cast<void*>(
                                   &Task::FinishAnimFallCB));
        g_assoc[0x69] = g_animA.b; // 0x69 wins over 0x6A
        assert(task.StartAnim(Ped()) && task.m_pAnim == AnimA());
        assert(g_setTimeCalls == 0 && g_blendCalls == 0);
        task.m_pAnim = nullptr;
    }
    // StartAnim existing anim: reset fields/flags.
    ResetFakes();
    {
        Task task = MakeTask(0x55, 7);
        g_assoc[0x55] = g_animA.b;
        Put<float>(g_animA.b, 0x30, 2.0f);
        Put<float>(g_animA.b, 0x34, -1.0f);
        Put<uint16>(g_animA.b, 0x46, 0x8008);
        assert(task.StartAnim(Ped()));
        assert(g_setTimeCalls == 1 && g_setTimeAnim == g_animA.b &&
               g_setTimeValue == 0.0f);
        assert(Get<float>(g_animA.b, 0x30) == 0.0f &&
               Get<float>(g_animA.b, 0x34) == 8.0f);
        assert(Get<uint16>(g_animA.b, 0x46) == 0x8005);
        assert(g_blendCalls == 0 && g_finishCbCalls == 1);
        task.m_pAnim = nullptr;
    }
    // StartAnim blend path (+0x6A time quirk).
    for (int32 anim : {0x55, 0x6A}) {
        ResetFakes();
        Task task = MakeTask(anim, 7);
        Put<uint16>(g_animC.b, 0x46, 0x8008);
        assert(task.StartAnim(Ped()));
        assert(g_blendCalls == 1 && g_blendGroup == 7 &&
               g_blendAnim == anim && g_blendDelta == 8.0f &&
               g_blendClump == g_clump.b);
        assert(Get<uint16>(g_animC.b, 0x46) == 0x8004);
        assert(g_finishCbCalls == 1 && g_finishCbAnim == g_animC.b);
        if (anim == 0x6A)
            assert(g_setTimeCalls == 1 && g_setTimeValue == 0.4f);
        else
            assert(g_setTimeCalls == 0);
        task.m_pAnim = nullptr;
    }

    // MakeAbortable priority 2: -1000s, m_pAnim untouched.
    ResetFakes();
    {
        Task task = MakeTask(0x55);
        task.m_pAnim = AnimA();
        g_assoc[0x7D] = g_animB.b;
        g_assoc[0x55] = g_animC.b;
        Put<float>(g_animB.b, 0x34, 1.0f);
        Put<float>(g_animC.b, 0x34, 1.0f);
        Put<float>(g_animA.b, 0x34, 1.0f);
        assert(task.MakeAbortable(Ped(), 2, nullptr));
        assert(Get<float>(g_animB.b, 0x34) == -1000.0f);
        assert(Get<float>(g_animC.b, 0x34) == -1000.0f);
        assert(Get<float>(g_animA.b, 0x34) == 1.0f);
        assert(task.m_pAnim == AnimA() && g_finishCbCalls == 0);
        assert(task.m_bIsFinished && task.m_nPauseCountdown == 0);
        task.m_pAnim = nullptr;
    }
    // Priority 2 with only 0x7C, and with no fall anim at all.
    ResetFakes();
    {
        Task task = MakeTask(0x55);
        g_assoc[0x7C] = g_animB.b;
        assert(task.MakeAbortable(Ped(), 2, nullptr));
        assert(Get<float>(g_animB.b, 0x34) == -1000.0f);
        ResetFakes();
        Task task2 = MakeTask(0x55);
        assert(task2.MakeAbortable(Ped(), 2, nullptr));
        assert(g_getAssocCalls == 3); // 0x7D, 0x7C, m_animID
    }
    // Other priorities: lookup still runs, then false.
    ResetFakes();
    {
        Task task = MakeTask();
        assert(!task.MakeAbortable(Ped(), 0, nullptr));
        assert(g_getAssocCalls == 2 && !task.m_bIsFinished);
        assert(!task.MakeAbortable(Ped(), 1, nullptr)); // no event
    }
    // Priority 1 event types and blend deltas.
    struct Case {
        int32 type2, type3;
        float pedFloat;
        bool ok;
        float delta;
    };
    for (Case c : {Case{9, 0, 0.5f, true, -2.0f},
                   Case{9, 0, 1.0f, false, 0.0f},
                   Case{66, 0, 0.0f, true, -8.0f},
                   Case{0, 71, 0.0f, true, -2.0f},
                   Case{93, 0, 0.0f, true, -8.0f},
                   Case{1, 2, 0.0f, false, 0.0f}}) {
        ResetFakes();
        Task task = MakeTask();
        task.m_pAnim = AnimA();
        g_assoc[0x7D] = g_animB.b;
        Put<float>(g_ped.b, 0x6AC, c.pedFloat);
        FakeEvent event;
        event.type2 = c.type2;
        event.type3 = c.type3;
        assert(task.MakeAbortable(Ped(), 1, AsEvent(event)) == c.ok);
        if (c.ok) {
            assert(Get<float>(g_animB.b, 0x34) == c.delta);
            assert(Get<float>(g_animA.b, 0x34) == c.delta);
            assert(task.m_pAnim == nullptr && task.m_bIsFinished &&
                   task.m_nPauseCountdown == 0);
            assert(g_finishCbCalls == 1 &&
                   g_finishCbFn ==
                       reinterpret_cast<void*>(&StubDefaultCb));
        } else {
            assert(task.m_pAnim == AnimA() && !task.m_bIsFinished);
            assert(g_finishCbCalls == 0);
            task.m_pAnim = nullptr;
        }
        assert(event.calls2 >= 1); // repeated virtual calls
    }

    // ProcessPed normal: starts anim, ProcessFall, false; ped
    // bits set. Finished without flag bits: no restart.
    ResetFakes();
    timeStep = 1.0f;
    {
        Task task = MakeTask(0x55, 7);
        g_assoc[0x55] = g_animA.b;
        assert(!task.ProcessPed(Ped()));
        assert(task.m_pAnim == AnimA() && g_isPlayerCalls == 1);
        assert(Get<uint32>(g_ped.b, 0x698) & 8);
        assert(Get<uint64>(g_ped.b, 0x58C) & 0x100000);
        task.m_bIsFinished = true;
        task.m_pAnim = nullptr;
        int before = g_getAssocCalls;
        assert(!task.ProcessPed(Ped())); // flags 0: no countdown
        assert(g_getAssocCalls == before); // ProcessFall exits early
        assert(task.m_nPauseCountdown == 1000);
    }
    // Countdown expiry and partial decrement (dec = 20).
    ResetFakes();
    {
        Task task = MakeTask(0x7C, 3, 20);
        task.m_bIsFinished = true;
        Put<uint64>(g_ped.b, 0x584, 1);
        assert(task.ProcessPed(Ped()));
        assert(task.m_nPauseCountdown == 0);
        Task task2 = MakeTask(0x7C, 3, 100);
        task2.m_bIsFinished = true;
        Put<uint64>(g_ped.b, 0x584, uint64(8) << 48); // bit 51
        assert(!task2.ProcessPed(Ped()));
        assert(task2.m_nPauseCountdown == 80);
    }
    // >500 player-pad shortcut and its gates.
    ResetFakes();
    g_isPlayer = true;
    {
        Task task = MakeTask(0x7C, 3, 1000);
        task.m_bIsFinished = true;
        Put<uint64>(g_ped.b, 0x584, 1);
        assert(!task.ProcessPed(Ped()));
        assert(task.m_nPauseCountdown == 480); // 500 - 20
        assert(g_padCalls == 2);
    }
    for (int gate = 0; gate < 5; ++gate) {
        ResetFakes();
        g_isPlayer = gate != 0;
        Task task = MakeTask(0x7C, 3, 1000);
        task.m_bIsFinished = true;
        Put<uint64>(g_ped.b, 0x584, 1);
        if (gate == 1)
            Put<uint8>(g_ped.b, 0x58C, 0x40);
        if (gate == 2)
            Put<int32>(g_ped.b, 0x54C, 0x3F);
        if (gate == 3)
            g_padResult = nullptr;
        if (gate == 4)
            Put<uint16>(g_pad.b, 0x110, 1);
        assert(!task.ProcessPed(Ped()));
        assert(task.m_nPauseCountdown == 980);
        if (gate == 3)
            assert(g_padCalls == 1);
        if (gate == 4)
            assert(g_padCalls == 2);
    }

    // ProcessFall player loop restart via first association
    // (id 0x7D masks to 0x7C).
    ResetFakes();
    g_isPlayer = true;
    {
        Task task = MakeTask();
        Put<uint64>(g_ped.b, 0x584, uint64(1) << 36);
        g_firstAssoc = g_animA.b;
        Put<int16>(g_animA.b, 0x44, 0x7D);
        Put<float>(g_animA.b, 0x30, 0.5f);
        Put<float>(g_animA.b, 0x34, 1.0f);
        Put<float>(g_animA.b, 0x38, 0.8f);
        Put<float>(g_animA.b, 0x40, 0.1f);
        task.ProcessFall(Ped());
        assert(g_firstFlags == 0x10);
        assert(g_setTimeCalls == 1 && g_setTimeValue == 0.0f);
        assert(Get<uint16>(g_animA.b, 0x46) & 1);
        // Each loop gate blocks the restart.
        for (int gate = 0; gate < 4; ++gate) {
            ResetFakes();
            g_isPlayer = true;
            Put<uint64>(g_ped.b, 0x584, uint64(1) << 36);
            g_firstAssoc = g_animA.b;
            Put<int16>(g_animA.b, 0x44, 0x7C);
            Put<float>(g_animA.b, 0x30, gate == 0 ? 0.3f : 0.5f);
            Put<float>(g_animA.b, 0x34, gate == 1 ? -1.0f : 1.0f);
            Put<float>(g_animA.b, 0x38, gate == 2 ? 0.667f : 0.8f);
            Put<float>(g_animA.b, 0x40, gate == 3 ? 0.2f : 0.1f);
            task.ProcessFall(Ped());
            assert(g_setTimeCalls == 0);
        }
    }
    // ProcessFall player: no fall anim, first past 80% blends.
    for (uint8 highByte : {uint8(0), uint8(8)}) {
        ResetFakes();
        g_isPlayer = true;
        Task task = MakeTask();
        Put<uint64>(g_ped.b, 0x584, uint64(1) << 63); // sign bit
        g_firstAssoc = g_animA.b;
        Put<int16>(g_animA.b, 0x44, 0x10);
        Put<float>(g_hierarchy.b, 0x18, 1.0f);
        Put<float>(g_animA.b, 0x38, 0.9f);
        Put<uint8>(g_animA.b, 0x47, highByte);
        task.ProcessFall(Ped());
        assert(g_blendCalls == 1 && g_blendGroup == 0 &&
               g_blendAnim == (highByte ? 0x7D : 0x7C) &&
               g_blendDelta == 8.0f);
        // At/under 80%: nothing.
        ResetFakes();
        g_isPlayer = true;
        Put<uint64>(g_ped.b, 0x584, uint64(1) << 36);
        g_firstAssoc = g_animA.b;
        Put<int16>(g_animA.b, 0x44, 0x10);
        Put<float>(g_hierarchy.b, 0x18, 1.0f);
        Put<float>(g_animA.b, 0x38, 0.8f);
        task.ProcessFall(Ped());
        assert(g_blendCalls == 0);
    }
    // ProcessFall non-player: speed 3, bit 36 cleared.
    ResetFakes();
    {
        Task task = MakeTask();
        Put<uint64>(g_ped.b, 0x584, 1 | (uint64(1) << 36));
        g_assoc[0x7D] = g_animB.b; // 0x7C missing, 0x7D used
        task.ProcessFall(Ped());
        assert(Get<float>(g_animB.b, 0x3C) == 3.0f);
        assert(!(Get<uint64>(g_ped.b, 0x584) & (uint64(1) << 36)));
        // No fall anim: first-assoc flag bit 0 gates clearing.
        for (uint8 flagByte : {uint8(0), uint8(1)}) {
            ResetFakes();
            Put<uint64>(g_ped.b, 0x584, 1 | (uint64(1) << 36));
            g_firstAssoc = g_animA.b;
            Put<uint8>(g_animA.b, 0x46, flagByte);
            task.ProcessFall(Ped());
            bool cleared =
                !(Get<uint64>(g_ped.b, 0x584) & (uint64(1) << 36));
            assert(cleared == (flagByte == 0));
        }
        // Bit 1 set / no high flag: early return, no lookups.
        for (uint64 flags :
             {uint64(3) | (uint64(1) << 36), uint64(1)}) {
            ResetFakes();
            Put<uint64>(g_ped.b, 0x584, flags);
            task.ProcessFall(Ped());
            assert(g_getAssocCalls == 0 && g_firstCalls == 0);
        }
    }

    std::printf("test_task_simple_fall: OK\n");
    return 0;
}
