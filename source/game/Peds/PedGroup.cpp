// CPedGroup reimplementation from the arm64 disassembly of
// the locked target build. Status: reversed, NOT verified
// on device. Claims TERAMATI unless marked INFERENSI /
// BELUM TERBUKTI. Externals are asm-label free functions /
// variables carrying the original mangled name; the
// already-reversed ones are CPedGroupMembership,
// CPedGroupIntelligence, CPed::IsAlive/Say/
// PositionAnyPedOutOfCollision, CPedIntelligence::
// FindTaskByType/IsInACarOrEnteringOne,
// CCarEnterExit::ComputeTargetDoorToExit and
// CEvent::operator new. Not yet reversed: CFormation::*,
// CPedList::*, CEventPlayerCommandToGroup ctor,
// CEventGroupEvent ctor/dtor, CTaskSimpleGoToPoint
// ctor/dtor, CTaskSimpleCarSetPedOut ctor/ProcessPed/dtor,
// CTaskSimple ctor/dtor, the CEventPlayerCommandToGroup-
// Attack / CTaskSimpleNone vtables and
// CTaskComplexFollowLeaderInFormation::ms_offsets.
//
// Raw field offsets (TERAMATI): CPed matrix +0x18 (pos at
// matrix+0x30, else inline pos +0x8), m_pPedIntelligence
// +0x538, CharCreatedBy byte +0x548, flags byte +0x585
// bit0 (INFERENSI bInVehicle), weapon-type int +0x720
// (exact field BELUM TERBUKTI), vehicle ptr +0x708;
// CPedIntelligence task ptrs +0x8/+0x10/+0x18 (which is
// main/secondary BELUM TERBUKTI); CEventGroupEvent m_pEvent
// +0x18; task-from-FindTaskByType vehicle ptr +0x18;
// CTaskSimpleCarSetPedOut byte +0x1D (name BELUM
// TERBUKTI). Virtual slots (TERAMATI offsets, names
// INFERENSI): ped +0x78 teleport-to-pos(x,y,z,int),
// event +0x10 GetEventType, task +0x38
// MakeAbortable(ped,int,event*).
//
// Quirks kept: dtor flushes intelligence before membership
// (Flush() does the opposite and also zeroes
// m_iGroupCreatedBy; dtor does not); Teleport aborts the
// follower pass entirely when the current group event's
// type is 0x4D, and only ejects followers from cars when
// the leader is NOT in a vehicle; FindDistanceToNearest-
// Member overwrites *out for every non-null follower, so
// it ends up naming the LAST follower, not the nearest;
// GetClosestGroupPed compares squared distances against
// 1e8 and writes the squared best to *out;
// PlayerGaveCommand_Gather constructs a CTaskSimpleNone
// temp that is never used (the compiler even leaves it in
// x0 for SetTask, whose body never reads `this`).

#include "PedGroup.h"

#include "../Core/Vector.h"

#include <cmath>
#include <cstddef>
#include <initializer_list>

#define EXT(ret, name, mangled, args) \
    extern ret name args __asm__(mangled)
#define EXTV(type, name, mangled) extern type name __asm__(mangled)

// Already reversed:
EXT(bool, ext_IsAlive, "_ZNK4CPed7IsAliveEv", (const void*));
EXT(void, ext_Say, "_ZN4CPed3SayEtjfhhh",
    (void*, uint16, uint32, float, uint8, uint8, uint8));
EXT(void, ext_PositionAnyPedOutOfCollision,
    "_ZN4CPed28PositionAnyPedOutOfCollisionEv", (void*));
EXT(void*, ext_FindTaskByType,
    "_ZNK16CPedIntelligence14FindTaskByTypeEi",
    (const void*, int32));
EXT(bool, ext_IsInACarOrEnteringOne,
    "_ZN16CPedIntelligence21IsInACarOrEnteringOneEv", (void*));
EXT(int32, ext_ComputeTargetDoorToExit,
    "_ZN13CCarEnterExit23ComputeTargetDoorToExitERK8CVehicleRK4CPed",
    (const void*, const void*));
EXT(void*, ext_EventNew, "_ZN6CEventnwEm", (std::size_t));
// Not yet reversed:
EXT(bool, ext_ReturnDestinationForPed,
    "_ZN10CFormation23ReturnDestinationForPedEP4CPedR7CVector",
    (void*, CVector&));
EXT(void, ext_GenerateGatherAroundCar,
    "_ZN10CFormation36GenerateGatherDestinations_AroundCarEP8CPedListP8CVehicle",
    (void*, void*));
EXT(void, ext_GenerateGatherDestinations,
    "_ZN10CFormation26GenerateGatherDestinationsEP8CPedListP4CPed",
    (void*, void*));
EXT(void, ext_DistributeDestinations,
    "_ZN10CFormation22DistributeDestinationsEP8CPedList", (void*));
EXT(void, ext_PedListEmpty, "_ZN8CPedList5EmptyEv", (void*));
EXT(void, ext_BuildListFromGroup,
    "_ZN8CPedList36BuildListFromGroup_NotInCar_NoLeaderEP19CPedGroupMembership",
    (void*, void*));
EXT(void, ext_PlayerCommandToGroupCtor,
    "_ZN26CEventPlayerCommandToGroupC2EiP4CPed",
    (void*, int32, void*));
EXT(void, ext_EventGroupEventCtor,
    "_ZN16CEventGroupEventC1EP4CPedP6CEvent",
    (void*, void*, void*));
EXT(void, ext_EventGroupEventDtor,
    "_ZN16CEventGroupEventD1Ev", (void*));
EXT(void, ext_GoToPointCtor,
    "_ZN20CTaskSimpleGoToPointC1EiRK7CVectorfbb",
    (void*, int32, const CVector&, float, bool, bool));
EXT(void, ext_GoToPointDtor, "_ZN20CTaskSimpleGoToPointD1Ev",
    (void*));
EXT(void, ext_CarSetPedOutCtor,
    "_ZN23CTaskSimpleCarSetPedOutC1EP8CVehicleib",
    (void*, void*, int32, bool));
EXT(void, ext_CarSetPedOutProcessPed,
    "_ZN23CTaskSimpleCarSetPedOut10ProcessPedEP4CPed",
    (void*, void*));
EXT(void, ext_CarSetPedOutDtor,
    "_ZN23CTaskSimpleCarSetPedOutD1Ev", (void*));
EXT(void, ext_TaskSimpleCtor, "_ZN11CTaskSimpleC2Ev", (void*));
EXT(void, ext_TaskSimpleDtor, "_ZN11CTaskSimpleD2Ev", (void*));

// Sized to the proven minimum vtable extent: offset-to-top
// (+0x00), RTTI pointer (+0x08) and the first virtual slot at
// the +0x10 address point this file installs as vptr. The full
// vtable sizes are BELUM TERBUKTI here; extern-only either way.
EXTV(char, ext_AttackVtable[0x18],
     "_ZTV32CEventPlayerCommandToGroupAttack");
EXTV(char, ext_NoneVtable[0x18], "_ZTV15CTaskSimpleNone");
// CVector2D[7] formation offsets, stride 8 bytes (TERAMATI).
extern float ext_msOffsets[]
    __asm__("_ZN35CTaskComplexFollowLeaderInFormation10ms_offsetsE");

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

// CPlaceable::GetPosition inlined: matrix ? matrix+0x30
// : inline pos at +0x8.
const float* pedPos(const void* ped) {
    const void* matrix = at<const void*>(ped, 0x18);
    return matrix ? &at<const float>(matrix, 0x30)
                  : &at<const float>(ped, 0x8);
}

float distSq(const float* a, const float* b) {
    const float dx = a[0] - b[0];
    const float dy = a[1] - b[1];
    const float dz = a[2] - b[2];
    return dx * dx + dy * dy + dz * dz;
}

void vcallTeleport(void* ped, float x, float y, float z) {
    void** vtable = at<void**>(ped, 0);
    auto fn = reinterpret_cast<void (*)(void*, float, float,
                                        float, int32)>(
        vtable[0x78 / sizeof(void*)]);
    fn(ped, x, y, z, 0);
}

} // namespace

CPedGroup::CPedGroup()
    : m_lastPedRespondedTo(nullptr), m_followLeader(true),
      m_iGroupCreatedBy(0) {
    m_membership.m_pPedGroup = this;
    m_intelligence.m_pPedGroup = this;
}

CPedGroup::~CPedGroup() {
    m_intelligence.Flush();
    m_membership.Flush();
}

void CPedGroup::Process() {
    m_membership.Process();
    m_intelligence.Process();
}

void CPedGroup::Flush() {
    m_membership.Flush();
    m_intelligence.Flush();
    m_iGroupCreatedBy = 0;
}

void CPedGroup::RemoveAllFollowers() {
    m_membership.RemoveAllFollowers(false);
}

void CPedGroup::Teleport(const CVector& dest) {
    CPed* leader = m_membership.m_pMembers[7];
    if (leader && ext_IsAlive(leader))
        vcallTeleport(leader, dest.x, dest.y, dest.z);

    if (m_intelligence.m_pCurrentEvent) {
        void* event = at<void*>(m_intelligence.m_pCurrentEvent,
                                0x18);
        void** vtable = at<void**>(event, 0);
        auto getType = reinterpret_cast<int32 (*)(void*)>(
            vtable[0x10 / sizeof(void*)]);
        if (getType(event) == 0x4D)
            return;
    }

    // Eject followers from cars, only when the leader is
    // not in a vehicle (flags byte +0x585 bit0).
    if (leader && !(at<uint8>(leader, 0x585) & 1)) {
        for (int32 i = 0; i < 7; i++) {
            CPed* ped = m_membership.m_pMembers[i];
            if (!ped || !(at<uint8>(ped, 0x585) & 1) ||
                at<uint8>(ped, 0x548) == 2 || !ext_IsAlive(ped))
                continue;
            void* vehicle = at<void*>(ped, 0x708);
            const int32 door =
                ext_ComputeTargetDoorToExit(vehicle, ped);
            alignas(8) char task[0x30];
            ext_CarSetPedOutCtor(task, vehicle, door, false);
            at<uint8>(task, 0x1D) = 1;
            ext_CarSetPedOutProcessPed(task, ped);
            ext_CarSetPedOutDtor(task);
        }
    }

    for (int32 i = 0; i < 7; i++) {
        CPed* ped = m_membership.m_pMembers[i];
        if (!ped || !ext_IsAlive(ped))
            continue;
        vcallTeleport(ped, ext_msOffsets[i * 2] + dest.x,
                      ext_msOffsets[i * 2 + 1] + dest.y,
                      dest.z + 0.0f);
        ext_PositionAnyPedOutOfCollision(ped);
        void* intelligence = at<void*>(ped, 0x538);
        void* task = at<void*>(intelligence, 0x8);
        if (!task) {
            if (!at<void*>(intelligence, 0x10) &&
                !at<void*>(intelligence, 0x18))
                continue;
            task = at<void*>(intelligence, 0x10);
            if (!task)
                task = at<void*>(intelligence, 0x18);
        }
        void** vtable = at<void**>(task, 0);
        auto makeAbortable =
            reinterpret_cast<void (*)(void*, void*, int32,
                                      void*)>(
                vtable[0x38 / sizeof(void*)]);
        makeAbortable(task, ped, 0, nullptr);
    }
}

void CPedGroup::PlayerGaveCommand_Attack(CPed* player,
                                         CPed* target) {
    void* event = ext_EventNew(0x20);
    ext_PlayerCommandToGroupCtor(event, 0, target);
    at<void*>(event, 0) = ext_AttackVtable + 0x10;
    alignas(8) char groupEvent[0x20];
    ext_EventGroupEventCtor(groupEvent, player, event);
    const bool added =
        m_intelligence.AddEvent(*reinterpret_cast<CEvent*>(
            groupEvent));
    if (target && added) {
        const int32 weapon = at<int32>(target, 0x720);
        if (weapon != 8) {
            const uint16 sayId =
                static_cast<uint32>(weapon - 7) <= 9 ? 0x93
                                                     : 0x94;
            ext_Say(player, sayId, 0, 1.0f, 0, 0, 0);
        }
    }
    ext_EventGroupEventDtor(groupEvent);
}

void CPedGroup::PlayerGaveCommand_Gather(CPed* player) {
    alignas(8) char list[0x148]; // CPedList, size TERAMATI
    ext_PedListEmpty(list);
    ext_BuildListFromGroup(list, &m_membership);
    void* intelligence = at<void*>(player, 0x538);
    void* vehicle = at<void*>(player, 0x708);
    if (ext_IsInACarOrEnteringOne(intelligence) && vehicle)
        ext_GenerateGatherAroundCar(list, vehicle);
    else
        ext_GenerateGatherDestinations(list, player);
    ext_DistributeDestinations(list);

    const int32 count = at<int32>(list, 0);
    for (int32 i = 0; i < count; i++) {
        CPed* ped = at<CPed*>(list, 0x8 + i * sizeof(void*));
        CVector dest;
        if (!ext_ReturnDestinationForPed(ped, dest))
            continue;
        alignas(8) char task[0x38];
        ext_GoToPointCtor(task, 7, dest, 2.0f, true, false);
        // Unused CTaskSimpleNone temp (quirk, see header).
        alignas(8) char noneTask[0x10];
        ext_TaskSimpleCtor(noneTask);
        at<void*>(noneTask, 0) = ext_NoneVtable + 0x10;
        m_intelligence.SetTask(
            ped, *reinterpret_cast<const CTask*>(task),
            m_intelligence.m_pedTaskPairs, -1, false);
        ext_TaskSimpleDtor(noneTask);
        ext_GoToPointDtor(task);
    }
}

CPed* CPedGroup::GetClosestGroupPed(CPed* ped, float* outDistSq) {
    float best = 100000000.0f; // 1e8, .rodata TERAMATI
    CPed* closest = nullptr;
    for (int32 i = 0; i < 8; i++) {
        CPed* member = m_membership.m_pMembers[i];
        if (!member || member == ped)
            continue;
        const float d = distSq(pedPos(ped), pedPos(member));
        if (d < best) {
            best = d;
            closest = member;
        }
        // Original: fminnm keeps best NaN-free; d<best
        // above already excludes NaN d.
    }
    if (outDistSq)
        *outDistSq = best;
    return closest;
}

bool CPedGroup::IsAnyoneUsingCar(const CVehicle& vehicle) const {
    for (int32 i = 0; i < 8; i++) {
        const CPed* ped = m_membership.m_pMembers[i];
        if (!ped)
            continue;
        const void* pedVehicle = at<const void*>(ped, 0x708);
        if (pedVehicle == &vehicle &&
            (at<uint64>(ped, 0x584) >> 8) & 1)
            return true;
        const void* intelligence = at<const void*>(ped, 0x538);
        for (int32 type : {0x2BD, 0x2BC}) {
            const void* task =
                ext_FindTaskByType(intelligence, type);
            if (task &&
                at<const void*>(task, 0x18) == &vehicle)
                return true;
        }
    }
    return false;
}

float CPedGroup::FindDistanceToFurthestMember() {
    const CPed* leader = m_membership.m_pMembers[7];
    if (!leader)
        return 0.0f;
    float furthest = 0.0f;
    for (int32 i = 0; i < 7; i++) {
        const CPed* member = m_membership.m_pMembers[i];
        if (!member)
            continue;
        const float d =
            std::sqrt(distSq(pedPos(member), pedPos(leader)));
        if (d > furthest)
            furthest = d;
    }
    return furthest;
}

float CPedGroup::FindDistanceToNearestMember(CPed** outPed) {
    const CPed* leader = m_membership.m_pMembers[7];
    if (!leader)
        return 10000000000.0f; // 1e10, .rodata TERAMATI
    float nearest = 10000000000.0f;
    for (int32 i = 0; i < 7; i++) {
        CPed* member = m_membership.m_pMembers[i];
        if (!member)
            continue;
        const float d =
            std::sqrt(distSq(pedPos(member), pedPos(leader)));
        if (d < nearest)
            nearest = d;
        if (outPed)
            *outPed = member; // quirk: last follower wins
    }
    return nearest;
}
