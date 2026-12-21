// Host tests for CRadar (reversed, not device-verified). External
// symbols are stubbed here only; symbols already reversed in the
// repo (CVector::Normalise, CPlaceable::AllocateMatrix,
// CSimpleTransform::UpdateMatrix, CEntity::GetColModel) are weak.

#include "../source/game/HUD/Radar.h"

#include <cmath>
#include <cstdio>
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

// ---- stubs --------------------------------------------------------
struct RwTexture {
    void* raster;
    uint8 pad[0x5C];
    int32 refCount;
};
void RwTextureDestroy(RwTexture*) asm("_Z16RwTextureDestroyP9RwTexture");
void RwTextureDestroy(RwTexture*) {}
void RwRenderStateSet(int32, void*)
    asm("_Z16RwRenderStateSet13RwRenderStatePv");
void RwRenderStateSet(int32, void*) {}
// RwIm2D* are C++-mangled in the target (Radar.cpp declares
// them with asm labels); extern "C" stubs never bound, so the
// real RwImmediate impl ran and dereferenced a null
// RwEngineInstance in DrawRadarMask. Stub the mangled names.
void RwIm2DRenderIndexedPrimitive_BUGFIX(int32, void*, int32, uint16*,
                                        int32)
    asm("_Z35RwIm2DRenderIndexedPrimitive_BUGFIX15RwPrimitiveType"
        "P14RwOpenGLVertexiPti");
void RwIm2DRenderIndexedPrimitive_BUGFIX(int32, void*, int32, uint16*,
                                        int32) {}
void RwIm2DRenderPrimitive_BUGFIX(int32, void*, int32)
    asm("_Z28RwIm2DRenderPrimitive_BUGFIX15RwPrimitiveType"
        "P14RwOpenGLVertexi");
void RwIm2DRenderPrimitive_BUGFIX(int32, void*, int32) {}
float RwIm2DGetFarScreenZ() asm("_Z19RwIm2DGetFarScreenZv");
float RwIm2DGetFarScreenZ() { return 1.0f; }
// maVertices is a plain 0x70-byte vertex buffer (Radar.cpp:
// RwOpenGLVertex[4]), not a pointer; fanIndices is defined
// (initialised) by Radar.cpp itself, so don't shadow it.
unsigned char maVertices[0x70];

class CTxdStore {
public:
    static void PushCurrentTxd();
    static void PopCurrentTxd();
    static int32 FindTxdSlot(char const*);
    static void SetCurrentTxd(int32, char const*);
};
class CHID {
public:
    static int32 GetInputType();
};
class CHudColours {
public:
    uint32 GetIntColour(uint8 index);
};
CHudColours HudColour;
class CEntryExit {
public:
    void GetPositionRelativeToOutsideWorld(CVector&);
};
class CPlayerPed {
public:
    uint8 IsHidden() const;
};
class CPlayerInfo {
public:
    uint8 IsPlayerInRemoteMode();
};
class CGameLogic {
public:
    static uint8 IsCoopGameGoingOn();
    static int32 n2PlayerPedInFocus;
};
int32 CGameLogic::n2PlayerPedInFocus;
class CCamera {
public:
    int32 GetLookDirection();
};
class CModelInfo {
public:
    static void** ms_modelInfoPtrs;
};
void** CModelInfo::ms_modelInfoPtrs;
class CPools {
public:
    static void* ms_pVehiclePool;
    static void* ms_pPedPool;
    static void* ms_pObjectPool;
};
void* CPools::ms_pVehiclePool;
void* CPools::ms_pPedPool;
void* CPools::ms_pObjectPool;
class CPickups {
public:
    static int32 GetActualPickupIndex(int32);
    static uint8* aPickUps;
};
uint8* CPickups::aPickUps;
class CTheScripts {
public:
    static uint8 IsPlayerOnAMission();
    static int32 GetActualScriptThingIndex(int32, uint8);
    static void ScriptDebugLine3D(float, float, float, float, float,
                                  float, uint32, uint32);
    static uint8 RadarZoomValue;
    static uint8 RadarShowBlipOnAllLevels;
    static uint8 bPlayerIsOffTheMap;
    static uint8 HideAllFrontEndMapBlips;
    static uint8 DbgFlag;
    static uint8* ScriptSearchLightArray;
};
uint8 CTheScripts::RadarZoomValue;
uint8 CTheScripts::RadarShowBlipOnAllLevels;
uint8 CTheScripts::bPlayerIsOffTheMap;
uint8 CTheScripts::HideAllFrontEndMapBlips;
uint8 CTheScripts::DbgFlag;
uint8* CTheScripts::ScriptSearchLightArray;
class CTheZones {
public:
    static int32 GetCurrentZoneLockedOrUnlocked(float, float);
    static uint8 ZonesRevealed;
    static uint16 TotalNumberOfNavigationZones;
    static uint8* NavigationZoneArray;
    static uint8* ZoneInfoArray;
};
uint8 CTheZones::ZonesRevealed;
uint16 CTheZones::TotalNumberOfNavigationZones;
uint8* CTheZones::NavigationZoneArray;
uint8* CTheZones::ZoneInfoArray;
class CZoneInfo;
class CGangWars {
public:
    static uint8 bGangWarsActive;
    static uint8 CanPlayerStartAGangWarHere(CZoneInfo*);
};
uint8 CGangWars::bGangWarsActive;
class C3dMarkers {
public:
    static int32 coneCount;
    static int32 setCount;
    static void PlaceMarkerSet(unsigned long long, uint16, CVector&,
                               float, uint8, uint8, uint8, uint8, uint16,
                               float,
                               int16);
    static void PlaceMarkerCone(unsigned long long, CVector&, float,
                                uint8, uint8, uint8, uint8, uint16,
                                float, int16,
                                uint8);
    static uint32 COLMISSIONMARKER;
};
int32 C3dMarkers::coneCount;
int32 C3dMarkers::setCount;
uint32 C3dMarkers::COLMISSIONMARKER = 0x11223344;
class CTimer {
public:
    static uint32 m_snTimeInMilliseconds;
    static uint32 m_snTimeInMillisecondsPauseMode;
    static uint32 m_FrameCounter;
};
uint32 CTimer::m_snTimeInMilliseconds;
uint32 CTimer::m_snTimeInMillisecondsPauseMode;
uint32 CTimer::m_FrameCounter;
class CGame {
public:
    static int32 currArea;
};
int32 CGame::currArea;
class CWorld {
public:
    static uint8 Players[];
    static int32 PlayerInFocus;
};
uint8 CWorld::Players[0x1D8 * 2];
int32 CWorld::PlayerInFocus;
class CTouchInterface {
public:
    static void* m_pWidgets[];
};
static uint8 widgetStorage[0x60];
void* CTouchInterface::m_pWidgets[162];
class CStreaming {
public:
    static uint8 ms_disableStreaming;
};
uint8 CStreaming::ms_disableStreaming;
class CEntryExitManager {
public:
    static void* mp_poolEntryExits;
};
void* CEntryExitManager::mp_poolEntryExits;
class CGenericGameStorage {
public:
    static uint8 buffer[250 * 0x28];
    static int32 offset;
    static void _SaveDataToWorkBuffer(void* data, int32 size);
    static void _LoadDataFromWorkBuffer(void* data, int32 size);
    static int32 m_currentSlotVersionNumber;
};
uint8 CGenericGameStorage::buffer[250 * 0x28];
int32 CGenericGameStorage::offset;
int32 CGenericGameStorage::m_currentSlotVersionNumber = 10;
class TextureDatabaseRuntime {
public:
    static TextureDatabaseRuntime* GetDatabase(char const*);
    static void Register(TextureDatabaseRuntime*);
    RwTexture* GetTexture(char const*);
};

static uint8 pedStorage[0x1000];
static uint8 vehicleStorage[0x1000];
static bool hasVehicle;
void* FindPlayerVehicle(int32, bool) {
    return hasVehicle ? vehicleStorage : nullptr;
}
void* FindPlayerPed(int32) { return pedStorage; }
static CVector speedStorage;
CVector* FindPlayerSpeed(int32) { return &speedStorage; }
CVector FindPlayerCentreOfWorldForMap(int32) {
    return CVector(100.0f, 200.0f, 10.0f);
}
float FindPlayerHeading(int32) { return 0.0f; }

uint8 gMobileMenu[0xD0];
uint8 TheCamera[0x1000];
uint8 RsGlobal[0x20];
CSprite2d circleTex;
RwTexture* gRadarTextures[144];
uint8 IsMissionSave;
struct RadarBlipSpriteFilename {
    char const* name;
    char const* mask;
};
RadarBlipSpriteFilename RadarBlipSpriteFilenames[64];
struct AirstripEntry {
    float x, y, headingDeg, length;
};
AirstripEntry airstrip_table[4] = {{1750, -2494, 180, 1000},
                                  {-1373, 120, 315, 1500},
                                  {1478, 1461, 90, 1200},
                                  {175, 2502, 180, 1000}};

CRGBA::CRGBA(uint8 r_, uint8 g_, uint8 b_, uint8 a_)
    : r(r_), g(g_), b(b_), a(a_) {}
void CSprite2d::Delete() {}
void CSprite2d::SetTexture(char*) {}
static int32 spriteDrawCount;
void CSprite2d::Draw(CRect const&, CRGBA const&) { spriteDrawCount++; }
void CSprite2d::Draw(float, float, float, float, float, float, float,
                     float, CRGBA const&) {
    spriteDrawCount++;
}
void CSprite2d::DrawCircleAtNearClip(CVector2D const&, float,
                                     CRGBA const&, int32) {}
void CSprite2d::DrawRect(CRect const&, CRGBA const&) {}
void CSprite2d::Draw2DPolygon(float, float, float, float, float, float,
                              float, float, CRGBA const&) {}
void CSprite2d::SetVertices(int32, float*, float*, CRGBA const&) {}
void CSprite2d::SetVertices(CRect const&, CRGBA const&, CRGBA const&,
                            CRGBA const&, CRGBA const&) {}
void CSprite2d::SetMaskVertices(int32, float*, float) {}
float CSprite2d::NearScreenZ = 0.5f;

// Weak stubs for symbols already reversed in the repo.
__attribute__((weak)) void CVector::Normalise() {
    float mag = std::sqrt(x * x + y * y + z * z);
    if (mag > 0) {
        x /= mag;
        y /= mag;
        z /= mag;
    } else {
        x = 1.0f;
    }
}
__attribute__((weak)) void CPlaceable::AllocateMatrix() {}
__attribute__((weak)) void CSimpleTransform::UpdateMatrix(CMatrix*) const {}
__attribute__((weak)) CColModel& CEntity::GetColModel() {
    static uint8 storage[0x40];
    return *reinterpret_cast<CColModel*>(storage);
}

void CTxdStore::PushCurrentTxd() {}
void CTxdStore::PopCurrentTxd() {}
int32 CTxdStore::FindTxdSlot(char const*) { return 0; }
void CTxdStore::SetCurrentTxd(int32, char const*) {}
int32 CHID::GetInputType() { return 0; }
void CEntryExit::GetPositionRelativeToOutsideWorld(CVector&) {}
uint8 CPlayerPed::IsHidden() const { return 0; }
uint8 CPlayerInfo::IsPlayerInRemoteMode() { return 0; }
uint8 CGameLogic::IsCoopGameGoingOn() { return 0; }
int32 CCamera::GetLookDirection() { return 3; }
int32 CPickups::GetActualPickupIndex(int32) { return -1; }
uint8 CTheScripts::IsPlayerOnAMission() { return 0; }
int32 CTheScripts::GetActualScriptThingIndex(int32, uint8) { return -1; }
int32 CTheZones::GetCurrentZoneLockedOrUnlocked(float, float) { return 1; }
uint8 CGangWars::CanPlayerStartAGangWarHere(CZoneInfo*) { return 0; }
uint32 CHudColours::GetIntColour(uint8 index) {
    return (static_cast<uint32>(index) << 24) |
           (static_cast<uint32>(index + 1) << 16) |
           (static_cast<uint32>(index + 2) << 8) | 0xAB;
}
void CTheScripts::ScriptDebugLine3D(float, float, float, float, float, float, uint32, uint32) {}
void C3dMarkers::PlaceMarkerSet(unsigned long long, uint16, CVector&, float, uint8,
                                uint8, uint8, uint8, uint16, float,
                                int16) {
    setCount++;
}
void C3dMarkers::PlaceMarkerCone(unsigned long long, CVector&, float, uint8, uint8,
                                 uint8, uint8, uint16, float, int16,
                                 uint8) {
    coneCount++;
}
void CGenericGameStorage::_SaveDataToWorkBuffer(void* data, int32 size) {
    std::memcpy(buffer + offset, data, size);
    offset += size;
}
void CGenericGameStorage::_LoadDataFromWorkBuffer(void* data, int32 size) {
    std::memcpy(data, buffer + offset, size);
    offset += size;
}
TextureDatabaseRuntime* TextureDatabaseRuntime::GetDatabase(char const*) {
    static TextureDatabaseRuntime db;
    return &db;
}
void TextureDatabaseRuntime::Register(TextureDatabaseRuntime*) {}
RwTexture* TextureDatabaseRuntime::GetTexture(char const*) {
    static RwTexture tex;
    return &tex;
}

// ---- tests --------------------------------------------------------
static uint16 FlagsOf(int32 i) {
    sRadarTrace const& t = CRadar::ms_RadarTrace[i];
    return static_cast<uint16>(t.flagBytes[0] | (t.flagBytes[1] << 8));
}

int main() {
    *reinterpret_cast<int32*>(RsGlobal + 0x8) = 640;
    *reinterpret_cast<int32*>(RsGlobal + 0xC) = 448;
    *reinterpret_cast<float*>(widgetStorage + 0x2C) = 0.0f;
    *reinterpret_cast<float*>(widgetStorage + 0x30) = 100.0f;
    *reinterpret_cast<float*>(widgetStorage + 0x34) = 200.0f;
    *reinterpret_cast<float*>(widgetStorage + 0x38) = 0.0f;
    widgetStorage[0x58] = 200;
    CTouchInterface::m_pWidgets[161] = widgetStorage;

    CRadar::Initialise();
    CHECK_F(CRadar::m_radarRange, 350.0f);
    CHECK(CRadar::airstrip_blip == 0);
    CHECK(CRadar::ms_RadarTrace[0].ReferenceIndex == 1);
    CHECK((FlagsOf(0) & 0x3FFF) == 0x0001);

    // SetCoordBlip: colour argument ignored, nColour = 8 (quirk).
    int32 id = CRadar::SetCoordBlip(BLIPTYPE_COORDS,
                                    CVector(10, 20, 30), 12345,
                                    BLIPDISPLAY_BOTH, nullptr);
    CHECK(id >= 0);
    int32 idx = CRadar::GetActualBlipArrayIndex(id);
    CHECK(idx == 0);
    CHECK(CRadar::ms_RadarTrace[0].nColour == 8);
    CHECK_F(CRadar::ms_RadarTrace[0].position.y, 20.0f);
    CHECK(((FlagsOf(0) >> 10) & 0xF) == BLIPTYPE_COORDS);
    CHECK(((FlagsOf(0) >> 8) & 3) == BLIPDISPLAY_BOTH);

    // Setters + quirks.
    CRadar::ChangeBlipBrightness(id, 1); // 1 clears bright (quirk)
    CHECK((FlagsOf(0) & 1) == 0);
    CRadar::ChangeBlipBrightness(id, 0);
    CHECK((FlagsOf(0) & 1) == 1);
    CRadar::ChangeBlipScale(id, 5);
    CHECK(CRadar::ms_RadarTrace[0].nBlipScale == 5);
    gMobileMenu[0x8C] = 1;
    CRadar::ChangeBlipScale(id, 5); // menu forces 1 (quirk)
    CHECK(CRadar::ms_RadarTrace[0].nBlipScale == 1);
    gMobileMenu[0x8C] = 0;
    CRadar::SetBlipSprite(id, 41);
    CHECK(CRadar::ms_RadarTrace[0].nBlipSprite == 41);
    CRadar::SetCoordBlipAppearance(id, 2);
    CHECK(((FlagsOf(0) >> 6) & 3) == 2);
    CRadar::SetCoordBlipAppearance(id, 3); // >2 ignored
    CHECK(((FlagsOf(0) >> 6) & 3) == 2);
    CRadar::ChangeBlipColour(id, 3);
    CHECK(CRadar::ms_RadarTrace[0].nColour == 3);

    // ClearBlip invalidates the id.
    CRadar::ClearBlip(id);
    CHECK(CRadar::GetActualBlipArrayIndex(id) == -1);
    CHECK(CRadar::GetActualBlipArrayIndex(-1) == -1);

    // SetEntityBlip colour by type.
    int32 carId = CRadar::SetEntityBlip(BLIPTYPE_CAR, 0x123, 999,
                                        BLIPDISPLAY_BLIPONLY, nullptr);
    int32 carIdx = CRadar::GetActualBlipArrayIndex(carId);
    CHECK(CRadar::ms_RadarTrace[carIdx].nColour == 7);
    CHECK(CRadar::ms_RadarTrace[carIdx].PoolIndex == 0x123);
    CRadar::ClearBlipForEntity(BLIPTYPE_CAR, 0x123);
    CHECK(CRadar::GetActualBlipArrayIndex(carId) == -1);

    // Short-range bit.
    int32 srId = CRadar::SetShortRangeCoordBlip(
        BLIPTYPE_COORDS, CVector(0, 0, 0), 0, BLIPDISPLAY_BOTH, nullptr);
    int32 srIdx = CRadar::GetActualBlipArrayIndex(srId);
    CHECK((FlagsOf(srIdx) & 0x0004) != 0);
    CRadar::ClearBlip(srId);

    // Transforms round-trip (menu mode: sin=0, cos=1).
    gMobileMenu[0x8C] = 1;
    CRadar::CalculateCachedSinCos();
    gMobileMenu[0x8C] = 0;
    CRadar::vec2DRadarOrigin = CVector2D(100.0f, 200.0f);
    CRadar::m_radarRange = 350.0f;
    CVector2D radar;
    CRadar::TransformRealWorldPointToRadarSpace(
        radar, CVector2D(450.0f, 200.0f));
    CHECK_F(radar.x, 1.0f);
    CHECK_F(radar.y, 0.0f);
    CVector2D world;
    CRadar::TransformRadarPointToRealWorldSpace(world, radar);
    CHECK_F(world.x, 450.0f);
    CHECK_F(world.y, 200.0f);
    CVector2D tex;
    CRadar::TransformRealWorldToTexCoordSpace(tex, CVector2D(-3000, 3000),
                                              0, 0);
    CHECK_F(tex.x, 0.0f);
    CHECK_F(tex.y, 0.0f);

    // LimitRadarPoint returns original length, limits non-menu only.
    CVector2D point(3.0f, 4.0f);
    CHECK_F(CRadar::LimitRadarPoint(point), 5.0f);
    CHECK_F(point.x, 0.6f);
    CHECK_F(point.y, 0.8f);
    gMobileMenu[0x8C] = 1;
    CVector2D point2(3.0f, 4.0f);
    CRadar::LimitRadarPoint(point2);
    CHECK_F(point2.x, 3.0f);
    gMobileMenu[0x8C] = 0;

    // Screen transform via widget (0,100)-(200,0).
    CVector2D screen;
    CRadar::TransformRadarPointToScreenSpace(screen, CVector2D(0, 0));
    CHECK_F(screen.x, 100.0f);
    CHECK_F(screen.y, 50.0f);

    // Alpha + colour switch.
    CHECK(CRadar::CalculateBlipAlpha(6.0f) == 255);
    CHECK(CRadar::CalculateBlipAlpha(0.0f) == 255);
    CHECK(CRadar::CalculateBlipAlpha(5.9f) == 70);
    CHECK((CRadar::GetRadarTraceColour(0, 1, 0) >> 24) == 0);
    CHECK((CRadar::GetRadarTraceColour(0, 0, 0) >> 24) == 10);
    CHECK((CRadar::GetRadarTraceColour(7, 0, 1) >> 24) == 14);
    CHECK((CRadar::GetRadarTraceColour(7, 0, 0) >> 24) == 0);
    CHECK(CRadar::GetRadarTraceColour(99, 0, 0) == 99);

    // Display gate: interior allows only masked sprites.
    CGame::currArea = 1;
    CHECK(CRadar::DisplayThisBlip(4, 0) == 1);  // north allowed
    CHECK(CRadar::DisplayThisBlip(10, 0) == 0); // not in mask
    CHECK(CRadar::DisplayThisBlip(99, 0) == 0);
    CGame::currArea = 0;
    pedStorage[0x4B] = 0;
    CHECK(CRadar::DisplayThisBlip(10, 0) == 1);

    // Revealed: non-menu always; menu short-range via zones stub.
    CHECK(CRadar::HasThisBlipBeenRevealed(0) == 1);
    gMobileMenu[0x8C] = 1;
    CHECK(CRadar::HasThisBlipBeenRevealed(0) == 1); // not short range
    gMobileMenu[0x8C] = 0;

    // Legend list.
    CRadar::InitFrontEndMap();
    gMobileMenu[0x8C] = 1;
    int32 legendId = CRadar::SetCoordBlip(BLIPTYPE_COORDS,
                                          CVector(0, 0, 0), 0,
                                          BLIPDISPLAY_BOTH, nullptr);
    int32 legendIdx = CRadar::GetActualBlipArrayIndex(legendId);
    CRadar::AddBlipToLegendList(1, legendIdx);
    CHECK(CRadar::MapLegendCounter == 1);
    CHECK(CRadar::MapLegendList[0] == -1);
    CRadar::AddBlipToLegendList(1, legendIdx); // duplicate ignored
    CHECK(CRadar::MapLegendCounter == 1);
    CRadar::AddBlipToLegendList(0, 41);
    CHECK(CRadar::MapLegendList[1] == 41);
    gMobileMenu[0x8C] = 0;

    // Clip helpers.
    int32 tx = -3, ty = 15;
    CHECK(ClipRadarTileCoords(tx, ty));
    CHECK(tx == 0 && ty == 11);
    CHECK(IsPointInsideRadar(CVector2D(1, -1)));
    CHECK(!IsPointInsideRadar(CVector2D(1.1f, 0)));
    CVector2D corners[4];
    GetTextureCorners(0, 0, corners);
    CHECK_F(corners[0].x, -3000.0f);
    CHECK_F(corners[2].y, 3000.0f);
    CVector2D hit;
    int32 code = LineRadarBoxCollision(hit, CVector2D(-2, 0),
                                       CVector2D(2, 0));
    CHECK(code == 3); // nearest hit x=-1 wins
    CHECK_F(hit.x, -1.0f);
    CVector2D quad[4] = {{-0.5f, -0.5f}, {0.5f, -0.5f},
                         {0.5f, 0.5f}, {-0.5f, 0.5f}};
    CVector2D clipped[8];
    CHECK(CRadar::ClipRadarPoly(clipped, quad) == 4);
    CVector2D big[4] = {{-2, -2}, {2, -2}, {2, 2}, {-2, 2}};
    CHECK(CRadar::ClipRadarPoly(clipped, big) == 4);
    CVector2D away[4] = {{2, 2}, {3, 2}, {3, 3}, {2, 3}};
    CHECK(CRadar::ClipRadarPoly(clipped, away) == 0);

    // SetupRadarRect.
    CRadar::SetupRadarRect(6, 6);
    CHECK_F(CRadar::m_radarRect.left, -500.0f);
    CHECK_F(CRadar::m_radarRect.right, 1000.0f);

    // Airstrip: in plane creates blip; leaving clears it.
    CRadar::Initialise();
    hasVehicle = true;
    *reinterpret_cast<int32*>(vehicleStorage + 0x738) = 4;
    *reinterpret_cast<uint16*>(vehicleStorage + 0x32) = 100;
    *reinterpret_cast<CVector*>(vehicleStorage + 0x8) =
        CVector(1750, -2494, 100);
    *reinterpret_cast<void**>(vehicleStorage + 0x18) = nullptr;
    CTimer::m_FrameCounter = 4;
    CRadar::SetupAirstripBlips();
    CHECK(CRadar::airstrip_blip != 0);
    CHECK(CRadar::airstrip_location == 0);
    hasVehicle = false;
    CRadar::SetupAirstripBlips();
    CHECK(CRadar::airstrip_blip == 0);

    // Save/Load round-trip.
    CRadar::Initialise();
    int32 saveId = CRadar::SetCoordBlip(BLIPTYPE_COORDS,
                                        CVector(1, 2, 3), 0,
                                        BLIPDISPLAY_BOTH, nullptr);
    int32 saveIdx = CRadar::GetActualBlipArrayIndex(saveId);
    CRadar::ChangeBlipColour(saveId, 4);
    CGenericGameStorage::offset = 0;
    CHECK(CRadar::Save());
    CHECK(CGenericGameStorage::offset == 250 * 0x28);
    // Tracking bit hidden in save for non-coords only; coords kept.
    CGenericGameStorage::offset = 0;
    CHECK(CRadar::Load());
    CHECK(CRadar::ms_RadarTrace[saveIdx].nColour == 4);
    CHECK_F(CRadar::ms_RadarTrace[saveIdx].position.z, 3.0f);
    CHECK((FlagsOf(saveIdx) & 0x0002) != 0);

    // Serialize helpers preserve flag low bits, keep dest top bits.
    sRadarTraceSerialize record;
    std::memset(&record, 0, sizeof(record));
    record.flagBytes[1] = 0xC0;
    CopyToRadarTraceSerialize(&record, CRadar::ms_RadarTrace[saveIdx]);
    CHECK((record.flagBytes[1] & 0xC0) == 0xC0);

    // Draw paths smoke test (stubs count sprite draws).
    CRadar::Initialise();
    CRadar::SetCoordBlip(BLIPTYPE_COORDS, CVector(100, 200, 0), 0,
                         BLIPDISPLAY_BOTH, nullptr);
    CRadar::vec2DRadarOrigin = CVector2D(100, 200);
    CRadar::m_radarRange = 350.0f;
    spriteDrawCount = 0;
    CRadar::DrawBlips(1.0f);
    CHECK(spriteDrawCount > 0);
    CRadar::DrawRadarMask();
    CRadar::Draw3dMarkers();
    CRadar::Shutdown();

    if (failures == 0)
        std::printf("test_radar: all checks passed\n");
    return failures ? 1 : 0;
}
