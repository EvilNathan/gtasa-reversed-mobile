// InteriorManager_c — see InteriorManager.h. Bodies from the
// arm64 disassembly of the locked target build, 0x5338C0..
// 0x534EEC + Init 0x561D00. Status: reversed, NOT yet verified
// on device. Claims TERAMATI unless marked INFERENSI /
// BELUM TERBUKTI.
//
// Quirks kept as-is (TERAMATI): only C2/D2 ctor/dtor symbols;
// Init returns this manager's interiors to the *global*
// g_interiorMan pool and stamps m_timeLastPickupsGenerated
// with -180000; Update returns false at once when frozen
// (groups not updated either), calls GetActiveTask twice,
// never null-checks the player or the group taken from the
// pool, and its already-exists test is a counter that
// increments on group-id mismatch and resets on match (only
// the low byte is tested) — the same counter pattern is the
// duplicate test in GetVisibleEffects; SetEntryExitPtr does
// nothing at all when the linked entry exit has area code 0;
// AreAnimsLoaded falls back to anim block 0 for group types
// outside 0..2; IsInteriorEffectVisible ignores its effect
// argument, calls FindPlayerPed(1) twice and never
// null-checks player 0; AddSameGroupEffectInfos ignores its
// second argument; PruneVisibleEffects measures 2D distance
// only (z ignored) and never clears culled on kept infos;
// GetVisibleEffects caps the scan at 2048 entities / radius
// 100 and re-reads the entity count every iteration.

#include "InteriorManager.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <new>

#include "../Maths/Maths.h" // operator*(CMatrix, CVector)

// ---- external declarations (minimal, original mangled names) ----
// Classes owned by other batches; only what this TU calls.

class FurnitureManager_c {
public:
    uint8 Init(); // 0x561EDC, bool8
    void Exit();  // 0x52AAF0
};
extern FurnitureManager_c g_furnitureMan; // 0xC24888

struct CAnimBlockMin {
    char name[16];
    uint8 loaded; // 0x10
    uint8 pad[0xF];
};
class CAnimManager {
public:
    static CAnimBlockMin ms_aAnimBlocks[180];
    static int32 GetAnimationBlockIndex(const char* name);
};

// C2dEffect fields this TU touches (Renderer/2DEffect.h owns
// the full layout, size 0x40): pos at 0, type at 0x0C, and the
// embedded CInteriorAttr at 0x10 (its m_group is byte 0x11).
struct C2dEffectFields {
    CVector m_posn;      // 0x00
    uint8 m_type;        // 0x0C
    uint8 pad0D[3];
    CInteriorAttr m_attr; // 0x10
};

// CBaseModelInfo fields: m_num2dEffects at 0x27, col model
// pointer at 0x30 (TERAMATI offsets).
struct CBaseModelInfoFields {
    uint8 pad00[0x27];
    uint8 m_num2dEffects; // 0x27
    uint8 pad28[8];
    void* m_pColModel;    // 0x30
};
class CBaseModelInfo {
public:
    C2dEffect* Get2dEffect(int32 index); // 0x45B5DC
};
class CModelInfo {
public:
    static void** ms_modelInfoPtrs;
};

class CWorld {
public:
    static void FindObjectsInRange(const CVector& pos, float radius,
                                   bool dist2D, int16* count,
                                   int16 maxCount, CEntity** entities,
                                   bool buildings, bool vehicles,
                                   bool peds, bool objects,
                                   bool dummies); // 0x50D01C
};
class CGame {
public:
    static int32 currArea;
};
class CTimer {
public:
    static uint32 m_snTimeInMilliseconds;
};
class CTaskManager {
public:
    void* GetActiveTask() const; // 0x64E274, returns CTask*
};
CPed* FindPlayerPed(int32 player); // 0x4EFAE0

// TheCamera reached by offset (Camera.h owns the real type);
// position follows the CPlaceable layout (+0x18 matrix, else
// +0x08 transform).
extern char TheCamera[];

namespace {

template <typename T>
T& At(void* base, std::size_t offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}
template <typename T>
const T& At(const void* base, std::size_t offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const char*>(base) + offset);
}

C2dEffectFields& Effect(C2dEffect* effect) {
    return *reinterpret_cast<C2dEffectFields*>(effect);
}
CBaseModelInfoFields& ModelInfo(CEntity* entity) {
    return *reinterpret_cast<CBaseModelInfoFields*>(
        CModelInfo::ms_modelInfoPtrs[entity->m_nModelIndex]);
}

// Position pointer exactly as the original inlines it: matrix
// translation at +0x30 when allocated, else transform at +0x08.
CVector* EntityPos(CEntity* entity) {
    if (entity->m_pMat)
        return reinterpret_cast<CVector*>(
            reinterpret_cast<char*>(entity->m_pMat) + 0x30);
    return &entity->m_transform.m_translate;
}
CVector* CameraPos() {
    void* mat = At<void*>(TheCamera, 0x18);
    if (mat)
        return &At<CVector>(mat, 0x30);
    return &At<CVector>(TheCamera, 0x8);
}

// Entity matrix, allocating like the original inline GetMatrix.
CMatrix* EntityMatrix(CEntity* entity) {
    if (!entity->m_pMat) {
        entity->AllocateMatrix();
        entity->m_transform.UpdateMatrix(entity->m_pMat);
    }
    return entity->m_pMat;
}

bool InsideBox(const CVector& pos, const CVector& lo,
               const CVector& hi) {
    return pos.x >= lo.x && pos.x <= hi.x && pos.y >= lo.y &&
           pos.y <= hi.y && pos.z >= lo.z && pos.z <= hi.z;
}

// The mismatch-counter duplicate test shared by Update and
// GetVisibleEffects (see quirk note): increment on mismatch,
// reset to 0 on match; only the low byte is tested.
struct GroupIdCounter {
    int32 count = 0;
    void Observe(int32 existing, int32 wanted) {
        count = (existing != wanted) ? count + 1 : 0;
    }
    bool Test() const { return (count & 0xFF) != 0; }
};

} // namespace

// ---- ctor/dtor: C2/D2 only, as in the binary ----

__attribute__((used)) void Construct(InteriorManager_c* self)
    asm("_ZN17InteriorManager_cC2Ev");
void Construct(InteriorManager_c* self) {
    for (auto& interior : self->m_interiors)
        new (&interior) Interior_c();
    new (&self->m_interiorPool) List_c();
    for (auto& group : self->m_interiorGroups)
        new (static_cast<ListItem_c*>(&group)) ListItem_c();
    new (&self->m_interiorGroupList) List_c();
    new (&self->m_interiorGroupPool) List_c();
    self->m_entryExitRect = CRect(1000000.0f, -1000000.0f,
                                  -1000000.0f, 1000000.0f);
}

__attribute__((used)) void Destruct(InteriorManager_c* self)
    asm("_ZN17InteriorManager_cD2Ev");
void Destruct(InteriorManager_c* self) {
    self->m_interiorGroupPool.~List_c();
    self->m_interiorGroupList.~List_c();
    for (int32 i = 7; i >= 0; --i)
        static_cast<ListItem_c*>(&self->m_interiorGroups[i])
            ->~ListItem_c();
    self->m_interiorPool.~List_c();
    for (int32 i = 7; i >= 0; --i)
        self->m_interiors[i].~Interior_c();
}

// ---- lifecycle ----

uint8 InteriorManager_c::Init() {
    m_freeze = 0;
    m_active = 1;
    m_activePeds = 1;
    for (auto& interior : m_interiors)
        g_interiorMan.ReturnInteriorToPool(&interior);
    for (int32 i = 0; i < 8; ++i) {
        m_interiorGroups[i].m_id = static_cast<int8>(i);
        m_interiorGroupPool.AddItem(&m_interiorGroups[i]);
    }
    g_furnitureMan.Init();
    m_pEntryExit = nullptr;
    m_numStealInfosIds = 0;
    m_numStealableObjects = 0;
    std::memset(m_pedsAlive, 1, sizeof(m_pedsAlive));
    m_timeLastPickupsGenerated = -180000;
    return 1;
}

void InteriorManager_c::Exit() {
    for (auto* item = m_interiorGroupList.m_head; item;) {
        auto* group = static_cast<InteriorGroup_c*>(item);
        group->Exit();
        item = item->m_next; // read after Exit, as the original
    }
    m_interiorGroupList.RemoveAll();
    m_interiorPool.RemoveAll();
    m_interiorGroupPool.RemoveAll();
    g_furnitureMan.Exit();
}

bool InteriorManager_c::Update() {
    if (m_freeze)
        return false;

    CPed* player = FindPlayerPed(-1);
    auto* playerEntity = reinterpret_cast<CEntity*>(player);
    InteriorEffectInfo_t infos[32];
    int32 numInfos = 0;
    if (playerEntity->m_areaCode && m_active) {
        void* taskMgr = At<void*>(player, 0x538);
        auto* mgr = reinterpret_cast<CTaskManager*>(
            static_cast<char*>(taskMgr) + 8);
        if (mgr->GetActiveTask()) {
            void* task = mgr->GetActiveTask();
            using GetTaskType = int32 (*)(void*);
            auto getType = At<GetTaskType>(At<void*>(task, 0), 0x28);
            if (getType(task) != 0x2C5)
                numInfos = GetVisibleEffects(infos, 32);
        }
    }
    PruneVisibleEffects(infos, numInfos, 8, 20.0f);

    // Drop groups with no matching non-culled visible info.
    for (auto* item = m_interiorGroupList.m_head; item;) {
        auto* group = static_cast<InteriorGroup_c*>(item);
        item = item->m_next;
        bool keep = false;
        for (int32 i = 0; i < numInfos; ++i) {
            if (infos[i].pEntity == group->m_pEntity &&
                group->m_groupId ==
                    Effect(infos[i].pEffects[0]).m_attr.m_group &&
                !infos[i].culled) {
                keep = true;
                break;
            }
        }
        if (!keep) {
            group->Exit();
            m_interiorGroupList.RemoveItem(group);
            m_interiorGroupPool.AddItem(group);
        }
    }

    bool created = false;
    for (int32 i = 0; i < numInfos; ++i) {
        InteriorEffectInfo_t& info = infos[i];
        if (info.culled)
            continue;
        GroupIdCounter exists;
        for (auto* item = m_interiorGroupList.m_head; item;
             item = item->m_next) {
            auto* group = static_cast<InteriorGroup_c*>(item);
            if (group->m_pEntity == info.pEntity)
                exists.Observe(
                    group->m_groupId,
                    Effect(info.pEffects[0]).m_attr.m_group);
        }
        if (exists.Test())
            continue;

        auto* group = static_cast<InteriorGroup_c*>(
            m_interiorGroupPool.RemoveHead());
        group->Init(info.pEntity,
                    Effect(info.pEffects[0]).m_attr.m_group);
        group->m_pEntryExit = m_pEntryExit;
        m_interiorGroupList.AddItem(group);
        for (int32 j = 0; j < info.numEffects; ++j) {
            auto* interior = static_cast<Interior_c*>(
                m_interiorPool.RemoveHead());
            if (!interior)
                continue;
            CVector* pos = EntityPos(info.pEntity);
            interior->m_id =
                info.effectIds[j] +
                static_cast<int32>(pos->x * pos->y * pos->z);
            interior->m_box = &Effect(info.pEffects[j]).m_attr;
            interior->m_pInteriorGroup = group;
            interior->m_areaCode = info.pEntity->m_areaCode;
            interior->Init(reinterpret_cast<RwV3d*>(
                &Effect(info.pEffects[j]).m_posn));
            group->AddInterior(interior);
            created = true;
        }
        group->Setup();
        m_timeLastPickupsGenerated =
            static_cast<int32>(CTimer::m_snTimeInMilliseconds);
    }

    for (auto* item = m_interiorGroupList.m_head; item;) {
        auto* group = static_cast<InteriorGroup_c*>(item);
        group->Update();
        item = item->m_next; // read after Update, as the original
    }
    return created;
}

// ---- small accessors ----

void InteriorManager_c::Freeze(uint8 freeze) { m_freeze = freeze; }
void InteriorManager_c::Activate(uint8 active) { m_active = active; }
void InteriorManager_c::ActivatePeds(uint8 active) {
    m_activePeds = active;
}

Interior_c* InteriorManager_c::GetInteriorFromPool() {
    return static_cast<Interior_c*>(m_interiorPool.RemoveHead());
}

void InteriorManager_c::ReturnInteriorToPool(Interior_c* interior) {
    m_interiorPool.AddItem(interior);
}

uint8 InteriorManager_c::GetBoundingBox(CEntity* entity,
                                        CVector* corners) {
    for (auto* item = m_interiorGroupList.m_head; item;
         item = item->m_next) {
        auto* group = static_cast<InteriorGroup_c*>(item);
        for (auto* interior : group->m_pInteriors) {
            if (!interior)
                continue;
            if (FurnitureEntity_c* furniture =
                    interior->GetFurnitureEntity(entity))
                return interior->GetBoundingBox(furniture, corners);
        }
    }
    return 0;
}

uint8 InteriorManager_c::AreAnimsLoaded(int32 groupType) {
    static const char* const kNames[3] = {"int_house", "int_shop",
                                          "int_office"};
    int32 index = 0;
    if (static_cast<uint32>(groupType) <= 2)
        index = CAnimManager::GetAnimationBlockIndex(
            kNames[groupType]);
    return CAnimManager::ms_aAnimBlocks[index].loaded;
}

void InteriorManager_c::SetEntryExitPtr(CEntryExit* entryExit) {
    CEntryExit* linked = At<CEntryExit*>(entryExit, 0x38);
    CEntryExit* check = linked ? linked : entryExit;
    if (!At<uint8>(check, 0x32)) // linked area code
        return;
    const CRect& rect = At<CRect>(entryExit, 0x8);
    if (rect.top != m_entryExitRect.top ||
        rect.bottom != m_entryExitRect.bottom ||
        rect.left != m_entryExitRect.left ||
        rect.right != m_entryExitRect.right) {
        m_numStealableObjects = 0;
        m_numStealInfosIds = 0;
        std::memset(m_pedsAlive, 1, sizeof(m_pedsAlive));
    }
    m_pEntryExit = entryExit;
    m_entryExitRect = rect;
}

InteriorGroup_c* InteriorManager_c::GetPedsInteriorGroup(CPed* ped) {
    for (auto* item = m_interiorGroupList.m_head; item;
         item = item->m_next) {
        auto* group = static_cast<InteriorGroup_c*>(item);
        for (int32 i = 0; i < group->m_numPeds; ++i)
            if (group->m_pPeds[i] == ped)
                return group;
    }
    return nullptr;
}

Interior_c* InteriorManager_c::GetPedsInterior(CPed* ped) {
    InteriorGroup_c* group = GetPedsInteriorGroup(ped);
    if (!group)
        return nullptr;
    CVector* pos = EntityPos(reinterpret_cast<CEntity*>(ped));
    for (auto* interior : group->m_pInteriors)
        if (interior &&
            interior->IsPtInside(reinterpret_cast<RwV3d*>(pos),
                                 0.0f, 0.0f, 0.0f))
            return interior;
    return nullptr;
}

Interior_c* InteriorManager_c::GetVectorsInterior(CVector* pos) {
    for (auto* item = m_interiorGroupList.m_head; item;
         item = item->m_next) {
        auto* group = static_cast<InteriorGroup_c*>(item);
        for (auto* interior : group->m_pInteriors)
            if (interior &&
                interior->IsPtInside(
                    reinterpret_cast<RwV3d*>(pos), 0.0f, 0.0f, 0.0f))
                return interior;
    }
    return nullptr;
}

uint8 InteriorManager_c::IsGroupActive(int32 groupType) {
    for (auto* item = m_interiorGroupList.m_head; item;
         item = item->m_next)
        if (static_cast<InteriorGroup_c*>(item)->m_groupType ==
            groupType)
            return 1;
    return 0;
}

// ---- stealable objects ----

uint8 InteriorManager_c::HasInteriorHadStealDataSetup(
    Interior_c* interior) {
    for (int32 i = 0; i < m_numStealInfosIds; ++i)
        if (m_stealInfoSetupIds[i] == interior->m_id)
            return 1;
    return 0;
}

int32 InteriorManager_c::FindStealableObjectId(int32 interiorId,
                                               int32 modelIndex,
                                               CVector pos) {
    for (int32 i = 0; i < m_numStealableObjects; ++i) {
        const StealableInfo_t& info = m_stealableInfos[i];
        if (info.interiorId == interiorId &&
            info.modelIndex == modelIndex && info.pos.x == pos.x &&
            info.pos.y == pos.y && info.pos.z == pos.z)
            return i;
    }
    return -1;
}

int32 InteriorManager_c::FindStealableObjectId(CEntity* entity) {
    for (int32 i = 0; i < m_numStealableObjects; ++i)
        if (m_stealableInfos[i].pEntity == entity)
            return i;
    return -1;
}

void InteriorManager_c::SetStealableObjectStolen(CEntity* entity,
                                                 uint8 stolen) {
    for (int32 i = 0; i < m_numStealableObjects; ++i)
        if (m_stealableInfos[i].pEntity == entity) {
            m_stealableInfos[i].isStolen = stolen;
            return;
        }
}

// ---- visible effects ----

int32 InteriorManager_c::GetVisibleEffects(
    InteriorEffectInfo_t* infos, int32 maxInfos) {
    CEntity* entities[2048];
    int16 count = -1;
    CWorld::FindObjectsInRange(*CameraPos(), 100.0f, false, &count,
                               0x800, entities, true, false, false,
                               false, false);
    if (count < 1)
        return 0;

    int32 numInfos = 0;
    for (int32 i = 0; i < count; ++i) {
        CEntity* entity = entities[i];
        if (!entity->m_pRwObject)
            continue;
        if (entity->m_areaCode != 13 &&
            CGame::currArea != entity->m_areaCode)
            continue;
        CBaseModelInfoFields& model = ModelInfo(entity);
        auto* base = reinterpret_cast<CBaseModelInfo*>(&model);
        for (int32 j = 0; j < model.m_num2dEffects; ++j) {
            C2dEffect* effect = base->Get2dEffect(j);
            if (Effect(effect).m_type != 5)
                continue;
            if (!IsInteriorEffectVisible(effect, entity))
                continue;
            GroupIdCounter duplicate;
            for (int32 k = 0; k < numInfos; ++k)
                if (infos[k].pEntity == entity)
                    duplicate.Observe(
                        Effect(infos[k].pEffects[0])
                            .m_attr.m_group,
                        Effect(effect).m_attr.m_group);
            if (numInfos >= maxInfos || duplicate.Test())
                continue;
            InteriorEffectInfo_t& info = infos[numInfos++];
            info.pEntity = entity;
            info.numEffects = 1;
            info.pEffects[0] = effect;
            info.effectIds[0] = j;
            info.culled = 0;
        }
    }

    for (int32 i = 0; i < numInfos; ++i)
        AddSameGroupEffectInfos(&infos[i], 0);
    return numInfos;
}

uint8 InteriorManager_c::IsInteriorEffectVisible(
    C2dEffect* /*effect*/, CEntity* entity) {
    const CVector& boundMin =
        At<CVector>(ModelInfo(entity).m_pColModel, 0x0);
    const CVector& boundMax =
        At<CVector>(ModelInfo(entity).m_pColModel, 0xC);
    const CVector corners[8] = {
        {boundMin.x, boundMin.y, boundMin.z},
        {boundMin.x, boundMax.y, boundMin.z},
        {boundMax.x, boundMax.y, boundMin.z},
        {boundMax.x, boundMin.y, boundMin.z},
        {boundMin.x, boundMin.y, boundMax.z},
        {boundMin.x, boundMax.y, boundMax.z},
        {boundMax.x, boundMax.y, boundMax.z},
        {boundMax.x, boundMin.y, boundMax.z},
    };
    CVector lo(999999.0f, 999999.0f, 999999.0f);
    CVector hi(-999999.0f, -999999.0f, -999999.0f);
    for (const CVector& corner : corners) {
        CVector world = *EntityMatrix(entity) * corner;
        lo.x = std::fmin(lo.x, world.x);
        lo.y = std::fmin(lo.y, world.y);
        lo.z = std::fmin(lo.z, world.z);
        hi.x = std::fmax(hi.x, world.x);
        hi.y = std::fmax(hi.y, world.y);
        hi.z = std::fmax(hi.z, world.z);
    }

    uint8 visible = InsideBox(*CameraPos(), lo, hi) ? 1 : 0;
    CPed* player0 = FindPlayerPed(0);
    if (InsideBox(*EntityPos(reinterpret_cast<CEntity*>(player0)),
                  lo, hi))
        visible = 1;
    if (FindPlayerPed(1)) {
        CPed* player1 = FindPlayerPed(1);
        if (InsideBox(
                *EntityPos(reinterpret_cast<CEntity*>(player1)),
                lo, hi))
            visible = 1;
    }
    return visible;
}

void InteriorManager_c::AddSameGroupEffectInfos(
    InteriorEffectInfo_t* info, int32 /*unused*/) {
    CBaseModelInfoFields& model = ModelInfo(info->pEntity);
    auto* base = reinterpret_cast<CBaseModelInfo*>(&model);
    for (int32 i = 0; i < model.m_num2dEffects; ++i) {
        if (i == info->effectIds[0])
            continue;
        C2dEffect* effect = base->Get2dEffect(i);
        if (Effect(effect).m_type != 5)
            continue;
        if (Effect(effect).m_attr.m_group !=
            Effect(info->pEffects[0]).m_attr.m_group)
            continue;
        if (info->numEffects > 7)
            continue;
        info->pEffects[info->numEffects] = effect;
        info->effectIds[info->numEffects] = i;
        ++info->numEffects;
    }
}

void InteriorManager_c::PruneVisibleEffects(
    InteriorEffectInfo_t* infos, int32 numInfos, int32 maxEffects,
    float maxDist) {
    int32 total = 0;
    for (int32 i = 0; i < numInfos; ++i)
        total += infos[i].numEffects;
    if (total <= maxEffects)
        return;

    const CVector& cam = *CameraPos();
    for (int32 i = 0; i < numInfos; ++i) {
        InteriorEffectInfo_t& info = infos[i];
        info.distSq = 100000000.0f;
        for (int32 j = 0; j < info.numEffects; ++j) {
            CVector world = *EntityMatrix(info.pEntity) *
                            Effect(info.pEffects[j]).m_posn;
            float dx = cam.x - world.x;
            float dy = cam.y - world.y;
            float distSq = dx * dx + dy * dy; // z ignored
            if (distSq < info.distSq)
                info.distSq = distSq;
        }
    }

    for (int32 i = 0; i + 1 < numInfos; ++i)
        for (int32 j = i + 1; j < numInfos; ++j)
            if (infos[j].distSq < infos[i].distSq)
                std::swap(infos[i], infos[j]);

    int32 used = 0;
    float maxDistSq = maxDist * maxDist;
    for (int32 i = 0; i < numInfos; ++i) {
        if (used + infos[i].numEffects > maxEffects ||
            infos[i].distSq > maxDistSq) {
            infos[i].culled = 1;
        } else {
            used += infos[i].numEffects;
        }
    }
}
