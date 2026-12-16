// CPlantColEntEntry — reimplemented from the arm64 disassembly
// of the locked target (ReleaseEntry 0x38F5E0, AddEntry
// 0x38FFD8). Reversed, NOT verified on device. All offsets and
// call targets TERAMATI (PLT/GOT relocations resolved against
// the locked build) unless marked otherwise.

#include "PlantColEntEntry.h"

#include "../Core/MemoryMgr.h" // CMemoryMgr::Malloc/Free (canonical)

// CPlantLocTri::Release (0x390888, direct call in the original)
// is not declared in Objects/ProcObjects.h; asm-label external,
// same pattern as PlantMgr.cpp.
void ext_locTriRelease(CPlantLocTri* tri)
    asm("_ZN12CPlantLocTri7ReleaseEv");

namespace {

// CPlantMgr::MoveColEntToList (0x390CB8) inlined in both
// originals: unlink entry from *fromHead, push it on *toHead.
void moveToList(CPlantColEntEntry** fromHead,
                CPlantColEntEntry** toHead,
                CPlantColEntEntry* entry) {
    if (entry->m_pPrevEntry) {
        if (entry->m_pNextEntry)
            entry->m_pNextEntry->m_pPrevEntry = entry->m_pPrevEntry;
        entry->m_pPrevEntry->m_pNextEntry = entry->m_pNextEntry;
    } else {
        *fromHead = entry->m_pNextEntry;
        if (entry->m_pNextEntry)
            entry->m_pNextEntry->m_pPrevEntry = nullptr;
    }
    entry->m_pNextEntry = *toHead;
    entry->m_pPrevEntry = nullptr;
    *toHead = entry;
    if (entry->m_pNextEntry)
        entry->m_pNextEntry->m_pPrevEntry = entry;
}

} // namespace

void CPlantColEntEntry::ReleaseEntry() {
    if (m_LocTriArray) {
        // Count and array re-read every iteration (TERAMATI).
        for (int32 i = 0; i < m_nNumTris; i++) {
            if (m_LocTriArray[i])
                ext_locTriRelease(m_LocTriArray[i]);
        }
        CMemoryMgr::Free(m_LocTriArray);
        m_LocTriArray = nullptr;
        m_nNumTris = 0;
    }
    // With a null array m_nNumTris is left stale (quirk).
    if (m_pEntity) {
        m_pEntity->CleanUpOldReference(&m_pEntity);
        m_pEntity = nullptr;
    }
    moveToList(&CPlantMgr::m_CloseColEntListHead,
               &CPlantMgr::m_UnusedColEntListHead, this);
}

CPlantColEntEntry* CPlantColEntEntry::AddEntry(CEntity* entity) {
    // Stored and registered before any check (quirk): a failed
    // AddEntry keeps the reference, a retry registers another.
    m_pEntity = entity;
    entity->RegisterReference(&m_pEntity);

    CCollisionData* colData = entity->GetColModel().m_pColData;
    if (!colData)
        return nullptr;
    const int32 numTris = colData->m_nNoOfTriangles; // int16 @ +0x4
    if (numTris < 1)
        return nullptr;

    m_nNumTris = static_cast<uint16>(numTris);
    m_LocTriArray = static_cast<CPlantLocTri**>(CMemoryMgr::Malloc(
        static_cast<unsigned long>(numTris) *
        sizeof(CPlantLocTri*)));
    for (int32 i = 0; i < numTris; i++)
        m_LocTriArray[i] = nullptr;

    moveToList(&CPlantMgr::m_UnusedColEntListHead,
               &CPlantMgr::m_CloseColEntListHead, this);
    return this;
}
