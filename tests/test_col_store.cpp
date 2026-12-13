// Host tests for CColStore/CTempColModels/CCollisionPlugin.
// No device, no game process. Externals are stubbed here with the
// original mangled names (asm labels) so ColStore.cpp links as-is:
// streaming/file-loader/col-accel calls are recorded, the quad tree
// keeps its items in a list and ForAllMatching visits all of them
// (the SetIf* callbacks do the real box tests), and the player ped
// is a fake buffer with the area byte at +0x4B.
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>
#include <vector>

#include "../source/game/Collision/ColStore.h"
#include "../source/game/Core/General.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

static bool Near(float a, float b) { return std::fabs(a - b) < 1e-5f; }

// ---- ColModel.cpp dependencies -------------------------------------
void* CMemoryMgr::Malloc(unsigned long size) { return std::malloc(size); }
void CMemoryMgr::Free(void* ptr) { std::free(ptr); }
void CCollision::RemoveTrianglePlanes(CCollisionData*) {}
CVector CrossProduct(const CVector& a, const CVector& b) {
    return CVector(b.y * a.z - b.z * a.y, b.z * a.x - b.x * a.z,
                   b.x * a.y - b.y * a.x);
}
bool CGeneral::SolveQuadratic(float, float, float, float&, float&) {
    return false;
}
// Vector.cpp is not linked into this test; Normalise is only reached
// through ColModel/ColPrimitives paths this test does not exercise.
void CVector::Normalise() {}
float CVector::NormaliseAndMag() { return 0; }
class CMatrix;
void CVector::FromMultiply(const CMatrix&, const CVector&) {}
void CVector::FromMultiply3X3(const CMatrix&, const CVector&) {}
static CColModel g_colModelPoolObjects[8];
static int8 g_colModelPoolBytes[8];
static CColModelPool g_colModelPool{g_colModelPoolObjects,
                                    g_colModelPoolBytes, 8, 0};
CColModelPool* CPools::ms_pColModelPool = &g_colModelPool;

// ---- ColStore.cpp externals ----------------------------------------
static CBaseModelInfo* g_modelInfos[10000];
extern CBaseModelInfo* g_modelInfoPtrs[]
    asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
CBaseModelInfo* g_modelInfoPtrs[10000];

bool g_disableStreaming asm("_ZN10CStreaming19ms_disableStreamingE");
uint8 g_aInfoForModel[(255 + 25000) * 0x14]
    asm("_ZN10CStreaming16ms_aInfoForModelE");
int32 g_currArea asm("_ZN5CGame8currAreaE");

static std::vector<int> g_requested, g_removed;
static int g_loadAllCalls = 0;
void reqModel(int32 model, int32) asm("_ZN10CStreaming12RequestModelEii");
void reqModel(int32 model, int32) { g_requested.push_back(model); }
void remModel(int32 model) asm("_ZN10CStreaming11RemoveModelEi");
void remModel(int32 model) { g_removed.push_back(model); }
void loadAllReq(bool) asm("_ZN10CStreaming22LoadAllRequestedModelsEb");
void loadAllReq(bool) { ++g_loadAllCalls; }

static int g_loadFileNameCalls = 0, g_loadFileBufCalls = 0,
           g_loadFileFirstCalls = 0;
static bool g_loadFileResult = true;
void loadColFileName(const char*, uint8)
    asm("_ZN11CFileLoader17LoadCollisionFileEPKch");
void loadColFileName(const char*, uint8) { ++g_loadFileNameCalls; }
bool loadColFileBuf(uint8*, uint32, uint8)
    asm("_ZN11CFileLoader17LoadCollisionFileEPhjh");
bool loadColFileBuf(uint8*, uint32, uint8) {
    ++g_loadFileBufCalls;
    return g_loadFileResult;
}
bool loadColFileFirst(uint8*, uint32, uint8)
    asm("_ZN11CFileLoader26LoadCollisionFileFirstTimeEPhjh");
bool loadColFileFirst(uint8*, uint32, uint8) {
    ++g_loadFileFirstCalls;
    return g_loadFileResult;
}
static int g_modelLoadKind = 0;  // 1 plain, 2 ver2, 3 ver3
static uint32 g_modelLoadSize = 0;
static const uint8* g_modelLoadBuf = nullptr;
void loadColModel(uint8* buf, CColModel&, const char*)
    asm("_ZN11CFileLoader18LoadCollisionModelEPhR9CColModelPKc");
void loadColModel(uint8* buf, CColModel&, const char*) {
    g_modelLoadKind = 1;
    g_modelLoadBuf = buf;
}
void loadColModel2(uint8* buf, uint32 size, CColModel&, const char*)
    asm("_ZN11CFileLoader22LoadCollisionModelVer2EPhjR9CColModelPKc");
void loadColModel2(uint8* buf, uint32 size, CColModel&, const char*) {
    g_modelLoadKind = 2;
    g_modelLoadBuf = buf;
    g_modelLoadSize = size;
}
void loadColModel3(uint8* buf, uint32 size, CColModel&, const char*)
    asm("_ZN11CFileLoader22LoadCollisionModelVer3EPhjR9CColModelPKc");
void loadColModel3(uint8* buf, uint32 size, CColModel&, const char*) {
    g_modelLoadKind = 3;
    g_modelLoadBuf = buf;
    g_modelLoadSize = size;
}

static bool g_cacheLoading = false;
static int g_cacheLoadCalls = 0, g_addColDefCalls = 0, g_getColDefCalls = 0;
bool isCache() asm("_ZN9CColAccel14isCacheLoadingEv");
bool isCache() { return g_cacheLoading; }
void cacheLoad() asm("_ZN9CColAccel12cacheLoadColEv");
void cacheLoad() { ++g_cacheLoadCalls; }
void addColDef(ColDef) asm("_ZN9CColAccel9addColDefE6ColDef");
void addColDef(ColDef) { ++g_addColDefCalls; }
void getColDef(ColDef& def) asm("_ZN9CColAccel9getColDefER6ColDef");
void getColDef(ColDef& def) {
    ++g_getColDefCalls;
    def.bb = CRect{-500, 500, 500, -500};
}

static int g_scratchLocks = 0, g_scratchReleases = 0;
void lockScratch() asm("_ZN10CMemoryMgr14LockScratchPadEv");
void lockScratch() { ++g_scratchLocks; }
void releaseScratch() asm("_ZN10CMemoryMgr17ReleaseScratchPadEv");
void releaseScratch() { ++g_scratchReleases; }
uint8 PC_Scratch[4096] asm("PC_Scratch");
static const uint8* g_streamData = nullptr;
uint32 RwStreamRead(RwStream*, void* buffer, uint32 size) {
    std::memcpy(buffer, g_streamData, size);
    return size;
}

static uint32 g_pluginId = 0;
static void* (*g_pluginCtor)(void*, int32, int32) = nullptr;
static RwStream* (*g_pluginRead)(RwStream*, int32, void*, int32, int32) =
    nullptr;
static RwStream* (*g_pluginWrite)(RwStream*, int32, const void*, int32,
                                   int32) = nullptr;
static int32 (*g_pluginGetSize)(const void*, int32, int32) = nullptr;
int32 RpClumpRegisterPlugin(int32, uint32 id,
                            void* (*ctor)(void*, int32, int32),
                            void* (*)(void*, int32, int32),
                            void* (*)(void*, const void*, int32, int32)) {
    g_pluginId = id;
    g_pluginCtor = ctor;
    return 0;
}
int32 RpClumpRegisterPluginStream(
    uint32, RwStream* (*read)(RwStream*, int32, void*, int32, int32),
    RwStream* (*write)(RwStream*, int32, const void*, int32, int32),
    int32 (*getSize)(const void*, int32, int32)) {
    g_pluginRead = read;
    g_pluginWrite = write;
    g_pluginGetSize = getSize;
    return 0;
}

uint8 TheCamera[16] asm("TheCamera");
static int32 g_fadeStatus = 1;
int32 fadeStatus(void*) asm("_ZN7CCamera19GetScreenFadeStatusEv");
int32 fadeStatus(void*) { return g_fadeStatus; }
uint8 FrontEndMenuManager[16] asm("FrontEndMenuManager");
static int g_messageCalls = 0;
void messageScreen(void*, char*, bool, bool)
    asm("_ZN12CMenuManager13MessageScreenEPcbb");
void messageScreen(void*, char*, bool, bool) { ++g_messageCalls; }
static int g_timerSuspends = 0, g_timerResumes = 0;
void timerSuspend() asm("_ZN6CTimer7SuspendEv");
void timerSuspend() { ++g_timerSuspends; }
void timerResume() asm("_ZN6CTimer6ResumeEv");
void timerResume() { ++g_timerResumes; }

struct MissionEntry {
    uint8 type;
    uint8 pad[3];
    int32 handle;
};
MissionEntry g_mission[75] asm("_ZN11CTheScripts14MissionCleanUpE");

struct EntityPool {
    uint8* objects;
    int8* byteMap;
};
static uint8 g_pedObjects[4 * 0x9C8];
static int8 g_pedBytes[4];
static EntityPool g_pedPool{g_pedObjects, g_pedBytes};
EntityPool* g_pPedPool asm("_ZN6CPools11ms_pPedPoolE");
static uint8 g_vehicleObjects[4 * 0xC68];
static int8 g_vehicleBytes[4];
static EntityPool g_vehiclePool{g_vehicleObjects, g_vehicleBytes};
EntityPool* g_pVehiclePool asm("_ZN6CPools15ms_pVehiclePoolE");

static uint8 g_fakePed[0x600];
static bool g_hasPed = false;
static uint8 g_fakeVehicle[0x100];
static bool g_hasVehicle = false;
class CPed;
class CVehicle;
CPed* FindPlayerPed(int32) {
    return g_hasPed ? reinterpret_cast<CPed*>(g_fakePed) : nullptr;
}
CVehicle* FindPlayerVehicle(int32, bool) {
    return g_hasVehicle ? reinterpret_cast<CVehicle*>(g_fakeVehicle)
                        : nullptr;
}

void CBaseModelInfo::SetColModel(CColModel* colModel, bool) {
    m_pColModel = colModel;
}

// ---- Quad tree stub -------------------------------------------------
static std::vector<void*> g_quadItems;
static int g_quadDeletes = 0;
static CRect g_quadRect;
static int32 g_quadDepth = -1;
CQuadTreeNode::CQuadTreeNode(const CRect& rect, int32 depth)
    : m_rect(rect), m_DataItems(nullptr), mp_Children{}, m_Depth(depth),
      m_pad(0) {
    g_quadRect = rect;
    g_quadDepth = depth;
}
CQuadTreeNode::~CQuadTreeNode() {}
void* CQuadTreeNode::operator new(std::size_t size) {
    return ::operator new(size);
}
void CQuadTreeNode::operator delete(void* ptr) { ::operator delete(ptr); }
void CQuadTreeNode::AddItem(void* item, const CRect&) {
    g_quadItems.push_back(item);
}
void CQuadTreeNode::DeleteItem(void*) { ++g_quadDeletes; }
void CQuadTreeNode::ForAllMatching(
    const CVector2D& point,
    void (*callback)(const CVector2D&, void*)) {
    for (void* item : g_quadItems)
        callback(point, item);
}

int main() {
    std::memset(g_colModelPoolBytes, 0x80, sizeof(g_colModelPoolBytes));
    g_pPedPool = &g_pedPool;
    g_pVehiclePool = &g_vehiclePool;
    (void)g_modelInfos;

    // SetIf* callbacks with entityAreaCode == 0 (initial state).
    {
        ColDef def{};
        def.bb = CRect{-100, 100, 100, -100};
        CVector2D inside(0, 0), outside(200, 0);
        SetIfCollisionIsRequired(inside, &def);
        CHECK(def.required);
        def.required = false;
        SetIfCollisionIsRequired(outside, &def);
        CHECK(!def.required);
        def.interior = true;  // skipped outside an interior
        SetIfCollisionIsRequired(inside, &def);
        CHECK(!def.required);
        SetIfInteriorCollisionIsRequired(inside, &def);
        CHECK(def.required);
        def.required = false;
        def.interior = false;
        SetIfInteriorCollisionIsRequired(inside, &def);
        CHECK(!def.required);
        // ReducedBB: shrunk to [-20,20]; entityAreaCode 0 matches
        // non-interior only.
        SetIfCollisionIsRequiredReducedBB(CVector2D(50, 0), &def);
        CHECK(!def.required);
        SetIfCollisionIsRequiredReducedBB(inside, &def);
        CHECK(def.required);
        def.required = false;
        def.interior = true;
        SetIfCollisionIsRequiredReducedBB(inside, &def);
        CHECK(!def.required);
    }

    // Initialise: pool of 255, "generic" in slot 1, quad tree rect.
    CColStore::Initialise();
    CHECK(CColStore::ms_pColPool && CColStore::ms_pColPool->m_nSize == 255);
    CHECK(CColStore::ms_pQuadTree != nullptr);
    CHECK(Near(g_quadRect.left, -3000) && Near(g_quadRect.top, 3000) &&
          g_quadDepth == 3);
    ColDef& generic = CColStore::ms_pColPool->m_pObjects[1];
    CHECK(CColStore::IsValidSlot(1) && !CColStore::IsValidSlot(0));
    CHECK(generic.firstModel == 32767 && generic.lastModel == -32768);
    CHECK(Near(generic.bb.left, 1000000) && Near(generic.bb.top, -1000000));
    CHECK(generic.name[0] == '\0');  // name never stored (quirk)
    CHECK(CColStore::FindColSlot("generic") == -1);

    // AddColSlot classification.
    int32 proc = CColStore::AddColSlot("ProcObj");
    CHECK(CColStore::ms_pColPool->m_pObjects[proc].inMemoryAlways);
    int32 intLa = CColStore::AddColSlot("int_la_extra");
    CHECK(CColStore::ms_pColPool->m_pObjects[intLa].interior);
    int32 props = CColStore::AddColSlot("props2");
    CHECK(CColStore::ms_pColPool->m_pObjects[props].interior);
    int32 propsX = CColStore::AddColSlot("propsx");
    CHECK(!CColStore::ms_pColPool->m_pObjects[propsX].interior);
    int32 genInt = CColStore::AddColSlot("gen_int3x");
    CHECK(CColStore::ms_pColPool->m_pObjects[genInt].interior);

    // Refcount + model range + bounding box reference.
    CColStore::AddRef(proc);
    CColStore::AddRef(proc);
    CColStore::RemoveRef(proc);
    CHECK(CColStore::ms_pColPool->m_pObjects[proc].refCount == 1);
    CColStore::IncludeModelIndex(proc, 500);
    CColStore::IncludeModelIndex(proc, 300);
    CColStore::IncludeModelIndex(proc, 400);
    CHECK(CColStore::GetFirstModel(proc) == 300);
    CHECK(CColStore::GetLastModel(proc) == 500);
    CColStore::GetBoundingBox(proc) = CRect{-1000, 1000, 1000, -1000};

    // LoadCol variants.
    uint8 buffer[16] = {};
    CColStore::LoadCol(proc, "procobj.col");
    CHECK(g_loadFileNameCalls == 1);
    CHECK(CColStore::ms_pColPool->m_pObjects[proc].loaded);
    int32 fresh = CColStore::AddColSlot("fresh");
    g_loadFileResult = false;
    CHECK(!CColStore::LoadCol(fresh, buffer, 16));
    CHECK(g_loadFileFirstCalls == 1);  // no models yet
    CHECK(!CColStore::ms_pColPool->m_pObjects[fresh].loaded);
    CColStore::IncludeModelIndex(fresh, 10);
    g_loadFileResult = true;
    CHECK(CColStore::LoadCol(fresh, buffer, 16));
    CHECK(g_loadFileBufCalls == 1);
    CHECK(CColStore::ms_pColPool->m_pObjects[fresh].loaded);

    // RemoveCol unloads matching models only.
    {
        static CColModel model;
        model.AllocateData(1, 0, 0, 0, 0, false);
        model.m_level = static_cast<uint8>(proc);
        static CBaseModelInfo info;
        info.m_flags = 0x80;
        info.m_pColModel = &model;
        g_modelInfoPtrs[400] = &info;
        CColStore::RemoveCol(proc);
        CHECK(!CColStore::ms_pColPool->m_pObjects[proc].loaded);
        CHECK(model.GetCollisionData() == nullptr);
        g_modelInfoPtrs[400] = nullptr;
    }

    // BoundingBoxesPostProcess grows boxes and fills the quad tree.
    g_quadItems.clear();
    CColStore::BoundingBoxesPostProcess();
    CHECK(Near(CColStore::GetBoundingBox(proc).left, -1120));
    CHECK(g_addColDefCalls > 0);
    CHECK(!g_quadItems.empty());

    // RequestCollision / HasCollisionLoaded around the origin.
    g_currArea = 0;
    g_requested.clear();
    CColStore::RequestCollision(CVector(0, 0, 0), 0);
    bool procRequested = false;
    for (int model : g_requested)
        procRequested |= model == proc + 25000;
    CHECK(procRequested);
    CHECK(!CColStore::ms_pColPool->m_pObjects[proc].required);
    CHECK(!CColStore::HasCollisionLoaded(CVector(0, 0, 0), 0));
    CColStore::ms_pColPool->m_pObjects[proc].loaded = true;
    // Other slots have inverted boxes; only proc can be required.
    CHECK(CColStore::HasCollisionLoaded(CVector(0, 0, 0), 0));

    // EnsureCollisionIsInMemory loads with the LOADCOL screen.
    g_aInfoForModel[(proc + 25000) * 0x14] = 0;
    g_fadeStatus = 0;
    g_requested.clear();
    int loadAllBefore = g_loadAllCalls;
    CColStore::EnsureCollisionIsInMemory(CVector(0, 0, 0));
    CHECK(g_messageCalls == 1 && g_timerSuspends == 1 &&
          g_timerResumes == 1);
    CHECK(g_loadAllCalls == loadAllBefore + 1);
    g_aInfoForModel[(proc + 25000) * 0x14] = 1;  // already loaded
    CColStore::EnsureCollisionIsInMemory(CVector(0, 0, 0));
    CHECK(g_messageCalls == 1);

    // LoadCollision: required+unloaded slot requested, stale slot
    // removed, gCheckCollisionPosn cleared when arg2 is false.
    {
        ColDef& def = CColStore::ms_pColPool->m_pObjects[proc];
        def.loaded = false;
        def.refCount = 0;
        ColDef& stale = CColStore::ms_pColPool->m_pObjects[fresh];
        stale.bb = CRect{1000000, -1000000, -1000000, 1000000};
        stale.loaded = true;
        stale.inMemoryAlways = false;
        stale.refCount = 0;
        g_requested.clear();
        g_removed.clear();
        CColStore::AddCollisionNeededAtPosn(CVector(0, 0, 0));
        CColStore::LoadCollision(CVector(0, 0, 0), false);
        bool requested = false, removed = false;
        for (int model : g_requested) requested |= model == proc + 25000;
        for (int model : g_removed) removed |= model == fresh + 25000;
        CHECK(requested && removed);
        CHECK(!def.required);
    }

    // RemoveAllCollision / LoadAll* / cache path.
    g_removed.clear();
    CColStore::RemoveAllCollision();
    CHECK(!g_removed.empty());
    g_cacheLoading = true;
    CColStore::LoadAllBoundingBoxes();
    CHECK(g_cacheLoadCalls == 1);
    g_cacheLoading = false;
    g_requested.clear();
    CColStore::LoadAllCollision();
    CHECK(!g_requested.empty());

    // RemoveColSlot frees the slot for reuse.
    int deletesBefore = g_quadDeletes;
    CColStore::RemoveColSlot(fresh);
    CHECK(g_quadDeletes == deletesBefore + 1);
    CHECK(!CColStore::IsValidSlot(fresh));
    // The pool scan starts after m_nFirstFree, so the just-freed
    // slot is not reused until the scan wraps (TERAMATI).
    int32 reused = CColStore::AddColSlot("reused");
    CHECK(reused == fresh + 1);
    CHECK(!CColStore::IsValidSlot(fresh));

    // Shutdown releases pool and quad tree.
    CColStore::Shutdown();
    CHECK(CColStore::ms_pColPool == nullptr);
    CHECK(CColStore::ms_pQuadTree == nullptr);

    // CTempColModels.
    CTempColModels::Initialise();
    CHECK(Near(CTempColModels::ms_colModelBBox.m_sphereBound.m_fRadius, 2));
    CHECK(Near(CTempColModels::ms_colModelCutObj[4].m_boxBound.m_vecMax.x, 2));
    CHECK(Near(CTempColModels::ms_colModelCutObj[5].m_boxBound.m_vecMin.x,
               1));  // untouched: inverted unit box from the ctor
    CCollisionData* ped1 = CTempColModels::ms_colModelPed1.GetCollisionData();
    CHECK(ped1 && ped1->m_nNoOfSpheres == 3);
    CHECK(Near(ped1->m_pSphereArray[0].m_vecCentre.z, -0.2f));
    CHECK(ped1->m_pSphereArray[0].m_data.m_nSurfaceType == 0x3E);
    CHECK(ped1->m_pSphereArray[0].m_data.m_lighting == 0xFF);
    CHECK(ped1->m_nNoOfLines == 0);  // quirk: lines filled, count zeroed
    CHECK(Near(ped1->m_pLineArray[0].m_vecEnd.z, -1));
    CCollisionData* ped2 = CTempColModels::ms_colModelPed2.GetCollisionData();
    CHECK(ped2 && ped2->m_nNoOfSpheres == 9);
    CHECK(Near(ped2->m_pSphereArray[3].m_fRadius, 0.13f));
    CHECK(Near(CTempColModels::ms_colModelDoor1.m_boxBound.m_vecMin.y, 0));
    CHECK(Near(CTempColModels::ms_colModelDoor1.m_boxBound.m_vecMax.y,
               -1.2f));
    CCollisionData* wheel =
        CTempColModels::ms_colModelWheel1.GetCollisionData();
    CHECK(wheel && Near(wheel->m_pSphereArray[0].m_vecCentre.x, -0.3f));
    CHECK(Near(CTempColModels::ms_colModelWeapon.m_boxBound.m_vecMax.x,
               0.25f));
    CHECK(Near(CTempColModels::ms_colModelWeapon.m_sphereBound.m_fRadius,
               0.25f));
    CHECK(CTempColModels::ms_colModelWeapon.GetCollisionData() == nullptr);
    CTempColModels::Shutdown();
    CHECK(CTempColModels::ms_colModelPed1.GetCollisionData() == nullptr);

    // CCollisionPlugin.
    CHECK(CCollisionPlugin::PluginAttach());
    CHECK(g_pluginId == 0x253F2FA);
    int dummy = 0;
    CHECK(g_pluginCtor(&dummy, 0, 0) == &dummy);
    CHECK(ClumpCollisionCopyConstructor(&dummy, nullptr, 0, 0) == &dummy);
    CHECK(ClumpCollisionDestructor(&dummy, 0, 0) == &dummy);
    CHECK(g_pluginGetSize(nullptr, 0, 0) == -1);
    RwStream* stream = reinterpret_cast<RwStream*>(&dummy);
    CHECK(g_pluginWrite(stream, 0, nullptr, 0, 0) == stream);

    static CClumpModelInfo clumpInfo;
    clumpInfo.m_flags = 0;
    clumpInfo.m_pColModel = nullptr;
    CCollisionPlugin::SetModelInfo(&clumpInfo);
    auto runStream = [&](const char* magic, uint32 dataSize) {
        static uint8 data[64];
        std::memset(data, 0, sizeof(data));
        std::memcpy(data, magic, 4);
        std::memcpy(data + 4, &dataSize, 4);
        g_streamData = data;
        g_modelLoadKind = 0;
        RwStream* out = g_pluginRead(stream, 64, nullptr, 0, 0);
        CHECK(out == stream);
    };
    runStream("COL2", 0x40);
    CHECK(g_modelLoadKind == 2 && g_modelLoadSize == 0x40 - 0x18);
    CHECK(g_modelLoadBuf == PC_Scratch + 0x20);
    CHECK(clumpInfo.m_pColModel != nullptr);
    CHECK(clumpInfo.m_flags & 0x800);
    runStream("COL3", 0x30);
    CHECK(g_modelLoadKind == 3 && g_modelLoadSize == 0x30 - 0x18);
    runStream("COLL", 0);
    CHECK(g_modelLoadKind == 1 && g_modelLoadBuf == PC_Scratch + 0x20);
    runStream("XXXX", 0);
    CHECK(g_modelLoadKind == 1 && g_modelLoadBuf == PC_Scratch);
    CHECK(g_scratchLocks == 4 && g_scratchReleases == 4);

    if (failures == 0)
        std::printf("test_col_store: PASS\n");
    return failures ? 1 : 0;
}
