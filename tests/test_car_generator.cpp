// Host tests for CCarGenerator (reversed, NOT verified on
// device). Only CarGenerator.cpp is linked. Stubs for externals
// already reversed in other repo files are weak, attribute in
// front of the out-of-line definition; stubs for unreversed
// externals (FindPlayer*, COcclusion::IsPositionOccluded,
// CSpecialPlateHandler::Find) are strong so they override the
// weak inert stubs in collision_stubs.cpp.
#include "../source/game/Control/CarGenerator.h"
#include "../source/game/Core/Camera.h"
#include "../source/game/Core/Clock.h"
#include "../source/game/Core/PathFind.h"
#include "../source/game/Core/Pools.h"
#include "../source/game/Core/Streaming.h"
#include "../source/game/Core/Timer.h"
#include "../source/game/Core/Zones.h"
#include "../source/game/Peds/Population.h"
#include "../source/game/Control/ScriptsForBrains.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);  \
            failures++;                                                 \
        }                                                               \
    } while (0)
#define WEAK __attribute__((weak))

template <typename T>
static T& At(void* p, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<char*>(p) + off);
}

// ---- fake vehicle / model info / col model ----
alignas(16) static char g_storage[0xC68 * 4];
static uint8 g_poolFlags[4];
static CVehiclePool g_pool;
static void* g_vtable[16];
static int g_setStaticCalls;
static bool g_setStaticArg;
static void FakeSetIsStatic(void*, bool isStatic) {
    g_setStaticCalls++;
    g_setStaticArg = isStatic;
}
static void* g_nextVehicle;
static int g_ctorCalls;
static int32 g_ctorModel;
static uint8 g_ctorCreatedBy;
static int g_ctorKind; // 0 automobile, 1 boat, 2 heli, 3 plane,
                       // 4 bike, 5 bmx, 6 quad, 7 monster,
                       // 8 trailer, 9 train
alignas(16) static char g_entityMat[0x50];
static bool g_ctorUseMat;
static void InitFakeVehicle(void* self, int32 model,
                            uint8 createdBy, int kind) {
    std::memset(self, 0, 0xC68);
    At<void*>(self, 0) = g_vtable;
    At<int16>(self, 0x32) = static_cast<int16>(model);
    At<uint8>(self, 0x5A) = 2; // nType vehicle, nStatus 0
    if (g_ctorUseMat) {
        std::memset(g_entityMat, 0, sizeof(g_entityMat));
        At<void*>(self, 0x18) = g_entityMat;
    }
    At<uint8>(self, 0x574) = 7;
    At<uint8>(self, 0x575) = 9;
    g_ctorCalls++;
    g_ctorModel = model;
    g_ctorCreatedBy = createdBy;
    g_ctorKind = kind;
}

alignas(16) static char g_modelInfo[0x100];
alignas(16) static char g_colModel[0x40];
alignas(16) static char g_otherModelInfo[0x100];
alignas(16) static char g_otherColModel[0x40];
alignas(16) static char g_entity[0x100];

static void SetModelInfo(void* mi, void* col, int32 vehicleType,
                         uint8 inList = 0) {
    std::memset(mi, 0, 0x100);
    At<void*>(mi, 0x30) = col;
    At<int32>(mi, 0x6C) = vehicleType;
    At<uint8>(mi, 0x7D) = inList;
}
static void SetColModel(void* col, float minY, float minZ,
                        float maxY, float maxZ, float radius) {
    std::memset(col, 0, 0x40);
    At<float>(col, 0x04) = minY;
    At<float>(col, 0x08) = minZ;
    At<float>(col, 0x10) = maxY;
    At<float>(col, 0x14) = maxZ;
    At<float>(col, 0x24) = radius;
}

// ---- data globals ----
WEAK uint32 CTimer::m_snTimeInMilliseconds;
WEAK CVehiclePool* CPools::ms_pVehiclePool;
WEAK uint8 CClock::ms_nGameClockHours;
alignas(16) WEAK char g_theCamera[sizeof(CCamera)] asm("TheCamera");
alignas(16) WEAK char g_thePaths[sizeof(CPathFind)] asm("ThePaths");
WEAK void* g_modelInfoPtrs[20000]
    asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
WEAK CStreamingInfo CStreaming::ms_aInfoForModel[26316];
alignas(16) WEAK char g_loadedCars[0x2E]
    asm("_ZN11CPopulation23m_AppropriateLoadedCarsE");
alignas(16) WEAK char g_scriptsForBrains[0x600]
    asm("_ZN11CTheScripts16ScriptsForBrainsE");
WEAK uint8 g_playerInFocus asm("_ZN6CWorld13PlayerInFocusE");
WEAK int32 g_currArea asm("_ZN5CGame8currAreaE");
WEAK uint8 g_generateEvenIfClose
    asm("_ZN17CTheCarGenerators34GenerateEvenIfPlayerIsCloseCounterE");
alignas(16) WEAK char g_carGeneratorArray[0x20 * 4]
    asm("_ZN17CTheCarGenerators17CarGeneratorArrayE");
alignas(16) WEAK char g_specialPlateHandler[0x100]
    asm("_ZN17CTheCarGenerators21m_SpecialPlateHandlerE");
WEAK int32 g_numParkedCars asm("_ZN8CCarCtrl13NumParkedCarsE");

// ---- recording stubs: reversed externals (weak) ----
static int16 g_collidingCount;
static float g_collidingRadius;
static CEntity* g_collidingEntity;
WEAK void StubFindObjectsKindaColliding(
    const CVector&, float, bool, int16*, int16, CEntity**, bool,
    bool, bool, bool, bool)
    asm("_ZN6CWorld25FindObjectsKindaCollidingERK7CVectorfbPssPP7CEntitybbbbb");
WEAK void StubFindObjectsKindaColliding(
    const CVector&, float radius, bool dist2D, int16* count,
    int16 maxCount, CEntity** entities, bool buildings,
    bool vehicles, bool peds, bool objects, bool dummies) {
    g_collidingRadius = radius;
    CHECK(dist2D && maxCount == 8 && !buildings && vehicles &&
          peds && !objects && !dummies);
    *count = g_collidingCount;
    if (g_collidingCount > 0)
        entities[0] = g_collidingEntity;
}
static int g_worldAddCalls;
WEAK void StubWorldAdd(CEntity*) asm("_ZN6CWorld3AddEP7CEntity");
WEAK void StubWorldAdd(CEntity*) { g_worldAddCalls++; }
static float g_groundZ;
WEAK float StubFindGroundZ(float, float)
    asm("_ZN6CWorld19FindGroundZForCoordEff");
WEAK float StubFindGroundZ(float, float) { return g_groundZ; }
static bool g_verticalLineResult;
static float g_verticalLineZ;
static uint8 g_verticalLineLighting;
WEAK bool StubProcessVerticalLine(const CVector&, float, void*,
                                  CEntity*&, bool, bool, bool,
                                  bool, bool, bool, void*)
    asm("_ZN6CWorld19ProcessVerticalLineERK7CVectorfR9CColPointRP7CEntitybbbbbbP15CStoredCollPoly");
WEAK bool StubProcessVerticalLine(const CVector& pos, float endZ,
                                  void* colPoint, CEntity*&,
                                  bool b1, bool b2, bool b3,
                                  bool b4, bool b5, bool b6,
                                  void* poly) {
    CHECK(endZ == -1000.0f && b1 && !b2 && !b3 && !b4 && !b5 &&
          !b6 && !poly);
    (void)pos;
    At<float>(colPoint, 0x08) = g_verticalLineZ;
    At<uint8>(colPoint, 0x25) = g_verticalLineLighting;
    return g_verticalLineResult;
}
static uint8 g_isBoat;
WEAK uint8 StubIsBoatModel(int32)
    asm("_ZN10CModelInfo11IsBoatModelEi");
WEAK uint8 StubIsBoatModel(int32) { return g_isBoat; }
static int g_plateTextCalls;
WEAK void StubSetCustomCarPlateText(void*, char*)
    asm("_ZN17CVehicleModelInfo21SetCustomCarPlateTextEPc");
WEAK void StubSetCustomCarPlateText(void*, char* text) {
    g_plateTextCalls++;
    CHECK(std::strcmp(text, "TESTPL8") == 0);
}
static int g_clumpAlphaCalls;
WEAK void StubSetClumpAlpha(void*, int32)
    asm("_ZN18CVisibilityPlugins13SetClumpAlphaEP7RpClumpi");
WEAK void StubSetClumpAlpha(void*, int32 alpha) {
    g_clumpAlphaCalls++;
    CHECK(alpha == 0);
}
static int g_requestCalls;
static int32 g_requestModel[4];
WEAK void CStreaming::RequestModel(int32 model, int32 flags) {
    CHECK(flags == 8);
    if (g_requestCalls < 4)
        g_requestModel[g_requestCalls] = model;
    g_requestCalls++;
}
WEAK CZoneInfo* CTheZones::GetZoneInfo(const CVector*, CZone** zone) {
    CHECK(zone == nullptr);
    return nullptr;
}
static int32 g_pickRandomResult;
WEAK int32 CLoadedCarGroup::PickRandomCar(bool a, bool b) {
    CHECK(a && b);
    return g_pickRandomResult;
}
static int g_addPedCalls;
alignas(16) static char g_ped[0x100];
WEAK CPed* CPopulation::AddPed(ePedType type, uint32 model,
                               const CVector& pos, bool makeWander) {
    g_addPedCalls++;
    CHECK(static_cast<int32>(type) == 4 && model == 168 &&
          !makeWander);
    CHECK(pos.x == 7.0f && pos.y == 20.0f); // veh - 3*right
    return reinterpret_cast<CPed*>(g_ped);
}
static int g_needsScriptCalls;
WEAK void CScriptsForBrains::CheckIfNewEntityNeedsScript(
    CEntity* entity, int8 typeOfBrain,
    CPedGenerator* pedGenerator) {
    g_needsScriptCalls++;
    CHECK(entity == reinterpret_cast<CEntity*>(g_ped) &&
          typeOfBrain == 0 && pedGenerator == nullptr);
}
static int g_createdByCalls;
WEAK void StubSetVehicleCreatedBy(void*, int32, bool)
    asm("_ZN8CVehicle19SetVehicleCreatedByEib");
WEAK void StubSetVehicleCreatedBy(void*, int32 createdBy, bool) {
    g_createdByCalls++;
    CHECK(createdBy == 1);
}
static int g_collisionLightingCalls;
WEAK void StubSetCollisionLighting(void*, uint8)
    asm("_ZN8CVehicle20SetCollisionLightingEh");
WEAK void StubSetCollisionLighting(void*, uint8 lighting) {
    g_collisionLightingCalls++;
    CHECK(lighting == g_verticalLineLighting);
}
static int g_setupDriverCalls;
WEAK void StubSetUpDriver(void*, int32, int32, bool, bool, int32)
    asm("_ZN8CCarCtrl34SetUpDriverAndPassengersForVehicleEP8CVehicleiibbi");
WEAK void StubSetUpDriver(void*, int32 rating, int32 minPass,
                          bool male, bool criminal, int32 maxPass) {
    g_setupDriverCalls++;
    CHECK(rating == 4 && minPass == 0 && !male && !criminal &&
          maxPass == 99);
}
static int g_attachCalls;
WEAK void StubAttachPed(void*, CEntity*, CVector, uint16, float,
                        int32)
    asm("_ZN4CPed17AttachPedToEntityEP7CEntity7CVectortf11eWeaponType");
WEAK void StubAttachPed(void* ped, CEntity*, CVector offset,
                        uint16 heading, float, int32 weapon) {
    g_attachCalls++;
    CHECK(ped == g_ped && offset.x == 0.0f && offset.y == 0.0f &&
          offset.z == 0.6f && heading == 3 && weapon == 0);
}
WEAK void* StubVehicleNew(std::size_t)
    asm("_ZN8CVehiclenwEm");
WEAK void* StubVehicleNew(std::size_t) { return g_nextVehicle; }
#define CTOR_STUB(name, sym, kind)                                     \
    WEAK void name(void*, int32, uint8) asm(sym);                      \
    WEAK void name(void* self, int32 model, uint8 createdBy) {         \
        InitFakeVehicle(self, model, createdBy, kind);                 \
    }
CTOR_STUB(StubBoatCtor, "_ZN5CBoatC1Eih", 1)
CTOR_STUB(StubHeliCtor, "_ZN5CHeliC1Eih", 2)
CTOR_STUB(StubPlaneCtor, "_ZN6CPlaneC1Eih", 3)
CTOR_STUB(StubBikeCtor, "_ZN5CBikeC1Eih", 4)
CTOR_STUB(StubBmxCtor, "_ZN4CBmxC1Eih", 5)
CTOR_STUB(StubQuadCtor, "_ZN9CQuadBikeC1Eih", 6)
CTOR_STUB(StubMonsterCtor, "_ZN13CMonsterTruckC1Eih", 7)
CTOR_STUB(StubTrailerCtor, "_ZN8CTrailerC1Eih", 8)
CTOR_STUB(StubTrainCtor, "_ZN6CTrainC1Eih", 9)
WEAK void StubAutomobileCtor(void*, int32, uint8, uint8)
    asm("_ZN11CAutomobileC1Eihh");
WEAK void StubAutomobileCtor(void* self, int32 model,
                             uint8 createdBy, uint8 unk) {
    CHECK(unk == 1);
    InitFakeVehicle(self, model, createdBy, 0);
}
static bool g_sphereVisible;
WEAK bool CCamera::IsSphereVisible(const CVector&, float radius) {
    CHECK(radius == 0.0f);
    return g_sphereVisible;
}
static float g_baseOffset;
WEAK float CEntity::GetDistanceFromCentreOfMassToBaseOfModel() {
    return g_baseOffset;
}
static float g_setRotateHeading;
WEAK void CMatrix::SetRotate(float x, float y, float z) {
    CHECK(x == 0.0f && y == 0.0f);
    g_setRotateHeading = z;
    tx = ty = tz = 0.0f; // original zeroes translation
    xx = 1.0f;
    yx = zx = 0.0f;
}
static CNodeAddress g_nodeResult;
WEAK CNodeAddress CPathFind::FindNodeClosestToCoors(
    CVector, uint8 type, float maxDist, bool, bool, bool, bool,
    bool unk2) {
    CHECK(type == 0 && maxDist == 20.0f && unk2);
    return g_nodeResult;
}

// ---- recording stubs: unreversed externals (strong) ----
static CVector g_playerCentre;
const CVector& StubFindPlayerCentre(int32)
    asm("_Z23FindPlayerCentreOfWorldi");
const CVector& StubFindPlayerCentre(int32 player) {
    CHECK(player == g_playerInFocus);
    return g_playerCentre;
}
static CVector g_playerSpeed;
const CVector& StubFindPlayerSpeed(int32)
    asm("_Z15FindPlayerSpeedi");
const CVector& StubFindPlayerSpeed(int32 player) {
    CHECK(player == -1);
    return g_playerSpeed;
}
CVector StubFindPlayerCoors(int32) asm("_Z15FindPlayerCoorsi");
CVector StubFindPlayerCoors(int32 player) {
    CHECK(player == -1);
    return g_playerCentre;
}
static bool g_occluded;
bool StubIsPositionOccluded(CVector, float)
    asm("_ZN10COcclusion18IsPositionOccludedE7CVectorf");
bool StubIsPositionOccluded(CVector, float radius) {
    CHECK(radius == 0.0f);
    return g_occluded;
}
static bool g_plateFound;
void StubSpecialPlateFind(void*, int32, char*)
    asm("_ZN20CSpecialPlateHandler4FindEiPc");
static int32 g_plateIndex;
void StubSpecialPlateFind(void*, int32 index, char* out) {
    g_plateIndex = index;
    std::strcpy(out, g_plateFound ? "TESTPL8" : "");
}

static CCarGenerator g_gen;
static CPathNode g_nodes[4];
static CNodeAddress g_adjacent[4];

static void Reset() {
    std::memset(&g_gen, 0, sizeof(g_gen));
    std::memset(g_storage, 0, sizeof(g_storage));
    std::memset(g_poolFlags, 0, sizeof(g_poolFlags));
    std::memset(g_theCamera, 0, sizeof(CCamera));
    At<float>(g_theCamera, 0xF8) = 1.0f; // GenerationDistMultiplier
    std::memset(g_thePaths, 0, sizeof(CPathFind));
    At<CPathNode**>(g_thePaths, 0x1008) = nullptr;
    // pNodes[0] / pAdjacentNodes[0] for region 0.
    reinterpret_cast<CPathNode**>(g_thePaths + 0x1008)[0] = g_nodes;
    reinterpret_cast<CNodeAddress**>(g_thePaths + 0x1488)[0] =
        g_adjacent;
    std::memset(g_nodes, 0, sizeof(g_nodes));
    std::memset(g_adjacent, 0, sizeof(g_adjacent));
    g_pool.m_aStorage =
        reinterpret_cast<CVehiclePool::StorageType*>(g_storage);
    g_pool.m_aFlags = g_poolFlags;
    CPools::ms_pVehiclePool = &g_pool;
    CTimer::m_snTimeInMilliseconds = 1000;
    CClock::ms_nGameClockHours = 12;
    g_numParkedCars = 0;
    g_currArea = 0;
    g_generateEvenIfClose = 0;
    g_playerInFocus = 0;
    g_playerCentre = CVector(0, 0, 0);
    g_playerSpeed = CVector(0, 0, 0);
    g_sphereVisible = false;
    g_occluded = false;
    g_isBoat = 0;
    g_collidingCount = 0;
    g_collidingEntity = reinterpret_cast<CEntity*>(g_entity);
    g_verticalLineResult = true;
    g_verticalLineZ = 10.0f;
    g_verticalLineLighting = 0x2A;
    g_groundZ = 5.0f;
    g_baseOffset = 0.5f;
    g_plateFound = false;
    g_pickRandomResult = -1;
    g_nodeResult = CNodeAddress(0xFFFF, 0xFFFF);
    g_nextVehicle = g_storage;
    g_ctorUseMat = false;
    g_ctorCalls = g_worldAddCalls = g_requestCalls = 0;
    g_plateTextCalls = g_clumpAlphaCalls = 0;
    g_collisionLightingCalls = g_createdByCalls = 0;
    g_setupDriverCalls = g_attachCalls = g_addPedCalls = 0;
    g_needsScriptCalls = g_setStaticCalls = 0;
    for (int i = 0; i < 20000; i++)
        g_modelInfoPtrs[i] = nullptr;
    for (int i = 0; i < 26316; i++)
        CStreaming::ms_aInfoForModel[i].m_status = 0;
    SetColModel(g_colModel, -1, -0.5f, 1, 0.5f, 3.0f);
    SetModelInfo(g_modelInfo, g_colModel, 0);
    g_modelInfoPtrs[400] = g_modelInfo;
    std::srand(12345);
}

static void SetupGen(int32 model = 400) {
    g_gen.Setup(10.0f, 20.0f, 30.0f, 90.0f, model, 3, 4, 1, 0, 0,
                100, 200, 2, 0);
    g_gen.GenerateCount = 5;
}

int main() {
    for (int i = 0; i < 16; i++)
        g_vtable[i] = nullptr;
    g_vtable[5] = reinterpret_cast<void*>(&FakeSetIsStatic);

    // ---- Setup / Switch / CalcNextGen ----
    Reset();
    g_gen.bActive = 1;
    At<uint8>(&g_gen, 0x0D) |= 0xE0; // unnamed bits preserved
    g_gen.bWaitUntilFarFromPlayer = 1;
    g_gen.bPlayerHasAlreadyOwnedCar = 1;
    SetupGen();
    CHECK(g_gen.nX == 80 && g_gen.nY == 160 && g_gen.nZ == 240);
    CHECK(g_gen.rot == 64);
    CHECK(g_gen.VisibleModel == 400 && g_gen.car_remap1 == 3 &&
          g_gen.car_remap2 == 4);
    CHECK(g_gen.bHighPriority == 1 && g_gen.bActive == 1 &&
          g_gen.bWaitUntilFarFromPlayer == 0 &&
          g_gen.bPlayerHasAlreadyOwnedCar == 0 &&
          g_gen.bIgnorePopulationLimit == 0);
    CHECK((At<uint8>(&g_gen, 0x0D) & 0xE0) == 0xE0);
    CHECK(g_gen.MinDelay == 100 && g_gen.MaxDelay == 200 &&
          g_gen.m_level == 2 && g_gen.m_used == 1 &&
          g_gen.LatestCarID == -1 && g_gen.NextGen == 1001);
    g_gen.Setup(0, 0, 0, -90.0f, 400, 0, 0, 0, 0, 0, 0, 0, 0, 0);
    CHECK(g_gen.rot == 192);
    g_gen.Setup(0, 0, 0, 765.0f, 400, 0, 0, 0, 0, 0, 0, 0, 0, 0);
    CHECK(g_gen.rot == 32);
    g_gen.Setup(1.99f, -1.99f, 0, 0, 400, 0, 0, 0, 0, 0, 0, 0, 0,
                0);
    CHECK(g_gen.nX == 15 && g_gen.nY == -15); // trunc toward 0
    CHECK(g_gen.CalcNextGen() == 1004 && g_gen.NextGen == 1001);
    g_gen.SwitchOn();
    CHECK(g_gen.GenerateCount == 0xFFFF && g_gen.NextGen == 1004);
    g_gen.SwitchOff();
    CHECK(g_gen.GenerateCount == 0 && g_gen.NextGen == 1004);

    // ---- CheckForBlockage ----
    Reset();
    SetupGen(); // gen pos (10,20,30)
    CHECK(g_gen.CheckForBlockage(400) == 0);
    CHECK(g_collidingRadius == 3.0f);
    // Entity at same Z, other col z range [-0.5, 0.5].
    std::memset(g_entity, 0, sizeof(g_entity));
    At<int16>(g_entity, 0x32) = 401;
    At<float>(g_entity, 0x10) = 30.0f; // m_transform z
    SetColModel(g_otherColModel, -1, -0.5f, 1, 0.5f, 2.0f);
    SetModelInfo(g_otherModelInfo, g_otherColModel, 0);
    g_modelInfoPtrs[401] = g_otherModelInfo;
    g_collidingCount = 1;
    CHECK(g_gen.CheckForBlockage(400) == 1);
    CHECK(g_gen.bWaitUntilFarFromPlayer == 1);
    At<float>(g_entity, 0x10) = 40.0f; // far above: no block
    g_gen.bWaitUntilFarFromPlayer = 0;
    CHECK(g_gen.CheckForBlockage(400) == 0);
    // Null col model: radius 2, z range genZ +- 1.
    SetModelInfo(g_modelInfo, nullptr, 0);
    At<float>(g_entity, 0x10) = 30.0f;
    CHECK(g_gen.CheckForBlockage(400) == 1);
    CHECK(g_collidingRadius == 2.0f);

    // ---- CheckIfWithinRangeOfAnyPlayers ----
    Reset();
    SetupGen(); // (10,20,30)
    g_gen.bHighPriority = 0;
    g_playerCentre = CVector(10, 20, 100); // dz 70 > 50
    CHECK(g_gen.CheckIfWithinRangeOfAnyPlayers() == 0);
    g_playerCentre = CVector(10, 20, 30); // dist 0, too close
    CHECK(g_gen.CheckIfWithinRangeOfAnyPlayers() == 0);
    g_playerCentre = CVector(160, 20, 30); // dist 150, annulus
    g_playerSpeed = CVector(-1, 0, 0);     // moving toward gen
    CHECK(g_gen.CheckIfWithinRangeOfAnyPlayers() == 1);
    g_playerSpeed = CVector(1, 0, 0); // moving away
    CHECK(g_gen.CheckIfWithinRangeOfAnyPlayers() == 0);
    g_playerCentre = CVector(210, 20, 30); // dist 200, far
    g_gen.bWaitUntilFarFromPlayer = 1;
    CHECK(g_gen.CheckIfWithinRangeOfAnyPlayers() == 0);
    CHECK(g_gen.bWaitUntilFarFromPlayer == 0); // cleared
    g_playerCentre = CVector(10, 20, 30);
    g_generateEvenIfClose = 1; // counter overrides closeness
    CHECK(g_gen.CheckIfWithinRangeOfAnyPlayers() == 1);
    g_generateEvenIfClose = 0;
    g_gen.bWaitUntilFarFromPlayer = 1;
    g_playerCentre = CVector(160, 20, 30);
    g_playerSpeed = CVector(-1, 0, 0);
    CHECK(g_gen.CheckIfWithinRangeOfAnyPlayers() == 0);
    g_gen.bWaitUntilFarFromPlayer = 0;
    g_currArea = 1; // interior, genZ 30 < 950: mismatch
    CHECK(g_gen.CheckIfWithinRangeOfAnyPlayers() == 0);
    g_currArea = 0;
    // Boat model: visible + unoccluded at dist 200 counts close.
    SetModelInfo(g_modelInfo, g_colModel, 5);
    g_playerCentre = CVector(210, 20, 30);
    g_playerSpeed = CVector(-1, 0, 0);
    g_sphereVisible = true;
    g_occluded = false;
    CHECK(g_gen.CheckIfWithinRangeOfAnyPlayers() == 1);
    g_occluded = true; // occluded: far path
    CHECK(g_gen.CheckIfWithinRangeOfAnyPlayers() == 0);

    // ---- Process: gates and LatestCarID lifecycle ----
    Reset();
    SetupGen();
    g_gen.NextGen = 2000; // timer 1000 < NextGen, no spawn
    g_gen.Process();
    CHECK(g_ctorCalls == 0);
    // Live vehicle, status byte > 7: left alone.
    g_poolFlags[1] = 0x42;
    void* veh = g_storage + 0xC68;
    std::memset(veh, 0, 0xC68);
    At<uint8>(veh, 0x5A) = 0x22;
    At<int16>(veh, 0x618) = 55;
    g_gen.LatestCarID = static_cast<int16>((1 << 8) | 0x42);
    g_gen.NextGen = 5000;
    g_gen.Process();
    CHECK(g_gen.LatestCarID == ((1 << 8) | 0x42) &&
          g_gen.NextGen == 5000);
    // Status <= 7: forgotten, NextGen += 60000, range zeroed,
    // negative VisibleModel collapses to -1.
    At<uint8>(veh, 0x5A) = 2;
    g_gen.VisibleModel = -400;
    g_gen.Process();
    CHECK(g_gen.LatestCarID == -1 && g_gen.NextGen == 65000 &&
          At<int16>(veh, 0x618) == 0 && g_gen.VisibleModel == -1 &&
          g_gen.bWaitUntilFarFromPlayer == 1);
    // Dead handle (flag mismatch): forgotten only.
    g_gen.LatestCarID = static_cast<int16>((2 << 8) | 0x42);
    g_gen.Process();
    CHECK(g_gen.LatestCarID == -1 && g_gen.NextGen == 65000);

    // ---- DoInternalProcessing: population gate ----
    Reset();
    SetupGen();
    CStreaming::ms_aInfoForModel[400].m_status = 1;
    g_numParkedCars = 5; // hour 12: > 4 blocks
    g_gen.DoInternalProcessing();
    CHECK(g_ctorCalls == 0 && g_requestCalls == 0);
    CClock::ms_nGameClockHours = 3; // night: > 9 blocks, 5 ok
    g_gen.DoInternalProcessing();
    CHECK(g_ctorCalls == 1 && g_ctorKind == 0 &&
          g_ctorModel == 400 && g_ctorCreatedBy == 3);
    CHECK(g_requestCalls == 1 && g_requestModel[0] == 400);
    // Spawned vehicle state.
    void* spawned = g_storage;
    CHECK(At<int16>(spawned, 0x618) == 0xFF);
    CHECK(g_setStaticCalls == 1 && !g_setStaticArg);
    CHECK(At<uint8>(spawned, 0x5A) == (0x20 | 2));
    CHECK(At<int32>(spawned, 0x684) == 1);
    CHECK(At<uint8>(spawned, 0x574) == 3 &&
          At<uint8>(spawned, 0x575) == 4); // remaps applied
    CHECK(At<float>(spawned, 0x08) == 10.0f &&
          At<float>(spawned, 0x0C) == 20.0f &&
          At<float>(spawned, 0x10) == 10.5f); // ground 10 + base
    CHECK(std::fabs(At<float>(spawned, 0x14) - 1.5707963f) <
          0.001f); // heading 90 deg in radians
    CHECK(g_collisionLightingCalls == 1 && g_worldAddCalls == 1 &&
          g_clumpAlphaCalls == 1);
    CHECK(g_gen.LatestCarID == 0 && g_gen.GenerateCount == 4 &&
          g_gen.NextGen == 1004);

    // ---- Blocked / not loaded ----
    Reset();
    SetupGen();
    g_gen.NextGen = 777;
    g_collidingCount = 1;
    std::memset(g_entity, 0, sizeof(g_entity));
    At<int16>(g_entity, 0x32) = 401;
    At<float>(g_entity, 0x10) = 30.0f;
    SetColModel(g_otherColModel, -1, -0.5f, 1, 0.5f, 2.0f);
    SetModelInfo(g_otherModelInfo, g_otherColModel, 0);
    g_modelInfoPtrs[401] = g_otherModelInfo;
    g_gen.DoInternalProcessing();
    CHECK(g_ctorCalls == 0 && g_gen.NextGen == 781); // += 4
    Reset();
    SetupGen(); // model not loaded (status 0)
    g_gen.DoInternalProcessing();
    CHECK(g_ctorCalls == 0 && g_requestCalls == 1);

    // ---- Random model pick + remap readback + alarm/locked ----
    Reset();
    SetupGen(-1);
    g_gen.ChanceOfCarAlarm = 100;
    g_gen.ChanceOfCarLocked = 100;
    g_pickRandomResult = 400;
    CStreaming::ms_aInfoForModel[400].m_status = 1;
    g_gen.DoInternalProcessing();
    CHECK(g_ctorCalls == 1 && g_gen.VisibleModel == -400);
    CHECK(g_gen.car_remap1 == 7 && g_gen.car_remap2 == 9);
    CHECK(At<uint16>(g_storage, 0x59C) == 0xFFFF);
    CHECK(At<int32>(g_storage, 0x684) == 2);

    // ---- Boat ground path ----
    Reset();
    SetupGen();
    g_isBoat = 1;
    SetModelInfo(g_modelInfo, g_colModel, 5);
    CStreaming::ms_aInfoForModel[400].m_status = 1;
    g_gen.nZ = -800; // z = -100: FindGroundZForCoord
    g_gen.DoInternalProcessing();
    CHECK(g_ctorKind == 1 && At<float>(g_storage, 0x10) == 5.5f);
    CHECK(g_collisionLightingCalls == 0); // generic path only

    // ---- Special plate ----
    Reset();
    SetupGen();
    CStreaming::ms_aInfoForModel[400].m_status = 1;
    g_plateFound = true;
    At<void*>(g_modelInfo, 0x50) = g_colModel; // plate material
    // Generator must sit inside CarGeneratorArray for the index.
    CCarGenerator* inArray =
        reinterpret_cast<CCarGenerator*>(g_carGeneratorArray);
    *inArray = g_gen;
    inArray->DoInternalProcessing();
    CHECK(g_plateTextCalls == 1 && g_ctorCalls == 1 &&
          g_plateIndex == 0);

    // ---- Train mission path (model 531, hour 12) ----
    Reset();
    g_modelInfoPtrs[531] = g_modelInfo;
    SetModelInfo(g_modelInfo, g_colModel, 6);
    SetupGen(531);
    CStreaming::ms_aInfoForModel[531].m_status = 1;
    g_nodeResult = CNodeAddress(0, 1);
    At<uint8>(&g_nodes[1], 0x20) = 2; // NumberAdjNodes
    g_nodes[1].IndexAdjacentNodes = 0;
    g_adjacent[0] = CNodeAddress(0, 2);
    g_gen.DoInternalProcessing();
    CHECK(g_ctorKind == 9 && g_createdByCalls == 1 &&
          g_setupDriverCalls == 1);
    CHECK(At<uint8>(g_storage, 0x500) == 7 &&
          At<uint8>(g_storage, 0x4EA) == 1);
    CHECK(At<uint8>(g_storage, 0x5A) == (0x18 | 2));
    CHECK(g_gen.bWaitUntilFarFromPlayer == 1);

    // ---- Model 588 ped attach ----
    Reset();
    g_modelInfoPtrs[588] = g_modelInfo;
    SetupGen(588);
    CStreaming::ms_aInfoForModel[588].m_status = 1;
    CStreaming::ms_aInfoForModel[168].m_status = 1;
    CStreaming::ms_aInfoForModel[168].m_status = 0;
    g_gen.DoInternalProcessing();
    CHECK(g_ctorCalls == 0); // 588 waits for 168
    CHECK(g_requestCalls == 2 && g_requestModel[1] == 168);
    Reset();
    g_modelInfoPtrs[588] = g_modelInfo;
    SetupGen(588);
    CStreaming::ms_aInfoForModel[588].m_status = 1;
    CStreaming::ms_aInfoForModel[168].m_status = 1;
    g_ctorUseMat = true;
    g_gen.DoInternalProcessing();
    CHECK(g_ctorCalls == 1 && g_addPedCalls == 1 &&
          g_attachCalls == 1 && g_needsScriptCalls == 1);
    // Matrix translation restored after SetRotate.
    CHECK(At<float>(g_entityMat, 0x30) == 10.0f &&
          At<float>(g_entityMat, 0x38) == 10.5f);

    if (failures == 0)
        std::printf("test_car_generator: all checks passed\n");
    return failures ? 1 : 0;
}
