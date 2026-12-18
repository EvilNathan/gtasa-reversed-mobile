#include "TaskComplexGangFollower.h"

#include <cmath>
#include <cstddef>
#include <cstdlib>

// Static const data (TERAMATI .rodata 0x760848..0x76085F,
// in this order). ms_nUseClimbing storage lives in
// InitOverlay.cpp (revstor), not here.
const float CTaskComplexGangFollower::ms_fDistFromLeaderCanStop =
    8.0f;
const float
    CTaskComplexGangFollower::ms_fDistFromLeaderCanStopSqr =
    64.0f;
const float CTaskComplexGangFollower::ms_fTargetSlowDownDist =
    5.0f;
const float
    CTaskComplexGangFollower::ms_fTargetSlowDownDistSqr = 25.0f;
const float
    CTaskComplexGangFollower::ms_fLeaderIsMovingDeltaDistSqr =
    9.0f;
const int32 CTaskComplexGangFollower::ms_iMaxStaticCounter = 8;

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Ped/entity field
// offsets: +0x08 position (when no matrix), +0x18 matrix ptr
// (position at matrix+0x30, row at matrix+0x10), +0x20 clump,
// +0x32 int16 model index, +0x498 group byte gate for the
// random leave-group roll (name BELUM TERBUKTI), +0x538
// intelligence ptr (task manager +0x08, event group +0xC8,
// int at +0x414 compared against
// CPedIntelligence::ms_iStaticCounterStuckCount, name
// INFERENSI), +0x550 int move state (name INFERENSI),
// +0x584/+0x58C flag qwords (bit8 of +0x584 = in vehicle,
// INFERENSI; bit22 and bit48 of +0x58C), +0x708 vehicle ptr,
// +0x8DC int8 index into 0x20-byte slots whose +0x730 int
// must be 0 for a pass (weapon slot, INFERENSI). CPedGroup:
// membership +0x10. CAnimBlock stride 0x20, byte +0x10 == 1
// means loaded (INFERENSI). CWorld::Players stride 0x1D8, ped
// ptr +0x00. Anim association float +0x38 blend amount and
// +0x3C speed (INFERENSI). Go-to task fields +0x14 target,
// +0x20 radius, +0x24 flags byte (INFERENSI). Seek task
// fields +0x30 float and +0x58 offset vector (INFERENSI from
// the writes here). Formation offsets are 8-byte XY pairs
// (TERAMATI stride/indexing).

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtTaskComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void ExtTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void ExtEventCtor(void* self) asm("_ZN6CEventC2Ev");
void ExtEventDtor(void* self) asm("_ZN6CEventD2Ev");
void ExtStandStillCtor(void* self, int32 time, bool a, bool b,
                       float radius)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
void ExtWanderGangCtor(void* self, int32 moveState, uint8 dir,
                       int32 time, bool sensibly, float radius)
    asm("_ZN22CTaskComplexWanderGangC1Eihibf");
void ExtTurnToFaceCtor(void* self, void* entity, float a, float b)
    asm("_ZN35CTaskComplexTurnToFaceEntityOrCoordC1EP7CEntityff");
void ExtLeaveCarCtor(void* self, void* vehicle, int32 a, int32 b,
                     bool c, bool d)
    asm("_ZN20CTaskComplexLeaveCarC1EP8CVehicleiibb");
void ExtCarDriveCtor(void* self, void* vehicle, void* utility,
                     bool flag)
    asm("_ZN19CTaskSimpleCarDriveC1EP8CVehicleP28CTaskUtilityLineUpPedWithCarb");
void ExtRunAnimCtor(void* self, int32 group, int32 anim,
                    float blend, bool flag)
    asm("_ZN18CTaskSimpleRunAnimC1E12AssocGroupId11AnimationIdfb");
void ExtHandSignalCtor(void* self, int32 anim, float blend)
    asm("_ZN30CTaskComplexPlayHandSignalAnimC1E11AnimationIdf");
void ExtHoldEntityPlayAnim(void* self, int32 anim, int32 group)
    asm("_ZN21CTaskSimpleHoldEntity8PlayAnimE11AnimationId12AssocGroupId");
int32 ExtGetRandomGangAmbientAnim(void* ped, void* entity)
    asm("_ZN22CTaskComplexGangLeader24GetRandomGangAmbientAnimEP4CPedP7CEntity");

void ExtRemoveMember(void* membership, void* ped)
    asm("_ZN19CPedGroupMembership12RemoveMemberEP4CPed");
int32 ExtCountMembers(const void* membership)
    asm("_ZNK19CPedGroupMembership12CountMembersEv");
void* ExtGetMember(const void* membership, int32 index)
    asm("_ZNK19CPedGroupMembership9GetMemberEi");
void* ExtGetLeader(const void* membership)
    asm("_ZNK19CPedGroupMembership9GetLeaderEv");
void* ExtGetClosestGroupPed(void* group, void* ped, float* dist)
    asm("_ZN9CPedGroup18GetClosestGroupPedEP4CPedPf");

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
void ExtSetMoveAnimSpeed(void* ped, void* assoc)
    asm("_ZN4CPed16SetMoveAnimSpeedEP21CAnimBlendAssociation");
int32 ExtGetMoveStateFromGoToTask(const void* intelligence)
    asm("_ZNK16CPedIntelligence24GetMoveStateFromGoToTaskEv");
void* ExtGetAssociation(void* clump, uint32 animId)
    asm("_Z30RpAnimBlendClumpGetAssociationP7RpClumpj");
void* ExtFindActiveTaskByType(const void* taskManager, int32 type)
    asm("_ZNK12CTaskManager20FindActiveTaskByTypeEi");
void* ExtGetTaskSecondary(const void* taskManager, int32 slot)
    asm("_ZNK12CTaskManager16GetTaskSecondaryEi");
void ExtSetTaskSecondary(void* taskManager, void* task, int32 slot)
    asm("_ZN12CTaskManager16SetTaskSecondaryEP5CTaski");
void ExtSetTask(void* taskManager, void* task, int32 slot, bool flag)
    asm("_ZN12CTaskManager7SetTaskEP5CTaskib");
void ExtEventGroupAdd(void* eventGroup, void* event, bool flag)
    asm("_ZN11CEventGroup3AddER6CEventb");
void* ExtFindPlayerPed(int32 index) asm("_Z13FindPlayerPedi");
void ExtFromMultiply3X3(void* out, const void* matrix,
                        const CVector* vec)
    asm("_ZN7CVector15FromMultiply3X3ERK7CMatrixRKS_");

extern int32 timeInMilliseconds
    asm("_ZN6CTimer22m_snTimeInMillisecondsE");
extern char worldPlayers[] asm("_ZN6CWorld7PlayersE");
extern uint8 playerInFocus asm("_ZN6CWorld13PlayerInFocusE");
extern char animBlocks[] asm("_ZN12CAnimManager14ms_aAnimBlocksE");
extern uint16 miGangDrink asm("MI_GANG_DRINK");
extern uint16 miGangSmoke asm("MI_GANG_SMOKE");
extern char ikChainMan[] asm("g_ikChainMan");
extern char fxMan[] asm("g_fxMan");
extern float headingChangeRateFrac
    asm("_ZN25CTaskSimpleAchieveHeading25ms_fHeadingChangeRateFracE");
extern float headingTolerance
    asm("_ZN25CTaskSimpleAchieveHeading20ms_fHeadingToleranceE");
extern float wanderTargetRadius
    asm("_ZN18CTaskComplexWander16ms_fTargetRadiusE");
extern int32 staticCounterStuckCount
    asm("_ZN16CPedIntelligence27ms_iStaticCounterStuckCountE");
extern float goToTargetRadius
    asm("_ZN15CTaskSimpleGoTo16ms_fTargetRadiusE");
extern float formationOffsets[]
    asm("_ZN35CTaskComplexFollowLeaderInFormation10ms_offsetsE");
// Weak: resolved from the original binary at integration; host
// tests link with these null instead of stubbing vtables.
extern char vtSeekEntity[]
    asm("_ZTV22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorXYOffsetE")
    __attribute__((weak));
extern char vtXyOffsetCalculator[]
    asm("_ZTV32CEntitySeekPosCalculatorXYOffset")
    __attribute__((weak));
extern char vtSignalAtPed[] asm("_ZTV23CTaskComplexSignalAtPed")
    __attribute__((weak));
extern char vtPause[] asm("_ZTV16CTaskSimplePause")
    __attribute__((weak));
extern char vtPassObject[] asm("_ZTV22CTaskComplexPassObject")
    __attribute__((weak));
extern char vtEventPassObject[] asm("_ZTV16CEventPassObject")
    __attribute__((weak));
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

void* Membership(void* group) {
    return static_cast<uint8*>(group) + 0x10;
}
void* Intelligence(const void* ped) { return At<void*>(ped, 0x538); }
void* TaskManager(const void* ped) {
    return static_cast<uint8*>(Intelligence(ped)) + 0x8;
}
void* EventGroup(const void* ped) {
    return static_cast<uint8*>(Intelligence(ped)) + 0xC8;
}

CTask* MakeStandStill() {
    void* task = ExtTaskNew(0x28);
    ExtStandStillCtor(task, 500, false, false, 8.0f);
    return static_cast<CTask*>(task);
}

// Inline CTaskComplexSeekEntity<XYOffset> construction
// (size 0x70, TERAMATI field writes): ints 50000/1000 at
// +0x20, floats 0.5/5/0/2 at +0x28, calculator vtable at
// +0x50, offset vector at +0x58, move state ends at 7, flags
// byte +0x6C low nibble cleared then bit3 set (CreateFirst
// also sets bit1). Other bytes are left as allocated.
CTask* MakeSeekEntity(void* leader, const CVector& offset,
                      bool flagBit1) {
    void* task = ExtTaskNew(0x70);
    ExtTaskComplexCtor(task);
    At<void*>(task, 0) = vtSeekEntity + 0x10;
    At<void*>(task, 0x18) = leader;
    At<int32>(task, 0x20) = 50000;
    At<int32>(task, 0x24) = 1000;
    At<float>(task, 0x28) = 0.5f;
    At<float>(task, 0x2C) = 5.0f;
    At<float>(task, 0x30) = 0.0f;
    At<float>(task, 0x34) = 2.0f;
    At<uint64>(task, 0x38) = 0;
    At<uint16>(task, 0x40) = 0;
    At<uint64>(task, 0x44) = 0;
    At<uint16>(task, 0x4C) = 0;
    At<void*>(task, 0x50) = vtXyOffsetCalculator + 0x10;
    At<uint64>(task, 0x58) = 0;
    At<int32>(task, 0x60) = 0;
    At<int32>(task, 0x68) = 6;
    uint8 flags = At<uint8>(task, 0x6C) & 0xF0;
    if (flagBit1)
        flags |= 0x2;
    At<uint8>(task, 0x6C) = flags;
    if (leader)
        ExtRegisterReference(leader, &At<void*>(task, 0x18));
    At<CVector>(task, 0x58) = offset;
    At<uint8>(task, 0x6C) |= 0x8;
    At<int32>(task, 0x68) = 7;
    return static_cast<CTask*>(task);
}

// Inline CTaskComplexSignalAtPed (size 0x28, TERAMATI).
CTask* MakeSignalAtPed(void* leader) {
    void* task = ExtTaskNew(0x28);
    ExtTaskComplexCtor(task);
    At<void*>(task, 0) = vtSignalAtPed + 0x10;
    At<void*>(task, 0x18) = leader;
    At<int32>(task, 0x20) = 0;
    At<uint16>(task, 0x24) = 0;
    if (leader)
        ExtRegisterReference(leader, &At<void*>(task, 0x18));
    return static_cast<CTask*>(task);
}

// Inline CTaskSimplePause (size 0x20, TERAMATI): 50 at +0x1C.
CTask* MakePause() {
    void* task = ExtTaskNew(0x20);
    ExtTaskSimpleCtor(task);
    At<uint16>(task, 0x18) = 0;
    At<uint64>(task, 0x10) = 0;
    At<void*>(task, 0) = vtPause + 0x10;
    At<int32>(task, 0x1C) = 50;
    return static_cast<CTask*>(task);
}

// Player vehicle speed gate (inlined ShouldLoadGangAnims,
// TERAMATI; same as the gang leader).
bool ShouldLoadGangAnims() {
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

} // namespace

CTaskComplexGangFollower::CTaskComplexGangFollower(
    CPedGroup* pedGroup, CPed* leader,
    uint8 groupMembershipIndex, CVector offsetPos,
    float targetRadius)
    : m_pPedGroup(pedGroup), m_pLeader(leader),
      m_offsetPos(offsetPos), m_initialOffsetPos(offsetPos),
      m_targetRadius(targetRadius),
      m_groupMembershipIndex(groupMembershipIndex) {
    m_exhaleTimer.m_iStartTime = 0;
    m_exhaleTimer.m_iDuration = 0;
    m_exhaleTimer.m_bIsActive = 0;
    m_exhaleTimer.m_bIsStopped = 0;
    m_followLeader = 1;
    m_usingStandingStillOffsets = 1;
    if (m_pLeader) {
        ExtRegisterReference(m_pLeader,
                             reinterpret_cast<void**>(&m_pLeader));
        m_leaderInitialPos = EntityPos(m_pLeader);
    }
    m_animsReferenced = 0;
    m_leaveGroup = 0;
    m_inPlayersGroup =
        m_pLeader == static_cast<CPed*>(ExtFindPlayerPed(0)) ? 1 : 0;
}

CTaskComplexGangFollower::~CTaskComplexGangFollower() {
    if (m_pLeader)
        ExtCleanUpOldReference(
            m_pLeader, reinterpret_cast<void**>(&m_pLeader));
    if (m_animsReferenced) {
        ExtRemoveAnimBlockRef(ExtGetAnimBlockIndex("gangs"));
        m_animsReferenced = 0;
    }
}

CTask* CTaskComplexGangFollower::Clone() const {
    CTaskComplexGangFollower* clone = new CTaskComplexGangFollower(
        m_pPedGroup, m_pLeader, m_groupMembershipIndex, m_offsetPos,
        m_targetRadius);
    clone->m_followLeader = m_followLeader;
    return clone;
}

int32 CTaskComplexGangFollower::GetTaskType() const { return 1207; }

bool CTaskComplexGangFollower::MakeAbortable(CPed* ped,
                                             int32 priority,
                                             const CEvent* event) {
    if (m_pSubTask &&
        !m_pSubTask->MakeAbortable(ped, priority, event))
        return false;
    At<uint64>(ped, 0x58C) &= ~(uint64(0x400000) | (uint64(1) << 48));
    return true;
}

void CTaskComplexGangFollower::SetFollowLeader(uint8 followLeader) {
    m_followLeader = followLeader & 1;
}

CTask* CTaskComplexGangFollower::CreateNextSubTask(CPed* ped) {
    if (!m_pLeader) {
        At<uint64>(ped, 0x58C) &= ~(uint64(1) << 48);
        return nullptr;
    }
    int32 staticCounter = At<int32>(Intelligence(ped), 0x414);
    if (m_leaveGroup) {
        if (m_pSubTask->GetTaskType() == 1210) {
            ExtRemoveMember(Membership(m_pPedGroup), ped);
            void* task = ExtTaskNew(0x48);
            ExtWanderGangCtor(task, 4, static_cast<uint8>(RandDir()),
                              30000, true, wanderTargetRadius);
            ExtSetTask(TaskManager(ped), task, 4, false);
            At<uint64>(ped, 0x58C) &= ~(uint64(1) << 48);
            return nullptr;
        }
    } else if (staticCounter > staticCounterStuckCount ||
               (m_pSubTask->GetTaskType() == 907 &&
                At<int32>(m_pLeader, 0x550) < 4)) {
        if (ExtPedIsPlayer(m_pLeader))
            ExtPedSay(ped, 90, 0, 0.3f, 0, 0, 0);
        return MakeStandStill();
    }
    int32 subType = m_pSubTask->GetTaskType();
    if (subType == 203 || subType == 426) {
        if (m_leaveGroup)
            return MakeSignalAtPed(m_pLeader);
        if (static_cast<int32>(Rand01() * 30.0f) == 20) {
            int32 count = ExtCountMembers(Membership(m_pPedGroup));
            void* member = ExtGetMember(
                Membership(m_pPedGroup),
                static_cast<int32>(Rand01() *
                                   static_cast<float>(count)));
            if (member == ped)
                member = ExtGetLeader(Membership(m_pPedGroup));
            if (member) {
                void* task = ExtTaskNew(0x38);
                ExtTurnToFaceCtor(task, member, headingChangeRateFrac,
                                  headingTolerance);
                return static_cast<CTask*>(task);
            }
        }
        return MakePause();
    }
    if (subType == 709)
        return CreateFirstSubTask(ped); // virtual, slot 11
    if (m_followLeader)
        return MakeSeekEntity(m_pLeader, m_offsetPos, false);
    return MakeStandStill();
}

CTask* CTaskComplexGangFollower::CreateFirstSubTask(CPed* ped) {
    if (!m_pLeader) {
        At<uint64>(ped, 0x58C) &= ~(uint64(1) << 48);
        return nullptr;
    }
    if (At<uint64>(ped, 0x584) & 0x100) {
        void* vehicle = At<void*>(ped, 0x708);
        if (vehicle && At<void*>(m_pLeader, 0x708) == vehicle) {
            void* task = ExtTaskNew(0x78);
            ExtCarDriveCtor(task, vehicle, nullptr, false);
            return static_cast<CTask*>(task);
        }
        if (vehicle) {
            void* task = ExtTaskNew(0x50);
            ExtLeaveCarCtor(task, vehicle, 0, 0, true, false);
            return static_cast<CTask*>(task);
        }
    }
    if (m_followLeader &&
        At<int32>(Intelligence(ped), 0x414) <=
            staticCounterStuckCount)
        return MakeSeekEntity(m_pLeader, m_offsetPos, true);
    return MakeStandStill();
}

void CTaskComplexGangFollower::CalculateOffsetPosition(
    CVector& offsetPos) {
    const CVector& leaderPos = EntityPos(m_pLeader);
    int32 moveState = At<int32>(m_pLeader, 0x550);
    if (static_cast<uint32>(moveState - 4) <= 3 &&
        ((0xD >> (moveState - 4)) & 1)) {
        CVector temp;
        temp.x = formationOffsets[m_groupMembershipIndex * 2 + 16];
        temp.y = formationOffsets[m_groupMembershipIndex * 2 + 17];
        temp.z = 0.0f;
        ExtFromMultiply3X3(&m_offsetPos, At<void*>(m_pLeader, 0x18),
                           &temp);
        m_usingStandingStillOffsets = 0;
    } else {
        float dx = leaderPos.x - m_leaderInitialPos.x;
        float dy = leaderPos.y - m_leaderInitialPos.y;
        float dz = leaderPos.z - m_leaderInitialPos.z;
        float distSq = dx * dx + dy * dy + dz * dz;
        if (distSq > 9.0f || !m_usingStandingStillOffsets) {
            m_leaderInitialPos = leaderPos;
            m_usingStandingStillOffsets = 1;
            m_offsetPos.x =
                formationOffsets[m_groupMembershipIndex * 2];
            m_offsetPos.y =
                formationOffsets[m_groupMembershipIndex * 2 + 1];
            m_offsetPos.z = 0.0f;
        }
    }
    offsetPos = m_offsetPos;
}

CTask* CTaskComplexGangFollower::ControlSubTask(CPed* ped) {
    At<uint64>(ped, 0x58C) &= ~uint64(0x400000);
    bool seekSpeedChanged = false;
    if (m_pLeader) {
        if (m_pSubTask->GetTaskType() == 709)
            return m_pSubTask;
        void* assoc0 =
            ExtGetAssociation(At<void*>(ped, 0x20), 0);
        int32 leaderMoveState =
            ExtGetMoveStateFromGoToTask(Intelligence(m_pLeader));
        CalculateOffsetPosition(m_offsetPos);
        const CVector& leaderPos = EntityPos(m_pLeader);
        const CVector& pedPos = EntityPos(ped);
        float leaderX = leaderPos.x, leaderY = leaderPos.y;
        float pedX = pedPos.x, pedY = pedPos.y;
        if (m_pSubTask->GetTaskType() == 907) {
            int32 staticCounter =
                At<int32>(Intelligence(ped), 0x414);
            if (m_followLeader) {
                At<float>(m_pSubTask, 0x30) = 2.0f;
                At<CVector>(m_pSubTask, 0x58) = m_offsetPos;
                float dx = leaderX - pedX;
                float dy = leaderY - pedY;
                float distSqXY = dx * dx + dy * dy;
                void* goTo = ExtFindActiveTaskByType(
                    TaskManager(ped), 900);
                void* nodeRoute = ExtFindActiveTaskByType(
                    TaskManager(ped), 906);
                if (goTo && !nodeRoute) {
                    CVector target{leaderX + m_offsetPos.x,
                                   leaderY + m_offsetPos.y,
                                   leaderPos.z + m_offsetPos.z};
                    if (static_cast<uint32>(leaderMoveState) <= 7 &&
                        ((0xD0 >> leaderMoveState) & 1)) {
                        const float* row =
                            reinterpret_cast<const float*>(
                                static_cast<const uint8*>(
                                    At<void*>(m_pLeader, 0x18)) +
                                0x10);
                        float dotTarget = target.x * row[0] +
                                          target.y * row[1] +
                                          target.z * row[2];
                        float dotPed = pedX * row[0] +
                                       pedY * row[1] +
                                       pedPos.z * row[2];
                        if (dotTarget - dotPed < 0.0f) {
                            float tx = target.x - pedX;
                            float ty = target.y - pedY;
                            float targetDistSq = tx * tx + ty * ty;
                            float radius =
                                At<float>(goTo, 0x20) + 1.0f;
                            if (targetDistSq > radius * radius) {
                                if (assoc0) {
                                    float oldSpeed =
                                        At<float>(assoc0, 0x3C);
                                    ExtSetMoveAnimSpeed(ped, assoc0);
                                    float newSpeed =
                                        At<float>(assoc0, 0x3C);
                                    if (std::fabs(oldSpeed -
                                                  newSpeed) >=
                                        0.013f)
                                        At<float>(assoc0, 0x3C) =
                                            oldSpeed +
                                            (oldSpeed > newSpeed
                                                 ? -0.0125f
                                                 : 0.0125f);
                                    seekSpeedChanged = true;
                                }
                            } else {
                                target.x += row[0] * 2.0f;
                                target.y += row[1] * 2.0f;
                                target.z += row[2] * 2.0f;
                                if (assoc0) {
                                    float speed =
                                        At<float>(assoc0, 0x3C) -
                                        0.0125f;
                                    At<float>(assoc0, 0x3C) =
                                        speed > 0.85f ? speed
                                                      : 0.85f;
                                    seekSpeedChanged = true;
                                }
                            }
                        }
                    }
                    if (At<float>(goTo, 0x14) != target.x ||
                        At<float>(goTo, 0x18) != target.y ||
                        At<float>(goTo, 0x1C) != target.z ||
                        At<float>(goTo, 0x20) != goToTargetRadius) {
                        At<CVector>(goTo, 0x14) = target;
                        At<float>(goTo, 0x20) = goToTargetRadius;
                        At<uint8>(goTo, 0x24) =
                            (At<uint8>(goTo, 0x24) & 0xD0) | 0x20;
                    }
                }
                if (distSqXY < 64.0f && staticCounter >= 9 &&
                    m_pSubTask->MakeAbortable(ped, 1, nullptr)) {
                    m_offsetPos = CVector{leaderX, leaderY, 0.0f};
                    return MakeStandStill();
                }
            }
        }
    } else {
        if (!m_pSubTask->MakeAbortable(ped, 1, nullptr))
            return m_pSubTask;
        At<uint64>(ped, 0x58C) &= ~(uint64(1) << 48);
        return nullptr;
    }

    // Ped flag bit48 mirrors the seek speed adjustment
    // (TERAMATI; cleared on every non-seek path).
    uint64 flags = At<uint64>(ped, 0x58C);
    flags = (flags & ~(uint64(1) << 48)) |
            (seekSpeedChanged ? (uint64(1) << 48) : 0);
    At<uint64>(ped, 0x58C) = flags;

    bool shouldLoad = ShouldLoadGangAnims();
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

    if (!At<uint8>(m_pPedGroup, 0x498) && !m_inPlayersGroup &&
        ExtCountMembers(Membership(m_pPedGroup)) >= 4 &&
        static_cast<int32>(Rand01() * 2000.0f) == 500)
        m_leaveGroup = 1;

    if (m_exhaleTimer.m_bIsActive) {
        int32 start = m_exhaleTimer.m_iStartTime;
        if (m_exhaleTimer.m_bIsStopped) {
            m_exhaleTimer.m_bIsStopped = 0;
            start = timeInMilliseconds;
            m_exhaleTimer.m_iStartTime = start;
        }
        if (static_cast<uint32>(m_exhaleTimer.m_iDuration + start) <=
            static_cast<uint32>(timeInMilliseconds)) {
            void* clump = At<void*>(ped, 0x20);
            if (clump) {
                float offset[3] = {0.0f, 0.1f, 0.0f};
                void* matrix =
                    static_cast<uint8*>(At<void*>(clump, 0x8)) +
                    0x20;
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
    }

    if (!ExtIsVisible(ped))
        return m_pSubTask;

    if (!ExtIkIsLooking(ikChainMan, ped) &&
        static_cast<int32>(Rand01() * 100.0f) >= 96) {
        int32 durationRand = std::rand();
        void* member =
            ExtGetMember(Membership(m_pPedGroup), RandDir());
        if (member == ped)
            member = m_pLeader;
        if (member) {
            int32 duration =
                3000 + static_cast<int32>(
                           static_cast<float>(durationRand & 0xFFFF) *
                           (1.0f / 65536.0f) * 2000.0f);
            ExtIkLookAt(ikChainMan, "TaskGangFollower", ped, member,
                        duration, 5, nullptr, 1, 0.15f, 500, 3, 0);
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
        } else {
            return m_pSubTask;
        }
        if (At<int32>(ped, 0x550) == 1) {
            int32 speechRoll = static_cast<int32>(Rand01() * 10.0f);
            if (speechRoll <= 9) {
                static const uint16 phrases[10] = {
                    45, 45, 45, 166, 166, 166, 166, 166, 24, 201};
                ExtPedSay(ped, phrases[speechRoll], 0, 1.0f, 0, 0,
                          0);
            }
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
        !m_exhaleTimer.m_bIsActive) {
        m_exhaleTimer.m_iStartTime = timeInMilliseconds;
        m_exhaleTimer.m_iDuration = 2700;
        m_exhaleTimer.m_bIsActive = 1;
    }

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
        int16 heldModel = At<int16>(held, 0x32);
        bool drink = heldModel == static_cast<int16>(miGangDrink);
        bool smoke = heldModel == static_cast<int16>(miGangSmoke);
        if (drink || smoke) {
            // Roll > 249: this ped speaks after a 1500 delay;
            // otherwise the closest ped answers (TERAMATI).
            if (static_cast<int32>(Rand01() * 500.0f) > 249)
                ExtPedSay(ped, drink ? 23 : 200, 1500, 1.0f, 0, 0, 0);
            else
                ExtPedSay(closest, drink ? 24 : 201, 0, 1.0f, 0, 0,
                          0);
        }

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
                holdTask, ExtGetRandomGangAmbientAnim(ped, held), 52);
    }
    return m_pSubTask;
}
