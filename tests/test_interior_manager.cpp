// Host tests for InteriorManager_c. No device, no game process.
// Symbols already reversed elsewhere (Interior_c,
// InteriorGroup_c, CAnimManager, CBaseModelInfo, CWorld,
// CPlaceable, CSimpleTransform, operator*(CMatrix, CVector))
// are stubbed weak at the front so this TU links standalone;
// the unmapped externals (List_c/ListItem_c,
// FurnitureManager_c, FindPlayerPed, CTaskManager, globals)
// get recording fakes with the original mangled names.
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <vector>

#include "../source/game/Buildings/InteriorManager.h"
#include "../source/game/Maths/Maths.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

// ---- fake state ----------------------------------------------------
static int g_interiorCtor, g_interiorDtor, g_listCtor, g_listDtor;
static int g_listItemCtor, g_listItemDtor;
static int g_furnitureInit, g_furnitureExit;
static int g_groupExit, g_groupUpdate, g_groupSetup;
static std::vector<Interior_c*> g_interiorInitSelf;
static std::vector<RwV3d*> g_interiorInitPos;
static std::map<Interior_c*, bool> g_ptInside;
static std::map<CEntity*, FurnitureEntity_c*> g_furnitureEntity;
static std::map<int32, CPed*> g_players;
static std::map<int32, int> g_playerCalls;
static std::vector<CEntity*> g_scanEntities;
static float g_scanRadius;
static int16 g_scanMax;
static void* g_activeTask;
static int32 g_taskType;
static int g_getActiveTaskCalls;

// ---- weak stubs: already reversed ----------------------------------
__attribute__((weak)) Interior_c::Interior_c() {
    ++g_interiorCtor;
    m_exitAddr.m_value = 0xFFFFFFFF;
    m_doorAddr.m_value = 0xFFFFFFFF;
}
__attribute__((weak)) Interior_c::~Interior_c() { ++g_interiorDtor; }
__attribute__((weak)) int32 Interior_c::Init(RwV3d* pos) {
    g_interiorInitSelf.push_back(this);
    g_interiorInitPos.push_back(pos);
    return 1;
}
__attribute__((weak)) uint8 Interior_c::IsPtInside(RwV3d*, float,
                                                   float, float) {
    return g_ptInside[this] ? 1 : 0;
}
__attribute__((weak)) FurnitureEntity_c*
Interior_c::GetFurnitureEntity(CEntity* entity) {
    auto it = g_furnitureEntity.find(entity);
    return it == g_furnitureEntity.end() ? nullptr : it->second;
}
__attribute__((weak)) uint8 Interior_c::GetBoundingBox(
    FurnitureEntity_c*, CVector* corners) {
    corners[0] = CVector(1.0f, 2.0f, 3.0f);
    return 7;
}

__attribute__((weak)) void InteriorGroup_c::Init(CEntity* entity,
                                                 int32 groupId) {
    for (auto*& interior : m_pInteriors)
        interior = nullptr;
    std::memset(m_pPeds, 0, sizeof(m_pPeds));
    std::memset(m_pPedsToRemove, 0, sizeof(m_pPedsToRemove));
    m_pEntity = entity;
    m_groupId = static_cast<int8>(groupId);
    m_numInteriors = 0;
    m_numPeds = 0;
}
__attribute__((weak)) void InteriorGroup_c::Exit() { ++g_groupExit; }
__attribute__((weak)) void InteriorGroup_c::Update() {
    ++g_groupUpdate;
}
__attribute__((weak)) void InteriorGroup_c::Setup() {
    ++g_groupSetup;
    m_groupType = 0;
}
__attribute__((weak)) void InteriorGroup_c::AddInterior(
    Interior_c* interior) {
    m_pInteriors[m_numInteriors++] = interior;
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
};
__attribute__((weak)) CAnimBlockMin
    CAnimManager::ms_aAnimBlocks[180] = {};
__attribute__((weak)) int32 CAnimManager::GetAnimationBlockIndex(
    const char* name) {
    if (!std::strcmp(name, "int_house"))
        return 5;
    if (!std::strcmp(name, "int_shop"))
        return 6;
    if (!std::strcmp(name, "int_office"))
        return 7;
    return -1;
}

class CBaseModelInfo {
public:
    C2dEffect* Get2dEffect(int32 index);
};
static std::map<void*, std::vector<C2dEffect*>> g_modelEffects;
__attribute__((weak)) C2dEffect* CBaseModelInfo::Get2dEffect(
    int32 index) {
    return g_modelEffects[this][index];
}

class CWorld {
public:
    static void FindObjectsInRange(const CVector&, float radius, bool,
                                   int16* count, int16 maxCount,
                                   CEntity** entities, bool, bool,
                                   bool, bool, bool);
};
__attribute__((weak)) void CWorld::FindObjectsInRange(
    const CVector&, float radius, bool, int16* count, int16 maxCount,
    CEntity** entities, bool, bool, bool, bool, bool) {
    g_scanRadius = radius;
    g_scanMax = maxCount;
    *count = static_cast<int16>(g_scanEntities.size());
    for (std::size_t i = 0; i < g_scanEntities.size(); ++i)
        entities[i] = g_scanEntities[i];
}

__attribute__((weak)) void CPlaceable::AllocateMatrix() {
    m_pMat = new CMatrix();
    m_pMat->tx = m_transform.m_translate.x;
    m_pMat->ty = m_transform.m_translate.y;
    m_pMat->tz = m_transform.m_translate.z;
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

// ---- fakes: unmapped externals -------------------------------------
ListItem_c::ListItem_c() {
    ++g_listItemCtor;
    m_prev = m_next = nullptr;
}
ListItem_c::~ListItem_c() { ++g_listItemDtor; }
List_c::List_c() {
    ++g_listCtor;
    m_head = m_tail = nullptr;
    m_numItems = 0;
}
List_c::~List_c() { ++g_listDtor; }
int32 List_c::AddItem(ListItem_c* item) {
    item->m_prev = m_tail;
    item->m_next = nullptr;
    if (m_tail)
        m_tail->m_next = item;
    else
        m_head = item;
    m_tail = item;
    return ++m_numItems;
}
int32 List_c::RemoveItem(ListItem_c* item) {
    if (item->m_prev)
        item->m_prev->m_next = item->m_next;
    else
        m_head = item->m_next;
    if (item->m_next)
        item->m_next->m_prev = item->m_prev;
    else
        m_tail = item->m_prev;
    item->m_prev = item->m_next = nullptr;
    return --m_numItems;
}
ListItem_c* List_c::RemoveHead() {
    if (!m_head)
        return nullptr;
    ListItem_c* head = m_head;
    RemoveItem(head);
    return head;
}
int32 List_c::RemoveAll() {
    m_head = m_tail = nullptr;
    m_numItems = 0;
    return 0;
}

class FurnitureManager_c {
public:
    uint8 Init();
    void Exit();
};
uint8 FurnitureManager_c::Init() {
    ++g_furnitureInit;
    return 1;
}
void FurnitureManager_c::Exit() { ++g_furnitureExit; }

class CModelInfo {
public:
    static void** ms_modelInfoPtrs;
};
static void* g_modelPtrs[64] = {};
void** CModelInfo::ms_modelInfoPtrs = g_modelPtrs;
class CGame {
public:
    static int32 currArea;
};
int32 CGame::currArea = 0;
class CTimer {
public:
    static uint32 m_snTimeInMilliseconds;
};
uint32 CTimer::m_snTimeInMilliseconds = 0;
class CTaskManager {
public:
    void* GetActiveTask() const;
};
void* CTaskManager::GetActiveTask() const {
    ++g_getActiveTaskCalls;
    return g_activeTask;
}
CPed* FindPlayerPed(int32 player) {
    ++g_playerCalls[player];
    auto it = g_players.find(player);
    return it == g_players.end() ? nullptr : it->second;
}

// Globals the manager TU references (buffers, not constructed
// through a C++ ctor — the original has no C1 to call).
alignas(16) char g_interiorManBuf[sizeof(InteriorManager_c)]
    asm("g_interiorMan");
alignas(16) char g_furnitureMan[0x4200];
alignas(16) char TheCamera[0x100];

void ConstructManager(InteriorManager_c* mgr)
    asm("_ZN17InteriorManager_cC2Ev");
void DestructManager(InteriorManager_c* mgr)
    asm("_ZN17InteriorManager_cD2Ev");

static InteriorManager_c* MakeManager() {
    void* mem = std::aligned_alloc(
        16, (sizeof(InteriorManager_c) + 15) & ~std::size_t(15));
    std::memset(mem, 0, sizeof(InteriorManager_c));
    auto* mgr = static_cast<InteriorManager_c*>(mem);
    ConstructManager(mgr);
    return mgr;
}

template <typename T>
static T& At(void* base, std::size_t offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}

static CEntity* MakeEntity(int16 model, uint8 area, CVector pos) {
    auto* mem = new unsigned char[0x100]();
    auto* entity = reinterpret_cast<CEntity*>(mem);
    entity->m_nModelIndex = model;
    entity->m_areaCode = area;
    entity->m_pRwObject =
        reinterpret_cast<RwObject*>(static_cast<uintptr_t>(1));
    entity->m_transform.m_translate = pos;
    return entity;
}

struct EffectBuf {
    CVector pos;
    uint8 type;
    uint8 pad[3];
    CInteriorAttr attr;
    uint8 tail[0xC];
};
static C2dEffect* MakeEffect(uint8 type, int8 group, CVector pos) {
    auto* buf = new EffectBuf{};
    buf->pos = pos;
    buf->type = type;
    buf->attr.m_group = group;
    return reinterpret_cast<C2dEffect*>(buf);
}

// Model info buffer: num2dEffects at 0x27, col model at 0x30.
static void MakeModel(int16 index,
                      std::vector<C2dEffect*> effects,
                      CVector boundMin = CVector(-10, -10, -10),
                      CVector boundMax = CVector(10, 10, 10)) {
    auto* mem = new unsigned char[0x40]();
    mem[0x27] = static_cast<uint8>(effects.size());
    auto* col = new CVector[2]{boundMin, boundMax};
    At<void*>(mem, 0x30) = col;
    g_modelPtrs[index] = mem;
    g_modelEffects[mem] = effects;
}

static void SetCameraPos(CVector pos) {
    At<void*>(TheCamera, 0x18) = nullptr;
    At<CVector>(TheCamera, 0x8) = pos;
}

int main() {
    auto* globalMgr =
        reinterpret_cast<InteriorManager_c*>(g_interiorManBuf);
    std::memset(g_interiorManBuf, 0, sizeof(g_interiorManBuf));
    ConstructManager(globalMgr);

    // Ctor: 8 interiors, 3 lists, 8 group bases, empty rect.
    {
        int ic = g_interiorCtor, lc = g_listCtor,
            lic = g_listItemCtor;
        InteriorManager_c* mgr = MakeManager();
        CHECK(g_interiorCtor == ic + 8);
        // +8 furniture lists inside the interiors, +8 ListItem
        // bases of the interiors on top of the manager's own.
        CHECK(g_listCtor == lc + 3 + 8);
        CHECK(g_listItemCtor == lic + 8 + 8);
        CHECK(mgr->m_entryExitRect.left == 1000000.0f);
        CHECK(mgr->m_entryExitRect.top == -1000000.0f);
        int id = g_interiorDtor, ld = g_listDtor,
            lid = g_listItemDtor;
        DestructManager(mgr);
        CHECK(g_interiorDtor == id + 8);
        CHECK(g_listDtor == ld + 3 + 8);
        CHECK(g_listItemDtor == lid + 8 + 8);
    }

    // Init on a fresh manager: interiors go to the GLOBAL pool
    // (quirk), groups to its own pool with ids 0..7.
    {
        InteriorManager_c* mgr = MakeManager();
        int fi = g_furnitureInit;
        CHECK(mgr->Init() == 1);
        CHECK(g_furnitureInit == fi + 1);
        CHECK(mgr->m_freeze == 0 && mgr->m_active == 1 &&
              mgr->m_activePeds == 1);
        CHECK(globalMgr->m_interiorPool.m_numItems == 8);
        CHECK(mgr->m_interiorPool.m_numItems == 0);
        CHECK(mgr->m_interiorGroupPool.m_numItems == 8);
        for (int i = 0; i < 8; ++i)
            CHECK(mgr->m_interiorGroups[i].m_id == i);
        CHECK(mgr->m_pEntryExit == nullptr);
        CHECK(mgr->m_numStealInfosIds == 0);
        CHECK(mgr->m_numStealableObjects == 0);
        for (uint8 alive : mgr->m_pedsAlive)
            CHECK(alive == 1);
        CHECK(mgr->m_timeLastPickupsGenerated == -180000);

        // Freeze/Activate/ActivatePeds + pool round-trip.
        mgr->Freeze(1);
        mgr->Activate(0);
        mgr->ActivatePeds(0);
        CHECK(mgr->m_freeze == 1 && mgr->m_active == 0 &&
              mgr->m_activePeds == 0);
        mgr->ReturnInteriorToPool(&mgr->m_interiors[3]);
        CHECK(mgr->GetInteriorFromPool() == &mgr->m_interiors[3]);
        CHECK(mgr->GetInteriorFromPool() == nullptr);
    }

    // Stealable bookkeeping.
    {
        InteriorManager_c* mgr = MakeManager();
        CEntity* e1 = MakeEntity(1, 0, CVector());
        CEntity* e2 = MakeEntity(1, 0, CVector());
        mgr->m_numStealableObjects = 2;
        mgr->m_stealableInfos[0] = {e1, 10, 20, CVector(1, 2, 3), 0};
        mgr->m_stealableInfos[1] = {e2, 11, 20, CVector(4, 5, 6), 0};
        CHECK(mgr->FindStealableObjectId(e2) == 1);
        CHECK(mgr->FindStealableObjectId(20, 10, CVector(1, 2, 3)) ==
              0);
        CHECK(mgr->FindStealableObjectId(20, 10, CVector(1, 2, 4)) ==
              -1);
        CHECK(mgr->FindStealableObjectId(21, 10, CVector(1, 2, 3)) ==
              -1);
        mgr->SetStealableObjectStolen(e1, 1);
        CHECK(mgr->m_stealableInfos[0].isStolen == 1);
        mgr->SetStealableObjectStolen(MakeEntity(1, 0, CVector()), 1);
        mgr->m_numStealInfosIds = 2;
        mgr->m_stealInfoSetupIds[0] = 42;
        mgr->m_stealInfoSetupIds[1] = 43;
        mgr->m_interiors[0].m_id = 43;
        CHECK(mgr->HasInteriorHadStealDataSetup(&mgr->m_interiors[0]) ==
              1);
        mgr->m_interiors[0].m_id = 44;
        CHECK(mgr->HasInteriorHadStealDataSetup(&mgr->m_interiors[0]) ==
              0);
    }

    // AreAnimsLoaded: name table + block-0 fallback (quirk).
    {
        InteriorManager_c* mgr = MakeManager();
        CAnimManager::ms_aAnimBlocks[0].loaded = 1;
        CAnimManager::ms_aAnimBlocks[5].loaded = 0;
        CAnimManager::ms_aAnimBlocks[6].loaded = 1;
        CAnimManager::ms_aAnimBlocks[7].loaded = 0;
        CHECK(mgr->AreAnimsLoaded(0) == 0);
        CHECK(mgr->AreAnimsLoaded(1) == 1);
        CHECK(mgr->AreAnimsLoaded(2) == 0);
        CHECK(mgr->AreAnimsLoaded(3) == 1);
        CHECK(mgr->AreAnimsLoaded(-1) == 1);
    }

    // SetEntryExitPtr: area-0 linked exit is a no-op; a changed
    // rect resets steal data; the same rect does not.
    {
        InteriorManager_c* mgr = MakeManager();
        mgr->Init();
        auto* exitBuf = new unsigned char[0x40]();
        auto* entryExit = reinterpret_cast<CEntryExit*>(exitBuf);
        At<CRect>(exitBuf, 0x8) = CRect(0, 10, 10, 0);
        mgr->m_numStealableObjects = 5;
        mgr->SetEntryExitPtr(entryExit); // areacode 0
        CHECK(mgr->m_pEntryExit == nullptr);
        CHECK(mgr->m_numStealableObjects == 5);
        At<uint8>(exitBuf, 0x32) = 3;
        mgr->m_numStealInfosIds = 4;
        mgr->m_pedsAlive[0] = 0;
        mgr->SetEntryExitPtr(entryExit);
        CHECK(mgr->m_pEntryExit == entryExit);
        CHECK(mgr->m_numStealableObjects == 0);
        CHECK(mgr->m_numStealInfosIds == 0);
        CHECK(mgr->m_pedsAlive[0] == 1);
        CHECK(mgr->m_entryExitRect.right == 10.0f);
        mgr->m_numStealableObjects = 6;
        mgr->SetEntryExitPtr(entryExit); // same rect
        CHECK(mgr->m_numStealableObjects == 6);
        // Linked exit's area code is what counts.
        auto* linkedBuf = new unsigned char[0x40]();
        At<CEntryExit*>(exitBuf, 0x38) =
            reinterpret_cast<CEntryExit*>(linkedBuf);
        At<uint8>(exitBuf, 0x32) = 0;
        At<uint8>(linkedBuf, 0x32) = 2;
        At<CRect>(exitBuf, 0x8) = CRect(1, 11, 11, 1);
        mgr->SetEntryExitPtr(entryExit);
        CHECK(mgr->m_numStealableObjects == 0);
        CHECK(mgr->m_entryExitRect.left == 1.0f);
    }

    // Group/ped/vector lookups + bounding box.
    {
        InteriorManager_c* mgr = MakeManager();
        mgr->Init();
        InteriorGroup_c* group =
            static_cast<InteriorGroup_c*>(
                mgr->m_interiorGroupPool.RemoveHead());
        CEntity* entity = MakeEntity(1, 0, CVector());
        group->Init(entity, 1);
        group->m_groupType = 2;
        mgr->m_interiorGroupList.AddItem(group);
        auto* ped = reinterpret_cast<CPed*>(
            MakeEntity(1, 0, CVector(1, 1, 1)));
        group->m_pPeds[0] = ped;
        group->m_numPeds = 1;
        Interior_c* interior = &mgr->m_interiors[0];
        group->m_pInteriors[0] = interior;
        CHECK(mgr->IsGroupActive(2) == 1);
        CHECK(mgr->IsGroupActive(1) == 0);
        CHECK(mgr->GetPedsInteriorGroup(ped) == group);
        CHECK(mgr->GetPedsInteriorGroup(reinterpret_cast<CPed*>(
                  MakeEntity(1, 0, CVector()))) == nullptr);
        g_ptInside[interior] = false;
        CHECK(mgr->GetPedsInterior(ped) == nullptr);
        g_ptInside[interior] = true;
        CHECK(mgr->GetPedsInterior(ped) == interior);
        CVector pos(0, 0, 0);
        CHECK(mgr->GetVectorsInterior(&pos) == interior);
        g_ptInside[interior] = false;
        CHECK(mgr->GetVectorsInterior(&pos) == nullptr);
        CVector corners[8];
        CHECK(mgr->GetBoundingBox(entity, corners) == 0);
        g_furnitureEntity[entity] =
            reinterpret_cast<FurnitureEntity_c*>(static_cast<
                                                 uintptr_t>(0x1234));
        CHECK(mgr->GetBoundingBox(entity, corners) == 7);
        CHECK(corners[0].x == 1.0f && corners[0].z == 3.0f);
    }

    // AddSameGroupEffectInfos: same group only, cap numEffects 8.
    {
        InteriorManager_c* mgr = MakeManager();
        CEntity* entity = MakeEntity(2, 0, CVector());
        std::vector<C2dEffect*> effects;
        for (int i = 0; i < 10; ++i)
            effects.push_back(MakeEffect(5, i == 9 ? 2 : 1,
                                         CVector()));
        effects[3] = MakeEffect(4, 1, CVector()); // wrong type
        MakeModel(2, effects);
        InteriorEffectInfo_t info{};
        info.pEntity = entity;
        info.numEffects = 1;
        info.pEffects[0] = effects[0];
        info.effectIds[0] = 0;
        mgr->AddSameGroupEffectInfos(&info, 999);
        CHECK(info.numEffects == 8);
        CHECK(info.effectIds[1] == 1);
        CHECK(info.effectIds[7] == 8);
    }

    // PruneVisibleEffects: 2D distance, sort, cull by budget
    // and by maxDist; under budget is a no-op.
    {
        InteriorManager_c* mgr = MakeManager();
        SetCameraPos(CVector(0, 0, 0));
        CEntity* entity = MakeEntity(3, 0, CVector(0, 0, 0));
        MakeModel(3, {});
        InteriorEffectInfo_t infos[3]{};
        auto setup = [&](int i, CVector effectPos, int32 num) {
            infos[i].pEntity = entity;
            infos[i].numEffects = num;
            infos[i].pEffects[0] =
                MakeEffect(5, 1, effectPos);
            infos[i].pEffects[1] = infos[i].pEffects[0];
            infos[i].culled = 0;
        };
        setup(0, CVector(30, 40, 1000), 2); // distSq 2500, z ignored
        setup(1, CVector(3, 4, 0), 2);      // 25
        setup(2, CVector(6, 8, 0), 2);      // 100
        mgr->PruneVisibleEffects(infos, 3, 8, 20.0f); // total 6 <= 8
        CHECK(infos[0].culled == 0 && infos[0].distSq == 0.0f);
        mgr->PruneVisibleEffects(infos, 3, 4, 20.0f);
        CHECK(infos[0].distSq == 25.0f && infos[0].culled == 0);
        CHECK(infos[1].distSq == 100.0f && infos[1].culled == 0);
        CHECK(infos[2].distSq == 2500.0f && infos[2].culled == 1);
        // Budget alone culls even within distance.
        infos[2].culled = 0;
        mgr->PruneVisibleEffects(infos, 3, 3, 1000.0f);
        CHECK(infos[0].culled == 0);
        CHECK(infos[1].culled == 1 && infos[2].culled == 1);
    }

    // IsInteriorEffectVisible: camera / player0 / player1 in the
    // entity's world AABB; effect argument ignored; player1 is
    // fetched twice (quirk).
    {
        InteriorManager_c* mgr = MakeManager();
        CEntity* entity = MakeEntity(4, 0, CVector(100, 0, 0));
        MakeModel(4, {}, CVector(-1, -1, -1), CVector(1, 1, 1));
        SetCameraPos(CVector(0, 0, 0));
        auto* p0 = reinterpret_cast<CPed*>(
            MakeEntity(1, 0, CVector(0, 0, 0)));
        g_players[0] = p0;
        g_players.erase(1);
        CHECK(mgr->IsInteriorEffectVisible(nullptr, entity) == 0);
        reinterpret_cast<CEntity*>(p0)->m_transform.m_translate =
            CVector(100, 0, 0);
        CHECK(mgr->IsInteriorEffectVisible(nullptr, entity) == 1);
        reinterpret_cast<CEntity*>(p0)->m_transform.m_translate =
            CVector(0, 0, 0);
        auto* p1 = reinterpret_cast<CPed*>(
            MakeEntity(1, 0, CVector(101, 1, 1)));
        g_players[1] = p1;
        int calls = g_playerCalls[1];
        CHECK(mgr->IsInteriorEffectVisible(nullptr, entity) == 1);
        CHECK(g_playerCalls[1] == calls + 2);
        SetCameraPos(CVector(99, -1, 0));
        g_players.erase(1);
        CHECK(mgr->IsInteriorEffectVisible(nullptr, entity) == 1);
    }

    // GetVisibleEffects: area/type filtering, duplicate-counter
    // quirk, AddSameGroup fill-in, maxInfos cap.
    {
        InteriorManager_c* mgr = MakeManager();
        SetCameraPos(CVector(0, 0, 0));
        CGame::currArea = 5;
        CEntity* entity = MakeEntity(5, 5, CVector(0, 0, 0));
        auto* e0 = MakeEffect(5, 1, CVector());
        auto* e1 = MakeEffect(5, 1, CVector());
        auto* e2 = MakeEffect(5, 2, CVector());
        auto* e3 = MakeEffect(4, 1, CVector());
        MakeModel(5, {e0, e1, e2, e3});
        CEntity* wrongArea = MakeEntity(5, 6, CVector());
        CEntity* noRw = MakeEntity(5, 5, CVector());
        noRw->m_pRwObject = nullptr;
        g_scanEntities = {wrongArea, noRw, entity};
        InteriorEffectInfo_t infos[4]{};
        int32 num = mgr->GetVisibleEffects(infos, 4);
        CHECK(g_scanRadius == 100.0f && g_scanMax == 0x800);
        // e0 appended; e1: counter resets on group match, so it
        // is NOT a duplicate (quirk) and is appended too; e2:
        // two mismatches, duplicate, skipped.
        CHECK(num == 2);
        CHECK(infos[0].pEntity == entity &&
              infos[0].effectIds[0] == 0);
        CHECK(infos[1].effectIds[0] == 1);
        // AddSameGroupEffectInfos ran on both.
        CHECK(infos[0].numEffects == 2 &&
              infos[0].effectIds[1] == 1);
        CHECK(infos[1].numEffects == 2 &&
              infos[1].effectIds[1] == 0);
        CHECK(mgr->GetVisibleEffects(infos, 1) == 1);
        g_scanEntities.clear();
        CHECK(mgr->GetVisibleEffects(infos, 4) == 0);
    }

    // Update end-to-end on the global manager.
    {
        globalMgr->m_interiorPool.RemoveAll();
        globalMgr->Init(); // interiors/groups into its own pools
        SetCameraPos(CVector(0, 0, 0));
        CGame::currArea = 5;
        CTimer::m_snTimeInMilliseconds = 12345;
        CEntity* entity = MakeEntity(6, 5, CVector(2, 3, 4));
        auto* e0 = MakeEffect(5, 1, CVector(1, 0, 0));
        auto* e1 = MakeEffect(5, 1, CVector(2, 0, 0));
        MakeModel(6, {e0, e1});
        g_scanEntities = {entity};
        auto* player = reinterpret_cast<CPed*>(
            MakeEntity(1, 5, CVector(0, 0, 0)));
        g_players[-1] = player;
        g_players[0] = player;
        g_players.erase(1);
        // Task manager pointer at player+0x538, task vtable slot
        // 0x28 returns the task type.
        static void* vtable[8];
        vtable[5] = reinterpret_cast<void*>(
            +[](void*) -> int32 { return g_taskType; });
        static unsigned char taskBuf[0x20];
        At<void*>(taskBuf, 0) = vtable;
        g_activeTask = taskBuf;
        static unsigned char taskMgrBuf[0x20];
        At<void*>(player, 0x538) = taskMgrBuf;
        g_taskType = 100;

        int setups = g_groupSetup, updates = g_groupUpdate;
        int taskCalls = g_getActiveTaskCalls;
        CHECK(globalMgr->Update() == true);
        CHECK(g_getActiveTaskCalls == taskCalls + 2); // twice
        // Two infos (duplicate-counter quirk) -> two groups,
        // each with both interiors.
        CHECK(globalMgr->m_interiorGroupList.m_numItems == 2);
        CHECK(g_groupSetup == setups + 2);
        CHECK(g_groupUpdate == updates + 2);
        CHECK(globalMgr->m_timeLastPickupsGenerated == 12345);
        auto* group = static_cast<InteriorGroup_c*>(
            globalMgr->m_interiorGroupList.m_head);
        CHECK(group->m_pEntity == entity && group->m_groupId == 1);
        CHECK(group->m_numInteriors == 2);
        // m_id = effectId + (int)(x*y*z) = effectId + 24.
        CHECK(group->m_pInteriors[0]->m_id == 24);
        CHECK(group->m_pInteriors[1]->m_id == 25);
        CHECK(group->m_pInteriors[0]->m_areaCode == 5);
        CHECK(group->m_pInteriors[0]->m_pInteriorGroup == group);

        // Frozen: no group updates, returns false.
        globalMgr->Freeze(1);
        updates = g_groupUpdate;
        CHECK(globalMgr->Update() == false);
        CHECK(g_groupUpdate == updates);
        globalMgr->Freeze(0);

        // Task type 709: no visible scan, all groups dropped.
        g_taskType = 709;
        int exits = g_groupExit;
        CHECK(globalMgr->Update() == false);
        CHECK(globalMgr->m_interiorGroupList.m_numItems == 0);
        CHECK(g_groupExit == exits + 2);
        CHECK(globalMgr->m_interiorGroupPool.m_numItems == 8);

        // Exit: groups exited, lists cleared, furniture exited.
        globalMgr->Exit();
        CHECK(globalMgr->m_interiorPool.m_numItems == 0);
        CHECK(globalMgr->m_interiorGroupPool.m_numItems == 0);
        CHECK(g_furnitureExit >= 1);
    }

    if (failures == 0)
        std::printf("test_interior_manager: all checks passed\n");
    return failures ? 1 : 0;
}
