// CRadar — reimplemented from the arm64 disassembly of the locked
// target build (libGTASA.so SHA-256 12527bfd...), FrontEnd/Radar.cpp
// 0x523118..0x5297A4 and SaveLoad 0x57FB00..0x580004.
// Status: reversed, NOT yet verified on device. Original quirks are
// preserved and marked "quirk". Field names of foreign structs
// (gMobileMenu, radar widget, TheCamera, entities, pools) are
// INFERENSI from offsets/use; the offsets themselves are TERAMATI.
// Where the original reads uninitialised stack (widget-null screen
// positions, DrawAreaOnRadar uv buffer), this code zero-initialises
// instead of reproducing UB — BELUM TERBUKTI to match on device.

#include "Radar.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

// ------------------------------------------------------------------
// External surface (minimal declarations; real classes dedupe later)
// ------------------------------------------------------------------

struct RwTexture;
// Rw* are C++-mangled in the target (ledger), not plain C symbols.
void RwTextureDestroy(RwTexture* texture)
    asm("_Z16RwTextureDestroyP9RwTexture");
void RwRenderStateSet(int32 state, void* value)
    asm("_Z16RwRenderStateSet13RwRenderStatePv");
// RwIm2D* are C++-mangled in the target (ledger), not plain
// C symbols: extern "C" here made rev call the gen_stubs
// BSS stubs (execute BSS, batch51 hud.md).
void RwIm2DRenderIndexedPrimitive_BUGFIX(int32 type, void* vertices,
                                        int32 numVertices,
                                        uint16* indices, int32 numIndices)
    asm("_Z35RwIm2DRenderIndexedPrimitive_BUGFIX15RwPrimitiveType"
        "P14RwOpenGLVertexiPti");
void RwIm2DRenderPrimitive_BUGFIX(int32 type, void* vertices,
                                 int32 numVertices)
    asm("_Z28RwIm2DRenderPrimitive_BUGFIX15RwPrimitiveType"
        "P14RwOpenGLVertexi");
float RwIm2DGetFarScreenZ() asm("_Z19RwIm2DGetFarScreenZv");
extern unsigned char maVertices[]; // RwOpenGLVertex[4] plain
                                   // global array, 0x70 bytes
// fanIndices 0x889CA2 (.data, local in the original):
// triangle-fan index pattern, values read from the target.
uint16 fanIndices[] = {0, 1, 2, 0, 2, 3, 0, 3, 4, 0, 4, 5,
                       0, 5, 6, 0, 6, 7, 0, 7, 8, 0, 8, 9};

class CTxdStore {
public:
    static void PushCurrentTxd();
    static void PopCurrentTxd();
    static int32 FindTxdSlot(char const* name);
    static void SetCurrentTxd(int32 slot, char const* name);
};

class CHID {
public:
    static int32 GetInputType();
};

class CHudColours {
public:
    uint32 GetIntColour(uint8 index);
};
extern CHudColours HudColour;

class CEntryExit {
public:
    void GetPositionRelativeToOutsideWorld(CVector& position);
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
class CCamera {
public:
    // Padded to the canonical size (Core/Camera.h VALIDATE_SIZE
    // 0xDB0, TERAMATI); extern-only here, defined in
    // Camera.cpp (batch18 stub consistency).
    char m_pad0[0xDB0];
    int32 GetLookDirection();
};
VALIDATE_SIZE(CCamera, 0xDB0);
class CMatrix;
class CModelInfo {
public:
    static void** ms_modelInfoPtrs;
};
class CPools {
public:
    static void* ms_pVehiclePool;
    static void* ms_pPedPool;
    static void* ms_pObjectPool;
};
class CPickups {
public:
    static int32 GetActualPickupIndex(int32 index);
    static uint8* aPickUps;
};
class CTheScripts {
public:
    static uint8 IsPlayerOnAMission();
    static int32 GetActualScriptThingIndex(int32 index, uint8 type);
    static void ScriptDebugLine3D(float x1, float y1, float z1, float x2,
                                  float y2, float z2, uint32 colour1,
                                  uint32 colour2);
    static uint8 RadarZoomValue;
    static uint8 RadarShowBlipOnAllLevels;
    static uint8 bPlayerIsOffTheMap;
    static uint8 HideAllFrontEndMapBlips;
    static uint8 DbgFlag;
    static uint8* ScriptSearchLightArray;
};
class CTheZones {
public:
    static int32 GetCurrentZoneLockedOrUnlocked(float x, float y);
    static uint8 ZonesRevealed;
    static uint16 TotalNumberOfNavigationZones;
    static uint8* NavigationZoneArray;
    static uint8* ZoneInfoArray;
};
class CZoneInfo;
class CGangWars {
public:
    static uint8 bGangWarsActive;
    static uint8 CanPlayerStartAGangWarHere(CZoneInfo* zoneInfo);
};
class C3dMarkers {
public:
    static void PlaceMarkerSet(unsigned long long id, uint16 type,
                               CVector& position, float size, uint8 r,
                               uint8 g, uint8 b,
                               uint8 a, uint16 period, float pulse,
                               int16 extra);
    static void PlaceMarkerCone(unsigned long long id, CVector& position,
                                float size, uint8 r, uint8 g, uint8 b,
                                uint8 a,
                                uint16 period, float pulse, int16 extra,
                                uint8 flag);
    static uint32 COLMISSIONMARKER;
};
class CTimer {
public:
    static uint32 m_snTimeInMilliseconds;
    static uint32 m_snTimeInMillisecondsPauseMode;
    static uint32 m_FrameCounter;
};
class CGame {
public:
    static int32 currArea;
};
class CWorld {
public:
    static uint8 Players[]; // stride 0x1D8, ped pointer at +0
    static int32 PlayerInFocus;
};
class CTouchInterface {
public:
    static void* m_pWidgets[];
};
class CStreaming {
public:
    static uint8 ms_disableStreaming;
};
class CEntryExitManager {
public:
    static void* mp_poolEntryExits;
};
class CGenericGameStorage {
public:
    static void _SaveDataToWorkBuffer(void* data, int32 size);
    static void _LoadDataFromWorkBuffer(void* data, int32 size);
    static int32 m_currentSlotVersionNumber;
};
class TextureDatabaseRuntime {
public:
    static TextureDatabaseRuntime* GetDatabase(char const* name);
    static void Register(TextureDatabaseRuntime* database);
    // static (batch55 _al: orig GetTexture(radar26)
    // vs rev GetTexture() -- database pointer was
    // passed as the name; canonical header agrees).
    static RwTexture* GetTexture(char const* name);
};

void* FindPlayerVehicle(int32 player, bool flag);
void* FindPlayerPed(int32 player);
CVector* FindPlayerSpeed(int32 player);
CVector FindPlayerCentreOfWorldForMap(int32 player);
float FindPlayerHeading(int32 player);

extern uint8 gMobileMenu[];  // size 0xD0; fields by offset below
extern uint8 TheCamera[];    // CCamera, fields by offset
extern uint8 RsGlobal[];     // width int32 +0x8, height int32 +0xC
extern CSprite2d circleTex;
extern RwTexture* gRadarTextures[144];
extern uint8 IsMissionSave;

struct RadarBlipSpriteFilename {
    char const* name;
    char const* mask;
};
extern RadarBlipSpriteFilename RadarBlipSpriteFilenames[64];

struct AirstripEntry {
    float x, y, headingDeg, length;
};
extern AirstripEntry airstrip_table[4];

// ------------------------------------------------------------------
// Storage (repo-owned for now; original addresses in Radar.h)
// ------------------------------------------------------------------

CVector2D CRadar::vec2DRadarOrigin;
int16 CRadar::MapLegendList[250];
uint16 CRadar::MapLegendCounter;
CRGBA CRadar::ArrowBlipColour[6];
sRadarTrace CRadar::ms_RadarTrace[250];
float CRadar::m_radarRange;
CRect CRadar::m_radarRect;
int32 CRadar::airstrip_blip;
uint8 CRadar::airstrip_location;
CSprite2d CRadar::RadarBlipSprites[64];

// Internal statics of the original TU: 0xC24830 / 0xC24864 / 0xC24868.
static float gTransformHeading;
static float gTransformCos;
static float gTransformSin;

namespace {

// gMobileMenu field offsets (TERAMATI offsets, names INFERENSI).
bool MenuMode() { return gMobileMenu[0x8C] != 0; }
int32 MenuField24() { return *reinterpret_cast<int32*>(gMobileMenu + 0x24); }
void* MenuPtr30() { return *reinterpret_cast<void**>(gMobileMenu + 0x30); }
float MenuScale() { return *reinterpret_cast<float*>(gMobileMenu + 0x78); }
float MenuCentreX() { return *reinterpret_cast<float*>(gMobileMenu + 0x7C); }
float MenuCentreY() { return *reinterpret_cast<float*>(gMobileMenu + 0x80); }

// Radar widget = CTouchInterface::m_pWidgets[161] (offset 0x508).
uint8* RadarWidget() {
    return static_cast<uint8*>(CTouchInterface::m_pWidgets[161]);
}
float WidgetF(uint8* w, int32 off) {
    return *reinterpret_cast<float*>(w + off);
}
int32 RsWidth() { return *reinterpret_cast<int32*>(RsGlobal + 0x8); }
int32 RsHeight() { return *reinterpret_cast<int32*>(RsGlobal + 0xC); }

// sRadarTrace flag halfword at 0x29 (unaligned in the original).
uint16 Flags(sRadarTrace const& t) {
    return static_cast<uint16>(t.flagBytes[0] | (t.flagBytes[1] << 8));
}
void SetFlags(sRadarTrace& t, uint16 v) {
    t.flagBytes[0] = static_cast<uint8>(v);
    t.flagBytes[1] = static_cast<uint8>(v >> 8);
}
bool Bright(sRadarTrace const& t) { return Flags(t) & 0x0001; }
bool Tracking(sRadarTrace const& t) { return Flags(t) & 0x0002; }
bool ShortRange(sRadarTrace const& t) { return Flags(t) & 0x0004; }
bool Friendly(sRadarTrace const& t) { return Flags(t) & 0x0008; }
bool BlipRemain(sRadarTrace const& t) { return Flags(t) & 0x0010; }
bool BlipFade(sRadarTrace const& t) { return Flags(t) & 0x0020; }
int32 Appearance(sRadarTrace const& t) { return (Flags(t) >> 6) & 3; }
int32 DisplayFlag(sRadarTrace const& t) { return (Flags(t) >> 8) & 3; }
int32 BlipType(sRadarTrace const& t) { return (Flags(t) >> 10) & 0xF; }

// ClearActualBlip field reset, shared by several paths (inlined in
// the original). ReferenceIndex is deliberately untouched.
void ClearTraceFields(sRadarTrace& t) {
    t.fBlipMarkerScale = 1.0f;
    t.nBlipScale = 1;
    t.pEntryExit = nullptr;
    t.nBlipSprite = 0;
    SetFlags(t, static_cast<uint16>((Flags(t) & 0xC000) | 0x0001));
}

// Sprite ids allowed outside / in interiors (TERAMATI mask).
bool SpriteAllowedOutside(int32 sprite) {
    if (static_cast<uint32>(sprite) > 0x34)
        return false;
    return (0x001012100200001FULL >> sprite) & 1;
}
// currArea==0 and ped interior flag clear => everything displays.
bool AreaAllowsAll() {
    if (CGame::currArea != 0)
        return false;
    uint8* ped = static_cast<uint8*>(FindPlayerPed(-1));
    return ped[0x4B] == 0; // original dereferences without null check
}

// Menu-mode clamp shared by DrawRadarSprite / DrawRotatingRadarSprite
// / ShowRadarTrace / ShowRadarTraceWithHeight (inlined in original).
// Scales by RsHeight/448, then clamps to the menu rect unless the
// input type is 1. The y clamp is asymmetric (quirk): y is only
// replaced when the lower-clamped value is <= the upper bound.
void MenuClamp(float& x, float& y) {
    if (!MenuMode())
        return;
    float scale = static_cast<float>(RsHeight()) / 448.0f;
    x *= scale;
    y *= scale;
    if (CHID::GetInputType() == 1)
        return;
    float size = (MenuField24() == 0 && MenuPtr30() == nullptr)
                     ? 140.0f
                     : static_cast<float>(static_cast<int32>(MenuScale()));
    float minX = (MenuCentreX() - size) * (static_cast<float>(RsWidth()) / 640.0f);
    float maxX = (MenuCentreX() + size) * (static_cast<float>(RsWidth()) / 640.0f);
    float minY = (MenuCentreY() - size) * (static_cast<float>(RsHeight()) / 448.0f);
    float maxY = (MenuCentreY() + size) * (static_cast<float>(RsHeight()) / 448.0f);
    x = std::fmin(std::fmax(x, minX), maxX);
    float clampedY = std::fmax(y, minY);
    if (!(clampedY > maxY))
        y = clampedY;
}

// Radar-space -> screen-space for one point (menu or widget).
// Widget null: output untouched in the original.
void RadarToScreen(CVector2D& out, CVector2D const& in) {
    if (MenuMode()) {
        out.x = MenuCentreX() + in.x * MenuScale();
        out.y = MenuCentreY() - in.y * MenuScale();
        return;
    }
    uint8* w = RadarWidget();
    if (!w)
        return;
    float f0 = WidgetF(w, 0x2C), f1 = WidgetF(w, 0x30);
    float f2 = WidgetF(w, 0x34), f3 = WidgetF(w, 0x38);
    out.x = (f0 + f2) * 0.5f + in.x * std::fabs(f2 - f0) * 0.5f;
    out.y = (f1 + f3) * 0.5f - in.y * std::fabs(f1 - f3) * 0.5f;
}

// Alpha from widget/menu state (DrawRadarMap / DrawBlips pattern).
int32 WidgetAlpha() {
    uint8* w = RadarWidget();
    if (!w)
        return 0xFF;
    if (MenuField24() == 0 && MenuPtr30() == nullptr)
        return w[0x58];
    return 0xFF;
}

// Entity position: matrix at +0x18 (position at matrix+0x30), else
// simple transform at +0x8 (TERAMATI offsets).
CVector EntityPosition(uint8* entity) {
    uint8* matrix = *reinterpret_cast<uint8**>(entity + 0x18);
    if (matrix)
        return *reinterpret_cast<CVector*>(matrix + 0x30);
    return *reinterpret_cast<CVector*>(entity + 0x8);
}

// Pool handle resolution (TERAMATI): pool = {base +0, flags +8};
// index = handle >> 8, flag byte must match handle & 0xFF sign-wise
// in the original validation; see call sites.
uint8* PoolSlot(void* pool, int32 handle, int32 stride, bool validate) {
    uint8* p = static_cast<uint8*>(pool);
    int32 index = handle >> 8;
    if (validate) {
        uint8 flag = (*reinterpret_cast<uint8**>(p + 8))[index];
        if (flag != (handle & 0xFF))
            return nullptr;
    }
    return *reinterpret_cast<uint8**>(p) + index * stride;
}

// Colour switch shared by DrawCoordBlip / DrawEntityBlip /
// Draw3dMarkers / GetRadarTraceColour / AddBlipToLegendList.
// Returns a packed colour; index > 8 returns the raw index (quirk).
uint32 TraceColour(uint32 index, bool bright, bool friendly) {
    int32 hudIndex;
    switch (index) {
    case 0: hudIndex = bright ? 0 : 10; break;
    case 1: hudIndex = bright ? 1 : 11; break;
    case 2: hudIndex = bright ? 3 : 14; break;
    case 3: hudIndex = bright ? 5 : 9; break;
    case 4: hudIndex = bright ? 12 : 7; break;
    case 5: hudIndex = bright ? 0 : 10; break;
    case 6: hudIndex = bright ? 3 : 14; break;
    case 7: hudIndex = friendly ? 14 : 0; break;
    case 8: hudIndex = 12; break;
    default: return index;
    }
    return HudColour.GetIntColour(static_cast<uint8>(hudIndex));
}

} // namespace

// ------------------------------------------------------------------
// Initialise / clear / shutdown / textures
// ------------------------------------------------------------------

void CRadar::Initialise() {
    airstrip_blip = 0;
    airstrip_location = 0;
    for (int32 i = 0; i < 250; i++) {
        ms_RadarTrace[i].ReferenceIndex = 1;
        ClearTraceFields(ms_RadarTrace[i]);
    }
    m_radarRange = 350.0f;
    // quirk: formats 144 section names and discards them.
    char buffer[32];
    for (int32 i = 0; i < 144; i++)
        std::sprintf(buffer, "radar%02d.target", i);
}

void CRadar::ClearActualBlip(int32 index) {
    if (static_cast<uint32>(index) <= 249)
        ClearTraceFields(ms_RadarTrace[index]);
}

void CRadar::Shutdown() {
    for (int32 i = 0; i < 64; i++)
        RadarBlipSprites[i].Delete();
    RemoveRadarSections();
    circleTex.Delete();
}

void CRadar::RemoveRadarSections() {
    for (int32 i = 0; i < 144; i++) {
        if (gRadarTextures[i]) {
            RwTextureDestroy(gRadarTextures[i]);
            gRadarTextures[i] = nullptr;
        }
    }
}

void CRadar::LoadTextures() {
    CTxdStore::PushCurrentTxd();
    CTxdStore::SetCurrentTxd(CTxdStore::FindTxdSlot("hud"), nullptr);
    for (int32 i = 0; i < 64; i++)
        RadarBlipSprites[i].SetTexture(
            const_cast<char*>(RadarBlipSpriteFilenames[i].name));
    circleTex.SetTexture(const_cast<char*>("target256"));
    CTxdStore::PopCurrentTxd();
}

int32 CRadar::GetNewUniqueBlipIndex(int32 index) {
    uint16 ref = ms_RadarTrace[index].ReferenceIndex; // no bounds check
    ref = ref >= 0xFFFE ? 1 : static_cast<uint16>(ref + 1);
    ms_RadarTrace[index].ReferenceIndex = ref;
    return index | (ref << 16);
}

int32 CRadar::GetActualBlipArrayIndex(int32 id) {
    if (id == -1)
        return -1;
    int32 lo = id & 0xFFFF;
    // TERAMATI lsr: hi is the unsigned ref (0xFFFF must match
    // ReferenceIndex, not sign-extend to -1; wave-2 A/B).
    int32 hi = static_cast<int32>(static_cast<uint32>(id) >> 16);
    if (hi != ms_RadarTrace[lo].ReferenceIndex) // no bounds check on lo
        return -1;
    return Tracking(ms_RadarTrace[lo]) ? lo : -1;
}

// ------------------------------------------------------------------
// Cached sin/cos, map range/origin
// ------------------------------------------------------------------

void CRadar::CalculateCachedSinCos() {
    if (MenuMode()) {
        // quirk: heading left untouched in menu mode.
        gTransformSin = 0.0f;
        gTransformCos = 1.0f;
        return;
    }
    float heading;
    if (reinterpret_cast<CCamera*>(TheCamera)->GetLookDirection() == 3) {
        uint8* matrix = *reinterpret_cast<uint8**>(TheCamera + 0x18);
        if (matrix) {
            float* m = reinterpret_cast<float*>(matrix);
            heading = std::atan2(-m[4], m[5]); // +0x10, +0x14
        } else {
            heading = *reinterpret_cast<float*>(TheCamera + 0x14);
        }
    } else {
        uint8* cam = TheCamera + TheCamera[0x5F] * 0x228;
        uint8* target = *reinterpret_cast<uint8**>(cam + 0x370);
        uint16 mode = *reinterpret_cast<uint16*>(cam + 0x186);
        CVector vec;
        auto targetMatrixRow = [&]() {
            uint8* matrix = *reinterpret_cast<uint8**>(target + 0x18);
            if (!matrix) {
                reinterpret_cast<CPlaceable*>(target)->AllocateMatrix();
                matrix = *reinterpret_cast<uint8**>(target + 0x18);
                reinterpret_cast<CSimpleTransform*>(target + 0x8)
                    ->UpdateMatrix(reinterpret_cast<CMatrix*>(matrix));
            }
            vec = *reinterpret_cast<CVector*>(matrix + 0x10);
            vec.Normalise();
        };
        if (mode == 0x10) {
            targetMatrixRow();
        } else {
            CVector pos = EntityPosition(target);
            CVector source = *reinterpret_cast<CVector*>(cam + 0x2F8);
            vec = CVector(pos.x - source.x, pos.y - source.y,
                          pos.z - source.z);
        }
        if (reinterpret_cast<CCamera*>(TheCamera)->GetLookDirection() == 0)
            targetMatrixRow();
        heading = std::atan2(-vec.x, vec.y);
    }
    gTransformHeading = heading;
    gTransformSin = std::sin(heading);
    gTransformCos = std::cos(heading);
}

void CRadar::DrawMap() {
    CalculateCachedSinCos();
    uint8* vehicle = static_cast<uint8*>(FindPlayerVehicle(-1, false));
    // CWorld::Players[PlayerInFocus], stride 0x1D8 (INFERENSI name).
    uint8* playerInfo = CWorld::Players + CWorld::PlayerInFocus * 0x1D8;
    bool remote = reinterpret_cast<CPlayerInfo*>(playerInfo)
                      ->IsPlayerInRemoteMode() != 0;
    if (!vehicle || remote) {
        m_radarRange = CTheScripts::RadarZoomValue != 0
                           ? 180.0f - CTheScripts::RadarZoomValue
                           : 180.0f;
    } else if (*reinterpret_cast<int32*>(vehicle + 0x738) == 4 &&
               *reinterpret_cast<uint16*>(vehicle + 0x32) != 0x21B) {
        float z = EntityPosition(vehicle).z / 200.0f;
        if (z < 0.3f)
            m_radarRange = 340.0f;
        else if (z >= 0.9f)
            m_radarRange = 350.0f;
        else
            m_radarRange = (z - 0.3f) * 10.0f / 0.6f + 340.0f;
    } else {
        CVector speed = *FindPlayerSpeed(-1);
        float mag = std::sqrt(speed.x * speed.x + speed.y * speed.y +
                              speed.z * speed.z);
        if (mag < 0.3f)
            m_radarRange = 180.0f;
        else if (mag >= 0.9f)
            m_radarRange = 350.0f;
        else
            m_radarRange = (mag - 0.3f) * 170.0f / 0.6f + 180.0f;
    }
    CVector centre;
    if (CGameLogic::IsCoopGameGoingOn() &&
        CGameLogic::n2PlayerPedInFocus == 1) {
        centre = FindPlayerCentreOfWorldForMap(1);
    } else if (CGameLogic::IsCoopGameGoingOn() &&
               CGameLogic::n2PlayerPedInFocus != 0) {
        CVector a = FindPlayerCentreOfWorldForMap(0);
        CVector b = FindPlayerCentreOfWorldForMap(1);
        centre = CVector((a.x + b.x) * 0.5f, (a.y + b.y) * 0.5f,
                         (a.z + b.z) * 0.5f);
    } else {
        centre = FindPlayerCentreOfWorldForMap(0);
    }
    vec2DRadarOrigin = CVector2D(centre.x, centre.y);
    if (CGame::currArea == 0) {
        uint8* ped = static_cast<uint8*>(FindPlayerPed(-1));
        if (ped[0x4B] == 0)
            DrawRadarMap();
    }
}

void CRadar::DrawRadarMap() {
    DrawRadarMask();
    int32 x = static_cast<int32>(
        std::floor((vec2DRadarOrigin.x + 3000.0f) / 500.0f));
    int32 y = static_cast<int32>(
        std::ceil(11.0f - (vec2DRadarOrigin.y + 3000.0f) / 500.0f));
    m_radarRect.left = static_cast<float>(x * 500 - 3500);
    m_radarRect.top = static_cast<float>((11 - y) * 500 - 2000);
    m_radarRect.right = static_cast<float>(x * 500 - 2000);
    m_radarRect.bottom = static_cast<float>((11 - y) * 500 - 3500);
    StreamRadarSections(x, y);
    static const int32 states[][2] = {{14, 0}, {10, 5}, {11, 6}, {9, 2},
                                      {7, 1},  {6, 1},  {8, 0},  {12, 0},
                                      {2, 3},  {5, 0},  {12, 1}};
    for (auto& s : states)
        RwRenderStateSet(s[0], reinterpret_cast<void*>(
                                  static_cast<intptr_t>(s[1])));
    if (RadarWidget()) {
        int32 alpha = WidgetAlpha();
        for (int32 dy = -1; dy <= 1; dy++)
            for (int32 dx = -1; dx <= 1; dx++)
                DrawRadarSection(x + dx, y + dy, alpha);
        DrawRadarGangOverlay(false);
        uint8* vehicle = static_cast<uint8*>(FindPlayerVehicle(-1, false));
        if (vehicle &&
            *reinterpret_cast<int32*>(vehicle + 0x738) == 4 &&
            *reinterpret_cast<uint16*>(vehicle + 0x32) != 0x21B) {
            CVector centre = FindPlayerCentreOfWorldForMap(0);
            float savedSin = gTransformSin;
            float savedCos = gTransformCos;
            // quirk: magic sin bit pattern and cos = -4 for the
            // runway-height overlay.
            uint32 sinBits = 0xB3BBBD2E;
            std::memcpy(&gTransformSin, &sinBits, 4);
            gTransformCos = -4.0f;
            float* mat = *reinterpret_cast<float**>(vehicle + 0x18);
            float deg = std::atan2(-mat[6], mat[10]) * -180.0f /
                        3.1415927410125732f; // mat+0x18, mat+0x28
            CRect rect(centre.x - 1000.0f, centre.y + 2000.0f,
                       centre.x + 1000.0f, centre.y + 2.0f * deg);
            CRGBA colour(20, 175, 20,
                         static_cast<uint8>(alpha * 0.8f));
            DrawAreaOnRadar(rect, colour, false);
            gTransformSin = savedSin;
            gTransformCos = savedCos;
        }
    }
    RwRenderStateSet(6, nullptr);
}

void CRadar::InitFrontEndMap() {
    CalculateCachedSinCos();
    vec2DRadarOrigin = CVector2D(0.0f, 0.0f);
    m_radarRange = 2990.0f; // bits 0x453AE000 (disasm 0x523D54)
    std::memset(MapLegendList, 0, 500);
    MapLegendCounter = 0;
    for (int32 i = 0; i < 6; i++)
        ArrowBlipColour[i] = CRGBA(0, 0, 0, 0);
}

// ------------------------------------------------------------------
// Transforms
// ------------------------------------------------------------------

void CRadar::TransformRadarPointToScreenSpace(CVector2D& out,
                                              CVector2D const& in) {
    RadarToScreen(out, in);
}

void CRadar::TransformRealWorldPointToRadarSpace(CVector2D& out,
                                                 CVector2D const& in) {
    float dx = (in.x - vec2DRadarOrigin.x) / m_radarRange;
    float dy = (in.y - vec2DRadarOrigin.y) / m_radarRange;
    out.x = gTransformCos * dx + gTransformSin * dy;
    out.y = gTransformCos * dy - gTransformSin * dx;
}

float CRadar::LimitRadarPoint(CVector2D& point) {
    float length = std::sqrt(point.x * point.x + point.y * point.y);
    if (!MenuMode() && length > 1.0f) {
        point.x /= length;
        point.y /= length;
    }
    return length;
}

void CRadar::TransformScreenSpaceToRadarPoint(CVector2D& in,
                                              CVector2D& out) {
    out.x = (in.x - MenuCentreX()) / MenuScale();
    out.y = (in.y - MenuCentreY()) / -MenuScale();
}

void CRadar::TransformRadarPointToRealWorldSpace(CVector2D& out,
                                                 CVector2D const& in) {
    // Input re-read per component in the original (aliasing quirk).
    out.x = vec2DRadarOrigin.x +
            m_radarRange * (gTransformCos * in.x - gTransformSin * in.y);
    out.y = vec2DRadarOrigin.y +
            m_radarRange * (gTransformSin * in.x + gTransformCos * in.y);
}

void CRadar::TransformRealWorldToTexCoordSpace(CVector2D& out,
                                               CVector2D const& in,
                                               int32 sectionX,
                                               int32 sectionY) {
    out.x = (in.x - static_cast<float>(sectionX * 500 - 3000)) * 0.002f;
    out.y = (in.y - static_cast<float>((12 - sectionY) * 500 - 3000)) *
            -0.002f;
}

void CRadar::LimitToMap(float* x, float* y) {
    if (CHID::GetInputType() == 1)
        return;
    float size = (MenuField24() == 0 && MenuPtr30() == nullptr)
                     ? 140.0f
                     : static_cast<float>(static_cast<int32>(MenuScale()));
    float minX = (MenuCentreX() - size) * (static_cast<float>(RsWidth()) / 640.0f);
    float maxX = (MenuCentreX() + size) * (static_cast<float>(RsWidth()) / 640.0f);
    float minY = (MenuCentreY() - size) * (static_cast<float>(RsHeight()) / 448.0f);
    float maxY = (MenuCentreY() + size) * (static_cast<float>(RsHeight()) / 448.0f);
    // Sequential clamp (TERAMATI 0x527868..0x5278F0): unlike the
    // inlined MenuClamp, y above maxY is pulled down to maxY.
    if (*x < minX)
        *x = minX;
    if (*x > maxX)
        *x = maxX;
    if (*y < minY)
        *y = minY;
    if (*y > maxY)
        *y = maxY;
}

// ------------------------------------------------------------------
// Sprites / display gate / colour / alpha
// ------------------------------------------------------------------

uint8 CRadar::DisplayThisBlip(int32 sprite, int8 /*ignored*/) {
    if (AreaAllowsAll())
        return 1;
    return SpriteAllowedOutside(sprite) ? 1 : 0;
}

void CRadar::DrawRadarSprite(uint16 sprite, float x, float y, uint8 alpha) {
    MenuClamp(x, y);
    uint8* w = RadarWidget();
    if (!w)
        return;
    if (!AreaAllowsAll() && !SpriteAllowedOutside(sprite))
        return;
    float half = std::fabs(WidgetF(w, 0x34) - WidgetF(w, 0x2C)) * 0.1f;
    CRect rect(x - half, y + half, x + half, y - half);
    RadarBlipSprites[sprite].Draw(rect, CRGBA(255, 255, 255, alpha));
    if (MenuMode()) {
        int8 code = static_cast<int8>(sprite);
        for (int32 i = 0; i < 250; i++)
            if (MapLegendList[i] == code)
                return;
        MapLegendList[MapLegendCounter++] = code; // no bounds check
    }
}

uint32 CRadar::GetRadarTraceColour(uint32 index, uint8 bright,
                                   uint8 friendly) {
    return TraceColour(index, bright != 0, friendly != 0);
}

uint8 CRadar::CalculateBlipAlpha(float dist) {
    if (dist >= 6.0f || MenuMode())
        return 255;
    uint32 alpha = 255 - static_cast<uint32>(dist / 6.0f * 255.0f);
    return static_cast<uint8>(alpha < 70 ? 70 : alpha);
}

uint8 CRadar::HasThisBlipBeenRevealed(int32 index) {
    if (!MenuMode())
        return 1;
    sRadarTrace const& t = ms_RadarTrace[index];
    if (!ShortRange(t))
        return 1;
    if (CTheZones::ZonesRevealed > 0x4F)
        return 1;
    return CTheZones::GetCurrentZoneLockedOrUnlocked(t.position.x,
                                                     t.position.y) != 0;
}

void CRadar::ShowRadarMarker(CVector position, uint32 colour, float scale) {
    // Camera axes at TheCamera+0x990 / +0x970 (TERAMATI offsets).
    // Four segments along each axis: pos+1.4*scale -> pos+0.5*scale
    // and pos-1.4*scale -> pos-0.5*scale.
    for (int32 i = 0; i < 2; i++) {
        CVector axis = *reinterpret_cast<CVector*>(
            TheCamera + (i == 0 ? 0x990 : 0x970));
        for (int32 sign = 1; sign >= -1; sign -= 2) {
            float outer = sign * scale * 1.4f;
            float inner = sign * scale * 0.5f;
            CTheScripts::ScriptDebugLine3D(
                position.x + axis.x * outer, position.y + axis.y * outer,
                position.z + axis.z * outer, position.x + axis.x * inner,
                position.y + axis.y * inner, position.z + axis.z * inner,
                colour, colour);
        }
    }
}

// ------------------------------------------------------------------
// Rotating / you-are-here sprites, traces, legend
// ------------------------------------------------------------------

void CRadar::DrawYouAreHereSprite(float x, float y) {
    static uint32 LastFlash;
    static uint8 ToDisplayPlayer = 1;
    uint32 now = CTimer::m_snTimeInMillisecondsPauseMode;
    uint32 elapsed = now - LastFlash;
    bool draw = false;
    if (ToDisplayPlayer) {
        if (elapsed >= 501) {
            ToDisplayPlayer = 0;
            LastFlash = now;
        } else {
            draw = true;
        }
    } else if (elapsed >= 201) {
        ToDisplayPlayer = 1;
        LastFlash = now;
        draw = true;
    }
    if (draw) {
        float heading = FindPlayerHeading(0);
        float angle = heading + 3.1415927410125732f;
        float offsetAngle = angle + 1.5707963705062866f;
        x += std::cos(offsetAngle) * 17.0f;
        y -= std::sin(offsetAngle) * 17.0f;
        DrawRotatingRadarSprite(&RadarBlipSprites[3], x, y, angle, 3.0f,
                                CRGBA(255, 255, 255, 255));
    }
    // quirk: legend code appended unconditionally, no duplicate or
    // bounds check.
    MapLegendList[MapLegendCounter++] = 3;
}

void CRadar::DrawRotatingRadarSprite(CSprite2d* sprite, float x, float y,
                                     float angle, float size, CRGBA colour) {
    MenuClamp(x, y);
    uint8* w = RadarWidget();
    if (!w)
        return;
    float half = std::fabs(WidgetF(w, 0x34) - WidgetF(w, 0x2C)) * 0.1f *
                 size;
    // Corners at angle-45deg + k*90deg, drawn in order k=3,2,0,1
    // (TERAMATI): point = (x + half*sin(a), y + half*cos(a)).
    float base = angle - 0.7853981852531433f;
    float px[4], py[4];
    static const float steps[4] = {0.0f, 1.5707963705062866f,
                                   3.1415927410125732f, 4.71238899230957f};
    for (int32 i = 0; i < 4; i++) {
        float a = base + steps[i];
        px[i] = x + half * std::sin(a);
        py[i] = y + half * std::cos(a);
    }
    sprite->Draw(px[3], py[3], px[2], py[2], px[0], py[0], px[1], py[1],
                 colour);
}

void CRadar::ShowRadarTrace(float x, float y, uint32 scale, uint8 r,
                            uint8 g, uint8 b, uint8 a) {
    MenuClamp(x, y);
    RwRenderStateSet(1, nullptr);
    float s = static_cast<float>(scale);
    CRect black(x - s - 1.0f, y + s + 1.0f, x + s + 1.0f, y - s - 1.0f);
    CSprite2d::DrawRect(black, CRGBA(0, 0, 0, a));
    CRect rect(x - s, y + s, x + s, y - s);
    CSprite2d::DrawRect(rect, CRGBA(r, g, b, a));
}

void CRadar::ShowRadarTraceWithHeight(float x, float y, uint32 scale,
                                      uint8 r, uint8 g, uint8 b, uint8 a,
                                      uint8 height) {
    MenuClamp(x, y);
    RwRenderStateSet(1, nullptr);
    RwRenderStateSet(12, reinterpret_cast<void*>(static_cast<intptr_t>(1)));
    uint8* w = RadarWidget();
    if (!w)
        return;
    if (MenuField24() == 0) {
        float factor = (MenuPtr30() ? 255.0f
                                     : static_cast<float>(w[0x58])) /
                       255.0f;
        a = static_cast<uint8>(static_cast<int32>(factor * a));
    }
    float sx = std::fabs(WidgetF(w, 0x34) - WidgetF(w, 0x2C)) * 0.01f;
    float sy = std::fabs(WidgetF(w, 0x30) - WidgetF(w, 0x38)) * 0.01f;
    CRGBA black(0, 0, 0, a);
    CRGBA colour(r, g, b, a);
    float s1 = static_cast<float>(scale + 1);
    if (height == 2) {
        CRect outline(x - sx * s1, y + sy * s1, x + sx * s1, y - sy * s1);
        CSprite2d::DrawRect(outline, black);
        float s = static_cast<float>(scale);
        CRect rect(x - sx * s, y + sy * s, x + sx * s, y - sy * s);
        CSprite2d::DrawRect(rect, colour);
    } else if (height == 1) {
        float s3 = static_cast<float>(scale + 3);
        float s2 = static_cast<float>(scale + 2);
        CSprite2d::Draw2DPolygon(x, y + sy * s3, x, y + sy * s3,
                                 x + sx * s3, y - sy * s2, x - sx * s3,
                                 y - sy * s2, black);
        CSprite2d::Draw2DPolygon(x, y + sy * s1, x, y + sy * s1,
                                 x + sx * s1, y - sy * s1, x - sx * s1,
                                 y - sy * s1, colour);
    } else if (height == 0) {
        float s3 = static_cast<float>(scale + 3);
        float s2 = static_cast<float>(scale + 2);
        CSprite2d::Draw2DPolygon(x + sx * s3, y + sy * s2, x - sx * s3,
                                 y + sy * s2, x, y - sy * s3, x,
                                 y - sy * s3, black);
        CSprite2d::Draw2DPolygon(x + sx * s1, y + sy * s1, x - sx * s1,
                                 y + sy * s1, x, y - sy * s1, x,
                                 y - sy * s1, colour);
    }
}

void CRadar::AddBlipToLegendList(uint8 flag, int32 index) {
    if (!MenuMode())
        return;
    int32 code;
    if (flag == 0) {
        code = static_cast<int8>(index);
    } else {
        sRadarTrace const& t = ms_RadarTrace[index];
        switch (BlipType(t)) {
        case BLIPTYPE_CAR:
        case BLIPTYPE_CHAR:
            code = Friendly(t) ? -3 : -4;
            break;
        case BLIPTYPE_OBJECT: code = -2; break;
        case BLIPTYPE_COORDS: code = -1; break;
        default: code = -5; break;
        }
    }
    for (int32 i = 0; i < 250; i++)
        if (MapLegendList[i] == code)
            return;
    MapLegendList[MapLegendCounter++] = static_cast<int16>(code);
    if (flag == 0)
        return;
    sRadarTrace const& t = ms_RadarTrace[index];
    uint32 colour = TraceColour(t.nColour, Bright(t), Friendly(t));
    ArrowBlipColour[-code] =
        CRGBA(static_cast<uint8>(colour >> 24),
              static_cast<uint8>(colour >> 16),
              static_cast<uint8>(colour >> 8), 255);
}

void CRadar::DrawLegend(int32 x, int32 y, int32 code) {
    float rx = static_cast<float>(RsWidth()) / 640.0f;
    float ry = static_cast<float>(RsHeight()) / 448.0f;
    if (code >= 0) {
        float size = rx * 16.0f;
        CRect rect(static_cast<float>(x), static_cast<float>(y) + size,
                   static_cast<float>(x) + size, static_cast<float>(y));
        RadarBlipSprites[code].Draw(rect, CRGBA(255, 255, 255, 255));
        return;
    }
    static uint32 LastFlash;
    static uint8 WhichToDisplay;
    uint32 now = CTimer::m_snTimeInMillisecondsPauseMode;
    if (now - LastFlash > 600) {
        LastFlash = now;
        WhichToDisplay = WhichToDisplay >= 2 ? 0 : WhichToDisplay + 1;
    }
    float cx = static_cast<float>(static_cast<int32>(x + rx * 8.0f));
    float cy = static_cast<float>(static_cast<int32>(y + ry * 8.0f));
    CRGBA colour = ArrowBlipColour[-code];
    CRGBA black(0, 0, 0, 255);
    if (WhichToDisplay == 0) {
        CSprite2d::Draw2DPolygon(cx + rx * 7, cy + ry * 6, cx - rx * 7,
                                 cy + ry * 6, cx, cy - ry * 7, cx,
                                 cy - ry * 7, black);
        CSprite2d::Draw2DPolygon(cx + rx * 5, cy + ry * 5, cx - rx * 5,
                                 cy + ry * 5, cx, cy - ry * 5, cx,
                                 cy - ry * 5, colour);
    } else if (WhichToDisplay == 1) {
        CSprite2d::Draw2DPolygon(cx, cy + ry * 7, cx, cy + ry * 7,
                                 cx + rx * 7, cy - ry * 6, cx - rx * 7,
                                 cy - ry * 6, black);
        CSprite2d::Draw2DPolygon(cx, cy + ry * 5, cx, cy + ry * 5,
                                 cx + rx * 5, cy - ry * 5, cx - rx * 5,
                                 cy - ry * 5, colour);
    } else if (WhichToDisplay == 2) {
        CRect outline(cx - rx * 5, cy + ry * 5, cx + rx * 5, cy - ry * 5);
        CSprite2d::DrawRect(outline, black);
        CRect rect(cx - rx * 4, cy + ry * 4, cx + rx * 4, cy - ry * 4);
        CSprite2d::DrawRect(rect, colour);
    }
}

void CRadar::SetMapCentreToPlayerCoords() {
    if (!FindPlayerPed(-1))
        return;
    gMobileMenu[0x8C] = 1;
    InitFrontEndMap();
    CVector centre = FindPlayerCentreOfWorldForMap(0);
    if (CTheScripts::HideAllFrontEndMapBlips ||
        CTheScripts::bPlayerIsOffTheMap)
        centre = CVector(0.0f, 0.0f, 0.0f);
    CVector2D in(centre.x, centre.y);
    CVector2D radar;
    TransformRealWorldPointToRadarSpace(radar, in);
    gMobileMenu[0x8C] = 0;
    float* menuCentreX = reinterpret_cast<float*>(gMobileMenu + 0x7C);
    float* menuCentreY = reinterpret_cast<float*>(gMobileMenu + 0x80);
    *menuCentreX = 320.0f - radar.x * MenuScale();
    *menuCentreY = 224.0f + radar.y * MenuScale();
}

// ------------------------------------------------------------------
// Set / clear / setters
// ------------------------------------------------------------------

namespace {
int32 FindFreeTrace() {
    for (int32 i = 0; i < 250; i++)
        if (!Tracking(CRadar::ms_RadarTrace[i]))
            return i;
    return -1;
}
// Common tail of SetCoordBlip/SetEntityBlip (inlined in original).
// The colour and name arguments of the originals are ignored (quirk).
int32 FinishSetBlip(int32 index, eBlipType type, eBlipDisplay display,
                    uint32 colour) {
    sRadarTrace& t = CRadar::ms_RadarTrace[index];
    t.nColour = colour;
    t.nBlipSprite = 0;
    t.pEntryExit = nullptr;
    t.nBlipScale = 1;
    t.fBlipMarkerScale = 1.0f;
    SetFlags(t, static_cast<uint16>((Flags(t) & 0xC000) | 0x0003 |
                                    (display << 8) | (type << 10)));
    return CRadar::GetNewUniqueBlipIndex(index);
}
} // namespace

int32 CRadar::SetCoordBlip(eBlipType type, CVector position,
                           uint32 /*colour*/, eBlipDisplay display,
                           char* /*name*/) {
    int32 index = FindFreeTrace();
    if (index < 0)
        return -1;
    ms_RadarTrace[index].PoolIndex = 0;
    ms_RadarTrace[index].position = position;
    return FinishSetBlip(index, type, display, 8);
}

int32 CRadar::SetShortRangeCoordBlip(eBlipType type, CVector position,
                                     uint32 colour, eBlipDisplay display,
                                     char* name) {
    int32 id = SetCoordBlip(type, position, colour, display, name);
    // quirk: no -1 check; a failed set indexes ms_RadarTrace[-1].
    int32 index = GetActualBlipArrayIndex(id);
    sRadarTrace& t = ms_RadarTrace[index];
    SetFlags(t, static_cast<uint16>(Flags(t) | 0x0004));
    return id;
}

int32 CRadar::SetEntityBlip(eBlipType type, int32 poolIndex,
                            uint32 /*colour*/, eBlipDisplay display,
                            char* /*name*/) {
    int32 index = FindFreeTrace();
    if (index < 0)
        return -1;
    ms_RadarTrace[index].PoolIndex = poolIndex;
    // position deliberately untouched; colour 7 for car/char only
    // (TERAMATI 0x527B98: (type-1) unsigned < 2; object gets 1,
    // device A/B r8 radar_blips @528 orig=01 rev=07).
    uint32 colour = (type >= BLIPTYPE_CAR && type <= BLIPTYPE_CHAR)
                        ? 7
                        : 1;
    return FinishSetBlip(index, type, display, colour);
}

void CRadar::SetRadarMarkerState(int32 /*id*/, uint8 /*state*/) {
    // Empty in the original (single ret at 0x527BFC).
}

void CRadar::ClearBlipForEntity(eBlipType type, int32 poolIndex) {
    for (int32 i = 0; i < 250; i++) {
        sRadarTrace& t = ms_RadarTrace[i];
        if (BlipType(t) == type && t.PoolIndex == poolIndex)
            ClearTraceFields(t);
    }
}

void CRadar::ClearBlip(int32 id) {
    int32 index = GetActualBlipArrayIndex(id);
    if (index >= 0 && index <= 249)
        ClearTraceFields(ms_RadarTrace[index]);
}

namespace {
// Setter guard: valid id + tracking (GetActualBlipArrayIndex
// inlined in the original, without ClearBlip's bounds check).
sRadarTrace* SetterTrace(int32 id) {
    int32 index = CRadar::GetActualBlipArrayIndex(id);
    return index < 0 ? nullptr : &CRadar::ms_RadarTrace[index];
}
void SetFlagBit(sRadarTrace& t, uint16 bit, bool on) {
    SetFlags(t, static_cast<uint16>(on ? (Flags(t) | bit)
                                       : (Flags(t) & ~bit)));
}
} // namespace

void CRadar::ChangeBlipColour(int32 id, uint32 colour) {
    if (sRadarTrace* t = SetterTrace(id))
        t->nColour = colour;
}

void CRadar::ChangeBlipBrightness(int32 id, int32 brightness) {
    if (sRadarTrace* t = SetterTrace(id))
        SetFlagBit(*t, 0x0001, brightness != 1); // quirk: 1 clears
}

void CRadar::ChangeBlipScale(int32 id, int32 scale) {
    if (sRadarTrace* t = SetterTrace(id))
        t->nBlipScale = static_cast<int16>(MenuMode() ? 1 : scale);
}

void CRadar::ChangeBlipDisplay(int32 id, eBlipDisplay display) {
    if (sRadarTrace* t = SetterTrace(id))
        SetFlags(*t, static_cast<uint16>((Flags(*t) & ~0x0300) |
                                         ((display & 3) << 8)));
}

void CRadar::SetBlipSprite(int32 id, int32 sprite) {
    if (sRadarTrace* t = SetterTrace(id))
        t->nBlipSprite = static_cast<int8>(sprite);
}

void CRadar::SetBlipAlwaysDisplayInZoom(int32 id, uint8 state) {
    // TERAMATI 0x527EA4 bfi w9,w1,#4,#1: only state bit0 lands
    // (even nonzero state clears it; r5 hud2 radar op8).
    if (sRadarTrace* t = SetterTrace(id))
        SetFlagBit(*t, 0x0010, (state & 1) != 0);
}

void CRadar::SetBlipFade(int32 id, uint8 state) {
    // TERAMATI 0x527EEC bfi w9,w1,#5,#1: only state bit0 lands.
    if (sRadarTrace* t = SetterTrace(id))
        SetFlagBit(*t, 0x0020, (state & 1) != 0);
}

void CRadar::SetCoordBlipAppearance(int32 id, uint8 appearance) {
    if (appearance > 2)
        return;
    if (sRadarTrace* t = SetterTrace(id)) {
        if (BlipType(*t) != BLIPTYPE_COORDS)
            return;
        SetFlags(*t, static_cast<uint16>((Flags(*t) & ~0x00C0) |
                                         (appearance << 6)));
    }
}

void CRadar::SetBlipFriendly(int32 id, uint8 state) {
    // TERAMATI 0x527F94 bfi w9,w1,#3,#1: only state bit0 lands
    // in the friendly flag (even nonzero state clears it; r4
    // radar op11 34 fails with state != 0).
    if (sRadarTrace* t = SetterTrace(id))
        SetFlagBit(*t, 0x0008, (state & 1) != 0);
}

void CRadar::SetBlipEntryExit(int32 id, CEntryExit* entryExit) {
    if (sRadarTrace* t = SetterTrace(id))
        t->pEntryExit = entryExit;
}

// ------------------------------------------------------------------
// Airstrip blip management
// ------------------------------------------------------------------

void CRadar::SetupAirstripBlips() {
    uint8* vehicle = static_cast<uint8*>(FindPlayerVehicle(-1, false));
    bool inPlane = vehicle &&
                   *reinterpret_cast<int32*>(vehicle + 0x738) == 4 &&
                   *reinterpret_cast<uint16*>(vehicle + 0x32) != 0x21B;
    if (!inPlane) {
        if (airstrip_blip == -1) {
            airstrip_blip = 0;
            return;
        }
        if (airstrip_blip == 0)
            return;
        int32 index = GetActualBlipArrayIndex(airstrip_blip);
        if (index >= 0)
            ClearTraceFields(ms_RadarTrace[index]);
        airstrip_blip = 0;
        return;
    }
    if ((CTimer::m_FrameCounter & 4) == 0) {
        if (airstrip_blip != 0)
            return;
    } else {
        // Nearest airstrip by 2D distance; strict < in order 0,1,2
        // else 3, so ties favour the later index (quirk).
        float dist[4];
        for (int32 i = 0; i < 4; i++) {
            // quirk: FindPlayerVehicle re-called per component.
            float vx = EntityPosition(static_cast<uint8*>(
                           FindPlayerVehicle(-1, false)))
                           .x;
            float vy = EntityPosition(static_cast<uint8*>(
                           FindPlayerVehicle(-1, false)))
                           .y;
            float dx = vx - airstrip_table[i].x;
            float dy = vy - airstrip_table[i].y;
            dist[i] = dx * dx + dy * dy;
        }
        int32 nearest = 3;
        if (dist[0] < dist[1] && dist[0] < dist[2] && dist[0] < dist[3])
            nearest = 0;
        else if (dist[1] < dist[2] && dist[1] < dist[3])
            nearest = 1;
        else if (dist[2] < dist[3])
            nearest = 2;
        if (nearest != airstrip_location && airstrip_blip != 0) {
            int32 index = GetActualBlipArrayIndex(airstrip_blip);
            if (index >= 0)
                ClearTraceFields(ms_RadarTrace[index]);
            airstrip_blip = 0;
            airstrip_location = static_cast<uint8>(nearest);
        }
        if (airstrip_blip != 0)
            return;
    }
    int32 index = FindFreeTrace();
    if (index < 0) {
        airstrip_blip = -1;
        return;
    }
    sRadarTrace& t = ms_RadarTrace[index];
    t.nColour = 8;
    t.PoolIndex = 0;
    t.position = CVector(airstrip_table[airstrip_location].x,
                         airstrip_table[airstrip_location].y, 0.0f);
    t.nBlipScale = 1;
    t.fBlipMarkerScale = 1.0f;
    t.nBlipSprite = 0;
    t.pEntryExit = nullptr;
    // bright + tracking + BLIPONLY + BLIPTYPE_AIRSTRIP
    SetFlags(t, static_cast<uint16>((Flags(t) & 0xC000) | 0x2203));
    airstrip_blip = GetNewUniqueBlipIndex(index);
}

// ------------------------------------------------------------------
// Coord blips
// ------------------------------------------------------------------

namespace {
// Debug 3D marker + pulsing scale, shared by coord/entity blips.
void MaybeShowMarker(sRadarTrace& t, uint32 colour) {
    int32 display = DisplayFlag(t);
    if ((display == 1 || display == 3) && CTheScripts::DbgFlag) {
        CRadar::ShowRadarMarker(t.position, colour, t.fBlipMarkerScale);
        t.fBlipMarkerScale -= 0.1f;
        if (t.fBlipMarkerScale < 1.0f)
            t.fBlipMarkerScale = 5.0f;
    }
}
// Entry-exit position adjustment (inlined in original).
CVector AdjustedPosition(sRadarTrace const& t, CVector position) {
    if (t.pEntryExit)
        t.pEntryExit->GetPositionRelativeToOutsideWorld(position);
    return position;
}
// Height code from centre z vs blip z (TERAMATI thresholds).
uint8 HeightCode(float centreZ, float posZ) {
    if (centreZ < posZ - 2.0f)
        return 0;
    return centreZ <= posZ + 4.0f ? 2 : 1;
}
// Red target circle under a blip when size > 0.
void DrawTargetCircle(float x, float y, float size) {
    if (size <= 0.0f)
        return;
    float scale = static_cast<float>(RsHeight()) / 448.0f;
    float half = static_cast<float>(RsHeight()) / 25.0f * size;
    CRect rect(x * scale - half, y * scale + half, x * scale + half,
               y * scale - half);
    circleTex.Draw(rect, CRGBA(255, 0, 0, 100));
}
} // namespace

void CRadar::DrawCoordBlip(int32 index, uint8 bDrawBlip, int32 alpha,
                           float size) {
    sRadarTrace& t = ms_RadarTrace[index];
    if (BlipType(t) == BLIPTYPE_CONTACT &&
        CTheScripts::IsPlayerOnAMission())
        return;
    uint32 colour;
    if (Appearance(t) != 0)
        colour = HudColour.GetIntColour(Appearance(t) == 1 ? 14 : 0);
    else
        colour = TraceColour(t.nColour, Bright(t), Friendly(t));
    MaybeShowMarker(t, colour);
    if (bDrawBlip == (t.nBlipSprite == 0))
        return;
    if ((DisplayFlag(t) & 2) == 0)
        return;
    CVector position = AdjustedPosition(t, t.position);
    CVector2D in(position.x, position.y);
    CVector2D radar;
    TransformRealWorldPointToRadarSpace(radar, in);
    float dist = LimitRadarPoint(radar);
    CVector2D screen(0.0f, 0.0f); // original: stale if widget null
    TransformRadarPointToScreenSpace(screen, radar);
    uint8 fadeAlpha = CalculateBlipAlpha(dist);
    if (CTheScripts::RadarZoomValue == 0)
        dist = 255.0f;
    // quirk: without fade, alpha is the colour's low byte.
    uint8 traceAlpha = BlipFade(t) ? fadeAlpha
                                    : static_cast<uint8>(colour);
    if (bDrawBlip) {
        if (ShortRange(t) && !MenuMode() && dist > 1.0f)
            return;
        if (MenuMode() && !HasThisBlipBeenRevealed(index))
            return;
        DrawRadarSprite(static_cast<uint8>(t.nBlipSprite), screen.x,
                        screen.y, alpha);
        return;
    }
    CVector centre = FindPlayerCentreOfWorldForMap(0);
    uint8 height = HeightCode(centre.z, position.z);
    DrawTargetCircle(screen.x, screen.y, size);
    ShowRadarTraceWithHeight(screen.x, screen.y,
                             static_cast<uint32>(t.nBlipScale),
                             static_cast<uint8>(colour >> 24),
                             static_cast<uint8>(colour >> 16),
                             static_cast<uint8>(colour >> 8), traceAlpha,
                             height);
    AddBlipToLegendList(1, index);
}

// ------------------------------------------------------------------
// Entity blips (car/char/object/searchlight/pickup/airstrip)
// ------------------------------------------------------------------

void CRadar::DrawEntityBlip(int32 index, uint8 bDrawBlip, int32 alpha,
                            float size) {
    sRadarTrace& t = ms_RadarTrace[index];
    int32 type = BlipType(t);
    uint8* entity = nullptr;
    uint8* searchlight = nullptr;
    uint8* pickup = nullptr;
    bool isAirstrip = false;
    float airstripDist = 0.0f;
    CVector position = t.position;

    switch (type) {
    case BLIPTYPE_CAR:
        entity = PoolSlot(CPools::ms_pVehiclePool, t.PoolIndex, 0xC68, true);
        break;
    case BLIPTYPE_CHAR: {
        entity = PoolSlot(CPools::ms_pPedPool, t.PoolIndex, 0x9C8, true);
        if (entity && (entity[0x585] & 1))
            entity = *reinterpret_cast<uint8**>(entity + 0x708);
        break;
    }
    case BLIPTYPE_OBJECT:
        entity = PoolSlot(CPools::ms_pObjectPool, t.PoolIndex, 0x220, true);
        break;
    case BLIPTYPE_SEARCHLIGHT: {
        int32 actual =
            CTheScripts::GetActualScriptThingIndex(t.PoolIndex, 2);
        if (actual >= 0)
            searchlight = CTheScripts::ScriptSearchLightArray +
                          actual * 0x98;
        break;
    }
    case BLIPTYPE_PICKUP: {
        int32 actual = CPickups::GetActualPickupIndex(t.PoolIndex);
        if (actual >= 0)
            pickup = CPickups::aPickUps + actual * 0x24;
        break;
    }
    case BLIPTYPE_AIRSTRIP: {
        isAirstrip = true;
        uint8* vehicle =
            static_cast<uint8*>(FindPlayerVehicle(-1, false));
        CVector vehPos = vehicle ? EntityPosition(vehicle) : CVector();
        float dx = vehPos.x - airstrip_table[airstrip_location].x;
        float dy = vehPos.y - airstrip_table[airstrip_location].y;
        airstripDist = std::sqrt(dx * dx + dy * dy);
        break;
    }
    default:
        break;
    }
    if (!entity && !searchlight && !pickup && !isAirstrip)
        return;

    static uint8 dont_display;
    if (isAirstrip) {
        // Runway light chase along the strip (statics in original).
        static int16 offset_pos = static_cast<int16>(
            -airstrip_table[airstrip_location].length);
        static int16 old_offset_pos = offset_pos;
        static uint32 RunwayLightCounter;
        if (airstripDist >= 500.0f) {
            dont_display = 0;
            // quirk: position left as the trace position here; the
            // original leaves it uninitialised on this path.
        } else {
            float headingRad = airstrip_table[airstrip_location].headingDeg *
                               3.1415927410125732f / 180.0f;
            position.x += std::cos(headingRad) * offset_pos;
            position.y -= std::sin(headingRad) * offset_pos;
            CVector2D in(position.x, position.y);
            CVector2D radar;
            TransformRealWorldPointToRadarSpace(radar, in);
            float radarDist =
                std::sqrt(radar.x * radar.x + radar.y * radar.y);
            uint32 now = CTimer::m_snTimeInMillisecondsPauseMode;
            if (!(radarDist < 0.9f && now - RunwayLightCounter < 4)) {
                int16 newOffset = static_cast<int16>(offset_pos + 100);
                if (airstrip_table[airstrip_location].length < newOffset)
                    newOffset = static_cast<int16>(
                        -airstrip_table[airstrip_location].length);
                offset_pos = newOffset;
                if (old_offset_pos == static_cast<uint16>(newOffset))
                    dont_display = 0;
                if (radarDist < 0.9f) {
                    old_offset_pos = newOffset;
                    dont_display = 1;
                }
                RunwayLightCounter = now;
            }
        }
    } else if (entity) {
        position = EntityPosition(entity);
        if ((entity[0x5A] & 7) == 3) {
            uint8* entryExit = *reinterpret_cast<uint8**>(entity + 0x970);
            if (entryExit)
                reinterpret_cast<CEntryExit*>(entryExit)
                    ->GetPositionRelativeToOutsideWorld(position);
        }
    } else if (searchlight) {
        position = *reinterpret_cast<CVector*>(searchlight + 0x14);
    } else if (pickup) {
        int16* p = reinterpret_cast<int16*>(pickup + 0x14);
        position = CVector(p[0] * 0.125f, p[1] * 0.125f, p[2] * 0.125f);
    }

    uint32 colour = TraceColour(t.nColour, Bright(t), Friendly(t));
    MaybeShowMarker(t, colour);
    position = AdjustedPosition(t, position);
    if ((DisplayFlag(t) & 2) == 0)
        return;

    CVector2D in(position.x, position.y);
    CVector2D radar;
    TransformRealWorldPointToRadarSpace(radar, in);
    float dist = LimitRadarPoint(radar);
    CVector2D screen(0.0f, 0.0f); // original: stale if widget null
    TransformRadarPointToScreenSpace(screen, radar);
    if (ShortRange(t) && !MenuMode() && dist > 1.0f)
        return;

    // Zoomed-in object blips get a rotating arrow / level trace.
    if (CTheScripts::RadarZoomValue != 0 &&
        !FindPlayerVehicle(-1, false) && type == BLIPTYPE_OBJECT &&
        entity) {
        if (bDrawBlip)
            return;
        if (!BlipRemain(t) && dist > 1.0f)
            return;
        float heading = 0.0f;
        uint8* matrix = *reinterpret_cast<uint8**>(entity + 0x18);
        if (matrix) {
            float* m = reinterpret_cast<float*>(matrix);
            heading = std::atan2(-m[4], m[5]);
        } else {
            heading = *reinterpret_cast<float*>(entity + 0x14);
        }
        CVector centre = FindPlayerCentreOfWorldForMap(0);
        uint8 height = HeightCode(centre.z, position.z);
        if (height != 2) {
            if (!CTheScripts::RadarShowBlipOnAllLevels)
                return;
            DrawTargetCircle(screen.x, screen.y, size);
            ShowRadarTraceWithHeight(
                screen.x, screen.y, static_cast<uint32>(t.nBlipScale),
                static_cast<uint8>(colour >> 24),
                static_cast<uint8>(colour >> 16),
                static_cast<uint8>(colour >> 8),
                static_cast<uint8>(colour), height);
            return;
        }
        DrawRotatingRadarSprite(&RadarBlipSprites[2], screen.x, screen.y,
                                heading - gTransformHeading, 1.0f,
                                CRGBA(static_cast<uint8>(colour >> 24),
                                      static_cast<uint8>(colour >> 16),
                                      static_cast<uint8>(colour >> 8),
                                      static_cast<uint8>(alpha)));
        return;
    }

    if (bDrawBlip) {
        if (t.nBlipSprite == 0)
            return;
        if (MenuMode() && !HasThisBlipBeenRevealed(index))
            return;
        DrawRadarSprite(static_cast<uint8>(t.nBlipSprite), screen.x,
                        screen.y, alpha);
        return;
    }
    if (t.nBlipSprite != 0)
        return;

    if (searchlight) {
        float radarDist = std::sqrt(radar.x * radar.x + radar.y * radar.y);
        uint8* w = RadarWidget();
        if (radarDist > 0.9f || MenuMode() || !w)
            return;
        float radius = std::fabs(WidgetF(w, 0x34) - WidgetF(w, 0x2C)) /
                       m_radarRange *
                       *reinterpret_cast<float*>(searchlight + 0x20) *
                       0.6f;
        CSprite2d::DrawCircleAtNearClip(screen, radius,
                                        CRGBA(0, 0, 0, 150), 15);
        // quirk: second radius shrinks by RsWidth/640.
        radius += static_cast<float>(RsWidth()) / -640.0f;
        CSprite2d::DrawCircleAtNearClip(screen, radius,
                                        CRGBA(220, 220, 220, 200), 15);
        return;
    }

    if (!isAirstrip) {
        CVector centre = FindPlayerCentreOfWorldForMap(0);
        uint8 height = HeightCode(centre.z, position.z);
        DrawTargetCircle(screen.x, screen.y, size);
        ShowRadarTraceWithHeight(
            screen.x, screen.y, static_cast<uint32>(t.nBlipScale),
            static_cast<uint8>(colour >> 24),
            static_cast<uint8>(colour >> 16),
            static_cast<uint8>(colour >> 8),
            static_cast<uint8>(colour), height);
        if (MenuMode())
            AddBlipToLegendList(1, index);
        return;
    }

    // Airstrip runway sprites.
    float radarDist = std::sqrt(radar.x * radar.x + radar.y * radar.y);
    if (!MenuMode() && airstripDist < 500.0f && radarDist < 0.9f)
        DrawRotatingRadarSprite(&RadarBlipSprites[56], screen.x, screen.y,
                                0.0f, 1.0f,
                                CRGBA(255, 255, 255,
                                      static_cast<uint8>(alpha)));
    // Re-transform the (possibly offset) trace position.
    CVector2D in2(t.position.x, t.position.y);
    CVector2D radar2;
    TransformRealWorldPointToRadarSpace(radar2, in2);
    LimitRadarPoint(radar2);
    CVector2D screen2(0.0f, 0.0f);
    TransformRadarPointToScreenSpace(screen2, radar2);
    if (dont_display)
        return;
    float headingDeg = airstrip_table[airstrip_location].headingDeg;
    float angle;
    if (MenuMode()) {
        float deg = airstrip_location == 1 ? headingDeg : headingDeg - 90.0f;
        angle = deg * 3.1415927410125732f / 180.0f;
    } else {
        angle = (headingDeg - 90.0f) * -3.1415927410125732f / 180.0f -
                gTransformHeading;
    }
    DrawRotatingRadarSprite(&RadarBlipSprites[57], screen2.x, screen2.y,
                            angle, 2.0f,
                            CRGBA(255, 255, 255,
                                  static_cast<uint8>(alpha)));
    if (MenuMode()) {
        for (int32 i = 0; i < 250; i++)
            if (MapLegendList[i] == 57)
                return;
        MapLegendList[MapLegendCounter++] = 57;
    }
}

// ------------------------------------------------------------------
// DrawBlips: north sprite, two passes by priority, waypoint, arrows
// ------------------------------------------------------------------

void CRadar::DrawBlips(float size) {
    int32 alpha = WidgetAlpha();
    SetupAirstripBlips();
    static const int32 states[][2] = {{8, 0}, {6, 0}, {12, 1},
                                      {10, 5}, {11, 6}, {14, 0}};
    for (auto& s : states)
        RwRenderStateSet(s[0], reinterpret_cast<void*>(
                                   static_cast<intptr_t>(s[1])));

    // North sprite (id 4); not drawn in menu mode (quirk: position
    // still computed from zeroed menu terms there).
    if (!MenuMode()) {
        CVector2D in(vec2DRadarOrigin.x,
                     vec2DRadarOrigin.y + m_radarRange * 1.4142135381698608f);
        CVector2D radar;
        TransformRealWorldPointToRadarSpace(radar, in);
        LimitRadarPoint(radar);
        CVector2D screen(0.0f, 0.0f); // original: stale if widget null
        TransformRadarPointToScreenSpace(screen, radar);
        DrawRadarSprite(4, screen.x, screen.y, static_cast<uint8>(alpha));
    }

    // Coord-sprite priority table, index sprite-8 (TERAMATI).
    static const uint8 spritePriority[39] = {
        1, 0, 0, 0, 1, 1, 0, 1, 1, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 0,
        1, 0, 0, 0, 0, 1, 1, 0, 0, 1, 1, 0, 1, 0, 1, 1, 0, 0, 1};

    for (int32 pass = 0; pass < 2; pass++) {
        uint8 bDrawBlip = pass == 0 ? 1 : 0;
        for (int32 priority = 1; priority <= 3; priority++) {
            for (int32 i = 0; i < 250; i++) {
                sRadarTrace const& t = ms_RadarTrace[i];
                if (!Tracking(t))
                    continue;
                int32 type = BlipType(t);
                if (type > 8 || type == BLIPTYPE_UNUSED)
                    continue;
                if (!AreaAllowsAll() &&
                    !SpriteAllowedOutside(t.nBlipSprite) &&
                    (type == BLIPTYPE_CAR || type == BLIPTYPE_CHAR ||
                     type == BLIPTYPE_OBJECT || type == BLIPTYPE_PICKUP ||
                     type == BLIPTYPE_COORDS || type == BLIPTYPE_CONTACT))
                    continue;
                switch (type) {
                case BLIPTYPE_CAR:
                case BLIPTYPE_CHAR:
                case BLIPTYPE_OBJECT:
                case BLIPTYPE_PICKUP:
                    if (priority == 3)
                        DrawEntityBlip(i, bDrawBlip, alpha, size);
                    break;
                case BLIPTYPE_COORDS:
                case BLIPTYPE_CONTACT: {
                    if (t.nBlipSprite == 41)
                        break; // waypoint handled separately
                    int32 sprite = t.nBlipSprite;
                    bool wanted;
                    if (sprite >= 8 && sprite <= 46)
                        wanted = spritePriority[sprite - 8] ==
                                 (priority == 3);
                    else
                        wanted = priority == 3;
                    if (wanted)
                        DrawCoordBlip(i, bDrawBlip, alpha, size);
                    break;
                }
                case BLIPTYPE_SEARCHLIGHT:
                case BLIPTYPE_AIRSTRIP:
                    if (priority != 3)
                        break;
                    if (CTheScripts::bPlayerIsOffTheMap && MenuMode())
                        break;
                    DrawEntityBlip(i, bDrawBlip, alpha, size);
                    break;
                default:
                    break;
                }
            }
        }
        // Waypoint (sprite 41, coords, tracking, blip display).
        for (int32 i = 0; i < 250; i++) {
            sRadarTrace const& t = ms_RadarTrace[i];
            if ((Flags(t) & 0x3802) != 0x1002 || t.nBlipSprite != 41)
                continue;
            if (CGame::currArea == 0) {
                FindPlayerPed(-1); // quirk: result discarded
                DrawCoordBlip(i, bDrawBlip, alpha, size);
            } else if (MenuField24() != 0 || MenuPtr30() != nullptr) {
                DrawCoordBlip(i, bDrawBlip, alpha, size);
            }
        }
    }

    if (MenuMode()) {
        CVector centre = FindPlayerCentreOfWorldForMap(0);
        CVector2D in(centre.x, centre.y);
        CVector2D radar;
        TransformRealWorldPointToRadarSpace(radar, in);
        CVector2D screen;
        TransformRadarPointToScreenSpace(screen, radar);
        DrawYouAreHereSprite(screen.x, screen.y);
        return;
    }
    // Player arrows (players 0 and 1).
    for (int32 player = 0; player < 2; player++) {
        uint8* ped = *reinterpret_cast<uint8**>(
            CWorld::Players + player * 0x1D8);
        if (!ped)
            continue;
        uint8* vehicle =
            static_cast<uint8*>(FindPlayerVehicle(player, false));
        if (vehicle &&
            *reinterpret_cast<int32*>(vehicle + 0x738) == 4 &&
            *reinterpret_cast<uint16*>(vehicle + 0x32) != 0x21B)
            continue;
        // quirk: centre always player 0's, even for player 1.
        CVector centre = FindPlayerCentreOfWorldForMap(0);
        CVector2D in(centre.x, centre.y);
        CVector2D radar;
        TransformRealWorldPointToRadarSpace(radar, in);
        LimitRadarPoint(radar);
        CVector2D screen(0.0f, 0.0f);
        TransformRadarPointToScreenSpace(screen, radar);
        float heading = FindPlayerHeading(player);
        bool hidden = reinterpret_cast<CPlayerPed*>(ped)->IsHidden() != 0;
        CRGBA colour = hidden ? CRGBA(50, 50, 80, static_cast<uint8>(alpha))
                              : CRGBA(255, 255, 255,
                                      static_cast<uint8>(alpha));
        uint8* cam = TheCamera + TheCamera[0x5F] * 0x228;
        uint16 mode = *reinterpret_cast<uint16*>(cam + 0x186);
        float angle = mode == 1
                          ? heading + 3.1415927410125732f
                          : heading - (gTransformHeading +
                                       3.1415927410125732f);
        DrawRotatingRadarSprite(&RadarBlipSprites[2], screen.x, screen.y,
                                angle, size, colour);
    }
}

// ------------------------------------------------------------------
// 3D markers
// ------------------------------------------------------------------

void CRadar::Draw3dMarkers() {
    for (int32 i = 0; i < 250; i++) {
        sRadarTrace& t = ms_RadarTrace[i];
        if (!Tracking(t))
            continue;
        int32 type = BlipType(t);
        if (type < 1 || type > 7)
            continue;
        uint32 colour = TraceColour(t.nColour, Bright(t), Friendly(t));
        uint64 id = static_cast<uint32>(i | (t.ReferenceIndex << 16));
        uint8 r = static_cast<uint8>(colour >> 24);
        uint8 g = static_cast<uint8>(colour >> 16);
        uint8 b = static_cast<uint8>(colour >> 8);
        bool markerDisplay = (DisplayFlag(t) & 1) != 0;
        switch (type) {
        case BLIPTYPE_CAR: {
            if (!markerDisplay)
                break;
            uint8* entity =
                PoolSlot(CPools::ms_pVehiclePool, t.PoolIndex, 0xC68, true);
            // quirk: GetColModel called even when entity is null.
            void* colModel =
                &reinterpret_cast<CEntity*>(entity)->GetColModel();
            CVector position = entity ? EntityPosition(entity) : CVector();
            float bound = *reinterpret_cast<float*>(
                static_cast<uint8*>(colModel) + 0x14);
            uint16 model = entity
                               ? *reinterpret_cast<uint16*>(entity + 0x32)
                               : 0;
            position.z += bound * (model == 0x229 ? 0.6f : 1.2f) + 2.0f;
            C3dMarkers::PlaceMarkerCone(id, position, 2.0f, r, g, b, 255,
                                        0x400, 0.2f, 5, 1);
            break;
        }
        case BLIPTYPE_CHAR: {
            if (!markerDisplay)
                break;
            uint8* entity =
                PoolSlot(CPools::ms_pPedPool, t.PoolIndex, 0x9C8, true);
            if (entity && (entity[0x585] & 1))
                entity = *reinterpret_cast<uint8**>(entity + 0x708);
            if (!entity)
                break;
            CVector position = EntityPosition(entity);
            position.z += 2.7f;
            C3dMarkers::PlaceMarkerCone(id, position, 1.2f, r, g, b, 255,
                                        0x400, 0.2f, 5, 1);
            break;
        }
        case BLIPTYPE_OBJECT:
        case BLIPTYPE_PICKUP: {
            if (!markerDisplay)
                break;
            CVector position(0.0f, 0.0f, 0.0f);
            float bound = 2.0f;
            if (type == BLIPTYPE_OBJECT) {
                // quirk: object pool slot without handle validation.
                uint8* entity = PoolSlot(CPools::ms_pObjectPool,
                                         t.PoolIndex, 0x220, false);
                position = EntityPosition(entity);
                uint16 model =
                    *reinterpret_cast<uint16*>(entity + 0x32);
                uint8* info = static_cast<uint8*>(
                    CModelInfo::ms_modelInfoPtrs[model]);
                uint8* colModel =
                    *reinterpret_cast<uint8**>(info + 0x30);
                bound = *reinterpret_cast<float*>(colModel + 0x14);
            } else {
                int32 actual = CPickups::GetActualPickupIndex(t.PoolIndex);
                if (actual >= 0) {
                    int16* p = reinterpret_cast<int16*>(
                        CPickups::aPickUps + actual * 0x24 + 0x14);
                    position = CVector(p[0] * 0.125f, p[1] * 0.125f,
                                       p[2] * 0.125f);
                }
            }
            float extra = 1.0f;
            if (CGame::currArea != 0) {
                extra = 0.8f;
            } else {
                uint8* ped = static_cast<uint8*>(FindPlayerPed(-1));
                if (ped && ped[0x4B] != 0)
                    extra = 0.8f;
            }
            position.z += bound + extra + 0.8f;
            C3dMarkers::PlaceMarkerCone(id, position, 0.8f, r, g, b, 255,
                                        0x400, 0.2f, 5, 1);
            break;
        }
        case BLIPTYPE_CONTACT: {
            if (CTheScripts::IsPlayerOnAMission())
                break;
            if (!markerDisplay)
                break;
            uint8* ped = static_cast<uint8*>(FindPlayerPed(-1));
            if (!ped)
                break;
            bool inInterior = ped[0x4B] != 0;
            bool place = (t.pEntryExit && inInterior) ||
                         (!t.pEntryExit && !inInterior);
            if (!place)
                break;
            uint32 mission = C3dMarkers::COLMISSIONMARKER;
            CVector position = t.position;
            C3dMarkers::PlaceMarkerSet(
                id, 1, position, 2.0f,
                static_cast<uint8>(mission >> 24),
                static_cast<uint8>(mission >> 16),
                static_cast<uint8>(mission >> 8), 228, 0x800, 0.2f, 0);
            break;
        }
        default:
            break;
        }
    }
}

// ------------------------------------------------------------------
// Map sections / streaming / clipping helpers
// ------------------------------------------------------------------

void CRadar::SetupRadarRect(int32 x, int32 y) {
    m_radarRect.left = static_cast<float>(x * 500 - 3500);
    m_radarRect.top = static_cast<float>((11 - y) * 500 - 2000);
    m_radarRect.right = static_cast<float>(x * 500 - 2000);
    m_radarRect.bottom = static_cast<float>((11 - y) * 500 - 3500);
}

bool ClipRadarTileCoords(int32& x, int32& y) {
    bool clipped = false;
    if (x < 0) {
        x = 0;
        clipped = true;
    } else if (x >= 12) {
        x = 11;
        clipped = true;
    }
    if (y < 0) {
        y = 0;
        clipped = true;
    } else if (y >= 12) {
        y = 11;
        clipped = true;
    }
    return clipped;
}

namespace {
void LoadSectionTexture(int32 index) {
    TextureDatabaseRuntime* database =
        TextureDatabaseRuntime::GetDatabase("gta3");
    TextureDatabaseRuntime::Register(database);
    char name[32];
    std::snprintf(name, sizeof(name), "radar%02d.target", index);
    RwTexture* texture =
        TextureDatabaseRuntime::GetTexture(name);
    gRadarTextures[index] = texture;
    // refcount at +0x64, incremented without null check (quirk).
    (*reinterpret_cast<int32*>(reinterpret_cast<uint8*>(texture) +
                               0x64))++;
}
} // namespace

void CRadar::RequestMapSection(int32 x, int32 y) {
    if (static_cast<uint32>(x) > 11 || static_cast<uint32>(y) > 11)
        return;
    int32 index = y * 12 + x;
    if (gRadarTextures[index])
        return;
    LoadSectionTexture(index);
}

void CRadar::RemoveMapSection(int32 x, int32 y) {
    if (static_cast<uint32>(x) > 11 || static_cast<uint32>(y) > 11)
        return;
    int32 index = y * 12 + x;
    if (gRadarTextures[index]) {
        RwTextureDestroy(gRadarTextures[index]);
        gRadarTextures[index] = nullptr;
    }
}

void CRadar::StreamRadarSections(int32 x, int32 y) {
    for (int32 col = 0; col < 12; col++) {
        for (int32 row = 0; row < 12; row++) {
            int32 index = col + row * 12;
            bool inside = col >= x - 1 && col <= x + 1 && row >= y - 1 &&
                          row <= y + 1;
            if (inside && !gRadarTextures[index])
                LoadSectionTexture(index);
            else if (!inside && gRadarTextures[index]) {
                RwTextureDestroy(gRadarTextures[index]);
                gRadarTextures[index] = nullptr;
            }
        }
    }
}

void CRadar::StreamRadarSections(CVector const& position) {
    if (CStreaming::ms_disableStreaming)
        return;
    int32 x = static_cast<int32>(
        std::floor((position.x + 3000.0f) / 500.0f));
    int32 y = static_cast<int32>(
        std::ceil(11.0f - (position.y + 3000.0f) / 500.0f));
    StreamRadarSections(x, y);
}

bool IsPointInsideRadar(CVector2D const& point) {
    return point.x >= -1.0f && point.x <= 1.0f && point.y >= -1.0f &&
           point.y <= 1.0f;
}

// GetTextureCorners (0x5284CC): sole definition in
// Core/MiscFree4.cpp (ledger attribution, batch30 dedupe).
// The copy that used to be here computed x * 500 - 3000 in
// signed int32 (overflow UB); the original mul/sub w-regs at
// 0x5284D4-0x5284F4 wrap 32-bit then scvtf, which the
// MiscFree4 unsigned spelling reproduces bit-exactly.
// Declaration stays in Radar.h for the caller below.

int32 LineRadarBoxCollision(CVector2D& out, CVector2D const& a,
                            CVector2D const& b) {
    // Edges in original order: x=-1 (3), x=1 (1), y=-1 (0), y=1 (2).
    // The nearest hit wins (TERAMATI disasm: the t bound starts at
    // 1 and is replaced by each accepted hit's t; only t > bound is
    // rejected, so an equal-t later edge still overwrites).
    int32 code = -1;
    float bestT = 1.0f;
    struct Edge {
        float value;
        bool vertical;
        int32 code;
    };
    static const Edge edges[4] = {{-1.0f, true, 3},
                                  {1.0f, true, 1},
                                  {-1.0f, false, 0},
                                  {1.0f, false, 2}};
    for (auto const& e : edges) {
        float av = e.vertical ? a.x : a.y;
        float bv = e.vertical ? b.x : b.y;
        float da = e.value - av;
        float db = e.value - bv;
        if (da * db >= 0.0f)
            continue;
        float t = da / (da - db);
        if (t > bestT)
            continue;
        // fmadd in the original (TERAMATI 0x52855C).
        float other = e.vertical
                          ? std::fma(t, b.y - a.y, a.y)
                          : std::fma(t, b.x - a.x, a.x);
        // Negated lower bound: NaN other is skipped, matching the
        // original's fcmp/b.lt (TERAMATI).
        if (other > 1.0f || !(other >= -1.0f))
            continue;
        out = e.vertical ? CVector2D(e.value, other)
                         : CVector2D(other, e.value);
        code = e.code;
        bestT = t;
    }
    return code;
}

int32 CRadar::ClipRadarPoly(CVector2D* out, CVector2D const* in) {
    static const CVector2D corners[4] = {{1.0f, -1.0f},
                                         {1.0f, 1.0f},
                                         {-1.0f, 1.0f},
                                         {-1.0f, -1.0f}};
    bool inside[4];
    for (int32 i = 0; i < 4; i++)
        inside[i] = IsPointInsideRadar(in[i]);
    int32 count = 0;
    int32 lastEdge = -1;
    for (int32 i = 0; i < 4; i++) {
        if (inside[i]) {
            out[count++] = in[i];
            continue;
        }
        int32 prev = (i + 3) & 3;
        int32 next = (i + 1) & 3;
        int32 e1 = LineRadarBoxCollision(out[count], in[i], in[prev]);
        if (e1 != -1) {
            count++;
            // TERAMATI 0x528864: lastEdge = e1 even when e2
            // then misses (csel before the e2 call).
            lastEdge = e1;
        }
        int32 e2 = LineRadarBoxCollision(out[count], in[i], in[next]);
        if (e2 == -1)
            continue;
        if (e1 != -1) {
            count++;
            lastEdge = e1;
            continue;
        }
        if (lastEdge == -1) {
            for (int32 k = 3; k >= i; k--) {
                CVector2D tmp;
                int32 e = LineRadarBoxCollision(
                    tmp, in[k], in[k == 0 ? 3 : k - 1]);
                if (e != -1) {
                    lastEdge = e;
                    break;
                }
            }
        }
        CVector2D point = out[count];
        if (lastEdge != e2) {
            int32 e = lastEdge;
            do {
                out[count++] = corners[e];
                e = (e + 1) & 3;
            } while (e != e2);
        }
        out[count++] = point;
    }
    if (count == 0) {
        // Quad may still cover the whole box: both diagonals must
        // straddle the origin (TERAMATI sign tests).
        float m = (in[0].y - in[1].y) / (in[0].x - in[1].x);
        float a = in[0].x * m - in[0].y;
        float b = m * in[3].x - in[3].y;
        if (a * b < 0.0f) {
            float m2 = (in[0].y - in[3].y) / (in[0].x - in[3].x);
            float c = in[0].x * m2 - in[0].y;
            float d = in[1].x * m2 - in[1].y;
            if (c * d < 0.0f) {
                for (int32 i = 0; i < 4; i++)
                    out[i] = corners[i];
                return 4;
            }
        }
        return 0;
    }
    return count;
}

// ------------------------------------------------------------------
// Section / area / gang overlay / mask drawing
// ------------------------------------------------------------------

namespace {
// World quad corners -> radar space with reciprocal range (inlined
// in DrawRadarSection / DrawAreaOnRadar).
void WorldQuadToRadar(CVector2D* out, CVector2D const* in) {
    float invRange = 1.0f / CRadar::m_radarRange;
    for (int32 i = 0; i < 4; i++) {
        float dx = (in[i].x - CRadar::vec2DRadarOrigin.x) * invRange;
        float dy = (in[i].y - CRadar::vec2DRadarOrigin.y) * invRange;
        out[i].x = gTransformCos * dx + gTransformSin * dy;
        out[i].y = gTransformCos * dy - gTransformSin * dx;
    }
}
void RenderFan(int32 count) {
    if (count >= 3)
        RwIm2DRenderIndexedPrimitive_BUGFIX(3, maVertices, 8, fanIndices,
                                           (count - 2) * 3);
}
} // namespace

void CRadar::DrawRadarSection(int32 x, int32 y, int32 alpha) {
    bool outOfBounds = static_cast<uint32>(x) > 11 ||
                       static_cast<uint32>(y) > 11;
    RwTexture* texture = nullptr;
    if (!outOfBounds && !CTheScripts::bPlayerIsOffTheMap) {
        texture = gRadarTextures[y * 12 + x];
        if (!texture)
            return;
        outOfBounds = false;
    }
    CVector2D corners[4];
    GetTextureCorners(x, y, corners);
    CVector2D radar[4];
    WorldQuadToRadar(radar, corners);
    CVector2D clipped[8];
    int32 count = ClipRadarPoly(clipped, radar);
    if (count == 0)
        return;
    float screen[16] = {};
    float uv[16] = {};
    for (int32 i = 0; i < count; i++) {
        CVector2D world;
        TransformRadarPointToRealWorldSpace(world, clipped[i]);
        CVector2D tex;
        TransformRealWorldToTexCoordSpace(tex, world, x, y);
        uv[i * 2] = tex.x;
        uv[i * 2 + 1] = tex.y;
        CVector2D point(0.0f, 0.0f); // original: stale if widget null
        TransformRadarPointToScreenSpace(point, clipped[i]);
        screen[i * 2] = point.x;
        screen[i * 2 + 1] = point.y;
    }
    CRGBA colour;
    if (outOfBounds) {
        RwRenderStateSet(1, nullptr);
        colour = CRGBA(0x6F, 0x89, 0xAA, static_cast<uint8>(alpha));
    } else if (CTheScripts::bPlayerIsOffTheMap) {
        RwRenderStateSet(1, nullptr);
        colour = CRGBA(0xCC, 0xCC, 0xCC, static_cast<uint8>(alpha));
    } else {
        RwRenderStateSet(1, *reinterpret_cast<void**>(texture));
        colour = CRGBA(255, 255, 255, static_cast<uint8>(alpha));
    }
    CSprite2d::SetVertices(count, screen, uv, colour);
    RenderFan(count);
}

void CRadar::DrawRadarSectionMap(int32 x, int32 y, CRect rect, float alpha) {
    if (static_cast<uint32>(x) > 11 || static_cast<uint32>(y) > 11)
        return;
    RwTexture* texture = gRadarTextures[y * 12 + x];
    if (!texture)
        return;
    RwRenderStateSet(12, reinterpret_cast<void*>(static_cast<intptr_t>(1)));
    RwRenderStateSet(1, *reinterpret_cast<void**>(texture));
    uint8 a = static_cast<uint8>(static_cast<int32>(alpha * 255.0f));
    CRGBA c1(255, 255, 255, a), c2(255, 255, 255, a), c3(255, 255, 255, a),
        c4(255, 255, 255, a);
    CSprite2d::SetVertices(rect, c1, c2, c3, c4);
    RwIm2DRenderPrimitive_BUGFIX(4, maVertices, 4);
}

void CRadar::DrawAreaOnRadar(CRect const& rect, CRGBA const& colour,
                             bool flag) {
    if (!flag) {
        if (rect.left > m_radarRect.right ||
            rect.right < m_radarRect.left ||
            rect.bottom > m_radarRect.top ||
            rect.top < m_radarRect.bottom)
            return;
    }
    CVector2D corners[4] = {{rect.left, rect.bottom},
                            {rect.right, rect.bottom},
                            {rect.right, rect.top},
                            {rect.left, rect.top}};
    CVector2D radar[4];
    WorldQuadToRadar(radar, corners);
    CVector2D clipped[8];
    int32 count = ClipRadarPoly(clipped, radar);
    if (count == 0)
        return;
    float screen[16] = {};
    float uv[16] = {}; // original: uninitialised, scaled in menu mode
    float menuScaleFactor = static_cast<float>(RsHeight()) / 448.0f;
    for (int32 i = 0; i < count; i++) {
        CVector2D point(0.0f, 0.0f);
        TransformRadarPointToScreenSpace(point, clipped[i]);
        screen[i * 2] = point.x;
        screen[i * 2 + 1] = point.y;
        if (MenuMode()) {
            screen[i * 2] *= menuScaleFactor;
            screen[i * 2 + 1] *= menuScaleFactor;
            uv[i * 2] *= menuScaleFactor;
            uv[i * 2 + 1] *= menuScaleFactor;
        }
    }
    RwRenderStateSet(12, reinterpret_cast<void*>(static_cast<intptr_t>(1)));
    RwRenderStateSet(1, nullptr);
    CSprite2d::SetVertices(count, screen, uv, colour);
    RenderFan(count);
}

void CRadar::DrawRadarGangOverlay(bool flag) {
    static CRect rect(1000000.0f, -1000000.0f, -1000000.0f, 1000000.0f);
    if (!CGangWars::bGangWarsActive)
        return;
    if (MenuField24() == 0 && MenuPtr30() == nullptr) {
        uint8* w = RadarWidget();
        if (w && w[0x58] == 0)
            return;
    }
    if (CTheZones::TotalNumberOfNavigationZones == 0)
        return;
    for (int32 i = 0; i < CTheZones::TotalNumberOfNavigationZones; i++) {
        uint8* zone = CTheZones::NavigationZoneArray + i * 0x20;
        uint16 infoIndex = *reinterpret_cast<uint16*>(zone + 0x1C);
        if (infoIndex == 0)
            continue;
        uint8* info = CTheZones::ZoneInfoArray + infoIndex * 17;
        if ((info[0xF] & 0x60) == 0)
            continue;
        if (!CGangWars::CanPlayerStartAGangWarHere(
                reinterpret_cast<CZoneInfo*>(info)))
            continue;
        int16* z = reinterpret_cast<int16*>(zone);
        rect.left = static_cast<float>(z[0x10 / 2]);
        rect.top = static_cast<float>(z[0x18 / 2]);
        rect.right = static_cast<float>(z[0x16 / 2]);
        rect.bottom = static_cast<float>(z[0x12 / 2]);
        int32 gangType = (info[0xF] >> 5) & 3;
        if (gangType == 1) {
            CRGBA colour(info[0xB], info[0xC], info[0xD], info[0xE]);
            DrawAreaOnRadar(rect, colour, flag);
        } else if (gangType == 2) {
            uint32 time = MenuMode()
                              ? CTimer::m_snTimeInMillisecondsPauseMode
                              : CTimer::m_snTimeInMilliseconds;
            float pulse =
                std::sin(static_cast<float>(time & 0x3FF) *
                         0.006135923322290182f) *
                    0.5f +
                0.5f;
            uint8 a = static_cast<uint8>(
                static_cast<int32>(pulse * info[0xE]));
            CRGBA colour(info[0xB], info[0xC], info[0xD], a);
            DrawAreaOnRadar(rect, colour, flag);
        }
    }
}

void CRadar::DrawRadarMask() {
    static const CVector2D corners[4] = {{-1.0f, 1.0f},
                                         {1.0f, 1.0f},
                                         {1.0f, -1.0f},
                                         {-1.0f, -1.0f}};
    static const int32 states[][2] = {{1, 0},  {10, 5}, {11, 6}, {14, 0},
                                      {9, 2},  {7, 1},  {6, 0},  {8, 1},
                                      {12, 1}, {29, 8}};
    for (auto& s : states)
        RwRenderStateSet(s[0], reinterpret_cast<void*>(
                                   static_cast<intptr_t>(s[1])));
    float screen[16] = {};
    for (int32 i = 0; i < 4; i++) {
        CVector2D point(0.0f, 0.0f);
        TransformRadarPointToScreenSpace(point, corners[i]);
        screen[i * 2] = point.x;
        screen[i * 2 + 1] = point.y;
    }
    CSprite2d::SetMaskVertices(4, screen, RwIm2DGetFarScreenZ());
    RwIm2DRenderIndexedPrimitive_BUGFIX(3, maVertices, 4, fanIndices, 6);
    for (int32 i = 0; i < 4; i++) {
        CVector2D centre(0.0f, 0.0f);
        TransformRadarPointToScreenSpace(centre, corners[i]);
        float verts[16] = {};
        verts[0] = centre.x;
        verts[1] = centre.y;
        for (int32 k = 0; k < 7; k++) {
            float angle = static_cast<float>(k) * 1.5707963705062866f / 6.0f;
            CVector2D in(std::cos(angle) * corners[i].x,
                         std::sin(angle) * corners[i].y);
            CVector2D point(0.0f, 0.0f);
            TransformRadarPointToScreenSpace(point, in);
            verts[(k + 1) * 2] = point.x;
            verts[(k + 1) * 2 + 1] = point.y;
        }
        CSprite2d::SetMaskVertices(8, verts, CSprite2d::NearScreenZ);
        RwIm2DRenderIndexedPrimitive_BUGFIX(3, maVertices, 8, fanIndices,
                                           18);
    }
    RwRenderStateSet(29, reinterpret_cast<void*>(static_cast<intptr_t>(5)));
}

// ------------------------------------------------------------------
// Save / Load (SaveLoad/savegame_overlay.cpp)
// ------------------------------------------------------------------

void CopyToRadarTraceSerialize(sRadarTraceSerialize* out, sRadarTrace& in) {
    out->nColour = in.nColour;
    out->PoolIndex = in.PoolIndex;
    out->position = in.position;
    out->ReferenceIndex = in.ReferenceIndex;
    out->fBlipMarkerScale = in.fBlipMarkerScale;
    out->nBlipScale = in.nBlipScale;
    out->pEntryExit =
        static_cast<int32>(reinterpret_cast<intptr_t>(in.pEntryExit));
    out->nBlipSprite = in.nBlipSprite;
    uint16 flags = static_cast<uint16>(
        (out->flagBytes[0] | (out->flagBytes[1] << 8)) & 0xC000);
    flags = static_cast<uint16>(flags | (Flags(in) & 0x3FFF));
    out->flagBytes[0] = static_cast<uint8>(flags);
    out->flagBytes[1] = static_cast<uint8>(flags >> 8);
}

void CopyFromRadarTraceSerialize(sRadarTrace* out,
                                 sRadarTraceSerialize& in) {
    out->nColour = in.nColour;
    out->PoolIndex = in.PoolIndex;
    out->position = in.position;
    out->ReferenceIndex = in.ReferenceIndex;
    out->fBlipMarkerScale = in.fBlipMarkerScale;
    out->nBlipScale = in.nBlipScale;
    out->pEntryExit = reinterpret_cast<CEntryExit*>(
        static_cast<intptr_t>(in.pEntryExit));
    out->nBlipSprite = in.nBlipSprite;
    uint16 inFlags = static_cast<uint16>(in.flagBytes[0] |
                                         (in.flagBytes[1] << 8));
    SetFlags(*out, static_cast<uint16>((Flags(*out) & 0xC000) |
                                       (inFlags & 0x3FFF)));
}

namespace {
// Entry-exit pool: {base +0, flags +8, size +0x10}, stride 0x40.
struct EntryExitPool {
    uint8* base;
    int8* flags;
    int32 size;
};
EntryExitPool* EntryExitPoolPtr() {
    return static_cast<EntryExitPool*>(CEntryExitManager::mp_poolEntryExits);
}
} // namespace

bool CRadar::Save() {
    // quirk: flag bits 14-15 of each record come from the previous
    // trace's flags (register carry-over); the first record's are
    // uninitialised in the original, zero here.
    uint16 prevFlags = 0;
    for (int32 i = 0; i < 250; i++) {
        sRadarTrace& t = ms_RadarTrace[i];
        CEntryExit* savedEntryExit = t.pEntryExit;
        bool restoreEntryExit = false;
        if (t.pEntryExit) {
            EntryExitPool* pool = EntryExitPoolPtr();
            int64 offset = reinterpret_cast<uint8*>(t.pEntryExit) -
                           pool->base;
            int64 index = offset >> 6;
            if (index >= 0 && index < pool->size &&
                pool->flags[index] >= 0) {
                savedEntryExit = reinterpret_cast<CEntryExit*>(
                    static_cast<intptr_t>(index + 1));
                t.pEntryExit = savedEntryExit;
                restoreEntryExit = true;
            } else {
                savedEntryExit = t.pEntryExit;
            }
        }
        bool hideTracking = false;
        if (!IsMissionSave && BlipType(t) != BLIPTYPE_COORDS &&
            Tracking(t)) {
            SetFlags(t, static_cast<uint16>(Flags(t) & ~0x0002));
            hideTracking = true;
        }
        auto* record = static_cast<sRadarTraceSerialize*>(
            std::malloc(sizeof(sRadarTraceSerialize)));
        record->flagBytes[0] = static_cast<uint8>(prevFlags);
        record->flagBytes[1] = static_cast<uint8>(prevFlags >> 8);
        CopyToRadarTraceSerialize(record, t);
        record->pEntryExit = static_cast<int32>(
            reinterpret_cast<intptr_t>(savedEntryExit));
        prevFlags = Flags(t);
        CGenericGameStorage::_SaveDataToWorkBuffer(
            record, sizeof(sRadarTraceSerialize));
        std::free(record);
        if (restoreEntryExit)
            t.pEntryExit = reinterpret_cast<CEntryExit*>(
                EntryExitPoolPtr()->base +
                (reinterpret_cast<intptr_t>(savedEntryExit) - 1) * 0x40);
        if (hideTracking)
            SetFlags(t, static_cast<uint16>(Flags(t) | 0x0002));
    }
    return true;
}

bool CRadar::Load() {
    Initialise();
    int32 count =
        CGenericGameStorage::m_currentSlotVersionNumber < 4 ? 175 : 250;
    for (int32 i = 0; i < count; i++) {
        sRadarTraceSerialize record;
        CGenericGameStorage::_LoadDataFromWorkBuffer(
            &record, sizeof(sRadarTraceSerialize));
        CopyFromRadarTraceSerialize(&ms_RadarTrace[i], record);
        if (record.pEntryExit != 0) {
            EntryExitPool* pool = EntryExitPoolPtr();
            int32 index = record.pEntryExit - 1; // no bounds check
            ms_RadarTrace[i].pEntryExit =
                pool->flags[index] >= 0
                    ? reinterpret_cast<CEntryExit*>(pool->base +
                                                    index * 0x40)
                    : nullptr;
        }
    }
    return true;
}
