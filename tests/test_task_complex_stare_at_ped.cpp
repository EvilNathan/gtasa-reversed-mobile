// Host tests for CTaskComplexStareAtPed
// (source/game/Task/TaskComplexStareAtPed.cpp). Recording
// fakes for every external; stubs for already-reversed
// symbols are weak (attribute in front of the definition),
// base/not-yet-reversed symbols with weak inert stubs in
// tests/collision_stubs.cpp are strong here so the linker
// does not pick the inert stub. No libc/libm/std::/global
// new/delete or vtable/typeinfo stubs for this class (the
// base class typeinfo is provided like the other task
// tests). Reversed != verified: these tests pin the
// behaviour read from the disassembly, not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "game/Task/TaskComplexStareAtPed.h"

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
    alignas(8) char b[0x1000];
    Raw() { std::memset(b, 0, sizeof(b)); }
    void Clear() { std::memset(b, 0, sizeof(b)); }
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

Raw g_ped, g_target, g_group, g_leader, g_intel, g_player,
    g_vehicle, g_sub;
void* g_subVtable[16];
int g_subType = 920;
int32 FakeSubType(const void*) { return g_subType; }

std::vector<std::size_t> g_allocSizes;
bool g_entityValid = true;
int g_registerCalls = 0, g_cleanUpCalls = 0;
int g_blockIndex = 2, g_addRefCalls = 0, g_removeRefCalls = 0;
int g_requestModel = -1, g_requestFlags = -1;
bool g_busy = false;
int g_standStillCalls = 0, g_standStillTime = -1;
int g_turnCalls = 0;
void* g_turnEntity = nullptr;
float g_turnA = 0, g_turnB = 0;
int g_runAnimCalls = 0, g_runAnimGroup = -1, g_runAnimAnim = -1;
float g_runAnimBlend = 0;
int g_leaderCalls = 0;
void* g_leaderResult = nullptr;
void* g_secondary = nullptr;
int g_setSecondarySlot = -1;
void* g_setSecondaryTask = nullptr;
int g_abuseCalls = 0;
void* g_abuseOther = nullptr;
void* g_lookAtEntity = nullptr;
int g_lookAtCalls = 0, g_lookAtDuration = -1, g_lookAtA = -1;
void* g_lookAtTarget = nullptr;
bool g_looking = true;
int g_abortLookAtCalls = 0, g_abortLookAtTime = -1;

void ResetFakes() {
    g_allocSizes.clear();
    g_entityValid = true;
    g_registerCalls = g_cleanUpCalls = 0;
    g_blockIndex = 2;
    g_addRefCalls = g_removeRefCalls = 0;
    g_requestModel = g_requestFlags = -1;
    g_busy = false;
    g_standStillCalls = 0;
    g_standStillTime = -1;
    g_turnCalls = 0;
    g_turnEntity = nullptr;
    g_runAnimCalls = 0;
    g_runAnimGroup = g_runAnimAnim = -1;
    g_leaderCalls = 0;
    g_leaderResult = g_leader.b;
    g_secondary = nullptr;
    g_setSecondarySlot = -1;
    g_setSecondaryTask = nullptr;
    g_abuseCalls = 0;
    g_abuseOther = nullptr;
    g_lookAtEntity = nullptr;
    g_lookAtCalls = 0;
    g_lookAtDuration = g_lookAtA = -1;
    g_lookAtTarget = nullptr;
    g_looking = true;
    g_abortLookAtCalls = 0;
    g_abortLookAtTime = -1;
    g_subType = 920;
}

void SetPos(Raw& e, float x, float y, float z) {
    Put<void*>(e.b, 0x18, nullptr);
    Put<float>(e.b, 0x8, x);
    Put<float>(e.b, 0xC, y);
    Put<float>(e.b, 0x10, z);
}

float RandUnit() {
    return static_cast<float>(std::rand() & 0xFFFF) *
           1.52587890625e-05f;
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");
int32 timeInMilliseconds asm("_ZN6CTimer22m_snTimeInMillisecondsE") =
    100000;
char worldPlayers[2 * 0x1D8] asm("_ZN6CWorld7PlayersE");
uint8 playerInFocus asm("_ZN6CWorld13PlayerInFocusE") = 0;
char ikChainMan[64] asm("g_ikChainMan");
float headingChangeRateFrac
    asm("_ZN25CTaskSimpleAchieveHeading25ms_fHeadingChangeRateFracE") =
        0.5f;
float headingTolerance
    asm("_ZN25CTaskSimpleAchieveHeading20ms_fHeadingToleranceE") =
        0.2f;
__attribute__((weak)) char animBlocks[0x20 * 8]
    asm("_ZN12CAnimManager14ms_aAnimBlocksE");
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void StubRegister(void*, void**)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
__attribute__((weak)) void StubRegister(void*, void**) {
    ++g_registerCalls;
}
__attribute__((weak)) void StubCleanUp(void*, void**)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
__attribute__((weak)) void StubCleanUp(void*, void**) {
    ++g_cleanUpCalls;
}
__attribute__((weak)) int32 StubBlockIndex(const char*)
    asm("_ZN12CAnimManager22GetAnimationBlockIndexEPKc");
__attribute__((weak)) int32 StubBlockIndex(const char*) {
    return g_blockIndex;
}
__attribute__((weak)) void StubAddRef(int32)
    asm("_ZN12CAnimManager15AddAnimBlockRefEi");
__attribute__((weak)) void StubAddRef(int32) { ++g_addRefCalls; }
__attribute__((weak)) void StubRemoveRef(int32)
    asm("_ZN12CAnimManager18RemoveAnimBlockRefEi");
__attribute__((weak)) void StubRemoveRef(int32) {
    ++g_removeRefCalls;
}
__attribute__((weak)) bool StubIsVeryBusy()
    asm("_ZN10CStreaming10IsVeryBusyEv");
__attribute__((weak)) bool StubIsVeryBusy() { return g_busy; }
__attribute__((weak)) void StubRequestModel(int32 model, int32 flags)
    asm("_ZN10CStreaming12RequestModelEii");
__attribute__((weak)) void StubRequestModel(int32 model,
                                             int32 flags) {
    g_requestModel = model;
    g_requestFlags = flags;
}
__attribute__((weak)) void StubStandStill(void*, int32 time, bool,
                                          bool, float)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
__attribute__((weak)) void StubStandStill(void*, int32 time, bool,
                                          bool, float) {
    ++g_standStillCalls;
    g_standStillTime = time;
}
__attribute__((weak)) void StubTurnToFace(void*, void* entity,
                                          float a, float b)
    asm("_ZN35CTaskComplexTurnToFaceEntityOrCoordC1EP7CEntityff");
__attribute__((weak)) void StubTurnToFace(void*, void* entity,
                                          float a, float b) {
    ++g_turnCalls;
    g_turnEntity = entity;
    g_turnA = a;
    g_turnB = b;
}
__attribute__((weak)) void* StubGetLeader(const void*)
    asm("_ZNK19CPedGroupMembership9GetLeaderEv");
__attribute__((weak)) void* StubGetLeader(const void*) {
    ++g_leaderCalls;
    return g_leaderResult;
}
__attribute__((weak)) void* StubGetSecondary(const void*, int32)
    asm("_ZNK12CTaskManager16GetTaskSecondaryEi");
__attribute__((weak)) void* StubGetSecondary(const void*, int32) {
    return g_secondary;
}
__attribute__((weak)) void StubSetSecondary(void*, void* task,
                                            int32 slot)
    asm("_ZN12CTaskManager16SetTaskSecondaryEP5CTaski");
__attribute__((weak)) void StubSetSecondary(void*, void* task,
                                            int32 slot) {
    g_setSecondaryTask = task;
    g_setSecondarySlot = slot;
}
__attribute__((weak)) void StubAbuseSpeech(void*, void* other)
    asm("_ZN22CTaskComplexGangLeader17DoGangAbuseSpeechEP4CPedS1_");
__attribute__((weak)) void StubAbuseSpeech(void*, void* other) {
    ++g_abuseCalls;
    g_abuseOther = other;
}
__attribute__((weak)) void* StubGetLookAtEntity(void*, void*)
    asm("_ZN16IKChainManager_c15GetLookAtEntityEP4CPed");
__attribute__((weak)) void* StubGetLookAtEntity(void*, void*) {
    return g_lookAtEntity;
}
__attribute__((weak)) void StubLookAt(void*, const char*, void*,
                                      void* entity, int32 duration,
                                      int32, void*, uint16, float,
                                      int32 a, int32, uint8)
    asm("_ZN16IKChainManager_c6LookAtEPcP4CPedP7CEntityiiP5RwV3dhfiih");
__attribute__((weak)) void StubLookAt(void*, const char*, void*,
                                      void* entity, int32 duration,
                                      int32, void*, uint16, float,
                                      int32 a, int32, uint8) {
    ++g_lookAtCalls;
    g_lookAtTarget = entity;
    g_lookAtDuration = duration;
    g_lookAtA = a;
}
__attribute__((weak)) uint8 StubIsLooking(void*, void*)
    asm("_ZN16IKChainManager_c9IsLookingEP4CPed");
__attribute__((weak)) uint8 StubIsLooking(void*, void*) {
    return g_looking ? 1 : 0;
}
__attribute__((weak)) void StubAbortLookAt(void*, void*, int32 time)
    asm("_ZN16IKChainManager_c11AbortLookAtEP4CPedi");
__attribute__((weak)) void StubAbortLookAt(void*, void*, int32 time) {
    ++g_abortLookAtCalls;
    g_abortLookAtTime = time;
}
} // extern "C"

// --- strong stubs (base / not reversed yet) ---------------------
extern "C" {
void* StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* StubTaskNew(std::size_t size) {
    g_allocSizes.push_back(size);
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size);
    return p;
}
void StubTaskDelete(void* p) asm("_ZN5CTaskdlEPv");
void StubTaskDelete(void* p) { std::free(p); }
void StubTaskComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void StubTaskComplexCtor(void* self) {
    Put<void*>(self, 0x8, nullptr);
    Put<void*>(self, 0x10, nullptr);
}
void StubTaskComplexDtor(void*) asm("_ZN12CTaskComplexD2Ev");
void StubTaskComplexDtor(void*) {}
void* StubGetSubTask(const void* self)
    asm("_ZNK12CTaskComplex10GetSubTaskEv");
void* StubGetSubTask(const void* self) {
    return Get<void*>(self, 0x10);
}
bool StubIsSimple(const void*) asm("_ZNK12CTaskComplex12IsSimpleTaskEv");
bool StubIsSimple(const void*) { return false; }
void StubSetSubTask(void* self, void* sub)
    asm("_ZN12CTaskComplex10SetSubTaskEP5CTask");
void StubSetSubTask(void* self, void* sub) {
    Put<void*>(self, 0x10, sub);
}
bool StubMakeAbortable(void*, void*, int32, const void*)
    asm("_ZN12CTaskComplex13MakeAbortableEP4CPediPK6CEvent");
bool StubMakeAbortable(void*, void*, int32, const void*) {
    return true;
}
void StubStopTimer(void*, const void*) asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
void StubSerialize(void*) asm("_ZN5CTask9SerializeEv");
void StubSerialize(void*) {}
bool StubIsEntityValid(void*)
    asm("_Z20IsEntityPointerValidP7CEntity");
bool StubIsEntityValid(void*) { return g_entityValid; }
void StubRunAnim(void*, int32 group, int32 anim, float blend, bool)
    asm("_ZN18CTaskSimpleRunAnimC1E12AssocGroupId11AnimationIdfb");
void StubRunAnim(void*, int32 group, int32 anim, float blend, bool) {
    ++g_runAnimCalls;
    g_runAnimGroup = group;
    g_runAnimAnim = anim;
    g_runAnimBlend = blend;
}
} // extern "C"

namespace {

CTaskComplexStareAtPed* MakeTask(int32 timeout = 5000) {
    return new CTaskComplexStareAtPed(
        reinterpret_cast<CPedGroup*>(g_group.b),
        reinterpret_cast<CPed*>(g_target.b), timeout);
}

void SetupWorld() {
    g_ped.Clear();
    g_target.Clear();
    g_group.Clear();
    g_leader.Clear();
    g_intel.Clear();
    g_player.Clear();
    g_vehicle.Clear();
    g_sub.Clear();
    std::memset(worldPlayers, 0, sizeof(worldPlayers));
    std::memset(animBlocks, 0, sizeof(animBlocks));
    playerInFocus = 0;
    timeInMilliseconds = 100000;
    Put<void*>(worldPlayers, 0, g_player.b);
    Put<void*>(g_player.b, 0x708, nullptr);
    Put<void*>(g_ped.b, 0x538, g_intel.b);
    SetPos(g_target, 0, 0, 0);
    SetPos(g_leader, 1, 0, 0);
    for (void*& slot : g_subVtable)
        slot = nullptr;
    g_subVtable[5] = reinterpret_cast<void*>(&FakeSubType);
    Put<void*>(g_sub.b, 0, g_subVtable);
    animBlocks[2 * 0x20 + 0x10] = 1; // "gangs" block loaded
}

} // namespace

int main() {
    // Ctor: valid ped stored + registered, fields zeroed.
    ResetFakes();
    SetupWorld();
    {
        auto* task = MakeTask(7000);
        CHECK(task->m_pPedGroup ==
              reinterpret_cast<CPedGroup*>(g_group.b));
        CHECK(task->m_pPed ==
              reinterpret_cast<CPed*>(g_target.b));
        CHECK(task->m_timeout == 7000);
        CHECK(task->m_timer.m_iStartTime == 0);
        CHECK(task->m_timer.m_iDuration == 0);
        CHECK(task->m_timer.m_bIsActive == 0);
        CHECK(task->m_timer.m_bIsStopped == 0);
        CHECK(task->m_lookInitialised == 0);
        CHECK(task->m_animsReferenced == 0);
        CHECK(g_registerCalls == 1);
        CHECK(task->GetTaskType() == 257);
        delete task;
        CHECK(g_cleanUpCalls == 1);
        CHECK(g_removeRefCalls == 0); // anims never referenced
    }
    // Ctor: invalid ped -> nullptr, no register; dtor releases
    // anim block when referenced.
    ResetFakes();
    SetupWorld();
    g_entityValid = false;
    {
        auto* task = MakeTask();
        CHECK(task->m_pPed == nullptr);
        CHECK(g_registerCalls == 0);
        task->m_animsReferenced = 1;
        delete task;
        CHECK(g_cleanUpCalls == 0);
        CHECK(g_removeRefCalls == 1);
    }
    // Clone: inactive timer copies timeout; active timer
    // passes remaining time.
    ResetFakes();
    SetupWorld();
    {
        auto* task = MakeTask(7000);
        auto* clone = static_cast<CTaskComplexStareAtPed*>(
            task->Clone());
        CHECK(clone != nullptr);
        CHECK(clone->m_timeout == 7000);
        CHECK(clone->m_pPed == task->m_pPed);
        CHECK(!g_allocSizes.empty() && g_allocSizes.back() == 0x40);
        delete clone;
        task->m_timer.m_bIsActive = 1;
        task->m_timer.m_iStartTime = 99000;
        task->m_timer.m_iDuration = 7000;
        clone = static_cast<CTaskComplexStareAtPed*>(task->Clone());
        CHECK(clone->m_timeout == 6000);
        delete clone;
        delete task;
    }
    // CreateFirstSubTask: arms timer (stopped flag kept),
    // stand-still duration from rand.
    ResetFakes();
    SetupWorld();
    {
        auto* task = MakeTask(7000);
        task->m_timer.m_bIsStopped = 1;
        std::srand(42);
        const int32 expected =
            static_cast<int32>(RandUnit() * 1000.0f) + 500;
        std::srand(42);
        CTask* sub = task->CreateFirstSubTask(
            reinterpret_cast<CPed*>(g_ped.b));
        CHECK(sub != nullptr);
        CHECK(task->m_timer.m_bIsActive == 1);
        CHECK(task->m_timer.m_bIsStopped == 1); // quirk
        CHECK(task->m_timer.m_iStartTime == 100000);
        CHECK(task->m_timer.m_iDuration == 7000);
        CHECK(g_standStillCalls == 1);
        CHECK(g_standStillTime == expected);
        CHECK(g_allocSizes.back() == 0x28);
        std::free(sub);
        delete task;
    }
    // CreateNextSubTask: type 920 -> stand still, else turn.
    ResetFakes();
    SetupWorld();
    {
        auto* task = MakeTask();
        task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
        g_subType = 920;
        CTask* sub = task->CreateNextSubTask(
            reinterpret_cast<CPed*>(g_ped.b));
        CHECK(g_standStillCalls == 1);
        CHECK(g_turnCalls == 0);
        std::free(sub);
        g_subType = 426;
        sub = task->CreateNextSubTask(
            reinterpret_cast<CPed*>(g_ped.b));
        CHECK(g_turnCalls == 1);
        CHECK(g_turnEntity == g_target.b);
        CHECK(g_turnA == 0.5f && g_turnB == 0.2f);
        CHECK(g_allocSizes.back() == 0x38);
        std::free(sub);
        task->m_pSubTask = nullptr;
        delete task;
    }
    // ControlSubTask happy path: anims load, first LookAt,
    // secondary slot busy -> returns subtask.
    ResetFakes();
    SetupWorld();
    {
        auto* task = MakeTask();
        task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
        task->m_timer.m_bIsActive = 1;
        task->m_timer.m_iStartTime = 100000;
        task->m_timer.m_iDuration = 5000;
        g_secondary = g_sub.b;
        CTask* result = task->ControlSubTask(
            reinterpret_cast<CPed*>(g_ped.b));
        CHECK(result == task->m_pSubTask);
        CHECK(g_addRefCalls == 1);
        CHECK(task->m_animsReferenced == 1);
        CHECK(g_abuseCalls == 1);
        CHECK(g_abuseOther == g_target.b);
        CHECK(g_lookAtCalls == 1);
        CHECK(g_lookAtTarget == g_target.b);
        CHECK(g_lookAtDuration == 9999999);
        CHECK(g_lookAtA == 500);
        CHECK(task->m_lookInitialised == 1);
        CHECK(g_leaderCalls == 2); // quirk: called twice
        CHECK(g_abortLookAtCalls == 0);
        // Second pass: look already at target -> no new LookAt.
        g_lookAtEntity = g_target.b;
        result = task->ControlSubTask(
            reinterpret_cast<CPed*>(g_ped.b));
        CHECK(result == task->m_pSubTask);
        CHECK(g_lookAtCalls == 1);
        // Look drifted to someone else -> LookAt again.
        g_lookAtEntity = g_leader.b;
        task->ControlSubTask(reinterpret_cast<CPed*>(g_ped.b));
        CHECK(g_lookAtCalls == 2);
        task->m_pSubTask = nullptr;
        delete task;
    }
    // ControlSubTask: timer out -> abort look, nullptr.
    // Stopped timer restarts instead of expiring.
    ResetFakes();
    SetupWorld();
    {
        auto* task = MakeTask();
        task->m_timer.m_bIsActive = 1;
        task->m_timer.m_iStartTime = 90000;
        task->m_timer.m_iDuration = 5000;
        CTask* result = task->ControlSubTask(
            reinterpret_cast<CPed*>(g_ped.b));
        CHECK(result == nullptr);
        CHECK(g_abortLookAtCalls == 1);
        CHECK(g_abortLookAtTime == 500);
        CHECK(g_abuseCalls == 0);
        task->m_timer.m_bIsStopped = 1;
        g_secondary = g_sub.b;
        task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
        result = task->ControlSubTask(
            reinterpret_cast<CPed*>(g_ped.b));
        CHECK(result == task->m_pSubTask);
        CHECK(task->m_timer.m_bIsStopped == 0);
        CHECK(task->m_timer.m_iStartTime == 100000);
        task->m_pSubTask = nullptr;
        delete task;
    }
    // ControlSubTask: block not loaded -> RequestModel, then
    // abort + nullptr right after first LookAt (quirk).
    ResetFakes();
    SetupWorld();
    animBlocks[2 * 0x20 + 0x10] = 0;
    {
        auto* task = MakeTask();
        CTask* result = task->ControlSubTask(
            reinterpret_cast<CPed*>(g_ped.b));
        CHECK(result == nullptr);
        CHECK(g_requestModel == 2 + 25575);
        CHECK(g_requestFlags == 8);
        CHECK(task->m_animsReferenced == 0);
        CHECK(g_lookAtCalls == 1);
        CHECK(task->m_lookInitialised == 1);
        CHECK(g_abortLookAtCalls == 1);
        delete task;
    }
    // ControlSubTask: streaming busy unloads referenced anims;
    // fast player vehicle does the same.
    ResetFakes();
    SetupWorld();
    {
        auto* task = MakeTask();
        task->m_animsReferenced = 1;
        task->m_lookInitialised = 1;
        g_lookAtEntity = g_target.b;
        g_busy = true;
        CTask* result = task->ControlSubTask(
            reinterpret_cast<CPed*>(g_ped.b));
        CHECK(result == nullptr);
        CHECK(g_removeRefCalls == 1);
        CHECK(task->m_animsReferenced == 0);
        // Fast vehicle: velocity^2 > 0.04 with flag bit 8 set.
        task->m_animsReferenced = 1;
        g_busy = false;
        Put<void*>(g_player.b, 0x708, g_vehicle.b);
        Put<uint64>(g_player.b, 0x584, 0x100);
        Put<float>(g_vehicle.b, 0x68, 1.0f);
        result = task->ControlSubTask(
            reinterpret_cast<CPed*>(g_ped.b));
        CHECK(result == nullptr);
        CHECK(g_removeRefCalls == 2);
        CHECK(task->m_animsReferenced == 0);
        delete task;
    }
    // ControlSubTask: leader too far / missing -> abort.
    ResetFakes();
    SetupWorld();
    {
        auto* task = MakeTask();
        task->m_animsReferenced = 1;
        task->m_lookInitialised = 1;
        g_lookAtEntity = g_target.b;
        SetPos(g_leader, 100, 0, 0);
        CTask* result = task->ControlSubTask(
            reinterpret_cast<CPed*>(g_ped.b));
        CHECK(result == nullptr);
        CHECK(g_abortLookAtCalls == 1);
        SetPos(g_leader, 1, 0, 0);
        g_leaderResult = nullptr;
        result = task->ControlSubTask(
            reinterpret_cast<CPed*>(g_ped.b));
        CHECK(result == nullptr);
        CHECK(g_abortLookAtCalls == 2);
        delete task;
    }
    // ControlSubTask ambient anim: roll != 50 keeps subtask;
    // roll == 50 plays group 52 anim 279..286 in slot 4.
    ResetFakes();
    SetupWorld();
    {
        auto* task = MakeTask();
        task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
        task->m_animsReferenced = 1;
        task->m_lookInitialised = 1;
        g_lookAtEntity = g_target.b;
        int seedMiss = -1, seedHit = -1, expectedAnim = -1;
        for (int seed = 1; seed < 100000 &&
                           (seedMiss < 0 || seedHit < 0);
             ++seed) {
            std::srand(seed);
            const int32 roll =
                static_cast<int32>(RandUnit() * 100.0f);
            if (roll != 50 && seedMiss < 0)
                seedMiss = seed;
            if (roll == 50 && seedHit < 0) {
                seedHit = seed;
                expectedAnim =
                    279 + static_cast<int32>(RandUnit() * 8.0f);
            }
        }
        CHECK(seedMiss > 0 && seedHit > 0);
        std::srand(seedMiss);
        CTask* result = task->ControlSubTask(
            reinterpret_cast<CPed*>(g_ped.b));
        CHECK(result == task->m_pSubTask);
        CHECK(g_runAnimCalls == 0);
        std::srand(seedHit);
        result = task->ControlSubTask(
            reinterpret_cast<CPed*>(g_ped.b));
        CHECK(result == task->m_pSubTask);
        CHECK(g_runAnimCalls == 1);
        CHECK(g_runAnimGroup == 52);
        CHECK(g_runAnimAnim == expectedAnim);
        CHECK(g_runAnimBlend == 4.0f);
        CHECK(g_setSecondarySlot == 4);
        CHECK(g_setSecondaryTask != nullptr);
        CHECK(g_allocSizes.back() == 0x30);
        std::free(g_setSecondaryTask);
        task->m_pSubTask = nullptr;
        delete task;
    }

    if (g_failures == 0)
        std::printf("all tests passed\n");
    return g_failures == 0 ? 0 : 1;
}
