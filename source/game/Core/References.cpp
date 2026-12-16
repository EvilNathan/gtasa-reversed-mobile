#include "References.h"

#include "../Peds/PedGroups.h" // CPedGroups::ms_groups, CPedGroup
#include "Pools.h"             // CPools pool statics, CPool layout

// CReferences — reimplemented from the arm64 disassembly of
// the locked target build: Init 0x4F3B04, ListSize 0x4F3B3C,
// RemoveReferencesToPlayer 0x4F3ED0, PruneAllReferencesInWorld
// 0x4F404C. Status: reversed, NOT yet verified on device.
// Claims TERAMATI unless marked INFERENSI / BELUM TERBUKTI.
// Quirks are kept as-is and noted.
//
// Externals: FindPlayerPed 0x4EFAE0 / FindPlayerVehicle
// 0x4EFDEC are not yet reversed (ledger unmapped); declared
// here with the same signatures as Core/Physical.h.
// CPedGroup::Process 0x5B1CA4 and
// CPedGroupMembership::SetLeader 0x5AB3B8 are reversed
// (Peds/PedGroup.cpp, Peds/PedGroupMembership.cpp) and come
// from PedGroups.h. CPed/CVehicle are only reached through
// CEntity::pReferences (+0x38) and, for the player ped,
// m_pPlayerData (+0x540, Peds/Ped.h) -> m_PlayerGroup
// (+0x4C, Core/PlayerInfo.h); those headers cannot be
// included together here (duplicate CPlayerPedData /
// CPedGroup definitions), so the two fields are read by raw
// offset, TERAMATI from the disassembly.

class CPed;
class CVehicle;

CPed* FindPlayerPed(int32 player);        // 0x4EFAE0
CVehicle* FindPlayerVehicle(int32 player, bool a); // 0x4EFDEC

CReference* CReferences::pEmptyList;
CReference CReferences::aRefs[3000];

namespace {

// CEntity::ResolveReferences inlined at both call sites in
// RemoveReferencesToPlayer (TERAMATI, identical to the
// out-of-line body 0x4F3E58 reversed in Entity.cpp): null
// every owner slot that still points at the entity, clear
// ppReferenceAddress on all nodes, splice the whole list
// onto pEmptyList, leave pReferences null. Written out here
// instead of calling the method so this TU matches the
// inlined original and stays linkable on its own.
void ResolveReferences(CEntity* entity) {
    for (CReference* node = entity->pReferences; node;
         node = node->pNext) {
        if (*node->ppReferenceAddress == entity)
            *node->ppReferenceAddress = nullptr;
    }
    if (!entity->pReferences)
        return;
    CReference* tail = entity->pReferences;
    while (true) {
        CReference* next = tail->pNext;
        tail->ppReferenceAddress = nullptr;
        if (!next)
            break;
        tail = next;
    }
    tail->pNext = CReferences::pEmptyList;
    CReferences::pEmptyList = entity->pReferences;
    entity->pReferences = nullptr;
}

// CEntity::PruneReferences inlined per pool entity in
// PruneAllReferencesInWorld (TERAMATI, identical to the
// out-of-line body 0x4F3DB4 reversed in Entity.cpp): nodes
// whose owner slot no longer points at the entity are
// unlinked onto pEmptyList with ppReferenceAddress cleared;
// the rest stay, in order.
void PruneReferences(CEntity* entity) {
    CReference** head = &entity->pReferences;
    while (*head) {
        CReference* node = *head;
        if (*node->ppReferenceAddress == entity) {
            head = &node->pNext;
            continue;
        }
        *head = node->pNext;
        node->pNext = CReferences::pEmptyList;
        CReferences::pEmptyList = node;
        node->ppReferenceAddress = nullptr;
    }
}

// One pool pass of PruneAllReferencesInWorld. Slots are
// walked from the last index down to 0; free slots (flag
// byte bit 7 set) are skipped. Quirk TERAMATI: only a zero
// pool size skips the pass — the do/while below is the
// binary's loop shape, so a negative size would walk out of
// bounds exactly like the original. The entity pointer is
// null-checked even though storage+i*stride can only be
// null for a null storage base at i == 0 (kept anyway).
template <typename Pool>
void PrunePool(Pool* pool, int32 stride) {
    int32 i = pool->m_nSize;
    if (i == 0)
        return;
    do {
        --i;
        if (static_cast<int8>(pool->m_aFlags[i]) < 0)
            continue;
        char* object =
            reinterpret_cast<char*>(pool->m_aStorage) + i * stride;
        if (!object)
            continue;
        CEntity* entity = reinterpret_cast<CEntity*>(object);
        if (!entity->pReferences)
            continue;
        PruneReferences(entity);
    } while (i != 0);
}

// FindPlayerPed(-1)->m_pPlayerData->m_PlayerGroup, re-read
// at each use in the original (TERAMATI: no caching, and no
// null check on the ped or the player data).
int32 PlayerGroupIndex() {
    char* ped = reinterpret_cast<char*>(FindPlayerPed(-1));
    char* playerData = *reinterpret_cast<char**>(ped + 0x540);
    return *reinterpret_cast<int32*>(playerData + 0x4C);
}

} // namespace

void CReferences::Init() {
    // pEmptyList := aRefs, every node linked to the next with
    // ppReferenceAddress null, last node's pNext null
    // (TERAMATI: the loop first links aRefs[2999] past the
    // end, then a final store nulls it; final state as here).
    pEmptyList = aRefs;
    for (int32 i = 0; i < 3000; ++i) {
        aRefs[i].pNext = i + 1 < 3000 ? &aRefs[i + 1] : nullptr;
        aRefs[i].ppReferenceAddress = nullptr;
    }
}

int32 CReferences::ListSize(CReference* list) {
    int32 size = 0;
    for (CReference* node = list; node; node = node->pNext)
        ++size;
    return size;
}

void CReferences::RemoveReferencesToPlayer() {
    // Quirk TERAMATI: FindPlayerVehicle/FindPlayerPed are
    // called again for every use instead of caching the
    // result — 2 vehicle calls, then 5 ped calls when a ped
    // exists (check, resolve, group index, SetLeader
    // argument, group index again for Process). A missing
    // vehicle is fine; a missing ped returns before the
    // group work. The group index is not bounds-checked
    // against the 8 ms_groups entries.
    if (FindPlayerVehicle(-1, false)) {
        ResolveReferences(reinterpret_cast<CEntity*>(
            FindPlayerVehicle(-1, false)));
    }
    if (!FindPlayerPed(-1))
        return;
    ResolveReferences(
        reinterpret_cast<CEntity*>(FindPlayerPed(-1)));
    CPedGroup& group = CPedGroups::ms_groups[PlayerGroupIndex()];
    group.m_membership.SetLeader(FindPlayerPed(-1));
    CPedGroups::ms_groups[PlayerGroupIndex()].Process();
}

void CReferences::PruneAllReferencesInWorld() {
    // Ped, vehicle, object pools in that order, with the
    // storage strides TERAMATI from the disassembly (same
    // values Entity.cpp's scavenger uses): CCopPed 0x9C8,
    // CPlane 0xC68, CCutsceneObject 0x220. No null check on
    // the pool pointers themselves.
    PrunePool(CPools::ms_pPedPool, 0x9C8);
    PrunePool(CPools::ms_pVehiclePool, 0xC68);
    PrunePool(CPools::ms_pObjectPool, 0x220);
}
