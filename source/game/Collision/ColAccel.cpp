#include "ColAccel.h"

#include <cstdint>

// CColAccel — Collision/ColAccel.cpp, disassembly 0x5511E0..0x551C68.
// Quirks preserved (TERAMATI): previous arrays leak on startCache,
// counters double as read cursors after a load (m_iNumSections,
// m_iNumIPLItems, m_iNumColBounds reset to 0, m_iNumColItems not),
// addColDef/getColDef/setIplDef/getIplDef have no state or bounds
// checks, and endCache frees the arrays whatever the state was.

CColAccel::CacheState CColAccel::m_iCacheState;
char* CColAccel::mp_cCacheName = const_cast<char*>("CINFO.BIN");
CColAccelItem* CColAccel::mp_caccColItems;
int32 CColAccel::m_iNumColItems;
int32 CColAccel::m_iCachingColSize;
CIplAccelItem* CColAccel::mp_caccIPLItems;
int32 CColAccel::m_iNumIPLItems;
int32 CColAccel::m_iCachingIPLSize = 20000;
int32* CColAccel::m_iSectionSize;
int32 CColAccel::m_iNumSections;
IplDef* CColAccel::m_iplDefs;
CColDefAccelItem* CColAccel::m_colBounds;
int32 CColAccel::m_iNumColBounds;

// 0x55151C.
bool CColAccel::isCacheLoading() {
    return m_iCacheState == STATE_LOADING;
}

// 0x5511E0. Loading requires the cache file to open AND
// bDontBuildPaths set; otherwise the opened file (if any) is
// closed and the cache is rebuilt (STATE_SAVING). The section
// array is 0x100 bytes = 64 int32 (count INFERENSI); m_colBounds
// holds 256 items (0x1800 / 0x18). m_iNumColItems, m_iNumSections
// and m_iNumColBounds are NOT reset on the saving path.
void CColAccel::startCache() {
    m_iCachingColSize = CPools::ms_pColModelPool->m_nSize;
    m_iSectionSize = new int32[64];
    m_iplDefs = new IplDef[MAX_IPLDEFS];
    m_colBounds = new CColDefAccelItem[256];

    unsigned long long file = CFileMgr::OpenFile(mp_cCacheName, "r");
    if (file && bDontBuildPaths) {
        void* handle = reinterpret_cast<void*>(
            static_cast<std::uintptr_t>(file));
        OS_FileRead(handle, &m_iNumColItems, 4);
        mp_caccColItems = new CColAccelItem[m_iNumColItems];
        OS_FileRead(handle, mp_caccColItems, m_iNumColItems * 0x30);
        OS_FileRead(handle, &m_iNumSections, 4);
        OS_FileRead(handle, m_iSectionSize, m_iNumSections * 4);
        OS_FileRead(handle, m_iplDefs, MAX_IPLDEFS * 0x34);
        OS_FileRead(handle, &m_iNumColBounds, 4);
        OS_FileRead(handle, m_colBounds, m_iNumColBounds * 0x18);
        OS_FileRead(handle, &m_iNumIPLItems, 4);
        mp_caccIPLItems = new CIplAccelItem[m_iNumIPLItems];
        OS_FileRead(handle, mp_caccIPLItems, m_iNumIPLItems * 0x14);
        m_iNumSections = 0;
        m_iNumIPLItems = 0;
        m_iNumColBounds = 0;
        CFileMgr::CloseFile(file);
        m_iCacheState = STATE_LOADING;
    } else {
        mp_caccColItems = new CColAccelItem[m_iCachingColSize];
        mp_caccIPLItems = new CIplAccelItem[m_iCachingIPLSize];
        m_iNumIPLItems = 0;
        m_iCacheState = STATE_SAVING;
        if (file)
            CFileMgr::CloseFile(file);
    }
}

// 0x551534. Writes the cache only in STATE_SAVING, then always
// delete[]s and nulls the five arrays and resets the state.
// Counters are left as-is.
void CColAccel::endCache() {
    if (m_iCacheState == STATE_SAVING) {
        unsigned long long file =
            CFileMgr::OpenFileForWriting(mp_cCacheName);
        CFileMgr::Write(file, reinterpret_cast<char*>(&m_iNumColItems), 4);
        CFileMgr::Write(file, reinterpret_cast<char*>(mp_caccColItems),
                        m_iNumColItems * 0x30);
        CFileMgr::Write(file, reinterpret_cast<char*>(&m_iNumSections), 4);
        CFileMgr::Write(file, reinterpret_cast<char*>(m_iSectionSize),
                        m_iNumSections * 4);
        CFileMgr::Write(file, reinterpret_cast<char*>(m_iplDefs),
                        MAX_IPLDEFS * 0x34);
        CFileMgr::Write(file, reinterpret_cast<char*>(&m_iNumColBounds), 4);
        CFileMgr::Write(file, reinterpret_cast<char*>(m_colBounds),
                        m_iNumColBounds * 0x18);
        CFileMgr::Write(file, reinterpret_cast<char*>(&m_iNumIPLItems), 4);
        CFileMgr::Write(file, reinterpret_cast<char*>(mp_caccIPLItems),
                        m_iNumIPLItems * 0x14);
        CFileMgr::CloseFile(file);
    }
    delete[] mp_caccIPLItems;
    mp_caccIPLItems = nullptr;
    delete[] mp_caccColItems;
    mp_caccColItems = nullptr;
    delete[] m_iSectionSize;
    m_iSectionSize = nullptr;
    delete[] m_iplDefs;
    m_iplDefs = nullptr;
    delete[] m_colBounds;
    m_colBounds = nullptr;
    m_iCacheState = STATE_NONE;
}

// 0x5516F0. No capacity check against m_iCachingColSize.
void CColAccel::addCacheCol(int32 modelIndex, const CColModel& model) {
    if (m_iCacheState != STATE_SAVING)
        return;
    CColAccelItem& item = mp_caccColItems[m_iNumColItems];
    item.m_iModelIndex = modelIndex;
    item.m_bounds = model;
    item.m_level = model.m_level;
    item.m_hasCollisionVols = model.m_hasCollisionVolumes;
    ++m_iNumColItems;
}

// 0x551760. Recreates each cached collision model from bounds +
// level + hasCollisionVolumes only (no collision volumes), hands
// it to the model info and registers the index with CColStore.
void CColAccel::cacheLoadCol() {
    if (m_iCacheState != STATE_LOADING)
        return;
    for (int32 i = 0; i < m_iNumColItems; ++i) {
        CColAccelItem& item = mp_caccColItems[i];
        CBaseModelInfo* info =
            CModelInfo::ms_modelInfoPtrs[item.m_iModelIndex];
        CColModel* model = new CColModel;
        static_cast<CBoundingBox&>(*model) = item.m_bounds;
        model->m_level = static_cast<uint8>(item.m_level);
        model->m_hasCollisionVolumes =
            static_cast<uint8>(item.m_hasCollisionVols);
        info->SetColModel(model, true);
        CColStore::IncludeModelIndex(item.m_level, item.m_iModelIndex);
    }
}

// 0x551860. The bool bytes are copied raw (no & 1, unlike
// getColDef), so a non-0/1 byte survives in the item.
void CColAccel::addColDef(ColDef def) {
    CColDefAccelItem& item = m_colBounds[m_iNumColBounds];
    item.bb = def.bb;
    item.firstModel = def.firstModel;
    item.lastModel = def.lastModel;
    reinterpret_cast<uint8&>(item.inMemoryAlways) =
        reinterpret_cast<uint8&>(def.inMemoryAlways);
    reinterpret_cast<uint8&>(item.interior) =
        reinterpret_cast<uint8&>(def.interior);
    ++m_iNumColBounds;
}

// 0x5518B8. Reads at the same cursor addColDef writes (reset to
// 0 after a load); only bb/first/last/inMemoryAlways/interior of
// the output are touched, bools masked with & 1.
void CColAccel::getColDef(ColDef& def) {
    CColDefAccelItem& item = m_colBounds[m_iNumColBounds];
    def.bb = item.bb;
    def.firstModel = item.firstModel;
    def.lastModel = item.lastModel;
    def.inMemoryAlways = reinterpret_cast<uint8&>(item.inMemoryAlways) & 1;
    def.interior = reinterpret_cast<uint8&>(item.interior) & 1;
    ++m_iNumColBounds;
}

// 0x551910 / 0x55194C. Whole-struct copy, no bounds check.
void CColAccel::setIplDef(int32 index, IplDef def) {
    m_iplDefs[index] = def;
}

IplDef CColAccel::getIplDef(int32 index) {
    return m_iplDefs[index];
}

// 0x551988. Saving: record the section end. Loading: replay the
// section's items (action order 1, 8, 4, 2 per item), advancing
// m_iNumIPLItems as the cursor. Other states do nothing, not
// even the section increment.
void CColAccel::cacheIPLSection(CEntity** entities, int32 /*unused*/) {
    if (m_iCacheState == STATE_SAVING) {
        m_iSectionSize[m_iNumSections] = m_iNumIPLItems;
        ++m_iNumSections;
        return;
    }
    if (m_iCacheState != STATE_LOADING)
        return;
    while (m_iNumIPLItems < m_iSectionSize[m_iNumSections]) {
        CIplAccelItem& item = mp_caccIPLItems[m_iNumIPLItems];
        if (item.m_iActions & 1)
            entities[item.m_iLodIndex]->m_nFlags |= 0x100000;
        if (item.m_iActions & 8)
            CModelInfo::ms_modelInfoPtrs[item.m_iModelIndex]->m_flags |=
                0x20;
        if (item.m_iActions & 4)
            CModelInfo::ms_modelInfoPtrs[item.m_iModelIndex]
                ->m_lodDistance = 400.0f;
        if (item.m_iActions & 2) {
            CBaseModelInfo* info =
                CModelInfo::ms_modelInfoPtrs[item.m_iModelIndex];
            info->DeleteCollisionModel();
            info->SetColModel(
                CModelInfo::ms_modelInfoPtrs[item.m_iLodModelIndex]
                    ->m_pColModel,
                false);
        }
        ++m_iNumIPLItems;
    }
    ++m_iNumSections;
}

// 0x551B30. Decides the action bits for one IPL entity while
// saving; items with no actions are dropped. m_pLod is
// dereferenced before its null check (TERAMATI 0x551B54), so a
// null LOD crashes in the original; the m_iLodIndex stored in
// that unreachable path is uninitialised there, -1 here.
void CColAccel::addIPLEntity(CEntity** entities, int32 count,
                             int32 index) {
    if (m_iCacheState != STATE_SAVING)
        return;
    CEntity* entity = entities[index];
    CEntity* lod = entity->m_pLod;
    int32 modelIndex = entity->m_nModelIndex;
    int32 lodModelIndex = lod->m_nModelIndex;

    int32 actions = 0;
    if (entity->numLodChildren != 0 ||
        CModelInfo::ms_modelInfoPtrs[modelIndex]->m_lodDistance *
                TheCamera.LODDistMultiplier >
            300.0f)
        actions = 8;

    int32 lodIndex = -1;
    if (lod) {
        for (int32 i = 0; i < count; ++i) {
            if (entities[i] == lod) {
                lodIndex = i;
                break;
            }
        }
        if (lod->numLodChildren == 1) {
            actions |= static_cast<int32>((entity->m_nFlags >> 20) & 1);
            CBaseModelInfo* info =
                CModelInfo::ms_modelInfoPtrs[modelIndex];
            if (info->m_pColModel) {
                CColModel* lodCol =
                    CModelInfo::ms_modelInfoPtrs[lodModelIndex]
                        ->m_pColModel;
                if (!lodCol || lodCol != info->m_pColModel)
                    actions |= 2;
            }
        } else if (CModelInfo::ms_modelInfoPtrs[modelIndex]->m_flags &
                   0x20) {
            actions |= 4;
        }
    }
    if (!actions)
        return;
    CIplAccelItem& item = mp_caccIPLItems[m_iNumIPLItems];
    item.m_iIndex = index;
    item.m_iLodIndex = lodIndex;
    item.m_iModelIndex = modelIndex;
    item.m_iLodModelIndex = lodModelIndex;
    item.m_iActions = actions;
    ++m_iNumIPLItems;
}
