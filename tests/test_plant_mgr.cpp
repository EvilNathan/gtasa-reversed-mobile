// Host tests for CPlantMgr (reversed, not device-verified).
// Externals are stubbed here only; symbols already reversed in
// other TUs get weak stubs (strong definitions there win).

#include "../source/game/Renderer/PlantMgr.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

static int failures;
#define CHECK(cond)                                                        \
    do {                                                                   \
        if (!(cond)) {                                                     \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            failures++;                                                    \
        }                                                                  \
    } while (0)
#define CHECK_F(a, b) CHECK(std::fabs((a) - (b)) < 0.001f)

// ---- stub state -----------------------------------------------------
static float g_ambient[3];
static int g_grassScanCalls, g_grassCamCalls, g_grassWindCalls;
static uint16 g_grassScan;
static float g_grassWind;
static int g_surfPropInitCalls;
static int g_txdSlot = -1, g_txdRemoveCalls, g_txdRemovedSlot;
static int g_textureDestroys, g_atomicDestroys, g_frameDestroys,
    g_atomicSetFrameCalls;
static int g_procAddCalls, g_procAddResult = 1;
static int g_locTriAddCalls, g_locTriReleaseCalls;
static bool g_locTriAddFail;
static int g_clearScanCalls;
static CVector g_triVerts[64];

// ---- strong stubs (unmapped / RenderWare / globals) -----------------
float stub_weatherWind asm("_ZN8CWeather4WindE");
uint32 stub_timeMs asm("_ZN6CTimer22m_snTimeInMillisecondsE");
int32 stub_currArea asm("_ZN5CGame8currAreaE");
CBaseModelInfo* stub_modelInfoPtrs[256]
    asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
// Values TERAMATI from the locked binary (.data 0x885CD8).
float stub_windTabel[16] asm("WindTabel") = {
    1.0f, 0.5f, 0.2f, 0.7f, 0.4f, 1.0f, 0.5f, 0.3f,
    0.2f, 0.1f, 0.7f, 0.6f, 0.3f, 1.0f, 0.5f, 0.2f};

void stub_grassScan(uint16 code)
    asm("_ZN14CGrassRenderer18SetCurrentScanCodeEt");
void stub_grassScan(uint16 code) {
    g_grassScanCalls++;
    g_grassScan = code;
}
void stub_grassCam(const CVector&)
    asm("_ZN14CGrassRenderer18SetGlobalCameraPosERK7CVector");
void stub_grassCam(const CVector&) { g_grassCamCalls++; }
void stub_grassWind(float wind)
    asm("_ZN14CGrassRenderer20SetGlobalWindBendingEf");
void stub_grassWind(float wind) {
    g_grassWindCalls++;
    g_grassWind = wind;
}
float stub_ambientRed() asm("_ZN10CTimeCycle13GetAmbientRedEv");
float stub_ambientRed() { return g_ambient[0]; }
float stub_ambientGreen() asm("_ZN10CTimeCycle15GetAmbientGreenEv");
float stub_ambientGreen() { return g_ambient[1]; }
float stub_ambientBlue() asm("_ZN10CTimeCycle14GetAmbientBlueEv");
float stub_ambientBlue() { return g_ambient[2]; }
bool8 stub_surfPropInit() asm("_ZN17CPlantSurfPropMgr10InitialiseEv");
bool8 stub_surfPropInit() {
    g_surfPropInitCalls++;
    return 1;
}
int32 stub_findTxd(const char*) asm("_ZN9CTxdStore11FindTxdSlotEPKc");
int32 stub_findTxd(const char*) { return g_txdSlot; }
void stub_removeTxd(int32 slot) asm("_ZN9CTxdStore13RemoveTxdSlotEi");
void stub_removeTxd(int32 slot) {
    g_txdRemoveCalls++;
    g_txdRemovedSlot = slot;
}
void stub_textureDestroy(RwTexture*) asm("_Z16RwTextureDestroyP9RwTexture");
void stub_textureDestroy(RwTexture*) { g_textureDestroys++; }
void stub_atomicDestroy(RpAtomic*) asm("_Z15RpAtomicDestroyP8RpAtomic");
void stub_atomicDestroy(RpAtomic*) { g_atomicDestroys++; }
struct RwFrame;
void stub_atomicSetFrame(RpAtomic*, RwFrame*)
    asm("_Z16RpAtomicSetFrameP8RpAtomicP7RwFrame");
void stub_atomicSetFrame(RpAtomic*, RwFrame*) { g_atomicSetFrameCalls++; }
void stub_frameDestroy(RwFrame*) asm("_Z14RwFrameDestroyP7RwFrame");
void stub_frameDestroy(RwFrame*) { g_frameDestroys++; }
void stub_transformPoint(RwV3d&, const CSimpleTransform&, const RwV3d&)
    asm("_Z14TransformPointR5RwV3dRK16CSimpleTransformRKS_");
void stub_transformPoint(RwV3d& out, const CSimpleTransform& transform,
                         const RwV3d& in) {
    out.x = in.x + transform.m_translate.x;
    out.y = in.y + transform.m_translate.y;
    out.z = in.z + transform.m_translate.z;
}
void stub_transformPoints(RwV3d*, int32, const CMatrix&, const RwV3d*)
    asm("_Z15TransformPointsP5RwV3diRK7CMatrixPKS_");
void stub_transformPoints(RwV3d* out, int32 count, const CMatrix& matrix,
                          const RwV3d* in) {
    for (int32 i = 0; i < count; i++) {
        out[i].x = in[i].x + matrix.tx;
        out[i].y = in[i].y + matrix.ty;
        out[i].z = in[i].z + matrix.tz;
    }
}

// CPlantLocTri::Add/Release (separate unmapped class): faithful
// enough list behaviour for these tests.
CPlantLocTri* stub_locTriAdd(CPlantLocTri*, const RwV3d&, const RwV3d&,
                             const RwV3d&, uint8, uint8, bool8, bool8)
    asm("_ZN12CPlantLocTri3AddERK5RwV3dS2_S2_hhhh");
CPlantLocTri* stub_locTriAdd(CPlantLocTri* tri, const RwV3d& v1,
                             const RwV3d& v2, const RwV3d& v3,
                             uint8 surface, uint8 lighting,
                             bool8 createsPlants, bool8 createsObjects) {
    g_locTriAddCalls++;
    if (g_locTriAddFail)
        return nullptr;
    tri->m_V1 = CVector(v1.x, v1.y, v1.z);
    tri->m_V2 = CVector(v2.x, v2.y, v2.z);
    tri->m_V3 = CVector(v3.x, v3.y, v3.z);
    tri->m_Center = CVector((v1.x + v2.x + v3.x) / 3.0f,
                            (v1.y + v2.y + v3.y) / 3.0f,
                            (v1.z + v2.z + v3.z) / 3.0f);
    tri->m_nSurfaceType = surface;
    tri->m_nLighting = lighting;
    tri->m_createsPlants = createsPlants ? 1 : 0;
    tri->m_createsObjects = createsObjects ? 1 : 0;
    tri->m_createdObjects = 0;
    CPlantMgr::MoveLocTriToList(&CPlantMgr::m_UnusedLocTriListHead,
                                &CPlantMgr::m_CloseLocTriListHead[3], tri);
    return tri;
}
void stub_locTriRelease(CPlantLocTri*) asm("_ZN12CPlantLocTri7ReleaseEv");
void stub_locTriRelease(CPlantLocTri* tri) {
    g_locTriReleaseCalls++;
    for (CPlantLocTri* cur = CPlantMgr::m_CloseLocTriListHead[3]; cur;
         cur = cur->m_pNextTri) {
        if (cur == tri) {
            CPlantMgr::MoveLocTriToList(
                &CPlantMgr::m_CloseLocTriListHead[3],
                &CPlantMgr::m_UnusedLocTriListHead, tri);
            break;
        }
    }
    tri->m_createsPlants = 0;
    tri->m_createsObjects = 0;
    tri->m_createdObjects = 0;
    tri->m_nSurfaceType = 0xFF;
}

// ---- weak stubs (already reversed elsewhere) ------------------------
__attribute__((weak)) alignas(16) char stub_gProcObjMan[sizeof(
    ProcObjectMan_c)] asm("g_procObjMan");
__attribute__((weak)) alignas(16) char stub_gSurfaceInfos[sizeof(
    SurfaceInfos_c)] asm("g_surfaceInfos");
__attribute__((weak)) CSector CWorld::ms_aSectors[14400];
__attribute__((weak)) uint16 CWorld::ms_nCurrentScanCode;

__attribute__((weak)) void CWorld::ClearScanCodes() { g_clearScanCalls++; }
__attribute__((weak)) bool8 SurfaceInfos_c::CreatesPlants(uint32 surface) {
    return surface == 1 ? 1 : 0;
}
__attribute__((weak)) bool8 SurfaceInfos_c::CreatesObjects(uint32 surface) {
    return surface == 2 ? 1 : 0;
}
__attribute__((weak)) bool8 ProcObjectMan_c::ProcessTriangleAdded(
    CPlantLocTri*) {
    g_procAddCalls++;
    return static_cast<bool8>(g_procAddResult);
}
__attribute__((weak)) void CBox::Set(const CVector& min,
                                     const CVector& max) {
    m_vecMin = min;
    m_vecMax = max;
}
__attribute__((weak)) void CBox::Recalc() {
    if (m_vecMin.x > m_vecMax.x) std::swap(m_vecMin.x, m_vecMax.x);
    if (m_vecMin.y > m_vecMax.y) std::swap(m_vecMin.y, m_vecMax.y);
    if (m_vecMin.z > m_vecMax.z) std::swap(m_vecMin.z, m_vecMax.z);
}
__attribute__((weak)) void CSphere::Set(float radius,
                                        const CVector& centre) {
    m_vecCentre = centre;
    m_fRadius = radius;
}
__attribute__((weak)) bool stub_testSphereBox(const CSphere&,
                                              const CBox&)
    asm("_ZN10CCollision13TestSphereBoxERK7CSphereRK4CBox");
__attribute__((weak)) bool stub_testSphereBox(const CSphere& sphere,
                                              const CBox& box) {
    const CVector& c = sphere.m_vecCentre;
    float r = sphere.m_fRadius;
    return c.x + r >= box.m_vecMin.x && c.x - r <= box.m_vecMax.x &&
           c.y + r >= box.m_vecMin.y && c.y - r <= box.m_vecMax.y &&
           c.z + r >= box.m_vecMin.z && c.z - r <= box.m_vecMax.z;
}
__attribute__((weak)) void CCollisionData::GetTrianglePoint(CVector& out,
                                                            int32 i) const {
    out = g_triVerts[i];
}
alignas(16) static char g_matrixBuf[sizeof(CMatrix)];
static CMatrix& g_matrix = *reinterpret_cast<CMatrix*>(g_matrixBuf);
__attribute__((weak)) void CPlaceable::AllocateMatrix() {
    m_pMat = &g_matrix;
}
__attribute__((weak)) void CSimpleTransform::UpdateMatrix(
    CMatrix* matrix) const {
    matrix->tx = m_translate.x;
    matrix->ty = m_translate.y;
    matrix->tz = m_translate.z;
}
__attribute__((weak)) CVector operator*(const CMatrix& matrix,
                                        const CVector& vec) {
    return CVector(vec.x + matrix.tx, vec.y + matrix.ty,
                   vec.z + matrix.tz);
}

// Entity -> col model map for the GetColModel stub.
struct ColMap {
    CEntity* entity;
    CColModel* model;
};
static ColMap g_colMap[32];
static int g_colMapCount;
__attribute__((weak)) CColModel& CEntity::GetColModel() {
    for (int i = 0; i < g_colMapCount; i++)
        if (g_colMap[i].entity == this)
            return *g_colMap[i].model;
    alignas(16) static char fallback[sizeof(CColModel)];
    return *reinterpret_cast<CColModel*>(fallback);
}

// CPlantColEntEntry::AddEntry/ReleaseEntry (separate unmapped
// class): list behaviour mirrored from their disassembly.
CPlantColEntEntry* CPlantColEntEntry::AddEntry(CEntity* entity) {
    m_pEntity = entity;
    CCollisionData* colData = entity->GetColModel().m_pColData;
    if (!colData || colData->m_nNoOfTriangles < 1)
        return nullptr;
    m_nNumTris = static_cast<uint16>(colData->m_nNoOfTriangles);
    m_LocTriArray = static_cast<CPlantLocTri**>(
        std::calloc(m_nNumTris, sizeof(CPlantLocTri*)));
    CPlantMgr::MoveColEntToList(&CPlantMgr::m_UnusedColEntListHead,
                                &CPlantMgr::m_CloseColEntListHead, this);
    return this;
}
void CPlantColEntEntry::ReleaseEntry() {
    if (m_LocTriArray) {
        for (int i = 0; i < m_nNumTris; i++)
            if (m_LocTriArray[i])
                stub_locTriRelease(m_LocTriArray[i]);
        std::free(m_LocTriArray);
        m_LocTriArray = nullptr;
        m_nNumTris = 0;
    }
    m_pEntity = nullptr;
    for (CPlantColEntEntry* cur = CPlantMgr::m_CloseColEntListHead; cur;
         cur = cur->m_pNextEntry) {
        if (cur == this) {
            CPlantMgr::MoveColEntToList(
                &CPlantMgr::m_CloseColEntListHead,
                &CPlantMgr::m_UnusedColEntListHead, this);
            break;
        }
    }
}

// ---- fakes ------------------------------------------------------------
alignas(16) static char g_entityBufs[16][0x60];
static int g_entityCount;
static CEntity* makeEntity(float x, float y, float z, uint8 area,
                           int16 modelIndex) {
    char* buf = g_entityBufs[g_entityCount++];
    std::memset(buf, 0, 0x60);
    CEntity* entity = reinterpret_cast<CEntity*>(buf);
    entity->m_transform.m_translate = CVector(x, y, z);
    entity->m_areaCode = area;
    entity->m_nModelIndex = modelIndex;
    return entity;
}
alignas(16) static char g_colModelBufs[16][sizeof(CColModel)];
static int g_colModelCount;
static CColModel* makeColModel(CEntity* entity, float radius,
                               CCollisionData* colData) {
    char* buf = g_colModelBufs[g_colModelCount++];
    std::memset(buf, 0, sizeof(CColModel));
    CColModel* model = reinterpret_cast<CColModel*>(buf);
    model->m_sphereBound.m_vecCentre = CVector(0, 0, 0);
    model->m_sphereBound.m_fRadius = radius;
    model->m_pColData = colData;
    if (entity)
        g_colMap[g_colMapCount++] = {entity, model};
    return model;
}
alignas(16) static char g_colDataBufs[16][sizeof(CCollisionData)];
static int g_colDataCount;
static CCollisionData* makeColData(CColTriangle* tris, int16 numTris) {
    char* buf = g_colDataBufs[g_colDataCount++];
    std::memset(buf, 0, sizeof(CCollisionData));
    CCollisionData* data = reinterpret_cast<CCollisionData*>(buf);
    data->m_nNoOfTriangles = numTris;
    data->m_pTriangleArray = tris;
    return data;
}
static uint8 stub_modelType(void* self) {
    return static_cast<uint8*>(self)[0x40];
}
static void* g_fakeVtable[17];
alignas(16) static char g_modelInfoBufs[8][0x48];
static int g_modelInfoCount;
static CBaseModelInfo* makeModelInfo(uint8 type, uint16 flags,
                                     CColModel* colModel) {
    if (!g_fakeVtable[5])
        g_fakeVtable[5] = reinterpret_cast<void*>(&stub_modelType);
    char* buf = g_modelInfoBufs[g_modelInfoCount++];
    std::memset(buf, 0, 0x48);
    *reinterpret_cast<void**>(buf) = g_fakeVtable;
    buf[0x40] = static_cast<char>(type);
    CBaseModelInfo* info = reinterpret_cast<CBaseModelInfo*>(buf);
    info->m_flags = flags;
    info->m_pColModel = colModel;
    return info;
}
static void resetWorld() {
    CPlantMgr::ReloadConfig();
    for (auto& sector : CWorld::ms_aSectors)
        sector.m_buildingPtrListArray.SetHeadPtr(nullptr);
    std::memset(stub_modelInfoPtrs, 0, sizeof(stub_modelInfoPtrs));
    CWorld::ms_nCurrentScanCode = 0;
    stub_currArea = 0;
    g_colMapCount = 0;
    g_entityCount = 0;
    g_colModelCount = 0;
    g_colDataCount = 0;
    g_modelInfoCount = 0;
    g_procAddResult = 1;
    g_locTriAddFail = false;
    std::memset(g_matrixBuf, 0, sizeof(g_matrixBuf));
}
static int listLength(CPlantColEntEntry* head) {
    int n = 0;
    for (; head; head = head->m_pNextEntry)
        n++;
    return n;
}
static int listLength(CPlantLocTri* head) {
    int n = 0;
    for (; head; head = head->m_pNextTri)
        n++;
    return n;
}

int main() {
    // ReloadConfig / Initialise: pools linked, quirk fields kept.
    CPlantMgr::m_LocTrisTab[5].m_nLighting = 77;
    CPlantMgr::m_LocTrisTab[5].m_createsPlants = 1;
    CPlantMgr::m_LocTrisTab[5].m_nSurfaceType = 9;
    CHECK(CPlantMgr::Initialise() == 1);
    CHECK(g_surfPropInitCalls == 1);
    CHECK(listLength(CPlantMgr::m_UnusedLocTriListHead) == 256);
    CHECK(listLength(CPlantMgr::m_UnusedColEntListHead) == 40);
    CHECK(CPlantMgr::m_CloseColEntListHead == nullptr);
    for (auto* head : CPlantMgr::m_CloseLocTriListHead)
        CHECK(head == nullptr);
    CHECK(CPlantMgr::m_LocTrisTab[5].m_nLighting == 77);
    CHECK(CPlantMgr::m_LocTrisTab[5].m_createsPlants == 1);
    CHECK(CPlantMgr::m_LocTrisTab[5].m_nSurfaceType == 0);
    CHECK(CPlantMgr::m_LocTrisTab[255].m_pNextTri == nullptr);
    CHECK(CPlantMgr::m_ColEntCacheTab[39].m_pNextEntry == nullptr);

    // Move*ToList surgery.
    {
        CPlantLocTri* from = &CPlantMgr::m_LocTrisTab[0];
        CPlantLocTri* to = nullptr;
        CPlantLocTri* tri = &CPlantMgr::m_LocTrisTab[1];
        CHECK(CPlantMgr::MoveLocTriToList(&from, &to, tri) == tri);
        CHECK(to == tri && tri->m_pPrevTri == nullptr);
        CHECK(from->m_pNextTri == &CPlantMgr::m_LocTrisTab[2]);
        CHECK(CPlantMgr::m_LocTrisTab[2].m_pPrevTri == from);
        CPlantColEntEntry* efrom = &CPlantMgr::m_ColEntCacheTab[0];
        CPlantColEntEntry* eto = nullptr;
        CPlantColEntEntry* entry = &CPlantMgr::m_ColEntCacheTab[2];
        CHECK(CPlantMgr::MoveColEntToList(&efrom, &eto, entry) == entry);
        CHECK(eto == entry);
        CHECK(CPlantMgr::m_ColEntCacheTab[1].m_pNextEntry ==
              &CPlantMgr::m_ColEntCacheTab[3]);
        CHECK(CPlantMgr::m_ColEntCacheTab[3].m_pPrevEntry ==
              &CPlantMgr::m_ColEntCacheTab[1]);
    }

    // Ambient colour clamp quirk.
    g_ambient[0] = 0.0f;
    g_ambient[1] = 1.0f;
    g_ambient[2] = -0.1f;
    CPlantMgr::m_AmbientColor.a = 55;
    CPlantMgr::UpdateAmbientColor();
    CHECK(CPlantMgr::m_AmbientColor.r == 64);
    CHECK(CPlantMgr::m_AmbientColor.g == 0xFF);
    CHECK(CPlantMgr::m_AmbientColor.b == 1);
    CHECK(CPlantMgr::m_AmbientColor.a == 55);

    // Wind bending branches.
    stub_weatherWind = 0.1f;
    stub_timeMs = 0;
    CHECK_F(CPlantMgr::CalculateWindBending(), 0.0f);
    stub_timeMs = 1024;
    CHECK_F(CPlantMgr::CalculateWindBending(), 0.005f);
    stub_weatherWind = 0.3f;
    CHECK_F(CPlantMgr::CalculateWindBending(), 0.008f);
    stub_weatherWind = 1.0f;
    float wind1 = CPlantMgr::CalculateWindBending();
    CHECK(wind1 >= 0.0165f && wind1 <= 0.0301f);
    CHECK_F(CPlantMgr::CalculateWindBending(), wind1);

    // SetPlantFriendlyFlagInAtomicMI.
    {
        CColTriangle tris[2] = {};
        tris[0].m_nSurfaceType = 0;
        tris[1].m_nSurfaceType = 2; // creates objects
        CCollisionData* data = makeColData(tris, 2);
        CColModel* model = makeColModel(nullptr, 1.0f, data);
        CAtomicModelInfo* info = reinterpret_cast<CAtomicModelInfo*>(
            makeModelInfo(1, 0x200, model));
        CHECK(CPlantMgr::SetPlantFriendlyFlagInAtomicMI(info) == 1);
        CHECK(info->m_flags & 0x200);
        tris[1].m_nSurfaceType = 0;
        CHECK(CPlantMgr::SetPlantFriendlyFlagInAtomicMI(info) == 0);
        CHECK(!(info->m_flags & 0x200));
        model->m_pColData = nullptr;
        CHECK(CPlantMgr::SetPlantFriendlyFlagInAtomicMI(info) == 0);
    }

    // Cache add/find/remove.
    resetWorld();
    {
        CColTriangle tris[1] = {};
        CEntity* entity = makeEntity(0, 0, 0, 13, 0);
        makeColModel(entity, 5.0f, makeColData(tris, 1));
        CPlantColEntEntry* entry =
            CPlantMgr::_ColEntityCache_Add(entity, 1);
        CHECK(entry != nullptr);
        CHECK(CPlantMgr::_ColEntityCache_Add(entity, 1) == entry);
        CHECK(CPlantMgr::_ColEntityCache_FindInCache(entity) == entry);
        CPlantMgr::_ColEntityCache_Remove(entity);
        CHECK(CPlantMgr::_ColEntityCache_FindInCache(entity) == nullptr);
        CHECK(listLength(CPlantMgr::m_UnusedColEntListHead) == 40);
    }

    // Sector scan: add near plant-friendly building, stamp scan
    // code before checks, skip proc objects, prune when far.
    resetWorld();
    {
        CColTriangle tris[1] = {};
        CEntity* entity = makeEntity(10, 0, 0, 13, 3);
        makeColModel(entity, 5.0f, makeColData(tris, 1));
        stub_modelInfoPtrs[3] = makeModelInfo(1, 0x200, nullptr);
        CEntity* proc = makeEntity(10, 0, 0, 13, 3);
        proc->m_nFlags.bIsProcObject = 1;
        makeColModel(proc, 5.0f, makeColData(tris, 1));
        CEntity* wrongArea = makeEntity(10, 0, 0, 7, 3);
        makeColModel(wrongArea, 5.0f, makeColData(tris, 1));
        CPtrNode nodes[3] = {{entity, &nodes[1]},
                             {proc, &nodes[2]},
                             {wrongArea, nullptr}};
        CWorld::ms_aSectors[60 * 120 + 60]
            .m_buildingPtrListArray.SetHeadPtr(&nodes[0]);
        CHECK(CPlantMgr::_ColEntityCache_Update(CVector(0, 0, 0), 0) ==
              1);
        CHECK(CPlantMgr::_ColEntityCache_FindInCache(entity) != nullptr);
        CHECK(CPlantMgr::_ColEntityCache_FindInCache(proc) == nullptr);
        CHECK(CPlantMgr::_ColEntityCache_FindInCache(wrongArea) ==
              nullptr);
        CHECK(entity->m_nScanCode == CWorld::ms_nCurrentScanCode);
        CHECK(wrongArea->m_nScanCode == CWorld::ms_nCurrentScanCode);
        CHECK(proc->m_nScanCode == 0);
        // Second scan: no duplicate.
        CHECK(CPlantMgr::_ColEntityCache_Update(CVector(0, 0, 0), 0) ==
              1);
        CHECK(listLength(CPlantMgr::m_CloseColEntListHead) == 1);
        // Far away: pruned.
        CHECK(CPlantMgr::_ColEntityCache_Update(
                  CVector(10000, 10000, 0), 0) == 1);
        CHECK(CPlantMgr::m_CloseColEntListHead == nullptr);
    }

    // Pool dry mid-scan returns 0.
    resetWorld();
    {
        CColTriangle tris[1] = {};
        stub_modelInfoPtrs[0] = makeModelInfo(1, 0x200, nullptr);
        CEntity* a = makeEntity(10, 0, 0, 13, 0);
        CEntity* b = makeEntity(20, 0, 0, 13, 0);
        makeColModel(a, 5.0f, makeColData(tris, 1));
        makeColModel(b, 5.0f, makeColData(tris, 1));
        CPtrNode nodes[2] = {{a, &nodes[1]}, {b, nullptr}};
        CWorld::ms_aSectors[60 * 120 + 60]
            .m_buildingPtrListArray.SetHeadPtr(&nodes[0]);
        CPlantColEntEntry* only = CPlantMgr::m_UnusedColEntListHead;
        only->m_pNextEntry = nullptr;
        CPlantMgr::m_UnusedColEntListHead = only;
        CHECK(CPlantMgr::_ColEntityCache_Update(CVector(0, 0, 0), 0) ==
              0);
        CHECK(listLength(CPlantMgr::m_CloseColEntListHead) == 1);
    }

    // Force update releases null-entity entries only.
    resetWorld();
    {
        CColTriangle tris[1] = {};
        CEntity* entity = makeEntity(0, 0, 0, 13, 0);
        makeColModel(entity, 5.0f, makeColData(tris, 1));
        CPlantMgr::_ColEntityCache_Add(entity, 0);
        CPlantColEntEntry* nullEntry = CPlantMgr::m_UnusedColEntListHead;
        CPlantMgr::MoveColEntToList(&CPlantMgr::m_UnusedColEntListHead,
                                    &CPlantMgr::m_CloseColEntListHead,
                                    nullEntry);
        nullEntry->m_pEntity = nullptr;
        CHECK(CPlantMgr::_ColEntityCache_Update(CVector(0, 0, 0), 1) ==
              1);
        CHECK(listLength(CPlantMgr::m_CloseColEntListHead) == 1);
        CHECK(CPlantMgr::_ColEntityCache_FindInCache(entity) != nullptr);
    }

    // Add/remove LocTris with distance + skip counter.
    resetWorld();
    {
        CColTriangle tris[2] = {};
        tris[0] = {0, 1, 2, 1, 10}; // creates plants, near
        tris[1] = {3, 4, 5, 1, 10}; // creates plants, far
        g_triVerts[0] = CVector(0, 0, 0);
        g_triVerts[1] = CVector(10, 0, 0);
        g_triVerts[2] = CVector(0, 10, 0);
        g_triVerts[3] = CVector(1000, 0, 0);
        g_triVerts[4] = CVector(1010, 0, 0);
        g_triVerts[5] = CVector(1000, 10, 0);
        CEntity* entity = makeEntity(0, 0, 0, 13, 0);
        makeColModel(entity, 5.0f, makeColData(tris, 2));
        CPlantColEntEntry* entry =
            CPlantMgr::_ColEntityCache_Add(entity, 0);
        CHECK(entry != nullptr);
        int32 all = static_cast<int32>(0xFAFAFAFAu);
        CHECK(CPlantMgr::_ProcessEntryCollisionDataSections(
                  entry, CVector(0, 0, 0), all) == 1);
        CHECK(entry->m_LocTriArray[0] != nullptr);
        CHECK(entry->m_LocTriArray[1] == nullptr);
        CHECK(entry->m_LocTriArray[0]->m_nLighting == 10);
        // Skip counter 1: triangle 0 untouched even from far away.
        CPlantMgr::_ProcessEntryCollisionDataSections_RemoveLocTris(
            entry, CVector(5000, 5000, 0), 1, 0, 1);
        CHECK(entry->m_LocTriArray[0] != nullptr);
        // Skip counter 0 from far away: released.
        CPlantMgr::_ProcessEntryCollisionDataSections_RemoveLocTris(
            entry, CVector(5000, 5000, 0), 0, 0, 1);
        CHECK(entry->m_LocTriArray[0] == nullptr);
        // Triangle-count mismatch / no data return 0.
        entry->m_nNumTris = 7;
        CHECK(CPlantMgr::_ProcessEntryCollisionDataSections(
                  entry, CVector(0, 0, 0), all) == 0);
    }

    // createsObjects retry in Remove, and Add failure paths.
    resetWorld();
    {
        CColTriangle tris[1] = {{0, 1, 2, 2, 0}}; // creates objects
        g_triVerts[0] = CVector(0, 0, 0);
        g_triVerts[1] = CVector(10, 0, 0);
        g_triVerts[2] = CVector(0, 10, 0);
        CEntity* entity = makeEntity(0, 0, 0, 13, 0);
        makeColModel(entity, 5.0f, makeColData(tris, 1));
        CPlantColEntEntry* entry =
            CPlantMgr::_ColEntityCache_Add(entity, 0);
        int32 all = static_cast<int32>(0xFAFAFAFAu);
        g_procAddResult = 0; // objects not created, no plants: release
        CPlantMgr::_ProcessEntryCollisionDataSections_AddLocTris(
            entry, CVector(0, 0, 0), all, 0, 0);
        CHECK(entry->m_LocTriArray[0] == nullptr);
        g_procAddResult = 1;
        CPlantMgr::_ProcessEntryCollisionDataSections_AddLocTris(
            entry, CVector(0, 0, 0), all, 0, 0);
        CHECK(entry->m_LocTriArray[0] != nullptr);
        CHECK(entry->m_LocTriArray[0]->m_createdObjects == 1);
        // Retry path: clear created flag, Remove near camera.
        entry->m_LocTriArray[0]->m_createdObjects = 0;
        int before = g_procAddCalls;
        CPlantMgr::_ProcessEntryCollisionDataSections_RemoveLocTris(
            entry, CVector(0, 0, 0), all, 0, 0);
        CHECK(g_procAddCalls == before + 1);
        CHECK(entry->m_LocTriArray[0]->m_createdObjects == 1);
        CHECK(entry->m_LocTriArray[0] != nullptr);
    }

    // Collision-model sections path.
    resetWorld();
    {
        CColTriangle tris[2] = {{0, 1, 2, 1, 0}, {0, 1, 2, 1, 0}};
        g_triVerts[0] = CVector(0, 0, 0);
        g_triVerts[1] = CVector(10, 0, 0);
        g_triVerts[2] = CVector(0, 10, 0);
        CEntity* entity = makeEntity(0, 0, 0, 13, 0);
        CCollisionData* data = makeColData(tris, 2);
        makeColModel(entity, 5.0f, data);
        // Two 0x1C section records before the count word.
        alignas(16) static char sectionBuf[2 * 0x1C + 4];
        std::memset(sectionBuf, 0, sizeof(sectionBuf));
        auto setSection = [&](int i, float lo, float hi, int16 first,
                              int16 last) {
            char* rec = sectionBuf + i * 0x1C;
            CVector mn(lo, lo, lo), mx(hi, hi, hi);
            std::memcpy(rec, &mn, sizeof(CVector));
            std::memcpy(rec + 0xC, &mx, sizeof(CVector));
            std::memcpy(rec + 0x18, &first, 2);
            std::memcpy(rec + 0x1A, &last, 2);
        };
        setSection(0, -10, 10, 0, 0);       // near: tri 0
        setSection(1, 1000, 1010, 1, 1);    // far: tri 1
        int32 count = 2;
        std::memcpy(sectionBuf + 2 * 0x1C, &count, 4);
        data->m_useColModelSections = 1;
        data->m_modelSec =
            reinterpret_cast<int32*>(sectionBuf + 2 * 0x1C);
        CPlantColEntEntry* entry =
            CPlantMgr::_ColEntityCache_Add(entity, 0);
        int32 all = static_cast<int32>(0xFAFAFAFAu);
        CHECK(CPlantMgr::_ProcessEntryCollisionDataSections(
                  entry, CVector(0, 0, 0), all) == 1);
        CHECK(entry->m_LocTriArray[0] != nullptr);
        CHECK(entry->m_LocTriArray[1] == nullptr);
    }

    // Update / PreUpdate plumbing.
    resetWorld();
    {
        CPlantMgr::m_scanCode = 41;
        stub_weatherWind = 0.1f;
        stub_timeMs = 0;
        g_ambient[0] = g_ambient[1] = g_ambient[2] = 0.0f;
        int scanBefore = g_grassScanCalls;
        CHECK(CPlantMgr::PreUpdateOnceForNewCameraPos(CVector(0, 0, 0)) ==
              1);
        CHECK(CPlantMgr::m_scanCode == 42);
        CHECK(g_grassScan == 42);
        CHECK(g_grassScanCalls == scanBefore + 1);
        CHECK(CPlantMgr::m_AmbientColor.r == 64);
        CHECK(CPlantMgr::Update(CVector(0, 0, 0)) == 1);
        CHECK(CPlantMgr::m_scanCode == 43);
        CHECK(CPlantMgr::_UpdateLocTris(CVector(0, 0, 0), 0) == 1);
    }

    // Shutdown: models/textures/txd/entries.
    resetWorld();
    {
        CColTriangle tris[1] = {};
        CEntity* entity = makeEntity(0, 0, 0, 13, 0);
        makeColModel(entity, 5.0f, makeColData(tris, 1));
        CPlantMgr::_ColEntityCache_Add(entity, 0);
        alignas(16) static char atomicBuf[0x40];
        alignas(16) static char frameBuf[0x40];
        std::memset(atomicBuf, 0, sizeof(atomicBuf));
        *reinterpret_cast<void**>(atomicBuf + 8) = frameBuf;
        CPlantMgr::PC_PlantModelsTab0[0] =
            reinterpret_cast<RpAtomic*>(atomicBuf);
        CPlantMgr::PC_PlantModelsTab2[3] =
            reinterpret_cast<RpAtomic*>(atomicBuf);
        *reinterpret_cast<void**>(atomicBuf + 8) = nullptr;
        CPlantMgr::PC_PlantTextureTab1[2] =
            reinterpret_cast<RwTexture*>(frameBuf);
        g_txdSlot = 9;
        int texBefore = g_textureDestroys;
        int atomicBefore = g_atomicDestroys;
        int frameBefore = g_frameDestroys;
        CPlantMgr::Shutdown();
        CHECK(CPlantMgr::m_CloseColEntListHead == nullptr);
        CHECK(CPlantMgr::PC_PlantModelsTab0[0] == nullptr);
        CHECK(CPlantMgr::PC_PlantModelsTab2[3] == nullptr);
        CHECK(CPlantMgr::PC_PlantTextureTab1[2] == nullptr);
        CHECK(g_textureDestroys == texBefore + 1);
        CHECK(g_atomicDestroys == atomicBefore + 2);
        CHECK(g_frameDestroys == frameBefore); // frame was null
        CHECK(g_txdRemovedSlot == 9);
        // With a frame: set-frame + frame destroy happen.
        *reinterpret_cast<void**>(atomicBuf + 8) = frameBuf;
        CPlantMgr::PC_PlantModelsTab0[0] =
            reinterpret_cast<RpAtomic*>(atomicBuf);
        g_txdSlot = -1;
        int removeBefore = g_txdRemoveCalls;
        CPlantMgr::Shutdown();
        CHECK(g_frameDestroys == frameBefore + 1);
        CHECK(g_txdRemoveCalls == removeBefore);
    }

    // Dbg stubs + Render + ctor/dtor.
    {
        uint32 out = 123, out2 = 456;
        CHECK(CPlantMgr::DbgRenderLocTris() == 1);
        CHECK(CPlantMgr::DbgRenderCachedEntities(&out) == 1);
        CHECK(CPlantMgr::DbgCountLocTrisAndPlants(0, &out, &out2) == 1);
        CHECK(CPlantMgr::DbgCountCachedEntities(&out) == 1);
        CHECK(out == 123 && out2 == 456);
        CPlantMgr::Render();
        CPlantMgr mgr;
        (void)mgr;
    }

    if (failures == 0)
        std::printf("test_plant_mgr: all checks passed\n");
    return failures ? 1 : 0;
}
