// Host tests for CTaskComplexGangLeader
// (source/game/Task/TaskComplexGangLeader.cpp). Recording fakes
// for every external; stubs for already-reversed symbols are
// weak (attribute in front of the definition), the rest are
// strong and live only here. No libc/libm/std::/global
// new/delete or vtable stubs (the inline-constructed vtables
// are weak externs in the .cpp and stay null here, so those
// vtable pointers read as 0x10); the base class typeinfo is
// provided like the other task tests.
// Reversed != verified: these tests pin the behaviour read
// from the disassembly, not device behaviour.
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "game/Task/TaskComplexGangLeader.h"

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

Raw g_ped, g_matrix, g_intel, g_sub, g_group, g_member, g_closest,
    g_held, g_clump, g_assocRaw[4], g_playerPed, g_playerInfo,
    g_vehicle, g_candidate, g_candidateIntel, g_memberIntel,
    g_holdTask, g_wanderTask, g_fx;
void* g_subVtable[16];
void* g_wanderVtable[16];
int g_subType = 999;
bool g_subAbort = true;
int g_subAbortPriority = -1;
int32 FakeSubType(const void*) { return g_subType; }
bool FakeSubAbort(const void*, void*, int32 priority, const void*) {
    g_subAbortPriority = priority;
    return g_subAbort;
}
int g_wanderType = 4;
int32 FakeWanderType(const void*) { return g_wanderType; }

std::vector<std::size_t> g_allocSizes;
int g_turnCalls = 0, g_standStillCalls = 0, g_wanderGangCalls = 0;
int g_runAnimCalls = 0, g_handSignalCalls = 0, g_beInGroupCalls = 0;
void* g_turnEntity = nullptr;
float g_turnA = 0, g_turnB = 0;
int32 g_standStillTime = -1, g_wanderDir = -1, g_runAnimAnim = -1;
int32 g_beInGroupId = -1;
int g_memberCount = 2, g_countExcl = 2;
void* g_members[8] = {};
void* g_closestPed = nullptr;
float g_closestDist = 2.0f;
void* g_heldEntity = nullptr;
void* g_closestHeld = nullptr;
void* g_isPlayerFor = nullptr;
std::vector<uint16> g_sayPhrases;
std::vector<void*> g_sayPeds;
bool g_busy = false, g_visible = true, g_looking = true;
uint8 g_handSignal = 0;
int g_addRefCalls = 0, g_removeRefCalls = 0, g_requestModel = -1;
int g_blockIndex = 2;
uint32 g_nodeResult = 0x12345678;
float g_distSqToNode = 1.0f;
int g_allocatorType = -1;
int g_fxCreateCalls = 0, g_fxAttachBone = -1, g_fxPlayCalls = 0;
void* g_fxResult = nullptr;
int g_lookAtCalls = 0, g_abortLookAtCalls = 0;
int32 g_lookAtDuration = -1;
void* g_assoc[4] = {};
void* g_task1211 = nullptr, *g_task307 = nullptr,
     *g_task912 = nullptr;
void* g_secondary = nullptr;
int g_setSecondarySlot = -1, g_playAnimCalls = 0;
int32 g_playAnimAnim = -1, g_playAnimGroup = -1;
int g_eventGroupAddCalls = 0, g_groupAddEventCalls = 0;
int g_registerCalls = 0, g_cleanUpCalls = 0;
void* g_candidateGroup = nullptr;
bool g_isMember = false, g_canJoin = true;
void* g_findPlayer = nullptr;
int g_addFollowerCalls = 0, g_groupProcessCalls = 0;
int g_eventNewCalls = 0;
void* g_lastEventNew = nullptr;
int g_scriptEventCalls = 0, g_groupEventCalls = 0;

void ResetFakes() {
    g_allocSizes.clear();
    g_turnCalls = g_standStillCalls = g_wanderGangCalls = 0;
    g_runAnimCalls = g_handSignalCalls = g_beInGroupCalls = 0;
    g_turnEntity = nullptr;
    g_memberCount = 2;
    g_countExcl = 2;
    for (void*& m : g_members)
        m = nullptr;
    g_closestPed = nullptr;
    g_closestDist = 2.0f;
    g_heldEntity = nullptr;
    g_closestHeld = nullptr;
    g_isPlayerFor = nullptr;
    g_sayPhrases.clear();
    g_sayPeds.clear();
    g_busy = false;
    g_visible = true;
    g_looking = true;
    g_handSignal = 0;
    g_addRefCalls = g_removeRefCalls = 0;
    g_requestModel = -1;
    g_nodeResult = 0x12345678;
    g_distSqToNode = 1.0f;
    g_allocatorType = -1;
    g_fxCreateCalls = g_fxPlayCalls = 0;
    g_fxAttachBone = -1;
    g_fxResult = g_fx.b;
    g_lookAtCalls = g_abortLookAtCalls = 0;
    for (void*& a : g_assoc)
        a = nullptr;
    g_task1211 = g_task307 = g_task912 = nullptr;
    g_secondary = nullptr;
    g_setSecondarySlot = -1;
    g_playAnimCalls = 0;
    g_eventGroupAddCalls = g_groupAddEventCalls = 0;
    g_registerCalls = g_cleanUpCalls = 0;
    g_candidateGroup = nullptr;
    g_isMember = false;
    g_canJoin = true;
    g_findPlayer = g_playerPed.b;
    g_addFollowerCalls = g_groupProcessCalls = 0;
    g_eventNewCalls = 0;
    g_scriptEventCalls = g_groupEventCalls = 0;
    g_subType = 999;
    g_subAbort = true;
    g_wanderType = 4;
    for (Raw* r :
         {&g_ped, &g_matrix, &g_intel, &g_sub, &g_group, &g_member,
          &g_closest, &g_held, &g_clump, &g_playerPed, &g_playerInfo,
          &g_vehicle, &g_candidate, &g_candidateIntel,
          &g_memberIntel, &g_holdTask, &g_wanderTask})
        std::memset(r->b, 0, sizeof(r->b));
    for (void*& slot : g_subVtable)
        slot = nullptr;
    for (void*& slot : g_wanderVtable)
        slot = nullptr;
    g_subVtable[5] = reinterpret_cast<void*>(&FakeSubType);
    g_subVtable[7] = reinterpret_cast<void*>(&FakeSubAbort);
    g_wanderVtable[13] = reinterpret_cast<void*>(&FakeWanderType);
    Put<void*>(g_sub.b, 0, g_subVtable);
    Put<void*>(g_wanderTask.b, 0, g_wanderVtable);
    Put<void*>(g_ped.b, 0x18, g_matrix.b);
    Put<CVector>(g_matrix.b, 0x30, CVector(1, 2, 3));
    Put<void*>(g_ped.b, 0x538, g_intel.b);
    Put<void*>(g_ped.b, 0x20, g_clump.b);
    Put<int32>(g_ped.b, 0x720, 7);
    Put<uint64>(g_ped.b, 0x58C, uint64(0x400000));
    Put<void*>(g_member.b, 0x538, g_memberIntel.b);
    Put<void*>(g_candidate.b, 0x538, g_candidateIntel.b);
    Put<void*>(g_playerPed.b, 0x540, g_playerInfo.b);
    std::srand(1);
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CPedGroup* Group() {
    return reinterpret_cast<CPedGroup*>(g_group.b);
}
// Find a seed whose first rand() satisfies pred(rand01*scale).
template <typename Pred>
void SeedFor(float scale, Pred pred) {
    for (int seed = 1; seed < 100000; ++seed) {
        std::srand(seed);
        float v = static_cast<float>(std::rand() & 0xFFFF) *
                  (1.0f / 65536.0f) * scale;
        if (pred(v)) {
            std::srand(seed);
            return;
        }
    }
    Check(false, "seed search", __LINE__);
}

struct Derived : CTaskComplexGangLeader {
    int scanCalls = 0;
    int createNextCalls = 0;
    explicit Derived(CPedGroup* g) : CTaskComplexGangLeader(g) {}
    void ScanForStuff(CPed*) override { ++scanCalls; }
    CTask* CreateNextSubTask(CPed*) override {
        ++createNextCalls;
        return nullptr;
    }
};
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");
int32 timeInMilliseconds asm("_ZN6CTimer22m_snTimeInMillisecondsE") =
    100000;
int32 frameCounter asm("_ZN6CTimer14m_FrameCounterE") = 1;
char worldPlayers[2 * 0x1D8] asm("_ZN6CWorld7PlayersE");
uint8 playerInFocus asm("_ZN6CWorld13PlayerInFocusE") = 0;
char pedGroups[0x4A0] asm("_ZN10CPedGroups9ms_groupsE");
uint16 miGangDrink asm("MI_GANG_DRINK") = 1000;
uint16 miGangSmoke asm("MI_GANG_SMOKE") = 1001;
char ikChainMan[64] asm("g_ikChainMan");
char fxMan[64] asm("g_fxMan");
char thePaths[64] asm("ThePaths");
float headingChangeRateFrac
    asm("_ZN25CTaskSimpleAchieveHeading25ms_fHeadingChangeRateFracE") =
        0.25f;
float headingTolerance
    asm("_ZN25CTaskSimpleAchieveHeading20ms_fHeadingToleranceE") =
        0.5f;
__attribute__((weak)) char animBlocks[0x20 * 8]
    asm("_ZN12CAnimManager14ms_aAnimBlocksE");
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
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
__attribute__((weak)) int32 StubCountExcl(const void*)
    asm("_ZNK19CPedGroupMembership27CountMembersExcludingLeaderEv");
__attribute__((weak)) int32 StubCountExcl(const void*) {
    return g_countExcl;
}
__attribute__((weak)) bool StubIsMember(const void*, const void*)
    asm("_ZNK19CPedGroupMembership8IsMemberEPK4CPed");
__attribute__((weak)) bool StubIsMember(const void*, const void*) {
    return g_isMember;
}
__attribute__((weak)) void StubAddFollower(void*, void*)
    asm("_ZN19CPedGroupMembership11AddFollowerEP4CPed");
__attribute__((weak)) void StubAddFollower(void*, void*) {
    ++g_addFollowerCalls;
}
__attribute__((weak)) void StubSetAllocator(void*, int32 type)
    asm("_ZN21CPedGroupIntelligence27SetDefaultTaskAllocatorTypeEi");
__attribute__((weak)) void StubSetAllocator(void*, int32 type) {
    g_allocatorType = type;
}
__attribute__((weak)) void StubGroupAddEvent(void*, void*)
    asm("_ZN21CPedGroupIntelligence8AddEventER6CEvent");
__attribute__((weak)) void StubGroupAddEvent(void*, void*) {
    ++g_groupAddEventCalls;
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
                                       void*, int32 duration, int32,
                                       void*, uint16, float, int32,
                                       int32, uint8)
    asm("_ZN16IKChainManager_c6LookAtEPcP4CPedP7CEntityiiP5RwV3dhfiih");
__attribute__((weak)) void StubLookAt(void*, const char*, void*,
                                       void*, int32 duration, int32,
                                       void*, uint16, float, int32,
                                       int32, uint8) {
    ++g_lookAtCalls;
    g_lookAtDuration = duration;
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
__attribute__((weak)) void StubSay(void* ped, uint16 phrase, uint32,
                                    float, uint8, uint8, uint8)
    asm("_ZN4CPed3SayEtjfhhh");
__attribute__((weak)) void StubSay(void* ped, uint16 phrase, uint32,
                                    float, uint8, uint8, uint8) {
    g_sayPhrases.push_back(phrase);
    g_sayPeds.push_back(ped);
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
__attribute__((weak)) void* StubFindActive(const void*, int32 type)
    asm("_ZNK12CTaskManager20FindActiveTaskByTypeEi");
__attribute__((weak)) void* StubFindActive(const void*, int32 type) {
    if (type == 1211)
        return g_task1211;
    if (type == 307)
        return g_task307;
    if (type == 912)
        return g_task912;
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
__attribute__((weak)) void StubPlayAnim(void*, int32 anim, int32 group)
    asm("_ZN21CTaskSimpleHoldEntity8PlayAnimE11AnimationId12AssocGroupId");
__attribute__((weak)) void StubPlayAnim(void*, int32 anim,
                                         int32 group) {
    ++g_playAnimCalls;
    g_playAnimAnim = anim;
    g_playAnimGroup = group;
}
__attribute__((weak)) void StubEventCtor(void*)
    asm("_ZN6CEventC2Ev");
__attribute__((weak)) void StubEventCtor(void*) {}
__attribute__((weak)) void StubEventDtor(void*)
    asm("_ZN6CEventD2Ev");
__attribute__((weak)) void StubEventDtor(void*) {}
__attribute__((weak)) uint32 StubFindNode(void*, CVector, uint8,
                                           float, bool, bool, bool,
                                           bool, bool)
    asm("_ZN9CPathFind22FindNodeClosestToCoorsE7CVectorhfbbbbb");
__attribute__((weak)) uint32 StubFindNode(void*, CVector, uint8,
                                           float, bool, bool, bool,
                                           bool, bool) {
    return g_nodeResult;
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
void* StubEventNew(std::size_t size) asm("_ZN6CEventnwEm");
void* StubEventNew(std::size_t size) {
    ++g_eventNewCalls;
    void* p = std::malloc(size);
    std::memset(p, 0, size);
    g_lastEventNew = p;
    return p;
}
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
bool StubComplexAbortable(void*, void*, int32, const void*)
    asm("_ZN12CTaskComplex13MakeAbortableEP4CPediPK6CEvent");
bool StubComplexAbortable(void*, void*, int32, const void*) {
    return true;
}
void StubStopTimer(void*, const void*) asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
void StubSerialize(void*) asm("_ZN5CTask9SerializeEv");
void StubSerialize(void*) {}
void StubTurnToFace(void*, void* entity, float a, float b)
    asm("_ZN35CTaskComplexTurnToFaceEntityOrCoordC1EP7CEntityff");
void StubTurnToFace(void*, void* entity, float a, float b) {
    ++g_turnCalls;
    g_turnEntity = entity;
    g_turnA = a;
    g_turnB = b;
}
void StubStandStill(void*, int32 time, bool, bool, float)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
void StubStandStill(void*, int32 time, bool, bool, float) {
    ++g_standStillCalls;
    g_standStillTime = time;
}
void StubWanderGang(void*, int32, uint8 dir, int32, bool, float)
    asm("_ZN22CTaskComplexWanderGangC1Eihibf");
void StubWanderGang(void*, int32, uint8 dir, int32, bool, float) {
    ++g_wanderGangCalls;
    g_wanderDir = dir;
}
float StubDistSqToNode(void*, void*)
    asm("_ZN22CTaskComplexWanderGang19GetDistanceSqToNodeEP4CPed");
float StubDistSqToNode(void*, void*) { return g_distSqToNode; }
bool StubCanJoin(void*) asm("_ZN22CTaskComplexWanderGang11CanJoinGangEv");
bool StubCanJoin(void*) { return g_canJoin; }
void StubRunAnim(void*, int32, int32 anim, float, bool)
    asm("_ZN18CTaskSimpleRunAnimC1E12AssocGroupId11AnimationIdfb");
void StubRunAnim(void*, int32, int32 anim, float, bool) {
    ++g_runAnimCalls;
    g_runAnimAnim = anim;
}
void StubHandSignalTask(void*, int32, float)
    asm("_ZN30CTaskComplexPlayHandSignalAnimC1E11AnimationIdf");
void StubHandSignalTask(void*, int32, float) {
    ++g_handSignalCalls;
}
void StubBeInGroup(void*, int32 groupId, bool)
    asm("_ZN21CTaskComplexBeInGroupC1Eib");
void StubBeInGroup(void*, int32 groupId, bool) {
    ++g_beInGroupCalls;
    g_beInGroupId = groupId;
}
void* StubClosestGroupPed(void*, void*, float* dist)
    asm("_ZN9CPedGroup18GetClosestGroupPedEP4CPedPf");
void* StubClosestGroupPed(void*, void*, float* dist) {
    *dist = g_closestDist;
    return g_closestPed;
}
void StubGroupProcess(void*) asm("_ZN9CPedGroup7ProcessEv");
void StubGroupProcess(void*) { ++g_groupProcessCalls; }
void* StubGetPedsGroup(const void*)
    asm("_ZN10CPedGroups12GetPedsGroupEPK4CPed");
void* StubGetPedsGroup(const void*) { return g_candidateGroup; }
int32 StubGetGroupId(void*) asm("_ZN10CPedGroups10GetGroupIdEP9CPedGroup");
int32 StubGetGroupId(void*) { return 7; }
void StubEventGroupAdd(void*, void*, bool)
    asm("_ZN11CEventGroup3AddER6CEventb");
void StubEventGroupAdd(void*, void*, bool) {
    ++g_eventGroupAddCalls;
}
void StubGroupEventCtor(void*, void*, void*)
    asm("_ZN16CEventGroupEventC1EP4CPedP6CEvent");
void StubGroupEventCtor(void*, void*, void*) { ++g_groupEventCalls; }
void StubGroupEventDtor(void*) asm("_ZN16CEventGroupEventD1Ev");
void StubGroupEventDtor(void*) {}
void StubScriptEventCtor(void*, int32, void*, bool)
    asm("_ZN19CEventScriptCommandC1EiP5CTaskb");
void StubScriptEventCtor(void*, int32, void*, bool) {
    ++g_scriptEventCalls;
}
void StubScriptEventDtor(void*) asm("_ZN19CEventScriptCommandD1Ev");
void StubScriptEventDtor(void*) {}
void* StubFindPlayerPed(int32) asm("_Z13FindPlayerPedi");
void* StubFindPlayerPed(int32) { return g_findPlayer; }
void* StubGetAssociation(void*, uint32 animId)
    asm("_Z30RpAnimBlendClumpGetAssociationP7RpClumpj");
void* StubGetAssociation(void*, uint32 animId) {
    return g_assoc[animId - 299];
}
} // extern "C"

int main() {
    // ctor / dtor / clone / type
    ResetFakes();
    {
        CTaskComplexGangLeader task(Group());
        CHECK(task.m_pPedGroup == Group());
        CHECK(task.m_wanderTimer.m_bIsActive == 0);
        CHECK(task.m_scanTimer.m_iDuration == 0);
        CHECK(task.m_exhaleTimer.m_bIsStopped == 0);
        CHECK(task.m_animsReferenced == 0);
        CHECK(task.GetTaskType() == 1201);
        CTask* clone = task.Clone();
        CHECK(g_allocSizes.back() == 0x48);
        CHECK(static_cast<CTaskComplexGangLeader*>(clone)
                  ->m_pPedGroup == Group());
        delete static_cast<CTaskComplexGangLeader*>(clone);
        task.m_animsReferenced = 1;
    }
    CHECK(g_removeRefCalls == 1);

    // MakeAbortable
    ResetFakes();
    {
        CTaskComplexGangLeader task(Group());
        CHECK(task.MakeAbortable(Ped(), 3, nullptr));
        CHECK((Get<uint64>(g_ped.b, 0x58C) & 0x400000) == 0);
        task.m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
        Put<uint64>(g_ped.b, 0x58C, uint64(0x400000));
        g_subAbort = false;
        CHECK(!task.MakeAbortable(Ped(), 5, nullptr));
        CHECK(g_subAbortPriority == 5);
        CHECK((Get<uint64>(g_ped.b, 0x58C) & 0x400000) != 0);
    }

    // CreateNextSubTask: turn to face / stand still / wander
    ResetFakes();
    {
        CTaskComplexGangLeader task(Group());
        task.m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
        g_subType = 203;
        g_memberCount = 4;
        for (void*& m : g_members)
            m = g_member.b;
        CTask* next = task.CreateNextSubTask(Ped());
        CHECK(g_turnCalls == 1 && g_turnEntity == g_member.b);
        CHECK(g_turnA == 0.25f && g_turnB == 0.5f);
        std::free(next);
    }
    ResetFakes();
    {
        CTaskComplexGangLeader task(Group());
        g_memberCount = 3;
        SeedFor(100.0f, [](float v) { return v < 96.0f; });
        CTask* next = task.CreateNextSubTask(Ped());
        CHECK(g_standStillCalls == 1 && g_standStillTime == 5000);
        std::free(next);
    }
    ResetFakes();
    {
        CTaskComplexGangLeader task(Group());
        g_memberCount = 2;
        CTask* next = task.CreateNextSubTask(Ped());
        CHECK(g_wanderGangCalls == 1 && g_wanderDir >= 0 &&
              g_wanderDir < 8);
        CHECK(task.m_wanderTimer.m_bIsActive == 1);
        CHECK(task.m_wanderTimer.m_iDuration >= 15000 &&
              task.m_wanderTimer.m_iDuration < 30000);
        std::free(next);
    }
    // CreateFirstSubTask dispatches virtually
    ResetFakes();
    {
        Derived task(Group());
        CHECK(task.CreateFirstSubTask(Ped()) == nullptr);
        CHECK(task.createNextCalls == 1);
    }

    // ShouldLoadGangAnims / TryToPassObject
    ResetFakes();
    Put<void*>(worldPlayers, 0, g_playerPed.b);
    CHECK(CTaskComplexGangLeader::ShouldLoadGangAnims());
    g_busy = true;
    CHECK(!CTaskComplexGangLeader::ShouldLoadGangAnims());
    g_busy = false;
    Put<void*>(g_playerPed.b, 0x708, g_vehicle.b);
    Put<uint64>(g_playerPed.b, 0x584, uint64(0x100));
    Put<float>(g_vehicle.b, 0x68, 1.0f);
    CHECK(!CTaskComplexGangLeader::ShouldLoadGangAnims());
    Put<float>(g_vehicle.b, 0x68, 0.1f);
    CHECK(CTaskComplexGangLeader::ShouldLoadGangAnims());
    g_closestPed = g_closest.b;
    g_closestDist = 3.0f;
    CHECK(CTaskComplexGangLeader::TryToPassObject(Ped(), Group()) ==
          reinterpret_cast<CPed*>(g_closest.b));
    g_closestDist = 4.0f;
    CHECK(CTaskComplexGangLeader::TryToPassObject(Ped(), Group()) ==
          nullptr);
    g_closestDist = 1.0f;
    g_isPlayerFor = g_ped.b;
    CHECK(CTaskComplexGangLeader::TryToPassObject(Ped(), Group()) ==
          nullptr);

    // Drink/smoke/ambient anims
    ResetFakes();
    Put<int16>(g_ped.b, 0x32, 103);
    CHECK(CTaskComplexGangLeader::GetDrinkAnim(Ped()) == 301);
    CHECK(CTaskComplexGangLeader::GetSmokeAnim(Ped()) == 302);
    Put<int16>(g_ped.b, 0x32, 50);
    CHECK(CTaskComplexGangLeader::GetDrinkAnim(Ped()) == 299);
    CHECK(CTaskComplexGangLeader::GetSmokeAnim(Ped()) == 300);
    Put<int16>(g_held.b, 0x32, 1000);
    for (int seed = 1;; ++seed) {
        std::srand(seed);
        if (std::rand() & 1) {
            std::srand(seed);
            break;
        }
    }
    CHECK(CTaskComplexGangLeader::GetRandomGangAmbientAnim(
              Ped(), reinterpret_cast<CEntity*>(g_held.b)) == 299);
    int32 ambient = CTaskComplexGangLeader::GetRandomGangAmbientAnim(
        Ped(), nullptr);
    CHECK(ambient >= 279 && ambient <= 286);

    // Speech
    ResetFakes();
    Put<int32>(g_closest.b, 0x720, 10);
    CTaskComplexGangLeader::DoGangAbuseSpeech(
        Ped(), reinterpret_cast<CPed*>(g_closest.b));
    CHECK(g_sayPhrases.size() == 1 && g_sayPhrases[0] == 7);
    Put<int32>(g_closest.b, 0x720, 8);
    CTaskComplexGangLeader::DoGangAbuseSpeech(
        Ped(), reinterpret_cast<CPed*>(g_closest.b));
    CHECK(g_sayPhrases.back() == 4);
    Put<int32>(g_closest.b, 0x720, 9);
    CTaskComplexGangLeader::DoGangAbuseSpeech(
        Ped(), reinterpret_cast<CPed*>(g_closest.b));
    CHECK(g_sayPhrases.size() == 2);
    Put<int32>(g_closest.b, 0x720, 14);
    CTaskComplexGangLeader::DoGangAttackSpeech(
        Ped(), reinterpret_cast<CPed*>(g_closest.b));
    CHECK(g_sayPhrases.back() == 19);
    Put<int32>(g_closest.b, 0x720, 7);
    CTaskComplexGangLeader::DoGangAttackSpeech(
        Ped(), reinterpret_cast<CPed*>(g_closest.b));
    CHECK(g_sayPhrases.back() == 17);
    CTaskComplexGangLeader::DoGangAttackSpeech(nullptr, Ped());
    CHECK(g_sayPhrases.size() == 4);

    // ControlSubTask: anim block load / request / release
    ResetFakes();
    Put<void*>(worldPlayers, 0, g_playerPed.b);
    animBlocks[g_blockIndex * 0x20 + 0x10] = 1;
    {
        Derived task(Group());
        task.m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
        g_visible = false;
        CHECK(task.ControlSubTask(Ped()) == task.m_pSubTask);
        CHECK(g_addRefCalls == 1 && task.m_animsReferenced == 1);
        CHECK(task.scanCalls == 1);
        g_busy = true;
        task.ControlSubTask(Ped());
        CHECK(g_removeRefCalls == 1 && task.m_animsReferenced == 0);
        g_busy = false;
        animBlocks[g_blockIndex * 0x20 + 0x10] = 0;
        task.ControlSubTask(Ped());
        CHECK(g_requestModel == g_blockIndex + 25575);
        CHECK(task.m_animsReferenced == 0);
        task.m_animsReferenced = 0;
    }

    // ControlSubTask: stand-still node invalid -> wander
    ResetFakes();
    Put<void*>(worldPlayers, 0, g_playerPed.b);
    {
        Derived task(Group());
        task.m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
        task.m_animsReferenced = 1;
        g_subType = 203;
        frameCounter = 16;
        g_nodeResult = 0x1234FFFF;
        CTask* next = task.ControlSubTask(Ped());
        CHECK(g_wanderGangCalls == 1);
        CHECK(task.m_wanderTimer.m_iDuration >= 20000 &&
              task.m_wanderTimer.m_iDuration < 60000);
        std::free(next);
        task.m_animsReferenced = 0;
    }
    frameCounter = 1;

    // ControlSubTask: wander timer out, near node -> stand still
    ResetFakes();
    Put<void*>(worldPlayers, 0, g_playerPed.b);
    {
        Derived task(Group());
        task.m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
        task.m_animsReferenced = 1;
        g_subType = 912;
        task.m_wanderTimer.m_bIsActive = 1;
        task.m_wanderTimer.m_iStartTime = 90000;
        task.m_wanderTimer.m_iDuration = 5000;
        CTask* next = task.ControlSubTask(Ped());
        CHECK(g_allocatorType == 5);
        CHECK(g_standStillCalls == 1 && g_standStillTime == 500);
        std::free(next);
        task.m_animsReferenced = 0;
    }

    // ControlSubTask: exhale fx
    ResetFakes();
    Put<void*>(worldPlayers, 0, g_playerPed.b);
    {
        Derived task(Group());
        task.m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
        task.m_animsReferenced = 1;
        task.m_exhaleTimer.m_bIsActive = 1;
        task.m_exhaleTimer.m_iStartTime = 90000;
        task.m_exhaleTimer.m_iDuration = 1000;
        g_visible = false;
        task.ControlSubTask(Ped());
        CHECK(g_fxCreateCalls == 1 && g_fxAttachBone == 5 &&
              g_fxPlayCalls == 1);
        CHECK(task.m_exhaleTimer.m_bIsActive == 0);
        task.m_animsReferenced = 0;
    }

    // ControlSubTask: look at a member
    ResetFakes();
    Put<void*>(worldPlayers, 0, g_playerPed.b);
    {
        Derived task(Group());
        task.m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
        task.m_animsReferenced = 1;
        g_looking = false;
        for (void*& m : g_members)
            m = g_member.b;
        SeedFor(100.0f, [](float v) { return v >= 96.0f; });
        task.ControlSubTask(Ped());
        CHECK(g_lookAtCalls == 1);
        CHECK(g_lookAtDuration >= 3000 && g_lookAtDuration < 5000);
        task.m_animsReferenced = 0;
    }

    // ControlSubTask: pass the drink to closest member
    ResetFakes();
    Put<void*>(worldPlayers, 0, g_playerPed.b);
    {
        Derived task(Group());
        task.m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
        task.m_animsReferenced = 1;
        g_heldEntity = g_held.b;
        Put<int16>(g_held.b, 0x32, 1000);
        g_closestPed = g_closest.b;
        g_closestDist = 2.0f;
        SeedFor(500.0f,
                [](float v) { return static_cast<int32>(v) == 200; });
        CTask* next = task.ControlSubTask(Ped());
        CHECK(g_sayPhrases.size() == 2 && g_sayPhrases[0] == 23 &&
              g_sayPhrases[1] == 24);
        CHECK(g_eventGroupAddCalls == 1);
        CHECK(Get<void*>(next, 0x18) == g_closest.b);
        CHECK(Get<uint8>(next, 0x20) == 1);
        std::free(next);
        task.m_animsReferenced = 0;
    }

    // ControlSubTask: ambient anim on hold task
    ResetFakes();
    Put<void*>(worldPlayers, 0, g_playerPed.b);
    {
        Derived task(Group());
        task.m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
        task.m_animsReferenced = 1;
        g_heldEntity = g_held.b;
        Put<int16>(g_held.b, 0x32, 42);
        g_task307 = g_holdTask.b;
        for (int seed = 1;; ++seed) {
            std::srand(seed);
            float a = static_cast<float>(std::rand() & 0xFFFF) *
                      (1.0f / 65536.0f) * 500.0f;
            float b = static_cast<float>(std::rand() & 0xFFFF) *
                      (1.0f / 65536.0f) * 100.0f;
            if (static_cast<int32>(a) != 200 &&
                static_cast<int32>(b) == 50) {
                std::srand(seed);
                break;
            }
        }
        task.ControlSubTask(Ped());
        CHECK(g_playAnimCalls == 1 && g_playAnimGroup == 52);
        CHECK(g_playAnimAnim >= 279 && g_playAnimAnim <= 286);
        task.m_animsReferenced = 0;
    }

    // ControlSubTask: no held entity -> run anim / hand signal
    ResetFakes();
    Put<void*>(worldPlayers, 0, g_playerPed.b);
    {
        Derived task(Group());
        task.m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
        task.m_animsReferenced = 1;
        SeedFor(500.0f, [](float v) {
            int32 r = static_cast<int32>(v);
            return r >= 51 && r <= 55;
        });
        task.ControlSubTask(Ped());
        CHECK(g_runAnimCalls == 1 && g_setSecondarySlot == 4);
        SeedFor(500.0f,
                [](float v) { return static_cast<int32>(v) == 100; });
        task.ControlSubTask(Ped());
        CHECK(g_handSignalCalls == 1);
        task.m_animsReferenced = 0;
    }

    // ScanForStuff: timer gate, lean on vehicle, recruit
    ResetFakes();
    {
        CTaskComplexGangLeader task(Group());
        task.m_scanTimer.m_bIsActive = 1;
        task.m_scanTimer.m_iStartTime = 100000;
        task.m_scanTimer.m_iDuration = 10000;
        task.ScanForStuff(Ped());
        CHECK(g_eventNewCalls == 0);
    }
    ResetFakes();
    {
        CTaskComplexGangLeader task(Group());
        Put<void*>(g_intel.b, 0x190, g_vehicle.b);
        Put<uint8>(g_vehicle.b, 0x5A, 0x20);
        Put<CVector>(g_vehicle.b, 0x8, CVector(2, 2, 3));
        SeedFor(100.0f, [](float v) { return v <= 4.0f; });
        task.ScanForStuff(Ped());
        CHECK(g_eventNewCalls == 1 && g_groupAddEventCalls == 1);
        CHECK(Get<void*>(g_lastEventNew, 0x10) == g_vehicle.b);
        int32 dur = Get<int32>(g_lastEventNew, 0x18);
        CHECK(dur >= 10000 && dur < 25000);
        CHECK(task.m_scanTimer.m_iDuration == 60000);
        std::free(g_lastEventNew);
    }
    ResetFakes();
    {
        CTaskComplexGangLeader task(Group());
        Put<void*>(g_intel.b, 0x228, g_candidate.b);
        Put<uint8>(g_candidate.b, 0x548, 1);
        Put<int32>(g_candidate.b, 0x720, 7);
        Put<CVector>(g_candidate.b, 0x8, CVector(0, 0, 0));
        g_members[0] = g_member.b;
        Put<CVector>(g_member.b, 0x8, CVector(5, 0, 0));
        SeedFor(100.0f,
                [](float v) { return static_cast<int32>(v) == 20; });
        task.ScanForStuff(Ped());
        CHECK(g_beInGroupCalls == 1 && g_beInGroupId == 7);
        CHECK(g_scriptEventCalls == 1 && g_addFollowerCalls == 1 &&
              g_groupProcessCalls == 1);
        CHECK(g_eventGroupAddCalls == 3); // script + 2 partner
        CHECK(task.m_scanTimer.m_iDuration == 10000);
    }

    if (g_failures == 0)
        std::printf("all gang leader tests passed\n");
    return g_failures ? 1 : 0;
}
