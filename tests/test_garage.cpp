// Host tests for CGarage (reversed, not verified on device).
// Unreversed externals are recording stubs; already-reversed
// symbols (CTimer/CStats/CVector::Normalise/CrossProduct/
// CAudioEngine::ReportFrontendAudioEvent) are weak stubs.
#include <cmath>
#include <cstdio>
#include <cstring>
#include <map>
#include <vector>

#include "../source/game/Core/Stats.h"
#include "../source/game/Core/Timer.h"
#include "../source/game/Maths/Maths.h"
#include "../source/game/Objects/Garage.h"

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
static void* g_playerVehicle = nullptr;
static void* g_playerPed = nullptr;
static CVector g_playerCoors(100.0f, 100.0f, 0.0f);
alignas(16) static uint8 g_wanted[0x100];
alignas(16) static uint8 g_pad[0x200];
static std::map<void*, void*> g_colModels;
static std::map<void*, int> g_deleted;
static int g_worldAdd = 0, g_worldRemove = 0;
static std::vector<void*> g_cubeEntities;
static int g_doorEvent = 0;
static int g_frontendEvent = 0;
static const char* g_helpId = nullptr;
static bool g_canDelete = true;
static int g_appearance = 0;
static bool g_law = false;
static int g_remap = -1;
static int g_placeOnRoad = 0; // 1 automobile, 2 bike
static bool g_task704 = false;
static int g_cancelEntering = 0;
static int g_clearWanted = 0;
alignas(16) static uint8 g_weaponInfo[0x40];
static int g_giveWeapon = 0;
static uint8 g_newColours[4] = {1, 2, 3, 4};
static int g_particles = 0;
static int g_destroyVehicle = 0;
static int g_hideoutCount = 0;
static int g_requestModel = 0;
static void* g_restoreVehicle = nullptr;
static int g_storeCarCalls = 0;
static std::map<int, float> g_stats;
alignas(16) static uint8 g_allocMatrix[0x48];

#define STUB(ret, name, mangled, args) \
    extern "C" ret name args asm(mangled); \
    extern "C" ret name args
#define STUBV(type, name, mangled) \
    extern "C" type name asm(mangled); \
    type name

STUB(void*, stub_FindPlayerVehicle, "_Z17FindPlayerVehicleib",
     (int32, bool)) { return g_playerVehicle; }
STUB(void*, stub_FindPlayerPed, "_Z13FindPlayerPedi", (int32)) {
    return g_playerPed;
}
STUB(CVector, stub_FindPlayerCoors, "_Z15FindPlayerCoorsi", (int32)) {
    return g_playerCoors;
}
STUB(void*, stub_FindPlayerWanted, "_Z16FindPlayerWantedi", (int32)) {
    return g_wanted;
}
STUB(void, stub_WorldAdd, "_ZN6CWorld3AddEP7CEntity", (void*)) {
    g_worldAdd++;
}
STUB(void, stub_WorldRemove, "_ZN6CWorld6RemoveEP7CEntity", (void*)) {
    g_worldRemove++;
}
STUB(void, stub_FindCube,
     "_ZN6CWorld27FindObjectsIntersectingCubeERK7CVectorS2_PssPP7CEntitybbbbb",
     (const CVector&, const CVector&, int16* num, int16 max,
      void** entities, bool, bool, bool, bool, bool)) {
    *num = 0;
    for (void* e : g_cubeEntities) {
        if (*num < max)
            entities[(*num)++] = e;
    }
}
STUB(void, stub_CallOffChase, "_ZN6CWorld19CallOffChaseForAreaEffff",
     (float, float, float, float)) {}
STUB(void*, stub_GetColModel, "_ZN7CEntity11GetColModelEv", (void* self)) {
    auto it = g_colModels.find(self);
    return it == g_colModels.end() ? nullptr : it->second;
}
STUB(void, stub_AllocateMatrix, "_ZN10CPlaceable14AllocateMatrixEv",
     (void* self)) {
    std::memset(g_allocMatrix, 0, sizeof(g_allocMatrix));
    F<void*>(self, 0x18) = g_allocMatrix;
}
STUB(void, stub_UpdateMatrix, "_ZNK16CSimpleTransform12UpdateMatrixEP7CMatrix",
     (const void* self, void* matrix)) {
    F<CVector>(matrix, 0x30) = F<CVector>(const_cast<void*>(self), 0);
}
STUB(CVector, stub_MatrixTimes, "_ZmlRK7CMatrixRK7CVector",
     (const void* m, const CVector& v)) {
    CVector r = F<CVector>(const_cast<void*>(m), 0x0);
    CVector u = F<CVector>(const_cast<void*>(m), 0x10);
    CVector a = F<CVector>(const_cast<void*>(m), 0x20);
    CVector p = F<CVector>(const_cast<void*>(m), 0x30);
    return CVector(r.x * v.x + u.x * v.y + a.x * v.z + p.x,
                   r.y * v.x + u.y * v.y + a.y * v.z + p.y,
                   r.z * v.x + u.z * v.y + a.z * v.z + p.z);
}
STUB(void, stub_DoorAudio,
     "_ZN18CAEDoorAudioEntity13AddAudioEventEiR7CVectorff",
     (void*, int32 event, CVector&, float, float)) {
    g_doorEvent = event;
}
STUB(void*, stub_GetPad, "_ZN4CPad6GetPadEi", (int32)) { return g_pad; }
STUB(uint16*, stub_TextGet, "_ZN5CText3GetEPKc", (void*, const char*)) {
    static uint16 buf[4] = {0};
    return buf;
}
STUB(void, stub_SetHelp, "_ZN4CHud14SetHelpMessageEPKcPtbbbj",
     (const char* id, uint16*, bool, bool, bool, uint32)) {
    g_helpId = id;
}
STUB(void, stub_RequestModel, "_ZN10CStreaming12RequestModelEii",
     (int32 model, int32)) {
    g_requestModel = model;
}
STUB(bool, stub_CanBeDeleted, "_ZNK8CVehicle12CanBeDeletedEv",
     (const void*)) {
    return g_canDelete;
}
STUB(int32, stub_Appearance, "_ZNK8CVehicle20GetVehicleAppearanceEv",
     (const void*)) {
    return g_appearance;
}
STUB(bool, stub_Law, "_ZNK8CVehicle23IsLawEnforcementVehicleEv",
     (const void*)) {
    return g_law;
}
STUB(int32, stub_GetRemap, "_ZN8CVehicle13GetRemapIndexEv", (void*)) {
    return g_remap;
}
STUB(void, stub_SetRemap, "_ZN8CVehicle8SetRemapEi", (void*, int32 r)) {
    g_remap = r;
}
STUB(void, stub_AutoRoad, "_ZN11CAutomobile19PlaceOnRoadProperlyEv",
     (void*)) {
    g_placeOnRoad = 1;
}
STUB(void, stub_BikeRoad, "_ZN5CBike19PlaceOnRoadProperlyEv", (void*)) {
    g_placeOnRoad = 2;
}
STUB(void*, stub_FindTask, "_ZNK12CTaskManager20FindActiveTaskByTypeEi",
     (const void*, int32 type)) {
    static int dummy;
    return (type == 704 && g_task704) ? &dummy : nullptr;
}
STUB(void, stub_CancelEntering,
     "_ZN11CPlayerInfo24CancelPlayerEnteringCarsEP8CVehicle",
     (void*, void*)) {
    g_cancelEntering++;
}
STUB(void, stub_ClearWanted,
     "_ZN7CWanted29ClearWantedLevelAndGoOnParoleEv", (void*)) {
    g_clearWanted++;
}
STUB(void*, stub_WeaponInfo, "_ZN11CWeaponInfo13GetWeaponInfoE11eWeaponTypea",
     (int32, int8)) {
    return g_weaponInfo;
}
STUB(void, stub_GiveWeapon, "_ZN4CPed10GiveWeaponE11eWeaponTypejb",
     (void*, int32, uint32, bool)) {
    g_giveWeapon++;
}
STUB(void, stub_ChooseColour,
     "_ZN17CVehicleModelInfo19ChooseVehicleColourERhS0_S0_S0_i",
     (void*, uint8& a, uint8& b, uint8& c, uint8& d, int32)) {
    a = g_newColours[0];
    b = g_newColours[1];
    c = g_newColours[2];
    d = g_newColours[3];
}
STUB(void, stub_FxMultCtor, "_ZN11FxPrtMult_cC1Efffffff",
     (void*, float, float, float, float, float, float, float)) {}
STUB(void, stub_AddParticle,
     "_ZN10FxSystem_c11AddParticleEP5RwV3dS1_fP11FxPrtMult_cfffh",
     (void*, void*, void*, float, void*, float, float, float, uint8)) {
    g_particles++;
}
STUB(void, stub_DestroyVehicle,
     "_Z36DestroyVehicleAndDriverAndPassengersP8CVehicle", (void*)) {
    g_destroyVehicle++;
}
STUB(int32, stub_CountHideout, "_ZN8CGarages24CountCarsInHideoutGarageEh",
     (uint8)) {
    return g_hideoutCount;
}
STUB(void, stub_StoreCar, "_ZN10CStoredCar8StoreCarEP8CVehicle",
     (void* self, void* vehicle)) {
    g_storeCarCalls++;
    F<uint16>(self, 0x12) = F<uint16>(vehicle, 0x32);
}
STUB(void*, stub_RestoreCar, "_ZN10CStoredCar10RestoreCarEv",
     (void* self)) {
    return F<uint16>(self, 0x12) == 999 ? nullptr : g_restoreVehicle;
}

// ---- stub variables ----
alignas(16) static uint8 g_vehiclePoolObj[0x20];
alignas(16) static uint8 g_pedPoolObj[0x20];
alignas(16) static uint8 g_objectPoolObj[0x20];
STUBV(void*, stub_ms_pVehiclePool, "_ZN6CPools15ms_pVehiclePoolE") =
    g_vehiclePoolObj;
STUBV(void*, stub_ms_pPedPool, "_ZN6CPools11ms_pPedPoolE") = g_pedPoolObj;
STUBV(void*, stub_ms_pObjectPool, "_ZN6CPools14ms_pObjectPoolE") =
    g_objectPoolObj;
static void* g_modelInfoPtrs[20000];
STUBV(void**, stub_ms_modelInfoPtrs,
      "_ZN10CModelInfo16ms_modelInfoPtrsE") = g_modelInfoPtrs;
static uint8 g_handling[0x10000];
STUBV(uint8*, stub_mod_HandlingManager, "mod_HandlingManager") = g_handling;
static CGarage g_aGarages[50];
STUBV(CGarage*, stub_aGarages, "_ZN8CGarages8aGaragesE") = g_aGarages;
static CStoredCar g_aCars[80];
STUBV(CStoredCar*, stub_aCars, "_ZN8CGarages16aCarsInSafeHouseE") = g_aCars;
static char g_messageId[16] = "";
STUBV(char*, stub_MessageIDString, "_ZN8CGarages15MessageIDStringE") =
    g_messageId;
STUBV(uint32, stub_MessageStartTime, "_ZN8CGarages16MessageStartTimeE") = 0;
STUBV(uint32, stub_MessageEndTime, "_ZN8CGarages14MessageEndTimeE") = 0;
STUBV(int32, stub_MessageNumberInString,
      "_ZN8CGarages21MessageNumberInStringE") = 0;
STUBV(int32, stub_MessageNumberInString2,
      "_ZN8CGarages22MessageNumberInString2E") = 0;
STUBV(uint32, stub_LastTimeHelpMessage,
      "_ZN8CGarages19LastTimeHelpMessageE") = 0;
STUBV(int32, stub_LastGaragePlayerWasIn,
      "_ZN8CGarages21LastGaragePlayerWasInE") = -1;
STUBV(bool, stub_bCamShouldBeOutside,
      "_ZN8CGarages19bCamShouldBeOutsideE") = false;
STUBV(bool, stub_RespraysAreFree, "_ZN8CGarages15RespraysAreFreeE") = false;
STUBV(bool, stub_NoResprays, "_ZN8CGarages10NoRespraysE") = false;
STUBV(bool, stub_BombsAreFree, "_ZN8CGarages12BombsAreFreeE") = false;
alignas(16) static uint8 g_players[0x1D8 * 2];
STUBV(uint8*, stub_Players, "_ZN6CWorld7PlayersE") = g_players;
STUBV(int32, stub_PlayerInFocus, "_ZN6CWorld13PlayerInFocusE") = 0;
static uint8 g_streamingInfo[0x2000];
STUBV(uint8*, stub_ms_aInfoForModel, "_ZN10CStreaming16ms_aInfoForModelE") =
    g_streamingInfo;
static uint8 g_colourTable[256 * 4];
STUBV(uint8*, stub_ms_vehicleColourTable,
      "_ZN17CVehicleModelInfo21ms_vehicleColourTableE") = g_colourTable;
STUBV(uint8, stub_g_fx[0x100], "g_fx");
STUBV(uint8, stub_AudioEngine[0x3000], "AudioEngine");
STUBV(uint8, stub_TheCamera[0x1000], "TheCamera");
STUBV(uint8, stub_TheText[0x1000], "TheText");

// ---- weak stubs for already-reversed symbols ----
__attribute__((weak)) uint32 CTimer::m_snTimeInMilliseconds = 100000;
__attribute__((weak)) float CTimer::ms_fTimeStep = 1.0f;
__attribute__((weak)) uint32 CTimer::m_FrameCounter = 0;
__attribute__((weak)) void CStats::IncrementStat(uint16 stat, float v) {
    g_stats[stat] += v;
}
__attribute__((weak)) float CStats::GetStatValue(uint16 stat) {
    return g_stats[stat];
}
__attribute__((weak)) void CStats::SetStatValue(uint16 stat, float v) {
    g_stats[stat] = v;
}
__attribute__((weak)) void CVector::Normalise() {
    float mag = std::sqrt(x * x + y * y + z * z);
    if (mag > 0.0f) {
        x /= mag;
        y /= mag;
        z /= mag;
    }
}
__attribute__((weak)) CVector CrossProduct(const CVector& a,
                                           const CVector& b) {
    return CVector(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z,
                   a.x * b.y - a.y * b.x);
}
namespace {
struct FrontendRecorder {
    static void Report(int32 event, float, float) {
        g_frontendEvent = event;
    }
};
} // namespace
extern "C" __attribute__((weak)) void stub_ReportFrontend(
    void*, int32 event, float a, float b)
    asm("_ZN12CAudioEngine24ReportFrontendAudioEventEiff");
extern "C" __attribute__((weak)) void stub_ReportFrontend(
    void*, int32 event, float, float) {
    g_frontendEvent = event;
}

// ---- fake entities / pools ----
static void recordingDelete(void* self) { g_deleted[self]++; }
static void* g_vtable[64];

struct FakePool {
    std::vector<uint8> objects;
    std::vector<int8> byteMap;
    int32 stride;
    void init(void* poolObj, int32 count, int32 stride_) {
        stride = stride_;
        objects.assign(count * stride, 0);
        byteMap.assign(count, -1);
        F<uint8*>(poolObj, 0x0) = objects.data();
        F<int8*>(poolObj, 0x8) = byteMap.data();
        F<int32>(poolObj, 0x10) = count;
    }
    uint8* slot(int32 i) {
        byteMap[i] = 0;
        return objects.data() + i * stride;
    }
};
static FakePool g_vehiclePool, g_pedPool, g_objectPool;
static std::vector<std::vector<uint8>> g_sideBuffers;

static uint8* sideBuffer(std::size_t size) {
    g_sideBuffers.emplace_back(size, 0);
    return g_sideBuffers.back().data();
}

// Entity with matrix at pos, identity rotation, one col sphere.
static void setupEntity(uint8* e, CVector pos, float sphereRadius = 1.0f,
                        CVector sphereCentre = CVector(0, 0, 0),
                        int16 numSpheres = 1) {
    F<void**>(e, 0x0) = g_vtable;
    uint8* matrix = sideBuffer(0x48);
    F<CVector>(matrix, 0x0) = CVector(1, 0, 0);
    F<CVector>(matrix, 0x10) = CVector(0, 1, 0);
    F<CVector>(matrix, 0x20) = CVector(0, 0, 1);
    F<CVector>(matrix, 0x30) = pos;
    F<uint8*>(e, 0x18) = matrix;
    F<CVector>(e, 0x8) = pos;
    F<int16>(e, 0x32) = 400;
    uint8* colModel = sideBuffer(0x40);
    uint8* colData = sideBuffer(0x100);
    F<float>(colModel, 0x24) = 2.0f; // bound radius
    F<uint8*>(colModel, 0x30) = colData;
    F<int16>(colData, 0x0) = numSpheres;
    F<uint8*>(colData, 0x8) = colData + 0x10;
    for (int16 i = 0; i < numSpheres; i++) {
        uint8* sphere = colData + 0x10 + i * 0x14;
        F<CVector>(sphere, 0x0) = sphereCentre;
        F<float>(sphere, 0xC) = sphereRadius;
    }
    g_colModels[e] = colModel;
}

static CGarage makeGarage(uint8 type) {
    CGarage g{};
    g.BaseX = 0; g.BaseY = 0; g.BaseZ = 0;
    g.Delta1X = 1; g.Delta1Y = 0; g.Delta1Length = 10;
    g.Delta2X = 0; g.Delta2Y = 1; g.Delta2Length = 6;
    g.CeilingZ = 5;
    g.MinX = 0; g.MaxX = 10; g.MinY = 0; g.MaxY = 6;
    g.Type = type;
    return g;
}

static void resetWorld() {
    g_vehiclePool.init(g_vehiclePoolObj, 8, 0xC68);
    g_pedPool.init(g_pedPoolObj, 4, 0x9C8);
    g_objectPool.init(g_objectPoolObj, 8, 0x220);
    g_deleted.clear();
    g_worldAdd = g_worldRemove = 0;
    g_cubeEntities.clear();
    g_playerVehicle = nullptr;
    g_playerPed = nullptr;
    g_playerCoors = CVector(100, 100, 0);
    std::memset(g_wanted, 0, sizeof(g_wanted));
    std::memset(g_pad, 0, sizeof(g_pad));
    std::memset(g_players, 0, sizeof(g_players));
    g_doorEvent = g_frontendEvent = 0;
    g_helpId = nullptr;
    g_canDelete = true;
    g_task704 = false;
    CTimer::m_snTimeInMilliseconds = 100000;
    CTimer::ms_fTimeStep = 1.0f;
    stub_RespraysAreFree = stub_NoResprays = stub_BombsAreFree = false;
    g_messageId[0] = '\0';
}

static uint8* makeVehicle(int32 slot, CVector pos) {
    uint8* v = g_vehiclePool.slot(slot);
    setupEntity(v, pos);
    F<int32>(v, 0x734) = 0; // base type automobile
    F<int32>(v, 0x738) = 0;
    F<float>(v, 0x634) = 1000.0f;
    return v;
}

static uint8* makePed(CVector pos) {
    alignas(16) static uint8 ped[0x9C8];
    std::memset(ped, 0, sizeof(ped));
    setupEntity(ped, pos);
    uint8* intelligence = sideBuffer(0x100);
    F<uint8*>(ped, 0x538) = intelligence;
    uint8* playerData = sideBuffer(0x100);
    F<uint8*>(ped, 0x540) = playerData;
    return ped;
}

int main() {
    for (auto& slot : g_vtable)
        slot = reinterpret_cast<void*>(&recordingDelete);
    F<void*>(stub_g_fx, 0x0) = stub_g_fx;
    F<int32>(g_weaponInfo, 0x14) = 3;
    // Model 400 info: colModel with bound radius 2 (touching
    // test dereferences it unchecked, like the original).
    uint8* modelInfo400 = sideBuffer(0x100);
    uint8* colModel400 = sideBuffer(0x40);
    F<float>(colModel400, 0x24) = 2.0f;
    F<uint8*>(modelInfo400, 0x30) = colModel400;
    g_modelInfoPtrs[400] = modelInfo400;

    // Geometry.
    {
        CGarage g = makeGarage(16);
        CHECK(g.IsPointInsideGarage(CVector(5, 3, 1)));
        CHECK(!g.IsPointInsideGarage(CVector(11, 3, 1)));
        CHECK(!g.IsPointInsideGarage(CVector(5, 3, 6)));
        CHECK(g.IsPointInsideGarage(CVector(11, 3, 1), 1.5f));
        CHECK(Near(g.CalcDistToGarageRectangleSquared(13, 3), 9.0f));
        CHECK(Near(g.CalcDistToGarageRectangleSquared(5, 3), 0.0f));
        CHECK(Near(g.CalcDistToGarageRectangleSquared(12, 9), 13.0f));
        CHECK(g.FindMaxNumStoredCarsForGarage() == 2); // Type 16
        g.Type = 17;
        CHECK(g.FindMaxNumStoredCarsForGarage() == 4);
    }

    // InitDoorsAtStart / Open / Close / PlayerArrestedOrDied.
    {
        CGarage g = makeGarage(16);
        g.State = 3; g.Openness = 0.7f;
        g.InitDoorsAtStart();
        CHECK(g.State == 0 && Near(g.Openness, 0.0f));
        CHECK(g.Flags.bShouldDoorsHaveCollision);
        g.Type = 2; g.InitDoorsAtStart();
        CHECK(g.State == 1 && Near(g.Openness, 1.0f));
        g.Type = 13; g.Openness = 0.7f; g.InitDoorsAtStart();
        CHECK(Near(g.Openness, 0.7f)); // untouched type
        g.State = 0; g.OpenThisGarage(); CHECK(g.State == 3);
        g.OpenThisGarage(); CHECK(g.State == 3);
        g.State = 1; g.CloseThisGarage(); CHECK(g.State == 2);
        g.Type = 16; g.State = 1; g.PlayerArrestedOrDied();
        CHECK(g.State == 2);
        g.Type = 2; g.State = 0; g.PlayerArrestedOrDied();
        CHECK(g.State == 3);
        g.State = 1; g.PlayerArrestedOrDied();
        CHECK(g.State == 1);
    }

    // Entity sphere tests.
    {
        resetWorld();
        CGarage g = makeGarage(16);
        uint8* v = makeVehicle(0, CVector(5, 3, 1));
        CHECK(g.IsEntityEntirelyInside3D(
            reinterpret_cast<CEntity*>(v), 0.0f));
        CHECK(!g.IsEntityEntirelyOutside(
            reinterpret_cast<CEntity*>(v), 0.0f));
        CHECK(g.IsEntityTouching3D(reinterpret_cast<CEntity*>(v)));
        uint8* far = makeVehicle(1, CVector(20, 3, 1));
        CHECK(g.IsEntityEntirelyOutside(
            reinterpret_cast<CEntity*>(far), 0.0f));
        CHECK(!g.IsEntityTouching3D(reinterpret_cast<CEntity*>(far)));
        CHECK(g.EntityHasASphereWayOutsideGarage(
            reinterpret_cast<CEntity*>(far), 0.0f));
        // Sphere poking out of the far wall.
        uint8* poke = g_vehiclePool.slot(2);
        setupEntity(poke, CVector(9.5f, 3, 1), 1.0f,
                    CVector(1.0f, 0, 0), 2);
        // Second sphere far outside: touching + blocking.
        uint8* colData = F<uint8*>(g_colModels[poke], 0x30);
        F<CVector>(colData + 0x10 + 0x14, 0x0) = CVector(3.0f, 0, 0);
        CHECK(!g.IsEntityEntirelyInside3D(
            reinterpret_cast<CEntity*>(poke), 0.0f));
        CHECK(g.IsAnyCarBlockingDoor());
        CHECK(g.CountCarsWithCenterPointWithinGarage(nullptr) == 2);
    }

    // Slide doors + FindDoorsWithGarage (garage index 3).
    {
        resetWorld();
        CGarage& g = g_aGarages[3];
        g = makeGarage(16);
        uint8* doorNear = g_objectPool.slot(0);
        setupEntity(doorNear, CVector(5, 0, 1));
        F<int8>(doorNear, 0x1AB) = 3;
        uint8* doorFar = g_objectPool.slot(1);
        setupEntity(doorFar, CVector(5, -50, 1));
        F<int8>(doorFar, 0x1AB) = 3;
        CObject *d1 = nullptr, *d2 = nullptr;
        g.FindDoorsWithGarage(&d1, &d2);
        CHECK(d1 == reinterpret_cast<CObject*>(doorNear));
        CHECK(d2 == reinterpret_cast<CObject*>(doorFar));
        g.Openness = 0.0f;
        CHECK(!g.SlideDoorOpen());
        CHECK(Near(g.Openness, 0.011f));
        CHECK(g_doorEvent == 159);
        g.Openness = 0.995f;
        CHECK(g.SlideDoorOpen());
        CHECK(Near(g.Openness, 1.0f) && g_doorEvent == 160);
        CHECK(!g.SlideDoorClosed());
        CHECK(Near(g.Openness, 1.0f - 0.013f));
        CHECK(g_doorEvent == 161);
        g.Openness = 0.005f;
        CHECK(g.SlideDoorClosed());
        CHECK(Near(g.Openness, 0.0f) && g_doorEvent == 162);
        g.Type = 44;
        g.Openness = 0.0f;
        g.SlideDoorOpen();
        CHECK(Near(g.Openness, 0.0011f));
    }

    // TidyUpGarage skips pool slot 0 (quirk).
    {
        resetWorld();
        CGarage g = makeGarage(16);
        uint8* v0 = makeVehicle(0, CVector(5, 3, 1));
        uint8* v1 = makeVehicle(1, CVector(5, 3, 1));
        F<uint8>(v0, 0x5A) = 0x28;
        F<uint8>(v1, 0x5A) = 0x28;
        g.TidyUpGarage();
        CHECK(g_deleted[v0] == 0);
        CHECK(g_deleted[v1] == 1);
    }

    // ThrowCarsNearDoorOutOfGarage pushes once.
    {
        resetWorld();
        CGarage g = makeGarage(16);
        uint8* v = g_vehiclePool.slot(0);
        setupEntity(v, CVector(10.5f, 3, 1), 1.0f);
        g.ThrowCarsNearDoorOutOfGarage(nullptr);
        CVector speed = F<CVector>(v, 0x68);
        CHECK(speed.x > 0.019f && speed.x < 0.021f);
        CHECK(Near(speed.y, 0.0f));
    }

    // Store / restore / neatly line up.
    {
        resetWorld();
        CGarage g = makeGarage(17);
        makeVehicle(0, CVector(2, 3, 1));
        makeVehicle(1, CVector(5, 3, 1));
        makeVehicle(2, CVector(8, 3, 1));
        CStoredCar cars[4]{};
        g_storeCarCalls = 0;
        g.StoreAndRemoveCarsForThisHideOut(cars, 2);
        CHECK(g_storeCarCalls == 2);
        CHECK(g_worldRemove == 3); // all inside cars removed
        CHECK(cars[2].ModelIndex == 0 && cars[3].ModelIndex == 0);

        uint8* restored = makeVehicle(3, CVector(5, 3, 1));
        F<uint64>(restored, 0x568) = 0x200000000000ull;
        g_restoreVehicle = restored;
        cars[0].ModelIndex = 400;
        cars[1].ModelIndex = 0;
        CHECK(g.RestoreCarsForThisHideOut(cars));
        CHECK((F<uint64>(restored, 0x568) & 0x200000000000ull) == 0);
        CHECK(g_worldAdd == 1);

        cars[0].ModelIndex = cars[1].ModelIndex =
            cars[2].ModelIndex = cars[3].ModelIndex = 400;
        g.NeatlyLineUpStoredCars(cars);
        CHECK(Near(cars[0].CoorX, 1.0f));
        CHECK(Near(cars[1].CoorX, 5.0f));
        CHECK(Near(cars[2].CoorX, 9.0f));
        CHECK(cars[0].iFrontX == 0 && cars[0].iFrontY == -100);
        // Fourth car never lined up (quirk): CoorX stays 0.
        CHECK(Near(cars[3].CoorX, 0.0f));

        cars[3].ModelIndex = 400;
        g_placeOnRoad = 0;
        CHECK(g.RestoreCarsForThisImpoundingGarage(cars));
        CHECK(g_placeOnRoad == 1);
        CHECK((F<uint64>(restored, 0x568) & 0x200000000000ull) != 0);
        CHECK(cars[3].ModelIndex == 400); // 4th slot untouched
    }

    // RightModTypeForThisGarage.
    {
        resetWorld();
        CGarage g = makeGarage(36);
        uint8* v = makeVehicle(0, CVector(5, 3, 1));
        uint8* modelInfo = sideBuffer(0x100);
        uint8* colModel = sideBuffer(0x40);
        F<float>(colModel, 0x24) = 2.0f;
        F<uint8*>(modelInfo, 0x30) = colModel;
        g_modelInfoPtrs[400] = modelInfo;
        F<uint8>(modelInfo, 0x7A) = 5; // handling id
        g_handling[5 * 0xE0 + 0xE7] = 0x2;
        CHECK(g.RightModTypeForThisGarage(
            reinterpret_cast<CVehicle*>(v)));
        g.Type = 37;
        CHECK(!g.RightModTypeForThisGarage(
            reinterpret_cast<CVehicle*>(v)));
        g.Type = 38;
        CHECK(!g.RightModTypeForThisGarage(
            reinterpret_cast<CVehicle*>(v)));
        g_handling[5 * 0xE0 + 0xE7] = 0x0;
        CHECK(g.RightModTypeForThisGarage(
            reinterpret_cast<CVehicle*>(v)));
        CHECK(!g.RightModTypeForThisGarage(nullptr));
    }

    // BuildRotatedDoorMatrix + CenterCarInGarage.
    {
        resetWorld();
        uint8* door = g_objectPool.slot(0);
        setupEntity(door, CVector(5, 0, 1));
        CGarage::BuildRotatedDoorMatrix(
            reinterpret_cast<CEntity*>(door), 1.0f);
        uint8* matrix = F<uint8*>(door, 0x18);
        CVector at = F<CVector>(matrix, 0x20);
        CHECK(Near(at.x, 1.0f) && Near(at.y, 0.0f));
        CVector right = F<CVector>(matrix, 0x0);
        CHECK(Near(right.z, -1.0f));

        CGarage g = makeGarage(16);
        uint8* v = makeVehicle(0, CVector(5.2f, 3, 1));
        g_playerVehicle = v;
        g.CenterCarInGarage(reinterpret_cast<CVehicle*>(v));
        CVector pos = F<CVector>(F<uint8*>(v, 0x18), 0x30);
        CHECK(Near(pos.x, 5.0f) && Near(pos.y, 3.0f));
    }

    // IsStaticPlayerCarEntirelyInside.
    {
        resetWorld();
        CGarage g = makeGarage(5);
        uint8* v = makeVehicle(0, CVector(5, 3, 1));
        uint8* ped = makePed(CVector(5, 3, 1));
        g_playerVehicle = v;
        g_playerPed = ped;
        CHECK(g.IsStaticPlayerCarEntirelyInside());
        F<CVector>(v, 0x68) = CVector(0.02f, 0, 0);
        CHECK(!g.IsStaticPlayerCarEntirelyInside());
        F<CVector>(v, 0x68) = CVector(0, 0, 0);
        g_task704 = true;
        CHECK(!g.IsStaticPlayerCarEntirelyInside());
        g_task704 = false;
        CHECK(g.IsPlayerEntirelyInsideGarage());
        CHECK(!g.IsPlayerOutsideGarage(0.0f));
    }

    // Update smoke paths.
    {
        resetWorld();
        CGarage g = makeGarage(44);
        g.State = 0;
        uint8* v = makeVehicle(0, CVector(5, 3, 1));
        uint8* ped = makePed(CVector(5, 3, 1));
        g_playerVehicle = v;
        g_playerPed = ped;
        g_playerCoors = CVector(5, 3, 1);
        g.Update(0);
        CHECK(g.State == 3); // Type 44 opens for player car

        resetWorld();
        CGarage bomb = makeGarage(2);
        bomb.State = 0;
        bomb.TimeOfNextEvent = 0;
        v = makeVehicle(0, CVector(5, 3, 1));
        ped = makePed(CVector(5, 3, 1));
        g_playerVehicle = v;
        g_playerPed = ped;
        F<int32>(g_players, 0xF0) = 1000;
        bomb.Update(0);
        CHECK(bomb.State == 3);
        CHECK(F<int32>(g_players, 0xF0) == 500);
        CHECK((F<uint8>(v, 0x61A) & 0x7) == 1); // (2+7)&7
        CHECK(g_helpId && std::strcmp(g_helpId, "GA_6") == 0);
        CHECK(g_frontendEvent == 0x12);

        resetWorld();
        CGarage respray = makeGarage(5);
        respray.State = 1;
        v = makeVehicle(0, CVector(5, 3, 1));
        F<int16>(v, 0x32) = 407;
        ped = makePed(CVector(5, 3, 1));
        g_playerVehicle = v;
        g_playerPed = ped;
        g_playerCoors = CVector(5, 3, 1);
        F<int32>(g_players, 0xF0) = 1000;
        respray.Update(0);
        CHECK(respray.State == 2);
        CHECK((F<uint16>(g_pad, 0x110) & 0x4) != 0);

        resetWorld();
        CGarage hideout = makeGarage(17);
        hideout.State = 2;
        hideout.Openness = 0.0f;
        ped = makePed(CVector(100, 100, 0));
        g_playerPed = ped;
        hideout.Update(0);
        CHECK(hideout.State == 0);

        resetWorld();
        CGarage deactivated = makeGarage(16);
        deactivated.State = 0;
        deactivated.Flags.bDeActivated = true;
        deactivated.Update(0);
        CHECK(deactivated.State == 0);
    }

    if (failures == 0)
        std::printf("test_garage: all checks passed\n");
    return failures ? 1 : 0;
}
