// Host tests for MobileMenuMapFree (source/game/HUD/
// MobileMenuMapFree.cpp).
// Build:
//   g++ -std=c++17 -Wall -Wextra -O2 -DNDEBUG -Isource
//       tests/test_mobile_menu_map_free.cpp
//       source/game/HUD/MobileMenuMapFree.cpp
//       -o /tmp/test_mobile_menu_map_free
// 74 undefined non-libc symbols in the TU object: all stubbed
// below, plus weak MobileMenu ctor/dtor for the test global
// (weak for already-reversed classes/globals, strong
// doubles for LIB_*/OS_*/RwRenderStateSet/emu_glEnable).
// No libc/libm/std/new/delete/vtable stubs.
#include "../source/game/HUD/MobileMenuMapFree.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

static int failures = 0;
#define CHECK(cond)                                                        \
    do {                                                                   \
        if (!(cond)) {                                                     \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            failures++;                                                    \
        }                                                                  \
    } while (0)
#define WEAK __attribute__((weak))
static bool Near(float a, float b) { return std::fabs(a - b) < 0.01f; }

// ---- stub state ----
static std::string log_;
static void Log(const char* n) { log_ += n; log_ += ';'; }
static bool Contains(const char* s) {
    return log_.find(s) != std::string::npos;
}
static int32 inputType = 0;
static bool released82 = false;
static bool pressed97 = false, pressed96 = false;
static bool implements30 = false, implements31 = false;
static float analog30 = 0, analog31 = 0;
static bool heldUp = false, heldDown = false, heldLeft = false,
            heldRight = false;
static int32 buttonState = 1; // neither press nor release
static int32 pointerX = 0, pointerY = 0;
static float wheel = 0;
static double fakeTime = 100.0;
static int32 audioEvent = -1, clearedBlip = -1, blipSprite = -1;
static int32 coordBlipType = -1, coordBlipDisplay = -1;
static std::string coordBlipName;
static float coordBlipX = 0, coordBlipY = 0;
static int cntRequest = 0, cntRemove = 0, cntDrawRect = 0,
           cntDrawRect4 = 0, cntSectionMap = 0, cntLegend = 0,
           cntPrint = 0, cntSetScale = 0;
static std::vector<std::string> textKeys;
static std::vector<int32> legendCodes;
static float lastPrintX = 0, lastPrintY = 0, lastBlips = -1;
static bool lastPrintNull = false;
static float streamingDt = -1;
static bool streamingFlag = false;
static bool pinch = false, touched = false;
static int32 numTouches = 0;
static CVector2D touchVec(0, 0);
static float pinchDistance = 1.0f;
static int cntPinchGetter = 0;
static uint16 fakeText[4] = {65, 0, 0, 0};

// ---- globals (weak) ----
WEAK MobileMenu::MobileMenu() {}
WEAK MobileMenu::~MobileMenu() {}
WEAK MobileMenu gMobileMenu;
WEAK int32 rsGlobal[5] asm("RsGlobal");
WEAK int32 lastDevice asm("lastDevice");
WEAK float mapModeOpacity asm("mapModeOpacity");
WEAK uint8 audioEngineRaw[8] asm("AudioEngine");
WEAK uint8 theTextRaw[8] asm("TheText");
WEAK uint8 placeNameRaw[8] asm("_ZN12CUserDisplay9PlaceNameE");
WEAK void* widgets[200] asm("_ZN15CTouchInterface10m_pWidgetsE");
WEAK int16 legendList[250] asm("_ZN6CRadar13MapLegendListE");
WEAK uint16 legendCounter asm("_ZN6CRadar16MapLegendCounterE");
WEAK uint8 zonesVisited[100] asm("_ZN9CTheZones12ZonesVisitedE");
WEAK uint32 zonesRevealed asm("_ZN9CTheZones13ZonesRevealedE");
WEAK uint8 hideBlips asm("_ZN11CTheScripts23HideAllFrontEndMapBlipsE");
WEAK uint8 offMap asm("_ZN11CTheScripts18bPlayerIsOffTheMapE");
WEAK uint32 timerPause asm("_ZN6CTimer31m_snTimeInMillisecondsPauseModeE");

#define WFN(ret, name, mangled, args, body)                                \
    WEAK ret name args asm(mangled);                                       \
    WEAK ret name args body
WFN(int32, StubGetInputType, "_ZN4CHID12GetInputTypeEv", (),
    { return inputType; })
WFN(bool, StubIsReleased, "_ZN4CHID10IsReleasedE10HIDMapping",
    (int32 m), { return m == 82 && released82; })
WFN(bool, StubIsPressed, "_ZN4CHID9IsPressedE10HIDMappingPf",
    (int32 m, float* v), {
        if (v) *v = m == 30 ? analog30 : analog31;
        return m == 97 ? pressed97 : m == 96 ? pressed96
               : m == 30 ? implements30 : implements31;
    })
WFN(bool, StubImplements, "_ZN4CHID10ImplementsE10HIDMapping",
    (int32 m), { return m == 30 ? implements30 : implements31; })
// Asli (in, out): baca [x0], tulis [x1] (disasm 0x527900);
// stub (out,in) menyalin vRadar tak terinisialisasi ke
// MAP_AREA -> clamp zoom while tak pernah konvergen (timeout).
WFN(void, StubScreenToRadar,
    "_ZN6CRadar32TransformScreenSpaceToRadarPointER9CVector2DS1_",
    (CVector2D& i, CVector2D& o), { o = i; })
WFN(void, StubRadarToReal,
    "_ZN6CRadar35TransformRadarPointToRealWorldSpaceER9CVector2DRKS0_",
    (CVector2D& o, const CVector2D& i), { o = i; })
WFN(void, StubRealToRadar,
    "_ZN6CRadar35TransformRealWorldPointToRadarSpaceER9CVector2DRKS0_",
    (CVector2D& o, const CVector2D& i), { o = i; })
WFN(void, StubRadarToScreen,
    "_ZN6CRadar32TransformRadarPointToScreenSpaceER9CVector2DRKS0_",
    (CVector2D& o, const CVector2D& i), { o = i; })
WFN(float, StubLimit, "_ZN6CRadar15LimitRadarPointER9CVector2D",
    (CVector2D&), { return 0; })
WFN(void, StubSetCentre, "_ZN6CRadar26SetMapCentreToPlayerCoordsEv",
    (), { Log("centre"); })
WFN(void, StubClearBlip, "_ZN6CRadar9ClearBlipEi", (int32 id),
    { clearedBlip = id; })
struct Vec3 { float x, y, z; };
WFN(int32, StubSetCoordBlip,
    "_ZN6CRadar12SetCoordBlipE9eBlipType7CVectorj12eBlipDisplayPc",
    (int32 t, Vec3 p, uint32, int32 d, const char* n), {
        coordBlipType = t; coordBlipDisplay = d;
        coordBlipName = n; coordBlipX = p.x; coordBlipY = p.y;
        return 77;
    })
WFN(void, StubSetBlipSprite, "_ZN6CRadar13SetBlipSpriteEii",
    (int32, int32 s), { blipSprite = s; })
WFN(void, StubRequest, "_ZN6CRadar17RequestMapSectionEii",
    (int32, int32), { cntRequest++; })
WFN(void, StubRemove, "_ZN6CRadar16RemoveMapSectionEii",
    (int32, int32), { cntRemove++; })
WFN(void, StubInitMap, "_ZN6CRadar15InitFrontEndMapEv", (),
    { Log("initmap"); })
WFN(void, StubDrawBlips, "_ZN6CRadar9DrawBlipsEf", (float s),
    { lastBlips = s; })
WFN(void, StubSectionMap, "_ZN6CRadar19DrawRadarSectionMapEii5CRectf",
    (int32, int32, CRect, float), { cntSectionMap++; })
WFN(void, StubGang, "_ZN6CRadar20DrawRadarGangOverlayEb", (bool),
    { Log("gang"); })
WFN(void, StubDrawLegend, "_ZN6CRadar10DrawLegendEiii",
    (int32, int32, int32 c), { cntLegend++; legendCodes.push_back(c); })
WFN(void, StubAudio, "_ZN12CAudioEngine24ReportFrontendAudioEventEiff",
    (void*, int32 e, float, float), { audioEvent = e; })
WFN(void, StubDrawRect, "_ZN9CSprite2d8DrawRectERK5CRectRK5CRGBA",
    (const CRect&, const CRGBA&), { cntDrawRect++; })
WFN(void, StubDrawRect4,
    "_ZN9CSprite2d8DrawRectERK5CRectRK5CRGBAS5_S5_S5_",
    (const CRect&, const CRGBA&, const CRGBA&, const CRGBA&,
     const CRGBA&),
    { cntDrawRect4++; })
WFN(bool, StubPinch,
    "_ZN15CTouchInterface14IsPinchZoomingENS_9WidgetIDsEP9CVector2Di",
    (int32, CVector2D*, int32), { return pinch; })
WFN(bool, StubTouched,
    "_ZN15CTouchInterface9IsTouchedENS_9WidgetIDsEP9CVector2Di",
    (int32, CVector2D* p, int32), { if (p) *p = touchVec; return touched; })
WFN(int32, StubNumTouches, "_ZN15CTouchInterface13GetNumTouchesEv",
    (), { return numTouches; })
WFN(void, StubSetScreenRect, "_ZN7CWidget13SetScreenRectERK5CRect",
    (void*, const CRect&), { Log("screenrect"); })
WFN(void, StubFontStyle, "_ZN5CFont12SetFontStyleEh", (uint8), {})
WFN(void, StubWrapx, "_ZN5CFont8SetWrapxEf", (float), {})
WFN(void, StubRightJustify, "_ZN5CFont19SetRightJustifyWrapEf",
    (float), {})
WFN(void, StubDropShadow, "_ZN5CFont21SetDropShadowPositionEa",
    (int8), {})
WFN(void, StubDropColor, "_ZN5CFont12SetDropColorE5CRGBA", (CRGBA), {})
WFN(void, StubSetScale, "_ZN5CFont8SetScaleEf", (float),
    { cntSetScale++; })
WFN(void, StubSetColor, "_ZN5CFont8SetColorE5CRGBA", (CRGBA), {})
WFN(void, StubSetEdge, "_ZN5CFont7SetEdgeEa", (int8), {})
WFN(void, StubOrientation, "_ZN5CFont14SetOrientationEh", (uint8), {})
WFN(void, StubPrint, "_ZN5CFont11PrintStringEffPt",
    (float x, float y, uint16* t), {
        cntPrint++; lastPrintX = x; lastPrintY = y;
        lastPrintNull = t == nullptr;
    })
WFN(float, StubStringWidth, "_ZN5CFont14GetStringWidthEPthhh",
    (uint16*, uint8, uint8, uint8), { return 10.0f; })
WFN(void, StubRenderFont, "_ZN5CFont16RenderFontBufferEv", (),
    { Log("renderfont"); })
WFN(uint16*, StubTextGet, "_ZN5CText3GetEPKc",
    (void*, const char* k), { textKeys.push_back(k); return fakeText; })
WFN(uint16*, StubGetForMap, "_ZN10CPlaceName9GetForMapEff",
    (void*, float, float), { return fakeText; })
WFN(bool, StubZoneLocked,
    "_ZN9CTheZones30GetCurrentZoneLockedOrUnlockedEff",
    (float, float), { return true; })
WFN(void, StubStreaming,
    "_ZN22TextureDatabaseRuntime15UpdateStreamingEfb",
    (float dt, bool f), { streamingDt = dt; streamingFlag = f; })
WFN(bool, StubUp, "_Z6UpHeldv", (), { return heldUp; })
WFN(bool, StubDown, "_Z8DownHeldv", (), { return heldDown; })
WFN(bool, StubLeft, "_Z8LeftHeldv", (), { return heldLeft; })
WFN(bool, StubRight, "_Z9RightHeldv", (), { return heldRight; })
WFN(bool, StubScrollUp, "_Z12ScrollUpHeldv", (), { return false; })
WFN(bool, StubScrollDown, "_Z14ScrollDownHeldv", (), { return false; })
WFN(bool, StubScrollLeft, "_Z14ScrollLeftHeldv", (), { return false; })
WFN(bool, StubScrollRight, "_Z15ScrollRightHeldv", (), { return false; })
WEAK CRGBA::CRGBA(uint8 r_, uint8 g_, uint8 b_, uint8 a_)
    : r(r_), g(g_), b(b_), a(a_) {}
// ---- strong doubles ----
extern "C" {
int32 RwRenderStateSetStub(int32, void*) asm("_Z16RwRenderStateSet13RwRenderStatePv");
int32 RwRenderStateSetStub(int32, void*) { return 0; }
void emuGlEnableStub(uint32) asm("_Z12emu_glEnablej");
void emuGlEnableStub(uint32) {}
int32 PointerButtonStub(int32, int32) asm("_Z20LIB_PointerGetButtonii");
int32 PointerButtonStub(int32, int32) { return buttonState; }
void PointerCoordsStub(int32, int32* x, int32* y, float*)
    asm("_Z25LIB_PointerGetCoordinatesiPiS_Pf");
void PointerCoordsStub(int32, int32* x, int32* y, float*) {
    *x = pointerX; *y = pointerY;
}
float PointerWheelStub(int32) asm("_Z19LIB_PointerGetWheeli");
float PointerWheelStub(int32) { return wheel; }
double TimeAccurateStub() asm("_Z15OS_TimeAccuratev");
double TimeAccurateStub() { return fakeTime; }
}

static float PinchGetter(void*) {
    cntPinchGetter++;
    return pinchDistance;
}
static void* fakeVtable[8];
static void* fakeWidget[1];

static void ResetMenu() {
    std::memset(static_cast<void*>(&gMobileMenu), 0,
                sizeof(gMobileMenu));
    gMobileMenu.NEW_MAP_SCALE = 600.0f;
    gMobileMenu.MAP_OFFSET_X = 320.0f;
    gMobileMenu.MAP_OFFSET_Y = 224.0f;
    gMobileMenu.MAP_AREA_X = 320.0f;
    gMobileMenu.MAP_AREA_Y = 224.0f;
    rsGlobal[2] = 1280;
    rsGlobal[3] = 720;
    inputType = 0;
    buttonState = 1;
    wheel = 0;
    pinch = false;
    touched = false;
    heldUp = heldDown = heldLeft = heldRight = false;
    pressed96 = pressed97 = false;
    implements30 = implements31 = false;
    hideBlips = 0;
    offMap = 0;
    released82 = false;
}

int main() {
    fakeVtable[6] = reinterpret_cast<void*>(&PinchGetter);
    fakeWidget[0] = fakeVtable;
    widgets[150] = fakeWidget;
    ResetMenu();

    // IsWideScreen / CalculateMapLimits
    CHECK(!IsWideScreen()); // 1280/720 = 1.777
    float top, bottom, left, right;
    CalculateMapLimits(&top, &bottom, &left, &right);
    CHECK(Near(top, -376) && Near(bottom, 824) && Near(left, -280));
    CHECK(Near(right, 320 + 600.0f * 1280 / 720));
    rsGlobal[2] = 1920; // 2.666 wide
    CHECK(IsWideScreen());
    CalculateMapLimits(&top, &bottom, &left, &right);
    CHECK(Near(right, 920));
    rsGlobal[2] = 1280;

    CHECK(!ProcessMapTeleport(true, 1.0f));
    CHECK(!ProcessMapTeleport(false, 0.0f));

    // UpdateMapArea: pointer path and centre path
    pointerX = 640; pointerY = 360;
    UpdateMapArea(false);
    CHECK(Near(gMobileMenu.MAP_AREA_X, 640.0f * 448 / 720));
    CHECK(Near(gMobileMenu.MAP_AREA_Y, 224));
    inputType = 1;
    UpdateMapArea(false);
    CHECK(Near(gMobileMenu.MAP_AREA_X, 640.0f * 448 / 720));
    pointerX = 0; pointerY = 0;
    UpdateMapArea(true); // forced touch uses pointer
    CHECK(Near(gMobileMenu.MAP_AREA_X, 0));
    inputType = 0;
    ResetMenu();

    // PlaceRedMarker place/clear/suppress
    PlaceRedMarker(true);
    CHECK(gMobileMenu.waypoint_blip == 77 && audioEvent == 1);
    CHECK(coordBlipType == 4 && coordBlipDisplay == 2);
    CHECK(coordBlipName == "CODEWAY" && blipSprite == 41);
    PlaceRedMarker(true);
    CHECK(gMobileMenu.waypoint_blip == 0 && clearedBlip == 77);
    CHECK(audioEvent == 2);
    hideBlips = 1;
    PlaceRedMarker(true);
    CHECK(gMobileMenu.waypoint_blip == 0);
    hideBlips = 0;
    PlaceRedMarker(false); // not released
    CHECK(gMobileMenu.waypoint_blip == 0);
    released82 = true;
    PlaceRedMarker(false);
    CHECK(gMobileMenu.waypoint_blip == 77);
    gMobileMenu.waypoint_blip = 0;

    // Menu_MapInitPause clamps then updates with dt=0
    ResetMenu();
    gMobileMenu.MAP_OFFSET_X = 1000;
    gMobileMenu.MAP_OFFSET_Y = -1000;
    log_.clear();
    Menu_MapInitPause();
    CHECK(Contains("centre"));
    CHECK(gMobileMenu.MAP_OFFSET_X < 1000);
    CHECK(!gMobileMenu.DisplayingMap);

    // Menu_MapUpdate: tap places marker, sections requested
    ResetMenu();
    cntRequest = cntRemove = 0;
    buttonState = 2; pointerX = 100; pointerY = 100;
    fakeTime += 0.1;
    Menu_MapUpdate(0.016f);
    CHECK(gMobileMenu.waypoint_blip == 0);
    buttonState = 0; pointerX = 110; pointerY = 114;
    fakeTime += 0.1;
    Menu_MapUpdate(0.016f);
    CHECK(gMobileMenu.waypoint_blip == 77);
    CHECK(cntRequest + cntRemove == 288); // 2 frames x 144
    CHECK(Near(streamingDt, 0.032f) && streamingFlag);
    CHECK(!gMobileMenu.DisplayingMap);
    CHECK(mapScroll > 0);

    // wheel zoom in: +700*dt +21
    ResetMenu();
    wheel = 1;
    Menu_MapUpdate(0.1f);
    CHECK(Near(gMobileMenu.NEW_MAP_SCALE, 600 + 70 + 21));
    // key zoom out clamps at 300
    ResetMenu();
    gMobileMenu.NEW_MAP_SCALE = 310;
    pressed96 = true;
    Menu_MapUpdate(1.0f);
    CHECK(Near(gMobileMenu.NEW_MAP_SCALE, 300));

    // pinch zoom: first frame records, second doubles
    ResetMenu();
    pinch = true;
    pinchDistance = 1.0f;
    Menu_MapUpdate(0.016f);
    pinchDistance = 4.0f;
    cntPinchGetter = 0;
    Menu_MapUpdate(0.016f);
    CHECK(Near(gMobileMenu.NEW_MAP_SCALE, 1100)); // 600*2 clamped
    CHECK(cntPinchGetter == 3);

    // held right pans offset left by 300*dt; analog overrides
    ResetMenu();
    heldRight = true;
    Menu_MapUpdate(0.1f);
    CHECK(Near(gMobileMenu.MAP_OFFSET_X, 320 - 30));
    ResetMenu();
    heldRight = true;
    implements30 = true;
    analog30 = -1.0f; // XAxis=-128
    Menu_MapUpdate(0.1f);
    CHECK(Near(gMobileMenu.MAP_OFFSET_X, 320 + 30));

    // touch drag moves offsets, then decays
    ResetMenu();
    touched = true;
    numTouches = 1;
    touchVec = CVector2D(72.0f, 0.0f); // *448/720 = 44.8
    Menu_MapUpdate(0.016f);
    CHECK(Near(gMobileMenu.MAP_OFFSET_X, 320 + 44.8f));
    touched = false;
    const float before = gMobileMenu.MAP_OFFSET_X;
    Menu_MapUpdate(0.25f); // decel min(1,1)=1 -> curTouch 0
    CHECK(Near(gMobileMenu.MAP_OFFSET_X, before));

    // Menu_MapRender: zones, legend switch, crosshair
    ResetMenu();
    zonesVisited[0] = 1;
    legendCounter = 3;
    legendList[0] = 3; legendList[1] = 0; legendList[2] = 63;
    mapModeOpacity = 0.5f;
    gMobileMenu.isMouse = true;
    zonesRevealed = 100;
    cntDrawRect = cntDrawRect4 = cntSectionMap = cntLegend = 0;
    cntPrint = 0;
    textKeys.clear();
    legendCodes.clear();
    log_.clear();
    Menu_MapRender();
    CHECK(Contains("initmap") && Contains("gang"));
    CHECK(Contains("screenrect") && Contains("renderfont"));
    CHECK(cntSectionMap > 0 && cntSectionMap <= 144);
    CHECK(cntLegend == 3);
    CHECK(textKeys.size() == 2 && textKeys[0] == "LG_01" &&
          textKeys[1] == "LG_34"); // code 0 -> null, no Get
    CHECK(cntPrint == 4); // area name + 3 legend
    CHECK(!gMobileMenu.DisplayingMap);
    CHECK(lastBlips >= 0 && lastBlips < 1);

    // crosshair only inputType1 + isMapMode
    ResetMenu();
    legendCounter = 0;
    mapModeOpacity = 0;
    std::memset(zonesVisited, 0, sizeof(zonesVisited));
    inputType = 1;
    gMobileMenu.isMapMode = true;
    cntDrawRect = 0;
    Menu_MapRender();
    const int withCross = cntDrawRect;
    gMobileMenu.isMapMode = false;
    cntDrawRect = 0;
    Menu_MapRender();
    CHECK(withCross == cntDrawRect + 4);

    if (failures == 0)
        std::printf("ALL PASS\n");
    return failures ? 1 : 0;
}
