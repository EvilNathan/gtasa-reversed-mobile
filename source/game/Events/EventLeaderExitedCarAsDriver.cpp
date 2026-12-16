#include "EventLeaderExitedCarAsDriver.h"

// CEventLeaderExitedCarAsDriver reversed from the locked
// arm64 libGTASA.so (SHA-256 12527bfd...c6af11, verified),
// disassembly 0x44A1C8..0x44A268 and 0x45A3AC..0x45A42C.
// Status: reversed, NOT yet verified on device. TERAMATI
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Quirks preserved (TERAMATI):
//  - AffectsPed always returns false and TakesPriorityOver
//    always returns true, regardless of their arguments
//    (the arguments are not even read).
//    CanBeInterruptedBySameEvent is not overridden at all,
//    so the inherited CEvent body decides (unlike the
//    entered-car sibling, which forces true).
//  - AffectsPedGroup gate order: followers [0..6] in order
//    (the leader slot [7] is never examined as a follower;
//    absent followers are skipped) and the group's
//    m_followLeader byte is never consulted (unlike the
//    entered-car sibling). For each present follower: if it
//    is in a vehicle (m_pMyVehicle ped +0x708 non-null and
//    the in-vehicle flag byte ped +0x585 bit 0 set) and
//    that vehicle is still the leader's m_pMyVehicle, the
//    result is true immediately. Otherwise — on foot, no
//    vehicle, or in some other vehicle — the follower's
//    intelligence (ped +0x538, dereferenced unchecked) is
//    asked for a task of type 700 (enter car as passenger,
//    INFERENSI name) and then 718 (enter car as passenger
//    wait, INFERENSI name); either one present makes the
//    result true. Only when every present follower is out
//    of the leader's vehicle with neither task (or there
//    are no followers at all) is the result false. The
//    leader pointer from GetLeader is dereferenced
//    unchecked, but only on the in-vehicle path, and the
//    group pointer is dereferenced unchecked from the
//    start (membership at group +0x10).
//  - CloneEditable goes through the plain (inlined) ctor,
//    so the editable fields reset instead of being copied;
//    a full event pool makes CEvent::operator new return
//    nullptr and the original ctor then writes through it
//    (our noexcept declaration guards that path instead).
//  - The destructor is empty: D0 (0x45A3B4) only runs the
//    base CEventEditableResponse D2 and the pool operator
//    delete; D1/D2 have no own symbol (vtable slot 0 is
//    the shared empty base body 0x44C380).
//
// CPed / CPedGroup fields are reached by DWARF offset so
// this TU stays free of those layouts: group +0x10
// m_membership (cf. Peds/PedGroup.h), ped +0x538
// m_pPedIntelligence, +0x585 in-vehicle flag byte (bit 0;
// m_nPedFlags bit 8 at +0x584, cf. Peds/Ped.h), +0x708
// m_pMyVehicle.

namespace ext {

// Asm-labelled externals, original mangled names. CPed /
// CPedGroup stay opaque in this TU.
// this = &group->m_membership (CPedGroup +0x10, TERAMATI).
CPed* CPedGroupMembership__GetMember(const void*, int32)
    asm("_ZNK19CPedGroupMembership9GetMemberEi"); // 0x5AB910
CPed* CPedGroupMembership__GetLeader(const void*)
    asm("_ZNK19CPedGroupMembership9GetLeaderEv"); // 0x5AB860
// this = ped intelligence (ped +0x538, TERAMATI; note no
// task-manager +0x08 adjustment, unlike the sibling event).
void* CPedIntelligence__FindTaskByType(const void*, int32)
    asm("_ZNK16CPedIntelligence14FindTaskByTypeEi"); // 0x5BC444

} // namespace ext

namespace {

template <typename T>
const T& At(const void* base, std::ptrdiff_t offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const char*>(base) + offset);
}

} // namespace

int32 CEventLeaderExitedCarAsDriver::GetEventType() const {
    return 55;
}

int32 CEventLeaderExitedCarAsDriver::GetEventPriority() const {
    return 47;
}

int32 CEventLeaderExitedCarAsDriver::GetLifeTime() const {
    return 0;
}

CEvent* CEventLeaderExitedCarAsDriver::CloneEditable() const {
    return new CEventLeaderExitedCarAsDriver();
}

bool CEventLeaderExitedCarAsDriver::AffectsPed(
    CPed* /*ped*/) const {
    return false;
}

bool CEventLeaderExitedCarAsDriver::AffectsPedGroup(
    CPedGroup* group) const {
    const void* membership =
        static_cast<const char*>(static_cast<const void*>(group)) +
        0x10;
    // Followers [0..6] only; the leader in [7] is never
    // examined as a follower (TERAMATI loop bound).
    for (int32 i = 0; i < 7; ++i) {
        const CPed* member =
            ext::CPedGroupMembership__GetMember(membership, i);
        if (!member)
            continue;
        const void* myVehicle =
            At<const void*>(member, 0x708); // m_pMyVehicle
        if (myVehicle && (At<uint8>(member, 0x585) & 1)) {
            const CPed* leader =
                ext::CPedGroupMembership__GetLeader(membership);
            if (myVehicle == At<const void*>(leader, 0x708))
                return true;
        }
        const void* intelligence =
            At<const void*>(member, 0x538);
        if (ext::CPedIntelligence__FindTaskByType(intelligence,
                                                  700))
            return true;
        if (ext::CPedIntelligence__FindTaskByType(intelligence,
                                                  718))
            return true;
    }
    return false;
}

bool CEventLeaderExitedCarAsDriver::TakesPriorityOver(
    const CEvent& /*other*/) const {
    return true;
}
