// Host tests for CGroupEventHandler (reversed, NOT verified
// on device). Externals not yet reversed are stubbed here
// (strong only in this test); CPedGroupIntelligence::SetTask
// is already reversed, so its stub is weak. No libc/std::
// new/delete/vtable/typeinfo stubs: fake objects carry
// hand-built vtables, external data symbols are .bss blobs.
#include "../source/game/Peds/GroupEventHandler.h"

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
struct Blob {
    alignas(16) uint8 b[0x1000];
    Blob() { std::memset(b, 0, sizeof(b)); }
    void* p() { return b; }
    template <typename T> T* as() { return reinterpret_cast<T*>(b); }
};

// ---- recording stubs ----
static int cnt[128] = {};
static void* lastThis[128] = {};
static long lastArg[128][4] = {};
enum {
    S_SET_TASK, S_FIND_PLAYER, S_IS_PLAYER, S_IS_ALIVE, S_FIND_TASK,
    S_FRIENDLY, S_RESPECTS, S_FIND_ACTIVE, S_MELEE, S_FX, S_SPARE,
    S_REG_REF, S_CLEAN_REF, S_EVENT_ADD, S_RESP_TYPE, S_EVENT_TASK,
    S_LOOK_AT, S_TASK_NEW, S_ALLOC_NEW, S_SEQ_ADD,
    S_SIMPLE_C, S_SIMPLE_D, S_COMPLEX_C, S_COMPLEX_D, S_SEQ_C, S_SEQ_D,
    S_ENTER_WAIT_C, S_ENTER_WAIT_D, S_LEAVE_WAIT_C, S_LEAVE_WAIT_D,
    S_LEAVE_CAR_C, S_LEAVE_CAR_D, S_CAR_DRIVE_C, S_USE_SEQ_C,
    S_LEAN_C, S_LEAN_D, S_GANG_JOIN_C, S_GOTO_C, S_FLEE_C, S_FLEE_D,
    S_STARE_C, S_STARE_D, S_HASSLE_PED_C, S_HASSLE_PED_D,
    S_HASSLE_VEH_C, S_HASSLE_VEH_D, S_SIGNAL_C, S_SIGNAL_D,
    S_KILL_C, S_KILL_D, S_DEAL_C, S_DEAL_D, S_GREET_C, S_GREET_D,
    S_WALK_C, S_WALK_D, S_WAIT_AREA_C, S_WAIT_AREA_D, S_WAIT_PROC,
    S_EVENT_C, S_EVENT_D, S_KILL_ALLOC_C1, S_KILL_ALLOC_C2,
    S_DRIVEBY_C, S_CMD_ATTACK_C
};
static void rec(int id, void* self, long a = 0, long b = 0, long c = 0,
                long d = 0) {
    cnt[id]++;
    lastThis[id] = self;
    lastArg[id][0] = a; lastArg[id][1] = b;
    lastArg[id][2] = c; lastArg[id][3] = d;
}
static void resetCounts() { std::memset(cnt, 0, sizeof(cnt)); }

// SetTask: already reversed -> weak stub, attribute in front
static void* setTaskPed[32];
static uint8 setTaskBytes[32][0x70];
static void* setTaskPairs[32];
__attribute__((weak)) void stubSetTask(void*, void* ped, const void* task,
                                       void* pairs, int32, bool)
    __asm__("_ZN22CPedGroupIntelligence7SetTaskEP4CPedRK5CTaskP12CPedTaskPairib");
__attribute__((weak)) void stubSetTask(void*, void* ped, const void* task,
                                       void* pairs, int32, bool) {
    int i = cnt[S_SET_TASK] < 32 ? cnt[S_SET_TASK] : 31;
    setTaskPed[i] = ped;
    setTaskPairs[i] = pairs;
    std::memcpy(setTaskBytes[i], task, 0x70);
    rec(S_SET_TASK, const_cast<void*>(task));
}

#define STUB(ret, name, mangled, sig, body) \
    ret name sig __asm__(mangled); \
    ret name sig body
static void* playerPed = nullptr;
static bool isPlayerResult = false, isAliveResult = true;
static bool friendlyResult = false, respectsResult = false;
static void* findTaskResult = nullptr;
static void* findActiveResult = nullptr;
static int fxResult = 0, spareResult = 0;
static bool waitProcResult = false;
static void* eventTaskResult = nullptr;

STUB(void*, stubFindPlayer, "_Z13FindPlayerPedi", (int32 id),
     { rec(S_FIND_PLAYER, nullptr, id); return playerPed; })
STUB(bool, stubIsPlayer, "_ZNK4CPed8IsPlayerEv", (const void* s),
     { rec(S_IS_PLAYER, const_cast<void*>(s)); return isPlayerResult; })
STUB(bool, stubIsAlive, "_ZNK4CPed7IsAliveEv", (const void* s),
     { rec(S_IS_ALIVE, const_cast<void*>(s)); return isAliveResult; })
STUB(void*, stubFindTask, "_ZNK16CPedIntelligence14FindTaskByTypeEi",
     (const void* s, int32 t),
     { rec(S_FIND_TASK, const_cast<void*>(s), t); return findTaskResult; })
STUB(bool, stubFriendly, "_ZNK16CPedIntelligence14IsFriendlyWithERK4CPed",
     (const void* s, const void* o),
     { rec(S_FRIENDLY, const_cast<void*>(s), (long)o); return friendlyResult; })
STUB(bool, stubRespects, "_ZNK16CPedIntelligence8RespectsERK4CPed",
     (const void* s, const void* o),
     { rec(S_RESPECTS, const_cast<void*>(s), (long)o); return respectsResult; })
STUB(void*, stubFindActive, "_ZNK12CTaskManager20FindActiveTaskByTypeEi",
     (const void* s, int32 t),
     { rec(S_FIND_ACTIVE, const_cast<void*>(s), t); return findActiveResult; })
STUB(bool, stubMelee, "_ZNK7CWeapon11IsTypeMeleeEv", (const void* s),
     { rec(S_MELEE, const_cast<void*>(s));
       return *static_cast<const uint8*>(s) != 0; })
STUB(int32, stubFx, "_ZN10FxSystem_c13GetPlayStatusEv", (void* s),
     { rec(S_FX, s); return fxResult; })
STUB(int32, stubSpare, "_ZN8CVehicle19GetSpareHasslePosIdEv", (void* s),
     { rec(S_SPARE, s); return spareResult; })
STUB(void, stubRegRef, "_ZN7CEntity17RegisterReferenceEPPS_",
     (void* s, void* p), { rec(S_REG_REF, s, (long)p); })
STUB(void, stubCleanRef, "_ZN7CEntity19CleanUpOldReferenceEPPS_",
     (void* s, void* p), { rec(S_CLEAN_REF, s, (long)p); })
STUB(void, stubEventAdd, "_ZN11CEventGroup3AddER6CEventb",
     (void* s, void* e, bool b), { rec(S_EVENT_ADD, s, (long)e, b); })
STUB(void, stubRespType,
     "_ZN22CEventEditableResponse23ComputeResponseTaskTypeEP4CPedb",
     (void* s, void* p, bool b), { rec(S_RESP_TYPE, s, (long)p, b); })
STUB(void*, stubEventTask,
     "_ZN13CEventHandler24ComputeEventResponseTaskERK4CPedRK6CEvent",
     (const void* p, const void* e),
     { rec(S_EVENT_TASK, const_cast<void*>(p), (long)e);
       return eventTaskResult; })
STUB(void, stubLookAt,
     "_ZN16IKChainManager_c6LookAtEPcP4CPedP7CEntityiiP5RwV3dhfiih",
     (void* s, const char* n, void* p, void* e, int32 a, int32 b, void* v,
      uint8 c, float f, int32 d, int32 g, uint8 h),
     { (void)n; (void)v; (void)c; (void)f; (void)d; (void)g; (void)h;
       rec(S_LOOK_AT, s, (long)p, (long)e, a, b); })
STUB(void*, stubTaskNew, "_ZN5CTasknwEm", (std::size_t n),
     { rec(S_TASK_NEW, nullptr, (long)n); return std::calloc(1, 0x100); })
STUB(void*, stubAllocNew, "_ZN14CTaskAllocatornwEm", (std::size_t n),
     { rec(S_ALLOC_NEW, nullptr, (long)n); return std::calloc(1, 0x100); })
STUB(void, stubSeqAdd, "_ZN20CTaskComplexSequence7AddTaskEP5CTask",
     (void* s, void* t), { rec(S_SEQ_ADD, s, (long)t); })

#define CTOR(id, name, mangled) \
    STUB(void, name, mangled, (void* s), { rec(id, s); })
#define CTOR1(id, name, mangled, t1) \
    STUB(void, name, mangled, (void* s, t1 a), { rec(id, s, (long)a); })
CTOR(S_SIMPLE_C, stubSimpleC, "_ZN11CTaskSimpleC2Ev")
CTOR(S_SIMPLE_D, stubSimpleD, "_ZN11CTaskSimpleD2Ev")
CTOR(S_COMPLEX_C, stubComplexC, "_ZN12CTaskComplexC2Ev")
CTOR(S_COMPLEX_D, stubComplexD, "_ZN12CTaskComplexD2Ev")
CTOR(S_SEQ_C, stubSeqC, "_ZN20CTaskComplexSequenceC1Ev")
CTOR(S_SEQ_D, stubSeqD, "_ZN20CTaskComplexSequenceD1Ev")
STUB(void, stubEnterWaitC,
     "_ZN35CTaskComplexEnterCarAsPassengerWaitC1EP8CVehicleP4CPedbi",
     (void* s, void* v, void* p, bool b, int32 i),
     { rec(S_ENTER_WAIT_C, s, (long)v, (long)p, b, i); })
CTOR(S_ENTER_WAIT_D, stubEnterWaitD,
     "_ZN35CTaskComplexEnterCarAsPassengerWaitD1Ev")
CTOR1(S_LEAVE_WAIT_C, stubLeaveWaitC,
      "_ZN35CTaskComplexLeaveCarAsPassengerWaitC1EP8CVehicle", void*)
CTOR(S_LEAVE_WAIT_D, stubLeaveWaitD,
     "_ZN35CTaskComplexLeaveCarAsPassengerWaitD1Ev")
STUB(void, stubLeaveCarC, "_ZN20CTaskComplexLeaveCarC1EP8CVehicleiibb",
     (void* s, void* v, int32 a, int32 b, bool c, bool d),
     { rec(S_LEAVE_CAR_C, s, (long)v, a, b, c * 2 + d); })
CTOR(S_LEAVE_CAR_D, stubLeaveCarD, "_ZN20CTaskComplexLeaveCarD1Ev")
STUB(void, stubCarDriveC,
     "_ZN19CTaskSimpleCarDriveC1EP8CVehicleP28CTaskUtilityLineUpPedWithCarb",
     (void* s, void* v, void* u, bool b),
     { rec(S_CAR_DRIVE_C, s, (long)v, (long)u, b); })
STUB(void, stubUseSeqC, "_ZN23CTaskComplexUseSequenceC1Ei", (void* s, int32 i),
     { rec(S_USE_SEQ_C, s, i); })
STUB(void, stubLeanC, "_ZN23CTaskGoToVehicleAndLeanC1EP8CVehiclei",
     (void* s, void* v, int32 i), { rec(S_LEAN_C, s, (long)v, i); })
CTOR(S_LEAN_D, stubLeanD, "_ZN23CTaskGoToVehicleAndLeanD1Ev")
STUB(void, stubGangJoinC, "_ZN27CTaskComplexGangJoinRespondC1Eh",
     (void* s, uint8 b), { rec(S_GANG_JOIN_C, s, b); })
STUB(void, stubGoToC, "_ZN20CTaskSimpleGoToPointC1EiRK7CVectorfbb",
     (void* s, int32 i, const void* v, float f, bool a, bool b),
     { (void)f; rec(S_GOTO_C, s, i, (long)v, a * 2 + b); })
STUB(void, stubFleeC, "_ZN27CTaskComplexSmartFleeEntityC1EP7CEntitybfiif",
     (void* s, void* e, bool b, float f, int32 a, int32 c, float g),
     { (void)f; (void)g; rec(S_FLEE_C, s, (long)e, b, a, c); })
CTOR(S_FLEE_D, stubFleeD, "_ZN27CTaskComplexSmartFleeEntityD1Ev")
STUB(void, stubStareC, "_ZN22CTaskComplexStareAtPedC1EP9CPedGroupP4CPedi",
     (void* s, void* g, void* p, int32 t),
     { rec(S_STARE_C, s, (long)g, (long)p, t); })
CTOR(S_STARE_D, stubStareD, "_ZN22CTaskComplexStareAtPedD1Ev")
STUB(void, stubHasslePedC, "_ZN18CTaskGangHasslePedC1EP4CPediii",
     (void* s, void* p, int32 a, int32 b, int32 c),
     { rec(S_HASSLE_PED_C, s, (long)p, a, b, c); })
CTOR(S_HASSLE_PED_D, stubHasslePedD, "_ZN18CTaskGangHasslePedD1Ev")
STUB(void, stubHassleVehC, "_ZN22CTaskGangHassleVehicleC1EP8CVehicleihff",
     (void* s, void* v, int32 a, uint8 b, float f, float g),
     { (void)f; (void)g; rec(S_HASSLE_VEH_C, s, (long)v, a, b); })
CTOR(S_HASSLE_VEH_D, stubHassleVehD, "_ZN22CTaskGangHassleVehicleD1Ev")
STUB(void, stubSignalC, "_ZN23CTaskComplexSignalAtPedC1EP4CPedih",
     (void* s, void* p, int32 a, uint8 b),
     { rec(S_SIGNAL_C, s, (long)p, a, b); })
CTOR(S_SIGNAL_D, stubSignalD, "_ZN23CTaskComplexSignalAtPedD1Ev")
STUB(void, stubKillC, "_ZN25CTaskComplexKillPedOnFootC1EP4CPedijjji",
     (void* s, void* p, int32 a, uint32 b, uint32 c, uint32 d, int32 e),
     { rec(S_KILL_C, s, (long)p, a, (long)b, e); (void)c; (void)d; })
CTOR(S_KILL_D, stubKillD, "_ZN25CTaskComplexKillPedOnFootD1Ev")
STUB(void, stubDealC, "_ZN23CTaskComplexPartnerDealC1EPcP4CPedhf7CVector",
     (void* s, const char* n, void* p, uint8 b, float f, float x, float y,
      float z),
     { (void)f; (void)x; (void)y; (void)z;
       rec(S_DEAL_C, s, (long)n, (long)p, b); })
CTOR(S_DEAL_D, stubDealD, "_ZN23CTaskComplexPartnerDealD1Ev")
STUB(void, stubGreetC, "_ZN24CTaskComplexPartnerGreetC1EPcP4CPedhfi7CVector",
     (void* s, const char* n, void* p, uint8 b, float f, int32 t, float x,
      float y, float z),
     { (void)f; (void)x; (void)y; (void)z;
       rec(S_GREET_C, s, (long)n, (long)p, b, t); })
CTOR(S_GREET_D, stubGreetD, "_ZN24CTaskComplexPartnerGreetD1Ev")
STUB(void, stubWalkC, "_ZN28CTaskComplexWalkAlongsidePedC1EP4CPedf",
     (void* s, void* p, float f), { (void)f; rec(S_WALK_C, s, (long)p); })
CTOR(S_WALK_D, stubWalkD, "_ZN28CTaskComplexWalkAlongsidePedD1Ev")
CTOR1(S_WAIT_AREA_C, stubWaitAreaC,
      "_ZN34CTaskSimpleWaitUntilAreaCodesMatchC2EP4CPed", void*)
CTOR(S_WAIT_AREA_D, stubWaitAreaD,
     "_ZN34CTaskSimpleWaitUntilAreaCodesMatchD2Ev")
STUB(bool, stubWaitProc,
     "_ZN40CTaskSimpleWaitUntilLeaderAreaCodesMatch10ProcessPedEP4CPed",
     (void* s, void* p),
     { rec(S_WAIT_PROC, s, (long)p); return waitProcResult; })
CTOR(S_EVENT_C, stubEventC, "_ZN6CEventC2Ev")
CTOR(S_EVENT_D, stubEventD, "_ZN6CEventD2Ev")
CTOR1(S_KILL_ALLOC_C1, stubKillAllocC1,
      "_ZN30CTaskAllocatorKillThreatsBasicC1EP4CPed", void*)
CTOR1(S_KILL_ALLOC_C2, stubKillAllocC2,
      "_ZN30CTaskAllocatorKillThreatsBasicC2EP4CPed", void*)
CTOR1(S_DRIVEBY_C, stubDrivebyC,
      "_ZN32CTaskAllocatorKillThreatsDrivebyC1EP4CPed", void*)
STUB(void, stubCmdAttackC,
     "_ZN33CTaskAllocatorPlayerCommandAttackC1EP4CPedii",
     (void* s, void* p, int32 a, int32 b),
     { rec(S_CMD_ATTACK_C, s, (long)p, a, b); })

// external data symbols
__asm__(".globl _ZN10CPedGroups9ms_groupsE\n.bss\n.align 8\n"
        "_ZN10CPedGroups9ms_groupsE: .zero 9472\n.text");
__asm__(".globl _ZN10CPedGroups15ms_activeGroupsE\n.bss\n.align 8\n"
        "_ZN10CPedGroups15ms_activeGroupsE: .zero 64\n.text");
__asm__(".globl _ZN14CTaskSequences15ms_taskSequenceE\n.bss\n.align 8\n"
        "_ZN14CTaskSequences15ms_taskSequenceE: .zero 7168\n.text");
#define VT(mangled) \
    __asm__(".globl " mangled "\n.bss\n.align 8\n" mangled \
            ": .zero 256\n.text")
VT("_ZTV15CTaskSimpleNone");
VT("_ZTV23CTaskComplexLeaveAnyCar");
VT("_ZTV40CTaskSimpleWaitUntilLeaderAreaCodesMatch");
VT("_ZTV22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorStandardE");
VT("_ZTV32CEntitySeekPosCalculatorStandard");
VT("_ZTV23CEventCreatePartnerTask");
VT("_ZTV41CTaskAllocatorKillThreatsBasicRandomGroup");
extern void* ikAlias __asm__("g_ikChainMan");
void* ikAlias = nullptr;
extern int32 fleeTimeAlias
    __asm__("_ZN27CTaskComplexSmartFleeEntity12ms_iFleeTimeE");
int32 fleeTimeAlias = 111;
extern int32 fleePeriodAlias
    __asm__("_ZN27CTaskComplexSmartFleeEntity24ms_iEntityPosCheckPeriodE");
int32 fleePeriodAlias = 222;
extern float fleeThreshAlias
    __asm__("_ZN27CTaskComplexSmartFleeEntity28ms_fEntityPosChangeThresholdE");
float fleeThreshAlias = 0.5f;
extern char msGroups[] __asm__("_ZN10CPedGroups9ms_groupsE");
extern char msActive[] __asm__("_ZN10CPedGroups15ms_activeGroupsE");

// fake event vtable: +0x8 delete, +0x10 type, +0x28 clone,
// +0x50 editable, +0x58 source
static void* eventSlots[16] = {};
static int deleteCount = 0;
static void vtDelete(void*) { deleteCount++; }
static int32 vtType(void* e) { return at<int32>(e, 0x40); }
static void* cloneResult = nullptr;
static void* vtClone(void*) { return cloneResult; }
static bool vtEditable(void* e) { return at<uint8>(e, 0x48) != 0; }
static void* vtSource(void* e) { return at<void*>(e, 0x18); }
static void initEvent(Blob& e, int32 type, int16 resp) {
    eventSlots[1] = (void*)&vtDelete;
    eventSlots[2] = (void*)&vtType;
    eventSlots[5] = (void*)&vtClone;
    eventSlots[10] = (void*)&vtEditable;
    eventSlots[11] = (void*)&vtSource;
    at<void*>(e.p(), 0) = eventSlots;
    at<int32>(e.p(), 0x40) = type;
    at<int16>(e.p(), 0xE) = resp;
}
static void setMember(Blob& g, int i, void* ped) {
    at<void*>(g.p(), 0x18 + i * 8) = ped;
}
static void setPos(Blob& p, float x, float y, float z) {
    at<float>(p.p(), 0x8) = x;
    at<float>(p.p(), 0xC) = y;
    at<float>(p.p(), 0x10) = z;
}
static void setMelee(Blob& p, bool melee) {
    at<int8>(p.p(), 0x8DC) = 0;
    at<uint8>(p.p(), 0x730) = melee ? 1 : 0;
}

int main() {
    std::srand(12345);
    using GEH = CGroupEventHandler;
    Blob group, leader, member1, member2, threat, event, vehicle, intel;
    setMember(group, 7, leader.p());
    setMember(group, 0, member1.p());
    setMember(group, 1, member2.p());
    at<void*>(leader.p(), 0x538) = intel.p();
    at<uint8>(threat.p(), 0x5A) = 3;

    // IsKillTaskAppropriate
    at<uint8>(group.p(), 0x498) = 1;
    CHECK(GEH::IsKillTaskAppropriate(group.as<CPedGroup>(),
                                     threat.as<CPed>()));
    at<uint8>(group.p(), 0x498) = 0;
    setMelee(threat, true);
    CHECK(GEH::IsKillTaskAppropriate(group.as<CPedGroup>(),
                                     threat.as<CPed>()));
    setMelee(threat, false);
    setMelee(member1, false);
    CHECK(GEH::IsKillTaskAppropriate(group.as<CPedGroup>(),
                                     threat.as<CPed>()));
    setMelee(member1, true); setMelee(member2, true); setMelee(leader, true);
    CHECK(!GEH::IsKillTaskAppropriate(group.as<CPedGroup>(),
                                      threat.as<CPed>()));

    // PedThreat 1502: random-group allocator when flag clear
    resetCounts();
    initEvent(event, 36, 1502);
    at<void*>(event.p(), 0x18) = threat.p();
    setMelee(member1, false);
    void* alloc = GEH::ComputeResponsePedThreat(
        *event.as<CEvent>(), group.as<CPedGroup>(), nullptr);
    CHECK(alloc != nullptr);
    CHECK(cnt[S_KILL_ALLOC_C2] == 1 && cnt[S_KILL_ALLOC_C1] == 0);
    CHECK(at<void*>(alloc, 0) != nullptr); // random vtable +0x10
    // flag set: plain allocator
    at<uint8>(group.p(), 0x498) = 1;
    resetCounts();
    alloc = GEH::ComputeResponsePedThreat(
        *event.as<CEvent>(), group.as<CPedGroup>(), nullptr);
    CHECK(alloc != nullptr && cnt[S_KILL_ALLOC_C1] == 1);
    at<uint8>(group.p(), 0x498) = 0;
    // in-group threat: no response
    at<void*>(event.p(), 0x18) = member1.p();
    CHECK(GEH::ComputeResponsePedThreat(*event.as<CEvent>(),
                                        group.as<CPedGroup>(),
                                        nullptr) == nullptr);
    at<void*>(event.p(), 0x18) = threat.p();

    // Damage quirk: resp written 1502, switch on old 1505
    resetCounts();
    initEvent(event, 9, 1505);
    at<void*>(event.p(), 0x18) = threat.p();
    isPlayerResult = true; friendlyResult = false;
    setMelee(leader, false);
    setPos(leader, 0, 0, 0); setPos(threat, 1, 0, 0);
    alloc = GEH::ComputeResponseDamage(*event.as<CEvent>(),
                                       group.as<CPedGroup>(), nullptr);
    CHECK(alloc == nullptr); // fled, not kill allocator
    CHECK(at<int16>(event.p(), 0xE) == 1502);
    CHECK(cnt[S_FLEE_C] == 3); // member1, member2, leader
    // GunAimedAt re-reads: kill allocator
    resetCounts();
    initEvent(event, 31, 1505);
    at<void*>(event.p(), 0x18) = threat.p();
    alloc = GEH::ComputeResponseGunAimedAt(*event.as<CEvent>(),
                                           group.as<CPedGroup>(), nullptr);
    CHECK(alloc != nullptr && cnt[S_KILL_ALLOC_C2] == 1);
    isPlayerResult = false;

    // Flee distance gate
    resetCounts();
    setPos(threat, 100, 0, 0);
    GEH::ComputeFleePedResponse(group.as<CPedGroup>(), threat.as<CPed>(),
                                nullptr, 0);
    CHECK(cnt[S_SET_TASK] == 0);
    setPos(threat, 1, 0, 0);

    // LeaderEnteredCar: capacity 1, sorted state==2 first
    resetCounts();
    Blob ev2;
    initEvent(ev2, 54, 0);
    at<void*>(ev2.p(), 0x18) = vehicle.p();
    at<uint8>(vehicle.p(), 0x5EC) = 1;
    at<uint8>(member1.p(), 0x548) = 0;
    at<uint8>(member2.p(), 0x548) = 2;
    GEH::ComputeResponseLeaderEnteredCar(*ev2.as<CEvent>(),
                                         group.as<CPedGroup>(), nullptr);
    CHECK(cnt[S_ENTER_WAIT_C] == 1);
    CHECK(lastArg[S_ENTER_WAIT_C][1] == (long)leader.p());
    CHECK(cnt[S_COMPLEX_C] == 1); // LeaveAnyCar for the other member
    CHECK(setTaskPed[0] == member2.p()); // state 2 sorted first
    CHECK(cnt[S_CAR_DRIVE_C] == 2); // member + leader default sequences
    CHECK(at<uint64>(member2.p(), 0x58C) & 0x2000000);
    CHECK(at<uint64>(leader.p(), 0x58C) & 0x2000000);

    // PlayerCommand group-id quirks
    resetCounts();
    Blob ev3, target;
    initEvent(ev3, 71, 0);
    at<int32>(ev3.p(), 0x14) = 0;
    at<void*>(ev3.p(), 0x18) = target.p();
    at<int32>(target.p(), 0x720) = 77;
    msActive[7] = 1;
    at<void*>(msGroups + 7 * 0x4A0, 0x18) = target.p();
    alloc = GEH::ComputeResponsePlayerCommand(
        *ev3.as<CEvent>(), group.as<CPedGroup>(), nullptr);
    CHECK(alloc != nullptr);
    CHECK(lastArg[S_CMD_ATTACK_C][1] == -1); // group 7 quirk
    CHECK(lastArg[S_CMD_ATTACK_C][2] == 77);
    msActive[7] = 0; msActive[2] = 1;
    at<void*>(msGroups + 7 * 0x4A0, 0x18) = nullptr;
    at<void*>(msGroups + 2 * 0x4A0, 0x20) = target.p();
    GEH::ComputeResponsePlayerCommand(*ev3.as<CEvent>(),
                                      group.as<CPedGroup>(), nullptr);
    CHECK(lastArg[S_CMD_ATTACK_C][1] == 2);
    msActive[2] = 0;

    // MemberResponses: clone, editable, task set + deleted
    resetCounts();
    Blob ev4, clone, task;
    initEvent(ev4, 0, 1510);
    initEvent(clone, 0, 1510);
    at<uint8>(clone.p(), 0x48) = 1;
    cloneResult = clone.p();
    at<void*>(task.p(), 0) = eventSlots;
    eventTaskResult = task.p();
    deleteCount = 0;
    GEH::ComputeMemberResponses(*ev4.as<CEvent>(), group.as<CPedGroup>(),
                                nullptr);
    CHECK(cnt[S_RESP_TYPE] == 3);
    CHECK(at<int16>(clone.p(), 0xE) == 200);
    CHECK(cnt[S_SET_TASK] == 3);
    CHECK(deleteCount == 4); // 3 tasks + clone
    eventTaskResult = nullptr;

    // Gather seek task fields
    resetCounts();
    Blob ev5, ped;
    initEvent(ev5, 0, 0);
    GEH::ComputeResponseGather(*ev5.as<CEvent>(), group.as<CPedGroup>(),
                               ped.as<CPed>());
    CHECK(cnt[S_SET_TASK] == 2); // members only
    CHECK(at<void*>(setTaskBytes[0], 0x18) == ped.p());
    CHECK(at<int32>(setTaskBytes[0], 0x20) == 50000);
    CHECK(at<int32>(setTaskBytes[0], 0x24) == 1000);
    CHECK(at<float>(setTaskBytes[0], 0x28) == 7.5f);
    CHECK(at<int32>(setTaskBytes[0], 0x58) == 6);
    CHECK((at<uint8>(setTaskBytes[0], 0x5C) & 0xF) == 3);
    CHECK(cnt[S_REG_REF] == 2 && cnt[S_CLEAN_REF] == 2);

    // DoDeal gate + partner + LookAt + group[0]
    resetCounts();
    Blob dealer, dealerIntel;
    at<void*>(dealer.p(), 0x538) = dealerIntel.p();
    at<int32>(dealer.p(), 0x720) = 3;
    at<int32>(leader.p(), 0x550) = 1;
    findActiveResult = dealer.p();
    setPos(dealer, 5, 0, 0);
    setPos(member1, 0, 0, 0); setPos(member2, 1, 0, 0);
    setPos(leader, 2, 0, 0);
    GEH::ComputeDoDealResponse(group.as<CPedGroup>(), dealer.as<CPed>(),
                               nullptr);
    CHECK(cnt[S_DEAL_C] == 1);
    CHECK(setTaskPed[0] == member2.p()); // nearest (distSq 16)
    CHECK(cnt[S_EVENT_ADD] == 1);
    CHECK(cnt[S_LOOK_AT] == 2); // member1 + leader, not partner
    CHECK(at<void*>(group.p(), 0) == dealer.p());
    findActiveResult = nullptr;

    // WalkAlongside nearest + group[0]
    resetCounts();
    Blob walker;
    setPos(walker, 0.5f, 0, 0);
    GEH::ComputeWalkAlongsideResponse(group.as<CPedGroup>(),
                                      walker.as<CPed>(), nullptr);
    CHECK(cnt[S_WALK_C] == 1 && setTaskPed[0] == member1.p());
    CHECK(at<void*>(group.p(), 0) == walker.p());

    // NewGangMember sequence (leader not player)
    resetCounts();
    Blob ev6;
    initEvent(ev6, 90, 0);
    at<void*>(ev6.p(), 0x10) = member1.p();
    playerPed = threat.p();
    GEH::ComputeResponseNewGangMember(*ev6.as<CEvent>(),
                                      group.as<CPedGroup>(), nullptr);
    CHECK(cnt[S_SEQ_ADD] == 2);
    CHECK(cnt[S_GANG_JOIN_C] == 1);
    CHECK(setTaskPed[0] == member1.p());

    // LeaderExitedCar: wait-kind vehicle, no fx
    resetCounts();
    Blob ev7, model;
    initEvent(ev7, 55, 0);
    at<void*>(member1.p(), 0x708) = vehicle.p();
    at<void*>(leader.p(), 0x708) = vehicle.p();
    at<uint8>(member1.p(), 0x585) = 1;
    at<void*>(vehicle.p(), 0x4A8) = model.p();
    at<uint8>(model.p(), 0xDE) = 15;
    at<void*>(vehicle.p(), 0x710) = nullptr;
    setMember(group, 1, nullptr);
    GEH::ComputeResponseLeaderExitedCar(*ev7.as<CEvent>(),
                                        group.as<CPedGroup>(), nullptr);
    CHECK(cnt[S_LEAVE_WAIT_C] == 1 && cnt[S_SET_TASK] == 1);
    setMember(group, 1, member2.p());
    at<uint8>(member1.p(), 0x585) = 0;

    // Dispatch: type 36 -> PedThreat flee; type 92 -> lean
    resetCounts();
    Blob groupEvent, inner;
    initEvent(inner, 36, 1505);
    at<void*>(inner.p(), 0x18) = threat.p();
    at<void*>(groupEvent.p(), 0x10) = member1.p();
    at<void*>(groupEvent.p(), 0x18) = inner.p();
    setPos(threat, 1, 0, 0); setPos(leader, 0, 0, 0);
    GEH::ComputeEventResponseTasks(*groupEvent.as<CEventGroupEvent>(),
                                   group.as<CPedGroup>());
    CHECK(cnt[S_FLEE_C] == 3);
    resetCounts();
    initEvent(inner, 92, 0);
    at<void*>(inner.p(), 0x10) = vehicle.p();
    at<int32>(inner.p(), 0x18) = 4;
    GEH::ComputeEventResponseTasks(*groupEvent.as<CEventGroupEvent>(),
                                   group.as<CPedGroup>());
    CHECK(cnt[S_LEAN_C] == 1 && lastArg[S_LEAN_C][1] == 4);
    CHECK(setTaskPed[0] == leader.p());

    if (failures == 0)
        std::printf("ALL PASS\n");
    return failures ? 1 : 0;
}
