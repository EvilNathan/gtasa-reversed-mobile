// Host tests for CTaskComplexGangFollower
// (source/game/Task/TaskComplexGangFollower.cpp). Recording
// fakes for every external; stubs for already-reversed
// symbols are weak (attribute in front of the definition),
// the rest are strong and live only here. No
// libc/libm/std::/global new/delete or vtable stubs (the
// inline-constructed vtables are weak externs in the .cpp and
// stay null here, so those vtable pointers read as 0x10); the
// base class typeinfo is provided like the other task tests.
// Reversed != verified: these tests pin the behaviour read
// from the disassembly, not device behaviour.
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <vector>

#include "game/Task/TaskComplexGangFollower.h"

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

Raw g_ped, g_leader, g_group, g_intel, g_leaderIntel, g_sub,
    g_member, g_closest, g_held, g_clump, g_frame, g_matrix,
    g_leaderMatrix, g_player, g_vehicle, g_leaderVehicle, g_goTo,
    g_assoc0, g_fx;
void* g_subVtable[16];
int g_subType = 999;
bool g_subAbort = true;
int32 FakeSubType(const void*) { return g_subType; }
bool FakeSubAbort(const void*, void*, int32, const void*) {
    return g_subAbort;
}

std::vector<std::size_t> g_allocSizes;
int g_standStillCalls = 0, g_wanderCalls = 0, g_turnCalls = 0;
int g_leaveCarCalls = 0, g_carDriveCalls = 0, g_runAnimCalls = 0;
int g_handSignalCalls = 0, g_removeMemberCalls = 0;
int g_setTaskSlot = -1, g_setSecondarySlot = -1;
void* g_turnEntity = nullptr;
int g_memberCount = 2;
void* g_members[8] = {};
void* g_leaderMember = nullptr;
void* g_closestPed = nullptr;
float g_closestDist = 2.0f;
void* g_heldEntity = nullptr;
void* g_closestHeld = nullptr;
void* g_isPlayerFor = nullptr;
void* g_findPlayer = nullptr;
std::vector<uint16> g_sayPhrases;
std::vector<void*> g_sayPeds;
std::vector<uint32> g_sayDelays;
bool g_busy = false, g_visible = true, g_looking = true;
uint8 g_handSignal = 0;
int g_addRefCalls = 0, g_removeRefCalls = 0, g_requestModel = -1;
int g_blockIndex = 2;
int g_registerCalls = 0, g_cleanUpCalls = 0;
int g_fxCreateCalls = 0, g_fxAttachBone = -1, g_fxPlayCalls = 0;
void* g_fxResult = nullptr;
int g_lookAtCalls = 0, g_abortLookAtCalls = 0;
void* g_assocById[512] = {};
void* g_task900 = nullptr, *g_task906 = nullptr,
     *g_task1211 = nullptr, *g_task307 = nullptr;
void* g_secondary = nullptr;
int g_playAnimCalls = 0, g_eventGroupAddCalls = 0;
int32 g_leaderMoveState = 0;
float g_setMoveSpeedTo = -1.0f;

void ResetFakes() {
    g_allocSizes.clear();
    g_standStillCalls = g_wanderCalls = g_turnCalls = 0;
    g_leaveCarCalls = g_carDriveCalls = g_runAnimCalls = 0;
    g_handSignalCalls = g_removeMemberCalls = 0;
    g_setTaskSlot = g_setSecondarySlot = -1;
    g_turnEntity = nullptr;
    g_memberCount = 2;
    for (void*& m : g_members)
        m = nullptr;
    g_leaderMember = nullptr;
    g_closestPed = nullptr;
    g_closestDist = 2.0f;
    g_heldEntity = g_closestHeld = nullptr;
    g_isPlayerFor = nullptr;
    g_sayPhrases.clear();
    g_sayPeds.clear();
    g_sayDelays.clear();
    g_busy = false;
    g_visible = true;
    g_looking = true;
    g_handSignal = 0;
    g_addRefCalls = g_removeRefCalls = 0;
    g_requestModel = -1;
    g_registerCalls = g_cleanUpCalls = 0;
    g_fxCreateCalls = 0;
    g_fxAttachBone = -1;
    g_fxPlayCalls = 0;
    g_fxResult = nullptr;
    g_lookAtCalls = g_abortLookAtCalls = 0;
    for (void*& a : g_assocById)
        a = nullptr;
    g_task900 = g_task906 = g_task1211 = g_task307 = nullptr;
    g_secondary = nullptr;
    g_playAnimCalls = g_eventGroupAddCalls = 0;
    g_leaderMoveState = 0;
    g_setMoveSpeedTo = -1.0f;
    g_subType = 999;
    g_subAbort = true;
}

void SetPos(Raw& e, float x, float y, float z) {
    Put<void*>(e.b, 0x18, nullptr);
    Put<float>(e.b, 0x8, x);
    Put<float>(e.b, 0xC, y);
    Put<float>(e.b, 0x10, z);
}

void SetupWorld() {
    g_ped.Clear();
    g_leader.Clear();
    g_group.Clear();
    g_intel.Clear();
    g_leaderIntel.Clear();
    g_sub.Clear();
    g_player.Clear();
    Put<void*>(g_ped.b, 0x538, g_intel.b);
    Put<void*>(g_leader.b, 0x538, g_leaderIntel.b);
    Put<void*>(g_sub.b, 0, g_subVtable);
    Put<uint8>(g_group.b, 0x498, 1); // skip random leave roll
    SetPos(g_ped, 0, 0, 0);
    SetPos(g_leader, 10, 0, 0);
    g_findPlayer = g_player.b;
}

CTaskComplexGangFollower* MakeTask(CPed* leader) {
    auto* task = new CTaskComplexGangFollower(
        reinterpret_cast<CPedGroup*>(g_group.b), leader, 2,
        CVector{1, 2, 3}, 4.5f);
    task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
    return task;
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CPed* Leader() { return reinterpret_cast<CPed*>(g_leader.b); }

// Find a seed whose first rand01() values satisfy pred, then
// reseed so the code under test sees exactly that sequence.
void SeedFor(const std::function<bool(const float*)>& pred, int n) {
    for (unsigned seed = 1; seed < 2000000; ++seed) {
        std::srand(seed);
        float values[4];
        for (int i = 0; i < n; ++i)
            values[i] =
                static_cast<float>(std::rand() & 0xFFFF) / 65536.0f;
        if (pred(values)) {
            std::srand(seed);
            return;
        }
    }
    CHECK(false); // no seed found
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");
int32 timeInMilliseconds asm("_ZN6CTimer22m_snTimeInMillisecondsE") =
    100000;
char worldPlayers[2 * 0x1D8] asm("_ZN6CWorld7PlayersE");
uint8 playerInFocus asm("_ZN6CWorld13PlayerInFocusE") = 0;
uint16 miGangDrink asm("MI_GANG_DRINK") = 1000;
uint16 miGangSmoke asm("MI_GANG_SMOKE") = 1001;
char ikChainMan[64] asm("g_ikChainMan");
char fxMan[64] asm("g_fxMan");
float headingChangeRateFrac
    asm("_ZN25CTaskSimpleAchieveHeading25ms_fHeadingChangeRateFracE") =
        0.25f;
float headingTolerance
    asm("_ZN25CTaskSimpleAchieveHeading20ms_fHeadingToleranceE") =
        0.5f;
float wanderTargetRadius
    asm("_ZN18CTaskComplexWander16ms_fTargetRadiusE") = 0.05f;
int32 staticCounterStuckCount
    asm("_ZN16CPedIntelligence27ms_iStaticCounterStuckCountE") = 100;
float goToTargetRadius asm("_ZN15CTaskSimpleGoTo16ms_fTargetRadiusE") =
    0.5f;
float formationOffsets[64]
    asm("_ZN35CTaskComplexFollowLeaderInFormation10ms_offsetsE");
__attribute__((weak)) char animBlocks[0x20 * 8]
    asm("_ZN12CAnimManager14ms_aAnimBlocksE");
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void StubRemoveMember(void*, void*)
    asm("_ZN19CPedGroupMembership12RemoveMemberEP4CPed");
__attribute__((weak)) void StubRemoveMember(void*, void*) {
    ++g_removeMemberCalls;
}
__attribute__((weak)) int32 StubCountMembers(const void*)
    asm("_ZNK19CPedGroupMembership12CountMembersEv");
__attribute__((weak)) int32 StubCountMembers(const void*) {
    return g_memberCount;
}
__attribute__((weak)) void* StubGetMember(const void*, int32 index)
    asm("_ZNK19CPedGroupMembership9GetMemberEi");
__attribute__((weak)) void* StubGetMember(const void*, int32 index) {
    return (index >= 0 && index < 8) ? g_members[index] : nullptr;
}
__attribute__((weak)) void* StubGetLeader(const void*)
    asm("_ZNK19CPedGroupMembership9GetLeaderEv");
__attribute__((weak)) void* StubGetLeader(const void*) {
    return g_leaderMember;
}
__attribute__((weak)) void* StubGetClosest(void*, void*, float* dist)
    asm("_ZN9CPedGroup18GetClosestGroupPedEP4CPedPf");
__attribute__((weak)) void* StubGetClosest(void*, void*,
                                           float* dist) {
    *dist = g_closestDist;
    return g_closestPed;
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
__attribute__((weak)) void StubRequestModel(int32 model, int32)
    asm("_ZN10CStreaming12RequestModelEii");
__attribute__((weak)) void StubRequestModel(int32 model, int32) {
    g_requestModel = model;
}
__attribute__((weak)) void* StubCreateFx(void*, const char*, float*,
                                         void*, uint8)
    asm("_ZN11FxManager_c14CreateFxSystemEPcP5RwV3dP11RwMatrixTagh");
__attribute__((weak)) void* StubCreateFx(void*, const char*, float*,
                                         void*, uint8) {
    ++g_fxCreateCalls;
    return g_fxResult;
}
__attribute__((weak)) void StubFxAttach(void*, void*, int32 bone)
    asm("_ZN10FxSystem_c12AttachToBoneEP7CEntityi");
__attribute__((weak)) void StubFxAttach(void*, void*, int32 bone) {
    g_fxAttachBone = bone;
}
__attribute__((weak)) void StubFxPlay(void*)
    asm("_ZN10FxSystem_c11PlayAndKillEv");
__attribute__((weak)) void StubFxPlay(void*) { ++g_fxPlayCalls; }
__attribute__((weak)) bool StubIsVisible(void*)
    asm("_ZN7CEntity9IsVisibleEv");
__attribute__((weak)) bool StubIsVisible(void*) { return g_visible; }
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
__attribute__((weak)) uint8 StubIsLooking(void*, void*)
    asm("_ZN16IKChainManager_c9IsLookingEP4CPed");
__attribute__((weak)) uint8 StubIsLooking(void*, void*) {
    return g_looking ? 1 : 0;
}
__attribute__((weak)) void StubLookAt(void*, const char*, void*,
                                      void*, int32, int32, void*,
                                      uint16, float, int32, int32,
                                      uint8)
    asm("_ZN16IKChainManager_c6LookAtEPcP4CPedP7CEntityiiP5RwV3dhfiih");
__attribute__((weak)) void StubLookAt(void*, const char*, void*,
                                      void*, int32, int32, void*,
                                      uint16, float, int32, int32,
                                      uint8) {
    ++g_lookAtCalls;
}
__attribute__((weak)) void StubAbortLookAt(void*, void*, int32)
    asm("_ZN16IKChainManager_c11AbortLookAtEP4CPedi");
__attribute__((weak)) void StubAbortLookAt(void*, void*, int32) {
    ++g_abortLookAtCalls;
}
__attribute__((weak)) void* StubGetHeld(void* ped)
    asm("_ZN4CPed29GetEntityThatThisPedIsHoldingEv");
__attribute__((weak)) void* StubGetHeld(void* ped) {
    return ped == g_ped.b ? g_heldEntity : g_closestHeld;
}
__attribute__((weak)) void StubSay(void* ped, uint16 phrase,
                                   uint32 delay, float, uint8, uint8,
                                   uint8)
    asm("_ZN4CPed3SayEtjfhhh");
__attribute__((weak)) void StubSay(void* ped, uint16 phrase,
                                   uint32 delay, float, uint8, uint8,
                                   uint8) {
    g_sayPhrases.push_back(phrase);
    g_sayPeds.push_back(ped);
    g_sayDelays.push_back(delay);
}
__attribute__((weak)) bool StubIsPlayer(const void* ped)
    asm("_ZNK4CPed8IsPlayerEv");
__attribute__((weak)) bool StubIsPlayer(const void* ped) {
    return ped == g_isPlayerFor;
}
__attribute__((weak)) uint8 StubHandSignal(void*)
    asm("_ZN4CPed19IsPlayingHandSignalEv");
__attribute__((weak)) uint8 StubHandSignal(void*) {
    return g_handSignal;
}
__attribute__((weak)) void StubSetMoveSpeed(void*, void* assoc)
    asm("_ZN4CPed16SetMoveAnimSpeedEP21CAnimBlendAssociation");
__attribute__((weak)) void StubSetMoveSpeed(void*, void* assoc) {
    if (g_setMoveSpeedTo >= 0)
        Put<float>(assoc, 0x3C, g_setMoveSpeedTo);
}
__attribute__((weak)) int32 StubLeaderMoveState(const void*)
    asm("_ZNK16CPedIntelligence24GetMoveStateFromGoToTaskEv");
__attribute__((weak)) int32 StubLeaderMoveState(const void*) {
    return g_leaderMoveState;
}
__attribute__((weak)) void* StubGetAssoc(void*, uint32 id)
    asm("_Z30RpAnimBlendClumpGetAssociationP7RpClumpj");
__attribute__((weak)) void* StubGetAssoc(void*, uint32 id) {
    return id < 512 ? g_assocById[id] : nullptr;
}
__attribute__((weak)) void* StubFindActive(const void*, int32 type)
    asm("_ZNK12CTaskManager20FindActiveTaskByTypeEi");
__attribute__((weak)) void* StubFindActive(const void*, int32 type) {
    if (type == 900)
        return g_task900;
    if (type == 906)
        return g_task906;
    if (type == 1211)
        return g_task1211;
    if (type == 307)
        return g_task307;
    return nullptr;
}
__attribute__((weak)) void* StubGetSecondary(const void*, int32)
    asm("_ZNK12CTaskManager16GetTaskSecondaryEi");
__attribute__((weak)) void* StubGetSecondary(const void*, int32) {
    return g_secondary;
}
__attribute__((weak)) void StubSetSecondary(void*, void*, int32 slot)
    asm("_ZN12CTaskManager16SetTaskSecondaryEP5CTaski");
__attribute__((weak)) void StubSetSecondary(void*, void*, int32 slot) {
    g_setSecondarySlot = slot;
}
__attribute__((weak)) void StubSetTask(void*, void*, int32 slot, bool)
    asm("_ZN12CTaskManager7SetTaskEP5CTaskib");
__attribute__((weak)) void StubSetTask(void*, void*, int32 slot,
                                       bool) {
    g_setTaskSlot = slot;
}
__attribute__((weak)) void StubEventGroupAdd(void*, void*, bool)
    asm("_ZN11CEventGroup3AddER6CEventb");
__attribute__((weak)) void StubEventGroupAdd(void*, void*, bool) {
    ++g_eventGroupAddCalls;
}
__attribute__((weak)) void StubEventCtor(void*)
    asm("_ZN6CEventC2Ev");
__attribute__((weak)) void StubEventCtor(void*) {}
__attribute__((weak)) void StubEventDtor(void*)
    asm("_ZN6CEventD2Ev");
__attribute__((weak)) void StubEventDtor(void*) {}
__attribute__((weak)) void StubPlayAnim(void*, int32, int32)
    asm("_ZN21CTaskSimpleHoldEntity8PlayAnimE11AnimationId12AssocGroupId");
__attribute__((weak)) void StubPlayAnim(void*, int32, int32) {
    ++g_playAnimCalls;
}
__attribute__((weak)) int32 StubAmbientAnim(void*, void*)
    asm("_ZN22CTaskComplexGangLeader24GetRandomGangAmbientAnimEP4CPedP7CEntity");
__attribute__((weak)) int32 StubAmbientAnim(void*, void*) {
    return 280;
}
__attribute__((weak)) void StubFromMultiply(void* out, const void*,
                                            const CVector* vec)
    asm("_ZN7CVector15FromMultiply3X3ERK7CMatrixRKS_");
__attribute__((weak)) void StubFromMultiply(void* out, const void*,
                                            const CVector* vec) {
    auto* o = static_cast<CVector*>(out);
    o->x = vec->x + 1;
    o->y = vec->y + 2;
    o->z = 3;
}
} // extern "C"

// --- strong stubs (not reversed yet) ----------------------------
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
void StubTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void StubTaskSimpleCtor(void* self) {
    Put<void*>(self, 0x8, nullptr);
}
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
void StubStopTimer(void*, const void*) asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
void StubSerialize(void*) asm("_ZN5CTask9SerializeEv");
void StubSerialize(void*) {}
void* StubFindPlayer(int32) asm("_Z13FindPlayerPedi");
void* StubFindPlayer(int32) { return g_findPlayer; }
void StubStandStill(void*, int32, bool, bool, float)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
void StubStandStill(void*, int32, bool, bool, float) {
    ++g_standStillCalls;
}
void StubWanderGang(void*, int32, uint8, int32, bool, float)
    asm("_ZN22CTaskComplexWanderGangC1Eihibf");
void StubWanderGang(void*, int32, uint8, int32, bool, float) {
    ++g_wanderCalls;
}
void StubTurnToFace(void*, void* entity, float, float)
    asm("_ZN35CTaskComplexTurnToFaceEntityOrCoordC1EP7CEntityff");
void StubTurnToFace(void*, void* entity, float, float) {
    ++g_turnCalls;
    g_turnEntity = entity;
}
void StubLeaveCar(void*, void*, int32, int32, bool, bool)
    asm("_ZN20CTaskComplexLeaveCarC1EP8CVehicleiibb");
void StubLeaveCar(void*, void*, int32, int32, bool, bool) {
    ++g_leaveCarCalls;
}
void StubCarDrive(void*, void*, void*, bool)
    asm("_ZN19CTaskSimpleCarDriveC1EP8CVehicleP28CTaskUtilityLineUpPedWithCarb");
void StubCarDrive(void*, void*, void*, bool) { ++g_carDriveCalls; }
void StubRunAnim(void*, int32, int32, float, bool)
    asm("_ZN18CTaskSimpleRunAnimC1E12AssocGroupId11AnimationIdfb");
void StubRunAnim(void*, int32, int32, float, bool) {
    ++g_runAnimCalls;
}
void StubHandSignalTask(void*, int32, float)
    asm("_ZN30CTaskComplexPlayHandSignalAnimC1E11AnimationIdf");
void StubHandSignalTask(void*, int32, float) {
    ++g_handSignalCalls;
}
} // extern "C"

int main() {
    for (int i = 0; i < 16; ++i)
        g_subVtable[i] = nullptr;
    g_subVtable[5] = reinterpret_cast<void*>(&FakeSubType);
    g_subVtable[7] = reinterpret_cast<void*>(&FakeSubAbort);
    for (int i = 0; i < 64; ++i)
        formationOffsets[i] = static_cast<float>(i);
    animBlocks[2 * 0x20 + 0x10] = 1;
    Put<void*>(worldPlayers, 0, g_player.b);

    // Ctor / clone / dtor / flags quirk.
    ResetFakes();
    SetupWorld();
    {
        alignas(8) char buf[0x60];
        std::memset(buf, 0xE0, sizeof(buf));
        auto* task = ::new (static_cast<void*>(buf)) CTaskComplexGangFollower(
            reinterpret_cast<CPedGroup*>(g_group.b), Leader(), 2,
            CVector{1, 2, 3}, 4.5f);
        CHECK(task->GetTaskType() == 1207);
        CHECK(task->m_offsetPos.x == 1 && task->m_offsetPos.z == 3);
        CHECK(task->m_initialOffsetPos.y == 2);
        CHECK(task->m_leaderInitialPos.x == 10);
        CHECK(task->m_targetRadius == 4.5f);
        CHECK(task->m_groupMembershipIndex == 2);
        // High flag bits preserved, follow/standing set,
        // anims/leave clear, leader is not the player.
        CHECK(Get<uint8>(buf, 0x51) == (0xE0 | 0x14));
        CHECK(g_registerCalls == 1);
        task->SetFollowLeader(0);
        CHECK(task->m_followLeader == 0);
        task->SetFollowLeader(3); // only bit0 taken
        CHECK(task->m_followLeader == 1);
        Put<uint8>(buf, 0x51, Get<uint8>(buf, 0x51) | 1);
        task->~CTaskComplexGangFollower();
        CHECK(g_cleanUpCalls == 1);
        CHECK(g_removeRefCalls == 1);
    }
    ResetFakes();
    SetupWorld();
    g_findPlayer = g_leader.b;
    {
        auto* task = MakeTask(Leader());
        CHECK(task->m_inPlayersGroup == 1);
        task->m_followLeader = 0;
        task->m_offsetPos = CVector{7, 8, 9};
        auto* clone = static_cast<CTaskComplexGangFollower*>(
            task->Clone());
        CHECK(clone->m_offsetPos.x == 7);
        CHECK(clone->m_initialOffsetPos.x == 7); // not source's
        CHECK(clone->m_followLeader == 0);
        CHECK(clone->m_usingStandingStillOffsets == 1);
        delete clone;
        delete task;
    }

    // MakeAbortable clears bits 22 and 48 on success only.
    ResetFakes();
    SetupWorld();
    {
        auto* task = MakeTask(Leader());
        Put<uint64>(g_ped.b, 0x58C, ~uint64(0));
        CHECK(task->MakeAbortable(Ped(), 1, nullptr));
        CHECK(Get<uint64>(g_ped.b, 0x58C) ==
              ~(uint64(0x400000) | (uint64(1) << 48)));
        g_subAbort = false;
        Put<uint64>(g_ped.b, 0x58C, ~uint64(0));
        CHECK(!task->MakeAbortable(Ped(), 1, nullptr));
        CHECK(Get<uint64>(g_ped.b, 0x58C) == ~uint64(0));
        delete task;
    }

    // CreateFirstSubTask variants.
    ResetFakes();
    SetupWorld();
    {
        auto* task = MakeTask(nullptr);
        Put<uint64>(g_ped.b, 0x58C, uint64(1) << 48);
        CHECK(task->CreateFirstSubTask(Ped()) == nullptr);
        CHECK(Get<uint64>(g_ped.b, 0x58C) == 0);
        delete task;
    }
    ResetFakes();
    SetupWorld();
    {
        auto* task = MakeTask(Leader());
        CTask* sub = task->CreateFirstSubTask(Ped());
        CHECK(g_allocSizes.back() == 0x70);
        CHECK(Get<int32>(sub, 0x20) == 50000);
        CHECK(Get<float>(sub, 0x28) == 0.5f);
        CHECK(Get<CVector>(sub, 0x58).x == 1);
        CHECK(Get<int32>(sub, 0x68) == 7);
        // Flags: high nibble preserved (0xA0), bits 1 and 3 set.
        CHECK(Get<uint8>(sub, 0x6C) == 0xAA);
        std::free(sub);
        task->m_followLeader = 0;
        sub = task->CreateFirstSubTask(Ped());
        CHECK(g_standStillCalls == 1);
        std::free(sub);
        // Same vehicle -> car drive; different -> leave car.
        Put<uint64>(g_ped.b, 0x584, 0x100);
        Put<void*>(g_ped.b, 0x708, g_vehicle.b);
        Put<void*>(g_leader.b, 0x708, g_vehicle.b);
        sub = task->CreateFirstSubTask(Ped());
        CHECK(g_carDriveCalls == 1);
        std::free(sub);
        Put<void*>(g_leader.b, 0x708, g_leaderVehicle.b);
        sub = task->CreateFirstSubTask(Ped());
        CHECK(g_leaveCarCalls == 1);
        std::free(sub);
        delete task;
    }

    // CreateNextSubTask variants.
    ResetFakes();
    SetupWorld();
    {
        auto* task = MakeTask(Leader());
        task->m_leaveGroup = 1;
        g_subType = 1210;
        CHECK(task->CreateNextSubTask(Ped()) == nullptr);
        CHECK(g_removeMemberCalls == 1);
        CHECK(g_wanderCalls == 1);
        CHECK(g_setTaskSlot == 4);
        // Leave + stand still -> signal at ped.
        g_subType = 203;
        CTask* sub = task->CreateNextSubTask(Ped());
        CHECK(g_allocSizes.back() == 0x28);
        CHECK(Get<void*>(sub, 0x18) == g_leader.b);
        std::free(sub);
        delete task;
    }
    ResetFakes();
    SetupWorld();
    {
        auto* task = MakeTask(Leader());
        Put<int32>(g_intel.b, 0x414, 101); // > stuck count
        g_isPlayerFor = g_leader.b;
        CTask* sub = task->CreateNextSubTask(Ped());
        CHECK(g_standStillCalls == 1);
        CHECK(g_sayPhrases.size() == 1 && g_sayPhrases[0] == 90);
        std::free(sub);
        Put<int32>(g_intel.b, 0x414, 0);
        g_subType = 203;
        SeedFor([](const float* v) {
            return static_cast<int>(v[0] * 30) != 20;
        }, 1);
        sub = task->CreateNextSubTask(Ped());
        CHECK(g_allocSizes.back() == 0x20); // pause
        CHECK(Get<int32>(sub, 0x1C) == 50);
        std::free(sub);
        g_members[0] = g_member.b;
        g_memberCount = 1;
        SeedFor([](const float* v) {
            return static_cast<int>(v[0] * 30) == 20;
        }, 1);
        sub = task->CreateNextSubTask(Ped());
        CHECK(g_turnCalls == 1 && g_turnEntity == g_member.b);
        std::free(sub);
        g_subType = 999;
        sub = task->CreateNextSubTask(Ped()); // follow -> seek
        CHECK(g_allocSizes.back() == 0x70);
        CHECK(Get<uint8>(sub, 0x6C) == 0xA8); // no bit1 here
        std::free(sub);
        delete task;
    }

    // CalculateOffsetPosition.
    ResetFakes();
    SetupWorld();
    {
        auto* task = MakeTask(Leader());
        CVector out{0, 0, 0};
        task->CalculateOffsetPosition(out); // close + standing
        CHECK(out.x == 1 && out.y == 2);
        SetPos(g_leader, 20, 0, 0); // moved > 3 from initial
        task->CalculateOffsetPosition(out);
        CHECK(out.x == formationOffsets[4]); // index 2 standing
        CHECK(out.y == formationOffsets[5]);
        CHECK(out.z == 0);
        CHECK(task->m_leaderInitialPos.x == 20);
        Put<int32>(g_leader.b, 0x550, 6); // moving state
        Put<void*>(g_leader.b, 0x18, g_leaderMatrix.b);
        Put<float>(g_leaderMatrix.b, 0x30, 20);
        task->CalculateOffsetPosition(out);
        // Formation index 2+8, rotated by the stub (+1/+2).
        CHECK(out.x == formationOffsets[20] + 1);
        CHECK(out.y == formationOffsets[21] + 2);
        CHECK(task->m_usingStandingStillOffsets == 0);
        delete task;
    }

    // ControlSubTask: no leader.
    ResetFakes();
    SetupWorld();
    {
        auto* task = MakeTask(nullptr);
        Put<uint64>(g_ped.b, 0x58C, (uint64(1) << 48) | 0x400000);
        CHECK(task->ControlSubTask(Ped()) == nullptr);
        CHECK(Get<uint64>(g_ped.b, 0x58C) == 0);
        g_subAbort = false;
        CHECK(task->ControlSubTask(Ped()) ==
              reinterpret_cast<CTask*>(g_sub.b));
        delete task;
    }
    // Control: type 709 returns subtask untouched.
    ResetFakes();
    SetupWorld();
    {
        auto* task = MakeTask(Leader());
        g_subType = 709;
        CHECK(task->ControlSubTask(Ped()) ==
              reinterpret_cast<CTask*>(g_sub.b));
        CHECK(g_addRefCalls == 0);
        delete task;
    }
    // Control: anims load, then secondary task stops the rest.
    ResetFakes();
    SetupWorld();
    {
        auto* task = MakeTask(Leader());
        g_secondary = g_member.b;
        CHECK(task->ControlSubTask(Ped()) ==
              reinterpret_cast<CTask*>(g_sub.b));
        CHECK(g_addRefCalls == 1);
        CHECK(task->m_animsReferenced == 1);
        delete task;
    }
    // Control: random leave-group roll.
    ResetFakes();
    SetupWorld();
    {
        auto* task = MakeTask(Leader());
        Put<uint8>(g_group.b, 0x498, 0);
        g_memberCount = 4;
        g_secondary = g_member.b;
        SeedFor([](const float* v) {
            return static_cast<int>(v[0] * 2000) == 500;
        }, 1);
        task->ControlSubTask(Ped());
        CHECK(task->m_leaveGroup == 1);
        delete task;
    }
    // Control: exhale timer fires the fx.
    ResetFakes();
    SetupWorld();
    {
        auto* task = MakeTask(Leader());
        g_secondary = g_member.b;
        Put<void*>(g_ped.b, 0x20, g_clump.b);
        Put<void*>(g_clump.b, 0x8, g_frame.b);
        g_fxResult = g_fx.b;
        task->m_exhaleTimer.m_bIsActive = 1;
        task->m_exhaleTimer.m_iStartTime = 0;
        task->m_exhaleTimer.m_iDuration = 0;
        task->ControlSubTask(Ped());
        CHECK(g_fxCreateCalls == 1);
        CHECK(g_fxAttachBone == 5);
        CHECK(g_fxPlayCalls == 1);
        CHECK(task->m_exhaleTimer.m_bIsActive == 0);
        delete task;
    }
    // Control: seek retargets the go-to task.
    ResetFakes();
    SetupWorld();
    {
        auto* task = MakeTask(Leader());
        g_subType = 907;
        SetPos(g_leader, 100, 0, 0);
        task->m_leaderInitialPos = CVector{100, 0, 0};
        g_goTo.Clear();
        Put<float>(g_goTo.b, 0x20, 9.0f);
        Put<uint8>(g_goTo.b, 0x24, 0xFF);
        g_task900 = g_goTo.b;
        g_secondary = g_member.b;
        task->ControlSubTask(Ped());
        CHECK(Get<float>(g_sub.b, 0x30) == 2.0f);
        CHECK(Get<CVector>(g_sub.b, 0x58).x == 1);
        CHECK(Get<CVector>(g_goTo.b, 0x14).x == 101);
        CHECK(Get<float>(g_goTo.b, 0x20) == 0.5f);
        CHECK(Get<uint8>(g_goTo.b, 0x24) == 0xF0);
        delete task;
    }
    // Control: seek speed adjustment sets ped bit48.
    ResetFakes();
    SetupWorld();
    {
        auto* task = MakeTask(Leader());
        g_subType = 907;
        SetPos(g_ped, 10, 0, 0);
        SetPos(g_leader, 0, 0, 0);
        Put<void*>(g_leader.b, 0x18, g_leaderMatrix.b);
        Put<float>(g_leaderMatrix.b, 0x10, 1.0f); // row x
        Put<float>(g_leaderMatrix.b, 0x30, 0.0f);
        task->m_leaderInitialPos = CVector{0, 0, 0};
        task->m_offsetPos = CVector{0, 0, 0};
        g_leaderMoveState = 4;
        g_assoc0.Clear();
        Put<float>(g_assoc0.b, 0x3C, 1.0f);
        g_assocById[0] = g_assoc0.b;
        g_setMoveSpeedTo = 1.1f;
        g_goTo.Clear();
        g_task900 = g_goTo.b;
        g_secondary = g_member.b;
        task->ControlSubTask(Ped());
        CHECK(Get<float>(g_assoc0.b, 0x3C) == 1.0125f);
        CHECK(Get<uint64>(g_ped.b, 0x58C) & (uint64(1) << 48));
        delete task;
    }
    // Control: close + static counter -> stand still.
    ResetFakes();
    SetupWorld();
    {
        auto* task = MakeTask(Leader());
        g_subType = 907;
        SetPos(g_leader, 5, 0, 0);
        task->m_leaderInitialPos = CVector{5, 0, 0};
        Put<int32>(g_intel.b, 0x414, 9);
        CTask* sub = task->ControlSubTask(Ped());
        CHECK(g_standStillCalls == 1);
        CHECK(task->m_offsetPos.x == 5);
        CHECK(task->m_offsetPos.z == 0);
        std::free(sub);
        delete task;
    }
    // Control: pass object to closest ped.
    ResetFakes();
    SetupWorld();
    {
        auto* task = MakeTask(Leader());
        g_held.Clear();
        Put<int16>(g_held.b, 0x32, 1000); // MI_GANG_DRINK
        g_heldEntity = g_held.b;
        g_closest.Clear();
        Put<void*>(g_closest.b, 0x538, g_leaderIntel.b);
        g_closestPed = g_closest.b;
        SeedFor([](const float* v) {
            return static_cast<int>(v[0] * 500) == 200 &&
                   static_cast<int>(v[1] * 500) <= 249;
        }, 2);
        CTask* sub = task->ControlSubTask(Ped());
        CHECK(g_allocSizes.back() == 0x48);
        CHECK(Get<void*>(sub, 0x18) == g_closest.b);
        CHECK(Get<uint8>(sub, 0x20) == 1);
        CHECK(g_eventGroupAddCalls == 1);
        CHECK(g_sayPhrases.size() == 1 && g_sayPhrases[0] == 24);
        CHECK(g_sayPeds[0] == g_closest.b);
        std::free(sub);
        delete task;
    }
    // Control: no held entity -> run anim + speech.
    ResetFakes();
    SetupWorld();
    {
        auto* task = MakeTask(Leader());
        Put<int32>(g_ped.b, 0x550, 1);
        SeedFor([](const float* v) {
            int roll = static_cast<int>(v[0] * 500);
            return roll >= 51 && roll <= 55;
        }, 1);
        task->ControlSubTask(Ped());
        CHECK(g_runAnimCalls == 1);
        CHECK(g_setSecondarySlot == 4);
        CHECK(g_sayPhrases.size() == 1);
        delete task;
    }

    if (g_failures == 0)
        std::printf("all gang follower tests passed\n");
    return g_failures ? 1 : 0;
}
