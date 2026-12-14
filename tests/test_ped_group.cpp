// Host tests for CPedGroup (reversed, NOT verified on
// device). Already-reversed externals are stubbed weak
// (attribute in front of the out-of-line definition);
// not-yet-reversed externals (CFormation::*, CPedList::*,
// CEventPlayerCommandToGroup/CEventGroupEvent/
// CTaskSimpleGoToPoint/CTaskSimpleCarSetPedOut/CTaskSimple
// ctor-dtor-ProcessPed, the Attack/None vtables and
// ms_offsets) are stubbed strong, only in this test. No
// libc/std::/global new/delete/vtable/typeinfo stubs;
// fake peds/tasks/events carry hand-built vtables.
#include "../source/game/Peds/PedGroup.h"
#include "../source/game/Core/Vector.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

static int failures = 0;
#define CHECK(cond) do { if (!(cond)) { \
    std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); \
    failures++; } } while (0)

template <typename T>
static T& at(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}

// ---- counters / fixture state ----
static int cntMembershipCtor = 0, cntMembershipFlush = 0;
static int cntMembershipProcess = 0, cntRemoveAll = 0;
static int lastRemoveAllArg = -1;
static int cntIntelligenceCtor = 0, cntIntelligenceFlush = 0;
static int cntIntelligenceProcess = 0, cntAddEvent = 0;
static bool g_addEventResult = true;
static int cntSetTask = 0, lastSetTaskSlot = 99;
static bool lastSetTaskFlag = true;
static void* lastSetTaskPed = nullptr;
static void* lastSetTaskPairs = nullptr;
static int cntIsAlive = 0, cntSay = 0, lastSayId = -1;
static int cntPositionOut = 0, cntFindTask = 0;
static int findTaskTypes[16];
static void* g_findTaskResult = nullptr;
static bool g_inCar = false;
static int cntDoor = 0, lastDoor = 0;
static int cntEventNew = 0;
static std::size_t lastEventNewSize = 0;
static int cntReturnDest = 0;
static bool g_returnDest = true;
static int cntGatherCar = 0, cntGather = 0, cntDistribute = 0;
static int cntListEmpty = 0, cntBuildList = 0;
static CPed* g_listPeds[8];
static int g_listCount = 0;
static int cntAttackCtor = 0, lastAttackArg = -1;
static void* lastAttackTarget = nullptr;
static int cntGroupEventCtor = 0, cntGroupEventDtor = 0;
static int cntGoToCtor = 0, cntGoToDtor = 0, lastGoToArg = -1;
static float lastGoToSpeed = 0;
static bool lastGoToFlag1 = false, lastGoToFlag2 = true;
static int cntCarOutCtor = 0, cntCarOutProcess = 0;
static int cntCarOutDtor = 0, lastCarOutDoor = -1;
static uint8 lastCarOutByte = 0;
static int cntTaskSimpleCtor = 0, cntTaskSimpleDtor = 0;
static int cntTeleportVcall = 0;
static float lastTeleportPos[3];
static void* lastTeleportPed = nullptr;
static int cntAbortable = 0;
static int g_eventType = 0;

// ---- weak stubs: already-reversed externals ----
__attribute__((weak)) CPedGroupMembership::CPedGroupMembership() {
    cntMembershipCtor++;
    for (auto& m : m_pMembers) m = nullptr;
    m_fMaxSeparation = 60.0f;
}
__attribute__((weak)) CPedGroupMembership::~CPedGroupMembership() {}
__attribute__((weak)) void CPedGroupMembership::Flush() {
    cntMembershipFlush++;
    for (auto& m : m_pMembers) m = nullptr;
}
__attribute__((weak)) void CPedGroupMembership::Process() {
    cntMembershipProcess++;
}
__attribute__((weak)) void
CPedGroupMembership::RemoveAllFollowers(bool keepLeader) {
    cntRemoveAll++;
    lastRemoveAllArg = keepLeader ? 1 : 0;
}
__attribute__((weak)) CPedGroupIntelligence::CPedGroupIntelligence()
    : m_pPedGroup(nullptr), m_pCurrentEvent(nullptr),
      m_pHighestPriorityEvent(nullptr),
      m_pDefaultTaskAllocator(nullptr),
      m_pPrimaryTaskAllocator(nullptr),
      m_pEventResponseTaskAllocator(nullptr),
      m_iDecisionMaker(0), m_iSequenceTaskID(0) {
    cntIntelligenceCtor++;
}
__attribute__((weak))
CPedGroupIntelligence::~CPedGroupIntelligence() {}
__attribute__((weak)) void CPedGroupIntelligence::Flush() {
    cntIntelligenceFlush++;
}
__attribute__((weak)) void CPedGroupIntelligence::Process() {
    cntIntelligenceProcess++;
}
__attribute__((weak)) bool
CPedGroupIntelligence::AddEvent(CEvent&) {
    cntAddEvent++;
    return g_addEventResult;
}
__attribute__((weak)) void CPedGroupIntelligence::SetTask(
    CPed* ped, const CTask&, CPedTaskPair* pairs, int32 slot,
    bool flag) {
    cntSetTask++;
    lastSetTaskPed = ped;
    lastSetTaskPairs = pairs;
    lastSetTaskSlot = slot;
    lastSetTaskFlag = flag;
}
__attribute__((weak)) bool stubIsAlive(const void* ped)
    asm("_ZNK4CPed7IsAliveEv");
__attribute__((weak)) bool stubIsAlive(const void* ped) {
    cntIsAlive++;
    return at<const uint8>(const_cast<void*>(ped), 0x600) != 0;
}
__attribute__((weak)) void stubSay(void*, uint16 id, uint32, float,
                                   uint8, uint8, uint8)
    asm("_ZN4CPed3SayEtjfhhh");
__attribute__((weak)) void stubSay(void*, uint16 id, uint32, float,
                                   uint8, uint8, uint8) {
    cntSay++;
    lastSayId = id;
}
__attribute__((weak)) void stubPositionOut(void*)
    asm("_ZN4CPed28PositionAnyPedOutOfCollisionEv");
__attribute__((weak)) void stubPositionOut(void*) {
    cntPositionOut++;
}
__attribute__((weak)) void* stubFindTask(const void*, int32 type)
    asm("_ZNK16CPedIntelligence14FindTaskByTypeEi");
__attribute__((weak)) void* stubFindTask(const void*, int32 type) {
    if (cntFindTask < 16) findTaskTypes[cntFindTask] = type;
    cntFindTask++;
    return g_findTaskResult;
}
__attribute__((weak)) bool stubInCar(void*)
    asm("_ZN16CPedIntelligence21IsInACarOrEnteringOneEv");
__attribute__((weak)) bool stubInCar(void*) { return g_inCar; }
__attribute__((weak)) int32 stubDoor(const void*, const void*)
    asm("_ZN13CCarEnterExit23ComputeTargetDoorToExitERK8CVehicleRK4CPed");
__attribute__((weak)) int32 stubDoor(const void*, const void*) {
    cntDoor++;
    return lastDoor;
}
__attribute__((weak)) void* stubEventNew(std::size_t size)
    asm("_ZN6CEventnwEm");
__attribute__((weak)) void* stubEventNew(std::size_t size) {
    cntEventNew++;
    lastEventNewSize = size;
    return std::malloc(size);
}

// ---- strong stubs: not yet reversed ----
bool stubReturnDest(void*, CVector& dest)
    asm("_ZN10CFormation23ReturnDestinationForPedEP4CPedR7CVector");
bool stubReturnDest(void*, CVector& dest) {
    cntReturnDest++;
    dest = CVector(1.0f, 2.0f, 3.0f);
    return g_returnDest;
}
void stubGatherCar(void*, void*)
    asm("_ZN10CFormation36GenerateGatherDestinations_AroundCarEP8CPedListP8CVehicle");
void stubGatherCar(void*, void*) { cntGatherCar++; }
void stubGather(void*, void*)
    asm("_ZN10CFormation26GenerateGatherDestinationsEP8CPedListP4CPed");
void stubGather(void*, void*) { cntGather++; }
void stubDistribute(void*)
    asm("_ZN10CFormation22DistributeDestinationsEP8CPedList");
void stubDistribute(void*) { cntDistribute++; }
void stubListEmpty(void*) asm("_ZN8CPedList5EmptyEv");
void stubListEmpty(void*) { cntListEmpty++; }
void stubBuildList(void* list, void*)
    asm("_ZN8CPedList36BuildListFromGroup_NotInCar_NoLeaderEP19CPedGroupMembership");
void stubBuildList(void* list, void*) {
    cntBuildList++;
    at<int32>(list, 0) = g_listCount;
    for (int i = 0; i < g_listCount; i++)
        at<CPed*>(list, 0x8 + i * sizeof(void*)) = g_listPeds[i];
}
void stubAttackCtor(void*, int32 arg, void* target)
    asm("_ZN26CEventPlayerCommandToGroupC2EiP4CPed");
void stubAttackCtor(void*, int32 arg, void* target) {
    cntAttackCtor++;
    lastAttackArg = arg;
    lastAttackTarget = target;
}
void stubGroupEventCtor(void*, void*, void*)
    asm("_ZN16CEventGroupEventC1EP4CPedP6CEvent");
void stubGroupEventCtor(void*, void*, void*) {
    cntGroupEventCtor++;
}
void stubGroupEventDtor(void*) asm("_ZN16CEventGroupEventD1Ev");
void stubGroupEventDtor(void*) { cntGroupEventDtor++; }
void stubGoToCtor(void*, int32 arg, const CVector&, float speed,
                  bool f1, bool f2)
    asm("_ZN20CTaskSimpleGoToPointC1EiRK7CVectorfbb");
void stubGoToCtor(void*, int32 arg, const CVector&, float speed,
                  bool f1, bool f2) {
    cntGoToCtor++;
    lastGoToArg = arg;
    lastGoToSpeed = speed;
    lastGoToFlag1 = f1;
    lastGoToFlag2 = f2;
}
void stubGoToDtor(void*) asm("_ZN20CTaskSimpleGoToPointD1Ev");
void stubGoToDtor(void*) { cntGoToDtor++; }
void stubCarOutCtor(void*, void*, int32 door, bool)
    asm("_ZN23CTaskSimpleCarSetPedOutC1EP8CVehicleib");
void stubCarOutCtor(void*, void*, int32 door, bool) {
    cntCarOutCtor++;
    lastCarOutDoor = door;
}
void stubCarOutProcess(void* task, void*)
    asm("_ZN23CTaskSimpleCarSetPedOut10ProcessPedEP4CPed");
void stubCarOutProcess(void* task, void*) {
    cntCarOutProcess++;
    lastCarOutByte = at<uint8>(task, 0x1D);
}
void stubCarOutDtor(void*) asm("_ZN23CTaskSimpleCarSetPedOutD1Ev");
void stubCarOutDtor(void*) { cntCarOutDtor++; }
void stubTaskSimpleCtor(void*) asm("_ZN11CTaskSimpleC2Ev");
void stubTaskSimpleCtor(void*) { cntTaskSimpleCtor++; }
void stubTaskSimpleDtor(void*) asm("_ZN11CTaskSimpleD2Ev");
void stubTaskSimpleDtor(void*) { cntTaskSimpleDtor++; }

alignas(16) char g_attackVtable[0x100]
    asm("_ZTV32CEventPlayerCommandToGroupAttack");
alignas(16) char g_noneVtable[0x100] asm("_ZTV15CTaskSimpleNone");
float g_msOffsets[14]
    asm("_ZN35CTaskComplexFollowLeaderInFormation10ms_offsetsE");

// ---- fake ped ----
static void fakeTeleport(void* ped, float x, float y, float z,
                         int32) {
    cntTeleportVcall++;
    lastTeleportPed = ped;
    lastTeleportPos[0] = x;
    lastTeleportPos[1] = y;
    lastTeleportPos[2] = z;
}
static void* pedSlots[16] = {};
struct FakePed {
    alignas(16) uint8 buf[0x800];
    alignas(16) uint8 intel[0x40];
    FakePed(float x, float y, float z, bool alive = true) {
        std::memset(buf, 0, sizeof(buf));
        std::memset(intel, 0, sizeof(intel));
        pedSlots[0x78 / sizeof(void*)] = (void*)&fakeTeleport;
        at<void**>(buf, 0) = pedSlots;
        at<float>(buf, 0x8) = x;   // inline pos (no matrix)
        at<float>(buf, 0xC) = y;
        at<float>(buf, 0x10) = z;
        at<void*>(buf, 0x538) = intel;
        at<uint8>(buf, 0x600) = alive ? 1 : 0;
    }
    CPed* ped() { return reinterpret_cast<CPed*>(buf); }
};

static void fakeAbortable(void*, void*, int32, void*) {
    cntAbortable++;
}
static int32 fakeEventType(void*) { return g_eventType; }

int main() {
    for (int i = 0; i < 14; i++) g_msOffsets[i] = 100.0f + i;

    // ctor / Flush / Process / RemoveAllFollowers / dtor
    {
        CPedGroup group;
        CHECK(cntMembershipCtor == 1 && cntIntelligenceCtor == 1);
        CHECK(group.m_lastPedRespondedTo == nullptr);
        CHECK(group.m_followLeader == true);
        CHECK(group.m_iGroupCreatedBy == 0);
        CHECK(group.m_membership.m_pPedGroup == &group);
        CHECK(group.m_intelligence.m_pPedGroup == &group);
        CHECK(group.m_membership.m_fMaxSeparation == 60.0f);
        group.m_iGroupCreatedBy = 5;
        group.Flush();
        CHECK(cntMembershipFlush == 1 && cntIntelligenceFlush == 1);
        CHECK(group.m_iGroupCreatedBy == 0);
        group.Process();
        CHECK(cntMembershipProcess == 1);
        CHECK(cntIntelligenceProcess == 1);
        group.RemoveAllFollowers();
        CHECK(cntRemoveAll == 1 && lastRemoveAllArg == 0);
    }
    CHECK(cntMembershipFlush == 2 && cntIntelligenceFlush == 2);

    // distances / closest
    {
        CPedGroup group;
        FakePed leader(0, 0, 0), near(3, 4, 0), far(0, 0, 12);
        CPed* out = nullptr;
        CHECK(group.FindDistanceToFurthestMember() == 0.0f);
        CHECK(group.FindDistanceToNearestMember(&out) == 1e10f);
        CHECK(out == nullptr);
        group.m_membership.m_pMembers[7] = leader.ped();
        group.m_membership.m_pMembers[0] = near.ped();
        group.m_membership.m_pMembers[2] = far.ped();
        CHECK(group.FindDistanceToFurthestMember() == 12.0f);
        CHECK(group.FindDistanceToNearestMember(&out) == 5.0f);
        CHECK(out == far.ped()); // quirk: last follower wins
        float distSq = -1;
        CHECK(group.GetClosestGroupPed(leader.ped(), &distSq) ==
              near.ped());
        CHECK(distSq == 25.0f); // squared
        CHECK(group.GetClosestGroupPed(near.ped(), nullptr) ==
              leader.ped());
    }

    // IsAnyoneUsingCar
    {
        CPedGroup group;
        FakePed ped(0, 0, 0);
        alignas(16) uint8 vehicle[0x10] = {};
        group.m_membership.m_pMembers[0] = ped.ped();
        g_findTaskResult = nullptr;
        CHECK(!group.IsAnyoneUsingCar(
            *reinterpret_cast<CVehicle*>(vehicle)));
        CHECK(cntFindTask == 2);
        CHECK(findTaskTypes[0] == 0x2BD &&
              findTaskTypes[1] == 0x2BC);
        at<void*>(ped.buf, 0x708) = vehicle;
        CHECK(!group.IsAnyoneUsingCar(
            *reinterpret_cast<CVehicle*>(vehicle)));
        at<uint8>(ped.buf, 0x585) = 1;
        CHECK(group.IsAnyoneUsingCar(
            *reinterpret_cast<CVehicle*>(vehicle)));
        at<uint8>(ped.buf, 0x585) = 0;
        at<void*>(ped.buf, 0x708) = nullptr;
        alignas(16) uint8 task[0x20] = {};
        at<void*>(task, 0x18) = vehicle;
        g_findTaskResult = task;
        CHECK(group.IsAnyoneUsingCar(
            *reinterpret_cast<CVehicle*>(vehicle)));
        g_findTaskResult = nullptr;
    }

    // Teleport: leader + followers, formation offsets
    {
        CPedGroup group;
        FakePed leader(0, 0, 0), follower(0, 0, 0);
        group.m_membership.m_pMembers[7] = leader.ped();
        group.m_membership.m_pMembers[1] = follower.ped();
        alignas(16) uint8 task[0x40] = {};
        void* taskSlots[16] = {};
        taskSlots[0x38 / sizeof(void*)] = (void*)&fakeAbortable;
        at<void**>(task, 0) = taskSlots;
        at<void*>(follower.intel, 0x10) = task;
        cntTeleportVcall = 0;
        group.Teleport(CVector(10, 20, 30));
        CHECK(cntTeleportVcall == 2);
        CHECK(lastTeleportPed == follower.ped());
        CHECK(lastTeleportPos[0] == 102.0f + 10.0f);
        CHECK(lastTeleportPos[1] == 103.0f + 20.0f);
        CHECK(lastTeleportPos[2] == 30.0f);
        CHECK(cntPositionOut == 1 && cntAbortable == 1);
        CHECK(cntCarOutCtor == 0);
    }

    // Teleport: current event type 0x4D aborts follower pass
    {
        CPedGroup group;
        FakePed leader(0, 0, 0), follower(0, 0, 0);
        group.m_membership.m_pMembers[7] = leader.ped();
        group.m_membership.m_pMembers[0] = follower.ped();
        alignas(16) uint8 groupEvent[0x20] = {};
        alignas(16) uint8 event[0x20] = {};
        void* eventSlots[4] = {};
        eventSlots[0x10 / sizeof(void*)] = (void*)&fakeEventType;
        at<void**>(event, 0) = eventSlots;
        at<void*>(groupEvent, 0x18) = event;
        group.m_intelligence.m_pCurrentEvent =
            reinterpret_cast<CEventGroupEvent*>(groupEvent);
        g_eventType = 0x4D;
        cntTeleportVcall = 0;
        group.Teleport(CVector(1, 2, 3));
        CHECK(cntTeleportVcall == 1); // leader only
        g_eventType = 0;
    }

    // Teleport: eject follower from car (leader on foot)
    {
        CPedGroup group;
        FakePed leader(0, 0, 0), follower(0, 0, 0);
        group.m_membership.m_pMembers[7] = leader.ped();
        group.m_membership.m_pMembers[0] = follower.ped();
        at<uint8>(follower.buf, 0x585) = 1;
        alignas(16) uint8 vehicle[0x10] = {};
        at<void*>(follower.buf, 0x708) = vehicle;
        lastDoor = 3;
        group.Teleport(CVector(0, 0, 0));
        CHECK(cntDoor == 1 && cntCarOutCtor == 1);
        CHECK(lastCarOutDoor == 3 && lastCarOutByte == 1);
        CHECK(cntCarOutProcess == 1 && cntCarOutDtor == 1);
    }

    // PlayerGaveCommand_Attack
    {
        CPedGroup group;
        FakePed player(0, 0, 0), target(0, 0, 0);
        at<int32>(target.buf, 0x720) = 22;
        group.PlayerGaveCommand_Attack(player.ped(), target.ped());
        CHECK(cntEventNew == 1 && lastEventNewSize == 0x20);
        CHECK(cntAttackCtor == 1 && lastAttackArg == 0);
        CHECK(lastAttackTarget == target.ped());
        CHECK(cntAddEvent == 1 && cntGroupEventCtor == 1);
        CHECK(cntGroupEventDtor == 1);
        CHECK(cntSay == 1 && lastSayId == 0x94);
        at<int32>(target.buf, 0x720) = 8;
        group.PlayerGaveCommand_Attack(player.ped(), target.ped());
        CHECK(cntSay == 1); // weapon 8: no say
        at<int32>(target.buf, 0x720) = 7;
        group.PlayerGaveCommand_Attack(player.ped(), target.ped());
        CHECK(cntSay == 2 && lastSayId == 0x93);
        g_addEventResult = false;
        group.PlayerGaveCommand_Attack(player.ped(), target.ped());
        CHECK(cntSay == 2); // AddEvent failed: no say
        g_addEventResult = true;
        group.PlayerGaveCommand_Attack(player.ped(), nullptr);
        CHECK(cntSay == 2);
    }

    // PlayerGaveCommand_Gather
    {
        CPedGroup group;
        FakePed player(0, 0, 0), member(0, 0, 0);
        g_listPeds[0] = member.ped();
        g_listCount = 1;
        group.PlayerGaveCommand_Gather(player.ped());
        CHECK(cntListEmpty == 1 && cntBuildList == 1);
        CHECK(cntGather == 1 && cntGatherCar == 0);
        CHECK(cntDistribute == 1 && cntReturnDest == 1);
        CHECK(cntGoToCtor == 1 && lastGoToArg == 7);
        CHECK(lastGoToSpeed == 2.0f && lastGoToFlag1 &&
              !lastGoToFlag2);
        CHECK(cntSetTask == 1 && lastSetTaskPed == member.ped());
        CHECK(lastSetTaskPairs ==
              group.m_intelligence.m_pedTaskPairs);
        CHECK(lastSetTaskSlot == -1 && !lastSetTaskFlag);
        CHECK(cntTaskSimpleCtor == 1 && cntTaskSimpleDtor == 1);
        CHECK(cntGoToDtor == 1);
        // in car + vehicle -> AroundCar; no destination -> skip
        g_inCar = true;
        alignas(16) uint8 vehicle[0x10] = {};
        at<void*>(player.buf, 0x708) = vehicle;
        g_returnDest = false;
        group.PlayerGaveCommand_Gather(player.ped());
        CHECK(cntGatherCar == 1 && cntSetTask == 1);
        g_inCar = false;
        g_returnDest = true;
        g_listCount = 0;
    }

    if (failures == 0)
        std::printf("test_ped_group: all checks passed\n");
    return failures ? 1 : 0;
}
