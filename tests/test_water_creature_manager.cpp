// Host tests for WaterCreatureManager_c
// (Vehicles/WaterCreatureManager.cpp). No device, no game process.
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "../source/game/Vehicles/WaterCreatureManager.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

// ---- strong stubs: not-yet-reversed classes / bases ----
// ListItem_c ctor/dtor (separate ledger class; weak inert stubs
// exist in collision_stubs.cpp, so these are strong). Bodies match
// the originals (ctor zeroes links 0x43D7B8, dtor empty 0x43D7C0).
ListItem_c::ListItem_c() : m_prev(nullptr), m_next(nullptr) {}
ListItem_c::~ListItem_c() {}

// The global manager itself (real object; Exit/TryToFree/Update
// use its lists even when called on another instance).
WaterCreatureManager_c g_waterCreatureMan;

// Model-index globals the info table points at.
uint16 MI_FISH1SINGLE = 101;
uint16 MI_FISH2SINGLE = 102;
uint16 MI_FISH3SINGLE = 103;
uint16 MI_JELLYFISH = 104;
uint16 MI_JELLYFISH01 = 105;
uint16 MI_TURTLE = 106;
uint16 MI_DOLPHIN = 107;

// Fake CObject: vptr + CPlaceable/CEntity head layout
// (transform at 0x08, m_pMat at 0x18, flags word at 0x28).
struct FakeObject {
    void* vptr;         // 0x00
    float x, y, z;      // 0x08..0x13 simple transform position
    uint8 pad1[0x04];
    void* m_pMat;       // 0x18
    uint8 pad2[0x08];
    uint32 flags;       // 0x28, bOffscreen = bit 17
    uint8 pad3[0x34];
};
static int deleteCalls = 0;
static void* lastDeleted = nullptr;
static void FakeDeletingDtor(void* obj) {
    ++deleteCalls;
    lastDeleted = obj;
}
static void* fakeVtable[2] = {nullptr,
                              reinterpret_cast<void*>(&FakeDeletingDtor)};
static FakeObject fakes[512];
static int fakeNext = 0;
static FakeObject* NewFake(float x, float y, float z, bool offscreen) {
    FakeObject* obj = &fakes[fakeNext++];
    std::memset(obj, 0, sizeof(*obj));
    obj->vptr = fakeVtable;
    obj->x = x;
    obj->y = y;
    obj->z = z;
    obj->m_pMat = nullptr;
    obj->flags = offscreen ? (1u << 17) : 0u;
    return obj;
}

// WaterCreature_c::Init / Update (separate class, not reversed).
static int initCalls = 0;
static int initFailOnCall = 0; // 1-based, 0 = never
static int32 lastInitId = -1;
static WaterCreature_c* lastInitLeader = nullptr;
static float lastInitWaterLevel = 0.0f;
static float lastInitDepth = 0.0f;
static CVector lastInitPos;
uint8 WaterCreature_c::Init(int32 id, CVector* pos,
                            WaterCreature_c* leader, float waterLevel,
                            float depth) {
    ++initCalls;
    lastInitId = id;
    lastInitLeader = leader;
    lastInitWaterLevel = waterLevel;
    lastInitDepth = depth;
    lastInitPos = *pos;
    if (initCalls == initFailOnCall)
        return 0;
    m_id = static_cast<uint8>(id);
    m_delete = 0;
    m_pLeader = leader;
    m_pObject = reinterpret_cast<CObject*>(
        NewFake(pos->x, pos->y, pos->z, false));
    return 1;
}
static int creatureUpdateCalls = 0;
static float creatureUpdateDt = 0.0f;
void WaterCreature_c::Update(float dt) {
    ++creatureUpdateCalls;
    creatureUpdateDt = dt;
}

// FindPlayerPed (unmapped in ledger; weak inert stub in
// collision_stubs.cpp, so strong here).
alignas(16) static char playerPedBuf[0x600];
alignas(16) static char playerDataBuf[0x100];
void* StubFindPlayerPed(int32) asm("_Z13FindPlayerPedi");
void* StubFindPlayerPed(int32) { return playerPedBuf; }
static void SetWaterCover(uint8 perc) {
    *reinterpret_cast<void**>(playerPedBuf + 0x540) = playerDataBuf;
    playerDataBuf[0xAA] = static_cast<char>(perc);
}

// ---- weak stubs: already-reversed symbols ----
static int worldRemoveCalls = 0;
static void* lastWorldRemoved = nullptr;
__attribute__((weak)) void StubWorldRemove(void*, void*)
    asm("_ZN6CWorld6RemoveEP7CEntity");
__attribute__((weak)) void StubWorldRemove(void*, void* entity) {
    ++worldRemoveCalls;
    lastWorldRemoved = entity;
}
static bool sphereVisible = false;
__attribute__((weak)) uint8 StubIsSphereVisible(void*, const CVector&,
                                                float)
    asm("_ZN7CCamera15IsSphereVisibleERK7CVectorf");
__attribute__((weak)) uint8 StubIsSphereVisible(void*, const CVector&,
                                                float) {
    return sphereVisible ? 1 : 0;
}
static bool waterDepthOk = true;
static float stubDepth = 10.0f;
static float stubWaterLevel = 2.0f;
__attribute__((weak)) uint8 StubGetWaterDepth(const CVector&, float*,
                                              float*, float*)
    asm("_ZN11CWaterLevel13GetWaterDepthERK7CVectorPfS3_S3_");
__attribute__((weak)) uint8 StubGetWaterDepth(const CVector& pos,
                                              float* depth,
                                              float* waterLevel,
                                              float* ground) {
    (void)pos;
    CHECK(ground == nullptr);
    if (!waterDepthOk)
        return 0;
    *depth = stubDepth;
    *waterLevel = stubWaterLevel;
    return 1;
}
__attribute__((weak)) uint32 stubTimeMs
    asm("_ZN6CTimer22m_snTimeInMillisecondsE");
__attribute__((weak)) alignas(16) char stubTheCamera[0x200]
    asm("TheCamera");
__attribute__((weak)) uint16 stubNoTempObjects
    asm("_ZN7CObject14nNoTempObjectsE");

static void SetCameraPos(float x, float y, float z) {
    std::memset(stubTheCamera, 0, sizeof(stubTheCamera));
    *reinterpret_cast<float*>(stubTheCamera + 0x08) = x;
    *reinterpret_cast<float*>(stubTheCamera + 0x0C) = y;
    *reinterpret_cast<float*>(stubTheCamera + 0x10) = z;
    // m_pMat at 0x18 stays nullptr: simple transform position.
}

// Reset the global manager to a freshly-Init'ed state.
static void ResetGlobal() {
    g_waterCreatureMan.m_waterCreaturePool.RemoveAll();
    g_waterCreatureMan.m_waterCreatureList.RemoveAll();
    for (int32 i = 0; i < 128; ++i) {
        WaterCreature_c& c = g_waterCreatureMan.m_waterCreatureItems[i];
        c.m_pObject = nullptr;
        c.m_id = 0;
        c.m_delete = 0;
        c.m_pLeader = nullptr;
    }
    CHECK(g_waterCreatureMan.Init() == 1);
    deleteCalls = 0;
    worldRemoveCalls = 0;
    initCalls = 0;
    initFailOnCall = 0;
    creatureUpdateCalls = 0;
    sphereVisible = false;
    waterDepthOk = true;
    stubDepth = 10.0f;
    stubNoTempObjects = 10;
}

// Move items[idx] from the pool to the active list with a fake
// object; returns the creature.
static WaterCreature_c* MakeActive(WaterCreatureManager_c& mgr, int32 idx,
                                   uint8 id, WaterCreature_c* leader,
                                   float x, float y, float z,
                                   bool offscreen) {
    WaterCreature_c* c = &mgr.m_waterCreatureItems[idx];
    mgr.m_waterCreaturePool.RemoveItem(c);
    mgr.m_waterCreatureList.AddItem(c);
    c->m_id = id;
    c->m_delete = 0;
    c->m_pLeader = leader;
    c->m_pObject = reinterpret_cast<CObject*>(NewFake(x, y, z, offscreen));
    return c;
}

int main() {
    // Info table contents (TERAMATI from .data).
    {
        const WaterCreatureInfo_t* infos =
            WaterCreatureManager_c::ms_waterCreatureInfos;
        CHECK(*infos[0].pModelIndex == 101);
        CHECK(*infos[3].pModelIndex == 104);
        CHECK(*infos[6].pModelIndex == 107);
        CHECK(infos[0].minNum == 1 && infos[0].maxNum == 20);
        CHECK(infos[3].minNum == 10 && infos[3].maxNum == 25);
        CHECK(infos[5].minNum == 1 && infos[5].maxNum == 2);
        CHECK(infos[6].minNum == 1 && infos[6].maxNum == 1);
        CHECK(infos[0].minDepth == 4.0f);
        CHECK(infos[0].minSpacing == 10.0f);
        CHECK(infos[6].minSpacing == 30.0f);
        CHECK(infos[6].collCheckDist == 20.0f);
    }

    // Ctor + Init: pool holds all 128 (head = last item, AddItem
    // prepends), active empty, timer zeroed by Init.
    {
        ResetGlobal();
        CHECK(g_waterCreatureMan.m_waterCreaturePool.GetNumItems() == 128);
        CHECK(g_waterCreatureMan.m_waterCreatureList.GetNumItems() == 0);
        CHECK(g_waterCreatureMan.m_waterCreaturePool.m_head ==
              &g_waterCreatureMan.m_waterCreatureItems[127]);
        CHECK(g_waterCreatureMan.m_waterCreaturePool.m_tail ==
              &g_waterCreatureMan.m_waterCreatureItems[0]);
        CHECK(g_waterCreatureMan.m_lastUpdateTime == 0);
        for (int32 i = 0; i < 128; ++i)
            CHECK(g_waterCreatureMan.m_waterCreatureItems[i].m_pObject ==
                  nullptr);
    }

    // GetRandomWaterCreatureId: range + every id reachable.
    {
        std::srand(12345);
        int32 counts[7] = {};
        for (int32 i = 0; i < 40000; ++i) {
            const int32 id =
                g_waterCreatureMan.GetRandomWaterCreatureId();
            CHECK(id >= 0 && id <= 6);
            if (id >= 0 && id <= 6)
                counts[id]++;
        }
        for (int32 i = 0; i < 7; ++i)
            CHECK(counts[i] > 0);
        // Bands: 0..2 share 80%, 3..4 share 10%, 5 is 7%, 6 is 3%.
        CHECK(counts[0] + counts[1] + counts[2] > counts[3] + counts[4]);
        CHECK(counts[5] > counts[6]);
    }

    // CanAddWaterCreatureAtPos: 2D, leaders only, same id only,
    // exactly minSpacing passes.
    {
        ResetGlobal();
        WaterCreature_c* leader =
            MakeActive(g_waterCreatureMan, 0, 0, nullptr, 0, 0, 0, false);
        MakeActive(g_waterCreatureMan, 1, 0, leader, 100, 0, 0, false);
        MakeActive(g_waterCreatureMan, 2, 1, nullptr, 100, 100, 0, false);
        // id 0 spacing 10: inside in x/y (z ignored) rejected.
        CHECK(g_waterCreatureMan.CanAddWaterCreatureAtPos(
                  0, CVector(9.0f, 0.0f, 500.0f)) == 0);
        CHECK(g_waterCreatureMan.CanAddWaterCreatureAtPos(
                  0, CVector(0.0f, 9.9f, 0.0f)) == 0);
        // Exactly 10 away passes; follower at x=100 ignored.
        CHECK(g_waterCreatureMan.CanAddWaterCreatureAtPos(
                  0, CVector(10.0f, 0.0f, 0.0f)) == 1);
        CHECK(g_waterCreatureMan.CanAddWaterCreatureAtPos(
                  0, CVector(100.0f, 0.0f, 0.0f)) == 1);
        // Other id's leader at (100,100) blocks id 1, not id 0.
        CHECK(g_waterCreatureMan.CanAddWaterCreatureAtPos(
                  1, CVector(105.0f, 100.0f, 0.0f)) == 0);
    }

    // TryToExitGroup: all members > 60 from camera marks delete.
    {
        ResetGlobal();
        SetCameraPos(0, 0, 0);
        WaterCreature_c* leader = MakeActive(g_waterCreatureMan, 0, 0,
                                             nullptr, 100, 0, 0, false);
        WaterCreature_c* f1 = MakeActive(g_waterCreatureMan, 1, 0, leader,
                                         101, 0, 0, false);
        WaterCreature_c* f2 = MakeActive(g_waterCreatureMan, 2, 0, leader,
                                         0, 100, 0, false);
        WaterCreature_c* other = MakeActive(g_waterCreatureMan, 3, 1,
                                            nullptr, 200, 0, 0, false);
        g_waterCreatureMan.TryToExitGroup(f1); // via follower
        CHECK(leader->m_delete == 1);
        CHECK(f1->m_delete == 1);
        CHECK(f2->m_delete == 1);
        CHECK(other->m_delete == 0);
    }
    {
        // One member within 60 (exactly 60 counts as within):
        // nobody is marked. Single-creature group: no-op.
        ResetGlobal();
        SetCameraPos(0, 0, 0);
        WaterCreature_c* leader = MakeActive(g_waterCreatureMan, 0, 0,
                                             nullptr, 100, 0, 0, false);
        WaterCreature_c* f1 = MakeActive(g_waterCreatureMan, 1, 0, leader,
                                         60, 0, 0, false);
        g_waterCreatureMan.TryToExitGroup(leader);
        CHECK(leader->m_delete == 0 && f1->m_delete == 0);
        WaterCreature_c* solo = MakeActive(g_waterCreatureMan, 2, 2,
                                           nullptr, 500, 0, 0, false);
        g_waterCreatureMan.TryToExitGroup(solo);
        CHECK(solo->m_delete == 0);
    }

    // TryToFreeUpWaterCreatures: offscreen followers only.
    {
        ResetGlobal();
        WaterCreature_c* leader = MakeActive(g_waterCreatureMan, 0, 0,
                                             nullptr, 0, 0, 0, true);
        WaterCreature_c* fOff = MakeActive(g_waterCreatureMan, 1, 0, leader,
                                           0, 0, 0, true);
        WaterCreature_c* fOn = MakeActive(g_waterCreatureMan, 2, 0, leader,
                                          0, 0, 0, false);
        WaterCreature_c* fOff2 = MakeActive(g_waterCreatureMan, 3, 0,
                                            leader, 0, 0, 0, true);
        void* fOffObj = fOff->m_pObject;
        // List order is reverse insertion: fOff2 is freed first.
        CHECK(g_waterCreatureMan.TryToFreeUpWaterCreatures(1) == 1);
        CHECK(deleteCalls == 1);
        CHECK(worldRemoveCalls == 1);
        CHECK(stubNoTempObjects == 9);
        CHECK(g_waterCreatureMan.m_waterCreatureList.GetNumItems() == 3);
        CHECK(g_waterCreatureMan.m_waterCreaturePool.GetNumItems() == 125);
        CHECK(leader->m_pObject != nullptr); // leader kept
        CHECK(fOn->m_pObject != nullptr);    // onscreen kept
        // num <= 0 still frees the first match (quirk).
        CHECK(g_waterCreatureMan.TryToFreeUpWaterCreatures(0) == 1);
        CHECK(lastDeleted == fOffObj);
        CHECK(fOff->m_pObject == nullptr);
        CHECK(g_waterCreatureMan.TryToFreeUpWaterCreatures(5) == 0);
        (void)fOff2;
    }

    // Exit on the global: everything destroyed, pool RemoveAll'ed.
    {
        ResetGlobal();
        MakeActive(g_waterCreatureMan, 0, 0, nullptr, 0, 0, 0, false);
        WaterCreature_c* c2 =
            MakeActive(g_waterCreatureMan, 1, 0, nullptr, 0, 0, 0, false);
        c2->m_pObject = nullptr; // Remove(nullptr) + decrement quirk
        g_waterCreatureMan.Exit();
        CHECK(deleteCalls == 1);        // only the non-null object
        CHECK(worldRemoveCalls == 2);   // Remove called for both
        // (list order is reverse insertion: nullptr removed first)
        CHECK(stubNoTempObjects == 8);  // decremented for both
        CHECK(g_waterCreatureMan.m_waterCreatureList.GetNumItems() == 0);
        CHECK(g_waterCreatureMan.m_waterCreaturePool.GetNumItems() == 0);
        CHECK(g_waterCreatureMan.m_waterCreaturePool.m_head == nullptr);
    }

    // Exit on a local instance: lists of the GLOBAL are used
    // (quirk), local pool is RemoveAll'ed, local list untouched.
    {
        ResetGlobal();
        WaterCreatureManager_c local;
        WaterCreature_c* c = &local.m_waterCreatureItems[0];
        local.m_waterCreatureList.AddItem(c);
        c->m_pObject = reinterpret_cast<CObject*>(NewFake(0, 0, 0, false));
        local.Exit();
        CHECK(deleteCalls == 1);
        CHECK(c->m_pObject == nullptr);
        CHECK(g_waterCreatureMan.m_waterCreaturePool.m_head == c);
        CHECK(g_waterCreatureMan.m_waterCreaturePool.GetNumItems() == 129);
        // RemoveItem on the global list (no membership check).
        CHECK(g_waterCreatureMan.m_waterCreatureList.GetNumItems() == -1);
        CHECK(local.m_waterCreatureList.GetNumItems() == 1);
        CHECK(local.m_waterCreaturePool.GetNumItems() == 0);
    }

    // Update: spawn gates (water cover, timer, pool, visibility,
    // depth), then a successful group spawn + creature updates.
    {
        ResetGlobal();
        SetCameraPos(0, 0, 0);
        std::srand(999);
        stubTimeMs = 5000;
        g_waterCreatureMan.m_lastUpdateTime = 0;
        SetWaterCover(50); // below 51: no spawn
        g_waterCreatureMan.Update(0.5f);
        CHECK(initCalls == 0);
        CHECK(g_waterCreatureMan.m_lastUpdateTime == 0);
        SetWaterCover(51);
        stubTimeMs = 1000; // diff exactly 1000: no spawn
        g_waterCreatureMan.Update(0.5f);
        CHECK(initCalls == 0);
        stubTimeMs = 1001; // diff 1001: spawn attempt
        sphereVisible = true; // visible: no spawn, timer stamped
        g_waterCreatureMan.Update(0.5f);
        CHECK(initCalls == 0);
        CHECK(g_waterCreatureMan.m_lastUpdateTime == 1001);
        sphereVisible = false;
        stubTimeMs = 2002;
        stubDepth = 4.5f; // not > 4.5: no spawn
        g_waterCreatureMan.Update(0.5f);
        CHECK(initCalls == 0);
        stubDepth = 10.0f;
        stubTimeMs = 3003;
        g_waterCreatureMan.Update(0.5f);
        CHECK(initCalls >= 1);
        const int32 spawned =
            g_waterCreatureMan.m_waterCreatureList.GetNumItems();
        CHECK(spawned == initCalls);
        CHECK(spawned >= 1);
        CHECK(lastInitWaterLevel == 2.0f);
        CHECK(lastInitDepth == 10.0f);
        CHECK(g_waterCreatureMan.m_waterCreaturePool.GetNumItems() ==
              128 - spawned);
        // Group structure: exactly one leader (m_pLeader null),
        // followers point at it; spawn pos 25..40 from camera.
        WaterCreature_c* leader = nullptr;
        int32 leaders = 0;
        for (ListItem_c* item =
                 g_waterCreatureMan.m_waterCreatureList.m_head;
             item; item = item->m_next) {
            WaterCreature_c* c = static_cast<WaterCreature_c*>(item);
            CHECK(c->m_id == lastInitId);
            if (!c->m_pLeader) {
                leader = c;
                ++leaders;
            }
        }
        CHECK(leaders == 1);
        for (ListItem_c* item =
                 g_waterCreatureMan.m_waterCreatureList.m_head;
             item; item = item->m_next) {
            WaterCreature_c* c = static_cast<WaterCreature_c*>(item);
            CHECK(c == leader || c->m_pLeader == leader);
        }
        const float dist2 = lastInitPos.x * lastInitPos.x +
                            lastInitPos.y * lastInitPos.y;
        CHECK(dist2 >= 25.0f * 25.0f - 1.0f);
        CHECK(dist2 <= 40.0f * 40.0f + 1.0f);
        // Creature updates ran for the newly spawned group.
        CHECK(creatureUpdateCalls == spawned);
        CHECK(creatureUpdateDt == 0.5f);
        // Immediate re-update: timer gate blocks respawn, but
        // creature updates still run.
        const int32 before = initCalls;
        g_waterCreatureMan.Update(0.25f);
        CHECK(initCalls == before);
        CHECK(creatureUpdateCalls == spawned * 2);
        // Delete sweep: mark one, it is destroyed and pooled.
        WaterCreature_c* victim = static_cast<WaterCreature_c*>(
            g_waterCreatureMan.m_waterCreatureList.m_head);
        victim->m_delete = 1;
        SetWaterCover(0);
        g_waterCreatureMan.Update(0.25f);
        CHECK(deleteCalls == 1);
        CHECK(victim->m_pObject == nullptr);
        CHECK(g_waterCreatureMan.m_waterCreatureList.GetNumItems() ==
              spawned - 1);
        CHECK(g_waterCreatureMan.m_waterCreaturePool.GetNumItems() ==
              129 - spawned);
    }

    // Update: failed Init ends the group; creature returns to pool.
    {
        ResetGlobal();
        SetCameraPos(0, 0, 0);
        std::srand(4242);
        SetWaterCover(100);
        stubTimeMs = 10000;
        g_waterCreatureMan.m_lastUpdateTime = 0;
        initFailOnCall = 1;
        g_waterCreatureMan.Update(0.5f);
        CHECK(initCalls == 1);
        CHECK(g_waterCreatureMan.m_waterCreatureList.GetNumItems() == 0);
        CHECK(g_waterCreatureMan.m_waterCreaturePool.GetNumItems() == 128);
        // Fail on the second: first stays, group stops there.
        ResetGlobal();
        std::srand(4242);
        SetWaterCover(100);
        stubTimeMs = 10000;
        g_waterCreatureMan.m_lastUpdateTime = 0;
        // Force a multi-creature id band is rand-dependent; only
        // assert the invariant if a second Init was attempted.
        initFailOnCall = 2;
        g_waterCreatureMan.Update(0.5f);
        if (initCalls == 2) {
            CHECK(g_waterCreatureMan.m_waterCreatureList.GetNumItems() ==
                  1);
            CHECK(g_waterCreatureMan.m_waterCreaturePool.GetNumItems() ==
                  127);
        }
    }

    if (failures == 0)
        std::printf("test_water_creature_manager: all checks passed\n");
    return failures ? 1 : 0;
}
