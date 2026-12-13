// Host tests for CEntryExitManager (reversed, not verified on
// device). Unreversed externals are recording stubs; symbols
// already reversed in the ledger (CPad::GetPad,
// CGameLogic::IsCoopGameGoingOn, CCamera::IsSphereVisible,
// CClock::GetIsTimeInRange, CMatrix::SetRotateZ/~CMatrix,
// operator*(CMatrix, CVector), CWorld::FindObjectsInRange,
// CRenderer::GetObjectsInFrustum, TheCamera) are weak.
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "../source/game/Control/EntryExitManager.h"
#include "../source/game/Maths/Matrix.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)
static bool Near(float a, float b) { return std::fabs(a - b) < 1e-3f; }

template <typename T>
static T& F(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}

// ---- recording stub state ----
alignas(16) static uint8 g_pad[0x200];
alignas(16) static uint8 g_ped[0x1000];
alignas(16) static uint8 g_vehicle[0x200];
static bool g_coop = false;
static bool g_sphereVisible = true;
static bool g_timeInRange = true;
static bool g_transitionStarted = false;
static bool g_transitionFinished = false;
static int g_markerCalls = 0;
static CVector g_markerPos;
static uint64 g_markerId = 0;
static CVector g_playerCoors{7.0f, 8.0f, 9.0f};
static float g_rotateZAngle = -1.0f;
static int g_matrixDtorCalls = 0;
static std::vector<void*> g_quadAdded;
static std::vector<void*> g_quadDeleted;
static CRect g_quadRect{};
static CRect g_queryRect{};
static int g_flushCalls = 0;
static std::vector<uint8> g_saveBuffer;
static std::vector<uint8> g_loadBuffer;
static std::size_t g_loadPos = 0;
static std::vector<CEntity*> g_rangeEntities;
static std::vector<CEntity*> g_frustumEntities;
static float g_frustumRange = 0.0f;

struct PtrNode {
    void* item;
    PtrNode* next;
};
static PtrNode g_nodes[64];
static std::vector<void*> g_queryItems;

static void FillList(void*& list) {
    list = nullptr;
    for (std::size_t i = g_queryItems.size(); i-- > 0;) {
        g_nodes[i].item = g_queryItems[i];
        g_nodes[i].next = static_cast<PtrNode*>(list);
        list = &g_nodes[i];
    }
}

#define STUB(ret, name, mangled, args) \
    extern "C" ret name args asm(mangled); \
    extern "C" ret name args
#define WSTUB(ret, name, mangled, args) \
    extern "C" __attribute__((weak)) ret name args asm(mangled); \
    extern "C" __attribute__((weak)) ret name args
#define STUBV(type, name, mangled) \
    extern "C" type name asm(mangled); \
    type name

// ---- strong stubs (unmapped externals) ----
STUB(void*, stub_QuadTreeNew, "_ZN13CQuadTreeNodenwEm",
     (std::size_t size)) {
    return std::malloc(size);
}
STUB(void, stub_QuadTreeCtor, "_ZN13CQuadTreeNodeC1ERK5CRecti",
     (void*, const CRect& rect, int32 depth)) {
    g_quadRect = rect;
    CHECK(depth == 4);
}
STUB(void, stub_QuadTreeDtor, "_ZN13CQuadTreeNodeD1Ev", (void*)) {}
STUB(void, stub_QuadTreeDelete, "_ZN13CQuadTreeNodedlEPv",
     (void* ptr)) {
    std::free(ptr);
}
STUB(void, stub_QuadTreeAddItem,
     "_ZN13CQuadTreeNode7AddItemEPvRK5CRect",
     (void*, void* item, const CRect& rect)) {
    g_quadAdded.push_back(item);
    g_quadRect = rect;
}
STUB(void, stub_QuadTreeDeleteItem, "_ZN13CQuadTreeNode10DeleteItemEPv",
     (void*, void* item)) {
    g_quadDeleted.push_back(item);
}
STUB(void, stub_QuadTreeGetAllRect,
     "_ZN13CQuadTreeNode14GetAllMatchingERK5CRectR18CPtrListSingleLink",
     (void*, const CRect& rect, void*& list)) {
    g_queryRect = rect;
    FillList(list);
}
STUB(void, stub_QuadTreeGetAllPoint,
     "_ZN13CQuadTreeNode14GetAllMatchingERK9CVector2DR18CPtrListSingleLink",
     (void*, const CVector2D&, void*& list)) {
    FillList(list);
}
STUB(void, stub_PtrListFlush, "_ZN18CPtrListSingleLink5FlushEv",
     (void*& list)) {
    ++g_flushCalls;
    list = nullptr;
}
STUB(void, stub_PlaceMarkerCone,
     "_ZN10C3dMarkers15PlaceMarkerConeEyR7CVectorfhhhhtfsh",
     (uint64 id, CVector& pos, float, uint8, uint8, uint8, uint8,
      uint16, float, int16, uint8)) {
    ++g_markerCalls;
    g_markerId = id;
    g_markerPos = pos;
}
STUB(void*, stub_FindPlayerPed, "_Z13FindPlayerPedi", (int32)) {
    return g_ped;
}
STUB(CVector, stub_FindPlayerCoors, "_Z15FindPlayerCoorsi", (int32)) {
    return g_playerCoors;
}
STUB(bool, stub_IsInArea, "_ZN10CEntryExit8IsInAreaERK7CVector",
     (CEntryExit* self, const CVector& pos)) {
    return pos.x >= self->rect.left && pos.x <= self->rect.right &&
           pos.y >= self->rect.bottom && pos.y <= self->rect.top;
}
STUB(bool, stub_TransitionStarted,
     "_ZN10CEntryExit17TransitionStartedEP4CPed", (CEntryExit*, void*)) {
    return g_transitionStarted;
}
STUB(bool, stub_TransitionFinished,
     "_ZN10CEntryExit18TransitionFinishedEP4CPed",
     (CEntryExit*, void*)) {
    return g_transitionFinished;
}
STUB(void, stub_SaveData,
     "_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi",
     (void* data, int32 size)) {
    const uint8* bytes = static_cast<const uint8*>(data);
    g_saveBuffer.insert(g_saveBuffer.end(), bytes, bytes + size);
}
STUB(void, stub_LoadData,
     "_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi",
     (void* data, int32 size)) {
    std::memcpy(data, g_loadBuffer.data() + g_loadPos,
                static_cast<std::size_t>(size));
    g_loadPos += static_cast<std::size_t>(size);
}
STUBV(bool, stub_cutsceneProcessing,
      "_ZN12CCutsceneMgr21ms_cutsceneProcessingE") = false;
STUBV(int32, stub_currArea, "_ZN5CGame8currAreaE") = 0;
STUBV(CEntryExit*, stub_ms_spawnPoint,
      "_ZN10CEntryExit13ms_spawnPointE") = nullptr;
STUBV(CEntity*, stub_ms_pDoor, "_ZN10CEntryExit8ms_pDoorE") = nullptr;
STUBV(bool, stub_ms_bWarping, "_ZN10CEntryExit11ms_bWarpingE") = false;
STUBV(alignas(16) uint8, stub_PC_Scratch[0x10000], "PC_Scratch");

// ---- weak stubs (already reversed) ----
__attribute__((weak)) alignas(16) uint8 stub_TheCamera[0xDB0] asm(
    "TheCamera");
WSTUB(void*, stub_GetPad, "_ZN4CPad6GetPadEi", (int32)) {
    return g_pad;
}
WSTUB(bool, stub_IsCoop, "_ZN10CGameLogic17IsCoopGameGoingOnEv", ()) {
    return g_coop;
}
WSTUB(bool, stub_IsSphereVisible,
      "_ZN7CCamera15IsSphereVisibleERK7CVectorf",
      (void*, const CVector&, float)) {
    return g_sphereVisible;
}
WSTUB(bool, stub_GetIsTimeInRange, "_ZN6CClock16GetIsTimeInRangeEhh",
      (uint8, uint8)) {
    return g_timeInRange;
}
WSTUB(void, stub_SetRotateZ, "_ZN7CMatrix10SetRotateZEf",
      (CMatrix* self, float angle)) {
    g_rotateZAngle = angle;
    std::memset(static_cast<void*>(self), 0, sizeof(CMatrix));
    self->xx = self->yy = self->zz = 1.0f;
}
WSTUB(void, stub_MatrixDtor, "_ZN7CMatrixD1Ev", (CMatrix*)) {
    ++g_matrixDtorCalls;
}
WSTUB(CVector, stub_MatrixMulVec, "_ZmlRK7CMatrixRK7CVector",
      (const CMatrix&, const CVector& vec)) {
    return vec;
}
WSTUB(void, stub_FindObjectsInRange,
      "_ZN6CWorld18FindObjectsInRangeERK7CVectorfbPssPP7CEntitybbbbb",
      (const CVector&, float, bool, int16* num, int16, CEntity** out,
       bool, bool, bool, bool, bool)) {
    *num = static_cast<int16>(g_rangeEntities.size());
    for (std::size_t i = 0; i < g_rangeEntities.size(); ++i)
        out[i] = g_rangeEntities[i];
}
WSTUB(int32, stub_GetObjectsInFrustum,
      "_ZN9CRenderer19GetObjectsInFrustumEPP7CEntityfP11RwMatrixTag",
      (CEntity** out, float range, void*)) {
    g_frustumRange = range;
    for (std::size_t i = 0; i < g_frustumEntities.size(); ++i)
        out[i] = g_frustumEntities[i];
    return static_cast<int32>(g_frustumEntities.size());
}

using Mgr = CEntryExitManager;

static CEntryExit* At(int32 index) {
    return &Mgr::mp_poolEntryExits->m_pObjects[index];
}
static bool Occupied(int32 index) {
    return Mgr::mp_poolEntryExits->m_aFlags[index] >= 0;
}

int main() {
    std::memset(g_pad, 0, sizeof(g_pad));
    std::memset(g_ped, 0, sizeof(g_ped));
    std::memset(g_vehicle, 0, sizeof(g_vehicle));
    std::memset(stub_TheCamera, 0, sizeof(stub_TheCamera));

    // Init: quad tree rect/depth, pool shape, state cleared.
    Mgr::ms_exitEnterState = 9;
    Mgr::Init();
    CHECK(Mgr::mp_QuadTree != nullptr);
    CHECK(Near(g_quadRect.left, -3000.0f) &&
          Near(g_quadRect.top, 3000.0f) &&
          Near(g_quadRect.right, 3000.0f) &&
          Near(g_quadRect.bottom, -3000.0f));
    CHECK(Mgr::mp_poolEntryExits->m_nSize == 455);
    CHECK(Mgr::mp_poolEntryExits->m_nFreeIndex == -1);
    CHECK(Mgr::mp_poolEntryExits->m_bOwnsArrays);
    CHECK(Mgr::mp_poolEntryExits->m_bDealWithNoMemory);
    CHECK(!Occupied(0) && !Occupied(454));
    CHECK(Mgr::ms_exitEnterState == 0 && !Mgr::ms_bDisabled &&
          Mgr::ms_entryExitStackPosn == 0 &&
          !Mgr::ms_bBurglaryHousesEnabled);
    CHECK(!Mgr::WeAreInInteriorTransition());

    // AddOne: fields, rect, +1 heights, degrees to radians.
    int32 a = Mgr::AddOne(10, 20, 30, 90, 4, 6, 999, 1, 2, 3, 45,
                          5, 0x4000, 7, 8, 9, -2, "HOME");
    CHECK(a == 0 && Occupied(0));
    CHECK(Near(At(0)->rect.left, 8) && Near(At(0)->rect.top, 23) &&
          Near(At(0)->rect.right, 12) &&
          Near(At(0)->rect.bottom, 17));
    CHECK(Near(At(0)->pz, 31) && Near(At(0)->spawnz, 4));
    CHECK(Near(At(0)->prot, 1.5707963f));
    CHECK(At(0)->areacode == 5 && At(0)->extracol == 7 &&
          At(0)->openTime == 8 && At(0)->shutTime == 9 &&
          At(0)->NumRandomPedsToCreate == -2);
    CHECK(std::strcmp(At(0)->cTitle, "HOME") == 0);
    CHECK(At(0)->pLink == nullptr);
    CHECK(g_quadAdded.size() == 1 && g_quadAdded[0] == At(0));
    CHECK(Near(g_quadRect.left, 8) && Near(g_quadRect.top, 23));
    CHECK(Near(g_rotateZAngle, 90.0f) && g_matrixDtorCalls == 1);

    // Burglary house: hours forced 0/24, enabled only when the
    // burglary switch is on.
    int32 b = Mgr::AddOne(0, 0, 0, 0, 2, 2, 0, 0, 0, 0, 0, 0,
                          0x1000, 0, 3, 4, 0, "BURG");
    CHECK(At(b)->openTime == 0 && At(b)->shutTime == 24);
    CHECK(!(At(b)->flags & 0x4000));
    Mgr::EnableBurglaryHouses(true);
    CHECK(Mgr::ms_bBurglaryHousesEnabled);
    CHECK(At(b)->flags & 0x4000);
    CHECK(At(a)->flags & 0x4000); // untouched (no burglary bit)
    Mgr::EnableBurglaryHouses(false);
    CHECK(!(At(b)->flags & 0x4000));

    // Linking: flag 0x4 entry links to enabled same-title entry.
    int32 c = Mgr::AddOne(50, 50, 0, 0, 2, 2, 0, 0, 0, 0, 0, 0,
                          0x0004, 0, 0, 0, 0, "home");
    CHECK(At(c)->pLink == At(a));
    CHECK(At(a)->pLink == At(c));
    CHECK(At(a)->openTime == 0 && At(a)->shutTime == 24);

    // Name/index flag setters.
    Mgr::SetEnabledByName("burg", true);
    CHECK(At(b)->flags & 0x4000);
    Mgr::SetEntryExitFlag("BURG", 0x0008, true);
    CHECK(At(b)->flags & 0x0008);
    Mgr::SetEntryExitFlag("BURG", 0x0008, false);
    CHECK(!(At(b)->flags & 0x0008));
    Mgr::SetEnabled(b, false);
    CHECK(!(At(b)->flags & 0x4000));
    Mgr::SetEntryExitFlagWithIndex(b, 0x4000, true);
    CHECK(At(b)->flags & 0x4000);
    CHECK(Mgr::GetEntryExitIndex("HOME", 0x4000, 0x0004) == a);
    CHECK(Mgr::GetEntryExitIndex("HOME", 0x0004, 0) == c);
    CHECK(Mgr::GetEntryExitIndex("NOPE", 0, 0) == -1);

    // PostEntryExitsCreation links an unlinked flag-0x4 entry.
    int32 d = Mgr::AddOne(80, 80, 0, 0, 2, 2, 0, 0, 0, 0, 0, 0,
                          0x4000, 0, 1, 2, 0, "SHOP");
    int32 e = Mgr::AddOne(90, 90, 0, 0, 2, 2, 0, 0, 0, 0, 0, 0,
                          0, 0, 0, 0, 0, "shop");
    At(e)->flags = 0x0004; // bypass AddOne linking
    Mgr::PostEntryExitsCreation();
    CHECK(At(e)->pLink == At(d) && At(d)->pLink == At(e));

    // DeleteOne frees the slot and rewinds the scan start.
    Mgr::DeleteOne(e);
    CHECK(!Occupied(e));
    CHECK(g_quadDeleted.back() == At(e));
    CHECK(Mgr::mp_poolEntryExits->m_nFreeIndex == e);
    Mgr::DeleteOne(e); // free slot: no-op
    int32 e2 = Mgr::AddOne(90, 90, 0, 0, 2, 2, 0, 0, 0, 0, 0, 0,
                           0x0004, 0, 0, 0, 0, "shop");
    // Scan starts at m_nFreeIndex + 1, so the freed slot is
    // not reused immediately (TERAMATI quirk).
    CHECK(e2 == e + 1 && At(e2)->pLink == At(d));

    // FindNearestEntryExit: area-code filter via pLink.
    g_queryItems = {At(a), At(b), At(d)};
    int32 nearest = Mgr::FindNearestEntryExit(CVector2D(11, 21),
                                              100.0f, 5);
    // a's link c has areacode 0; b areacode 0, d areacode 0.
    // Filtering area 5 keeps all; a is nearest.
    CHECK(nearest == a);
    CHECK(Near(g_queryRect.left, -89) && Near(g_queryRect.top, 121));
    nearest = Mgr::FindNearestEntryExit(CVector2D(11, 21), 1.0f, 99);
    CHECK(nearest == a); // dist 1.41 < best 2*range
    nearest = Mgr::FindNearestEntryExit(CVector2D(11, 21), 1.0f, 0);
    CHECK(nearest == -1); // every effective areacode is 0
    g_queryItems.clear();

    // Stack push/pop/clear rules.
    Mgr::ms_entryExitStackPosn = 0;
    Mgr::AddEntryExitToStack(At(a)); // link c areacode 0: clears
    CHECK(Mgr::ms_entryExitStackPosn == 0);
    At(c)->areacode = 3;
    Mgr::AddEntryExitToStack(At(a));
    CHECK(Mgr::ms_entryExitStackPosn == 1 &&
          Mgr::ms_entryExitStack[0] == At(a));
    Mgr::AddEntryExitToStack(At(c)); // c's link a == top: pop
    CHECK(Mgr::ms_entryExitStackPosn == 0);
    Mgr::AddEntryExitToStack(At(a));
    CHECK(Mgr::ms_entryExitStackPosn == 1);
    // Position relative to outside world.
    Mgr::ms_entryExitStackPosn = 1;
    Mgr::ms_entryExitStack[0] = At(a);
    CVector pos{0, 0, 0};
    Mgr::GetPositionRelativeToOutsideWorld(pos);
    // centre (10,20) + pz 31 - c spawn (0,0,1)
    CHECK(Near(pos.x, 10) && Near(pos.y, 20) && Near(pos.z, 30));

    // GotoEntryExit dummy + active guard.
    Mgr::ms_entryExitStackPosn = 2;
    stub_currArea = 6;
    Mgr::GotoEntryExit(At(d));
    CHECK(Mgr::mp_Active != nullptr && Mgr::mp_Active != At(d));
    CHECK(Mgr::ms_entryExitStackPosn == 0);
    CHECK(stub_ms_bWarping && stub_ms_spawnPoint == At(d) &&
          stub_ms_pDoor == nullptr);
    CHECK(At(d)->pLink == Mgr::mp_Active);
    CHECK(Mgr::mp_Active->pLink == At(d));
    CHECK(Near(Mgr::mp_Active->spawnx, 7) &&
          Near(Mgr::mp_Active->spawnz, 9));
    CHECK(Mgr::mp_Active->areacode == 6);
    CHECK(Mgr::mp_Active->flags == 0x4002);
    CEntryExit* dummy = Mgr::mp_Active;
    Mgr::GotoEntryExit(At(a)); // active: no-op
    CHECK(Mgr::mp_Active == dummy && At(a)->pLink == At(c));
    Mgr::mp_Active = nullptr;
    At(d)->pLink = At(e2); // restore

    // GotoEntryExitVC finds the unlinked-flag entry by name.
    Mgr::GotoEntryExitVC("burg");
    CHECK(Mgr::mp_Active == dummy && stub_ms_spawnPoint == At(b));
    Mgr::mp_Active = nullptr;

    // GotoNext/Previous cycle over flag-0x4 linked entries.
    Mgr::GotoNextEntryExit(); // from null: candidates 1,2 -> c
    CHECK(stub_ms_spawnPoint == At(a)); // c's link
    Mgr::mp_Active = nullptr;
    Mgr::GotoNextEntryExit(); // next candidate after c: e2
    CHECK(stub_ms_spawnPoint == At(d));
    Mgr::mp_Active = nullptr;
    Mgr::GotoPreviousEntryExit(); // back to c
    CHECK(stub_ms_spawnPoint == At(a));
    Mgr::mp_Active = nullptr;

    // Update marker pass + transition start.
    F<CVector>(stub_TheCamera, 0x8) = CVector{10, 20, 30};
    F<float>(stub_TheCamera, 0x980) = 0.0f;
    F<float>(stub_TheCamera, 0x984) = 1.0f;
    F<CVector>(g_ped, 0x8) = CVector{10, 20, 30};
    stub_currArea = 5; // a is linked, areacode 5: marker shows
    Mgr::ms_exitEnterState = 0;
    g_queryItems = {At(a)};
    g_markerCalls = 0;
    g_transitionStarted = true;
    Mgr::Update();
    CHECK(g_markerCalls == 1);
    CHECK(g_markerId ==
          static_cast<uint64>(reinterpret_cast<uintptr_t>(At(a))));
    CHECK(Near(g_markerPos.z, 32));
    CHECK(Mgr::mp_Active == At(a));
    // Transition finish clears active.
    g_transitionFinished = true;
    Mgr::Update();
    CHECK(Mgr::mp_Active == nullptr);
    // Disabled: no marker, no transition, state 3 -> 4.
    Mgr::ms_bDisabled = true;
    Mgr::ms_exitEnterState = 3;
    g_markerCalls = 0;
    g_queryItems.clear(); // nobody in area: state 3 -> 4
    Mgr::Update();
    CHECK(g_markerCalls == 0 && Mgr::mp_Active == nullptr);
    CHECK(Mgr::ms_exitEnterState == 4);
    CHECK(Mgr::WeAreInInteriorTransition());
    Mgr::ms_bDisabled = false;
    Mgr::ms_exitEnterState = 0;

    // Visible-object area codes.
    alignas(16) static uint8 ent1[0x100], ent2[0x100], ent3[0x100];
    std::memset(ent1, 0, sizeof(ent1));
    std::memset(ent2, 0, sizeof(ent2));
    std::memset(ent3, 0, sizeof(ent3));
    F<uint8>(ent1, 0x4B) = 5;
    F<uint8>(ent2, 0x4B) = 9;
    F<uint8>(ent3, 0x4B) = 5;
    stub_currArea = 5;
    g_frustumEntities = {reinterpret_cast<CEntity*>(ent1),
                         reinterpret_cast<CEntity*>(ent2),
                         reinterpret_cast<CEntity*>(ent3),
                         reinterpret_cast<CEntity*>(g_ped)};
    Mgr::SetAreaCodeForVisibleObjects();
    CHECK(Near(g_frustumRange, 6.0f));
    CHECK(Mgr::ms_numVisibleEntities == 2);
    CHECK(F<uint8>(ent1, 0x4B) == 13 && F<uint8>(ent2, 0x4B) == 9);
    CHECK(Mgr::ms_oldAreaCode == 5);
    Mgr::ResetAreaCodeForVisibleObjects();
    CHECK(F<uint8>(ent1, 0x4B) == 5 && F<uint8>(ent3, 0x4B) == 5);
    CHECK(Mgr::ms_numVisibleEntities == -1);
    // A second Reset with count -1 is UB in the original
    // (reads visibleEntityList[-2]); not exercised.

    // FindNearestDoor: door flag bit + nearest wins.
    F<CVector>(ent1, 0x8) = CVector{13, 24, 31};
    F<uint8>(ent1, 0x64) = 0x20;
    F<CVector>(ent2, 0x8) = CVector{10, 20, 31};
    F<uint8>(ent2, 0x64) = 0x00; // not a door
    F<CVector>(ent3, 0x8) = CVector{11, 20, 31};
    F<uint8>(ent3, 0x64) = 0x20;
    g_rangeEntities = {reinterpret_cast<CEntity*>(ent1),
                       reinterpret_cast<CEntity*>(ent2),
                       reinterpret_cast<CEntity*>(ent3)};
    CEntity* door = Mgr::FindNearestDoor(*At(a), 50.0f);
    CHECK(door == reinterpret_cast<CEntity*>(ent3));
    CHECK(Mgr::FindNearestDoor(*At(a), 0.5f) == nullptr);

    // Save / Load round trip. Goto* left a.pLink pointing at
    // the dummy; restore the real link first.
    At(a)->pLink = At(c);
    Mgr::ms_entryExitStackPosn = 1;
    Mgr::ms_entryExitStack[0] = At(a);
    g_saveBuffer.clear();
    CHECK(Mgr::Save());
    // 4 + 2 + records(a,b,c,d,e2)*6 + 2
    CHECK(g_saveBuffer.size() == 4 + 2 + 5 * 6 + 2);
    At(a)->flags = 0;
    At(a)->pLink = nullptr;
    Mgr::ms_entryExitStack[0] = nullptr;
    g_loadBuffer = g_saveBuffer;
    g_loadPos = 0;
    CHECK(Mgr::Load());
    CHECK(Mgr::ms_entryExitStackPosn == 1 &&
          Mgr::ms_entryExitStack[0] == At(a));
    CHECK(At(a)->flags == 0x4000 && At(a)->pLink == At(c));

    // ShutdownForRestart: 0x8000 deleted, burglary disabled,
    // active cleared with state reset.
    At(b)->flags |= 0x8000;
    Mgr::EnableBurglaryHouses(true);
    Mgr::mp_Active = At(a);
    Mgr::ms_exitEnterState = 2;
    Mgr::ms_numVisibleEntities = 0;
    g_quadDeleted.clear();
    Mgr::ShutdownForRestart();
    CHECK(!Occupied(b));
    CHECK(!Mgr::ms_bBurglaryHousesEnabled);
    CHECK(Mgr::mp_Active == nullptr && Mgr::ms_exitEnterState == 0);
    CHECK(Mgr::ms_entryExitStackPosn == 0 && !Mgr::ms_bDisabled);
    CHECK(At(a)->flags & 0x4000);

    // Shutdown frees pool + quad tree.
    Mgr::Shutdown();
    CHECK(Mgr::mp_poolEntryExits == nullptr &&
          Mgr::mp_QuadTree == nullptr);
    CHECK(Mgr::ms_entryExitStackPosn == 0);

    if (failures == 0)
        std::printf("all entry exit manager tests passed\n");
    return failures ? 1 : 0;
}
