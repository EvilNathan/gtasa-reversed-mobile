// Host tests for CTaskSimpleLand
// (source/game/Task/TaskSimpleLand.cpp). Recording fakes for
// every external; stubs for already-reversed symbols are weak
// (attribute in front), the base/serialize ones are strong and
// live only here. No libc/libm/std::/global new/delete stubs;
// the base class typeinfo is provided like the other task
// tests. Reversed != verified: these tests pin the behaviour
// read from the disassembly, not device behaviour.
#undef NDEBUG // asserts carry side effects; suite builds Release
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "game/Task/TaskSimpleLand.h"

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
bool Near(float a, float b) { return std::fabs(a - b) < 1e-4f; }

Raw g_matrix, g_clump, g_pad;
Raw g_anims[16];
int g_animCount = 0;
void* g_assoc[256] = {};
void* NewAnim(int id = 0) {
    Raw& anim = g_anims[g_animCount++ % 16];
    std::memset(anim.b, 0, sizeof(anim.b));
    Put<int16>(anim.b, 0x44, static_cast<int16>(id));
    Put<float>(anim.b, 0x3C, 1.0f); // speed
    return anim.b;
}

bool g_isPlayer = false;
bool g_sprint = false;
int g_blendCalls = 0, g_blendGroup = -1, g_blendId = -1;
float g_blendDelta = 0;
void* g_blendResult = nullptr;
bool g_blendReturnsNull = false;
int g_finishCb = 0, g_deleteCb = 0;
void* g_lastFinishAnim = nullptr;
void* g_lastFinishFn = nullptr;
void* g_lastFinishData = nullptr;
void* g_lastDeleteFn = nullptr;
int g_setTimeCalls = 0;
void* g_setTimeAnims[4] = {};
float g_setTimeValue = -1;
int g_rotateCalls = 0;
void* g_rotateMatrix = nullptr;
float g_rotateHeading = 0;
int g_fatCalls = 0, g_fatArg = -1;
float g_fatResult = 1.0f;
int g_sprintCalls = 0, g_sprintArg = -1;
void* g_sprintPad = nullptr;
int g_fence = 0;
std::vector<char> g_saved;
int g_serializeError[2] = {0, 0};

void Reset() {
    g_animCount = 0;
    std::memset(g_assoc, 0, sizeof(g_assoc));
    std::memset(g_matrix.b, 0, sizeof(g_matrix.b));
    g_isPlayer = false;
    g_sprint = false;
    g_blendCalls = 0;
    g_blendGroup = g_blendId = -1;
    g_blendDelta = 0;
    g_blendResult = nullptr;
    g_blendReturnsNull = false;
    g_finishCb = g_deleteCb = 0;
    g_lastFinishAnim = g_lastFinishFn = g_lastFinishData = nullptr;
    g_lastDeleteFn = nullptr;
    g_setTimeCalls = 0;
    g_setTimeValue = -1;
    g_rotateCalls = 0;
    g_rotateMatrix = nullptr;
    g_rotateHeading = 0;
    g_fatCalls = 0;
    g_fatArg = -1;
    g_fatResult = 1.0f;
    g_sprintCalls = 0;
    g_sprintArg = -1;
    g_sprintPad = nullptr;
    g_fence = 0;
    g_saved.clear();
    g_serializeError[0] = g_serializeError[1] = 0;
}

void SetupPed(Raw& ped) {
    std::memset(ped.b, 0, sizeof(ped.b));
    Put<void*>(ped.b, 0x18, g_matrix.b);
    Put<void*>(ped.b, 0x20, g_clump.b);
    Put<uint64>(ped.b, 0x584, uint64(0x400));
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
uint8 useDataFence asm("UseDataFence") = 0;
char taskSimpleTypeInfo[32] asm("_ZTI11CTaskSimple");
} // extern "C"

// --- strong stubs (base not reversed yet / serialize) ------------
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
void* StubTaskNew(std::size_t size) { return std::malloc(size); }
void StubTaskDelete(void* p) asm("_ZN5CTaskdlEPv");
void StubTaskDelete(void* p) { std::free(p); }
void StubAddFence() asm("_Z12AddDataFencev");
void StubAddFence() { ++g_fence; }
void StubSave(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void StubSave(void* data, int32 size) {
    const char* p = static_cast<char*>(data);
    g_saved.insert(g_saved.end(), p, p + size);
}
void StubSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");
void StubSerializeError(int32 expected, int32 actual) {
    g_serializeError[0] = expected;
    g_serializeError[1] = actual;
}
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void* StubBlend(void*, int group, int id,
                                      float delta)
    asm("_ZN12CAnimManager14BlendAnimationEP7RpClump12AssocGroupId11AnimationIdf");
__attribute__((weak)) void* StubBlend(void*, int group, int id,
                                      float delta) {
    ++g_blendCalls;
    g_blendGroup = group;
    g_blendId = id;
    g_blendDelta = delta;
    g_blendResult = g_blendReturnsNull ? nullptr : NewAnim(id);
    return g_blendResult;
}
__attribute__((weak)) void* StubGetAssoc(void*, uint32 id)
    asm("_Z30RpAnimBlendClumpGetAssociationP7RpClumpj");
__attribute__((weak)) void* StubGetAssoc(void*, uint32 id) {
    return id < 256 ? g_assoc[id] : nullptr;
}
__attribute__((weak)) void StubSetFinish(void* anim, void* fn,
                                         void* data)
    asm("_ZN21CAnimBlendAssociation17SetFinishCallbackEPFvPS_PvES1_");
__attribute__((weak)) void StubSetFinish(void* anim, void* fn,
                                         void* data) {
    ++g_finishCb;
    g_lastFinishAnim = anim;
    g_lastFinishFn = fn;
    g_lastFinishData = data;
}
__attribute__((weak)) void StubSetDelete(void*, void* fn, void*)
    asm("_ZN21CAnimBlendAssociation17SetDeleteCallbackEPFvPS_PvES1_");
__attribute__((weak)) void StubSetDelete(void*, void* fn, void*) {
    ++g_deleteCb;
    g_lastDeleteFn = fn;
}
__attribute__((weak)) void StubSetCurrentTime(void* anim, float t)
    asm("_ZN21CAnimBlendAssociation14SetCurrentTimeEf");
__attribute__((weak)) void StubSetCurrentTime(void* anim, float t) {
    if (g_setTimeCalls < 4)
        g_setTimeAnims[g_setTimeCalls] = anim;
    ++g_setTimeCalls;
    g_setTimeValue = t;
}
__attribute__((weak)) void StubDefaultCb(void*, void*)
    asm("_ZN20CDefaultAnimCallback13DefaultAnimCBEP21CAnimBlendAssociationPv");
__attribute__((weak)) void StubDefaultCb(void*, void*) {}
__attribute__((weak)) bool StubIsPlayer(const void*)
    asm("_ZNK4CPed8IsPlayerEv");
__attribute__((weak)) bool StubIsPlayer(const void*) {
    return g_isPlayer;
}
__attribute__((weak)) void* StubGetPad(void*)
    asm("_ZN10CPlayerPed16GetPadFromPlayerEv");
__attribute__((weak)) void* StubGetPad(void*) { return g_pad.b; }
__attribute__((weak)) bool StubGetSprint(void* pad, int32 player)
    asm("_ZN4CPad9GetSprintEi");
__attribute__((weak)) bool StubGetSprint(void* pad, int32 player) {
    ++g_sprintCalls;
    g_sprintPad = pad;
    g_sprintArg = player;
    return g_sprint;
}
__attribute__((weak)) float StubFat(int32 ability)
    asm("_ZN6CStats23GetFatAndMuscleModifierE17eStatModAbilities");
__attribute__((weak)) float StubFat(int32 ability) {
    ++g_fatCalls;
    g_fatArg = ability;
    return g_fatResult;
}
__attribute__((weak)) void StubRotate(void* matrix, float heading)
    asm("_ZN7CMatrix14SetRotateZOnlyEf");
__attribute__((weak)) void StubRotate(void* matrix, float heading) {
    ++g_rotateCalls;
    g_rotateMatrix = matrix;
    g_rotateHeading = heading;
}
} // extern "C"

int main() {
    Raw ped;

    // Ctor: anim id stored, first-time set, dont-play only for
    // -1, top flag bits preserved (allocation pre-filled).
    {
        Reset();
        alignas(8) char buf[sizeof(CTaskSimpleLand)];
        std::memset(buf, 0xE0, sizeof(buf));
        CTaskSimpleLand* task = ::new (buf) CTaskSimpleLand(
            static_cast<AnimationId>(24));
        assert(task->m_pAnim == nullptr);
        assert(task->m_animID == 24);
        assert(task->m_flags1C == (0xE0 | 0x4));
        assert(task->GetTaskType() == 242);
        task->~CTaskSimpleLand();
        assert(g_finishCb == 0); // no anim, no callback reset

        CTaskSimpleLand noAnim(static_cast<AnimationId>(-1));
        assert(noAnim.m_bDontPlayAnim);
        assert(noAnim.m_bFirstTime);
        assert(!noAnim.m_bIsFinished);
    }

    // Clone copies only the anim id.
    {
        Reset();
        CTaskSimpleLand task(static_cast<AnimationId>(10));
        task.m_pAnim =
            static_cast<CAnimBlendAssociation*>(NewAnim(10));
        task.m_flags1C = 0x1;
        CTask* clone = task.Clone();
        CTaskSimpleLand* land =
            static_cast<CTaskSimpleLand*>(clone);
        assert(land->m_animID == 10);
        assert(land->m_pAnim == nullptr);
        assert(land->m_bFirstTime && !land->m_bIsFinished);
        delete clone;
        task.m_pAnim = nullptr;
    }

    // Dtor resets only the finish callback.
    {
        Reset();
        void* anim = NewAnim(24);
        {
            CTaskSimpleLand task(static_cast<AnimationId>(24));
            task.m_pAnim =
                static_cast<CAnimBlendAssociation*>(anim);
        }
        assert(g_finishCb == 1);
        assert(g_lastFinishAnim == anim);
        assert(g_lastFinishData == nullptr);
        assert(g_deleteCb == 0);
    }

    // MakeAbortable: priority gate, anim kill, ped flag clear.
    {
        Reset();
        SetupPed(ped);
        CTaskSimpleLand task(static_cast<AnimationId>(24));
        void* anim = NewAnim(24);
        task.m_pAnim = static_cast<CAnimBlendAssociation*>(anim);
        assert(!task.MakeAbortable(
            reinterpret_cast<CPed*>(ped.b), 1, nullptr));
        assert(task.m_pAnim != nullptr);
        assert(task.MakeAbortable(
            reinterpret_cast<CPed*>(ped.b), 2, nullptr));
        assert(Near(Get<float>(anim, 0x34), -1000.0f));
        assert(Get<uint16>(anim, 0x46) & 0x4);
        assert(g_finishCb == 1 && g_deleteCb == 1);
        assert(g_lastFinishData == nullptr);
        assert(task.m_pAnim == nullptr);
        assert(!(Get<uint64>(ped.b, 0x584) & 0x400));
        // No anim: still clears the ped flag, returns true.
        Put<uint64>(ped.b, 0x584, uint64(0x400));
        assert(task.MakeAbortable(
            reinterpret_cast<CPed*>(ped.b), 2, nullptr));
        assert(!(Get<uint64>(ped.b, 0x584) & 0x400));
    }

    // FinishAnimLandCB: task finished + anim nulled; ids
    // 0x77/10 get blend delta -100, others untouched; nulls ok.
    {
        Reset();
        CTaskSimpleLand task(static_cast<AnimationId>(24));
        void* anim = NewAnim(0x77);
        task.m_pAnim = static_cast<CAnimBlendAssociation*>(anim);
        CTaskSimpleLand::FinishAnimLandCB(
            static_cast<CAnimBlendAssociation*>(anim), &task);
        assert(task.m_pAnim == nullptr);
        assert(task.m_bIsFinished);
        assert(Near(Get<float>(anim, 0x34), -100.0f));

        void* anim10 = NewAnim(10);
        Put<float>(anim10, 0x34, 5.0f);
        CTaskSimpleLand::FinishAnimLandCB(
            static_cast<CAnimBlendAssociation*>(anim10), nullptr);
        assert(Near(Get<float>(anim10, 0x34), -100.0f));

        void* anim24 = NewAnim(24);
        Put<float>(anim24, 0x34, 5.0f);
        CTaskSimpleLand::FinishAnimLandCB(
            static_cast<CAnimBlendAssociation*>(anim24), nullptr);
        assert(Near(Get<float>(anim24, 0x34), 5.0f));
        CTaskSimpleLand::FinishAnimLandCB(nullptr, nullptr);
    }

    // Foot landed thresholds (right 0.1, left 0.2).
    {
        Reset();
        CTaskSimpleLand task(static_cast<AnimationId>(24));
        assert(!task.RightFootLanded());
        assert(!task.LeftFootLanded());
        void* anim = NewAnim(24);
        task.m_pAnim = static_cast<CAnimBlendAssociation*>(anim);
        Put<float>(anim, 0x38, 0.05f); // current time
        Put<float>(anim, 0x40, 0.05f); // time step
        assert(!task.RightFootLanded());
        Put<float>(anim, 0x38, 0.14f);
        assert(task.RightFootLanded());  // 0.14-0.05 < 0.1
        assert(!task.LeftFootLanded());  // 0.14 < 0.2
        Put<float>(anim, 0x38, 0.24f);
        assert(!task.RightFootLanded()); // 0.24-0.05 !< 0.1
        assert(task.LeftFootLanded());   // 0.24-0.05 < 0.2
        Put<float>(anim, 0x38, 0.45f);
        assert(!task.LeftFootLanded());
        task.m_pAnim = nullptr;
    }

    // ProcessPed first frame, non-player: blend at delta 100,
    // finish callback registered, heading snapped, ped floats
    // zeroed, flag bit 10 set, first-time cleared.
    {
        Reset();
        SetupPed(ped);
        Put<float>(g_matrix.b, 0x28, 0.5f);
        Put<float>(ped.b, 0x74, 1.0f);
        Put<float>(ped.b, 0x78, 2.0f);
        Put<float>(ped.b, 0x7C, 3.0f);
        Put<float>(ped.b, 0x6C4, 1.25f);
        Put<uint64>(ped.b, 0x584, 0);
        CTaskSimpleLand task(static_cast<AnimationId>(24));
        assert(!task.ProcessPed(reinterpret_cast<CPed*>(ped.b)));
        assert(g_blendCalls == 1);
        assert(g_blendGroup == 0 && g_blendId == 24);
        assert(Near(g_blendDelta, 100.0f));
        assert(task.m_pAnim ==
               static_cast<CAnimBlendAssociation*>(g_blendResult));
        assert(g_finishCb == 1);
        assert(g_lastFinishData == &task);
        assert(g_rotateCalls == 1);
        assert(g_rotateMatrix == g_matrix.b);
        assert(Near(g_rotateHeading, 1.25f));
        assert(Get<float>(ped.b, 0x74) == 0.0f);
        assert(Get<float>(ped.b, 0x78) == 0.0f);
        assert(Get<float>(ped.b, 0x7C) == 0.0f);
        assert(Get<uint64>(ped.b, 0x584) & 0x400);
        assert(!task.m_bFirstTime);
        // Second frame: anim present, not first time.
        assert(!task.ProcessPed(reinterpret_cast<CPed*>(ped.b)));
        assert(g_blendCalls == 1);
        assert(g_rotateCalls == 1);
    }

    // Settled first frame: matrix float 1 and ped floats zero
    // skips the heading snap.
    {
        Reset();
        SetupPed(ped);
        Put<float>(g_matrix.b, 0x28, 1.0f);
        CTaskSimpleLand task(static_cast<AnimationId>(24));
        assert(!task.ProcessPed(reinterpret_cast<CPed*>(ped.b)));
        assert(g_rotateCalls == 0);
        assert(Get<uint64>(ped.b, 0x584) & 0x400);
    }

    // Player first frame: sprint state 7 sets speed 2, then
    // fat/muscle modifier scales it (anim id != 10).
    {
        Reset();
        SetupPed(ped);
        Put<float>(g_matrix.b, 0x28, 1.0f);
        Put<int32>(ped.b, 0x550, 7);
        g_isPlayer = true;
        g_sprint = true;
        g_fatResult = 0.5f;
        CTaskSimpleLand task(static_cast<AnimationId>(24));
        assert(!task.ProcessPed(reinterpret_cast<CPed*>(ped.b)));
        assert(g_sprintCalls == 1);
        assert(g_sprintPad == g_pad.b && g_sprintArg == 0);
        assert(g_fatCalls == 1 && g_fatArg == 2);
        assert(Near(Get<float>(g_blendResult, 0x3C), 1.0f));
    }

    // Player, anim id 10: no fat/muscle scaling; state != 7
    // skips the sprint check entirely.
    {
        Reset();
        SetupPed(ped);
        Put<float>(g_matrix.b, 0x28, 1.0f);
        Put<int32>(ped.b, 0x550, 3);
        g_isPlayer = true;
        g_sprint = true;
        CTaskSimpleLand task(static_cast<AnimationId>(10));
        assert(!task.ProcessPed(reinterpret_cast<CPed*>(ped.b)));
        assert(g_sprintCalls == 0);
        assert(g_fatCalls == 0);
        assert(Near(Get<float>(g_blendResult, 0x3C), 1.0f));
    }

    // DontPlayAnim (anim -1): no blend; first frame finishes
    // the task but keeps dont-play set (quirk).
    {
        Reset();
        SetupPed(ped);
        Put<float>(g_matrix.b, 0x28, 1.0f);
        CTaskSimpleLand task(static_cast<AnimationId>(-1));
        assert(!task.ProcessPed(reinterpret_cast<CPed*>(ped.b)));
        assert(g_blendCalls == 0);
        assert(task.m_bIsFinished);
        assert(task.m_bDontPlayAnim);
        assert(!task.m_bFirstTime);
        // Finished + dont-play clear: rewinds 0/1/2, returns
        // true, clears ped flag bit 10.
        task.m_flags1C = 0x1;
        void* a0 = NewAnim(0);
        void* a2 = NewAnim(2);
        g_assoc[0] = a0;
        g_assoc[2] = a2;
        assert(task.ProcessPed(reinterpret_cast<CPed*>(ped.b)));
        assert(g_setTimeCalls == 2);
        assert(g_setTimeAnims[0] == a0);
        assert(g_setTimeAnims[1] == a2);
        assert(g_setTimeValue == 0.0f);
        assert(task.m_pAnim == nullptr);
        assert(!(Get<uint64>(ped.b, 0x584) & 0x400));
    }

    // Finished + dont-play: returns true without rewinding.
    {
        Reset();
        SetupPed(ped);
        CTaskSimpleLand task(static_cast<AnimationId>(-1));
        task.m_flags1C = 0x3;
        assert(task.ProcessPed(reinterpret_cast<CPed*>(ped.b)));
        assert(g_setTimeCalls == 0);
        assert(!(Get<uint64>(ped.b, 0x584) & 0x400));
    }

    // Blend returning null: finish callback still registered
    // (on null), non-player first frame completes.
    {
        Reset();
        SetupPed(ped);
        Put<float>(g_matrix.b, 0x28, 1.0f);
        g_blendReturnsNull = true;
        CTaskSimpleLand task(static_cast<AnimationId>(24));
        assert(!task.ProcessPed(reinterpret_cast<CPed*>(ped.b)));
        assert(g_finishCb == 1);
        assert(g_lastFinishAnim == nullptr);
        assert(task.m_pAnim == nullptr);
        assert(!task.m_bFirstTime);
    }

    // Serialize: type then anim id, fence honoured.
    {
        Reset();
        CTaskSimpleLand task(static_cast<AnimationId>(24));
        useDataFence = 1;
        task.Serialize();
        useDataFence = 0;
        assert(g_fence == 2);
        assert(g_saved.size() == 8);
        int32 type = 0, anim = 0;
        std::memcpy(&type, g_saved.data(), 4);
        std::memcpy(&anim, g_saved.data() + 4, 4);
        assert(type == 242);
        assert(anim == 24);
        assert(g_serializeError[0] == 0);
    }

    std::printf("test_task_simple_land: all passed\n");
    return 0;
}
