// Host tests for Interior_c + InteriorGroup_c (+ pool aliases).
// No device. Everything owned by other batches (List, furniture
// manager, RenderWare, streaming, population, paths, tasks) is
// stubbed below with call counters; the logic under test is
// Interior.cpp only. Status: reversed, NOT verified on device.
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>

#include "../source/game/Core/Interior.h"
#include "../source/game/Core/Streaming.h" // CStreaming
#include "../source/game/Core/World.h"     // CWorld, CEntity
#include "../source/game/Maths/Maths.h"    // CMatrix

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)
static bool Near(float a, float b) { return std::fabs(a - b) < 1e-4f; }

template <typename T>
static T& At(void* base, std::size_t offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}

// --- stub state -------------------------------------------------
struct Calls {
    int worldAdd = 0, worldRemove = 0;
    int buildingCtor = 0, buildingDtor = 0, objectCtor = 0;
    int objectDtor = 0, setModel = 0, setStatic = 0;
    int32 lastModel = -1;
    int pickup = 0, weaponPickup = 0, removePickups = 0;
    int streamPeds = 0, loadAll = 0, requestModel = 0;
    int32 lastStreamInterior = -1, lastRequestModel = -1;
    int addPed = 0, removePed = 0, chooseGang = 0;
    int decision = 0, setTask = 0, scriptBrain = 0;
    int taskHouse = 0, taskOffice = 0, taskShop = 0, taskKeeper = 0;
    int animAddRef = 0, animRemoveRef = 0, animIndex = 0;
    int32 lastAnimBlock = -1;
    int returnToPool = 0, findStealable = 0;
    int pathStart = 0, pathAddNode = 0, pathLink = 0;
    int pathRemoveInterior = 0, pathRemoveLinks = 0;
    int pathComplete = 0, pathExternalLink = 0, pathAreLoaded = 0;
    float pathArea[4] = {};
    int32 pathLinks[256][2] = {};
    int clock = 0;
};
static Calls g;
static bool g_hasStealData = false;
static int32 g_stealableId = -1;
static bool g_pathsLoaded = true;
static uint32 g_extAddr = 0xFFFF;
static int32 g_hour = 10;
static int32 g_gang = 0;
static int32 g_gangOccupation = 20;
static bool g_addPedFail = false;

class CPed {
public:
    uint8 pad[0x600];
    CEntity* GetEntityThatThisPedIsHolding();
    uint8 IsPointerValid();
    uint8 IsAlive() const;
    void SetCharCreatedBy(uint8 createdBy);
};
static CPed* g_player = nullptr;
CEntity* CPed::GetEntityThatThisPedIsHolding() {
    return At<CEntity*>(this, 0x10);
}
uint8 CPed::IsPointerValid() { return pad[0]; }
uint8 CPed::IsAlive() const { return pad[1]; }
void CPed::SetCharCreatedBy(uint8 createdBy) { pad[2] = createdBy; }
CPed* FindPlayerPed(int32) { return g_player; }

static CPed* MakePed(bool valid = true, bool alive = true) {
    CPed* ped = static_cast<CPed*>(std::calloc(1, sizeof(CPed)));
    ped->pad[0] = valid;
    ped->pad[1] = alive;
    At<void*>(ped, 0x538) = std::calloc(1, 64); // intelligence
    return ped;
}

// --- List stubs -------------------------------------------------
ListItem_c::ListItem_c() : m_prev(nullptr), m_next(nullptr) {}
ListItem_c::~ListItem_c() = default;
List_c::List_c() : m_head(nullptr), m_tail(nullptr), m_numItems(0) {}
List_c::~List_c() = default;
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
    int32 n = m_numItems;
    m_numItems = 0;
    return n;
}
int32 List_c::GetNumItems() { return m_numItems; }

// --- furniture / manager stubs ----------------------------------
class Furniture_c {
public:
    uint8 pad[0x20];
};
class FurnitureEntity_c : public ListItem_c {
public:
    CEntity* entity = nullptr; // 0x10
    int16 tileX = 0;           // 0x18
    int16 tileY = 0;           // 0x1A
};
static Furniture_c* MakeFurniture(uint16 modelId, int16 id, uint8 w,
                                  uint8 d, uint8 allowWindow = 0,
                                  uint8 markMode = 0,
                                  uint8 rotRange = 0) {
    Furniture_c* f =
        static_cast<Furniture_c*>(std::calloc(1, sizeof(Furniture_c)));
    At<uint16>(f, 0x10) = modelId;
    At<int16>(f, 0x12) = id;
    At<uint8>(f, 0x14) = w;
    At<uint8>(f, 0x15) = d;
    At<uint8>(f, 0x18) = allowWindow;
    At<uint8>(f, 0x19) = markMode;
    At<uint8>(f, 0x1B) = rotRange;
    return f;
}
static Furniture_c* g_stubFurniture = nullptr;
static uint8 g_stubRandomId = 1;

class FurnitureManager_c {
public:
    Furniture_c* GetFurniture(int32, int32, int16, uint8);
    uint8 GetRandomId(int32, int32, uint8);
    uint8 m_pad[0x40F0];
};
FurnitureManager_c g_furnitureMan;
Furniture_c* FurnitureManager_c::GetFurniture(int32, int32, int16,
                                              uint8) {
    return g_stubFurniture;
}
uint8 FurnitureManager_c::GetRandomId(int32, int32, uint8) {
    return g_stubRandomId;
}

class InteriorManager_c {
public:
    uint8 HasInteriorHadStealDataSetup(Interior_c*);
    void ReturnInteriorToPool(Interior_c*);
    int32 FindStealableObjectId(int32, int32, CVector);
    uint8 m_pad[0x5340];
};
InteriorManager_c g_interiorMan;
uint8 InteriorManager_c::HasInteriorHadStealDataSetup(Interior_c*) {
    return g_hasStealData;
}
void InteriorManager_c::ReturnInteriorToPool(Interior_c*) {
    g.returnToPool++;
}
int32 InteriorManager_c::FindStealableObjectId(int32, int32, CVector) {
    g.findStealable++;
    return g_stealableId;
}
static List_c& FreeList() {
    return At<List_c>(&g_furnitureMan, 0x40D8);
}
static void AddFreeItems(int32 count) {
    for (int32 i = 0; i < count; i++) {
        FreeList().AddItem(new FurnitureEntity_c());
    }
}

// --- matrix / RenderWare stubs ----------------------------------
CMatrix::CMatrix(const CMatrix& other) {
    std::memcpy(this, &other, 0x40);
    m_pRwMat = nullptr;
    m_owner = 0;
}
CMatrix::CMatrix(RwMatrixTag* matrix, bool) {
    if (matrix) {
        xx = matrix->right.x; yx = matrix->right.y; zx = matrix->right.z;
        xy = matrix->up.x; yy = matrix->up.y; zy = matrix->up.z;
        xz = matrix->at.x; yz = matrix->at.y; zz = matrix->at.z;
        tx = matrix->pos.x; ty = matrix->pos.y; tz = matrix->pos.z;
    }
    m_pRwMat = nullptr;
    m_owner = 0;
}
CMatrix::~CMatrix() = default;
CMatrix& CMatrix::operator=(const CMatrix& other) {
    std::memcpy(this, &other, 0x40);
    return *this;
}
void CMatrix::SetUnity() {
    xx = yy = zz = 1.0f;
    yx = zx = xy = zy = xz = yz = 0.0f;
    tx = ty = tz = 0.0f;
}
void CMatrix::SetTranslate(float x, float y, float z) {
    tx = x; ty = y; tz = z;
}
void CMatrix::RotateZ(float angle) {
    float c = std::cos(angle), s = std::sin(angle);
    xx = c; yx = s; xy = -s; yy = c; zz = 1.0f;
    zx = zy = xz = yz = 0.0f;
}
CMatrix operator*(const CMatrix& a, const CMatrix& b) {
    CMatrix r;
    r.xx = a.xx * b.xx + a.xy * b.yx + a.xz * b.zx;
    r.xy = a.xx * b.xy + a.xy * b.yy + a.xz * b.zy;
    r.xz = a.xx * b.xz + a.xy * b.yz + a.xz * b.zz;
    r.yx = a.yx * b.xx + a.yy * b.yx + a.yz * b.zx;
    r.yy = a.yx * b.xy + a.yy * b.yy + a.yz * b.zy;
    r.yz = a.yx * b.xz + a.yy * b.yz + a.yz * b.zz;
    r.zx = a.zx * b.xx + a.zy * b.yx + a.zz * b.zx;
    r.zy = a.zx * b.xy + a.zy * b.yy + a.zz * b.zy;
    r.zz = a.zx * b.xz + a.zy * b.yz + a.zz * b.zz;
    r.tx = a.tx + a.xx * b.tx + a.xy * b.ty + a.xz * b.tz;
    r.ty = a.ty + a.yx * b.tx + a.yy * b.ty + a.yz * b.tz;
    r.tz = a.tz + a.zx * b.tx + a.zy * b.ty + a.zz * b.tz;
    return r;
}
CVector operator*(const CMatrix& m, const CVector& v) {
    return CVector(m.tx + m.xx * v.x + m.xy * v.y + m.xz * v.z,
                   m.ty + m.yx * v.x + m.yy * v.y + m.yz * v.z,
                   m.tz + m.zx * v.x + m.zy * v.y + m.zz * v.z);
}
void CPlaceable::AllocateMatrix() {
    if (!m_pMat) {
        m_pMat = new CMatrix();
        m_pMat->SetUnity();
    }
}
void CPlaceable::SetMatrix(const CMatrix& matrix) {
    AllocateMatrix();
    *m_pMat = matrix;
}
void CSimpleTransform::UpdateMatrix(CMatrix* matrix) const {
    matrix->SetUnity();
    matrix->RotateZ(m_heading);
    matrix->tx = m_translate.x;
    matrix->ty = m_translate.y;
    matrix->tz = m_translate.z;
}
enum RwOpCombineType : int32;
RwMatrixTag* RwMatrixRotate(RwMatrixTag* m, const RwV3d*, float angle,
                            RwOpCombineType) {
    float c = std::cos(angle), s = std::sin(angle);
    m->right = {c, s, 0.0f};
    m->up = {-s, c, 0.0f};
    m->at = {0.0f, 0.0f, 1.0f};
    return m;
}
RwMatrixTag* RwMatrixTranslate(RwMatrixTag* m, const RwV3d* pos,
                               RwOpCombineType) {
    m->pos.x += pos->x; m->pos.y += pos->y; m->pos.z += pos->z;
    return m;
}
RwMatrixTag* RwMatrixMultiply(RwMatrixTag* out, const RwMatrixTag* a,
                              const RwMatrixTag* b) {
    if (!b) { // original passes null; stub treats as identity
        *out = *a;
        return out;
    }
    RwMatrixTag r;
    auto xform = [a](const RwV3d& v, bool translate) {
        RwV3d o{a->right.x * v.x + a->up.x * v.y + a->at.x * v.z,
                a->right.y * v.x + a->up.y * v.y + a->at.y * v.z,
                a->right.z * v.x + a->up.z * v.y + a->at.z * v.z};
        if (translate) {
            o.x += a->pos.x; o.y += a->pos.y; o.z += a->pos.z;
        }
        return o;
    };
    r.right = xform(b->right, false);
    r.up = xform(b->up, false);
    r.at = xform(b->at, false);
    r.pos = xform(b->pos, true);
    r.flags = a->flags;
    *out = r;
    return out;
}
RwV3d* RwV3dTransformPoints(RwV3d* out, const RwV3d* in, int32 count,
                            const RwMatrixTag* m) {
    for (int32 i = 0; i < count; i++) {
        RwV3d v = in[i];
        out[i] = {m->pos.x + m->right.x * v.x + m->up.x * v.y +
                      m->at.x * v.z,
                  m->pos.y + m->right.y * v.x + m->up.y * v.y +
                      m->at.y * v.z,
                  m->pos.z + m->right.z * v.x + m->up.z * v.y +
                      m->at.z * v.z};
    }
    return out;
}
RwV3d* RwV3dTransformVectors(RwV3d* out, const RwV3d* in, int32 count,
                             const RwMatrixTag* m) {
    for (int32 i = 0; i < count; i++) {
        RwV3d v = in[i];
        out[i] = {m->right.x * v.x + m->up.x * v.y + m->at.x * v.z,
                  m->right.y * v.x + m->up.y * v.y + m->at.y * v.z,
                  m->right.z * v.x + m->up.z * v.y + m->at.z * v.z};
    }
    return out;
}

// --- entity stubs (vtable slots match CEntity) ------------------
#define FAKE_ENTITY_METHODS(Name)                                             \
    virtual ~Name() { g.buildingDtor++; }                                              \
    virtual void Add() {}                                               \
    virtual void AddRect(const CRect&) {}                               \
    virtual void Remove() {}                                            \
    virtual void SetIsStatic(bool isStatic) {                           \
        g.setStatic++;                                                  \
        if (isStatic) At<uint32>(this, 0x28) |= 4;                      \
    }                                                                   \
    virtual void SetModelIndex(uint32) {}                               \
    virtual void SetModelIndexNoCreate(uint32 index) {                  \
        g.setModel++;                                                   \
        g.lastModel = static_cast<int32>(index);                        \
        At<int16>(this, 0x32) = static_cast<int16>(index);              \
    }
class CBuilding {
public:
    FAKE_ENTITY_METHODS(CBuilding)
    uint8 pad[0x1F8];
    CBuilding();
    static void* operator new(std::size_t);
    static void operator delete(void* ptr);
};
CBuilding::CBuilding() {
    std::memset(pad, 0, sizeof(pad));
    g.buildingCtor++;
}
void* CBuilding::operator new(std::size_t) {
    return std::calloc(1, 0x200);
}
void CBuilding::operator delete(void* ptr) { std::free(ptr); }
class CObject {
public:
    FAKE_ENTITY_METHODS(CObject)
    uint8 pad[0x1F8];
    CObject(int32 modelId, bool);
    static void* operator new(std::size_t);
    static void operator delete(void* ptr);
    static int16 nNoTempObjects;
};
CObject::CObject(int32 modelId, bool) {
    std::memset(pad, 0, sizeof(pad));
    At<int16>(this, 0x32) = static_cast<int16>(modelId);
    g.objectCtor++;
}
void* CObject::operator new(std::size_t) {
    return std::calloc(1, 0x200);
}
void CObject::operator delete(void* ptr) { std::free(ptr); }
int16 CObject::nNoTempObjects = 0;
void CEntity::SetModelIndexNoCreate(uint32 index) {
    g.setModel++;
    g.lastModel = static_cast<int32>(index);
    m_nModelIndex = static_cast<int16>(index);
}
void CWorld::Add(CEntity*) { g.worldAdd++; }
void CWorld::Remove(CEntity*) { g.worldRemove++; }

// --- misc external stubs ----------------------------------------
enum eWeaponType : int32;
class CPickups {
public:
    static void GenerateNewOne(CVector, uint32, uint8, uint32, uint32,
                               bool, char*);
    static void GenerateNewOne_WeaponType(CVector, eWeaponType, uint8,
                                          uint32, bool, char*);
    static void RemovePickUpsInArea(float, float, float, float, float,
                                    float);
};
void CPickups::GenerateNewOne(CVector, uint32, uint8, uint32, uint32,
                              bool, char*) { g.pickup++; }
void CPickups::GenerateNewOne_WeaponType(CVector, eWeaponType, uint8,
                                         uint32, bool, char*) {
    g.weaponPickup++;
}
void CPickups::RemovePickUpsInArea(float, float, float, float, float,
                                   float) { g.removePickups++; }
class CTimer {
public:
    static int32 m_snTimeInMilliseconds;
};
int32 CTimer::m_snTimeInMilliseconds = 0;
int16 MI_MONEY = 1212;
class CPedGeometryAnalyser {
public:
    static float ms_fPedNominalRadius;
};
float CPedGeometryAnalyser::ms_fPedNominalRadius = 0.35f;

static uint8 g_modelInfoBuffers[64][0x60];
static uint8 g_colBuffers[64][0x20];
// Asli: array ms_modelInfoPtrs[20000], bukan pointer-ke-array
// (source Interior.cpp mendeklarasikan array); stub pointer
// membuat PlaceObject membaca di luar stub -> SEGV.
class CModelInfo {
public:
    static void* ms_modelInfoPtrs[64];
};
void* CModelInfo::ms_modelInfoPtrs[64];
static void* (&g_modelInfoPtrs)[64] = CModelInfo::ms_modelInfoPtrs;
static void InitModelInfos() {
    for (int32 i = 0; i < 64; i++) {
        std::memset(g_modelInfoBuffers[i], 0, 0x60);
        std::memset(g_colBuffers[i], 0, 0x20);
        g_modelInfoPtrs[i] = g_modelInfoBuffers[i];
        At<void*>(g_modelInfoBuffers[i], 0x30) = g_colBuffers[i];
        At<int32>(g_modelInfoBuffers[i], 0x54) = 7; // ped type
        float* col = reinterpret_cast<float*>(g_colBuffers[i]);
        col[0] = -1.0f; col[1] = -2.0f; col[2] = 0.5f;
        col[3] = 1.0f; col[4] = 2.0f; col[5] = 3.0f;
    }
}

struct CAnimBlockMin {
    char name[16];
    uint8 loaded;
    uint8 pad[0xF];
};
class CAnimManager {
public:
    static CAnimBlockMin ms_aAnimBlocks[180];
    static int32 GetAnimationBlockIndex(const char* name);
    static void AddAnimBlockRef(int32 block);
    static void RemoveAnimBlockRef(int32 block);
};
CAnimBlockMin CAnimManager::ms_aAnimBlocks[180];
int32 CAnimManager::GetAnimationBlockIndex(const char* name) {
    g.animIndex++;
    if (std::strcmp(name, "int_house") == 0) return 0;
    if (std::strcmp(name, "int_shop") == 0) return 1;
    if (std::strcmp(name, "int_office") == 0) return 2;
    return -1;
}
void CAnimManager::AddAnimBlockRef(int32 block) {
    g.animAddRef++; g.lastAnimBlock = block;
}
void CAnimManager::RemoveAnimBlockRef(int32 block) {
    g.animRemoveRef++; g.lastAnimBlock = block;
}

char TheCamera[0x100];

class CPathFind {
public:
    uint8 pad[0x2000];
    void StartNewInterior(uint32);
    CNodeAddress AddNodeToNewInterior(float, float, float, bool, int8,
                                      int8, int8, int8, int8, int8);
    void AddInteriorLink(int32 a, int32 b);
    void AddInteriorLinkToExternalNode(int32, CNodeAddress);
    CNodeAddress FindNearestExteriorNodeToInteriorNode(int32);
    void RemoveInterior(uint32);
    void RemoveInteriorLinks(int32);
    void CompleteNewInterior(CNodeAddress*);
    uint8 AreNodesLoadedForArea(float x1, float x2, float y1, float y2);
};
CPathFind ThePaths;
void CPathFind::StartNewInterior(uint32) { g.pathStart++; }
CNodeAddress CPathFind::AddNodeToNewInterior(float, float, float, bool,
                                             int8, int8, int8, int8,
                                             int8, int8) {
    return CNodeAddress{static_cast<uint32>(0x1234 + g.pathAddNode++)};
}
void CPathFind::AddInteriorLink(int32 a, int32 b) {
    if (g.pathLink < 256) {
        g.pathLinks[g.pathLink][0] = a;
        g.pathLinks[g.pathLink][1] = b;
    }
    g.pathLink++;
}
void CPathFind::AddInteriorLinkToExternalNode(int32, CNodeAddress) {
    g.pathExternalLink++;
}
CNodeAddress CPathFind::FindNearestExteriorNodeToInteriorNode(int32) {
    return CNodeAddress{g_extAddr};
}
void CPathFind::RemoveInterior(uint32) { g.pathRemoveInterior++; }
void CPathFind::RemoveInteriorLinks(int32) { g.pathRemoveLinks++; }
void CPathFind::CompleteNewInterior(CNodeAddress*) { g.pathComplete++; }
uint8 CPathFind::AreNodesLoadedForArea(float x1, float x2, float y1,
                                       float y2) {
    g.pathAreLoaded++;
    g.pathArea[0] = x1; g.pathArea[1] = x2;
    g.pathArea[2] = y1; g.pathArea[3] = y2;
    return g_pathsLoaded;
}

enum ePedType : int32;
class CPopulation {
public:
    static void RemovePed(CPed*);
    static CPed* AddPed(ePedType, uint32, const CVector&, bool);
    static int32 ChooseGangOccupation(int32);
};
void CPopulation::RemovePed(CPed*) { g.removePed++; }
CPed* CPopulation::AddPed(ePedType, uint32, const CVector&, bool) {
    g.addPed++;
    return g_addPedFail ? nullptr : MakePed();
}
int32 CPopulation::ChooseGangOccupation(int32) {
    g.chooseGang++;
    return g_gangOccupation;
}
class CPopCycle {
public:
    static void* m_pCurrZoneInfo;
    static int32 PickGangToCreateMembersOf();
};
void* CPopCycle::m_pCurrZoneInfo = nullptr;
int32 CPopCycle::PickGangToCreateMembersOf() { return g_gang; }
class CClock {
public:
    static uint8 GetIsTimeInRange(uint8 from, uint8 to);
};
uint8 CClock::GetIsTimeInRange(uint8 from, uint8 to) {
    g.clock++;
    return from <= to ? (g_hour >= from && g_hour < to)
                      : (g_hour >= from || g_hour < to);
}
class CPedIntelligence {
public:
    void SetPedDecisionMakerType(int32);
};
void CPedIntelligence::SetPedDecisionMakerType(int32) { g.decision++; }
class CTask {
public:
    static void* operator new(std::size_t size);
};
void* CTask::operator new(std::size_t size) {
    return std::calloc(1, size);
}
class CTaskManager {
public:
    void SetTask(CTask*, int32, bool);
};
void CTaskManager::SetTask(CTask*, int32, bool) { g.setTask++; }
class CTaskInteriorBeInHouse : public CTask {
public:
    CTaskInteriorBeInHouse(InteriorGroup_c*);
};
CTaskInteriorBeInHouse::CTaskInteriorBeInHouse(InteriorGroup_c*) {
    g.taskHouse++;
}
class CTaskInteriorBeInOffice : public CTask {
public:
    CTaskInteriorBeInOffice(InteriorGroup_c*);
};
CTaskInteriorBeInOffice::CTaskInteriorBeInOffice(InteriorGroup_c*) {
    g.taskOffice++;
}
class CTaskInteriorBeInShop : public CTask {
public:
    CTaskInteriorBeInShop(InteriorGroup_c*);
};
CTaskInteriorBeInShop::CTaskInteriorBeInShop(InteriorGroup_c*) {
    g.taskShop++;
}
class CTaskInteriorShopKeeper : public CTask {
public:
    CTaskInteriorShopKeeper(InteriorGroup_c*, uint8);
};
CTaskInteriorShopKeeper::CTaskInteriorShopKeeper(InteriorGroup_c*,
                                                 uint8) {
    g.taskKeeper++;
}
class CScriptsForBrains {
public:
    void StartOrRequestNewStreamedScriptBrainWithThisName(
        const char*, CEntity*, int8);
};
void CScriptsForBrains::
    StartOrRequestNewStreamedScriptBrainWithThisName(const char*,
                                                     CEntity*, int8) {
    g.scriptBrain++;
}
CScriptsForBrains CTheScripts_ScriptsForBrains
    asm("_ZN11CTheScripts16ScriptsForBrainsE");

void CStreaming::RequestModel(int32 model, int32) {
    g.requestModel++;
    g.lastRequestModel = model;
}
void CStreaming::LoadAllRequestedModels(bool) { g.loadAll++; }
void CStreaming::StreamPedsForInterior(int32 interior) {
    g.streamPeds++;
    g.lastStreamInterior = interior;
}
int32 CStreaming::FindMIPedSlotForInterior(int32 slot) {
    return 20 + slot;
}

// --- fixtures ---------------------------------------------------
static CInteriorAttr g_box;
static void ResetBox(uint8 type = 3, uint8 width = 10,
                     uint8 depth = 12) {
    std::memset(&g_box, 0, sizeof(g_box));
    g_box.m_type = type;
    g_box.m_width = width;
    g_box.m_depth = depth;
    g_box.m_height = 4;
    g_box.m_door = 3;
    g_box.m_lDoorStart = g_box.m_rDoorStart = g_box.m_tDoorStart = -1;
    g_box.m_lWindowStart = g_box.m_rWindowStart =
        g_box.m_tWindowStart = -1;
    for (int32 i = 0; i < 3; i++) {
        g_box.m_noGoLeft[i] = -1;
        g_box.m_noGoBottom[i] = -1;
    }
    g_box.m_seed = 1;
    g_box.m_status = 50;
}
static void ResetState() {
    g = Calls();
    g_hasStealData = false;
    g_stealableId = -1;
    g_pathsLoaded = true;
    g_extAddr = 0xFFFF;
    g_hour = 10;
    g_gang = 0;
    g_gangOccupation = 20;
    g_addPedFail = false;
    g_player = nullptr;
    CPopCycle::m_pCurrZoneInfo = nullptr;
    CTimer::m_snTimeInMilliseconds = 0;
    CObject::nNoTempObjects = 0;
    std::memset(&g_furnitureMan, 0, sizeof(g_furnitureMan));
    std::memset(&g_interiorMan, 0, sizeof(g_interiorMan));
    std::memset(TheCamera, 0, sizeof(TheCamera));
    std::memset(&ThePaths, 0, sizeof(ThePaths));
    std::memset(CAnimManager::ms_aAnimBlocks, 0,
                sizeof(CAnimManager::ms_aAnimBlocks));
    InitModelInfos();
    ResetBox();
    g_stubFurniture = MakeFurniture(10, 1, 1, 1);
    g_stubRandomId = 1;
}
static Interior_c* MakeInterior() {
    void* mem = std::calloc(1, sizeof(Interior_c));
    Interior_c* in = new (mem) Interior_c();
    in->m_id = 7;
    in->m_areaCode = 5;
    in->m_box = &g_box;
    in->m_mat.right = {1.0f, 0.0f, 0.0f};
    in->m_mat.up = {0.0f, 1.0f, 0.0f};
    in->m_mat.at = {0.0f, 0.0f, 1.0f};
    in->m_mat.pos = {0.0f, 0.0f, 0.0f};
    return in;
}
static InteriorGroup_c* MakeGroup(CEntity* entity) {
    void* mem = std::calloc(1, sizeof(InteriorGroup_c));
    InteriorGroup_c* group = new (mem) InteriorGroup_c();
    group->Init(entity, 42);
    return group;
}
static CEntity* MakeEntity() {
    return reinterpret_cast<CEntity*>(new CBuilding());
}
static void SetEntityPos(CEntity* entity, float x, float y, float z) {
    CMatrix* mat = new CMatrix();
    mat->SetUnity();
    mat->tx = x; mat->ty = y; mat->tz = z;
    At<CMatrix*>(entity, 0x18) = mat;
}

int main() {
    // Layout / pool aliases.
    CHECK(sizeof(Interior_c) == 0x840);
    CHECK(sizeof(InteriorGroup_c) == 0x178);
    CHECK(sizeof(InteriorPool_c) == sizeof(List_c));
    CHECK(sizeof(InteriorGroupPool_c) == sizeof(List_c));

    ResetState();
    {
        Interior_c* in = MakeInterior();
        // Ctor writes only low halfwords (quirk).
        CHECK(in->m_exitAddr.m_value == 0xFFFF);
        CHECK(in->m_doorAddr.m_value == 0xFFFF);

        // ResetTiles doors/windows/no-go.
        g_box.m_lDoorStart = 2; g_box.m_lDoorEnd = 5;
        g_box.m_rDoorStart = 1; g_box.m_rDoorEnd = 3;
        g_box.m_tDoorStart = 4; g_box.m_tDoorEnd = 7;
        g_box.m_lWindowStart = 6; g_box.m_lWindowEnd = 8;
        g_box.m_tWindowStart = 1; g_box.m_tWindowEnd = 3;
        g_box.m_noGoLeft[0] = 2; g_box.m_noGoBottom[0] = 2;
        g_box.m_noGoWidth[0] = 2; g_box.m_noGoDepth[0] = 1;
        in->ResetTiles();
        CHECK(in->m_tiles[0][2] == 8 && in->m_tiles[0][4] == 8);
        CHECK(in->m_tiles[9][1] == 8 && in->m_tiles[9][2] == 8);
        CHECK(in->m_tiles[4][11] == 8 && in->m_tiles[6][11] == 8);
        CHECK(in->m_tiles[0][6] == 9 && in->m_tiles[0][7] == 9);
        CHECK(in->m_tiles[1][11] == 9 && in->m_tiles[2][11] == 9);
        CHECK(in->m_tiles[2][2] == 11 && in->m_tiles[3][2] == 11);

        // SetTilesStatus 3-over-3 abort quirk.
        std::memset(in->m_tiles, 0, sizeof(in->m_tiles));
        in->m_tiles[1][1] = 3;
        in->SetTilesStatus(0, 1, 3, 1, 3, 0);
        CHECK(in->m_tiles[0][1] == 3);
        CHECK(in->m_tiles[2][1] == 0); // aborted before third tile
        // Flag mode protection mask.
        in->m_tiles[0][0] = 5; in->m_tiles[1][0] = 6;
        in->m_tiles[2][0] = 7; in->m_tiles[3][0] = 9;
        in->m_tiles[4][0] = 0;
        in->SetTilesStatus(0, 0, 5, 1, 2, 1);
        CHECK(in->m_tiles[0][0] == 5);
        CHECK(in->m_tiles[1][0] == 2);
        CHECK(in->m_tiles[2][0] == 7);
        CHECK(in->m_tiles[3][0] == 2);
        CHECK(in->m_tiles[4][0] == 2);
        // Status 5 over window becomes 10.
        in->m_tiles[0][3] = 9;
        in->SetTilesStatus(0, 3, 1, 1, 5, 0);
        CHECK(in->m_tiles[0][3] == 10);

        // CheckTilesEmpty / GetTileStatus asymmetry.
        std::memset(in->m_tiles, 0, sizeof(in->m_tiles));
        in->m_tiles[1][1] = 9;
        CHECK(in->CheckTilesEmpty(0, 0, 2, 2, 1) == 1);
        CHECK(in->CheckTilesEmpty(0, 0, 2, 2, 0) == 0);
        CHECK(in->CheckTilesEmpty(-1, 0, 2, 2, 1) == 0);
        CHECK(in->CheckTilesEmpty(0, 0, 0, 2, 0) == 1);
        in->m_tiles[2][2] = 6;
        CHECK(in->GetTileStatus(2, 2) == 6);
        CHECK(in->GetTileStatus(-1, 2) == 1);
        CHECK(in->GetTileStatus(2, -1) == 1);
        CHECK(in->GetTileStatus(10, 2) == 1);

        // Tile centre / inside / visible.
        in->m_mat.pos = {100.0f, 200.0f, 10.0f};
        RwV3d centre;
        in->GetTileCentre(0.0f, 0.0f, &centre);
        CHECK(Near(centre.x, 95.5f) && Near(centre.y, 194.5f) &&
              Near(centre.z, 8.0f));
        RwV3d pt{100.0f, 200.0f, 10.0f};
        CHECK(in->IsPtInside(&pt, 0, 0, 0) == 1);
        pt.x = 106.0f;
        CHECK(in->IsPtInside(&pt, 0, 0, 0) == 0);
        CHECK(in->IsPtInside(&pt, 2.0f, 0, 0) == 1);
        At<RwV3d>(TheCamera, 0x08) = {100.0f, 200.0f, 10.0f};
        CHECK(in->IsVisible() == 1);
        At<RwV3d>(TheCamera, 0x08) = {1000.0f, 200.0f, 10.0f};
        in->m_doorPos = {1005.0f, 200.0f, 10.0f};
        CHECK(in->IsVisible() == 1); // near door
        g_box.m_door = 0;
        CHECK(in->IsVisible() == 0);
        g_box.m_door = 3;
        in->m_mat.pos = {0.0f, 0.0f, 0.0f};

        // Goto pts / interior infos.
        std::memset(in->m_tiles, 0, sizeof(in->m_tiles));
        in->m_tiles[2][3] = 3;
        in->AddGotoPt(2, 3, 0.0f, 0.0f);
        CHECK(in->m_numGotoPts == 1);
        CHECK(in->m_tiles[2][3] == 4);
        CHECK(Near(in->m_gotoPts[0].pos.x, -2.5f));
        CHECK(Near(in->m_gotoPts[0].pos.y, -2.5f));
        CHECK(Near(in->m_gotoPts[0].pos.z, -2.0f));
        in->AddGotoPt(0, 0, 0.0f, 0.0f); // tile 0: rejected
        CHECK(in->m_numGotoPts == 1);
        CHECK(in->AddInteriorInfo(5, 1.0f, 2.0f, 1, nullptr) == 1);
        CHECK(in->m_numInteriorInfos == 1);
        CHECK(Near(in->m_interiorInfos[0].pos.x, -3.5f));
        CHECK(Near(in->m_interiorInfos[0].pos.z, -1.2f));
        CHECK(Near(in->m_interiorInfos[0].dir.x, 1.0f));
        CHECK(in->AddInteriorInfo(6, 0.0f, 0.0f, -1, nullptr) == 1);
        CHECK(Near(in->m_interiorInfos[1].dir.x, 0.0f));

        // Empty-tile scans.
        std::memset(in->m_tiles, 0, sizeof(in->m_tiles));
        in->m_tiles[3][1] = 5;
        CHECK(in->GetNumEmptyTiles(0, 1, 1, 1) == 3);
        CHECK(in->FindFirstEmptyTile(3, 1, 1) == 4);
        in->m_tiles[1][4] = 5;
        CHECK(in->GetNumEmptyTiles(1, 0, 2, 1) == 4);
        CHECK(in->FindFirstEmptyTile(1, 4, 2) == 5);
    }

    ResetState();
    {
        // Bounding box flood over status-5 tiles.
        g_box.m_type = 0;
        Interior_c* in = MakeInterior();
        for (int32 x = 2; x <= 3; x++)
            for (int32 y = 2; y <= 4; y++) in->m_tiles[x][y] = 5;
        FurnitureEntity_c fe;
        fe.tileX = 2; fe.tileY = 2;
        CVector corners[4];
        CHECK(in->GetBoundingBox(&fe, corners) == 1);
        CHECK(Near(corners[0].x, -3.35f) && Near(corners[0].y, -0.65f));
        CHECK(Near(corners[1].x, -3.35f) && Near(corners[1].y, -4.35f));
        CHECK(Near(corners[2].x, -0.65f) && Near(corners[2].y, -4.35f));
        CHECK(Near(corners[3].x, -0.65f) && Near(corners[3].y, -0.65f));
        CHECK(Near(corners[0].z, -2.0f));
        g_box.m_type = 2;
        CHECK(in->GetBoundingBox(&fe, corners) == 0);
    }

    ResetState();
    {
        // PlaceFurniture marking / failure modes.
        Interior_c* in = MakeInterior();
        Furniture_c* furn = MakeFurniture(10, 1, 2, 1);
        int32 w = 9, d = 9;
        CHECK(in->PlaceFurniture(furn, 1, 1, 0, 1, 0, &w, &d, 0) ==
              nullptr);
        CHECK(w == 0 && d == 0); // empty free list
        AddFreeItems(4);
        CEntity* entity =
            in->PlaceFurniture(furn, 1, 1, 0, 1, 0, &w, &d, 0);
        CHECK(entity != nullptr && w == 2 && d == 1);
        CHECK(in->m_tiles[1][1] == 5 && in->m_tiles[2][1] == 5);
        CHECK(g.worldAdd == 1 && g.lastModel == 10);
        CHECK(At<uint8>(entity, 0x4B) == 5);
        CHECK(in->GetFurnitureEntity(entity) != nullptr);
        CHECK(in->PlaceFurniture(furn, 1, 1, 0, 1, 0, &w, &d, 0) ==
              nullptr); // occupied
        entity = in->PlaceFurniture(furn, 4, 1, 0, 1, 1, &w, &d, 0);
        CHECK(entity != nullptr && w == 1 && d == 2);
        CHECK(in->m_tiles[4][1] == 5 && in->m_tiles[4][2] == 5);
        // Unfurnish returns items to the free list.
        int32 freeBefore = FreeList().GetNumItems();
        in->Unfurnish();
        CHECK(in->m_furnitureEntityList.GetNumItems() == 0);
        CHECK(FreeList().GetNumItems() == freeBefore + 2);
        CHECK(g.worldRemove == 2);
    }

    ResetState();
    {
        // PlaceObject steal-data append + stolen removal.
        Interior_c* in = MakeInterior();
        AddFreeItems(2);
        Furniture_c* furn = MakeFurniture(10, 1, 1, 1);
        CEntity* entity = in->PlaceObject(1, furn, 2.0f, 3.0f, 1.0f,
                                          90.0f);
        CHECK(entity != nullptr);
        CHECK(At<uint8>(entity, 0x1A0) == 5);
        CHECK((At<uint32>(entity, 0x1A4) & 0x2000) != 0);
        CHECK(g.setStatic == 1);
        CHECK(At<int32>(&g_interiorMan, 0x4F0C) == 1);
        char* entry = reinterpret_cast<char*>(&g_interiorMan) + 0x4F10;
        CHECK(At<CEntity*>(entry, 0) == entity);
        CHECK(At<uint32>(entry, 8) == 10);
        CHECK(At<int32>(entry, 0x0C) == 7);
        CHECK(Near(At<float>(entry, 0x10), -3.0f));
        CHECK(Near(At<float>(entry, 0x18), -1.5f));

        g_hasStealData = true;
        g_stealableId = 0;
        At<uint8>(&g_interiorMan, 0x4F2C) = 1; // stolen
        int32 removeBefore = g.worldRemove;
        CHECK(in->PlaceObject(1, furn, 2.0f, 3.0f, 1.0f, 0.0f) ==
              nullptr);
        CHECK(g.worldRemove == removeBefore + 1);
        CHECK(g.findStealable >= 1);
    }

    ResetState();
    {
        // CalcExitPts with no goto pts.
        g_box.m_lDoorStart = 2; g_box.m_lDoorEnd = 5;
        g_box.m_tDoorStart = 4; g_box.m_tDoorEnd = 7;
        g_box.m_rDoorStart = 1; g_box.m_rDoorEnd = 4;
        Interior_c* in = MakeInterior();
        in->CalcExitPts();
        CHECK(in->m_exitPts[0].link1 == -1);
        CHECK(Near(in->m_exitPts[0].pos.x, -2.0f));
        CHECK(Near(in->m_exitPts[0].pos.y, -5.5f));
        CHECK(Near(in->m_exitPts[1].pos.y, -5.75f));
        CHECK(Near(in->m_exitPts[2].pos.x, -4.5f));
        CHECK(Near(in->m_exitPts[2].pos.y, -2.5f));
        CHECK(Near(in->m_exitPts[4].pos.x, 0.5f));
        CHECK(Near(in->m_exitPts[4].pos.y, 5.5f));
        CHECK(Near(in->m_exitPts[6].pos.x, 4.5f));
        CHECK(Near(in->m_exitPts[6].pos.y, -3.5f));
        CHECK(Near(in->m_exitPts[7].pos.x, 4.75f));
    }

    ResetState();
    {
        // Group basics + Init quirk (untouched fields).
        CEntity* entity = MakeEntity();
        void* mem = std::calloc(1, sizeof(InteriorGroup_c));
        InteriorGroup_c* group = new (mem) InteriorGroup_c();
        group->m_id = 9;
        group->m_groupType = 7;
        group->m_numPeds = 3;
        group->m_pEntryExit =
            reinterpret_cast<CEntryExit*>(static_cast<uintptr_t>(0x1234));
        group->Init(entity, 42);
        CHECK(group->m_groupId == 42 && group->m_numInteriors == 0);
        CHECK(group->m_id == 9 && group->m_groupType == 7);
        CHECK(group->m_numPeds == 3);
        CHECK(group->m_pEntryExit != nullptr);
        CHECK(group->GetEntity() == entity);

        Interior_c* a = MakeInterior();
        Interior_c* b = MakeInterior();
        g_box.m_type = 2;
        group->AddInterior(a);
        CInteriorAttr boxB = g_box;
        boxB.m_type = 0;
        b->m_box = &boxB;
        group->AddInterior(b);
        CHECK(group->m_numInteriors == 2);
        CHECK(group->ContainsInteriorType(2) == 1);
        CHECK(group->ContainsInteriorType(0) == 1);
        CHECK(group->ContainsInteriorType(1) == 0);
        std::srand(1234);
        Interior_c* random = group->GetRandomInterior();
        CHECK(random == a || random == b);
        CHECK(group->RemoveInterior(a) == 0);
        CHECK(group->m_numInteriors == 1);
        CHECK(group->RemoveInterior(b) == 1);
        CHECK(group->m_numInteriors == 0);
        CHECK(group->RemoveInterior(b) == 1); // already empty
        CHECK(group->m_numInteriors == 0);
    }

    ResetState();
    {
        // Interior infos through the group.
        InteriorGroup_c* group = MakeGroup(MakeEntity());
        Interior_c* a = MakeInterior();
        Interior_c* b = MakeInterior();
        group->AddInterior(a);
        group->AddInterior(b);
        a->m_numInteriorInfos = 3;
        a->m_interiorInfos[0].type = 6;
        a->m_interiorInfos[0].pos = {0.0f, 0.0f, 0.0f};
        a->m_interiorInfos[1].type = 6;
        a->m_interiorInfos[1].beingUsed = 1;
        a->m_interiorInfos[1].pos = {1.0f, 0.0f, 0.0f};
        a->m_interiorInfos[2].type = 7;
        b->m_numInteriorInfos = 1;
        b->m_interiorInfos[0].type = 6;
        b->m_interiorInfos[0].pos = {3.0f, 0.0f, 0.0f};
        CHECK(group->GetNumInteriorInfos(6) == 3);
        InteriorInfo_t* info = nullptr;
        Interior_c* owner = nullptr;
        std::srand(99);
        CHECK(group->FindInteriorInfo(6, &info, &owner) == 1);
        CHECK(info != nullptr && !info->beingUsed);
        CHECK(group->FindInteriorInfo(42, &info, &owner) == 0);
        CHECK(info == nullptr && owner == nullptr);
        float dist = -1.0f;
        CHECK(group->FindClosestInteriorInfo(
                  6, CVector(0.0f, 0.0f, 0.0f), 100.0f, &info, &owner,
                  &dist) == 1);
        CHECK(owner == a && Near(dist, 0.0f));
        CHECK(group->FindClosestInteriorInfo(
                  6, CVector(0.0f, 0.0f, 0.0f), 0.0f, &info, &owner,
                  &dist) == 0);
    }

    ResetState();
    {
        // Setup group type + anim referencing.
        InteriorGroup_c* group = MakeGroup(MakeEntity());
        Interior_c* a = MakeInterior();
        group->AddInterior(a);
        CAnimManager::ms_aAnimBlocks[0].loaded = 1;
        g_box.m_type = 2;
        group->Setup();
        CHECK(group->m_groupType == 0);
        CHECK(g.animAddRef == 1 && group->m_animsReferenced == 1);
        group->DereferenceAnims();
        CHECK(g.animRemoveRef == 1 && group->m_animsReferenced == 0);
        g_box.m_type = 6;
        group->Setup(); // block 1 not loaded -> request
        CHECK(group->m_groupType == 1);
        CHECK(g.requestModel == 1 && g.lastRequestModel == 25576);
        g_box.m_type = 1;
        CAnimManager::ms_aAnimBlocks[2].loaded = 1;
        group->Setup();
        CHECK(group->m_groupType == 2);
        group->DereferenceAnims();
        group->RemoveInterior(a);
        CAnimManager::ms_aAnimBlocks[0].loaded = 0;
        group->Setup();
        CHECK(group->m_groupType == -1);
        CHECK(g.lastRequestModel == 25575); // index 0 fallback
    }

    ResetState();
    {
        // Visibility, ped slots, removal queue.
        InteriorGroup_c* group = MakeGroup(MakeEntity());
        Interior_c* a = MakeInterior();
        group->AddInterior(a);
        group->m_numInteriors = 1;
        At<RwV3d>(TheCamera, 0x08) = {0.0f, 0.0f, 0.0f};
        group->CalcIsVisible();
        CHECK(group->m_isVisible == 1 && group->m_lastIsVisible == 0);
        At<RwV3d>(TheCamera, 0x08) = {1000.0f, 0.0f, 0.0f};
        g_box.m_door = 0;
        group->CalcIsVisible();
        CHECK(group->m_isVisible == 0 && group->m_lastIsVisible == 1);

        CPed* ped = MakePed();
        group->m_pPeds[0] = ped;
        group->m_numPeds = 1;
        CHECK(group->GetPed(0) == ped);
        group->MarkPedForRemoval(ped);
        CHECK(group->m_pPedsToRemove[0] == ped);
        group->RemovePed(ped);
        CHECK(group->m_pPeds[0] == nullptr && group->m_numPeds == 0);
        CHECK(g.removePed == 1);
        group->RemovePed(nullptr);
        CHECK(g.removePed == 1);
    }

    ResetState();
    {
        // SetupPaths: pending exterior node.
        InteriorGroup_c* group = MakeGroup(MakeEntity());
        group->m_id = 5;
        group->m_groupType = 0;
        Interior_c* a = MakeInterior();
        a->m_exitPts[0].pos = {0.0f, -5.0f, -2.0f};
        a->m_exitPts[0].link1 = -1;
        a->m_exitPts[0].link2 = -1;
        a->m_exitPts[1].pos = {0.0f, -6.0f, -2.0f};
        group->AddInterior(a);
        group->SetupPaths();
        CHECK(g.pathStart == 1 && g.pathAddNode == 2);
        CHECK(g.pathLink == 1);
        CHECK(g.pathLinks[0][0] == 1 && g.pathLinks[0][1] == 0);
        CHECK(g.pathRemoveLinks == 1); // pending, no pair
        CHECK(g.pathComplete == 1 && group->m_pathsSetup == 1);
        CHECK(a->m_doorAddr.m_value == 0x1234);
        CHECK(Near(a->m_doorPos.y, -5.0f));
    }

    ResetState();
    {
        // SetupPaths: exterior node found + ArePathsLoaded area.
        CEntity* entity = MakeEntity();
        At<int16>(entity, 0x32) = 11;
        SetEntityPos(entity, 10.0f, 20.0f, 0.0f);
        InteriorGroup_c* group = MakeGroup(entity);
        group->m_id = 5;
        group->m_groupType = 0;
        CHECK(group->ArePathsLoaded() == 1);
        CHECK(Near(g.pathArea[0], 9.0f) && Near(g.pathArea[1], 11.0f));
        CHECK(Near(g.pathArea[2], 18.0f) && Near(g.pathArea[3], 22.0f));
        Interior_c* a = MakeInterior();
        a->m_exitPts[0].pos = {1.0f, 2.0f, 3.0f};
        a->m_exitPts[0].link1 = -1;
        a->m_exitPts[0].link2 = -1;
        a->m_exitPts[1].pos = {1.0f, 2.0f, 4.0f};
        group->AddInterior(a);
        static uint8 nodeBuffer[0x50];
        std::memset(nodeBuffer, 0, sizeof(nodeBuffer));
        int16* nodePos =
            reinterpret_cast<int16*>(nodeBuffer + 0x28 + 0x10);
        nodePos[0] = 8; nodePos[1] = 16; nodePos[2] = 24;
        At<void*>(&ThePaths, 0x1008) = nodeBuffer;
        g_extAddr = 0x00010000; // area 0, node 1
        group->SetupPaths();
        CHECK(a->m_exitAddr.m_value == 0x00010000);
        CHECK(Near(a->m_exitPos.x, 1.0f) && Near(a->m_exitPos.y, 2.0f));
        CHECK(Near(a->m_exitPos.z, 3.0f));
        CHECK(g.pathExternalLink == 1);
        CHECK(g.pathRemoveLinks == 0);
    }

    ResetState();
    {
        // Ped spawners.
        InteriorGroup_c* group = MakeGroup(MakeEntity());
        SetEntityPos(group->m_pEntity, 1.0f, 2.0f, 3.0f);
        for (int32 i = 0; i < 16; i++) {
            At<uint8>(&g_interiorMan, 0x5310 + i) = 1;
        }
        std::srand(7);
        group->SetupHousePeds();
        CHECK(g.streamPeds == 1 && g.lastStreamInterior == 0);
        CHECK(group->m_numPeds >= 1 && group->m_numPeds <= 2);
        CHECK(g.scriptBrain == group->m_numPeds);
        CHECK(g.taskHouse == group->m_numPeds);
        CHECK(g.decision == group->m_numPeds);
        CHECK(group->m_pPeds[0]->pad[2] == 2);

        ResetState();
        group = MakeGroup(MakeEntity());
        Interior_c* a = MakeInterior();
        std::memset(a->m_tiles, 3, sizeof(a->m_tiles));
        group->AddInterior(a);
        std::srand(11);
        group->SetupShopPeds();
        CHECK(g.lastStreamInterior == 1);
        CHECK(group->m_numPeds >= 3 && group->m_numPeds <= 5);
        CHECK(g.taskKeeper == 1);
        CHECK(g.taskShop == group->m_numPeds - 1);

        ResetState();
        group = MakeGroup(MakeEntity());
        group->m_groupType = 2;
        group->m_pEntryExit =
            reinterpret_cast<CEntryExit*>(static_cast<uintptr_t>(0x1234));
        At<uint8>(&g_interiorMan, 0x533A) = 1;
        group->SetupPeds();
        CHECK(g.lastStreamInterior == 2 && group->m_pedsSetup == 1);
        // Office spawn on becoming visible (daytime).
        Interior_c* office = MakeInterior();
        office->m_numInteriorInfos = 4;
        for (int32 i = 0; i < 4; i++) {
            office->m_interiorInfos[i].type = 6;
        }
        group->AddInterior(office);
        group->m_isVisible = 1;
        group->m_lastIsVisible = 0;
        g_hour = 10;
        std::srand(3);
        group->UpdateOfficePeds();
        CHECK(group->m_numPeds >= 2 && group->m_numPeds <= 3);
        CHECK(g.taskOffice == group->m_numPeds);
        // Becoming invisible removes them.
        group->m_isVisible = 0;
        group->m_lastIsVisible = 1;
        group->UpdateOfficePeds();
        CHECK(group->m_numPeds == 0);
    }

    ResetState();
    {
        // Group Exit: interiors returned, ped alive flags.
        InteriorGroup_c* group = MakeGroup(MakeEntity());
        group->m_id = 5;
        group->AddInterior(MakeInterior());
        group->AddInterior(MakeInterior());
        CPed* alive = MakePed(true, true);
        CPed* dead = MakePed(true, false);
        CPed* invalid = MakePed(false, true);
        group->m_pPeds[0] = alive;
        group->m_pPeds[1] = dead;
        group->m_pPeds[2] = invalid;
        group->m_numPeds = 3;
        for (int32 i = 0; i < 3; i++) {
            At<uint8>(&g_interiorMan, 0x5310 + i) = 1;
        }
        group->m_animsReferenced = 1;
        group->m_groupType = 0;
        group->Exit();
        CHECK(g.returnToPool == 2);
        CHECK(group->m_pInteriors[0] != nullptr); // slot kept (quirk)
        CHECK(At<uint8>(&g_interiorMan, 0x5310) == 1);
        CHECK(At<uint8>(&g_interiorMan, 0x5311) == 0);
        CHECK(At<uint8>(&g_interiorMan, 0x5312) == 0);
        CHECK(g.removePed == 2);
        CHECK(group->m_numPeds == 0);
        CHECK(g.pathRemoveInterior == 1);
        CHECK(g.animRemoveRef == 1);
    }

    ResetState();
    {
        // Furnisher smoke tests with 1x1 stub furniture.
        ResetBox(3, 12, 12);
        g_box.m_door = 6;
        AddFreeItems(600);
        Interior_c* in = MakeInterior();
        std::srand(42);
        in->FurnishBedroom();
        CHECK(in->m_furnitureEntityList.GetNumItems() > 0);

        ResetState();
        ResetBox(4, 12, 12);
        g_box.m_door = 6;
        AddFreeItems(600);
        in = MakeInterior();
        std::srand(43);
        in->FurnishKitchen();
        CHECK(in->m_furnitureEntityList.GetNumItems() > 0);
        CHECK(in->m_numGotoPts == 4);

        ResetState();
        ResetBox(2, 12, 12);
        g_box.m_door = 6;
        AddFreeItems(600);
        in = MakeInterior();
        std::srand(44);
        in->FurnishLounge();
        CHECK(in->m_furnitureEntityList.GetNumItems() > 0);

        ResetState();
        ResetBox(1, 18, 18);
        g_box.m_door = 9;
        AddFreeItems(900);
        in = MakeInterior();
        std::srand(45);
        in->FurnishOffice();
        CHECK(in->m_furnitureEntityList.GetNumItems() > 0);

        ResetState();
        ResetBox(0, 14, 14);
        g_box.m_door = 7;
        AddFreeItems(900);
        in = MakeInterior();
        std::srand(46);
        in->FurnishShop(0);
        CHECK(in->m_furnitureEntityList.GetNumItems() > 0);
        bool sawCounterInfo = false;
        for (int32 i = 0; i < in->m_numInteriorInfos; i++) {
            if (in->m_interiorInfos[i].type == 9) sawCounterInfo = true;
        }
        CHECK(sawCounterInfo);
    }

    ResetState();
    {
        // Init end-to-end (bedroom) + steal id list append.
        InteriorGroup_c* group = MakeGroup(MakeEntity());
        Interior_c* in = MakeInterior();
        in->m_pInteriorGroup = group;
        group->AddInterior(in);
        AddFreeItems(600);
        RwV3d pos{10.0f, 20.0f, 30.0f};
        CHECK(in->Init(&pos) == 1);
        CHECK(At<int32>(&g_interiorMan, 0x4E08) == 1);
        CHECK(At<int32>(&g_interiorMan, 0x4E0C) == 7);
        CHECK(Near(in->m_mat.pos.x, 10.0f));
        CHECK(Near(in->m_mat.pos.y, 20.0f));
    }

    if (failures == 0) {
        std::printf("test_interior: all checks passed\n");
        return 0;
    }
    std::printf("test_interior: %d failures\n", failures);
    return 1;
}
