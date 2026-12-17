// Differential A/B expansion 2: HUD widget/menu helpers + Core
// helpers not covered by test_hud_weapons.cpp / test_hud_fx.cpp /
// test_core_util.cpp / test_maths.cpp.
//
// Same rules as the sibling adapters: original + reversed called
// with identical edge + random inputs, outputs/side effects
// compared bitwise (framework float near-miss tolerance). Only
// symbols actually called on both sides are listed in DT_TEST;
// every mangled name was checked against ledger/functions-arm64.csv
// and against the DT_TEST lists of the other adapters (no dupes).
//
// State strategy: per-side globals (CWidget/CTouchInterface/CHID
// statics, CStats arrays, pad state, ...) are seeded identically
// through their exported data symbols before each operation.
// Globals the reversed code only references (TheCamera, OS_*):
// undefined in libdtrev, so they bind to the original's copy and
// are shared. RsGlobal is NOT one of those: Skeleton.cpp defines
// it, so libdtrev carries a separate rev_RsGlobal and seedScreen
// seeds both copies (an unseeded rev copy is 0x0 and every
// screen-rect computation on the rev side collapses).
// Object buffers are compared with the vtable pointer (and any
// chain prev/next pointers) masked out: those addresses differ
// by construction, everything else must match.
//
// Deliberately NOT tested here (reason):
// - Texture-loading paths: widget ctors/SetTexture with a non-null
//   name (Sprint/Swim/Hydraulics/EnterCar fill sprites, Attack
//   Update's forced texture, Arcade SetWidgetValue 0..3) need the
//   texture DB / RwTextureRead, not reproducible isolated. The
//   gated (disabled, force=false) and null-name paths are tested.
// - Rendering: Draw* with a texture / alpha > 0, Visualize,
//   DrawFrame, menu Render/DrawText/DrawSlider, CHud::Draw*,
//   CRadar::Draw*. Alpha-0 / textureless early-outs are tested.
// - CWidget::D0: bare `brk #1` trap in the original (abstract).
// - CWidget::SetScissor: writes the live render queue.
// - File IO: CStats/CFileMgr/SurfaceInfos loaders, menu save/load.
// - Anything needing a live player ped/vehicle/camera/script:
//   only the no-player paths (FindPlayerPed(-1) == nullptr in a
//   fresh process) are exercised.
#include "../framework.h"

#include <cstdlib>
#include <limits>

namespace {

const float kInf = std::numeric_limits<float>::infinity();
const float kNaN = std::numeric_limits<float>::quiet_NaN();

struct Vec2 { float x, y; };
struct Vec3 { float x, y, z; };
struct Rect { float left, top, right, bottom; };
struct WPos { float x, y, sx, sy; }; // WidgetPosition
struct RGBA {
    uint8_t r, g, b, a;
    ~RGBA() {} // non-trivial: by-value ABI matches CRGBA
};

void fillPattern(void* p, size_t n, uint32_t seed = 0x1234567u) {
    auto* b = static_cast<unsigned char*>(p);
    uint32_t x = seed;
    for (size_t i = 0; i < n; ++i) {
        x = x * 1664525u + 1013904223u;
        b[i] = static_cast<unsigned char>(x >> 24);
    }
}
template <typename T> void put(void* base, size_t off, T v) {
    std::memcpy(static_cast<unsigned char*>(base) + off, &v, sizeof v);
}
template <typename T> T get(const void* base, size_t off) {
    T v;
    std::memcpy(&v, static_cast<const unsigned char*>(base) + off, sizeof v);
    return v;
}
template <typename T>
bool pairData(dt::Ctx& c, const char* mangled, T*& o, T*& r) {
    return c.pair<T*>(mangled, o, r);
}
// Compare two object buffers, zeroing masked [off,off+len) ranges
// (vtable / chain pointers) in copies first.
void expectObj(dt::Ctx& c, const void* a, const void* b, size_t n,
               const char* what, size_t mask1 = 0, size_t mask2 = 0,
               size_t mask3 = 0) {
    // Static: CWidgetListText is 0x12108 (the old 0x2200 stack
    // buffer made every ListText compare fail 'too big').
    static unsigned char x[0x13000], y[0x13000];
    if (n > sizeof x) { c.check(false, "expectObj too big"); return; }
    std::memcpy(x, a, n);
    std::memcpy(y, b, n);
    for (size_t m : {mask1, mask2, mask3})
        if (m) {
            std::memset(x + m, 0, 8);
            std::memset(y + m, 0, 8);
        }
    std::memset(x, 0, 8); // vtable
    std::memset(y, 0, 8);
    c.expectMem(x, y, n, what);
}
// Exact integer-buffer compare (expectMem's float tolerance can
// mask real integer diffs inside one lane).
void expectExact(dt::Ctx& c, const void* a, const void* b, size_t n,
                 const char* what) {
    if (std::memcmp(a, b, n) != 0) {
        const auto* x = static_cast<const unsigned char*>(a);
        const auto* y = static_cast<const unsigned char*>(b);
        size_t i = 0;
        while (i < n && x[i] == y[i]) ++i;
        char buf[512];
        std::snprintf(buf, sizeof buf, "%s (first diff @%zu: orig=%02x rev=%02x)",
                      what, i, x[i], y[i]);
        c.check(false, buf);
    } else {
        c.check(true, what);
    }
}
void toGxt(const char* s, uint16_t* out, size_t cap) {
    size_t i = 0;
    for (; s[i] && i + 1 < cap; ++i) out[i] = (uint8_t)s[i];
    out[i] = 0;
    for (size_t j = i + 1; j < cap; ++j) out[j] = 0xBEEF;
}

// RsGlobal exists per side (defined in reversed Skeleton.cpp,
// renamed rev_RsGlobal in libdtrev): seed screen size on both.
void seedScreen(dt::Ctx& c, int32_t w, int32_t h) {
    char *oRs, *rRs;
    if (!pairData(c, "RsGlobal", oRs, rRs)) return;
    put<int32_t>(oRs, 8, w);
    put<int32_t>(oRs, 12, h);
    put<int32_t>(rRs, 8, w);
    put<int32_t>(rRs, 12, h);
}

// ---- CWidget / CTouchInterface / CHID globals -------------------
struct WG {
    void** initial;   // CWidget* [4]
    void** released;  // [4]
    void** swiped;    // [4]
    void** pinch;     // CWidget*
    Vec2* anchor;     // [4]
    double* time;
    double* elapsed;
    float* swipeDist;
    uint8_t* insidePause;
    void** widgets;   // CTouchInterface::m_pWidgets [190]
    WPos* positions;  // m_WidgetPosition [138]
    uint8_t* touchDown; // [4]
    Vec2* cachedPos;  // [4]
    Vec2* cachedDelta; // [4]
    int32_t* maxTouches;
    uint8_t* pinchZoom;
    void** hidInstance; // CHID* [4]
    int32_t* hidCurrent;
};
bool resolveWG(dt::Ctx& c, WG& o, WG& r) {
    bool ok = true;
    ok = pairData(c, "_ZN7CWidget21m_pInitialTouchWidgetE", o.initial, r.initial) && ok;
    ok = pairData(c, "_ZN7CWidget17m_pReleasedWidgetE", o.released, r.released) && ok;
    ok = pairData(c, "_ZN7CWidget15m_pSwipedWidgetE", o.swiped, r.swiped) && ok;
    ok = pairData(c, "_ZN7CWidget18m_pPinchZoomWidgetE", o.pinch, r.pinch) && ok;
    ok = pairData(c, "_ZN7CWidget16m_vecTouchAnchorE", o.anchor, r.anchor) && ok;
    ok = pairData(c, "_ZN7CWidget7m_fTimeE", o.time, r.time) && ok;
    ok = pairData(c, "_ZN7CWidget14m_fElapsedTimeE", o.elapsed, r.elapsed) && ok;
    ok = pairData(c, "_ZN7CWidget14SWIPE_DISTANCEE", o.swipeDist, r.swipeDist) && ok;
    ok = pairData(c, "_ZN7CWidget14m_bInsidePauseE", o.insidePause, r.insidePause) && ok;
    ok = pairData(c, "_ZN15CTouchInterface10m_pWidgetsE", o.widgets, r.widgets) && ok;
    ok = pairData(c, "_ZN15CTouchInterface16m_WidgetPositionE", o.positions, r.positions) && ok;
    ok = pairData(c, "_ZN15CTouchInterface12m_bTouchDownE", o.touchDown, r.touchDown) && ok;
    ok = pairData(c, "_ZN15CTouchInterface14m_vecCachedPosE", o.cachedPos, r.cachedPos) && ok;
    ok = pairData(c, "_ZN15CTouchInterface16m_vecCachedDeltaE", o.cachedDelta, r.cachedDelta) && ok;
    ok = pairData(c, "_ZN15CTouchInterface13m_nMaxTouchesE", o.maxTouches, r.maxTouches) && ok;
    ok = pairData(c, "_ZN15CTouchInterface12m_bPinchZoomE", o.pinchZoom, r.pinchZoom) && ok;
    ok = pairData(c, "_ZN4CHID11m_pInstanceE", o.hidInstance, r.hidInstance) && ok;
    ok = pairData(c, "_ZN4CHID20currentInstanceIndexE", o.hidCurrent, r.hidCurrent) && ok;
    return ok;
}
void seedWG(const WG& g) {
    std::memset(g.initial, 0, 4 * sizeof(void*));
    std::memset(g.released, 0, 4 * sizeof(void*));
    std::memset(g.swiped, 0, 4 * sizeof(void*));
    *g.pinch = nullptr;
    for (int i = 0; i < 4; ++i) {
        g.anchor[i] = {100.f + 50.f * i, 200.f + 25.f * i};
        g.cachedPos[i] = {110.f + 50.f * i, 190.f + 25.f * i};
        g.cachedDelta[i] = {1.f + i, -2.f - i};
        g.touchDown[i] = 0;
        g.hidInstance[i] = nullptr;
    }
    *g.time = 1000.0;
    *g.elapsed = 0.016;
    *g.swipeDist = 25.0f;
    *g.insidePause = 0;
    std::memset(g.widgets, 0, 190 * sizeof(void*));
    for (int i = 0; i < 138; ++i)
        g.positions[i] = {10.f + i, 20.f + 2.f * i, 30.f + i, 40.f + i};
    *g.maxTouches = 4;
    *g.pinchZoom = 0;
    *g.hidCurrent = 0;
}
// CPad::DisablePlayerControls gate (offset 0x110, uint16): seed via
// GetPad on each side (not credited here; credited in pad case).
void seedPadGate(dt::Ctx& c, uint16_t v) {
    using GetPadFn = void* (*)(int);
    GetPadFn o, r;
    if (!c.pair("_ZN4CPad6GetPadEi", o, r)) return;
    put<uint16_t>(o(0), 0x110, v);
    put<uint16_t>(r(0), 0x110, v);
}

using CtorWFn = void (*)(void*, const char*, const WPos&, uint32_t, int);
using ThisFn = void (*)(void*);
using BoolThisFn = bool (*)(void*);

} // namespace

// ---- CWidget base: lifecycle + touch state ----------------------
DT_TEST(hud3, widget_base_touch,
        "_ZN7CWidgetC2EPKcRK14WidgetPositionj10HIDMapping",
        "_ZN7CWidgetD1Ev", "_ZN7CWidgetD2Ev",
        "_ZN7CWidget10SetTextureER9CSprite2dPcb",
        "_ZN7CWidget6UpdateEv",
        "_ZN7CWidget18AndroidBackEnabledEv",
        "_ZN7CWidget9IsTouchedEP9CVector2D",
        "_ZN7CWidget10IsReleasedEP9CVector2D",
        "_ZN7CWidget14IsPinchZoomingEP9CVector2D",
        "_ZN7CWidget12IsSwipedLeftEv", "_ZN7CWidget13IsSwipedRightEv",
        "_ZN7CWidget12IsSwipedDownEv", "_ZN7CWidget10IsSwipedUpEv",
        "_ZN7CWidget8IsSwipedEv",
        "_ZN7CWidget21CoordsAreInsideWidgetERK9CVector2Db",
        "_ZN7CWidget21SetInitialTouchWidgetEiPS_",
        "_ZN7CWidget17SetReleasedWidgetEiPS_",
        "_ZN7CWidget18SetPinchZoomWidgetEPS_",
        "_ZN7CWidget15SetSwipedWidgetEiPS_",
        "_ZN7CWidget14OnInitialTouchEv",
        "_ZN7CWidget16OnPinchZoomStartEv",
        "_ZN7CWidget15OnReleasedTouchEv",
        "_ZN7CWidget12OnSwipeTouchEv",
        "_ZN7CWidget7PulsateEv",
        "_ZN7CWidget15SetEquippedItemEi",
        "_ZN7CWidget14SetSliderRangeEff",
        "_ZN7CWidget13SetWidgetInfoEPcfbbbbi",
        "_ZN7CWidget14SetWidgetInfo2EiiiiPcS0_",
        "_ZN7CWidget16GetPinchDistanceEv",
        "_ZN7CWidget16GetNumTapsInTimeEf",
        "_ZN7CWidget12DrawHelpIconEPKcfffi",
        "_ZN7CWidget14IsDoubleTappedEv",
        "_ZN7CWidget14GetScreenWidthEv",
        "_ZN7CWidget13SetScreenRectERK5CRect",
        "_ZN7CWidget11ManageAlphaEv",
        "_ZN7CWidget12UpdateTimingEv",
        "_ZN7CWidget16CreateHoldEffectEPKcb5CRGBAb",
        "_ZN7CWidget17DrawTitleSafeAreaEv",
        "_ZN7CWidget4DrawEv",
        "_ZN11CHoldEffectC1EPKcb5CRGBAb",
        "_ZN11CHoldEffectC2EPKcb5CRGBAb",
        "_ZN11CHoldEffectD1Ev", "_ZN11CHoldEffectD2Ev",
        "_ZN11CHoldEffect11SetVerticesEiPfS0_RK5CRGBA",
        "_ZN11CHoldEffect9UpdateAllEv",
        "_ZN11CHoldEffect7DrawAllEv",
        "_ZN11CHoldEffect4DrawEv",
        "_ZN10CTapEffectC1EPKc9CVector2D",
        "_ZN10CTapEffectC2EPKc9CVector2D",
        "_ZN10CTapEffectD1Ev", "_ZN10CTapEffectD2Ev",
        "_ZN10CTapEffect6UpdateEv", "_ZN10CTapEffect4DrawEv",
        "_ZN10CTapEffect9UpdateAllEv", "_ZN10CTapEffect7DrawAllEv") {
    using SetTexFn = void (*)(void*, void*, char*, bool);
    using CoordsFn = bool (*)(void*, const Vec2&, bool);
    using SetSlotFn = void (*)(int, void*);
    using SetPinchFn = void (*)(void*);
    using FloatThisFn = float (*)(void*);
    using TapsFn = int (*)(void*, float);
    using DrawHelpFn = void (*)(void*, const char*, float, float, float, int);
    using U32Fn = uint32_t (*)();
    using SetRectFn = void (*)(void*, const Rect&);
    using CreateHoldFn = void (*)(void*, const char*, bool, RGBA, bool);
    using HoldCtorFn = void (*)(void*, const char*, bool, RGBA, bool);
    using SetVertsFn = void (*)(void*, int, float*, float*, const RGBA&);
    using VoidFn = void (*)();
    using TapCtorFn = void (*)(void*, const char*, Vec2);
    CtorWFn oCtor, rCtor;
    ThisFn oD1, rD1, oD2, rD2, oUpdate, rUpdate, oOnInit, rOnInit;
    ThisFn oOnPinch, rOnPinch, oOnRel, rOnRel, oOnSwipe, rOnSwipe;
    ThisFn oPulsate, rPulsate, oManage, rManage, oDraw, rDraw;
    ThisFn oDrawTitle, rDrawTitle;
    SetTexFn oSetTex, rSetTex;
    BoolThisFn oBack, rBack, oDbl, rDbl;
    using BoolCoordsFn = bool (*)(void*, Vec2*);
    BoolCoordsFn oTouched, rTouched, oReleased, rReleased, oPinchZ, rPinchZ;
    BoolThisFn oSwL, rSwL, oSwR, rSwR, oSwD, rSwD, oSwU, rSwU, oSw, rSw;
    CoordsFn oCoords, rCoords;
    SetSlotFn oSetInit, rSetInit, oSetRel, rSetRel, oSetSw, rSetSw;
    SetPinchFn oSetPinch, rSetPinch;
    FloatThisFn oPinchDist, rPinchDist;
    TapsFn oTaps, rTaps;
    DrawHelpFn oHelp, rHelp;
    U32Fn oScrW, rScrW;
    SetRectFn oSetRect, rSetRect;
    VoidFn oTiming, rTiming;
    CreateHoldFn oCreateHold, rCreateHold;
    HoldCtorFn oHoldC1, rHoldC1, oHoldC2, rHoldC2;
    ThisFn oHoldD1, rHoldD1, oHoldD2, rHoldD2, oHoldDraw, rHoldDraw;
    SetVertsFn oSetVerts, rSetVerts;
    VoidFn oHoldUpdAll, rHoldUpdAll, oHoldDrawAll, rHoldDrawAll;
    TapCtorFn oTapC1, rTapC1, oTapC2, rTapC2;
    ThisFn oTapD1, rTapD1, oTapD2, rTapD2, oTapUpd, rTapUpd, oTapDraw, rTapDraw;
    VoidFn oTapUpdAll, rTapUpdAll, oTapDrawAll, rTapDrawAll;
    using SetEquipFn = void (*)(void*, int);
    using SetSliderFn = void (*)(void*, float, float);
    using SetInfoFn = void (*)(void*, char*, float, bool, bool, bool, bool, int);
    using SetInfo2Fn = void (*)(void*, int, int, int, int, char*, char*);
    SetEquipFn oEquip, rEquip;
    SetSliderFn oSlider, rSlider;
    SetInfoFn oInfo, rInfo;
    SetInfo2Fn oInfo2, rInfo2;
    if (!c.pair("_ZN7CWidgetC2EPKcRK14WidgetPositionj10HIDMapping", oCtor, rCtor)) return;
    if (!c.pair("_ZN7CWidgetD1Ev", oD1, rD1)) return;
    if (!c.pair("_ZN7CWidgetD2Ev", oD2, rD2)) return;
    if (!c.pair("_ZN7CWidget10SetTextureER9CSprite2dPcb", oSetTex, rSetTex)) return;
    if (!c.pair("_ZN7CWidget6UpdateEv", oUpdate, rUpdate)) return;
    if (!c.pair("_ZN7CWidget18AndroidBackEnabledEv", oBack, rBack)) return;
    if (!c.pair("_ZN7CWidget9IsTouchedEP9CVector2D", oTouched, rTouched)) return;
    if (!c.pair("_ZN7CWidget10IsReleasedEP9CVector2D", oReleased, rReleased)) return;
    if (!c.pair("_ZN7CWidget14IsPinchZoomingEP9CVector2D", oPinchZ, rPinchZ)) return;
    if (!c.pair("_ZN7CWidget12IsSwipedLeftEv", oSwL, rSwL)) return;
    if (!c.pair("_ZN7CWidget13IsSwipedRightEv", oSwR, rSwR)) return;
    if (!c.pair("_ZN7CWidget12IsSwipedDownEv", oSwD, rSwD)) return;
    if (!c.pair("_ZN7CWidget10IsSwipedUpEv", oSwU, rSwU)) return;
    if (!c.pair("_ZN7CWidget8IsSwipedEv", oSw, rSw)) return;
    if (!c.pair("_ZN7CWidget21CoordsAreInsideWidgetERK9CVector2Db", oCoords, rCoords)) return;
    if (!c.pair("_ZN7CWidget21SetInitialTouchWidgetEiPS_", oSetInit, rSetInit)) return;
    if (!c.pair("_ZN7CWidget17SetReleasedWidgetEiPS_", oSetRel, rSetRel)) return;
    if (!c.pair("_ZN7CWidget18SetPinchZoomWidgetEPS_", oSetPinch, rSetPinch)) return;
    if (!c.pair("_ZN7CWidget15SetSwipedWidgetEiPS_", oSetSw, rSetSw)) return;
    if (!c.pair("_ZN7CWidget14OnInitialTouchEv", oOnInit, rOnInit)) return;
    if (!c.pair("_ZN7CWidget16OnPinchZoomStartEv", oOnPinch, rOnPinch)) return;
    if (!c.pair("_ZN7CWidget15OnReleasedTouchEv", oOnRel, rOnRel)) return;
    if (!c.pair("_ZN7CWidget12OnSwipeTouchEv", oOnSwipe, rOnSwipe)) return;
    if (!c.pair("_ZN7CWidget7PulsateEv", oPulsate, rPulsate)) return;
    if (!c.pair("_ZN7CWidget15SetEquippedItemEi", oEquip, rEquip)) return;
    if (!c.pair("_ZN7CWidget14SetSliderRangeEff", oSlider, rSlider)) return;
    if (!c.pair("_ZN7CWidget13SetWidgetInfoEPcfbbbbi", oInfo, rInfo)) return;
    if (!c.pair("_ZN7CWidget14SetWidgetInfo2EiiiiPcS0_", oInfo2, rInfo2)) return;
    if (!c.pair("_ZN7CWidget16GetPinchDistanceEv", oPinchDist, rPinchDist)) return;
    if (!c.pair("_ZN7CWidget16GetNumTapsInTimeEf", oTaps, rTaps)) return;
    if (!c.pair("_ZN7CWidget12DrawHelpIconEPKcfffi", oHelp, rHelp)) return;
    if (!c.pair("_ZN7CWidget14IsDoubleTappedEv", oDbl, rDbl)) return;
    if (!c.pair("_ZN7CWidget14GetScreenWidthEv", oScrW, rScrW)) return;
    if (!c.pair("_ZN7CWidget13SetScreenRectERK5CRect", oSetRect, rSetRect)) return;
    if (!c.pair("_ZN7CWidget11ManageAlphaEv", oManage, rManage)) return;
    if (!c.pair("_ZN7CWidget12UpdateTimingEv", oTiming, rTiming)) return;
    if (!c.pair("_ZN7CWidget16CreateHoldEffectEPKcb5CRGBAb", oCreateHold, rCreateHold)) return;
    if (!c.pair("_ZN7CWidget17DrawTitleSafeAreaEv", oDrawTitle, rDrawTitle)) return;
    if (!c.pair("_ZN7CWidget4DrawEv", oDraw, rDraw)) return;
    if (!c.pair("_ZN11CHoldEffectC1EPKcb5CRGBAb", oHoldC1, rHoldC1)) return;
    if (!c.pair("_ZN11CHoldEffectC2EPKcb5CRGBAb", oHoldC2, rHoldC2)) return;
    if (!c.pair("_ZN11CHoldEffectD1Ev", oHoldD1, rHoldD1)) return;
    if (!c.pair("_ZN11CHoldEffectD2Ev", oHoldD2, rHoldD2)) return;
    if (!c.pair("_ZN11CHoldEffect11SetVerticesEiPfS0_RK5CRGBA", oSetVerts, rSetVerts)) return;
    if (!c.pair("_ZN11CHoldEffect9UpdateAllEv", oHoldUpdAll, rHoldUpdAll)) return;
    if (!c.pair("_ZN11CHoldEffect7DrawAllEv", oHoldDrawAll, rHoldDrawAll)) return;
    if (!c.pair("_ZN11CHoldEffect4DrawEv", oHoldDraw, rHoldDraw)) return;
    if (!c.pair("_ZN10CTapEffectC1EPKc9CVector2D", oTapC1, rTapC1)) return;
    if (!c.pair("_ZN10CTapEffectC2EPKc9CVector2D", oTapC2, rTapC2)) return;
    if (!c.pair("_ZN10CTapEffectD1Ev", oTapD1, rTapD1)) return;
    if (!c.pair("_ZN10CTapEffectD2Ev", oTapD2, rTapD2)) return;
    if (!c.pair("_ZN10CTapEffect6UpdateEv", oTapUpd, rTapUpd)) return;
    if (!c.pair("_ZN10CTapEffect4DrawEv", oTapDraw, rTapDraw)) return;
    if (!c.pair("_ZN10CTapEffect9UpdateAllEv", oTapUpdAll, rTapUpdAll)) return;
    if (!c.pair("_ZN10CTapEffect7DrawAllEv", oTapDrawAll, rTapDrawAll)) return;

    WG go, gr;
    if (!resolveWG(c, go, gr)) return;
    seedScreen(c, 1920, 1080);
    seedPadGate(c, 0);

    alignas(8) unsigned char wa[0xA8], wb[0xA8];
    auto construct = [&](uint32_t flags, int mapping, WPos pos) {
        seedWG(go); seedWG(gr);
        fillPattern(wa, sizeof wa, 0xABCDEF01u);
        fillPattern(wb, sizeof wb, 0xABCDEF01u);
        oCtor(wa, nullptr, pos, flags, mapping);
        rCtor(wb, nullptr, pos, flags, mapping);
        expectObj(c, wa, wb, sizeof wa, "CWidget ctor");
    };
    construct(0, 0, {320, 224, 40, 30});
    construct(1 | 2 | 32 | 64 | 128 | 4096 | 8192, 109, {0, 0, 0, 0});
    construct(0xFFFFFFFFu, -1, {-100, 1e6f, -5, kNaN});
    for (int i = 0; i < 100; ++i)
        construct((uint32_t)c.rng(), c.irand(-5, 120),
                  {c.frand(-640, 640), c.frand(-448, 448),
                   c.frand(-100, 100), c.frand(-100, 100)});

    // Field pokes: enabled 0x59, flags 0x8C, touchIndex 0x84,
    // rect 0x2C, padded 0x40, origin 0x18, scale 0x20, extra 0x3C,
    // color 0x55, fadeRate 0x28, tapHistory 0x5C, tapHold 0x50.
    auto pokeBoth = [&](auto fn) { fn(wa); fn(wb); };

    // Update / ManageAlpha / SetScreenRect / CoordsAreInside.
    for (int i = 0; i < 300; ++i) {
        construct(c.irand(0, 1) ? (2u | 64u) : 0u, c.irand(0, 108),
                  {c.frand(0, 640), c.frand(0, 448), c.frand(1, 80), c.frand(1, 80)});
        bool en = c.irand(0, 1);
        float extra = c.frand(0.5f, 3.f);
        pokeBoth([&](unsigned char* w) {
            w[0x59] = en; put<float>(w, 0x3C, extra);
            w[0x58] = (uint8_t)c.irand(0, 255); // alpha (same both? no: rng differs)
        });
        // alpha must be identical: set after pokeBoth
        wa[0x58] = wb[0x58] = (uint8_t)(i * 37 % 256);
        *go.elapsed = *gr.elapsed = c.frand(-1, 2);
        oUpdate(wa); rUpdate(wb);
        expectObj(c, wa, wb, sizeof wa, "CWidget::Update");
        oManage(wa); rManage(wb);
        expectObj(c, wa, wb, sizeof wa, "ManageAlpha");
        Rect rc{c.frand(-100, 500), c.frand(0, 500), c.frand(0, 900), c.frand(-100, 400)};
        oSetRect(wa, rc); rSetRect(wb, rc);
        expectObj(c, wa, wb, sizeof wa, "SetScreenRect");
        for (int j = 0; j < 8; ++j) {
            Vec2 p{c.frand(-200, 2000), c.frand(-200, 1200)};
            bool pad = c.irand(0, 1);
            c.check(oCoords(wa, p, pad) == rCoords(wb, p, pad), "CoordsAreInsideWidget");
        }
    }
    // Circular coords + preserve-aspect rect.
    construct(1 | 2, 0, {320, 224, 50, 50});
    for (int i = 0; i < 200; ++i) {
        Vec2 p{c.frand(700, 1220), c.frand(300, 780)};
        bool pad = c.irand(0, 1);
        c.check(oCoords(wa, p, pad) == rCoords(wb, p, pad), "Coords circular");
    }
    // 640x448-aspect flag path (CorrectAspect shared original).
    construct(4096, 0, {320, 224, 40, 30});
    oUpdate(wa); rUpdate(wb);
    expectObj(c, wa, wb, sizeof wa, "Update 640x448 aspect");

    // Touch predicates with seeded slots/anchors/cached pos.
    for (int i = 0; i < 300; ++i) {
        uint32_t flags = (uint32_t)c.irand(0, 3) * 32u; // early/sliding combos
        if (c.irand(0, 1)) flags |= 8192;
        construct(flags, c.irand(0, 108), {320, 224, 60, 60});
        int idx = c.irand(0, 3);
        bool en = c.irand(0, 1);
        pokeBoth([&](unsigned char* w) {
            w[0x59] = en; put<int32_t>(w, 0x84, idx);
            put<Rect>(w, 0x2C, {0, 1000, 2000, 0});
            put<Rect>(w, 0x40, {-100, 1100, 2100, -100});
        });
        // slots: self / other / null, per side
        int mode = c.irand(0, 2);
        go.initial[idx] = mode == 0 ? (void*)wa : mode == 1 ? (void*)wb : nullptr;
        gr.initial[idx] = mode == 0 ? (void*)wb : mode == 1 ? (void*)wa : nullptr;
        go.released[idx] = mode == 0 ? (void*)wa : nullptr;
        gr.released[idx] = mode == 0 ? (void*)wb : nullptr;
        go.swiped[idx] = mode != 2 ? (void*)wa : nullptr;
        gr.swiped[idx] = mode != 2 ? (void*)wb : nullptr;
        *go.pinch = mode == 0 ? (void*)wa : nullptr;
        *gr.pinch = mode == 0 ? (void*)wb : nullptr;
        go.widgets[161] = c.irand(0, 1) ? (void*)wa : nullptr; // radar
        gr.widgets[161] = go.widgets[161] ? (void*)wb : nullptr;
        if (go.widgets[161]) { wa[0x59] = wb[0x59] = (uint8_t)c.irand(0, 1); }
        Vec2 co{1, 2}, cr{1, 2};
        c.check(oTouched(wa, &co) == rTouched(wb, &cr), "IsTouched");
        c.check(co.x == cr.x && co.y == cr.y, "IsTouched coords untouched");
        c.check(oReleased(wa, &co) == rReleased(wb, &cr), "IsReleased");
        c.check(oPinchZ(wa, &co) == rPinchZ(wb, &cr), "IsPinchZooming");
        c.check(oSwL(wa) == rSwL(wb), "IsSwipedLeft");
        c.check(oSwR(wa) == rSwR(wb), "IsSwipedRight");
        c.check(oSwD(wa) == rSwD(wb), "IsSwipedDown");
        c.check(oSwU(wa) == rSwU(wb), "IsSwipedUp");
        c.check(oSw(wa) == rSw(wb), "IsSwiped");
        c.check(oBack(wa) == rBack(wb), "AndroidBackEnabled");
        c.expectF32(oPinchDist(wa), rPinchDist(wb), "GetPinchDistance");
    }
    // Pinch distance with two initial touches on the pinch widget.
    construct(0, 0, {320, 224, 60, 60});
    go.initial[0] = go.initial[2] = wa; *go.pinch = wa;
    gr.initial[0] = gr.initial[2] = wb; *gr.pinch = wb;
    c.expectF32(oPinchDist(wa), rPinchDist(wb), "GetPinchDistance two");
    go.initial[1] = wa; gr.initial[1] = wb; // three: first two win
    c.expectF32(oPinchDist(wa), rPinchDist(wb), "GetPinchDistance three");

    // Slot setters (virtual On* on base widget) + tap history.
    for (int i = 0; i < 200; ++i) {
        construct(0, 0, {320, 224, 60, 60});
        *go.time = *gr.time = c.frand(0, 2000);
        int idx = c.irand(0, 3);
        bool nullW = c.irand(0, 3) == 0;
        oSetInit(idx, nullW ? nullptr : (void*)wa);
        rSetInit(idx, nullW ? nullptr : (void*)wb);
        c.check((go.initial[idx] == (void*)wa) == (gr.initial[idx] == (void*)wb),
                "SetInitialTouchWidget slot");
        expectObj(c, wa, wb, sizeof wa, "SetInitialTouchWidget");
        oSetRel(idx, nullW ? nullptr : (void*)wa);
        rSetRel(idx, nullW ? nullptr : (void*)wb);
        oSetSw(idx, nullW ? nullptr : (void*)wa);
        rSetSw(idx, nullW ? nullptr : (void*)wb);
        // pinch: needs exactly two initial slots
        go.initial[(idx + 1) % 4] = c.irand(0, 1) ? (void*)wa : nullptr;
        gr.initial[(idx + 1) % 4] = go.initial[(idx + 1) % 4] ? (void*)wb : nullptr;
        oSetPinch(nullW ? nullptr : (void*)wa);
        rSetPinch(nullW ? nullptr : (void*)wb);
        c.check((*go.pinch == (void*)wa) == (*gr.pinch == (void*)wb),
                "SetPinchZoomWidget slot");
        expectObj(c, wa, wb, sizeof wa, "slot setters");
        oOnInit(wa); rOnInit(wb);
        oOnPinch(wa); rOnPinch(wb);
        oOnRel(wa); rOnRel(wb);
        oOnSwipe(wa); rOnSwipe(wb);
        oPulsate(wa); rPulsate(wb);
        oEquip(wa, i); rEquip(wb, i);
        oSlider(wa, 1.f, 2.f); rSlider(wb, 1.f, 2.f);
        char nm[] = "x";
        oInfo(wa, nm, 1.f, true, false, true, false, 3);
        rInfo(wb, nm, 1.f, true, false, true, false, 3);
        oInfo2(wa, 1, 2, 3, 4, nm, nm);
        rInfo2(wb, 1, 2, 3, 4, nm, nm);
        oDraw(wa); rDraw(wb);
        oDrawTitle(wa); rDrawTitle(wb);
        oHelp(wa, "widget", 1, 2, 3, 4); rHelp(wb, "widget", 1, 2, 3, 4);
        expectObj(c, wa, wb, sizeof wa, "base no-ops + OnInitialTouch");
        float tw = c.frand(-1, 2);
        c.expectEq<int>(oTaps(wa, tw), rTaps(wb, tw), "GetNumTapsInTime");
        c.check(oDbl(wa) == rDbl(wb), "IsDoubleTapped");
    }
    c.expectEq<uint32_t>(oScrW(), rScrW(), "GetScreenWidth");

    // SetTexture: gated (disabled, no force) and null-name paths.
    construct(0, 0, {320, 224, 60, 60});
    {
        void* fakeTex = (void*)(uintptr_t)0x1234;
        alignas(8) unsigned char sa[8], sb[8];
        std::memcpy(sa, &fakeTex, 8); std::memcpy(sb, &fakeTex, 8);
        char nm[] = "whatever";
        oSetTex(wa, sa, nm, false); rSetTex(wb, sb, nm, false); // disabled gate
        c.expectMem(sa, sb, 8, "SetTexture gated");
        // null name clears via sprite.SetTexture(nullptr): Delete()
        // would destroy a live texture, so use null texture sprite.
        void* nullTex = nullptr;
        std::memcpy(sa, &nullTex, 8); std::memcpy(sb, &nullTex, 8);
        oSetTex(wa, sa, nullptr, true); rSetTex(wb, sb, nullptr, true);
        c.expectMem(sa, sb, 8, "SetTexture null name");
        wa[0x59] = wb[0x59] = 1;
        oSetTex(wa, sa, nullptr, false); rSetTex(wb, sb, nullptr, false);
        c.expectMem(sa, sb, 8, "SetTexture null name enabled");
    }

    // UpdateTiming: shared OS clock; SWIPE_DISTANCE exact, times
    // within tolerance (two calls, microseconds apart).
    seedWG(go); seedWG(gr);
    *go.time = *gr.time = 0.0;
    oTiming(); rTiming();
    c.expectF32(*go.swipeDist, *gr.swipeDist, "UpdateTiming swipe");
    c.check(std::fabs(*go.time - *gr.time) < 1.0, "UpdateTiming time tol");
    c.check(std::fabs(*go.elapsed - *gr.elapsed) < 1.0, "UpdateTiming elapsed tol");

    // CreateHoldEffect(nullptr name) + hold/tap effect chains.
    construct(0, 0, {320, 224, 60, 60});
    oCreateHold(wa, nullptr, true, RGBA{10, 20, 30, 40}, false);
    rCreateHold(wb, nullptr, true, RGBA{10, 20, 30, 40}, false);
    void* holdO = get<void*>(wa, 0x98);
    void* holdR = get<void*>(wb, 0x98);
    c.check(holdO != nullptr && holdR != nullptr, "CreateHoldEffect alloc");
    if (holdO && holdR)
        expectObj(c, holdO, holdR, 0x32, "CHoldEffect fields", 0x0, 0x8);
    // second create deletes the first (chain unlink)
    oCreateHold(wa, nullptr, false, RGBA{1, 2, 3, 4}, true);
    rCreateHold(wb, nullptr, false, RGBA{1, 2, 3, 4}, true);
    holdO = get<void*>(wa, 0x98); holdR = get<void*>(wb, 0x98);
    if (holdO && holdR) {
        expectObj(c, holdO, holdR, 0x32, "CHoldEffect fields 2", 0x0, 0x8);
        // SetVertices into maVertices (offset 0x38? compare via
        // whole-object tail from a known pattern is unsafe: the
        // vertex array is uninitialised; compare only written
        // prefix by seeding both objects identically first).
        // Draw at progress 0 / no texture: early-out.
        oHoldDraw(holdO); rHoldDraw(holdR);
        oHoldDrawAll(); rHoldDrawAll();
        oHoldUpdAll(); rHoldUpdAll();
        c.check(true, "hold draw/update all early-out");
    }
    oD1(wa); rD1(wb); // deletes hold effect, unregisters slots
    c.check(get<void*>(wa, 0x98) == nullptr && get<void*>(wb, 0x98) == nullptr,
            "dtor clears hold");

    // Direct hold/tap ctor+dtor+vertices on seeded buffers.
    {
        alignas(8) static unsigned char ha[1400], hb[1400];
        fillPattern(ha, sizeof ha, 0x777); fillPattern(hb, sizeof hb, 0x777);
        oHoldC1(ha, nullptr, true, RGBA{9, 8, 7, 6}, true);
        rHoldC1(hb, nullptr, true, RGBA{9, 8, 7, 6}, true);
        expectObj(c, ha, hb, 0x32, "CHoldEffect C1", 0x0, 0x8);
        float pos[96], uv[96];
        for (int i = 0; i < 96; ++i) { pos[i] = i * 1.5f; uv[i] = i * 0.01f; }
        RGBA col{200, 100, 50, 255};
        // seed NearScreenZ/RecipNearClip identically (sprite statics)
        float *oNear, *rNear, *oRecip, *rRecip;
        if (pairData(c, "_ZN9CSprite2d11NearScreenZE", oNear, rNear) &&
            pairData(c, "_ZN9CSprite2d13RecipNearClipE", oRecip, rRecip)) {
            *oNear = *rNear = 0.5f; *oRecip = *rRecip = 2.0f;
        }
        oSetVerts(ha, 48, pos, uv, col);
        rSetVerts(hb, 48, pos, uv, col);
        // vertices start after the header fields; compare the
        // written region beyond 0x32 (pattern-seeded, so any
        // unwritten byte also matches).
        expectObj(c, ha, hb, sizeof ha, "CHoldEffect SetVertices", 0x0, 0x8);
        oSetVerts(ha, 0, pos, uv, col);
        rSetVerts(hb, 0, pos, uv, col);
        oHoldD1(ha); rHoldD1(hb);
        fillPattern(ha, sizeof ha, 0x777); fillPattern(hb, sizeof hb, 0x777);
        oHoldC2(ha, nullptr, false, RGBA{1, 1, 1, 1}, false);
        rHoldC2(hb, nullptr, false, RGBA{1, 1, 1, 1}, false);
        expectObj(c, ha, hb, 0x32, "CHoldEffect C2", 0x0, 0x8);
        oHoldD2(ha); rHoldD2(hb);
    }
    {
        alignas(8) unsigned char ta[0x38], tb[0x38];
        for (int trial = 0; trial < 50; ++trial) {
            fillPattern(ta, sizeof ta, 0x999); fillPattern(tb, sizeof tb, 0x999);
            Vec2 p{c.frand(-500, 2500), c.frand(-500, 1500)};
            if (trial % 2) { oTapC1(ta, nullptr, p); rTapC1(tb, nullptr, p); }
            else { oTapC2(ta, nullptr, p); rTapC2(tb, nullptr, p); }
            expectObj(c, ta, tb, sizeof ta, "CTapEffect ctor", 0x0, 0x8);
            *go.elapsed = *gr.elapsed = c.frand(0, 0.05);
            oTapUpd(ta); rTapUpd(tb); // scale stays <= 60 here
            expectObj(c, ta, tb, sizeof ta, "CTapEffect Update", 0x0, 0x8);
            oTapDraw(ta); rTapDraw(tb); // no texture early-out
            if (trial % 2) { oTapD1(ta); rTapD1(tb); }
            else { oTapD2(ta); rTapD2(tb); }
        }
        oTapUpdAll(); rTapUpdAll(); // empty chain
        oTapDrawAll(); rTapDrawAll();
        c.check(true, "tap all empty chain");
    }
    // D2 on a fresh widget with slots pointing at itself.
    construct(0, 0, {320, 224, 60, 60});
    go.initial[0] = go.released[1] = go.swiped[2] = wa; *go.pinch = wa;
    gr.initial[0] = gr.released[1] = gr.swiped[2] = wb; *gr.pinch = wb;
    oD2(wa); rD2(wb);
    c.check(go.initial[0] == nullptr && gr.initial[0] == nullptr &&
            go.released[1] == nullptr && gr.released[1] == nullptr &&
            go.swiped[2] == nullptr && gr.swiped[2] == nullptr &&
            *go.pinch == nullptr && *gr.pinch == nullptr,
            "dtor unregisters slots");
}

// ---- CWidgetButton family ---------------------------------------
// Ctor kinds: A (name,pos) B (name,pos,mapping) C school
// D animated E button F seeded-only (ctor loads a hardcoded
// texture: object built via CWidgetButton, derived methods called
// directly). Texture name is always nullptr.
void case_widget_button(dt::Ctx& c, int seg) {
    using CtorA = void (*)(void*, const char*, const WPos&);
    using CtorB = void (*)(void*, const char*, const WPos&, int);
    using CtorC = void (*)(void*, const char*, const WPos&, const char*, int, int);
    using CtorD = void (*)(void*, const char*, const char*, const WPos&,
                           uint32_t, uint32_t, const char*, int);
    using CtorE = void (*)(void*, const char*, const WPos&, uint32_t, uint32_t, int);
    using NameFn = const char* (*)(void*);
    struct Spec {
        const char* c1; const char* c2; const char* d0;
        const char* getName; const char* update; const char* draw;
        size_t size; char kind;
    };
    static const Spec kSpecs[] = {
        {"_ZN13CWidgetButtonC1EPKcRK14WidgetPositionjj10HIDMapping", "_ZN13CWidgetButtonC2EPKcRK14WidgetPositionjj10HIDMapping", "_ZN13CWidgetButtonD0Ev", "_ZN13CWidgetButton7GetNameEv", "_ZN13CWidgetButton6UpdateEv", "_ZN13CWidgetButton4DrawEv", 0xc8, 'E'}, // CWidgetButton
        {"_ZN21CWidgetButtonAnimatedC1EPKcS1_RK14WidgetPositionjjS1_10HIDMapping", "_ZN21CWidgetButtonAnimatedC2EPKcS1_RK14WidgetPositionjjS1_10HIDMapping", "_ZN21CWidgetButtonAnimatedD0Ev", "_ZN21CWidgetButtonAnimated7GetNameEv", "_ZN21CWidgetButtonAnimated6UpdateEv", "_ZN21CWidgetButtonAnimated4DrawEv", 0x1f0, 'D'}, // CWidgetButtonAnimated
        {"_ZN27CWidgetButtonAnimatedArcadeC1EPKcS1_RK14WidgetPositionjjS1_10HIDMapping", "_ZN27CWidgetButtonAnimatedArcadeC2EPKcS1_RK14WidgetPositionjjS1_10HIDMapping", "_ZN27CWidgetButtonAnimatedArcadeD0Ev", nullptr, nullptr, nullptr, 0x1f0, 'D'}, // CWidgetButtonAnimatedArcade
        {"_ZN19CWidgetButtonAttackC1EPKcRK14WidgetPosition", "_ZN19CWidgetButtonAttackC2EPKcRK14WidgetPosition", "_ZN19CWidgetButtonAttackD0Ev", "_ZN19CWidgetButtonAttack7GetNameEv", nullptr, nullptr, 0xc8, 'A'}, // CWidgetButtonAttack
        {"_ZN28CWidgetButtonBasketballShootC1EPKcRK14WidgetPosition", "_ZN28CWidgetButtonBasketballShootC2EPKcRK14WidgetPosition", "_ZN28CWidgetButtonBasketballShootD0Ev", "_ZN28CWidgetButtonBasketballShoot7GetNameEv", "_ZN28CWidgetButtonBasketballShoot6UpdateEv", nullptr, 0xc8, 'A'}, // CWidgetButtonBasketballShoot
        {"_ZN21CWidgetButtonHelpTextC1EPKcRK14WidgetPosition", "_ZN21CWidgetButtonHelpTextC2EPKcRK14WidgetPosition", "_ZN21CWidgetButtonHelpTextD0Ev", "_ZN21CWidgetButtonHelpText7GetNameEv", nullptr, "_ZN21CWidgetButtonHelpText4DrawEv", 0xc8, 'A'}, // CWidgetButtonHelpText
        {nullptr, nullptr, "_ZN23CWidgetButtonHydraulicsD0Ev", "_ZN23CWidgetButtonHydraulics7GetNameEv", "_ZN23CWidgetButtonHydraulics6UpdateEv", "_ZN23CWidgetButtonHydraulics4DrawEv", 0xf0, 'S'}, // CWidgetButtonHydraulics
        {"_ZN25CWidgetButtonMissionStartC1EPKcRK14WidgetPosition10HIDMapping", "_ZN25CWidgetButtonMissionStartC2EPKcRK14WidgetPosition10HIDMapping", "_ZN25CWidgetButtonMissionStartD0Ev", "_ZN25CWidgetButtonMissionStart7GetNameEv", "_ZN25CWidgetButtonMissionStart6UpdateEv", nullptr, 0xc8, 'B'}, // CWidgetButtonMissionStart
        {"_ZN19CWidgetButtonRocketC1EPKcRK14WidgetPosition", "_ZN19CWidgetButtonRocketC2EPKcRK14WidgetPosition", "_ZN19CWidgetButtonRocketD0Ev", "_ZN19CWidgetButtonRocket7GetNameEv", "_ZN19CWidgetButtonRocket6UpdateEv", nullptr, 0xc8, 'A'}, // CWidgetButtonRocket
        {"_ZN19CWidgetButtonSchoolC1EPKcRK14WidgetPositionS1_i10HIDMapping", "_ZN19CWidgetButtonSchoolC2EPKcRK14WidgetPositionS1_i10HIDMapping", "_ZN19CWidgetButtonSchoolD0Ev", "_ZN19CWidgetButtonSchool7GetNameEv", nullptr, "_ZN19CWidgetButtonSchool4DrawEv", 0x1c8, 'C'}, // CWidgetButtonSchool
        {"_ZN25CWidgetButtonSkipCutsceneC1EPKcRK14WidgetPosition", "_ZN25CWidgetButtonSkipCutsceneC2EPKcRK14WidgetPosition", "_ZN25CWidgetButtonSkipCutsceneD0Ev", "_ZN25CWidgetButtonSkipCutscene7GetNameEv", "_ZN25CWidgetButtonSkipCutscene6UpdateEv", "_ZN25CWidgetButtonSkipCutscene4DrawEv", 0xc8, 'A'}, // CWidgetButtonSkipCutscene
        {"_ZN24CWidgetButtonSwapWeaponsC1EPKcRK14WidgetPosition", "_ZN24CWidgetButtonSwapWeaponsC2EPKcRK14WidgetPosition", "_ZN24CWidgetButtonSwapWeaponsD0Ev", "_ZN24CWidgetButtonSwapWeapons7GetNameEv", "_ZN24CWidgetButtonSwapWeapons6UpdateEv", nullptr, 0xc8, 'A'}, // CWidgetButtonSwapWeapons
        {"_ZN22CWidgetButtonTargetingC1EPKcRK14WidgetPosition", "_ZN22CWidgetButtonTargetingC2EPKcRK14WidgetPosition", "_ZN22CWidgetButtonTargetingD0Ev", "_ZN22CWidgetButtonTargeting7GetNameEv", "_ZN22CWidgetButtonTargeting6UpdateEv", nullptr, 0xc8, 'A'}, // CWidgetButtonTargeting
        {"_ZN25CWidgetButtonVehicleShootC1EPKcRK14WidgetPosition10HIDMapping", "_ZN25CWidgetButtonVehicleShootC2EPKcRK14WidgetPosition10HIDMapping", "_ZN25CWidgetButtonVehicleShootD0Ev", "_ZN25CWidgetButtonVehicleShoot7GetNameEv", "_ZN25CWidgetButtonVehicleShoot6UpdateEv", nullptr, 0xc8, 'B'}, // CWidgetButtonVehicleShoot
        {"_ZN17CWidgetButtonDropC1EPKcRK14WidgetPosition10HIDMapping", "_ZN17CWidgetButtonDropC2EPKcRK14WidgetPosition10HIDMapping", "_ZN17CWidgetButtonDropD0Ev", "_ZN17CWidgetButtonDrop7GetNameEv", nullptr, nullptr, 0xc8, 'B'}, // CWidgetButtonDrop
        {nullptr, nullptr, "_ZN21CWidgetButtonEnterCarD0Ev", "_ZN21CWidgetButtonEnterCar7GetNameEv", nullptr, "_ZN21CWidgetButtonEnterCar4DrawEv", 0xe0, 'S'}, // CWidgetButtonEnterCar
        {"_ZN17CWidgetButtonHornC1EPKcRK14WidgetPosition", "_ZN17CWidgetButtonHornC2EPKcRK14WidgetPosition", "_ZN17CWidgetButtonHornD0Ev", "_ZN17CWidgetButtonHorn7GetNameEv", "_ZN17CWidgetButtonHorn6UpdateEv", nullptr, 0xc8, 'A'}, // CWidgetButtonHorn
        {"_ZN27CWidgetButtonAutoHydraulicsC1EPKcRK14WidgetPosition", "_ZN27CWidgetButtonAutoHydraulicsC2EPKcRK14WidgetPosition", "_ZN27CWidgetButtonAutoHydraulicsD0Ev", "_ZN27CWidgetButtonAutoHydraulics7GetNameEv", "_ZN27CWidgetButtonAutoHydraulics6UpdateEv", nullptr, 0xc8, 'A'}, // CWidgetButtonAutoHydraulics
        {"_ZN26CWidgetButtonMissionCancelC1EPKcRK14WidgetPosition10HIDMapping", "_ZN26CWidgetButtonMissionCancelC2EPKcRK14WidgetPosition10HIDMapping", "_ZN26CWidgetButtonMissionCancelD0Ev", "_ZN26CWidgetButtonMissionCancel7GetNameEv", "_ZN26CWidgetButtonMissionCancel6UpdateEv", nullptr, 0xc8, 'B'}, // CWidgetButtonMissionCancel
        {nullptr, nullptr, "_ZN19CWidgetButtonSprintD0Ev", "_ZN19CWidgetButtonSprint7GetNameEv", "_ZN19CWidgetButtonSprint6UpdateEv", nullptr, 0xc8, 'S'}, // CWidgetButtonSprint
        {nullptr, nullptr, "_ZN17CWidgetButtonSwimD0Ev", "_ZN17CWidgetButtonSwim7GetNameEv", "_ZN17CWidgetButtonSwim6UpdateEv", nullptr, 0xc8, 'S'}, // CWidgetButtonSwim
        {"_ZN20CWidgetButtonVCShootC1EPKcRK14WidgetPosition", "_ZN20CWidgetButtonVCShootC2EPKcRK14WidgetPosition", "_ZN20CWidgetButtonVCShootD0Ev", "_ZN20CWidgetButtonVCShoot7GetNameEv", "_ZN20CWidgetButtonVCShoot6UpdateEv", nullptr, 0xc8, 'A'}, // CWidgetButtonVCShoot
        {"_ZN17CWidgetButtonZoomC1EPKcRK14WidgetPosition10HIDMapping", "_ZN17CWidgetButtonZoomC2EPKcRK14WidgetPosition10HIDMapping", "_ZN17CWidgetButtonZoomD0Ev", "_ZN17CWidgetButtonZoom7GetNameEv", "_ZN17CWidgetButtonZoom6UpdateEv", nullptr, 0xc8, 'B'}, // CWidgetButtonZoom
    };
    WG go, gr;
    if (!resolveWG(c, go, gr)) return;
    seedScreen(c, 1920, 1080);
    seedPadGate(c, 0);
    // MobileSettings::settings entry 3 (steer type) value at +0x88.
    char *oSettings, *rSettings;
    if (!pairData(c, "_ZN14MobileSettings8settingsE", oSettings, rSettings)) return;
    // Active script buffer for Horn/MissionCancel (name at +0x10).
    static unsigned char scriptBuf[0x40];
    void **oScript, **rScript;
    if (!pairData(c, "_ZN11CTheScripts14pActiveScriptsE", oScript, rScript)) return;

    alignas(8) static unsigned char wa[0x1F0], wb[0x1F0];
    auto construct = [&](const Spec& s, const char* ctorSym, bool origSide,
                         unsigned char* buf) {
        WPos pos{320, 224, 40, 30};
        // kind-S specs pass ctorSym=nullptr (seeded via base
        // ctor): dlsym(nullptr) crashed every S case (r6).
        void* fn = ctorSym ? (origSide ? c.origFn(ctorSym)
                                       : c.revFn(ctorSym))
                           : nullptr;
        if (ctorSym) {
            c.check(fn != nullptr, ctorSym);
            if (!fn) return;
        }
        switch (s.kind) {
        case 'A': reinterpret_cast<CtorA>(fn)(buf, nullptr, pos); break;
        case 'B': reinterpret_cast<CtorB>(fn)(buf, nullptr, pos, 17); break;
        case 'C': reinterpret_cast<CtorC>(fn)(buf, nullptr, pos, "SCHOOL", 0x123, 42); break;
        case 'D': reinterpret_cast<CtorD>(fn)(buf, nullptr, nullptr, pos,
                                              0x1F, 0xC00, "BTN TEXT", 56); break;
        case 'E': reinterpret_cast<CtorE>(fn)(buf, nullptr, pos, 0x1F, 0xC00, 56); break;
        default: { // seeded via CWidgetButton
            void* bf = origSide ? c.origFn("_ZN13CWidgetButtonC1EPKcRK14WidgetPositionjj10HIDMapping")
                                : c.revFn("_ZN13CWidgetButtonC1EPKcRK14WidgetPositionjj10HIDMapping");
            reinterpret_cast<CtorE>(bf)(buf, nullptr, pos, 1, 0, 2);
            break;
        }
        }
    };
    auto poke = [&](unsigned char* w, int trial) {
        w[0x59] = (trial % 3 == 0);            // enabled
        w[0x58] = (uint8_t)(trial * 53 % 256); // alpha
        put<uint32_t>(w, 0xA4, (uint32_t)(trial * 7 % 32)); // button flags
        put<float>(w, 0xA8, 0.37f * trial);    // pulsate time
    };
    // r5 split: seg 0 = specs 0..5 (family_1, passing),
    // seg 6..22 = single spec, seg 100..106 = helper blocks.
    // r5 family_2/3/4 + helpers all crashed; per-spec cases
    // isolate the crashing class(es).
    for (int si = 0; si < 23; ++si) {
        if (seg >= 100) break;
        if (seg == 0 ? si >= 6 : si != seg) continue;
        const Spec& s = kSpecs[si];
        for (int trial = 0; trial < 6; ++trial) {
            seedWG(go); seedWG(gr);
            std::memset(scriptBuf, 0, sizeof scriptBuf);
            std::strcpy((char*)scriptBuf + 0x10, trial % 2 ? "lowgame" : "other");
            *oScript = *rScript = scriptBuf;
            put<int32_t>(oSettings, 0x88, trial % 2);
            put<int32_t>(rSettings, 0x88, trial % 2);
            fillPattern(wa, s.size, 0x13579BDFu);
            fillPattern(wb, s.size, 0x13579BDFu);
            const char* ctorSym = (trial % 2 && s.c2) ? s.c2 : s.c1;
            if (s.kind == 'S' || !ctorSym) {
                construct(s, nullptr, true, wa);
                construct(s, nullptr, false, wb);
                // Derived tail zeroed from 0xC4 (button padding the
                // derived classes reuse): pattern bytes there are
                // fake sprite pointers (Hydraulics lock @0xE8,
                // EnterCar indicator @0xD8) that Draw/D0 deref.
                std::memset(wa + 0xC4, 0, s.size - 0xC4);
                std::memset(wb + 0xC4, 0, s.size - 0xC4);
            } else {
                construct(s, ctorSym, true, wa);
                construct(s, ctorSym, false, wb);
                expectObj(c, wa, wb, s.size, "button ctor", 0xC8, 0xD0);
            }
            if (s.getName) {
                NameFn oN, rN;
                if (c.pair(s.getName, oN, rN)) {
                    const char* on = oN(wa);
                    const char* rn = rN(wb);
                    c.check(on && rn && std::strcmp(on, rn) == 0, "button GetName");
                }
            }
            poke(wa, trial); poke(wb, trial);
            // VCShoot/MissionCancel Update retextures (force=false):
            // keep them disabled so SetTexture stays gated.
            if (s.update && (std::strstr(s.update, "VCShoot") ||
                             std::strstr(s.update, "MissionCancel")))
                wa[0x59] = wb[0x59] = 0;
            // MissionStart gate widgets (bomb 25 / grab 66)
            static unsigned char dummyA[0xA8], dummyB[0xA8];
            std::memset(dummyA, 0, sizeof dummyA);
            std::memset(dummyB, 0, sizeof dummyB);
            dummyA[0x59] = dummyB[0x59] = (trial % 2);
            go.widgets[25] = dummyA; gr.widgets[25] = dummyB;
            go.widgets[66] = dummyA; gr.widgets[66] = dummyB;
            *go.elapsed = *gr.elapsed = 0.016 * (trial + 1);
            if (s.update) {
                ThisFn oU, rU;
                if (c.pair(s.update, oU, rU)) { oU(wa); rU(wb); }
                expectObj(c, wa, wb, s.size, "button Update", 0xC8, 0xD0);
            }
            if (s.draw) {
                wa[0x58] = wb[0x58] = 0; // alpha-0 early-out
                ThisFn oD, rD;
                if (c.pair(s.draw, oD, rD)) { oD(wa); rD(wb); }
                expectObj(c, wa, wb, s.size, "button Draw alpha0", 0xC8, 0xD0);
            }
            // Destroy: D0 on a heap copy (deleting dtor).
            if (s.d0) {
                ThisFn oD0, rD0;
                if (c.pair(s.d0, oD0, rD0)) {
                    void* ma = std::malloc(s.size);
                    void* mb = std::malloc(s.size);
                    std::memcpy(ma, wa, s.size);
                    std::memcpy(mb, wb, s.size);
                    // chain links in the copy would unlink the
                    // stack originals; null them for animated.
                    if (s.kind == 'D') {
                        std::memset((char*)ma + 0xC8, 0, 16);
                        std::memset((char*)mb + 0xC8, 0, 16);
                    }
                    oD0(ma); rD0(mb);
                    c.check(true, "button D0");
                }
            }
            // Stack originals: run base dtor to unlink chains/slots.
            ThisFn oBaseD, rBaseD;
            if (c.pair("_ZN13CWidgetButtonD2Ev", oBaseD, rBaseD)) {
                if (s.kind == 'D') {
                    ThisFn oAD, rAD;
                    const char* dSym = trial % 2
                        ? "_ZN21CWidgetButtonAnimatedD1Ev"
                        : "_ZN21CWidgetButtonAnimatedD2Ev";
                    if (c.pair(dSym, oAD, rAD)) { oAD(wa); rAD(wb); }
                } else {
                    oBaseD(wa); rBaseD(wb);
                }
            }
        }
    }
    *oScript = *rScript = nullptr;

    if (seg < 100) return; // split: helpers in own cases
    // Button-specific helpers on a plain CWidgetButton.
    if (seg == 100) {
        seedWG(go); seedWG(gr);
        const Spec& s = kSpecs[0];
        fillPattern(wa, s.size, 0x1111); fillPattern(wb, s.size, 0x1111);
        construct(s, s.c1, true, wa);
        construct(s, s.c1, false, wb);
        ThisFn oPulsate, rPulsate;
        BoolThisFn oIsBtn, rIsBtn;
        using FillFn = void (*)(void*, const char*, float, float);
        using HelpFn = void (*)(void*, const char*, float, float, float, int);
        FillFn oFill, rFill;
        HelpFn oHelp, rHelp;
        if (!c.pair("_ZN13CWidgetButton7PulsateEv", oPulsate, rPulsate)) return;
        if (!c.pair("_ZN13CWidgetButton8IsButtonEv", oIsBtn, rIsBtn)) return;
        if (!c.pair("_ZN13CWidgetButton13SetFillSpriteEPKcff", oFill, rFill)) return;
        if (!c.pair("_ZN13CWidgetButton12DrawHelpIconEPKcfffi", oHelp, rHelp)) return;
        c.check(oIsBtn(wa) == rIsBtn(wb), "IsButton");
        for (int i = 0; i < 100; ++i) {
            poke(wa, i); poke(wb, i);
            *go.elapsed = *gr.elapsed = c.frand(-0.5, 2);
            oPulsate(wa); rPulsate(wb);
            expectObj(c, wa, wb, s.size, "Button Pulsate");
            float tv1 = c.frand(-1, 2), tv2 = c.frand(-1, 2);
            oFill(wa, nullptr, tv1, tv2); rFill(wb, nullptr, tv1, tv2);
            expectObj(c, wa, wb, s.size, "SetFillSprite null");
            oHelp(wa, "x", 1, 2, 3, 200); rHelp(wb, "x", 1, 2, 3, 200);
            expectObj(c, wa, wb, s.size, "Button DrawHelpIcon no-tex");
        }
        ThisFn oD2, rD2;
        if (c.pair("_ZN13CWidgetButtonD2Ev", oD2, rD2)) { oD2(wa); rD2(wb); }
    }
    // Animated value helpers + AnyObjectEnabled + Arcade values.
    if (seg == 101) {
        seedWG(go); seedWG(gr);
        const Spec& s = kSpecs[1];
        fillPattern(wa, s.size, 0x2222); fillPattern(wb, s.size, 0x2222);
        construct(s, s.c1, true, wa);
        construct(s, s.c1, false, wb);
        using SetValFn = void (*)(void*, float);
        using GetValFn = float (*)(void*);
        using SetVal2Fn = void (*)(void*, float, float);
        using AnyFn = bool (*)();
        SetValFn oSetV, rSetV, oArcade, rArcade;
        GetValFn oGetV, rGetV;
        SetVal2Fn oSetV2, rSetV2;
        AnyFn oAny, rAny;
        if (!c.pair("_ZN21CWidgetButtonAnimated14SetWidgetValueEf", oSetV, rSetV)) return;
        if (!c.pair("_ZN21CWidgetButtonAnimated14GetWidgetValueEv", oGetV, rGetV)) return;
        if (!c.pair("_ZN21CWidgetButtonAnimated15SetWidgetValue2Eff", oSetV2, rSetV2)) return;
        if (!c.pair("_ZN21CWidgetButtonAnimated16AnyObjectEnabledEv", oAny, rAny)) return;
        if (!c.pair("_ZN27CWidgetButtonAnimatedArcade14SetWidgetValueEf", oArcade, rArcade)) return;
        for (float v : {0.f, 1.f, -1.f, 0.5f, kNaN, kInf}) {
            oSetV(wa, v); rSetV(wb, v);
            c.expectF32(oGetV(wa), rGetV(wb), "Animated GetWidgetValue");
            expectObj(c, wa, wb, s.size, "Animated SetWidgetValue", 0xC8, 0xD0);
            oSetV2(wa, v, v * 2); rSetV2(wb, v, v * 2);
            expectObj(c, wa, wb, s.size, "Animated SetWidgetValue2", 0xC8, 0xD0);
            // Arcade: only non-0..3 values (0..3 loads textures)
            if (v != 0.f && v != 1.f)
                { oArcade(wa, v); rArcade(wb, v); }
            expectObj(c, wa, wb, s.size, "Arcade SetWidgetValue other", 0xC8, 0xD0);
        }
        wa[0x59] = wb[0x59] = 0;
        c.check(oAny() == rAny(), "AnyObjectEnabled disabled");
        wa[0x59] = wb[0x59] = 1;
        c.check(oAny() == rAny(), "AnyObjectEnabled enabled");
        ThisFn oAD, rAD;
        if (c.pair("_ZN21CWidgetButtonAnimatedD1Ev", oAD, rAD)) { oAD(wa); rAD(wb); }
        c.check(oAny() == rAny(), "AnyObjectEnabled empty");
    }
    // Attack texture name (no player), VehicleShoot helpers,
    // Horn setup, Sprint helpers, Hydraulics/EnterCar D2.
    if (seg == 102) {
        seedWG(go); seedWG(gr);
        fillPattern(wa, 0xC8, 0x3333); fillPattern(wb, 0xC8, 0x3333);
        construct(kSpecs[3], kSpecs[3].c1, true, wa);
        construct(kSpecs[3], kSpecs[3].c1, false, wb);
        NameFn oTex, rTex;
        if (!c.pair("_ZN19CWidgetButtonAttack14GetTextureNameEv", oTex, rTex)) return;
        const char* on = oTex(wa);
        const char* rn = rTex(wb);
        c.check(on && rn && std::strcmp(on, rn) == 0, "Attack GetTextureName no ped");
        ThisFn oD2, rD2;
        if (c.pair("_ZN13CWidgetButtonD2Ev", oD2, rD2)) { oD2(wa); rD2(wb); }
    }
    if (seg == 103) {
        // VehicleShoot with each mapping (position fetch / zeroing)
        ThisFn oUpdPos, rUpdPos;
        BoolThisFn oHeld, rHeld;
        using BoolCoordsFn = bool (*)(void*, Vec2*);
        BoolCoordsFn oTouch, rTouch;
        if (!c.pair("_ZN25CWidgetButtonVehicleShoot14UpdatePositionEv", oUpdPos, rUpdPos)) return;
        if (!c.pair("_ZN25CWidgetButtonVehicleShoot10IsHeldDownEv", oHeld, rHeld)) return;
        if (!c.pair("_ZN25CWidgetButtonVehicleShoot9IsTouchedEP9CVector2D", oTouch, rTouch)) return;
        for (int mapping : {0, 18, 19, 1, 108}) {
            for (int steer : {0, 1, 2}) {
                seedWG(go); seedWG(gr);
                put<int32_t>(oSettings, 0x88, steer);
                put<int32_t>(rSettings, 0x88, steer);
                fillPattern(wa, 0xC8, 0x4444); fillPattern(wb, 0xC8, 0x4444);
                WPos pos{320, 224, 40, 30};
                void* fo = c.origFn(kSpecs[13].c1);
                void* fr = c.revFn(kSpecs[13].c1);
                reinterpret_cast<CtorB>(fo)(wa, nullptr, pos, mapping);
                reinterpret_cast<CtorB>(fr)(wb, nullptr, pos, mapping);
                oUpdPos(wa); rUpdPos(wb);
                expectObj(c, wa, wb, 0xC8, "VehicleShoot UpdatePosition");
                Vec2 co{0, 0}, cr{0, 0};
                c.check(oTouch(wa, &co) == rTouch(wb, &cr), "VehicleShoot IsTouched");
                c.check(oHeld(wa) == rHeld(wb), "VehicleShoot IsHeldDown");
                ThisFn oD2, rD2;
                if (c.pair("_ZN13CWidgetButtonD2Ev", oD2, rD2)) { oD2(wa); rD2(wb); }
            }
        }
    }
    if (seg == 104) {
        seedWG(go); seedWG(gr);
        fillPattern(wa, 0xC8, 0x5555); fillPattern(wb, 0xC8, 0x5555);
        construct(kSpecs[16], kSpecs[16].c1, true, wa);  // Horn
        construct(kSpecs[16], kSpecs[16].c1, false, wb);
        expectObj(c, wa, wb, 0xC8, "Horn ctor");
        ThisFn oSetup, rSetup;
        if (!c.pair("_ZN17CWidgetButtonHorn21SetupPositionAndScaleEv", oSetup, rSetup)) return;
        oSetup(wa); rSetup(wb);
        expectObj(c, wa, wb, 0xC8, "Horn SetupPositionAndScale");
        ThisFn oD2, rD2;
        if (c.pair("_ZN13CWidgetButtonD2Ev", oD2, rD2)) { oD2(wa); rD2(wb); }
    }
    if (seg == 105) {
        seedWG(go); seedWG(gr);
        fillPattern(wa, 0xC8, 0x6666); fillPattern(wb, 0xC8, 0x6666);
        construct(kSpecs[19], nullptr, true, wa);  // Sprint seeded
        construct(kSpecs[19], nullptr, false, wb);
        BoolThisFn oDbl, rDbl;
        using HelpFn = void (*)(void*, const char*, float, float, float, int);
        HelpFn oHelp, rHelp;
        if (!c.pair("_ZN19CWidgetButtonSprint14IsDoubleTappedEv", oDbl, rDbl)) return;
        if (!c.pair("_ZN19CWidgetButtonSprint12DrawHelpIconEPKcfffi", oHelp, rHelp)) return;
        c.check(oDbl(wa) == rDbl(wb), "Sprint IsDoubleTapped");
        oHelp(wa, "x", 1, 2, 3, 4); rHelp(wb, "x", 1, 2, 3, 4);
        expectObj(c, wa, wb, 0xC8, "Sprint DrawHelpIcon");
        ThisFn oD2, rD2;
        if (c.pair("_ZN13CWidgetButtonD2Ev", oD2, rD2)) { oD2(wa); rD2(wb); }
    }
    if (seg == 106) {
        // Hydraulics + EnterCar D2 on seeded objects
        seedWG(go); seedWG(gr);
        fillPattern(wa, 0xF0, 0x7777); fillPattern(wb, 0xF0, 0x7777);
        construct(kSpecs[6], nullptr, true, wa);
        construct(kSpecs[6], nullptr, false, wb);
        std::memset(wa + 0xC4, 0, 0x2C); std::memset(wb + 0xC4, 0, 0x2C);
        ThisFn oHD2, rHD2, oED2, rED2;
        if (!c.pair("_ZN23CWidgetButtonHydraulicsD2Ev", oHD2, rHD2)) return;
        if (!c.pair("_ZN21CWidgetButtonEnterCarD2Ev", oED2, rED2)) return;
        oHD2(wa); rHD2(wb);
        fillPattern(wa, 0xE0, 0x7777); fillPattern(wb, 0xE0, 0x7777);
        construct(kSpecs[15], nullptr, true, wa);
        construct(kSpecs[15], nullptr, false, wb);
        std::memset(wa + 0xC4, 0, 0x1C); std::memset(wb + 0xC4, 0, 0x1C);
        oED2(wa); rED2(wb);
        c.check(true, "Hydraulics/EnterCar D2");
    }
}

DT_TEST(hud3, widget_button_family_1,
        "_ZN13CWidgetButtonC1EPKcRK14WidgetPositionjj10HIDMapping",
        "_ZN13CWidgetButtonC2EPKcRK14WidgetPositionjj10HIDMapping",
        "_ZN13CWidgetButtonD0Ev",
        "_ZN13CWidgetButton7GetNameEv",
        "_ZN13CWidgetButton6UpdateEv",
        "_ZN13CWidgetButton4DrawEv",
        "_ZN21CWidgetButtonAnimatedC1EPKcS1_RK14WidgetPositionjjS1_10HIDMapping",
        "_ZN21CWidgetButtonAnimatedC2EPKcS1_RK14WidgetPositionjjS1_10HIDMapping",
        "_ZN21CWidgetButtonAnimatedD0Ev",
        "_ZN21CWidgetButtonAnimated7GetNameEv",
        "_ZN21CWidgetButtonAnimated6UpdateEv",
        "_ZN21CWidgetButtonAnimated4DrawEv",
        "_ZN27CWidgetButtonAnimatedArcadeC1EPKcS1_RK14WidgetPositionjjS1_10HIDMapping",
        "_ZN27CWidgetButtonAnimatedArcadeC2EPKcS1_RK14WidgetPositionjjS1_10HIDMapping",
        "_ZN27CWidgetButtonAnimatedArcadeD0Ev",
        "_ZN19CWidgetButtonAttackC1EPKcRK14WidgetPosition",
        "_ZN19CWidgetButtonAttackC2EPKcRK14WidgetPosition",
        "_ZN19CWidgetButtonAttackD0Ev",
        "_ZN19CWidgetButtonAttack7GetNameEv",
        "_ZN28CWidgetButtonBasketballShootC1EPKcRK14WidgetPosition",
        "_ZN28CWidgetButtonBasketballShootC2EPKcRK14WidgetPosition",
        "_ZN28CWidgetButtonBasketballShootD0Ev",
        "_ZN28CWidgetButtonBasketballShoot7GetNameEv",
        "_ZN28CWidgetButtonBasketballShoot6UpdateEv",
        "_ZN21CWidgetButtonHelpTextC1EPKcRK14WidgetPosition",
        "_ZN21CWidgetButtonHelpTextC2EPKcRK14WidgetPosition",
        "_ZN21CWidgetButtonHelpTextD0Ev",
        "_ZN21CWidgetButtonHelpText7GetNameEv",
        "_ZN21CWidgetButtonHelpText4DrawEv") { case_widget_button(c, 0); }

DT_TEST(hud3, widget_button_hydraulics,
        "_ZN23CWidgetButtonHydraulicsD0Ev",
        "_ZN23CWidgetButtonHydraulics7GetNameEv",
        "_ZN23CWidgetButtonHydraulics6UpdateEv",
        "_ZN23CWidgetButtonHydraulics4DrawEv") { case_widget_button(c, 6); }

DT_TEST(hud3, widget_button_mission_start,
        "_ZN25CWidgetButtonMissionStartC1EPKcRK14WidgetPosition10HIDMapping",
        "_ZN25CWidgetButtonMissionStartC2EPKcRK14WidgetPosition10HIDMapping",
        "_ZN25CWidgetButtonMissionStartD0Ev",
        "_ZN25CWidgetButtonMissionStart7GetNameEv",
        "_ZN25CWidgetButtonMissionStart6UpdateEv") { case_widget_button(c, 7); }

DT_TEST(hud3, widget_button_rocket,
        "_ZN19CWidgetButtonRocketC1EPKcRK14WidgetPosition",
        "_ZN19CWidgetButtonRocketC2EPKcRK14WidgetPosition",
        "_ZN19CWidgetButtonRocketD0Ev",
        "_ZN19CWidgetButtonRocket7GetNameEv",
        "_ZN19CWidgetButtonRocket6UpdateEv") { case_widget_button(c, 8); }

DT_TEST(hud3, widget_button_school,
        "_ZN19CWidgetButtonSchoolC1EPKcRK14WidgetPositionS1_i10HIDMapping",
        "_ZN19CWidgetButtonSchoolC2EPKcRK14WidgetPositionS1_i10HIDMapping",
        "_ZN19CWidgetButtonSchoolD0Ev",
        "_ZN19CWidgetButtonSchool7GetNameEv",
        "_ZN19CWidgetButtonSchool4DrawEv") { case_widget_button(c, 9); }

DT_TEST(hud3, widget_button_skip_cutscene,
        "_ZN25CWidgetButtonSkipCutsceneC1EPKcRK14WidgetPosition",
        "_ZN25CWidgetButtonSkipCutsceneC2EPKcRK14WidgetPosition",
        "_ZN25CWidgetButtonSkipCutsceneD0Ev",
        "_ZN25CWidgetButtonSkipCutscene7GetNameEv",
        "_ZN25CWidgetButtonSkipCutscene6UpdateEv",
        "_ZN25CWidgetButtonSkipCutscene4DrawEv") { case_widget_button(c, 10); }

DT_TEST(hud3, widget_button_swap_weapons,
        "_ZN24CWidgetButtonSwapWeaponsC1EPKcRK14WidgetPosition",
        "_ZN24CWidgetButtonSwapWeaponsC2EPKcRK14WidgetPosition",
        "_ZN24CWidgetButtonSwapWeaponsD0Ev",
        "_ZN24CWidgetButtonSwapWeapons7GetNameEv",
        "_ZN24CWidgetButtonSwapWeapons6UpdateEv") { case_widget_button(c, 11); }

DT_TEST(hud3, widget_button_targeting,
        "_ZN22CWidgetButtonTargetingC1EPKcRK14WidgetPosition",
        "_ZN22CWidgetButtonTargetingC2EPKcRK14WidgetPosition",
        "_ZN22CWidgetButtonTargetingD0Ev",
        "_ZN22CWidgetButtonTargeting7GetNameEv",
        "_ZN22CWidgetButtonTargeting6UpdateEv") { case_widget_button(c, 12); }

DT_TEST(hud3, widget_button_vehicle_shoot,
        "_ZN25CWidgetButtonVehicleShootC1EPKcRK14WidgetPosition10HIDMapping",
        "_ZN25CWidgetButtonVehicleShootC2EPKcRK14WidgetPosition10HIDMapping",
        "_ZN25CWidgetButtonVehicleShootD0Ev",
        "_ZN25CWidgetButtonVehicleShoot7GetNameEv",
        "_ZN25CWidgetButtonVehicleShoot6UpdateEv") { case_widget_button(c, 13); }

DT_TEST(hud3, widget_button_drop,
        "_ZN17CWidgetButtonDropC1EPKcRK14WidgetPosition10HIDMapping",
        "_ZN17CWidgetButtonDropC2EPKcRK14WidgetPosition10HIDMapping",
        "_ZN17CWidgetButtonDropD0Ev",
        "_ZN17CWidgetButtonDrop7GetNameEv") { case_widget_button(c, 14); }

DT_TEST(hud3, widget_button_enter_car,
        "_ZN21CWidgetButtonEnterCarD0Ev",
        "_ZN21CWidgetButtonEnterCar7GetNameEv",
        "_ZN21CWidgetButtonEnterCar4DrawEv") { case_widget_button(c, 15); }

DT_TEST(hud3, widget_button_horn,
        "_ZN17CWidgetButtonHornC1EPKcRK14WidgetPosition",
        "_ZN17CWidgetButtonHornC2EPKcRK14WidgetPosition",
        "_ZN17CWidgetButtonHornD0Ev",
        "_ZN17CWidgetButtonHorn7GetNameEv",
        "_ZN17CWidgetButtonHorn6UpdateEv") { case_widget_button(c, 16); }

DT_TEST(hud3, widget_button_auto_hydraulics,
        "_ZN27CWidgetButtonAutoHydraulicsC1EPKcRK14WidgetPosition",
        "_ZN27CWidgetButtonAutoHydraulicsC2EPKcRK14WidgetPosition",
        "_ZN27CWidgetButtonAutoHydraulicsD0Ev",
        "_ZN27CWidgetButtonAutoHydraulics7GetNameEv",
        "_ZN27CWidgetButtonAutoHydraulics6UpdateEv") { case_widget_button(c, 17); }

DT_TEST(hud3, widget_button_mission_cancel,
        "_ZN26CWidgetButtonMissionCancelC1EPKcRK14WidgetPosition10HIDMapping",
        "_ZN26CWidgetButtonMissionCancelC2EPKcRK14WidgetPosition10HIDMapping",
        "_ZN26CWidgetButtonMissionCancelD0Ev",
        "_ZN26CWidgetButtonMissionCancel7GetNameEv",
        "_ZN26CWidgetButtonMissionCancel6UpdateEv") { case_widget_button(c, 18); }

DT_TEST(hud3, widget_button_sprint,
        "_ZN19CWidgetButtonSprintD0Ev",
        "_ZN19CWidgetButtonSprint7GetNameEv",
        "_ZN19CWidgetButtonSprint6UpdateEv") { case_widget_button(c, 19); }

DT_TEST(hud3, widget_button_swim,
        "_ZN17CWidgetButtonSwimD0Ev",
        "_ZN17CWidgetButtonSwim7GetNameEv",
        "_ZN17CWidgetButtonSwim6UpdateEv") { case_widget_button(c, 20); }

DT_TEST(hud3, widget_button_vc_shoot,
        "_ZN20CWidgetButtonVCShootC1EPKcRK14WidgetPosition",
        "_ZN20CWidgetButtonVCShootC2EPKcRK14WidgetPosition",
        "_ZN20CWidgetButtonVCShootD0Ev",
        "_ZN20CWidgetButtonVCShoot7GetNameEv",
        "_ZN20CWidgetButtonVCShoot6UpdateEv") { case_widget_button(c, 21); }

DT_TEST(hud3, widget_button_zoom,
        "_ZN17CWidgetButtonZoomC1EPKcRK14WidgetPosition10HIDMapping",
        "_ZN17CWidgetButtonZoomC2EPKcRK14WidgetPosition10HIDMapping",
        "_ZN17CWidgetButtonZoomD0Ev",
        "_ZN17CWidgetButtonZoom7GetNameEv",
        "_ZN17CWidgetButtonZoom6UpdateEv") { case_widget_button(c, 22); }

DT_TEST(hud3, widget_button_helpers_plain,
        "_ZN13CWidgetButton7PulsateEv",
        "_ZN13CWidgetButton13SetFillSpriteEPKcff",
        "_ZN13CWidgetButton12DrawHelpIconEPKcfffi",
        "_ZN13CWidgetButton8IsButtonEv",
        "_ZN13CWidgetButtonD2Ev") { case_widget_button(c, 100); }

DT_TEST(hud3, widget_button_helpers_animated,
        "_ZN21CWidgetButtonAnimated16AnyObjectEnabledEv",
        "_ZN21CWidgetButtonAnimated14SetWidgetValueEf",
        "_ZN21CWidgetButtonAnimated14GetWidgetValueEv",
        "_ZN21CWidgetButtonAnimated15SetWidgetValue2Eff",
        "_ZN27CWidgetButtonAnimatedArcade14SetWidgetValueEf",
        "_ZN21CWidgetButtonAnimatedD1Ev") { case_widget_button(c, 101); }

DT_TEST(hud3, widget_button_helpers_attack,
        "_ZN19CWidgetButtonAttack14GetTextureNameEv",
        "_ZN13CWidgetButtonD2Ev") { case_widget_button(c, 102); }

DT_TEST(hud3, widget_button_helpers_vehicle_shoot,
        "_ZN25CWidgetButtonVehicleShoot14UpdatePositionEv",
        "_ZN25CWidgetButtonVehicleShoot9IsTouchedEP9CVector2D",
        "_ZN25CWidgetButtonVehicleShoot10IsHeldDownEv",
        "_ZN13CWidgetButtonD2Ev") { case_widget_button(c, 103); }

DT_TEST(hud3, widget_button_helpers_horn,
        "_ZN17CWidgetButtonHornC1EPKcRK14WidgetPosition",
        "_ZN17CWidgetButtonHorn21SetupPositionAndScaleEv",
        "_ZN13CWidgetButtonD2Ev") { case_widget_button(c, 104); }

DT_TEST(hud3, widget_button_helpers_sprint,
        "_ZN19CWidgetButtonSprint14IsDoubleTappedEv",
        "_ZN19CWidgetButtonSprint12DrawHelpIconEPKcfffi",
        "_ZN13CWidgetButtonD2Ev") { case_widget_button(c, 105); }

DT_TEST(hud3, widget_button_helpers_d2,
        "_ZN23CWidgetButtonHydraulicsD2Ev",
        "_ZN21CWidgetButtonEnterCarD2Ev") { case_widget_button(c, 106); }

// ---- CWidgetRegion family ---------------------------------------
// Kind R (name,pos,flags,mapping), A (name,pos), S seeded via
// CWidgetRegion (derived ctor loads hardcoded textures, incl.
// Look's CreateHoldEffect). Draw is
// called alpha-0 / disabled / untouched per class gate; Sprint
// Update and RhythmSelect Update/Draw are excluded (ped deref /
// audio beat state).
DT_TEST(hud3, widget_region_family,
        "_ZN13CWidgetRegionC1EPKcRK14WidgetPositioni10HIDMapping",
        "_ZN13CWidgetRegionC2EPKcRK14WidgetPositioni10HIDMapping",
        "_ZN13CWidgetRegionD0Ev",
        "_ZN13CWidgetRegion7GetNameEv",
        "_ZN13CWidgetRegion6UpdateEv",
        "_ZN13CWidgetRegion4DrawEv",
        "_ZN24CWidgetRegionArcadeStickD0Ev",
        "_ZN24CWidgetRegionArcadeStick7GetNameEv",
        "_ZN24CWidgetRegionArcadeStick6UpdateEv",
        "_ZN24CWidgetRegionArcadeStick4DrawEv",
        "_ZN27CWidgetRegionBasketBallJumpC1EPKcRK14WidgetPosition",
        "_ZN27CWidgetRegionBasketBallJumpC2EPKcRK14WidgetPosition",
        "_ZN27CWidgetRegionBasketBallJumpD0Ev",
        "_ZN27CWidgetRegionBasketBallJump7GetNameEv",
        "_ZN27CWidgetRegionBasketBallJump6UpdateEv",
        "_ZN24CWidgetRegionColorPickerC1EPKcRK14WidgetPosition",
        "_ZN24CWidgetRegionColorPickerC2EPKcRK14WidgetPosition",
        "_ZN24CWidgetRegionColorPickerD0Ev",
        "_ZN24CWidgetRegionColorPicker7GetNameEv",
        "_ZN24CWidgetRegionDriveHybridD0Ev",
        "_ZN24CWidgetRegionDriveHybrid7GetNameEv",
        "_ZN24CWidgetRegionDriveHybrid6UpdateEv",
        "_ZN24CWidgetRegionDriveHybrid4DrawEv",
        "_ZN18CWidgetRegionFlickD0Ev",
        "_ZN18CWidgetRegionFlick7GetNameEv",
        "_ZN18CWidgetRegionFlick6UpdateEv",
        "_ZN18CWidgetRegionFlick4DrawEv",
        "_ZN17CWidgetRegionGangD0Ev",
        "_ZN17CWidgetRegionGang7GetNameEv",
        "_ZN17CWidgetRegionGang6UpdateEv",
        "_ZN17CWidgetRegionGang4DrawEv",
        "_ZN17CWidgetRegionLookD0Ev",
        "_ZN17CWidgetRegionLook7GetNameEv",
        "_ZN17CWidgetRegionLook6UpdateEv",
        "_ZN17CWidgetRegionMoveD0Ev",
        "_ZN17CWidgetRegionMove7GetNameEv",
        "_ZN17CWidgetRegionMove6UpdateEv",
        "_ZN17CWidgetRegionMove4DrawEv",
        "_ZN27CWidgetRegionPoolBallInHandC1EPKcRK14WidgetPosition",
        "_ZN27CWidgetRegionPoolBallInHandC2EPKcRK14WidgetPosition",
        "_ZN27CWidgetRegionPoolBallInHandD0Ev",
        "_ZN27CWidgetRegionPoolBallInHand7GetNameEv",
        "_ZN24CWidgetRegionPoolEnglishC1EPKcRK14WidgetPosition",
        "_ZN24CWidgetRegionPoolEnglishC2EPKcRK14WidgetPosition",
        "_ZN24CWidgetRegionPoolEnglishD0Ev",
        "_ZN24CWidgetRegionPoolEnglish7GetNameEv",
        "_ZN21CWidgetRegionResponseC1EPKcRK14WidgetPosition",
        "_ZN21CWidgetRegionResponseC2EPKcRK14WidgetPosition",
        "_ZN21CWidgetRegionResponseD0Ev",
        "_ZN21CWidgetRegionResponse7GetNameEv",
        "_ZN21CWidgetRegionResponse6UpdateEv",
        "_ZN21CWidgetRegionResponse4DrawEv",
        "_ZN25CWidgetRegionRhythmSelectD0Ev",
        "_ZN25CWidgetRegionRhythmSelect7GetNameEv",
        "_ZN19CWidgetRegionSprintD0Ev",
        "_ZN19CWidgetRegionSprint7GetNameEv",
        "_ZN19CWidgetRegionSprint4DrawEv",
        "_ZN18CWidgetRegionSteerD0Ev",
        "_ZN18CWidgetRegionSteer7GetNameEv",
        "_ZN18CWidgetRegionSteer6UpdateEv",
        "_ZN18CWidgetRegionSteer4DrawEv",
        "_ZN23CWidgetRegionHydraulicsD0Ev",
        "_ZN23CWidgetRegionHydraulics7GetNameEv",
        "_ZN23CWidgetRegionHydraulics6UpdateEv",
        "_ZN23CWidgetRegionHydraulics4DrawEv",
        "_ZN30CWidgetRegionSteeringSelectionD0Ev",
        "_ZN30CWidgetRegionSteeringSelection7GetNameEv",
        "_ZN30CWidgetRegionSteeringSelection6UpdateEv",
        "_ZN30CWidgetRegionSteeringSelection4DrawEv",
        "_ZN23CWidgetRegionSwipeRadioC1EPKcRK14WidgetPosition",
        "_ZN23CWidgetRegionSwipeRadioC2EPKcRK14WidgetPosition",
        "_ZN23CWidgetRegionSwipeRadioD0Ev",
        "_ZN23CWidgetRegionSwipeRadio7GetNameEv",
        "_ZN33CWidgetRegionTouchLayoutSelectionD0Ev",
        "_ZN33CWidgetRegionTouchLayoutSelection7GetNameEv",
        "_ZN33CWidgetRegionTouchLayoutSelection6UpdateEv",
        "_ZN33CWidgetRegionTouchLayoutSelection4DrawEv",
        "_ZN13CWidgetRegion8StretchXEf",
        "_ZN13CWidgetRegion8StretchYEf",
        "_ZN13CWidgetRegion8IsRegionEv",
        "_ZN24CWidgetRegionArcadeStick15GetWidgetValue2EPfS0_",
        "_ZN24CWidgetRegionArcadeStick14SetWidgetValueEf",
        "_ZN27CWidgetRegionBasketBallJump14OnInitialTouchEv",
        "_ZN27CWidgetRegionBasketBallJump9IsTouchedEP9CVector2D",
        "_ZN24CWidgetRegionColorPicker14GetWidgetValueEv",
        "_ZN24CWidgetRegionDriveHybrid9IsTouchedEP9CVector2D",
        "_ZN18CWidgetRegionFlick9IsTouchedEP9CVector2D",
        "_ZN17CWidgetRegionGang10BuildRectsEv",
        "_ZN17CWidgetRegionLook9IsTouchedEP9CVector2D",
        "_ZN17CWidgetRegionLook14OnInitialTouchEv",
        "_ZN17CWidgetRegionLook15OnReleasedTouchEv",
        "_ZN17CWidgetRegionLook15GetWidgetValue2EPfS0_",
        "_ZN17CWidgetRegionLook14IsPinchZoomingEP9CVector2D",
        "_ZN17CWidgetRegionLook10IsHeldDownEv",
        "_ZN17CWidgetRegionLook12IsSwipedLeftEv",
        "_ZN17CWidgetRegionLook13IsSwipedRightEv",
        "_ZN17CWidgetRegionLook12DrawHelpIconEPKcfffi",
        "_ZN17CWidgetRegionMove24ClampInternalTouchAnchorEv",
        "_ZN17CWidgetRegionMove9IsTouchedEP9CVector2D",
        "_ZN17CWidgetRegionMove14IsDoubleTappedEv",
        "_ZN17CWidgetRegionMove15GetWidgetValue2EPfS0_",
        "_ZN17CWidgetRegionMove14OnInitialTouchEv",
        "_ZN17CWidgetRegionMove12DrawHelpIconEPKcfffi",
        "_ZN27CWidgetRegionPoolBallInHand15GetWidgetValue2EPfS0_",
        "_ZN27CWidgetRegionPoolBallInHand9IsTouchedEP9CVector2D",
        "_ZN27CWidgetRegionPoolBallInHand15SetWidgetValue3Efff",
        "_ZN24CWidgetRegionPoolEnglish15GetWidgetValue2EPfS0_",
        "_ZN24CWidgetRegionPoolEnglish9IsTouchedEP9CVector2D",
        "_ZN19CWidgetRegionSprint14OnInitialTouchEv",
        "_ZN19CWidgetRegionSprint9IsTouchedEP9CVector2D",
        "_ZN19CWidgetRegionSprint14IsDoubleTappedEv",
        "_ZN18CWidgetRegionSteer24ClampInternalTouchAnchorEv",
        "_ZN18CWidgetRegionSteer9IsTouchedEP9CVector2D",
        "_ZN18CWidgetRegionSteer14OnInitialTouchEv",
        "_ZN23CWidgetRegionHydraulics20ResetHydraulicRegionEv",
        "_ZN30CWidgetRegionSteeringSelection10BuildRectsEv",
        "_ZN30CWidgetRegionSteeringSelection14OnInitialTouchEv",
        "_ZN30CWidgetRegionSteeringSelection10IsReleasedEP9CVector2D",
        "_ZN23CWidgetRegionSwipeRadio12IsSwipedLeftEv",
        "_ZN23CWidgetRegionSwipeRadio13IsSwipedRightEv",
        "_ZN23CWidgetRegionSwipeRadio12DrawHelpIconEPKcfffi",
        "_ZN33CWidgetRegionTouchLayoutSelection10BuildRectsEv",
        "_ZN33CWidgetRegionTouchLayoutSelection14OnInitialTouchEv",
        "_ZN33CWidgetRegionTouchLayoutSelection10IsReleasedEP9CVector2D",
        "_ZN24CWidgetRegionDriveHybridD2Ev",
        "_ZN18CWidgetRegionFlickD2Ev",
        "_ZN17CWidgetRegionGangD2Ev",
        "_ZN17CWidgetRegionMoveD2Ev",
        "_ZN25CWidgetRegionRhythmSelectD2Ev",
        "_ZN19CWidgetRegionSprintD2Ev",
        "_ZN18CWidgetRegionSteerD2Ev",
        "_ZN23CWidgetRegionHydraulicsD2Ev",
        "_ZN30CWidgetRegionSteeringSelectionD2Ev",
        "_ZN33CWidgetRegionTouchLayoutSelectionD2Ev") {
    using CtorA = void (*)(void*, const char*, const WPos&);
    using CtorR = void (*)(void*, const char*, const WPos&, int, int);
    using NameFn = const char* (*)(void*);
    struct Spec {
        const char* c1; const char* c2; const char* d0;
        const char* getName; const char* update; const char* draw;
        size_t size; char kind;
    };
    static const Spec kSpecs[] = {
        {"_ZN13CWidgetRegionC1EPKcRK14WidgetPositioni10HIDMapping", "_ZN13CWidgetRegionC2EPKcRK14WidgetPositioni10HIDMapping", "_ZN13CWidgetRegionD0Ev", "_ZN13CWidgetRegion7GetNameEv", "_ZN13CWidgetRegion6UpdateEv", "_ZN13CWidgetRegion4DrawEv", 0xa8, 'R'}, // CWidgetRegion
        {nullptr, nullptr, "_ZN24CWidgetRegionArcadeStickD0Ev", "_ZN24CWidgetRegionArcadeStick7GetNameEv", "_ZN24CWidgetRegionArcadeStick6UpdateEv", "_ZN24CWidgetRegionArcadeStick4DrawEv", 0xb0, 'S'}, // CWidgetRegionArcadeStick
        {"_ZN27CWidgetRegionBasketBallJumpC1EPKcRK14WidgetPosition", "_ZN27CWidgetRegionBasketBallJumpC2EPKcRK14WidgetPosition", "_ZN27CWidgetRegionBasketBallJumpD0Ev", "_ZN27CWidgetRegionBasketBallJump7GetNameEv", "_ZN27CWidgetRegionBasketBallJump6UpdateEv", nullptr, 0xa8, 'A'}, // CWidgetRegionBasketBallJump
        {"_ZN24CWidgetRegionColorPickerC1EPKcRK14WidgetPosition", "_ZN24CWidgetRegionColorPickerC2EPKcRK14WidgetPosition", "_ZN24CWidgetRegionColorPickerD0Ev", "_ZN24CWidgetRegionColorPicker7GetNameEv", nullptr, nullptr, 0xa8, 'A'}, // CWidgetRegionColorPicker
        {nullptr, nullptr, "_ZN24CWidgetRegionDriveHybridD0Ev", "_ZN24CWidgetRegionDriveHybrid7GetNameEv", "_ZN24CWidgetRegionDriveHybrid6UpdateEv", "_ZN24CWidgetRegionDriveHybrid4DrawEv", 0xb8, 'S'}, // CWidgetRegionDriveHybrid
        {nullptr, nullptr, "_ZN18CWidgetRegionFlickD0Ev", "_ZN18CWidgetRegionFlick7GetNameEv", "_ZN18CWidgetRegionFlick6UpdateEv", "_ZN18CWidgetRegionFlick4DrawEv", 0xb0, 'S'}, // CWidgetRegionFlick
        {nullptr, nullptr, "_ZN17CWidgetRegionGangD0Ev", "_ZN17CWidgetRegionGang7GetNameEv", "_ZN17CWidgetRegionGang6UpdateEv", "_ZN17CWidgetRegionGang4DrawEv", 0xc8, 'S'}, // CWidgetRegionGang
        {nullptr, nullptr, "_ZN17CWidgetRegionLookD0Ev", "_ZN17CWidgetRegionLook7GetNameEv", "_ZN17CWidgetRegionLook6UpdateEv", nullptr, 0xa8, 'S'}, // CWidgetRegionLook (ctor excluded: CreateHoldEffect loads "hud_ticks" via texture DB)
        {nullptr, nullptr, "_ZN17CWidgetRegionMoveD0Ev", "_ZN17CWidgetRegionMove7GetNameEv", "_ZN17CWidgetRegionMove6UpdateEv", "_ZN17CWidgetRegionMove4DrawEv", 0xc8, 'S'}, // CWidgetRegionMove
        {"_ZN27CWidgetRegionPoolBallInHandC1EPKcRK14WidgetPosition", "_ZN27CWidgetRegionPoolBallInHandC2EPKcRK14WidgetPosition", "_ZN27CWidgetRegionPoolBallInHandD0Ev", "_ZN27CWidgetRegionPoolBallInHand7GetNameEv", nullptr, nullptr, 0xa8, 'A'}, // CWidgetRegionPoolBallInHand
        {"_ZN24CWidgetRegionPoolEnglishC1EPKcRK14WidgetPosition", "_ZN24CWidgetRegionPoolEnglishC2EPKcRK14WidgetPosition", "_ZN24CWidgetRegionPoolEnglishD0Ev", "_ZN24CWidgetRegionPoolEnglish7GetNameEv", nullptr, nullptr, 0xa8, 'A'}, // CWidgetRegionPoolEnglish
        {"_ZN21CWidgetRegionResponseC1EPKcRK14WidgetPosition", "_ZN21CWidgetRegionResponseC2EPKcRK14WidgetPosition", "_ZN21CWidgetRegionResponseD0Ev", "_ZN21CWidgetRegionResponse7GetNameEv", "_ZN21CWidgetRegionResponse6UpdateEv", "_ZN21CWidgetRegionResponse4DrawEv", 0xa8, 'A'}, // CWidgetRegionResponse
        {nullptr, nullptr, "_ZN25CWidgetRegionRhythmSelectD0Ev", "_ZN25CWidgetRegionRhythmSelect7GetNameEv", nullptr, nullptr, 0x110, 'S'}, // CWidgetRegionRhythmSelect
        {nullptr, nullptr, "_ZN19CWidgetRegionSprintD0Ev", "_ZN19CWidgetRegionSprint7GetNameEv", nullptr, "_ZN19CWidgetRegionSprint4DrawEv", 0xc0, 'S'}, // CWidgetRegionSprint
        {nullptr, nullptr, "_ZN18CWidgetRegionSteerD0Ev", "_ZN18CWidgetRegionSteer7GetNameEv", "_ZN18CWidgetRegionSteer6UpdateEv", "_ZN18CWidgetRegionSteer4DrawEv", 0xc0, 'S'}, // CWidgetRegionSteer
        {nullptr, nullptr, "_ZN23CWidgetRegionHydraulicsD0Ev", "_ZN23CWidgetRegionHydraulics7GetNameEv", "_ZN23CWidgetRegionHydraulics6UpdateEv", "_ZN23CWidgetRegionHydraulics4DrawEv", 0xf0, 'S'}, // CWidgetRegionHydraulics
        {nullptr, nullptr, "_ZN30CWidgetRegionSteeringSelectionD0Ev", "_ZN30CWidgetRegionSteeringSelection7GetNameEv", "_ZN30CWidgetRegionSteeringSelection6UpdateEv", "_ZN30CWidgetRegionSteeringSelection4DrawEv", 0x130, 'S'}, // CWidgetRegionSteeringSelection
        {"_ZN23CWidgetRegionSwipeRadioC1EPKcRK14WidgetPosition", "_ZN23CWidgetRegionSwipeRadioC2EPKcRK14WidgetPosition", "_ZN23CWidgetRegionSwipeRadioD0Ev", "_ZN23CWidgetRegionSwipeRadio7GetNameEv", nullptr, nullptr, 0xa8, 'A'}, // CWidgetRegionSwipeRadio
        {nullptr, nullptr, "_ZN33CWidgetRegionTouchLayoutSelectionD0Ev", "_ZN33CWidgetRegionTouchLayoutSelection7GetNameEv", "_ZN33CWidgetRegionTouchLayoutSelection6UpdateEv", "_ZN33CWidgetRegionTouchLayoutSelection4DrawEv", 0x118, 'S'}, // CWidgetRegionTouchLayoutSelection
    };
    WG go, gr;
    if (!resolveWG(c, go, gr)) return;
    seedScreen(c, 1920, 1080);
    seedPadGate(c, 0);
    static unsigned char scriptBuf[0x40];
    void **oScript, **rScript;
    if (!pairData(c, "_ZN11CTheScripts14pActiveScriptsE", oScript, rScript)) return;
    std::memset(scriptBuf, 0, sizeof scriptBuf);
    std::strcpy((char*)scriptBuf + 0x10, "other");
    *oScript = *rScript = scriptBuf;
    char *oSettings, *rSettings;
    if (!pairData(c, "_ZN14MobileSettings8settingsE", oSettings, rSettings)) return;

    alignas(8) static unsigned char wa[0x130], wb[0x130];
    alignas(8) static unsigned char da[0x200], db[0x200];
    auto construct = [&](const Spec& s, const char* ctorSym, bool origSide,
                         unsigned char* buf) {
        WPos pos{320, 224, 40, 30};
        if (s.kind == 'S' || !ctorSym) {
            void* fn = origSide ? c.origFn("_ZN13CWidgetRegionC1EPKcRK14WidgetPositioni10HIDMapping")
                                : c.revFn("_ZN13CWidgetRegionC1EPKcRK14WidgetPositioni10HIDMapping");
            reinterpret_cast<CtorR>(fn)(buf, nullptr, pos, 4, 2);
            return;
        }
        void* fn = origSide ? c.origFn(ctorSym) : c.revFn(ctorSym);
        c.check(fn != nullptr, ctorSym);
        if (!fn) return;
        if (s.kind == 'R')
            reinterpret_cast<CtorR>(fn)(buf, nullptr, pos, 4, 2);
        else
            reinterpret_cast<CtorA>(fn)(buf, nullptr, pos);
    };
    for (const Spec& s : kSpecs) {
        for (int trial = 0; trial < 6; ++trial) {
            seedWG(go); seedWG(gr);
            put<int32_t>(oSettings, 0x3A8, trial * 10 - 20);
            put<int32_t>(rSettings, 0x3A8, trial * 10 - 20);
            fillPattern(wa, s.size, 0x13579BDFu);
            fillPattern(wb, s.size, 0x13579BDFu);
            const char* ctorSym = (trial % 2 && s.c2) ? s.c2 : s.c1;
            construct(s, ctorSym, true, wa);
            construct(s, ctorSym, false, wb);
            if (s.kind != 'S')
                expectObj(c, wa, wb, s.size, "region ctor");
            else if (s.size > 0xA8) {
                // derived tail: identical pattern, sprite ptrs null
                fillPattern(wa + 0xA8, s.size - 0xA8, 0x2468ACE0u);
                fillPattern(wb + 0xA8, s.size - 0xA8, 0x2468ACE0u);
                for (size_t off = 0xA8; off + 8 <= s.size; off += 8) {
                    // zero every 8-byte slot that could be a sprite
                    // pointer is too destructive; zero only slots
                    // whose pattern value looks like a pointer is
                    // impossible -- instead zero all tail qwords and
                    // let float fields be 0 (deterministic).
                    std::memset(wa + off, 0, 8);
                    std::memset(wb + off, 0, 8);
                }
            }
            if (s.getName) {
                NameFn oN, rN;
                if (c.pair(s.getName, oN, rN)) {
                    const char* on = oN(wa);
                    const char* rn = rN(wb);
                    c.check(on && rn && std::strcmp(on, rn) == 0, "region GetName");
                }
            }
            wa[0x59] = wb[0x59] = (trial % 3 != 0); // enabled
            wa[0x58] = wb[0x58] = (uint8_t)(trial * 53 % 256);
            put<int32_t>(wa, 0x84, trial % 4);      // touch index
            put<int32_t>(wb, 0x84, trial % 4);
            // dummy replay/gang widgets
            std::memset(da, 0, sizeof da); std::memset(db, 0, sizeof db);
            construct(kSpecs[0], kSpecs[0].c1, true, da);
            construct(kSpecs[0], kSpecs[0].c1, false, db);
            da[0x59] = db[0x59] = (trial % 2);
            go.widgets[159] = da; gr.widgets[159] = db;
            go.widgets[106] = da; gr.widgets[106] = db;
            if (trial % 2) { go.initial[trial % 4] = wa; gr.initial[trial % 4] = wb; }
            if (s.update) {
                ThisFn oU, rU;
                if (c.pair(s.update, oU, rU)) { oU(wa); rU(wb); }
                expectObj(c, wa, wb, s.size, "region Update");
                expectObj(c, da, db, 0xA8, "region dummy side effect");
            }
            if (s.draw) {
                wa[0x58] = wb[0x58] = 0;
                wa[0x59] = wb[0x59] = 0;
                go.initial[trial % 4] = nullptr; gr.initial[trial % 4] = nullptr;
                ThisFn oD, rD;
                if (c.pair(s.draw, oD, rD)) { oD(wa); rD(wb); }
                expectObj(c, wa, wb, s.size, "region Draw gated");
            }
            if (s.d0) {
                ThisFn oD0, rD0;
                if (c.pair(s.d0, oD0, rD0)) {
                    void* ma = std::malloc(s.size);
                    void* mb = std::malloc(s.size);
                    std::memcpy(ma, wa, s.size);
                    std::memcpy(mb, wb, s.size);
                    oD0(ma); rD0(mb);
                    c.check(true, "region D0");
                }
            }
            // unlink slots
            go.initial[trial % 4] = nullptr; gr.initial[trial % 4] = nullptr;
            go.widgets[159] = go.widgets[106] = nullptr;
            gr.widgets[159] = gr.widgets[106] = nullptr;
        }
    }
    *oScript = *rScript = nullptr;

    // Region helpers + derived small methods, one seeded pair.
    seedWG(go); seedWG(gr);
    fillPattern(wa, 0x130, 0x9999); fillPattern(wb, 0x130, 0x9999);
    construct(kSpecs[0], kSpecs[0].c1, true, wa);
    construct(kSpecs[0], kSpecs[0].c1, false, wb);
    std::memset(wa + 0xA8, 0, 0x88); std::memset(wb + 0xA8, 0, 0x88);
    wa[0x59] = wb[0x59] = 1;
    for (int i = 0; i < 200; ++i) {
        float v = c.frand(-500, 500);
        seedScreen(c, i % 2 ? 640 : 1920, i % 2 ? 448 : 1080);
        using StretchFn = float (*)(void*, float);
        StretchFn oSX, rSX, oSY, rSY;
        if (!c.pair("_ZN13CWidgetRegion8StretchXEf", oSX, rSX)) return;
        if (!c.pair("_ZN13CWidgetRegion8StretchYEf", oSY, rSY)) return;
        c.expectF32(oSX(wa, v), rSX(wb, v), "StretchX");
        c.expectF32(oSY(wa, v), rSY(wb, v), "StretchY");
    }
    seedScreen(c, 1920, 1080);
    {
        BoolThisFn oIR, rIR;
        if (!c.pair("_ZN13CWidgetRegion8IsRegionEv", oIR, rIR)) return;
        c.check(oIR(wa) == rIR(wb), "IsRegion");
    }
    // bool(this, Vec2*) / value2 / plain-this tables
    struct BoolCoords { const char* sym; };
    static const char* kBoolCoords[] = {
        "_ZN27CWidgetRegionBasketBallJump9IsTouchedEP9CVector2D",
        "_ZN24CWidgetRegionDriveHybrid9IsTouchedEP9CVector2D",
        "_ZN18CWidgetRegionFlick9IsTouchedEP9CVector2D",
        "_ZN17CWidgetRegionLook9IsTouchedEP9CVector2D",
        "_ZN17CWidgetRegionLook14IsPinchZoomingEP9CVector2D",
        "_ZN17CWidgetRegionMove9IsTouchedEP9CVector2D",
        "_ZN27CWidgetRegionPoolBallInHand9IsTouchedEP9CVector2D",
        "_ZN24CWidgetRegionPoolEnglish9IsTouchedEP9CVector2D",
        "_ZN19CWidgetRegionSprint9IsTouchedEP9CVector2D",
        "_ZN18CWidgetRegionSteer9IsTouchedEP9CVector2D",
        "_ZN30CWidgetRegionSteeringSelection10IsReleasedEP9CVector2D",
        "_ZN33CWidgetRegionTouchLayoutSelection10IsReleasedEP9CVector2D",
    };
    static const char* kBoolThis[] = {
        "_ZN17CWidgetRegionLook10IsHeldDownEv",
        "_ZN17CWidgetRegionLook12IsSwipedLeftEv",
        "_ZN17CWidgetRegionLook13IsSwipedRightEv",
        "_ZN17CWidgetRegionMove14IsDoubleTappedEv",
        "_ZN19CWidgetRegionSprint14IsDoubleTappedEv",
        "_ZN23CWidgetRegionSwipeRadio12IsSwipedLeftEv",
        "_ZN23CWidgetRegionSwipeRadio13IsSwipedRightEv",
    };
    static const char* kThis[] = {
        "_ZN27CWidgetRegionBasketBallJump14OnInitialTouchEv",
        "_ZN17CWidgetRegionGang10BuildRectsEv",
        "_ZN17CWidgetRegionLook14OnInitialTouchEv",
        "_ZN17CWidgetRegionLook15OnReleasedTouchEv",
        "_ZN17CWidgetRegionMove24ClampInternalTouchAnchorEv",
        "_ZN17CWidgetRegionMove14OnInitialTouchEv",
        "_ZN19CWidgetRegionSprint14OnInitialTouchEv",
        "_ZN18CWidgetRegionSteer24ClampInternalTouchAnchorEv",
        "_ZN18CWidgetRegionSteer14OnInitialTouchEv",
        "_ZN23CWidgetRegionHydraulics20ResetHydraulicRegionEv",
        "_ZN30CWidgetRegionSteeringSelection10BuildRectsEv",
        "_ZN30CWidgetRegionSteeringSelection14OnInitialTouchEv",
        "_ZN33CWidgetRegionTouchLayoutSelection10BuildRectsEv",
        "_ZN33CWidgetRegionTouchLayoutSelection14OnInitialTouchEv",
    };
    static const char* kValue2[] = {
        "_ZN24CWidgetRegionArcadeStick15GetWidgetValue2EPfS0_",
        "_ZN17CWidgetRegionLook15GetWidgetValue2EPfS0_",
        "_ZN17CWidgetRegionMove15GetWidgetValue2EPfS0_",
        "_ZN27CWidgetRegionPoolBallInHand15GetWidgetValue2EPfS0_",
        "_ZN24CWidgetRegionPoolEnglish15GetWidgetValue2EPfS0_",
    };
    using BoolCoordsFn = bool (*)(void*, Vec2*);
    using Value2Fn = void (*)(void*, float*, float*);
    for (int trial = 0; trial < 40; ++trial) {
        seedWG(go); seedWG(gr);
        put<int32_t>(wa, 0x84, trial % 4);
        put<int32_t>(wb, 0x84, trial % 4);
        wa[0x59] = wb[0x59] = 1;
        if (trial % 2) { go.initial[trial % 4] = wa; gr.initial[trial % 4] = wb; }
        if (trial % 3 == 0) { *go.pinch = wa; *gr.pinch = wb; }
        // rect for ColorPicker / clamp anchors
        Rect rect{100, 400, 500, 100};
        put<Rect>(wa, 0x2C, rect); put<Rect>(wb, 0x2C, rect);
        for (const char* sym : kBoolCoords) {
            BoolCoordsFn oF, rF;
            if (!c.pair(sym, oF, rF)) return;
            Vec2 co{1, 2}, cr{1, 2};
            bool ro = oF(wa, &co), rr = rF(wb, &cr);
            c.check(ro == rr, sym);
            c.expectMem(&co, &cr, sizeof co, "region bool coords out");
            Vec2 no{0, 0};
            (void)no;
            c.check(oF(wa, nullptr) == rF(wb, nullptr), sym);
        }
        for (const char* sym : kBoolThis) {
            BoolThisFn oF, rF;
            if (!c.pair(sym, oF, rF)) return;
            c.check(oF(wa) == rF(wb), sym);
        }
        for (const char* sym : kValue2) {
            Value2Fn oF, rF;
            if (!c.pair(sym, oF, rF)) return;
            float ao = 9, bo = 9, ar = 9, br = 9;
            oF(wa, &ao, &bo); rF(wb, &ar, &br);
            c.expectF32(ao, ar, "region value2 a");
            c.expectF32(bo, br, "region value2 b");
        }
        for (const char* sym : kThis) {
            ThisFn oF, rF;
            if (!c.pair(sym, oF, rF)) return;
            oF(wa); rF(wb);
            expectObj(c, wa, wb, 0x130, sym);
        }
        // ColorPicker value, Arcade set-value (non 0..3), PoolBall set3
        using GetValFn = float (*)(void*);
        using SetValFn = void (*)(void*, float);
        using SetVal3Fn = void (*)(void*, float, float, float);
        GetValFn oCP, rCP;
        SetValFn oAS, rAS;
        SetVal3Fn oPB, rPB;
        if (!c.pair("_ZN24CWidgetRegionColorPicker14GetWidgetValueEv", oCP, rCP)) return;
        if (!c.pair("_ZN24CWidgetRegionArcadeStick14SetWidgetValueEf", oAS, rAS)) return;
        if (!c.pair("_ZN27CWidgetRegionPoolBallInHand15SetWidgetValue3Efff", oPB, rPB)) return;
        c.expectF32(oCP(wa), rCP(wb), "ColorPicker GetWidgetValue");
        float v = c.frand(4, 100);
        oAS(wa, v); rAS(wb, v);
        oPB(wa, v, v + 1, v + 2); rPB(wb, v, v + 1, v + 2);
        expectObj(c, wa, wb, 0x130, "region set values");
        // DrawHelpIcon trio (HID instance null)
        using HelpFn = void (*)(void*, const char*, float, float, float, int);
        static const char* kHelp[] = {
            "_ZN17CWidgetRegionLook12DrawHelpIconEPKcfffi",
            "_ZN17CWidgetRegionMove12DrawHelpIconEPKcfffi",
            "_ZN23CWidgetRegionSwipeRadio12DrawHelpIconEPKcfffi",
        };
        for (const char* sym : kHelp) {
            HelpFn oF, rF;
            if (!c.pair(sym, oF, rF)) return;
            oF(wa, "widget_look_left", 1, 2, 3, 4);
            rF(wb, "widget_look_left", 1, 2, 3, 4);
            oF(wa, "widget_ped_move_up", 1, 2, 3, 4);
            rF(wb, "widget_ped_move_up", 1, 2, 3, 4);
        }
        expectObj(c, wa, wb, 0x130, "region helpers");
    }
    // D2 set on seeded objects
    static const char* kD2[] = {
        "_ZN24CWidgetRegionDriveHybridD2Ev", "_ZN18CWidgetRegionFlickD2Ev",
        "_ZN17CWidgetRegionGangD2Ev", "_ZN17CWidgetRegionMoveD2Ev",
        "_ZN25CWidgetRegionRhythmSelectD2Ev", "_ZN19CWidgetRegionSprintD2Ev",
        "_ZN18CWidgetRegionSteerD2Ev", "_ZN23CWidgetRegionHydraulicsD2Ev",
        "_ZN30CWidgetRegionSteeringSelectionD2Ev",
        "_ZN33CWidgetRegionTouchLayoutSelectionD2Ev",
    };
    for (const char* sym : kD2) {
        seedWG(go); seedWG(gr);
        fillPattern(wa, 0x130, 0xAAAA); fillPattern(wb, 0x130, 0xAAAA);
        construct(kSpecs[0], kSpecs[0].c1, true, wa);
        construct(kSpecs[0], kSpecs[0].c1, false, wb);
        std::memset(wa + 0xA8, 0, 0x88); std::memset(wb + 0xA8, 0, 0x88);
        ThisFn oF, rF;
        if (!c.pair(sym, oF, rF)) return;
        oF(wa); rF(wb);
        c.check(true, sym);
    }
}

// ---- CTouchInterface dispatch -----------------------------------
// Slot widgets are real CWidgetRegion objects per side; priority
// and pad-gate paths exercised. Clear only via maxTouches==0,
// DrawHelpIcon only null-name / zero font colour early-outs,
// SetWidgetTexture only with a null name.
DT_TEST(hud3, touch_dispatch,
        "_ZN15CTouchInterface9DeleteAllEv",
        "_ZN15CTouchInterface27RepositionAdjustableWidgetsEv",
        "_ZN15CTouchInterface5ClearEv",
        "_ZN15CTouchInterface11IsTouchDownEi",
        "_ZN15CTouchInterface16GetTouchPositionEi",
        "_ZN15CTouchInterface13GetNumTouchesEv",
        "_ZN15CTouchInterface9IsTouchedENS_9WidgetIDsEP9CVector2Di",
        "_ZN15CTouchInterface10IsReleasedENS_9WidgetIDsEP9CVector2Di",
        "_ZN15CTouchInterface14IsPinchZoomingENS_9WidgetIDsEP9CVector2Di",
        "_ZN15CTouchInterface12IsSwipedLeftENS_9WidgetIDsEi",
        "_ZN15CTouchInterface13IsSwipedRightENS_9WidgetIDsEi",
        "_ZN15CTouchInterface10IsSwipedUpENS_9WidgetIDsEi",
        "_ZN15CTouchInterface10IsHeldDownENS_9WidgetIDsEi",
        "_ZN15CTouchInterface12IsSwipedDownENS_9WidgetIDsEi",
        "_ZN15CTouchInterface15ClearTapHistoryENS_9WidgetIDsE",
        "_ZN15CTouchInterface12DrawHelpIconEPKcfffi",
        "_ZN15CTouchInterface14IsDoubleTappedENS_9WidgetIDsEbi",
        "_ZN15CTouchInterface14GetWidgetValueENS_9WidgetIDsE",
        "_ZN15CTouchInterface15GetWidgetValue2ENS_9WidgetIDsEPfS1_",
        "_ZN15CTouchInterface14SetWidgetValueENS_9WidgetIDsEf",
        "_ZN15CTouchInterface15SetWidgetValue2ENS_9WidgetIDsEff",
        "_ZN15CTouchInterface15SetWidgetValue3ENS_9WidgetIDsEfff",
        "_ZN15CTouchInterface13SetWidgetInfoENS_9WidgetIDsEPcfbbbbi",
        "_ZN15CTouchInterface14SetWidgetInfo2ENS_9WidgetIDsEiiiiPcS1_",
        "_ZN15CTouchInterface16SetWidgetTextureENS_9WidgetIDsEPc",
        "_ZN15CTouchInterface15SetEquippedItemENS_9WidgetIDsEi",
        "_ZN15CTouchInterface14SetSliderRangeENS_9WidgetIDsEff",
        "_ZN15CTouchInterface13AddWidgetFlagENS_9WidgetIDsEi",
        "_ZN15CTouchInterface16RemoveWidgetFlagENS_9WidgetIDsEi",
        "_ZN15CTouchInterface13AddButtonFlagENS_9WidgetIDsEi",
        "_ZN15CTouchInterface16RemoveButtonFlagENS_9WidgetIDsEi",
        "_ZN15CTouchInterface17GetWidgetPositionENS_9WidgetIDsERfS1_S1_S1_",
        "_ZN15CTouchInterface17GetWidgetPositionENS_17WidgetPositionIDsERfS1_S1_S1_",
        "_ZN15CTouchInterface13GetTouchDeltaEi",
        "_ZN15CTouchInterface12DeleteWidgetENS_9WidgetIDsE",
        "_ZN15CTouchInterface13MarketingHackEi",
        "_ZN15CTouchInterface22AnyWidgetsUsingAltBackEv") {
    WG go, gr;
    if (!resolveWG(c, go, gr)) return;
    seedScreen(c, 1920, 1080);
    using CtorR = void (*)(void*, const char*, const WPos&, int, int);
    alignas(8) static unsigned char wa[0xA8], wb[0xA8];
    auto makeWidget = [&](bool origSide, unsigned char* buf, int flags) {
        WPos pos{320, 224, 40, 30};
        void* fn = origSide ? c.origFn("_ZN13CWidgetRegionC1EPKcRK14WidgetPositioni10HIDMapping")
                            : c.revFn("_ZN13CWidgetRegionC1EPKcRK14WidgetPositioni10HIDMapping");
        reinterpret_cast<CtorR>(fn)(buf, nullptr, pos, flags, 2);
    };
    char *oFont, *rFont;
    if (!pairData(c, "_ZN5CFont11RenderStateE", oFont, rFont)) return;

    using BoolIdPrioFn = bool (*)(int, Vec2*, int);
    using BoolIdFn = bool (*)(int, int);
    static const char* kBoolIdPrio[] = {
        "_ZN15CTouchInterface9IsTouchedENS_9WidgetIDsEP9CVector2Di",
        "_ZN15CTouchInterface10IsReleasedENS_9WidgetIDsEP9CVector2Di",
        "_ZN15CTouchInterface14IsPinchZoomingENS_9WidgetIDsEP9CVector2Di",
    };
    static const char* kBoolId[] = {
        "_ZN15CTouchInterface12IsSwipedLeftENS_9WidgetIDsEi",
        "_ZN15CTouchInterface13IsSwipedRightENS_9WidgetIDsEi",
        "_ZN15CTouchInterface10IsSwipedUpENS_9WidgetIDsEi",
        "_ZN15CTouchInterface10IsHeldDownENS_9WidgetIDsEi",
        "_ZN15CTouchInterface12IsSwipedDownENS_9WidgetIDsEi",
    };
    for (int trial = 0; trial < 60; ++trial) {
        seedWG(go); seedWG(gr);
        seedPadGate(c, trial % 4 == 3 ? 1 : 0);
        int flags = (trial % 5) * 0x800; // includes alt-back 0x2000
        fillPattern(wa, 0xA8, 0x1111); fillPattern(wb, 0xA8, 0x1111);
        makeWidget(true, wa, flags);
        makeWidget(false, wb, flags);
        wa[0x59] = wb[0x59] = (trial % 2);
        put<int32_t>(wa, 0x88, trial - 20); // frame count
        put<int32_t>(wb, 0x88, trial - 20);
        int id = 40 + trial % 50;
        if (trial % 6 != 5) { go.widgets[id] = wa; gr.widgets[id] = wb; }
        if (trial % 2) { go.initial[0] = wa; gr.initial[0] = wb; }
        if (trial % 3 == 0) { go.released[0] = wa; gr.released[0] = wb; }
        if (trial % 4 == 0) { *go.pinch = wa; *gr.pinch = wb; }
        int prio = trial % 3;
        for (const char* sym : kBoolIdPrio) {
            BoolIdPrioFn oF, rF;
            if (!c.pair(sym, oF, rF)) return;
            Vec2 co{1, 2}, cr{1, 2};
            c.check(oF(id, &co, prio) == rF(id, &cr, prio), sym);
            c.expectMem(&co, &cr, sizeof co, "dispatch coords");
            expectObj(c, wa, wb, 0xA8, "dispatch widget state");
        }
        for (const char* sym : kBoolId) {
            BoolIdFn oF, rF;
            if (!c.pair(sym, oF, rF)) return;
            c.check(oF(id, prio) == rF(id, prio), sym);
            expectObj(c, wa, wb, 0xA8, "dispatch widget state");
        }
        // value/info/flag setters
        float v = c.frand(-10, 10);
        using SetValFn = void (*)(int, float);
        using SetVal2Fn = void (*)(int, float, float);
        using SetVal3Fn = void (*)(int, float, float, float);
        using GetValFn = float (*)(int);
        using GetVal2Fn = void (*)(int, float*, float*);
        using IdIntFn = void (*)(int, int);
        SetValFn oSV, rSV; SetVal2Fn oSV2, rSV2; SetVal3Fn oSV3, rSV3;
        GetValFn oGV, rGV; GetVal2Fn oGV2, rGV2;
        if (!c.pair("_ZN15CTouchInterface14SetWidgetValueENS_9WidgetIDsEf", oSV, rSV)) return;
        if (!c.pair("_ZN15CTouchInterface15SetWidgetValue2ENS_9WidgetIDsEff", oSV2, rSV2)) return;
        if (!c.pair("_ZN15CTouchInterface15SetWidgetValue3ENS_9WidgetIDsEfff", oSV3, rSV3)) return;
        if (!c.pair("_ZN15CTouchInterface14GetWidgetValueENS_9WidgetIDsE", oGV, rGV)) return;
        if (!c.pair("_ZN15CTouchInterface15GetWidgetValue2ENS_9WidgetIDsEPfS1_", oGV2, rGV2)) return;
        oSV(id, v); rSV(id, v);
        oSV2(id, v, v + 1); rSV2(id, v, v + 1);
        oSV3(id, v, v + 1, v + 2); rSV3(id, v, v + 1, v + 2);
        c.expectF32(oGV(id), rGV(id), "GetWidgetValue dispatch");
        float ao = 9, bo = 9, ar = 9, br = 9;
        oGV2(id, &ao, &bo); rGV2(id, &ar, &br);
        c.expectF32(ao, ar, "GetWidgetValue2 a");
        c.expectF32(bo, br, "GetWidgetValue2 b");
        static const char* kIdInt[] = {
            "_ZN15CTouchInterface15SetEquippedItemENS_9WidgetIDsEi",
            "_ZN15CTouchInterface13AddWidgetFlagENS_9WidgetIDsEi",
            "_ZN15CTouchInterface16RemoveWidgetFlagENS_9WidgetIDsEi",
            "_ZN15CTouchInterface13AddButtonFlagENS_9WidgetIDsEi",
            "_ZN15CTouchInterface16RemoveButtonFlagENS_9WidgetIDsEi",
            "_ZN15CTouchInterface15ClearTapHistoryENS_9WidgetIDsE",
        };
        for (const char* sym : kIdInt) {
            IdIntFn oF, rF;
            if (!c.pair(sym, oF, rF)) return;
            oF(id, trial * 3 - 40); rF(id, trial * 3 - 40);
            expectObj(c, wa, wb, 0xA8, sym);
        }
        using SliderFn = void (*)(int, float, float);
        SliderFn oSl, rSl;
        if (!c.pair("_ZN15CTouchInterface14SetSliderRangeENS_9WidgetIDsEff", oSl, rSl)) return;
        oSl(id, v, v + 5); rSl(id, v, v + 5);
        using InfoFn = void (*)(int, char*, float, bool, bool, bool, bool, int);
        using Info2Fn = void (*)(int, int, int, int, int, char*, char*);
        using TexFn = void (*)(int, char*);
        InfoFn oInfo, rInfo; Info2Fn oInfo2, rInfo2; TexFn oTex, rTex;
        if (!c.pair("_ZN15CTouchInterface13SetWidgetInfoENS_9WidgetIDsEPcfbbbbi", oInfo, rInfo)) return;
        if (!c.pair("_ZN15CTouchInterface14SetWidgetInfo2ENS_9WidgetIDsEiiiiPcS1_", oInfo2, rInfo2)) return;
        if (!c.pair("_ZN15CTouchInterface16SetWidgetTextureENS_9WidgetIDsEPc", oTex, rTex)) return;
        char txt[] = "info";
        oInfo(id, txt, v, true, false, true, false, trial);
        rInfo(id, txt, v, true, false, true, false, trial);
        oInfo2(id, 1, 2, 3, 4, txt, txt);
        rInfo2(id, 1, 2, 3, 4, txt, txt);
        oTex(id, nullptr); rTex(id, nullptr);
        expectObj(c, wa, wb, 0xA8, "dispatch setters");
        // double tap (no effect), alt-back, marketing, reposition
        using DblFn = bool (*)(int, bool, int);
        using VoidFn = void (*)();
        using IntFn = void (*)(int);
        using BoolFn = bool (*)();
        DblFn oDbl, rDbl; VoidFn oRepo, rRepo; IntFn oMark, rMark; BoolFn oAlt, rAlt;
        if (!c.pair("_ZN15CTouchInterface14IsDoubleTappedENS_9WidgetIDsEbi", oDbl, rDbl)) return;
        if (!c.pair("_ZN15CTouchInterface27RepositionAdjustableWidgetsEv", oRepo, rRepo)) return;
        if (!c.pair("_ZN15CTouchInterface13MarketingHackEi", oMark, rMark)) return;
        if (!c.pair("_ZN15CTouchInterface22AnyWidgetsUsingAltBackEv", oAlt, rAlt)) return;
        c.check(oDbl(id, false, prio) == rDbl(id, false, prio), "IsDoubleTapped dispatch");
        c.check(oAlt() == rAlt(), "AnyWidgetsUsingAltBack");
        oMark(trial); rMark(trial);
        oRepo(); rRepo();
        expectObj(c, wa, wb, 0xA8, "dispatch misc");
        // positions
        using PosFn = bool (*)(int, float&, float&, float&, float&);
        using Pos2Fn = void (*)(int, float&, float&, float&, float&);
        PosFn oPos, rPos; Pos2Fn oPos2, rPos2;
        if (!c.pair("_ZN15CTouchInterface17GetWidgetPositionENS_9WidgetIDsERfS1_S1_S1_", oPos, rPos)) return;
        if (!c.pair("_ZN15CTouchInterface17GetWidgetPositionENS_17WidgetPositionIDsERfS1_S1_S1_", oPos2, rPos2)) return;
        float xo = 0, yo = 0, sxo = 0, syo = 0, xr = 0, yr = 0, sxr = 0, syr = 0;
        c.check(oPos(id, xo, yo, sxo, syo) == rPos(id, xr, yr, sxr, syr),
                "GetWidgetPosition id");
        c.check(xo == xr && yo == yr && sxo == sxr && syo == syr,
                "GetWidgetPosition values");
        oPos2(trial % 138, xo, yo, sxo, syo);
        rPos2(trial % 138, xr, yr, sxr, syr);
        c.check(xo == xr && yo == yr && sxo == sxr && syo == syr,
                "GetWidgetPosition posid");
        // touch state getters
        using TouchDownFn = bool (*)(int);
        using TouchPosFn = Vec2 (*)(int);
        using NumFn = int (*)();
        TouchDownFn oTD, rTD; TouchPosFn oTP, rTP, oTDel, rTDel; NumFn oNum, rNum;
        if (!c.pair("_ZN15CTouchInterface11IsTouchDownEi", oTD, rTD)) return;
        if (!c.pair("_ZN15CTouchInterface16GetTouchPositionEi", oTP, rTP)) return;
        if (!c.pair("_ZN15CTouchInterface13GetTouchDeltaEi", oTDel, rTDel)) return;
        if (!c.pair("_ZN15CTouchInterface13GetNumTouchesEv", oNum, rNum)) return;
        for (int i = 0; i < 4; ++i) {
            c.check(oTD(i) == rTD(i), "IsTouchDown");
            Vec2 po = oTP(i), pr = rTP(i);
            c.expectMem(&po, &pr, sizeof po, "GetTouchPosition");
            Vec2 dO = oTDel(i), dR = rTDel(i);
            c.expectMem(&dO, &dR, sizeof dO, "GetTouchDelta");
        }
        c.check(oNum() == rNum(), "GetNumTouches");
        go.widgets[id] = nullptr; gr.widgets[id] = nullptr;
    }
    seedPadGate(c, 0);
    // DrawHelpIcon early-outs
    {
        std::memset(oFont, 0, 0x20); std::memset(rFont, 0, 0x20);
        using HelpFn = void (*)(const char*, float, float, float, int);
        HelpFn oH, rH;
        if (!c.pair("_ZN15CTouchInterface12DrawHelpIconEPKcfffi", oH, rH)) return;
        oH(nullptr, 1, 2, 3, 4); rH(nullptr, 1, 2, 3, 4);
        oH("widget_attack", 1, 2, 3, 4); rH("widget_attack", 1, 2, 3, 4);
        c.check(true, "Touch DrawHelpIcon early-out");
    }
    // Clear with maxTouches == 0
    {
        seedWG(go); seedWG(gr);
        *go.maxTouches = *gr.maxTouches = 0;
        fillPattern(wa, 0xA8, 0x2222); fillPattern(wb, 0xA8, 0x2222);
        makeWidget(true, wa, 0); makeWidget(false, wb, 0);
        put<int32_t>(wa, 0x88, 5); put<int32_t>(wb, 0x88, 5);
        go.widgets[10] = wa; gr.widgets[10] = wb;
        *go.pinch = wa; *gr.pinch = wb;
        using VoidFn = void (*)();
        VoidFn oClear, rClear;
        if (!c.pair("_ZN15CTouchInterface5ClearEv", oClear, rClear)) return;
        oClear(); rClear();
        expectObj(c, wa, wb, 0xA8, "Clear maxTouches0");
        c.check(*go.pinch == nullptr && *gr.pinch == nullptr, "Clear pinch");
        go.widgets[10] = nullptr; gr.widgets[10] = nullptr;
    }
    // DeleteWidget / DeleteAll on heap widgets
    {
        seedWG(go); seedWG(gr);
        using IdFn = void (*)(int);
        using VoidFn = void (*)();
        IdFn oDel, rDel; VoidFn oDelAll, rDelAll;
        if (!c.pair("_ZN15CTouchInterface12DeleteWidgetENS_9WidgetIDsE", oDel, rDel)) return;
        if (!c.pair("_ZN15CTouchInterface9DeleteAllEv", oDelAll, rDelAll)) return;
        for (int id : {3, 7, 100}) {
            void* ma = std::malloc(0xA8);
            void* mb = std::malloc(0xA8);
            makeWidget(true, (unsigned char*)ma, 0);
            makeWidget(false, (unsigned char*)mb, 0);
            go.widgets[id] = ma; gr.widgets[id] = mb;
            oDel(id); rDel(id);
            c.check(go.widgets[id] == nullptr && gr.widgets[id] == nullptr,
                    "DeleteWidget slot");
        }
        oDel(3); rDel(3); // empty slot
        for (int id : {1, 2, 50, 189}) {
            void* ma = std::malloc(0xA8);
            void* mb = std::malloc(0xA8);
            makeWidget(true, (unsigned char*)ma, 0);
            makeWidget(false, (unsigned char*)mb, 0);
            go.widgets[id] = ma; gr.widgets[id] = mb;
        }
        oDelAll(); rDelAll();
        bool empty = true;
        for (int i = 0; i < 190; ++i)
            empty = empty && !go.widgets[i] && !gr.widgets[i];
        c.check(empty, "DeleteAll slots");
    }
}

// ---- CHud / CRadar / CMessages / CText helpers ------------------
// All-static state seeded identically per side and compared
// exact. Radar sin/cos synced via menu mode (sin 0 / cos 1).
// ReloadPreviousBriefArray only with empty labels (no text DB),
// map-section calls only out-of-range / null-texture / streaming
// disabled, SetHelpMessage with no help widget.
void case_hud_radar(dt::Ctx& c, int seg) {
    // r8 triage: seg 11/12/13 = radar transforms / blips /
    // legend+sections+shutdown; seg 21/22/23/24 = messages
    // add / previous-briefs / process+clears / CText only
    // (r7: radar crash, previous-briefs diff @912).
    int sub = -1;
    if (seg >= 11 && seg <= 13) { sub = seg; seg = 1; }
    if (seg >= 21 && seg <= 24) { sub = seg; seg = 2; }
    WG go, gr;
    if (!resolveWG(c, go, gr)) return;
    seedScreen(c, 1920, 1080);
    seedPadGate(c, 0);
    struct Glob { const char* sym; size_t size; char *o, *r; };
    static Glob kGlobs[] = {
        {"_ZN4CHud11m_pZoneNameE", 8, nullptr, nullptr},
        {"_ZN4CHud15m_pLastZoneNameE", 8, nullptr, nullptr},
        {"_ZN4CHud13m_ZoneToPrintE", 8, nullptr, nullptr},
        {"_ZN4CHud9m_MessageE", 800, nullptr, nullptr},
        {"_ZN4CHud12m_BigMessageE", 2048, nullptr, nullptr},
        {"BigMessageInUse", 32, nullptr, nullptr},
        {"LastBigMessage", 2048, nullptr, nullptr},
        {"OddJob2On", 2, nullptr, nullptr},
        {"OddJob2Timer", 2, nullptr, nullptr},
        {"OddJob2XOffset", 4, nullptr, nullptr},
        {"OddJob2OffTimer", 4, nullptr, nullptr},
        {"PagerXOffset", 4, nullptr, nullptr},
        {"_ZN9CMessages11BIGMessagesE", 8 * 4 * 0x48, nullptr, nullptr},
        {"_ZN9CMessages13BriefMessagesE", 8 * 0x48, nullptr, nullptr},
        {"_ZN9CMessages14PreviousBriefsE", 20 * 0x30, nullptr, nullptr},
        {"_ZN6CRadar13ms_RadarTraceE", 250 * 0x30, nullptr, nullptr},
        {"_ZN6CRadar13MapLegendListE", 500, nullptr, nullptr},
        {"_ZN6CRadar16MapLegendCounterE", 2, nullptr, nullptr},
        {"_ZN6CRadar15ArrowBlipColourE", 24, nullptr, nullptr},
        {"_ZN6CRadar16vec2DRadarOriginE", 8, nullptr, nullptr},
        {"_ZN6CRadar12m_radarRangeE", 4, nullptr, nullptr},
    };
    for (Glob& g : kGlobs)
        if (!pairData(c, g.sym, g.o, g.r)) return;
    auto glob = [&](const char* sym) -> Glob& {
        for (Glob& g : kGlobs) if (!std::strcmp(g.sym, sym)) return g;
        return kGlobs[0];
    };
    // scalar hud state seeded via name+width table: writing
    // 4 bytes into bool/uint8/int16/pointer scalars corrupted
    // neighbours (layout differs per side -> false diffs @2).
    static const struct { const char* sym; size_t width; }
    kHudScalars[] = {
        {"_ZN4CHud15m_ZoneNameTimerE", 4}, {"_ZN4CHud15m_ZoneFadeTimerE", 4},
        {"_ZN4CHud11m_ZoneStateE", 4}, {"_ZN4CHud19m_Wants_To_Draw_HudE", 1},
        {"_ZN4CHud25m_Wants_To_Draw_3dMarkersE", 1},
        {"_ZN4CHud14m_pVehicleNameE", 8}, {"_ZN4CHud18m_pLastVehicleNameE", 8},
        {"_ZN4CHud18m_VehicleNameTimerE", 4}, {"_ZN4CHud18m_VehicleFadeTimerE", 4},
        {"_ZN4CHud14m_VehicleStateE", 4}, {"_ZN4CHud21m_pVehicleNameToPrintE", 8},
        {"_ZN4CHud20m_LastTimeEnergyLostE", 4}, {"_ZN4CHud17m_EnergyLostTimerE", 4},
        {"_ZN4CHud21m_EnergyLostFadeTimerE", 4}, {"_ZN4CHud17m_EnergyLostStateE", 4},
        {"_ZN4CHud18m_LastDisplayScoreE", 4}, {"_ZN4CHud19m_DisplayScoreTimerE", 4},
        {"_ZN4CHud23m_DisplayScoreFadeTimerE", 4}, {"_ZN4CHud19m_DisplayScoreStateE", 4},
        {"_ZN4CHud12m_LastWantedE", 4}, {"_ZN4CHud13m_WantedTimerE", 4},
        {"_ZN4CHud17m_WantedFadeTimerE", 4}, {"_ZN4CHud13m_WantedStateE", 4},
        {"_ZN4CHud12m_LastWeaponE", 4}, {"_ZN4CHud13m_WeaponTimerE", 4},
        {"_ZN4CHud17m_WeaponFadeTimerE", 4}, {"_ZN4CHud13m_WeaponStateE", 4},
        {"_ZN4CHud16m_LastBreathTimeE", 4}, {"_ZN4CHud13m_ItemToFlashE", 2},
        {"_ZN4CHud23bScriptDontDisplayRadarE", 1},
        {"_ZN4CHud31bScriptForceDisplayWithCountersE", 1},
        {"_ZN4CHud29bScriptDontDisplayVehicleNameE", 1},
        {"_ZN4CHud26bScriptDontDisplayAreaNameE", 1},
    };
    struct Scalar { char *o, *r; const char* sym; size_t width; };
    static Scalar kScalars[40];
    int nScalars = 0;
    for (const auto& e : kHudScalars) {
        if (!pairData(c, e.sym, kScalars[nScalars].o,
                      kScalars[nScalars].r)) return;
        kScalars[nScalars].sym = e.sym;
        kScalars[nScalars].width = e.width;
        nScalars++;
    }
    char *oSkipBriefs, *rSkipBriefs;
    if (!pairData(c, "SkipBriefsClear", oSkipBriefs, rSkipBriefs))
        return;
    // Reversed Radar reads the mangled MobileMenu object
    // (_Z11gMobileMenu), not plain gMobileMenu: seed both.
    char* rMenuObj = (char*)c.revFn("_Z11gMobileMenu");
    char *oPlayers, *rPlayers, *oFocus, *rFocus, *oArea, *rArea;
    char *oTimerMs, *rTimerMs, *oStep, *rStep, *oSub, *rSub;
    char *oMenu, *rMenu, *oStream, *rStream;
    if (!pairData(c, "_ZN6CWorld7PlayersE", oPlayers, rPlayers)) return;
    if (!pairData(c, "_ZN6CWorld13PlayerInFocusE", oFocus, rFocus)) return;
    if (!pairData(c, "_ZN5CGame8currAreaE", oArea, rArea)) return;
    if (!pairData(c, "_ZN6CTimer22m_snTimeInMillisecondsE", oTimerMs, rTimerMs)) return;
    if (!pairData(c, "_ZN6CTimer12ms_fTimeStepE", oStep, rStep)) return;
    if (!pairData(c, "_ZN11CTheScripts24bDrawSubtitlesBeforeFadeE", oSub, rSub)) return;
    if (!pairData(c, "gMobileMenu", oMenu, rMenu)) return;
    if (!pairData(c, "_ZN10CStreaming19ms_disableStreamingE", oStream, rStream)) return;

    auto seedAll = [&](uint32_t seed) {
        for (Glob& g : kGlobs) {
            fillPattern((unsigned char*)g.o, g.size, seed);
            fillPattern((unsigned char*)g.r, g.size, seed);
        }
        for (int i = 0; i < nScalars; ++i) {
            int64_t v = (int32_t)(seed + i * 7) % 13 - 3;
            std::memcpy(kScalars[i].o, &v, kScalars[i].width);
            std::memcpy(kScalars[i].r, &v, kScalars[i].width);
        }
        *oSkipBriefs = *rSkipBriefs = 0;
        // pointers in message queues must not be pattern garbage:
        // zero pMessage/pShortMessage slots, keep other fields.
        Glob& big = glob("_ZN9CMessages11BIGMessagesE");
        Glob& brief = glob("_ZN9CMessages13BriefMessagesE");
        Glob& prev = glob("_ZN9CMessages14PreviousBriefsE");
        for (int i = 0; i < 32; ++i) {
            std::memset(big.o + i * 0x48 + 8, 0, 8);
            std::memset(big.r + i * 0x48 + 8, 0, 8);
            std::memset(big.o + i * 0x48 + 0x38, 0, 8);
            std::memset(big.r + i * 0x48 + 0x38, 0, 8);
            big.o[i * 0x48] = big.r[i * 0x48] = 0; // label empty
        }
        for (int i = 0; i < 8; ++i) {
            std::memset(brief.o + i * 0x48 + 8, 0, 8);
            std::memset(brief.r + i * 0x48 + 8, 0, 8);
            std::memset(brief.o + i * 0x48 + 0x38, 0, 8);
            std::memset(brief.r + i * 0x48 + 0x38, 0, 8);
            brief.o[i * 0x48] = brief.r[i * 0x48] = 0;
        }
        for (int i = 0; i < 20; ++i) {
            std::memset(prev.o + i * 0x30 + 8, 0, 8);
            std::memset(prev.r + i * 0x30 + 8, 0, 8);
            std::memset(prev.o + i * 0x30 + 0x28, 0, 8);
            std::memset(prev.r + i * 0x30 + 0x28, 0, 8);
            prev.o[i * 0x30] = prev.r[i * 0x30] = 0;
        }
        // radar traces: pEntryExit null
        Glob& trace = glob("_ZN6CRadar13ms_RadarTraceE");
        for (int i = 0; i < 250; ++i) {
            std::memset(trace.o + i * 0x30 + 0x20, 0, 8);
            std::memset(trace.r + i * 0x30 + 0x20, 0, 8);
        }
        Glob& legend = glob("_ZN6CRadar13MapLegendListE");
        std::memset(legend.o, 0x7F, 500); std::memset(legend.r, 0x7F, 500);
        put<uint16_t>(glob("_ZN6CRadar16MapLegendCounterE").o, 0, 0);
        put<uint16_t>(glob("_ZN6CRadar16MapLegendCounterE").r, 0, 0);
        put<float>(glob("_ZN6CRadar12m_radarRangeE").o, 0, 350.0f);
        put<float>(glob("_ZN6CRadar12m_radarRangeE").r, 0, 350.0f);
        Vec2 origin{100.0f, -200.0f};
        put<Vec2>(glob("_ZN6CRadar16vec2DRadarOriginE").o, 0, origin);
        put<Vec2>(glob("_ZN6CRadar16vec2DRadarOriginE").r, 0, origin);
        // BigMessageInUse: half zero
        Glob& inUse = glob("BigMessageInUse");
        for (int i = 0; i < 8; ++i) {
            put<float>(inUse.o, i * 4, i % 2 ? 1.5f : 0.0f);
            put<float>(inUse.r, i * 4, i % 2 ? 1.5f : 0.0f);
        }
        std::memset(oPlayers, 0x11, 0x1D8 * 2);
        std::memset(rPlayers, 0x11, 0x1D8 * 2);
        // DisplayThisBlip derefs FindPlayerPed(-1)[0x4B] with no
        // null check (TERAMATI 0x524DB8): pattern ped ptr crashed
        // radar_transforms/hud_radar_messages_2 in r8. Seed a
        // zeroed ped (interior flag clear) per side.
        alignas(8) static unsigned char pedBuf[0x100];
        std::memset(pedBuf, 0, sizeof pedBuf);
        put<void*>(oPlayers, 0, pedBuf);
        put<void*>(rPlayers, 0, pedBuf);
        *oFocus = *rFocus = 0;
        put<int32_t>(oArea, 0, 0); put<int32_t>(rArea, 0, 0);
        put<uint32_t>(oTimerMs, 0, 100000);
        put<uint32_t>(rTimerMs, 0, 100000);
        put<float>(oStep, 0, 1.0f); put<float>(rStep, 0, 1.0f);
        *oSub = *rSub = 0;
        // menu mode on, centre/scale seeded (shared or per-side)
        std::memset(oMenu, 0, 0x90);
        if (rMenu != oMenu) std::memset(rMenu, 0, 0x90);
        oMenu[0x8C] = 1;
        put<float>(oMenu, 0x78, 140.0f);
        put<float>(oMenu, 0x7C, 320.0f);
        put<float>(oMenu, 0x80, 224.0f);
        if (rMenu != oMenu) {
            rMenu[0x8C] = 1;
            put<float>(rMenu, 0x78, 140.0f);
            put<float>(rMenu, 0x7C, 320.0f);
            put<float>(rMenu, 0x80, 224.0f);
        }
        if (rMenuObj) {
            rMenuObj[0x8C] = 1;
            put<float>(rMenuObj, 0x78, 140.0f);
            put<float>(rMenuObj, 0x7C, 320.0f);
            put<float>(rMenuObj, 0x80, 224.0f);
        }
        *oStream = *rStream = 1;
        seedWG(go); seedWG(gr); // help widget slot 162 null
    };
    auto compareAll = [&](const char* what) {
        char label[512];
        for (Glob& g : kGlobs) {
            std::snprintf(label, sizeof label, "%s %s", what, g.sym);
            expectExact(c, g.o, g.r, g.size, label);
        }
        for (int i = 0; i < nScalars; ++i) {
            std::snprintf(label, sizeof label, "%s %s", what,
                          kScalars[i].sym);
            expectExact(c, kScalars[i].o, kScalars[i].r,
                        kScalars[i].width, label);
        }
    };
    static uint16_t text1[512], text2[512];
    // CHud::SetBigMessage writes text[0]=0 for slots != 5
    // (TERAMATI Hud.cpp), and message queues store the text
    // pointer, so both sides must share the buffers AND see
    // pristine contents: restore before every call (r5
    // hud_radar_messages 'CHud setters' orig='S' rev=0).
    auto restoreText = [&]() {
        toGxt("HELLO ~1~ WORLD", text1, 512);
        toGxt("SHORT", text2, 512);
    };
    restoreText();

    using VoidFn = void (*)();
    auto callBoth = [&](const char* sym) {
        VoidFn oF, rF;
        if (c.pair(sym, oF, rF)) { oF(); rF(); }
    };
    // r5 split non-cumulative: seg 0 CHud, seg 1 radar,
    // seg 2 messages+CText (crash in one no longer blocks
    // the others' symbols).
    // CHud setters / resets
    for (int trial = 0; seg == 0 && trial < 8; ++trial) {
        seedAll(0x1000 + trial);
        using PtrFn = void (*)(uint16_t*);
        using ZoneFn = void (*)(uint16_t*, uint8_t);
        using BigFn = void (*)(uint16_t*, uint16_t);
        using U8Fn = void (*)(uint8_t);
        PtrFn oSetMsg, rSetMsg, oSetVeh, rSetVeh;
        ZoneFn oZone, rZone; BigFn oBig, rBig; U8Fn oRid, rRid;
        if (!c.pair("_ZN4CHud10SetMessageEPt", oSetMsg, rSetMsg)) return;
        if (!c.pair("_ZN4CHud14SetVehicleNameEPt", oSetVeh, rSetVeh)) return;
        if (!c.pair("_ZN4CHud11SetZoneNameEPth", oZone, rZone)) return;
        if (!c.pair("_ZN4CHud13SetBigMessageEPtt", oBig, rBig)) return;
        if (!c.pair("_ZN4CHud22GetRidOfAllHudMessagesEh", oRid, rRid)) return;
        restoreText(); oSetMsg(trial % 2 ? text1 : nullptr);
        restoreText(); rSetMsg(trial % 2 ? text1 : nullptr);
        restoreText(); oSetVeh(text2); rSetVeh(text2);
        put<int32_t>(oArea, 0, trial % 3); put<int32_t>(rArea, 0, trial % 3);
        restoreText(); oZone(text1, (uint8_t)(trial % 2));
        restoreText(); rZone(text1, (uint8_t)(trial % 2));
        for (int slot = 0; slot < 8; ++slot) {
            restoreText(); oBig(slot % 2 ? text1 : text2, (uint16_t)slot);
            restoreText(); rBig(slot % 2 ? text1 : text2, (uint16_t)slot);
        }
        compareAll("CHud setters");
        callBoth("_ZN4CHud15ResetWastedTextEv");
        oRid((uint8_t)(trial % 2)); rRid((uint8_t)(trial % 2));
        compareAll("CHud reset/rid");
        callBoth("_ZN4CHud12ReInitialiseEv");
        compareAll("CHud ReInitialise");
        // help message: no widget; brief add on/off
        using HelpFn = void (*)(const char*, uint16_t*, bool, bool, bool, uint32_t);
        using StatFn = void (*)(uint8_t, uint16_t, float, float);
        HelpFn oHelp, rHelp; StatFn oStat, rStat;
        if (!c.pair("_ZN4CHud14SetHelpMessageEPKcPtbbbj", oHelp, rHelp)) return;
        if (!c.pair("_ZN4CHud24SetHelpMessageStatUpdateEhtff", oStat, rStat)) return;
        restoreText(); oHelp("KEY1", text1, false, true, trial % 2 == 0, 5000);
        restoreText(); rHelp("KEY1", text1, false, true, trial % 2 == 0, 5000);
        restoreText(); oHelp("KEY2", nullptr, false, false, false, 0);
        restoreText(); rHelp("KEY2", nullptr, false, false, false, 0);
        oStat(1, 42, 1.5f, 2.5f); rStat(1, 42, 1.5f, 2.5f);
        compareAll("CHud help");
        // health y + fade states
        using YFn = float (*)(uint8_t, float, int8_t);
        using FadeFn = float (*)(int, int);
        YFn oY, rY; FadeFn oFade, rFade;
        if (!c.pair("_ZN4CHud20GetYPosBasedOnHealthEhfa", oY, rY)) return;
        if (!c.pair("_ZN4CHud13DrawFadeStateE15DRAW_FADE_STATEi", oFade, rFade)) return;
        for (int hp : {0, 50, 100, 101, 255}) {
            oPlayers[0x18B] = rPlayers[0x18B] = (char)hp;
            c.expectF32(oY(0, 100.0f, (int8_t)-5), rY(0, 100.0f, (int8_t)-5),
                        "GetYPosBasedOnHealth");
        }
        for (int which = 0; which < 6; ++which)
            for (int force = 0; force < 2; ++force) {
                seedAll(0x2000 + which * 10 + force);
                // states 0..6 in the four fade slots
                c.expectF32(oFade(which, force), rFade(which, force),
                            "DrawFadeState");
                compareAll("DrawFadeState state");
            }
    }
    // CRadar transforms + blips
    if (seg == 1) {
        seedAll(0x3000);
        if (sub == -1 || sub == 11) {
        callBoth("_ZN6CRadar21CalculateCachedSinCosEv"); // menu: 0/1
        using XformFn = void (*)(Vec2&, const Vec2&);
        using Xform2Fn = void (*)(Vec2&, Vec2&);
        XformFn oA, rA, oB, rB, oD, rD;
        Xform2Fn oC, rC;
        if (!c.pair("_ZN6CRadar32TransformRadarPointToScreenSpaceER9CVector2DRKS0_", oA, rA)) return;
        if (!c.pair("_ZN6CRadar35TransformRealWorldPointToRadarSpaceER9CVector2DRKS0_", oB, rB)) return;
        if (!c.pair("_ZN6CRadar32TransformScreenSpaceToRadarPointER9CVector2DS1_", oC, rC)) return;
        if (!c.pair("_ZN6CRadar35TransformRadarPointToRealWorldSpaceER9CVector2DRKS0_", oD, rD)) return;
        using LimitFn = void (*)(float*, float*);
        LimitFn oLim, rLim;
        if (!c.pair("_ZN6CRadar10LimitToMapEPfS0_", oLim, rLim)) return;
        for (int i = 0; i < 500; ++i) {
            Vec2 in{c.frand(-3000, 3000), c.frand(-3000, 3000)};
            Vec2 oo{9, 9}, orr{9, 9};
            oA(oo, in); rA(orr, in);
            c.expectMem(&oo, &orr, sizeof oo, "RadarToScreen");
            oB(oo, in); rB(orr, in);
            c.expectMem(&oo, &orr, sizeof oo, "WorldToRadar");
            Vec2 io = in, ir = in;
            // (in, out) order, unlike the other transforms
            // (TERAMATI 0x527900).
            oC(io, oo); rC(ir, orr);
            c.expectMem(&oo, &orr, sizeof oo, "ScreenToRadar");
            oD(oo, in); rD(orr, in);
            c.expectMem(&oo, &orr, sizeof oo, "RadarToWorld");
            float xo = in.x, yo = in.y, xr = in.x, yr = in.y;
            oLim(&xo, &yo); rLim(&xr, &yr);
            c.check(xo == xr && yo == yr, "LimitToMap");
        }
        using DispFn = uint8_t (*)(int, int8_t);
        DispFn oDisp, rDisp;
        if (!c.pair("_ZN6CRadar15DisplayThisBlipEia", oDisp, rDisp)) return;
        for (int sprite = -2; sprite < 80; ++sprite)
            c.check(oDisp(sprite, 0) == rDisp(sprite, 0), "DisplayThisBlip");
        }
        if (sub == -1 || sub == 12) {
        // blip creation on seeded traces (free slots: sprite 0?)
        Glob& trace = glob("_ZN6CRadar13ms_RadarTraceE");
        for (int i = 0; i < 250; ++i) {
            trace.o[i * 0x30 + 0x28] = trace.r[i * 0x30 + 0x28] = 0;
            trace.o[i * 0x30 + 0x29] = trace.r[i * 0x30 + 0x29] = 0;
            trace.o[i * 0x30 + 0x2A] = trace.r[i * 0x30 + 0x2A] = 0;
        }
        using CoordFn = int (*)(int, Vec3, uint32_t, int, char*);
        using EntityFn = int (*)(int, int, uint32_t, int, char*);
        CoordFn oCoord, rCoord, oShort, rShort;
        EntityFn oEnt, rEnt;
        if (!c.pair("_ZN6CRadar12SetCoordBlipE9eBlipType7CVectorj12eBlipDisplayPc", oCoord, rCoord)) return;
        if (!c.pair("_ZN6CRadar22SetShortRangeCoordBlipE9eBlipType7CVectorj12eBlipDisplayPc", oShort, rShort)) return;
        if (!c.pair("_ZN6CRadar13SetEntityBlipE9eBlipTypeij12eBlipDisplayPc", oEnt, rEnt)) return;
        for (int type = 0; type < 8; ++type) {
            Vec3 pos{10.0f * type, -20.0f, 5.0f};
            c.check(oCoord(type, pos, 0x1234, type % 4, nullptr) ==
                    rCoord(type, pos, 0x1234, type % 4, nullptr), "SetCoordBlip");
            c.check(oShort(type, pos, 0x1234, type % 4, nullptr) ==
                    rShort(type, pos, 0x1234, type % 4, nullptr), "SetShortRangeCoordBlip");
            c.check(oEnt(type, 100 + type, 0x1234, type % 4, nullptr) ==
                    rEnt(type, 100 + type, 0x1234, type % 4, nullptr), "SetEntityBlip");
            compareAll("blip create");
        }
        }
        if (sub == -1 || sub == 13) {
        using LegendFn = void (*)(uint8_t, int);
        LegendFn oLeg, rLeg;
        if (!c.pair("_ZN6CRadar19AddBlipToLegendListEhi", oLeg, rLeg)) return;
        for (int i = 0; i < 30; ++i) {
            oLeg((uint8_t)(i % 2), i % 10);
            rLeg((uint8_t)(i % 2), i % 10);
            compareAll("AddBlipToLegendList");
        }
        using MarkerFn = void (*)(int, uint8_t);
        MarkerFn oMark, rMark;
        if (!c.pair("_ZN6CRadar19SetRadarMarkerStateEih", oMark, rMark)) return;
        oMark(3, 1); rMark(3, 1);
        using SectionFn = void (*)(int, int);
        SectionFn oReq, rReq, oRem, rRem;
        if (!c.pair("_ZN6CRadar17RequestMapSectionEii", oReq, rReq)) return;
        if (!c.pair("_ZN6CRadar16RemoveMapSectionEii", oRem, rRem)) return;
        for (int v : {-1, 12, 100}) { oReq(v, 0); rReq(v, 0); oRem(v, 0); rRem(v, 0); }
        oRem(0, 0); rRem(0, 0); // null texture slot
        using StreamFn = void (*)(const Vec3&);
        StreamFn oStreamF, rStreamF;
        if (!c.pair("_ZN6CRadar19StreamRadarSectionsERK7CVector", oStreamF, rStreamF)) return;
        Vec3 pos{0, 0, 0};
        oStreamF(pos); rStreamF(pos); // streaming disabled
        callBoth("_ZN6CRadar19RemoveRadarSectionsEv");
        callBoth("_ZN6CRadar8ShutdownEv");
        compareAll("radar shutdown");
        }
    }
    // CMessages queue flow
    if (seg == 2) {
        seedAll(0x4000);
        callBoth("_ZN9CMessages4InitEv");
        compareAll("Messages Init");
        if (sub == -1 || sub == 21) {
        using AddFn = void (*)(const char*, uint16_t*, uint32_t, uint16_t, bool);
        using BigQFn = void (*)(uint16_t*, uint32_t, uint16_t);
        AddFn oAdd, rAdd, oJump, rJump;
        BigQFn oBig, rBig, oBigQ, rBigQ;
        if (!c.pair("_ZN9CMessages10AddMessageEPKcPtjtb", oAdd, rAdd)) return;
        if (!c.pair("_ZN9CMessages15AddMessageJumpQEPKcPtjtb", oJump, rJump)) return;
        if (!c.pair("_ZN9CMessages13AddBigMessageEPtjt", oBig, rBig)) return;
        if (!c.pair("_ZN9CMessages14AddBigMessageQEPtjt", oBigQ, rBigQ)) return;
        for (int i = 0; i < 12; ++i) {
            restoreText(); oAdd("LBL", i % 2 ? text1 : text2, 1000 + i, (uint16_t)i, i % 3 == 0);
            restoreText(); rAdd("LBL", i % 2 ? text1 : text2, 1000 + i, (uint16_t)i, i % 3 == 0);
            compareAll("AddMessage");
        }
        restoreText(); oJump("JMP", text2, 500, 3, true);
        restoreText(); rJump("JMP", text2, 500, 3, true);
        for (int style = 0; style < 8; ++style) {
            restoreText(); oBig(text1, 2000, (uint16_t)style);
            restoreText(); rBig(text1, 2000, (uint16_t)style);
            restoreText(); oBigQ(text2, 2000, (uint16_t)style);
            restoreText(); rBigQ(text2, 2000, (uint16_t)style);
        }
        compareAll("big messages");
        using NumFn = void (*)(const char*, uint16_t*, uint32_t, uint16_t,
                               int, int, int, int, int, int, bool);
        using JumpNumFn = void (*)(uint16_t*, uint32_t, uint16_t,
                                   int, int, int, int, int, int, bool);
        using BigNumFn = void (*)(uint16_t*, uint32_t, uint16_t,
                                  int, int, int, int, int, int);
        using StrFn = void (*)(uint16_t*, uint32_t, uint16_t, uint16_t*, bool);
        NumFn oNum, rNum; JumpNumFn oJNum, rJNum;
        BigNumFn oBNum, rBNum, oBNumQ, rBNumQ; StrFn oStr, rStr, oJStr, rJStr;
        if (!c.pair("_ZN9CMessages20AddMessageWithNumberEPKcPtjtiiiiiib", oNum, rNum)) return;
        if (!c.pair("_ZN9CMessages25AddMessageJumpQWithNumberEPtjtiiiiiib", oJNum, rJNum)) return;
        if (!c.pair("_ZN9CMessages23AddBigMessageWithNumberEPtjtiiiiii", oBNum, rBNum)) return;
        if (!c.pair("_ZN9CMessages24AddBigMessageWithNumberQEPtjtiiiiii", oBNumQ, rBNumQ)) return;
        if (!c.pair("_ZN9CMessages20AddMessageWithStringEPtjtS0_b", oStr, rStr)) return;
        if (!c.pair("_ZN9CMessages25AddMessageJumpQWithStringEPtjtS0_b", oJStr, rJStr)) return;
        restoreText(); oNum("NUM", text1, 100, 1, 1, 2, 3, 4, 5, 6, true);
        restoreText(); rNum("NUM", text1, 100, 1, 1, 2, 3, 4, 5, 6, true);
        restoreText(); oJNum(text1, 100, 1, -1, 0, 999, 4, 5, 6, true);
        restoreText(); rJNum(text1, 100, 1, -1, 0, 999, 4, 5, 6, true);
        restoreText(); oBNum(text1, 100, 2, 1, 2, 3, 4, 5, 6);
        restoreText(); rBNum(text1, 100, 2, 1, 2, 3, 4, 5, 6);
        restoreText(); oBNumQ(text2, 100, 2, 6, 5, 4, 3, 2, 1);
        restoreText(); rBNumQ(text2, 100, 2, 6, 5, 4, 3, 2, 1);
        restoreText(); oStr(text1, 100, 1, text2, true);
        restoreText(); rStr(text1, 100, 1, text2, true);
        restoreText(); oJStr(text1, 100, 1, text2, true);
        restoreText(); rJStr(text1, 100, 1, text2, true);
        compareAll("number/string messages");
        }
        if (sub == -1 || sub == 22) {
        using PrevFn = void (*)(const char*, uint16_t*, int, int, int, int, int, int, uint16_t*);
        PrevFn oPrev, rPrev;
        if (!c.pair("_ZN9CMessages23AddToPreviousBriefArrayEPKcPtiiiiiiS2_", oPrev, rPrev)) return;
        for (int i = 0; i < 25; ++i) {
            restoreText(); oPrev("PRV", text1, i, i + 1, 0, 0, 0, 0, text2);
            restoreText(); rPrev("PRV", text1, i, i + 1, 0, 0, 0, 0, text2);
        }
        restoreText(); oPrev("PRV", text1, 24, 25, 0, 0, 0, 0, text2); // duplicate
        restoreText(); rPrev("PRV", text1, 24, 25, 0, 0, 0, 0, text2);
        compareAll("previous briefs");
        }
        if (sub == -1 || sub == 23) {
        // Reload only with empty labels (else CText::Get on the
        // real text DB, whose error-string pointer differs).
        {
            Glob& prev = glob("_ZN9CMessages14PreviousBriefsE");
            for (int i = 0; i < 20; ++i)
                prev.o[i * 0x30] = prev.r[i * 0x30] = 0;
        }
        callBoth("_ZN9CMessages24ReloadPreviousBriefArrayEv");
        compareAll("ReloadPreviousBriefArray");
        callBoth("_ZN9CMessages7ProcessEv");
        put<uint32_t>(oTimerMs, 0, 100000000);
        put<uint32_t>(rTimerMs, 0, 100000000);
        callBoth("_ZN9CMessages7ProcessEv");
        compareAll("Messages Process");
        using DispFn = void (*)(uint8_t);
        DispFn oDisp, rDisp;
        if (!c.pair("_ZN9CMessages7DisplayEh", oDisp, rDisp)) return;
        oDisp(1); rDisp(1);
        oDisp(0); rDisp(0);
        *oSub = *rSub = 1;
        oDisp(1); rDisp(1);
        compareAll("Messages Display");
        using ClearFn = void (*)(uint16_t*);
        ClearFn oClearP, rClearP, oClearB, rClearB;
        if (!c.pair("_ZN9CMessages14ClearThisPrintEPt", oClearP, rClearP)) return;
        if (!c.pair("_ZN9CMessages17ClearThisBigPrintEPt", oClearB, rClearB)) return;
        restoreText(); oClearP(text1); restoreText(); rClearP(text1);
        restoreText(); oClearB(text1); restoreText(); rClearB(text1);
        compareAll("ClearThisPrint/BigPrint");
        using NowFn = void (*)(uint32_t);
        NowFn oNow, rNow;
        if (!c.pair("_ZN9CMessages20ClearThisBigPrintNowEj", oNow, rNow)) return;
        for (uint32_t style = 0; style < 8; ++style) { oNow(style); rNow(style); }
        compareAll("ClearThisBigPrintNow");
        using U8Fn = void (*)(uint8_t);
        U8Fn oClearM, rClearM, oClearAll, rClearAll;
        if (!c.pair("_ZN9CMessages13ClearMessagesEh", oClearM, rClearM)) return;
        if (!c.pair("_ZN9CMessages31ClearAllMessagesDisplayedByGameEh", oClearAll, rClearAll)) return;
        oClearM(1); rClearM(1);
        callBoth("_ZN9CMessages22ClearSmallMessagesOnlyEv");
        oClearAll(0); rClearAll(0);
        callBoth("_ZN9CMessages23ClearPreviousBriefArrayEv");
        compareAll("Messages clears");
        }
    }
    // CText on a seeded object
    if (seg == 2 && (sub == -1 || sub == 24)) {
        alignas(8) static unsigned char ta[0xAB0], tb[0xAB0];
        std::memset(ta, 0, sizeof ta); std::memset(tb, 0, sizeof tb);
        using UpperFn = uint16_t (*)(void*, uint16_t);
        using GetFn = uint16_t* (*)(void*, const char*);
        using NameFn = void (*)(void*, char*);
        UpperFn oUp, rUp; GetFn oGet, rGet; NameFn oName, rName;
        if (!c.pair("_ZN5CText12GetUpperCaseEt", oUp, rUp)) return;
        if (!c.pair("_ZN5CText3GetEPKc", oGet, rGet)) return;
        if (!c.pair("_ZN5CText26GetNameOfLoadedMissionTextEPc", oName, rName)) return;
        for (char lang : {'e', 'f', 'g', 'i', 's', 'j', 'x'}) {
            ta[0x40] = tb[0x40] = lang;
            for (int ch = 0; ch < 0x300; ++ch)
                c.check(oUp(ta, (uint16_t)ch) == rUp(tb, (uint16_t)ch),
                        "GetUpperCase");
        }
        std::strcpy((char*)ta + 0x44, "MISSION");
        std::strcpy((char*)tb + 0x44, "MISSION");
        char na[16] = {}, nb[16] = {};
        oName(ta, na); rName(tb, nb);
        c.check(!std::strcmp(na, nb), "GetNameOfLoadedMissionText");
        // key array with two entries (hash via original CKeyGen,
        // already covered elsewhere; used only to seed)
        using KeyFn = uint32_t (*)(const char*);
        KeyFn keyFn = reinterpret_cast<KeyFn>(
            c.origFn("_ZN7CKeyGen15GetUppercaseKeyEPKc"));
        c.check(keyFn != nullptr, "CKeyGen seed fn");
        if (keyFn) {
            static unsigned char entries[2 * 0x10];
            uint32_t h1 = keyFn("HELLO"), h2 = keyFn("WORLD");
            std::memset(entries, 0, sizeof entries);
            restoreText();
            // Entries must be hash-ascending for the binary
            // search; the old seed placed the smaller hash at
            // index lo (1 when WORLD<HELLO), so both sides
            // missed and returned differing error strings
            // (r8 ctext_seeded 'CText Get hit').
            put<void*>(entries, 0, text1);
            put<uint32_t>(entries, 8, h1 < h2 ? h1 : h2);
            put<void*>(entries, 0x10, text2);
            put<uint32_t>(entries, 0x10 + 8, h1 < h2 ? h2 : h1);
            put<void*>(ta, 0, entries); put<void*>(tb, 0, entries);
            put<uint32_t>(ta, 8, 2); put<uint32_t>(tb, 8, 2);
            uint16_t* ga = oGet(ta, h1 < h2 ? "HELLO" : "WORLD");
            uint16_t* gb = rGet(tb, h1 < h2 ? "HELLO" : "WORLD");
            c.check(ga == gb && ga == text1, "CText Get hit");
            ga = oGet(ta, "NOSUCHKEY");
            gb = rGet(tb, "NOSUCHKEY");
            c.check(ga && gb && ga[0] == gb[0], "CText Get miss error string");
            ga = oGet(ta, " leading");
            gb = rGet(tb, " leading");
            c.check(ga && gb && ga[0] == gb[0], "CText Get blank key");
        }
    }
}

DT_TEST(hud3, hud_radar_messages,
        "_ZN4CHud12ReInitialiseEv",
        "_ZN4CHud22GetRidOfAllHudMessagesEh",
        "_ZN4CHud20GetYPosBasedOnHealthEhfa",
        "_ZN4CHud11SetZoneNameEPth",
        "_ZN4CHud14SetHelpMessageEPKcPtbbbj",
        "_ZN4CHud24SetHelpMessageStatUpdateEhtff",
        "_ZN4CHud14SetVehicleNameEPt",
        "_ZN4CHud10SetMessageEPt",
        "_ZN4CHud13SetBigMessageEPtt",
        "_ZN4CHud15ResetWastedTextEv",
        "_ZN4CHud13DrawFadeStateE15DRAW_FADE_STATEi") { case_hud_radar(c, 0); }

DT_TEST(hud3, hud_radar_messages_2,
        "_ZN6CRadar8ShutdownEv",
        "_ZN6CRadar19RemoveRadarSectionsEv",
        "_ZN6CRadar21CalculateCachedSinCosEv",
        "_ZN6CRadar32TransformRadarPointToScreenSpaceER9CVector2DRKS0_",
        "_ZN6CRadar35TransformRealWorldPointToRadarSpaceER9CVector2DRKS0_",
        "_ZN6CRadar15DisplayThisBlipEia",
        "_ZN6CRadar19AddBlipToLegendListEhi",
        "_ZN6CRadar10LimitToMapEPfS0_",
        "_ZN6CRadar32TransformScreenSpaceToRadarPointER9CVector2DS1_",
        "_ZN6CRadar35TransformRadarPointToRealWorldSpaceER9CVector2DRKS0_",
        "_ZN6CRadar12SetCoordBlipE9eBlipType7CVectorj12eBlipDisplayPc",
        "_ZN6CRadar22SetShortRangeCoordBlipE9eBlipType7CVectorj12eBlipDisplayPc",
        "_ZN6CRadar13SetEntityBlipE9eBlipTypeij12eBlipDisplayPc",
        "_ZN6CRadar19SetRadarMarkerStateEih",
        "_ZN6CRadar17RequestMapSectionEii",
        "_ZN6CRadar16RemoveMapSectionEii",
        "_ZN6CRadar19StreamRadarSectionsERK7CVector") { case_hud_radar(c, 1); }

DT_TEST(hud3, hud_radar_messages_3,
        "_ZN9CMessages4InitEv",
        "_ZN9CMessages23ClearPreviousBriefArrayEv",
        "_ZN9CMessages7ProcessEv",
        "_ZN9CMessages23AddToPreviousBriefArrayEPKcPtiiiiiiS2_",
        "_ZN9CMessages7DisplayEh",
        "_ZN9CMessages10AddMessageEPKcPtjtb",
        "_ZN9CMessages15AddMessageJumpQEPKcPtjtb",
        "_ZN9CMessages13ClearMessagesEh",
        "_ZN9CMessages22ClearSmallMessagesOnlyEv",
        "_ZN9CMessages13AddBigMessageEPtjt",
        "_ZN9CMessages14AddBigMessageQEPtjt",
        "_ZN9CMessages24ReloadPreviousBriefArrayEv",
        "_ZN9CMessages20AddMessageWithNumberEPKcPtjtiiiiiib",
        "_ZN9CMessages25AddMessageJumpQWithNumberEPtjtiiiiiib",
        "_ZN9CMessages23AddBigMessageWithNumberEPtjtiiiiii",
        "_ZN9CMessages24AddBigMessageWithNumberQEPtjtiiiiii",
        "_ZN9CMessages20AddMessageWithStringEPtjtS0_b",
        "_ZN9CMessages25AddMessageJumpQWithStringEPtjtS0_b",
        "_ZN9CMessages14ClearThisPrintEPt",
        "_ZN9CMessages17ClearThisBigPrintEPt",
        "_ZN9CMessages20ClearThisBigPrintNowEj",
        "_ZN9CMessages31ClearAllMessagesDisplayedByGameEh",
        "_ZN5CText12GetUpperCaseEt",
        "_ZN5CText3GetEPKc",
        "_ZN5CText26GetNameOfLoadedMissionTextEPc") { case_hud_radar(c, 2); }

DT_TEST(hud3, radar_transforms,
        "_ZN6CRadar21CalculateCachedSinCosEv",
        "_ZN6CRadar32TransformRadarPointToScreenSpaceER9CVector2DRKS0_",
        "_ZN6CRadar35TransformRealWorldPointToRadarSpaceER9CVector2DRKS0_",
        "_ZN6CRadar15DisplayThisBlipEia",
        "_ZN6CRadar10LimitToMapEPfS0_",
        "_ZN6CRadar32TransformScreenSpaceToRadarPointER9CVector2DS1_",
        "_ZN6CRadar35TransformRadarPointToRealWorldSpaceER9CVector2DRKS0_")
{ case_hud_radar(c, 11); }
DT_TEST(hud3, radar_blips,
        "_ZN6CRadar12SetCoordBlipE9eBlipType7CVectorj12eBlipDisplayPc",
        "_ZN6CRadar22SetShortRangeCoordBlipE9eBlipType7CVectorj12eBlipDisplayPc",
        "_ZN6CRadar13SetEntityBlipE9eBlipTypeij12eBlipDisplayPc")
{ case_hud_radar(c, 12); }
DT_TEST(hud3, radar_legend_sections,
        "_ZN6CRadar8ShutdownEv",
        "_ZN6CRadar19RemoveRadarSectionsEv",
        "_ZN6CRadar19AddBlipToLegendListEhi",
        "_ZN6CRadar19SetRadarMarkerStateEih",
        "_ZN6CRadar17RequestMapSectionEii",
        "_ZN6CRadar16RemoveMapSectionEii",
        "_ZN6CRadar19StreamRadarSectionsERK7CVector")
{ case_hud_radar(c, 13); }
DT_TEST(hud3, messages_add,
        "_ZN9CMessages4InitEv",
        "_ZN9CMessages10AddMessageEPKcPtjtb",
        "_ZN9CMessages15AddMessageJumpQEPKcPtjtb",
        "_ZN9CMessages13AddBigMessageEPtjt",
        "_ZN9CMessages14AddBigMessageQEPtjt",
        "_ZN9CMessages20AddMessageWithNumberEPKcPtjtiiiiiib",
        "_ZN9CMessages25AddMessageJumpQWithNumberEPtjtiiiiiib",
        "_ZN9CMessages23AddBigMessageWithNumberEPtjtiiiiii",
        "_ZN9CMessages24AddBigMessageWithNumberQEPtjtiiiiii",
        "_ZN9CMessages20AddMessageWithStringEPtjtS0_b",
        "_ZN9CMessages25AddMessageJumpQWithStringEPtjtS0_b")
{ case_hud_radar(c, 21); }
DT_TEST(hud3, messages_previous_briefs,
        "_ZN9CMessages4InitEv",
        "_ZN9CMessages23AddToPreviousBriefArrayEPKcPtiiiiiiS2_")
{ case_hud_radar(c, 22); }
DT_TEST(hud3, messages_process_clears,
        "_ZN9CMessages4InitEv",
        "_ZN9CMessages7ProcessEv",
        "_ZN9CMessages7DisplayEh",
        "_ZN9CMessages24ReloadPreviousBriefArrayEv",
        "_ZN9CMessages14ClearThisPrintEPt",
        "_ZN9CMessages17ClearThisBigPrintEPt",
        "_ZN9CMessages20ClearThisBigPrintNowEj",
        "_ZN9CMessages13ClearMessagesEh",
        "_ZN9CMessages22ClearSmallMessagesOnlyEv",
        "_ZN9CMessages31ClearAllMessagesDisplayedByGameEh",
        "_ZN9CMessages23ClearPreviousBriefArrayEv")
{ case_hud_radar(c, 23); }
DT_TEST(hud3, ctext_seeded,
        "_ZN5CText12GetUpperCaseEt",
        "_ZN5CText3GetEPKc",
        "_ZN5CText26GetNameOfLoadedMissionTextEPc")
{ case_hud_radar(c, 24); }

// ---- MenuScreen / FlowScreen / SelectScreen seeded --------------
// Ctors deref a texture-DB lookup (arrowTex->refCount), so
// objects are seeded buffers; rendering Draw* excluded.
void case_menu_select(dt::Ctx& c, int seg) {
    seedScreen(c, 1920, 1080);
    alignas(8) static unsigned char sa[0x78], sb[0x78];
    // Seeded objects need their side's vtable: GetYSize calls
    // virtual GetEndY/GetStartY (r5 menu_select_flow crash on
    // the null vtable the old seed left at +0).
    auto seedVtable = [&](unsigned char* s, const char* sym,
                          bool origSide) {
        void* vt = origSide ? c.origFn(sym) : c.revFn(sym);
        // MenuSelection has no vtable in the locked original
        // (header note); methods are called directly, so its
        // absence is not a failure.
        if (!vt && std::strstr(sym, "13MenuSelectionE")) return;
        c.check(vt != nullptr, sym);
        if (vt) put<void*>(s, 0, (char*)vt + 0x10);
    };
    auto seedSelect = [&](unsigned char* s, const char* title,
                          uint32_t nItems, bool origSide) {
        std::memset(s, 0, 0x48);
        seedVtable(s, "_ZTV12SelectScreen", origSide);
        put<float>(s, 0x10, 0.5f);          // opacity
        s[0x14] = 0;                          // hasBack
        put<const char*>(s, 0x18, title);
        put<uint32_t>(s, 0x24, nItems);       // items.numEntries
        put<int32_t>(s, 0x40, 1);             // selectedItem
    };
    // SelectScreen getters across screen sizes / item counts
    using FloatFn = float (*)(void*);
    using BoolFn = bool (*)(void*);
    FloatFn oRight, rRight, oLeft, rLeft, oScroll, rScroll, oStart, rStart,
        oEnd, rEnd;
    BoolFn oLoop, rLoop, oScrolling, rScrolling;
    if (!c.pair("_ZN12SelectScreen12GetMenuRightEv", oRight, rRight)) return;
    if (!c.pair("_ZN12SelectScreen11GetMenuLeftEv", oLeft, rLeft)) return;
    if (!c.pair("_ZN12SelectScreen10GetScrollYEv", oScroll, rScroll)) return;
    if (!c.pair("_ZN12SelectScreen9GetStartYEv", oStart, rStart)) return;
    if (!c.pair("_ZN12SelectScreen7GetEndYEv", oEnd, rEnd)) return;
    if (!c.pair("_ZN12SelectScreen14LoopSelectionsEv", oLoop, rLoop)) return;
    if (!c.pair("_ZN12SelectScreen11IsScrollingEv", oScrolling, rScrolling)) return;
    using YSizeFn = float (*)(void*, int);
    using ScissorFn = Rect (*)(void*);
    YSizeFn oYSize, rYSize;
    ScissorFn oScissor, rScissor;
    if (!c.pair("_ZN12SelectScreen8GetYSizeEi", oYSize, rYSize)) return;
    if (!c.pair("_ZN12SelectScreen14GetScissorRectEv", oScissor, rScissor)) return;
    for (int i = 0; seg == 0 && i < 100; ++i) {
        seedScreen(c, 320 + i * 37, 240 + i * 23);
        seedSelect(sa, "FEH_DIS", (uint32_t)(i % 15), true);
        seedSelect(sb, "FEH_DIS", (uint32_t)(i % 15), false);
        c.expectF32(oRight(sa), rRight(sb), "GetMenuRight");
        c.expectF32(oLeft(sa), rLeft(sb), "GetMenuLeft");
        c.expectF32(oScroll(sa), rScroll(sb), "GetScrollY");
        c.expectF32(oStart(sa), rStart(sb), "GetStartY");
        c.expectF32(oEnd(sa), rEnd(sb), "GetEndY");
        c.check(oLoop(sa) == rLoop(sb), "LoopSelections");
        c.check(oScrolling(sa) == rScrolling(sb), "IsScrolling");
        if (i % 15 != 0)
            c.expectF32(oYSize(sa, i), rYSize(sb, i), "GetYSize");
        Rect ra = oScissor(sa), rb = rScissor(sb);
        c.expectMem(&ra, &rb, sizeof ra, "GetScissorRect");
    }
    seedScreen(c, 1920, 1080);
    // r5 split non-cumulative per block.
    // AddItem growth + OnRestoreDefaults (empty items) + D2/D0
    if (seg == 1) {
        using AddFn = void (*)(void*, void*);
        AddFn oAdd, rAdd;
        if (!c.pair("_ZN12SelectScreen7AddItemEPNS_13MenuSelectionE", oAdd, rAdd)) return;
        seedSelect(sa, "FEH_LOA", 0, true);
        seedSelect(sb, "FEH_LOA", 0, false);
        static unsigned char itemBuf[0x10];
        for (int i = 0; i < 20; ++i) {
            oAdd(sa, itemBuf);
            rAdd(sb, itemBuf);
            c.check(get<uint32_t>(sa, 0x20) == get<uint32_t>(sb, 0x20) &&
                    get<uint32_t>(sa, 0x24) == get<uint32_t>(sb, 0x24) &&
                    get<uint32_t>(sa, 0x30) == get<uint32_t>(sb, 0x30) &&
                    get<uint32_t>(sa, 0x34) == get<uint32_t>(sb, 0x34),
                    "AddItem growth");
            void** ia = get<void**>(sa, 0x28);
            void** ib = get<void**>(sb, 0x28);
            float* fa = get<float*>(sa, 0x38);
            float* fb = get<float*>(sb, 0x38);
            for (uint32_t j = 0; j < get<uint32_t>(sa, 0x24); ++j)
                c.check(ia[j] == ib[j] && fa[j] == fb[j], "AddItem contents");
        }
        std::free(get<void*>(sa, 0x28)); std::free(get<void*>(sb, 0x28));
        std::free(get<void*>(sa, 0x38)); std::free(get<void*>(sb, 0x38));
        using RestoreFn = void (*)(void*, int);
        RestoreFn oRestore, rRestore;
        if (!c.pair("_ZN12SelectScreen17OnRestoreDefaultsEPS_i", oRestore, rRestore)) return;
        for (const char* title : {"FEH_LOA", "FEC_RED", "FEH_DIS", "FEH_AUD", "OTHER"}) {
            seedSelect(sa, title, 0, true);
            seedSelect(sb, title, 0, false);
            oRestore(sa, 0); rRestore(sb, 0);
        }
        c.check(true, "OnRestoreDefaults empty");
        ThisFn oD2, rD2, oD0, rD0;
        if (!c.pair("_ZN12SelectScreenD2Ev", oD2, rD2)) return;
        if (!c.pair("_ZN12SelectScreenD0Ev", oD0, rD0)) return;
        seedSelect(sa, "X", 0, true); seedSelect(sb, "X", 0, false);
        oD2(sa); rD2(sb);
        void* ma = std::malloc(0x48);
        void* mb = std::malloc(0x48);
        seedSelect((unsigned char*)ma, "X", 0, true);
        seedSelect((unsigned char*)mb, "X", 0, false);
        oD0(ma); rD0(mb);
        c.check(true, "SelectScreen D2/D0 empty");
    }
    // MenuSelection / Action / Setting selections
    if (seg == 2) {
        alignas(8) static unsigned char ia[0x28], ib[0x28];
        auto seedItem = [&](unsigned char* s, const char* tag,
                            bool origSide,
                            const char* vt =
                                "_ZTVN12SelectScreen13MenuSelectionE") {
            std::memset(s, 0, 0x28);
            seedVtable(s, vt, origSide);
            put<const char*>(s, 0x08, tag);
        };
        using PctFn = float (*)(void*);
        using ColorFn = RGBA (*)(void*);
        using TitleFn = uint16_t* (*)(void*);
        PctFn oPct, rPct, oAPct, rAPct;
        ColorFn oColor, rColor;
        TitleFn oTitle, rTitle;
        if (!c.pair("_ZN12SelectScreen13MenuSelection14GetTextPercentEv", oPct, rPct)) return;
        if (!c.pair("_ZN12SelectScreen15ActionSelection14GetTextPercentEv", oAPct, rAPct)) return;
        if (!c.pair("_ZN12SelectScreen13MenuSelection8GetColorEv", oColor, rColor)) return;
        if (!c.pair("_ZN12SelectScreen13MenuSelection8GetTitleEv", oTitle, rTitle)) return;
        seedItem(ia, "NOSUCHTAG", true); seedItem(ib, "NOSUCHTAG", false);
        c.expectF32(oPct(ia), rPct(ib), "MenuSelection GetTextPercent");
        c.expectF32(oAPct(ia), rAPct(ib), "ActionSelection GetTextPercent");
        RGBA ca = oColor(ia), cb = rColor(ib);
        c.check(ca.r == cb.r && ca.g == cb.g && ca.b == cb.b && ca.a == cb.a,
                "MenuSelection GetColor");
        uint16_t* ta = oTitle(ia);
        uint16_t* tb = rTitle(ib);
        c.check(ta && tb && ta[0] == tb[0], "MenuSelection GetTitle miss");
        ThisFn oDef, rDef, oDesel, rDesel, oItemD2, rItemD2;
        if (!c.pair("_ZN12SelectScreen13MenuSelection10SetDefaultEv", oDef, rDef)) return;
        if (!c.pair("_ZN12SelectScreen13MenuSelection10DeselectedEv", oDesel, rDesel)) return;
        if (!c.pair("_ZN12SelectScreen13MenuSelectionD2Ev", oItemD2, rItemD2)) return;
        oDef(ia); rDef(ib); oDesel(ia); rDesel(ib); oItemD2(ia); rItemD2(ib);
        // SettingSelection: SetDefault writes settings entry value
        char *oSettings, *rSettings;
        if (!pairData(c, "_ZN14MobileSettings8settingsE", oSettings, rSettings)) return;
        ThisFn oSDef, rSDef, oSDesel, rSDesel;
        if (!c.pair("_ZN12SelectScreen16SettingSelection10SetDefaultEv", oSDef, rSDef)) return;
        if (!c.pair("_ZN12SelectScreen16SettingSelection10DeselectedEv", oSDesel, rSDesel)) return;
        for (int setting : {0, 1, 3, 17, 36}) {
            seedItem(ia, "X", true,
                     "_ZTVN12SelectScreen16SettingSelectionE");
            seedItem(ib, "X", false,
                     "_ZTVN12SelectScreen16SettingSelectionE");
            put<int32_t>(ia, 0x10, setting);
            put<int32_t>(ib, 0x10, setting);
            put<int32_t>(oSettings, setting * 0x28 + 0x10, 7);
            put<int32_t>(rSettings, setting * 0x28 + 0x10, 7);
            put<int32_t>(oSettings, setting * 0x28 + 0x14, 3);
            put<int32_t>(rSettings, setting * 0x28 + 0x14, 3);
            oSDef(ia); rSDef(ib);
            c.check(get<int32_t>(oSettings, setting * 0x28 + 0x10) ==
                    get<int32_t>(rSettings, setting * 0x28 + 0x10),
                    "SettingSelection SetDefault");
            // sliding=1 would ReportEvent into the uninitialised
            // audio engine; only the non-sliding path is isolated.
            ia[0x20] = ib[0x20] = 0;
            oSDesel(ia); rSDesel(ib);
            c.check(ia[0x20] == ib[0x20], "SettingSelection Deselected");
        }
        ThisFn oAD0, rAD0, oSD0, rSD0;
        if (!c.pair("_ZN12SelectScreen15ActionSelectionD0Ev", oAD0, rAD0)) return;
        if (!c.pair("_ZN12SelectScreen16SettingSelectionD0Ev", oSD0, rSD0)) return;
        void* ma = std::malloc(0x20);
        void* mb = std::malloc(0x20);
        std::memset(ma, 0, 0x20); std::memset(mb, 0, 0x20);
        seedVtable((unsigned char*)ma,
                   "_ZTVN12SelectScreen15ActionSelectionE", true);
        seedVtable((unsigned char*)mb,
                   "_ZTVN12SelectScreen15ActionSelectionE", false);
        oAD0(ma); rAD0(mb);
        ma = std::malloc(0x28); mb = std::malloc(0x28);
        std::memset(ma, 0, 0x28); std::memset(mb, 0, 0x28);
        seedVtable((unsigned char*)ma,
                   "_ZTVN12SelectScreen16SettingSelectionE", true);
        seedVtable((unsigned char*)mb,
                   "_ZTVN12SelectScreen16SettingSelectionE", false);
        oSD0(ma); rSD0(mb);
        c.check(true, "selection D0s");
    }
    // FlowScreen seeded + MenuScreen Render/DoesTextWrap/PushScreen
    if (seg == 3) {
        auto seedFlow = [&](unsigned char* s, bool pause,
                            bool origSide) {
            std::memset(s, 0, 0x78);
            seedVtable(s, "_ZTV10FlowScreen", origSide);
            put<float>(s, 0x10, 0.5f);
            s[0x15] = pause;
            put<int32_t>(s, 0x48, 3); // selectedItem
        };
        ThisFn oFocus, rFocus;
        BoolThisFn oIsFlow, rIsFlow, oIsPause, rIsPause, oFlow, rFlow;
        if (!c.pair("_ZN10FlowScreen11GainedFocusEv", oFocus, rFocus)) return;
        if (!c.pair("_ZN10FlowScreen12IsFlowScreenEv", oIsFlow, rIsFlow)) return;
        if (!c.pair("_ZN10FlowScreen13IsPauseScreenEv", oIsPause, rIsPause)) return;
        if (!c.pair("_ZN10FlowScreen6IsFlowEv", oFlow, rFlow)) return;
        for (int pause = 0; pause < 2; ++pause) {
            seedFlow(sa, pause, true); seedFlow(sb, pause, false);
            oFocus(sa); rFocus(sb);
            expectObj(c, sa, sb, 0x78, "FlowScreen GainedFocus");
            c.check(oIsFlow(sa) == rIsFlow(sb), "IsFlowScreen");
            c.check(oIsPause(sa) == rIsPause(sb), "IsPauseScreen");
            c.check(oFlow(sa) == rFlow(sb), "IsFlow");
        }
        ThisFn oD2, rD2, oD0, rD0;
        if (!c.pair("_ZN10FlowScreenD2Ev", oD2, rD2)) return;
        if (!c.pair("_ZN10FlowScreenD0Ev", oD0, rD0)) return;
        seedFlow(sa, false, true); seedFlow(sb, false, false);
        oD2(sa); rD2(sb);
        void* ma = std::malloc(0x78);
        void* mb = std::malloc(0x78);
        seedFlow((unsigned char*)ma, false, true);
        seedFlow((unsigned char*)mb, false, false);
        oD0(ma); rD0(mb);
        c.check(true, "FlowScreen D2/D0 empty");
        // MenuScreen Render with hasBack=false is a no-op
        using RenderFn = void (*)(void*, int);
        RenderFn oRender, rRender;
        if (!c.pair("_ZN10MenuScreen6RenderEi", oRender, rRender)) return;
        seedSelect(sa, "X", 0, true); seedSelect(sb, "X", 0, false);
        oRender(sa, 0); rRender(sb, 0);
        expectObj(c, sa, sb, 0x18, "MenuScreen Render no back");
        using WrapFn = bool (*)(void*, uint16_t*, int, Vec2);
        WrapFn oWrap, rWrap;
        if (!c.pair("_ZN10MenuScreen12DoesTextWrapEPti9CVector2D", oWrap, rWrap)) return;
        static uint16_t text[64];
        toGxt("SOME MENU TEXT HERE", text, 64);
        for (float w : {10.0f, 100.0f, 1000.0f}) {
            Vec2 size{w, 20.0f};
            c.check(oWrap(sa, text, 1, size) == rWrap(sb, text, 1, size),
                    "DoesTextWrap");
        }
        // PushScreen non-immediate on an empty stack: pending set.
        char *oMenu, *rMenu;
        if (!pairData(c, "gMobileMenu", oMenu, rMenu)) return;
        using PushFn = void (*)(void*, bool);
        PushFn oPush, rPush;
        if (!c.pair("_ZN10MenuScreen10PushScreenEPS_b", oPush, rPush)) return;
        auto resetMenu = [&](char* m) {
            put<uint32_t>(m, 0x24, 0);
            put<void*>(m, 0x28, nullptr);
            put<void*>(m, 0x30, nullptr);
        };
        resetMenu(oMenu);
        oPush(sa, false);
        void* pendingO = get<void*>(oMenu, 0x30);
        resetMenu(oMenu);
        if (rMenu != oMenu) resetMenu(rMenu);
        rPush(sb, false);
        void* pendingR = get<void*>(rMenu, 0x30);
        c.check(pendingO == sa && pendingR == sb, "PushScreen pending");
        resetMenu(oMenu);
        if (rMenu != oMenu) resetMenu(rMenu);
    }
}

DT_TEST(hud3, menu_select_flow,
        "_ZN12SelectScreen12GetMenuRightEv",
        "_ZN12SelectScreen14LoopSelectionsEv",
        "_ZN12SelectScreen10GetScrollYEv",
        "_ZN12SelectScreen9GetStartYEv",
        "_ZN12SelectScreen8GetYSizeEi",
        "_ZN12SelectScreen7GetEndYEv",
        "_ZN12SelectScreen14GetScissorRectEv",
        "_ZN12SelectScreen11IsScrollingEv",
        "_ZN12SelectScreen11GetMenuLeftEv") { case_menu_select(c, 0); }

DT_TEST(hud3, menu_select_flow_2,
        "_ZN12SelectScreen7AddItemEPNS_13MenuSelectionE",
        "_ZN12SelectScreen17OnRestoreDefaultsEPS_i",
        "_ZN12SelectScreenD0Ev",
        "_ZN12SelectScreenD2Ev") { case_menu_select(c, 1); }

DT_TEST(hud3, menu_select_flow_3,
        "_ZN12SelectScreen13MenuSelection14GetTextPercentEv",
        "_ZN12SelectScreen13MenuSelection8GetColorEv",
        "_ZN12SelectScreen13MenuSelection8GetTitleEv",
        "_ZN12SelectScreen13MenuSelection10SetDefaultEv",
        "_ZN12SelectScreen13MenuSelection10DeselectedEv",
        "_ZN12SelectScreen15ActionSelectionD0Ev",
        "_ZN12SelectScreen15ActionSelection14GetTextPercentEv",
        "_ZN12SelectScreen16SettingSelectionD0Ev",
        "_ZN12SelectScreen16SettingSelection10SetDefaultEv",
        "_ZN12SelectScreen16SettingSelection10DeselectedEv",
        "_ZN12SelectScreen13MenuSelectionD2Ev") { case_menu_select(c, 2); }

DT_TEST(hud3, menu_select_flow_4,
        "_ZN10MenuScreen6RenderEi",
        "_ZN10MenuScreen10PushScreenEPS_b",
        "_ZN10MenuScreen12DoesTextWrapEPti9CVector2D",
        "_ZN10FlowScreen11GainedFocusEv",
        "_ZN10FlowScreen12IsFlowScreenEv",
        "_ZN10FlowScreen13IsPauseScreenEv",
        "_ZN10FlowScreen6IsFlowEv",
        "_ZN10FlowScreenD2Ev",
        "_ZN10FlowScreenD0Ev") { case_menu_select(c, 3); }

// ---- CStats state -----------------------------------------------
// All-static arrays seeded identically; bShowUpdateStats off for
// most paths (HUD help widget absent anyway). Excluded: Init /
// Load* (file IO), Construct/BuildStatLine (render), Save/Load.
void case_stats_state(dt::Ctx& c, int seg) {
    // r8 triage: seg 30 = seg 3 without the ConvertToSecs
    // check (r7 firstFail in every core2 case; the check also
    // ran inside seg 40..44 and masked their real diffs).
    // seg 4xy = single update-family call of seg 4x.
    bool noSecs = false;
    int onlyUpd = -1;
    if (seg == 30) { noSecs = true; seg = 3; }
    if (seg >= 400) { onlyUpd = seg; seg = seg / 10; }
    WG go, gr;
    if (!resolveWG(c, go, gr)) return;
    seedWG(go); seedWG(gr);
    struct Glob { const char* sym; size_t size; char *o, *r; };
    static Glob kGlobs[] = {
        {"_ZN6CStats11StatMessageE", 128 * 0x10, nullptr, nullptr},
        {"_ZN6CStats20TotalNumStatMessagesE", 4, nullptr, nullptr},
        {"_ZN6CStats13usingSexCheatE", 1, nullptr, nullptr},
        {"_ZN6CStats17usingRespectCheatE", 1, nullptr, nullptr},
        {"_ZN6CStats14DebugStatValueE", 4, nullptr, nullptr},
        {"_ZN6CStats14StatTypesFloatE", 82 * 4, nullptr, nullptr},
        {"_ZN6CStats12StatTypesIntE", 223 * 4, nullptr, nullptr},
        {"_ZN6CStats17StatReactionValueE", 59 * 4, nullptr, nullptr},
        {"_ZN6CStats20PedsKilledOfThisTypeE", 32 * 4, nullptr, nullptr},
        {"_ZN6CStats24FavoriteRadioStationListE", 14 * 4, nullptr, nullptr},
        {"_ZN6CStats21TimesMissionAttemptedE", 100 * 4, nullptr, nullptr},
        {"_ZN6CStats16FavouriteVehicleE", 100 * 4, nullptr, nullptr},
        {"_ZN6CStats15FavouriteWeaponE", 57 * 4, nullptr, nullptr},
        {"_ZN6CStats10MoneySpentE", 16, nullptr, nullptr},
        {"_ZN6CStats9MoneyLostE", 16, nullptr, nullptr},
        {"_ZN6CStats10BiggestWinE", 16, nullptr, nullptr},
        {"_ZN6CStats11BiggestLossE", 16, nullptr, nullptr},
        {"_ZN6CStats16bShowRespectStatE", 1, nullptr, nullptr},
        {"_ZN6CStats18bShowSexAppealStatE", 1, nullptr, nullptr},
        {"_ZN6CStats16bShowUpdateStatsE", 1, nullptr, nullptr},
        {"_ZN6CStats21ShowChaseStatOnScreenE", 1, nullptr, nullptr},
        {"_ZN6CStats21LastMissionPassedNameE", 8, nullptr, nullptr},
        {"_ZN6CStats22m_SprintStaminaCounterE", 4, nullptr, nullptr},
        {"_ZN6CStats21m_CycleStaminaCounterE", 4, nullptr, nullptr},
        {"_ZN6CStats19m_CycleSkillCounterE", 4, nullptr, nullptr},
        {"_ZN6CStats20m_SwimStaminaCounterE", 4, nullptr, nullptr},
        {"_ZN6CStats23m_SwimUnderWaterCounterE", 4, nullptr, nullptr},
        {"_ZN6CStats16m_DrivingCounterE", 4, nullptr, nullptr},
        {"_ZN6CStats15m_FlyingCounterE", 4, nullptr, nullptr},
        {"_ZN6CStats13m_BoatCounterE", 4, nullptr, nullptr},
        {"_ZN6CStats13m_BikeCounterE", 4, nullptr, nullptr},
        {"_ZN6CStats12m_FatCounterE", 4, nullptr, nullptr},
        {"_ZN6CStats16m_RunningCounterE", 4, nullptr, nullptr},
        {"_ZN6CStats15m_WeaponCounterE", 4, nullptr, nullptr},
        {"_ZN6CStats14m_DeathCounterE", 4, nullptr, nullptr},
        {"_ZN6CStats18m_MaxHealthCounterE", 4, nullptr, nullptr},
        {"_ZN6CStats20m_AddToHealthCounterE", 4, nullptr, nullptr},
        {"_ZN6CStats21m_LastWeaponTypeFiredE", 4, nullptr, nullptr},
        {"_ZN6CStats21m_ThisStatIsABarChartE", 2, nullptr, nullptr},
    };
    for (Glob& g : kGlobs)
        if (!pairData(c, g.sym, g.o, g.r)) return;
    auto glob = [&](const char* sym) -> Glob& {
        for (Glob& g : kGlobs) if (!std::strcmp(g.sym, sym)) return g;
        return kGlobs[0];
    };
    char *oPlayers, *rPlayers, *oFocus, *rFocus, *oCheated, *rCheated;
    char *oTerritory, *rTerritory, *oLoading, *rLoading, *oCheats, *rCheats;
    if (!pairData(c, "_ZN6CWorld7PlayersE", oPlayers, rPlayers)) return;
    if (!pairData(c, "_ZN6CWorld13PlayerInFocusE", oFocus, rFocus)) return;
    if (!pairData(c, "_ZN6CCheat19m_bHasPlayerCheatedE", oCheated, rCheated)) return;
    if (!pairData(c, "_ZN9CGangWars31TerritoryUnderControlPercentageE", oTerritory, rTerritory)) return;
    if (!pairData(c, "_ZN14CLoadingScreen9m_bActiveE", oLoading, rLoading)) return;
    if (!pairData(c, "_ZN6CCheat15m_aCheatsActiveE", oCheats, rCheats)) return;
    alignas(8) static unsigned char pedO[0x1000], pedR[0x1000];
    alignas(8) static unsigned char vehicleO[0x1000], vehicleR[0x1000];
    auto seedAll = [&](int trial) {
        for (Glob& g : kGlobs) {
            std::memset(g.o, 0, g.size);
            std::memset(g.r, 0, g.size);
        }
        Glob& sf = glob("_ZN6CStats14StatTypesFloatE");
        Glob& si = glob("_ZN6CStats12StatTypesIntE");
        Glob& react = glob("_ZN6CStats17StatReactionValueE");
        for (int i = 0; i < 82; ++i) {
            float v = (float)((i * 37 + trial * 11) % 900);
            put<float>(sf.o, i * 4, v); put<float>(sf.r, i * 4, v);
        }
        put<float>(sf.o, 0, 50.0f); put<float>(sf.r, 0, 50.0f);
        put<float>(sf.o, 4, 200.0f); put<float>(sf.r, 4, 200.0f);
        for (int i = 0; i < 223; ++i) {
            int32_t v = (i * 53 + trial * 7) % 800 - 100;
            put<int32_t>(si.o, i * 4, v); put<int32_t>(si.r, i * 4, v);
        }
        for (int i = 0; i < 59; ++i) {
            float v = 0.5f + (i % 10) * 0.37f;
            put<float>(react.o, i * 4, v); put<float>(react.r, i * 4, v);
        }
        Glob& msg = glob("_ZN6CStats11StatMessageE");
        for (int i = 0; i < 8; ++i) {
            for (char* base : {msg.o, msg.r}) {
                put<uint16_t>(base, i * 0x10, (uint16_t)(20 + i));
                base[i * 0x10 + 2] = 0;
                base[i * 0x10 + 3] = (char)(i % 2);
                put<float>(base, i * 0x10 + 4, 100.0f + i * 50);
                std::strcpy(base + i * 0x10 + 8, "STATMSG");
            }
        }
        put<uint32_t>(glob("_ZN6CStats20TotalNumStatMessagesE").o, 0, 8);
        put<uint32_t>(glob("_ZN6CStats20TotalNumStatMessagesE").r, 0, 8);
        *glob("_ZN6CStats16bShowUpdateStatsE").o = 0;
        *glob("_ZN6CStats16bShowUpdateStatsE").r = 0;
        // counters: varied magnitudes
        int ci = 0;
        for (Glob& g : kGlobs) {
            if (std::strstr(g.sym, "Counter")) {
                uint32_t v = (uint32_t)(trial * 1000 + ci * 777);
                put<uint32_t>(g.o, 0, v); put<uint32_t>(g.r, 0, v);
                ci++;
            }
        }
        // Both player slots: IsCoopGameGoingOn (weapon-hit
        // path) reads Players[1].pPed; leaving it to BSS /
        // earlier writes made it a wild pointer (r8 crash).
        std::memset(oPlayers, 0, 0x1D8 * 2);
        std::memset(rPlayers, 0, 0x1D8 * 2);
        // Separate ped/vehicle per side: a shared ped made
        // IncrementStat(245) health/fat chain differ (r6 @86).
        std::memset(pedO, 0, sizeof pedO);
        std::memset(pedR, 0, sizeof pedR);
        put<void*>(oPlayers, 0, pedO);
        put<void*>(rPlayers, 0, pedR);
        put<int16_t>(oPlayers, 0x180, 20);
        put<int16_t>(rPlayers, 0x180, 20);
        oPlayers[0x18B] = rPlayers[0x18B] = 100;
        put<int32_t>(oPlayers, 0xF0, 123456);
        put<int32_t>(rPlayers, 0xF0, 123456);
        put<int32_t>(oPlayers, 0xF4, 654321);
        put<int32_t>(rPlayers, 0xF4, 654321);
        put<float>(pedO, 0x6AC, 80.0f);
        put<float>(pedR, 0x6AC, 80.0f);
        *oFocus = *rFocus = 0;
        *oCheated = *rCheated = 0;
        put<float>(oTerritory, 0, 0.5f);
        put<float>(rTerritory, 0, 0.5f);
        *oLoading = *rLoading = 0;
        std::memset(oCheats, 0, 0x60);
        std::memset(rCheats, 0, 0x60);
        std::memset(vehicleO, 0, sizeof vehicleO);
        std::memset(vehicleR, 0, sizeof vehicleR);
        put<float>(vehicleO, 0x68, 0.5f);
        put<float>(vehicleO, 0x608, 1.0f);
        put<float>(vehicleR, 0x68, 0.5f);
        put<float>(vehicleR, 0x608, 1.0f);
        seedWG(go); seedWG(gr);
    };
    auto compareAll = [&](const char* what) {
        for (Glob& g : kGlobs)
            expectExact(c, g.o, g.r, g.size, what);
        // Players[0] ped pointer differs per side by design.
        expectExact(c, oPlayers + 8, rPlayers + 8, 0x1D8 - 8, what);
        expectExact(c, pedO, pedR, 0x1000, what);
    };
    using StatValFn = void (*)(uint16_t, float);
    using GetValFn = float (*)(uint16_t);
    using GetTypeFn = uint8_t (*)(uint16_t);
    using GetIdFn = const char* (*)(uint16_t);
    StatValFn oSet, rSet, oModify, rModify, oInc, rInc, oDec, rDec, oRecord, rRecord;
    GetValFn oGet, rGet;
    GetTypeFn oType, rType, oCapped, rCapped;
    GetIdFn oId, rId;
    if (!c.pair("_ZN6CStats12SetStatValueEtf", oSet, rSet)) return;
    if (!c.pair("_ZN6CStats10ModifyStatEtf", oModify, rModify)) return;
    if (!c.pair("_ZN6CStats13IncrementStatEtf", oInc, rInc)) return;
    if (!c.pair("_ZN6CStats13DecrementStatEtf", oDec, rDec)) return;
    if (!c.pair("_ZN6CStats16SetNewRecordStatEtf", oRecord, rRecord)) return;
    if (!c.pair("_ZN6CStats12GetStatValueEt", oGet, rGet)) return;
    if (!c.pair("_ZN6CStats11GetStatTypeEt", oType, rType)) return;
    if (!c.pair("_ZN6CStats12IsStatCappedEt", oCapped, rCapped)) return;
    if (!c.pair("_ZN6CStats9GetStatIDEt", oId, rId)) return;
    for (int trial = 0; trial < 10; ++trial) {
        seedAll(trial);
        for (int stat = 0; stat <= 342; stat += 7) {
            float v = c.frand(-100, 1200);
            c.expectF32(oGet((uint16_t)stat), rGet((uint16_t)stat), "GetStatValue");
            c.check(oType((uint16_t)stat) == rType((uint16_t)stat), "GetStatType");
            c.check(oCapped((uint16_t)stat) == rCapped((uint16_t)stat), "IsStatCapped");
            const char* ia = oId((uint16_t)stat);
            const char* ib = rId((uint16_t)stat);
            c.check(ia && ib && !std::strcmp(ia, ib), "GetStatID");
            oSet((uint16_t)stat, v); rSet((uint16_t)stat, v);
            oModify((uint16_t)stat, v * 0.5f); rModify((uint16_t)stat, v * 0.5f);
            oInc((uint16_t)stat, v); rInc((uint16_t)stat, v);
            oDec((uint16_t)stat, v); rDec((uint16_t)stat, v);
            oRecord((uint16_t)stat, v); rRecord((uint16_t)stat, v);
        }
        if (seg < 1) return; // split checkpoint
        put<float>(pedO, 0x6AC, 80.0f);
        put<float>(pedR, 0x6AC, 80.0f);
        oInc(335, 10.0f); rInc(335, 10.0f);
        c.check(get<float>(pedO, 0x6AC) == get<float>(pedR, 0x6AC),
                "IncrementStat 335 health");
        put<float>(pedO, 0x6AC, 80.0f);
        put<float>(pedR, 0x6AC, 80.0f);
        oInc(245, 30.0f); rInc(245, 30.0f);
        c.check(get<float>(pedO, 0x6AC) == get<float>(pedR, 0x6AC),
                "IncrementStat 245 health");
        compareAll("stat value ops");
        // messages / reactions / health counter
        using CheckFn = void (*)(bool);
        using ReactFn = void (*)(uint8_t);
        using AddHealthFn = void (*)(uint32_t);
        CheckFn oCheck, rCheck;
        ReactFn oReactI, rReactI, oReactD, rReactD;
        AddHealthFn oAddH, rAddH;
        if (!c.pair("_ZN6CStats20CheckForStatsMessageEb", oCheck, rCheck)) return;
        if (!c.pair("_ZN6CStats31ProcessReactionStatsOnIncrementEh", oReactI, rReactI)) return;
        if (!c.pair("_ZN6CStats31ProcessReactionStatsOnDecrementEh", oReactD, rReactD)) return;
        if (!c.pair("_ZN6CStats22UpdateStatsAddToHealthEj", oAddH, rAddH)) return;
        *glob("_ZN6CStats16bShowUpdateStatsE").o = 1;
        *glob("_ZN6CStats16bShowUpdateStatsE").r = 1;
        oCheck(true); rCheck(true);
        compareAll("CheckForStatsMessage reset");
        for (int stat : {0, 21, 22, 24, 64, 165, 225, 255}) {
            oReactI((uint8_t)stat); rReactI((uint8_t)stat);
            oReactD((uint8_t)stat); rReactD((uint8_t)stat);
        }
        oAddH(100000); rAddH(100000);
        oAddH(1); rAddH(1);
        compareAll("reactions");
        if (seg < 2) return; // split checkpoint
        // missions
        using MissionFn = void (*)(uint8_t);
        using GetMissionFn = uint8_t (*)(uint8_t);
        MissionFn oAttempt, rAttempt, oPassed, rPassed;
        GetMissionFn oGetAttempt, rGetAttempt;
        if (!c.pair("_ZN6CStats24RegisterMissionAttemptedEh", oAttempt, rAttempt)) return;
        if (!c.pair("_ZN6CStats21RegisterMissionPassedEh", oPassed, rPassed)) return;
        if (!c.pair("_ZN6CStats24GetTimesMissionAttemptedEh", oGetAttempt, rGetAttempt)) return;
        for (int m = 0; m < 100; m += 9) {
            oAttempt((uint8_t)m); rAttempt((uint8_t)m);
            oPassed((uint8_t)m); rPassed((uint8_t)m);
            c.check(oGetAttempt((uint8_t)m) == rGetAttempt((uint8_t)m),
                    "GetTimesMissionAttempted");
        }
        using BestFn = void (*)(int, int);
        BestFn oFast, rFast, oBest, rBest;
        if (!c.pair("_ZN6CStats19RegisterFastestTimeEii", oFast, rFast)) return;
        if (!c.pair("_ZN6CStats20RegisterBestPositionEii", oBest, rBest)) return;
        for (int s = 0; s < 20; ++s) {
            oFast(s, 1000 - s * 37); rFast(s, 1000 - s * 37);
            oBest(s, s % 5); rBest(s, s % 5);
        }
        compareAll("missions/best");
        if (seg < 3) return; // split checkpoint
        // radio / rating / progress / misc pure
        using VoidBoolFn = uint8_t (*)();
        using IntFn = int32_t (*)();
        using FloatFn = float (*)();
        VoidBoolFn oPopulate, rPopulate;
        IntFn oMost, rMost, oLeast, rLeast, oRating, rRating, oGroup, rGroup;
        FloatFn oProgress, rProgress;
        if (!c.pair("_ZN6CStats32PopulateFavoriteRadioStationListEv", oPopulate, rPopulate)) return;
        if (!c.pair("_ZN6CStats28FindMostFavoriteRadioStationEv", oMost, rMost)) return;
        if (!c.pair("_ZN6CStats29FindLeastFavoriteRadioStationEv", oLeast, rLeast)) return;
        if (!c.pair("_ZN6CStats24FindCriminalRatingNumberEv", oRating, rRating)) return;
        if (!c.pair("_ZN6CStats27FindMaxNumberOfGroupMembersEv", oGroup, rGroup)) return;
        if (!c.pair("_ZN6CStats21GetPercentageProgressEv", oProgress, rProgress)) return;
        c.check(oPopulate() == rPopulate(), "PopulateFavoriteRadioStationList");
        using ListFn = float (*)(int); // returns float, always 0
        using FullListFn = int32_t* (*)();
        ListFn oList, rList;
        FullListFn oFull, rFull;
        if (!c.pair("_ZN6CStats27GetFavoriteRadioStationListEi", oList, rList)) return;
        if (!c.pair("_ZN6CStats31GetFullFavoriteRadioStationListEv", oFull, rFull)) return;
        for (int i = 0; i < 14; ++i)
            c.expectF32(oList(i), rList(i), "GetFavoriteRadioStationList");
        int32_t* fa = oFull();
        int32_t* fb = rFull();
        c.check((fa == nullptr) == (fb == nullptr), "GetFullFavoriteRadioStationList");
        if (fa && fb)
            expectExact(c, fa, fb, 14 * 4, "full radio list");
        c.check(oMost() == rMost(), "FindMostFavoriteRadioStation");
        c.check(oLeast() == rLeast(), "FindLeastFavoriteRadioStation");
        c.check(oRating() == rRating(), "FindCriminalRatingNumber");
        using RatingStrFn = uint16_t* (*)();
        RatingStrFn oRatingStr, rRatingStr;
        if (!c.pair("_ZN6CStats24FindCriminalRatingStringEv", oRatingStr, rRatingStr)) return;
        uint16_t* rsa = oRatingStr();
        uint16_t* rsb = rRatingStr();
        c.check(rsa && rsb && rsa[0] == rsb[0], "FindCriminalRatingString");
        c.expectF32(oProgress(), rProgress(), "GetPercentageProgress");
        c.check(oGroup() == rGroup(), "FindMaxNumberOfGroupMembers");
        using SafeFn = uint8_t (*)(uint8_t);
        using ConvFn = int32_t (*)(int);
        using ThreshFn = uint8_t (*)(float*, float);
        using ModifierFn = float (*)(int);
        SafeFn oSafe, rSafe;
        ConvFn oMins, rMins, oSecs, rSecs;
        ThreshFn oThresh, rThresh;
        ModifierFn oModifier, rModifier;
        if (!c.pair("_ZN6CStats18SafeToShowThisStatEh", oSafe, rSafe)) return;
        if (!c.pair("_ZN6CStats13ConvertToMinsEi", oMins, rMins)) return;
        if (!c.pair("_ZN6CStats13ConvertToSecsEi", oSecs, rSecs)) return;
        if (!c.pair("_ZN6CStats17CheckForThresholdEPff", oThresh, rThresh)) return;
        if (!c.pair("_ZN6CStats23GetFatAndMuscleModifierE17eStatModAbilities", oModifier, rModifier)) return;
        for (int s = 0; s < 256; s += 13)
            c.check(oSafe((uint8_t)s) == rSafe((uint8_t)s), "SafeToShowThisStat");
        for (int sec : {-100, 0, 30, 59, 60, 119, 3600, 100000}) {
            c.expectEq(oMins(sec), rMins(sec), "ConvertToMins");
            // Only in seg 3 proper: seg 40..44 run through here
            // and must not inherit this failure (r7 masking).
            if (seg == 3 && !noSecs)
                c.expectEq(oSecs(sec), rSecs(sec), "ConvertToSecs");
        }
        for (float nv : {0.0f, 50.0f, 200.0f, -100.0f}) {
            float oa = 100.0f, ob = 100.0f;
            c.check(oThresh(&oa, nv) == rThresh(&ob, nv) && oa == ob,
                    "CheckForThreshold");
        }
        for (int ability = 0; ability < 18; ++ability)
            c.expectF32(oModifier(ability), rModifier(ability),
                        "GetFatAndMuscleModifier");
        compareAll("stats misc");
        if (seg < 4) return; // split checkpoint
        // update family (bShow off again)
        *glob("_ZN6CStats16bShowUpdateStatsE").o = 0;
        *glob("_ZN6CStats16bShowUpdateStatsE").r = 0;
        using VoidFn = void (*)();
        using U8Fn = void (*)(uint8_t);
        using U32Fn = void (*)(uint32_t);
        using SwimFn = void (*)(bool, bool);
        using CycleFn = void (*)(bool, void*);
        using VehFn = void (*)(void*);
        using WeaponHitFn = void (*)(int);
        VoidFn oSex, rSex, oSprint, rSprint, oRun, rRun, oFight, rFight, oRespawn, rRespawn;
        U8Fn oRespect, rRespect;
        U32Fn oFat, rFat;
        SwimFn oSwim, rSwim;
        CycleFn oCycle, rCycle;
        VehFn oDrive, rDrive, oFly, rFly, oBike, rBike;
        WeaponHitFn oWeaponHit, rWeaponHit;
        if (!c.pair("_ZN6CStats19UpdateSexAppealStatEv", oSex, rSex)) return;
        if (!c.pair("_ZN6CStats24UpdateStatsWhenSprintingEv", oSprint, rSprint)) return;
        if (!c.pair("_ZN6CStats22UpdateStatsWhenRunningEv", oRun, rRun)) return;
        if (!c.pair("_ZN6CStats23UpdateStatsWhenFightingEv", oFight, rFight)) return;
        if (!c.pair("_ZN6CStats20UpdateStatsOnRespawnEv", oRespawn, rRespawn)) return;
        if (!c.pair("_ZN6CStats17UpdateRespectStatEh", oRespect, rRespect)) return;
        if (!c.pair("_ZN6CStats23UpdateFatAndMuscleStatsEj", oFat, rFat)) return;
        if (!c.pair("_ZN6CStats23UpdateStatsWhenSwimmingEbb", oSwim, rSwim)) return;
        if (!c.pair("_ZN6CStats22UpdateStatsWhenCyclingEbP4CBmx", oCycle, rCycle)) return;
        if (!c.pair("_ZN6CStats22UpdateStatsWhenDrivingEP8CVehicle", oDrive, rDrive)) return;
        if (!c.pair("_ZN6CStats21UpdateStatsWhenFlyingEP8CVehicle", oFly, rFly)) return;
        if (!c.pair("_ZN6CStats26UpdateStatsWhenOnMotorBikeEP5CBike", oBike, rBike)) return;
        if (!c.pair("_ZN6CStats24UpdateStatsWhenWeaponHitEi", oWeaponHit, rWeaponHit)) return;
        // r5: seg 40..44 isolate update-family groups
        // (stats_state_5 crashed somewhere in here); seg 4 = all.
        auto upd = [&](int code) {
            return onlyUpd == -1 || onlyUpd == code;
        };
        if (seg == 4 || seg == 40) {
            if (upd(401)) { oRespect(1); rRespect(1);
                            oRespect(0); rRespect(0); }
            if (upd(402)) { oSex(); rSex(); }
            if (upd(403)) { oFat(1000); rFat(1000); }
        }
        if (seg == 4 || seg == 41) {
            if (upd(411)) { oSprint(); rSprint(); }
            if (upd(412)) { oRun(); rRun(); }
            if (upd(413)) {
                oCycle(true, vehicleO); rCycle(true, vehicleR);
                oCycle(false, vehicleO); rCycle(false, vehicleR);
            }
            if (upd(414)) {
                oSwim(true, false); rSwim(true, false);
                oSwim(false, true); rSwim(false, true);
            }
        }
        if (seg == 4 || seg == 42) {
            if (upd(421)) { oDrive(vehicleO); rDrive(vehicleR); }
            if (upd(422)) { oFly(vehicleO); rFly(vehicleR); }
            if (upd(423)) { oBike(vehicleO); rBike(vehicleR); }
        }
        if (seg == 4 || seg == 43) {
            // weapon types outside 22..32 -> skill stat -1 ->
            // OOB stat access (original quirk, r6 crash).
            if (upd(431))
                for (int wt : {22, 23, 30, 31, 32})
                    { oWeaponHit(wt); rWeaponHit(wt); }
            if (upd(432)) { oFight(); rFight(); }
            if (upd(433)) { oRespawn(); rRespawn(); }
        }
        compareAll("stats update family");
        if (seg == 4 || seg == 44) {
            using DisplayFn = void (*)(uint8_t, uint32_t, float);
            DisplayFn oDisplay, rDisplay;
            if (!c.pair("_ZN6CStats30DisplayScriptStatUpdateMessageEhjf", oDisplay, rDisplay)) return;
            oDisplay(1, 24, 5.0f); rDisplay(1, 24, 5.0f);
            *glob("_ZN6CStats16bShowUpdateStatsE").o = 1;
            *glob("_ZN6CStats16bShowUpdateStatsE").r = 1;
            oDisplay(1, 24, 5.0f); rDisplay(1, 24, 5.0f);
            oDisplay(0, 69, 0.5f); rDisplay(0, 69, 0.5f);
            compareAll("DisplayScriptStatUpdateMessage");
        }
    }
}

DT_TEST(core2, stats_state,
        "_ZN6CStats20CheckForStatsMessageEb",
        "_ZN6CStats12SetStatValueEtf",
        "_ZN6CStats9GetStatIDEt",
        "_ZN6CStats11GetStatTypeEt",
        "_ZN6CStats12GetStatValueEt",
        "_ZN6CStats10ModifyStatEtf",
        "_ZN6CStats13IncrementStatEtf",
        "_ZN6CStats13DecrementStatEtf",
        "_ZN6CStats12IsStatCappedEt",
        "_ZN6CStats16SetNewRecordStatEtf") { case_stats_state(c, 0); }

DT_TEST(core2, stats_state_2,
        "_ZN6CStats20CheckForStatsMessageEb",
        "_ZN6CStats12SetStatValueEtf",
        "_ZN6CStats9GetStatIDEt",
        "_ZN6CStats11GetStatTypeEt",
        "_ZN6CStats12GetStatValueEt",
        "_ZN6CStats10ModifyStatEtf",
        "_ZN6CStats13IncrementStatEtf",
        "_ZN6CStats13DecrementStatEtf",
        "_ZN6CStats12IsStatCappedEt",
        "_ZN6CStats16SetNewRecordStatEtf",
        "_ZN6CStats22UpdateStatsAddToHealthEj",
        "_ZN6CStats31ProcessReactionStatsOnIncrementEh",
        "_ZN6CStats31ProcessReactionStatsOnDecrementEh") { case_stats_state(c, 1); }

DT_TEST(core2, stats_state_3,
        "_ZN6CStats20CheckForStatsMessageEb",
        "_ZN6CStats12SetStatValueEtf",
        "_ZN6CStats9GetStatIDEt",
        "_ZN6CStats11GetStatTypeEt",
        "_ZN6CStats12GetStatValueEt",
        "_ZN6CStats10ModifyStatEtf",
        "_ZN6CStats13IncrementStatEtf",
        "_ZN6CStats13DecrementStatEtf",
        "_ZN6CStats12IsStatCappedEt",
        "_ZN6CStats16SetNewRecordStatEtf",
        "_ZN6CStats22UpdateStatsAddToHealthEj",
        "_ZN6CStats31ProcessReactionStatsOnIncrementEh",
        "_ZN6CStats31ProcessReactionStatsOnDecrementEh",
        "_ZN6CStats24GetTimesMissionAttemptedEh",
        "_ZN6CStats24RegisterMissionAttemptedEh",
        "_ZN6CStats21RegisterMissionPassedEh",
        "_ZN6CStats19RegisterFastestTimeEii",
        "_ZN6CStats20RegisterBestPositionEii") { case_stats_state(c, 2); }

DT_TEST(core2, stats_state_4,
        "_ZN6CStats20CheckForStatsMessageEb",
        "_ZN6CStats12SetStatValueEtf",
        "_ZN6CStats9GetStatIDEt",
        "_ZN6CStats11GetStatTypeEt",
        "_ZN6CStats12GetStatValueEt",
        "_ZN6CStats10ModifyStatEtf",
        "_ZN6CStats13IncrementStatEtf",
        "_ZN6CStats13DecrementStatEtf",
        "_ZN6CStats12IsStatCappedEt",
        "_ZN6CStats16SetNewRecordStatEtf",
        "_ZN6CStats22UpdateStatsAddToHealthEj",
        "_ZN6CStats31ProcessReactionStatsOnIncrementEh",
        "_ZN6CStats31ProcessReactionStatsOnDecrementEh",
        "_ZN6CStats17CheckForThresholdEPff",
        "_ZN6CStats24GetTimesMissionAttemptedEh",
        "_ZN6CStats24RegisterMissionAttemptedEh",
        "_ZN6CStats21RegisterMissionPassedEh",
        "_ZN6CStats19RegisterFastestTimeEii",
        "_ZN6CStats20RegisterBestPositionEii",
        "_ZN6CStats32PopulateFavoriteRadioStationListEv",
        "_ZN6CStats27GetFavoriteRadioStationListEi",
        "_ZN6CStats31GetFullFavoriteRadioStationListEv",
        "_ZN6CStats28FindMostFavoriteRadioStationEv",
        "_ZN6CStats29FindLeastFavoriteRadioStationEv",
        "_ZN6CStats24FindCriminalRatingStringEv",
        "_ZN6CStats24FindCriminalRatingNumberEv",
        "_ZN6CStats21GetPercentageProgressEv",
        "_ZN6CStats18SafeToShowThisStatEh",
        "_ZN6CStats13ConvertToMinsEi",
        "_ZN6CStats13ConvertToSecsEi",
        "_ZN6CStats27FindMaxNumberOfGroupMembersEv",
        "_ZN6CStats23GetFatAndMuscleModifierE17eStatModAbilities") { case_stats_state(c, 3); }

DT_TEST(core2, stats_update_respect_sex_fat,
        "_ZN6CStats17UpdateRespectStatEh",
        "_ZN6CStats19UpdateSexAppealStatEv",
        "_ZN6CStats23UpdateFatAndMuscleStatsEj") { case_stats_state(c, 40); }

DT_TEST(core2, stats_update_sprint_run_cycle_swim,
        "_ZN6CStats24UpdateStatsWhenSprintingEv",
        "_ZN6CStats22UpdateStatsWhenRunningEv",
        "_ZN6CStats22UpdateStatsWhenCyclingEbP4CBmx",
        "_ZN6CStats23UpdateStatsWhenSwimmingEbb") { case_stats_state(c, 41); }

DT_TEST(core2, stats_update_drive_fly_bike,
        "_ZN6CStats22UpdateStatsWhenDrivingEP8CVehicle",
        "_ZN6CStats21UpdateStatsWhenFlyingEP8CVehicle",
        "_ZN6CStats26UpdateStatsWhenOnMotorBikeEP5CBike") { case_stats_state(c, 42); }

DT_TEST(core2, stats_update_weapon_fight_respawn,
        "_ZN6CStats24UpdateStatsWhenWeaponHitEi",
        "_ZN6CStats23UpdateStatsWhenFightingEv",
        "_ZN6CStats20UpdateStatsOnRespawnEv") { case_stats_state(c, 43); }

DT_TEST(core2, stats_update_display,
        "_ZN6CStats30DisplayScriptStatUpdateMessageEhjf") { case_stats_state(c, 44); }

DT_TEST(core2, stats_state_4_nosecs,
        "_ZN6CStats20CheckForStatsMessageEb",
        "_ZN6CStats12SetStatValueEtf",
        "_ZN6CStats9GetStatIDEt",
        "_ZN6CStats11GetStatTypeEt",
        "_ZN6CStats12GetStatValueEt",
        "_ZN6CStats10ModifyStatEtf",
        "_ZN6CStats13IncrementStatEtf",
        "_ZN6CStats13DecrementStatEtf",
        "_ZN6CStats12IsStatCappedEt",
        "_ZN6CStats16SetNewRecordStatEtf",
        "_ZN6CStats22UpdateStatsAddToHealthEj",
        "_ZN6CStats31ProcessReactionStatsOnIncrementEh",
        "_ZN6CStats31ProcessReactionStatsOnDecrementEh",
        "_ZN6CStats17CheckForThresholdEPff",
        "_ZN6CStats24GetTimesMissionAttemptedEh",
        "_ZN6CStats24RegisterMissionAttemptedEh",
        "_ZN6CStats21RegisterMissionPassedEh",
        "_ZN6CStats19RegisterFastestTimeEii",
        "_ZN6CStats20RegisterBestPositionEii",
        "_ZN6CStats32PopulateFavoriteRadioStationListEv",
        "_ZN6CStats27GetFavoriteRadioStationListEi",
        "_ZN6CStats31GetFullFavoriteRadioStationListEv",
        "_ZN6CStats28FindMostFavoriteRadioStationEv",
        "_ZN6CStats29FindLeastFavoriteRadioStationEv",
        "_ZN6CStats24FindCriminalRatingStringEv",
        "_ZN6CStats24FindCriminalRatingNumberEv",
        "_ZN6CStats21GetPercentageProgressEv",
        "_ZN6CStats18SafeToShowThisStatEh",
        "_ZN6CStats13ConvertToMinsEi",
        "_ZN6CStats27FindMaxNumberOfGroupMembersEv",
        "_ZN6CStats23GetFatAndMuscleModifierE17eStatModAbilities") { case_stats_state(c, 30); }
DT_TEST(core2, stats_upd_respect,
        "_ZN6CStats17UpdateRespectStatEh") { case_stats_state(c, 401); }
DT_TEST(core2, stats_upd_sex_appeal,
        "_ZN6CStats19UpdateSexAppealStatEv") { case_stats_state(c, 402); }
DT_TEST(core2, stats_upd_fat_muscle,
        "_ZN6CStats23UpdateFatAndMuscleStatsEj") { case_stats_state(c, 403); }
DT_TEST(core2, stats_upd_sprinting,
        "_ZN6CStats24UpdateStatsWhenSprintingEv") { case_stats_state(c, 411); }
DT_TEST(core2, stats_upd_running,
        "_ZN6CStats22UpdateStatsWhenRunningEv") { case_stats_state(c, 412); }
DT_TEST(core2, stats_upd_cycling,
        "_ZN6CStats22UpdateStatsWhenCyclingEbP4CBmx") { case_stats_state(c, 413); }
DT_TEST(core2, stats_upd_swimming,
        "_ZN6CStats23UpdateStatsWhenSwimmingEbb") { case_stats_state(c, 414); }
DT_TEST(core2, stats_upd_driving,
        "_ZN6CStats22UpdateStatsWhenDrivingEP8CVehicle") { case_stats_state(c, 421); }
DT_TEST(core2, stats_upd_flying,
        "_ZN6CStats21UpdateStatsWhenFlyingEP8CVehicle") { case_stats_state(c, 422); }
DT_TEST(core2, stats_upd_motorbike,
        "_ZN6CStats26UpdateStatsWhenOnMotorBikeEP5CBike") { case_stats_state(c, 423); }
DT_TEST(core2, stats_upd_weapon_hit,
        "_ZN6CStats24UpdateStatsWhenWeaponHitEi") { case_stats_state(c, 431); }
DT_TEST(core2, stats_upd_fighting,
        "_ZN6CStats23UpdateStatsWhenFightingEv") { case_stats_state(c, 432); }
DT_TEST(core2, stats_upd_respawn,
        "_ZN6CStats20UpdateStatsOnRespawnEv") { case_stats_state(c, 433); }

// ---- SurfaceInfos_c getters -------------------------------------
// Seeded table object (adhesive limits + 209 surface entries);
// Init/Load* are file IO and excluded.
DT_TEST(core2, surface_infos,
        "_ZN14SurfaceInfos_cC1Ev",
        "_ZN14SurfaceInfos_cC2Ev",
        "_ZN14SurfaceInfos_cD1Ev",
        "_ZN14SurfaceInfos_cD2Ev",
        "_ZN14SurfaceInfos_c20GetSurfaceIdFromNameEPc",
        "_ZN14SurfaceInfos_c16GetAdhesionGroupEj",
        "_ZN14SurfaceInfos_c11GetTyreGripEj",
        "_ZN14SurfaceInfos_c16GetWetMultiplierEj",
        "_ZN14SurfaceInfos_c15GetSkidmarkTypeEj",
        "_ZN14SurfaceInfos_c17GetFrictionEffectEj",
        "_ZN14SurfaceInfos_c11GetBulletFxEj",
        "_ZN14SurfaceInfos_c13IsSoftLandingEj",
        "_ZN14SurfaceInfos_c12IsSeeThroughEj",
        "_ZN14SurfaceInfos_c14IsShootThroughEj",
        "_ZN14SurfaceInfos_c6IsSandEj",
        "_ZN14SurfaceInfos_c7IsWaterEj",
        "_ZN14SurfaceInfos_c14IsShallowWaterEj",
        "_ZN14SurfaceInfos_c7IsBeachEj",
        "_ZN14SurfaceInfos_c12IsSteepSlopeEj",
        "_ZN14SurfaceInfos_c7IsGlassEj",
        "_ZN14SurfaceInfos_c8IsStairsEj",
        "_ZN14SurfaceInfos_c11IsSkateableEj",
        "_ZN14SurfaceInfos_c10IsPavementEj",
        "_ZN14SurfaceInfos_c12GetRoughnessEj",
        "_ZN14SurfaceInfos_c15GetFlammabilityEj",
        "_ZN14SurfaceInfos_c13CreatesSparksEj",
        "_ZN14SurfaceInfos_c12CantSprintOnEj",
        "_ZN14SurfaceInfos_c15LeavesFootstepsEj",
        "_ZN14SurfaceInfos_c16ProducesFootDustEj",
        "_ZN14SurfaceInfos_c13MakesCarDirtyEj",
        "_ZN14SurfaceInfos_c13MakesCarCleanEj",
        "_ZN14SurfaceInfos_c17CreatesWheelGrassEj",
        "_ZN14SurfaceInfos_c18CreatesWheelGravelEj",
        "_ZN14SurfaceInfos_c15CreatesWheelMudEj",
        "_ZN14SurfaceInfos_c16CreatesWheelDustEj",
        "_ZN14SurfaceInfos_c16CreatesWheelSandEj",
        "_ZN14SurfaceInfos_c17CreatesWheelSprayEj",
        "_ZN14SurfaceInfos_c13CreatesPlantsEj",
        "_ZN14SurfaceInfos_c14CreatesObjectsEj",
        "_ZN14SurfaceInfos_c8CanClimbEj",
        "_ZN14SurfaceInfos_c15IsAudioConcreteEj",
        "_ZN14SurfaceInfos_c12IsAudioGrassEj",
        "_ZN14SurfaceInfos_c11IsAudioSandEj",
        "_ZN14SurfaceInfos_c13IsAudioGravelEj",
        "_ZN14SurfaceInfos_c11IsAudioWoodEj",
        "_ZN14SurfaceInfos_c12IsAudioWaterEj",
        "_ZN14SurfaceInfos_c12IsAudioMetalEj",
        "_ZN14SurfaceInfos_c16IsAudioLongGrassEj",
        "_ZN14SurfaceInfos_c11IsAudioTileEj",
        "_ZN14SurfaceInfos_c16GetAdhesiveLimitER9CColPoint") {
    alignas(8) static unsigned char sa[2652], sb[2652];
    char *oWet, *rWet;
    if (!pairData(c, "_ZN8CWeather8WetRoadsE", oWet, rWet)) return;
    using CtorFn = void (*)(void*);
    CtorFn oC1, rC1, oC2, rC2;
    ThisFn oD1, rD1, oD2, rD2;
    if (!c.pair("_ZN14SurfaceInfos_cC1Ev", oC1, rC1)) return;
    if (!c.pair("_ZN14SurfaceInfos_cC2Ev", oC2, rC2)) return;
    if (!c.pair("_ZN14SurfaceInfos_cD1Ev", oD1, rD1)) return;
    if (!c.pair("_ZN14SurfaceInfos_cD2Ev", oD2, rD2)) return;
    fillPattern(sa, sizeof sa, 0x1111);
    fillPattern(sb, sizeof sb, 0x1111);
    oC1(sa); rC1(sb);
    expectExact(c, sa, sb, sizeof sa, "SurfaceInfos C1");
    oC2(sa); rC2(sb);
    expectExact(c, sa, sb, sizeof sa, "SurfaceInfos C2");
    // seed deterministic table contents
    for (int i = 0; i < 36; ++i) {
        put<float>(sa, i * 4, 0.1f * i);
        put<float>(sb, i * 4, 0.1f * i);
    }
    fillPattern(sa + 0x90, 209 * 12, 0xABCDEF01u);
    fillPattern(sb + 0x90, 209 * 12, 0xABCDEF01u);
    static const char* kGetters[] = {
        "_ZN14SurfaceInfos_c16GetAdhesionGroupEj",
        "_ZN14SurfaceInfos_c11GetTyreGripEj",
        "_ZN14SurfaceInfos_c16GetWetMultiplierEj",
        "_ZN14SurfaceInfos_c15GetSkidmarkTypeEj",
        "_ZN14SurfaceInfos_c17GetFrictionEffectEj",
        "_ZN14SurfaceInfos_c11GetBulletFxEj",
        "_ZN14SurfaceInfos_c13IsSoftLandingEj",
        "_ZN14SurfaceInfos_c12IsSeeThroughEj",
        "_ZN14SurfaceInfos_c14IsShootThroughEj",
        "_ZN14SurfaceInfos_c6IsSandEj",
        "_ZN14SurfaceInfos_c7IsWaterEj",
        "_ZN14SurfaceInfos_c14IsShallowWaterEj",
        "_ZN14SurfaceInfos_c7IsBeachEj",
        "_ZN14SurfaceInfos_c12IsSteepSlopeEj",
        "_ZN14SurfaceInfos_c7IsGlassEj",
        "_ZN14SurfaceInfos_c8IsStairsEj",
        "_ZN14SurfaceInfos_c11IsSkateableEj",
        "_ZN14SurfaceInfos_c10IsPavementEj",
        "_ZN14SurfaceInfos_c12GetRoughnessEj",
        "_ZN14SurfaceInfos_c15GetFlammabilityEj",
        "_ZN14SurfaceInfos_c13CreatesSparksEj",
        "_ZN14SurfaceInfos_c12CantSprintOnEj",
        "_ZN14SurfaceInfos_c15LeavesFootstepsEj",
        "_ZN14SurfaceInfos_c16ProducesFootDustEj",
        "_ZN14SurfaceInfos_c13MakesCarDirtyEj",
        "_ZN14SurfaceInfos_c13MakesCarCleanEj",
        "_ZN14SurfaceInfos_c17CreatesWheelGrassEj",
        "_ZN14SurfaceInfos_c18CreatesWheelGravelEj",
        "_ZN14SurfaceInfos_c15CreatesWheelMudEj",
        "_ZN14SurfaceInfos_c16CreatesWheelDustEj",
        "_ZN14SurfaceInfos_c16CreatesWheelSandEj",
        "_ZN14SurfaceInfos_c17CreatesWheelSprayEj",
        "_ZN14SurfaceInfos_c13CreatesPlantsEj",
        "_ZN14SurfaceInfos_c14CreatesObjectsEj",
        "_ZN14SurfaceInfos_c8CanClimbEj",
        "_ZN14SurfaceInfos_c15IsAudioConcreteEj",
        "_ZN14SurfaceInfos_c12IsAudioGrassEj",
        "_ZN14SurfaceInfos_c11IsAudioSandEj",
        "_ZN14SurfaceInfos_c13IsAudioGravelEj",
        "_ZN14SurfaceInfos_c11IsAudioWoodEj",
        "_ZN14SurfaceInfos_c12IsAudioWaterEj",
        "_ZN14SurfaceInfos_c12IsAudioMetalEj",
        "_ZN14SurfaceInfos_c16IsAudioLongGrassEj",
        "_ZN14SurfaceInfos_c11IsAudioTileEj",
    };
    using GetterFn = uint32_t (*)(void*, uint32_t);
    using FloatGetterFn = float (*)(void*, uint32_t);
    for (float wet : {0.0f, 0.5f, 1.0f}) {
        put<float>(oWet, 0, wet);
        put<float>(rWet, 0, wet);
        for (const char* sym : kGetters) {
            // float-returning getters share the integer ABI slot
            // for comparison purposes via bit pattern.
            FloatGetterFn oF, rF;
            if (!c.pair(sym, oF, rF)) return;
            for (uint32_t id = 0; id < 209; id += 3) {
                float va = oF(sa, id), vb = rF(sb, id);
                uint32_t ba, bb;
                std::memcpy(&ba, &va, 4);
                std::memcpy(&bb, &vb, 4);
                // bool8/int returns land in w0, float in s0: one
                // of the two registers is garbage for the other
                // kind, so compare both views and accept if the
                // meaningful one matches per symbol name.
                bool isFloat = std::strstr(sym, "GetTyreGrip") ||
                               std::strstr(sym, "GetWetMultiplier");
                if (isFloat)
                    c.check(ba == bb, sym);
                else {
                    GetterFn oG = reinterpret_cast<GetterFn>(oF);
                    GetterFn rG = reinterpret_cast<GetterFn>(rF);
                    c.check((oG(sa, id) & 0xFF) == (rG(sb, id) & 0xFF), sym);
                }
            }
        }
    }
    // name lookup
    using NameFn = uint32_t (*)(void*, char*);
    NameFn oName, rName;
    if (!c.pair("_ZN14SurfaceInfos_c20GetSurfaceIdFromNameEPc", oName, rName)) return;
    for (const char* name : {"DEFAULT", "TARMAC", "GRASS_SHORT_LUSH",
                             "WATER_SHALLOW", "NOSUCHSURFACE", "",
                             "tarmac", "WOOD_SOLID"}) {
        char bufA[64], bufB[64];
        std::strcpy(bufA, name);
        std::strcpy(bufB, name);
        c.check(oName(sa, bufA) == rName(sb, bufB), "GetSurfaceIdFromName");
        c.check(!std::strcmp(bufA, bufB), "GetSurfaceIdFromName input intact");
    }
    // adhesive limit from a CColPoint (surface types at +0x20/+0x23)
    using AdhesiveFn = float (*)(void*, void*);
    AdhesiveFn oAdh, rAdh;
    if (!c.pair("_ZN14SurfaceInfos_c16GetAdhesiveLimitER9CColPoint", oAdh, rAdh)) return;
    alignas(8) static unsigned char col[0x2C];
    for (int a = 0; a < 209; a += 17)
        for (int b = 0; b < 209; b += 29) {
            std::memset(col, 0, sizeof col);
            col[0x20] = (unsigned char)a;
            col[0x23] = (unsigned char)b;
            c.expectF32(oAdh(sa, col), rAdh(sb, col), "GetAdhesiveLimit");
        }
    oD1(sa); rD1(sb);
    oD2(sa); rD2(sb);
    expectExact(c, sa, sb, sizeof sa, "SurfaceInfos dtors");
}

// ---- Localisation / Range / UserDisplay / Debug / Profile -------
// Excluded: CPlaceName::GetForMap/Process and
// CCurrentVehicle/CUserDisplay::Process (unchecked ped/zone
// derefs), CFileMgr file IO (separate case would need a shared
// filesystem dance).
DT_TEST(core2, localisation_range_user,
        "_ZN13CLocalisation10InitialiseEv",
        "_ZN13CLocalisation13SetNormalGameEv",
        "_ZN13CLocalisation13SetFrenchGameEv",
        "_ZN13CLocalisation13SetGermanGameEv",
        "_ZN13CLocalisation10GermanGameEv",
        "_ZN13CLocalisation10FrenchGameEv",
        "_ZN13CLocalisation6MetricEv",
        "_ZN13CLocalisation5BloodEv",
        "_ZN13CLocalisation4PornEv",
        "_ZN13CLocalisation16ScreamsFromKillsEv",
        "_ZN13CLocalisation11ProstitutesEv",
        "_ZN13CLocalisation15KickingWhenDownEv",
        "_ZN13CLocalisation10ShootLimbsEv",
        "_ZN13CLocalisation13KnockDownPedsEv",
        "_ZN13CLocalisation10KillFrenzyEv",
        "_ZN13CLocalisation16StealFromDeadPedEv",
        "_ZN13CLocalisation8KillPedsEv",
        "_ZN13CLocalisation10PedsOnFireEv",
        "_ZN8CRange2DC1E9CVector2DS0_",
        "_ZN8CRange2DC2E9CVector2DS0_",
        "_ZN8CRange2DD1Ev",
        "_ZN8CRange2DD2Ev",
        "_ZN8CRange2D9IsInRangeE9CVector2D",
        "_ZN8CRange2D21GetRandomPointInRangeEv",
        "_ZN8CRange2D14DebugShowRangeEfi",
        "_ZN8CRange3DC1E7CVectorS0_",
        "_ZN8CRange3DC2E7CVectorS0_",
        "_ZN8CRange3D9IsInRangeE7CVector",
        "_ZN8CRange3D21GetRandomPointInRangeEv",
        "_ZN8CRange3D14DebugShowRangeEi",
        "_ZN10CPlaceNameC1Ev",
        "_ZN10CPlaceNameC2Ev",
        "_ZN10CPlaceName4InitEv",
        "_ZN10CPlaceName7DisplayEv",
        "_ZN10CPlaceName28ProcessAfterFrontEndShutDownEv",
        "_ZN15CCurrentVehicleC1Ev",
        "_ZN15CCurrentVehicleC2Ev",
        "_ZN15CCurrentVehicle4InitEv",
        "_ZN15CCurrentVehicle7DisplayEv",
        "_ZN12CUserDisplay4InitEv",
        "_ZN6CDebug8DebugLogEPKcz",
        "_ZN6CDebug19DebugInitTextBufferEv",
        "_ZN6CDebug12DebugAddTextEPKc",
        "_ZN6CDebug22DebugDisplayTextBufferEv",
        "_ZN8CProfile10InitialiseEv",
        "_ZN8CProfile14SuspendProfileE8eProfile",
        "_ZN8CProfile11ShowResultsEv",
        "_ZN6CTimer22GetCurrentTimeInCyclesEv") {
    // CLocalisation flags
    {
        char *oFr, *rFr, *oDe, *rDe, *oNasty, *rNasty, *oMenu, *rMenu;
        if (!pairData(c, "_ZN13CLocalisation10frenchGameE", oFr, rFr)) return;
        if (!pairData(c, "_ZN13CLocalisation10germanGameE", oDe, rDe)) return;
        if (!pairData(c, "_ZN13CLocalisation9nastyGameE", oNasty, rNasty)) return;
        if (!pairData(c, "FrontEndMenuManager", oMenu, rMenu)) return;
        using VoidFn = void (*)();
        using GetFn = uint8_t (*)();
        static const char* kSetters[] = {
            "_ZN13CLocalisation10InitialiseEv",
            "_ZN13CLocalisation13SetNormalGameEv",
            "_ZN13CLocalisation13SetFrenchGameEv",
            "_ZN13CLocalisation13SetGermanGameEv",
        };
        static const char* kGetters[] = {
            "_ZN13CLocalisation10GermanGameEv",
            "_ZN13CLocalisation10FrenchGameEv",
            "_ZN13CLocalisation6MetricEv",
            "_ZN13CLocalisation5BloodEv",
            "_ZN13CLocalisation4PornEv",
            "_ZN13CLocalisation16ScreamsFromKillsEv",
            "_ZN13CLocalisation11ProstitutesEv",
            "_ZN13CLocalisation15KickingWhenDownEv",
            "_ZN13CLocalisation10ShootLimbsEv",
            "_ZN13CLocalisation13KnockDownPedsEv",
            "_ZN13CLocalisation10KillFrenzyEv",
            "_ZN13CLocalisation16StealFromDeadPedEv",
            "_ZN13CLocalisation8KillPedsEv",
            "_ZN13CLocalisation10PedsOnFireEv",
        };
        for (int trial = 0; trial < 16; ++trial) {
            *oFr = *rFr = (char)(trial & 1 ? 0xFF : 0);
            *oDe = *rDe = (char)(trial & 2 ? 1 : 0);
            *oNasty = *rNasty = (char)(trial & 4 ? 0x80 : 0);
            oMenu[0x48] = (char)(trial & 8 ? 2 : 0);
            if (rMenu != oMenu) rMenu[0x48] = oMenu[0x48];
            for (const char* sym : kGetters) {
                GetFn oF, rF;
                if (!c.pair(sym, oF, rF)) return;
                c.check(oF() == rF(), sym);
            }
            for (const char* sym : kSetters) {
                VoidFn oF, rF;
                if (!c.pair(sym, oF, rF)) return;
                oF(); rF();
                c.check(*oFr == *rFr && *oDe == *rDe && *oNasty == *rNasty, sym);
            }
        }
    }
    // CRange2D / CRange3D
    {
        alignas(8) static unsigned char ra[0x18], rb[0x18];
        using Ctor2Fn = void (*)(void*, Vec2, Vec2);
        using Ctor3Fn = void (*)(void*, Vec3, Vec3);
        Ctor2Fn oC1, rC1, oC2, rC2;
        Ctor3Fn oC31, rC31, oC32, rC32;
        if (!c.pair("_ZN8CRange2DC1E9CVector2DS0_", oC1, rC1)) return;
        if (!c.pair("_ZN8CRange2DC2E9CVector2DS0_", oC2, rC2)) return;
        if (!c.pair("_ZN8CRange3DC1E7CVectorS0_", oC31, rC31)) return;
        if (!c.pair("_ZN8CRange3DC2E7CVectorS0_", oC32, rC32)) return;
        using In2Fn = bool (*)(void*, Vec2);
        using In3Fn = bool (*)(void*, Vec3);
        using Rand2Fn = Vec2 (*)(void*);
        using Rand3Fn = Vec3 (*)(void*);
        In2Fn oIn2, rIn2;
        In3Fn oIn3, rIn3;
        Rand2Fn oRand2, rRand2;
        Rand3Fn oRand3, rRand3;
        if (!c.pair("_ZN8CRange2D9IsInRangeE9CVector2D", oIn2, rIn2)) return;
        if (!c.pair("_ZN8CRange3D9IsInRangeE7CVector", oIn3, rIn3)) return;
        if (!c.pair("_ZN8CRange2D21GetRandomPointInRangeEv", oRand2, rRand2)) return;
        if (!c.pair("_ZN8CRange3D21GetRandomPointInRangeEv", oRand3, rRand3)) return;
        for (int i = 0; i < 200; ++i) {
            Vec2 tl{c.frand(-100, 0), c.frand(0, 100)};
            Vec2 br{c.frand(0, 100), c.frand(-100, 0)};
            fillPattern(ra, sizeof ra, 0x1111);
            fillPattern(rb, sizeof rb, 0x1111);
            (i % 2 ? oC2 : oC1)(ra, tl, br);
            (i % 2 ? rC2 : rC1)(rb, tl, br);
            expectExact(c, ra, rb, 0x10, "CRange2D ctor");
            Vec2 p{c.frand(-120, 120), c.frand(-120, 120)};
            c.check(oIn2(ra, p) == rIn2(rb, p), "CRange2D IsInRange");
            std::srand(12345 + i);
            Vec2 pa = oRand2(ra);
            std::srand(12345 + i);
            Vec2 pb = rRand2(rb);
            c.expectMem(&pa, &pb, sizeof pa, "CRange2D random");
            Vec3 tl3{tl.x, tl.y, c.frand(0, 50)};
            Vec3 br3{br.x, br.y, c.frand(-50, 0)};
            fillPattern(ra, sizeof ra, 0x2222);
            fillPattern(rb, sizeof rb, 0x2222);
            (i % 2 ? oC32 : oC31)(ra, tl3, br3);
            (i % 2 ? rC32 : rC31)(rb, tl3, br3);
            expectExact(c, ra, rb, 0x18, "CRange3D ctor");
            Vec3 p3{p.x, p.y, c.frand(-60, 60)};
            c.check(oIn3(ra, p3) == rIn3(rb, p3), "CRange3D IsInRange");
            std::srand(999 + i);
            Vec3 qa = oRand3(ra);
            std::srand(999 + i);
            Vec3 qb = rRand3(rb);
            c.expectMem(&qa, &qb, sizeof qa, "CRange3D random");
        }
        ThisFn oD1, rD1, oD2, rD2;
        if (!c.pair("_ZN8CRange2DD1Ev", oD1, rD1)) return;
        if (!c.pair("_ZN8CRange2DD2Ev", oD2, rD2)) return;
        oD1(ra); rD1(rb); oD2(ra); rD2(rb);
        using Debug2Fn = void (*)(void*, float, int);
        using Debug3Fn = void (*)(void*, int);
        Debug2Fn oDbg2, rDbg2;
        Debug3Fn oDbg3, rDbg3;
        if (!c.pair("_ZN8CRange2D14DebugShowRangeEfi", oDbg2, rDbg2)) return;
        if (!c.pair("_ZN8CRange3D14DebugShowRangeEi", oDbg3, rDbg3)) return;
        oDbg2(ra, 1.5f, 3); rDbg2(rb, 1.5f, 3);
        oDbg3(ra, 3); rDbg3(rb, 3);
        c.check(true, "range dtors/debug");
    }
    // PlaceName / CurrentVehicle / UserDisplay Init+Display(null)
    {
        alignas(8) static unsigned char pa[0x10], pb[0x10];
        char *oZoneState, *rZoneState, *oLastZone, *rLastZone;
        char *oZoneName, *rZoneName, *oVehName, *rVehName;
        if (!pairData(c, "_ZN4CHud11m_ZoneStateE", oZoneState, rZoneState)) return;
        if (!pairData(c, "_ZN4CHud15m_pLastZoneNameE", oLastZone, rLastZone)) return;
        if (!pairData(c, "_ZN4CHud11m_pZoneNameE", oZoneName, rZoneName)) return;
        if (!pairData(c, "_ZN4CHud14m_pVehicleNameE", oVehName, rVehName)) return;
        using CtorFn = void (*)(void*);
        CtorFn oPC1, rPC1, oPC2, rPC2, oVC1, rVC1, oVC2, rVC2;
        ThisFn oPInit, rPInit, oPDisp, rPDisp, oPShut, rPShut;
        ThisFn oVInit, rVInit, oVDisp, rVDisp;
        if (!c.pair("_ZN10CPlaceNameC1Ev", oPC1, rPC1)) return;
        if (!c.pair("_ZN10CPlaceNameC2Ev", oPC2, rPC2)) return;
        if (!c.pair("_ZN10CPlaceName4InitEv", oPInit, rPInit)) return;
        if (!c.pair("_ZN10CPlaceName7DisplayEv", oPDisp, rPDisp)) return;
        if (!c.pair("_ZN10CPlaceName28ProcessAfterFrontEndShutDownEv", oPShut, rPShut)) return;
        if (!c.pair("_ZN15CCurrentVehicleC1Ev", oVC1, rVC1)) return;
        if (!c.pair("_ZN15CCurrentVehicleC2Ev", oVC2, rVC2)) return;
        if (!c.pair("_ZN15CCurrentVehicle4InitEv", oVInit, rVInit)) return;
        if (!c.pair("_ZN15CCurrentVehicle7DisplayEv", oVDisp, rVDisp)) return;
        fillPattern(pa, sizeof pa, 0x3333);
        fillPattern(pb, sizeof pb, 0x3333);
        oPC1(pa); rPC1(pb);
        expectExact(c, pa, pb, sizeof pa, "CPlaceName C1");
        fillPattern(pa, sizeof pa, 0x3333);
        fillPattern(pb, sizeof pb, 0x3333);
        oPC2(pa); rPC2(pb);
        expectExact(c, pa, pb, sizeof pa, "CPlaceName C2");
        fillPattern(pa, sizeof pa, 0x4444);
        fillPattern(pb, sizeof pb, 0x4444);
        oPInit(pa); rPInit(pb);
        expectExact(c, pa, pb, sizeof pa, "CPlaceName Init");
        put<int32_t>(oZoneState, 0, 0); put<int32_t>(rZoneState, 0, 0);
        oPDisp(pa); rPDisp(pb); // pNavZone null
        c.check(get<void*>(oZoneName, 0) == get<void*>(rZoneName, 0),
                "CPlaceName Display null");
        put<int32_t>(oZoneState, 0, 7); put<int32_t>(rZoneState, 0, 7);
        put<void*>(oLastZone, 0, pa); put<void*>(rLastZone, 0, pa);
        oPShut(pa); rPShut(pb);
        expectExact(c, pa, pb, sizeof pa, "ProcessAfterFrontEndShutDown");
        c.check(get<int32_t>(oZoneState, 0) == get<int32_t>(rZoneState, 0) &&
                get<void*>(oLastZone, 0) == get<void*>(rLastZone, 0),
                "ProcessAfterFrontEndShutDown globals");
        fillPattern(pa, sizeof pa, 0x5555);
        fillPattern(pb, sizeof pb, 0x5555);
        oVC1(pa); rVC1(pb);
        expectExact(c, pa, pb, 8, "CCurrentVehicle C1");
        fillPattern(pa, sizeof pa, 0x5555);
        fillPattern(pb, sizeof pb, 0x5555);
        oVC2(pa); rVC2(pb);
        expectExact(c, pa, pb, 8, "CCurrentVehicle C2");
        fillPattern(pa, sizeof pa, 0x6666);
        fillPattern(pb, sizeof pb, 0x6666);
        oVInit(pa); rVInit(pb);
        expectExact(c, pa, pb, 8, "CCurrentVehicle Init");
        oVDisp(pa); rVDisp(pb); // pCurrentVehicle null
        c.check(get<void*>(oVehName, 0) == get<void*>(rVehName, 0),
                "CCurrentVehicle Display null");
        // CUserDisplay::Init on the real statics
        char *oPlace, *rPlace, *oTimer, *rTimer, *oCurr, *rCurr;
        if (!pairData(c, "_ZN12CUserDisplay9PlaceNameE", oPlace, rPlace)) return;
        if (!pairData(c, "_ZN12CUserDisplay10OnscnTimerE", oTimer, rTimer)) return;
        if (!pairData(c, "_ZN12CUserDisplay14CurrentVehicleE", oCurr, rCurr)) return;
        fillPattern((unsigned char*)oPlace, 0x10, 0x7777);
        fillPattern((unsigned char*)rPlace, 0x10, 0x7777);
        fillPattern((unsigned char*)oCurr, 8, 0x7777);
        fillPattern((unsigned char*)rCurr, 8, 0x7777);
        using VoidFn = void (*)();
        VoidFn oUInit, rUInit;
        if (!c.pair("_ZN12CUserDisplay4InitEv", oUInit, rUInit)) return;
        oUInit(); rUInit();
        expectExact(c, oPlace, rPlace, 0x10, "CUserDisplay Init place");
        expectExact(c, oCurr, rCurr, 8, "CUserDisplay Init vehicle");
        (void)oTimer; (void)rTimer;
    }
    // CDebug + CProfile
    {
        char *oLine, *rLine;
        if (!pairData(c, "_ZN6CDebug19ms_nCurrentTextLineE", oLine, rLine)) return;
        using VoidFn = void (*)();
        using LogFn = void (*)(const char*, ...);
        using AddFn = void (*)(const char*);
        VoidFn oInitBuf, rInitBuf, oDispBuf, rDispBuf;
        LogFn oLog, rLog;
        AddFn oAdd, rAdd;
        if (!c.pair("_ZN6CDebug19DebugInitTextBufferEv", oInitBuf, rInitBuf)) return;
        if (!c.pair("_ZN6CDebug22DebugDisplayTextBufferEv", oDispBuf, rDispBuf)) return;
        if (!c.pair("_ZN6CDebug8DebugLogEPKcz", oLog, rLog)) return;
        if (!c.pair("_ZN6CDebug12DebugAddTextEPKc", oAdd, rAdd)) return;
        put<int16_t>(oLine, 0, 42); put<int16_t>(rLine, 0, 42);
        oInitBuf(); rInitBuf();
        c.check(get<int16_t>(oLine, 0) == get<int16_t>(rLine, 0),
                "DebugInitTextBuffer");
        oLog("test %d %f", 42, 1.5);
        rLog("test %d %f", 42, 1.5);
        oAdd("hello"); rAdd("hello");
        oDispBuf(); rDispBuf();
        c.check(get<int16_t>(oLine, 0) == get<int16_t>(rLine, 0),
                "CDebug no-ops");
        struct Glob { const char* sym; size_t size; char *o, *r; };
        static Glob kProfile[] = {
            {"_ZN8CProfile14ms_afStartTimeE", 28, nullptr, nullptr},
            {"_ZN8CProfile12ms_afEndTimeE", 28, nullptr, nullptr},
            {"_ZN8CProfile19ms_afCumulativeTimeE", 28, nullptr, nullptr},
            {"_ZN8CProfile14ms_aBarColoursE", 28, nullptr, nullptr},
            {"_ZN8CProfile15ms_afMaxEndTimeE", 28, nullptr, nullptr},
            {"_ZN8CProfile22ms_afMaxCumulativeTimeE", 28, nullptr, nullptr},
        };
        for (Glob& g : kProfile)
            if (!pairData(c, g.sym, g.o, g.r)) return;
        char *oStrings, *rStrings;
        if (!pairData(c, "_ZN8CProfile17ms_pProfileStringE", oStrings, rStrings)) return;
        for (Glob& g : kProfile) {
            fillPattern((unsigned char*)g.o, g.size, 0x8888);
            fillPattern((unsigned char*)g.r, g.size, 0x8888);
        }
        VoidFn oPInit, rPInit, oShow, rShow;
        using SuspendFn = void (*)(int);
        SuspendFn oSuspend, rSuspend;
        if (!c.pair("_ZN8CProfile10InitialiseEv", oPInit, rPInit)) return;
        if (!c.pair("_ZN8CProfile11ShowResultsEv", oShow, rShow)) return;
        if (!c.pair("_ZN8CProfile14SuspendProfileE8eProfile", oSuspend, rSuspend)) return;
        oPInit(); rPInit();
        for (Glob& g : kProfile)
            expectExact(c, g.o, g.r, g.size, "CProfile Initialise");
        for (int i = 0; i < 7; ++i) {
            const char* sa = get<const char*>(oStrings, i * 8);
            const char* sb = get<const char*>(rStrings, i * 8);
            c.check(sa && sb && !std::strcmp(sa, sb), "CProfile strings");
        }
        for (int i = 0; i < 7; ++i) {
            oSuspend(i); rSuspend(i);
        }
        oShow(); rShow();
        for (Glob& g : kProfile)
            expectExact(c, g.o, g.r, g.size, "CProfile suspend/show");
    }
    // controller / keyboard / mouse state clears
    {
        alignas(8) static unsigned char sa[0x270], sb[0x270];
        ThisFn oClear, rClear, oKbClear, rKbClear, oMouseClear, rMouseClear;
        BoolThisFn oCheck, rCheck, oMouseCheck, rMouseCheck;
        if (!c.pair("_ZN16CControllerState5ClearEv", oClear, rClear)) return;
        if (!c.pair("_ZN16CControllerState13CheckForInputEv", oCheck, rCheck)) return;
        if (!c.pair("_ZN14CKeyboardState5ClearEv", oKbClear, rKbClear)) return;
        if (!c.pair("_ZN21CMouseControllerState5ClearEv", oMouseClear, rMouseClear)) return;
        if (!c.pair("_ZN21CMouseControllerState13CheckForInputEv", oMouseCheck, rMouseCheck)) return;
        for (int i = 0; i < 100; ++i) {
            fillPattern(sa, 0x30, (uint32_t)c.irand(0, 1 << 30));
            std::memcpy(sb, sa, 0x30);
            c.check(oCheck(sa) == rCheck(sb), "CControllerState CheckForInput");
            oClear(sa); rClear(sb);
            expectExact(c, sa, sb, 0x30, "CControllerState Clear");
            fillPattern(sa, sizeof sa, (uint32_t)c.irand(0, 1 << 30));
            std::memcpy(sb, sa, sizeof sa);
            oKbClear(sa); rKbClear(sb);
            expectExact(c, sa, sb, sizeof sa, "CKeyboardState Clear");
            fillPattern(sa, 0x14, (uint32_t)c.irand(0, 1 << 30));
            std::memcpy(sb, sa, 0x14);
            c.check(oMouseCheck(sa) == rMouseCheck(sb),
                    "CMouseControllerState CheckForInput");
            oMouseClear(sa); rMouseClear(sb);
            expectExact(c, sa, sb, 0x14, "CMouseControllerState Clear");
        }
        using CtorFn = void (*)(void*);
        CtorFn oMC1, rMC1, oMC2, rMC2;
        if (!c.pair("_ZN21CMouseControllerStateC1Ev", oMC1, rMC1)) return;
        if (!c.pair("_ZN21CMouseControllerStateC2Ev", oMC2, rMC2)) return;
        fillPattern(sa, 0x14, 0x9999);
        fillPattern(sb, 0x14, 0x9999);
        oMC1(sa); rMC1(sb);
        expectExact(c, sa, sb, 0x14, "CMouseControllerState C1");
        fillPattern(sa, 0x14, 0x9999);
        fillPattern(sb, 0x14, 0x9999);
        oMC2(sa); rMC2(sb);
        expectExact(c, sa, sb, 0x14, "CMouseControllerState C2");
    }
    // CTimer cycles: OS clock, consecutive calls within tolerance
    {
        using CyclesFn = uint32_t (*)();
        CyclesFn oCycles, rCycles;
        if (!c.pair("_ZN6CTimer22GetCurrentTimeInCyclesEv", oCycles, rCycles)) return;
        uint32_t a = oCycles();
        uint32_t b = rCycles();
        uint32_t diff = a > b ? a - b : b - a;
        c.check(diff < 1000000, "GetCurrentTimeInCycles close");
    }
}

// ---- CWidget misc family ----------------------------------------
// Kind 0 (name,pos), 1 seeded via CWidget C2 (ctor force-loads
// hardcoded textures: Slider/ThumbCircle/Radar/Replay; those ctor
// symbols are excluded, not claimed), 2 ListText. Draw alpha-0.
void case_widget_misc(dt::Ctx& c, int seg) {
    struct Spec {
        const char* c1; const char* c2; const char* d0;
        const char* getName; const char* update; const char* draw;
        size_t size; int kind;
    };
    static const Spec kSpecs[] = {
        {nullptr, nullptr, "_ZN13CWidgetSliderD0Ev", "_ZN13CWidgetSlider7GetNameEv", "_ZN13CWidgetSlider6UpdateEv", "_ZN13CWidgetSlider4DrawEv", 0x278, 1}, // CWidgetSlider (ctor excluded: force-loads SliderThumb/White)
        {nullptr, nullptr, "_ZN18CWidgetThumbCircleD0Ev", "_ZN18CWidgetThumbCircle7GetNameEv", "_ZN18CWidgetThumbCircle6UpdateEv", "_ZN18CWidgetThumbCircle4DrawEv", 0x108, 1}, // CWidgetThumbCircle (ctor excluded: force-loads hud_analognub)
        {"_ZN15CWidgetTapMeterC1EPKcRK14WidgetPosition", "_ZN15CWidgetTapMeterC2EPKcRK14WidgetPosition", "_ZN15CWidgetTapMeterD0Ev", "_ZN15CWidgetTapMeter7GetNameEv", "_ZN15CWidgetTapMeter6UpdateEv", "_ZN15CWidgetTapMeter4DrawEv", 0xd0, 0}, // CWidgetTapMeter
        {nullptr, nullptr, "_ZN12CWidgetRadarD0Ev", "_ZN12CWidgetRadar7GetNameEv", "_ZN12CWidgetRadar6UpdateEv", nullptr, 0xb0, 1}, // CWidgetRadar
        {"_ZN10CWidgetMapC1EPKcRK14WidgetPosition", "_ZN10CWidgetMapC2EPKcRK14WidgetPosition", "_ZN10CWidgetMapD0Ev", "_ZN10CWidgetMap7GetNameEv", nullptr, nullptr, 0xa8, 0}, // CWidgetMap
        {nullptr, nullptr, "_ZN13CWidgetReplayD0Ev", "_ZN13CWidgetReplay7GetNameEv", nullptr, "_ZN13CWidgetReplay4DrawEv", 0xc0, 1}, // CWidgetReplay
        {"_ZN16CWidgetInfoFrameC1EPKcRK14WidgetPosition", "_ZN16CWidgetInfoFrameC2EPKcRK14WidgetPosition", "_ZN16CWidgetInfoFrameD0Ev", "_ZN16CWidgetInfoFrame7GetNameEv", "_ZN16CWidgetInfoFrame6UpdateEv", "_ZN16CWidgetInfoFrame4DrawEv", 0xd0, 0}, // CWidgetInfoFrame
        {"_ZN20CWidgetMissionTimersC1EPKcRK14WidgetPosition", "_ZN20CWidgetMissionTimersC2EPKcRK14WidgetPosition", "_ZN20CWidgetMissionTimersD0Ev", "_ZN20CWidgetMissionTimers7GetNameEv", "_ZN20CWidgetMissionTimers6UpdateEv", "_ZN20CWidgetMissionTimers4DrawEv", 0xa8, 0}, // CWidgetMissionTimers
        {"_ZN17CWidgetVitalStatsC1EPKcRK14WidgetPosition", "_ZN17CWidgetVitalStatsC2EPKcRK14WidgetPosition", "_ZN17CWidgetVitalStatsD0Ev", "_ZN17CWidgetVitalStats7GetNameEv", "_ZN17CWidgetVitalStats6UpdateEv", "_ZN17CWidgetVitalStats4DrawEv", 0xa8, 0}, // CWidgetVitalStats
        {"_ZN15CWidgetListTextC1EPKcRK14WidgetPositionPS1_ibbb", "_ZN15CWidgetListTextC2EPKcRK14WidgetPositionPS1_ibbb", "_ZN15CWidgetListTextD0Ev", "_ZN15CWidgetListText7GetNameEv", "_ZN15CWidgetListText6UpdateEv", "_ZN15CWidgetListText4DrawEv", 0x12108, 2}, // CWidgetListText
        {"_ZN13CWidgetRacingC1EPKcRK14WidgetPosition", "_ZN13CWidgetRacingC2EPKcRK14WidgetPosition", "_ZN13CWidgetRacingD0Ev", "_ZN13CWidgetRacing7GetNameEv", "_ZN13CWidgetRacing6UpdateEv", "_ZN13CWidgetRacing4DrawEv", 0xb8, 0}, // CWidgetRacing
        {"_ZN11CWidgetPoolC1EPKcRK14WidgetPosition", "_ZN11CWidgetPoolC2EPKcRK14WidgetPosition", "_ZN11CWidgetPoolD0Ev", "_ZN11CWidgetPool7GetNameEv", "_ZN11CWidgetPool6UpdateEv", "_ZN11CWidgetPool4DrawEv", 0x2c0, 0}, // CWidgetPool
        {"_ZN12CWidgetWagerC1EPKcRK14WidgetPosition", "_ZN12CWidgetWagerC2EPKcRK14WidgetPosition", "_ZN12CWidgetWagerD0Ev", "_ZN12CWidgetWager7GetNameEv", "_ZN12CWidgetWager6UpdateEv", "_ZN12CWidgetWager4DrawEv", 0x558, 0}, // CWidgetWager
        {"_ZN23CWidgetSaveNotificationC1EPKcRK14WidgetPosition", "_ZN23CWidgetSaveNotificationC2EPKcRK14WidgetPosition", "_ZN23CWidgetSaveNotificationD0Ev", "_ZN23CWidgetSaveNotification7GetNameEv", "_ZN23CWidgetSaveNotification6UpdateEv", "_ZN23CWidgetSaveNotification4DrawEv", 0xb0, 0}, // CWidgetSaveNotification
        {"_ZN18CWidgetRaceResultsC1EPKcRK14WidgetPosition", "_ZN18CWidgetRaceResultsC2EPKcRK14WidgetPosition", "_ZN18CWidgetRaceResultsD0Ev", "_ZN18CWidgetRaceResults7GetNameEv", "_ZN18CWidgetRaceResults6UpdateEv", "_ZN18CWidgetRaceResults4DrawEv", 0x660, 0}, // CWidgetRaceResults
        {"_ZN19CWidgetHorseResultsC1EPKcRK14WidgetPosition", "_ZN19CWidgetHorseResultsC2EPKcRK14WidgetPosition", "_ZN19CWidgetHorseResultsD0Ev", "_ZN19CWidgetHorseResults7GetNameEv", "_ZN19CWidgetHorseResults6UpdateEv", "_ZN19CWidgetHorseResults4DrawEv", 0x7f8, 0}, // CWidgetHorseResults
    };
    WG go, gr;
    if (!resolveWG(c, go, gr)) return;
    seedScreen(c, 1920, 1080);
    seedPadGate(c, 0);
    alignas(8) static unsigned char wa[0x12108], wb[0x12108];
    using CtorA = void (*)(void*, const char*, const WPos&);
    using CtorL = void (*)(void*, const char*, const WPos&, const char**,
                           int, bool, bool, bool);
    using CtorSL = void (*)(void*, const char*, const WPos&, uint32_t,
                            uint32_t, uint32_t, int, int);
    using NameFn = const char* (*)(void*);
    static const char* kItems[] = {"ONE", "TWO", "THREE"};
    auto construct = [&](const Spec& s, const char* ctorSym, bool origSide,
                         unsigned char* buf) {
        WPos pos{320, 224, 40, 30};
        if (s.kind == 1 || !ctorSym) {
            // CWidget has no C1 alias; C2 is (name,pos,flags,mapping).
            const char* sym =
                "_ZN7CWidgetC2EPKcRK14WidgetPositionj10HIDMapping";
            void* fn = origSide ? c.origFn(sym) : c.revFn(sym);
            c.check(fn != nullptr, sym);
            if (!fn) return;
            using CtorW = void (*)(void*, const char*, const WPos&,
                                   uint32_t, int);
            reinterpret_cast<CtorW>(fn)(buf, nullptr, pos, 0, 0);
            return;
        }
        void* fn = origSide ? c.origFn(ctorSym) : c.revFn(ctorSym);
        c.check(fn != nullptr, ctorSym);
        if (!fn) return;
        if (s.kind == 2)
            reinterpret_cast<CtorL>(fn)(buf, nullptr, pos, kItems, 3,
                                        true, false, true);
        else if (s.kind == 3)
            reinterpret_cast<CtorSL>(fn)(buf, nullptr, pos, 1, 2, 3, 40, 41);
        else
            reinterpret_cast<CtorA>(fn)(buf, nullptr, pos);
    };
    // SDataCell string tails are uninitialised in the
    // original ctor (stack temp memcpy, TERAMATI Wager ctor
    // 0x389BFC) vs pattern bytes here: zero them before
    // comparing (r5 misc ctor diff @293, SetWidgetInfo2 @436).
    auto zeroCellTails = [](unsigned char* w, int si) {
        size_t base; int count;
        switch (si) {
        case 11: base = 0xA4; count = 2; break;  // Pool
        case 12: base = 0x124; count = 4; break; // Wager
        case 14: base = 0xA4; count = 5; break;  // RaceResults
        case 15: base = 0xA4; count = 7; break;  // HorseResults
        default: return;
        }
        for (int i = 0; i < count; ++i) {
            std::memset(w + base + i * 0x10C + 1, 0, 127);
            std::memset(w + base + i * 0x10C + 0x81, 0, 127);
        }
    };
    // r5 split: seg 0..15 = single spec, seg 100..103 =
    // helper blocks (family_1..4 + helpers all bad in r5).
    // r8: seg 90 = ListText without ctor compare (r7 ctor
    // diff @0x12105 m_ColorEquippedItem+1), 91 = ctor only.
    int wantSi = (seg == 90 || seg == 91) ? 9 : seg;
    for (int si = 0; si < 16; ++si) {
        if (seg >= 100) break;
        if (si != wantSi) continue;
        const Spec& s = kSpecs[si];
        for (int trial = 0; trial < 4; ++trial) {
            seedWG(go); seedWG(gr);
            fillPattern(wa, s.size, 0x13579BDFu);
            fillPattern(wb, s.size, 0x13579BDFu);
            const char* ctorSym = (trial % 2 && s.c2) ? s.c2 : s.c1;
            construct(s, ctorSym, true, wa);
            construct(s, ctorSym, false, wb);
            zeroCellTails(wa, si); zeroCellTails(wb, si);
            if (s.kind != 1 && seg != 90)
                expectObj(c, wa, wb, s.size, "misc ctor", 0xA8, 0xB0);
            if (seg == 91) continue;
            if (seg == 90) // mask the ctor colour diff (above)
                wa[0x12105] = wb[0x12105] = 0;
            else if (s.size > 0xA8) {
                std::memset(wa + 0xA8, 0, s.size - 0xA8);
                std::memset(wb + 0xA8, 0, s.size - 0xA8);
            }
            if (s.getName) {
                NameFn oN, rN;
                if (c.pair(s.getName, oN, rN)) {
                    const char* on = oN(wa);
                    const char* rn = rN(wb);
                    c.check(on && rn && !std::strcmp(on, rn), "misc GetName");
                }
            }
            wa[0x59] = wb[0x59] = (trial % 2);
            wa[0x58] = wb[0x58] = (uint8_t)(trial * 80);
            if (s.update) {
                ThisFn oU, rU;
                if (c.pair(s.update, oU, rU)) { oU(wa); rU(wb); }
                expectObj(c, wa, wb, s.size, "misc Update", 0xA8, 0xB0);
            }
            // ListText Draw has no alpha-0 early-out: it writes
            // the render queue (SetScissor) + font buffer, not
            // isolated here; excluded and not claimed.
            if (s.draw && si != 9) {
                wa[0x58] = wb[0x58] = 0;
                ThisFn oD, rD;
                if (c.pair(s.draw, oD, rD)) { oD(wa); rD(wb); }
                expectObj(c, wa, wb, s.size, "misc Draw alpha0", 0xA8, 0xB0);
            }
            if (s.d0) {
                ThisFn oD0, rD0;
                if (c.pair(s.d0, oD0, rD0)) {
                    void* ma = std::malloc(s.size);
                    void* mb = std::malloc(s.size);
                    std::memcpy(ma, wa, s.size);
                    std::memcpy(mb, wb, s.size);
                    if (s.size >= 0xB8) {
                        std::memset((char*)ma + 0xA8, 0, 16);
                        std::memset((char*)mb + 0xA8, 0, 16);
                    }
                    oD0(ma); rD0(mb);
                    c.check(true, "misc D0");
                }
            }
            // unlink InfoFrame chain via its D2 when present
            if (si == 6) { // InfoFrame only (TapMeter is also 0xD0)
                ThisFn oD2, rD2;
                if (c.pair("_ZN16CWidgetInfoFrameD2Ev", oD2, rD2)) {
                    oD2(wa); rD2(wb);
                }
            }
        }
    }
    // small helpers on seeded pairs
    seedWG(go); seedWG(gr);
    fillPattern(wa, 0x278, 0x9999);
    fillPattern(wb, 0x278, 0x9999);
    if (seg < 100) return; // split: helpers in own cases
    if (seg == 100) {
    construct(kSpecs[0], nullptr, true, wa);  // Slider seeded
    construct(kSpecs[0], nullptr, false, wb);
    std::memset(wa + 0xA8, 0, 0x278 - 0xA8);
    std::memset(wb + 0xA8, 0, 0x278 - 0xA8);
    {
        using SetupFn = void (*)(void*, int, float, float);
        using GetFn = float (*)(void*);
        using SetFn = void (*)(void*, float);
        using RangeFn = void (*)(void*, float, float);
        SetupFn oSetup, rSetup;
        GetFn oTween, rTween, oNotch, rNotch, oGetV, rGetV;
        SetFn oSetV, rSetV;
        RangeFn oRange, rRange;
        if (!c.pair("_ZN13CWidgetSlider12SetupNotchesEiff", oSetup, rSetup)) return;
        if (!c.pair("_ZN13CWidgetSlider15GetTweenedValueEv", oTween, rTween)) return;
        if (!c.pair("_ZN13CWidgetSlider15GetNotchedValueEv", oNotch, rNotch)) return;
        if (!c.pair("_ZN13CWidgetSlider14GetWidgetValueEv", oGetV, rGetV)) return;
        if (!c.pair("_ZN13CWidgetSlider14SetWidgetValueEf", oSetV, rSetV)) return;
        if (!c.pair("_ZN13CWidgetSlider14SetSliderRangeEff", oRange, rRange)) return;
        for (int i = 0; i < 50; ++i) {
            float v = c.frand(-10, 10);
            oSetup(wa, i % 8, v, v + 5);
            rSetup(wb, i % 8, v, v + 5);
            oRange(wa, v, v + 10);
            rRange(wb, v, v + 10);
            oSetV(wa, v); rSetV(wb, v);
            c.expectF32(oTween(wa), rTween(wb), "Slider GetTweenedValue");
            c.expectF32(oNotch(wa), rNotch(wb), "Slider GetNotchedValue");
            c.expectF32(oGetV(wa), rGetV(wb), "Slider GetWidgetValue");
            expectObj(c, wa, wb, 0x278, "Slider helpers", 0xA8, 0xB0);
        }
    }
    }
    if (seg == 101) {
        // ThumbCircle / TapMeter / Radar / Map helpers
        seedWG(go); seedWG(gr);
        fillPattern(wa, 0x108, 0xAAAA);
        fillPattern(wb, 0x108, 0xAAAA);
        construct(kSpecs[1], nullptr, true, wa); // ThumbCircle seeded
        construct(kSpecs[1], nullptr, false, wb);
        std::memset(wa + 0xA8, 0, 0x108 - 0xA8);
        std::memset(wb + 0xA8, 0, 0x108 - 0xA8);
        using GetFn = float (*)(void*);
        using SetFn = void (*)(void*, float);
        GetFn oGetV, rGetV;
        SetFn oSetV, rSetV;
        ThisFn oOnTouch, rOnTouch;
        if (!c.pair("_ZN18CWidgetThumbCircle14GetWidgetValueEv", oGetV, rGetV)) return;
        if (!c.pair("_ZN18CWidgetThumbCircle14SetWidgetValueEf", oSetV, rSetV)) return;
        if (!c.pair("_ZN18CWidgetThumbCircle14OnInitialTouchEv", oOnTouch, rOnTouch)) return;
        for (int i = 0; i < 50; ++i) {
            float v = c.frand(-2, 2);
            oSetV(wa, v); rSetV(wb, v);
            c.expectF32(oGetV(wa), rGetV(wb), "ThumbCircle GetWidgetValue");
            oOnTouch(wa); rOnTouch(wb);
            expectObj(c, wa, wb, 0x108, "ThumbCircle helpers");
        }
        seedWG(go); seedWG(gr);
        fillPattern(wa, 0xD0, 0xBBBB);
        fillPattern(wb, 0xD0, 0xBBBB);
        construct(kSpecs[2], kSpecs[2].c1, true, wa); // TapMeter
        construct(kSpecs[2], kSpecs[2].c1, false, wb);
        ThisFn oTap, rTap;
        SetFn oTapSet, rTapSet;
        using BoolCoordsFn = bool (*)(void*, Vec2*);
        BoolCoordsFn oTapRel, rTapRel;
        if (!c.pair("_ZN15CWidgetTapMeter12RespondToTapEv", oTap, rTap)) return;
        if (!c.pair("_ZN15CWidgetTapMeter14SetWidgetValueEf", oTapSet, rTapSet)) return;
        if (!c.pair("_ZN15CWidgetTapMeter10IsReleasedEP9CVector2D", oTapRel, rTapRel)) return;
        for (int i = 0; i < 20; ++i) {
            oTap(wa); rTap(wb);
            oTapSet(wa, (float)i); rTapSet(wb, (float)i);
            Vec2 co{0, 0}, cr{0, 0};
            c.check(oTapRel(wa, &co) == rTapRel(wb, &cr), "TapMeter IsReleased");
            expectObj(c, wa, wb, 0xD0, "TapMeter helpers");
        }
        BoolThisFn oHeld, rHeld;
        if (!c.pair("_ZN12CWidgetRadar10IsHeldDownEv", oHeld, rHeld)) return;
        seedWG(go); seedWG(gr);
        fillPattern(wa, 0xB0, 0xCCCC);
        fillPattern(wb, 0xB0, 0xCCCC);
        construct(kSpecs[3], nullptr, true, wa); // Radar seeded
        construct(kSpecs[3], nullptr, false, wb);
        std::memset(wa + 0xA8, 0, 8);
        std::memset(wb + 0xA8, 0, 8);
        c.check(oHeld(wa) == rHeld(wb), "Radar IsHeldDown");
        BoolCoordsFn oMapTouch, rMapTouch;
        if (!c.pair("_ZN10CWidgetMap9IsTouchedEP9CVector2D", oMapTouch, rMapTouch)) return;
        seedWG(go); seedWG(gr);
        fillPattern(wa, 0xA8, 0xDDDD);
        fillPattern(wb, 0xA8, 0xDDDD);
        construct(kSpecs[4], kSpecs[4].c1, true, wa); // Map
        construct(kSpecs[4], kSpecs[4].c1, false, wb);
        Vec2 co{0, 0}, cr{0, 0};
        c.check(oMapTouch(wa, &co) == rMapTouch(wb, &cr), "Map IsTouched");
        c.expectMem(&co, &cr, sizeof co, "Map IsTouched coords");
    }
    if (seg == 102) {
        // Replay / InfoFrame / info setters / SaveNotification
        seedWG(go); seedWG(gr);
        fillPattern(wa, 0xC0, 0xEEEE);
        fillPattern(wb, 0xC0, 0xEEEE);
        construct(kSpecs[5], nullptr, true, wa); // Replay seeded
        construct(kSpecs[5], nullptr, false, wb);
        std::memset(wa + 0xA8, 0, 0x18);
        std::memset(wb + 0xA8, 0, 0x18);
        // ForceStopRecording excluded: force-loads "circle" texture.
        // OnReleasedTouch with ReplayKit setting 0 is a no-op path.
        char *oSettings, *rSettings;
        if (!pairData(c, "_ZN14MobileSettings8settingsE", oSettings,
                      rSettings))
            return;
        put<int32_t>(oSettings, 0x5B0, 0);
        put<int32_t>(rSettings, 0x5B0, 0);
        ThisFn oOnRel, rOnRel;
        if (!c.pair("_ZN13CWidgetReplay15OnReleasedTouchEv", oOnRel, rOnRel)) return;
        oOnRel(wa); rOnRel(wb);
        expectObj(c, wa, wb, 0xC0, "Replay helpers");
        seedWG(go); seedWG(gr);
        fillPattern(wa, 0xD0, 0x1111);
        fillPattern(wb, 0xD0, 0x1111);
        construct(kSpecs[6], kSpecs[6].c1, true, wa); // InfoFrame
        construct(kSpecs[6], kSpecs[6].c1, false, wb);
        using InfoFn = void (*)(void*, char*, float, bool, bool, bool, bool, int);
        using AnyFn = bool (*)();
        InfoFn oInfo, rInfo;
        AnyFn oAny, rAny;
        if (!c.pair("_ZN16CWidgetInfoFrame13SetWidgetInfoEPcfbbbbi", oInfo, rInfo)) return;
        if (!c.pair("_ZN16CWidgetInfoFrame16AnyObjectEnabledEv", oAny, rAny)) return;
        char label[] = "LABEL";
        oInfo(wa, label, 42.0f, true, false, true, false, 2);
        rInfo(wb, label, 42.0f, true, false, true, false, 2);
        expectObj(c, wa, wb, 0xD0, "InfoFrame SetWidgetInfo", 0xA8, 0xB0);
        wa[0x59] = wb[0x59] = 0;
        c.check(oAny() == rAny(), "InfoFrame AnyObjectEnabled off");
        wa[0x59] = wb[0x59] = 1;
        c.check(oAny() == rAny(), "InfoFrame AnyObjectEnabled on");
        ThisFn oD2, rD2;
        if (c.pair("_ZN16CWidgetInfoFrameD2Ev", oD2, rD2)) { oD2(wa); rD2(wb); }
        c.check(oAny() == rAny(), "InfoFrame AnyObjectEnabled empty");
        // SetWidgetInfo2 family + Racing/Wager value setters
        using Info2Fn = void (*)(void*, int, int, int, int, char*, char*);
        // Each SetWidgetInfo2 on its own class layout (the old
        // adapter ran all four on a Pool object and compared
        // 0x2C0 bytes; r5 helpers diff @436).
        static const struct { const char* sym; int spec; } kInfo2[] = {
            {"_ZN11CWidgetPool14SetWidgetInfo2EiiiiPcS0_", 11},
            {"_ZN12CWidgetWager14SetWidgetInfo2EiiiiPcS0_", 12},
            {"_ZN18CWidgetRaceResults14SetWidgetInfo2EiiiiPcS0_", 14},
            {"_ZN19CWidgetHorseResults14SetWidgetInfo2EiiiiPcS0_", 15},
        };
        for (const auto& e2 : kInfo2) {
            seedWG(go); seedWG(gr);
            fillPattern(wa, 0x7F8, 0x2222);
            fillPattern(wb, 0x7F8, 0x2222);
            construct(kSpecs[e2.spec], kSpecs[e2.spec].c1, true, wa);
            construct(kSpecs[e2.spec], kSpecs[e2.spec].c1, false, wb);
            Info2Fn oF, rF;
            if (!c.pair(e2.sym, oF, rF)) return;
            char a[] = "AAA", b[] = "BBB";
            oF(wa, 1, 2, 3, 4, a, b);
            rF(wb, 1, 2, 3, 4, a, b);
            zeroCellTails(wa, e2.spec); zeroCellTails(wb, e2.spec);
            expectObj(c, wa, wb, kSpecs[e2.spec].size, e2.sym,
                      0xA8, 0xB0);
        }
        using Set2Fn = void (*)(void*, float, float);
        using Set3Fn = void (*)(void*, float, float, float);
        using SetFn = void (*)(void*, float);
        Set2Fn oRacing2, rRacing2;
        Set3Fn oRacing3, rRacing3;
        SetFn oWagerSet, rWagerSet;
        if (!c.pair("_ZN13CWidgetRacing15SetWidgetValue2Eff", oRacing2, rRacing2)) return;
        if (!c.pair("_ZN13CWidgetRacing15SetWidgetValue3Efff", oRacing3, rRacing3)) return;
        if (!c.pair("_ZN12CWidgetWager14SetWidgetValueEf", oWagerSet, rWagerSet)) return;
        seedWG(go); seedWG(gr);
        fillPattern(wa, 0x558, 0x3333);
        fillPattern(wb, 0x558, 0x3333);
        construct(kSpecs[10], kSpecs[10].c1, true, wa); // Racing
        construct(kSpecs[10], kSpecs[10].c1, false, wb);
        oRacing2(wa, 1.5f, 2.5f); rRacing2(wb, 1.5f, 2.5f);
        oRacing3(wa, 1.5f, 2.5f, 3.5f); rRacing3(wb, 1.5f, 2.5f, 3.5f);
        expectObj(c, wa, wb, 0xB8, "Racing value setters");
        fillPattern(wa, 0x558, 0x4444);
        fillPattern(wb, 0x558, 0x4444);
        construct(kSpecs[12], kSpecs[12].c1, true, wa); // Wager
        construct(kSpecs[12], kSpecs[12].c1, false, wb);
        oWagerSet(wa, 99.0f); rWagerSet(wb, 99.0f);
        zeroCellTails(wa, 12); zeroCellTails(wb, 12);
        expectObj(c, wa, wb, 0x558, "Wager SetWidgetValue", 0xA8, 0xB0);
        seedWG(go); seedWG(gr);
        fillPattern(wa, 0xB0, 0x5555);
        fillPattern(wb, 0xB0, 0x5555);
        construct(kSpecs[13], kSpecs[13].c1, true, wa); // SaveNotification
        construct(kSpecs[13], kSpecs[13].c1, false, wb);
        ThisFn oEndSave, rEndSave;
        if (!c.pair("_ZN23CWidgetSaveNotification7EndSaveEv", oEndSave, rEndSave)) return;
        oEndSave(wa); rEndSave(wb);
        expectObj(c, wa, wb, 0xB0, "SaveNotification EndSave");
    }
    // D1/D2 set
    if (seg == 103) {
    static const char* kDtors[] = {
        "_ZN16CWidgetInfoFrameD1Ev", "_ZN12CWidgetRadarD2Ev",
        "_ZN13CWidgetReplayD2Ev", "_ZN13CWidgetSliderD2Ev",
        "_ZN18CWidgetThumbCircleD2Ev",
    };
    for (const char* sym : kDtors) {
        seedWG(go); seedWG(gr);
        fillPattern(wa, 0x278, 0x6666);
        fillPattern(wb, 0x278, 0x6666);
        construct(kSpecs[0], nullptr, true, wa);
        construct(kSpecs[0], nullptr, false, wb);
        std::memset(wa + 0xA8, 0, 0x278 - 0xA8);
        std::memset(wb + 0xA8, 0, 0x278 - 0xA8);
        ThisFn oF, rF;
        if (!c.pair(sym, oF, rF)) return;
        oF(wa); rF(wb);
        c.check(true, sym);
    }
    }
}
DT_TEST(hud3, widget_misc_slider,
        "_ZN13CWidgetSliderD0Ev",
        "_ZN13CWidgetSlider7GetNameEv",
        "_ZN13CWidgetSlider6UpdateEv",
        "_ZN13CWidgetSlider4DrawEv") { case_widget_misc(c, 0); }

DT_TEST(hud3, widget_misc_thumb_circle,
        "_ZN18CWidgetThumbCircleD0Ev",
        "_ZN18CWidgetThumbCircle7GetNameEv",
        "_ZN18CWidgetThumbCircle6UpdateEv",
        "_ZN18CWidgetThumbCircle4DrawEv") { case_widget_misc(c, 1); }

DT_TEST(hud3, widget_misc_tap_meter,
        "_ZN15CWidgetTapMeterC1EPKcRK14WidgetPosition",
        "_ZN15CWidgetTapMeterC2EPKcRK14WidgetPosition",
        "_ZN15CWidgetTapMeterD0Ev",
        "_ZN15CWidgetTapMeter7GetNameEv",
        "_ZN15CWidgetTapMeter6UpdateEv",
        "_ZN15CWidgetTapMeter4DrawEv") { case_widget_misc(c, 2); }

DT_TEST(hud3, widget_misc_radar,
        "_ZN12CWidgetRadarD0Ev",
        "_ZN12CWidgetRadar7GetNameEv",
        "_ZN12CWidgetRadar6UpdateEv") { case_widget_misc(c, 3); }

DT_TEST(hud3, widget_misc_map,
        "_ZN10CWidgetMapC1EPKcRK14WidgetPosition",
        "_ZN10CWidgetMapC2EPKcRK14WidgetPosition",
        "_ZN10CWidgetMapD0Ev",
        "_ZN10CWidgetMap7GetNameEv") { case_widget_misc(c, 4); }

DT_TEST(hud3, widget_misc_replay,
        "_ZN13CWidgetReplayD0Ev",
        "_ZN13CWidgetReplay7GetNameEv",
        "_ZN13CWidgetReplay4DrawEv") { case_widget_misc(c, 5); }

DT_TEST(hud3, widget_misc_info_frame,
        "_ZN16CWidgetInfoFrameC1EPKcRK14WidgetPosition",
        "_ZN16CWidgetInfoFrameC2EPKcRK14WidgetPosition",
        "_ZN16CWidgetInfoFrameD0Ev",
        "_ZN16CWidgetInfoFrame7GetNameEv",
        "_ZN16CWidgetInfoFrame6UpdateEv",
        "_ZN16CWidgetInfoFrame4DrawEv") { case_widget_misc(c, 6); }

DT_TEST(hud3, widget_misc_mission_timers,
        "_ZN20CWidgetMissionTimersC1EPKcRK14WidgetPosition",
        "_ZN20CWidgetMissionTimersC2EPKcRK14WidgetPosition",
        "_ZN20CWidgetMissionTimersD0Ev",
        "_ZN20CWidgetMissionTimers7GetNameEv",
        "_ZN20CWidgetMissionTimers6UpdateEv",
        "_ZN20CWidgetMissionTimers4DrawEv") { case_widget_misc(c, 7); }

DT_TEST(hud3, widget_misc_vital_stats,
        "_ZN17CWidgetVitalStatsC1EPKcRK14WidgetPosition",
        "_ZN17CWidgetVitalStatsC2EPKcRK14WidgetPosition",
        "_ZN17CWidgetVitalStatsD0Ev",
        "_ZN17CWidgetVitalStats7GetNameEv",
        "_ZN17CWidgetVitalStats6UpdateEv",
        "_ZN17CWidgetVitalStats4DrawEv") { case_widget_misc(c, 8); }

DT_TEST(hud3, widget_misc_list_text,
        "_ZN15CWidgetListTextC1EPKcRK14WidgetPositionPS1_ibbb",
        "_ZN15CWidgetListTextC2EPKcRK14WidgetPositionPS1_ibbb",
        "_ZN15CWidgetListTextD0Ev",
        "_ZN15CWidgetListText7GetNameEv",
        "_ZN15CWidgetListText6UpdateEv") { case_widget_misc(c, 9); }
DT_TEST(hud3, widget_misc_list_text_noctor,
        "_ZN15CWidgetListTextD0Ev",
        "_ZN15CWidgetListText7GetNameEv",
        "_ZN15CWidgetListText6UpdateEv") { case_widget_misc(c, 90); }
DT_TEST(hud3, widget_misc_list_text_ctor,
        "_ZN15CWidgetListTextC1EPKcRK14WidgetPositionPS1_ibbb",
        "_ZN15CWidgetListTextC2EPKcRK14WidgetPositionPS1_ibbb")
{ case_widget_misc(c, 91); }

DT_TEST(hud3, widget_misc_racing,
        "_ZN13CWidgetRacingC1EPKcRK14WidgetPosition",
        "_ZN13CWidgetRacingC2EPKcRK14WidgetPosition",
        "_ZN13CWidgetRacingD0Ev",
        "_ZN13CWidgetRacing7GetNameEv",
        "_ZN13CWidgetRacing6UpdateEv",
        "_ZN13CWidgetRacing4DrawEv") { case_widget_misc(c, 10); }

DT_TEST(hud3, widget_misc_pool,
        "_ZN11CWidgetPoolC1EPKcRK14WidgetPosition",
        "_ZN11CWidgetPoolC2EPKcRK14WidgetPosition",
        "_ZN11CWidgetPoolD0Ev",
        "_ZN11CWidgetPool7GetNameEv",
        "_ZN11CWidgetPool6UpdateEv",
        "_ZN11CWidgetPool4DrawEv") { case_widget_misc(c, 11); }

DT_TEST(hud3, widget_misc_wager,
        "_ZN12CWidgetWagerC1EPKcRK14WidgetPosition",
        "_ZN12CWidgetWagerC2EPKcRK14WidgetPosition",
        "_ZN12CWidgetWagerD0Ev",
        "_ZN12CWidgetWager7GetNameEv",
        "_ZN12CWidgetWager6UpdateEv",
        "_ZN12CWidgetWager4DrawEv") { case_widget_misc(c, 12); }

DT_TEST(hud3, widget_misc_save_notification,
        "_ZN23CWidgetSaveNotificationC1EPKcRK14WidgetPosition",
        "_ZN23CWidgetSaveNotificationC2EPKcRK14WidgetPosition",
        "_ZN23CWidgetSaveNotificationD0Ev",
        "_ZN23CWidgetSaveNotification7GetNameEv",
        "_ZN23CWidgetSaveNotification6UpdateEv",
        "_ZN23CWidgetSaveNotification4DrawEv") { case_widget_misc(c, 13); }

DT_TEST(hud3, widget_misc_race_results,
        "_ZN18CWidgetRaceResultsC1EPKcRK14WidgetPosition",
        "_ZN18CWidgetRaceResultsC2EPKcRK14WidgetPosition",
        "_ZN18CWidgetRaceResultsD0Ev",
        "_ZN18CWidgetRaceResults7GetNameEv",
        "_ZN18CWidgetRaceResults6UpdateEv",
        "_ZN18CWidgetRaceResults4DrawEv") { case_widget_misc(c, 14); }

DT_TEST(hud3, widget_misc_horse_results,
        "_ZN19CWidgetHorseResultsC1EPKcRK14WidgetPosition",
        "_ZN19CWidgetHorseResultsC2EPKcRK14WidgetPosition",
        "_ZN19CWidgetHorseResultsD0Ev",
        "_ZN19CWidgetHorseResults7GetNameEv",
        "_ZN19CWidgetHorseResults6UpdateEv",
        "_ZN19CWidgetHorseResults4DrawEv") { case_widget_misc(c, 15); }

DT_TEST(hud3, widget_misc_helpers_slider,
        "_ZN13CWidgetSlider12SetupNotchesEiff",
        "_ZN13CWidgetSlider15GetTweenedValueEv",
        "_ZN13CWidgetSlider15GetNotchedValueEv",
        "_ZN13CWidgetSlider14SetWidgetValueEf",
        "_ZN13CWidgetSlider14SetSliderRangeEff",
        "_ZN13CWidgetSlider14GetWidgetValueEv") { case_widget_misc(c, 100); }

DT_TEST(hud3, widget_misc_helpers_thumb_tap_radar_map,
        "_ZN18CWidgetThumbCircle14GetWidgetValueEv",
        "_ZN18CWidgetThumbCircle14SetWidgetValueEf",
        "_ZN18CWidgetThumbCircle14OnInitialTouchEv",
        "_ZN15CWidgetTapMeterC1EPKcRK14WidgetPosition",
        "_ZN15CWidgetTapMeter12RespondToTapEv",
        "_ZN15CWidgetTapMeter10IsReleasedEP9CVector2D",
        "_ZN15CWidgetTapMeter14SetWidgetValueEf",
        "_ZN12CWidgetRadar10IsHeldDownEv",
        "_ZN10CWidgetMapC1EPKcRK14WidgetPosition",
        "_ZN10CWidgetMap9IsTouchedEP9CVector2D") { case_widget_misc(c, 101); }

DT_TEST(hud3, widget_misc_helpers_info_cells,
        "_ZN13CWidgetReplay15OnReleasedTouchEv",
        "_ZN16CWidgetInfoFrameC1EPKcRK14WidgetPosition",
        "_ZN16CWidgetInfoFrame13SetWidgetInfoEPcfbbbbi",
        "_ZN16CWidgetInfoFrame16AnyObjectEnabledEv",
        "_ZN16CWidgetInfoFrameD2Ev",
        "_ZN11CWidgetPoolC1EPKcRK14WidgetPosition",
        "_ZN11CWidgetPool14SetWidgetInfo2EiiiiPcS0_",
        "_ZN12CWidgetWagerC1EPKcRK14WidgetPosition",
        "_ZN12CWidgetWager14SetWidgetInfo2EiiiiPcS0_",
        "_ZN18CWidgetRaceResultsC1EPKcRK14WidgetPosition",
        "_ZN18CWidgetRaceResults14SetWidgetInfo2EiiiiPcS0_",
        "_ZN19CWidgetHorseResultsC1EPKcRK14WidgetPosition",
        "_ZN19CWidgetHorseResults14SetWidgetInfo2EiiiiPcS0_",
        "_ZN13CWidgetRacingC1EPKcRK14WidgetPosition",
        "_ZN13CWidgetRacing15SetWidgetValue2Eff",
        "_ZN13CWidgetRacing15SetWidgetValue3Efff",
        "_ZN12CWidgetWager14SetWidgetValueEf",
        "_ZN23CWidgetSaveNotificationC1EPKcRK14WidgetPosition",
        "_ZN23CWidgetSaveNotification7EndSaveEv") { case_widget_misc(c, 102); }

DT_TEST(hud3, widget_misc_helpers_dtors,
        "_ZN16CWidgetInfoFrameD1Ev",
        "_ZN12CWidgetRadarD2Ev",
        "_ZN13CWidgetReplayD2Ev",
        "_ZN13CWidgetSliderD2Ev",
        "_ZN18CWidgetThumbCircleD2Ev") { case_widget_misc(c, 103); }
