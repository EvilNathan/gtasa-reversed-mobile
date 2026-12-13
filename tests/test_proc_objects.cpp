// Host tests for ProcObjects + BreakObject. No device, no game
// process. Externals are stubbed here with the original mangled
// names; List_c gets a simple intrusive-list implementation.
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "../source/game/Objects/Object.h"
#include "../source/game/Objects/ProcObjects.h"

// ---- recording state ------------------------------------------------
static int g_renderBegin = 0, g_renderEnd = 0, g_renderTri = 0;
static int g_lastAlpha = -1;
static int g_renderStates[16];
static int g_dustParticles = 0, g_sparks = 0, g_sparkCount = 0;
static int g_worldAdd = 0, g_worldRemove = 0;
static int g_textureDestroy = 0, g_matrixRotate = 0;
static bool g_verticalHit = true;
static bool g_visionFx = false;
static std::vector<std::string> g_fileLines;
static std::size_t g_fileNext = 0;
static std::string g_fileCurrent;

// ---- List_c / ListItem_c stubs --------------------------------------
ListItem_c::ListItem_c() : m_prev(nullptr), m_next(nullptr) {}
ListItem_c::~ListItem_c() {}
List_c::List_c() : m_head(nullptr), m_tail(nullptr), m_numItems(0) {}
List_c::~List_c() {}
int32 List_c::AddItem(ListItem_c* item) {
    item->m_prev = m_tail;
    item->m_next = nullptr;
    if (m_tail) m_tail->m_next = item; else m_head = item;
    m_tail = item;
    return ++m_numItems;
}
int32 List_c::RemoveItem(ListItem_c* item) {
    if (item->m_prev) item->m_prev->m_next = item->m_next;
    else m_head = item->m_next;
    if (item->m_next) item->m_next->m_prev = item->m_prev;
    else m_tail = item->m_prev;
    item->m_prev = item->m_next = nullptr;
    return --m_numItems;
}
ListItem_c* List_c::RemoveHead() {
    if (!m_head) return nullptr;
    ListItem_c* item = m_head;
    RemoveItem(item);
    return item;
}
int32 List_c::RemoveAll() {
    m_head = m_tail = nullptr;
    m_numItems = 0;
    return 0;
}

// ---- globals ---------------------------------------------------------
ProcObjectMan_c g_procObjMan;
BreakManager_c g_breakMan;
SurfaceInfos_c g_surfaceInfos;
float AmbientLightColourForFrame[3] = {1.0f, 0.5f, 0.0f};
int32 g_BreakablePlugin = 0;
static uint8 g_cameraStorage[0x100];
uint8* cameraBytes() { return g_cameraStorage; }
extern "C" uint8 TheCameraAlias[0x100];
uint8 TheCameraAlias[0x100] asm("TheCamera");

struct FxStorage {
    uint8 pad[0x48];
    void* dust;
};
extern "C" FxStorage g_fxAlias asm("g_fx");
FxStorage g_fxAlias;

// ---- SurfaceInfos / ModelInfo stubs ----------------------------------
SurfaceInfos_c::SurfaceInfos_c() {}
SurfaceInfos_c::~SurfaceInfos_c() {}
uint32 SurfaceInfos_c::GetSurfaceIdFromName(char* name) {
    return std::strcmp(name, "GRASS") == 0 ? 7 : 0;
}
bool8 SurfaceInfos_c::IsWater(uint32 surfaceId) {
    return surfaceId == 7 ? 1 : 0;
}

static uint8 g_modelInfoStorage[0x48];
static uint8 g_colModelStorage[0x60];
// ms_modelInfoPtrs is an array in BSS, not a pointer variable.
extern "C" CBaseModelInfo* msModelInfoPtrsAlias[20000]
    asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
CBaseModelInfo* msModelInfoPtrsAlias[20000];

static bool g_modelKnown = true;
void* stubGetModelInfo(const char*, int32* index)
    asm("_ZN10CModelInfo12GetModelInfoEPKcPi");
void* stubGetModelInfo(const char*, int32* index) {
    if (!g_modelKnown) return nullptr;
    *index = 42;
    return g_modelInfoStorage;
}

static void setupModelInfo(int16 dynamicIndex) {
    std::memset(g_modelInfoStorage, 0, sizeof(g_modelInfoStorage));
    std::memset(g_colModelStorage, 0, sizeof(g_colModelStorage));
    auto* info = reinterpret_cast<CBaseModelInfo*>(g_modelInfoStorage);
    info->m_dynamicIndex = dynamicIndex;
    info->m_pColModel =
        reinterpret_cast<CColModel*>(g_colModelStorage);
    info->m_pColModel->m_boxBound.m_vecMin = CVector(-1, -2, -3);
    info->m_pColModel->m_boxBound.m_vecMax = CVector(1, 2, 3);
    msModelInfoPtrsAlias[42] = info;
}

CBaseModelInfo::CBaseModelInfo() {}
CAtomicModelInfo* CBaseModelInfo::AsAtomicModelInfoPtr() {
    return nullptr;
}
CDamageAtomicModelInfo*
CBaseModelInfo::AsDamageAtomicModelInfoPtr() { return nullptr; }
CLodAtomicModelInfo* CBaseModelInfo::AsLodAtomicModelInfoPtr() {
    return nullptr;
}
CTimeInfo* CBaseModelInfo::GetTimeInfo() { return nullptr; }
void CBaseModelInfo::Init() {}
void CBaseModelInfo::Shutdown() {}
void CBaseModelInfo::SetAnimFile(const char*) {}
void CBaseModelInfo::ConvertAnimFileIndex() {}
u_native CBaseModelInfo::GetAnimFileIndex() {
    return static_cast<u_native>(-1);
}

// ---- CEntity / CPlaceable / CMatrix stubs ----------------------------
CPlaceable::CPlaceable() : m_pMat(nullptr) {}
CPlaceable::~CPlaceable() {}
void CPlaceable::AllocateStaticMatrix() {
    if (!m_pMat) m_pMat = new CMatrix();
}
void CPlaceable::SetMatrix(const CMatrix& matrix) {
    if (!m_pMat) m_pMat = new CMatrix();
    *m_pMat = matrix;
}
void CSimpleTransform::UpdateRwMatrix(RwMatrixTag*) const {}

CEntity::CEntity() {}
CEntity::~CEntity() {}
void CEntity::Add() {}
void CEntity::Add(const CRect&) {}
void CEntity::Remove() {}
void CEntity::SetIsStatic(bool) {}
void CEntity::SetModelIndex(uint32) {}
void CEntity::SetModelIndexNoCreate(uint32 index) {
    m_nModelIndex = static_cast<int16>(index);
}
void CEntity::CreateRwObject() {}
void CEntity::DeleteRwObject() {}
CRect CEntity::GetBoundRect() const { return CRect(); }
void CEntity::ProcessControl() {}
void CEntity::ProcessCollision() {}
void CEntity::ProcessShift() {}
bool CEntity::TestCollision(bool) { return false; }
void CEntity::Teleport(CVector, uint8) {}
void CEntity::SpecialEntityPreCollisionStuff(CPhysical*, bool,
                                             bool&, bool&, bool&,
                                             bool&) {}
uint8 CEntity::SpecialEntityCalcCollisionSteps(bool&, bool&) {
    return 1;
}
void CEntity::PreRender() {}
void CEntity::Render() {}
bool CEntity::SetupLighting() { return false; }
void CEntity::RemoveLighting(bool) {}
void CEntity::FlagToDestroyWhenNextProcessed() {}
void CEntity::UpdateRwFrame() {}

CMatrix::CMatrix(const CMatrix& other) { *this = other; }
CMatrix::CMatrix(RwMatrixTag* matrix, bool) {
    std::memcpy(this, matrix, sizeof(RwMatrixTag));
    m_pRwMat = matrix;
    m_owner = 0;
}
CMatrix::~CMatrix() {}
CMatrix& CMatrix::operator=(const CMatrix& other) {
    std::memcpy(this, &other, sizeof(CMatrix));
    return *this;
}
void CMatrix::SetRotate(float, float, float) {
    tx = ty = tz = 0.0f;
}
void CMatrix::UpdateRW() const {
    if (m_pRwMat) std::memcpy(m_pRwMat, static_cast<const void*>(this), sizeof(RwMatrixTag));
}
void CMatrix::UpdateRwMatrix(RwMatrixTag* matrix) const {
    std::memcpy(matrix, static_cast<const void*>(this), sizeof(RwMatrixTag));
}
CVector operator*(const CMatrix& m, const CVector& v) {
    return CVector(m.tx + m.xx * v.x + m.xy * v.y + m.xz * v.z,
                   m.ty + m.yx * v.x + m.yy * v.y + m.yz * v.z,
                   m.tz + m.zx * v.x + m.zy * v.y + m.zz * v.z);
}
CVector CrossProduct(const CVector& a, const CVector& b) {
    return CVector(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z,
                   a.x * b.y - a.y * b.x);
}
void CVector::Normalise() {
    float mag = x * x + y * y + z * z;
    if (mag > 0.0f) {
        float inv = 1.0f / std::sqrt(mag);
        x *= inv; y *= inv; z *= inv;
    } else {
        x = 1.0f;
    }
}

// Fake entity used for both CObject and CBuilding creation.
struct FakeEntity : CEntity {
    // Entities come from the malloc-backed pool stubs below.
    static void operator delete(void* ptr) { std::free(ptr); }
    static void operator delete(void* ptr, std::size_t) {
        std::free(ptr);
    }
    ~FakeEntity() override { delete m_pMat; }
    void DeleteRwObject() override {}
};
static FakeEntity* makeFakeEntity(void* memory) {
    auto* entity = new (memory) FakeEntity();
    entity->m_pRwObject = nullptr;
    entity->m_pMat = nullptr;
    std::memset(&entity->m_nFlags, 0, sizeof(entity->m_nFlags));
    entity->m_info.nType = 4;
    entity->m_info.nStatus = 0;
    return entity;
}

CPhysical::CPhysical() {}
CPhysical::~CPhysical() {}
void CPhysical::Add() {}
void CPhysical::Remove() {}
CRect CPhysical::GetBoundRect() const { return CRect(); }
void CPhysical::ProcessControl() {}
void CPhysical::ProcessCollision() {}
void CPhysical::ProcessShift() {}
bool CPhysical::TestCollision(bool) { return false; }
uint16 CObject::nNoTempObjects = 0;
void* CObject::operator new(std::size_t size) throw() {
    return std::malloc(size);
}
void CObject::operator delete(void* ptr) { std::free(ptr); }
CObject::~CObject() {}
void CObject::SetIsStatic(bool) {}
void CObject::CreateRwObject() {}
void CObject::ProcessControl() {}
void CObject::Teleport(CVector, uint8) {}
void CObject::SpecialEntityPreCollisionStuff(CPhysical*, bool,
                                             bool&, bool&, bool&,
                                             bool&) {}
uint8 CObject::SpecialEntityCalcCollisionSteps(bool&, bool&) {
    return 1;
}
void CObject::PreRender() {}
void CObject::Render() {}
bool CObject::SetupLighting() { return false; }
void CObject::RemoveLighting(bool) {}
CObject::CObject(int32 modelIndex, bool) {
    makeFakeEntity(this);
    m_nModelIndex = static_cast<int16>(modelIndex);
}

void* stubBuildingNew(std::size_t size) asm("_ZN9CBuildingnwEm");
void* stubBuildingNew(std::size_t size) { return std::malloc(size); }
void stubBuildingCtor(void* self) asm("_ZN9CBuildingC1Ev");
void stubBuildingCtor(void* self) {
    makeFakeEntity(self)->m_info.nType = 1;
}

static uint8 g_buildingPool[0x20], g_objectPool[0x20];
extern "C" void* buildingPoolAlias
    asm("_ZN6CPools16ms_pBuildingPoolE");
void* buildingPoolAlias = g_buildingPool;
extern "C" void* objectPoolAlias asm("_ZN6CPools14ms_pObjectPoolE");
void* objectPoolAlias = g_objectPool;

class CGame {
public:
    static int32 currArea;
};
int32 CGame::currArea = 3;

// ---- world / fx / render stubs ---------------------------------------
void stubWorldAdd(CEntity*) asm("_ZN6CWorld3AddEP7CEntity");
void stubWorldAdd(CEntity*) { ++g_worldAdd; }
void stubWorldRemove(CEntity*) asm("_ZN6CWorld6RemoveEP7CEntity");
void stubWorldRemove(CEntity*) { ++g_worldRemove; }
bool stubProcessVerticalLine(const CVector&, float,
                             CColPoint& colPoint, CEntity*&,
                             bool, bool, bool, bool, bool, bool,
                             void*)
    asm("_ZN6CWorld19ProcessVerticalLineERK7CVectorfR9CColPoint"
        "RP7CEntitybbbbbbP15CStoredCollPoly");
bool stubProcessVerticalLine(const CVector&, float,
                             CColPoint& colPoint, CEntity*&, bool,
                             bool, bool, bool, bool, bool, void*) {
    colPoint.m_vecPosition = CVector(0, 0, 5.0f);
    colPoint.m_vecNormal = CVector(0, 0, 1);
    return g_verticalHit;
}

void stubDebugLog(const char*, ...) asm("_ZN6CDebug8DebugLogEPKcz");
void stubDebugLog(const char*, ...) {}

unsigned long long stubOpenFile(const char*, const char*)
    asm("_ZN8CFileMgr8OpenFileEPKcS1_");
unsigned long long stubOpenFile(const char*, const char*) {
    g_fileNext = 0;
    return 1;
}
void stubCloseFile(unsigned long long)
    asm("_ZN8CFileMgr9CloseFileEy");
void stubCloseFile(unsigned long long) {}
char* stubLoadLine(unsigned long long)
    asm("_ZN11CFileLoader8LoadLineEy");
char* stubLoadLine(unsigned long long) {
    if (g_fileNext >= g_fileLines.size()) return nullptr;
    g_fileCurrent = g_fileLines[g_fileNext++];
    return g_fileCurrent.data();
}

bool stubIsVisionFx() asm("_ZN12CPostEffects16IsVisionFXActiveEv");
bool stubIsVisionFx() { return g_visionFx; }

void stubFxPrtMultCtor(void* self, float a, float b, float c,
                       float d, float e, float f, float g)
    asm("_ZN11FxPrtMult_cC1Efffffff");
void stubFxPrtMultCtor(void* self, float a, float b, float c,
                       float d, float e, float f, float g) {
    float values[7] = {a, b, c, d, e, f, g};
    std::memcpy(self, values, sizeof(values));
}
void stubAddParticle(void*, RwV3d*, RwV3d*, float, void*, float,
                     float, float, uint8)
    asm("_ZN10FxSystem_c11AddParticleEP5RwV3dS1_fP11FxPrtMult_c"
        "fffh");
void stubAddParticle(void*, RwV3d*, RwV3d*, float, void*, float,
                     float, float, uint8) {
    ++g_dustParticles;
}
void stubAddSparks(void*, CVector&, CVector&, float, int32 count,
                   CVector, uint8, float, float)
    asm("_ZN4Fx_c9AddSparksER7CVectorS1_fiS0_hff");
void stubAddSparks(void*, CVector&, CVector&, float, int32 count,
                   CVector, uint8, float, float) {
    ++g_sparks;
    g_sparkCount = count;
}

// ---- RenderWare stubs --------------------------------------------------
struct RwFrame {};
enum RwRenderState : int32;
enum RwOpCombineType : int32;
static RwMatrixTag g_ltm;
RwMatrixTag* RwFrameGetLTM(RwFrame*) { return &g_ltm; }
RwMatrixTag* RwMatrixRotate(RwMatrixTag* matrix, const RwV3d*,
                            float, RwOpCombineType) {
    ++g_matrixRotate;
    return matrix;
}
int32 RwRenderStateSet(RwRenderState state, void* value) {
    g_renderStates[static_cast<int32>(state)] =
        static_cast<int32>(reinterpret_cast<intptr_t>(value));
    return 1;
}
void RwTextureDestroy(RwTexture*) { ++g_textureDestroy; }
float RwV3dLength(const RwV3d* v) {
    return std::sqrt(v->x * v->x + v->y * v->y + v->z * v->z);
}
RwV3d* RwV3dNormalize(RwV3d* out, const RwV3d* in) {
    float len = RwV3dLength(in);
    if (len > 0.0f) {
        out->x = in->x / len;
        out->y = in->y / len;
        out->z = in->z / len;
    }
    return out;
}
RwV3d* RwV3dTransformPoints(RwV3d* out, const RwV3d* in,
                            int32 count,
                            const RwMatrixTag* matrix) {
    for (int32 i = 0; i < count; ++i) {
        out[i].x = matrix->pos.x + matrix->right.x * in[i].x +
                   matrix->up.x * in[i].y + matrix->at.x * in[i].z;
        out[i].y = matrix->pos.y + matrix->right.y * in[i].x +
                   matrix->up.y * in[i].y + matrix->at.y * in[i].z;
        out[i].z = matrix->pos.z + matrix->right.z * in[i].x +
                   matrix->up.z * in[i].y + matrix->at.z * in[i].z;
    }
    return out;
}
RwV3d* RwV3dTransformVector(RwV3d* out, const RwV3d* in,
                            const RwMatrixTag* matrix) {
    RwV3d result{matrix->right.x * in->x + matrix->up.x * in->y +
                     matrix->at.x * in->z,
                 matrix->right.y * in->x + matrix->up.y * in->y +
                     matrix->at.y * in->z,
                 matrix->right.z * in->x + matrix->up.z * in->y +
                     matrix->at.z * in->z};
    *out = result;
    return out;
}
void RenderBegin(RwRaster*, RwMatrixTag*, uint32) {
    ++g_renderBegin;
}
void RenderEnd() { ++g_renderEnd; }
void RenderAddTri(float, float, float, float, float, float,
                  float, float, float, float, float, float, float,
                  float, float, int32, int32, int32, int32 a1,
                  int32, int32, int32, int32, int32, int32, int32,
                  int32) {
    ++g_renderTri;
    g_lastAlpha = a1;
}

// ---- tests -------------------------------------------------------------
static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__,         \
                        #cond);                                         \
            ++failures;                                                 \
        }                                                               \
    } while (0)

static bool near(float a, float b) {
    return std::fabs(a - b) < 0.001f;
}

static BreakInfo_t makeBreakInfo() {
    static float verts[] = {0, 0, 0, 2, 0, 0, 0, 4, 0, 0, 0, 6};
    static float tex[] = {0, 0, 1, 0, 0, 1, 1, 1};
    static uint8 preLit[] = {255, 0, 0, 9, 0, 255, 0, 9,
                             0, 0, 255, 9, 10, 20, 30, 9};
    static uint16 indices[] = {0, 1, 2, 1, 3, 2};
    static uint16 groupId[] = {0, 1};
    static RwTexture* textures[2] = {nullptr, nullptr};
    static float matCols[] = {1, 1, 1, 0.5f, 0.5f, 0.5f};
    BreakInfo_t info{};
    info.version = 1;
    info.numVerts = 4;
    info.verts = verts;
    info.texCoords = tex;
    info.preLitCols = preLit;
    info.numTris = 2;
    info.vtxIndices = indices;
    info.groupId = groupId;
    info.numGroups = 2;
    info.pTexture = textures;
    info.matCols = matCols;
    return info;
}

int main() {
    std::srand(1234);
    std::memset(static_cast<void*>(&g_ltm), 0, sizeof(g_ltm));
    g_ltm.right.x = g_ltm.up.y = g_ltm.at.z = 1.0f;
    g_fxAlias.dust = reinterpret_cast<void*>(0x1234);
    // Camera far away, no matrix: simple-transform position.
    std::memset(TheCameraAlias, 0, sizeof(TheCameraAlias));
    *reinterpret_cast<CVector*>(TheCameraAlias + 0x8) =
        CVector(1000, 1000, 0);

    // BreakObject ctor touches only smashed/active/groups.
    {
        alignas(BreakObject_c) uint8 buffer[sizeof(BreakObject_c)];
        std::memset(buffer, 0xAB, sizeof(buffer));
        auto* obj = new (buffer) BreakObject_c();
        CHECK(obj->m_smashed == 0 && obj->m_active == 0);
        CHECK(obj->m_groups == nullptr);
        CHECK(obj->m_produceSparks == 0xAB);
    }

    // SetBreakInfo (grouped) + CalcGroupCenter + SetGroupData.
    BreakObject_c breakObj;
    {
        BreakInfo_t info = makeBreakInfo();
        static uint8 textureStorage[0x80];
        std::memset(textureStorage, 0, sizeof(textureStorage));
        info.pTexture[0] =
            reinterpret_cast<RwTexture*>(textureStorage);
        breakObj.SetBreakInfo(&info, 0);
        CHECK(breakObj.m_numGroups == 2);
        CHECK(breakObj.m_groups[0].m_numTris == 1);
        CHECK(breakObj.m_groups[1].m_numTris == 1);
        CHECK(breakObj.m_groups[0].m_timer >= 256 &&
              breakObj.m_groups[0].m_timer < 288);
        // Colour: matCol * preLit + ambient*255, clamped.
        const RwRGBA& col = breakObj.m_groups[0].m_tris[0].m_col[0];
        CHECK(col.red == 255 && col.green == 127 && col.blue == 0);
        // Texture refcount at +0x64 bumped once.
        CHECK(*reinterpret_cast<int32*>(textureStorage + 0x64) == 1);

        RwV3d velocity{1, 2, 3};
        breakObj.SetGroupData(&g_ltm, &velocity, 0.0f);
        CHECK(breakObj.m_groups[0].m_vel.x == 1.0f);
        // Centre of tri (0,0,0),(2,0,0),(0,4,0) is (1,2,0).
        CHECK(near(breakObj.m_groups[0].m_mat.pos.x, 1.0f));
        CHECK(near(breakObj.m_groups[0].m_mat.pos.y, 2.0f));
        CHECK(near(breakObj.m_groups[0].m_tris[0].m_verts[1].x,
                   1.0f));
        // Smallest extent is z (0) -> rest axis 2, height 0.
        CHECK(breakObj.m_groups[0].m_restAxisId == 2);
        CHECK(breakObj.m_groups[0].m_atRest == 0);
        CHECK(breakObj.m_groups[0].m_spinSpeed >= 3.0f &&
              breakObj.m_groups[0].m_spinSpeed <= 6.0f);
    }
    // type 1: one group per tri.
    {
        BreakObject_c perTri;
        BreakInfo_t info = makeBreakInfo();
        perTri.SetBreakInfo(&info, 1);
        CHECK(perTri.m_numGroups == 2);
        perTri.Exit();
        CHECK(perTri.m_active == 0);
        CHECK(perTri.m_groups != nullptr); // not cleared (quirk)
    }

    // DoCollisionResponse: slow impact rests, dust + sparks.
    {
        breakObj.m_smashed = 0;
        breakObj.m_produceSparks = 1;
        BreakGroup_t& group = breakObj.m_groups[0];
        group.m_vel = RwV3d{0, 0, -0.01f};
        group.m_restHeight = 0.5f;
        RwV3d normal{0, 0, 1};
        int dustBefore = g_dustParticles;
        breakObj.DoCollisionResponse(&group, 1.0f, &normal, 5.0f);
        CHECK(group.m_atRest == 1);
        CHECK(near(group.m_mat.pos.z, 5.5f));
        CHECK(group.m_spinSpeed == 0.0f);
        CHECK(g_dustParticles == dustBefore + 4);
        CHECK(g_sparks == 1);
    }

    // Update: timers expire -> Exit frees everything.
    {
        breakObj.m_active = 1;
        breakObj.m_age = 0;
        for (int32 i = 0; i < breakObj.m_numGroups; ++i) {
            breakObj.m_groups[i].m_atRest = 1;
            breakObj.m_groups[i].m_timer = 1;
        }
        int destroyBefore = g_textureDestroy;
        breakObj.Update(1.0f);
        CHECK(breakObj.m_active == 0);
        CHECK(breakObj.m_age == 1);
        CHECK(g_textureDestroy == destroyBefore + 1);
    }

    // Render alpha fade + raster grouping.
    {
        BreakObject_c renderObj;
        BreakInfo_t info = makeBreakInfo();
        renderObj.SetBreakInfo(&info, 0);
        RwV3d velocity{0, 0, 0};
        renderObj.SetGroupData(&g_ltm, &velocity, 0.0f);
        renderObj.m_drawLast = 0;
        renderObj.m_smashed = 0;
        renderObj.m_groups[0].m_timer = 10;
        renderObj.m_groups[1].m_timer = 100;
        int triBefore = g_renderTri;
        renderObj.Render(1); // drawLast mismatch: nothing
        CHECK(g_renderTri == triBefore);
        renderObj.Render(0);
        CHECK(g_renderTri == triBefore + 2);
        CHECK(g_lastAlpha == 255); // timer 100 > 31
        renderObj.Exit();
    }

    // BreakManager slots + render states.
    {
        BreakManager_c manager;
        CHECK(manager.Init() == 1);
        CHECK(manager.GetFirstFreeSlot() == &manager.m_breakObjects[0]);
        manager.m_breakObjects[0].m_active = 1;
        CHECK(manager.GetFirstFreeSlot() == &manager.m_breakObjects[1]);
        manager.Render(0);
        CHECK(g_renderStates[12] == 1 && g_renderStates[10] == 5);
        CHECK(g_renderStates[11] == 6 && g_renderStates[8] == 0);
        manager.ResetAll();
        CHECK(manager.m_breakObjects[0].m_active == 0);
    }

    // BreakObject::Init through a fake clump.
    {
        setupModelInfo(0);
        static uint8 rwObject[0x40];
        static uint8 pluginData[0x10];
        static uint8 objectInfo[0x60];
        std::memset(rwObject, 0, sizeof(rwObject));
        std::memset(pluginData, 0, sizeof(pluginData));
        std::memset(objectInfo, 0, sizeof(objectInfo));
        rwObject[0] = 1;
        BreakInfo_t info = makeBreakInfo();
        *reinterpret_cast<BreakInfo_t**>(pluginData) = &info;
        *reinterpret_cast<uint8**>(rwObject + 0x30) = pluginData;
        objectInfo[0x50] = 1;
        auto* object = new CObject(42, false);
        object->m_pRwObject =
            reinterpret_cast<RwObject*>(rwObject);
        void* infoPtr = objectInfo;
        std::memcpy(reinterpret_cast<uint8*>(object) + 0x1C4,
                    &infoPtr, sizeof(infoPtr));
        object->m_pMat = new CMatrix();
        object->m_pMat->xx = object->m_pMat->yy =
            object->m_pMat->zz = 1.0f;
        BreakObject_c obj;
        RwV3d velocity{0, 0, 0};
        CHECK(obj.Init(object, &velocity, 0.0f, 1) == 1);
        CHECK(obj.m_smashed == 1 && obj.m_active == 1);
        CHECK(obj.m_produceSparks == 1);
        CHECK(near(obj.m_groundZ, 5.0f));
        CHECK(near(obj.m_groundNormal.z, 1.0f));
        obj.Exit();
        delete object->m_pMat;
        object->m_pMat = nullptr;
        // No clump -> 0.
        object->m_pRwObject = nullptr;
        BreakObject_c obj2;
        CHECK(obj2.Init(object, &velocity, 0.0f, 0) == 0);
        delete static_cast<CEntity*>(object);
    }

    // ProcSurfaceInfo::Init.
    ProcSurfaceInfo_c surface;
    {
        char grass[] = "GRASS";
        char model[] = "tree";
        g_modelKnown = true;
        CHECK(surface.Init(grass, model, 2.0f, 100.0f, -90, 90,
                           0.5f, 1.5f, 1.0f, 2.0f, 0.0f, 0.5f, 1,
                           1) == 1);
        CHECK(surface.m_surfaceId == 7);
        CHECK(surface.m_modelIndex == 42);
        CHECK(near(surface.m_density, 0.25f));
        CHECK(near(surface.m_minDistSq, 6400.0f)); // capped at 80
        CHECK(near(surface.m_minRot, -1.5707963f));
        CHECK(surface.m_useGrid == 1.0f);
        g_modelKnown = false;
        ProcSurfaceInfo_c failed;
        CHECK(failed.Init(grass, model, 2.0f, 10.0f, 0, 0, 1, 1,
                          1, 1, 0, 0, 0, 0) == 0);
        CHECK(failed.m_surfaceId == 7); // stored anyway (quirk)
        g_modelKnown = true;
    }

    // IsPtInTriangle2D.
    {
        float z = 0.0f;
        CVector v1(0, 0, 10), v2(0, 10, 10), v3(10, 0, 10);
        CVector plane(0, 0, 1);
        CHECK(surface.IsPtInTriangle2D(1, 1, v1, v2, v3, plane,
                                       &z) == 1);
        CHECK(near(z, 10.0f));
        CHECK(surface.IsPtInTriangle2D(9, 9, v1, v2, v3, plane,
                                       &z) == 0);
    }

    // AddObject: object path, then building path.
    {
        setupModelInfo(0); // dynamic: CObject
        g_procObjMan.Init();
        CHECK(g_procObjMan.m_entityPool.m_numItems == 512);
        surface.m_alignObj = 0;
        surface.m_minScale = surface.m_maxScale = 1.0f;
        surface.m_minScaleZ = surface.m_maxScaleZ = 1.0f;
        surface.m_minRot = surface.m_maxRot = 0.0f;
        surface.m_zOffMin = surface.m_zOffMax = 0.0f;
        int addBefore = g_worldAdd;
        EntityItem_c* item = surface.AddObject(
            CVector(10, 20, 30), CVector(0, 0, 1), 0);
        CHECK(item != nullptr);
        CHECK(g_worldAdd == addBefore + 1);
        CHECK(item->pData->m_nFlags.bIsProcObject == 1);
        CHECK(item->pData->m_nFlags.bUnderwater == 1);
        CHECK(item->pData->m_areaCode == 3);
        // z = 30 + 0 - colMinZ(-3) = 33.
        CHECK(near(item->pData->m_transform.m_translate.z, 33.0f));
        CHECK(CObject::nNoTempObjects == 1);
        surface.Exit();
        CHECK(g_procObjMan.m_entityPool.m_numItems == 512);
        CHECK(CObject::nNoTempObjects == 1); // Exit doesn't dec

        setupModelInfo(-1); // building
        item = surface.AddObject(CVector(0, 0, 0),
                                 CVector(0, 0, 1), 0);
        CHECK(item != nullptr);
        CHECK(item->pData->m_info.nType == 1);
        CHECK(CObject::nNoTempObjects == 1); // unchanged
        surface.Exit();
    }

    // AddObjects: grid + random + camera-too-close.
    {
        setupModelInfo(0);
        CPlantLocTri tri{};
        tri.m_V1 = CVector(0, 0, 0);
        tri.m_V2 = CVector(0, 10, 0);
        tri.m_V3 = CVector(10, 0, 0);
        tri.m_nSurfaceType = 7;
        surface.m_useGrid = 1.0f;
        surface.m_spacing = 5.0f;
        surface.m_minDistSq = 100.0f;
        int32 spawned = surface.AddObjects(&tri);
        CHECK(spawned > 0);
        CHECK(surface.m_entityList.m_numItems == spawned);
        surface.Exit();

        surface.m_useGrid = 0.0f;
        surface.m_density = 0.1f; // area 50 -> expected 5
        spawned = surface.AddObjects(&tri);
        // Quirk: r == 1 is not < expected == 1 on the last
        // iteration, so an integer expectation spawns one less.
        CHECK(spawned == 4);
        surface.Exit();

        surface.m_minDistSq = 1.0e9f; // camera too close
        CHECK(surface.AddObjects(&tri) == 0);
        surface.m_minDistSq = 100.0f;
    }

    // ProcObjectMan: LoadDataFile + triangle add/remove.
    {
        g_fileLines = {"# comment",
                       "",
                       "GRASS tree 2.0 50.0 -90 90 0.5 1.5 1.0 "
                       "2.0 0.0 0.5 0 1",
                       "GRASS unknown 1.0 10.0 0 0 1 1 1 1 0 0 "
                       "0 0"};
        g_modelKnown = true;
        ProcObjectMan_c man;
        man.Init();
        CHECK(man.m_numProcSurfaceInfos == 2);
        CHECK(man.m_procSurfaceInfos[0].m_surfaceId == 7);
        CHECK(near(man.m_procSurfaceInfos[0].m_spacing, 2.0f));
        CHECK(man.m_procSurfaceInfos[0].m_useGrid == 1.0f);
        // Second line also counted (quirk), fields untouched.
        CHECK(man.m_procSurfaceInfos[1].m_surfaceId == 7);

        setupModelInfo(0);
        CPlantLocTri tri{};
        tri.m_V1 = CVector(0, 0, 0);
        tri.m_V2 = CVector(0, 10, 0);
        tri.m_V3 = CVector(10, 0, 0);
        tri.m_nSurfaceType = 7;
        man.m_procSurfaceInfos[0].m_minDistSq = 1.0f;
        man.m_numProcSurfaceInfos = 1;
        // Items come from g_procObjMan's pool, not man's (quirk).
        uint8 added = man.ProcessTriangleAdded(&tri);
        CHECK(added > 0);
        CHECK(man.m_procSurfaceInfos[0].m_entityList.m_numItems ==
              added);
        man.ProcessTriangleRemoved(&tri);
        CHECK(man.m_procSurfaceInfos[0].m_entityList.m_numItems ==
              0);
        man.Exit();
        CHECK(man.m_entityPool.m_numItems == 0);
    }

    if (failures == 0)
        std::printf("all proc object tests passed\n");
    return failures ? 1 : 0;
}
