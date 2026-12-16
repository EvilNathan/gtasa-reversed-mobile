#include "EventLeaderEnteredCarAsDriver.h"

// CEventLeaderEnteredCarAsDriver reversed from the locked
// arm64 libGTASA.so (SHA-256 12527bfd...c6af11, verified),
// disassembly 0x42474C..0x42485C and 0x449FE0..0x44A1C8, plus
// the inlined constructor at 0x424824 / 0x5FE054 / 0x4235B4.
// Status: reversed, NOT yet verified on device. TERAMATI
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Quirks preserved (TERAMATI):
//  - AffectsPed always returns false and TakesPriorityOver /
//    CanBeInterruptedBySameEvent always return true,
//    regardless of their arguments (the arguments are not
//    even read).
//  - GetSourceEntity is the inherited CEvent body returning
//    nullptr; the vehicle is not exposed as source entity.
//  - AffectsPedGroup gate order: null m_pVehicle -> false
//    (the group is not touched, so a null group is tolerated
//    only in that case); group m_followLeader byte (+0x08)
//    clear -> false; then followers [0..6] in order (the
//    leader slot [7] is never examined). The first present
//    follower who is not in a vehicle (ped +0x585 bit 0
//    clear), or whose m_pMyVehicle (ped +0x708) is not
//    m_pVehicle, or who still has an active task of type
//    704 (leave car, INFERENSI name) makes the result true
//    immediately. Absent followers are skipped. Only when
//    every present follower is already in m_pVehicle with
//    no active 704 task (or there are no followers at all)
//    is the result false. The task-manager pointer is formed
//    as ped intelligence (ped +0x538) + 0x08 with no null
//    check on the intelligence, and the group pointer is
//    dereferenced unchecked once m_pVehicle is non-null.
//  - CloneEditable goes through the plain (inlined) ctor, so
//    the editable fields reset instead of being copied; a
//    full event pool makes CEvent::operator new return
//    nullptr and the ctor then writes through it.
//  - The destructor null-checks m_pVehicle before
//    CleanUpOldReference, matching the ctor's null-checked
//    RegisterReference.
//
// CPed / CPedGroup fields are reached by DWARF offset so this
// TU stays free of those layouts: group +0x08 m_followLeader
// and +0x10 m_membership (cf. Peds/PedGroup.h), ped +0x538
// m_pPedIntelligence (task manager at intelligence +0x08),
// +0x585 in-vehicle flag byte (bit 0; m_nPedFlags bit 8 at
// +0x584, cf. Peds/Ped.h), +0x708 m_pMyVehicle.

namespace ext {

// Asm-labelled externals, original mangled names. CPed /
// CPedGroup / CVehicle stay opaque in this TU.
void* CEntity__CleanUpOldReference(void*, void*)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_"); // 0x4F3E0C
// this = &group->m_membership (CPedGroup +0x10, TERAMATI).
CPed* CPedGroupMembership__GetMember(const void*, int32)
    asm("_ZNK19CPedGroupMembership9GetMemberEi"); // 0x5AB910
// this = ped intelligence +0x08 (CTaskManager, TERAMATI).
void* CTaskManager__FindActiveTaskByType(const void*, int32)
    asm("_ZNK12CTaskManager20FindActiveTaskByTypeEi"); // 0x64E348

} // namespace ext

namespace {

template <typename T>
const T& At(const void* base, std::ptrdiff_t offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const char*>(base) + offset);
}

} // namespace

CEventLeaderEnteredCarAsDriver::
    ~CEventLeaderEnteredCarAsDriver() {
    if (m_pVehicle)
        ext::CEntity__CleanUpOldReference(m_pVehicle,
                                          &m_pVehicle);
}

int32 CEventLeaderEnteredCarAsDriver::GetEventType() const {
    return 54;
}

int32 CEventLeaderEnteredCarAsDriver::GetEventPriority() const {
    return 46;
}

int32 CEventLeaderEnteredCarAsDriver::GetLifeTime() const {
    return 0;
}

CEvent* CEventLeaderEnteredCarAsDriver::CloneEditable() const {
    return new CEventLeaderEnteredCarAsDriver(m_pVehicle);
}

bool CEventLeaderEnteredCarAsDriver::AffectsPed(
    CPed* /*ped*/) const {
    return false;
}

bool CEventLeaderEnteredCarAsDriver::AffectsPedGroup(
    CPedGroup* group) const {
    if (!m_pVehicle)
        return false;
    if (!At<uint8>(group, 0x08)) // m_followLeader
        return false;
    const void* membership =
        static_cast<const char*>(static_cast<const void*>(group)) +
        0x10;
    // Followers [0..6] only; the leader in [7] is never
    // examined (TERAMATI unrolled loop).
    for (int32 i = 0; i < 7; ++i) {
        const CPed* member =
            ext::CPedGroupMembership__GetMember(membership, i);
        if (!member)
            continue;
        if (!(At<uint8>(member, 0x585) & 1)) // not in vehicle
            return true;
        if (At<const void*>(member, 0x708) != m_pVehicle)
            return true;
        const void* intelligence =
            At<const void*>(member, 0x538);
        const void* taskManager =
            static_cast<const char*>(intelligence) + 0x08;
        if (ext::CTaskManager__FindActiveTaskByType(taskManager,
                                                    704))
            return true;
    }
    return false;
}

bool CEventLeaderEnteredCarAsDriver::TakesPriorityOver(
    const CEvent& /*other*/) const {
    return true;
}

bool CEventLeaderEnteredCarAsDriver::
    CanBeInterruptedBySameEvent() const {
    return true;
}
