// Host tests for CColAccel. No device, no game process. Externals
// are stubbed here: CFileMgr/OS_FileRead run on an in-memory
// buffer, model infos/entities are plain structs at the DWARF
// offsets, and the CColModel pool is a static array.
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "../source/game/Collision/ColAccel.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

// Protected statics, exposed for the test.
struct Acc : CColAccel {
    using CColAccel::m_colBounds;
    using CColAccel::m_iCacheState;
    using CColAccel::m_iCachingColSize;
    using CColAccel::m_iNumColBounds;
    using CColAccel::m_iNumColItems;
    using CColAccel::m_iNumIPLItems;
    using CColAccel::m_iNumSections;
    using CColAccel::m_iSectionSize;
    using CColAccel::m_iplDefs;
    using CColAccel::mp_caccColItems;
    using CColAccel::mp_caccIPLItems;
};

// --- stubs -------------------------------------------------------
static std::vector<char> g_file;
static bool g_fileExists = false;
static std::size_t g_readPos = 0;
static int g_closes = 0;
static int g_writes = 0;

unsigned long long CFileMgr::OpenFile(const char*, const char* mode) {
    CHECK(std::strcmp(mode, "r") == 0);
    g_readPos = 0;
    return g_fileExists ? 1 : 0;
}
unsigned long long CFileMgr::OpenFileForWriting(const char*) {
    g_file.clear();
    g_fileExists = true;
    return 2;
}
void CFileMgr::Write(unsigned long long, char* data, int32 size) {
    ++g_writes;
    g_file.insert(g_file.end(), data, data + size);
}
void CFileMgr::CloseFile(unsigned long long) { ++g_closes; }
int32 OS_FileRead(void*, void* data, int32 size) {
    std::memcpy(data, g_file.data() + g_readPos, size);
    g_readPos += size;
    return size;
}

bool bDontBuildPaths = false;
CCamera TheCamera;
CBaseModelInfo** CModelInfo::ms_modelInfoPtrs = nullptr;

static int g_setColCalls = 0;
static CColModel* g_lastSetCol = nullptr;
static bool g_lastSetColFlag = false;
static int g_deleteColCalls = 0;
void CBaseModelInfo::SetColModel(CColModel* model, bool flag) {
    ++g_setColCalls;
    g_lastSetCol = model;
    g_lastSetColFlag = flag;
    m_pColModel = model;
}
void CBaseModelInfo::DeleteCollisionModel() {
    ++g_deleteColCalls;
    m_pColModel = nullptr;
}

static int g_includeCalls = 0;
static int32 g_includeLevel = -1, g_includeIndex = -1;
void CColStore::IncludeModelIndex(int32 level, int32 modelIndex) {
    ++g_includeCalls;
    g_includeLevel = level;
    g_includeIndex = modelIndex;
}

// ColModel.cpp link stubs.
void* CMemoryMgr::Malloc(unsigned long size) { return std::malloc(size); }
void CMemoryMgr::Free(void* ptr) { std::free(ptr); }
void CCollision::RemoveTrianglePlanes(CCollisionData*) {}
CVector CrossProduct(const CVector& a, const CVector& b) {
    return CVector(b.y * a.z - b.z * a.y, b.z * a.x - b.x * a.z,
                   b.x * a.y - b.y * a.x);
}
CColModelPool* CPools::ms_pColModelPool = nullptr;

int main() {
    // CColModel pool: 8 slots, all free.
    static CColModel poolObjs[8];
    static int8 poolMap[8];
    std::memset(poolMap, 0x80, sizeof(poolMap));
    CColModelPool pool{poolObjs, poolMap, 8, 0};
    CPools::ms_pColModelPool = &pool;

    static CBaseModelInfo infos[16];
    static CBaseModelInfo* infoPtrs[16];
    for (int i = 0; i < 16; ++i)
        infoPtrs[i] = &infos[i];
    CModelInfo::ms_modelInfoPtrs = infoPtrs;
    TheCamera.LODDistMultiplier = 1.0f;

    // State guards before startCache.
    CHECK(!CColAccel::isCacheLoading());
    CColModel model;
    CColAccel::addCacheCol(5, model);
    CColAccel::cacheIPLSection(nullptr, 0);
    CColAccel::addIPLEntity(nullptr, 0, 0);
    CHECK(Acc::m_iNumColItems == 0 && Acc::m_iNumSections == 0);

    // Saving path: no cache file.
    CColAccel::startCache();
    CHECK(Acc::m_iCacheState == CColAccel::STATE_SAVING);
    CHECK(Acc::m_iCachingColSize == 8);
    CHECK(Acc::m_iplDefs[0].bb.left == 1000000.0f);
    CHECK(Acc::m_iplDefs[255].bb.bottom == 1000000.0f);
    CHECK(Acc::m_colBounds[0].bb.top == -1000000.0f);

    model.m_boxBound.Set(CVector(1, 2, 3), CVector(4, 5, 6));
    model.m_sphereBound.Set(7.0f, CVector(8, 9, 10));
    model.m_level = 3;
    model.m_hasCollisionVolumes = 1;
    CColAccel::addCacheCol(5, model);
    model.m_level = 0;
    model.m_hasCollisionVolumes = 0;
    CColAccel::addCacheCol(6, model);
    CHECK(Acc::m_iNumColItems == 2);
    CHECK(Acc::mp_caccColItems[0].m_iModelIndex == 5);
    CHECK(Acc::mp_caccColItems[0].m_level == 3);
    CHECK(Acc::mp_caccColItems[0].m_hasCollisionVols == 1);
    CHECK(Acc::mp_caccColItems[0].m_bounds.m_sphereBound.m_fRadius == 7.0f);
    CHECK(Acc::mp_caccColItems[1].m_hasCollisionVols == 0);

    ColDef colDef{};
    colDef.bb = CRect();
    colDef.bb.left = -50.0f;
    colDef.firstModel = 100;
    colDef.lastModel = 120;
    reinterpret_cast<uint8&>(colDef.inMemoryAlways) = 3;  // raw byte
    colDef.interior = true;
    CColAccel::addColDef(colDef);
    CHECK(Acc::m_iNumColBounds == 1);
    CHECK(reinterpret_cast<uint8&>(Acc::m_colBounds[0].inMemoryAlways) == 3);

    IplDef iplDef{};
    std::strcpy(iplDef.name, "testipl");
    iplDef.firstBuilding = 7;
    iplDef.largeIpl = true;
    CColAccel::setIplDef(2, iplDef);
    CHECK(CColAccel::getIplDef(2).firstBuilding == 7);

    // addIPLEntity branches.
    static CEntity ents[6];
    CEntity* entPtrs[6];
    for (int i = 0; i < 6; ++i)
        entPtrs[i] = &ents[i];
    static CColModel dummyA, dummyB;
    // e0: lod e1 has 1 child, entity flag bit20, differing col
    // models -> actions 1|2.
    ents[0].m_nModelIndex = 10;
    ents[0].m_pLod = &ents[1];
    ents[0].m_nFlags = 0x100000;
    ents[1].m_nModelIndex = 11;
    ents[1].numLodChildren = 1;
    infos[10].m_lodDistance = 100.0f;
    infos[10].m_pColModel = &dummyA;
    infos[11].m_pColModel = &dummyB;
    CColAccel::addIPLEntity(entPtrs, 6, 0);
    // e2: has LOD children itself -> 8; lod e3 children != 1 and
    // model flag 0x20 -> +4.
    ents[2].m_nModelIndex = 12;
    ents[2].m_pLod = &ents[3];
    ents[2].numLodChildren = 2;
    ents[3].m_nModelIndex = 13;
    infos[12].m_flags = 0x20;
    CColAccel::addIPLEntity(entPtrs, 6, 2);
    // e4: nothing triggers -> dropped.
    ents[4].m_nModelIndex = 14;
    ents[4].m_pLod = &ents[5];
    ents[5].m_nModelIndex = 15;
    infos[14].m_lodDistance = 10.0f;
    CColAccel::addIPLEntity(entPtrs, 6, 4);
    CHECK(Acc::m_iNumIPLItems == 2);
    CHECK(Acc::mp_caccIPLItems[0].m_iIndex == 0);
    CHECK(Acc::mp_caccIPLItems[0].m_iLodIndex == 1);
    CHECK(Acc::mp_caccIPLItems[0].m_iActions == 3);
    CHECK(Acc::mp_caccIPLItems[1].m_iActions == 12);
    CHECK(Acc::mp_caccIPLItems[1].m_iLodModelIndex == 13);

    CColAccel::cacheIPLSection(entPtrs, 0);
    CHECK(Acc::m_iSectionSize[0] == 2 && Acc::m_iNumSections == 1);

    // endCache writes the raw dump and frees everything.
    CColAccel::endCache();
    CHECK(Acc::m_iCacheState == CColAccel::STATE_NONE);
    CHECK(!Acc::mp_caccColItems && !Acc::mp_caccIPLItems &&
          !Acc::m_iSectionSize && !Acc::m_iplDefs && !Acc::m_colBounds);
    CHECK(g_file.size() ==
          4 + 2 * 0x30 + 4 + 4 + 256 * 0x34 + 4 + 0x18 + 4 + 2 * 0x14);

    // Loading path: file exists and bDontBuildPaths set.
    bDontBuildPaths = true;
    ents[1].m_nFlags = 0;
    infos[12].m_flags = 0;
    infos[12].m_lodDistance = 0.0f;
    CColAccel::startCache();
    CHECK(CColAccel::isCacheLoading());
    CHECK(Acc::m_iNumColItems == 2);
    CHECK(Acc::m_iNumSections == 0 && Acc::m_iNumIPLItems == 0 &&
          Acc::m_iNumColBounds == 0);  // cursors reset

    CColAccel::cacheLoadCol();
    CHECK(g_setColCalls == 2 && g_lastSetColFlag);
    CHECK(g_includeCalls == 2 && g_includeIndex == 6);
    CHECK(infos[5].m_pColModel->m_level == 3);
    CHECK(infos[5].m_pColModel->m_hasCollisionVolumes == 1);
    CHECK(infos[5].m_pColModel->m_boxBound.m_vecMax.z == 6.0f);
    CHECK(infos[6].m_pColModel->m_hasCollisionVolumes == 0);

    ColDef loaded{};
    std::strcpy(loaded.name, "sentinel");
    CColAccel::getColDef(loaded);
    CHECK(loaded.bb.left == -50.0f && loaded.firstModel == 100 &&
          loaded.lastModel == 120);
    CHECK(loaded.inMemoryAlways == true);  // 3 & 1
    CHECK(loaded.interior == true);
    CHECK(std::strcmp(loaded.name, "sentinel") == 0);  // untouched
    CHECK(Acc::m_iNumColBounds == 1);
    CHECK(std::strcmp(CColAccel::getIplDef(2).name, "testipl") == 0);
    CHECK(CColAccel::getIplDef(2).largeIpl == true);

    // Replay the IPL section.
    CColAccel::cacheIPLSection(entPtrs, 0);
    CHECK(ents[1].m_nFlags & 0x100000);          // action 1
    CHECK(g_deleteColCalls == 1);                // action 2
    CHECK(infos[10].m_pColModel == &dummyB);     // took LOD col
    CHECK(infos[12].m_flags & 0x20);             // action 8
    CHECK(infos[12].m_lodDistance == 400.0f);    // action 4
    CHECK(Acc::m_iNumIPLItems == 2 && Acc::m_iNumSections == 1);

    // endCache while loading: no write, still frees + resets.
    int writesBefore = g_writes;
    CColAccel::endCache();
    CHECK(g_writes == writesBefore);
    CHECK(Acc::m_iCacheState == CColAccel::STATE_NONE);

    // File exists but bDontBuildPaths clear: rebuild (saving),
    // opened file closed, stale counters kept (quirk).
    bDontBuildPaths = false;
    int closesBefore = g_closes;
    CColAccel::startCache();
    CHECK(Acc::m_iCacheState == CColAccel::STATE_SAVING);
    CHECK(g_closes == closesBefore + 1);
    CHECK(Acc::m_iNumColItems == 2);   // not reset on saving path
    CHECK(Acc::m_iNumIPLItems == 0);   // this one is
    CColAccel::endCache();

    if (failures == 0)
        std::printf("test_col_accel: PASS\n");
    return failures ? 1 : 0;
}
