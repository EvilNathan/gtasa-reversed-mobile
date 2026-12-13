#include "TaskComplexGangLeader.h"

#include <cmath>
#include <cstddef>
#include <cstdlib>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Ped/entity field
// offsets: +0x08 position (when no matrix), +0x18 matrix ptr
// (position at matrix+0x30), +0x20 clump, +0x32 int16 model
// index, +0x538 intelligence ptr (task manager +0x08, event
// group +0xC8, vehicle scanner array +0x190, ped scanner array
// +0x228), +0x540 ptr whose +0x4C int is the player group id
// (name BELUM TERBUKTI), +0x548 byte == 1 gate in ScanForStuff
// (name BELUM TERBUKTI), +0x550 int <= 5 gate in ControlSubTask
// (name BELUM TERBUKTI), +0x56E bit0 / +0x585 bit0 / +0x610
// byte / +0x738 int vehicle gates (names BELUM TERBUKTI),
// +0x584/+0x58C flag qwords (bit8 of +0x584, bit22 of +0x58C),
// +0x708 vehicle ptr, +0x720 int ped type, +0x8DC int8 index
// into 0x20-byte slots whose +0x730 int must be 0 for a pass
// (weapon slot, INFERENSI). CPedGroup: membership +0x10,
// intelligence +0x60. CAnimBlock stride 0x20, byte +0x10 == 1
// means loaded (INFERENSI). CPedGroups::ms_groups stride
// 0x4A0, membership +0x10. CWorld::Players stride 0x1D8, ped
// ptr +0x00. Anim association float +0x38 is the blend amount
// (INFERENSI).

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* ExtEventNew(std::size_t size) asm("_ZN6CEventnwEm");
void ExtTaskComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void ExtEventCtor(void* self) asm("_ZN6CEventC2Ev");
void ExtEventDtor(void* self) asm("_ZN6CEventD2Ev");
void ExtTurnToFaceCtor(void* self, void* entity, float a, float b)
    asm("_ZN35CTaskComplexTurnToFaceEntityOrCoordC1EP7CEntityff");
void ExtStandStillCtor(void* self, int32 time, bool a, bool b,
                       float radius)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
void ExtWanderGangCtor(void* self, int32 moveState, uint8 dir,
                       int32 time, bool sensibly, float radius)
    asm("_ZN22CTaskComplexWanderGangC1Eihibf");
float ExtWanderGangDistSq(void* self, void* ped)
    asm("_ZN22CTaskComplexWanderGang19GetDistanceSqToNodeEP4CPed");
bool ExtWanderGangCanJoin(void* self)
    asm("_ZN22CTaskComplexWanderGang11CanJoinGangEv");
void ExtRunAnimCtor(void* self, int32 group, int32 anim,
                    float blend, bool flag)
    asm("_ZN18CTaskSimpleRunAnimC1E12AssocGroupId11AnimationIdfb");
void ExtHandSignalCtor(void* self, int32 anim, float blend)
    asm("_ZN30CTaskComplexPlayHandSignalAnimC1E11AnimationIdf");
void ExtBeInGroupCtor(void* self, int32 groupId, bool flag)
    asm("_ZN21CTaskComplexBeInGroupC1Eib");
void ExtHoldEntityPlayAnim(void* self, int32 anim, int32 group)
    asm("_ZN21CTaskSimpleHoldEntity8PlayAnimE11AnimationId12AssocGroupId");

int32 ExtCountMembers(const void* membership)
    asm("_ZNK19CPedGroupMembership12CountMembersEv");
void* ExtGetMember(const void* membership, int32 index)
    asm("_ZNK19CPedGroupMembership9GetMemberEi");
int32 ExtCountExcludingLeader(const void* membership)
    asm("_ZNK19CPedGroupMembership27CountMembersExcludingLeaderEv");
bool ExtIsMember(const void* membership, const void* ped)
    asm("_ZNK19CPedGroupMembership8IsMemberEPK4CPed");
void ExtAddFollower(void* membership, void* ped)
    asm("_ZN19CPedGroupMembership11AddFollowerEP4CPed");
void* ExtGetClosestGroupPed(void* group, void* ped, float* dist)
    asm("_ZN9CPedGroup18GetClosestGroupPedEP4CPedPf");
void ExtPedGroupProcess(void* group) asm("_ZN9CPedGroup7ProcessEv");
void* ExtGetPedsGroup(const void* ped)
    asm("_ZN10CPedGroups12GetPedsGroupEPK4CPed");
int32 ExtGetGroupId(void* group)
    asm("_ZN10CPedGroups10GetGroupIdEP9CPedGroup");
void ExtSetAllocatorType(void* intelligence, int32 type)
    asm("_ZN21CPedGroupIntelligence27SetDefaultTaskAllocatorTypeEi");
void ExtGroupAddEvent(void* intelligence, void* event)
    asm("_ZN21CPedGroupIntelligence8AddEventER6CEvent");

int32 ExtGetAnimBlockIndex(const char* name)
    asm("_ZN12CAnimManager22GetAnimationBlockIndexEPKc");
void ExtAddAnimBlockRef(int32 block)
    asm("_ZN12CAnimManager15AddAnimBlockRefEi");
void ExtRemoveAnimBlockRef(int32 block)
    asm("_ZN12CAnimManager18RemoveAnimBlockRefEi");
bool ExtStreamingIsVeryBusy() asm("_ZN10CStreaming10IsVeryBusyEv");
void ExtRequestModel(int32 model, int32 flags)
    asm("_ZN10CStreaming12RequestModelEii");

void* ExtCreateFxSystem(void* fxMan, const char* name, float* offset,
                        void* matrix, uint8 flag)
    asm("_ZN11FxManager_c14CreateFxSystemEPcP5RwV3dP11RwMatrixTagh");
void ExtFxAttachToBone(void* fx, void* entity, int32 bone)
    asm("_ZN10FxSystem_c12AttachToBoneEP7CEntityi");
void ExtFxPlayAndKill(void* fx) asm("_ZN10FxSystem_c11PlayAndKillEv");

bool ExtIsVisible(void* entity) asm("_ZN7CEntity9IsVisibleEv");
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
uint8 ExtIkIsLooking(void* ik, void* ped)
    asm("_ZN16IKChainManager_c9IsLookingEP4CPed");
void ExtIkLookAt(void* ik, const char* name, void* ped, void* entity,
                 int32 duration, int32 priority, void* offset,
                 uint16 flag, float blend, int32 a, int32 b,
                 uint8 c)
    asm("_ZN16IKChainManager_c6LookAtEPcP4CPedP7CEntityiiP5RwV3dhfiih");
void ExtIkAbortLookAt(void* ik, void* ped, int32 time)
    asm("_ZN16IKChainManager_c11AbortLookAtEP4CPedi");

void* ExtGetHeldEntity(void* ped)
    asm("_ZN4CPed29GetEntityThatThisPedIsHoldingEv");
void ExtPedSay(void* ped, uint16 phrase, uint32 delay, float volume,
               uint8 a, uint8 b, uint8 c)
    asm("_ZN4CPed3SayEtjfhhh");
bool ExtPedIsPlayer(const void* ped) asm("_ZNK4CPed8IsPlayerEv");
uint8 ExtIsPlayingHandSignal(void* ped)
    asm("_ZN4CPed19IsPlayingHandSignalEv");
void* ExtGetAssociation(void* clump, uint32 animId)
    asm("_Z30RpAnimBlendClumpGetAssociationP7RpClumpj");
void* ExtFindActiveTaskByType(const void* taskManager, int32 type)
    asm("_ZNK12CTaskManager20FindActiveTaskByTypeEi");
void* ExtGetTaskSecondary(const void* taskManager, int32 slot)
    asm("_ZNK12CTaskManager16GetTaskSecondaryEi");
void ExtSetTaskSecondary(void* taskManager, void* task, int32 slot)
    asm("_ZN12CTaskManager16SetTaskSecondaryEP5CTaski");
void ExtEventGroupAdd(void* eventGroup, void* event, bool flag)
    asm("_ZN11CEventGroup3AddER6CEventb");
void ExtEventGroupEventCtor(void* self, void* ped, void* event)
    asm("_ZN16CEventGroupEventC1EP4CPedP6CEvent");
void ExtEventGroupEventDtor(void* self)
    asm("_ZN16CEventGroupEventD1Ev");
void ExtEventScriptCommandCtor(void* self, int32 type, void* task,
                               bool flag)
    asm("_ZN19CEventScriptCommandC1EiP5CTaskb");
void ExtEventScriptCommandDtor(void* self)
    asm("_ZN19CEventScriptCommandD1Ev");
void* ExtFindPlayerPed(int32 index) asm("_Z13FindPlayerPedi");
uint32 ExtFindNodeClosest(void* paths, CVector coors, uint8 type,
                          float maxDist, bool a, bool b, bool c,
                          bool d, bool e)
    asm("_ZN9CPathFind22FindNodeClosestToCoorsE7CVectorhfbbbbb");

extern int32 timeInMilliseconds
    asm("_ZN6CTimer22m_snTimeInMillisecondsE");
extern int32 frameCounter asm("_ZN6CTimer14m_FrameCounterE");
extern char worldPlayers[] asm("_ZN6CWorld7PlayersE");
extern uint8 playerInFocus asm("_ZN6CWorld13PlayerInFocusE");
extern char animBlocks[] asm("_ZN12CAnimManager14ms_aAnimBlocksE");
extern char pedGroups[] asm("_ZN10CPedGroups9ms_groupsE");
extern uint16 miGangDrink asm("MI_GANG_DRINK");
extern uint16 miGangSmoke asm("MI_GANG_SMOKE");
extern char ikChainMan[] asm("g_ikChainMan");
extern char fxMan[] asm("g_fxMan");
extern char thePaths[] asm("ThePaths");
extern float headingChangeRateFrac
    asm("_ZN25CTaskSimpleAchieveHeading25ms_fHeadingChangeRateFracE");
extern float headingTolerance
    asm("_ZN25CTaskSimpleAchieveHeading20ms_fHeadingToleranceE");
// Weak: resolved from the original binary at integration; host
// tests link with these null instead of stubbing vtables.
extern char vtPassObject[] asm("_ZTV22CTaskComplexPassObject")
    __attribute__((weak));
extern char vtEventPassObject[] asm("_ZTV16CEventPassObject")
    __attribute__((weak));
extern char vtEventLeanOnVehicle[] asm("_ZTV19CEventLeanOnVehicle")
    __attribute__((weak));
extern char vtEventCreatePartnerTask[]
    asm("_ZTV23CEventCreatePartnerTask") __attribute__((weak));
} // extern "C"

template <typename T>
T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}
template <typename T>
const T& At(const void* base, std::size_t off) {
    return *reinterpret_cast<const T*>(
        static_cast<const uint8*>(base) + off);
}

const CVector& EntityPos(const void* entity) {
    void* matrix = At<void*>(entity, 0x18);
    const uint8* base = matrix
        ? static_cast<const uint8*>(matrix) + 0x30
        : reinterpret_cast<const uint8*>(entity) + 0x8;
    return *reinterpret_cast<const CVector*>(base);
}

// (rand() & 0xFFFF) * 2^-16, TERAMATI at every call site.
float Rand01() {
    return static_cast<float>(std::rand() & 0xFFFF) *
           (1.0f / 65536.0f);
}
int32 RandDir() { return static_cast<int32>(Rand01() * 8.0f); }

// CTaskTimer::Start / IsOutOfTime inlined (TERAMATI): Start
// leaves m_bIsStopped untouched; IsOutOfTime clears a stopped
// timer and restarts it from now, then compares unsigned.
void StartTimer(CTaskTimer& timer, int32 duration) {
    timer.m_iStartTime = timeInMilliseconds;
    timer.m_iDuration = duration;
    timer.m_bIsActive = 1;
}
bool TimerOutOfTime(CTaskTimer& timer) {
    int32 start = timer.m_iStartTime;
    if (timer.m_bIsStopped) {
        timer.m_bIsStopped = 0;
        start = timeInMilliseconds;
        timer.m_iStartTime = start;
    }
    return static_cast<uint32>(timer.m_iDuration + start) <=
           static_cast<uint32>(timeInMilliseconds);
}

void* Membership(void* group) {
    return static_cast<uint8*>(group) + 0x10;
}
void* GroupIntelligence(void* group) {
    return static_cast<uint8*>(group) + 0x60;
}
void* Intelligence(const void* ped) { return At<void*>(ped, 0x538); }
void* TaskManager(const void* ped) {
    return static_cast<uint8*>(Intelligence(ped)) + 0x8;
}
void* EventGroup(const void* ped) {
    return static_cast<uint8*>(Intelligence(ped)) + 0xC8;
}

CTask* MakeStandStill(int32 time) {
    void* task = ExtTaskNew(0x28);
    ExtStandStillCtor(task, time, false, false, 8.0f);
    return static_cast<CTask*>(task);
}
CTask* MakeWanderGang() {
    void* task = ExtTaskNew(0x48);
    ExtWanderGangCtor(task, 4, static_cast<uint8>(RandDir()), 5000,
                      true, 0.05f);
    return static_cast<CTask*>(task);
}

// Player vehicle speed gate shared by ControlSubTask (inlined
// ShouldLoadGangAnims) and ShouldLoadGangAnims itself.
bool ShouldLoad() {
    void* player = At<void*>(worldPlayers, playerInFocus * 0x1D8);
    void* vehicle = At<void*>(player, 0x708);
    if (vehicle && (At<uint64>(player, 0x584) & 0x100)) {
        const float* vel =
            reinterpret_cast<const float*>(
                static_cast<const uint8*>(vehicle) + 0x68);
        float speedSq = vel[1] * vel[1];
        speedSq = vel[0] * vel[0] + speedSq;
        speedSq = vel[2] * vel[2] + speedSq;
        if (speedSq > 0.04f)
            return false;
    }
    return !ExtStreamingIsVeryBusy();
}

// Stack CEventCreatePartnerTask (size 0x28, INFERENSI from the
// frame layout): type +0x10, partner ref +0x18, byte +0x20,
// int +0x24 = 0x3F000000.
void SendPartnerTaskEvent(char* event, void* ped, void* partner,
                          int32 type, uint8 flag) {
    ExtEventCtor(event);
    At<void*>(event, 0) = vtEventCreatePartnerTask + 0x10;
    At<int32>(event, 0x10) = type;
    At<void*>(event, 0x18) = partner;
    At<uint8>(event, 0x20) = flag;
    At<int32>(event, 0x24) = 0x3F000000;
    if (partner)
        ExtRegisterReference(partner, &At<void*>(event, 0x18));
    ExtEventGroupAdd(EventGroup(ped), event, false);
}
void DestroyPartnerTaskEvent(char* event) {
    At<void*>(event, 0) = vtEventCreatePartnerTask + 0x10;
    if (At<void*>(event, 0x18))
        ExtCleanUpOldReference(At<void*>(event, 0x18),
                               &At<void*>(event, 0x18));
    ExtEventDtor(event);
}

} // namespace

CTaskComplexGangLeader::CTaskComplexGangLeader(CPedGroup* pedGroup)
    : m_pPedGroup(pedGroup) {
    m_wanderTimer.m_iStartTime = 0;
    m_wanderTimer.m_iDuration = 0;
    m_wanderTimer.m_bIsActive = 0;
    m_wanderTimer.m_bIsStopped = 0;
    m_scanTimer.m_iStartTime = 0;
    m_scanTimer.m_iDuration = 0;
    m_scanTimer.m_bIsActive = 0;
    m_scanTimer.m_bIsStopped = 0;
    m_exhaleTimer.m_iStartTime = 0;
    m_exhaleTimer.m_iDuration = 0;
    m_exhaleTimer.m_bIsActive = 0;
    m_exhaleTimer.m_bIsStopped = 0;
    m_animsReferenced = 0;
}

CTaskComplexGangLeader::~CTaskComplexGangLeader() {
    if (m_animsReferenced) {
        ExtRemoveAnimBlockRef(ExtGetAnimBlockIndex("gangs"));
        m_animsReferenced = 0;
    }
}

CTask* CTaskComplexGangLeader::Clone() const {
    return new CTaskComplexGangLeader(m_pPedGroup);
}

int32 CTaskComplexGangLeader::GetTaskType() const { return 1201; }

bool CTaskComplexGangLeader::MakeAbortable(CPed* ped, int32 priority,
                                           const CEvent* event) {
    if (m_pSubTask &&
        !m_pSubTask->MakeAbortable(ped, priority, event))
        return false;
    At<uint64>(ped, 0x58C) &= ~uint64(0x400000);
    return true;
}

CTask* CTaskComplexGangLeader::CreateNextSubTask(CPed*) {
    int32 count = ExtCountMembers(Membership(m_pPedGroup));
    if (m_pSubTask &&
        (m_pSubTask->GetTaskType() == 203 ||
         m_pSubTask->GetTaskType() == 426)) {
        void* member = ExtGetMember(
            Membership(m_pPedGroup),
            static_cast<int32>(Rand01() *
                               static_cast<float>(count)));
        if (member) {
            void* task = ExtTaskNew(0x38);
            ExtTurnToFaceCtor(task, member, headingChangeRateFrac,
                              headingTolerance);
            return static_cast<CTask*>(task);
        }
    }
    if (count >= 3 &&
        static_cast<int32>(Rand01() * 100.0f) < 96)
        return MakeStandStill(5000);
    StartTimer(m_wanderTimer,
               15000 + static_cast<int32>(Rand01() * 15000.0f));
    return MakeWanderGang();
}

CTask* CTaskComplexGangLeader::CreateFirstSubTask(CPed* ped) {
    return CreateNextSubTask(ped); // virtual, slot 10
}

bool CTaskComplexGangLeader::ShouldLoadGangAnims() {
    return ShouldLoad();
}

CPed* CTaskComplexGangLeader::TryToPassObject(CPed* ped,
                                              CPedGroup* group) {
    float dist;
    void* closest = ExtGetClosestGroupPed(group, ped, &dist);
    if (!closest || dist >= 4.0f || ExtPedIsPlayer(ped))
        return nullptr;
    return static_cast<CPed*>(closest);
}

AnimationId CTaskComplexGangLeader::GetDrinkAnim(CPed* ped) {
    int16 model = At<int16>(ped, 0x32);
    return static_cast<AnimationId>(model == 103 || model == 105
                                        ? 301
                                        : 299);
}

AnimationId CTaskComplexGangLeader::GetSmokeAnim(CPed* ped) {
    int16 model = At<int16>(ped, 0x32);
    return static_cast<AnimationId>(model == 103 || model == 105
                                        ? 302
                                        : 300);
}

AnimationId
CTaskComplexGangLeader::GetRandomGangAmbientAnim(CPed* ped,
                                                 CEntity* entity) {
    if (entity) {
        int16 model = At<int16>(entity, 0x32);
        if (model == static_cast<int16>(miGangDrink)) {
            if (std::rand() & 1)
                return GetDrinkAnim(ped);
            return static_cast<AnimationId>(
                279 + static_cast<int32>(Rand01() * 4.0f));
        }
        if (model == static_cast<int16>(miGangSmoke) &&
            (std::rand() & 1))
            return GetSmokeAnim(ped);
    }
    return static_cast<AnimationId>(279 + RandDir());
}

void CTaskComplexGangLeader::DoGangAbuseSpeech(CPed* ped,
                                               CPed* other) {
    if (static_cast<uint32>(At<int32>(ped, 0x720) - 7) > 9)
        return;
    int32 otherType = At<int32>(other, 0x720);
    if (static_cast<uint32>(otherType - 7) >= 10) {
        if (!ExtPedIsPlayer(other))
            return;
        otherType = At<int32>(other, 0x720);
    }
    uint16 phrase;
    if (otherType == 8)
        phrase = 4;
    else if (otherType == 7)
        phrase = 1;
    else if (ExtPedIsPlayer(other))
        phrase = 4;
    else if (otherType == 10)
        phrase = 7;
    else if (otherType == 11)
        phrase = 8;
    else if (otherType == 12)
        phrase = 6;
    else if (otherType == 13)
        phrase = 5;
    else if (otherType == 14)
        phrase = 3;
    else
        return;
    ExtPedSay(ped, phrase, 0, 1.0f, 0, 0, 0);
}

void CTaskComplexGangLeader::DoGangAttackSpeech(CPed* ped,
                                                CPed* other) {
    if (!ped || !other)
        return;
    if (static_cast<uint32>(At<int32>(ped, 0x720) - 7) > 9)
        return;
    int32 otherType = At<int32>(other, 0x720);
    if (static_cast<uint32>(otherType - 7) >= 10) {
        if (ExtFindPlayerPed(0) != other)
            return;
        otherType = At<int32>(other, 0x720);
    }
    uint16 phrase;
    if (otherType == 14)
        phrase = 19;
    else if (otherType == 9)
        phrase = 18;
    else if (otherType == 7)
        phrase = 17;
    else
        return;
    ExtPedSay(ped, phrase, 0, 1.0f, 0, 0, 0);
}

CTask* CTaskComplexGangLeader::ControlSubTask(CPed* ped) {
    At<uint64>(ped, 0x58C) &= ~uint64(0x400000);
    bool shouldLoad = ShouldLoad();
    if (!m_animsReferenced) {
        if (shouldLoad) {
            int32 block = ExtGetAnimBlockIndex("gangs");
            if (At<uint8>(animBlocks, block * 0x20 + 0x10) == 1) {
                ExtAddAnimBlockRef(block);
                m_animsReferenced = 1;
            } else {
                ExtRequestModel(block + 25575, 8);
            }
        }
    } else if (!shouldLoad) {
        ExtRemoveAnimBlockRef(ExtGetAnimBlockIndex("gangs"));
        m_animsReferenced = 0;
    }

    if (m_pSubTask->GetTaskType() == 203 &&
        (frameCounter & 0xF) == 0) {
        uint32 node = ExtFindNodeClosest(
            thePaths, EntityPos(ped), 1, 2.0f, false, false, false,
            false, false);
        if ((node & 0xFFFF) == 0xFFFF) {
            StartTimer(
                m_wanderTimer,
                20000 + static_cast<int32>(Rand01() * 40000.0f));
            return MakeWanderGang();
        }
    }

    if (m_pSubTask->GetTaskType() == 912 && m_wanderTimer.m_bIsActive &&
        TimerOutOfTime(m_wanderTimer) &&
        ExtWanderGangDistSq(m_pSubTask, ped) < 2.0f) {
        ExtSetAllocatorType(GroupIntelligence(m_pPedGroup), 5);
        return MakeStandStill(500);
    }

    if (m_exhaleTimer.m_bIsActive && TimerOutOfTime(m_exhaleTimer)) {
        void* clump = At<void*>(ped, 0x20);
        if (clump) {
            float offset[3] = {0.0f, 0.1f, 0.0f};
            void* matrix =
                static_cast<uint8*>(At<void*>(clump, 0x8)) + 0x20;
            void* fx = ExtCreateFxSystem(fxMan, "exhale", offset,
                                         matrix, 0);
            if (fx) {
                ExtFxAttachToBone(fx, ped, 5);
                ExtFxPlayAndKill(fx);
            }
            m_exhaleTimer.m_bIsActive = 0;
        }
        // No clump: timer stays active (quirk, TERAMATI).
    }

    ScanForStuff(ped); // virtual, slot 13

    if (!ExtIsVisible(ped))
        return m_pSubTask;

    if (!ExtIkIsLooking(ikChainMan, ped) &&
        static_cast<int32>(Rand01() * 100.0f) >= 96) {
        int32 durationRand = std::rand();
        void* member =
            ExtGetMember(Membership(m_pPedGroup), RandDir());
        if (member && member != ped) {
            int32 duration =
                3000 + static_cast<int32>(
                           static_cast<float>(durationRand & 0xFFFF) *
                           (1.0f / 65536.0f) * 2000.0f);
            ExtIkLookAt(ikChainMan, "TaskGangLeader", ped, member,
                        static_cast<int32>(
                            static_cast<float>(duration)),
                        5, nullptr, 1, 0.15f, 500, 3, 0);
        }
    }

    if (!m_animsReferenced || At<int32>(ped, 0x550) > 5)
        return m_pSubTask;

    void* held = ExtGetHeldEntity(ped);
    if (!held) {
        if (ExtIsPlayingHandSignal(ped) ||
            ExtGetTaskSecondary(TaskManager(ped), 4))
            return m_pSubTask;
        int32 roll = static_cast<int32>(Rand01() * 500.0f);
        if (static_cast<uint32>(roll - 51) <= 4) {
            void* task = ExtTaskNew(0x30);
            ExtRunAnimCtor(task, 52, 279 + RandDir(), 4.0f, false);
            ExtSetTaskSecondary(TaskManager(ped), task, 4);
        } else if (roll == 100) {
            void* task = ExtTaskNew(0x28);
            ExtHandSignalCtor(task, -1, 4.0f);
            ExtSetTaskSecondary(TaskManager(ped), task, 4);
        }
        return m_pSubTask;
    }

    void* clump = At<void*>(ped, 0x20);
    void* assoc[4];
    for (int32 i = 0; i < 4; ++i)
        assoc[i] = ExtGetAssociation(clump, 299 + i);
    bool anyAssoc = assoc[0] || assoc[1] || assoc[2] || assoc[3];
    if (anyAssoc) {
        if (ExtIkIsLooking(ikChainMan, ped))
            ExtIkAbortLookAt(ikChainMan, ped, 250);
        At<uint64>(ped, 0x58C) |= uint64(0x400000);
    }
    if (((assoc[1] && At<float>(assoc[1], 0x38) < 0.5f) ||
         (assoc[3] && At<float>(assoc[3], 0x38) < 0.5f)) &&
        !m_exhaleTimer.m_bIsActive)
        StartTimer(m_exhaleTimer, 2700);

    int16 heldModel = At<int16>(held, 0x32);
    if (heldModel == static_cast<int16>(miGangDrink))
        ExtPedSay(ped, 23, 0, 0.2f, 0, 0, 0);
    else if (heldModel == static_cast<int16>(miGangSmoke))
        ExtPedSay(ped, 200, 0, 0.2f, 0, 0, 0);

    if (ExtFindActiveTaskByType(TaskManager(ped), 1211))
        return m_pSubTask;

    if (static_cast<int32>(Rand01() * 500.0f) == 200) {
        if (anyAssoc)
            return m_pSubTask;
        float dist;
        void* closest =
            ExtGetClosestGroupPed(m_pPedGroup, ped, &dist);
        if (!closest || dist >= 4.0f || ExtPedIsPlayer(ped) ||
            ExtGetHeldEntity(closest))
            return m_pSubTask;
        int8 slot = At<int8>(closest, 0x8DC);
        if (At<int32>(closest, slot * 0x20 + 0x730) != 0)
            return m_pSubTask;
        if (heldModel == static_cast<int16>(miGangDrink))
            ExtPedSay(closest, 24, 0, 1.0f, 0, 0, 0);
        else if (heldModel == static_cast<int16>(miGangSmoke))
            ExtPedSay(closest, 201, 0, 1.0f, 0, 0, 0);

        alignas(8) char event[0x20];
        ExtEventCtor(event);
        At<void*>(event, 0) = vtEventPassObject + 0x10;
        At<void*>(event, 0x10) = ped;
        ExtRegisterReference(ped, &At<void*>(event, 0x10));
        At<uint8>(event, 0x18) = 0;
        ExtEventGroupAdd(EventGroup(closest), event, false);

        void* task = ExtTaskNew(0x48);
        ExtTaskComplexCtor(task);
        At<uint16>(task, 0x38) = 0;
        At<void*>(task, 0x30) = nullptr;
        At<void*>(task, 0) = vtPassObject + 0x10;
        At<void*>(task, 0x18) = closest;
        At<uint8>(task, 0x20) = 1;
        ExtRegisterReference(closest, &At<void*>(task, 0x18));

        At<void*>(event, 0) = vtEventPassObject + 0x10;
        if (At<void*>(event, 0x10))
            ExtCleanUpOldReference(At<void*>(event, 0x10),
                                   &At<void*>(event, 0x10));
        ExtEventDtor(event);
        return static_cast<CTask*>(task);
    }

    if (static_cast<int32>(Rand01() * 100.0f) == 50) {
        void* holdTask =
            ExtFindActiveTaskByType(TaskManager(ped), 307);
        if (holdTask)
            ExtHoldEntityPlayAnim(
                holdTask,
                GetRandomGangAmbientAnim(
                    ped, static_cast<CEntity*>(held)),
                52);
    }
    return m_pSubTask;
}

void CTaskComplexGangLeader::ScanForStuff(CPed* ped) {
    if (m_scanTimer.m_bIsActive && !TimerOutOfTime(m_scanTimer))
        return;
    int32 roll = static_cast<int32>(Rand01() * 100.0f);
    if (roll <= 4) {
        void** vehicles = reinterpret_cast<void**>(
            static_cast<uint8*>(Intelligence(ped)) + 0x190);
        for (int32 i = 0; i < 16; ++i) {
            void* vehicle = vehicles[i];
            if (!vehicle || At<int32>(vehicle, 0x738) != 0 ||
                (At<uint8>(vehicle, 0x5A) & 0xF8) != 0x20 ||
                (At<uint8>(vehicle, 0x56E) & 1) ||
                At<uint8>(vehicle, 0x610) == 2)
                continue;
            const CVector& vPos = EntityPos(vehicle);
            const CVector& pPos = EntityPos(ped);
            float dz = vPos.z - pPos.z;
            if (std::fabs(dz) >= 5.0f)
                continue;
            float dx = vPos.x - pPos.x;
            float dy = vPos.y - pPos.y;
            float distSq = dz * dz + (dx * dx + dy * dy);
            if (distSq >= 300.0f)
                continue;
            void* event = ExtEventNew(0x20);
            ExtEventCtor(event);
            At<void*>(event, 0) = vtEventLeanOnVehicle + 0x10;
            At<void*>(event, 0x10) = vehicle;
            At<int32>(event, 0x18) =
                10000 + static_cast<int32>(Rand01() * 15000.0f);
            ExtRegisterReference(vehicle,
                                 &At<void*>(event, 0x10));
            alignas(8) char groupEvent[0x28];
            ExtEventGroupEventCtor(groupEvent, ped, event);
            ExtGroupAddEvent(GroupIntelligence(m_pPedGroup),
                             groupEvent);
            StartTimer(m_scanTimer, 60000);
            ExtEventGroupEventDtor(groupEvent);
            // No break: remaining vehicles are scanned too
            // (quirk, TERAMATI).
        }
        return;
    }
    if (roll != 20)
        return;

    void** candidates = reinterpret_cast<void**>(
        static_cast<uint8*>(Intelligence(ped)) + 0x228);
    for (int32 i = 0; i < 16; ++i) {
        void* candidate = candidates[i];
        if (!candidate || At<uint8>(candidate, 0x548) != 1 ||
            At<int32>(candidate, 0x720) != At<int32>(ped, 0x720))
            continue;
        void* group = ExtGetPedsGroup(candidate);
        if (group == m_pPedGroup || (At<uint8>(candidate, 0x585) & 1))
            continue;
        void* player = ExtFindPlayerPed(-1);
        int32 playerGroupId =
            At<int32>(At<void*>(player, 0x540), 0x4C);
        void* playerMembership =
            pedGroups + playerGroupId * 0x4A0 + 0x10;
        if (ExtIsMember(playerMembership, candidate))
            continue;
        void* wander =
            ExtFindActiveTaskByType(TaskManager(ped), 912);
        if (wander) {
            // Wander vtable slot 13 = GetWanderType.
            auto getWanderType =
                reinterpret_cast<int32 (*)(void*)>(
                    At<void*>(At<void*>(wander, 0), 0x68));
            if (getWanderType(wander) == 4 &&
                !ExtWanderGangCanJoin(wander))
                continue;
        }

        if (!group &&
            ExtCountExcludingLeader(Membership(m_pPedGroup)) <= 6) {
            void* task = ExtTaskNew(0x48);
            ExtBeInGroupCtor(task, ExtGetGroupId(m_pPedGroup),
                             false);
            alignas(8) char event[0x28];
            ExtEventScriptCommandCtor(event, 3, task, false);
            ExtEventGroupAdd(EventGroup(candidate), event, false);
            ExtAddFollower(Membership(m_pPedGroup), candidate);
            ExtPedGroupProcess(m_pPedGroup);
            ExtEventScriptCommandDtor(event);
        }

        void* closestMember = nullptr;
        float closestDistSq = 1.0e9f;
        const CVector& cPos = EntityPos(candidate);
        for (int32 j = 0; j < 8; ++j) {
            void* member = ExtGetMember(Membership(m_pPedGroup), j);
            if (!member || member == candidate)
                continue;
            const CVector& mPos = EntityPos(member);
            float dx = cPos.x - mPos.x;
            float dy = cPos.y - mPos.y;
            float dz = cPos.z - mPos.z;
            float distSq = dx * dx + dy * dy + dz * dz;
            if (distSq < closestDistSq) {
                closestDistSq = distSq;
                closestMember = member;
            }
        }
        if (closestDistSq <= 100.0f && closestDistSq >= 16.0f) {
            int32 type = static_cast<int32>(Rand01() * 7.0f);
            alignas(8) char event1[0x28];
            alignas(8) char event2[0x28];
            SendPartnerTaskEvent(event1, candidate, closestMember,
                                 type, 1);
            SendPartnerTaskEvent(event2, closestMember, candidate,
                                 type, 0);
            DestroyPartnerTaskEvent(event2);
            DestroyPartnerTaskEvent(event1);
        }
        StartTimer(m_scanTimer, 10000);
        return;
    }
}
