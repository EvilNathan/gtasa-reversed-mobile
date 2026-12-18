// CGroupEventHandler reimplementation from the arm64
// disassembly of the locked target build. Status: reversed,
// NOT verified on device. Claims TERAMATI unless marked
// INFERENSI / BELUM TERBUKTI. Externals not yet reversed are
// asm-label free functions/variables carrying the original
// mangled name; CPedGroupIntelligence::SetTask is already
// reversed (PedGroupIntelligence.cpp) and is called the same
// way. Virtuals of not-yet-reversed classes are called by
// vtable slot (TERAMATI offsets):
//   CEvent: +0x8 deleting dtor, +0x10 GetEventType() const,
//           +0x28 Clone() const, +0x50 HasEditableResponse()
//           const, +0x58 GetSourceEntity() const
//           (names from the CEvent vtable relocations)
//   CTask: +0x8 deleting dtor, +0x10 Clone() const
//
// Raw field offsets (TERAMATI; names INFERENSI):
//   CPedGroup (stride 0x4A0 in CPedGroups::ms_groups):
//     +0x00 partner ped (written by DoDeal/Greet/WalkAlongside,
//           compared in PedFriend), +0x18 m_pMembers[7],
//     +0x50 leader, +0x60 intelligence (INFERENSI: primary
//           pairs +0x78, default pairs +0x378, sequence id
//           int32 +0x494), +0x498 uint8 flag (kill-allocator
//           variant selector; ==1 in IsKillTaskAppropriate)
//   CEvent: +0x0E int16 response task type, +0x10/+0x18/+0x20
//     payload pointers (per event class), +0x14 int32 player
//     command, +0x18 int32 lean position id
//   CEventGroupEvent: +0x10 ped, +0x18 inner event
//   CPed: +0x08 position CVector, +0x18 matrix ptr (pos at
//     matrix+0x30), +0x28 uint64 flags, +0x538 intelligence,
//     +0x540 group-info ptr (int32 group id at +0x4C),
//     +0x548 uint8 state (==2 sorted first), +0x550 int32
//     (==1 gate in DoDeal/Greet), +0x584/+0x58C uint64 flags
//     (byte +0x585 bit0 in-vehicle, byte +0x587 bit5,
//     qword +0x58C bit25 drive-task given), +0x708 vehicle,
//     +0x720 int32, +0x730 weapons (stride 0x20, slot int8
//     at +0x8DC)
//   CVehicle: +0x4A8 model ptr (uint8 at +0xDE), +0x5A8
//     driver, +0x5EC uint8 passenger capacity, +0x710 fx ptr,
//     +0x734/+0x738 int32
//   CEntity: type bits (byte +0x5A & 7) == 3 means ped
//   CPedIntelligence: +0x08 task manager, +0xC8 event group
//
// Quirks preserved (TERAMATI):
// - ComputeEventResponseTasks cases 55/57/77 leave x0 holding
//   the event type; the callees ignore the event pointer, so
//   passing the event is unobservable. Helper calls likewise
//   leave the CPed*/uint8 arguments unset; helpers ignore
//   them (this code passes ped/nullptr explicitly).
// - ComputeResponseDamage writes response type 1502 into the
//   const event but switches on the value read before the
//   write; ComputeResponseGunAimedAt re-reads it.
// - ComputeFleePedResponse calls rand() per member and
//   discards the result.
// - PlayerCommand group search: target found in group 7 (or
//   as members[0] of group 0) yields group id -1.
// - LeaderExitedCar dereferences the leader without a null
//   check when a member is in a vehicle.
// - SetTask's this is never materialised by the original
//   (SetTask ignores it); a stack CTaskSimpleNone is still
//   constructed/destructed around every SetTask call.

#include "GroupEventHandler.h"

#include <cmath>
#include <cstdlib>
#include <cstring>

#define EXT(ret, name, mangled, args) \
    extern ret name args __asm__(mangled)
#define EXTV(type, name, mangled) extern type name __asm__(mangled)
#define EXTA(name, mangled) extern char name[8192] __asm__(mangled)

// ---- external functions (not reversed, except SetTask) ----
EXT(void, ext_SetTask,
    "_ZN21CPedGroupIntelligence7SetTaskEP4CPedRK5CTaskP12CPedTaskPairib",
    (void*, void*, const void*, void*, int32, bool));
EXT(void*, ext_FindPlayerPed, "_Z13FindPlayerPedi", (int32));
EXT(bool, ext_IsPlayer, "_ZNK4CPed8IsPlayerEv", (const void*));
EXT(bool, ext_IsAlive, "_ZNK4CPed7IsAliveEv", (const void*));
EXT(void*, ext_FindTaskByType,
    "_ZNK16CPedIntelligence14FindTaskByTypeEi", (const void*, int32));
EXT(bool, ext_IsFriendlyWith,
    "_ZNK16CPedIntelligence14IsFriendlyWithERK4CPed",
    (const void*, const void*));
EXT(bool, ext_Respects, "_ZNK16CPedIntelligence8RespectsERK4CPed",
    (const void*, const void*));
EXT(void*, ext_FindActiveTaskByType,
    "_ZNK12CTaskManager20FindActiveTaskByTypeEi", (const void*, int32));
EXT(bool, ext_IsTypeMelee, "_ZNK7CWeapon11IsTypeMeleeEv", (const void*));
EXT(int32, ext_GetPlayStatus, "_ZN10FxSystem_c13GetPlayStatusEv", (void*));
EXT(int32, ext_GetSpareHasslePosId,
    "_ZN8CVehicle19GetSpareHasslePosIdEv", (void*));
EXT(void, ext_RegisterReference,
    "_ZN7CEntity17RegisterReferenceEPPS_", (void*, void*));
EXT(void, ext_CleanUpOldReference,
    "_ZN7CEntity19CleanUpOldReferenceEPPS_", (void*, void*));
EXT(void, ext_EventGroupAdd, "_ZN11CEventGroup3AddER6CEventb",
    (void*, void*, bool));
EXT(void, ext_ComputeResponseTaskType,
    "_ZN22CEventEditableResponse23ComputeResponseTaskTypeEP4CPedb",
    (void*, void*, bool));
EXT(void*, ext_ComputeEventResponseTask,
    "_ZN13CEventHandler24ComputeEventResponseTaskERK4CPedRK6CEvent",
    (const void*, const void*));
EXT(void, ext_LookAt,
    "_ZN16IKChainManager_c6LookAtEPcP4CPedP7CEntityiiP5RwV3dhfiih",
    (void*, const char*, void*, void*, int32, int32, void*, uint8, float,
     int32, int32, uint8));
EXT(void*, ext_TaskNew, "_ZN5CTasknwEm", (std::size_t));
EXT(void*, ext_AllocatorNew, "_ZN14CTaskAllocatornwEm", (std::size_t));
EXT(void, ext_SequenceAddTask, "_ZN20CTaskComplexSequence7AddTaskEP5CTask",
    (void*, void*));

// task/event/allocator ctors and dtors (stack + heap objects)
EXT(void, ext_TaskSimpleC2, "_ZN11CTaskSimpleC2Ev", (void*));
EXT(void, ext_TaskSimpleD2, "_ZN11CTaskSimpleD2Ev", (void*));
EXT(void, ext_TaskComplexC2, "_ZN12CTaskComplexC2Ev", (void*));
EXT(void, ext_TaskComplexD2, "_ZN12CTaskComplexD2Ev", (void*));
EXT(void, ext_SequenceC1, "_ZN20CTaskComplexSequenceC1Ev", (void*));
EXT(void, ext_SequenceD1, "_ZN20CTaskComplexSequenceD1Ev", (void*));
EXT(void, ext_EnterCarWaitC1,
    "_ZN35CTaskComplexEnterCarAsPassengerWaitC1EP8CVehicleP4CPedbi",
    (void*, void*, void*, bool, int32));
EXT(void, ext_EnterCarWaitD1,
    "_ZN35CTaskComplexEnterCarAsPassengerWaitD1Ev", (void*));
EXT(void, ext_LeaveCarWaitC1,
    "_ZN35CTaskComplexLeaveCarAsPassengerWaitC1EP8CVehicle",
    (void*, void*));
EXT(void, ext_LeaveCarWaitD1,
    "_ZN35CTaskComplexLeaveCarAsPassengerWaitD1Ev", (void*));
EXT(void, ext_LeaveCarC1, "_ZN20CTaskComplexLeaveCarC1EP8CVehicleiibb",
    (void*, void*, int32, int32, bool, bool));
EXT(void, ext_LeaveCarD1, "_ZN20CTaskComplexLeaveCarD1Ev", (void*));
EXT(void, ext_CarDriveC1,
    "_ZN19CTaskSimpleCarDriveC1EP8CVehicleP28CTaskUtilityLineUpPedWithCarb",
    (void*, void*, void*, bool));
EXT(void, ext_UseSequenceC1, "_ZN23CTaskComplexUseSequenceC1Ei",
    (void*, int32));
EXT(void, ext_GoToVehicleAndLeanC1,
    "_ZN23CTaskGoToVehicleAndLeanC1EP8CVehiclei", (void*, void*, int32));
EXT(void, ext_GoToVehicleAndLeanD1, "_ZN23CTaskGoToVehicleAndLeanD1Ev",
    (void*));
EXT(void, ext_GangJoinRespondC1,
    "_ZN27CTaskComplexGangJoinRespondC1Eh", (void*, uint8));
EXT(void, ext_GoToPointC1,
    "_ZN20CTaskSimpleGoToPointC1EiRK7CVectorfbb",
    (void*, int32, const void*, float, bool, bool));
EXT(void, ext_SmartFleeC1,
    "_ZN27CTaskComplexSmartFleeEntityC1EP7CEntitybfiif",
    (void*, void*, bool, float, int32, int32, float));
EXT(void, ext_SmartFleeD1, "_ZN27CTaskComplexSmartFleeEntityD1Ev",
    (void*));
EXT(void, ext_StareAtPedC1, "_ZN22CTaskComplexStareAtPedC1EP9CPedGroupP4CPedi",
    (void*, void*, void*, int32));
EXT(void, ext_StareAtPedD1, "_ZN22CTaskComplexStareAtPedD1Ev", (void*));
EXT(void, ext_HasslePedC1, "_ZN18CTaskGangHasslePedC1EP4CPediii",
    (void*, void*, int32, int32, int32));
EXT(void, ext_HasslePedD1, "_ZN18CTaskGangHasslePedD1Ev", (void*));
EXT(void, ext_HassleVehicleC1,
    "_ZN22CTaskGangHassleVehicleC1EP8CVehicleihff",
    (void*, void*, int32, uint8, float, float));
EXT(void, ext_HassleVehicleD1, "_ZN22CTaskGangHassleVehicleD1Ev", (void*));
EXT(void, ext_SignalAtPedC1, "_ZN23CTaskComplexSignalAtPedC1EP4CPedih",
    (void*, void*, int32, uint8));
EXT(void, ext_SignalAtPedD1, "_ZN23CTaskComplexSignalAtPedD1Ev", (void*));
EXT(void, ext_KillPedOnFootC1,
    "_ZN25CTaskComplexKillPedOnFootC1EP4CPedijjji",
    (void*, void*, int32, uint32, uint32, uint32, int32));
EXT(void, ext_KillPedOnFootD1, "_ZN25CTaskComplexKillPedOnFootD1Ev",
    (void*));
EXT(void, ext_PartnerDealC1,
    "_ZN23CTaskComplexPartnerDealC1EPcP4CPedhf7CVector",
    (void*, const char*, void*, uint8, float, float, float, float));
EXT(void, ext_PartnerDealD1, "_ZN23CTaskComplexPartnerDealD1Ev", (void*));
EXT(void, ext_PartnerGreetC1,
    "_ZN24CTaskComplexPartnerGreetC1EPcP4CPedhfi7CVector",
    (void*, const char*, void*, uint8, float, int32, float, float, float));
EXT(void, ext_PartnerGreetD1, "_ZN24CTaskComplexPartnerGreetD1Ev",
    (void*));
EXT(void, ext_WalkAlongsideC1,
    "_ZN28CTaskComplexWalkAlongsidePedC1EP4CPedf", (void*, void*, float));
EXT(void, ext_WalkAlongsideD1, "_ZN28CTaskComplexWalkAlongsidePedD1Ev",
    (void*));
EXT(void, ext_WaitAreaCodesC2,
    "_ZN34CTaskSimpleWaitUntilAreaCodesMatchC2EP4CPed", (void*, void*));
EXT(void, ext_WaitAreaCodesD2,
    "_ZN34CTaskSimpleWaitUntilAreaCodesMatchD2Ev", (void*));
EXT(bool, ext_WaitLeaderProcessPed,
    "_ZN40CTaskSimpleWaitUntilLeaderAreaCodesMatch10ProcessPedEP4CPed",
    (void*, void*));
EXT(void, ext_EventC2, "_ZN6CEventC2Ev", (void*));
EXT(void, ext_EventD2, "_ZN6CEventD2Ev", (void*));
EXT(void, ext_KillThreatsBasicC1,
    "_ZN30CTaskAllocatorKillThreatsBasicC1EP4CPed", (void*, void*));
EXT(void, ext_KillThreatsBasicC2,
    "_ZN30CTaskAllocatorKillThreatsBasicC2EP4CPed", (void*, void*));
EXT(void, ext_KillThreatsDrivebyC1,
    "_ZN32CTaskAllocatorKillThreatsDrivebyC1EP4CPed", (void*, void*));
EXT(void, ext_PlayerCommandAttackC1,
    "_ZN33CTaskAllocatorPlayerCommandAttackC1EP4CPedii",
    (void*, void*, int32, int32));

// ---- external variables ----
EXTA(ext_vtTaskSimpleNone, "_ZTV15CTaskSimpleNone");
EXTA(ext_vtLeaveAnyCar, "_ZTV23CTaskComplexLeaveAnyCar");
EXTA(ext_vtWaitLeader, "_ZTV40CTaskSimpleWaitUntilLeaderAreaCodesMatch");
EXTA(ext_vtSeekEntity, "_ZTV22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorStandardE");
EXTA(ext_vtSeekCalculator, "_ZTV32CEntitySeekPosCalculatorStandard");
EXTA(ext_vtCreatePartnerTask, "_ZTV23CEventCreatePartnerTask");
EXTA(ext_vtKillThreatsRandom, "_ZTV41CTaskAllocatorKillThreatsBasicRandomGroup");
EXTA(ext_msGroups, "_ZN10CPedGroups9ms_groupsE");
EXTA(ext_msActiveGroups, "_ZN10CPedGroups15ms_activeGroupsE");
EXTA(ext_msTaskSequence, "_ZN14CTaskSequences15ms_taskSequenceE");
EXTV(void*, ext_ikChainMan, "g_ikChainMan");
EXTV(int32, ext_fleeTime,
     "_ZN27CTaskComplexSmartFleeEntity12ms_iFleeTimeE");
EXTV(int32, ext_fleePeriod,
     "_ZN27CTaskComplexSmartFleeEntity24ms_iEntityPosCheckPeriodE");
EXTV(float, ext_fleeThreshold,
     "_ZN27CTaskComplexSmartFleeEntity28ms_fEntityPosChangeThresholdE");

namespace {

template <typename T>
T& at(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}
template <typename T>
const T& at(const void* base, std::size_t off) {
    return *reinterpret_cast<const T*>(
        static_cast<const uint8*>(base) + off);
}
void* ptrAt(const void* base, std::size_t off) {
    return at<void*>(const_cast<void*>(base), off);
}

template <typename Ret, typename... Args>
Ret vcall(const void* obj, std::size_t slot, Args... args) {
    using Fn = Ret (*)(const void*, Args...);
    void* const* vtable = at<void* const*>(obj, 0);
    return reinterpret_cast<Fn>(vtable[slot / sizeof(void*)])(obj, args...);
}
void deleteObj(const void* obj) {
    if (obj)
        vcall<void>(obj, 0x8);
}

// CPedGroup raw layout
void** members(CPedGroup* group) { return &at<void*>(group, 0x18); }
void* leader(CPedGroup* group) { return ptrAt(group, 0x50); }
void* primaryPairs(CPedGroup* group) {
    return static_cast<uint8*>(static_cast<void*>(group)) + 0x78;
}
void* defaultPairs(CPedGroup* group) {
    return static_cast<uint8*>(static_cast<void*>(group)) + 0x378;
}
bool groupFlag(CPedGroup* group) { return at<uint8>(group, 0x498) != 0; }
bool inGroup(CPedGroup* group, const void* ped) {
    for (int32 i = 0; i < 8; i++)
        if (members(group)[i] == ped)
            return true;
    return false;
}
bool isPedEntity(const void* entity) {
    return (at<uint8>(entity, 0x5A) & 7) == 3;
}
int16 responseType(const CEvent& event) { return at<int16>(&event, 0xE); }

// Stack task object storage (largest original stack task is
// the partner greet/deal task, < 0xA0; INFERENSI from frame
// layout).
struct StackObj {
    alignas(16) uint8 buf[0xA0];
    void* p() { return buf; }
};

void setVtable(void* obj, char* vtable) {
    at<void*>(obj, 0) = vtable + 0x10;
}

// Construct the CTaskSimpleNone the original builds around
// every SetTask call, call SetTask, destruct the none task.
void setTask(CPedGroup* group, void* ped, const void* task, void* pairs) {
    StackObj none;
    ext_TaskSimpleC2(none.p());
    setVtable(none.p(), ext_vtTaskSimpleNone);
    ext_SetTask(static_cast<uint8*>(static_cast<void*>(group)) + 0x60, ped,
                task, pairs, -1, false);
    ext_TaskSimpleD2(none.p());
}
void setPrimaryTask(CPedGroup* group, void* ped, const void* task) {
    setTask(group, ped, task, primaryPairs(group));
}

// Heap task: CTask::operator new + ctor via callback.
template <typename Ctor>
void* heapTask(std::size_t size, Ctor ctor) {
    void* task = ext_TaskNew(size);
    ctor(task);
    return task;
}

CTaskAllocator* makeKillAllocator(CPedGroup* group, void* threat) {
    void* alloc = ext_AllocatorNew(0x20);
    if (groupFlag(group)) {
        ext_KillThreatsBasicC1(alloc, threat);
    } else {
        ext_KillThreatsBasicC2(alloc, threat);
        setVtable(alloc, ext_vtKillThreatsRandom);
    }
    return static_cast<CTaskAllocator*>(alloc);
}
CTaskAllocator* makeDrivebyAllocator(void* threat) {
    void* alloc = ext_AllocatorNew(0x20);
    ext_KillThreatsDrivebyC1(alloc, threat);
    return static_cast<CTaskAllocator*>(alloc);
}

// kill-or-flee shared by the 1502 response cases
CTaskAllocator* killOrFlee(CPedGroup* group, void* threat, CPed* ped) {
    if (CGroupEventHandler::IsKillTaskAppropriate(
            group, static_cast<CPed*>(threat)))
        return makeKillAllocator(group, threat);
    CGroupEventHandler::ComputeFleePedResponse(
        group, static_cast<CPed*>(threat), ped, 0);
    return nullptr;
}

const float* posOf(const void* entity) {
    const void* matrix = ptrAt(entity, 0x18);
    if (matrix)
        return &at<float>(matrix, 0x30);
    return &at<float>(entity, 0x8);
}
float distSq(const void* a, const void* b) {
    const float* pa = posOf(a);
    const float* pb = posOf(b);
    float dx = pa[0] - pb[0];
    float dy = pa[1] - pb[1];
    float dz = pa[2] - pb[2];
    return std::fma(dx, dx, dy * dy) + dz * dz;
}
// (rand() & 0xFFFF) * 2^-16 * scale, truncated (TERAMATI)
int32 randScaled(float scale) {
    return static_cast<int32>(
        static_cast<float>(std::rand() & 0xFFFF) *
        1.52587890625e-05f * scale);
}
bool weaponMelee(const void* ped) {
    int8 slot = at<int8>(ped, 0x8DC);
    const void* weapon = static_cast<const uint8*>(ped) + 0x730 +
                         static_cast<int32>(slot) * 0x20;
    return ext_IsTypeMelee(weapon);
}
// Player-group checks shared by PedFriend/SexyPed: returns
// true when the response must be skipped.
bool playerGroupBlocks(CPedGroup* group, const void* ped) {
    void* player = ext_FindPlayerPed(-1);
    int32 id = at<int32>(ptrAt(player, 0x540), 0x4C);
    char* playerGroup = ext_msGroups + id * 0x4A0;
    if (playerGroup == static_cast<void*>(group))
        return true;
    player = ext_FindPlayerPed(-1);
    id = at<int32>(ptrAt(player, 0x540), 0x4C);
    playerGroup = ext_msGroups + id * 0x4A0;
    for (int32 i = 0; i < 8; i++)
        if (at<void*>(playerGroup, 0x18 + i * 8) == ped)
            return true;
    return false;
}
// Nearest of members[0..6] to ped; distSq out (999999999
// seed, TERAMATI constant 0x744794).
void* nearestMember(CPedGroup* group, const void* ped, float& best) {
    best = 999999.0f;
    void* nearest = nullptr;
    for (int32 i = 0; i < 7; i++) {
        void* member = members(group)[i];
        if (!member)
            continue;
        float d = distSq(ped, member);
        if (d < best)
            nearest = member;
        best = std::fmin(d, best); // fminnm
    }
    return nearest;
}

} // namespace

using GEH = CGroupEventHandler;

CTaskAllocator* GEH::ComputeEventResponseTasks(
    const CEventGroupEvent& groupEvent, CPedGroup* group) {
    CPed* ped = static_cast<CPed*>(ptrAt(&groupEvent, 0x10));
    const CEvent* event =
        static_cast<const CEvent*>(ptrAt(&groupEvent, 0x18));
    int32 type = vcall<int32>(event, 0x10); // GetEventType
    switch (type) {
    case 7:
        return ComputeResponseDraggedOutCar(*event, group, ped);
    case 9:
        return ComputeResponseDamage(*event, group, ped);
    case 15:
        return ComputeResponseShotFired(*event, group, ped);
    case 20:
        return ComputeResponseSexyPed(*event, group, ped);
    case 31:
        return ComputeResponseGunAimedAt(*event, group, ped);
    case 36:
    case 37:
        return ComputeResponsePedThreat(*event, group, ped);
    case 38:
    case 39:
        return ComputeResponsePedFriend(*event, group, ped);
    case 41:
    case 73:
        return ComputeResponseVehicleDamage(*event, group, ped);
    case 54:
        return ComputeResponseLeaderEnteredCar(*event, group, ped);
    case 55:
        return ComputeResponseLeaderExitedCar(*event, group, ped);
    case 57:
        return ComputeResponsLeaderQuitEnteringCar(*event, group, ped);
    case 71:
    case 76:
        return ComputeResponsePlayerCommand(*event, group, ped);
    case 72:
        return ComputeResponseSeenCop(*event, group, ped);
    case 75: { // inline danger response (TERAMATI)
        void* source = vcall<void*>(event, 0x58); // GetSourceEntity
        if (source && isPedEntity(source) &&
            at<uint16>(event, 0xE) == 0x5E1)
            ComputeFleePedResponse(group, static_cast<CPed*>(source),
                                   ped, 0);
        return nullptr;
    }
    case 77:
        return ComputeResponseLeaderEnterExit(*event, group, ped);
    case 90:
        return ComputeResponseNewGangMember(*event, group, ped);
    case 92: // inline in the original; same body as:
        return ComputeLeanOnVehicleResponse(*event, group, ped);
    default:
        return nullptr;
    }
}

CTaskAllocator* GEH::ComputeResponseLeaderEnteredCar(
    const CEvent& event, CPedGroup* group, CPed*) {
    void* lead = leader(group);
    if (!lead)
        return nullptr;
    void* vehicle = ptrAt(&event, 0x18);
    if (!vehicle)
        return nullptr;
    // members sorted: state byte +0x548 == 2 first
    void* sorted[8] = {};
    int32 count = 0;
    for (int32 pass = 0; pass < 2; pass++)
        for (int32 i = 0; i < 7; i++) {
            void* member = members(group)[i];
            if (member && (at<uint8>(member, 0x548) == 2) == (pass == 0))
                sorted[count++] = member;
        }
    int32 memberCount = 0;
    for (int32 i = 0; i < 7; i++)
        if (members(group)[i])
            memberCount++;
    int32 seqId = at<int32>(group, 0x494);
    bool useSeq = at<uint16>(&event, 0xE) == 0x5E9 &&
                  static_cast<uint32>(seqId) < 0x40 &&
                  at<void*>(ext_msTaskSequence,
                            static_cast<std::size_t>(seqId) * 0x70 + 0x20) !=
                      nullptr;
    int32 capacity = at<uint8>(vehicle, 0x5EC);
    int32 assigned = 0;
    for (int32 i = 0; i < 7; i++) {
        void* member = sorted[i];
        if (!member)
            continue;
        if (assigned >= capacity) {
            StackObj task;
            ext_TaskComplexC2(task.p());
            setVtable(task.p(), ext_vtLeaveAnyCar);
            at<int32>(task.p(), 0x18) = 0;
            at<int16>(task.p(), 0x1C) = 1;
            setPrimaryTask(group, member, task.p());
            ext_TaskComplexD2(task.p());
            continue;
        }
        // enter-as-passenger wait flag (TERAMATI computation)
        bool wait = false;
        if (memberCount == 1 && at<int32>(vehicle, 0x734) != 9 &&
            at<int32>(vehicle, 0x738) != 2) {
            void* driver = ptrAt(vehicle, 0x5A8);
            wait = !driver || driver == member ||
                   (!inGroup(group, driver) &&
                    !(at<uint8>(driver, 0x587) & 0x20));
        }
        if (useSeq) {
            StackObj seq;
            ext_SequenceC1(seq.p());
            ext_SequenceAddTask(
                seq.p(), heapTask(0x38, [&](void* t) {
                    ext_EnterCarWaitC1(t, vehicle, lead, wait, 6);
                }));
            ext_SequenceAddTask(
                seq.p(), heapTask(0x28, [&](void* t) {
                    ext_UseSequenceC1(t, seqId);
                }));
            setPrimaryTask(group, member, seq.p());
            ext_SequenceD1(seq.p());
        } else {
            StackObj task;
            ext_EnterCarWaitC1(task.p(), vehicle, lead, wait, 6);
            setPrimaryTask(group, member, task.p());
            if (!(at<uint64>(member, 0x58C) & 0x2000000)) {
                at<uint64>(member, 0x58C) |= 0x2000000;
                StackObj seq;
                ext_SequenceC1(seq.p());
                ext_SequenceAddTask(
                    seq.p(), heapTask(0x78, [&](void* t) {
                        ext_CarDriveC1(t, vehicle, nullptr, true);
                    }));
                // clone of the member's default task, if any
                for (int32 j = 0; j < 8; j++) {
                    uint8* pair = static_cast<uint8*>(defaultPairs(group)) +
                                  j * 0x20;
                    if (at<void*>(pair, 0) == member) {
                        if (void* def = at<void*>(pair, 8))
                            ext_SequenceAddTask(
                                seq.p(), vcall<void*>(def, 0x10));
                        break;
                    }
                }
                setTask(group, member, seq.p(), defaultPairs(group));
                ext_SequenceD1(seq.p());
            }
            ext_EnterCarWaitD1(task.p());
        }
        assigned++;
    }
    if (ext_IsPlayer(lead))
        return nullptr;
    if (at<uint64>(lead, 0x58C) & 0x2000000)
        return nullptr;
    at<uint64>(lead, 0x58C) |= 0x2000000;
    StackObj seq;
    ext_SequenceC1(seq.p());
    ext_SequenceAddTask(seq.p(), heapTask(0x78, [&](void* t) {
                            ext_CarDriveC1(t, vehicle, nullptr, true);
                        }));
    for (int32 j = 0; j < 8; j++) {
        uint8* pair =
            static_cast<uint8*>(defaultPairs(group)) + j * 0x20;
        if (at<void*>(pair, 0) == lead) {
            if (void* def = at<void*>(pair, 8))
                ext_SequenceAddTask(seq.p(), vcall<void*>(def, 0x10));
            break;
        }
    }
    setTask(group, lead, seq.p(), defaultPairs(group));
    ext_SequenceD1(seq.p());
    return nullptr;
}

// Vehicle a member is leaving, via current vehicle or the
// enter-car tasks (types 718/700, vehicle at task+0x18).
static void* leaveVehicle(CPedGroup* group, void* member,
                          bool leaderVehicleOnly) {
    void* vehicle = ptrAt(member, 0x708);
    if (vehicle && (at<uint8>(member, 0x585) & 1) &&
        (!leaderVehicleOnly ||
         vehicle == ptrAt(leader(group), 0x708)))
        return vehicle;
    void* intel = ptrAt(member, 0x538);
    if (void* task = ext_FindTaskByType(intel, 718))
        if (void* v = ptrAt(task, 0x18))
            return v;
    if (void* task = ext_FindTaskByType(intel, 700))
        return ptrAt(task, 0x18);
    return nullptr;
}

CTaskAllocator* GEH::ComputeResponseLeaderExitedCar(
    const CEvent&, CPedGroup* group, CPed*) {
    int32 delayBase = -3500;
    for (int32 i = 0; i < 7; i++, delayBase += 500) {
        void* member = members(group)[i];
        if (!member)
            continue;
        void* vehicle = leaveVehicle(group, member, true);
        if (!vehicle)
            continue;
        uint8 modelType = at<uint8>(ptrAt(vehicle, 0x4A8), 0xDE);
        bool waitKind = static_cast<uint8>(modelType - 15) <= 1;
        void* fx = ptrAt(vehicle, 0x710);
        bool fleeAfter = fx && ext_GetPlayStatus(fx) == 0;
        auto makeLeave = [&](void* t) {
            if (waitKind)
                ext_LeaveCarWaitC1(t, vehicle);
            else
                ext_LeaveCarC1(t, vehicle, 0,
                               delayBase + randScaled(500.0f) + 3750,
                               false, false);
        };
        if (fleeAfter) {
            StackObj seq;
            ext_SequenceC1(seq.p());
            ext_SequenceAddTask(
                seq.p(), heapTask(waitKind ? 0x20 : 0x50, makeLeave));
            ext_SequenceAddTask(seq.p(), heapTask(0x50, [&](void* t) {
                                    ext_SmartFleeC1(
                                        t, vehicle, false, 15.0f,
                                        ext_fleeTime, ext_fleePeriod,
                                        ext_fleeThreshold);
                                }));
            setPrimaryTask(group, member, seq.p());
            ext_SequenceD1(seq.p());
        } else {
            StackObj task;
            makeLeave(task.p());
            setPrimaryTask(group, member, task.p());
            if (waitKind)
                ext_LeaveCarWaitD1(task.p());
            else
                ext_LeaveCarD1(task.p());
        }
    }
    return nullptr;
}

CTaskAllocator* GEH::ComputeResponsLeaderQuitEnteringCar(
    const CEvent&, CPedGroup* group, CPed*) {
    int32 delay = 0;
    for (int32 i = 0; i < 7; i++, delay += 500) {
        void* member = members(group)[i];
        if (!member)
            continue;
        StackObj task;
        void* vehicle = ptrAt(member, 0x708);
        if ((at<uint8>(member, 0x585) & 1) && vehicle) {
            ext_LeaveCarC1(task.p(), vehicle, 0, delay, true, false);
        } else {
            vehicle = leaveVehicle(group, member, false);
            if (!vehicle)
                continue;
            ext_LeaveCarC1(task.p(), vehicle, 0,
                           delay + randScaled(500.0f) + 250, false,
                           false);
        }
        setPrimaryTask(group, member, task.p());
        ext_LeaveCarD1(task.p());
    }
    return nullptr;
}

CTaskAllocator* GEH::ComputeResponseLeaderEnterExit(
    const CEvent&, CPedGroup* group, CPed*) {
    void* lead = leader(group);
    if (!lead)
        return nullptr;
    for (int32 i = 0; i < 7; i++) {
        void* member = members(group)[i];
        if (!member || (at<uint8>(member, 0x585) & 1))
            continue;
        StackObj task;
        ext_WaitAreaCodesC2(task.p(), lead);
        setVtable(task.p(), ext_vtWaitLeader);
        at<uint8>(task.p(), 0x30) = 0;
        at<uint8>(task.p(), 0x40) = 0;
        if (ext_WaitLeaderProcessPed(task.p(), member))
            at<uint64>(member, 0x28) |= 1;
        else
            setPrimaryTask(group, member, task.p());
        ext_WaitAreaCodesD2(task.p());
    }
    return nullptr;
}

CTaskAllocator* GEH::ComputeResponsePedThreat(const CEvent& event,
                                              CPedGroup* group,
                                              CPed* ped) {
    void* threat = ptrAt(&event, 0x18);
    if (!threat || inGroup(group, threat))
        return nullptr;
    switch (responseType(event)) {
    case 1502:
        return killOrFlee(group, threat, ped);
    case 1504:
        ComputeStareResponse(group, static_cast<CPed*>(threat), ped,
                             99999999, 0);
        return nullptr;
    case 1505:
        ComputeFleePedResponse(group, static_cast<CPed*>(threat), ped, 0);
        return nullptr;
    case 1509:
        ComputeHassleThreatResponse(group, static_cast<CPed*>(threat),
                                    ped, true);
        return nullptr;
    case 1510:
        ComputeMemberResponses(event, group, ped);
        return nullptr;
    case 1516:
        return makeDrivebyAllocator(threat);
    case 1517:
        ComputeHassleThreatResponse(group, static_cast<CPed*>(threat),
                                    ped, false);
        return nullptr;
    default:
        return nullptr;
    }
}

CTaskAllocator* GEH::ComputeResponsePedFriend(const CEvent& event,
                                              CPedGroup* group,
                                              CPed* ped) {
    void* pedFriend = ptrAt(&event, 0x18);
    if (!pedFriend)
        return nullptr;
    int16 type = responseType(event);
    if (playerGroupBlocks(group, pedFriend))
        return nullptr;
    if (pedFriend == ptrAt(group, 0) || inGroup(group, pedFriend))
        return nullptr;
    if (type == 1507)
        ComputeGreetResponse(group, static_cast<CPed*>(pedFriend), ped);
    else if (type == 1506)
        ComputeDoDealResponse(group, static_cast<CPed*>(pedFriend), ped);
    return nullptr;
}

CTaskAllocator* GEH::ComputeResponseSeenCop(const CEvent& event,
                                            CPedGroup* group, CPed* ped) {
    void* cop = ptrAt(&event, 0x18);
    switch (responseType(event)) {
    case 1515:
        ComputeHandSignalResponse(group, static_cast<CPed*>(cop), ped);
        return nullptr;
    case 1505:
        ComputeFleePedResponse(group, static_cast<CPed*>(cop), ped, 0);
        return nullptr;
    case 1502:
        return killOrFlee(group, cop, ped);
    default:
        return nullptr;
    }
}

// Shared Damage/GunAimedAt pre-check: a non-melee leader who
// is not friendly with a player threat forces response 1502
// (written into the const event, TERAMATI).
static void forceKillResponseIfPlayerThreat(const CEvent& event,
                                            CPedGroup* group,
                                            void* threat) {
    if (groupFlag(group) || !ext_IsPlayer(threat))
        return;
    void* lead = leader(group);
    if (!lead || weaponMelee(lead))
        return;
    if (ext_IsFriendlyWith(ptrAt(lead, 0x538), threat))
        return;
    at<int16>(const_cast<CEvent*>(&event), 0xE) = 1502;
}

CTaskAllocator* GEH::ComputeResponseDamage(const CEvent& event,
                                           CPedGroup* group, CPed* ped) {
    void* threat = ptrAt(&event, 0x18);
    if (!threat || !isPedEntity(threat))
        return nullptr;
    int16 type = responseType(event); // read before the write
    forceKillResponseIfPlayerThreat(event, group, threat);
    switch (type) { // quirk: pre-write value
    case 1502:
        return killOrFlee(group, threat, ped);
    case 1503:
        ComputeKillPlayerBasicResponse(
            group, static_cast<CPed*>(threat), ped, 0);
        return nullptr;
    case 1505:
        ComputeFleePedResponse(group, static_cast<CPed*>(threat), ped, 0);
        return nullptr;
    case 1510:
        ComputeMemberResponses(event, group, ped);
        return nullptr;
    default:
        return nullptr;
    }
}

CTaskAllocator* GEH::ComputeResponseSexyPed(const CEvent& event,
                                            CPedGroup* group, CPed* ped) {
    void* sexy = ptrAt(&event, 0x18);
    if (!sexy || inGroup(group, sexy))
        return nullptr;
    int16 type = responseType(event);
    if (playerGroupBlocks(group, sexy))
        return nullptr;
    if (type == 1508)
        ComputeHassleSexyPedResponse(group, static_cast<CPed*>(sexy),
                                     ped);
    else if (type == 1504)
        ComputeStareResponse(group, static_cast<CPed*>(sexy), ped,
                             randScaled(2000.0f) + 3000, 1000);
    return nullptr;
}

CTaskAllocator* GEH::ComputeResponseGunAimedAt(const CEvent& event,
                                               CPedGroup* group,
                                               CPed* ped) {
    void* threat = vcall<void*>(&event, 0x58); // GetSourceEntity
    if (!threat || !isPedEntity(threat))
        return nullptr;
    forceKillResponseIfPlayerThreat(event, group, threat);
    switch (responseType(event)) { // re-read after the write
    case 1502:
        return killOrFlee(group, threat, ped);
    case 1505:
        ComputeFleePedResponse(group, static_cast<CPed*>(threat), ped, 0);
        return nullptr;
    case 1510:
        ComputeMemberResponses(event, group, ped);
        return nullptr;
    default:
        return nullptr;
    }
}

CTaskAllocator* GEH::ComputeResponseShotFired(const CEvent& event,
                                              CPedGroup* group,
                                              CPed* ped) {
    void* threat = ptrAt(&event, 0x18);
    if (!threat || !isPedEntity(threat))
        return nullptr;
    switch (responseType(event)) {
    case 1502:
        return killOrFlee(group, threat, ped);
    case 1505:
        ComputeFleePedResponse(group, static_cast<CPed*>(threat), ped, 0);
        return nullptr;
    case 1510:
        ComputeMemberResponses(event, group, ped);
        return nullptr;
    default:
        return nullptr;
    }
}

CTaskAllocator* GEH::ComputeResponseDraggedOutCar(const CEvent& event,
                                                  CPedGroup* group,
                                                  CPed* ped) {
    void* threat = ptrAt(&event, 0x18);
    if (!threat || !isPedEntity(threat))
        return nullptr;
    switch (responseType(event)) {
    case 1502:
        if (ped && ext_IsPlayer(threat) &&
            ext_Respects(ptrAt(ped, 0x538), threat) && !groupFlag(group)) {
            ComputeFleePedResponse(group, static_cast<CPed*>(threat),
                                   ped, 0);
            return nullptr;
        }
        return killOrFlee(group, threat, ped);
    case 1505:
        ComputeFleePedResponse(group, static_cast<CPed*>(threat), ped, 0);
        return nullptr;
    case 1510:
        ComputeMemberResponses(event, group, ped);
        return nullptr;
    case 1511:
        return ComputeResponseLeaderExitedCar(event, group, ped);
    default:
        return nullptr;
    }
}

CTaskAllocator* GEH::ComputeResponseVehicleDamage(const CEvent& event,
                                                  CPedGroup* group,
                                                  CPed* ped) {
    void* threat = ptrAt(&event, 0x20);
    if (!threat || !isPedEntity(threat))
        return nullptr;
    switch (responseType(event)) {
    case 1502:
        return killOrFlee(group, threat, ped);
    case 1503:
        ComputeKillPlayerBasicResponse(
            group, static_cast<CPed*>(threat), ped, 0);
        return nullptr;
    case 1505:
        ComputeFleePedResponse(group, static_cast<CPed*>(threat), ped, 0);
        return nullptr;
    case 1510:
        ComputeMemberResponses(event, group, ped);
        return nullptr;
    case 1516:
        return makeDrivebyAllocator(threat);
    default:
        return nullptr;
    }
}

CTaskAllocator* GEH::ComputeResponseNewGangMember(const CEvent& event,
                                                  CPedGroup* group,
                                                  CPed*) {
    void* newPed = ptrAt(&event, 0x10);
    if (!newPed || !inGroup(group, newPed))
        return nullptr;
    StackObj seq;
    ext_SequenceC1(seq.p());
    ext_SequenceAddTask(seq.p(), heapTask(0x20, [](void* t) {
                            ext_TaskComplexC2(t);
                            setVtable(t, ext_vtLeaveAnyCar);
                            at<int32>(t, 0x18) = 0;
                            at<int16>(t, 0x1C) = 0x100;
                        }));
    ext_SequenceAddTask(seq.p(), heapTask(0x20, [](void* t) {
                            ext_GangJoinRespondC1(t, 1);
                        }));
    if (leader(group) == ext_FindPlayerPed(0)) {
        void* player = ext_FindPlayerPed(0);
        const float* pos = posOf(player);
        ext_SequenceAddTask(seq.p(), heapTask(0x38, [&](void* t) {
                                ext_GoToPointC1(t, 6, pos, 3.0f, true,
                                                false);
                            }));
    }
    setPrimaryTask(group, newPed, seq.p());
    ext_SequenceD1(seq.p());
    return nullptr;
}

CTaskAllocator* GEH::ComputeResponsePlayerCommand(const CEvent& event,
                                                  CPedGroup* group,
                                                  CPed* ped) {
    int32 command = at<int32>(&event, 0x14);
    if (command == 2) {
        ComputeResponseGather(event, group, ped);
        return nullptr;
    }
    if (command != 0)
        return nullptr;
    void* target = ptrAt(&event, 0x18);
    if (!target)
        return nullptr;
    // find target's group id among the 8 active groups;
    // quirks: group 7 and members[0] of group 0 yield -1
    int32 groupId = -1;
    for (int32 i = 0; i < 8; i++) {
        if (!at<uint8>(ext_msActiveGroups, i))
            continue;
        char* g = ext_msGroups + i * 0x4A0;
        for (int32 j = 0; j < 8; j++) {
            if (at<void*>(g, 0x18 + j * 8) == target) {
                groupId = (i == 7 || (i == 0 && j == 0)) ? -1 : i;
                i = 8;
                break;
            }
        }
    }
    void* alloc = ext_AllocatorNew(0x30);
    ext_PlayerCommandAttackC1(alloc, target, groupId,
                              at<int32>(target, 0x720));
    return static_cast<CTaskAllocator*>(alloc);
}

CTaskAllocator* GEH::ComputeResponseDanger(const CEvent& event,
                                           CPedGroup* group, CPed* ped) {
    void* source = vcall<void*>(&event, 0x58); // GetSourceEntity
    if (source && isPedEntity(source) && at<uint16>(&event, 0xE) == 0x5E1)
        ComputeFleePedResponse(group, static_cast<CPed*>(source), ped, 0);
    return nullptr;
}

CTaskAllocator* GEH::ComputeLeanOnVehicleResponse(const CEvent& event,
                                                  CPedGroup* group,
                                                  CPed*) {
    void* lead = leader(group);
    if (!lead)
        return nullptr;
    StackObj task;
    ext_GoToVehicleAndLeanC1(task.p(), ptrAt(&event, 0x10),
                             at<int32>(&event, 0x18));
    setPrimaryTask(group, lead, task.p());
    ext_GoToVehicleAndLeanD1(task.p());
    return nullptr;
}

CTaskAllocator* GEH::ComputeKillThreatsBasicResponse(CPedGroup* group,
                                                     CPed* threat,
                                                     CPed* ped, uint8) {
    if (IsKillTaskAppropriate(group, threat))
        return makeKillAllocator(group, threat);
    ComputeFleePedResponse(group, threat, ped, 0);
    return nullptr;
}

// Distance gate shared by Flee/Stare/Hassle: threat must be
// within limitSq of the leader (TERAMATI fmadd order).
static bool leaderWithin(CPedGroup* group, const void* threat,
                         float limitSq) {
    if (!threat)
        return false;
    void* lead = leader(group);
    if (!lead)
        return false;
    return !(distSq(threat, lead) > limitSq);
}

CTaskAllocator* GEH::ComputeFleePedResponse(CPedGroup* group, CPed* threat,
                                            CPed*, uint8) {
    if (!leaderWithin(group, threat, 64.0f))
        return nullptr;
    for (int32 i = 0; i < 8; i++) {
        void* member = members(group)[i];
        if (!member)
            continue;
        std::rand(); // quirk: result discarded
        StackObj task;
        ext_SmartFleeC1(task.p(), threat, false, 60.0f, 10000,
                        ext_fleePeriod, ext_fleeThreshold);
        setPrimaryTask(group, member, task.p());
        ext_SmartFleeD1(task.p());
    }
    return nullptr;
}

CTaskAllocator* GEH::ComputeStareResponse(CPedGroup* group, CPed* threat,
                                          CPed*, int32 baseTime,
                                          int32 varTime) {
    if (!leaderWithin(group, threat, 64.0f))
        return nullptr;
    for (int32 i = 0; i < 8; i++) {
        void* member = members(group)[i];
        if (!member)
            continue;
        int32 time = baseTime - varTime +
                     randScaled(static_cast<float>(varTime * 2));
        StackObj task;
        ext_StareAtPedC1(task.p(), group, threat, time);
        setPrimaryTask(group, member, task.p());
        ext_StareAtPedD1(task.p());
    }
    return nullptr;
}

CTaskAllocator* GEH::ComputeHassleThreatResponse(CPedGroup* group,
                                                 CPed* threat, CPed*,
                                                 bool flag) {
    if (!leaderWithin(group, threat, 144.0f))
        return nullptr;
    void* vehicle = ptrAt(threat, 0x708);
    if ((at<uint8>(threat, 0x585) & 1) && vehicle &&
        at<int32>(vehicle, 0x738) == 0) {
        if (flag)
            return nullptr;
        for (int32 i = 0; i < 8; i++) {
            void* member = members(group)[i];
            if (!member)
                continue;
            if (ext_GetSpareHasslePosId(ptrAt(threat, 0x708)) == -1)
                continue;
            StackObj task;
            ext_HassleVehicleC1(task.p(), ptrAt(threat, 0x708), -1,
                                static_cast<uint8>(flag), 0.25f, 0.65f);
            setPrimaryTask(group, member, task.p());
            ext_HassleVehicleD1(task.p());
        }
        return nullptr;
    }
    for (int32 i = 0; i < 8; i++) {
        void* member = members(group)[i];
        if (!member)
            continue;
        StackObj task;
        ext_HasslePedC1(task.p(), threat, flag ? 2 : 1, 12000, 20000);
        setPrimaryTask(group, member, task.p());
        ext_HasslePedD1(task.p());
    }
    return nullptr;
}

CTaskAllocator* GEH::ComputeMemberResponses(const CEvent& event,
                                            CPedGroup* group, CPed*) {
    void* clone = vcall<void*>(&event, 0x28); // Clone
    for (int32 i = 0; i < 8; i++) {
        void* member = members(group)[i];
        if (!member || !ext_IsAlive(member))
            continue;
        if (vcall<bool>(clone, 0x50)) { // HasEditableResponse
            at<int16>(clone, 0xE) = 200;
            ext_ComputeResponseTaskType(clone, member, true);
        }
        void* task = ext_ComputeEventResponseTask(member, clone);
        if (!task)
            continue;
        setPrimaryTask(group, member, task);
        deleteObj(task);
    }
    deleteObj(clone);
    return nullptr;
}

CTaskAllocator* GEH::ComputeDrivebyResponse(CPedGroup*, CPed* threat,
                                            CPed*) {
    return makeDrivebyAllocator(threat);
}

// Partner (deal/greet) shared gate + nearest member choice.
static void* partnerGate(CPedGroup* group, CPed* pedFriend,
                         float& best) {
    if (!pedFriend)
        return nullptr;
    void* intel = ptrAt(pedFriend, 0x538);
    if (!ext_FindActiveTaskByType(static_cast<uint8*>(intel) + 8, 912))
        return nullptr;
    void* lead = leader(group);
    if (!lead || at<int32>(lead, 0x550) != 1)
        return nullptr;
    if (static_cast<uint32>(at<int32>(pedFriend, 0x720)) < 2)
        return nullptr;
    void* nearest = nearestMember(group, pedFriend, best);
    if (!nearest || best < 16.0f || best > 100.0f)
        return nullptr;
    return nearest;
}

// CEventCreatePartnerTask on the stack + LookAt loop +
// group partner store, shared by DoDeal/Greet. The event
// buffer layout (TERAMATI): +0x10 int32, +0x18 partner ped,
// +0x20 uint8 0, +0x24 int32 0; a head pointer to the +0x18
// field is kept beside it for CleanUpOldReference.
static void partnerEventAndLookAt(CPedGroup* group, CPed* pedFriend,
                                  void* partner, const char* name,
                                  int32 eventField) {
    void* head = nullptr;
    StackObj event;
    ext_EventC2(event.p());
    setVtable(event.p(), ext_vtCreatePartnerTask);
    at<int32>(event.p(), 0x10) = eventField;
    at<void*>(event.p(), 0x18) = partner;
    at<uint8>(event.p(), 0x20) = 0;
    at<int32>(event.p(), 0x24) = 0;
    head = static_cast<uint8*>(event.p()) + 0x18;
    ext_RegisterReference(partner, head);
    ext_EventGroupAdd(static_cast<uint8*>(ptrAt(pedFriend, 0x538)) + 0xC8,
                      event.p(), false);
    for (int32 i = 0; i < 8; i++) {
        void* member = members(group)[i];
        if (!member || member == partner)
            continue;
        int32 time = randScaled(3000.0f) + 3000;
        ext_LookAt(ext_ikChainMan, name, member, partner, time, 5,
                   nullptr, 1, 0.25f, 500, 3, 0);
    }
    at<void*>(group, 0) = pedFriend;
    setVtable(event.p(), ext_vtCreatePartnerTask);
    if (void* ref = at<void*>(event.p(), 0x18))
        ext_CleanUpOldReference(ref, head);
    ext_EventD2(event.p());
}

CTaskAllocator* GEH::ComputeDoDealResponse(CPedGroup* group,
                                           CPed* pedFriend, CPed*) {
    float best;
    void* partner = partnerGate(group, pedFriend, best);
    if (!partner)
        return nullptr;
    StackObj task;
    ext_PartnerDealC1(task.p(), "CompDoDealResp", pedFriend, 1, 0.0f,
                      0.0f, 0.0f, 0.0f);
    setPrimaryTask(group, partner, task.p());
    partnerEventAndLookAt(group, pedFriend, partner, "CompDoDealResp", 0);
    ext_PartnerDealD1(task.p());
    return nullptr;
}

CTaskAllocator* GEH::ComputeGreetResponse(CPedGroup* group,
                                          CPed* pedFriend, CPed*) {
    float best;
    void* partner = partnerGate(group, pedFriend, best);
    if (!partner)
        return nullptr;
    int32 greetType = randScaled(6.0f);
    StackObj task;
    ext_PartnerGreetC1(task.p(), "CompGreetResp", pedFriend, 1, 0.0f,
                       greetType, 0.0f, 0.0f, 0.0f);
    setPrimaryTask(group, partner, task.p());
    partnerEventAndLookAt(group, pedFriend, partner, "CompGreetResp",
                          greetType + 1);
    ext_PartnerGreetD1(task.p());
    return nullptr;
}

CTaskAllocator* GEH::ComputeHandSignalResponse(CPedGroup* group,
                                               CPed* ped, CPed*) {
    if (!ped)
        return nullptr;
    for (int32 i = 0; i < 8; i++) {
        void* member = members(group)[i];
        if (!member || ext_IsPlayer(member))
            continue;
        StackObj task;
        ext_SignalAtPedC1(task.p(), ped, -1, 0);
        setPrimaryTask(group, member, task.p());
        ext_SignalAtPedD1(task.p());
    }
    return nullptr;
}

CTaskAllocator* GEH::ComputeHassleSexyPedResponse(CPedGroup* group,
                                                  CPed* sexy, CPed*) {
    if (!sexy)
        return nullptr;
    for (int32 i = 0; i < 7; i++) {
        if (randScaled(100.0f) < 76)
            continue;
        void* member = members(group)[i];
        if (!member)
            continue;
        StackObj task;
        ext_HasslePedC1(task.p(), sexy, 0, 8000, 12000);
        setPrimaryTask(group, member, task.p());
        ext_HasslePedD1(task.p());
    }
    return nullptr;
}

CTaskAllocator* GEH::ComputeKillPlayerBasicResponse(CPedGroup* group,
                                                    CPed* threat, CPed* ped,
                                                    uint8) {
    if (!threat)
        return nullptr;
    if (!IsKillTaskAppropriate(group, threat)) {
        ComputeFleePedResponse(group, threat, ped, 0);
        return nullptr;
    }
    for (int32 i = 0; i < 8; i++) {
        void* member = members(group)[i];
        if (!member)
            continue;
        StackObj task;
        ext_KillPedOnFootC1(task.p(), threat, -1, 0, 0, 0, 1);
        setPrimaryTask(group, member, task.p());
        ext_KillPedOnFootD1(task.p());
    }
    return nullptr;
}

CTaskAllocator* GEH::ComputeResponseGather(const CEvent&, CPedGroup* group,
                                           CPed* ped) {
    // CTaskComplexSeekEntity<Standard> built field by field
    // (TERAMATI): entity +0x18, int32 50000 +0x20, int32 1000
    // +0x24, floats {7.5,2,0,2} +0x28, zeroed +0x38/+0x44
    // sub-objects, calculator vtable +0x50, int32 6 +0x58,
    // byte +0x5C low nibble = 3.
    for (int32 i = 0; i < 7; i++) {
        void* member = members(group)[i];
        if (!member)
            continue;
        StackObj task;
        ext_TaskComplexC2(task.p());
        setVtable(task.p(), ext_vtSeekEntity);
        at<void*>(task.p(), 0x18) = ped;
        at<int32>(task.p(), 0x20) = 50000;
        at<int32>(task.p(), 0x24) = 1000;
        const float floats[4] = {7.5f, 2.0f, 0.0f, 2.0f};
        std::memcpy(static_cast<uint8*>(task.p()) + 0x28, floats, 16);
        std::memset(static_cast<uint8*>(task.p()) + 0x38, 0, 0x18);
        setVtable(static_cast<uint8*>(task.p()) + 0x50,
                  ext_vtSeekCalculator);
        at<int32>(task.p(), 0x58) = 6;
        uint8& flags = at<uint8>(task.p(), 0x5C);
        flags = static_cast<uint8>((flags & 0xF0) | 3);
        if (ped)
            ext_RegisterReference(ped,
                                  static_cast<uint8*>(task.p()) + 0x18);
        setPrimaryTask(group, member, task.p());
        setVtable(task.p(), ext_vtSeekEntity);
        if (void* ref = at<void*>(task.p(), 0x18))
            ext_CleanUpOldReference(
                ref, static_cast<uint8*>(task.p()) + 0x18);
        ext_TaskComplexD2(task.p());
    }
    return nullptr;
}

bool GEH::IsKillTaskAppropriate(CPedGroup* group, CPed* threat) {
    if (at<uint8>(group, 0x498) == 1)
        return true;
    if (weaponMelee(threat))
        return true;
    for (int32 i = 0; i < 8; i++) {
        void* member = members(group)[i];
        if (member && !weaponMelee(member))
            return true;
    }
    return false;
}

CTaskAllocator* GEH::ComputeWalkAlongsideResponse(CPedGroup* group,
                                                  CPed* ped, CPed*) {
    if (!ped)
        return nullptr;
    float best;
    void* nearest = nearestMember(group, ped, best);
    if (!nearest)
        return nullptr;
    StackObj task;
    ext_WalkAlongsideC1(task.p(), ped, 10.0f);
    setPrimaryTask(group, nearest, task.p());
    at<void*>(group, 0) = ped;
    ext_WalkAlongsideD1(task.p());
    return nullptr;
}
