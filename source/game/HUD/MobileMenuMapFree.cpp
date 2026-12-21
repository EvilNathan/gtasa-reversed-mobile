// MobileMenuMapFree — free functions of original
// FrontEnd/MobileMenuMap.cpp. Reversed from the arm64
// disassembly of the locked target; NOT verified on device.
//
// Quirks preserved (TERAMATI):
// - ProcessMapTeleport is a stub: always returns false,
//   arguments ignored (2 instructions in the locked build).
// - PlaceRedMarker(bClicked=false) still acts when
//   CHID::IsReleased(82) fires; either way it is suppressed
//   while HideAllFrontEndMapBlips or bPlayerIsOffTheMap.
//   Placing uses blip type 4 / display 2 / "CODEWAY" /
//   sprite 41 and frontend audio event 1; clearing event 2.
// - Menu_MapUpdate tap detection: button states 2 and 3 both
//   accumulate fStationaryTime (only 2 records the press
//   point); on release a tap needs stationary < 0.66s, the
//   release point inside the map rect, |dx| <= 14 but
//   |dy| < 15 (asymmetric). Any other button state zeroes
//   bClicked without touching the stationary timer.
// - Pinch zoom calls the widget's vtable+0x30 getter up to
//   three times per frame; zoomPower = fabs(sqrt(cur/prev)),
//   with cur/prev == -inf mapped to +inf. Wheel/key zoom
//   (zoomPower == 1) steps scale by 700*dt, wheel adds a
//   further +-21; scale clamps to [300, 1100] one side at a
//   time (zoom-in only clamps the top, zoom-out the bottom).
// - Held/analog panning: down/right overwrite up/left, the
//   analog axes (HID 30/31) overwrite the digital ones, and
//   the X-negative area clamp compares MAP_OFFSET_X - scale
//   (not the aspect-adjusted width used elsewhere).
// - The map-area clamp while zooming uses (top | 4) as the
//   top bound. Offset clamping can shrink NEW_MAP_SCALE
//   itself when the limits overlap.
// - Legend text: codes 0,1,2,4,56 and out-of-range codes
//   leave pLegendString null (still measured/printed);
//   code 5 falls through to "LG_02", code 63 to "LG_34",
//   negatives -5..-1 to LG_56/55/54/50/49.
// - DisplayingMap is set at the start of both Update and
//   Render and cleared at the end of both.
#include "MobileMenuMapFree.h"

#include <cmath>

namespace {

// ---- external functions (asm-labelled to original symbols) ----
extern "C" {
int32 CHIDGetInputType() asm("_ZN4CHID12GetInputTypeEv");
bool CHIDIsReleased(int32 mapping)
    asm("_ZN4CHID10IsReleasedE10HIDMapping");
bool CHIDIsPressed(int32 mapping, float* value)
    asm("_ZN4CHID9IsPressedE10HIDMappingPf");
bool CHIDImplements(int32 mapping)
    asm("_ZN4CHID10ImplementsE10HIDMapping");
void CRadarTransformScreenSpaceToRadarPoint(CVector2D& in,
                                            CVector2D& out)
    asm("_ZN6CRadar32TransformScreenSpaceToRadarPointER9CVector2DS1_");
void CRadarTransformRadarPointToRealWorldSpace(
    CVector2D& out, const CVector2D& in)
    asm("_ZN6CRadar35TransformRadarPointToRealWorldSpaceER9CVector2DRKS0_");
void CRadarTransformRealWorldPointToRadarSpace(
    CVector2D& out, const CVector2D& in)
    asm("_ZN6CRadar35TransformRealWorldPointToRadarSpaceER9CVector2DRKS0_");
void CRadarTransformRadarPointToScreenSpace(
    CVector2D& out, const CVector2D& in)
    asm("_ZN6CRadar32TransformRadarPointToScreenSpaceER9CVector2DRKS0_");
float CRadarLimitRadarPoint(CVector2D& point)
    asm("_ZN6CRadar15LimitRadarPointER9CVector2D");
void CRadarSetMapCentreToPlayerCoords()
    asm("_ZN6CRadar26SetMapCentreToPlayerCoordsEv");
void CRadarClearBlip(int32 id) asm("_ZN6CRadar9ClearBlipEi");
struct Vec3 {
    float x, y, z;
};
int32 CRadarSetCoordBlip(int32 type, Vec3 pos, uint32 colour,
                         int32 display, const char* name)
    asm("_ZN6CRadar12SetCoordBlipE9eBlipType7CVectorj12eBlipDisplayPc");
void CRadarSetBlipSprite(int32 id, int32 sprite)
    asm("_ZN6CRadar13SetBlipSpriteEii");
void CRadarRequestMapSection(int32 x, int32 y)
    asm("_ZN6CRadar17RequestMapSectionEii");
void CRadarRemoveMapSection(int32 x, int32 y)
    asm("_ZN6CRadar16RemoveMapSectionEii");
void CRadarInitFrontEndMap() asm("_ZN6CRadar15InitFrontEndMapEv");
void CRadarDrawBlips(float size) asm("_ZN6CRadar9DrawBlipsEf");
void CRadarDrawRadarSectionMap(int32 x, int32 y, CRect rect,
                               float alpha)
    asm("_ZN6CRadar19DrawRadarSectionMapEii5CRectf");
void CRadarDrawRadarGangOverlay(bool flag)
    asm("_ZN6CRadar20DrawRadarGangOverlayEb");
void CRadarDrawLegend(int32 x, int32 y, int32 code)
    asm("_ZN6CRadar10DrawLegendEiii");
void CAudioEngineReportFrontendAudioEvent(void* self, int32 event,
                                          float a, float b)
    asm("_ZN12CAudioEngine24ReportFrontendAudioEventEiff");
void CSprite2dDrawRect(const CRect& rect, const CRGBA& colour)
    asm("_ZN9CSprite2d8DrawRectERK5CRectRK5CRGBA");
void CSprite2dDrawRect4(const CRect& rect, const CRGBA& c1,
                        const CRGBA& c2, const CRGBA& c3,
                        const CRGBA& c4)
    asm("_ZN9CSprite2d8DrawRectERK5CRectRK5CRGBAS5_S5_S5_");
bool CTouchInterfaceIsPinchZooming(int32 widget, CVector2D* pos,
                                   int32 id)
    asm("_ZN15CTouchInterface14IsPinchZoomingENS_9WidgetIDsEP9CVector2Di");
bool CTouchInterfaceIsTouched(int32 widget, CVector2D* pos,
                              int32 id)
    asm("_ZN15CTouchInterface9IsTouchedENS_9WidgetIDsEP9CVector2Di");
int32 CTouchInterfaceGetNumTouches()
    asm("_ZN15CTouchInterface13GetNumTouchesEv");
void CWidgetSetScreenRect(void* self, const CRect& rect)
    asm("_ZN7CWidget13SetScreenRectERK5CRect");
void CFontSetFontStyle(uint8 style)
    asm("_ZN5CFont12SetFontStyleEh");
void CFontSetWrapx(float x) asm("_ZN5CFont8SetWrapxEf");
void CFontSetRightJustifyWrap(float x)
    asm("_ZN5CFont19SetRightJustifyWrapEf");
void CFontSetDropShadowPosition(int8 pos)
    asm("_ZN5CFont21SetDropShadowPositionEa");
void CFontSetDropColor(CRGBA colour)
    asm("_ZN5CFont12SetDropColorE5CRGBA");
void CFontSetScale(float scale) asm("_ZN5CFont8SetScaleEf");
void CFontSetColor(CRGBA colour) asm("_ZN5CFont8SetColorE5CRGBA");
void CFontSetEdge(int8 edge) asm("_ZN5CFont7SetEdgeEa");
void CFontSetOrientation(uint8 orientation)
    asm("_ZN5CFont14SetOrientationEh");
void CFontPrintString(float x, float y, uint16* text)
    asm("_ZN5CFont11PrintStringEffPt");
float CFontGetStringWidth(uint16* text, uint8 a, uint8 b, uint8 c)
    asm("_ZN5CFont14GetStringWidthEPthhh");
void CFontRenderFontBuffer() asm("_ZN5CFont16RenderFontBufferEv");
uint16* CTextGet(void* self, const char* key)
    asm("_ZN5CText3GetEPKc");
uint16* CPlaceNameGetForMap(void* self, float x, float y)
    asm("_ZN10CPlaceName9GetForMapEff");
bool CTheZonesGetCurrentZoneLockedOrUnlocked(float x, float y)
    asm("_ZN9CTheZones30GetCurrentZoneLockedOrUnlockedEff");
void TextureDatabaseRuntimeUpdateStreaming(float dt, bool flag)
    asm("_ZN22TextureDatabaseRuntime15UpdateStreamingEfb");
bool UpHeld() asm("_Z6UpHeldv");
bool DownHeld() asm("_Z8DownHeldv");
bool LeftHeld() asm("_Z8LeftHeldv");
bool RightHeld() asm("_Z9RightHeldv");
bool ScrollUpHeld() asm("_Z12ScrollUpHeldv");
bool ScrollDownHeld() asm("_Z14ScrollDownHeldv");
bool ScrollLeftHeld() asm("_Z14ScrollLeftHeldv");
bool ScrollRightHeld() asm("_Z15ScrollRightHeldv");
int32 RwRenderStateSet(int32 state, void* value)
    asm("_Z16RwRenderStateSet13RwRenderStatePv");
void emu_glEnable(uint32 cap) asm("_Z12emu_glEnablej");
int32 LIB_PointerGetButton(int32 device, int32 button)
    asm("_Z20LIB_PointerGetButtonii");
void LIB_PointerGetCoordinates(int32 device, int32* x, int32* y,
                               float* pressure)
    asm("_Z25LIB_PointerGetCoordinatesiPiS_Pf");
float LIB_PointerGetWheel(int32 device)
    asm("_Z19LIB_PointerGetWheeli");
double OS_TimeAccurate() asm("_Z15OS_TimeAccuratev");
} // extern "C"

} // namespace

// Globals owned elsewhere (asm labels, exact original names).
extern int32 rsGlobalWidthHeight[] asm("RsGlobal"); // +0x8/+0xC
extern int32 lastDevice asm("lastDevice");
extern float mapModeOpacity asm("mapModeOpacity");
extern uint8 audioEngineRaw[] asm("AudioEngine");
extern uint8 theTextRaw[] asm("TheText");
extern uint8 placeNameRaw[] asm("_ZN12CUserDisplay9PlaceNameE");
extern void* touchInterfaceWidgets[]
    asm("_ZN15CTouchInterface10m_pWidgetsE");
extern int16 radarMapLegendList[]
    asm("_ZN6CRadar13MapLegendListE");
extern uint16 radarMapLegendCounter
    asm("_ZN6CRadar16MapLegendCounterE");
extern uint8 zonesVisited[] asm("_ZN9CTheZones12ZonesVisitedE");
extern uint32 zonesRevealed asm("_ZN9CTheZones13ZonesRevealedE");
extern uint8 hideAllFrontEndMapBlips
    asm("_ZN11CTheScripts23HideAllFrontEndMapBlipsE");
extern uint8 bPlayerIsOffTheMap
    asm("_ZN11CTheScripts18bPlayerIsOffTheMapE");
extern uint32 timerPauseMode
    asm("_ZN6CTimer31m_snTimeInMillisecondsPauseModeE");

namespace {
int32 ScreenWidth() { return rsGlobalWidthHeight[2]; }
int32 ScreenHeight() { return rsGlobalWidthHeight[3]; }

// radarPt/screenPt round trip used by the area clamps.
CVector2D AreaScreenPoint() {
    CVector2D radarPt, screenPt;
    CVector2D area(gMobileMenu.MAP_AREA_X, gMobileMenu.MAP_AREA_Y);
    CRadarTransformRealWorldPointToRadarSpace(radarPt, area);
    CRadarLimitRadarPoint(radarPt);
    CRadarTransformRadarPointToScreenSpace(screenPt, radarPt);
    return screenPt;
}

// Widget vtable+0x30 float getter (pinch distance, TERAMATI).
float WidgetPinchDistance(void* widget) {
    auto* vtable = *reinterpret_cast<void***>(widget);
    return reinterpret_cast<float (*)(void*)>(vtable[6])(widget);
}

} // namespace

float mapScroll asm("mapScroll");

bool IsWideScreen() {
    return static_cast<float>(ScreenWidth()) /
               static_cast<float>(ScreenHeight()) >
           1.8f;
}

void UpdateMapArea(bool bForceTouch) {
    int32 nX = 0, nY = 0;
    if (CHIDGetInputType() == 1 && !bForceTouch) {
        nX = ScreenWidth() / 2;
        nY = ScreenHeight() / 2;
    } else {
        LIB_PointerGetCoordinates(lastDevice, &nX, &nY, nullptr);
    }
    CVector2D vTouch(static_cast<float>(nX) * 448.0f /
                         static_cast<float>(ScreenHeight()),
                     static_cast<float>(nY) * 448.0f /
                         static_cast<float>(ScreenHeight()));
    CVector2D vRadar, vWorld;
    CRadarTransformScreenSpaceToRadarPoint(vTouch, vRadar); // (in, out) TERAMATI
    CRadarTransformRadarPointToRealWorldSpace(vWorld, vRadar);
    gMobileMenu.MAP_AREA_X = vWorld.x;
    gMobileMenu.MAP_AREA_Y = vWorld.y;
}

void CalculateMapLimits(float* pTop, float* pBottom, float* pLeft,
                        float* pRight) {
    *pTop = gMobileMenu.MAP_OFFSET_Y - gMobileMenu.NEW_MAP_SCALE;
    *pBottom = gMobileMenu.MAP_OFFSET_Y + gMobileMenu.NEW_MAP_SCALE;
    *pLeft = gMobileMenu.MAP_OFFSET_X - gMobileMenu.NEW_MAP_SCALE;
    float right = gMobileMenu.NEW_MAP_SCALE;
    if (!IsWideScreen())
        right = right * static_cast<float>(ScreenWidth()) /
                static_cast<float>(ScreenHeight());
    *pRight = gMobileMenu.MAP_OFFSET_X + right;
}

bool ProcessMapTeleport(bool, float) { return false; }

void PlaceRedMarker(bool bClicked) {
    const bool released = bClicked || CHIDIsReleased(82);
    if ((hideAllFrontEndMapBlips | bPlayerIsOffTheMap) & 0xff)
        return;
    if (!released)
        return;
    if (gMobileMenu.waypoint_blip != 0) {
        CAudioEngineReportFrontendAudioEvent(audioEngineRaw, 2,
                                             0.0f, 1.0f);
        CRadarClearBlip(gMobileMenu.waypoint_blip);
        gMobileMenu.waypoint_blip = 0;
    } else {
        CAudioEngineReportFrontendAudioEvent(audioEngineRaw, 1,
                                             0.0f, 1.0f);
        gMobileMenu.waypoint_blip = CRadarSetCoordBlip(
            4,
            Vec3{gMobileMenu.MAP_AREA_X, gMobileMenu.MAP_AREA_Y,
                 0.0f},
            0, 2, "CODEWAY");
        CRadarSetBlipSprite(gMobileMenu.waypoint_blip, 41);
    }
}

void Menu_MapInitPause() {
    float map_limit_top, map_limit_bottom, map_limit_left,
        map_limit_right;
    CalculateMapLimits(&map_limit_top, &map_limit_bottom,
                       &map_limit_left, &map_limit_right);
    if (map_limit_left > 0.0f)
        gMobileMenu.MAP_OFFSET_X -= map_limit_left;
    if (map_limit_right < 640.0f)
        gMobileMenu.MAP_OFFSET_X += 640.0f - map_limit_right;
    if (map_limit_top > 0.0f)
        gMobileMenu.MAP_OFFSET_Y -= map_limit_top;
    if (map_limit_bottom < 448.0f)
        gMobileMenu.MAP_OFFSET_Y += 448.0f - map_limit_bottom;
    CRadarSetMapCentreToPlayerCoords();
    Menu_MapUpdate(0.0f);
}

void Menu_MapUpdate(float deltaTime) {
    mapScroll += deltaTime;
    const float width = static_cast<float>(ScreenWidth());
    const float height = static_cast<float>(ScreenHeight());
    const bool wide = width / height > 1.8f;
    const int32 wideOffset =
        wide ? static_cast<int32>(static_cast<double>(ScreenHeight()) *
                                  0.05)
             : 0;
    gMobileMenu.DisplayingMap = true;
    const float scale = gMobileMenu.NEW_MAP_SCALE;

    int32 map_limit_left, map_limit_right, map_limit_top,
        map_limit_bottom;
    if (CHIDGetInputType() == 1) {
        const float fZoomPct = (scale - 300.0f) / 800.0f;
        const float fAspectDiff = width / height - 1.0f;
        const float fWestMinZoom = 200.0f + fAspectDiff * 250.0f;
        const float fWestMaxZoom = -410.0f + fAspectDiff * 530.0f;
        const float fEastMinZoom = -400.0f + fAspectDiff * 1300.0f;
        const float fEastMaxZoom = 220.0f + fAspectDiff * 220.0f;
        map_limit_left = static_cast<int32>(
            fEastMaxZoom + fZoomPct * (fWestMinZoom - fEastMaxZoom) +
            static_cast<float>(wideOffset));
        map_limit_right = static_cast<int32>(
            fWestMaxZoom + fZoomPct * (fEastMinZoom - fWestMaxZoom) +
            640.0f);
        map_limit_top = 225;
        map_limit_bottom = 228;
    } else {
        map_limit_left = wideOffset;
        map_limit_right = 640;
        map_limit_top = 0;
        map_limit_bottom = 388;
    }

    const float centre_pos_x = 320.0f - gMobileMenu.MAP_OFFSET_X;
    const float centre_pos_y = 224.0f - gMobileMenu.MAP_OFFSET_Y;
    const float oldOffsetX = gMobileMenu.MAP_OFFSET_X;
    const float oldOffsetY = gMobileMenu.MAP_OFFSET_Y;
    const float adjustedScale = wide ? scale : scale * width / height;
    UpdateMapArea(false);

    static uint32 LastMapPress;
    static float fElapsedTime;
    static float fStationaryTime;
    static float fTime = static_cast<float>(OS_TimeAccurate());
    static int32 nPressedX;
    static int32 nPressedY;
    static bool bZoomStarted;
    static float fPrevDistance;
    static CVector2D curTouch;

    fElapsedTime =
        static_cast<float>(OS_TimeAccurate() -
                           static_cast<double>(fTime));
    fTime = static_cast<float>(OS_TimeAccurate());

    bool bClicked = false;
    const int32 nButtonState = LIB_PointerGetButton(lastDevice, 0);
    if ((nButtonState | 1) == 3) {
        if (nButtonState == 2)
            LIB_PointerGetCoordinates(lastDevice, &nPressedX,
                                      &nPressedY, nullptr);
        fStationaryTime += fElapsedTime;
    } else if (nButtonState == 0) {
        if (fStationaryTime < 0.66f) {
            int32 nReleasedX = 0, nReleasedY = 0;
            LIB_PointerGetCoordinates(lastDevice, &nReleasedX,
                                      &nReleasedY, nullptr);
            const auto scaled = [&](int32 limit) {
                return static_cast<float>(limit) / 448.0f * height;
            };
            if (scaled(map_limit_left) <
                    static_cast<float>(nReleasedX) &&
                static_cast<float>(nReleasedX) <
                    scaled(map_limit_right) &&
                scaled(map_limit_top) <
                    static_cast<float>(nReleasedY) &&
                static_cast<float>(nReleasedY) <
                    scaled(map_limit_bottom)) {
                const int32 nDeltaX = nReleasedX - nPressedX;
                const int32 nDeltaY = nReleasedY - nPressedY;
                bClicked = (nDeltaX < 0 ? -nDeltaX : nDeltaX) <= 14 &&
                           (nDeltaY < 0 ? -nDeltaY : nDeltaY) < 15;
            }
        }
        nPressedX = 0;
        nPressedY = 0;
        fStationaryTime = 0.0f;
    }

    const float amount_to_adjust_x = centre_pos_x / scale;
    const float amount_to_adjust_y = centre_pos_y / scale;
    float zoomPower = 1.0f;
    void* pWidgetMap = touchInterfaceWidgets[150];
    bool zoomIn = false;
    if (CTouchInterfaceIsPinchZooming(150, nullptr, 1) &&
        pWidgetMap != nullptr) {
        if (!bZoomStarted) {
            fPrevDistance = WidgetPinchDistance(pWidgetMap);
            bZoomStarted = true;
        }
        if (fPrevDistance != WidgetPinchDistance(pWidgetMap)) {
            const float ratio =
                WidgetPinchDistance(pWidgetMap) / fPrevDistance;
            zoomPower = ratio == -INFINITY
                            ? INFINITY
                            : std::fabs(std::sqrt(ratio));
        }
        fPrevDistance = WidgetPinchDistance(pWidgetMap);
        zoomIn = zoomPower > 1.0f;
    } else {
        bZoomStarted = false;
    }
    if (!zoomIn)
        zoomIn = LIB_PointerGetWheel(0) > 0.0f ||
                 CHIDIsPressed(97, nullptr);

    CVector2D screenPt;
    if (zoomIn) {
        float newScale = zoomPower == 1.0f
                             ? gMobileMenu.NEW_MAP_SCALE +
                                   deltaTime * 7.0f * 100.0f
                             : gMobileMenu.NEW_MAP_SCALE * zoomPower;
        gMobileMenu.NEW_MAP_SCALE = newScale;
        if (LIB_PointerGetWheel(0) > 0.0f) {
            newScale += 21.0f;
            gMobileMenu.NEW_MAP_SCALE = newScale;
        }
        if (newScale > 1100.0f) {
            newScale = 1100.0f;
            gMobileMenu.NEW_MAP_SCALE = newScale;
        }
        gMobileMenu.MAP_OFFSET_X -=
            centre_pos_x - amount_to_adjust_x * newScale;
        gMobileMenu.MAP_OFFSET_Y -=
            centre_pos_y - amount_to_adjust_y * newScale;
        screenPt = AreaScreenPoint();
        while (screenPt.x >
               static_cast<float>(map_limit_right - 4)) {
            gMobileMenu.MAP_AREA_X -= 1.0f;
            screenPt = AreaScreenPoint();
        }
        while (screenPt.x <
               static_cast<float>(map_limit_left + 4)) {
            gMobileMenu.MAP_AREA_X += 1.0f;
            screenPt = AreaScreenPoint();
        }
        while (screenPt.y <
               static_cast<float>(map_limit_top | 4)) {
            gMobileMenu.MAP_AREA_Y -= 1.0f;
            screenPt = AreaScreenPoint();
        }
        while (screenPt.y >
               static_cast<float>(map_limit_bottom - 4)) {
            gMobileMenu.MAP_AREA_Y += 1.0f;
            screenPt = AreaScreenPoint();
        }
    }
    // Zoom-out is a separate if, not else-if (disasm
    // 0x36914c: reached after the zoom-in body too;
    // batch56 _am orig PointerGetWheel x3 +
    // HidIsPressed(96), rev x2 with else-if).
    if (zoomPower < 1.0f || LIB_PointerGetWheel(0) < 0.0f ||
        CHIDIsPressed(96, nullptr)) {
        float newScale = zoomPower == 1.0f
                             ? gMobileMenu.NEW_MAP_SCALE +
                                   deltaTime * -7.0f * 100.0f
                             : gMobileMenu.NEW_MAP_SCALE * zoomPower;
        gMobileMenu.NEW_MAP_SCALE = newScale;
        if (LIB_PointerGetWheel(0) < 0.0f) {
            newScale += -21.0f;
            gMobileMenu.NEW_MAP_SCALE = newScale;
        }
        if (newScale < 300.0f) {
            newScale = 300.0f;
            gMobileMenu.NEW_MAP_SCALE = newScale;
        }
        gMobileMenu.MAP_OFFSET_X -=
            centre_pos_x - amount_to_adjust_x * newScale;
        gMobileMenu.MAP_OFFSET_Y -=
            centre_pos_y - amount_to_adjust_y * newScale;
        screenPt = AreaScreenPoint();
    } else {
        screenPt = AreaScreenPoint();
    }

    int16 YAxis = 0, XAxis = 0;
    if (UpHeld() || ScrollUpHeld())
        YAxis = -128;
    if (DownHeld() || ScrollDownHeld())
        YAxis = 128;
    if (LeftHeld() || ScrollLeftHeld())
        XAxis = -128;
    if (RightHeld() || ScrollRightHeld())
        XAxis = 128;
    float fValue = 0.0f;
    if (CHIDImplements(30) && CHIDIsPressed(30, &fValue))
        XAxis = static_cast<int16>(
            static_cast<int32>(fValue * 128.0f));
    if (CHIDImplements(31) && CHIDIsPressed(31, &fValue))
        YAxis = static_cast<int16>(
            static_cast<int32>(fValue * 128.0f));

    if (XAxis >= 1) {
        gMobileMenu.MAP_OFFSET_X +=
            static_cast<float>(XAxis) * -0.0078125f * 300.0f *
            deltaTime;
        screenPt = AreaScreenPoint();
        if (oldOffsetX + adjustedScale >
                static_cast<float>(map_limit_right) &&
            screenPt.x < 320.0f) {
            while (screenPt.x < 320.0f) {
                gMobileMenu.MAP_AREA_X += 1.0f;
                screenPt = AreaScreenPoint();
            }
        }
    } else if (XAxis < 0) {
        gMobileMenu.MAP_OFFSET_X +=
            static_cast<float>(-XAxis) * 0.0078125f * 300.0f *
            deltaTime;
        screenPt = AreaScreenPoint();
        if (oldOffsetX - scale <
                static_cast<float>(map_limit_left) &&
            screenPt.x > 320.0f) {
            while (screenPt.x > 320.0f) {
                gMobileMenu.MAP_AREA_X -= 1.0f;
                screenPt = AreaScreenPoint();
            }
        }
    }
    if (YAxis >= 1) {
        gMobileMenu.MAP_OFFSET_Y +=
            static_cast<float>(YAxis) * -0.0078125f * 300.0f *
            deltaTime;
        screenPt = AreaScreenPoint();
        if (oldOffsetY + scale >
                static_cast<float>(map_limit_bottom) &&
            screenPt.y < 224.0f) {
            while (screenPt.y < 224.0f) {
                gMobileMenu.MAP_AREA_Y -= 1.0f;
                screenPt = AreaScreenPoint();
            }
        }
    } else if (YAxis < 0) {
        gMobileMenu.MAP_OFFSET_Y +=
            static_cast<float>(-YAxis) * 0.0078125f * 300.0f *
            deltaTime;
        screenPt = AreaScreenPoint();
        if (oldOffsetY - scale <
            static_cast<float>(map_limit_top)) {
            while (screenPt.y > 224.0f) {
                gMobileMenu.MAP_AREA_Y += 1.0f;
                screenPt = AreaScreenPoint();
            }
        }
    }

    CVector2D vecTouch(0.0f, 0.0f);
    if (CTouchInterfaceIsTouched(150, &vecTouch, 2) &&
        CTouchInterfaceGetNumTouches() <= 1) {
        curTouch.x = vecTouch.x * 448.0f / height;
        curTouch.y = vecTouch.y * 448.0f / height;
    } else {
        const float decelSpeed = std::fmin(deltaTime * 4.0f, 1.0f);
        curTouch.x *= 1.0f - decelSpeed;
        curTouch.y *= 1.0f - decelSpeed;
        if (curTouch.x != 0.0f && curTouch.y != 0.0f &&
            static_cast<double>(std::sqrt(curTouch.x * curTouch.x +
                                          curTouch.y * curTouch.y)) <
                0.01) {
            curTouch.x = 0.0f;
            curTouch.y = 0.0f;
        }
    }
    gMobileMenu.MAP_OFFSET_X += curTouch.x;
    gMobileMenu.MAP_OFFSET_Y += curTouch.y;

    {
        float limitLeft = gMobileMenu.MAP_OFFSET_X - adjustedScale;
        float limitRight = gMobileMenu.MAP_OFFSET_X + adjustedScale;
        const int32 overlap =
            static_cast<int32>(static_cast<float>(map_limit_left) -
                               limitLeft) +
            static_cast<int32>(limitRight -
                               static_cast<float>(map_limit_right));
        if (overlap < 0)
            gMobileMenu.NEW_MAP_SCALE -= static_cast<float>(overlap);
        if (limitLeft > static_cast<float>(map_limit_left))
            gMobileMenu.MAP_OFFSET_X -=
                limitLeft - static_cast<float>(map_limit_left);
        if (limitRight < static_cast<float>(map_limit_right))
            gMobileMenu.MAP_OFFSET_X +=
                static_cast<float>(map_limit_right) - limitRight;
        const float limitTop =
            gMobileMenu.MAP_OFFSET_Y - gMobileMenu.NEW_MAP_SCALE;
        const float limitBottom =
            gMobileMenu.MAP_OFFSET_Y + gMobileMenu.NEW_MAP_SCALE;
        if (limitTop > static_cast<float>(map_limit_top))
            gMobileMenu.MAP_OFFSET_Y -=
                limitTop - static_cast<float>(map_limit_top);
        if (limitBottom < static_cast<float>(map_limit_bottom))
            gMobileMenu.MAP_OFFSET_Y +=
                static_cast<float>(map_limit_bottom) - limitBottom;
    }
    if (gMobileMenu.MAP_AREA_X > 3000.0f ||
        gMobileMenu.MAP_AREA_X < -3000.0f)
        gMobileMenu.MAP_AREA_X =
            gMobileMenu.MAP_AREA_X > 3000.0f ? 3000.0f : -3000.0f;
    if (gMobileMenu.MAP_AREA_Y > 3000.0f ||
        gMobileMenu.MAP_AREA_Y < -3000.0f)
        gMobileMenu.MAP_AREA_Y =
            gMobileMenu.MAP_AREA_Y > 3000.0f ? 3000.0f : -3000.0f;

    if (timerPauseMode - LastMapPress >= 21)
        LastMapPress = timerPauseMode;
    PlaceRedMarker(bClicked);

    const float SECTION_SCALE = gMobileMenu.NEW_MAP_SCALE / 6.0f;
    const float xxx = gMobileMenu.MAP_OFFSET_X -
                      gMobileMenu.NEW_MAP_SCALE;
    const float yyy = gMobileMenu.MAP_OFFSET_Y -
                      gMobileMenu.NEW_MAP_SCALE;
    gMobileMenu.DisplayingMap = false;
    for (int32 i = 0; i < 12; i++) {
        for (int32 j = 0; j < 12; j++) {
            const float x0 = xxx + SECTION_SCALE *
                                       static_cast<float>(
                                           static_cast<uint8>(i));
            const float x1 = xxx + SECTION_SCALE *
                                       static_cast<float>(i + 1);
            const float y0 = yyy + SECTION_SCALE *
                                       static_cast<float>(
                                           static_cast<uint8>(j));
            const float y1 = yyy + SECTION_SCALE *
                                       static_cast<float>(j + 1);
            const bool inputType1 = CHIDGetInputType() == 1;
            const double offset =
                width / height > 1.8f
                    ? static_cast<double>(ScreenHeight()) * 0.05
                    : 0.0;
            float margin = inputType1 ? 10.0f : 3.0f;
            if (width / height > 1.8f)
                margin = 5.0f;
            const float amount = SECTION_SCALE * margin;
            // Top test is against map_limit_top (225/0),
            // not 224 (disasm 0x3698cc: s3 = [sp,0x2c] =
            // (float)w25; batch57 _an orig requested
            // radar25/37/49..., rev started at radar52).
            // Left test is likewise map_limit_left -
            // amount, not 320 - amount - offset (batch58
            // _ao TERAMATI: seed scale 700/offset 320,224
            // at 1920x1080, amount 350; orig first
            // request radar25 = i1/j2 and 24 more requests
            // than rev radar28 = i4/j2, exactly the i1..i3
            // columns the 320 form removes and the
            // map_limit_left form (0 - 350 >= x0 only for
            // i0) keeps; right/bottom counts already
            // matched, lenO-lenR = 1251 = 24 texture
            // blocks + 3-digit indices).
            if (static_cast<double>(
                    static_cast<float>(map_limit_left) -
                    amount) -
                        offset >=
                    static_cast<double>(x0) ||
                y0 <= static_cast<float>(map_limit_top) - amount ||
                offset + static_cast<double>(
                             static_cast<float>(map_limit_right) +
                             amount) <= static_cast<double>(x1) ||
                y1 >= static_cast<float>(map_limit_bottom) + amount)
                CRadarRemoveMapSection(i, j);
            else
                CRadarRequestMapSection(i, j);
        }
    }
    TextureDatabaseRuntimeUpdateStreaming(
        deltaTime * 2.0f, gMobileMenu.isMapMode == false);
}

void Menu_MapRender() {
    gMobileMenu.DisplayingMap = true;
    CRadarInitFrontEndMap();
    const float width = static_cast<float>(ScreenWidth());
    const float height = static_cast<float>(ScreenHeight());
    const float scale = gMobileMenu.NEW_MAP_SCALE;
    void* pWidgetMap = touchInterfaceWidgets[150];
    if (pWidgetMap != nullptr)
        CWidgetSetScreenRect(pWidgetMap,
                             CRect(0.0f, height, width, 0.0f));
    const float SECTION_SCALE = scale / 6.0f;
    const float xxx =
        (gMobileMenu.MAP_OFFSET_X - scale) / 448.0f * height;
    const float yyy =
        (gMobileMenu.MAP_OFFSET_Y - scale) / 448.0f * height;
    CSprite2dDrawRect(CRect(0.0f, height, width, 0.0f),
                      CRGBA(0, 0, 0, 255));
    RwRenderStateSet(10, reinterpret_cast<void*>(2));
    RwRenderStateSet(11, reinterpret_cast<void*>(2));
    emu_glEnable(0xBE2);
    const float SECTION_BLANK_SCALE = scale / 5.0f / 448.0f;
    const float max_w = xxx, max_e = yyy;
    (void)max_w;
    (void)max_e;
    for (int32 i = 0; i < 10; i++) {
        for (int32 j = 0; j < 10; j++) {
            if (!zonesVisited[i * 10 + j])
                continue;
            const float cell = SECTION_BLANK_SCALE * height;
            const float x1 = xxx + cell * static_cast<float>(i + 1);
            const float x2 = xxx + cell * static_cast<float>(i);
            const float y1 = yyy + cell * static_cast<float>(j + 1);
            const float y2 = yyy + cell * static_cast<float>(j);
            const float borderSize = cell * 0.125f;
            const CRGBA white(255, 255, 255, 255);
            const CRGBA black(0, 0, 0, 255);
            CSprite2dDrawRect(CRect(x1, y2, x2, y1), white);
            CSprite2dDrawRect4(
                CRect(x1 - borderSize, y1, x1, y1 - borderSize),
                black, white, black, black);
            CSprite2dDrawRect4(CRect(x1, y1, x2, y1 - borderSize),
                               white, white, black, black);
            CSprite2dDrawRect4(
                CRect(borderSize + x2, y1, x2, y1 - borderSize),
                black, white, black, black);
            CSprite2dDrawRect4(
                CRect(x1 - borderSize, y2, x1, borderSize + y2),
                black, white, black, white);
            CSprite2dDrawRect4(
                CRect(x2, y2, borderSize + x2, borderSize + y2),
                white, black, white, black);
            CSprite2dDrawRect4(
                CRect(x1, borderSize + y2, x1 - borderSize, y2),
                black, black, white, black);
            CSprite2dDrawRect4(CRect(x1, borderSize + y2, x2, y2),
                               black, black, white, white);
            CSprite2dDrawRect4(
                CRect(x2, borderSize + y2, borderSize + x2, y2),
                black, black, white, black);
        }
    }
    RwRenderStateSet(10, reinterpret_cast<void*>(9));
    RwRenderStateSet(11, reinterpret_cast<void*>(1));
    CSprite2dDrawRect(CRect(0.0f, height, width, 0.0f),
                      CRGBA(96, 96, 96, 255));
    RwRenderStateSet(10, reinterpret_cast<void*>(2));
    RwRenderStateSet(11, reinterpret_cast<void*>(2));
    CSprite2dDrawRect(CRect(0.0f, height, width, 0.0f),
                      CRGBA(160, 160, 160, 255));
    RwRenderStateSet(10, reinterpret_cast<void*>(9));
    RwRenderStateSet(11, reinterpret_cast<void*>(1));
    const float unit = SECTION_SCALE / 448.0f * height;
    const CRGBA water(111, 137, 170, 255);
    CSprite2dDrawRect(CRect(0.0f, yyy + unit * 12.0f, xxx, yyy),
                      water);
    CSprite2dDrawRect(
        CRect(xxx + unit * 12.0f, yyy + unit * 12.0f,
              xxx + unit * 24.0f, yyy),
        water);
    CSprite2dDrawRect(CRect(0.0f, yyy, xxx + unit * 24.0f, 0.0f),
                      water);
    CSprite2dDrawRect(
        CRect(0.0f, yyy + unit * 24.0f, xxx + unit * 24.0f,
              xxx + unit * 12.0f),
        water);

    for (int32 i = 0; i < 12; i++) {
        for (int32 j = 0; j < 12; j++) {
            const float x0 = xxx + unit * static_cast<float>(i);
            const float x1 = xxx + unit * static_cast<float>(i + 1);
            const float y0 = yyy + unit * static_cast<float>(j);
            const float y1 = yyy + unit * static_cast<float>(j + 1);
            if (x0 > -unit && y0 > -unit && x1 < unit + width &&
                y1 < unit + height)
                CRadarDrawRadarSectionMap(i, j,
                                          CRect(x0, y1, x1, y0),
                                          1.0f);
        }
    }
    RwRenderStateSet(10, reinterpret_cast<void*>(5));
    RwRenderStateSet(11, reinterpret_cast<void*>(6));
    CRadarDrawRadarGangOverlay(true);
    if (!((hideAllFrontEndMapBlips | bPlayerIsOffTheMap) & 0xff))
        CRadarDrawBlips(std::fmod(mapScroll, 1.0f));

    uint16* AreaName = CPlaceNameGetForMap(
        placeNameRaw, gMobileMenu.MAP_AREA_X,
        gMobileMenu.MAP_AREA_Y);
    const uint8 alpha = static_cast<uint8>(
        static_cast<int32>(mapModeOpacity * 255.0f));
    CSprite2dDrawRect4(CRect(0.0f, height, width, height * 0.7f),
                       CRGBA(0, 0, 0, alpha), CRGBA(0, 0, 0, alpha),
                       CRGBA(0, 0, 0, 0), CRGBA(0, 0, 0, 0));

    if ((gMobileMenu.isMouse ||
         gMobileMenu.pointerState[lastDevice] == 3) &&
        (zonesRevealed > 79 ||
         CTheZonesGetCurrentZoneLockedOrUnlocked(
             gMobileMenu.MAP_AREA_X, gMobileMenu.MAP_AREA_Y))) {
        CFontSetFontStyle(3);
        CFontSetWrapx(640.0f);
        CFontSetDropColor(CRGBA(0, 0, 0, 255));
        CFontSetScale(height * 0.0017857143f);
        CFontSetColor(CRGBA(240, 240, 240, 255));
        CFontSetEdge(2);
        CFontSetOrientation(2);
        CFontPrintString(
            std::fmin(width + height * -0.04017857f, width),
            height + height * -0.20089285f, AreaName);
    }

    if (mapModeOpacity != 0.0f) {
        CFontSetWrapx(width - 40.0f);
        CFontSetRightJustifyWrap(84.0f);
        CFontSetDropShadowPosition(1);
        CFontSetDropColor(CRGBA(0, 0, 0, alpha));
        CFontSetOrientation(1);
        CFontSetFontStyle(2);
        const float legendScale = height * 0.0012276786f;
        CFontSetScale(legendScale);
        CFontSetColor(CRGBA(172, 203, 241, alpha));

        const int32 counter = radarMapLegendCounter;
        const int32 columnPoint =
            counter + 2 > 14 ? (counter + 2) / 3 : 4;
        if (counter != 0) {
            const double wideOffset =
                width / height > 1.8f
                    ? static_cast<double>(ScreenHeight()) * 0.05
                    : 0.0;
            const int32 xStart = static_cast<int32>(std::fmax(
                2.0 * wideOffset,
                static_cast<double>(height * 0.022321429f)));
            const auto yStart = [&]() {
                return static_cast<int32>(std::fmin(
                    static_cast<double>(ScreenHeight()) - wideOffset +
                        static_cast<double>(width / -640.0f * 16.0f),
                    static_cast<double>(height * 0.9620536f)));
            };
            int32 x_position = xStart;
            int32 y_position = yStart();
            for (int32 i = 0;; i++) {
                const int32 code = radarMapLegendList[i];
                uint16* pLegendString = nullptr;
                const char* key = nullptr;
                switch (code) {
                case -5: key = "LG_56"; break;
                case -4: key = "LG_55"; break;
                case -3: key = "LG_54"; break;
                case -2: key = "LG_50"; break;
                case -1: key = "LG_49"; break;
                case 3: key = "LG_01"; break;
                case 5: key = "LG_02"; break;
                case 6: key = "LG_03"; break;
                case 7: key = "LG_04"; break;
                case 8: key = "LG_05"; break;
                case 9: key = "LG_06"; break;
                case 10: key = "LG_07"; break;
                case 11: key = "LG_66"; break;
                case 12: key = "LG_09"; break;
                case 13: key = "LG_10"; break;
                case 14: key = "LG_11"; break;
                case 15: key = "LG_12"; break;
                case 16: key = "LG_13"; break;
                case 17: key = "LG_67"; break;
                case 18: key = "LG_15"; break;
                case 19: key = "LG_16"; break;
                case 20: key = "LG_17"; break;
                case 21: key = "LG_18"; break;
                case 22: key = "LG_19"; break;
                case 23: key = "LG_20"; break;
                case 24: key = "LG_21"; break;
                case 25: key = "LG_22"; break;
                case 26: key = "LG_23"; break;
                case 27: key = "LG_24"; break;
                case 28: key = "LG_25"; break;
                case 29: key = "LG_26"; break;
                case 30: key = "LG_27"; break;
                case 31: key = "LG_28"; break;
                case 32: key = "LG_29"; break;
                case 33: key = "LG_30"; break;
                case 34: key = "LG_31"; break;
                case 35: key = "LG_32"; break;
                case 36: key = "LG_33"; break;
                case 37: key = "LG_63"; break;
                case 38: key = "LG_35"; break;
                case 39: key = "LG_36"; break;
                case 40: key = "LG_37"; break;
                case 41: key = "LG_64"; break;
                case 42: key = "LG_39"; break;
                case 43: key = "LG_40"; break;
                case 44: key = "LG_41"; break;
                case 45: key = "LG_42"; break;
                case 46: key = "LG_43"; break;
                case 47: key = "LG_44"; break;
                case 48: key = "LG_45"; break;
                case 49: key = "LG_46"; break;
                case 50: key = "LG_47"; break;
                case 51: key = "LG_48"; break;
                case 52: key = "LG_51"; break;
                case 53: key = "LG_52"; break;
                case 54: key = "LG_53"; break;
                case 55: key = "LG_57"; break;
                case 57: key = "LG_65"; break;
                case 58: key = "LG_58"; break;
                case 59: key = "LG_59"; break;
                case 60: key = "LG_60"; break;
                case 61: key = "LG_61"; break;
                case 62: key = "LG_62"; break;
                case 63: key = "LG_34"; break;
                default: break;
                }
                if (key != nullptr)
                    pLegendString = CTextGet(theTextRaw, key);
                CFontSetScale(legendScale);
                const float textWidth =
                    CFontGetStringWidth(pLegendString, 1, 0, 0);
                if (textWidth > height * 0.27901787f)
                    CFontSetScale(height * legendScale *
                                  0.27901787f / textWidth);
                CFontPrintString(
                    width / 640.0f * 20.0f +
                        static_cast<float>(x_position),
                    height / 448.0f * 3.0f +
                        static_cast<float>(y_position),
                    pLegendString);
                CRadarDrawLegend(x_position, y_position, code);
                if ((i + 1) % columnPoint == 0) {
                    x_position = static_cast<int32>(
                        height * 0.33482143f +
                        static_cast<float>(xStart));
                    y_position = yStart();
                } else {
                    y_position = static_cast<int32>(
                        width / -640.0f * 16.0f +
                        static_cast<float>(y_position));
                }
                if (i + 1 >= radarMapLegendCounter)
                    break;
            }
        }
    }
    CFontSetWrapx(width - 10.0f);
    CFontSetRightJustifyWrap(10.0f);
    CFontRenderFontBuffer();

    if (CHIDGetInputType() == 1 && gMobileMenu.isMapMode) {
        const float cx = width * 0.5f;
        const float cy = height * 0.5f;
        CSprite2dDrawRect(
            CRect(cx - 16.0f, cy + 2.0f, cx + 16.0f, cy - 2.0f),
            CRGBA(0, 0, 0, 255));
        CSprite2dDrawRect(
            CRect(cx - 15.0f, cy + 1.0f, cx + 15.0f, cy - 1.0f),
            CRGBA(255, 255, 255, 255));
        CSprite2dDrawRect(
            CRect(cx - 2.0f, cy + 16.0f, cx + 2.0f, cy - 16.0f),
            CRGBA(0, 0, 0, 255));
        CSprite2dDrawRect(
            CRect(cx - 1.0f, cy + 15.0f, cx + 1.0f, cy - 15.0f),
            CRGBA(255, 255, 255, 255));
    }
    gMobileMenu.DisplayingMap = false;
}
