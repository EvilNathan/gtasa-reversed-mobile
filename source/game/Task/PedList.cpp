#include "PedList.h"

#include "../Core/Pools.h"

#include <cstddef>
#include <cstring>

// See header. All offsets/constants TERAMATI from the arm64
// disassembly (0x6672DC..0x66790C) unless marked otherwise.
// Foreign field offsets: CPed m_pPedIntelligence +0x538,
// m_nPedFlags +0x584 (byte +0x58C bit 5 =
// bDoesntListenToPlayerGroupCommands, INFERENSI name from
// Peds/Ped.h bitfield order, bit position TERAMATI),
// m_nPedType int32 +0x720, m_WeaponSlots +0x730 stride
// 0x20, m_nCurrentWeapon int8 +0x8DC; CPool storage +0x00,
// flag bytes +0x08 (bit 7 = free), size +0x10, ped-pool
// stride 0x9C8 (sizeof CCopPed, TERAMATI); task target
// pointer +0x20 (field name BELUM TERBUKTI).
//
// Externals are already reversed elsewhere (ledger status
// reversed) and reached by asm label so this file does not
// need their headers: CPedGroupMembership::GetMember
// (0x5AB910), CPedIntelligence::IsInACarOrEnteringOne
// (0x5BDF6C, returns CVehicle*, tested non-null),
// CPedIntelligence::FindTaskByType (0x5BC444),
// CWeapon::IsTypeMelee (0x707F34, bool, bit 0 tested).
// CPools::ms_pPedPool (0xBC3BB8) comes from Core/Pools.h.

void* ExtGetMember(const void* membership, int32 index)
    asm("_ZNK19CPedGroupMembership9GetMemberEi");
void* ExtIsInACarOrEnteringOne(void* intelligence)
    asm("_ZN16CPedIntelligence21IsInACarOrEnteringOneEv");
void* ExtFindTaskByType(const void* intelligence, int32 type)
    asm("_ZNK16CPedIntelligence14FindTaskByTypeEi");
bool ExtIsTypeMelee(const void* weapon)
    asm("_ZNK7CWeapon11IsTypeMeleeEv");

namespace {

template <typename T>
T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}

// Inlined tail shared by the builders and FillUpHoles:
// zero slots [count, 30) when count <= 29 (TERAMATI).
void ZeroTail(CPedList& list, int32 count) {
    if (count <= 29) {
        std::memset(&list.m_aMembers[count], 0,
                    static_cast<std::size_t>(30 - count) *
                        sizeof(CPed*));
    }
}

} // namespace

void CPedList::Empty() { // 0x6672DC
    m_nMembers = 0;
    std::memset(m_aMembers, 0, 0xF0);
}

void CPedList::BuildListFromGroup_NoLeader(
    CPedGroupMembership* membership) { // 0x6672FC
    m_nMembers = 0;
    // Unrolled i = 0..6 in the original. GetMember is called
    // twice per slot (null check, then fetch) and the append
    // has NO capacity check, unlike AddMember (quirks
    // TERAMATI; at most 7 members so it cannot overflow).
    for (int32 i = 0; i < 7; ++i) {
        if (ExtGetMember(membership, i)) {
            m_aMembers[m_nMembers] = static_cast<CPed*>(
                ExtGetMember(membership, i));
            ++m_nMembers;
        }
    }
    ZeroTail(*this, m_nMembers);
}

void CPedList::BuildListFromGroup_NotInCar_NoLeader(
    CPedGroupMembership* membership) { // 0x6674BC
    m_nMembers = 0;
    for (int32 i = 0; i < 7; ++i) {
        void* ped = ExtGetMember(membership, i);
        if (ped && !ExtIsInACarOrEnteringOne(
                       At<void*>(ped, 0x538))) {
            // Fetched a second time for the append (quirk
            // TERAMATI); this append IS capacity-checked
            // (inlined AddMember).
            AddMember(static_cast<CPed*>(
                ExtGetMember(membership, i)));
        }
    }
    ZeroTail(*this, m_nMembers);
}

void CPedList::AddMember(CPed* ped) { // 0x66756C
    if (m_nMembers <= 29) {
        m_aMembers[m_nMembers] = ped;
        ++m_nMembers;
    }
}

void CPedList::BuildListOfPedsOfPedType(int32 pedType) { // 0x667590
    m_nMembers = 0;
    CPedPool* pool = CPools::ms_pPedPool;
    // Reverse scan of the ped pool (quirk TERAMATI): slot
    // size-1 down to 0, skipping free slots (flag bit 7).
    // Append cap is m_nMembers < 30 here, so a full list of
    // 30 is possible, unlike AddMember's <= 29 pre-check
    // (same effective cap, TERAMATI).
    int32 remaining = pool->m_nSize;
    while (remaining != 0) {
        --remaining;
        if (static_cast<int8>(pool->m_aFlags[remaining]) < 0) {
            continue;
        }
        uint8* ped = reinterpret_cast<uint8*>(
                         pool->m_aStorage) +
                     static_cast<std::size_t>(remaining) * 0x9C8;
        if (!ped || At<int32>(ped, 0x720) != pedType) {
            continue;
        }
        if (m_nMembers < 30) {
            m_aMembers[m_nMembers] =
                reinterpret_cast<CPed*>(ped);
            ++m_nMembers;
        }
    }
    ZeroTail(*this, m_nMembers);
}

void CPedList::RemovePedsThatDontListenToPlayer() { // 0x667650
    // Iteration count is the entry m_nMembers snapshot; the
    // member pointer is dereferenced without a null check
    // (TERAMATI).
    int32 remaining = m_nMembers;
    for (int32 i = 0; remaining > 0; ++i, --remaining) {
        uint8 flags = At<uint8>(m_aMembers[i], 0x58C);
        if (flags & 0x20) {
            m_aMembers[i] = nullptr;
            --m_nMembers;
        }
    }
    FillUpHoles();
}

void CPedList::FillUpHoles() { // 0x6676DC
    // Compacts all 30 slots regardless of m_nMembers and
    // does NOT update m_nMembers (quirk TERAMATI): callers
    // that removed entries decrement it themselves.
    int32 write = 0;
    for (int32 i = 0; i < 30; ++i) {
        if (m_aMembers[i]) {
            m_aMembers[write++] = m_aMembers[i];
        }
    }
    ZeroTail(*this, write);
}

void CPedList::RemovePedsAttackingPedType(int32 pedType) { // 0x66773C
    // Despite the name, a ped is KEPT only when its task
    // 1000 target is a ped of pedType; every other ped
    // (no task, no target, other type) is removed (quirk
    // TERAMATI, branch on equality skips the removal).
    int32 remaining = m_nMembers;
    for (int32 i = 0; remaining > 0; ++i, --remaining) {
        void* task = ExtFindTaskByType(
            At<void*>(m_aMembers[i], 0x538), 1000);
        void* target = task ? At<void*>(task, 0x20) : nullptr;
        if (target && At<int32>(target, 0x720) == pedType) {
            continue;
        }
        m_aMembers[i] = nullptr;
        --m_nMembers;
    }
    FillUpHoles();
}

void CPedList::ExtractPedsWithGuns(CPedList& source) { // 0x667814
    // Moves peds whose current weapon is NOT melee (i.e.
    // has a gun) from source into this list. The loop bound
    // is source.m_nMembers re-read every iteration, so each
    // removal shrinks the bound and the scan can stop
    // before reaching the tail (quirk TERAMATI).
    if (source.m_nMembers > 0) {
        int32 i = 0;
        do {
            void* ped = source.m_aMembers[i];
            int8 slot = At<int8>(ped, 0x8DC);
            const void* weapon =
                static_cast<uint8*>(ped) + 0x730 +
                static_cast<int32>(slot) * 0x20;
            if (!ExtIsTypeMelee(weapon)) {
                AddMember(static_cast<CPed*>(ped));
                source.m_aMembers[i] = nullptr;
                --source.m_nMembers;
            }
            ++i;
        } while (i < source.m_nMembers);
    }
    source.FillUpHoles();
}
